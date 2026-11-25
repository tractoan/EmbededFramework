// Port OSAL cho Micrium uC/OS-III (V3.0x) + uC/CPU.
//
// Cấu hình os_cfg.h tối thiểu:
//   OS_CFG_SEM_EN, OS_CFG_MUTEX_EN, OS_CFG_TASK_DEL_EN, OS_CFG_TASK_SUSPEND_EN = 1
//   OS_CFG_SEM_DEL_EN, OS_CFG_MUTEX_DEL_EN   (tùy chọn: hủy object khi destructor chạy)
//   OS_CFG_SCHED_ROUND_ROBIN_EN              (tùy chọn: yield() nhường task cùng priority)
// Đặc thù uC/OS-III được xử lý ở đây:
//   - Timeout 0 + OS_OPT_PEND_BLOCKING = CHỜ MÃI; "không chờ" dùng OS_OPT_PEND_NON_BLOCKING.
//   - Nhiều task được trùng priority (round-robin) -> mức logic 15 = EP_UCOS3_PRIO_TOP, mỗi mức thấp
//     hơn +1 (số nhỏ = ưu tiên cao).
//   - OS_TCB nằm trong Thread: task kết thúc sẽ tự treo, join() xóa task rồi mới trả về.
//   - Không cấp phát stack động -> stack_mem == nullptr thì lấy từ vùng stack tĩnh chung của OSAL
//     (osal::allocate_stack, chỉ trong giai đoạn khởi động).
//   - Mọi object OSAL phải được tạo SAU OSInit() (target::init gọi OSInit đầu tiên).
#include <cstdint>

#include "osal/detail/ticks.hpp"
#include "osal/memory.hpp"
#include "osal/osal.hpp"

#ifndef EP_UCOS3_PRIO_TOP
#define EP_UCOS3_PRIO_TOP 4u   // priority native của mức logic cao nhất (0..3 dành cho task hệ thống)
#endif
#if EP_UCOS3_PRIO_TOP + 16u > OS_CFG_PRIO_MAX - 2u
#error "EP_UCOS3_PRIO_TOP + 16 mức vượt quá OS_CFG_PRIO_MAX: tăng OS_CFG_PRIO_MAX"
#endif

