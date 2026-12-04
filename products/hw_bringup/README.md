# hw_bringup – firmware bring-up phần cứng giao tiếp MAVLink

Yêu cầu (cập nhật được, dùng làm đầu vào cho prompt): [`REQUIREMENTS.md`](REQUIREMENTS.md).

Firmware chạy trên **CPU nhúng (Linux)** để kiểm tra bo mạch, báo kết quả lên **phần mềm giao diện qua MAVLink v1** (bản tin dùng kiểu do `mavgen` sinh).

| Phần cứng | Kiểm tra |
|---|---|
| 12 cổng serial RS232/RS485 | cổng `kGcsPort` (0) = phần mềm giao diện; cổng `kGnssPort` (1) = máy thu GNSS; 10 cổng còn lại: loopback liên tục |
| Máy thu GNSS | trong `gnss.detect_ms` (5 s) sau khởi động: có byte nào → **CONNECTED** (chuyển tiếp dữ liệu lên giao diện, nhận lệnh cấu hình); không có → **ABSENT**, cổng chuyển sang kiểm tra loopback |
| 20 digital input | đọc 20 ms/lần, báo khi thay đổi + định kỳ `io.report_ms` |
| 20 digital output | đặt theo lệnh từ giao diện; là **một** `svc::Output` loại Actuator (`svc::DigitalOutputs`): tắt hết lúc khởi động/tắt máy và khi disarm; tự arm khi khởi động (`io.do_arm`), arm/disarm từ giao diện |
| 2 IMU SDLC/HDLC | đọc từng khung, giải mã theo bảng định dạng (`ln200`, `hg1700`), đếm khung/lỗi, đo tần số, gửi `imu.rate_hz` |

## Kiến trúc (theo các lớp của framework)

```
 products/hw_bringup   product.cpp (lắp ráp) · bringup_config.hpp (ánh xạ cổng/IMU) · mavlink_dialect.cpp (Event <-> bản tin)
 app/business          SerialBringup (loopback, vai trò cổng) · GnssBringup (luật 5 s, fix/thô/lệnh) · IoBringup · ImuBringup
                       (chỉ CHÍNH SÁCH, nói chuyện qua Event/Param + interface service)
 communication/mavlink MavlinkV1Protocol: khung v1, heartbeat, PARAM_* <-> ParamStore, COMMAND_LONG/ACK, STATUSTEXT,
                       dialect của sản phẩm (MessageSet + IDialect), adapter kiểu mavgen (mavlink/mavgen.hpp)
   dialects/bringup    mã C do mavgen sinh từ bringup.xml (bản tin 180..186 + chuẩn dùng tới) – không phụ thuộc nghiệp vụ
 communication/net     UdpStream: kênh MAVLink thứ hai qua mạng (khi target có TCP/IP)
 services              SerialPortBank (thread/cổng: Loopback|Stream|External) · SerialStreamPort (IUart trên cổng Stream)
                       · SensorScheduler của framework: mỗi IMU một nhóm Blocking (thread imu0/imu1), GNSS một nhóm
                         StreamSensorTask + NmeaFixParser (thread gnss) -> msg::Topic
                       (CƠ CHẾ, không biết khái niệm bring-up)
 services (framework)  DigitalOutputs: nhóm DO = một Output loại Actuator (an toàn, arm, deadman; OutputHub giám sát)
 platform/device       GpioInput/OutputBank (DI/DO) · HdlcImu (đọc khung chặn, không thread) · ImuFormat + decode_imu_frame
                       (giải mã theo bảng) · NmeaParser (GGA/RMC)
 platform/hal          IBoard::serial(i) / digital_input(i) / digital_output(i) / hdlc(i) · IHdlcPort
   ports/linux_cpu     termios(+RS485) · GPIO chardev v2 · SyncLink/N_HDLC/chardev/AF_PACKET · file NV
   ports/linux_sim     12 serial (UDP/loopback/GNSS giả lập) · DI nối vòng DO · 2 IMU giả lập
 platform/target       linux_cpu (khởi động trên CPU thật) · linux_sim
```

Luồng: thread cổng/IMU → service (atomic, ring buffer) → module (thread `app`, tick 20 ms) → `EventBus`
→ `MavlinkProtocol` + `BringupDialect` → cổng giao diện. Chiều ngược lại: bản tin → Event yêu cầu → module.

### Bộ nhớ & task (theo chính sách của framework)

