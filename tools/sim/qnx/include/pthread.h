/* QNX-shim: pthread.h của glibc + API riêng QNX dùng bởi port POSIX của OSAL. */
#pragma once
#include_next <pthread.h>
#ifdef __cplusplus
extern "C" {
#endif
int pthread_mutex_timedlock_monotonic(pthread_mutex_t* m, const struct timespec* abstime);
#ifdef __cplusplus
}
#endif
