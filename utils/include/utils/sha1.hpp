#pragma once
// SHA-1 (FIPS 180-4) và base64 (RFC 4648) – đủ cho bắt tay WebSocket (RFC 6455: base64(SHA1(key + GUID))).
// KHÔNG dùng SHA-1 cho mục đích bảo mật. Không cấp phát, không phụ thuộc nền tảng.
#include <cstddef>
#include <cstdint>

namespace utils {

class Sha1 {
public:
    static constexpr std::size_t kDigestSize = 20;

    Sha1() { reset(); }
    void reset();
    void update(const void* data, std::size_t len);
    void finish(std::uint8_t out[kDigestSize]);   // sau finish() phải reset() trước khi dùng lại

private:
    void block(const std::uint8_t* p);
    std::uint32_t h_[5]{};
    std::uint64_t total_ = 0;   // số byte đã nạp
    std::uint8_t buf_[64]{};
    std::size_t used_ = 0;
};

// Độ dài chuỗi base64 (có '=' đệm, không gồm '\0') của n byte.
constexpr std::size_t base64_length(std::size_t n) { return ((n + 2) / 3) * 4; }
// Mã hóa n byte vào out (cap >= base64_length(n) + 1, thêm '\0'). Trả độ dài, 0 nếu out không đủ.
std::size_t base64_encode(const void* data, std::size_t n, char* out, std::size_t cap);

}  // namespace utils
