/* Giả lập tối thiểu API FreeRTOS (V10/V11) trên pthread – CHỈ để chạy port OSAL freertos trên host.
 * Chỉ có đúng những gì platform/osal/ports/freertos dùng. Không có priority thật, không preemption theo priority;
 * tick giả lập EP_SIM_TICK_HZ (mặc định 1000): chờ N tick kết thúc ở ranh giới tick như kernel thật.
 * pdMS_TO_TICKS giữ ĐÚNG công thức làm tròn xuống của FreeRTOS. */
#ifndef FAKE_FREERTOS_H
#define FAKE_FREERTOS_H
#include <stddef.h>
#include <stdint.h>

#ifndef EP_SIM_TICK_HZ
#define EP_SIM_TICK_HZ 1000u   /* CMake: -DEP_SIM_TICK_HZ=100 */
#endif

typedef long BaseType_t;
typedef unsigned long UBaseType_t;
typedef uint32_t TickType_t;
typedef uint32_t StackType_t;

#define configTICK_RATE_HZ ((TickType_t)EP_SIM_TICK_HZ)
/* FreeRTOS SMP (V11): -DEP_SIM_CORES=N (N > 1) bật configNUMBER_OF_CORES + configUSE_CORE_AFFINITY;
 * xTaskCreateStaticAffinitySet ghim thread giả lập vào các lõi thật của host. */
#if defined(EP_SIM_CORES) && (EP_SIM_CORES > 1)
#define configNUMBER_OF_CORES EP_SIM_CORES
#define configUSE_CORE_AFFINITY 1
#define tskNO_AFFINITY ((UBaseType_t)-1)
#define EP_SIM_FREERTOS_SMP 1
#endif
#define configMAX_PRIORITIES 32u
#define configSUPPORT_STATIC_ALLOCATION 1
#define configSUPPORT_DYNAMIC_ALLOCATION 0
#define configSTACK_DEPTH_TYPE uint32_t
#define portMAX_DELAY ((TickType_t)0xFFFFFFFFu)
#define portTICK_PERIOD_MS ((TickType_t)1000u / configTICK_RATE_HZ)
#define pdMS_TO_TICKS(xTimeInMs) ((TickType_t)(((uint64_t)(xTimeInMs) * (uint64_t)configTICK_RATE_HZ) / 1000u))
#define pdTRUE ((BaseType_t)1)
#define pdFALSE ((BaseType_t)0)
#define tskIDLE_PRIORITY ((UBaseType_t)0u)

typedef struct {
    uint32_t count;
    uint32_t max;
    int is_mutex;
} StaticSemaphore_t;
typedef StaticSemaphore_t* SemaphoreHandle_t;

typedef struct {
    int created;
} StaticTask_t;
typedef StaticTask_t* TaskHandle_t;
typedef void (*TaskFunction_t)(void*);

#ifdef __cplusplus
extern "C" {
#endif
void fake_rtos_enter_critical(void);
void fake_rtos_exit_critical(void);
void fake_rtos_yield(void);
#ifdef __cplusplus
}
#endif
#define taskENTER_CRITICAL() fake_rtos_enter_critical()
#define taskEXIT_CRITICAL() fake_rtos_exit_critical()
#define taskYIELD() fake_rtos_yield()
#define portYIELD_FROM_ISR(x) ((void)(x))

#endif
