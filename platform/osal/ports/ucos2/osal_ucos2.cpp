// Port OSAL cho Micrium uC/OS-II (V2.9x).
//
// Cấu hình os_cfg.h tối thiểu:
//   OS_SEM_EN, OS_SEM_ACCEPT_EN, OS_TASK_CREATE_EXT_EN, OS_TASK_DEL_EN, OS_TIME_GET_SET_EN = 1
//   OS_MUTEX_EN, OS_MUTEX_ACCEPT_EN = 1   (khuyến nghị; nếu tắt, Mutex dùng semaphore nhị phân)
//   OS_SEM_DEL_EN, OS_MUTEX_DEL_EN        (tùy chọn: hủy object khi destructor chạy)
//   OS_CRITICAL_METHOD = 3                (os_cpu.h của port CPU)
// Đặc thù uC/OS-II được xử lý ở đây:
//   - Mỗi task phải có priority DUY NHẤT -> mỗi mức logic (0..15) là một dải EP_UCOS2_PRIO_STRIDE
//     priority native liên tiếp, bắt đầu từ EP_UCOS2_PRIO_TOP cho mức 15; port lấy priority trống
//     đầu tiên trong dải (tối đa EP_UCOS2_PRIO_STRIDE task cùng mức).
//   - Timeout 0 của OSxxxPend nghĩa là CHỜ MÃI -> "không chờ" dùng OSSemAccept/OSMutexAccept.
//   - Không cấp phát stack động -> ThreadConfig::stack_mem == nullptr thì lấy từ vùng stack tĩnh
//     chung của OSAL (osal::allocate_stack, chỉ trong giai đoạn khởi động).
//   - Mọi object OSAL phải được tạo SAU OSInit() (target::init gọi OSInit đầu tiên).
//   - Chống đảo priority: mutex uC/OS-II chỉ nâng priority người giữ khóa lên một PIP (priority riêng, cao hơn
//     MỌI task dùng mutex đó, mỗi mutex một PIP). Mặc định OSMutexCreate(OS_PRIO_MUTEX_CEIL_DIS): KHÔNG chống
//     đảo priority. Bật bằng EP_UCOS2_MUTEX_PIP_COUNT = N: N mutex osal::MutexKind::PriorityInherit tạo đầu tiên
//     (khóa thiết bị cảm biến, khóa I/O output...) nhận PIP EP_UCOS2_MUTEX_PIP_FIRST .. FIRST+N-1, phải nằm trên
//     dải task (< EP_UCOS2_PRIO_TOP); mutex Normal không tốn PIP; hết PIP: không PIP. Tăng EP_UCOS2_PRIO_TOP để có chỗ (0..3 Micrium khuyến nghị để dành). PIP được thu hồi khi mutex bị
//     hủy (cần OS_MUTEX_DEL_EN).
#include <cstdint>

#include "osal/detail/ticks.hpp"
#include "osal/memory.hpp"
#include "osal/osal.hpp"

#if OS_CRITICAL_METHOD != 3u
#error "OSAL uC/OS-II port requires OS_CRITICAL_METHOD == 3"
#endif

#ifndef EP_UCOS2_PRIO_TOP
#define EP_UCOS2_PRIO_TOP 4u      // priority native của mức logic cao nhất (0..3 dành cho hệ thống)
#endif
#ifndef EP_UCOS2_PRIO_STRIDE
#define EP_UCOS2_PRIO_STRIDE 3u   // số priority native mỗi mức logic = số task tối đa cùng mức
#endif
#if EP_UCOS2_PRIO_TOP + 16u * EP_UCOS2_PRIO_STRIDE > OS_LOWEST_PRIO - 1u
#error "EP_UCOS2_PRIO_TOP/STRIDE vượt quá OS_LOWEST_PRIO: tăng OS_LOWEST_PRIO hoặc giảm STRIDE"
#endif

