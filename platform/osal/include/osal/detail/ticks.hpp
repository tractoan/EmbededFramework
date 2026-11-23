#pragma once
// Đổi ms <-> tick cho các port RTOS – dùng chung để mọi port làm tròn GIỐNG NHAU (và test được trên host).
//
// Quy tắc: thời gian chờ > 0 ms luôn ít nhất 1 tick và làm tròn LÊN. Làm tròn xuống (vd. pdMS_TO_TICKS của
// FreeRTOS) biến sleep_ms(1) thành 0 tick ở tick < 1000 Hz: không ngủ (chỉ nhường task cùng priority), mọi
// vòng chờ đếm theo ms chạy hết trong vài µs.
//
// Chờ N tick trên RTOS kết thúc ở ranh giới tick thứ N, tức sau (N-1, N] chu kỳ tick thật – có thể NGẮN hơn
// số ms yêu cầu tới gần một tick. Code cần phân biệt "driver không chờ" với "chờ đủ" phải cho phép sai một tick
// (osal::tick_ms()).
#include <cstdint>

namespace osal::detail {

constexpr std::uint64_t ms_to_ticks_ceil(std::uint32_t ms, std::uint32_t tick_hz) {
    return tick_hz == 0 ? 0u : (static_cast<std::uint64_t>(ms) * tick_hz + 999u) / 1000u;
}

constexpr std::uint64_t ticks_to_ms(std::uint64_t ticks, std::uint32_t tick_hz) {
    return tick_hz == 0 ? 0u : ticks * 1000u / tick_hz;   // không dùng "ms mỗi tick" nguyên: sai ở 300 Hz, = 0 ở > 1 kHz
}

// Chu kỳ tick làm tròn lên, tối thiểu 1 ms (độ phân giải của osal::now_ms()).
constexpr std::uint32_t tick_period_ms(std::uint32_t tick_hz) {
    return tick_hz == 0 || tick_hz >= 1000u ? 1u : static_cast<std::uint32_t>((1000u + tick_hz - 1u) / tick_hz);
}

}  // namespace osal::detail
