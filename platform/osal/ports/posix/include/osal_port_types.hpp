#pragma once
// Kiểu native cho port POSIX (Linux/macOS) – dùng thư viện chuẩn C++.
#include <condition_variable>
#include <cstdint>
#include <mutex>
#if defined(__linux__) || defined(__QNX__)
#include <pthread.h>
#endif
#include <thread>

namespace osal::port {

#if defined(__linux__) || defined(__QNX__)
// pthread mutex PTHREAD_PRIO_INHERIT: thread priority cao chờ khóa thì thread đang giữ được nâng priority
// (chống đảo priority với SCHED_FIFO). Chờ có hạn bằng pthread_mutex_clocklock/timedlock – thread thật sự
// block trên mutex (cần thiết để kernel biết mà nâng priority).
#define EP_POSIX_PTHREAD_MUTEX 1
struct MutexHandle {
    pthread_mutex_t m;
};
#else
struct MutexHandle {
    std::timed_mutex m;
};
#endif

struct SemaphoreHandle {
    std::mutex m;
    std::condition_variable cv;
    std::uint32_t count = 0;
    std::uint32_t max   = 1;
};

struct ThreadHandle {
    std::thread t;
    std::uint32_t cpu_mask = 0;   // thread tự ghim trong trampoline, trước khi chạy entry
};

struct CriticalState {};   // dùng một recursive mutex toàn cục

}  // namespace osal::port
