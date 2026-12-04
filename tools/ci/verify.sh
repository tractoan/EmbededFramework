#!/usr/bin/env bash
# Ma trận kiểm chứng: build + chạy test cho từng target, in bảng kết quả, mã thoát ≠ 0 nếu có job FAIL.
#
#   tools/ci/verify.sh [job|nhóm]...          (không tham số = quick)
#
# Job (mỗi job một thư mục build riêng trong $BUILD_ROOT, log ở $BUILD_ROOT/<job>.log):
#   host            host gcc -Wall -Wextra -Werror, chạy test
#   asan            ASan + UBSan
#   tsan            ThreadSanitizer (0 cảnh báo)
#   lite            sản phẩm thermo_lite
#   tick10 tick4    port POSIX giả lập tick RTOS 10 ms / 4 ms (EP_POSIX_TICK_MS)
#   locked          pool buffer dùng vùng găng (EP_BLOCKPOOL_LOCKED) – nhánh của CPU không có atomic lock-free
#   rt              test đảo priority thật (SCHED_FIFO, cần root: chạy qua sudo nếu có)
#   sim-freertos sim-freertos-100 sim-freertos-smp sim-ucos2 sim-ucos2-100 sim-ucos2-pip sim-ucos3 sim-ucos3-250
#                   port OSAL RTOS chạy trên kernel giả lập (tools/sim), tick 1000 / 100 / 250 Hz
#   qnx             port QNX trên lớp giả lập QNX (tools/sim/qnx)
#   a53             Zynq UltraScale+ APU (aarch64 Linux) – cần aarch64-linux-gnu-g++ + qemu-aarch64
#   r5              Zynq UltraScale+ RPU FreeRTOS – cần arm-none-eabi-gcc + $DEPS/r5bsp (fetch_deps.sh): link đủ
#   r5-bringup      như r5, sản phẩm hw_bringup với tài nguyên bring-up (mux UART0, AXI UART Lite, EMIO, core IMU)
#   r5-net          như r5-bringup + Ethernet PS (XEmacPs) + lwIP: giao diện web + MAVLink UDP (EP_ZYNQMP_R5_NET)
#   nios-opencores nios-avalon
#                   Nios II + uC/OS-II: biên dịch với header BSP thật bằng g++ host (không có nios2-elf-gcc)
#   nios-run        chạy firmware nios2_ucos2 trên host (uC/OS-II giả lập + HAL giả): lưu tham số, khởi động lại
# Nhóm: quick = host asan tsan;  sim = các sim-*;  ci = mọi job không cần BSP;  all = ci + r5* + nios-*
#
# Biến môi trường: BUILD_ROOT (mặc định build-ci), DEPS (mặc định .deps – thư mục của fetch_deps.sh),
#   JOBS (số luồng build), STRICT=1: thiếu công cụ = FAIL thay vì SKIP.
set -uo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BUILD_ROOT=${BUILD_ROOT:-$ROOT/build-ci}
DEPS=${DEPS:-$ROOT/.deps}
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 4)}
STRICT=${STRICT:-0}
mkdir -p "$BUILD_ROOT"
BUILD_ROOT=$(cd "$BUILD_ROOT" && pwd)
# Đường dẫn tuyệt đối: DEPS được truyền vào cờ -I / CMake, chạy trong thư mục build khác
[ -d "$DEPS" ] && DEPS=$(cd "$DEPS" && pwd)

declare -a RESULTS=()
FAILED=0

