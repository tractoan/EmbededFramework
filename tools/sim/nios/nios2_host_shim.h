/* Chỉ để BIÊN DỊCH mã Nios II bằng g++ host: thay builtin riêng của nios2 bằng hàm thường. */
#ifndef EP_NIOS2_HOST_SHIM_H
#define EP_NIOS2_HOST_SHIM_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint32_t ep_shim_ldwio(uintptr_t a);
void ep_shim_stwio(uintptr_t a, uint32_t v);
uint32_t ep_shim_rdctl(int r);
void ep_shim_wrctl(int r, uint32_t v);
#ifdef __cplusplus
}
#endif
#define __builtin_ldwio(a) ep_shim_ldwio((uintptr_t)(a))
#define __builtin_stwio(a, v) ep_shim_stwio((uintptr_t)(a), (uint32_t)(v))
#define __builtin_rdctl(r) ep_shim_rdctl(r)
#define __builtin_wrctl(r, v) ep_shim_wrctl((r), (uint32_t)(v))
#endif
