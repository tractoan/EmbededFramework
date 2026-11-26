#include <chrono>
#include <cstring>
#include <ctime>

#if defined(__linux__) || defined(__QNX__)
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#endif
#if defined(__QNX__)
#include <sys/neutrino.h>   // ThreadCtl(_NTO_TCTL_RUNMASK)
#endif

// EP_POSIX_REALTIME: mức 0..15 -> SCHED_FIFO EP_POSIX_RT_PRIO_BASE + mức * EP_POSIX_RT_PRIO_STEP.
// Mặc định 10..85: Linux – chừa chỗ cho IRQ thread của kernel (50) và tác vụ hệ thống;
// QNX – dải 1..255, mức > 63 cần quyền PROCMGR_AID_PRIORITY (root); driver của BSP thường ở 21..30.
#ifndef EP_POSIX_RT_PRIO_BASE
#define EP_POSIX_RT_PRIO_BASE 10
#endif
#ifndef EP_POSIX_RT_PRIO_STEP
#define EP_POSIX_RT_PRIO_STEP 5
#endif

// EP_POSIX_TICK_MS (mặc định 1 = thời gian thật, độ phân giải 1 ms): > 1 GIẢ LẬP tick thô của RTOS để chạy
// cả bộ test như trên RTOS tick 100/250 Hz: now_ms() lượng tử hóa theo tick; sleep/chờ có hạn N ms = ceil(N/tick)
// tick tính từ ranh giới tick hiện tại – kết thúc ở ranh giới tick, có thể sớm hơn N ms tới gần một tick.
#ifndef EP_POSIX_TICK_MS
#define EP_POSIX_TICK_MS 1
#endif
static_assert(EP_POSIX_TICK_MS >= 1, "EP_POSIX_TICK_MS must be >= 1");

#if defined(__SANITIZE_THREAD__)
#define EP_POSIX_TSAN 1
#elif defined(__has_feature)
#if __has_feature(thread_sanitizer)
#define EP_POSIX_TSAN 1
#endif
#endif

#include "osal/memory.hpp"
#include "osal/osal.hpp"

namespace osal {

namespace {
using Clock = std::chrono::steady_clock;
const Clock::time_point g_epoch = Clock::now();
constexpr std::uint64_t kTick   = EP_POSIX_TICK_MS;

// Thời điểm hết hạn của một lần chờ timeout_ms (> 0), theo ngữ nghĩa tick của RTOS khi kTick > 1.
Clock::time_point wait_deadline(std::uint32_t timeout_ms) {
    const Clock::time_point now = Clock::now();
    if (kTick == 1) return now + std::chrono::milliseconds(timeout_ms);
    const auto since       = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_epoch).count();
    const std::uint64_t cur = static_cast<std::uint64_t>(since) / kTick;
    const std::uint64_t n   = (static_cast<std::uint64_t>(timeout_ms) + kTick - 1) / kTick;
    return g_epoch + std::chrono::milliseconds((cur + n) * kTick);
}

// Chờ condition_variable tới deadline đơn điệu. Bản TSan: chờ theo system_clock (pthread_cond_timedwait) – libtsan
// của GCC 11 không chặn pthread_cond_clockwait mà libstdc++ dùng cho steady_clock -> báo nhầm "double lock" /
// "data race" bên trong condition_variable (cùng loại VER-010). Chỉnh giờ hệ thống làm lệch chờ – chỉ bản kiểm thử.
template <typename Pred>
bool cv_wait_until(std::condition_variable& cv, std::unique_lock<std::mutex>& lk, Clock::time_point deadline,
                   Pred pred) {
#if defined(EP_POSIX_TSAN)
    const auto left = deadline - Clock::now();
    return cv.wait_until(lk, std::chrono::system_clock::now() + left, pred);
#else
    return cv.wait_until(lk, deadline, pred);
#endif
}

#if defined(EP_POSIX_PTHREAD_MUTEX)
timespec to_timespec(std::chrono::nanoseconds since_epoch) {
    timespec ts{};
    ts.tv_sec  = static_cast<time_t>(since_epoch.count() / 1000000000LL);
    ts.tv_nsec = static_cast<long>(since_epoch.count() % 1000000000LL);
    return ts;
}

// Chờ mutex tới deadline (đồng hồ đơn điệu). Thread BLOCK trên mutex -> priority inheritance có tác dụng.
bool timed_lock(pthread_mutex_t* m, Clock::time_point deadline) {
#if defined(__QNX__)
    const timespec ts = to_timespec(deadline.time_since_epoch());   // steady_clock = CLOCK_MONOTONIC
    return pthread_mutex_timedlock_monotonic(m, &ts) == 0;
#elif defined(EP_POSIX_TSAN) || !defined(__GLIBC__) || !__GLIBC_PREREQ(2, 30)
    // TSan của GCC 13 không chặn pthread_mutex_clocklock -> dùng timedlock (CLOCK_REALTIME): đổi deadline đơn
    // điệu sang giờ thực. Chỉnh giờ hệ thống trong lúc chờ làm lệch thời gian chờ – chấp nhận cho bản kiểm thử.
    timespec rt{};
    clock_gettime(CLOCK_REALTIME, &rt);
    const auto left = deadline - Clock::now();
    const auto abs  = std::chrono::seconds(rt.tv_sec) + std::chrono::nanoseconds(rt.tv_nsec) +
                     (left.count() > 0 ? std::chrono::duration_cast<std::chrono::nanoseconds>(left)
                                       : std::chrono::nanoseconds(0));
    const timespec ts = to_timespec(abs);
    return pthread_mutex_timedlock(m, &ts) == 0;
#else
    const timespec ts = to_timespec(deadline.time_since_epoch());
    return pthread_mutex_clocklock(m, CLOCK_MONOTONIC, &ts) == 0;
#endif
}
#endif

std::recursive_mutex& critical_mutex() {
    static std::recursive_mutex m;
    return m;
}
}  // namespace