note() { printf '%s\n' "$*" >> "$LOG"; }
result() {   # result <job> <PASS|FAIL|SKIP> <chi tiết>
    RESULTS+=("$(printf '%-17s %-5s %s' "$1" "$2" "$3")")
    if [ "$2" = FAIL ] || { [ "$2" = SKIP ] && [ "$STRICT" = 1 ]; }; then FAILED=1; fi
    printf '[%s] %s %s\n' "$2" "$1" "$3"
    if [ "$2" = FAIL ] && [ -s "$LOG" ]; then   # log CI phải tự đủ để chẩn đoán (không cần tải artifact)
        echo "---- $1: first errors in $LOG ----"
        grep -nE 'error|FAIL|undefined reference|\*\*\*' "$LOG" | head -25
        echo "---- $1: last lines ----"
        tail -15 "$LOG"
        echo "----"
    fi
}
need() {     # need <job> <lệnh>...: SKIP job nếu thiếu công cụ
    local j=$1
    shift
    for t in "$@"; do
        command -v "$t" >/dev/null 2>&1 || { result "$j" SKIP "missing $t"; return 1; }
    done
}
configure_build() {   # configure_build <dir> <cmake args>...
    local d=$1
    shift
    cmake -S "$ROOT" -B "$d" -DCMAKE_BUILD_TYPE=Release "$@" >> "$LOG" 2>&1 || return 1
    cmake --build "$d" -j "$JOBS" >> "$LOG" 2>&1
}
# run_tests <job> <log của test> <lệnh>...: PASS nếu mã thoát 0 và "0 failed check(s)"
run_tests() {
    local j=$1 out=$2
    shift 2
    timeout 1800 "$@" > "$out" 2>&1
    local rc=$? last
    last=$(tail -1 "$out")
    cat "$out" >> "$LOG"
    if [ $rc -eq 0 ] && [[ "$last" == *" 0 failed check(s)"* ]]; then
        echo "$last"
        return 0
    fi
    echo "rc=$rc: $last $(grep -E '^\[FAIL\]' "$out" | head -5 | tr '\n' ' ')"
    return 1
}
test_job() {   # test_job <job> <cmake args>...: build + chạy ep_tests
    local j=$1 d=$BUILD_ROOT/$1
    shift
    configure_build "$d" -DEP_BUILD_TESTS=ON "$@" || { result "$j" FAIL "build failed (see $LOG)"; return; }
    local msg
    if msg=$(run_tests "$j" "$d/tests.out" "$d/tests/ep_tests"); then result "$j" PASS "$msg"; else result "$j" FAIL "$msg"; fi
}

job_host() { test_job host "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror"; }
job_asan() { test_job asan "-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined"; }
job_lite() { test_job lite -DEP_PRODUCT=thermo_lite "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror"; }
job_tick10() { test_job tick10 -DEP_POSIX_TICK_MS=10 "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror"; }
job_tick4() { test_job tick4 -DEP_POSIX_TICK_MS=4 "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror"; }
# Pool buffer dùng vùng găng thay cho free-list lock-free (nhánh của CPU không có atomic 32 bit lock-free)
job_locked() { test_job locked "-DCMAKE_CXX_FLAGS=-DEP_BLOCKPOOL_LOCKED=1 -Wall -Wextra -Werror"; }

job_tsan() {
    local d=$BUILD_ROOT/tsan
    configure_build "$d" -DEP_BUILD_TESTS=ON "-DCMAKE_CXX_FLAGS=-fsanitize=thread -O1 -g" ||
        { result tsan FAIL "build failed (see $LOG)"; return; }
    local msg w
    msg=$(run_tests tsan "$d/tests.out" "$d/tests/ep_tests")
    local ok=$?
    w=$(grep -c 'WARNING: ThreadSanitizer' "$d/tests.out")
    if [ $ok -eq 0 ] && [ "$w" -eq 0 ]; then result tsan PASS "$msg, 0 warnings"; else result tsan FAIL "$msg, $w TSan warnings"; fi
}

job_rt() {
    local d=$BUILD_ROOT/host
    [ -x "$d/tests/ep_tests" ] || configure_build "$d" -DEP_BUILD_TESTS=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror" ||
        { result rt FAIL "build failed"; return; }
    local run=("$d/tests/ep_tests")
    if [ "$(id -u)" != 0 ]; then
        need rt sudo || return
        run=(sudo -n "$d/tests/ep_tests")
    fi
    local msg
    if ! msg=$(run_tests rt "$d/rt.out" "${run[@]}"); then result rt FAIL "$msg"; return; fi
    local ran skipped
    ran=$(grep -c 'priority inversion:' "$d/rt.out")
    skipped=$(grep -c 'skipped: no SCHED_FIFO' "$d/rt.out")
    if [ "$ran" -eq 3 ] && [ "$skipped" -eq 0 ]; then
        result rt PASS "$msg; 3 inversion tests ran: $(grep 'priority inversion:' "$d/rt.out" | grep -o 'after [0-9]* ms' | tr '\n' ' ')"
    else
        result rt FAIL "inversion tests ran=$ran skipped=$skipped (need SCHED_FIFO permission)"
    fi
}

