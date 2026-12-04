#include "comm/web_stream.hpp"

#include <cctype>
#include <cstdio>
#include <cstring>

#include "osal/time.hpp"
#include "services/logger.hpp"
#include "utils/sha1.hpp"

namespace comm {

namespace {
constexpr const char* kTag  = "web";
constexpr const char* kGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

unsigned octet(const net::Endpoint& e, int i) { return (e.address >> (24 - 8 * i)) & 0xFFu; }

bool iequal_n(const char* a, const char* b, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
    }
    return true;
}

// Giá trị header `name` (không phân biệt hoa thường) trong khối header; trả con trỏ + độ dài, đã bỏ khoảng trắng.
bool header(const char* req, const char* name, const char*& val, std::size_t& vlen) {
    const std::size_t n = std::strlen(name);
    for (const char* line = std::strstr(req, "\r\n"); line != nullptr; line = std::strstr(line, "\r\n")) {
        line += 2;
        if (iequal_n(line, name, n) && line[n] == ':') {
            const char* v = line + n + 1;
            while (*v == ' ' || *v == '\t') ++v;
            const char* e = std::strstr(v, "\r\n");
            if (e == nullptr) return false;
            while (e > v && (e[-1] == ' ' || e[-1] == '\t')) --e;
            val  = v;
            vlen = static_cast<std::size_t>(e - v);
            return true;
        }
    }
    return false;
}

// `list` (vd. "keep-alive, Upgrade") có chứa token `tok` (không phân biệt hoa thường)
bool has_token(const char* list, std::size_t len, const char* tok) {
    const std::size_t n = std::strlen(tok);
    for (std::size_t i = 0; i + n <= len; ++i) {
        if (iequal_n(list + i, tok, n)) return true;
    }
    return false;
}
}  // namespace

bool WebServerStream::accept_key(const char* key, char out[29]) {
    if (key == nullptr || std::strlen(key) == 0 || std::strlen(key) > 64) return false;
    utils::Sha1 s;
    s.update(key, std::strlen(key));
    s.update(kGuid, std::strlen(kGuid));
    std::uint8_t d[utils::Sha1::kDigestSize];
    s.finish(d);
    return utils::base64_encode(d, sizeof(d), out, 29) == 28;
}

core::Status WebServerStream::open(const Config& cfg) {
    cfg_                  = cfg;
    const core::Status st = listener_.open(cfg.port, cfg.loopback_only);
    if (core::is_ok(st)) {
        LOGI(kTag, "web server listening on port %u (WebSocket %s)", static_cast<unsigned>(listener_.local_port()),
             cfg.ws_path);
    } else {
        LOGE(kTag, "web server: cannot listen on port %u (%s)", static_cast<unsigned>(cfg.port), core::to_string(st));
    }
    return st;
}

void WebServerStream::reset_rx() {
    rx_len_   = 0;
    remain_   = 0;
    mask_pos_ = 0;
}

bool WebServerStream::send_frame(std::uint8_t opcode, const std::uint8_t* data, std::size_t len,
                                 std::uint32_t timeout_ms) {
    // Gọi khi ĐANG giữ mtx_. Gộp header + payload ngắn thành một lần gửi (một segment TCP).
    std::uint8_t buf[10 + 512];
    std::size_t h = 0;
    buf[h++]      = static_cast<std::uint8_t>(0x80u | opcode);   // FIN
    if (len < 126) {
        buf[h++] = static_cast<std::uint8_t>(len);
    } else if (len <= 0xFFFFu) {
        buf[h++] = 126;
        buf[h++] = static_cast<std::uint8_t>(len >> 8);
        buf[h++] = static_cast<std::uint8_t>(len);
    } else {
        buf[h++] = 127;
        for (int i = 7; i >= 0; --i) buf[h++] = static_cast<std::uint8_t>(static_cast<std::uint64_t>(len) >> (8 * i));
    }
    if (len <= sizeof(buf) - h) {
        if (len > 0) std::memcpy(buf + h, data, len);
        return conn_.send(buf, h + len, timeout_ms) == h + len;
    }
    return conn_.send(buf, h, timeout_ms) == h && conn_.send(data, len, timeout_ms) == len;
}

