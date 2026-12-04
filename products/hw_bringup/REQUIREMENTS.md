# Yêu cầu – Firmware bring-up phần cứng (`hw_bringup`)

> Yêu cầu của **framework** (lớp, bộ nhớ, HAL, giao thức…) nằm ở [`docs/REQUIREMENTS.md`](../../docs/REQUIREMENTS.md);
> sản phẩm này tương ứng PROD-005…007 ở đó. File này giữ yêu cầu **của sản phẩm** (SER/GNS/DIO/IMU/MAV…).

> **Cách dùng file này**
> - Đây là nguồn yêu cầu chính của sản phẩm `products/hw_bringup`. Sửa trực tiếp các mục bên dưới, rồi đưa file vào prompt, ví dụ:
>   *"Cập nhật firmware theo `products/hw_bringup/REQUIREMENTS.md`, chỉ những mục có trạng thái `Mới` hoặc `Sửa`."*
> - Mỗi yêu cầu có **mã** (vd. `SER-03`) để tham chiếu trong prompt, commit và test.
> - Cột **Trạng thái**: `Đã làm` · `Mới` (cần làm) · `Sửa` (đổi so với bản đã làm) · `Bỏ` (gỡ khỏi firmware) · `Chờ` (cần thêm thông tin).
> - Giá trị trong cột **Mặc định hiện tại** là lựa chọn đang có trong code. Muốn đổi: sửa giá trị và đặt trạng thái `Sửa`.
> - Mục **7. Câu hỏi mở** là các thông tin còn thiếu; trả lời ngay trong file.
> - Ghi lại mỗi lần đổi yêu cầu ở mục **9. Lịch sử thay đổi**.

---

## 1. Tổng quan

| Mã | Yêu cầu | Trạng thái |
|---|---|---|
| GEN-01 | Phần mềm nhúng chạy trên **CPU** (Linux) để bring-up phần cứng, xây dựng trên framework `EmbededFramework` (đúng phân lớp HAL / OSAL / Services / Middleware / App / Product). | Đã làm |
| GEN-02 | Giao tiếp với **phần mềm giao diện** (GUI) qua **MAVLink v1** trên một cổng serial (bản tin dùng kiểu do mavgen sinh). | Đã làm |
| GEN-03 | Chạy được trên **bản mô phỏng** (PC, không cần phần cứng) để phát triển GUI và test tự động. | Đã làm |
| GEN-04 | Một phần cứng hỏng/thiếu **không làm dừng** firmware; các phần còn lại vẫn được kiểm tra và báo cáo. | Đã làm |
| GEN-05 | Mọi sự kiện quan trọng được báo cho người vận hành (GUI: `STATUSTEXT`; console: log). | Đã làm |

### Phần cứng cần kiểm tra

| Nhóm | Số lượng | Giao tiếp | Ghi chú |
|---|---|---|---|
| Cổng serial | 12 | RS232 / RS485 | 1 cổng GUI, 1 cổng GNSS, 10 cổng loopback |
| Digital input | 20 | GPIO | |
| Digital output | 20 | GPIO | |
| IMU | 2 (2 loại khác nhau) | SDLC / HDLC | xem mục 5 |
| Máy thu GNSS | 0 hoặc 1 | serial | có thể không được lắp |

---

## 2. Cổng serial

