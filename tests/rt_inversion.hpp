#pragma once
// Dựng đảo priority THẬT trên Linux: ba thread SCHED_FIFO cùng chạy trên CPU 0.
//   L (thấp, 10): giữ tài nguyên, còn `work_ms` ms CPU phải làm trước khi nhả.
//   M (trung bình, 20): quay CPU `hog_ms` ms – chiếm CPU 0, L không chạy được.
//   H (cao, 30): cần tài nguyên (grab), có thời hạn.
// Có priority inheritance (H block thật trên mutex): L được nâng lên 30, làm nốt work_ms, nhả -> H lấy được
// sau ~work_ms. Không có (H thử + ngủ): L bị M bỏ đói tới hết hog_ms -> H hết hạn.
// Cần quyền SCHED_FIFO (root / CAP_SYS_NICE); không có thì test in "skipped" và không kiểm tra gì.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>

#include "osal/mutex.hpp"   // port POSIX định nghĩa EP_POSIX_PTHREAD_MUTEX (mutex pthread có priority inheritance)

// Chỉ port POSIX trên Linux: kernel uC/OS giả lập (tools/sim) không có priority thật; QNX ghim CPU bằng API khác.
#if defined(__linux__) && !defined(__QNX__) && defined(EP_POSIX_PTHREAD_MUTEX)
#define EP_TEST_HAVE_RT 1
#include <pthread.h>
#include <sched.h>
#include <time.h>

namespace rt {

// Đổi sang SCHED_FIFO TRƯỚC rồi mới ghim CPU 0: ghim trước thì thread (vẫn SCHED_OTHER) bị dời sang CPU 0 đang
// bị M chiếm và không bao giờ chạy tới lệnh đổi priority.
inline bool fifo_on_cpu0(int prio) {
    sched_param sp{};
    sp.sched_priority = prio;
    if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0) return false;
    cpu_set_t c;
    CPU_ZERO(&c);
    CPU_SET(0, &c);
    return pthread_setaffinity_np(pthread_self(), sizeof(c), &c) == 0;
}

inline bool available() {
    bool ok = false;
    std::thread t([&] { ok = fifo_on_cpu0(1); });
    t.join();
    return ok;
}

inline double thread_cpu_ms() {
    timespec ts{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return static_cast<double>(ts.tv_sec) * 1e3 + static_cast<double>(ts.tv_nsec) / 1e6;
}
inline void burn_cpu_ms(double ms) {   // CPU thật của thread này (bị chiếm CPU thì không tính)
    const double t0 = thread_cpu_ms();
    while (thread_cpu_ms() - t0 < ms) {
    }
}

struct Result {
    bool ran       = false;   // có quyền SCHED_FIFO
    bool grabbed   = false;
    std::uint64_t waited_ms = 0;
};

// hold(signal): chạy trên L – chiếm tài nguyên, gọi signal(), rồi làm việc (thường gọi hold_work()).
// grab(): chạy trên H – trả true nếu lấy được tài nguyên trong thời hạn của nó.
template <typename Hold, typename Grab>
Result run_inversion(Hold hold, Grab grab, int hog_ms = 400) {
    Result r;
    if (!available()) return r;
    r.ran = true;
    std::atomic<bool> holding{false};
    std::thread L([&] {
        fifo_on_cpu0(10);
        hold([&] { holding.store(true); });
    });
    while (!holding.load()) std::this_thread::sleep_for(std::chrono::microseconds(100));
    std::thread M([&] {
        fifo_on_cpu0(20);
        const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(hog_ms);
        while (std::chrono::steady_clock::now() < end) {
        }
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));   // L đã thức dậy nhưng M giữ CPU 0
    std::thread H([&] {
        fifo_on_cpu0(30);
        const auto t0 = std::chrono::steady_clock::now();
        r.grabbed     = grab();
        r.waited_ms   = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
    });
    H.join();
    M.join();
    L.join();
    return r;
}

// Phần việc của L sau khi đã chiếm tài nguyên: ngủ 10 ms (M kịp chiếm CPU) rồi cần work_ms CPU thật.
inline void hold_work(double work_ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    burn_cpu_ms(work_ms);
}

}  // namespace rt
#endif