std::size_t WebServerStream::write(const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
    if (len == 0) return 0;
    osal::LockGuard g(mtx_);
    if (!connected_.load()) return 0;   // chưa có trình duyệt: bỏ dữ liệu (như TcpServerStream)
    return send_frame(0x2, data, len, timeout_ms) ? len : 0;
}

void WebServerStream::drop(std::uint16_t close_code) {
    osal::LockGuard g(mtx_);
    if (connected_.load() && close_code != 0) {
        const std::uint8_t code[2] = {static_cast<std::uint8_t>(close_code >> 8), static_cast<std::uint8_t>(close_code)};
        send_frame(0x8, code, sizeof(code), 50);
    }
    conn_.close();
    connected_ = false;
}

bool WebServerStream::read_request(net::TcpConnection& c, char* buf, std::size_t& len) {
    len                         = 0;
    const std::uint64_t deadline = osal::now_ms() + cfg_.request_timeout_ms;
    while (len < kMaxRequest - 1) {
        const std::uint64_t now = osal::now_ms();
        if (now >= deadline) return false;
        std::size_t got       = 0;
        const core::Status st = c.receive(reinterpret_cast<std::uint8_t*>(buf) + len, kMaxRequest - 1 - len, got,
                                          static_cast<std::uint32_t>(deadline - now));
        if (st != core::Status::Ok) return false;
        len += got;
        buf[len] = '\0';
        if (std::strstr(buf, "\r\n\r\n") != nullptr) return true;
    }
    return false;   // header quá dài
}

void WebServerStream::respond(net::TcpConnection& c, int code, const char* reason) {
    char resp[160];
    const int n = std::snprintf(resp, sizeof(resp),
                                "HTTP/1.1 %d %s\r\nContent-Type: text/plain\r\nContent-Length: %u\r\n"
                                "Connection: close\r\n\r\n%s\n",
                                code, reason, static_cast<unsigned>(std::strlen(reason) + 1), reason);
    if (n > 0) c.send(reinterpret_cast<const std::uint8_t*>(resp), static_cast<std::size_t>(n), 200);
    bad_.fetch_add(1);
}

