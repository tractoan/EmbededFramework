// Giả lập uC/OS-III trên pthread. Kiểm tra thêm các lỗi dùng sai mà kernel thật sẽ gây hỏng bộ nhớ:
//  - object dùng trước khi Create / sau khi Del (Type sai) -> abort
//  - task return -> abort; Suspend(self) chỉ thoát khi task bị Del (sau đó treo vĩnh viễn)
//  - TCB bị tái sử dụng trong khi task cũ chưa bị Del -> abort
#include <chrono>
#include <cstdint>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <thread>

#include "osal/memory.hpp"   // giả lập trên host: miễn kiểm tra heap cho cấp phát nội bộ của kernel giả

extern "C" {
#include "os.h"
}

namespace {
constexpr uint32_t kSem = 0x53454D20u, kMutex = 0x4D555458u;
std::recursive_mutex g_kernel;
std::condition_variable_any g_cv;
struct Task {
    bool deleted = false;
};
std::map<OS_TCB*, Task*> g_tasks;   // TCB của người dùng -> khối điều khiển giả lập
thread_local Task* t_task = nullptr;
thread_local char t_self;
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
bool wait(std::unique_lock<std::recursive_mutex>& lk, OS_TICK timeout, Pred pred) {
    if (timeout == 0) {
        g_cv.wait(lk, pred);
        return true;
    }
    return g_cv.wait_until(lk, tick_deadline(timeout), pred);
}
void require(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAKE uC/OS-III: %s\n", what);
        std::abort();
    }
}
}  // namespace

extern "C" {
const CPU_INT32U OSCfg_TickRate_Hz = EP_SIM_TICK_HZ;

void CPU_Init(void) {}
CPU_SR CPU_SR_Save(void) {
    g_kernel.lock();
    return 0;
}
void CPU_SR_Restore(CPU_SR) { g_kernel.unlock(); }
void OSInit(OS_ERR* e) { *e = OS_ERR_NONE; }
void OSStart(OS_ERR* e) { *e = OS_ERR_NONE; }

void OSSemCreate(OS_SEM* s, CPU_CHAR*, OS_SEM_CTR cnt, OS_ERR* e) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    s->Ctr  = cnt;
    s->Type = kSem;
    *e      = OS_ERR_NONE;
}
OS_SEM_CTR OSSemPend(OS_SEM* s, OS_TICK timeout, OS_OPT opt, CPU_TS*, OS_ERR* e) {
    std::unique_lock<std::recursive_mutex> lk(g_kernel);
    require(s->Type == kSem, "pend on invalid semaphore");
    if (opt & OS_OPT_PEND_NON_BLOCKING) {
        if (s->Ctr == 0) {
            *e = OS_ERR_PEND_WOULD_BLOCK;
            return 0;
        }
    } else if (!wait(lk, timeout, [s] { return s->Ctr > 0; })) {
        *e = OS_ERR_TIMEOUT;
        return 0;
    }
    *e = OS_ERR_NONE;
    return --s->Ctr;
}
OS_SEM_CTR OSSemPost(OS_SEM* s, OS_OPT, OS_ERR* e) {
    OS_SEM_CTR c;
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        require(s->Type == kSem, "post on invalid semaphore");
        c = ++s->Ctr;
    }
    g_cv.notify_all();
    *e = OS_ERR_NONE;
    return c;
}
OS_OBJ_QTY OSSemDel(OS_SEM* s, OS_OPT, OS_ERR* e) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    require(s->Type == kSem, "delete invalid semaphore");
    s->Type = 0;
    *e      = OS_ERR_NONE;
    return 0;
}

