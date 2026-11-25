/* Giả lập tối thiểu API uC/OS-II V2.9x trên pthread – CHỈ để kiểm tra logic port OSAL trên host. */
#ifndef FAKE_UCOS_II_H
#define FAKE_UCOS_II_H
#include <stdint.h>

typedef uint8_t BOOLEAN;
typedef uint8_t INT8U;
typedef uint16_t INT16U;
typedef uint32_t INT32U;
typedef uint32_t OS_STK;
typedef uint32_t OS_CPU_SR;

#define OS_TRUE 1u
#define OS_FALSE 0u

/* os_cfg.h / os_cpu.h */
#define OS_CRITICAL_METHOD 3u
#ifndef EP_SIM_TICK_HZ
#define EP_SIM_TICK_HZ 1000u   /* tần số tick giả lập (CMake: -DEP_SIM_TICK_HZ=100) */
#endif
#define OS_TICKS_PER_SEC EP_SIM_TICK_HZ
#define OS_LOWEST_PRIO 63u
#define OS_STK_GROWTH 1u
#define OS_MUTEX_EN 1u
#define OS_MUTEX_ACCEPT_EN 1u
#define OS_MUTEX_DEL_EN 1u
#define OS_SEM_DEL_EN 1u
#define OS_TASK_NAME_EN 1u
#define OS_TASK_STAT_EN 0u
#define OS_PRIO_MUTEX_CEIL_DIS 0xFFu

#define OS_ERR_NONE 0u
#define OS_ERR_TIMEOUT 10u
#define OS_ERR_PRIO_EXIST 40u
#define OS_ERR_NOT_MUTEX_OWNER 100u
#define OS_DEL_ALWAYS 1u
#define OS_PRIO_SELF 0xFFu
#define OS_TASK_OPT_STK_CHK 0x0001u
#define OS_TASK_OPT_STK_CLR 0x0002u

typedef struct os_event {
    INT8U OSEventType;   /* 1 = sem, 2 = mutex */
    INT16U OSEventCnt;   /* sem: count; mutex: 1 = rảnh */
    void* owner;         /* mutex: định danh thread sở hữu */
    INT8U pip;           /* mutex: priority PIP đã giữ chỗ (0xFF = không) */
} OS_EVENT;

void OSInit(void);
void OSStart(void);
OS_CPU_SR OS_CPU_SR_Save(void);
/* Macro chuẩn của port uC/OS-II (method 3), như port ARM của Micrium */
#define OS_ENTER_CRITICAL() {cpu_sr = OS_CPU_SR_Save();}
#define OS_EXIT_CRITICAL() {OS_CPU_SR_Restore(cpu_sr);}
void OS_CPU_SR_Restore(OS_CPU_SR sr);

OS_EVENT* OSSemCreate(INT16U cnt);
void OSSemPend(OS_EVENT* pevent, INT32U timeout, INT8U* perr);
INT16U OSSemAccept(OS_EVENT* pevent);
INT8U OSSemPost(OS_EVENT* pevent);
OS_EVENT* OSSemDel(OS_EVENT* pevent, INT8U opt, INT8U* perr);

OS_EVENT* OSMutexCreate(INT8U prio, INT8U* perr);
void OSMutexPend(OS_EVENT* pevent, INT32U timeout, INT8U* perr);
BOOLEAN OSMutexAccept(OS_EVENT* pevent, INT8U* perr);
INT8U OSMutexPost(OS_EVENT* pevent);
OS_EVENT* OSMutexDel(OS_EVENT* pevent, INT8U opt, INT8U* perr);

INT8U OSTaskCreateExt(void (*task)(void* p_arg), void* p_arg, OS_STK* ptos, INT8U prio, INT16U id, OS_STK* pbos,
                      INT32U stk_size, void* pext, INT16U opt);
INT8U OSTaskDel(INT8U prio);
void OSTaskNameSet(INT8U prio, INT8U* pname, INT8U* perr);

INT32U OSTimeGet(void);
void OSTimeDly(INT32U ticks);

/* test hook */
unsigned fake_ucos2_task_count(void);
unsigned fake_ucos2_mutex_pips(void);   /* số mutex đã nhận PIP */
#endif
