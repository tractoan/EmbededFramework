#pragma once
// Làm tròn / kiểm tra số thực KHÔNG dùng phần C99 của <cmath> (std::lround, std::round, std::isfinite...).
// libstdc++ của một số toolchain nhúng được build không có _GLIBCXX_USE_C99_MATH[_TR1] (thư viện C thiếu các hàm
// đó) -> `'lround' is not a member of 'std'`. Code chạy trên target dùng các hàm dưới đây; job CI `no-c99-math`
// biên dịch toàn bộ với libstdc++ giả lập thiếu cờ để giữ quy tắc này.
#include <cstdint>
#include <cstring>

namespace utils {

// Hữu hạn (không NaN, không ±Inf): exponent khác toàn 1 (IEEE-754).
inline bool is_finite(float v) {
    std::uint32_t bits;
    std::memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7F800000u) != 0x7F800000u;
}
inline bool is_finite(double v) {
    std::uint64_t bits;
    std::memcpy(&bits, &v, sizeof(bits));
    return (bits & 0x7FF0000000000000ull) != 0x7FF0000000000000ull;
}

// Làm tròn tới số nguyên gần nhất, nửa làm tròn RA XA 0 – cùng kết quả std::lround.
// Điều kiện: v hữu hạn và nằm trong miền của kiểu đích (người gọi kiểm tra trước).
// Không dùng "v + 0.5": 0.49999997f + 0.5f làm tròn thành 1.0f. Phần lẻ v - trunc(v) luôn chính xác.
inline std::int32_t round_to_i32(float v) {
    const auto i      = static_cast<std::int32_t>(v);   // cắt về 0
    const float frac  = v - static_cast<float>(i);
    if (frac >= 0.5f) return i + 1;
    if (frac <= -0.5f) return i - 1;
    return i;
}
inline std::int64_t round_to_i64(double v) {
    const auto i      = static_cast<std::int64_t>(v);
    const double frac = v - static_cast<double>(i);
    if (frac >= 0.5) return i + 1;
    if (frac <= -0.5) return i - 1;
    return i;
}

}  // namespace utils