| Mã | Yêu cầu | Mặc định hiện tại | Trạng thái |
|---|---|---|---|
| SER-01 | Có 12 cổng serial, đánh chỉ số logic 0..11. | 12 | Đã làm |
| SER-02 | 1 cổng dành cho phần mềm giao diện (MAVLink). | cổng **0**, 115200 bps, 8N1 | Đã làm |
| SER-03 | 1 cổng dành cho máy thu GNSS. | cổng **1**, `gnss.baud` = 115200 | Đã làm |
| SER-04 | 10 cổng còn lại kiểm tra **loopback** liên tục. | cổng 2..11, 115200 bps | Đã làm |
| SER-05 | Khung thử loopback có số thứ tự + CRC; PASS khi nhận lại đúng nguyên khung. | 18 byte: `55 AA port seq` + 12 byte mẫu + CRC16 | Đã làm |
| SER-06 | Phân loại kết quả: PASS / TIMEOUT / MISMATCH / OPEN-ERR; đếm số lần pass/fail từng cổng. | | Đã làm |
| SER-07 | Chu kỳ và thời gian chờ loopback cấu hình được lúc chạy. | `ser.period_ms` = 200, `ser.timeout_ms` = 50 | Đã làm |
| SER-08 | Hỗ trợ RS485 2 dây: tự nghe lại (echo) hoặc nối chéo từng cặp cổng. | không cặp nào; giắc TX→RX từng cổng | Đã làm |
| SER-09 | Báo người vận hành khi một cổng đổi PASS ↔ FAIL, chống báo dồn dập khi cổng chập chờn. | tối đa 1 thông báo / 5 s / cổng | Đã làm |
| SER-10 | Board mà các cổng loopback dùng chung MỘT UART qua bộ chọn kênh (Zynq R5: PS UART0 + core mux): thử lần lượt từng cổng. Cổng có luồng dữ liệu liên tục (GNSS, GUI) có UART riêng. | mỗi lần thử: chọn kênh → bỏ byte cũ → gửi → chờ phản hồi; GNSS = AXI UART Lite #2 (cổng 1), GUI = AXI UART Lite #1 (cổng 4) | Đã làm |
| SER-10 | _(thêm yêu cầu mới ở đây)_ | | |

**Cần điền:** cổng nào là RS232, cổng nào RS485 (2 dây / 4 dây), tên thiết bị Linux tương ứng → mục 7.

---

## 3. Máy thu GNSS

| Mã | Yêu cầu | Mặc định hiện tại | Trạng thái |
|---|---|---|---|
| GNS-01 | Khi khởi động, trong **5 giây** nếu cổng GNSS không nhận được dữ liệu → coi như không có máy thu, chuyển cổng đó sang kiểm tra loopback. | `gnss.detect_ms` = 5000 | Đã làm |
| GNS-02 | Có dữ liệu (bất kỳ byte nào) trong cửa sổ trên → trạng thái CONNECTED. | điều kiện: ≥ 1 byte | Đã làm |
| GNS-03 | Khi CONNECTED: chuyển tiếp dữ liệu máy thu lên GUI. | `SERIAL_CONTROL` (GPS1, REPLY); bật/tắt bằng `gnss.forward` | Đã làm |
| GNS-04 | Nhận **lệnh cấu hình** từ GUI và gửi tới máy thu (chỉ khi có kết nối máy thu). | `SERIAL_CONTROL` (GPS1); không có máy thu → bỏ lệnh + báo | Đã làm |
| GNS-05 | GUI đổi được baudrate cổng máy thu. | trường `baudrate` của `SERIAL_CONTROL` | Đã làm |
| GNS-06 | Chỉ dò máy thu lúc khởi động; cắm máy thu sau 5 s thì phải khởi động lại. | | Đã làm |
| GNS-07 | _(vd. nhận dạng chặt hơn: chỉ coi là GNSS khi nhận đúng câu NMEA/UBX hợp lệ?)_ | | Chờ |
| GNS-08 | Giải mã NMEA của máy thu, gửi **thời gian (UTC), vĩ độ, kinh độ** lên PC. | GGA + RMC, mọi talker, bắt buộc checksum; `GNSS_FIX` (185) + `GPS_RAW_INT` mỗi chu kỳ đo | Đã làm |

---

## 4. Digital input / output

