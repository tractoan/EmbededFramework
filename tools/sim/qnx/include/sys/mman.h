#include_next <sys/mman.h>
#ifndef EP_QNX_SHIM_MMAN
#define EP_QNX_SHIM_MMAN
#include <stdint.h>
#define PROT_NOCACHE 0x0800
#ifdef __cplusplus
extern "C" {
#endif
void* mmap_device_memory(void* addr, size_t len, int prot, int flags, uint64_t physical);
int munmap_device_memory(void* addr, size_t len);
#ifdef __cplusplus
}
#endif
#endif