#ifndef EP_UCOS2_MUTEX_PIP_COUNT
#define EP_UCOS2_MUTEX_PIP_COUNT 0u
#endif
#ifndef EP_UCOS2_MUTEX_PIP_FIRST
#define EP_UCOS2_MUTEX_PIP_FIRST (EP_UCOS2_PRIO_TOP - EP_UCOS2_MUTEX_PIP_COUNT)
#endif
#if EP_UCOS2_MUTEX_PIP_COUNT > 0u && (EP_UCOS2_MUTEX_PIP_FIRST + EP_UCOS2_MUTEX_PIP_COUNT > EP_UCOS2_PRIO_TOP)
#error "PIP của mutex phải cao hơn mọi task: EP_UCOS2_MUTEX_PIP_FIRST + COUNT <= EP_UCOS2_PRIO_TOP"
#endif

#if OS_MUTEX_EN > 0u && OS_MUTEX_ACCEPT_EN > 0u && defined(OS_PRIO_MUTEX_CEIL_DIS)
#define EP_UCOS2_USE_MUTEX 1
#else
#define EP_UCOS2_USE_MUTEX 0   // uC/OS-II cũ: mutex cần một priority PIP riêng -> dùng semaphore nhị phân
#endif

namespace osal {

namespace {

INT32U to_ticks(std::uint32_t ms) {
    std::uint64_t t = detail::ms_to_ticks_ceil(ms, OS_TICKS_PER_SEC);
    if (t == 0) t = 1;                      // 0 = chờ mãi trong uC/OS-II -> tối thiểu 1 tick
    if (t > 0xFFFFFFFEu) t = 0xFFFFFFFEu;
    return static_cast<INT32U>(t);
}

#if EP_UCOS2_USE_MUTEX && EP_UCOS2_MUTEX_PIP_COUNT > 0u
// Pool PIP: bit i = PIP (EP_UCOS2_MUTEX_PIP_FIRST + i) đang dùng. Thu hồi khi mutex bị hủy (cần OS_MUTEX_DEL_EN).
std::uint8_t g_pip_used[(EP_UCOS2_MUTEX_PIP_COUNT + 7u) / 8u] = {};
INT8U pip_take() {
    CriticalSection cs;
    for (unsigned i = 0; i < EP_UCOS2_MUTEX_PIP_COUNT; ++i) {
        if ((g_pip_used[i / 8u] & (1u << (i % 8u))) == 0u) {
            g_pip_used[i / 8u] = static_cast<std::uint8_t>(g_pip_used[i / 8u] | (1u << (i % 8u)));
            return static_cast<INT8U>(EP_UCOS2_MUTEX_PIP_FIRST + i);
        }
    }
    return 0xFFu;
}
void pip_give(INT8U pip) {
    const unsigned i = static_cast<unsigned>(pip - EP_UCOS2_MUTEX_PIP_FIRST);
    CriticalSection cs;
    g_pip_used[i / 8u] = static_cast<std::uint8_t>(g_pip_used[i / 8u] & ~(1u << (i % 8u)));
}
#endif

INT32U pend_ticks(std::uint32_t timeout_ms) { return timeout_ms == kWaitForever ? 0u : to_ticks(timeout_ms); }

bool sem_take(OS_EVENT* ev, std::uint32_t timeout_ms) {
    if (timeout_ms == kNoWait) return OSSemAccept(ev) > 0u;
    INT8U err = OS_ERR_NONE;
    OSSemPend(ev, pend_ticks(timeout_ms), &err);
    return err == OS_ERR_NONE;
}

// Mức logic 15 -> EP_UCOS2_PRIO_TOP, mỗi mức thấp hơn lùi EP_UCOS2_PRIO_STRIDE (số nhỏ = ưu tiên cao).
INT8U band_base(Priority p) {
    return static_cast<INT8U>(EP_UCOS2_PRIO_TOP + (Priority::kMax - p.level()) * EP_UCOS2_PRIO_STRIDE);
}

}  // namespace

// ----------------------------------------------------------------- Mutex
Mutex::Mutex(MutexKind kind) {
#if EP_UCOS2_USE_MUTEX
    INT8U err = OS_ERR_NONE;
    h_.event  = nullptr;
    h_.pip    = 0xFFu;
#if EP_UCOS2_MUTEX_PIP_COUNT > 0u
    INT8U pip = 0xFFu;
    if (kind == MutexKind::PriorityInherit) pip = pip_take();   // chỉ mutex được đánh dấu tốn PIP
    if (pip != 0xFFu) {
        h_.event = OSMutexCreate(pip, &err);
        if (err == OS_ERR_NONE) {
            h_.pip = pip;
        } else {
            h_.event = nullptr;   // PIP đang bị task chiếm -> mutex không PIP
            pip_give(pip);
        }
    }
#endif
    if (h_.event == nullptr) h_.event = OSMutexCreate(OS_PRIO_MUTEX_CEIL_DIS, &err);
#if EP_UCOS2_MUTEX_PIP_COUNT == 0u
    (void)kind;
#endif
#else
    (void)kind;
    h_.event = OSSemCreate(1u);
#endif
}

Mutex::~Mutex() {
    INT8U err = OS_ERR_NONE;
#if EP_UCOS2_USE_MUTEX && OS_MUTEX_DEL_EN > 0u
    if (h_.event != nullptr) OSMutexDel(h_.event, OS_DEL_ALWAYS, &err);
#if EP_UCOS2_MUTEX_PIP_COUNT > 0u
    if (h_.pip != 0xFFu && err == OS_ERR_NONE) pip_give(h_.pip);   // kernel đã nhả priority -> dùng lại được
#endif
#elif !EP_UCOS2_USE_MUTEX && OS_SEM_DEL_EN > 0u
    if (h_.event != nullptr) OSSemDel(h_.event, OS_DEL_ALWAYS, &err);
#endif
    (void)err;
}

void Mutex::lock() { (void)try_lock(kWaitForever); }

bool Mutex::try_lock(std::uint32_t timeout_ms) {
#if EP_UCOS2_USE_MUTEX
    INT8U err = OS_ERR_NONE;
    if (timeout_ms == kNoWait) return OSMutexAccept(h_.event, &err) == OS_TRUE;
    OSMutexPend(h_.event, pend_ticks(timeout_ms), &err);
    return err == OS_ERR_NONE;
#else
    return sem_take(h_.event, timeout_ms);
#endif
}

void Mutex::unlock() {
#if EP_UCOS2_USE_MUTEX
    (void)OSMutexPost(h_.event);
#else
    (void)OSSemPost(h_.event);
#endif
}

// ------------------------------------------------------------- Semaphore
Semaphore::Semaphore(std::uint32_t initial, std::uint32_t max) {
    h_.max   = static_cast<INT16U>(max > 0xFFFFu ? 0xFFFFu : max);
    h_.event = OSSemCreate(static_cast<INT16U>(initial > h_.max ? h_.max : initial));
}

Semaphore::~Semaphore() {
#if OS_SEM_DEL_EN > 0u
    INT8U err = OS_ERR_NONE;
    if (h_.event != nullptr) OSSemDel(h_.event, OS_DEL_ALWAYS, &err);
#endif
}

bool Semaphore::take(std::uint32_t timeout_ms) { return sem_take(h_.event, timeout_ms); }

void Semaphore::give() {
    // Giữ ngữ nghĩa "không vượt max" như các port khác; kiểm tra + post trong cùng vùng găng.
    CriticalSection cs;
    if (h_.event->OSEventCnt < h_.max) (void)OSSemPost(h_.event);
}

void Semaphore::give_from_isr() { give(); }   // OSSemPost gọi được từ ISR (ISR bọc OSIntEnter/OSIntExit)

// ---------------------------------------------------------------- Thread
Thread::~Thread() { join(); }

core::Status Thread::start(const ThreadConfig& cfg, Entry entry, void* arg) {
    if (started_ || entry == nullptr || !cpu_mask_valid(cfg.cpu_mask)) return core::Status::InvalidArg;
    const std::size_t n = cfg.stack_bytes / sizeof(OS_STK);
    if (n < 64u) return core::Status::InvalidArg;
    const bool pooled = cfg.stack_mem == nullptr;
    auto* stk = static_cast<OS_STK*>(pooled ? allocate_stack(n * sizeof(OS_STK)) : cfg.stack_mem);
    if (stk == nullptr) return core::Status::NoMemory;

    entry_  = entry;
    arg_    = arg;
    h_.done = OSSemCreate(0u);
    if (h_.done == nullptr) return core::Status::NoMemory;

#if OS_STK_GROWTH == 1u
    OS_STK* const ptos = &stk[n - 1u];
    OS_STK* const pbos = &stk[0];
#else
    OS_STK* const ptos = &stk[0];
    OS_STK* const pbos = &stk[n - 1u];
#endif

    const INT8U base = band_base(cfg.priority);
    for (INT8U p = base; p < base + EP_UCOS2_PRIO_STRIDE; ++p) {
        const INT8U err = OSTaskCreateExt(&Thread::trampoline, this, ptos, p, p, pbos, static_cast<INT32U>(n), nullptr,
                                          OS_TASK_OPT_STK_CHK | OS_TASK_OPT_STK_CLR);
        if (err == OS_ERR_NONE) {
            h_.prio  = p;
            started_ = true;
            detail::register_thread(this, ThreadInfo{cfg.name ? cfg.name : "ep", cfg.priority, cfg.stack_bytes, pooled, cfg.cpu_mask});
#if OS_TASK_NAME_EN > 0u
            INT8U name_err = OS_ERR_NONE;
            OSTaskNameSet(p, reinterpret_cast<INT8U*>(const_cast<char*>(cfg.name ? cfg.name : "ep")), &name_err);
#endif
            return core::Status::Ok;
        }
        if (err != OS_ERR_PRIO_EXIST) break;   // lỗi khác priority trùng: không thử tiếp
    }
#if OS_SEM_DEL_EN > 0u
    INT8U del_err = OS_ERR_NONE;
    OSSemDel(h_.done, OS_DEL_ALWAYS, &del_err);
#endif
    h_.done = nullptr;
    return core::Status::Busy;   // hết priority trống trong dải
}

void Thread::join() {
    if (!started_) return;
    INT8U err = OS_ERR_NONE;
    OSSemPend(h_.done, 0u, &err);   // 0 = chờ mãi
#if OS_SEM_DEL_EN > 0u
    OSSemDel(h_.done, OS_DEL_ALWAYS, &err);
#endif
    h_.done  = nullptr;
    detail::unregister_thread(this);
    started_ = false;
}

void Thread::trampoline(void* self) {
    auto* t = static_cast<Thread*>(self);
    t->entry_(t->arg_);
    OS_EVENT* done = t->h_.done;   // sau khi post, Thread có thể bị hủy -> không chạm vào t nữa
    (void)OSSemPost(done);
    (void)OSTaskDel(OS_PRIO_SELF);   // task uC/OS-II không được return
    for (;;) {}
}

// ------------------------------------------------------------------ Time
std::uint64_t now_ms() {
    // Mở rộng bộ đếm tick 32-bit thành 64-bit (cần gọi ít nhất 1 lần mỗi chu kỳ tràn).
    static INT32U last          = 0;
    static std::uint64_t high   = 0;
    std::uint64_t ticks;
    {
        CriticalSection cs;
        const INT32U t = OSTimeGet();
        if (t < last) high += (1ull << 32);
        last  = t;
        ticks = high | t;
    }
    return detail::ticks_to_ms(ticks, OS_TICKS_PER_SEC);
}

std::uint32_t tick_ms() { return detail::tick_period_ms(OS_TICKS_PER_SEC); }

void sleep_ms(std::uint32_t ms) {
    if (ms == 0) {
        yield();
        return;
    }
    OSTimeDly(to_ticks(ms));
}

// uC/OS-II không có task cùng priority nên không có "yield" thực sự: nhường CPU 1 tick.
void yield() { OSTimeDly(1u); }

// uC/OS-II/III: lõi đơn – mask chỉ được chứa lõi 0
std::uint32_t cpu_count() { return 1u; }

// ------------------------------------------------------- CriticalSection
// Dùng macro chuẩn OS_ENTER_CRITICAL/OS_EXIT_CRITICAL (method 3: biến cục bộ `cpu_sr`) – có ở MỌI port
// uC/OS-II. Không gọi OS_CPU_SR_Save/Restore trực tiếp: đó là tên riêng của port ARM (port Nios II dùng
// alt_irq_disable_all/alt_irq_enable_all).
CriticalSection::CriticalSection() {
    OS_CPU_SR cpu_sr = 0;
    OS_ENTER_CRITICAL();
    state_.sr = cpu_sr;
}
CriticalSection::~CriticalSection() {
    OS_CPU_SR cpu_sr = state_.sr;
    OS_EXIT_CRITICAL();
    (void)cpu_sr;
}

}  // namespace osal
