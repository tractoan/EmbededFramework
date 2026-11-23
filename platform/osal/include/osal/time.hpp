#pragma once
#include <cstdint>

namespace osal {

std::uint64_t now_ms();             // thời gian đơn điệu từ lúc khởi động
void sleep_ms(std::uint32_t ms);
void yield();
// Chu kỳ tick của OS (ms, ≥ 1): độ phân giải của now_ms()/sleep_ms()/thời gian chờ. Lần chờ có thể kết thúc sớm
// hơn yêu cầu tới gần một tick (xem osal/detail/ticks.hpp).
std::uint32_t tick_ms();

}  // namespace osal
