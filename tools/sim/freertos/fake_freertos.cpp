// Kernel FreeRTOS GIẢ LẬP trên pthread – CHỈ để kiểm tra logic port OSAL freertos trên host (ms -> tick,
// không chờ / chờ mãi, semaphore đếm có trần, join qua semaphore "done", vùng găng lồng nhau).
// Không có priority / preemption thật. Tick: EP_SIM_TICK_HZ.
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#if defined(EP_SIM_FREERTOS_SMP)
#include <pthread.h>
#include <sched.h>
#endif
#include <thread>

#include "FreeRTOS.h"
#include "osal/memory.hpp"   // giả lập trên host: miễn kiểm tra heap cho cấp phát nội bộ của kernel giả
#include "semphr.h"
#include "task.h"

namespace {
std::mutex g_kernel;
std::condition_variable g_cv;
std::recursive_mutex g_critical;
const auto g_epoch = std::chrono::steady_clock::now();

std::uint64_t tick_now() {
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - g_epoch);
    return static_cast<std::uint64_t>(us.count()) * EP_SIM_TICK_HZ / 1000000u;
}
std::chrono::steady_clock::time_point tick_deadline(std::uint64_t ticks) {
    return g_epoch + std::chrono::microseconds((tick_now() + ticks) * 1000000u / EP_SIM_TICK_HZ);
}
SemaphoreHandle_t init(StaticSemaphore_t* b, std::uint32_t initial, std::uint32_t max, int mutex) {
    b->count    = initial;
    b->max      = max;
    b->is_mutex = mutex;
    return b;
}
}  // namespace

extern "C" {
SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t* b) { return init(b, 1, 1, 1); }
SemaphoreHandle_t xSemaphoreCreateBinaryStatic(StaticSemaphore_t* b) { return init(b, 0, 1, 0); }
SemaphoreHandle_t xSemaphoreCreateCountingStatic(UBaseType_t max, UBaseType_t initial, StaticSemaphore_t* b) {
    return init(b, static_cast<std::uint32_t>(initial), static_cast<std::uint32_t>(max), 0);
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t ticks) {
    std::unique_lock<std::mutex> lk(g_kernel);
    auto ready = [s] { return s->count > 0; };
    if (ticks == 0) {
        if (!ready()) return pdFALSE;
    } else if (ticks == portMAX_DELAY) {
        g_cv.wait(lk, ready);
    } else if (!g_cv.wait_until(lk, tick_deadline(ticks), ready)) {
        return pdFALSE;
    }
    --s->count;
    return pdTRUE;
}

BaseType_t xSemaphoreGive(SemaphoreHandle_t s) {
    {
        std::lock_guard<std::mutex> lk(g_kernel);
        if (s->count >= s->max) return pdFALSE;
        ++s->count;
    }
    g_cv.notify_all();
    return pdTRUE;
}

BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t s, BaseType_t* woken) {
    if (woken != nullptr) *woken = pdFALSE;
    return xSemaphoreGive(s);
}

void vSemaphoreDelete(SemaphoreHandle_t) {}

TaskHandle_t xTaskCreateStatic(TaskFunction_t fn, const char*, configSTACK_DEPTH_TYPE, void* arg, UBaseType_t,
                               StackType_t* stack, StaticTask_t* tcb) {
    if (fn == nullptr || stack == nullptr || tcb == nullptr) return nullptr;
    osal::detail::HostAllocationExemption fake_kernel_internal;   // FreeRTOS thật: stack + TCB tĩnh
    tcb->created = 1;
    std::thread([fn, arg] { fn(arg); }).detach();
    return tcb;
}

#if defined(EP_SIM_FREERTOS_SMP)
TaskHandle_t xTaskCreateStaticAffinitySet(TaskFunction_t fn, const char*, configSTACK_DEPTH_TYPE, void* arg,
                                          UBaseType_t, StackType_t* stack, StaticTask_t* tcb, UBaseType_t mask) {
    if (fn == nullptr || stack == nullptr || tcb == nullptr) return nullptr;
    osal::detail::HostAllocationExemption fake_kernel_internal;
    tcb->created = 1;
    std::thread([fn, arg, mask] {
        if (mask != tskNO_AFFINITY) {   // lõi i của "MCU" = CPU i của host
            cpu_set_t set;
            CPU_ZERO(&set);
            for (unsigned i = 0; i < 32; ++i) {
                if ((mask >> i) & 1u) CPU_SET(i, &set);
            }
            pthread_setaffinity_np(pthread_self(), sizeof(set), &set);
        }
        fn(arg);
    }).detach();
    return tcb;
}
#endif

// vTaskDelete(NULL) ở cuối trampoline: thread giả kết thúc khi hàm task trả về.
void vTaskDelete(TaskHandle_t) {}

void vTaskDelay(TickType_t ticks) {
    if (ticks == 0) {
        std::this_thread::yield();   // FreeRTOS: vTaskDelay(0) chỉ nhường task cùng priority
        return;
    }
    std::this_thread::sleep_until(tick_deadline(ticks));
}

TickType_t xTaskGetTickCount(void) { return static_cast<TickType_t>(tick_now()); }

void fake_rtos_enter_critical(void) { g_critical.lock(); }
void fake_rtos_exit_critical(void) { g_critical.unlock(); }
void fake_rtos_yield(void) { std::this_thread::yield(); }
}
