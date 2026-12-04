#pragma once
// Ánh xạ phần cứng của bo mạch cần bring-up -> chức năng kiểm tra.
// Chỉ số cổng là chỉ số LOGIC của board (hal::IBoard::serial(i), digital_input(i)...);
// board port (hal/ports/<board>) ánh xạ tiếp sang /dev/ttyXXX, chân GPIO, kênh HDLC.
#include <cstddef>
#include <cstdint>

#include "hal/hdlc.hpp"
#include "device/imu.hpp"

namespace product::hw {

// ---------------------------------------------------------------- Serial
inline constexpr std::size_t kSerialCount = 12;
// Cổng giao diện: mặc định TỰ CHỌN theo board (kGcsPortAuto) = cổng đầu tiên có UART RIÊNG (không nằm sau bộ chọn
// kênh, không phải cổng GNSS): linux_sim/linux_cpu -> 0, zynqmp_r5 bring-up -> cổng AXI UART Lite (4).
// Ghi đè lúc build: -DEP_BRINGUP_GCS_PORT=<0..11> / -DEP_BRINGUP_GNSS_PORT=<0..11> (CMake), -1 = không có.
inline constexpr int kGcsPortAuto = -2;
#ifndef EP_BRINGUP_GCS_PORT
#define EP_BRINGUP_GCS_PORT -2
#endif
#ifndef EP_BRINGUP_GNSS_PORT
#define EP_BRINGUP_GNSS_PORT 1
#endif
inline constexpr int kGcsPort  = EP_BRINGUP_GCS_PORT;    // phần mềm giao diện (MAVLink); kGcsPortAuto = theo board
inline constexpr int kGnssPort = EP_BRINGUP_GNSS_PORT;   // máy thu GNSS (không có dữ liệu trong gnss.detect_ms -> loopback)
static_assert(kGcsPort >= kGcsPortAuto && kGcsPort < static_cast<int>(kSerialCount) &&
                  kGnssPort < static_cast<int>(kSerialCount) && (kGcsPort < 0 || kGcsPort != kGnssPort),
              "EP_BRINGUP_GCS_PORT / EP_BRINGUP_GNSS_PORT: chỉ số cổng 0..11 (khác nhau)");
// Nhóm cảm biến GNSS chờ tối đa thời gian này một fix (máy thu 1 Hz: > 1 s); 3 lần liên tiếp không có -> kSensorFault.
inline constexpr std::uint32_t kGnssReadTimeoutMs = 1500;
inline constexpr std::uint32_t kGcsBaudrate      = 115200;
// Kênh MAVLink thứ hai qua UDP (chỉ khi target có mạng): firmware nghe cổng này, trả lời địa chỉ gửi
// gần nhất (phần mềm giao diện gửi HEARTBEAT trước). 0 = tắt.
inline constexpr std::uint16_t kGcsUdpPort       = 14560;
// Giao diện web (target có mạng): http://<ip>:kWebPort/ ; 0 = tắt. CMake: -DEP_BRINGUP_WEB_PORT=... (mặc định 80 trên
// MCU, 8080 trên Linux/mô phỏng vì cổng < 1024 cần quyền root).
#ifndef EP_BRINGUP_WEB_PORT
#define EP_BRINGUP_WEB_PORT 80
#endif
inline constexpr std::uint16_t kWebPort = EP_BRINGUP_WEB_PORT;
inline constexpr std::uint32_t kLoopbackBaudrate = 115200;
// Loopback nối chéo từng cặp (vd. RS485 2 dây không tự nghe được chính nó): kLoopbackPeer[a] = b
// và kLoopbackPeer[b] = a. -1 = giắc loopback TX->RX trên chính cổng (RS232, RS422/RS485 4 dây).
inline constexpr std::int8_t kLoopbackPeer[kSerialCount] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

// ---------------------------------------------------------------- I/O số
inline constexpr std::size_t kInputCount  = 20;
inline constexpr std::size_t kOutputCount = 20;
inline constexpr std::uint32_t kInputInvertMask = 0;   // bit = 1: kênh tích cực mức thấp
// DO là một svc::Output loại Actuator. Deadman: DO tự tắt hết nếu không có lệnh output nào trong khoảng này
// (giao diện phải gửi lặp OUTPUT_SET). 0 = tắt deadman: DO giữ mức đã đặt cho tới lệnh kế tiếp / disarm.
inline constexpr std::uint32_t kOutputCommandTimeoutMs = 0;

// ---------------------------------------------------------------- IMU (SDLC/HDLC)
inline constexpr std::size_t kImuCount = 2;
inline const device::ImuFormat* const kImuFormat[kImuCount] = {&device::imu_formats::kLn200, &device::imu_formats::kHg1700};

inline hal::HdlcConfig imu_port_config(std::size_t /*imu*/) {
    hal::HdlcConfig c;
    c.bitrate  = 1000000;                          // SDLC 1 Mbit/s
    c.encoding = hal::HdlcConfig::Encoding::Nrz;
    c.crc      = hal::HdlcConfig::Crc::Crc16Ccitt;  // phần cứng kiểm tra FCS-16
    c.clock    = hal::HdlcConfig::Clock::External;  // IMU cấp clock
    return c;
}
inline constexpr bool kImuSoftwareFcs = false;      // true nếu bộ điều khiển trả cả 2 byte FCS
// Mỗi lần đọc chờ tối đa thời gian này một khung hợp lệ; 3 lần liên tiếp không có -> kSensorFault.
inline constexpr std::uint32_t kImuReadTimeoutMs = 100;

}  // namespace product::hw
