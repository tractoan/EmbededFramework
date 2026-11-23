#pragma once
/* shim devctl.h (QNX) – mã hóa lệnh theo cùng quy tắc của QNX */
#include <stddef.h>
#define _POSIX_DEVDIR_NONE 0
#define _POSIX_DEVDIR_TO   0x80000000u
#define _POSIX_DEVDIR_FROM 0x40000000u
#define __DIOF(c, n, d)  ((int)((sizeof(d) << 16) + ((c) << 8) + (n) + _POSIX_DEVDIR_FROM))
#define __DIOT(c, n, d)  ((int)((sizeof(d) << 16) + ((c) << 8) + (n) + _POSIX_DEVDIR_TO))
#define __DIOTF(c, n, d) ((int)((sizeof(d) << 16) + ((c) << 8) + (n) + _POSIX_DEVDIR_TO + _POSIX_DEVDIR_FROM))
#define __DION(c, n)     ((int)(((c) << 8) + (n)))
#define _DCMD_MISC 0x05
#ifdef __cplusplus
extern "C" {
#endif
int devctl(int fd, int dcmd, void* data, size_t nbytes, int* info);
#ifdef __cplusplus
}
#endif
