#include <atomic>
#include <cstdio>
#if defined(__linux__)
#include <pthread.h>
#include <sched.h>
#endif

#include "osal/detail/ticks.hpp"
#include "osal/memory.hpp"
#include "osal/osal.hpp"
#include "rt_inversion.hpp"
#include "test_framework.hpp"

TEST(osal_queue_fifo_and_timeout) {
    osal::Queue<int, 3> q;
    CHECK(q.send(1, 0));
    CHECK(q.send(2, 0));
    CHECK(q.send(3, 0));
    CHECK(!q.send(4, 0));   // đầy
    int v = 0;
    CHECK(q.receive(v, 0) && v == 1);
    CHECK(q.receive(v, 0) && v == 2);
    CHECK(q.receive(v, 0) && v == 3);

    const auto t0 = osal::now_ms();
    CHECK(!q.receive(v, 30));   // rỗng -> timeout
    CHECK(osal::now_ms() - t0 >= 25);
}

namespace {
struct Worker {
    osal::Queue<int, 4>* q;
    std::atomic<int> sum{0};
    void run() {
        int v = 0;
        while (q->receive(v) && v >= 0) sum += v;
    }
};
}  // namespace

TEST(osal_thread_consumes_queue) {
    osal::Queue<int, 4> q;
    Worker w{&q};
    osal::Thread t;
    const bool started = core::is_ok(t.start(osal::ThreadConfig{"worker"}, &osal::Thread::invoke<Worker, &Worker::run>, &w));
    CHECK(started);
    if (!started) return;   // không có consumer: send() sẽ chặn mãi
    for (int i = 1; i <= 100; ++i) q.send(i);
    q.send(-1);   // poison pill
    t.join();
    CHECK_EQ(w.sum.load(), 5050);
}

// ---- Ngữ nghĩa mà MỌI port OSAL phải giữ (posix, freertos, ucos2, ucos3...) ----

TEST(osal_semaphore_respects_max_and_timeouts) {
    osal::Semaphore s(0, 2);
    s.give();
    s.give();
    s.give();   // vượt max -> bị bỏ qua
    CHECK(s.take(osal::kNoWait));
    CHECK(s.take(osal::kNoWait));
    CHECK(!s.take(osal::kNoWait));   // kNoWait không được chặn (uC/OS: timeout 0 = chờ mãi!)
    const auto t0 = osal::now_ms();
    CHECK(!s.take(30));
    const auto waited = osal::now_ms() - t0;
    CHECK(waited >= 25 && waited < 1000);
}

namespace {
struct LockProbe {
    osal::Mutex* m;
    std::atomic<int> immediate{-1}, timed{-1};
    void run() {
        immediate = m->try_lock(osal::kNoWait) ? 1 : 0;
        timed     = m->try_lock(30) ? 1 : 0;
    }
};
}  // namespace

TEST(osal_mutex_try_lock_from_other_thread) {
    osal::Mutex m;
    m.lock();
    LockProbe p{&m};
    osal::Thread t;
    CHECK(core::is_ok(t.start(osal::ThreadConfig{"probe"}, &osal::Thread::invoke<LockProbe, &LockProbe::run>, &p)));
    t.join();
    CHECK_EQ(p.immediate.load(), 0);
    CHECK_EQ(p.timed.load(), 0);
    m.unlock();
    CHECK(m.try_lock(osal::kNoWait));
    m.unlock();
}

namespace {
alignas(8) std::uint8_t g_worker_stack[4096];
void bump(void* counter) { static_cast<std::atomic<int>*>(counter)->fetch_add(1); }
}  // namespace

TEST(osal_thread_restart_reuses_resources) {
    // Tạo/hủy lặp lại nhiều hơn số priority trong một dải (uC/OS-II) với cùng một stack tĩnh:
    // port phải trả lại priority/TCB khi join.
    std::atomic<int> runs{0};
    for (int i = 0; i < 12; ++i) {
        osal::Thread t;
        CHECK(core::is_ok(t.start(osal::ThreadConfig{"worker", osal::Priority::Normal, sizeof(g_worker_stack),
                                                     g_worker_stack},
                                  &bump, &runs)));
        t.join();
    }
    CHECK_EQ(runs.load(), 12);
}

TEST(osal_critical_section_nests) {
    int x = 0;
    {
        osal::CriticalSection outer;
        {
            osal::CriticalSection inner;
            x = 1;
        }
        x += 1;
    }
    CHECK_EQ(x, 2);
}

