#pragma once
// Bộ điều khiển CAN 2.0 (khung cổ điển, tối đa 8 byte dữ liệu). Board ánh xạ tới phần cứng thật
// (Zynq PS: XCanPs; Linux: SocketCAN) hoặc mô phỏng.
#include <cstddef>
#include <cstdint>

#include "core/status.hpp"

namespace hal {

struct CanFrame {
    std::uint32_t id     = 0;       // 11 bit (chuẩn) hoặc 29 bit (mở rộng)
    bool extended        = false;
    bool rtr             = false;
    std::uint8_t len     = 0;       // 0..8
    std::uint8_t data[8] = {};
};

struct CanConfig {
    std::uint32_t bitrate = 500000;   // bit/s; board tự tính bit timing (sai số trả về qua CanTiming)
    bool listen_only      = false;
};

enum class CanBusState : std::uint8_t { Active = 0, Warning, Passive, BusOff, Stopped };

struct CanStatus {
    CanBusState state       = CanBusState::Stopped;
    std::uint8_t tx_errors  = 0;   // TEC
    std::uint8_t rx_errors  = 0;   // REC
    std::uint32_t bitrate   = 0;   // tốc độ thực đặt được (0 = không biết, vd. SocketCAN cấu hình ngoài)
};

class ICan {
public:
    virtual ~ICan() = default;
    virtual core::Status open(const CanConfig& cfg) = 0;   // cấu hình + vào chế độ hoạt động
    virtual void close()                            = 0;
    // Gửi một khung; chờ tối đa timeout_ms nếu bộ đệm gửi đầy. Busy/Timeout/Error khi không gửi được.
    virtual core::Status write(const CanFrame& frame, std::uint32_t timeout_ms) = 0;
    // Nhận một khung; Timeout nếu không có khung trong timeout_ms (0 = không chờ).
    virtual core::Status read(CanFrame& frame, std::uint32_t timeout_ms) = 0;
    virtual CanStatus status() const = 0;
};

// Bit timing cổ điển: bit = (1 + tseg1 + tseg2) time quanta, tq = prescaler / f_clk.
struct CanTiming {
    std::uint16_t prescaler = 0;   // 1..max_prescaler
    std::uint8_t tseg1      = 0;   // prop + phase1 (tq)
    std::uint8_t tseg2      = 0;   // phase2 (tq)
    std::uint8_t sjw        = 0;
    std::uint32_t actual    = 0;   // bit/s đạt được
    std::int32_t error_ppm  = 0;   // (actual - yêu cầu) / yêu cầu
};
// Tìm bit timing gần `bitrate` nhất với điểm lấy mẫu ~sample_permille (mặc định 80 %). false nếu không có
// cấu hình nào sai số <= max_error_ppm (CAN chịu tổng sai lệch ~1,58 %; mặc định chấp nhận 0,5 %).
bool can_bit_timing(std::uint32_t clock_hz, std::uint32_t bitrate, CanTiming& out, std::uint16_t max_prescaler = 256,
                    std::uint8_t max_tseg1 = 16, std::uint8_t max_tseg2 = 8, std::uint16_t sample_permille = 800,
                    std::uint32_t max_error_ppm = 5000);

}  // namespace hal
