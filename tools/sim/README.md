# tools/sim – môi trường giả lập để kiểm chứng trên host

Chỉ dùng cho **kiểm thử** (`tools/ci/verify.sh`, CI). Không phải mã sản phẩm, không link vào firmware thật.

| Thư mục | Giả lập | Dùng bởi | Không làm được |
|---|---|---|---|
| `freertos/` | API FreeRTOS mà port OSAL dùng (semaphore/mutex tĩnh, task, delay, tick count, vùng găng) trên pthread; `pdMS_TO_TICKS` giữ đúng công thức làm tròn xuống của FreeRTOS | target `sim_freertos` | priority / preemption thật, ISR |
| `ucos2/` | API uC/OS-II V2.9x (event, mutex, task priority duy nhất, timeout 0 = chờ mãi) | target `sim_ucos2`; job `nios-run` | như trên |
| `ucos3/` | API uC/OS-III V3.0x + uC/CPU | target `sim_ucos3` | như trên |
| `qnx/` | `devctl` (bus I2C có TMP102 @0x48), `mmap_device_memory` (vùng nhớ dùng chung theo địa chỉ vật lý, luồng lấy mẫu cạnh GPIO), `pthread_mutex_timedlock_monotonic` | job `qnx` (`-D__QNX__`, `libqnxshim.so`) | kernel QNX, `qcc` |
| `nios/` | `nios2_host_shim.h`: builtin nios2 → hàm thường (biên dịch bằng g++ host); `nios_fake_hal.cpp`: thanh ghi trong bộ nhớ, flash on-chip lưu ra file, I2C OpenCores + TMP102; `run_firmware.py`: JTAG UART = pty | job `nios-opencores`, `nios-avalon`, `nios-run` | `nios2-elf-gcc`, FPGA |
| `r5/` | `xparameters.h`, `FreeRTOSConfig.h`, `bspconfig.h` thay cho file Vitis sinh ra (địa chỉ theo ZCU102 RPU) | `tools/ci/fetch_deps.sh r5` | chạy firmware (chỉ link) |

Kernel giả lập có **tick cấu hình được**: `-DEP_SIM_TICK_HZ=100` – chờ N tick kết thúc ở ranh giới tick như kernel
thật, để chạy code đổi ms ↔ tick của chính port OSAL ở tick thô. Port POSIX có cơ chế tương tự (`EP_POSIX_TICK_MS`).

## Nguồn gốc & giấy phép

- Mọi file trong `tools/sim/` do dự án viết, **trừ** `qnx/include/hw/i2c.h`: header công khai của QNX
  (© 2012 QNX Software Systems, **Apache License 2.0** – giữ nguyên thông báo bản quyền trong file), lấy từ BSP
  dựng sẵn công khai. Dùng để biên dịch port QNX với đúng định nghĩa cấu trúc `devctl` I2C.
- Mã vendor (Xilinx embeddedsw, BSP Nios II + uC/OS-II, driver I2C Avalon / OpenCores) **không** nằm trong repo:
  `tools/ci/fetch_deps.sh` tải từ repo công khai ở commit cố định lúc build.
