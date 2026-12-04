#!/usr/bin/env bash
# Tải mã bên thứ ba (repo công khai, commit CỐ ĐỊNH) và dựng BSP tối thiểu cho các target cần SDK vendor:
#   r5     – Xilinx embeddedsw (BSP standalone Cortex-R5, driver gpiops/uartps/iicps/uartlite/canps/emacps, FreeRTOS
#            cho R5, lwIP 2.2.0 + port Xilinx (lwip220, chế độ socket)) + stub xparameters.h / FreeRTOSConfig.h /
#            bspconfig.h / lwipopts.h / xlwipconfig.h / xtopology_g.c (tools/sim/r5) -> <deps>/r5bsp/{include,lib}
#            (lib cần arm-none-eabi-gcc).
#   nios   – BSP Nios II + uC/OS-II công khai (DECA, fpga4fun/deca_graphics), driver I2C Avalon (zephyr hal_altera),
#            driver I2C OpenCores (myriadrf/LimeSDR-USB_GW) -> <deps>/nios/{bsp,bsp_run,oc,avalon}
# Mã bên thứ ba KHÔNG được đưa vào repo (giấy phép của từng nguồn); chỉ tải về lúc build/CI.
#   tools/ci/fetch_deps.sh <deps-dir> [r5] [nios]     (mặc định: cả hai)
set -euo pipefail

DEPS=${1:?usage: fetch_deps.sh <deps-dir> [r5] [nios]}
shift || true
WHAT=${*:-r5 nios}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$DEPS"
DEPS=$(cd "$DEPS" && pwd)

EMBEDDEDSW_REV=97f2baf7f69e9d5f447650110af0d8841e501277
DECA_REV=0d7ca26769807ad0afc21a9643ef1f151b08d802
HAL_ALTERA_REV=4fe4df959d4593ce66e676aeba0b57f546dba0fe
LIMESDR_REV=a2676e2427c09247dcb106fc12a80a600d255f0b

# sparse <url> <rev> <dir> <path>...: tải đúng commit, chỉ các thư mục cần
sparse() {
    local url=$1 rev=$2 dir=$3
    shift 3
    local stamp="$rev $*"   # commit + danh sách thư mục: đổi một trong hai -> tải lại
    if [ -f "$dir/.ep_rev" ] && [ "$(cat "$dir/.ep_rev")" = "$stamp" ]; then return 0; fi
    rm -rf "$dir"
    git init -q "$dir"
    git -C "$dir" remote add origin "$url"
    git -C "$dir" sparse-checkout set "$@"
    for i in 1 2 3 4; do
        git -C "$dir" fetch -q --depth 1 --filter=blob:none origin "$rev" && break
        [ $i = 4 ] && { echo "fetch $url failed" >&2; return 1; }
        sleep $((2 ** i))
    done
    git -C "$dir" checkout -q FETCH_HEAD
    echo "$stamp" > "$dir/.ep_rev"
}