- **Không cấp phát động sau khởi động**: mọi dữ liệu lớn (mẫu IMU, bảng loopback, gói GNSS, STATUSTEXT) đi trong
  `Event::buffer` lấy từ **pool tĩnh** khai báo ở `setup_buffers()` (64 B×32, 128 B×64, 256 B×16, 1024 B×16);
  payload inline giữ mặc định 16 B. Hết pool → gói đó bị bỏ và được đếm (`sys buffers`, `gnss`).
  Bộ đệm của phần cứng mô phỏng và port `linux_cpu` cũng là mảng cố định.
- **Stack**: 21 task lấy stack từ vùng tĩnh `EP_CFG_STACK_POOL_BYTES` = 56 KB (dùng 50 KB), `EP_CFG_MAX_THREADS` = 24.
- **Priority** (0..15, `product.cpp`): IMU 12 · cổng GNSS + cảm biến `gnss` + worker `gnss_tx` 10 · kênh giao diện (serial + UDP) 9 · nghiệp vụ `app` 8 · cổng loopback 5 ·
  console 4 · LED 4 · giám sát output `out_sup` 15 (Realtime, của framework, có vì DO là actuator). Xem lúc chạy: `sys tasks`. Trên target `linux_cpu` priority là SCHED_FIFO thật
  (`EP_POSIX_REALTIME`; cần root hoặc `setcap cap_sys_nice+ep firmware`, không có quyền thì chạy SCHED_OTHER).

> Dùng chung giao thức `communication/mavlink/` (MAVLink v1) với thermo_pro; bản tin riêng của sản phẩm qua dialect
> (`Map::messages` + `Map::dialect`). v1 có msgid 8 bit nên bản tin riêng dùng ID 180–186 (không trùng bản tin chuẩn
> firmware dùng) và không có trường mở rộng.

## Giao diện MAVLink