| Mã | Yêu cầu | Mặc định hiện tại | Trạng thái |
|---|---|---|---|
| DIO-01 | Đọc 20 input, gửi trạng thái lên GUI. | đọc mỗi 20 ms; gửi khi đổi + mỗi `io.report_ms` = 200 ms | Đã làm |
| DIO-02 | GUI đặt được 20 output (từng kênh hoặc nhiều kênh một lúc). | `OUTPUT_SET` (mask/value), `MAV_CMD_DO_SET_RELAY` | Đã làm |
| DIO-03 | Sau mỗi lệnh output, gửi lại trạng thái input/output ngay. | `IO_STATUS` | Đã làm |
| DIO-04 | Trạng thái an toàn khi khởi động: tắt mọi output. | tắt hết (và khi tắt máy / disarm / deadman) | Đã làm |
| DIO-08 | DO phải được **arm** mới xuất; GUI arm/disarm được; disarm → tắt mọi DO, lệnh output bị từ chối và báo. | tự arm khi khởi động (`io.do_arm` = 1); `MAV_CMD_COMPONENT_ARM_DISARM`; trạng thái trong `IO_STATUS.output_state` | Đã làm |
| DIO-09 | Deadman: không có lệnh output trong T ms → tắt mọi DO (GUI phải gửi lặp lệnh). | tắt (`kOutputCommandTimeoutMs` = 0) | Đã làm |
| DIO-05 | Input tích cực mức thấp cấu hình được theo kênh. | không kênh nào đảo | Đã làm |
| DIO-06 | _(vd. tự động thử DO→DI bằng jig, chạy lần lượt từng kênh và báo kết quả?)_ | | Chờ |
| DIO-07 | _(vd. chống dội (debounce) input? bao nhiêu ms?)_ | không có | Chờ |

---

## 5. IMU (SDLC/HDLC)

| Mã | Yêu cầu | Mặc định hiện tại | Trạng thái |
|---|---|---|---|
| IMU-01 | 2 IMU, mỗi IMU một cổng SDLC/HDLC. | IMU0 → HDLC 0, IMU1 → HDLC 1 | Đã làm |
| IMU-02 | Giải mã khung theo định dạng của từng loại IMU. | IMU0 = `ln200`, IMU1 = `hg1700` (**giả định**, xem 7) | Chờ |
| IMU-03 | Gửi dữ liệu IMU lên GUI: gyro, accel, status, tần số khung đo được, số khung, số lỗi. | `IMU_DATA`, `imu.rate_hz` = 10 Hz mỗi IMU | Đã làm |
| IMU-04 | Gửi kèm khung thô để đối chiếu với ICD khi bring-up. | 48 byte đầu khung | Đã làm |
| IMU-05 | Báo khi IMU mất dữ liệu / có lại dữ liệu / không mở được cổng. | ngưỡng `imu.timeout_ms` = 500 | Đã làm |
| IMU-06 | Thông số đường truyền SDLC. | 1 Mbit/s, NRZ, clock ngoài, FCS-16 kiểm bằng phần cứng | Chờ |
| IMU-07 | _(vd. gửi lệnh khởi động/BIT tới IMU? IMU có cần lệnh để bắt đầu phát không?)_ | không gửi gì | Chờ |
| IMU-08 | _(vd. ghi log dữ liệu IMU đầy đủ tần số ra file?)_ | không | Chờ |

---

## 5b. CAN (PS CAN0)

| Mã | Yêu cầu | Thông số | Trạng thái |
|---|---|---|---|
| CAN-01 | Kiểm tra CAN0 qua **thiết bị CAN loopback** ngoài (thiết bị gửi trả mọi khung nhận được): gửi khung thử, chờ nhận lại đúng dữ liệu. | khung 8 byte: `0xCA`, seq, mẫu LFSR, CRC16; mỗi `can.period_ms` = 200 ms, chờ `can.timeout_ms` = 50 ms (+ thời gian truyền) | Đã làm |
| CAN-02 | Tốc độ bus cấu hình được lúc chạy. | `can.bitrate` = **78850** bit/s (Zynq: bit timing tự tính từ clock CAN 100 MHz -> 78 802 bit/s, −0,06 %); Linux: đặt bằng `ip link` | Đã làm |
| CAN-03 | ID khung thử và ID mong đợi của khung trả về cấu hình được. | `can.tx_id` = 0x123 (> 0x7FF: 29 bit), `can.rx_id` = −1 (mọi ID) | Đã làm |
| CAN-04 | Phân loại kết quả: PASS / TIMEOUT / MISMATCH (sai dữ liệu hoặc ID) / OPEN-ERR / BUS-OFF / TX-ERR; đếm pass/fail, khung lạ, độ trễ; trạng thái bus + TEC/REC. | | Đã làm |
| CAN-05 | Báo người vận hành khi PASS ↔ FAIL và khi bus đổi trạng thái. | tối đa 1 thông báo PASS/FAIL / 5 s | Đã làm |
| CAN-06 | Bật/tắt kiểm tra. | `can.enable` = 1; CLI `can on/off` | Đã làm |

