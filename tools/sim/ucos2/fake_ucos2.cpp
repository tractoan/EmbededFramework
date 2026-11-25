// Giả lập uC/OS-II trên pthread: mô phỏng các ngữ nghĩa port OSAL dựa vào:
//  - timeout 0 = chờ mãi, Accept không chặn, Post tăng đếm
//  - priority task duy nhất (OS_ERR_PRIO_EXIST), task không được return (OSTaskDel(SELF))
//  - tick 1 ms
#include <cassert>
#include <chrono>
#include <cstdint>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <set>
#include <thread>

#include "osal/memory.hpp"   // giả lập trên host: miễn kiểm tra heap cho cấp phát nội bộ của kernel giả

extern "C" {
#include "ucos_ii.h"
}

namespace {
std::recursive_mutex g_kernel;
std::condition_variable_any g_cv;
std::set<INT8U> g_prios;
unsigned g_mutex_pips = 0;   // số mutex đã nhận PIP (giữ chỗ priority)
thread_local INT8U t_prio = 0xFE;   // 0xFE = không phải task uC/OS
thread_local char t_self;           // địa chỉ dùng làm định danh thread
const auto g_epoch = std::chrono::steady_clock::now();

// Tick giả lập EP_SIM_TICK_HZ (mặc định 1000): bộ đếm tick tăng theo thời gian thật; chờ N tick kết thúc ở
// ranh giới tick thứ N tính từ tick hiện tại – như kernel thật (có thể sớm hơn N chu kỳ tick tới gần một tick).
std::uint64_t tick_now() {
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - g_epoch);
    return static_cast<std::uint64_t>(us.count()) * EP_SIM_TICK_HZ / 1000000u;
}
std::chrono::steady_clock::time_point tick_deadline(std::uint64_t ticks) {
    return g_epoch + std::chrono::microseconds((tick_now() + ticks) * 1000000u / EP_SIM_TICK_HZ);
}

template <typename Pred>
bool wait(std::unique_lock<std::recursive_mutex>& lk, INT32U timeout, Pred pred) {
    if (timeout == 0) {
        g_cv.wait(lk, pred);
        return true;
    }
    return g_cv.wait_until(lk, tick_deadline(timeout), pred);
}
}  // namespace

extern "C" {
void OSInit(void) {}
void OSStart(void) {}
OS_CPU_SR OS_CPU_SR_Save(void) {
    g_kernel.lock();
    return 0;
}
void OS_CPU_SR_Restore(OS_CPU_SR) { g_kernel.unlock(); }

OS_EVENT* OSSemCreate(INT16U cnt) {
    osal::detail::HostAllocationExemption fake_kernel_internal;   // uC/OS-II thật: bảng event tĩnh
    return new OS_EVENT{1u, cnt, nullptr, OS_PRIO_MUTEX_CEIL_DIS};
}
void OSSemPend(OS_EVENT* ev, INT32U timeout, INT8U* perr) {
    assert(ev && ev->OSEventType == 1u);
    std::unique_lock<std::recursive_mutex> lk(g_kernel);
    if (!wait(lk, timeout, [ev] { return ev->OSEventCnt > 0; })) {
        *perr = OS_ERR_TIMEOUT;
        return;
    }
    --ev->OSEventCnt;
    *perr = OS_ERR_NONE;
}
INT16U OSSemAccept(OS_EVENT* ev) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    const INT16U c = ev->OSEventCnt;
    if (c > 0) --ev->OSEventCnt;
    return c;
}
INT8U OSSemPost(OS_EVENT* ev) {
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        if (ev->OSEventCnt == 0xFFFFu) return 50u;   // OS_ERR_SEM_OVF
        ++ev->OSEventCnt;
    }
    g_cv.notify_all();
    return OS_ERR_NONE;
}
OS_EVENT* OSSemDel(OS_EVENT* ev, INT8U, INT8U* perr) {
    delete ev;
    *perr = OS_ERR_NONE;
    return nullptr;
}