void OSMutexCreate(OS_MUTEX* m, CPU_CHAR*, OS_ERR* e) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    m->OwnerTCBPtr = nullptr;
    m->Nesting     = 0;
    m->Type        = kMutex;
    *e             = OS_ERR_NONE;
}
void OSMutexPend(OS_MUTEX* m, OS_TICK timeout, OS_OPT opt, CPU_TS*, OS_ERR* e) {
    std::unique_lock<std::recursive_mutex> lk(g_kernel);
    require(m->Type == kMutex, "pend on invalid mutex");
    if (m->OwnerTCBPtr == &t_self) {   // uC/OS-III: chủ sở hữu pend lại -> lồng nhau
        ++m->Nesting;
        *e = OS_ERR_MUTEX_OWNER;
        return;
    }
    if (opt & OS_OPT_PEND_NON_BLOCKING) {
        if (m->OwnerTCBPtr != nullptr) {
            *e = OS_ERR_PEND_WOULD_BLOCK;
            return;
        }
    } else if (!wait(lk, timeout, [m] { return m->OwnerTCBPtr == nullptr; })) {
        *e = OS_ERR_TIMEOUT;
        return;
    }
    m->OwnerTCBPtr = &t_self;
    m->Nesting     = 1;
    *e             = OS_ERR_NONE;
}
void OSMutexPost(OS_MUTEX* m, OS_OPT, OS_ERR* e) {
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        require(m->Type == kMutex, "post on invalid mutex");
        if (m->OwnerTCBPtr != &t_self) {
            *e = OS_ERR_MUTEX_NOT_OWNER;
            return;
        }
        if (--m->Nesting == 0) m->OwnerTCBPtr = nullptr;
    }
    g_cv.notify_all();
    *e = OS_ERR_NONE;
}
OS_OBJ_QTY OSMutexDel(OS_MUTEX* m, OS_OPT, OS_ERR* e) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    require(m->Type == kMutex, "delete invalid mutex");
    m->Type = 0;
    *e      = OS_ERR_NONE;
    return 0;
}

void OSTaskCreate(OS_TCB* tcb, CPU_CHAR* name, OS_TASK_PTR task, void* arg, OS_PRIO prio, CPU_STK* stk,
                  CPU_STK_SIZE limit, CPU_STK_SIZE size, OS_MSG_QTY, OS_TICK, void*, OS_OPT, OS_ERR* e) {
    osal::detail::HostAllocationExemption fake_kernel_internal;
    require(stk != nullptr && size > 0 && limit < size && name != nullptr, "bad task parameters");
    if (prio == 0 || prio >= OS_CFG_PRIO_MAX - 1u) {
        *e = OS_ERR_PRIO_INVALID;
        return;
    }
    auto* t = new Task;
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        require(g_tasks.find(tcb) == g_tasks.end(), "TCB reused while previous task still exists");
        g_tasks[tcb] = t;
        tcb->impl    = t;
        tcb->Prio    = prio;
    }
    std::thread([task, arg, t] {
        t_task = t;
        task(arg);
        require(false, "task returned (illegal)");
    }).detach();
    *e = OS_ERR_NONE;
}
void OSTaskDel(OS_TCB* tcb, OS_ERR* e) {
    {
        std::lock_guard<std::recursive_mutex> lk(g_kernel);
        auto it = g_tasks.find(tcb);
        require(it != g_tasks.end(), "delete unknown task");
        it->second->deleted = true;
        g_tasks.erase(it);
    }
    g_cv.notify_all();
    *e = OS_ERR_NONE;
}
void OSTaskSuspend(OS_TCB* tcb, OS_ERR* e) {
    require(tcb == nullptr && t_task != nullptr, "only self-suspend is simulated");
    std::unique_lock<std::recursive_mutex> lk(g_kernel);
    Task* self = t_task;
    g_cv.wait(lk, [self] { return self->deleted; });
    lk.unlock();
    *e = OS_ERR_NONE;
    for (;;) std::this_thread::sleep_for(std::chrono::hours(1));   // đã bị xóa: không chạy tiếp
}

OS_TICK OSTimeGet(OS_ERR* e) {
    *e = OS_ERR_NONE;
    return static_cast<OS_TICK>(tick_now());
}
void OSTimeDly(OS_TICK dly, OS_OPT, OS_ERR* e) {
    std::this_thread::sleep_until(tick_deadline(dly));
    *e = OS_ERR_NONE;
}
void OSSchedRoundRobinYield(OS_ERR* e) {
    std::this_thread::yield();
    *e = OS_ERR_NONE;
}
unsigned fake_ucos3_live_tasks(void) {
    std::lock_guard<std::recursive_mutex> lk(g_kernel);
    return static_cast<unsigned>(g_tasks.size());
}
}