## 6. Giao diện với phần mềm giao diện (MAVLink)

| Mã | Yêu cầu | Mặc định hiện tại | Trạng thái |
|---|---|---|---|
| MAV-01 | MAVLink **v1** (STX 0xFE, msgid 8 bit). | sysid 1, compid 1, heartbeat 1 Hz | Đã làm |
| MAV-02 | Dialect riêng cho phép GUI sinh mã bằng mavgen; firmware dùng chính mã mavgen sinh từ cùng XML. | `tools/mavlink/bringup.xml` (wire protocol 1.0), ID 180–186; mã C ở `communication/mavlink/dialects/bringup/generated` | Đã làm |
| MAV-03 | Gửi lên: trạng thái loopback. | `SERIAL_LOOPBACK_STATUS` mỗi `ser.report_ms` = 500 ms | Đã làm |
| MAV-04 | Gửi lên: trạng thái input (và output). | `IO_STATUS` | Đã làm |
| MAV-05 | Gửi lên: dữ liệu IMU. | `IMU_DATA` | Đã làm |
| MAV-06 | Gửi lên: trạng thái chung (GNSS, cổng GUI/GNSS). | `BRINGUP_STATUS` 1 Hz | Đã làm |
| MAV-07 | Nhận xuống: thiết lập output. | `OUTPUT_SET`, `MAV_CMD_DO_SET_RELAY` | Đã làm |
| MAV-08 | Nhận xuống: lệnh cấu hình máy thu GNSS. | `SERIAL_CONTROL` (GPS1) | Đã làm |
| MAV-09 | Đọc/ghi/lưu tham số từ GUI. | `PARAM_*`, `MAV_CMD_PREFLIGHT_STORAGE` | Đã làm |
| MAV-11 | Nhận xuống: arm/disarm output. | `COMMAND_LONG` `MAV_CMD_COMPONENT_ARM_DISARM` (param1 = 1/0) | Đã làm |
| MAV-10 | Phát hiện mất kết nối GUI. | không thấy heartbeat GUI 3 s | Đã làm |
| MAV-12 | Gửi lên: kết quả kiểm tra CAN. | `CAN_LOOPBACK_STATUS` (186) mỗi `can.report_ms` = 500 ms | Đã làm |
| MAV-12 | GUI kết nối được qua mạng (UDP) ngoài cổng serial, khi CPU có Ethernet. | UDP 14560, trả lời địa chỉ gửi gần nhất | Đã làm |
| MAV-13 | Giao diện web: firmware phục vụ trang `http://<ip>/` (giám sát serial/DI/DO/IMU/CAN/GNSS, điều khiển DO + arm, tham số, lệnh GNSS); trình duyệt nói MAVLink v1 qua WebSocket `/mavlink`. Một trình duyệt mỗi lúc (tab mới thay tab cũ). | cổng 80 (mô phỏng / Linux: 8080, `EP_BRINGUP_WEB_PORT`); Zynq R5 qua Ethernet PS (`-DEP_ZYNQMP_R5_NET=ON`) | Đã làm |
| MAV-11 | _(vd. GUI cần lệnh bắt đầu/dừng kiểm tra, reset bộ đếm, xuất báo cáo PASS/FAIL tổng?)_ | | Chờ |

---

## 7. Câu hỏi mở (cần trả lời để hoàn thiện)

