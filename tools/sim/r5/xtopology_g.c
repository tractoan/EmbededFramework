/* Stub xtopology_g.c (BSP Vitis sinh): danh sách MAC mà lwIP biết – GEM3 của PS, ngắt qua GIC. */
#include "netif/xtopology.h"
#include "xparameters.h"
#include "xparameters_ps.h"

struct xtopology_t xtopology[] = {
    {
        XPAR_XEMACPS_0_BASEADDR,
        xemac_type_emacps,
        0x0,
        0x0,
        0xF9020000,
        XPAR_XEMACPS_0_INTR,
    },
};

int xtopology_n_emacs = 1;
