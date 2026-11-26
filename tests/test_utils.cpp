#include <cstring>

#include <cmath>
#include "utils/fmath.hpp"
#include "test_framework.hpp"
#include "utils/crc.hpp"
#include "utils/fixed_point.hpp"
#include "utils/ring_buffer.hpp"

TEST(utils_crc_known_vectors) {
    const char* s = "123456789";   // check value chuẩn của các thuật toán CRC
    CHECK_EQ(utils::crc32(s, 9), 0xCBF43926u);
    CHECK_EQ(utils::crc16_ccitt(s, 9), 0x29B1u);
    CHECK_EQ(utils::crc16_modbus(s, 9), 0x4B37u);
    CHECK_EQ(utils::crc16_mcrf4xx(s, 9), 0x6F91u);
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

// Thay cho std::lround / std::isfinite (không có khi libstdc++ build thiếu _GLIBCXX_USE_C99_MATH[_TR1])
TEST(utils_fmath_round_and_finite) {
    struct Case {
        float v;
        std::int32_t want;
    };
    const Case cases[] = {{0.0f, 0},          {0.4f, 0},          {0.5f, 1},           {-0.5f, -1},
                          {1.5f, 2},          {-1.5f, -2},        {2.4999998f, 2},     {0.49999997f, 0},
                          {-0.49999997f, 0},  {123.6f, 124},      {-123.6f, -124},     {8388607.5f, 8388608},
                          {16777216.0f, 16777216}, {2147483520.0f, 2147483520}, {-2147483520.0f, -2147483520}};
    for (const Case& c : cases) CHECK_EQ(utils::round_to_i32(c.v), c.want);
    CHECK_EQ(utils::round_to_i64(-2.5), -3);
    CHECK_EQ(utils::round_to_i64(1e15 + 0.5), 1000000000000001ll);
    float inf = 1e30f;
    inf *= 1e30f;
    const float nan = inf - inf;
    CHECK(utils::is_finite(1.0f) && utils::is_finite(-3.4e38f) && utils::is_finite(1e-45f));
    CHECK(!utils::is_finite(inf) && !utils::is_finite(-inf) && !utils::is_finite(nan));
    CHECK(utils::is_finite(1e300) && !utils::is_finite(static_cast<double>(inf)));
#if defined(_GLIBCXX_USE_C99_MATH_TR1) || !defined(__GLIBCXX__)
    // Có std::lround: kết quả phải trùng trên một dải giá trị dày (gồm các điểm .5)
    for (int i = -200000; i <= 200000; ++i) {
        const float v = static_cast<float>(i) * 0.25f + 0.001f * static_cast<float>(i % 7);
        if (utils::round_to_i32(v) != static_cast<std::int32_t>(std::lround(v))) {
            CHECK_EQ(utils::round_to_i32(v), static_cast<std::int32_t>(std::lround(v)));
            break;
        }
    }
#endif
}
