/* Giả lập tối thiểu API uC/OS-III V3.0x + uC/CPU trên pthread – CHỈ để kiểm tra logic port OSAL trên host. */
#ifndef FAKE_OS_H
#define FAKE_OS_H
#include <stdint.h>

typedef uint8_t CPU_BOOLEAN;
typedef char CPU_CHAR;
typedef uint32_t CPU_INT32U;
typedef uint32_t CPU_STK;
typedef uint32_t CPU_STK_SIZE;
typedef uint32_t CPU_SR;
typedef uint32_t CPU_TS;
typedef uint32_t OS_ERR;
typedef uint32_t OS_TICK;
typedef uint8_t OS_PRIO;
typedef uint32_t OS_SEM_CTR;
typedef uint16_t OS_OPT;
typedef uint16_t OS_MSG_QTY;
typedef uint16_t OS_OBJ_QTY;
typedef void (*OS_TASK_PTR)(void* p_arg);

/* os_cfg.h */
#define OS_CFG_PRIO_MAX 64u
#define OS_CFG_MUTEX_DEL_EN 1u
#define OS_CFG_SEM_DEL_EN 1u
#define OS_CFG_SCHED_ROUND_ROBIN_EN 1u
#define OS_CFG_STAT_TASK_EN 0u

#define OS_ERR_NONE 0u
#define OS_ERR_MUTEX_OWNER 22004u
#define OS_ERR_MUTEX_NOT_OWNER 22003u
#define OS_ERR_PEND_WOULD_BLOCK 25202u
#define OS_ERR_TIMEOUT 29401u
#define OS_ERR_PRIO_INVALID 25102u
#define OS_ERR_TASK_DEL_INVALID 28403u

#define OS_OPT_PEND_BLOCKING 0x0000u
#define OS_OPT_PEND_NON_BLOCKING 0x8000u
#define OS_OPT_POST_1 0x0000u
#define OS_OPT_POST_NONE 0x0000u
#define OS_OPT_DEL_ALWAYS 0x0001u
#define OS_OPT_TASK_STK_CHK 0x0001u
#define OS_OPT_TASK_STK_CLR 0x0002u
#define OS_OPT_TIME_DLY 0x0000u

typedef struct os_sem {
    OS_SEM_CTR Ctr;
    uint32_t Type;   /* 'SEM ' khi hợp lệ */
} OS_SEM;

typedef struct os_mutex {
    void* OwnerTCBPtr;   /* định danh thread sở hữu */
    uint32_t Nesting;
    uint32_t Type;
} OS_MUTEX;

typedef struct os_tcb {
    void* impl;   /* khối điều khiển của bản giả lập */
    OS_PRIO Prio;
} OS_TCB;

#ifndef EP_SIM_TICK_HZ
#define EP_SIM_TICK_HZ 1000u   /* tần số tick giả lập (CMake: -DEP_SIM_TICK_HZ=100) */
#endif
extern const CPU_INT32U OSCfg_TickRate_Hz;

void CPU_Init(void);
CPU_SR CPU_SR_Save(void);
void CPU_SR_Restore(CPU_SR sr);
void OSInit(OS_ERR* p_err);
void OSStart(OS_ERR* p_err);

void OSSemCreate(OS_SEM* p_sem, CPU_CHAR* p_name, OS_SEM_CTR cnt, OS_ERR* p_err);
OS_SEM_CTR OSSemPend(OS_SEM* p_sem, OS_TICK timeout, OS_OPT opt, CPU_TS* p_ts, OS_ERR* p_err);
OS_SEM_CTR OSSemPost(OS_SEM* p_sem, OS_OPT opt, OS_ERR* p_err);
OS_OBJ_QTY OSSemDel(OS_SEM* p_sem, OS_OPT opt, OS_ERR* p_err);

void OSMutexCreate(OS_MUTEX* p_mutex, CPU_CHAR* p_name, OS_ERR* p_err);
void OSMutexPend(OS_MUTEX* p_mutex, OS_TICK timeout, OS_OPT opt, CPU_TS* p_ts, OS_ERR* p_err);
void OSMutexPost(OS_MUTEX* p_mutex, OS_OPT opt, OS_ERR* p_err);
OS_OBJ_QTY OSMutexDel(OS_MUTEX* p_mutex, OS_OPT opt, OS_ERR* p_err);

void OSTaskCreate(OS_TCB* p_tcb, CPU_CHAR* p_name, OS_TASK_PTR p_task, void* p_arg, OS_PRIO prio, CPU_STK* p_stk_base,
                  CPU_STK_SIZE stk_limit, CPU_STK_SIZE stk_size, OS_MSG_QTY q_size, OS_TICK time_quanta, void* p_ext,
                  OS_OPT opt, OS_ERR* p_err);
void OSTaskDel(OS_TCB* p_tcb, OS_ERR* p_err);
void OSTaskSuspend(OS_TCB* p_tcb, OS_ERR* p_err);

OS_TICK OSTimeGet(OS_ERR* p_err);
void OSTimeDly(OS_TICK dly, OS_OPT opt, OS_ERR* p_err);
void OSSchedRoundRobinYield(OS_ERR* p_err);

/* test hook */
unsigned fake_ucos3_live_tasks(void);
#endif