sim_job() {   # sim_job <job> <os> [tick_hz]
    local j=$1 os=$2 hz=${3:-}
    test_job "$j" -DEP_TARGET=sim_$os ${hz:+-DEP_SIM_TICK_HZ=$hz} "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror"
}
job_sim-freertos() { sim_job sim-freertos freertos; }
job_sim-freertos-100() { sim_job sim-freertos-100 freertos 100; }
# FreeRTOS SMP (configUSE_CORE_AFFINITY): nhánh xTaskCreateStaticAffinitySet của port, 2 lõi
job_sim-freertos-smp() { test_job sim-freertos-smp -DEP_TARGET=sim_freertos -DEP_SIM_CORES=2 "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror"; }
job_sim-ucos2() { sim_job sim-ucos2 ucos2; }
job_sim-ucos2-100() { sim_job sim-ucos2-100 ucos2 100; }
# uC/OS-II có PIP: chỉ mutex PriorityInherit (khóa thiết bị cảm biến, khóa I/O output) nhận priority riêng
job_sim-ucos2-pip() {
    test_job sim-ucos2-pip -DEP_TARGET=sim_ucos2 \
        "-DCMAKE_CXX_FLAGS=-DEP_UCOS2_MUTEX_PIP_COUNT=10u -DEP_UCOS2_PRIO_TOP=14u -Wall -Wextra -Werror"
}
job_sim-ucos3() { sim_job sim-ucos3 ucos3; }
job_sim-ucos3-250() { sim_job sim-ucos3-250 ucos3 250; }

job_qnx() {
    local Q=$BUILD_ROOT/qnxshim
    mkdir -p "$Q"
    g++ -std=c++17 -shared -fPIC -O2 -D__QNX__ -I"$ROOT/tools/sim/qnx/include" "$ROOT/tools/sim/qnx/shim.cpp" \
        -o "$Q/libqnxshim.so" -pthread >> "$LOG" 2>&1 || { result qnx FAIL "shim build failed"; return; }
    test_job qnx -DEP_TARGET=qnx "-DCMAKE_CXX_FLAGS=-D__QNX__ -I$ROOT/tools/sim/qnx/include -Wall -Wextra -Werror" \
        "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--no-as-needed $Q/libqnxshim.so -Wl,-rpath,$Q"
}

job_a53() {
    need a53 aarch64-linux-gnu-g++ qemu-aarch64 || return
    local d=$BUILD_ROOT/a53
    configure_build "$d" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchains/aarch64-linux-gnu.cmake" \
        -DEP_TARGET=zynqmp_a53_linux -DEP_BUILD_TESTS=ON "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Werror" ||
        { result a53 FAIL "build failed (see $LOG)"; return; }
    local msg
    if msg=$(run_tests a53 "$d/tests.out" qemu-aarch64 -L /usr/aarch64-linux-gnu "$d/tests/ep_tests"); then
        result a53 PASS "$msg (qemu-aarch64)"
    else
        result a53 FAIL "$msg"
    fi
}

r5_variant() {   # r5_variant <job> <cmake args...>
    local j=$1
    shift
    need "$j" arm-none-eabi-gcc || return
    [ -f "$DEPS/r5bsp/lib/libfreertos.a" ] || { result "$j" SKIP "no $DEPS/r5bsp (run tools/ci/fetch_deps.sh $DEPS r5)"; return; }
    local d=$BUILD_ROOT/$j
    configure_build "$d" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchains/armr5-none-eabi.cmake" \
        -DEP_TARGET=zynqmp_r5_freertos -DEP_XILINX_BSP_DIR="$DEPS/r5bsp" -DEP_ARMR5_PREFIX=arm-none-eabi- "$@"
    local rc=$?
    # newlib-nosys: "_write is not implemented" là cảnh báo của libc, không phải mã của framework
    local w
    w=$(grep 'warning:' "$LOG" | grep -vc 'is not implemented and will always fail')
    if [ $rc -eq 0 ] && [ -f "$d/firmware" ] && [ "$w" -eq 0 ]; then
        result "$j" PASS "firmware linked: $(arm-none-eabi-size "$d/firmware" | awk 'NR==2{print "text="$1" data="$2" bss="$3}')"
    else
        result "$j" FAIL "rc=$rc, $w warnings (see $LOG)"
    fi
}
job_r5() { r5_variant r5; }
# hw_bringup trên R5: cổng loopback = PS UART0 + core mux (AXI), GUI = AXI UART Lite #1 cổng 4 (tự chọn), GNSS = AXI UART Lite #2 cổng 1, DI/DO = EMIO, 2 IMU = core
# giải mã HDLC (AXI-Lite + ngắt). Địa chỉ IP trong PL là giá trị minh họa (xparameters giả lập: tools/sim/r5).
R5_BRINGUP_DEFINES="EP_ZYNQMP_R5_BRINGUP=1;EP_ZYNQMP_R5_UART_XBAR_BASE=0x80020000u;EP_ZYNQMP_R5_IMU0_BASE=0x80030000u;EP_ZYNQMP_R5_IMU0_IRQ=121u;EP_ZYNQMP_R5_IMU1_BASE=0x80040000u;EP_ZYNQMP_R5_IMU1_IRQ=122u"
job_r5-bringup() { r5_variant r5-bringup -DEP_PRODUCT=hw_bringup "-DEP_XILINX_DEFINES=$R5_BRINGUP_DEFINES"; }
# + Ethernet PS: GEM3 (xparameters giả lập), IP tĩnh, liblwip220.a của BSP giả lập (fetch_deps.sh)
job_r5-net() {
    [ -f "$DEPS/r5bsp/lib/liblwip220.a" ] || { result r5-net SKIP "no liblwip220.a in $DEPS/r5bsp (run tools/ci/fetch_deps.sh $DEPS r5)"; return; }
    r5_variant r5-net -DEP_PRODUCT=hw_bringup -DEP_ZYNQMP_R5_NET=ON \
        "-DEP_XILINX_DEFINES=$R5_BRINGUP_DEFINES;EP_ZYNQMP_R5_IP=\"192.168.1.10\""
}