namespace osal {

namespace {

CPU_INT32U tick_rate() { return OSCfg_TickRate_Hz; }

OS_TICK to_ticks(std::uint32_t ms) {
    std::uint64_t t = detail::ms_to_ticks_ceil(ms, tick_rate());
    if (t == 0) t = 1;                      // 0 = chờ mãi -> tối thiểu 1 tick
    if (t > 0xFFFFFFFEu) t = 0xFFFFFFFEu;
    return static_cast<OS_TICK>(t);
}

bool sem_take(OS_SEM* s, std::uint32_t timeout_ms) {
    OS_ERR err = OS_ERR_NONE;
    if (timeout_ms == kNoWait) {
        (void)OSSemPend(s, 0u, OS_OPT_PEND_NON_BLOCKING, nullptr, &err);
    } else {
        (void)OSSemPend(s, timeout_ms == kWaitForever ? 0u : to_ticks(timeout_ms), OS_OPT_PEND_BLOCKING, nullptr, &err);
    }
    return err == OS_ERR_NONE;
}

OS_PRIO to_native(Priority p) { return static_cast<OS_PRIO>(EP_UCOS3_PRIO_TOP + (Priority::kMax - p.level())); }

CPU_CHAR* name_of(const char* n) { return reinterpret_cast<CPU_CHAR*>(const_cast<char*>(n ? n : "ep")); }

}  // namespace

// ----------------------------------------------------------------- Mutex
Mutex::Mutex(MutexKind) {
    OS_ERR err = OS_ERR_NONE;
    OSMutexCreate(&h_.mutex, name_of("osal_mutex"), &err);
}

Mutex::~Mutex() {
#if OS_CFG_MUTEX_DEL_EN > 0u
    OS_ERR err = OS_ERR_NONE;
    (void)OSMutexDel(&h_.mutex, OS_OPT_DEL_ALWAYS, &err);
#endif
}

void Mutex::lock() { (void)try_lock(kWaitForever); }

bool Mutex::try_lock(std::uint32_t timeout_ms) {
    OS_ERR err = OS_ERR_NONE;
    if (timeout_ms == kNoWait) {
        OSMutexPend(&h_.mutex, 0u, OS_OPT_PEND_NON_BLOCKING, nullptr, &err);
    } else {
        OSMutexPend(&h_.mutex, timeout_ms == kWaitForever ? 0u : to_ticks(timeout_ms), OS_OPT_PEND_BLOCKING, nullptr,
                    &err);
    }
    return err == OS_ERR_NONE;
}

void Mutex::unlock() {
    OS_ERR err = OS_ERR_NONE;
    OSMutexPost(&h_.mutex, OS_OPT_POST_NONE, &err);
}

// ------------------------------------------------------------- Semaphore
Semaphore::Semaphore(std::uint32_t initial, std::uint32_t max) {
    OS_ERR err = OS_ERR_NONE;
    h_.max = static_cast<OS_SEM_CTR>(max);
    OSSemCreate(&h_.sem, name_of("osal_sem"), static_cast<OS_SEM_CTR>(initial > max ? max : initial), &err);
}

Semaphore::~Semaphore() {
#if OS_CFG_SEM_DEL_EN > 0u
    OS_ERR err = OS_ERR_NONE;
    (void)OSSemDel(&h_.sem, OS_OPT_DEL_ALWAYS, &err);
#endif
}

bool Semaphore::take(std::uint32_t timeout_ms) { return sem_take(&h_.sem, timeout_ms); }

void Semaphore::give() {
    CriticalSection cs;   // kiểm tra + post nguyên khối để giữ ngữ nghĩa "không vượt max"
    if (h_.sem.Ctr < h_.max) {
        OS_ERR err = OS_ERR_NONE;
        (void)OSSemPost(&h_.sem, OS_OPT_POST_1, &err);
    }
}

void Semaphore::give_from_isr() { give(); }   // OSSemPost gọi được từ ISR (ISR bọc OSIntEnter/OSIntExit)

// ---------------------------------------------------------------- Thread
Thread::~Thread() { join(); }

core::Status Thread::start(const ThreadConfig& cfg, Entry entry, void* arg) {
    if (started_ || entry == nullptr || !cpu_mask_valid(cfg.cpu_mask)) return core::Status::InvalidArg;
    const std::size_t n = cfg.stack_bytes / sizeof(CPU_STK);
    if (n < 64u) return core::Status::InvalidArg;
    const bool pooled = cfg.stack_mem == nullptr;
    auto* stk = static_cast<CPU_STK*>(pooled ? allocate_stack(n * sizeof(CPU_STK)) : cfg.stack_mem);
    if (stk == nullptr) return core::Status::NoMemory;

    entry_     = entry;
    arg_       = arg;
    OS_ERR err = OS_ERR_NONE;
    OSSemCreate(&h_.done, name_of("osal_join"), 0u, &err);
    if (err != OS_ERR_NONE) return core::Status::NoMemory;

    OSTaskCreate(&h_.tcb, name_of(cfg.name), &Thread::trampoline, this, to_native(cfg.priority), stk,
                 static_cast<CPU_STK_SIZE>(n / 10u), static_cast<CPU_STK_SIZE>(n), 0u, 0u, nullptr,
                 OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR, &err);
    if (err != OS_ERR_NONE) {
#if OS_CFG_SEM_DEL_EN > 0u
        OS_ERR del_err = OS_ERR_NONE;
        (void)OSSemDel(&h_.done, OS_OPT_DEL_ALWAYS, &del_err);
#endif
        return core::Status::Error;
    }
    started_ = true;
    detail::register_thread(this, ThreadInfo{cfg.name ? cfg.name : "ep", cfg.priority, cfg.stack_bytes, pooled, cfg.cpu_mask});
    return core::Status::Ok;
}

void Thread::join() {
    if (!started_) return;
    OS_ERR err = OS_ERR_NONE;
    (void)OSSemPend(&h_.done, 0u, OS_OPT_PEND_BLOCKING, nullptr, &err);
    OSTaskDel(&h_.tcb, &err);   // task đã xong (đang treo hoặc sắp treo) -> xóa trước khi TCB bị hủy
#if OS_CFG_SEM_DEL_EN > 0u
    (void)OSSemDel(&h_.done, OS_OPT_DEL_ALWAYS, &err);
#endif
    detail::unregister_thread(this);
    started_ = false;
}

void Thread::trampoline(void* self) {
    auto* t = static_cast<Thread*>(self);
    t->entry_(t->arg_);
    OS_ERR err = OS_ERR_NONE;
    (void)OSSemPost(&t->h_.done, OS_OPT_POST_1, &err);
    // Không tự xóa: TCB thuộc về Thread, join() sẽ xóa. Task uC/OS-III không được return.
    for (;;) OSTaskSuspend(nullptr, &err);
}

// ------------------------------------------------------------------ Time
std::uint64_t now_ms() {
    static OS_TICK last        = 0;
    static std::uint64_t high  = 0;
    std::uint64_t ticks;
    {
        CriticalSection cs;
        OS_ERR err      = OS_ERR_NONE;
        const OS_TICK t = OSTimeGet(&err);
        if (t < last) high += (1ull << 32);
        last  = t;
        ticks = high | t;
    }
    return detail::ticks_to_ms(ticks, tick_rate());
}

std::uint32_t tick_ms() { return detail::tick_period_ms(tick_rate()); }

void sleep_ms(std::uint32_t ms) {
    if (ms == 0) {
        yield();
        return;
    }
    OS_ERR err = OS_ERR_NONE;
    OSTimeDly(to_ticks(ms), OS_OPT_TIME_DLY, &err);
}

void yield() {
    OS_ERR err = OS_ERR_NONE;
#if OS_CFG_SCHED_ROUND_ROBIN_EN > 0u
    OSSchedRoundRobinYield(&err);
#else
    OSTimeDly(1u, OS_OPT_TIME_DLY, &err);
#endif
}

// uC/OS-II/III: lõi đơn – mask chỉ được chứa lõi 0
std::uint32_t cpu_count() { return 1u; }

// ------------------------------------------------------- CriticalSection
CriticalSection::CriticalSection() { state_.sr = CPU_SR_Save(); }
CriticalSection::~CriticalSection() { CPU_SR_Restore(state_.sr); }

}  // namespace osal