**MAVLink v1** (STX `0xFE`, msgid 8 bit). Dialect: [`tools/mavlink/bringup.xml`](../../tools/mavlink/bringup.xml)
(include `common_subset.xml` – đúng các bản tin chuẩn firmware dùng, định nghĩa giống hệt `common.xml`). Firmware và
phần mềm giao diện sinh mã từ cùng XML bằng `mavgen` (wire protocol **1.0**; C#, C++, Python...).

Ba phần của dialect trong firmware:
| Phần | Ở đâu | Phụ thuộc |
|---|---|---|
| Định nghĩa gốc | `tools/mavlink/bringup.xml`, `common_subset.xml` | – |
| Mã C do mavgen sinh (`mavlink_<msg>_t`, `mavlink_msg_<msg>_decode()`, `MAVLINK_MSG_ID_*`, enum, bảng độ dài/CRC_EXTRA) | `communication/mavlink/dialects/bringup/generated/` (`ep_mavlink_bringup`, header-only, commit trong repo) | – |
| Ánh xạ Event nghiệp vụ <-> bản tin (`BringupDialect : mavlink::IDialect`, `mavlink_map()`) | `products/hw_bringup/mavlink_dialect.cpp` | event bring-up (app/business) – vì vậy ở lớp product |

Thêm/sửa bản tin: sửa XML → `tools/mavlink/generate_c.sh` (cần `pip install pymavlink`) → commit `generated/` → thêm ánh xạ
ở `mavlink_dialect.cpp` bằng kiểu mavgen:

```cpp
mavlink_io_status_t m{};  m.input_mask = ...;  EP_MAVGEN_SEND(tx, IO_STATUS, m);          // gửi (struct mavgen)
mavlink_message_t msg;  mavlink::mavgen::to_message(frame, msg);                          // nhận
mavlink_output_set_t o;  mavlink_msg_output_set_decode(&msg, &o);
```

Bảng message cho giao thức lấy thẳng từ mã sinh (`MAVLINK_MESSAGE_LENGTHS` / `MAVLINK_MESSAGE_CRCS`), nên bản tin mới
được nhận/gửi ngay. `ctest` (`mavlink_dialect_check`) đối chiếu độ dài/CRC_EXTRA của mã sinh và của giao thức với XML;
test `bringup_mavlink_v1_*` giải khung firmware bằng chính thư viện C của mavgen (`mavlink_parse_char`) và đưa khung do
`mavlink_msg_<x>_pack()` đóng gói vào firmware. System/component của firmware: 1/1; heartbeat 1 Hz (`MAV_TYPE_ONBOARD_CONTROLLER`).

| Chiều | Bản tin | Nội dung |
|---|---|---|
| ↑ | `BRINGUP_STATUS` (180) 1 Hz | trạng thái GNSS (DETECTING/CONNECTED/ABSENT), byte rx/tx, baudrate, cổng GCS/GNSS |
| ↑ | `SERIAL_LOOPBACK_STATUS` (181) `ser.report_ms` | `ok_mask`, `tested_mask`, vai trò + kết quả + số lần pass/fail từng cổng |
| ↑ | `IO_STATUS` (182) | `input_mask`, `output_mask`, `output_state` (0 active, 1 chưa arm, 2 đã arm chờ lệnh, 3 deadman…) – khi input đổi, sau mỗi lệnh output / arm, định kỳ |
| ↑ | `IMU_DATA` (184) `imu.rate_hz` | gyro rad/s, accel m/s², tần số, số khung/lỗi, cờ, 48 byte khung thô |
| ↑ | `CAN_LOOPBACK_STATUS` (186) `can.report_ms` | kết quả kiểm tra CAN0 (PASS/TIMEOUT/MISMATCH/OPEN-ERR/BUS-OFF/TX-ERR), pass/fail, khung gửi/nhận/lạ, độ trễ, tốc độ thực, ID, trạng thái bus + TEC/REC, cờ bật/có CAN |
| ↑ | `GNSS_FIX` (185), mỗi chu kỳ đo | firmware giải mã NMEA: giờ UTC trong ngày + ngày (+ thời gian UNIX), lat/lon (degE7), độ cao, HDOP, tốc độ, hướng, chất lượng fix, số vệ tinh, cờ hợp lệ |
| ↑ | `GPS_RAW_INT` (24, chuẩn), cùng lúc | cùng dữ liệu theo bản tin chuẩn (QGroundControl/công cụ MAVLink hiển thị được ngay) |
| ↑ | `SERIAL_CONTROL` (device=GPS1, flags=REPLY) | dữ liệu thô từ máy thu GNSS (tắt bằng `gnss.forward=0`) |
| ↑ | `STATUSTEXT` | sự kiện: GNSS phát hiện/vắng, cổng PASS↔FAIL, IMU mất/có dữ liệu |
| ↓ | `OUTPUT_SET` (183) | `out = (out & ~mask) \| (value & mask)` → trả `IO_STATUS` |
| ↓ | `COMMAND_LONG` `MAV_CMD_DO_SET_RELAY` | param1 = kênh output, param2 = 0/1 |
| ↓ | `COMMAND_LONG` `MAV_CMD_COMPONENT_ARM_DISARM` | param1 = 1 arm / 0 disarm nhóm DO (disarm → mọi DO tắt; lệnh output khi chưa arm bị từ chối + `STATUSTEXT`) |
| ↓ | `SERIAL_CONTROL` (device=GPS1) | lệnh cấu hình gửi tới máy thu (`data[count]`); `baudrate`≠0 → đổi tốc độ cổng GNSS trước |
| ↓↑ | `PARAM_REQUEST_LIST/READ`, `PARAM_SET` → `PARAM_VALUE` | tham số (`PARAM_VALUE` kiểu REAL32: số nguyên gửi dưới dạng float; `PARAM_SET` làm tròn về số nguyên) |
| ↓ | `COMMAND_LONG` `MAV_CMD_PREFLIGHT_STORAGE` | param1: 0 đọc NV, 1 lưu NV, 2 mặc định |

Lệnh GNSS chỉ được gửi khi máy thu ở trạng thái CONNECTED (ngược lại: bỏ và báo `STATUSTEXT`) – quy tắc của
`GnssBringup`. Việc ghi UART/đổi baudrate do worker `gnss_tx` của `GnssBringup` làm (hàng đợi 8 lệnh, không chặn thread
nghiệp vụ); hàng đợi đầy -> bỏ và báo. Xem `gnss` (`tx_dropped`, `tx_errors`).

### Tham số

| Tên | Mặc định | Ý nghĩa |
|---|---|---|
| `ser.period_ms` / `ser.timeout_ms` | 200 / 50 | chu kỳ một lần thử loopback / thời gian chờ (cộng thời gian truyền khung) |
| `ser.report_ms` | 500 | chu kỳ `SERIAL_LOOPBACK_STATUS` |
| `gnss.detect_ms` | 5000 | cửa sổ phát hiện máy thu sau khởi động |
| `gnss.baud` | 115200 | baudrate cổng máy thu |
| `gnss.forward` | 1 | chuyển tiếp dữ liệu máy thu lên giao diện |
| `io.report_ms` | 200 | chu kỳ `IO_STATUS` khi không đổi |
| `io.do_arm` | 1 | tự arm DO khi khởi động (0: giao diện phải gửi `MAV_CMD_COMPONENT_ARM_DISARM` trước khi đặt output) |
| `imu.rate_hz` / `imu.timeout_ms` | 10 / 500 | tần số gửi `IMU_DATA` / ngưỡng báo mất dữ liệu |
| `can.enable` / `can.bitrate` | 1 / 78850 | bật kiểm tra CAN0 / tốc độ bus (bit/s) |
| `can.period_ms` / `can.timeout_ms` / `can.report_ms` | 200 / 50 / 500 | chu kỳ thử / thời gian chờ khung trả về / chu kỳ `CAN_LOOPBACK_STATUS` |
| `can.tx_id` / `can.rx_id` | 0x123 / −1 | ID khung thử (> 0x7FF: 29 bit) / ID mong đợi của khung trả về (−1: mọi ID) |
| `comm.console`, `comm.gcs`, `comm.gcs_udp` | cli, mavlink, mavlink | giao thức trên từng kênh (`link set gcs cli` để dùng terminal trên cổng giao diện) |

## Loopback serial

Khung thử 18 byte `55 AA <cổng> <seq> <12 byte LFSR theo seq> <CRC16>`; PASS khi nhận lại đúng nguyên khung.
Kết quả: `PASS`, `TIMEOUT` (không nhận gì), `MISMATCH` (sai/thiếu byte), `OPEN-ERR` (không mở được cổng).
- RS232 / RS422 / RS485 4 dây: giắc TX→RX trên chính cổng.
- RS485 2 dây: spec `/dev/ttyX:rs485-echo` (nhận lại chính dữ liệu phát) hoặc nối chéo từng cặp cổng với
  `kLoopbackPeer` trong `bringup_config.hpp` (cổng chỉ số nhỏ điều khiển cả hai chiều).

## GNSS: giải mã NMEA

Phân lớp (service = cơ chế, business = chính sách):

| Lớp | Thành phần | Việc |
|---|---|---|
| device | `device::NmeaParser` + `device::NmeaFixParser` | ghép câu, kiểm checksum, giải mã GGA/RMC; gom một fix mỗi epoch – hàm thuần |
| service | `svc::SerialStreamPort` (IUart trên cổng Stream của `SerialPortBank`) + `svc::StreamSensorTask<NmeaFixParser, GnssFix>` trong nhóm `SensorScheduler` riêng (thread `gnss`) | đọc cổng, gom fix → `msg::Topic<GnssFix>` (số thứ tự), sức khỏe (`sys sensors`, `kSensorFault`), bản sao byte thô (`read_raw()`); cổng không còn Stream → task trả về ngay, không tranh byte với loopback |
| business | `app::GnssBringup` (+ worker `gnss_tx`) | luật `gnss.detect_ms`: cổng không nhận byte nào -> chuyển cổng sang loopback; ghi lệnh / đổi baud trên worker `gnss_tx` (ghi UART có thể chặn); phát `kGnssFix` khi số thứ tự fix đổi, chuyển tiếp thô nếu `gnss.forward`, chỉ nhận lệnh khi CONNECTED, `BringupStatus`, lệnh CLI `gnss` |

Sản phẩm/dự án khác cần vị trí GNSS:
- chỉ đọc (drone, logger…): dùng như một cảm biến – `svc::StreamSensorTask<device::NmeaFixParser, device::GnssFix>`
  trong một nhóm `SensorScheduler` riêng → `msg::Topic<GnssFix>`, có sức khỏe `kSensorFault`/`kSensorRecovered`;
- cổng do `SerialPortBank` quản lý (đổi chế độ lúc chạy): đọc qua `svc::SerialStreamPort` như sản phẩm này;
- gửi lệnh tới máy thu: ghi cổng từ một thread được phép chặn (worker của module), như `GnssBringup`.
Chỉ có MỘT đường GNSS: cảm biến của framework + bộ gom fix `NmeaFixParser`.

`device::NmeaParser` (`platform/device/src/nmea.cpp`, hàm thuần, số nguyên – không cần FPU) nhận từng byte từ cổng
máy thu, ghép câu `$...*hh`, **bắt buộc đúng checksum**, giải mã **GGA** (giờ, lat/lon, chất lượng fix, số vệ tinh,
HDOP, độ cao) và **RMC** (giờ, ngày, lat/lon, tốc độ, hướng) của mọi talker (`GP`, `GN`, `GL`, `GA`, `GB`/`BD`).
Các câu khác bị bỏ qua; dữ liệu nhị phân (UBX…) xen giữa không làm hỏng câu sau.

- Một `GNSS_FIX` + `GPS_RAW_INT` sau mỗi câu GGA (ngày lấy từ RMC gần nhất). Máy thu chỉ phát RMC → gửi sau mỗi RMC
  (GGA bị tắt giữa chừng: chậm một epoch rồi theo RMC).
- `time_unix_usec` = ngày + giờ UTC (0 tới khi đã nhận RMC có ngày). Cờ `flags`: 1 giờ, 2 ngày, 4 vị trí, 8 độ cao hợp lệ.
- Giải mã luôn chạy khi máy thu CONNECTED, độc lập với việc chuyển tiếp dữ liệu thô (`gnss.forward`).
- Xem trên console: `gnss` (số fix, lỗi checksum, giờ UTC, lat/lon); trên PC: `tools/mavlink/bringup_gcs.py gnss-fix`.

## IMU

Luồng dữ liệu (theo cơ chế lấy mẫu cảm biến của framework):

```
 hal::IHdlcPort ──► device::HdlcImu::read(sample, 100 ms)        driver không thread: chờ 1 khung hợp lệ, giải mã
                     ▲ gọi liên tục
 svc::SensorScheduler (nhóm Blocking, thread imu0/imu1, prio 12)  sức khỏe; 3 lần không có khung -> kSensorFault
                     │ publish
 msg::Topic<device::ImuSample> (giá trị mới nhất, không hàng đợi)
                     │ đọc imu.rate_hz lần/s
 app::ImuBringup ──► kImuSample ──► IMU_DATA                       chính sách: tần số gửi, imu.timeout_ms, thông báo
```

Xem trên console: `sys sensors` (mẫu tốt/lỗi, FAULT, thời gian đọc dài nhất), `imu` (tần số, khung, lỗi, khung thô).
Cổng HDLC được mở lúc `product::setup()`; không mở được -> IMU báo `port failed`, nhóm vẫn chạy và báo FAULT.

`device::ImuFormat` mô tả khung bằng bảng (offset trường, độ rộng, endian, LSB, checksum, byte nhận dạng).
Hai định dạng tham khảo trong `platform/device/src/imu_format.cpp`:
- `ln200`: 13 word 16-bit, Δv 2⁻¹⁴ m/s, Δθ 2⁻¹⁹ rad, 400 Hz, checksum tổng 16-bit.
- `hg1700`: địa chỉ 0x0E + mã bản tin 0x01, Δθ 2⁻³³ rad, Δv 2⁻²⁷ ft/s (int32), 100 Hz.

> **Phải đối chiếu ICD** đúng phiên bản IMU (thứ tự byte, vị trí trường, hệ số, checksum, tần số) trước khi tin số liệu đã giải mã.
> Khung thô luôn có trong `IMU_DATA.raw` và lệnh CLI `imu` để đối chiếu. Đổi định dạng: sửa/ thêm `ImuFormat` và chọn trong `bringup_config.hpp`.
> FCS-16 của HDLC mặc định do phần cứng kiểm; nếu bộ điều khiển trả cả FCS, đặt `kImuSoftwareFcs = true`.

## CAN0: kiểm tra qua thiết bị loopback

CAN0 nối với một **thiết bị CAN loopback** (gửi trả mọi khung nhận được). Dịch vụ `svc::CanLoopback` (thread `can`, prio 6)
mỗi `can.period_ms` gửi một khung thử 8 byte (`0xCA`, số thứ tự, mẫu LFSR, CRC16) với ID `can.tx_id`, rồi chờ khung trả về
có **đúng dữ liệu** (và ID = `can.rx_id` nếu đặt) trong `can.timeout_ms` + thời gian truyền. Khung cũ/lạ trên bus bị bỏ
trước mỗi lần thử (đếm `foreign`). `app::CanBringup` áp tham số, gửi `CAN_LOOPBACK_STATUS`, báo `STATUSTEXT` khi PASS ↔ FAIL
và khi bus đổi trạng thái (warning / error-passive / bus-off).

| Nền tảng | Bộ điều khiển | Tốc độ |
|---|---|---|
| Zynq R5 | PS CAN0, `XCanPs` (thăm dò FIFO). `EP_ZYNQMP_R5_CAN0` (mặc định instance 0), `EP_ZYNQMP_R5_CAN_CLK_HZ` (mặc định `XPAR_XCANPS_0_CAN_CLK_FREQ_HZ`) | bit timing tự tính (`hal::can_bit_timing`): 78 850 → 78 802 bit/s ở clock 100 MHz; tốc độ không đạt sai số ≤ 0,5 % → OPEN-ERR |
| `linux_cpu` | SocketCAN, giao diện `can0` (`can0=` trong `EP_BOARD_CONF`, hoặc `EP_CAN0`) | do hệ thống đặt trước khi chạy: `ip link set can0 type can bitrate 78850 restart-ms 100 && ip link set can0 up` (xem `deploy/ep-bringup.service`) |
| `linux_sim` | CAN giả lập + thiết bị echo: `EP_SIM_CAN0` = `echo` / `silent` / `corrupt` / `busoff` / `none` | như Zynq (clock 100 MHz) |

Lệnh CLI: `can` (trạng thái), `can reset`, `can on` / `can off`.

## Build & chạy

Mô phỏng trên PC (cổng serial 0 = UDP `127.0.0.1:14555`):

```bash
cmake -B build-bringup -DEP_PRODUCT=hw_bringup
```
```bash
cmake --build build-bringup -j && ctest --test-dir build-bringup --output-on-failure
```
```bash
./build-bringup/firmware
```
```bash
tools/mavlink/bringup_gcs.py monitor
```

Phần mềm giao diện cũng kết nối được qua mạng (kênh `gcs_udp`, cổng `kGcsUdpPort` = 14560 trong `bringup_config.hpp`;
firmware trả lời địa chỉ gửi gần nhất, nên phía giao diện gửi HEARTBEAT trước). QGroundControl: thêm UDP link với
server `<ip-bo-mạch>:14560`. Telemetry được gửi trên mọi kênh MAVLink đang hoạt động:

```bash
tools/mavlink/bringup_gcs.py --udp 127.0.0.1:14560 monitor
```

### Giao diện web

Firmware tự phục vụ một trang web (HTTP + WebSocket trên cùng cổng TCP, kênh `web` của `LinkManager`): mở
`http://<ip-bo-mạch>/` (mô phỏng và `linux_cpu`: `http://127.0.0.1:8080/`, cổng đổi bằng `-DEP_BRINGUP_WEB_PORT=<n>`).
Trang nói MAVLink v1 qua WebSocket `/mavlink` (khung nhị phân) và gồm: bảng cổng serial, DI/DO (bấm để bật/tắt DO, arm/disarm,
tất cả bật/tắt), CAN0, GNSS (fix, gửi lệnh `SERIAL_CONTROL`, đổi baud, terminal thô), IMU, tham số (đọc/ghi/lưu/mặc định) và log
`STATUSTEXT`. Một trình duyệt mỗi lúc: tab mới thay tab cũ (tab cũ nhận mã đóng 4001 và không tự kết nối lại).
Trang tĩnh ở chế độ thử: mở `products/hw_bringup/web/index.html?ws=ws://<ip>:<cổng>/mavlink` sau khi chèn dialect
(`python3 tools/web/build_web.py --html /tmp/bringup.html`).

Sửa `web/index.html` hoặc `tools/mavlink/bringup.xml` thì sinh lại tài nguyên nhúng (gzip, ~10 KB) và commit `web_assets.cpp`;
ctest `web_assets_check` báo lỗi nếu quên:

```bash
python3 tools/web/build_web.py
```

Kịch bản mô phỏng: `EP_SIM_SERIAL1=loop` (không có máy thu → loopback PASS sau 5 s), `EP_SIM_SERIAL1=gnss:7000`
(máy thu bật muộn), `EP_SIM_SERIAL5=broken`, `EP_SIM_SERIAL7=silent`, `EP_SIM_DI_STUCK=8` (DI3 kẹt), `EP_SIM_IMU_OFF=2` (mất IMU1).
Chi tiết ở đầu `platform/hal/ports/linux_sim/sim_bringup.hpp`.

Bo mạch thật (CPU Linux):

```bash
cmake -B build-cpu -DEP_TARGET=linux_cpu -DEP_PRODUCT=hw_bringup
```
```bash
cmake --build build-cpu -j
```
```bash
EP_BOARD_CONF=products/hw_bringup/deploy/ep_board.conf.example ./build-cpu/firmware
```
```bash
tools/mavlink/bringup_gcs.py --serial /dev/ttyUSB0 --baud 115200 monitor
```

Biên dịch chéo ARM64: thêm `-DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/aarch64-linux-gnu.cmake`.
Chạy như dịch vụ: `deploy/ep-bringup.service`.

Công cụ `tools/mavlink/bringup_gcs.py` (chỉ cần Python 3; `pyserial` khi dùng cổng COM) cũng là mẫu cho phần mềm giao diện:
`monitor`, `gnss-fix`, `output <kênh> <0|1>`, `outputs <hex>`, `relay`, `arm`, `disarm`, `gnss "<lệnh>" [--gnss-baud B]`, `params`, `param-set`, `save`.

### Lệnh CLI trên console

```
serial [reset]               bảng vai trò / kết quả loopback / byte từng cổng
can [reset | on | off]       kiểm tra CAN0 qua thiết bị loopback
gnss [send <text> | baud <bps>]  trạng thái máy thu, gửi lệnh (tự thêm CR LF)
io [set <ch> <0|1> | out <hex> | all <0|1> | arm | disarm]   DI/DO (+ trạng thái arm)
sys outputs                  output của framework (LED, do): loại, arm, lý do an toàn, đếm lệnh/từ chối
imu                          thống kê khung, mẫu cuối, khung thô
link list | set gcs <mavlink|cli|auto>
sys tasks | buffers           task (priority, stack), pool buffer
param list | set <n> <v> | save
```

### Zynq UltraScale+ RPU (Cortex-R5F, FreeRTOS)

Target `zynqmp_r5_freertos` với tài nguyên bring-up của board `zynqmp_r5` (`EP_ZYNQMP_R5_BRINGUP=1`):

| Phần cứng | Cách nối trong design | Phía firmware |
|---|---|---|
| Core mux (PL) | ma trận hai chiều: side A = 16 core UART, side B = 20 cổng serial. `A_RX[k]` = cổng nối vào RX của core k; `B_TX[b]` (liền sau 16 thanh ghi A_RX) = core nối ra TX của cổng b | firmware nối core k ↔ cổng b bằng `A_RX[k] = b`, `B_TX[b] = k` |
| 10 cổng loopback (0, 2, 3, 5..11) | **PS UART0** qua ma trận, một cổng mỗi lúc | dùng chung UART0; `SerialPortBank` thử lần lượt từng cổng, mỗi lần một giao dịch trọn vẹn |
| Cổng GUI (MAVLink) | **AXI UART Lite #1** ↔ cổng logic **4** (cổng thứ 5) qua ma trận (nối lúc khởi động), không chạy loopback | sản phẩm **tự chọn** cổng có UART riêng đầu tiên (= 4; log `GUI link (MAVLink) on serial port 4 (auto)`); baudrate cố định lúc tổng hợp IP |
| Máy thu GNSS | **AXI UART Lite #2** ↔ cổng 1 qua ma trận (nối lúc khởi động, giữ nguyên) | nhận liên tục, song song với loopback các cổng khác; không có máy thu trong 5 s → cổng 1 chạy loopback trên chính UART của nó. Baudrate cố định lúc tổng hợp IP: lệnh đổi baud GNSS (`gnss.baud`, `SERIAL_CONTROL.baudrate`) không có tác dụng |
| 15 DI / 19 DO | **EMIO**: EMIO 0–14 input, EMIO 15–33 output (chân XGpioPs 78–92 / 93–111) | DO tắt hết lúc khởi động; LED cảnh báo mặc định tắt (EMIO dành cho DI/DO) |
| 2 IMU SDLC/HDLC | core giải mã HDLC trong PL (cờ, bit-stuffing, FCS), khung đã giải mã qua **AXI-Lite + ngắt** | bản đồ thanh ghi đề xuất: [`imu_core_regs.hpp`](../../platform/hal/ports/zynqmp_r5/imu_core_regs.hpp); ISR chép khung rồi nhả cửa sổ; không có ngắt thì thăm dò |
| Console CLI | PS UART1 | như `thermo_pro` |

```bash
cmake -G Ninja -B build-r5 -DEP_TARGET=zynqmp_r5_freertos -DEP_PRODUCT=hw_bringup -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/armr5-none-eabi.cmake -DEP_XILINX_BSP_DIR=<bsp>/psu_cortexr5_0 -DEP_XILINX_LINKER_SCRIPT=<app>/src/lscript.ld "-DEP_XILINX_DEFINES=EP_ZYNQMP_R5_BRINGUP=1;EP_ZYNQMP_R5_UART_XBAR_BASE=<base core mux>;EP_ZYNQMP_R5_IMU0_BASE=<base core IMU0>;EP_ZYNQMP_R5_IMU0_IRQ=<ID ngắt>;EP_ZYNQMP_R5_IMU1_BASE=<base core IMU1>;EP_ZYNQMP_R5_IMU1_IRQ=<ID ngắt>"
```

Ma trận: `EP_ZYNQMP_R5_UART_XBAR_BASE` (bắt buộc, base AXI = thanh ghi A_RX[0]); mặc định có thể đổi: `EP_ZYNQMP_R5_XBAR_A_COUNT`
(16), `_B_COUNT` (20), `_STRIDE` (4 byte), chỉ số side A `EP_ZYNQMP_R5_XBAR_UART0` (0) / `_UARTLITE` (1) / `_UARTLITE2` (2),
`EP_ZYNQMP_R5_XBAR_PORT0` (cổng logic i = side B PORT0 + i), `EP_ZYNQMP_R5_XBAR_TX_IDLE` (tùy chọn: giá trị B_TX để ngắt TX
của UART0 khỏi cổng loopback vừa thử).
Cổng GUI chỉ định tay (nếu cần): `-DEP_BRINGUP_GCS_PORT=<số>` là tham số **CMake**, không đặt trong `EP_XILINX_DEFINES`; thư mục build cũ
còn giữ giá trị `0` trong cache -> cấu hình lại với `-DEP_BRINGUP_GCS_PORT=auto` (hoặc xóa thư mục build).
Địa chỉ và ID ngắt lấy từ `xparameters.h` của BSP (ví dụ `XPAR_<TÊN_IP>_BASEADDR`, `XPAR_FABRIC_<TÊN_IP>_..._INTR`;
IRQ_F2P[0..7] = 121..128). BSP phải có driver `uartlite` (Vitis tự thêm khi design có AXI UART Lite); `XPAR_XUARTLITE_0/1_*` theo thứ tự instance trong design. Các macro khác
(đều có mặc định như bảng trên, đổi bằng `-D`): `EP_ZYNQMP_R5_UARTLITE_PORT` / `EP_ZYNQMP_R5_UARTLITE` (GUI, -1 = không có),
`EP_ZYNQMP_R5_UARTLITE2_PORT` / `EP_ZYNQMP_R5_UARTLITE2` (GNSS, -1 = không có),
`EP_ZYNQMP_R5_SERIAL_UART`, `EP_ZYNQMP_R5_SERIAL_COUNT`, `EP_ZYNQMP_R5_DI_EMIO` / `_DI_COUNT`, `EP_ZYNQMP_R5_DO_EMIO` /
`_DO_COUNT`, `EP_ZYNQMP_R5_EMIO_PIN0`, `EP_ZYNQMP_R5_LED_ALARM`. Sản phẩm yêu cầu 20 DI / 20 DO: board có 15 / 19 thì
dùng đúng số đó (log cảnh báo lúc khởi động). Job CI: `tools/ci/verify.sh r5-bringup`.

**Ethernet PS (giao diện web + UDP 14560)** – tùy chọn `-DEP_ZYNQMP_R5_NET=ON` (job CI `r5-net`):

- BSP: thêm thư viện **lwip220** (hoặc lwip213), `api_mode = SOCKET_API`, driver `emacps`; FreeRTOS
  `configSUPPORT_DYNAMIC_ALLOCATION = 1` + heap đủ cho các thread của lwIP (tcpip, nhận gói; ~32–64 KB). Pool gói/PCB của lwIP
  do cấu hình lwip của BSP quyết định (`mem_size`, `memp_n_pbuf`, `pbuf_pool_size`…), không thuộc framework.
- Macro (`EP_XILINX_DEFINES`): `EP_ZYNQMP_R5_EMAC_BASE` (mặc định `XPAR_XEMACPS_0_BASEADDR`; ZCU102/ZCU106: GEM3 = `0xFF0E0000`),
  `EP_ZYNQMP_R5_IP` / `_NETMASK` / `_GATEWAY` (chuỗi, mặc định `192.168.1.10` / `255.255.255.0` / `192.168.1.1` – trong
  `EP_XILINX_DEFINES` viết `EP_ZYNQMP_R5_IP=\"10.0.0.5\"`), `EP_ZYNQMP_R5_MAC` (6 byte, **mỗi board một MAC**),
  `EP_ZYNQMP_R5_DHCP=1` (cần `lwip_dhcp` trong BSP; hết `EP_ZYNQMP_R5_DHCP_TIMEOUT_MS` thì dùng IP tĩnh).
- Console in `net: static 192.168.1.10 ...` khi link lên; sau đó mở `http://192.168.1.10/`.

## Cấu hình phần cứng

- Chỉ số cổng & chức năng: `bringup_config.hpp` (cổng GCS/GNSS, baudrate, cặp loopback, invert DI, deadman DO `kOutputCommandTimeoutMs` (0 = tắt), định dạng + cấu hình HDLC của IMU).
- Thiết bị Linux tương ứng: `platform/hal/ports/linux_cpu/board_config.hpp`, ghi đè lúc chạy bằng `EP_BOARD_CONF` hoặc `EP_SERIAL<i>`, `EP_DI<i>`,
  `EP_DO<i>`, `EP_HDLC<i>`, `EP_NVRAM` (ví dụ: `deploy/ep_board.conf.example`).
- GPIO: Linux GPIO character device, uAPI **v2** (kernel >= 5.10) hoặc tự lùi về **v1** (kernel >= 4.8) khi header/kernel
  cũ (`platform/hal/ports/common/linux/gpio_uapi.hpp`). Với v1 trên header < 5.5, kéo lên/kéo xuống (bias) bị bỏ qua.
- Backend HDLC: `synclink:` (card SyncLink, cấu hình MGSL + N_HDLC), `nhdlc:` (tty đã cấu hình đồng bộ), `chardev:` (driver trả 1 khung/`read`),
  `packet:` (netdev generic-HDLC, cần `CAP_NET_RAW`).
