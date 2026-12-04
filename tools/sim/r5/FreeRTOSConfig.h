/* Stub FreeRTOSConfig.h cho kiểm tra biên dịch (tương tự cấu hình BSP Vitis cho R5) */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H
#include "xparameters.h"
#define configUSE_PREEMPTION 1
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configTICK_RATE_HZ 1000
#define configMAX_PRIORITIES 16
#define configMINIMAL_STACK_SIZE 200
#define configTOTAL_HEAP_SIZE (64 * 1024)   /* chỉ lwIP (EP_ZYNQMP_R5_NET) dùng: thread, semaphore, mbox */
#define configMAX_TASK_NAME_LEN 10
#define configUSE_16_BIT_TICKS 0
#define configIDLE_SHOULD_YIELD 1
#define configUSE_MUTEXES 1
#define configUSE_RECURSIVE_MUTEXES 1
#define configUSE_COUNTING_SEMAPHORES 1
#define configQUEUE_REGISTRY_SIZE 0
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_MALLOC_FAILED_HOOK 1
#define configSUPPORT_STATIC_ALLOCATION 1
#define configSUPPORT_DYNAMIC_ALLOCATION 1   /* framework chỉ cấp phát tĩnh; lwIP (sys_arch) cần heap_4 */
#define configUSE_TIMERS 1
#define configTIMER_TASK_PRIORITY (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH 10
#define configTIMER_TASK_STACK_DEPTH (configMINIMAL_STACK_SIZE * 2)
#define configUSE_TASK_FPU_SUPPORT 2
#define configINTERRUPT_CONTROLLER_BASE_ADDRESS 0xF9000000
#define configINTERRUPT_CONTROLLER_DEVICE_ID XPAR_SCUGIC_SINGLE_DEVICE_ID
#define configTIMER_ID XPAR_XTTCPS_0_DEVICE_ID
#define configTIMER_BASEADDR XPAR_XTTCPS_0_BASEADDR
#define configTIMER_INTERRUPT_ID XPAR_XTTCPS_0_INTR
#define configTASK_RETURN_ADDRESS NULL
#define configINTERRUPT_CONTROLLER_CPU_INTERFACE_OFFSET 0x1000
#define configUNIQUE_INTERRUPT_PRIORITIES 32
#define configMAX_API_CALL_INTERRUPT_PRIORITY 18
#define configSETUP_TICK_INTERRUPT() FreeRTOS_SetupTickInterrupt()
#define configCLEAR_TICK_INTERRUPT() FreeRTOS_ClearTickInterrupt()
void FreeRTOS_SetupTickInterrupt(void);
void FreeRTOS_ClearTickInterrupt(void);
#define INCLUDE_vTaskDelay 1
#define INCLUDE_vTaskDelayUntil 1
#define INCLUDE_vTaskDelete 1
#define INCLUDE_xTaskGetSchedulerState 1
#define INCLUDE_xTaskGetCurrentTaskHandle 1
#define INCLUDE_uxTaskPriorityGet 1
#define INCLUDE_vTaskPrioritySet 1
#define INCLUDE_vTaskSuspend 1
#define INCLUDE_xSemaphoreGetMutexHolder 1
#define configASSERT(x) if ((x) == 0) { for (;;) {} }
#endif