TEST(osal_tick_conversion_rounds_up_and_scales) {
    using namespace osal::detail;
    // pdMS_TO_TICKS cũ (ms * hz / 1000): 1 ms @100 Hz = 0 tick -> sleep_ms(1) không ngủ. Mới: làm tròn lên.
    CHECK_EQ(1u * 100u / 1000u, 0u);
    CHECK_EQ(ms_to_ticks_ceil(1, 100), 1u);
    CHECK_EQ(ms_to_ticks_ceil(10, 100), 1u);
    CHECK_EQ(ms_to_ticks_ceil(11, 100), 2u);
    CHECK_EQ(ms_to_ticks_ceil(10, 250), 3u);    // 12 ms, không phải 2 tick = 8 ms
    CHECK_EQ(ms_to_ticks_ceil(1, 2000), 2u);
    CHECK_EQ(ms_to_ticks_ceil(0, 100), 0u);     // kNoWait vẫn là không chờ
    CHECK_EQ(ms_to_ticks_ceil(0xFFFFFFFEu, 1000), 0xFFFFFFFEull);
    // tick -> ms: không dùng "ms mỗi tick" nguyên (= 0 ở 2 kHz, 3 thay vì 3.33 ở 300 Hz)
    CHECK_EQ(ticks_to_ms(2000, 2000), 1000u);
    CHECK_EQ(ticks_to_ms(300, 300), 1000u);
    CHECK_EQ(ticks_to_ms(1ull << 33, 1000), 1ull << 33);   // không tràn sau 49 ngày
    CHECK_EQ(tick_period_ms(100), 10u);
    CHECK_EQ(tick_period_ms(250), 4u);
    CHECK_EQ(tick_period_ms(300), 4u);
    CHECK_EQ(tick_period_ms(1000), 1u);
    CHECK_EQ(tick_period_ms(2000), 1u);
    CHECK(osal::tick_ms() >= 1u);
}

TEST(osal_timeouts_measure_time_not_attempts) {
    // Chờ có hạn kết thúc đúng thời hạn ở mọi tick (tick thô: sớm tối đa một tick, không trễ quá một tick).
    const std::uint32_t tick = osal::tick_ms();
    osal::Mutex m;
    m.lock();
    std::uint64_t waited = 0;
    bool got             = true;
    std::thread t([&] {
        const auto t0 = osal::now_ms();
        got           = m.try_lock(40);
        waited        = osal::now_ms() - t0;
    });
    t.join();
    m.unlock();
    CHECK(!got);
    CHECK(waited + tick >= 40 && waited <= 40 + 2 * tick + 10);
    const auto t0 = osal::now_ms();
    osal::sleep_ms(1);                            // > 0 ms: luôn ngủ ít nhất tới tick kế tiếp
    osal::sleep_ms(1);
    CHECK(osal::now_ms() - t0 >= (tick > 1 ? tick : 1u));
}

TEST(osal_mutex_priority_inheritance_under_sched_fifo) {
#if defined(EP_TEST_HAVE_RT)
    osal::Mutex m;
    const rt::Result r = rt::run_inversion(
        [&](auto signal) {
            m.lock();
            signal();
            rt::hold_work(20);
            m.unlock();
        },
        [&] {
            const bool ok = m.try_lock(300);
            if (ok) m.unlock();
            return ok;
        });
    if (!r.ran) {
        std::printf("    skipped: no SCHED_FIFO permission\n");
        return;
    }
    std::printf("    priority inversion: high-priority waiter got the mutex after %lu ms (holder needs 20 ms CPU, "
                "medium hog 400 ms)\n",
                static_cast<unsigned long>(r.waited_ms));
    CHECK(r.grabbed);
    CHECK(r.waited_ms < 150);   // không có PI: bị chặn tới khi M quay xong (400 ms) -> hết hạn 300 ms
#else
    std::printf("    skipped: needs Linux + POSIX OSAL port\n");
#endif
}