void WebServerStream::serve(net::TcpConnection& c) {
    char req[kMaxRequest];
    std::size_t len = 0;
    if (!read_request(c, req, len)) {
        bad_.fetch_add(1);
        return;   // c đóng khi ra khỏi phạm vi
    }
    // Dòng yêu cầu: "<METHOD> <path>[?query] HTTP/1.x"
    const char* sp1 = std::strchr(req, ' ');
    const char* sp2 = sp1 != nullptr ? std::strchr(sp1 + 1, ' ') : nullptr;
    if (sp1 == nullptr || sp2 == nullptr) {
        respond(c, 400, "Bad Request");
        return;
    }
    const bool is_get = static_cast<std::size_t>(sp1 - req) == 3 && std::strncmp(req, "GET", 3) == 0;
    const bool is_head = static_cast<std::size_t>(sp1 - req) == 4 && std::strncmp(req, "HEAD", 4) == 0;
    const char* path   = sp1 + 1;
    std::size_t plen   = static_cast<std::size_t>(sp2 - path);
    if (const char* q = static_cast<const char*>(std::memchr(path, '?', plen))) plen = static_cast<std::size_t>(q - path);
    if (!is_get && !is_head) {
        respond(c, 405, "Method Not Allowed");
        return;
    }

    // --- nâng cấp WebSocket
    const char* v   = nullptr;
    std::size_t vl  = 0;
    const bool upgrade = header(req, "Upgrade", v, vl) && has_token(v, vl, "websocket");
    if (upgrade) {
        const std::size_t wl = std::strlen(cfg_.ws_path);
        const char* key      = nullptr;
        std::size_t kl       = 0;
        char key_z[65];
        char accept[29];
        if (!is_get || plen != wl || std::strncmp(path, cfg_.ws_path, wl) != 0) {
            respond(c, 404, "Not Found");
            return;
        }
        if (!header(req, "Sec-WebSocket-Key", key, kl) || kl == 0 || kl >= sizeof(key_z)) {
            respond(c, 400, "Bad Request");
            return;
        }
        std::memcpy(key_z, key, kl);
        key_z[kl] = '\0';
        if (!header(req, "Sec-WebSocket-Version", v, vl) || vl != 2 || std::strncmp(v, "13", 2) != 0) {
            const char* r = "HTTP/1.1 426 Upgrade Required\r\nSec-WebSocket-Version: 13\r\nContent-Length: 0\r\n\r\n";
            c.send(reinterpret_cast<const std::uint8_t*>(r), std::strlen(r), 200);
            bad_.fetch_add(1);
            return;
        }
        accept_key(key_z, accept);
        char resp[192];
        const int n = std::snprintf(resp, sizeof(resp),
                                    "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                                    "Sec-WebSocket-Accept: %s\r\n\r\n",
                                    accept);
        if (n <= 0 || c.send(reinterpret_cast<const std::uint8_t*>(resp), static_cast<std::size_t>(n), 500) !=
                          static_cast<std::size_t>(n)) {
            return;
        }
        const bool had = connected_.load();
        if (had) LOGI(kTag, "WebSocket client replaced by a new one");
        drop(had ? kCloseReplaced : 0);   // client cũ: báo bị thay thế
        const net::Endpoint p = c.peer();
        {
            osal::LockGuard g(mtx_);
            conn_.swap(c);   // không cấp phát: chỉ đổi handle (c giữ kết nối cũ đã đóng)
            connected_ = true;
        }
        reset_rx();
        sessions_.fetch_add(1);
        LOGI(kTag, "WebSocket client %u.%u.%u.%u:%u connected", octet(p, 0), octet(p, 1), octet(p, 2), octet(p, 3),
             static_cast<unsigned>(p.port));
        return;
    }

    // --- tài nguyên tĩnh
    for (std::size_t i = 0; i < cfg_.asset_count; ++i) {
        const WebAsset& a = cfg_.assets[i];
        if (std::strlen(a.path) != plen || std::strncmp(a.path, path, plen) != 0) continue;
        char head[256];
        const int n = std::snprintf(head, sizeof(head),
                                    "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %lu\r\n%s"
                                    "Cache-Control: no-cache\r\nConnection: close\r\n\r\n",
                                    a.content_type, static_cast<unsigned long>(a.size),
                                    a.gzip ? "Content-Encoding: gzip\r\n" : "");
        if (n <= 0) return;
        if (c.send(reinterpret_cast<const std::uint8_t*>(head), static_cast<std::size_t>(n), cfg_.send_timeout_ms) ==
                static_cast<std::size_t>(n) &&
            (is_head || c.send(a.data, a.size, cfg_.send_timeout_ms) == a.size)) {
            pages_.fetch_add(1);
        }
        return;
    }
    respond(c, 404, "Not Found");
}

bool WebServerStream::fill(std::uint32_t timeout_ms) {
    if (rx_len_ >= sizeof(rx_)) return true;
    std::size_t got       = 0;
    const core::Status st = conn_.receive(rx_ + rx_len_, sizeof(rx_) - rx_len_, got, timeout_ms);
    if (st == core::Status::Closed || st == core::Status::Error) {
        LOGI(kTag, "WebSocket client disconnected");
        drop(0);
        return false;
    }
    rx_len_ += got;
    return got > 0;
}

