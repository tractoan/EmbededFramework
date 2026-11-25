// Port OSAL cho FreeRTOS – chỉ dùng API cấp phát TĨNH (configSUPPORT_STATIC_ALLOCATION = 1,
// có thể đặt configSUPPORT_DYNAMIC_ALLOCATION = 0 và bỏ heap_x.c khỏi build).
#include "osal/detail/ticks.hpp"
#include "osal/memory.hpp"
#include "osal/osal.hpp"

// FreeRTOS SMP (V11+): ghim task theo cpu_mask khi bật configUSE_CORE_AFFINITY; lõi đơn: mask chỉ chứa lõi 0.
#if defined(configNUMBER_OF_CORES) && (configNUMBER_OF_CORES > 1) && defined(configUSE_CORE_AFFINITY) && \
    (configUSE_CORE_AFFINITY == 1)
#define EP_FREERTOS_SMP_AFFINITY 1
#define EP_FREERTOS_CORES configNUMBER_OF_CORES
#else
#define EP_FREERTOS_SMP_AFFINITY 0
#define EP_FREERTOS_CORES 1
#endif

namespace osal {

namespace {
// KHÔNG dùng pdMS_TO_TICKS: nó làm tròn xuống -> 1 ms = 0 tick ở tick < 1000 Hz (xem osal/detail/ticks.hpp).
TickType_t to_ticks(std::uint32_t ms) {
    if (ms == kWaitForever) return portMAX_DELAY;
    const std::uint64_t t = detail::ms_to_ticks_ceil(ms, configTICK_RATE_HZ);
    return t >= static_cast<std::uint64_t>(portMAX_DELAY) ? static_cast<TickType_t>(portMAX_DELAY - 1u)
                                                          : static_cast<TickType_t>(t);
}

// Mức logic 0..15 -> tskIDLE_PRIORITY..configMAX_PRIORITIES-1, tuyến tính (số lớn = ưu tiên cao).
UBaseType_t to_native(Priority p) {
    constexpr UBaseType_t span = (configMAX_PRIORITIES - 1u) - tskIDLE_PRIORITY;
    return tskIDLE_PRIORITY + (span * p.level() + Priority::kMax / 2u) / Priority::kMax;
}
}  // namespace

// ----------------------------------------------------------------- Mutex
Mutex::Mutex(MutexKind) { h_.handle = xSemaphoreCreateMutexStatic(&h_.storage); }   // mutex FreeRTOS luôn kế thừa priority
Mutex::~Mutex() { vSemaphoreDelete(h_.handle); }
void Mutex::lock() { xSemaphoreTake(h_.handle, portMAX_DELAY); }
bool Mutex::try_lock(std::uint32_t timeout_ms) { return xSemaphoreTake(h_.handle, to_ticks(timeout_ms)) == pdTRUE; }
void Mutex::unlock() { xSemaphoreGive(h_.handle); }

// ------------------------------------------------------------- Semaphore
Semaphore::Semaphore(std::uint32_t initial, std::uint32_t max) {
    h_.handle = xSemaphoreCreateCountingStatic(max, initial, &h_.storage);
}
Semaphore::~Semaphore() { vSemaphoreDelete(h_.handle); }
bool Semaphore::take(std::uint32_t timeout_ms) { return xSemaphoreTake(h_.handle, to_ticks(timeout_ms)) == pdTRUE; }
void Semaphore::give() { xSemaphoreGive(h_.handle); }
void Semaphore::give_from_isr() {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(h_.handle, &woken);
    portYIELD_FROM_ISR(woken);
}

// ---------------------------------------------------------------- Thread
Thread::~Thread() { join(); }

core::Status Thread::start(const ThreadConfig& cfg, Entry entry, void* arg) {
    if (started_ || entry == nullptr || !cpu_mask_valid(cfg.cpu_mask)) return core::Status::InvalidArg;
    entry_  = entry;
    arg_    = arg;
    h_.done = xSemaphoreCreateBinaryStatic(&h_.done_storage);

    // Không bao giờ dùng heap FreeRTOS: stack do người gọi cấp, hoặc lấy từ vùng stack tĩnh (chỉ khi khởi động).
    const bool pooled = cfg.stack_mem == nullptr;
    void* stack       = pooled ? allocate_stack(cfg.stack_bytes) : cfg.stack_mem;
    if (stack == nullptr) return core::Status::NoMemory;
    const auto depth = static_cast<configSTACK_DEPTH_TYPE>(cfg.stack_bytes / sizeof(StackType_t));
#if EP_FREERTOS_SMP_AFFINITY
    h_.handle = xTaskCreateStaticAffinitySet(&Thread::trampoline, cfg.name, depth, this, to_native(cfg.priority),
                                             static_cast<StackType_t*>(stack), &h_.tcb,
                                             cfg.cpu_mask != 0 ? static_cast<UBaseType_t>(cfg.cpu_mask) : tskNO_AFFINITY);
#else
    h_.handle = xTaskCreateStatic(&Thread::trampoline, cfg.name, depth, this, to_native(cfg.priority),
                                  static_cast<StackType_t*>(stack), &h_.tcb);
#endif
    if (h_.handle == nullptr) return core::Status::Error;
    started_ = true;
    detail::register_thread(this, ThreadInfo{cfg.name ? cfg.name : "ep", cfg.priority, cfg.stack_bytes, pooled, cfg.cpu_mask});
    return core::Status::Ok;
}

void Thread::join() {
    if (!started_) return;
    xSemaphoreTake(h_.done, portMAX_DELAY);
    detail::unregister_thread(this);
    started_ = false;
}

void Thread::trampoline(void* self) {
    auto* t = static_cast<Thread*>(self);
    t->entry_(t->arg_);
    xSemaphoreGive(t->h_.done);
    vTaskDelete(nullptr);
}

// ------------------------------------------------------------------ Time
std::uint64_t now_ms() {
    // Lưu ý: TickType_t 32-bit sẽ tràn sau ~49 ngày @1kHz; dùng hook tick để mở rộng nếu cần.
    // Không dùng portTICK_PERIOD_MS (số nguyên): = 0 khi tick > 1 kHz, sai khi 1000 không chia hết cho tần số tick.
    return detail::ticks_to_ms(xTaskGetTickCount(), configTICK_RATE_HZ);
}
void sleep_ms(std::uint32_t ms) {
    if (ms == 0) {
        taskYIELD();
        return;
    }
    vTaskDelay(to_ticks(ms));
}
std::uint32_t tick_ms() { return detail::tick_period_ms(configTICK_RATE_HZ); }
std::uint32_t cpu_count() { return static_cast<std::uint32_t>(EP_FREERTOS_CORES); }
void yield() { taskYIELD(); }

// ------------------------------------------------------- CriticalSection
CriticalSection::CriticalSection() { taskENTER_CRITICAL(); }
CriticalSection::~CriticalSection() { taskEXIT_CRITICAL(); }

}  // namespace osal