nios_variant() {   # nios_variant <job> <defines> <include flags>
    local j=$1 defs=$2 inc=$3 d=$BUILD_ROOT/$1
    [ -d "$DEPS/nios/bsp" ] || { result "$j" SKIP "no $DEPS/nios (run tools/ci/fetch_deps.sh $DEPS nios)"; return; }
    cmake -S "$ROOT" -B "$d" -DEP_TARGET=nios2_ucos2 -DEP_BUILD_TESTS=OFF -DEP_NIOS2_BSP_DIR="$DEPS/nios/bsp" \
        "-DEP_NIOS2_CPU_FLAGS=-include $ROOT/tools/sim/nios/nios2_host_shim.h" "-DEP_NIOS2_DEFINES=$defs" \
        "-DCMAKE_CXX_FLAGS=$inc -Wall -Wextra -Werror" >> "$LOG" 2>&1 || { result "$j" FAIL "configure failed"; return; }
    cmake --build "$d" -j "$JOBS" -- -k >> "$LOG" 2>&1
    # Không có nios2-elf-gcc: bước link firmware (cờ -msys-*) phải là thứ DUY NHẤT hỏng
    local broken
    broken=$(grep -E '\*\*\* \[' "$LOG" | grep -v 'firmware' | grep -cv 'Error 2$')
    local libs
    libs=$(find "$d" -name 'libep_*.a' | wc -l)
    if [ "$broken" -eq 0 ] && grep -q 'unrecognized command-line option .-msys-crt0' "$LOG" && [ "$libs" -ge 10 ]; then
        result "$j" PASS "$libs libraries compiled with real BSP headers (final link needs nios2-elf-gcc)"
    else
        result "$j" FAIL "broken non-link targets=$broken libs=$libs (see $LOG)"
    fi
}
job_nios-opencores() {
    nios_variant nios-opencores \
        'EP_NIOS2_I2C_OPENCORES=1;EP_NIOS2_I2C_BASE=I2C_OPENCORES_MIPI_BASE;EP_NIOS2_FLASH_DEV="/dev/onchip_flash"' \
        "-I$DEPS/nios/oc"
}
job_nios-avalon() {
    nios_variant nios-avalon 'EP_NIOS2_I2C_AVALON=1;EP_NIOS2_I2C_NAME="/dev/i2c_0";EP_NIOS2_FLASH_DEV="/dev/onchip_flash"' \
        "-I$DEPS/nios/avalon/HAL/inc -I$DEPS/nios/avalon/inc"
}