std::size_t WebServerStream::read(std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
    if (!listener_.is_open()) {
        osal::sleep_ms(timeout_ms);
        return 0;
    }
    // Kết nối mới (trang web / client WebSocket): chờ cả timeout nếu chưa có client, ngược lại chỉ hỏi nhanh.
    {
        net::TcpConnection incoming;
        if (core::is_ok(listener_.accept(incoming, connected_.load() ? 0u : timeout_ms))) serve(incoming);
    }
    if (!connected_.load() || data == nullptr || len == 0) return 0;

    std::uint32_t wait = timeout_ms;
    for (;;) {
        // 1. Payload của khung dữ liệu đang dở -> trả cho giao thức
        if (remain_ > 0 && rx_len_ > 0) {
            std::size_t n = rx_len_ < len ? rx_len_ : len;
            if (remain_ < n) n = static_cast<std::size_t>(remain_);
            for (std::size_t i = 0; i < n; ++i) data[i] = static_cast<std::uint8_t>(rx_[i] ^ mask_[mask_pos_++ & 3u]);
            std::memmove(rx_, rx_ + n, rx_len_ - n);
            rx_len_ -= n;
            remain_ -= n;
            return n;
        }
        // 2. Đầu khung mới
        if (remain_ == 0 && rx_len_ >= 2) {
            const std::uint8_t b0 = rx_[0], b1 = rx_[1];
            const std::uint8_t op = b0 & 0x0Fu;
            std::size_t hl        = 2;
            std::uint64_t plen    = b1 & 0x7Fu;
            if (plen == 126) hl += 2;
            if (plen == 127) hl += 8;
            if ((b1 & 0x80u) == 0 || (b0 & 0x70u) != 0) {   // client PHẢI che (mask); RSV phải = 0
                LOGW(kTag, "WebSocket protocol error (mask/rsv), closing");
                drop(kCloseProtocol);
                return 0;
            }
            hl += 4;
            if (rx_len_ >= hl) {
                if (plen == 126) plen = (static_cast<std::uint64_t>(rx_[2]) << 8) | rx_[3];
                if (plen == 127) {
                    plen = 0;
                    for (int i = 0; i < 8; ++i) plen = (plen << 8) | rx_[2 + i];
                }
                std::memcpy(mask_, rx_ + hl - 4, 4);
                mask_pos_ = 0;
                if (op >= 0x8) {   // khung điều khiển: cần trọn payload trong rx_
                    if (plen > kMaxControlLen) {
                        drop(kCloseProtocol);
                        return 0;
                    }
                    if (rx_len_ >= hl + plen) {
                        std::uint8_t p[kMaxControlLen];
                        for (std::size_t i = 0; i < plen; ++i) p[i] = static_cast<std::uint8_t>(rx_[hl + i] ^ mask_[i & 3u]);
                        std::memmove(rx_, rx_ + hl + plen, rx_len_ - hl - static_cast<std::size_t>(plen));
                        rx_len_ -= hl + static_cast<std::size_t>(plen);
                        if (op == 0x8) {   // close: trả lời close rồi đóng
                            LOGI(kTag, "WebSocket client closed");
                            {
                                osal::LockGuard g(mtx_);
                                send_frame(0x8, p, plen >= 2 ? 2 : 0, 50);
                                conn_.close();
                                connected_ = false;
                            }
                            return 0;
                        }
                        if (op == 0x9) {   // ping -> pong cùng payload
                            osal::LockGuard g(mtx_);
                            send_frame(0xA, p, static_cast<std::size_t>(plen), 200);
                        }
                        continue;   // pong / khung điều khiển khác: bỏ
                    }
                } else {   // 0 = tiếp nối, 1 = text, 2 = binary: tất cả là byte của luồng
                    std::memmove(rx_, rx_ + hl, rx_len_ - hl);
                    rx_len_ -= hl;
                    remain_ = plen;
                    continue;
                }
            }
        }
        // 3. Cần thêm byte: chờ một lần với timeout của người gọi, các lần sau không chờ
        if (!fill(wait)) return 0;
        wait = 0;
    }
}

}  // namespace comm
