#pragma once
// Bộ chọn kênh (mux) cho nhiều cổng serial dùng chung MỘT UART vật lý, nối một kênh tại một thời điểm
// (vd. core mux trong FPGA chọn bằng thanh ghi). Board trả cùng một IUart cho mọi cổng sau mux
// (IBoard::serial(i)) kèm mux + số kênh (IBoard::serial_mux(i, ch)); lớp trên (SerialPortBank) tự tuần tự hóa:
// chọn kênh -> giao dịch trọn vẹn (gửi + chờ phản hồi) -> nhả cho cổng khác.
#include <cstddef>

#include "core/status.hpp"

namespace hal {

class ISerialMux {
public:
    virtual ~ISerialMux() = default;
    virtual std::size_t channels() const          = 0;
    virtual core::Status select(std::size_t channel) = 0;   // nối UART tới kênh này (byte của kênh cũ bị bỏ)
};

}  // namespace hal