// ----------------------------------------------------------------- Mutex
#if defined(EP_POSIX_PTHREAD_MUTEX)
Mutex::Mutex(MutexKind) {   // mọi mutex POSIX đều PRIO_INHERIT
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    const bool pi = pthread_mutexattr_setprotocol(&a, PTHREAD_PRIO_INHERIT) == 0 && pthread_mutex_init(&h_.m, &a) == 0;
    pthread_mutexattr_destroy(&a);
    if (!pi) pthread_mutex_init(&h_.m, nullptr);   // kernel không hỗ trợ PI futex: mutex thường
}
Mutex::~Mutex() { pthread_mutex_destroy(&h_.m); }

void Mutex::lock() { pthread_mutex_lock(&h_.m); }

bool Mutex::try_lock(std::uint32_t timeout_ms) {
    if (timeout_ms == kWaitForever) return pthread_mutex_lock(&h_.m) == 0;
    if (timeout_ms == kNoWait) return pthread_mutex_trylock(&h_.m) == 0;
    return timed_lock(&h_.m, wait_deadline(timeout_ms));
}

void Mutex::unlock() { pthread_mutex_unlock(&h_.m); }
#else
Mutex::Mutex(MutexKind) {}
Mutex::~Mutex() = default;

void Mutex::lock() { h_.m.lock(); }

bool Mutex::try_lock(std::uint32_t timeout_ms) {
    if (timeout_ms == kWaitForever) {
        h_.m.lock();
        return true;
    }
    if (timeout_ms == kNoWait) return h_.m.try_lock();
    return h_.m.try_lock_until(wait_deadline(timeout_ms));
}

void Mutex::unlock() { h_.m.unlock(); }
#endif

// ------------------------------------------------------------- Semaphore
Semaphore::Semaphore(std::uint32_t initial, std::uint32_t max) {
    h_.count = initial;
    h_.max   = max;
}
Semaphore::~Semaphore() = default;

bool Semaphore::take(std::uint32_t timeout_ms) {
    std::unique_lock<std::mutex> lk(h_.m);
    auto available = [this] { return h_.count > 0; };
    if (timeout_ms == kWaitForever) {
        h_.cv.wait(lk, available);
    } else if (timeout_ms == kNoWait) {
        if (!available()) return false;
    } else if (!cv_wait_until(h_.cv, lk, wait_deadline(timeout_ms), available)) {
        return false;
    }
    --h_.count;
    return true;
}

void Semaphore::give() {
    {
        std::lock_guard<std::mutex> lk(h_.m);
        if (h_.count < h_.max) ++h_.count;
    }
    h_.cv.notify_one();
}

void Semaphore::give_from_isr() { give(); }

