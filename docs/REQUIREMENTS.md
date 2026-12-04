# Đặc tả yêu cầu – Embedded Platform (EmbededFramework)

> Tài liệu sống: mỗi yêu cầu có mã định danh cố định, nguồn gốc, nơi hiện thực, cách kiểm chứng và trạng thái.
> Cập nhật tài liệu này **cùng PR** với thay đổi code tương ứng (xem [§1.4](#14-quy-trình-cập-nhật)).

| | |
|---|---|
| Phiên bản tài liệu | 1.11 |
| Ứng với code | `main` @ `bb0cdf0` (sau PR #17) – `62c0d71` (sau PR #13) + cảm biến nhiệt qua `SensorScheduler` (PR #14) + hoàn thiện cấu hình cảm biến (PR #15) + runtime (PR #16) + SMP: CPU affinity, pool buffer lock-free, mutex PriorityInherit; bổ sung của nhánh `claude/vibrant-dirac-qrpici` (sản phẩm `hw_bringup`, xem §23) |
| Số test tự động | 150 test case (`tests/`) – 148 chạy trên host Linux (121 của `main` + 27 của nhánh `hw_bringup`); target QNX chạy 149; port RTOS trên kernel giả lập chạy 115 (chỉ test của `main`; thêm 2 test riêng QNX, không có test riêng Linux) |

---

## Mục lục

1. [Quy ước](#1-quy-ước)
2. [Nguồn yêu cầu](#2-nguồn-yêu-cầu)
3. [Kiến trúc & phân lớp – ARCH](#3-kiến-trúc--phân-lớp--arch)
4. [Bộ nhớ – MEM](#4-bộ-nhớ--mem)
5. [Priority & lập lịch task – PRIO](#5-priority--lập-lịch-task--prio)
6. [OSAL](#6-osal--osal)
7. [HAL](#7-hal--hal)
8. [Device](#8-device--dev)
9. [Mạng TCP/IP – NET](#9-mạng-tcpip--net)
10. [Messaging – MSG](#10-messaging--msg)
11. [Services – SVC](#11-services--svc)
12. [Lấy mẫu cảm biến – SNS](#12-lấy-mẫu-cảm-biến--sns)
13. [Output (bộ chấp hành & chỉ báo) – ACT](#13-output-bộ-chấp-hành--chỉ-báo--act)
14. [Application runtime – APP](#14-application-runtime--app)
15. [Truyền thông – COMM](#15-truyền-thông--comm)
16. [Utils – UTIL](#16-utils--util)
17. [Target & toolchain – TGT](#17-target--toolchain--tgt)
18. [Sản phẩm – PROD](#18-sản-phẩm--prod)
19. [Kiểm chứng – VER](#19-kiểm-chứng--ver)
20. [Lỗi & nợ kỹ thuật đã biết – DEF](#20-lỗi--nợ-kỹ-thuật-đã-biết--def)
21. [Backlog – PLN](#21-backlog--pln)
22. [Ma trận truy vết ngược: test → yêu cầu](#22-ma-trận-truy-vết-ngược-test--yêu-cầu)
23. [Lịch sử bàn giao (PR → yêu cầu)](#23-lịch-sử-bàn-giao-pr--yêu-cầu)

---

## 1. Quy ước

### 1.1 Mã yêu cầu

`<NHÓM>-<số 3 chữ số>`, ví dụ `SNS-003`. Mã **không bao giờ dùng lại**: yêu cầu bị bỏ thì giữ dòng, đổi trạng thái
thành `DROP` và ghi lý do. Yêu cầu tách đôi thì giữ mã cũ cho phần chính, phần mới nhận mã mới.
Mã do nhánh `claude/vibrant-dirac-qrpici` (sản phẩm `hw_bringup`) thêm dùng **dải riêng từ 101** (vd. `SRC-101`, `HAL-101`)
để không trùng với mã `main` cấp sau này; dải dưới 101 dành cho `main`.

| Nhóm | Phạm vi |
|---|---|
| ARCH | Phân lớp, quy tắc phụ thuộc, cấu trúc thư mục, chọn nền tảng lúc build |
| MEM | Chính sách bộ nhớ (không cấp phát động sau khởi động) |
| PRIO | Priority, stack, cấu hình task |
| OSAL / HAL / DEV / NET | Các thành phần trong `platform/` |
| MSG | `messaging/` – Event, EventBus, Buffer, Topic |
| SVC / SNS / ACT | `services/` – dịch vụ chung, lấy mẫu cảm biến, bộ chấp hành |
| APP | `app/runtime` – module, ModuleManager, ModuleWorker, System |
| COMM | `communication/` – kênh, giao thức |
| UTIL | `utils/` |
| TGT | Target, toolchain, port phần cứng/OS |
| PROD | Sản phẩm mẫu (`products/`) |
| VER | Chiến lược và hạ tầng kiểm chứng |
| DEF | Lỗi / nợ kỹ thuật đã biết (chưa sửa) |
| PLN | Backlog đã thảo luận, chưa làm |

### 1.2 Trạng thái

| Mã | Ý nghĩa |
|---|---|
| `VER` | Đã hiện thực, **có test tự động** chạy trên host (và các target mô phỏng nếu áp dụng) |
| `SIM` | Đã hiện thực, kiểm chứng trên **môi trường mô phỏng** (QEMU, lớp giả lập OS) – chưa trên phần cứng thật |
| `CMP` | Đã hiện thực, **chỉ biên dịch/link** với SDK thật – chưa chạy |
| `REF` | Mã tham khảo, **chưa biên dịch** với toolchain của nền tảng đó |
| `IMP` | Đã hiện thực, kiểm chứng gián tiếp (build, chạy firmware) nhưng chưa có test riêng |
| `RULE` | Quy ước thiết kế, chưa có cơ chế ép buộc tự động |
| `DEF` | Lỗi / nợ kỹ thuật đã biết |
| `PLN` | Đã thảo luận, chưa làm |
| `DROP` | Đã bỏ (giữ lại để truy vết) |

### 1.3 Cột trong bảng

**Nguồn** → mục [§2](#2-nguồn-yêu-cầu) (`SRC-xx`) hoặc quyết định thiết kế (`DD-xx`).
**Hiện thực** → file/thư mục chính. **Kiểm chứng** → tên test (`tests/test_*.cpp`) hoặc phương pháp ở [§19](#19-kiểm-chứng--ver).

### 1.4 Quy trình cập nhật

1. Yêu cầu mới: thêm dòng với mã kế tiếp của nhóm, trạng thái `PLN`, điền **Nguồn**.
2. Khi hiện thực: điền **Hiện thực**, **Kiểm chứng**; đổi trạng thái theo mức kiểm chứng thực tế (không "nâng" trạng
   thái nếu chưa chạy trên nền tảng tương ứng).
3. Test mới phải ghi vào cột **Kiểm chứng** của yêu cầu và vào ma trận [§22](#22-ma-trận-truy-vết-ngược-test--yêu-cầu).
4. Lỗi phát hiện: thêm `DEF-xxx`, liên kết tới yêu cầu bị ảnh hưởng; khi sửa xong đổi `DEF` → trạng thái mới, ghi PR.
5. Mỗi PR ghi vào [§23](#23-lịch-sử-bàn-giao-pr--yêu-cầu) các mã yêu cầu nó bàn giao.

---

## 2. Nguồn yêu cầu

| Mã | Yêu cầu gốc (tóm tắt) |
|---|---|
| SRC-01 | Kiến trúc phần mềm nhúng C++, chuyển đổi được giữa nhiều phần cứng / hệ điều hành, tùy biến nghiệp vụ cao, phân lớp rõ HAL, OSAL, Service & Middleware, Application & Business |
| SRC-02 | CRC và tiện ích tương tự tách thành thành phần `utils` |
| SRC-03 | Hỗ trợ chuẩn truyền thông (MAVLink…); đổi giao thức linh hoạt; hiện thực vào repo |
| SRC-04 | Đặt tên/cấu trúc: `framework`→`business`; tách driver thiết bị khỏi service (`device`); gộp core/osal/hal/device vào `platform`; `target` vào `platform`; `main.cpp` ra thư mục gốc; `framework`→`runtime` |
| SRC-05 | Message passing: payload nhiều kích thước, có thể rất lớn, cấp phát linh hoạt |
| SRC-06 | Hỗ trợ uC/OS-II và uC/OS-III |
| SRC-07 | Hướng realtime: loại bỏ hoàn toàn cấp phát động (trừ lúc khởi động); cấu hình được priority các task |
| SRC-08 | Tách `messaging` khỏi `services` (làm trên `main`) |
| SRC-09 | Hỗ trợ TCP/IP và MAVLink v1 |
| SRC-10 | Hỗ trợ Xilinx Zynq UltraScale+ |
| SRC-11 | Hỗ trợ QNX; kiểm thử thêm |
| SRC-12 | Module nghiệp vụ có thể có thread riêng |
| SRC-13 | `ISensorTask` / `SensorScheduler` / `SensorTask<>` (plug-in, tuân thủ OCP) |
| SRC-14 | Cảm biến hỗ trợ nhiều cơ chế lấy mẫu: polling định kỳ và read blocking |
| SRC-15 | Output/actuator có thể có thread riêng để tự xử lý (vd. servo với PID nội bộ); **không** đẩy PID lên business; target hướng tới platform cho drone |
| SRC-16 | Tài liệu yêu cầu chi tiết để cập nhật và truy vết (tài liệu này) |
| SRC-17 | Bổ sung hỗ trợ Nios II |
| SRC-18 | Gộp mọi output của hệ thống vào một cơ chế dùng chung; đổi tên `Actuator` → `Output` (phương án A: `Output<Cmd>`, `OutputHub`, `OutputClass::Actuator/Indicator`; `CommandOutput` → `CommandReply`); gộp LED |
| SRC-19 | Cảm biến cần đường cấu hình; cấu hình phải **áp dụng ngay**, không chờ nhịp lấy mẫu |
| SRC-20 | Thêm tùy chọn cấu hình **không cần ngay** mà chờ nhịp lấy mẫu |
| SRC-21 | Rà soát nhược điểm: sửa (1) đổi ms → tick / đếm thời gian chờ sai trên RTOS tick thô, (2) chờ khóa kiểu "thử + ngủ" vô hiệu hóa priority inheritance |
| SRC-22 | Rà soát nhược điểm #3: đưa các lớp giả lập / BSP stub vào repo và có CI chạy ma trận target – người khác chạy lại được |
| SRC-23 | Rà soát nhược điểm #4: `TemperatureMonitor` không đọc I2C trên thread "app" – dùng `SensorScheduler` + `Topic` (DEF-008/009) |
| SRC-24 | Rà soát nhược điểm cấu hình cảm biến #3–#6: đo thời gian Apply, event kết quả cấu hình chờ nhịp, tắt chia lát theo task, hủy bộ cấu hình an toàn; nhường khóa không ngủ khi không cần (DEF-011) |
| SRC-25 | Sửa nợ kỹ thuật runtime: lịch `on_tick` trôi, không có làn ưu tiên event, spinlock MMIO, luật phân lớp chưa ép ở mức include |
| SRC-26 | SMP & OSAL: CPU affinity (DEF-004), pool buffer không khóa toàn cục (DEF-005), chọn mutex nhận PIP trên uC/OS-II theo loại thay vì thứ tự tạo (DEF-003) |
| SRC-101 | Firmware bring-up phần cứng chạy trên CPU, giao tiếp phần mềm giao diện qua MAVLink: 12 serial RS232/485 (1 giao diện, 1 GNSS – không có dữ liệu trong 5 s thì chuyển loopback, 10 loopback), 20 DI, 20 DO, 2 IMU SDLC/HDLC (chi tiết: `products/hw_bringup/REQUIREMENTS.md`) |
| SRC-102 | Giải mã NMEA của máy thu GNSS, gửi thời gian, vĩ độ, kinh độ lên PC |
| SRC-103 | Phân rõ service (cơ chế dùng chung) và business (chính sách); GNSS thành service; định nghĩa bản tin dialect MAVLink vào `communication/` |
| SRC-104 | Build được với header kernel Linux cũ (< 5.10, không có GPIO uAPI v2) |
| SRC-105 | DO của `hw_bringup` dùng cơ chế output của framework (`Output` loại Actuator): an toàn lúc khởi động/tắt, arm/disarm từ giao diện, deadman tùy chọn |
| SRC-106 | GNSS dùng được như một cảm biến của `SensorScheduler` (chỉ đọc): parser gom fix theo dạng `StreamSensorTask` |
| SRC-107 | Bỏ `GnssReceiver`: GNSS chỉ một đường qua cơ chế cảm biến của framework; cổng do `SerialPortBank` quản lý đọc qua adapter `IUart`; lệnh tới máy thu do worker của nghiệp vụ ghi |
| SRC-108 | `hw_bringup` dùng **MAVLink v1**; hỗ trợ kiểu bản tin do công cụ **mavgen** sinh (dialect của sản phẩm trên giao thức v1 của framework) |
| SRC-109 | Lưu tham số chỉ trong một vùng của EEPROM (vd. từ địa chỉ 4096), không đụng phần còn lại của chip |
| SRC-110 | Port bring-up cho Zynq UltraScale+ R5 (FreeRTOS): cổng loopback chung PS UART0 + core mux (thanh ghi AXI), GUI và GNSS mỗi cổng một AXI UART Lite, DI/DO trên EMIO, IMU qua core giải mã HDLC (AXI-Lite + ngắt) |
| SRC-111 | Kiểm tra PS CAN0 qua thiết bị CAN loopback ngoài (78 850 bit/s), báo kết quả lên giao diện bằng bản tin MAVLink riêng; Zynq R5, `linux_cpu` (SocketCAN) và mô phỏng |
| SRC-112 | Giao diện web cho `hw_bringup` qua Ethernet PS của R5 (XEmacPs + lwIP): firmware tự phục vụ trang (giám sát, điều khiển DO, tham số, lệnh GNSS), trình duyệt nói MAVLink v1 qua WebSocket |

| Mã | Quyết định thiết kế rút ra từ thảo luận |
|---|---|
| DD-01 | Service khác business: service = năng lực chung có trạng thái/chính sách; business = quy tắc của sản phẩm |
| DD-02 | Bản tin đường truyền nằm trong từng `communication/<giao_thức>/`; sự kiện miền ở business/services; ánh xạ ở product |
| DD-03 | Việc chậm là năng lực chung → service có thread riêng, API bất đồng bộ; business chỉ dùng worker cho tính toán/điều khiển đặc thù |
| DD-04 | Dữ liệu tần số cao không đi qua EventBus (dùng `Topic`); EventBus cho sự kiện rời rạc |
| DD-05 | Device không tự tạo thread; thread do service/sản phẩm cấp |
| DD-06 | Output nhiều kênh cần đồng bộ (4 motor) → **một** output với lệnh nhiều kênh, không phải nhiều output |
| DD-07 | Không làm "output scheduler" kiểu cảm biến cho tới khi có sản phẩm cần (≥ 3 output có thread cùng nhịp, RAM eo hẹp) |
| DD-08 | Output phân loại theo mức an toàn: Actuator (nguy hiểm: arm, deadman, chốt khi kẹt, failsafe tắt) và Indicator (chỉ báo: failsafe KHÔNG tắt – không tắt đèn cảnh báo khi có sự cố) |
| DD-09 | Cấu hình cảm biến chạy **đồng bộ trên thread gọi**, tuần tự với lấy mẫu bằng khóa thiết bị theo task (không xếp hàng chờ nhịp kế tiếp); task chặn chờ theo lát để nhả khóa |
| DD-10 | Cấu hình chờ nhịp do **luồng lấy mẫu** ghi (đầu `sample()`, trước lần đọc) – không thêm thread/hàng đợi; một ô yêu cầu cố định cho mỗi bộ cấu hình (gộp, mới nhất thắng); "nhịp" của task chặn = một lần `sample()`, không phải một lát |
| DD-11 | Chờ khóa có hạn = **block thật trên mutex** (OS nâng priority bên giữ khóa), không "thử + ngủ"; ms → tick làm tròn lên ở mọi port; mọi thời hạn đo bằng đồng hồ, không đếm số lần thử |
| DD-12 | Giả lập và stub do dự án viết nằm trong repo (`tools/sim`); mã vendor (embeddedsw, BSP Nios II + uC/OS-II, driver I2C) **không** đưa vào repo mà tải ở commit cố định lúc build (`tools/ci/fetch_deps.sh`); một script (`tools/ci/verify.sh`) dùng chung cho máy phát triển và CI |
| DD-101 | Dialect MAVLink tách đôi: mã bản tin trên dây do **mavgen sinh** từ XML ở `communication/mavlink/dialects/<d>/generated` (không phụ thuộc nghiệp vụ); ánh xạ Event ↔ bản tin ở sản phẩm (`mavlink::IDialect`) vì cần event của business |
| DD-102 | ~~MAVLink v1 và v2 + dialect tồn tại song song~~ – **bỏ** (SRC-108): chỉ còn giao thức v1 `communication/mavlink`, bản tin riêng qua dialect |
| DD-103 | Mã mavgen **commit trong repo** (sinh lại bằng `tools/mavlink/generate_c.sh`), không sinh lúc build: build không cần Python/pymavlink; ctest đối chiếu mã sinh với XML. Gửi bằng struct `mavlink_<x>_t` (memcpy `LEN` byte đầu, CPU little-endian – đúng như mã sinh làm), không dùng `pack()` vì nó tăng seq trong trạng thái toàn cục của thư viện (không thread-safe) |

---

## 3. Kiến trúc & phân lớp – ARCH

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| ARCH-001 | Hệ thống chia lớp: `utils` (độc lập) · `platform` (core, osal, hal, device, net, target) · `messaging` · `services` · `communication` · `app` (runtime, business) · `products` · `main.cpp` ở gốc | SRC-01, SRC-04, SRC-08 | `CMakeLists.txt`, cây thư mục | Build mọi target | `VER` |
| ARCH-002 | Phụ thuộc một chiều: utils ◄ platform ◄ messaging ◄ services ◄ communication ◄ app ◄ product. Lớp dưới không thấy header lớp trên | SRC-01 | `target_link_libraries` từng thư mục (include path chỉ lan theo link) | Build; thử vi phạm trong lúc phát triển | `VER` |
| ARCH-003 | HAL không dùng OSAL; khi cần chờ gọi `hal::wait_ms()` – target cài `osal::sleep_ms` sau khi kernel chạy (đảo phụ thuộc) | SRC-01 | `platform/hal/include/hal/wait.hpp`, `platform/target/zynqmp_r5_freertos/` | Build R5; dùng trong HAL R5 | `CMP` |
| ARCH-004 | Device chỉ dùng HAL, OSAL (delay, khóa bus), utils; **không** dùng services/messaging | SRC-04, DD-05 | `platform/device/CMakeLists.txt` | Build (không link `ep_services`) | `VER` |
| ARCH-005 | Device không tự tạo thread | DD-05 | Ép buộc lúc configure: `cmake/ep_layer_check.cmake` – `platform/device/` include `osal/thread.hpp`, `osal/osal.hpp`, `osal/queue.hpp` → lỗi CMake | Thử cài vi phạm: configure lỗi, chỉ rõ file | `VER` |
| ARCH-006 | Business không include `hal/*`, `osal_port_types.hpp`, header vendor; không tự tạo thread (dùng `ModuleWorker`) | SRC-01 | `app/business/` | Review | `RULE` |
| ARCH-007 | `main.cpp` duy nhất cho mọi target/sản phẩm; target hiện thực `target::init / run / stop_requested` | SRC-04 | `main.cpp`, `platform/target/include/target/target.hpp` | Build mọi target | `VER` |
| ARCH-008 | Chọn nền tảng lúc build: `EP_TARGET` (`cmake/targets/<t>.cmake`) đặt `EP_OSAL_PORT`, `EP_HAL_PORT`, `EP_HAL_COMMON` (danh sách), `EP_NET_PORT`; `EP_PRODUCT` chọn sản phẩm | SRC-01 | `CMakeLists.txt`, `cmake/targets/` | Build 7 target | `VER` |
| ARCH-009 | C++17, `-fno-exceptions -fno-rtti`, `-Wall -Wextra` không warning trên mọi target | SRC-07 | `CMakeLists.txt` (`ep_options`) | Build `-Wall -Wextra` | `VER` |
| ARCH-010 | Đổi nền tảng (board/OS) không sửa `main.cpp`, services, app, product | SRC-01 | Toàn bộ | 7 target dùng chung code ứng dụng | `VER` |
| ARCH-011 | Phân lớp ép ở mức `#include` (bổ sung mức link): core, utils, osal, hal, device, messaging, services, communication có danh sách tiền tố include bị cấm; vi phạm → FATAL_ERROR lúc configure, ghi rõ file + luật | SRC-25 | `cmake/ep_layer_check.cmake` | Cây hiện tại sạch; cài vi phạm device→`osal/thread.hpp`, hal→`services/` đều bị chặn | `VER` |

## 4. Bộ nhớ – MEM

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| MEM-001 | Không cấp phát heap sau khởi động: `osal::end_startup()` niêm phong; mọi cấp phát sau đó bị phát hiện (operator new/delete; trên MCU bọc thêm `malloc/calloc/realloc` bằng `-Wl,--wrap`) | SRC-07 | `platform/osal/src/heap_guard.cpp`, `memory.cpp`; `EP_HEAP_GUARD_WRAP_MALLOC` | `memory_heap_guard_detects_allocation_after_startup`, `module_worker_no_heap_after_startup`; firmware log "heap sealed" | `VER` |
| MEM-002 | Vi phạm heap: Linux/QNX `abort()` (lộ lỗi khi phát triển); MCU reset board | SRC-07 | `platform/target/*/target_*.cpp` | Review | `IMP` |
| MEM-003 | Stack thread lấy từ pool tĩnh `EP_CFG_STACK_POOL_BYTES` hoặc buffer static của sản phẩm; sau khởi động cấm lấy stack mới (`NoMemory`) | SRC-07 | `osal::allocate_stack`, `ThreadConfig::stack_mem` | `memory_stack_pool_only_during_startup` | `VER` |
| MEM-004 | Mọi bảng/hàng đợi kích thước tĩnh, cấu hình bằng macro `EP_CFG_*` (mặc định trong `core/config.hpp`, ghi đè theo `products/<p>/config/product_config.hpp`) | SRC-07 | `platform/core/include/core/config.hpp` | Build 2 sản phẩm | `VER` |
| MEM-005 | Payload lớn cấp từ pool tĩnh (`StaticBlockPool`, `PoolAllocator`, `ChainAllocator`), không heap | SRC-05, SRC-07 | `messaging/include/messaging/buffer_allocators.hpp` | `buffer_pool_picks_smallest_fitting_class_and_falls_back`, `buffer_chain_of_pools` | `VER` |
| MEM-006 | Cấp phát nội bộ chỉ có trên host (`std::thread`) được miễn qua `HostAllocationExemption` | SRC-07 | `platform/osal/ports/posix/` | Chạy test + firmware không vi phạm | `VER` |
| MEM-007 | Khởi động thất bại vì thiếu pool: log rõ task, mức dùng pool; dừng sạch các thread đã chạy | SRC-07 | `app/runtime/src/system.cpp` (`task_start_failed`) | `module_worker_start_failure_and_config_override`, `sensor_hub_real_threads_and_start_failure_cleanup`, `output_hub_start_failure_leaves_everything_safe` | `VER` |

Macro cấu hình hiện có (mặc định): `EP_CFG_MAX_EVENT_SUBSCRIBERS` 16 · `EP_CFG_EVENT_PAYLOAD_SIZE` 16 ·
`EP_CFG_MAX_MODULES` 16 · `EP_CFG_APP_QUEUE_DEPTH` 32 · `EP_CFG_MAX_PARAMS` 48 · `EP_CFG_MAX_COMMANDS` 24 ·
`EP_CFG_CLI_LINE_MAX` 96 · `EP_CFG_CLI_MAX_ARGS` 8 · `EP_CFG_CLI_ECHO` 1 · `EP_CFG_COMM_MAX_CHANNELS` 4 ·
`EP_CFG_COMM_MAX_PROTOCOLS` 4 · `EP_CFG_STACK_POOL_BYTES` 16 KB · `EP_CFG_MAX_THREADS` 16 · `EP_CFG_LOG_LINE_MAX` 160 ·
`EP_CFG_LOG_SINKS` 4 · `EP_CFG_LOG_LEVEL` 1 · `EP_CFG_MAX_BUFFER_POOLS` 8 · `EP_CFG_MAX_SENSOR_TASKS` 8 ·
`EP_CFG_MAX_SENSOR_GROUPS` 4 · `EP_CFG_MAX_OUTPUTS` 8.

## 5. Priority & lập lịch task – PRIO

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| PRIO-001 | 16 mức priority 0..15 trung lập (`Idle` 0, `Low` 4, `Normal` 8, `High` 12, `Realtime` 15; `raise/lower` tương đối) | SRC-07 | `platform/osal/include/osal/types.hpp` | `memory_priority_levels` | `VER` |
| PRIO-002 | Ánh xạ tuyến tính sang priority native từng port: FreeRTOS (`configMAX_PRIORITIES`), uC/OS-II (`EP_UCOS2_PRIO_TOP` + `STRIDE`, kiểm tra lúc build), uC/OS-III (`EP_UCOS3_PRIO_TOP`), POSIX realtime `SCHED_FIFO` = `EP_POSIX_RT_PRIO_BASE` + `EP_POSIX_RT_PRIO_STEP` × mức (mặc định 10..85, bật bằng `EP_POSIX_REALTIME`) | SRC-07, SRC-10, SRC-11 | `platform/osal/ports/*/` | POSIX: firmware A53/QNX-shim; uC/OS: kernel giả lập (VER-005) | `SIM` |
| PRIO-003 | Priority/stack mọi task do sản phẩm cấu hình: `TaskPlan` (app, leds, output_supervisor), `add_channel(..., priority, stack)`, cấu hình worker, nhóm cảm biến, output | SRC-07 | `app/runtime/include/app/product.hpp` | `memory_thread_registry_reports_config`, `module_worker_start_failure_and_config_override` | `VER` |
| PRIO-004 | Thiếu quyền realtime / mlockall: cảnh báo và chạy tiếp (Linux: `CAP_SYS_NICE`, `CAP_IPC_LOCK`; QNX: `PROCMGR_AID_PRIORITY`, `MEM_LOCK`) | SRC-10, SRC-11 | `platform/target/zynqmp_a53_linux/`, `platform/target/qnx/` | Chạy QEMU / shim không quyền | `SIM` |
| PRIO-005 | `sys tasks` liệt kê thread, priority, stack | SRC-07 | `app/runtime/src/system.cpp` | Firmware mô phỏng | `IMP` |

## 6. OSAL – OSAL

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| OSAL-001 | API trung lập: `Thread`, `Mutex` (`try_lock` có timeout), `Semaphore` (`give_from_isr`), `Queue<T,N>` (tĩnh, move-out nhả tài nguyên), `now_ms/sleep_ms/yield`, `CriticalSection` (lồng nhau được), registry thread | SRC-01 | `platform/osal/include/osal/` | `test_osal.cpp` (6 test) | `VER` |
| OSAL-002 | Port: `posix`, `freertos` (chỉ cấp phát tĩnh), `ucos2`, `ucos3` – chọn lúc link, không chi phí ảo | SRC-01, SRC-06 | `platform/osal/ports/` | posix: test; freertos/ucos2/ucos3: toàn bộ test trên kernel giả lập (`sim_*`, tick 1000/100/250 Hz); freertos: link R5 | `SIM` |
| OSAL-003 | `kNoWait` không bao giờ chặn trên mọi port (uC/OS: timeout 0 = chờ mãi → xử lý riêng) | SRC-06 | `platform/osal/ports/ucos*/` | `osal_semaphore_respects_max_and_timeouts` | `VER` |
| OSAL-004 | Thread khởi động lại được, dùng lại tài nguyên | SRC-07 | `osal::Thread` | `osal_thread_restart_reuses_resources` | `VER` |
| OSAL-005 | Hook FreeRTOS cấp phát tĩnh dùng chung (idle/timer task memory, stack overflow, malloc failed) | SRC-10 | `platform/target/common/freertos/freertos_static_hooks.inc` | Biên dịch STM32 (tham khảo), R5 | `CMP` |
| OSAL-006 | Đồng hồ hệ thống độ phân giải ms (không có µs) | – | `osal/time.hpp` | – | `VER` |
| OSAL-007 | Vùng găng port uC/OS-II dùng macro chuẩn `OS_ENTER_CRITICAL/OS_EXIT_CRITICAL` (biến `cpu_sr`) – không gọi `OS_CPU_SR_Save/Restore` (tên riêng của port ARM; port Nios II không có) | SRC-17 | `platform/osal/ports/ucos2/osal_ucos2.cpp` | Biên dịch với `ucos_ii.h`/`os_cpu.h` thật của Nios II; toàn bộ test (81) trên kernel uC/OS-II giả lập | `SIM` |
| OSAL-008 | ms → tick làm tròn LÊN, > 0 ms ≥ 1 tick; tick → ms không qua "ms mỗi tick" nguyên; `osal::tick_ms()` = chu kỳ tick (≥ 1). Dùng chung `osal/detail/ticks.hpp` cho FreeRTOS / uC/OS-II / uC/OS-III. Sửa FreeRTOS: `pdMS_TO_TICKS` (1 ms = 0 tick ở < 1 kHz), `now_ms()` = 0 ở > 1 kHz | SRC-21, DD-11 | `platform/osal/include/osal/detail/ticks.hpp`, `ports/*/` | `osal_tick_conversion_rounds_up_and_scales` (+ 2 mutation); FreeRTOS: biên dịch R5 | `VER` |
| OSAL-009 | Mutex POSIX (Linux/QNX): `pthread_mutex` `PTHREAD_PRIO_INHERIT` (kernel không hỗ trợ → mutex thường); `try_lock(timeout)` block thật: `pthread_mutex_clocklock(CLOCK_MONOTONIC)`, QNX `pthread_mutex_timedlock_monotonic`, dưới TSan `pthread_mutex_timedlock` | SRC-21, DD-11 | `platform/osal/ports/posix/` | `osal_mutex_priority_inheritance_under_sched_fifo` (lấy được sau 20 ms; bỏ PI → hết hạn 300 ms) | `VER` |
| OSAL-010 | Chờ có hạn kết thúc theo thời gian ở mọi tick (sớm tối đa 1 tick); `sleep_ms(n > 0)` luôn ngủ ≥ tới tick kế tiếp | SRC-21 | `ports/*/` | `osal_timeouts_measure_time_not_attempts` (host + tick 10/4 ms) | `VER` |
| OSAL-011 | uC/OS-II: chống đảo priority tùy chọn – `EP_UCOS2_MUTEX_PIP_COUNT` PIP (`EP_UCOS2_MUTEX_PIP_FIRST…`, kiểm tra lúc build phải `< EP_UCOS2_PRIO_TOP`) chỉ cấp cho mutex `MutexKind::PriorityInherit`; mutex Normal không tốn PIP; PIP thu hồi khi mutex bị hủy (`OS_MUTEX_DEL_EN`); hết PIP: mutex không PIP. Mặc định tắt | SRC-21, SRC-26 | `ports/ucos2/osal_ucos2.cpp` | `osal_mutex_kinds` trên `sim-ucos2-pip` (kernel giả giữ chỗ priority PIP; + 2 mutation); biên dịch với header uC/OS-II thật (Nios II) | `SIM` |
| OSAL-012 | Port POSIX giả lập tick thô (`EP_POSIX_TICK_MS`): `now_ms()` lượng tử hóa, chờ/ngủ kết thúc ở ranh giới tick như RTOS – chạy cả bộ test như trên RTOS 100/250 Hz | SRC-21 | `ports/posix/osal_posix.cpp`, `platform/osal/CMakeLists.txt` | Cả bộ test với tick 10 ms và 4 ms | `VER` |
| OSAL-013 | CPU affinity: `ThreadConfig::cpu_mask` (0 = mọi lõi), `osal::cpu_count()`; mask có lõi không tồn tại → `InvalidArg`, không tạo thread. Linux/QNX: thread tự ghim đầu trampoline (`pthread_setaffinity_np` / `ThreadCtl(_NTO_TCTL_RUNMASK)`) trước khi chạy entry; FreeRTOS SMP (`configUSE_CORE_AFFINITY`): `xTaskCreateStaticAffinitySet`; uC/OS-II/III lõi đơn: chỉ lõi 0; `sys tasks` in mask | SRC-26 | `osal/thread.hpp`, `ports/*/` | `osal_thread_cpu_affinity` (Linux + FreeRTOS SMP giả lập 2 lõi: mask affinity thật của thread đúng một lõi; + 3 mutation) | `VER` |
| OSAL-014 | `osal::MutexKind {Normal, PriorityInherit}`: framework đánh dấu khóa thiết bị cảm biến và khóa I/O output là `PriorityInherit`; POSIX/FreeRTOS/uC/OS-III mọi mutex đều kế thừa priority | SRC-26 | `osal/mutex.hpp` | `osal_mutex_kinds` | `VER` |

## 7. HAL – HAL

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| HAL-001 | Interface ngoại vi trên chip: `IGpio`, `IUart`, `II2c` (`write_read` có repeated start), `INvStorage`; `IBoard` ánh xạ ID logic → thiết bị | SRC-01 | `platform/hal/include/hal/` | Mock trong `tests/mocks.hpp` | `VER` |
| HAL-002 | Mã dùng chung theo OS chọn bằng danh sách `EP_HAL_COMMON`: `posix` (console stdio, UART termios, FileStorage), `linux` (`/dev/i2c-N`, GPIO chardev v2, tự lùi v1 – HAL-103), `qnx` (I2C `devctl`, GPIO MMIO), `mmio` (header-only) | SRC-10, SRC-11 | `platform/hal/ports/common/` | `test_posix_hal.cpp`, `test_linux_hal.cpp`, `test_qnx_hal.cpp`, `test_mmio_gpio.cpp` | `VER` |
| HAL-003 | Thiết bị vắng mặt không làm hỏng khởi động: cảnh báo, ngoại vi đó trả lỗi khi dùng | SRC-10 | Board port Linux/QNX | `posix_missing_uart_fails_cleanly`, `linux_missing_i2c_and_gpio_fail_cleanly`, `qnx_missing_i2c_fails_cleanly`; firmware A53/QNX-shim | `VER` |
| HAL-004 | UART termios raw theo POSIX (không dùng `cfmakeraw`), baud/data bits/parity/stop bits áp dụng đúng | SRC-11 | `common/posix/posix_hal.cpp` | `posix_termios_uart_over_pty`, `posix_termios_uart_applies_line_settings` (+ hook `tcsetattr`) | `VER` |
| HAL-005 | FileStorage: vùng chưa ghi đọc ra 0xFF; ghi có `fsync`; ngoài vùng → `OutOfRange` | SRC-10 | `common/posix/posix_hal.cpp` | `posix_file_storage_erased_semantics` | `VER` |
| HAL-006 | GPIO thanh ghi (MMIO) tổng quát: `out/in/dir/dir_n/oen/set/clr/bit/active_low`, cấu hình bằng chuỗi; đọc-sửa-ghi có khóa | SRC-11 | `common/mmio/mmio_gpio.hpp` | `test_mmio_gpio.cpp` (4 test), fuzz (VER-008) | `VER` |
| HAL-007 | QNX: I2C qua `devctl` `DCMD_I2C_SEND/RECV/SENDRECV`; GPIO qua `mmap_device_memory`; thiếu quyền báo rõ `PROCMGR_AID_MEM_PHYS` | SRC-11 | `common/qnx/qnx_hal.cpp`, `ports/qnx/qnx_board.cpp` | Lớp giả lập QNX (VER-006) | `SIM` |
| HAL-008 | Zynq UltraScale+ APU (Linux): mặc định ZCU102, cấu hình lúc chạy `EP_ZYNQMP_*` | SRC-10 | `ports/zynqmp_linux/` | Firmware dưới QEMU | `SIM` |
| HAL-009 | Zynq UltraScale+ RPU (R5F): XGpioPs, XUartPs, XIicPs (polled, repeated start, I2C mux), EEPROM 24xx; flow classic + SDT | SRC-10 | `ports/zynqmp_r5/` | Biên dịch + link với driver embeddedsw | `CMP` |
| HAL-010 | STM32F4: STM32Cube HAL | SRC-01 | `ports/stm32f4/` | – | `REF` |
| HAL-011 | Cấu hình thiết bị lúc chạy bằng biến môi trường (board Linux/QNX), không cần build lại | SRC-10, SRC-11 | `env_or()` | Firmware QNX-shim, A53 | `SIM` |
| HAL-012 | GPIO trên core PIO của Intel: truy cập `IORD/IOWR` (bỏ qua data cache); PIO chỉ-xuất dùng bản sao chung cho mọi chân cùng PIO (không đọc-sửa-ghi từ DATA); `Output/Input/Bidir/InOut`, OUTSET/OUTCLEAR, active-low; vùng găng bằng tắt ngắt (không spinlock) | SRC-17 | `platform/hal/ports/nios2/nios2_pio.hpp` | `test_nios2_pio.cpp` (3 test), mutation 5/5 | `VER` |
| HAL-013 | `FlashRegionStorage`: INvStorage trên vùng flash NOR – vùng phải căn biên block (block đếm từ đầu **vùng** flash, hỗ trợ flash nhiều cỡ block), xóa theo block, chỉ lập trình + đọc lại kiểm tra | SRC-17 | `platform/hal/ports/common/flash/flash_region_storage.hpp` | `test_flash_region_storage.cpp` (4 test, gồm ParamStore lưu/nạp lại) | `VER` |
| HAL-014 | `FdUart`: UART qua file descriptor không chặn chỉ dùng `open/read/write` (HAL Nios II không có `poll`/termios); chờ 1 ms bằng `hal::wait_ms` | SRC-17 | `platform/hal/ports/common/fdio/` | `fd_uart_nonblocking_io_and_timeouts_over_pty` | `VER` |
| HAL-015 | Board port Nios II: console JTAG UART, aux UART, LED/nút PIO, I2C Intel Avalon **hoặc** OpenCores (repeated start, khóa bus chờ có nhường CPU), NV trên HAL flash API (EPCQ/on-chip/CFI); mặc định lấy từ `system.h`, ghi đè bằng `EP_NIOS2_*` | SRC-17 | `platform/hal/ports/nios2/nios2_board.cpp` | Biên dịch với header thật (cả 2 loại I2C) + chạy firmware trên HAL giả lập (VER-012) | `SIM` |
| HAL-016 | Giới hạn: driver OpenCores I2C của Intel chờ vòng không timeout (bus kẹt treo task gọi); `reset()` Nios II chỉ là reset phần mềm (nhảy vector reset) | SRC-17 | Tài liệu | – | `RULE` |
| HAL-101 | Tài nguyên dạng mảng trên `IBoard` (mặc định rỗng – board cũ không phải sửa): `serial(i)`, `digital_input(i)`, `digital_output(i)`, `hdlc(i)`; `IHdlcPort` (cổng SDLC/HDLC theo khung: bitrate, mã hóa, clock, FCS; trạng thái khung crc/overrun/abort) | SRC-101 | `platform/hal/include/hal/board.hpp`, `hal/hdlc.hpp` | Cổng HDLC giả trong `hdlc_imu_blocking_read_with_sensor_scheduler`; board `linux_sim`, `linux_cpu` | `VER` |
| HAL-102 | Port `linux_cpu` (CPU Linux của bo bring-up): tty termios + RS485 (`:rs485`, `:rs485-echo` qua `TIOCSRS485`), GPIO chardev (bias, active-low), HDLC qua SyncLink (`MGSL_IOCSPARAMS` + `N_HDLC`), `nhdlc:`, `chardev:`, `packet:` (AF_PACKET); ánh xạ thiết bị bằng `EP_BOARD_CONF` / `EP_SERIAL<i>`…; thiết bị vắng chỉ cảnh báo | SRC-101 | `platform/hal/ports/linux_cpu/` | Serial qua pty (VER-102); GPIO/HDLC chưa chạy thiết bị thật | `SIM` |
| HAL-103 | GPIO chardev tương thích header/kernel cũ: có `GPIO_V2_GET_LINE_IOCTL` → v2 (mức output đặt ngay khi xin line; kernel trả `ENOTTY` → lùi v1 lúc chạy); chỉ có v1 → `GPIOHANDLE_*` (bias khi header ≥ 5.5); ép v1 bằng `EP_GPIO_UAPI_V1_ONLY` | SRC-104 | `platform/hal/ports/common/linux/gpio_uapi.hpp` (dùng bởi `GpioLine`, `LinuxGpio`) | Build `linux_cpu` với `linux/gpio.h` đã xóa phần v2 (code cũ tái hiện lỗi, code mới sạch + toàn bộ test); build ép v1 + test; chưa chạy chip GPIO thật | `CMP` |
| HAL-104 | Phần cứng bring-up mô phỏng trong `linux_sim`: 12 serial (`EP_SIM_SERIAL<i>` = `udp:` / `gnss[:ms]` / `loop` / `broken` / `silent`), máy thu GNSS giả (GGA+RMC, trả lời lệnh, đổi baud), DI nối vòng DO (`EP_SIM_DI_STUCK`), 2 IMU HDLC 400/100 Hz (`EP_SIM_IMU_OFF`); bộ đệm cố định (không heap lúc chạy) | SRC-101 | `platform/hal/ports/linux_sim/sim_bringup.*` | Firmware `hw_bringup` mô phỏng (ASan/TSan) + công cụ GCS | `IMP` |
| HAL-105 | EEPROM 24Cxx của board `zynqmp_r5`: vùng tham số cấu hình được (`EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET` / `_PARAM_SIZE`, mặc định cả chip) – `ParamStore` chỉ thấy, chỉ xóa vùng này; kiểm tra lúc biên dịch: vùng nằm trong chip, `EEPROM_PAGE` 1..64, `ADDR_BYTES` 1/2 | SRC-109, DEF-110 | `platform/hal/ports/zynqmp_r5/zynqmp_r5_board.cpp` | Biên dịch R5 (arm-none-eabi 13.2 + BSP của `fetch_deps.sh`, 0 cảnh báo); `static_assert` bắt cấu hình sai | `CMP` |
| HAL-106 | `ISerialMux` + `IBoard::serial_mux(i, ch)` (mặc định: không có): nhiều cổng chung một UART, nối một kênh mỗi lúc; mọi cổng cùng mux trả cùng `IUart` | SRC-110 | `platform/hal/include/hal/serial_mux.hpp` | `serial_bank_muxed_ports_take_turns_and_stream_pins_channel` | `VER` |
| HAL-107 | Nối ngắt cho driver HAL không phụ thuộc RTOS: `hal::set_irq_connect_function` (target cài, vd. `xPortInstallInterruptHandler` + `vPortEnableInterrupt`), `hal::connect_irq` trả false khi chưa cài -> driver thăm dò | SRC-110 | `platform/hal/include/hal/irq.hpp`, `target_zynqmp_r5_freertos.cpp` | Biên dịch + link R5 (`r5-bringup`) | `CMP` |
| HAL-108 | Board `zynqmp_r5`, `EP_ZYNQMP_R5_BRINGUP=1`: 12 serial qua core mux dạng ma trận (`UartCrossbar`: A_RX[core] = cổng, B_TX[cổng] = core; base `EP_ZYNQMP_R5_UART_XBAR_BASE`) (cổng loopback: PS UART0 + `UartChannelMux` nối UART0 ↔ cổng khi thử; cổng có UART riêng, nối lúc khởi động: `EP_ZYNQMP_R5_UARTLITE_PORT` = AXI UART Lite #1 – giao diện, `EP_ZYNQMP_R5_UARTLITE2_PORT` = AXI UART Lite #2 – GNSS), DI/DO trên EMIO (`_DI_EMIO`/`_DI_COUNT`, `_DO_EMIO`/`_DO_COUNT`, DO tắt lúc khởi động), 2 `ImuCorePort` (bản đồ thanh ghi đề xuất `imu_core_regs.hpp`: CTRL/STATUS W1C/RX_LEN/bộ đếm/cửa sổ 256 B; ISR chép khung vào vòng đệm 4 khung rồi nhả cửa sổ; không ngắt thì thăm dò); địa chỉ IP trong PL bắt buộc đặt bằng `-D` (`#error` nếu thiếu); `static_assert` vùng EMIO | SRC-110, HAL-106, HAL-107 | `platform/hal/ports/zynqmp_r5/` | Job CI `r5-bringup`: biên dịch + link với BSP (embeddedsw + driver uartlite), 0 cảnh báo; chưa chạy trên phần cứng | `CMP` |
| HAL-109 | `ICan` (khung CAN 2.0 ≤ 8 byte, chuẩn/mở rộng, RTR; `open(bitrate)`, `write/read` có timeout, `status()`: trạng thái bus + TEC/REC + tốc độ thực) + `IBoard::can(i)` (mặc định: không có); `can_bit_timing()`: tìm prescaler/TSEG1/TSEG2/SJW gần tốc độ nhất, điểm lấy mẫu ~80 %, sai số ≤ 0,5 % | SRC-111 | `platform/hal/include/hal/can.hpp`, `platform/hal/src/can_timing.cpp` | `can_bit_timing_standard_and_odd_rates` | `VER` |
| HAL-110 | CAN giả lập trong `linux_sim` + thiết bị echo (`EP_SIM_CAN0` = echo / silent / corrupt / busoff / none), bit timing như Zynq (100 MHz) | SRC-111 | `platform/hal/ports/linux_sim/sim_bringup.cpp` | Firmware mô phỏng (5 chế độ), firmware TSan | `SIM` |
| HAL-111 | CAN trên `linux_cpu` qua SocketCAN (`can0=` / `EP_CAN0`): khung lỗi -> trạng thái bus/TEC/REC; tốc độ do `ip link` đặt (unit systemd); cảnh báo lỗi mở chỉ in khi lỗi đổi | SRC-111 | `platform/hal/ports/linux_cpu/linux_peripherals.cpp` | Biên dịch; nhánh lỗi (kernel không có `PF_CAN`) chạy trên host; chưa thử với CAN thật/vcan | `CMP` |
| HAL-112 | CAN0 của Zynq R5 qua `XCanPs` (thăm dò FIFO, bit timing tự tính từ `EP_ZYNQMP_R5_CAN_CLK_HZ`, dữ liệu DB0 ở bit 31:24), trạng thái từ SR.ESTAT/ERRWRN + bộ đếm lỗi | SRC-111 | `platform/hal/ports/zynqmp_r5/zynqmp_r5_board.cpp` | Job CI `r5-bringup` (BSP có driver canps) | `CMP` |

## 8. Device – DEV

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| DEV-001 | Interface theo loại thiết bị + driver ngoài chip: `ITemperatureSensor`, `Tmp102` (I2C) | SRC-04 | `platform/device/` | Firmware (TMP102 giả trên QNX-shim) | `IMP` |
| DEV-002 | Báo lỗi bằng `core::Status`; lớp trên quyết định log/phát event | SRC-04 | `platform/device/` | Review | `RULE` |
| DEV-003 | `Tmp102::apply(Tmp102Config)`: tốc độ chuyển đổi (CR 0.25/1/4/8 Hz), chế độ mở rộng 13-bit (EM, tới 150 °C), shutdown (SD); read-modify-write thanh ghi cấu hình, giữ bit cảnh báo; chỉ đổi cách giải mã khi chip nhận cấu hình | SRC-19 | `platform/device/src/tmp102.cpp` | `tmp102_apply_rate_extended_shutdown_and_decoding` (+ mutation) | `VER` |
| DEV-101 | Nhóm cổng số: `IDigitalInputs` / `IDigitalOutputs` (bit i = kênh i, ≤ 32), `GpioInputBank` (đảo mức theo mask), `GpioOutputBank` (ghi theo mask, thread-safe) | SRC-101 | `platform/device/include/device/digital_io.hpp` | `digital_io_banks` | `VER` |
| DEV-102 | Giải mã khung IMU theo bảng `ImuFormat` (offset, độ rộng, endian, LSB, gia số/tốc độ, byte nhận dạng, checksum Sum16/NegSum16/CRC X.25); định dạng tham khảo `ln200`, `hg1700` | SRC-101 | `platform/device/include/device/imu.hpp`, `src/imu_format.cpp` | `imu_decode_formats` (khung mẫu tự dựng – **chưa đối chiếu ICD**, DEF-105) | `VER` |
| DEV-103 | Driver `HdlcImu` không thread: `read(sample, timeout)` chờ một khung hợp lệ (FCS phần cứng hoặc phần mềm), bỏ khung lỗi, thống kê khung/lỗi/tần số; dùng với `BlockingSensorTask` | SRC-101, DD-05 | `platform/device/include/device/hdlc_imu.hpp` | `hdlc_imu_driver_counters_and_software_fcs`, `hdlc_imu_blocking_read_with_sensor_scheduler` | `VER` |
| DEV-104 | Bộ giải mã NMEA 0183 (`NmeaParser`): nhận từng byte, bắt buộc checksum, GGA + RMC mọi talker, số nguyên (lat/lon 1e-7 độ, giờ ms, ngày, thời gian UNIX), chịu rác nhị phân / câu quá dài | SRC-102 | `platform/device/include/device/nmea.hpp` | `nmea_gga_rmc_reference_sentences`, `nmea_hemispheres_talkers_and_invalid_fix`, `nmea_robustness` | `VER` |
| DEV-105 | `NmeaFixParser`: gom câu NMEA thành **một fix mỗi epoch** – Parser của `StreamSensorTask` (`bool feed(byte, GnssFix&)`); GGA ra fix, RMC chỉ ra fix khi không có GGA (chưa thấy GGA, hoặc ≥ 2 RMC từ GGA cuối) – không cần đồng hồ; `GnssFix` là kiểu trivial (đi qua `Topic`) | SRC-106, SNS-004 | `platform/device/include/device/nmea.hpp` | `nmea_fix_parser_one_fix_per_epoch`, `nmea_fix_parser_as_stream_sensor_task` | `VER` |

## 9. Mạng TCP/IP – NET

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| NET-001 | API IPv4: `TcpListener`, `TcpConnection`, `UdpSocket`; timeout trên mọi thao tác; không heap | SRC-09 | `platform/net/include/net/net.hpp` | `net_endpoint_parse`, `net_tcp_loopback_send_receive_close`, `net_udp_loopback` | `VER` |
| NET-002 | Port `posix` (BSD socket, QNX link `libsocket`); target không mạng để trống `EP_NET_PORT` → sản phẩm tự bỏ kênh mạng | SRC-09, SRC-11 | `platform/net/ports/posix/` | `test_net.cpp` (host, A53, QNX-shim) | `VER` |
| NET-004 | Port `lwip` (lwIP 2.x socket API) cho MCU | SRC-09 | `platform/net/ports/lwip/` | Chỉ kiểm tra cú pháp với header lwIP, chưa chạy | `CMP` |
| NET-003 | Kết nối bị đóng phía bên kia không làm chết tiến trình (SIGPIPE) | SRC-11 | `MSG_NOSIGNAL` / `SIGPIPE` ignore (QNX) | Review | `IMP` |
| NET-101 | Port `lwip` không đọc `errno` (BSP Xilinx `LWIP_PROVIDE_ERRNO` ghi biến errno riêng): `connect` không chặn kiểm tra kết quả bằng `select` + `SO_ERROR` + `getpeername`; send/recv/recvfrom chỉ dựa vào giá trị trả về | SRC-112 | `platform/net/ports/lwip/net_lwip.cpp` | Job CI `r5-net` (link với lwip220 của Xilinx); chưa chạy trên phần cứng | `CMP` |

## 10. Messaging – MSG

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| MSG-001 | `Event`: id, size, timestamp, payload inline ≤ `EP_CFG_EVENT_PAYLOAD_SIZE` (trivially copyable, kiểm tra lúc biên dịch), `Buffer` tùy chọn; copy theo giá trị | SRC-05 | `messaging/include/messaging/event.hpp` | `event_bus_routes_by_id_and_wildcard` | `VER` |
| MSG-002 | Dải EventId theo lớp: `kSystemBase` 0x0000–0x00FF (runtime), `kServiceBase` 0x0100–0x0FFF (services), `kAppBase` 0x1000–0xFFFE (business), `kAny` 0xFFFF | SRC-08 | `event.hpp` | Review | `RULE` |
| MSG-003 | `EventBus` pub/sub đồng bộ, gọi listener ngoài vùng khóa, wildcard `kAny`, bảng subscriber tĩnh | SRC-01 | `event_bus.hpp` | `event_bus_routes_by_id_and_wildcard` | `VER` |
| MSG-004 | `Buffer` đếm tham chiếu: chia sẻ không copy, tự trả về pool khi tham chiếu cuối hủy; allocator thay được, thống kê `PoolStats` | SRC-05 | `buffer.hpp`, `buffer_allocators.hpp` | `buffer_reference_counting_shares_memory`, `buffer_released_after_bus_queue_and_listeners`, `buffer_lifecycle_through_module_manager` | `VER` |
| MSG-005 | `Topic<T>`: giá trị mới nhất cho dữ liệu tần số cao; seqlock trên atomic (acquire/release, không fence riêng); một bên ghi, nhiều bên đọc; không bản chụp rách | SRC-13, DD-04 | `topic.hpp` | `topic_latest_value_and_stamp`, `topic_concurrent_readers_never_see_torn_values`, TSan | `VER` |
| MSG-006 | `Topic::read()` giới hạn số lần thử, trả `Busy` thay vì quay vô hạn (tránh treo trên RTOS đơn lõi); bộ đếm không quay về 0 | SRC-13 | `topic.hpp` | Review + mutation (VER-009) | `VER` |
| MSG-007 | EventBus không gọi được từ ISR; ISR dùng `utils::RingBuffer` rồi thread phát event | SRC-01 | Quy ước | – | `RULE` |
| MSG-008 | Pool block của `Buffer` lock-free: stack chỉ số với đầu là atomic 32 bit {tag 16 bit chống ABA, chỉ số}, liên kết trong mảng riêng (không đọc vào block đã bị lấy); thống kê atomic; ≤ 65534 block/pool. CPU không có atomic 32 bit lock-free (Nios II): vùng găng như trước (`EP_BLOCKPOOL_LOCKED` ép nhánh này để kiểm thử) | SRC-26 | `messaging/src/buffer.cpp`, `buffer_allocators.hpp` | `buffer_pool_lock_free_concurrent_take_give` (4 thread × 20000, TSan, cả nhánh vùng găng; + 2 mutation) | `VER` |

Event đang dùng: `sys::kSystemStarted/kSystemShutdown` · `svc::evt::kParamChanged` (+1), `kSensorFault` (+2),
`kSensorRecovered` (+3), `kOutputSafe` (+4), `kOutputResumed` (+5), `kParamsLoaded` (+6) · `app::events::kTemperature` (+1),
`kSensorFault` (+2), `kSensorRecovered` (+3), `kAlarmStateChanged` (+4), `kAlarmAckRequest` (+5), `kTemperatureBatch` (+6).

## 11. Services – SVC

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| SVC-001 | `ParamStore`: đăng ký tham số (id, tên, mặc định, min/max, đơn vị), kiểm tra miền, phát `kParamChanged`, lưu NV có magic/version/CRC32; nạp bỏ qua giá trị ngoài miền/tham số lạ; sau mỗi `load()` phát `kParamsLoaded` (kèm kết quả) vì nạp đặt giá trị im lặng | SRC-01, SRC-19 | `services/src/param_store.cpp` | `param_store_validation_and_events`, `param_store_persistence_with_crc`, `sensor_param_binding_applies_saved_and_changed_params_immediately` | `VER` |
| SVC-002 | `ParamStore` tuần tự hóa save/load (CLI + Modbus cùng lưu không hỏng NV; save sau luôn ghi giá trị mới hơn) | SRC-10 | `param_store.cpp` (`nv_mtx_`) | `param_store_concurrent_saves_keep_nv_valid` (+ mutation) | `VER` |
| SVC-003 | `CommandService`: bảng lệnh tĩnh, phản hồi qua `CommandReply`, tách tham số tại chỗ (không `strtok_r`), `help`; handler chạy trên thread kênh gọi | SRC-01, SRC-10 | `command_service.cpp` | `cli_protocol_line_editing_and_dispatch` | `VER` |
| SVC-004 | Lệnh `param list/get/set/save/reset` | SRC-01 | `param_cli.cpp` | Firmware mô phỏng | `IMP` |
| SVC-005 | `Logger`: mức log, nhiều sink (≤ `EP_CFG_LOG_SINKS`), loại bỏ mức thấp lúc biên dịch (`EP_CFG_LOG_LEVEL`) | SRC-01 | `logger.cpp` | Gián tiếp qua các test | `IMP` |
| SVC-006 | `LedService`: mặt tiền cho nghiệp vụ (`set/get` theo `LedId`, mẫu Off/On/BlinkSlow/BlinkFast/Heartbeat); bên dưới là **một** `LedOutput` loại Indicator, thread 50 ms cho mọi LED; nghiệp vụ không biết chân GPIO | SRC-01, SRC-18 | `services/src/led_service.cpp` | `test_led_output.cpp` (3 test); firmware QNX-shim/Nios-shim (đếm cạnh thanh ghi) | `VER` |
| SVC-007 | Lệnh `sys info / modules / sensors / outputs / tasks / buffers / log / reboot / quit` | SRC-01 | `app/runtime/src/system.cpp` | Firmware mô phỏng | `IMP` |
| SVC-101 | `SerialPortBank` (`ISerialPorts`): mỗi cổng một thread, chế độ đổi lúc chạy Off / Loopback (khung thử 18 B có seq + CRC; PASS/TIMEOUT/MISMATCH/OPEN-ERR; nối chéo cặp cổng) / Stream (ring buffer, ghi từ thread khác, đổi baud) / External; priority/stack theo cổng | SRC-101 | `services/include/services/serial_port_bank.hpp` | `serial_bank_loopback_stream_and_pairs`, `serial_bank_cross_pair_pass` | `VER` |
| SVC-102 | ~~`GnssReceiver` (`IGnssReceiver`): thread riêng trên cổng Stream, giải mã NMEA, tap thô, hàng đợi lệnh~~ – **đã bỏ** (SRC-107), thay bằng SVC-104 + `StreamSensorTask<NmeaFixParser>` (DEV-105) + worker `gnss_tx` của `GnssBringup` | SRC-102, SRC-103, SRC-107 | – | – | `DROP` |
| SVC-103 | `DigitalOutputs`: nhóm cổng số ra (`device::IDigitalOutputs`) là **một** `Output<{mask, value}>` loại Actuator, chế độ trực tiếp; an toàn = tắt mọi kênh (khởi động, disarm/failsafe, deadman, tắt máy); chưa arm → `Busy`; `set()` từ chối kênh không tồn tại (`InvalidArg`), đếm lỗi ghi | SRC-105, DD-06, ACT-003 | `services/include/services/digital_outputs.hpp` | `digital_outputs_is_a_safe_actuator` | `VER` |
| SVC-104 | `SerialStreamPort`: `hal::IUart` trên một cổng Stream của `ISerialPorts` – `read()` chờ tối đa timeout (thăm dò), trả 0 **ngay** khi cổng không còn Stream (task cảm biến nghỉ, không tranh byte với loopback); `write()` chỉ khi Stream; `open()` đặt Stream + baud; tap byte thô một-đọc | SRC-107, SNS-004 | `services/include/services/serial_stream_port.hpp` | `serial_stream_port_reads_taps_and_yields_to_loopback`, `gnss_sensor_task_over_serial_stream_port` | `VER` |
| SVC-105 | `SerialPortBank`: cổng sau mux (`PortConfig::mux`/`mux_channel`) – nhóm theo mux, mỗi lần thử loopback là một giao dịch trong khóa của nhóm (chọn kênh, mở/đặt baud của cổng, bỏ byte cũ, gửi, chờ); cổng Stream ghim kênh (cổng khác bỏ lượt, đếm `skipped`), `write()` chỉ khi đang ghim; không ghép cặp với cổng sau mux | SRC-110, HAL-106 | `services/src/serial_port_bank.cpp` | `serial_bank_muxed_ports_take_turns_and_stream_pins_channel` (TSan sạch) | `VER` |
| SVC-106 | `CanLoopback`: thread riêng, mỗi chu kỳ bỏ khung cũ, gửi khung thử 8 byte (`0xCA`, seq, LFSR, CRC16) rồi chờ khung trả về đúng dữ liệu (+ ID nếu đặt); PASS / TIMEOUT / MISMATCH / OPEN-ERR / BUS-OFF / TX-ERR, độ trễ, khung lạ; đổi tốc độ/ID/bật-tắt lúc chạy | SRC-111 | `services/src/can_loopback.cpp` | `can_loopback_results_and_frame_checks` | `VER` |

## 12. Lấy mẫu cảm biến – SNS

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| SNS-001 | Plug-in: `ISensorTask` là một nguồn dữ liệu; `SensorScheduler` không biết loại cảm biến → thêm cảm biến không sửa scheduler (OCP) | SRC-13 | `services/include/services/sensor_scheduler.hpp` | `sensor_task_adapts_interface_method` | `VER` |
| SNS-002 | **Polling định kỳ** (`SensorTask<Device, Sample, &Device::read>`): lịch không trôi; trễ ≥ 1 chu kỳ → đếm overrun, đặt lại lịch, không chạy dồn; nhiều task chung một thread | SRC-13, SRC-14 | `sensor_scheduler.cpp`, `periodic_schedule.hpp` | `sensor_scheduler_runs_each_task_at_its_period`, `sensor_scheduler_does_not_drift_and_resets_after_overrun` | `VER` |
| SNS-003 | **Read blocking** (`BlockingSensorTask<..., &Device::read(Sample&, timeout)>`): task tự chờ dữ liệu tối đa timeout; timestamp lúc dữ liệu đến; task chặn chiếm trọn nhóm (`add()` từ chối trộn) | SRC-14 | `sensor_scheduler.hpp/.cpp` | `sensor_blocking_task_must_own_its_group`, `sensor_blocking_drdy_fault_recovery_and_stop_latency` | `VER` |
| SNS-004 | **Dòng byte** (`StreamSensorTask<Parser, Sample>`): đọc `hal::IUart`, parser `bool feed(byte, Sample&)`; ghép mẫu bị cắt, publish từng mẫu khi nhiều mẫu một lần đọc, đồng bộ lại sau rác; đọc 0 byte thì dừng (không quay bận) | SRC-14 | `sensor_scheduler.hpp` | `sensor_stream_task_parses_across_reads_and_resyncs`, `sensor_blocking_fast_failure_backs_off` | `VER` |
| SNS-005 | Sức khỏe từng task: ok, lỗi, lỗi liên tiếp, overrun, thời gian đọc dài nhất, lần tốt gần nhất; N lỗi liên tiếp → `kSensorFault`, tốt lại → `kSensorRecovered`; topic giữ giá trị tốt cuối | SRC-13 | `sensor_scheduler.cpp` | `sensor_scheduler_fault_and_recovery_events` | `VER` |
| SNS-006 | Task chặn trả lỗi ngay (không chờ) → nghỉ phần còn lại của timeout (không chiếm CPU); ngủ đủ, không bị cắt ở lát 50 ms | SRC-14 | `sensor_scheduler.cpp` | `sensor_blocking_fast_failure_backs_off` (+ mutation) | `VER` |
| SNS-007 | `SensorHub` do `System` quản lý: khởi động trước module, dừng sau kênh; lỗi khởi động dừng sạch nhóm đã chạy | SRC-13 | `sensor_scheduler.cpp`, `system.cpp` | `sensor_hub_real_threads_and_start_failure_cleanup` | `VER` |
| SNS-008 | Đồng hồ truyền vào được (test tất định); `sample()` nhận đồng hồ | SRC-13 | `SensorScheduler::Config::clock` | Các test SNS dùng đồng hồ giả | `VER` |
| SNS-009 | Kiểm tra tham số: task null, chu kỳ 0, quá `EP_CFG_MAX_SENSOR_TASKS`, start nhóm rỗng | SRC-13 | `sensor_scheduler.cpp` | `sensor_scheduler_validation` | `VER` |
| SNS-010 | Độ phân giải lịch định kỳ 1 ms; nhanh hơn 1 kHz / jitter < 1 ms dùng task chặn chờ ngắt DRDY | SRC-14 | Tài liệu | – | `RULE` |
| SNS-011 | Cấu hình cảm biến **áp dụng ngay** trên thread gọi: `SensorConfigurator<Device, Config, &Device::apply>::configure()` trả kết quả đồng bộ, không chờ nhịp lấy mẫu (chu kỳ 1000 ms vẫn áp dụng trong ~0 ms) | SRC-19, DD-09 | `sensor_scheduler.hpp` | `sensor_config_applies_immediately_not_at_next_tick` | `VER` |
| SNS-012 | Cấu hình và lấy mẫu **không bao giờ** chạm thiết bị cùng lúc (khóa thiết bị theo task, `SensorTaskBase`) | SRC-19, DD-09 | `sensor_scheduler.hpp/.cpp` | `sensor_config_never_interleaves_with_a_read` (+ mutation) | `VER` |
| SNS-013 | Task chặn / dòng byte chờ theo lát `slice_ms()` = max(10 ms, 2 tick), nhả khóa giữa các lát → cấu hình chen vào trong ≤ 1 lát dù timeout dài; driver trả `Timeout` sớm hơn timeout được giao thì vòng lát dừng (không quay bận) | SRC-19 | `sensor_scheduler.hpp` | `sensor_config_reaches_blocking_task_within_a_slice` (1 ms với timeout 500 ms; + mutation), `sensor_blocking_fast_failure_backs_off` | `VER` |
| SNS-014 | Công bằng hai chiều: luồng lấy mẫu nhường khi có cấu hình đang chờ; cấu hình liên tục nhường cho luồng lấy mẫu đang chờ (không bên nào bị bỏ đói) | SRC-19 | `sensor_scheduler.cpp` | `sensor_config_never_interleaves_with_a_read` (cấu hình liên tục 100 ms, `apply` 1 ms: ≥ 10 mẫu – thực đo 21–23; bỏ nhường: 0–1), `sensor_config_reaches_blocking_task_within_a_slice` (bỏ nhường: 54 ms) | `VER` |
| SNS-015 | Chờ khóa thiết bị có giới hạn (`lock_timeout_ms`, mặc định 50 ms): quá hạn → `Busy`, đếm `failures()`; giữ cấu hình hiện hành (`current()`), đếm `applied()` | SRC-19 | `sensor_scheduler.hpp` | `sensor_config_busy_when_device_held_too_long_and_settle_discard` | `VER` |
| SNS-016 | Settling: bỏ `settle_samples` mẫu kế tiếp sau khi đổi cấu hình (`discard_next`), không publish | SRC-19 | `sensor_scheduler.hpp/.cpp` | `sensor_config_busy_when_device_held_too_long_and_settle_discard` (+ mutation) | `VER` |
| SNS-017 | Đổi chu kỳ có hiệu lực ngay: `set_period_ms()` đánh thức scheduler; lần kế tiếp = lần trước + chu kỳ **mới** | SRC-19 | `sensor_scheduler.cpp`, `periodic_schedule.hpp` | `sensor_period_change_takes_effect_immediately` (1000 → 10 ms: mẫu kế tiếp sau ~5 ms; + 2 mutation) | `VER` |
| SNS-019 | `ApplyMode::NextSample`: `configure(cfg, NextSample)` chỉ gửi yêu cầu, trả ngay, không đụng thiết bị; luồng lấy mẫu ghi ở đầu lần lấy mẫu kế tiếp, trước lần đọc (lần đọc đó đã thấy cấu hình mới); trước khi scheduler chạy → ghi ở mẫu đầu tiên; settling áp dụng như Immediate | SRC-20, DD-10 | `sensor_scheduler.hpp` | `sensor_config_next_sample_waits_for_the_tick_and_runs_on_sampler` (chu kỳ 200 ms: ghi sau 179–180 ms, trên luồng lấy mẫu), `sensor_config_next_sample_coalesces_is_superseded_and_settles` (+ mutation) | `VER` |
| SNS-020 | Gộp yêu cầu (mới nhất thắng); trộn với Immediate theo thứ tự gửi (số thứ tự): Immediate thành công hủy NextSample gửi trước, không hủy NextSample gửi sau kể cả khi gửi lúc Immediate đang chờ khóa; ghi lỗi ở nhịp báo qua `last_status()`/`failures()`, không thử lại, giữ cấu hình cũ; mỗi task một bộ cấu hình chờ nhịp (bộ thứ hai → `Busy`) | SRC-20 | `sensor_scheduler.hpp/.cpp` | `sensor_config_next_sample_coalesces_is_superseded_and_settles` (+ 4 mutation) | `VER` |
| SNS-021 | Task chặn / dòng byte: nhịp = lần `sample()` kế tiếp (có dữ liệu hoặc hết timeout), không phải lát 10 ms | SRC-20, DD-10 | `sensor_scheduler.hpp` | `sensor_config_next_sample_on_blocking_task_waits_for_the_next_sample_not_a_slice` (+ mutation) | `VER` |
| SNS-022 | Chia lát theo tick: `slice_ms()` ≥ 2 tick; "driver trả về sớm" chỉ khi sớm hơn mức một tick (`returned_early`) – lần chờ N tick kết thúc ở ranh giới tick không bị coi là lỗi `Timeout` giả | SRC-21 | `sensor_scheduler.hpp/.cpp` | `sensor_slicing_is_tick_aware` (+ 2 mutation), cả bộ test ở tick 10/4 ms | `VER` |
| SNS-023 | `configure()` chờ khóa thiết bị bằng cách block thật (priority inheritance): luồng lấy mẫu priority thấp đang giữ khóa được nâng priority; thời hạn đo theo thời gian | SRC-21, DD-11 | `sensor_scheduler.cpp` | `sensor_config_priority_inversion_is_bounded` (20 ms; cách cũ: `Busy` sau 300 ms), `sensor_config_busy_when_device_held_too_long_and_settle_discard` (hết hạn đúng 20 ms ở tick 1 ms, 18 ms ở tick 10 ms) | `VER` |
| SNS-024 | Báo mẫu mới tùy chọn: `SensorTaskBase::notify_samples(id)` → sau mỗi lần publish phát event `id` (payload `SensorSampleEvent{name, sequence}`) trên EventBus của nhóm, để module xử lý từng mẫu đúng một lần trên thread của nó. Chỉ cho cảm biến nhịp thấp (DD-04); task dòng byte báo NGOÀI khóa thiết bị, một lần mỗi lần đọc | SRC-23 | `sensor_scheduler.hpp/.cpp` | `temperature_monitor_processes_each_sensor_sample_once` (+ 2 mutation) | `VER` |
| SNS-025 | Kết quả cấu hình: `notify_results(bus, id)` → event `SensorConfigResult{name, status, mode, apply_ms}` sau mỗi lần áp dụng, phát NGOÀI khóa thiết bị (Immediate: sau `unlock_device`; NextSample: hook `after_unlock()` của luồng lấy mẫu); `Busy` khi không lấy được khóa. Thời gian Apply: `last_apply_ms()` / `max_apply_ms()` | SRC-24 | `sensor_scheduler.hpp` | `sensor_config_reports_results_outside_device_lock_with_apply_time` (listener chiếm khóa ngay trong lúc nhận event; + 3 mutation) | `VER` |
| SNS-026 | `set_slicing(false)`: task chặn / dòng byte gọi Read một lần cho cả timeout (driver mà mỗi lần Read có tác dụng phụ); khi đó Immediate chờ khóa tới hết timeout → dùng NextSample | SRC-24 | `sensor_scheduler.hpp` | `sensor_slicing_can_be_disabled_per_task` (2 lần Read / 2 mẫu; + mutation) | `VER` |
| SNS-027 | Hủy `SensorConfigurator` an toàn khi luồng lấy mẫu đang chạy: gỡ dưới khóa thiết bị (apply_pending chạy dưới khóa) + chờ lời gọi `after_unlock()` đang dở; yêu cầu treo không được áp dụng sau khi hủy | SRC-24 | `sensor_scheduler.cpp` | `sensor_configurator_can_be_destroyed_while_sampling_runs` (100 lần tạo/hủy khi đang lấy mẫu); gỡ không giữ khóa: TSan báo 3–4 cảnh báo (3/3 lần), ASan không bắt | `VER` |
| SNS-018 | Nối tham số → cảm biến: `SensorParamBinding` (`kParamsLoaded` + `kParamChanged` trong dải id → `configure(cfg, mode)`), `SensorPeriodBinding` (chu kỳ theo tham số); listener trực tiếp. `Immediate`: chặn có giới hạn (`lock_timeout_ms` + thời gian `apply`) – chỉ nối thiết bị có `apply()` ngắn; `NextSample`: không chặn | SRC-19, SRC-20 | `services/include/services/sensor_param_binding.hpp` | `sensor_param_binding_applies_saved_and_changed_params_immediately`, `sensor_param_binding_next_sample_does_not_block_the_publisher` (0 ms khi thiết bị bận 200 ms) (+ mutation) | `VER` |

## 13. Output (bộ chấp hành & chỉ báo) – ACT

> Mã nhóm giữ là `ACT` để không gãy truy vết; tên trong code đã đổi `Actuator` → `Output` (SRC-18).

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| ACT-001 | Output tự chủ `Output<Command>`: tự xử lý phần cứng; bên ngoài chỉ `command()`. Vòng điều khiển nội bộ (vd. PID servo, mẫu LED) nằm trong output | SRC-15, SRC-18 | `services/include/services/output.hpp` | `output_servo_runs_its_own_pid_and_converges` (mô hình động cơ: hội tụ 30.32°/30°, vọt lố 2.9 %) | `VER` |
| ACT-002 | Hai chế độ: **trực tiếp** (`update_period_ms` = 0, ghi ngay trên thread người gọi) và **thread riêng** (lưu lệnh mới nhất, `on_update()` theo lịch không trôi) | SRC-15 | `output.hpp/.cpp` | `output_direct_mode_arm_and_command`, `output_servo_runs_its_own_pid_and_converges` | `VER` |
| ACT-003 | Trạng thái an toàn: ngay sau `product::setup()`; khi tắt máy mọi output (kể cả LED) dừng **đầu tiên** sau kênh; lớp con chỉ viết `write_safe()` | SRC-15, SRC-18 | `system.cpp`, `OutputHub` | `output_hub_supervisor_detects_stall_and_deadman_with_real_threads`, `led_indicator_survives_failsafe_and_turns_off_at_shutdown` | `VER` |
| ACT-004 | Arm/disarm (Actuator): chỉ xuất khi đã arm; lệnh khi chưa arm bị từ chối (`Busy`) | SRC-15 | `output.cpp` | `output_direct_mode_arm_and_command` | `VER` |
| ACT-005 | Deadman `command_timeout_ms`: lệnh quá hạn → an toàn; lệnh mới → tự xuất lại; kiểm tra cả trên thread riêng lẫn supervisor | SRC-15 | `output.cpp` | `output_deadman_forces_safe_and_new_command_resumes`, `output_threaded_deadman_runs_on_own_thread` | `VER` |
| ACT-006 | Thread riêng của **Actuator** kẹt quá `stall_timeout_ms` (mặc định max(4 × chu kỳ, 20 ms)) → thread giám sát độc lập ép an toàn và **chốt** tới khi arm lại; cảnh báo nếu priority giám sát ≤ priority thread actuator | SRC-15 | `OutputHub` | `output_hub_supervisor_detects_stall_and_deadman_with_real_threads` | `VER` |
| ACT-007 | Sau khi `force_safe()` trả về, không có lần ghi giá trị khác an toàn nào (kiểm tra quyền và ghi phần cứng chung một vùng khóa) | SRC-15 | `output.hpp/.cpp` | `output_direct_no_output_after_force_safe_returns` (stress, + mutation) | `VER` |
| ACT-008 | Sự kiện `kOutputSafe` (kèm lý do) / `kOutputResumed`; `sys outputs` (loại, chế độ, trạng thái, thống kê, giám sát) | SRC-15, SRC-18 | `output.cpp`, `system.cpp` | Test ACT-004/005 kiểm tra event; firmware mô phỏng | `VER` |
| ACT-009 | `OutputHub` khởi động lỗi → mọi output về an toàn, không còn thread | SRC-15 | `output.cpp` | `output_hub_start_failure_leaves_everything_safe` | `VER` |
| ACT-010 | Output nhiều kênh cần đồng bộ (motor) dùng một output với lệnh nhiều kênh | DD-06 | Hướng dẫn; `LedOutput` là ví dụ | – | `RULE` |
| ACT-011 | Giới hạn: thread kẹt **đang ghi phần cứng** thì lần ghi đó không ngắt được; về an toàn ở chu kỳ kế tiếp. Motor cần watchdog/enable phần cứng độc lập | SRC-15 | Tài liệu | Test ACT-006 (phần "tỉnh lại") | `RULE` |
| ACT-012 | Phân loại `OutputClass`: **Actuator** (mặc định: arm, chốt khi kẹt, `disarm_all()` tắt) / **Indicator** (luôn được xuất, `disarm_all()`/failsafe **không** tắt, không giám sát kẹt); cả hai về an toàn khi tắt máy | SRC-18, DD-08 | `output.hpp/.cpp` | `output_classes_failsafe_and_stall_policy_differ`, `led_indicator_survives_failsafe_and_turns_off_at_shutdown` | `VER` |
| ACT-013 | `OutputHub` chỉ tạo thread giám sát khi có output cần giám sát (actuator hoặc deadman) – sản phẩm chỉ có LED không tốn thêm thread/stack | SRC-18 | `output.cpp` | `led_indicator_survives_failsafe_and_turns_off_at_shutdown` (đếm thread); firmware thermo_pro: 7 thread, pool 23552 B như trước | `VER` |
| ACT-014 | LED là một output loại Indicator (`LedOutput`, một thread 50 ms cho mọi LED, lệnh = mẫu của từng LED); `LedService` giữ API cũ cho nghiệp vụ; hai nơi đặt hai LED khác nhau không ghi đè nhau | SRC-18 | `services/include/services/led_service.hpp` | `led_output_is_an_indicator_driving_all_leds_in_one_frame`, `led_patterns_levels` | `VER` |
| ACT-015 | `force_safe()` chờ khóa I/O ≤ 5 ms bằng cách block thật (priority inheritance) thay vì 5 lần thử + ngủ 1 ms (ở tick < 1 kHz trước đây chỉ kéo dài vài µs) | SRC-21, DD-11 | `services/src/output.cpp` | `output_force_safe_wins_priority_inversion` (ghi an toàn sau 2 ms; cách cũ: không kịp) | `VER` |

## 14. Application runtime – APP

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| APP-001 | `IModule`: `on_init/on_start/on_stop/on_event/on_tick/worker()`; bảng thread: init/start/stop + event/tick trên thread "app", job/worker_tick trên worker, `on_command` trên thread kênh | SRC-01, SRC-12 | `app/runtime/include/app/module.hpp` | `module_manager_dispatches_events_and_ticks` | `VER` |
| APP-002 | `ModuleManager` (Active Object): nhận mọi event qua `kAny` → hàng đợi `EP_CFG_APP_QUEUE_DEPTH` (`kNoWait`, đầy thì bỏ + đếm); giao cho mọi module theo thứ tự đăng ký; module không cần khóa | SRC-01 | `module_manager.cpp` | `module_manager_dispatches_events_and_ticks`, `buffer_lifecycle_through_module_manager` | `VER` |
| APP-003 | `on_tick` theo `tick_period_ms()` (0 = không tick), đổi được lúc chạy; lịch **không trôi** (`svc::PeriodicSchedule`: mốc kế tiếp = mốc trước + chu kỳ), lỡ trọn chu kỳ → đếm overrun (`sys modules`), không chạy dồn; đổi chu kỳ: lần kế tiếp = lần trước + chu kỳ mới; super-loop gọi `process()` không qua `start()`: tick đầu ngay | SRC-01, SRC-25 | `module_manager.cpp` | `module_manager_dispatches_events_and_ticks`, `module_manager_ticks_do_not_drift` (20 ms + 6 ms việc: trung bình 20.0 ms; lịch cũ ~26 ms), `module_manager_tick_overrun_is_counted_not_replayed` (+ 3 mutation) | `VER` |
| APP-008 | Làn ưu tiên: `ModuleManager::add_priority_event(id)` (≤ `EP_CFG_APP_MAX_PRIO_EVENTS` = 12) → hàng đợi riêng `EP_CFG_APP_PRIO_QUEUE_DEPTH` (8), xử lý TRƯỚC event thường, vẫn qua khi làn thường đầy; mất ở làn ưu tiên đếm riêng (`sys info`). System đăng ký `kSensorFault/Recovered`, `kOutputSafe/Resumed`, `kSystemShutdown`; sản phẩm nhiệt thêm lỗi cảm biến / cảnh báo | SRC-25 | `module_manager.hpp/.cpp`, `system.cpp`, `products/*` | `module_manager_priority_lane_survives_full_queue` (+ 2 mutation) | `VER` |
| APP-004 | `ModuleWorker<Depth>` tùy chọn: thread riêng, hàng đợi tĩnh, `post()` không chặn (đầy → đếm), `on_job`, `on_worker_tick` lịch không trôi, đổi chu kỳ lúc chạy; khởi động sau mọi `on_start`, dừng trước `on_stop`; sản phẩm ghi đè cấu hình | SRC-12 | `module_worker.hpp/.cpp` | `test_module_worker.cpp` (6 test) | `VER` |
| APP-005 | `on_command` không sửa trạng thái module trực tiếp: đọc atomic/ParamStore hoặc publish event | SRC-01 | Quy ước (vd. `AlarmController`) | Review | `RULE` |
| APP-006 | `StateMachine` dùng hàm thành viên làm trạng thái, có Entry/Exit | SRC-01 | `state_machine.hpp` | Gián tiếp qua `test_alarm_controller.cpp` | `VER` |
| APP-007 | `System::init`: board → services → link → device → LED vào OutputHub → product setup → output an toàn → `on_init` → nạp NV → cảm biến → output → module → kênh → `kSystemStarted` → `end_startup()`. Dừng: kênh → output (kể cả LED) → cảm biến → module | SRC-01, SRC-07 | `system.cpp` | Firmware mô phỏng, các test start-failure | `VER` |

## 15. Truyền thông – COMM

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| COMM-001 | Tách vận chuyển (`IByteStream`) và giao thức (`IProtocol`); `LinkManager` quản lý kênh (≤ `EP_CFG_COMM_MAX_CHANNELS`), mỗi kênh một thread RX và danh sách giao thức cho phép (≤ `EP_CFG_COMM_MAX_PROTOCOLS`) | SRC-03 | `communication/link/` | `link_manager_switches_protocol_at_runtime` | `VER` |
| COMM-002 | Bốn mức chọn giao thức: lúc build (sản phẩm), tham số `comm.<kênh>` (`0` off, `1` auto, `2` CLI, `3` Modbus RTU, `4` MAVLink), lệnh `link set`, qua chính giao thức (Modbus holding 6/7); `auto` nhận dạng bằng `probe()` | SRC-03 | `link_manager.cpp`, `protocol.hpp` | `link_manager_switches_protocol_at_runtime`, `cli_protocol_probe`, `modbus_probe_requires_valid_frame`, `mavlink_gcs_link_supervision_and_probe` | `VER` |
| COMM-003 | CLI: soạn dòng, byte nhị phân reset dòng, echo cấu hình được (`EP_CFG_CLI_ECHO`) | SRC-03 | `communication/cli/` | `cli_protocol_line_editing_and_dispatch` | `VER` |
| COMM-004 | Modbus RTU slave: FC 03, 04, 05, 06, 16; CRC16; đồng bộ lại khung sau rác; bảng ánh xạ input/holding/coil ở sản phẩm; ghi thanh ghi đi qua ParamStore | SRC-03 | `communication/modbus/`, `products/thermo_pro/modbus_map.cpp` | `test_modbus.cpp` (5 test), pty master (VER-007) | `VER` |
| COMM-005 | MAVLink v1: HEARTBEAT, PARAM_REQUEST_READ/LIST, PARAM_VALUE, PARAM_SET, COMMAND_LONG/ACK, NAMED_VALUE_FLOAT, STATUSTEXT; CRC_EXTRA; parser đồng bộ lại; giám sát liên kết GCS | SRC-09 | `communication/mavlink/`, `products/thermo_pro/mavlink_map.cpp` | `test_mavlink.cpp` (6 test), client độc lập (VER-007) | `VER` |
| COMM-006 | Luồng mạng: `TcpServerStream` (phiên), `TcpClientStream` (tự kết nối lại), `UdpStream` (trả lời người gửi) | SRC-09 | `communication/net/` | `net_tcp_server_stream_sessions`, `net_tcp_client_stream_reconnects`, `net_udp_stream_remote_and_reply_to_sender` | `VER` |
| COMM-007 | Ánh xạ miền ↔ đường truyền ở sản phẩm; `communication` không biết module nghiệp vụ | SRC-03, DD-02 | `products/*/..._map.cpp` | Review | `RULE` |
| COMM-101 | ~~MAVLink v2 (`ep_proto_mavlink2`)~~ – **đã bỏ** (SRC-108): thay bằng COMM-103 trên giao thức v1 | SRC-03, SRC-101, SRC-108 | – | – | `DROP` |
| COMM-102 | ~~Dialect `bringup` cho MAVLink v2 (62000–62005, struct viết tay)~~ – **đã bỏ** (SRC-108): thay bằng COMM-104 | SRC-101, SRC-102, SRC-108 | – | – | `DROP` |
| COMM-103 | MAVLink v1 mở rộng được bằng dialect của sản phẩm: `Map::messages` (`MessageSet`: danh sách `MessageInfo` hoặc bảng 256 phần tử `MAVLINK_MESSAGE_LENGTHS`/`CRCS` của mavgen) cho parser/encode/probe; `Map::dialect` (`IDialect::on_event` / `on_message`, gửi qua `Sender` thread-safe); adapter header-only `mavlink/mavgen.hpp` (`to_message()` → `mavlink_msg_<x>_decode()`, `EP_MAVGEN_SEND`, `send_message()`); sản phẩm không có dialect giữ nguyên | SRC-108, COMM-005, DD-101 | `communication/mavlink/include/mavlink/{dialect,mavgen}.hpp` | `bringup_mavlink_v1_*`, `test_mavlink.cpp` | `VER` |
| COMM-104 | Dialect `bringup` v1: bản tin 180–186 (BRINGUP_STATUS, SERIAL_LOOPBACK_STATUS, IO_STATUS (+`output_state`), OUTPUT_SET, IMU_DATA, GNSS_FIX, CAN_LOOPBACK_STATUS) + GPS_RAW_INT, SERIAL_CONTROL, STATUSTEXT, NAMED_VALUE_FLOAT từ `common_subset.xml` (enum MAV_CMD/MAV_RESULT/SERIAL_CONTROL…); mã C mavgen ở `communication/mavlink/dialects/bringup/generated` (`ep_mavlink_bringup`, include SYSTEM) | SRC-108, DD-101, DD-103 | `tools/mavlink/bringup.xml`, `communication/mavlink/dialects/bringup/`, `products/hw_bringup/mavlink_dialect.cpp` | `bringup_mavlink_v1_telemetry_decodes_with_mavgen_library`, `bringup_mavlink_v1_accepts_mavgen_packed_messages`, ctest `mavlink_dialect_check` | `VER` |
| COMM-105 | `WebServerStream` (`IByteStream`): một cổng TCP phục vụ tài nguyên tĩnh nhúng (`WebAsset`, gzip, GET/HEAD; 400/404/405/426) và nâng cấp WebSocket RFC 6455 ở `ws_path`; khung nhị phân ↔ luồng byte của `LinkManager` (MAVLink); client phải mask (không → đóng 1002), ping/pong, close; một client: client mới thay client cũ (đóng 4001); bộ đệm tĩnh, không heap | SRC-112 | `communication/net/{include/comm/web_stream.hpp,src/web_stream.cpp}` | `net_web_stream_http_assets_and_websocket` | `VER` |

## 16. Utils – UTIL

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| UTIL-001 | CRC32, CRC16-CCITT, CRC16-Modbus, CRC16-MCRF4XX (MAVLink, có CRC_EXTRA); tính nối tiếp được | SRC-02 | `utils/include/utils/crc.hpp` | `utils_crc_known_vectors` | `VER` |
| UTIL-002 | Định dạng fixed-point không dùng `printf %f` | SRC-02 | `fixed_point.hpp` | `utils_format_fixed` | `VER` |
| UTIL-003 | `RingBuffer<T,N>` SPSC lock-free (ISR → thread) | SRC-02 | `ring_buffer.hpp` | `utils_ring_buffer_spsc` | `VER` |
| UTIL-101 | CRC-16/X-25 (FCS-16 HDLC/SDLC) | SRC-101 | `crc.hpp` (`crc16_x25`) | `utils_crc_known_vectors` | `VER` |
| UTIL-102 | SHA-1 + base64 (khóa `Sec-WebSocket-Accept`) | SRC-112 | `utils/{include/utils/sha1.hpp,src/sha1.cpp}` | `utils_sha1_base64_vectors` (vector FIPS 180 + RFC 6455) | `VER` |

## 17. Target & toolchain – TGT

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| TGT-001 | `linux_sim`: mô phỏng trên PC (`--run-for`, Ctrl+C, NVRAM file) | SRC-01 | `cmake/targets/linux_sim.cmake`, `platform/target/linux_sim/` | Toàn bộ test + firmware | `VER` |
| TGT-002 | STM32F407 + FreeRTOS / uC/OS-II / uC/OS-III (CubeMX) | SRC-01, SRC-06 | `cmake/targets/stm32f4_*.cmake` | Chưa biên dịch với ARM toolchain; OSAL uC/OS chạy trên kernel giả lập | `REF` |
| TGT-003 | Zynq UltraScale+ APU – `zynqmp_a53_linux` (PetaLinux/Yocto), `SCHED_FIFO`, `mlockall` | SRC-10 | `cmake/targets/zynqmp_a53_linux.cmake` | Cross build; test + firmware dưới qemu-aarch64 | `SIM` |
| TGT-004 | Zynq UltraScale+ RPU – `zynqmp_r5_freertos` (BSP Vitis) | SRC-10 | `cmake/targets/zynqmp_r5_freertos.cmake` | Firmware **link đủ** với driver embeddedsw (gpiops, uartps, iicps, scugic, ttcps) + kernel FreeRTOS R5 (stub `xparameters.h`/`FreeRTOSConfig.h`/`bspconfig.h` trong `tools/sim/r5`); job `r5`. Đính chính: trước PR này báo "chỉ thiếu symbol nội bộ BSP" là sai – `port.c` của FreeRTOS R5 không biên dịch được (thiếu `xscugic.h`) và lỗi bị bộ lọc output che | `CMP` |
| TGT-005 | QNX Neutrino 7.1 / 8.0 – `qnx` (aarch64le, x86_64), mọi board có BSP QNX | SRC-11 | `cmake/targets/qnx.cmake`, `platform/target/qnx/` | Biên dịch trên Linux với `hw/i2c.h` thật + lớp giả lập; **chưa qcc, chưa QNX thật** | `SIM` |
| TGT-006 | Toolchain: `arm-none-eabi`, `armr5-none-eabi` (đổi tiền tố bằng `EP_ARMR5_PREFIX`; cờ CPU trong target để không mất khi tự đặt `CMAKE_CXX_FLAGS`), `aarch64-linux-gnu` (+ qemu), `qnx` (`QNX_HOST`/`QNX_TARGET`, `EP_QNX_ARCH`), `nios2-elf` (`EP_NIOS2_PREFIX`) | SRC-10, SRC-11, SRC-17 | `cmake/toolchains/` | Build tương ứng (nios2-elf: chưa có toolchain) | `SIM` |
| TGT-007 | Intel Nios II + uC/OS-II – `nios2_ucos2` (BSP UCOSII): không gọi lại `OSInit()` (BSP đã gọi trước `main`), tick do BSP; cờ CPU / định nghĩa / thư viện BSP đọc từ `public.mk`; `OS_LOWEST_PRIO` thiếu → lỗi build có chỉ dẫn | SRC-17 | `cmake/targets/nios2_ucos2.cmake`, `platform/target/nios2_ucos2/` | Biên dịch bằng g++ host với header BSP thật; chạy trên kernel + HAL giả lập; **chưa nios2-elf-gcc, chưa FPGA** | `SIM` |
| TGT-101 | `linux_cpu`: CPU Linux thật của bo bring-up (`EP_HAL_COMMON` posix;linux, TCP/IP, `SCHED_FIFO` qua `EP_POSIX_REALTIME`), chạy như dịch vụ systemd | SRC-101 | `cmake/targets/linux_cpu.cmake`, `platform/target/linux_cpu/` | Build + toàn bộ test; firmware trên pty (VER-102) | `SIM` |
| TGT-102 | R5 + FreeRTOS: Ethernet PS (GEM, `xemac_add`) + lwIP của BSP (`lwip220`/`lwip213`, chế độ socket) bật bằng `-DEP_ZYNQMP_R5_NET=ON` (→ `EP_NET_PORT=lwip`); `lwip_init()` trong task init trước `app_main`, thread `net` thêm netif/thread nhận gói/DHCP tùy chọn; IP/MAC/EMAC cấu hình bằng macro `EP_ZYNQMP_R5_*` | SRC-112 | `platform/target/zynqmp_r5_freertos/net_emacps.cpp`, `cmake/targets/zynqmp_r5_freertos.cmake` | Job CI `r5-net` (link đủ, 0 cảnh báo); chưa chạy trên phần cứng | `CMP` |

## 18. Sản phẩm – PROD

| Mã | Yêu cầu | Nguồn | Hiện thực | Kiểm chứng | Trạng thái |
|---|---|---|---|---|---|
| PROD-001 | `thermo_pro`: nhóm cảm biến `snsr_env` (TMP102, 500 ms, priority 13, 3 lỗi → fault) + TemperatureMonitor (lọc 4, lô 20 mẫu), AlarmController (cảnh báo 60.0 °C, cao 75.0 °C, trễ 2.0 °C, chốt), StatsReporter (worker priority thấp); kênh console (CLI/Modbus), aux (Modbus/MAVLink/CLI), tcp 5760 (MAVLink/Modbus/CLI), udp 14550 (MAVLink); pool Buffer 64×16, 512×8, 2048×4; stack pool 26 KB | SRC-03, SRC-09, SRC-12 | `products/thermo_pro/` | Toàn bộ test (cấu hình mặc định), firmware mô phỏng, pty Modbus, MAVLink TCP | `VER` |
| PROD-002 | `thermo_lite`: 2 module + nhóm cảm biến `snsr` (2000 ms), chỉ CLI console, pool Buffer 128×4, stack pool 10 KB, tối đa 6 thread, log mức 2 | SRC-01 | `products/thermo_lite/` | Toàn bộ test với cấu hình lite | `VER` |
| PROD-003 | Module nghiệp vụ tái sử dụng: `TemperatureMonitor` (KHÔNG đọc phần cứng: nhận mẫu từ `Topic` + `kTemperatureRaw`; chu kỳ `temp.period_ms` áp lên task cảm biến; offset, cửa sổ lọc, lô mẫu qua Buffer với timestamp lúc đọc; chuyển tiếp fault/recovered của đúng task), `AlarmController` (Normal/Warning/Alarm/Fault, trễ, chốt, xác nhận, LED). Nối cảm biến: `app::temperature_source()` | SRC-01, SRC-23 | `app/business/` | `alarm_thresholds_hysteresis_and_latch`, `alarm_runtime_reconfiguration_and_fault`, `test_temperature_monitor.cpp` (4 test, + 4 mutation) | `VER` |
| PROD-004 | Tham số: `0x10xx` nhiệt độ, `0x11xx` cảnh báo, `0x0200 + i` `comm.<kênh>`, `0x8000+` riêng sản phẩm | SRC-01 | `app/business/app_params.hpp`, `link_manager.hpp` | Review | `RULE` |
| PROD-101 | `hw_bringup`: bring-up phần cứng qua MAVLink v1 + dialect mavgen (serial + UDP 14560) – yêu cầu chi tiết, có mã riêng (SER/GNS/DIO/IMU/MAV…) ở `products/hw_bringup/REQUIREMENTS.md` | SRC-101, SRC-102, SRC-108 | `products/hw_bringup/` | Test module + dialect; firmware mô phỏng + công cụ `tools/mavlink/bringup_gcs.py`, pymavlink | `VER` |
| PROD-102 | Module bring-up tái sử dụng (chỉ chính sách): `SerialBringup` (loopback, vai trò cổng), `GnssBringup` (cửa sổ phát hiện → loopback, fix/thô/lệnh), `IoBringup` (DI; DO qua `svc::DigitalOutputs`: tự arm theo `io.do_arm`, arm/disarm theo yêu cầu, báo khi DO bị ép an toàn), `ImuBringup` (đọc `Topic` của nhóm `SensorScheduler`) | SRC-101, SRC-103 | `app/business/*_bringup/` | `serial_bringup_loopback_report_and_roles`, `gnss_bringup_*`, `io_bringup_outputs_and_inputs`, `imu_bringup_reports_samples_and_failures` | `VER` |
| PROD-103 | Tham số bring-up `0x12xx` (`ser.*` 0x1201–0x1203, `gnss.*` 0x1211–0x1213, `io.*` 0x1221–0x1222, `imu.*` 0x1231–0x1232), tên ≤ 16 ký tự (PARAM_* MAVLink) | SRC-101 | `app/business/app_params.hpp` | Review | `RULE` |
| PROD-104 | `CanBringup`: tham số `can.*` (0x1241–0x1247), `kCanStatus` mỗi `can.report_ms`, thông báo PASS↔FAIL (≤ 1 / 5 s) và đổi trạng thái bus, CLI `can`; bản tin `CAN_LOOPBACK_STATUS` (186) | SRC-111, SVC-106 | `app/business/can_bringup/`, `products/hw_bringup/mavlink_dialect.cpp` | `can_bringup_params_status_and_notices`, `bringup_mavlink_v1_telemetry_decodes_with_mavgen_library` | `VER` |
| PROD-105 | Giao diện web của `hw_bringup`: trang một file (JS thuần, codec MAVLink v1 riêng, bảng dialect sinh từ `bringup.xml`) nhúng gzip vào firmware (`tools/web/build_web.py` → `web_assets.cpp`); kênh `web` (cổng `EP_BRINGUP_WEB_PORT`: 80, mô phỏng/Linux 8080) song song serial + UDP | SRC-112, COMM-105 | `products/hw_bringup/web/index.html`, `products/hw_bringup/web_assets.*`, `product.cpp` | ctest `web_assets_check`; e2e Playwright trên mô phỏng (VER-105) | `VER` |

## 19. Kiểm chứng – VER

| Mã | Phương pháp | Áp dụng | Trạng thái |
|---|---|---|---|
| VER-001 | Unit test không phụ thuộc ngoài (`tests/test_framework.hpp`), chạy theo từng target (host, qemu-aarch64, QNX-shim); pool stack trả về mốc giữa các test | Mọi lớp | `VER` |
| VER-002 | Sanitizer: ASan + UBSan, ThreadSanitizer (0 cảnh báo là điều kiện merge) | Mọi lớp | `VER` |
| VER-003 | Build và test lại **từ `git archive HEAD`** trước khi push/merge (không dùng cây làm việc) | Mọi PR | `VER` |
| VER-004 | Ma trận target: `tools/ci/verify.sh` – host `-Werror`, ASan/UBSan, TSan, thermo_lite, tick 10/4 ms, pool vùng găng (`locked`), đảo priority (`rt`), port RTOS trên kernel giả lập (`sim-*`, gồm FreeRTOS SMP 2 lõi và uC/OS-II có PIP), QNX-shim, A53 (qemu), R5 (link đủ), Nios II (biên dịch, chạy trên host). CI (`.github/workflows/ci.yml`) chạy cho mỗi push/PR với `STRICT=1` | Mọi PR | `VER` |
| VER-005 | Kernel FreeRTOS / uC/OS-II / uC/OS-III giả lập trên pthread (`tools/sim/{freertos,ucos2,ucos3}`), tick cấu hình được (`EP_SIM_TICK_HZ`, chờ kết thúc ở ranh giới tick): toàn bộ test chạy trên chính port OSAL RTOS. Đưa lại công thức cũ `pdMS_TO_TICKS` vào port FreeRTOS → test hỏng ở 100/250 Hz; `now_ms` cũ hỏng ở 2 kHz (30 check), tương đương ở 100/250 Hz, không phát hiện ở 300 Hz (lệch 10 %: unit test đổi tick bắt) | OSAL-002, OSAL-008 | `SIM` |
| VER-006 | Lớp giả lập QNX (`tools/sim/qnx`): `devctl` với TMP102 giả, `mmap_device_memory` trả vùng nhớ dùng chung theo địa chỉ vật lý, luồng lấy mẫu cạnh thanh ghi; header `hw/i2c.h` thật | HAL-007, TGT-005 | `SIM` |
| VER-007 | Kiểm thử chéo giao thức bằng client độc lập: Modbus master qua pty, trạm mặt đất MAVLink tối giản (thư viện chuẩn, đối chiếu định dạng với pymavlink) | COMM-004/005 | `VER` |
| VER-008 | Fuzz chuỗi cấu hình GPIO (1 triệu chuỗi dưới ASan/UBSan) | HAL-006 | `VER` |
| VER-009 | Mutation test thủ công: cài lỗi có chủ đích, test phải bắt. Kết quả: MMIO 7/7, `QnxI2c` 4/4, worker 3/3, sensor 7/7 + 6/6, actuator 10/10, output class + LED 6/6, PIO Nios II 5/5, flash 2/2 (+1 mutation tương đương), `FdUart` 1/1, cấu hình cảm biến 9/9 + chờ nhịp 10/10, tick + chống đảo priority 8/8 | Các tính năng mới | `VER` |
| VER-010 | Giới hạn công cụ đã biết: TSan của GCC 13 không chặn `pthread_mutex_clocklock` (`try_lock_for`) → port POSIX dùng `pthread_mutex_timedlock` khi build TSan (OSAL-009); code **không** cần "thử + ngủ" nữa | VER-002 | `RULE` |
| VER-011 | Chưa kiểm chứng: CPU ARM thật (thứ tự bộ nhớ yếu), phần cứng thật mọi target, qcc, BSP Vitis hoàn chỉnh, toolchain STM32, `nios2-elf-gcc` + FPGA | – | `PLN` |
| VER-012 | Kiểm chứng Nios II không có toolchain (`tools/sim/nios`, BSP tải bằng `fetch_deps.sh`; job `nios-opencores`, `nios-avalon`, `nios-run`): biên dịch bằng g++ host với header thật của BSP Nios II công khai (DECA: `system.h`, HAL, driver, uC/OS-II bản Nios; driver I2C Avalon từ `hal_altera`, OpenCores từ BSP công khai), builtin nios2 thay bằng stub; chạy firmware với kernel uC/OS-II giả lập + HAL giả (thanh ghi trong bộ nhớ, flash lưu file, TMP102 trên I2C OpenCores, JTAG UART = pty) | TGT-007, HAL-015 | `SIM` |
| VER-013 | Test đảo priority thật (`tests/rt_inversion.hpp`): 3 thread `SCHED_FIFO` trên CPU 0 (giữ khóa 10 / quay CPU 20 / chờ 30); cần quyền `SCHED_FIFO`, không có thì in "skipped". Chạy được trên host và qemu-aarch64 | OSAL-009, SNS-023, ACT-015 | `VER` |
| VER-014 | CI GitHub Actions: 5 job ma trận (host + sanitizer; sản phẩm + tick thô; port RTOS giả lập; QNX + A53; đảo priority bằng `sudo`) + 1 job BSP vendor (tải mã ở commit cố định, cache) | VER-004 | `VER` |
| VER-101 | MAVLink v1 + dialect: test giải khung firmware bằng thư viện C của mavgen (`mavlink_parse_char`) và đưa khung do `mavlink_msg_<x>_pack()` đóng gói vào firmware; firmware mô phỏng đọc bằng pymavlink (dialect sinh bởi mavgen, wire 1.0: 0 lỗi); `tools/mavlink/mavlink_dialect.py --check` (XML ↔ mã sinh ↔ bảng của giao thức) trong ctest | COMM-103, COMM-104 | `VER` |
| VER-102 | Port `linux_cpu` trên pty (ngoài repo): 12 pty, 10 có "giắc" loopback, 1 máy thu GNSS giả, 1 cầu nối GCS ↔ UDP | HAL-102, TGT-101 | `SIM` |
| VER-103 | Job CI `r5-bringup`: `hw_bringup` cho Cortex-R5F với tài nguyên bring-up (`xparameters.h` giả lập có AXI UART Lite, `fetch_deps.sh` thêm driver uartlite) – link đủ, 0 cảnh báo | HAL-108 | `CMP` |
| VER-104 | CAN: test dịch vụ/module với bộ điều khiển giả; firmware mô phỏng ở 5 chế độ thiết bị; GUI (`bringup_gcs.py`) và pymavlink (mavgen wire 1.0) đọc `CAN_LOOPBACK_STATUS`, đổi `can.bitrate` lúc chạy | HAL-110, SVC-106, PROD-104 | `SIM` |
| VER-105 | Giao diện web: trình duyệt headless (Playwright) với firmware mô phỏng – kết nối, 12 cổng serial, heartbeat, arm, DO→DI, 21 tham số + PARAM_SET, CAN, IMU, tab thứ hai thay tab đầu (4001), 0 lỗi console, không cuộn ngang ở bề rộng điện thoại | PROD-105, COMM-105 | `SIM` |
| VER-106 | Job CI `r5-net`: `hw_bringup` + `-DEP_ZYNQMP_R5_NET=ON` cho Cortex-R5F, link với `liblwip220.a` + driver emacps do `fetch_deps.sh` build – link đủ, 0 cảnh báo | TGT-102, NET-101 | `CMP` |

## 20. Lỗi & nợ kỹ thuật đã biết – DEF

| Mã | Mô tả | Ảnh hưởng | Đề xuất | Trạng thái |
|---|---|---|---|---|
| DEF-001 | ~~Spinlock đọc-sửa-ghi của GPIO MMIO quay không nhường CPU~~ – đã sửa: POSIX dùng mutex pthread `PRIO_INHERIT`; bare-metal giữ spinlock (vùng găng vài lệnh; lõi đơn có ngắt dùng chung bank: thay bằng tắt ngắt). Chưa có test đảo priority riêng cho khóa này (khóa nằm trong `modify()`) | HAL-006 | – | `VER` |
| DEF-002 | ~~Lịch `on_tick` của `ModuleManager` là `now + period` → chu kỳ trôi~~ – đã sửa (APP-003) | APP-003 | – | `VER` |
| DEF-003 | ~~POSIX không có priority inheritance~~ (OSAL-009); ~~uC/OS-II PIP theo thứ tự tạo~~ (OSAL-011: theo `MutexKind`, có thu hồi). Còn lại: uC/OS-II mặc định tắt PIP (cần chừa dải priority – sản phẩm bật `EP_UCOS2_MUTEX_PIP_COUNT`); chưa chạy trên kernel thật | PRIO-002 (uC/OS-II) | Bật cho sản phẩm uC/OS-II | `DEF` |
| DEF-004 | ~~`ThreadConfig` không có CPU affinity~~ – đã sửa (OSAL-013) | – | – | `VER` |
| DEF-005 | ~~`PoolAllocator` dùng `CriticalSection` toàn cục~~ – đã sửa: free-list lock-free (MSG-008); CPU không có atomic lock-free vẫn dùng vùng găng (lõi đơn) | MSG-004 | – | `VER` |
| DEF-006 | ~~Luật "device không tạo thread" chưa được build ép buộc~~ – đã sửa (ARCH-005, ARCH-011) | ARCH-005 | – | `VER` |
| DEF-007 | ~~Hàng đợi event của ModuleManager không có làn ưu tiên~~ – đã sửa (APP-008). Còn lại: làn ưu tiên cũng có giới hạn (đầy thì mất, có đếm) | APP-002 | – | `VER` |
| DEF-008 | ~~`TemperatureMonitor::on_tick` đọc I2C (chặn) trên thread "app"~~ – đã sửa: đọc trên thread nhóm cảm biến (PROD-003, SNS-024) | APP-002 | – | `VER` |
| DEF-009 | `Topic`/`SensorScheduler` đã dùng trong cả hai sản phẩm; `Output` dùng qua LED (Indicator). Loại Actuator: `hw_bringup` dùng cho DO (`svc::DigitalOutputs`, nhánh hw_bringup, PLN-101). Còn lại: cấu hình cảm biến (`SensorConfigurator`) chưa có sản phẩm nào dùng | ACT, SNS-011 | Sản phẩm drone / mẫu có actuator | `DEF` |
| DEF-010 | Không xóa được branch trên GitHub từ môi trường phát triển (proxy chặn) – branch `feature/*` cũ còn trên remote | Vận hành | Xóa thủ công; bật "Automatically delete head branches" | `DEF` |
| DEF-011 | Nhường khóa thiết bị (SNS-013/014): nay thử `yield` trước, chỉ ngủ 1 tick khi bên chờ vẫn chưa lấy được khóa (bên chờ priority thấp hơn, mutex không trao quyền thẳng như FreeRTOS). Host: cấu hình task chặn 1 → 0 ms. Ở tick 10 ms cấu hình task chặn vẫn ~8 ms – đó là chờ hết LÁT hiện tại (lát = 2 tick), không phải nhường khóa. Còn lại: nhánh "ngủ 1 tick" không kiểm chứng được trên host (PI futex Linux trao quyền thẳng; kernel giả không có priority) – bỏ nhánh này test vẫn qua | SNS-013/014, RTOS tick > 1 ms | Nhường bằng `yield`/sự kiện "đã lấy khóa" thay vì ngủ; đo trên target thật | `DEF` |
| DEF-012 | Chống đảo priority kiểm chứng trên Linux (`SCHED_FIFO`, host + qemu-aarch64). Tick: port FreeRTOS/uC/OS chạy toàn bộ test trên kernel giả lập ở tick thô (VER-005) – nhưng kernel giả không có priority/preemption thật, chưa chạy trên kernel thật. Bản TSan chờ mutex theo `CLOCK_REALTIME` (chỉnh giờ làm lệch thời gian chờ) | OSAL-008…011 | Chạy `test_osal` trên board / QEMU system có FreeRTOS | `DEF` |
| DEF-101 | `ModbusRtuProtocol::poll` so `now_ms - last_rx_ms_` khi `last_rx_ms_` có thể mới hơn `now_ms` (lấy trước `on_rx`) → tràn số không dấu, khung bị tách giữa hai lần đọc có thể bị bỏ | COMM-004 | So sánh dạng cộng `now_ms < last_rx_ms_ + timeout` | **Đã sửa** trên nhánh hw_bringup (`IMP`) |
| DEF-102 | `System::shutdown()` gọi `leds_.tick()` khi thread LED còn chạy (race, TSan) | SVC-006, APP-007 | Dừng thread LED trước rồi mới `tick()` | **Đã sửa** – trên nhánh hw_bringup, rồi được thay bởi PR #10 (LED là output, `OutputHub::stop()` dừng thread rồi mới ghi trạng thái an toàn); test TSan 0 cảnh báo (`VER`) |
| DEF-103 | `SimUdpUart`: địa chỉ peer ghi ở thread đọc, đọc ở thread ghi không khóa (race, TSan) | TGT-001 | Khóa `peer_mtx_` | **Đã sửa** trên nhánh hw_bringup (`VER`) |
| DEF-104 | GPIO chardev chỉ viết cho uAPI v2 → không build được với header kernel < 5.10 (`gpio_v2_line_values was not declared`) | HAL-002, HAL-102 | Lớp tương thích v1/v2 | **Đã sửa**: HAL-103 (`CMP`) |
| DEF-105 | Định dạng IMU `ln200` / `hg1700` dựng theo tài liệu công khai, **chưa đối chiếu ICD** (thứ tự byte, offset, LSB, checksum) | DEV-102, PROD-101 | Đối chiếu ICD; khung thô luôn gửi kèm (`IMU_DATA.raw`) | `DEF` |
| DEF-106 | ~~Hai codec MAVLink (v1 và v2) trùng phần khung/CRC/param~~ – hết: bỏ v2 (SRC-108) | COMM-005, COMM-101 | – | **Đã sửa** trên nhánh hw_bringup (`VER`) |
| DEF-107 | Test `mavlink_gcs_link_supervision_and_probe` trộn mốc thời gian cố định (`poll(100 + …)`) với dấu thời gian thật (`osal::now_ms()` lúc nhận HEARTBEAT) → hỏng khi các test trước chạy lâu hơn ~3 s | VER-001 | Dùng `osal::now_ms()` làm mốc | **Đã sửa** trên nhánh hw_bringup (`VER`) |
| DEF-108 | Mã v2 cũ của nhánh đặt `SERIAL_CONTROL_DEV_GPS1 = 1` (đúng là 2; 1 = TELEM2) → GUI dùng enum chuẩn không gửi được lệnh GNSS | COMM-102 | Lấy enum từ mã mavgen (COMM-104) | **Đã sửa** trên nhánh hw_bringup (`VER`) |
| DEF-110 | EEPROM `zynqmp_r5`: `param save` xóa (ghi 0xFF) **toàn bộ chip** – mất dữ liệu khác trên EEPROM; `EEPROM_PAGE` > 64 tràn bộ đệm ghi 66 byte trên stack | HAL-105 | Vùng tham số + `static_assert` | **Đã sửa** trên nhánh hw_bringup (`CMP`) |
| DEF-111 | `hw_bringup`: cổng GUI mặc định cố định = 0 -> trên Zynq R5 (cổng 0 nằm sau mux UART0) MAVLink ra PS UART0 nếu quên `-DEP_BRINGUP_GCS_PORT=4` | HAL-106, HAL-108 | Mặc định `auto`: cổng đầu tiên có UART riêng (không sau mux, không phải GNSS); báo lỗi khi cổng GUI nằm sau mux; cảnh báo CMake khi `EP_BRINGUP_*` đặt nhầm trong `EP_XILINX_DEFINES` | **Đã sửa** trên nhánh hw_bringup (`CMP`; mô phỏng tự chọn cổng 0) |

## 21. Backlog – PLN

| Mã | Nội dung | Liên quan | Trạng thái |
|---|---|---|---|
| PLN-001 | HAL: `IPwm` / output timer (DShot), `ISpi`, `IAdc`, encoder / timer capture (+ bản mô phỏng) | SRC-15, drone | `PLN` |
| PLN-002 | Parser thật cho `StreamSensorTask`: NMEA, UBX (GNSS), SBUS/CRSF (máy thu RC) – NMEA **đã có** (`device::NmeaFixParser`, DEV-105; `hw_bringup` dùng qua `SerialStreamPort`, SVC-104); còn UBX, SBUS/CRSF | SNS-004, DEV-104, DEV-105 | `PLN` |
| PLN-003 | Kích hoạt theo mẫu mới: `Topic` có thông báo (semaphore) để vòng điều khiển chạy ngay khi có mẫu IMU | MSG-005, drone | `PLN` |
| PLN-004 | Output: gom nhiều output dùng chung một thread (khi ≥ 3 output có thread cùng nhịp, RAM eo hẹp) | DD-07 | `PLN` |
| PLN-005 | Output: phân xử nhiều nguồn lệnh theo priority (failsafe > tay > tự động), giới hạn/ramp | ACT | `PLN` |
| PLN-006 | MAVLink v2; tách `communication/mavlink/messages/`; sinh code từ XML dialect; mission protocol – sinh code từ XML cho bản tin riêng **đã có** ở v1 (mavgen, COMM-103/104); còn: v2, mission | COMM-005, COMM-103, DD-02 | `PLN` |
| PLN-007 | Service bất đồng bộ kiểu yêu cầu/phản hồi (cặp event có `request_id`) | MSG-003 | `PLN` |
| PLN-008 | Mô hình executor: sản phẩm gán module vào nhiều thread ứng dụng | APP-002, SMP | `PLN` |
| PLN-009 | Giải quyết DEF-001 … DEF-008, DEF-011, DEF-012 | DEF | `PLN` |
| PLN-010 | Chạy trên phần cứng thật: ZCU102 (APU + RPU), board QNX, STM32F407, board FPGA có Nios II (DE10-Lite, DECA…) | VER-011 | `PLN` |
| PLN-011 | Nios II đã ngừng phát triển (Intel khuyến nghị Nios V – RISC-V): cân nhắc target Nios V (HAL tương tự, CPU RISC-V) | TGT-007 | `PLN` |
| PLN-012 | Nios II: target FreeRTOS (port `portable/GCC/NiosII`), lwIP qua Triple-Speed Ethernet | TGT-007 | `PLN` |
| PLN-101 | DO của `hw_bringup` → `Output<Cmd>` loại `OutputClass::Actuator` (direct) – **đã làm** (SVC-103): tự arm khi khởi động (`io.do_arm` = 1), arm/disarm qua `MAV_CMD_COMPONENT_ARM_DISARM` / CLI `io arm|disarm`, deadman `hw::kOutputCommandTimeoutMs` (mặc định 0 = tắt) | ACT, PROD-101, SVC-103 | `VER` |
| PLN-102 | Phát hiện máy thu GNSS chặt hơn: chỉ khi nhận câu NMEA/UBX hợp lệ (GNS-07 của hw_bringup) | DEV-105, SVC-104 | `PLN` |

---

## 22. Ma trận truy vết ngược: test → yêu cầu

| File test | Test case | Yêu cầu |
|---|---|---|
| `test_utils.cpp` | `utils_crc_known_vectors`, `utils_format_fixed`, `utils_ring_buffer_spsc` | UTIL-001, UTIL-002, UTIL-003 |
| `test_buffer.cpp` | `buffer_pool_picks_smallest_fitting_class_and_falls_back`, `buffer_reference_counting_shares_memory`, `buffer_chain_of_pools`, `buffer_released_after_bus_queue_and_listeners`, `buffer_lifecycle_through_module_manager` | MSG-004, MEM-005, APP-002 |
| `test_osal.cpp` | `osal_queue_fifo_and_timeout`, `osal_thread_consumes_queue`, `osal_semaphore_respects_max_and_timeouts`, `osal_mutex_try_lock_from_other_thread`, `osal_thread_restart_reuses_resources`, `osal_critical_section_nests` | OSAL-001, OSAL-003, OSAL-004 |
| | `osal_tick_conversion_rounds_up_and_scales`, `osal_timeouts_measure_time_not_attempts`, `osal_mutex_priority_inheritance_under_sched_fifo` | OSAL-008, OSAL-010, OSAL-009 |
| `test_memory.cpp` | `memory_priority_levels`, `memory_stack_pool_only_during_startup`, `memory_heap_guard_detects_allocation_after_startup`, `memory_thread_registry_reports_config` | PRIO-001, MEM-003, MEM-001, PRIO-003 |
| `test_event_bus.cpp` | `event_bus_routes_by_id_and_wildcard` | MSG-001, MSG-003 |
| `test_param_store.cpp` | `param_store_validation_and_events`, `param_store_persistence_with_crc` | SVC-001 |
| `test_module_manager.cpp` | `module_manager_dispatches_events_and_ticks` | APP-001, APP-002, APP-003 |
| `test_module_worker.cpp` | `module_worker_runs_jobs_on_own_thread_zero_copy`, `module_worker_queue_full_counts_dropped`, `module_worker_tick_does_not_drift`, `module_worker_period_change_at_runtime`, `module_worker_start_failure_and_config_override`, `module_worker_no_heap_after_startup` | APP-004, MEM-001, MEM-007 |
| `test_alarm_controller.cpp` | `alarm_thresholds_hysteresis_and_latch`, `alarm_runtime_reconfiguration_and_fault` | PROD-003, APP-006 |
| `test_cli_protocol.cpp` | `cli_protocol_line_editing_and_dispatch`, `cli_protocol_probe` | COMM-003, SVC-003, COMM-002 |
| `test_modbus.cpp` | `modbus_read_input_and_holding`, `modbus_write_registers_go_through_param_store`, `modbus_coil_triggers_action_event`, `modbus_framing_robustness`, `modbus_probe_requires_valid_frame` | COMM-004, COMM-002 |
| `test_link_manager.cpp` | `link_manager_switches_protocol_at_runtime` | COMM-001, COMM-002 |
| `test_mavlink.cpp` | `mavlink_codec_roundtrip_and_layout`, `mavlink_parser_resyncs_through_garbage`, `mavlink_heartbeat_and_system_state`, `mavlink_param_protocol_bridges_param_store`, `mavlink_command_long_and_telemetry`, `mavlink_gcs_link_supervision_and_probe` | COMM-005, COMM-002 |
| `test_net.cpp` | `net_endpoint_parse`, `net_tcp_loopback_send_receive_close`, `net_udp_loopback`, `net_tcp_server_stream_sessions`, `net_tcp_client_stream_reconnects`, `net_udp_stream_remote_and_reply_to_sender`, `net_web_stream_http_assets_and_websocket` (nhánh) | NET-001, COMM-006, COMM-105 |
| `test_posix_hal.cpp` | `posix_termios_uart_over_pty`, `posix_termios_uart_applies_line_settings`, `posix_missing_uart_fails_cleanly`, `posix_file_storage_erased_semantics`, `param_store_concurrent_saves_keep_nv_valid` | HAL-004, HAL-003, HAL-005, SVC-002 |
| `test_linux_hal.cpp` | `linux_missing_i2c_and_gpio_fail_cleanly` | HAL-002, HAL-003 |
| `test_qnx_hal.cpp` (chỉ target qnx) | `qnx_missing_i2c_fails_cleanly`, `qnx_mmio_gpio_unconfigured_or_invalid` | HAL-007, HAL-003 |
| `test_mmio_gpio.cpp` | `mmio_gpio_spec_parsing`, `mmio_gpio_rmw_dir_oen_and_shared_register`, `mmio_gpio_inverted_dir_set_clr_active_low`, `mmio_gpio_concurrent_rmw_keeps_both_updates` | HAL-006 |
| `test_nios2_pio.cpp` | `nios2_pio_output_only_shares_shadow_between_pins`, `nios2_pio_active_low_set_clear_and_reset_value`, `nios2_pio_input_and_bidir_direction` | HAL-012 |
| `test_flash_region_storage.cpp` | `flash_region_validates_alignment_and_device`, `flash_region_nor_semantics_and_cross_block_write`, `flash_region_spanning_regions_erases_right_blocks`, `flash_region_backs_param_store_across_restart` | HAL-013, SVC-001 |
| `test_fd_uart.cpp` | `fd_uart_nonblocking_io_and_timeouts_over_pty` | HAL-014 |
| `test_utils.cpp` (nhánh hw_bringup) | `utils_crc_known_vectors` (thêm X-25), `utils_sha1_base64_vectors` | UTIL-101, UTIL-102 |
| `test_bringup_mavlink.cpp` | `bringup_mavlink_v1_telemetry_decodes_with_mavgen_library`, `bringup_mavlink_v1_accepts_mavgen_packed_messages` | COMM-103, COMM-104, PROD-101 |
| `test_bringup_modules.cpp` | `can_bringup_params_status_and_notices` | PROD-104 |
| `test_nmea.cpp` | `nmea_gga_rmc_reference_sentences`, `nmea_hemispheres_talkers_and_invalid_fix`, `nmea_robustness` | DEV-104 |
| | `nmea_fix_parser_one_fix_per_epoch`, `nmea_fix_parser_as_stream_sensor_task` | DEV-105, SNS-004 |
| `test_bringup_services.cpp` | `serial_bank_loopback_stream_and_pairs`, `serial_bank_cross_pair_pass` | SVC-101 |
| | `serial_bank_muxed_ports_take_turns_and_stream_pins_channel` | SVC-105, HAL-106 |
| | `can_bit_timing_standard_and_odd_rates`, `can_loopback_results_and_frame_checks` | HAL-109, SVC-106 |
| | `imu_decode_formats`, `hdlc_imu_driver_counters_and_software_fcs`, `hdlc_imu_blocking_read_with_sensor_scheduler` | DEV-102, DEV-103, HAL-101, SNS-003 |
| | `digital_io_banks` | DEV-101 |
| | `digital_outputs_is_a_safe_actuator` | SVC-103, ACT-003 |
| `test_bringup_modules.cpp` | `serial_stream_port_reads_taps_and_yields_to_loopback`, `gnss_sensor_task_over_serial_stream_port` | SVC-104, DEV-105 |
| | `serial_bringup_loopback_report_and_roles`, `gnss_bringup_absent_switches_port_to_loopback`, `gnss_bringup_connected_publishes_fix_raw_and_commands`, `io_bringup_outputs_and_inputs`, `imu_bringup_reports_samples_and_failures` | PROD-102 |
| ctest `mavlink_dialect_check` | đối chiếu CRC_EXTRA/độ dài C++ ↔ XML (16 bản tin) | COMM-102 |
| `test_sensor_scheduler.cpp` | `topic_latest_value_and_stamp`, `topic_concurrent_readers_never_see_torn_values` | MSG-005, MSG-006 |
| | `sensor_scheduler_runs_each_task_at_its_period`, `sensor_scheduler_does_not_drift_and_resets_after_overrun` | SNS-002 |
| | `sensor_scheduler_fault_and_recovery_events`, `sensor_scheduler_validation`, `sensor_task_adapts_interface_method`, `sensor_hub_real_threads_and_start_failure_cleanup` | SNS-005, SNS-009, SNS-001, SNS-007 |
| `test_sensor_blocking.cpp` | `sensor_blocking_task_must_own_its_group`, `sensor_stream_task_parses_across_reads_and_resyncs`, `sensor_blocking_drdy_fault_recovery_and_stop_latency`, `sensor_blocking_fast_failure_backs_off` | SNS-003, SNS-004, SNS-005, SNS-006 |
| `test_sensor_config.cpp` | `tmp102_apply_rate_extended_shutdown_and_decoding` | DEV-003 |
| | `sensor_slicing_is_tick_aware`, `sensor_config_priority_inversion_is_bounded` | SNS-022, SNS-023 |
| | `sensor_config_applies_immediately_not_at_next_tick`, `sensor_config_never_interleaves_with_a_read`, `sensor_config_busy_when_device_held_too_long_and_settle_discard`, `sensor_config_reaches_blocking_task_within_a_slice` | SNS-011 … SNS-016 |
| | `sensor_period_change_takes_effect_immediately`, `sensor_param_binding_applies_saved_and_changed_params_immediately` | SNS-017, SNS-018, SVC-001 |
| | `sensor_config_next_sample_waits_for_the_tick_and_runs_on_sampler`, `sensor_config_next_sample_coalesces_is_superseded_and_settles`, `sensor_config_next_sample_on_blocking_task_waits_for_the_next_sample_not_a_slice`, `sensor_param_binding_next_sample_does_not_block_the_publisher` | SNS-019 … SNS-021, SNS-018 |
| `test_output.cpp` | `output_direct_mode_arm_and_command`, `output_direct_no_output_after_force_safe_returns`, `output_deadman_forces_safe_and_new_command_resumes`, `output_servo_runs_its_own_pid_and_converges`, `output_threaded_deadman_runs_on_own_thread`, `output_hub_supervisor_detects_stall_and_deadman_with_real_threads`, `output_hub_start_failure_leaves_everything_safe`, `output_classes_failsafe_and_stall_policy_differ` | ACT-001 … ACT-012 |
| | `output_force_safe_wins_priority_inversion` | ACT-015 |
| `test_led_output.cpp` | `led_patterns_levels`, `led_output_is_an_indicator_driving_all_leds_in_one_frame`, `led_indicator_survives_failsafe_and_turns_off_at_shutdown` | SVC-006, ACT-003, ACT-012…014 |

## 23. Lịch sử bàn giao (PR → yêu cầu)

| Bàn giao | Nội dung | Yêu cầu |
|---|---|---|
| Commit trực tiếp `main` (`5713852` … `16b7bca`) | Khung HAL/OSAL/Services/App; utils; comm + đổi giao thức (CLI, Modbus RTU); device; tái cấu trúc platform/target/runtime; `main.cpp` gốc; Buffer payload lớn | ARCH-001…010, UTIL, COMM-001…004, MSG-004, DEV-001 |
| [#1](https://github.com/tractoan/EmbededFramework/pull/1) | Port OSAL uC/OS-II/III + target STM32; không cấp phát sau khởi động; priority cấu hình được | OSAL-002/003, MEM-001…007, PRIO-001…003, TGT-002 |
| `0bc5780` (trực tiếp `main`) | Tách `messaging/` khỏi `services/` | ARCH-001, MSG-001…003 |
| [#2](https://github.com/tractoan/EmbededFramework/pull/2) | TCP/IP + MAVLink v1 | NET-001/002/004, COMM-005/006 |
| [#3](https://github.com/tractoan/EmbededFramework/pull/3) | Zynq UltraScale+ (APU Linux + RPU FreeRTOS); sửa `strtok_r`, khóa NV ParamStore, test pool | HAL-002/004/005/008/009, TGT-003/004/006, SVC-002/003, ARCH-003 |
| [#4](https://github.com/tractoan/EmbededFramework/pull/4) | QNX Neutrino; HAL tách posix/linux/qnx/mmio; test bổ sung | HAL-002…007/011, TGT-005, NET-002/003, PRIO-002/004 |
| [#5](https://github.com/tractoan/EmbededFramework/pull/5) | `ModuleWorker` – thread riêng cho module | APP-001/004 |
| [#6](https://github.com/tractoan/EmbededFramework/pull/6) | `Topic`, `SensorScheduler` (định kỳ + chặn + dòng byte) | MSG-005/006, SNS-001…010 |
| [#7](https://github.com/tractoan/EmbededFramework/pull/7) | Actuator tự chủ + `ActuatorHub`; `PeriodicSchedule` dùng chung | ACT-001…011, APP-007 |
| [#8](https://github.com/tractoan/EmbededFramework/pull/8) | Tài liệu yêu cầu | SRC-16 |
| [#9](https://github.com/tractoan/EmbededFramework/pull/9) | Hỗ trợ Intel Nios II + uC/OS-II; sửa vùng găng port uC/OS-II | SRC-17, OSAL-007, HAL-012…016, TGT-006/007 |
| [#10](https://github.com/tractoan/EmbededFramework/pull/10) | Gộp output: `Actuator` → `Output`, `OutputClass` Actuator/Indicator, LED là output, giám sát chỉ khi cần; `CommandOutput` → `CommandReply` | SRC-18, DD-08, ACT-001…014, SVC-003/006/007, APP-007 |
| [#11](https://github.com/tractoan/EmbededFramework/pull/11) | Cấu hình cảm biến áp dụng ngay: khóa thiết bị theo task, `SensorConfigurator`, chờ theo lát cho task chặn, đổi chu kỳ ngay, settling; `kParamsLoaded`; `SensorParamBinding`; cấu hình TMP102; tùy chọn chờ nhịp `ApplyMode::NextSample` | SRC-19/20, DD-09/10, SNS-011…021, DEV-003, SVC-001 |
| [#12](https://github.com/tractoan/EmbededFramework/pull/12) | Tick/thời gian chờ đúng trên RTOS (ms → tick làm tròn lên, `tick_ms()`, chia lát theo tick, giả lập tick trên POSIX); chống đảo priority khi chờ khóa (mutex POSIX PI, chờ block thật, PIP uC/OS-II tùy chọn) | SRC-21, DD-11, OSAL-008…012, SNS-013/022/023, ACT-015, DEF-003/011/012, VER-004/010/013 |
| [#13](https://github.com/tractoan/EmbededFramework/pull/13) | Giả lập & CI trong repo: kernel FreeRTOS/uC/OS-II/III giả lập có tick, lớp giả lập QNX, shim Nios II, stub BSP R5; `tools/ci/verify.sh`, `fetch_deps.sh`; GitHub Actions; R5 link đủ (đính chính TGT-004) | SRC-22, DD-12, OSAL-002, TGT-004, VER-004…006/012/014, DEF-012 |
| [#14](https://github.com/tractoan/EmbededFramework/pull/14) | Cảm biến nhiệt qua `SensorScheduler`: `TemperatureMonitor` không đọc phần cứng, `notify_samples`, `app::temperature_source()`, cả hai sản phẩm | SRC-23, SNS-024, PROD-001…003, DEF-008/009 |
| [#15](https://github.com/tractoan/EmbededFramework/pull/15) | Hoàn thiện cấu hình cảm biến: event kết quả + thời gian Apply, tắt chia lát, hủy an toàn, nhường khóa yield-trước | SRC-24, SNS-025…027, DEF-011 |
| [#16](https://github.com/tractoan/EmbededFramework/pull/16) | Runtime: tick không trôi + overrun, làn ưu tiên event, mutex PI cho GPIO MMIO, kiểm tra phân lớp ở mức include | SRC-25, ARCH-005/011, APP-003/008, DEF-001/002/006/007 |
| [#17](https://github.com/tractoan/EmbededFramework/pull/17) | SMP & OSAL: CPU affinity mọi port, pool buffer lock-free, `MutexKind` + PIP uC/OS-II theo loại có thu hồi; kernel giả: FreeRTOS SMP, uC/OS-II PIP | SRC-26, OSAL-011/013/014, MSG-008, DEF-003/004/005 |
| nhánh `claude/vibrant-dirac-qrpici` (chưa merge) | Sản phẩm `hw_bringup`: HAL mảng + HDLC, port/target `linux_cpu`, bring-up trên Zynq R5 (UART0 + mux, EMIO, core IMU), kiểm tra CAN0 qua thiết bị loopback, GPIO v1/v2, MAVLink v1 + dialect kiểu mavgen, `SerialPortBank`, GNSS là cảm biến của framework (`SerialStreamPort` + `StreamSensorTask<NmeaFixParser>`), IMU qua `SensorScheduler`, DO qua `svc::DigitalOutputs` (Output loại Actuator); sửa DEF-101…104, DEF-106…108; giao diện web qua Ethernet PS của R5 (WebSocket + lwIP/EMACPS) | HAL-101…104, DEV-101…105, SVC-101…104, COMM-103/104, UTIL-101, TGT-101, PROD-101…103, VER-101/102, SRC-112, UTIL-102, COMM-105, NET-101, TGT-102, PROD-105, VER-105/106 |