OS_EVENT* OSMutexCreate(INT8U prio, INT8U* perr) {
    if (prio != OS_PRIO_MUTEX_CEIL_DIS) {   // PIP: giữ chỗ priority như kernel thật (không task nào được dùng)
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        if (prio >= OS_LOWEST_PRIO) {
            *perr = 42u;   // OS_ERR_PRIO_INVALID
            return nullptr;
        }
        if (!g_prios.insert(prio).second) {
            *perr = OS_ERR_PRIO_EXIST;
            return nullptr;
        }
        ++g_mutex_pips;
    }
    *perr = OS_ERR_NONE;
    osal::detail::HostAllocationExemption fake_kernel_internal;
    return new OS_EVENT{2u, 1u, nullptr, prio};
}
void OSMutexPend(OS_EVENT* ev, INT32U timeout, INT8U* perr) {
    assert(ev && ev->OSEventType == 2u);
    std::unique_lock<std::recursive_mutex> lk(g_kernel);
    if (!wait(lk, timeout, [ev] { return ev->OSEventCnt == 1u; })) {
        *perr = OS_ERR_TIMEOUT;
        return;
    }
    ev->OSEventCnt = 0;
    ev->owner      = &t_self;
    *perr          = OS_ERR_NONE;
}
BOOLEAN OSMutexAccept(OS_EVENT* ev, INT8U* perr) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    *perr = OS_ERR_NONE;
    if (ev->OSEventCnt != 1u) return OS_FALSE;
    ev->OSEventCnt = 0;
    ev->owner      = &t_self;
    return OS_TRUE;
}
INT8U OSMutexPost(OS_EVENT* ev) {
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        if (ev->owner != &t_self) return OS_ERR_NOT_MUTEX_OWNER;
        ev->owner      = nullptr;
        ev->OSEventCnt = 1u;
    }
    g_cv.notify_all();
    return OS_ERR_NONE;
}
OS_EVENT* OSMutexDel(OS_EVENT* ev, INT8U, INT8U* perr) {
    if (ev != nullptr && ev->pip != OS_PRIO_MUTEX_CEIL_DIS) {   // trả priority PIP cho kernel
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        g_prios.erase(ev->pip);
        --g_mutex_pips;
    }
    delete ev;
    *perr = OS_ERR_NONE;
    return nullptr;
}

INT8U OSTaskCreateExt(void (*task)(void*), void* arg, OS_STK* ptos, INT8U prio, INT16U, OS_STK* pbos, INT32U size,
                      void*, INT16U) {
    osal::detail::HostAllocationExemption fake_kernel_internal;
    if (ptos == nullptr || pbos == nullptr || size == 0 || ptos < pbos) std::abort();   // kiểm tra tham số stack
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        if (prio >= OS_LOWEST_PRIO) return 42u;   // OS_ERR_PRIO_INVALID
        if (!g_prios.insert(prio).second) return OS_ERR_PRIO_EXIST;
    }
    std::thread([task, arg, prio] {
        t_prio = prio;
        task(arg);
        std::fprintf(stderr, "FAKE uC/OS-II: task prio %u returned (illegal)\n", prio);
        std::abort();
    }).detach();
    return OS_ERR_NONE;
}
INT8U OSTaskDel(INT8U prio) {
    if (prio != OS_PRIO_SELF) std::abort();   // port chỉ tự xóa chính nó
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        g_prios.erase(t_prio);
    }
    for (;;) std::this_thread::sleep_for(std::chrono::hours(1));   // task đã bị xóa: không bao giờ chạy tiếp
}
void OSTaskNameSet(INT8U, INT8U* name, INT8U* perr) { *perr = name ? OS_ERR_NONE : 12u; }

INT32U OSTimeGet(void) { return static_cast<INT32U>(tick_now()); }
void OSTimeDly(INT32U ticks) { std::this_thread::sleep_until(tick_deadline(ticks)); }

unsigned fake_ucos2_task_count(void) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    return static_cast<unsigned>(g_prios.size()) - g_mutex_pips;
}
unsigned fake_ucos2_mutex_pips(void) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    return g_mutex_pips;
}
}
