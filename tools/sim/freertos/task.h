#ifndef FAKE_FREERTOS_TASK_H
#define FAKE_FREERTOS_TASK_H
#include "FreeRTOS.h"
#ifdef __cplusplus
extern "C" {
#endif
TaskHandle_t xTaskCreateStatic(TaskFunction_t fn, const char* name, configSTACK_DEPTH_TYPE depth, void* arg,
                               UBaseType_t prio, StackType_t* stack, StaticTask_t* tcb);
#if defined(EP_SIM_FREERTOS_SMP)
TaskHandle_t xTaskCreateStaticAffinitySet(TaskFunction_t fn, const char* name, configSTACK_DEPTH_TYPE depth, void* arg,
                                          UBaseType_t prio, StackType_t* stack, StaticTask_t* tcb, UBaseType_t mask);
#endif
void vTaskDelete(TaskHandle_t t);
void vTaskDelay(TickType_t ticks);
TickType_t xTaskGetTickCount(void);
#ifdef __cplusplus
}
#endif
#endif