fetch_r5() {
    local E=$DEPS/src/embeddedsw B=$DEPS/r5bsp
    sparse https://github.com/Xilinx/embeddedsw $EMBEDDEDSW_REV "$E" \
        XilinxProcessorIPLib/drivers/gpiops/src XilinxProcessorIPLib/drivers/uartps/src \
        XilinxProcessorIPLib/drivers/iicps/src XilinxProcessorIPLib/drivers/scugic/src \
        XilinxProcessorIPLib/drivers/uartlite/src XilinxProcessorIPLib/drivers/canps/src \
        XilinxProcessorIPLib/drivers/ttcps/src XilinxProcessorIPLib/drivers/emacps/src \
        lib/bsp/standalone/src ThirdParty/bsp/freertos10_xilinx \
        ThirdParty/sw_services/lwip220/src/lwip-2.2.0/src ThirdParty/sw_services/lwip220/src/lwip-2.2.0/contrib/ports/xilinx
    rm -rf "$B" && mkdir -p "$B/include" "$B/lib"
    local SA=$E/lib/bsp/standalone/src RT=$E/ThirdParty/bsp/freertos10_xilinx/src/Source
    cp "$SA"/common/*.h "$SA"/arm/cortexr5/*.h "$SA"/arm/common/*.h "$B/include/" 2>/dev/null || true
    cp "$SA"/arm/common/gcc/*.h "$SA"/arm/cortexr5/gcc/*.h "$B/include/" 2>/dev/null || true
    cp "$SA"/arm/cortexr5/platform/ZynqMP/*.h "$SA"/arm/cortexr5/platform/CortexR5/*.h "$B/include/"   # xparameters_ps.h
    cp "$SA"/arm/cortexr5/platform/CortexR5/xil_mpu_r5.h "$B/include/xil_mpu.h"   # BSP Vitis cài với tên xil_mpu.h
    for d in gpiops uartps iicps scugic ttcps uartlite canps emacps; do cp "$E/XilinxProcessorIPLib/drivers/$d/src/"*.h "$B/include/"; done
    cp "$RT"/include/*.h "$RT"/portable/GCC/ARM_CR5/*.h "$B/include/"
    # lwIP: như BSP Vitis – header lõi + port Xilinx (arch/, netif/) chung một thư mục include
    local LW=$E/ThirdParty/sw_services/lwip220/src/lwip-2.2.0 LX=$E/ThirdParty/sw_services/lwip220/src/lwip-2.2.0/contrib/ports/xilinx
    cp -r "$LW"/src/include/. "$B/include/"
    mkdir -p "$B/include/arch" "$B/include/netif"
    cp "$LX"/include/arch/*.h "$B/include/arch/"
    cp "$LX"/include/netif/*.h "$B/include/netif/"
    cp "$ROOT"/tools/sim/r5/*.h "$B/include/"   # stub cấu hình (thay cho file Vitis sinh ra)
    if ! command -v arm-none-eabi-gcc >/dev/null; then
        echo "r5: arm-none-eabi-gcc not found – headers only (no libxil.a / libfreertos.a)"
        return 0
    fi
    local O=$DEPS/obj/r5 F="-DARMR5 -mcpu=cortex-r5 -mfloat-abi=hard -mfpu=vfpv3-d16 -O2 -ffunction-sections -fdata-sections -I$B/include"
    rm -rf "$O" && mkdir -p "$O/xil" "$O/rtos" "$O/lwip"
    for c in "$E"/XilinxProcessorIPLib/drivers/{gpiops,uartps,iicps,scugic,ttcps,uartlite,canps,emacps}/src/*.c \
             "$SA"/common/{xil_assert,xil_printf,print,outbyte,inbyte,xil_sleepcommon,xil_mem,xil_util,xil_sutil,xplatform_info}.c \
             "$SA"/arm/common/{xpm_counter,xil_exception,xil_spinlock}.c "$SA"/arm/cortexr5/{sleep,usleep,xtime_l,xil_cache}.c \
             "$SA"/arm/cortexr5/platform/CortexR5/xil_mpu_r5.c; do
        arm-none-eabi-gcc $F -c "$c" -o "$O/xil/$(basename "$c" .c).o"
    done
    for c in "$RT"/{tasks,queue,list,timers}.c "$RT"/portable/MemMang/heap_4.c \
             "$RT"/portable/GCC/ARM_CR5/{port.c,portZynqUltrascale.c,portASM.S}; do
        arm-none-eabi-gcc $F -c "$c" -o "$O/rtos/$(basename "$c").o"
    done
    # lwIP 2.2.0 (lõi IPv4 + API socket + ethernet) + port Xilinx (sys_arch FreeRTOS, xadapter, GEM)
    for c in "$LW"/src/core/{init,def,dns,inet_chksum,ip,mem,memp,netif,pbuf,raw,stats,sys,tcp,tcp_in,tcp_out,timeouts,udp}.c \
             "$LW"/src/core/ipv4/{autoip,dhcp,etharp,icmp,igmp,ip4_frag,ip4,ip4_addr,acd}.c \
             "$LW"/src/api/{api_lib,api_msg,err,if_api,netbuf,netdb,netifapi,sockets,tcpip}.c "$LW"/src/netif/ethernet.c \
             "$LX"/sys_arch.c "$LX"/sys_arch_raw.c "$LX"/netif/{xadapter,xpqueue,xemacpsif,xemacpsif_dma,xemacpsif_hw,xemacpsif_physpeed}.c \
             "$ROOT"/tools/sim/r5/xtopology_g.c; do
        arm-none-eabi-gcc $F -c "$c" -o "$O/lwip/$(basename "$c" .c).o"
    done
    arm-none-eabi-ar rcs "$B/lib/libxil.a" "$O"/xil/*.o
    arm-none-eabi-ar rcs "$B/lib/libfreertos.a" "$O"/rtos/*.o
    arm-none-eabi-ar rcs "$B/lib/liblwip220.a" "$O"/lwip/*.o
    echo "r5: $B ($(ls "$B/include" | wc -l) headers, libxil.a + libfreertos.a + liblwip220.a)"
}

fetch_nios() {
    local N=$DEPS/nios
    sparse https://github.com/fpga4fun/deca_graphics $DECA_REV "$DEPS/src/deca" software/demo_bsp
    sparse https://github.com/zephyrproject-rtos/hal_altera $HAL_ALTERA_REV "$DEPS/src/hal_altera" drivers/altera_avalon_i2c
    sparse https://github.com/myriadrf/LimeSDR-USB_GW $LIMESDR_REV "$DEPS/src/limesdr" software/lms_ctr_bsp/drivers
    rm -rf "$N" && mkdir -p "$N/oc" "$N/avalon"
    cp -r "$DEPS/src/deca/software/demo_bsp" "$N/bsp"
    # BSP gốc OS_LOWEST_PRIO = 20; 16 mức × EP_UCOS2_PRIO_STRIDE cần tới 63 (giống cấu hình BSP Editor cho sản phẩm)
    sed -i 's/^#define OS_LOWEST_PRIO 20$/#define OS_LOWEST_PRIO 63/' "$N/bsp/system.h"
    # bsp_run: chạy firmware trên host với kernel uC/OS-II giả lập (tools/sim/ucos2) -> bỏ uC/OS-II thật
    cp -r "$N/bsp" "$N/bsp_run" && rm -rf "$N/bsp_run/UCOSII"
    cp "$DEPS/src/limesdr/software/lms_ctr_bsp/drivers/src/i2c_opencores.c" \
       "$DEPS/src/limesdr/software/lms_ctr_bsp/drivers/inc/"i2c_opencores*.h "$N/oc/"
    cp -r "$DEPS/src/hal_altera/drivers/altera_avalon_i2c/HAL" "$DEPS/src/hal_altera/drivers/altera_avalon_i2c/inc" "$N/avalon/"
    echo "nios: $N (bsp, bsp_run, oc, avalon)"
}

for w in $WHAT; do
    case $w in
        r5) fetch_r5 ;;
        nios) fetch_nios ;;
        *) echo "unknown: $w" >&2; exit 2 ;;
    esac
done