| # | Câu hỏi | Trả lời |
|---|---|---|
| Q1 | Tên/model chính xác của 2 IMU? Có ICD (tài liệu định dạng khung) không? | |
| Q2 | Định dạng khung từng IMU: độ dài, thứ tự byte, vị trí trường, hệ số LSB, checksum, tần số, byte địa chỉ/mã bản tin. | |
| Q3 | Bộ điều khiển SDLC/HDLC trên bo mạch là gì (card SyncLink, FPGA, chip SCC…)? Driver Linux nào? Có trả về FCS trong khung không? | |
| Q4 | Bitrate, mã hóa đường truyền (NRZ/NRZI/FM), nguồn clock của từng IMU. | |
| Q5 | CPU/bo mạch và hệ điều hành (x86/ARM, bản Linux, kernel)? Biên dịch chéo hay biên dịch trên máy? | |
| Q6 | Ánh xạ 12 cổng serial → `/dev/tty*`, cổng nào RS232 / RS485 2 dây / RS485 4 dây. | |
| Q7 | Ánh xạ 20 DI / 20 DO → `gpiochip:line`; kênh nào tích cực mức thấp? | |
| Q8 | Baudrate cổng GUI? (115200 chỉ đủ cho IMU ~10 Hz; IMU 100 Hz cần ≥ 460800.) | |
| Q9 | Model máy thu GNSS, giao thức (NMEA/UBX/khác), baudrate mặc định? | |
| Q10 | Jig test có nối DO[i] → DI[i] không (để tự động thử IO)? | |
| Q11 | Phần mềm giao diện viết bằng ngôn ngữ gì (C#, Qt/C++, Python)? Cần sinh mã MAVLink cho ngôn ngữ nào? | |
| Q12 | Tiêu chí PASS tổng thể của bo mạch (vd. mỗi cổng ≥ N lần pass liên tiếp, IMU đủ tần số danh định…)? | |

---

## 8. Ràng buộc kỹ thuật

| Mã | Ràng buộc | Trạng thái |
|---|---|---|
| CON-01 | C++17, không exception, không RTTI; không cấp phát heap sau khởi động (theo quy ước framework). | Đã làm |
| CON-02 | Nghiệp vụ không truy cập HAL trực tiếp; chỉ qua Event/Param/interface thiết bị. | Đã làm |
| CON-03 | Ánh xạ thiết bị Linux đổi được lúc chạy, không cần build lại (`EP_BOARD_CONF`, `EP_SERIAL<i>`…). | Đã làm |
| CON-04 | Có unit test cho logic quan trọng (phát hiện GNSS 5 s, loopback, giải mã IMU, MAVLink). | Đã làm |
| CON-05 | Chạy như dịch vụ systemd, tự khởi động lại. | Đã làm |
| CON-06 | Không cấp phát heap sau khởi động (bộ chặn heap của framework); dữ liệu lớn dùng `msg::Buffer` + pool tĩnh. | Đã làm |
| CON-07 | Priority và stack của từng task cấu hình được (IMU 12, GNSS 10, giao diện 9, app 8, loopback 5, console 4). | Đã làm |

---

## 9. Lịch sử thay đổi

| Ngày | Người | Thay đổi |
|---|---|---|
| 2026-11-03 | | Bản đầu: 12 serial (1 GUI, 1 GNSS, 10 loopback), GNSS 5 s → loopback, 20 DI / 20 DO, 2 IMU SDLC/HDLC, MAVLink. |
| 2026-11-06 | | Nâng cấp theo framework mới (nhánh main): cấu trúc platform/communication/app.business, target `linux_cpu`, Event + Buffer, CON-06, CON-07. |
| 2026-11-09 | | Nâng cấp theo main mới: lớp messaging (`msg::`), MAVLink v2 tách thành `communication/mavlink2` (song song MAVLink v1 của framework), HAL Linux dùng chung, priority SCHED_FIFO trên `linux_cpu`, MAV-12 (UDP). |
| 2026-11-09 | | Cập nhật theo main (QNX): HAL dùng chung tách `common/posix` + `common/linux`, `linux_cpu` dùng `EP_HAL_COMMON="posix;linux"`. Không đổi yêu cầu. |
| 2026-11-09 | | Cập nhật theo main (ModuleWorker): ghi lệnh GNSS chuyển sang worker `gnss_tx` riêng của `SerialBringup`. Không đổi yêu cầu. |
| 2026-11-09 | | GNS-08: giải mã NMEA (GGA/RMC) gửi giờ UTC, lat, lon lên PC qua `GNSS_FIX` + `GPS_RAW_INT`. |
| 2026-11-09 | | Tách GNSS: `svc::GnssReceiver` (service: đọc/giải mã NMEA, gửi lệnh) + `app::GnssBringup` (business: luật 5 s, báo cáo); `SerialBringup` chỉ còn loopback. Không đổi yêu cầu. |
| 2026-11-13 | | Cập nhật theo main (SensorScheduler, Topic, Actuator): IMU đọc qua `SensorScheduler` + `msg::Topic`, driver `device::HdlcImu` không thread. DO chưa chuyển sang `Actuator` (cần quyết định arm/deadman). Không đổi yêu cầu. |
| 2026-11-13 | | Cập nhật theo main (Nios II, PR #9): các mã framework của nhánh bị trùng được đánh số lại – SRC-18…21, HAL-017…020, TGT-008, VER-013/014, PLN-013/014. Không đổi yêu cầu. |
| 2026-11-13 | | Cập nhật theo main (đặc tả yêu cầu framework `docs/REQUIREMENTS.md`): bổ sung các yêu cầu tầng framework của nhánh (HAL-017…020, DEV-003…006, SVC-008/009, COMM-008/009, TGT-008, PROD-005…007, DEF-011…016). |
| 2026-11-19 | | Cập nhật theo main (PR #10, gộp output): `CommandOutput` → `CommandReply` trong các module bring-up; LED là output loại Indicator (`sys outputs`); mã framework của nhánh bị trùng được đánh số lại – SRC-19…22, DD-09/10. DO vẫn chưa chuyển sang `Output<Cmd>` (cần quyết định arm/deadman, PLN-013). Không đổi yêu cầu. |
| 2026-11-19 | | DIO-08, DIO-09, MAV-10: DO chuyển sang cơ chế output của framework (`svc::DigitalOutputs`, `Output` loại Actuator): an toàn lúc khởi động/tắt, arm/disarm từ GUI (`MAV_CMD_COMPONENT_ARM_DISARM`, CLI `io arm|disarm`), tự arm khi khởi động (`io.do_arm`), deadman tùy chọn (mặc định tắt); `IO_STATUS` thêm trường mở rộng `output_state`. Thêm 1 thread giám sát output (`out_sup`). |
| 2026-11-19 | | Cập nhật theo main (PR #11, cấu hình cảm biến): không đổi code sản phẩm (IMU vẫn đọc qua `SensorScheduler` nhóm Blocking); mã framework của nhánh bị trùng được đánh số lại – SRC-21…25, DD-11/12, DEF-012…017, DEV-004…007. Không đổi yêu cầu. |
| 2026-11-19 | | GNSS dùng được như cảm biến của framework: `device::NmeaFixParser` (Parser của `StreamSensorTask`, một fix mỗi epoch); `svc::GnssReceiver` dùng cùng bộ gom (bỏ luật 2 s theo đồng hồ: RMC ra fix khi chưa thấy GGA hoặc ≥ 2 RMC từ GGA cuối). Không đổi yêu cầu của sản phẩm. |
| 2026-11-19 | | Bỏ `svc::GnssReceiver`: GNSS chỉ còn một đường – cảm biến của framework (`svc::SerialStreamPort` → `StreamSensorTask<NmeaFixParser>` → `Topic<GnssFix>`, thread `gnss`); lệnh/đổi baud do worker `gnss_tx` của `GnssBringup` ghi. +1 thread (21). Không đổi yêu cầu. |
| 2026-11-25 | | Cập nhật theo main (PR #12…#17: tick RTOS, CI + giả lập, cảm biến nhiệt, runtime, SMP): HAL `linux_cpu` bỏ `<net/if.h>` (luật phân lớp mức include mới); mã framework của nhánh chuyển sang dải riêng 101+ (SRC-101…107, HAL-101…104, DEV-101…105, SVC-101…104, COMM-101/102, DD-101/102, DEF-101…107, PROD-101…103, VER-101/102, PLN-101/102, TGT-101, UTIL-101). Không đổi yêu cầu. |
| 2026-11-25 | | MAV-01, MAV-02: chuyển sang **MAVLink v1** của framework; bản tin riêng đổi ID 62000–62005 → 180–185 (v1: msgid 8 bit), `IO_STATUS.output_state` thành trường thường (v1 không có trường mở rộng); firmware dùng kiểu bản tin do mavgen sinh. Sửa `SERIAL_CONTROL` device GPS1 = 2 (trước đây gửi/nhận 1 = TELEM2). GUI cũ (v2) phải sinh lại mã từ `bringup.xml`. |
| 2026-11-26 | | SER-10: port Zynq UltraScale+ R5 (FreeRTOS) cho bring-up – 12 serial = PS UART0 + core mux (AXI, giá trị = số kênh), cổng GUI = AXI UART Lite (cổng logic 4), DI/DO = EMIO (15 in / 19 out), 2 IMU = core giải mã HDLC (AXI-Lite + ngắt, bản đồ thanh ghi đề xuất `imu_core_regs.hpp`). Chọn cổng GUI/GNSS lúc build: `EP_BRINGUP_GCS_PORT` / `EP_BRINGUP_GNSS_PORT`. |
| 2026-12-01 | | Cổng GUI mặc định tự chọn theo board (`EP_BRINGUP_GCS_PORT=auto`: cổng đầu tiên có UART riêng) – trên Zynq R5 là AXI UART Lite (cổng 4) thay vì cổng 0 sau mux UART0. |
| 2026-12-01 | | SER-10: trên Zynq R5, máy thu GNSS có UART riêng (AXI UART Lite #2, cổng 1) – không qua mux, nhận liên tục song song với loopback; chỉ các cổng loopback chung PS UART0 + mux. |
| 2026-12-01 | | SER-10: core mux là ma trận hai chiều (16 core UART ↔ 20 cổng; thanh ghi A_RX[core], B_TX[cổng]); firmware nối GNSS ↔ UART Lite #2, GUI ↔ UART Lite #1 lúc khởi động và UART0 ↔ cổng loopback khi thử. Macro `EP_ZYNQMP_R5_UART_MUX_ADDR` đổi thành `EP_ZYNQMP_R5_UART_XBAR_BASE`. |
| 2026-12-02 | | CAN-01…06, MAV-12: kiểm tra PS CAN0 qua thiết bị CAN loopback ngoài (78 850 bit/s), bản tin `CAN_LOOPBACK_STATUS` (186); Zynq R5 (`XCanPs`), Linux (SocketCAN), mô phỏng. Sửa mã trùng: arm/disarm output là MAV-11 (trước đây ghi nhầm MAV-10). |
| 2026-12-04 | | MAV-13: giao diện web (HTTP + WebSocket trên cùng cổng TCP, trang nhúng gzip trong firmware); Zynq R5 có Ethernet PS (XEmacPs + lwIP của BSP) khi build với `-DEP_ZYNQMP_R5_NET=ON` – kèm GUI qua UDP 14560. +1 kênh `web` (thread link), stack pool 64 KB. |
| | | |

---

## Phụ lục – Mẫu prompt

```
Đọc products/hw_bringup/REQUIREMENTS.md.
Thực hiện các yêu cầu có trạng thái "Mới" hoặc "Sửa": <liệt kê mã, vd. DIO-06, IMU-02>.
Dùng câu trả lời ở mục 7 (Q1, Q2...) làm thông tin đầu vào.
Giữ nguyên các mục "Đã làm" khác. Cập nhật test, README của sản phẩm, và đổi trạng thái các mục đã xong thành "Đã làm".
```
