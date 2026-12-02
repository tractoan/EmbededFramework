#include "hal/can.hpp"

namespace hal {

bool can_bit_timing(std::uint32_t clock_hz, std::uint32_t bitrate, CanTiming& out, std::uint16_t max_prescaler,
                    std::uint8_t max_tseg1, std::uint8_t max_tseg2, std::uint16_t sample_permille,
                    std::uint32_t max_error_ppm) {
    if (clock_hz == 0 || bitrate == 0) return false;
    bool found           = false;
    std::uint64_t best_e = ~0ull;
    int best_sp_dist     = 1 << 30;
    // Số tq mỗi bit: 1 (sync) + tseg1 + tseg2; duyệt mọi số tq hợp lệ, chọn sai số nhỏ nhất rồi điểm lấy mẫu gần nhất.
    for (std::uint32_t tq = 1u + 1u + 1u; tq <= 1u + max_tseg1 + max_tseg2; ++tq) {
        const std::uint64_t div = static_cast<std::uint64_t>(bitrate) * tq;
        std::uint64_t brp       = (clock_hz + div / 2) / div;   // làm tròn
        if (brp < 1 || brp > max_prescaler) continue;
        const std::uint64_t actual = clock_hz / (brp * tq);
        const std::uint64_t e =
            actual > bitrate ? (actual - bitrate) * 1000000ull / bitrate : (bitrate - actual) * 1000000ull / bitrate;
        // tseg2 = phần sau điểm lấy mẫu; tseg1 = phần còn lại (trừ sync)
        int ts2 = static_cast<int>((tq * (1000u - sample_permille) + 500u) / 1000u);
        if (ts2 < 1) ts2 = 1;
        if (ts2 > max_tseg2) ts2 = max_tseg2;
        int ts1 = static_cast<int>(tq) - 1 - ts2;
        if (ts1 > max_tseg1) {
            ts2 += ts1 - max_tseg1;
            ts1 = max_tseg1;
        }
        if (ts1 < 1 || ts2 < 1 || ts2 > max_tseg2) continue;
        const int sp      = static_cast<int>((1 + ts1) * 1000 / tq);
        const int sp_dist = sp > sample_permille ? sp - sample_permille : sample_permille - sp;
        if (!found || e < best_e || (e == best_e && sp_dist < best_sp_dist)) {
            found        = true;
            best_e       = e;
            best_sp_dist = sp_dist;
            out.prescaler = static_cast<std::uint16_t>(brp);
            out.tseg1     = static_cast<std::uint8_t>(ts1);
            out.tseg2     = static_cast<std::uint8_t>(ts2);
            out.sjw       = static_cast<std::uint8_t>(ts2 < 4 ? ts2 : 4);
            out.actual    = static_cast<std::uint32_t>(actual);
            out.error_ppm = static_cast<std::int32_t>(actual >= bitrate ? e : -static_cast<std::int64_t>(e));
        }
    }
    return found && best_e <= max_error_ppm;
}

}  // namespace hal