job_nios-run() {
    need nios-run python3 || return
    [ -d "$DEPS/nios/bsp_run" ] || { result nios-run SKIP "no $DEPS/nios (run tools/ci/fetch_deps.sh $DEPS nios)"; return; }
    local d=$BUILD_ROOT/nios-run R=$BUILD_ROOT/nios-run/run BR=$DEPS/nios/bsp_run U=$ROOT/tools/sim/ucos2 N=$ROOT/tools/sim/nios
    mkdir -p "$R"
    cmake -S "$ROOT" -B "$d" -DEP_TARGET=nios2_ucos2 -DEP_BUILD_TESTS=OFF -DEP_NIOS2_BSP_DIR="$BR" \
        "-DEP_NIOS2_CPU_FLAGS=-include $N/nios2_host_shim.h" \
        "-DEP_NIOS2_DEFINES=EP_NIOS2_I2C_OPENCORES=1;EP_NIOS2_I2C_BASE=I2C_OPENCORES_MIPI_BASE;EP_NIOS2_FLASH_DEV=\"/dev/onchip_flash\";EP_NIOS2_CONSOLE_DEV=\"$R/jtag_uart\"" \
        "-DCMAKE_CXX_FLAGS=-I$U -I$DEPS/nios/oc -Wno-unused-parameter" >> "$LOG" 2>&1 ||
        { result nios-run FAIL "configure failed"; return; }
    cmake --build "$d" -j "$JOBS" -- -k >> "$LOG" 2>&1   # link firmware bằng cờ nios2 sẽ hỏng: link lại bên dưới
    local I="-include $N/nios2_host_shim.h -I$U -I$DEPS/nios/oc -I$BR -I$BR/HAL/inc -I$BR/drivers/inc -D__hal__ -D__ucosii__"
    g++ -std=c++17 -O1 -c "$N/nios_fake_hal.cpp" $I -o "$d/nios_fake_hal.o" >> "$LOG" 2>&1 &&
        g++ -std=c++17 -O1 -c "$U/fake_ucos2.cpp" -I"$U" -I"$ROOT/platform/osal/include" -I"$ROOT/platform/core/include" \
            -I"$ROOT/platform/osal/ports/ucos2/include" -o "$d/fake_ucos2.o" >> "$LOG" 2>&1 &&
        g++ -o "$R/firmware" "$d/CMakeFiles/firmware.dir/main.cpp.o" $(find "$d" -name 'heap_guard.cpp.o') \
            -Wl,--start-group $(find "$d" -name 'lib*.a') "$d/nios_fake_hal.o" "$d/fake_ucos2.o" -Wl,--end-group \
            -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -lpthread >> "$LOG" 2>&1 ||
        { result nios-run FAIL "host link failed (see $LOG)"; return; }
    rm -f "$R/flash.bin"
    # Lần 1: đổi tham số + lưu flash. Lần 2 (khởi động lại, flash giữ nguyên): phải nạp lại từ NV.
    FULL=1 python3 -I "$N/run_firmware.py" "$R" 25 "param set alarm.high 700" "param save" > "$d/run1.out" 2>&1
    FULL=1 python3 -I "$N/run_firmware.py" "$R" 25 "param get alarm.high" > "$d/run2.out" 2>&1
    cat "$d/run1.out" "$d/run2.out" >> "$LOG"
    local c1 c2
    c1=$(sed 's/\x1b\[[0-9;]*m//g' "$d/run1.out")
    c2=$(sed 's/\x1b\[[0-9;]*m//g' "$d/run2.out")
    if grep -aq 'save: Ok' <<< "$c1" && grep -aq 'parameters loaded from NV' <<< "$c2" &&
        grep -aqE '^alarm\.high = 700' <<< "$c2" && ! grep -aqE 'FATAL|heap allocation' <<< "$c1$c2"; then
        result nios-run PASS "firmware booted on fake uC/OS-II + HAL; param saved to flash survived restart"
    else
        result nios-run FAIL "scenario output unexpected (see $d/run1.out, run2.out)"
    fi
}

CI_JOBS="host asan tsan lite tick10 tick4 locked rt sim-freertos sim-freertos-100 sim-freertos-smp sim-ucos2 sim-ucos2-100 sim-ucos2-pip sim-ucos3 sim-ucos3-250 qnx a53"
expand() {
    for a in "$@"; do
        case $a in
            quick) echo host asan tsan ;;
            sim) echo sim-freertos sim-freertos-100 sim-freertos-smp sim-ucos2 sim-ucos2-100 sim-ucos2-pip sim-ucos3 sim-ucos3-250 ;;
            ci) echo $CI_JOBS ;;
            all) echo $CI_JOBS r5 r5-bringup r5-net nios-opencores nios-avalon nios-run ;;
            *) echo "$a" ;;
        esac
    done
}
[ $# -eq 0 ] && set -- quick
for j in $(expand "$@"); do
    if ! declare -F "job_$j" >/dev/null; then
        echo "unknown job: $j" >&2
        exit 2
    fi
    LOG=$BUILD_ROOT/$j.log
    : > "$LOG"
    "job_$j"
done

echo
echo "================ verification summary ================"
printf '%s\n' "${RESULTS[@]}"
exit $FAILED
