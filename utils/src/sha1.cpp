#include "utils/sha1.hpp"

#include <cstring>

namespace utils {

namespace {
std::uint32_t rol(std::uint32_t x, unsigned n) { return (x << n) | (x >> (32u - n)); }
}  // namespace

void Sha1::reset() {
    h_[0]  = 0x67452301u;
    h_[1]  = 0xEFCDAB89u;
    h_[2]  = 0x98BADCFEu;
    h_[3]  = 0x10325476u;
    h_[4]  = 0xC3D2E1F0u;
    total_ = 0;
    used_  = 0;
}

void Sha1::block(const std::uint8_t* p) {
    std::uint32_t w[80];
    for (int i = 0; i < 16; ++i) {
        w[i] = (static_cast<std::uint32_t>(p[4 * i]) << 24) | (static_cast<std::uint32_t>(p[4 * i + 1]) << 16) |
               (static_cast<std::uint32_t>(p[4 * i + 2]) << 8) | static_cast<std::uint32_t>(p[4 * i + 3]);
    }
    for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    std::uint32_t a = h_[0], b = h_[1], c = h_[2], d = h_[3], e = h_[4];
    for (int i = 0; i < 80; ++i) {
        std::uint32_t f, k;
        if (i < 20) {
            f = (b & c) | (~b & d);
            k = 0x5A827999u;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1u;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDCu;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6u;
        }
        const std::uint32_t t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    h_[0] += a;
    h_[1] += b;
    h_[2] += c;
    h_[3] += d;
    h_[4] += e;
}

void Sha1::update(const void* data, std::size_t len) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    total_ += len;
    while (len > 0) {
        const std::size_t n = (64 - used_) < len ? (64 - used_) : len;
        std::memcpy(buf_ + used_, p, n);
        used_ += n;
        p += n;
        len -= n;
        if (used_ == 64) {
            block(buf_);
            used_ = 0;
        }
    }
}

void Sha1::finish(std::uint8_t out[kDigestSize]) {
    const std::uint64_t bits = total_ * 8u;
    const std::uint8_t pad   = 0x80;
    update(&pad, 1);
    const std::uint8_t zero = 0;
    while (used_ != 56) update(&zero, 1);
    std::uint8_t len_be[8];
    for (int i = 0; i < 8; ++i) len_be[i] = static_cast<std::uint8_t>(bits >> (56 - 8 * i));
    update(len_be, 8);
    for (int i = 0; i < 5; ++i) {
        out[4 * i]     = static_cast<std::uint8_t>(h_[i] >> 24);
        out[4 * i + 1] = static_cast<std::uint8_t>(h_[i] >> 16);
        out[4 * i + 2] = static_cast<std::uint8_t>(h_[i] >> 8);
        out[4 * i + 3] = static_cast<std::uint8_t>(h_[i]);
    }
}

std::size_t base64_encode(const void* data, std::size_t n, char* out, std::size_t cap) {
    static const char kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const std::size_t need        = base64_length(n);
    if (out == nullptr || cap < need + 1) return 0;
    const auto* p = static_cast<const std::uint8_t*>(data);
    std::size_t o = 0;
    for (std::size_t i = 0; i < n; i += 3) {
        const std::uint32_t b0 = p[i];
        const std::uint32_t b1 = i + 1 < n ? p[i + 1] : 0u;
        const std::uint32_t b2 = i + 2 < n ? p[i + 2] : 0u;
        const std::uint32_t v  = (b0 << 16) | (b1 << 8) | b2;
        out[o++]               = kAlphabet[(v >> 18) & 63u];
        out[o++]               = kAlphabet[(v >> 12) & 63u];
        out[o++]               = i + 1 < n ? kAlphabet[(v >> 6) & 63u] : '=';
        out[o++]               = i + 2 < n ? kAlphabet[v & 63u] : '=';
    }
    out[o] = '\0';
    return o;
}

}  // namespace utils