// ---------------------------------------------------------------- Thread
Thread::~Thread() { join(); }

core::Status Thread::start(const ThreadConfig& cfg, Entry entry, void* arg) {
    if (started_ || entry == nullptr || !cpu_mask_valid(cfg.cpu_mask)) return core::Status::InvalidArg;
    // std::thread tự quản stack, nhưng vẫn trừ vào vùng stack tĩnh như trên MCU để bản mô phỏng
    // phát hiện cùng lỗi: hết vùng stack, hoặc tạo thread không có stack sau khi khởi động xong.
    const bool pooled = cfg.stack_mem == nullptr;
    if (pooled && allocate_stack(cfg.stack_bytes) == nullptr) return core::Status::NoMemory;
    entry_      = entry;
    arg_        = arg;
    h_.cpu_mask = cfg.cpu_mask;
    {
        detail::HostAllocationExemption host_only;   // std::thread cấp phát nội bộ – không có trên MCU
        h_.t = std::thread(&Thread::trampoline, this);
    }
    started_ = true;
#if defined(__linux__) || defined(__QNX__)
    char name[16] = {};   // Linux: tối đa 15 ký tự; QNX cho phép dài hơn
    std::strncpy(name, cfg.name ? cfg.name : "ep", sizeof(name) - 1);
    pthread_setname_np(h_.t.native_handle(), name);
#else
    (void)cfg;
#endif
#if defined(EP_POSIX_REALTIME) && (defined(__linux__) || defined(__QNX__))
    // Linux/QNX thật: không có quyền thì OS từ chối, thread giữ chính sách mặc định (target in cảnh báo).
    sched_param sp{};
    sp.sched_priority = EP_POSIX_RT_PRIO_BASE + EP_POSIX_RT_PRIO_STEP * cfg.priority.level();
    pthread_setschedparam(h_.t.native_handle(), SCHED_FIFO, &sp);
#endif
    // Không bật EP_POSIX_REALTIME (mô phỏng/test trên host): priority chỉ được ghi nhận để hiển thị.
    detail::register_thread(this, ThreadInfo{cfg.name ? cfg.name : "ep", cfg.priority, cfg.stack_bytes, pooled, cfg.cpu_mask});
    return core::Status::Ok;
}

void Thread::join() {
    if (started_ && h_.t.joinable()) h_.t.join();
    if (started_) detail::unregister_thread(this);
    started_ = false;
}

void Thread::trampoline(void* self) {
    auto* t = static_cast<Thread*>(self);
    if (t->h_.cpu_mask != 0) {   // ghim CHÍNH thread này trước khi chạy code người dùng
#if defined(__QNX__)
        ThreadCtl(_NTO_TCTL_RUNMASK, reinterpret_cast<void*>(static_cast<std::uintptr_t>(t->h_.cpu_mask)));
#elif defined(__linux__)
        cpu_set_t set;
        CPU_ZERO(&set);
        for (unsigned i = 0; i < 32; ++i) {
            if ((t->h_.cpu_mask >> i) & 1u) CPU_SET(i, &set);
        }
        pthread_setaffinity_np(pthread_self(), sizeof(set), &set);   // lõi ngoài cgroup cho phép: OS từ chối
#endif
    }
    t->entry_(t->arg_);
}

std::uint32_t cpu_count() {
#if defined(__linux__) || defined(__QNX__)
    const long n = sysconf(_SC_NPROCESSORS_CONF);
    return n > 0 ? static_cast<std::uint32_t>(n) : 1u;
#else
    return std::thread::hardware_concurrency() > 0 ? std::thread::hardware_concurrency() : 1u;
#endif
}

// ------------------------------------------------------------------ Time
std::uint64_t now_ms() {
    const auto ms = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - g_epoch).count());
    return ms / kTick * kTick;
}

void sleep_ms(std::uint32_t ms) {
    if (ms == 0) {
        std::this_thread::yield();
        return;
    }
    std::this_thread::sleep_until(wait_deadline(ms));
}

std::uint32_t tick_ms() { return static_cast<std::uint32_t>(kTick); }

void yield() { std::this_thread::yield(); }

// ------------------------------------------------------- CriticalSection
CriticalSection::CriticalSection() { critical_mutex().lock(); }
CriticalSection::~CriticalSection() { critical_mutex().unlock(); }

}  // namespace osal