TEST(osal_thread_cpu_affinity) {
    const std::uint32_t n = osal::cpu_count();
    CHECK(n >= 1u);
    CHECK(osal::cpu_mask_valid(0) && osal::cpu_mask_valid(1u));
    // Lõi không tồn tại: từ chối, không tạo thread
    if (n < 32) {
        osal::Thread bad;
        int ran = 0;
        const std::size_t threads_before = osal::thread_count();
        const core::Status st = bad.start({"bad", osal::Priority::Normal, 2048, nullptr, 1u << n},
                                          [](void* p) { ++*static_cast<int*>(p); }, &ran);
        CHECK(st == core::Status::InvalidArg);
        CHECK_EQ(osal::thread_count(), threads_before);   // không tạo / không đăng ký thread
        bad.join();
        CHECK_EQ(ran, 0);
    }
    // Mask hợp lệ: thread chạy (có ghim thật hay không tùy port; Linux kiểm tra lõi thực tế bên dưới)
    struct Probe {
        std::atomic<int> cpu{-1};
        std::atomic<bool> ran{false};
    } probe;
    std::uint32_t target_cpu = 0;
#if defined(__linux__) && !defined(__QNX__) && (defined(EP_POSIX_PTHREAD_MUTEX) || defined(EP_SIM_FREERTOS_SMP))
    {   // chọn một lõi được phép (cgroup có thể giới hạn) – lõi cuối cùng còn được phép
        cpu_set_t allowed;
        CPU_ZERO(&allowed);
        sched_getaffinity(0, sizeof(allowed), &allowed);
        for (std::uint32_t i = 0; i < n && i < 32; ++i) {
            if (CPU_ISSET(i, &allowed)) target_cpu = i;
        }
    }
#endif
    osal::Thread t;
    CHECK(core::is_ok(t.start({"pinned", osal::Priority::Normal, 2048, nullptr, 1u << target_cpu},
                              [](void* p) {
                                  auto* pr = static_cast<Probe*>(p);
#if defined(__linux__) && !defined(__QNX__) && (defined(EP_POSIX_PTHREAD_MUTEX) || defined(EP_SIM_FREERTOS_SMP))
                                  // Tất định: mask affinity THẬT của thread phải đúng một lõi (không dựa vào việc
                                  // thread tình cờ chạy ở đâu), rồi kiểm tra lõi đang chạy.
                                  cpu_set_t mine;
                                  CPU_ZERO(&mine);
                                  pthread_getaffinity_np(pthread_self(), sizeof(mine), &mine);
                                  int only = -1;
                                  if (CPU_COUNT(&mine) == 1) {
                                      for (int i = 0; i < CPU_SETSIZE; ++i) {
                                          if (CPU_ISSET(i, &mine)) only = i;
                                      }
                                  }
                                  pr->cpu = only == sched_getcpu() ? only : -3;
#endif
                                  pr->ran = true;
                              },
                              &probe)));
    t.join();
    CHECK(probe.ran.load());
#if defined(__linux__) && !defined(__QNX__) && (defined(EP_POSIX_PTHREAD_MUTEX) || defined(EP_SIM_FREERTOS_SMP))
    std::printf("    thread pinned to cpu %u of %u: ran on cpu %d\n", target_cpu, n, probe.cpu.load());
    CHECK_EQ(probe.cpu.load(), static_cast<int>(target_cpu));
#endif
}

TEST(osal_mutex_kinds) {
    // Hai loại đều là mutex đúng nghĩa trên mọi port
    osal::Mutex normal;
    osal::Mutex pi(osal::MutexKind::PriorityInherit);
    for (osal::Mutex* m : {&normal, &pi}) {
        CHECK(m->try_lock(osal::kNoWait));
        bool other = true;
        std::thread t([&] { other = m->try_lock(osal::kNoWait); });
        t.join();
        CHECK(!other);
        m->unlock();
    }
#if defined(FAKE_UCOS_II_H) && defined(EP_UCOS2_MUTEX_PIP_COUNT)
    // uC/OS-II: chỉ mutex PriorityInherit tốn PIP (priority riêng giữ chỗ trong kernel); Normal không tốn;
    // hủy mutex trả PIP về pool.
    const unsigned before = fake_ucos2_mutex_pips();
    {
        osal::Mutex n2;
        CHECK_EQ(fake_ucos2_mutex_pips(), before);
        osal::Mutex p2(osal::MutexKind::PriorityInherit);
        const unsigned during = fake_ucos2_mutex_pips();
        std::printf("    uC/OS-II PIP: %u -> %u of %u (Normal mutexes take none)\n", before, during,
                    static_cast<unsigned>(EP_UCOS2_MUTEX_PIP_COUNT));
        CHECK_EQ(during, before + 1);   // PIP được thu hồi khi mutex bị hủy -> pool không cạn dần
    }
    CHECK_EQ(fake_ucos2_mutex_pips(), before);
#endif
}
