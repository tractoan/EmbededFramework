/* QNX-shim: ThreadCtl(_NTO_TCTL_RUNMASK) – mask lõi cho thread gọi (port POSIX dùng để ghim CPU). */
#pragma once
#define _NTO_TCTL_RUNMASK 4
#ifdef __cplusplus
extern "C" {
#endif
int ThreadCtl(int cmd, void* data);
#ifdef __cplusplus
}
#endif
