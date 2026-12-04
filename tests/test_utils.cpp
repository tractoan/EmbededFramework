#include <cstring>

#include "test_framework.hpp"
#include "utils/crc.hpp"
#include "utils/fixed_point.hpp"
#include "utils/ring_buffer.hpp"
#include "utils/sha1.hpp"

TEST(utils_crc_known_vectors) {
    const char* s = "123456789";   // check value chuẩn của các thuật toán CRC
    CHECK_EQ(utils::crc32(s, 9), 0xCBF43926u);
    CHECK_EQ(utils::crc16_ccitt(s, 9), 0x29B1u);
    CHECK_EQ(utils::crc16_modbus(s, 9), 0x4B37u);
    CHECK_EQ(utils::crc16_mcrf4xx(s, 9), 0x6F91u);
    CHECK_EQ(utils::crc16_x25(s, 9), 0x906Eu);
    CHECK_EQ(utils::crc16_mcrf4xx(s + 4, 5, utils::crc16_mcrf4xx(s, 4)), 0x6F91u);
    // Tính nối tiếp nhiều khối phải bằng tính một lần
    CHECK_EQ(utils::crc32(s + 4, 5, utils::crc32(s, 4)), 0xCBF43926u);
    CHECK_EQ(utils::crc16_ccitt(s + 4, 5, utils::crc16_ccitt(s, 4)), 0x29B1u);
}

TEST(utils_format_fixed) {
    CHECK(std::strcmp(utils::Fixed(-123, 1).c_str(), "-12.3") == 0);
    CHECK(std::strcmp(utils::Fixed(5, 1).c_str(), "0.5") == 0);
    CHECK(std::strcmp(utils::Fixed(-5, 1).c_str(), "-0.5") == 0);
    CHECK(std::strcmp(utils::Fixed(3305, 3).c_str(), "3.305") == 0);
    CHECK(std::strcmp(utils::Fixed(7, 2).c_str(), "0.07") == 0);
    CHECK(std::strcmp(utils::Fixed(42, 0).c_str(), "42") == 0);
    CHECK(std::strcmp(utils::Fixed(INT32_MIN, 1).c_str(), "-214748364.8") == 0);
    char small[4];
    CHECK_EQ(utils::format_fixed(small, sizeof(small), 12345, 1), 3u);   // cắt an toàn
    CHECK(std::strcmp(small, "123") == 0);
}

TEST(utils_ring_buffer_spsc) {
    utils::RingBuffer<int, 4> rb;   // dung lượng 3
    CHECK(rb.empty());
    CHECK(rb.push(1) && rb.push(2) && rb.push(3));
    CHECK(!rb.push(4));
    CHECK_EQ(rb.size(), 3u);
    int v = 0;
    CHECK(rb.pop(v) && v == 1);
    CHECK(rb.push(4));   // quay vòng
    int out[8] = {};
    CHECK_EQ(rb.pop(out, 8), 3u);
    CHECK(out[0] == 2 && out[1] == 3 && out[2] == 4);
    CHECK(!rb.pop(v));
}

TEST(utils_sha1_base64_vectors) {
    auto hex = [](const std::uint8_t* d, char* out) {
        static const char k[] = "0123456789abcdef";
        for (std::size_t i = 0; i < utils::Sha1::kDigestSize; ++i) {
            out[2 * i]     = k[d[i] >> 4];
            out[2 * i + 1] = k[d[i] & 15];
        }
        out[40] = '\0';
    };
    std::uint8_t d[utils::Sha1::kDigestSize];
    char h[41];
    utils::Sha1 s;
    s.update("abc", 3);
    s.finish(d);
    hex(d, h);
    CHECK(std::strcmp(h, "a9993e364706816aba3e25717850c26c9cd0d89d") == 0);
    s.reset();   // 448 bit: phần đệm tràn sang khối thứ hai
    const char* m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    s.update(m, std::strlen(m));
    s.finish(d);
    hex(d, h);
    CHECK(std::strcmp(h, "84983e441c3bd26ebaae4aa1f95129e5e54670f1") == 0);
    s.reset();   // nạp từng byte = nạp một lần
    for (int i = 0; i < 1000; ++i) s.update("a", 1);
    std::uint8_t d2[utils::Sha1::kDigestSize];
    s.finish(d2);
    char big[1000];
    std::memset(big, 'a', sizeof(big));
    s.reset();
    s.update(big, sizeof(big));
    s.finish(d);
    CHECK(std::memcmp(d, d2, sizeof(d)) == 0);

    char b[32];
    CHECK(utils::base64_encode("", 0, b, sizeof(b)) == 0 && b[0] == '\0');
    CHECK(utils::base64_encode("f", 1, b, sizeof(b)) == 4 && std::strcmp(b, "Zg==") == 0);
    CHECK(utils::base64_encode("fo", 2, b, sizeof(b)) == 4 && std::strcmp(b, "Zm8=") == 0);
    CHECK(utils::base64_encode("foobar", 6, b, sizeof(b)) == 8 && std::strcmp(b, "Zm9vYmFy") == 0);
    CHECK(utils::base64_encode("foobar", 6, b, 8) == 0);   // thiếu chỗ cho '\0'

    // RFC 6455 §1.3: Sec-WebSocket-Accept của khóa mẫu
    s.reset();
    const char* key = "dGhlIHNhbXBsZSBub25jZQ==258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    s.update(key, std::strlen(key));
    s.finish(d);
    CHECK(utils::base64_encode(d, sizeof(d), b, sizeof(b)) == 28 && std::strcmp(b, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=") == 0);
}
