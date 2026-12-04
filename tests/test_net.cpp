// TCP/IP: lớp net (socket) và các stream của LinkManager, chạy qua loopback.
#include <cstring>
#include <string>

#include "comm/net_streams.hpp"
#include "comm/web_stream.hpp"
#include "mocks.hpp"
#include "net/net.hpp"
#include "osal/time.hpp"
#include "test_framework.hpp"

namespace {
std::string receive_text(net::TcpConnection& c, std::size_t want, std::uint32_t timeout_ms = 1000) {
    std::string out;
    std::uint8_t buf[64];
    const std::uint64_t until = osal::now_ms() + timeout_ms;
    while (out.size() < want && osal::now_ms() < until) {
        std::size_t got = 0;
        if (core::is_ok(c.receive(buf, sizeof(buf), got, 20))) out.append(reinterpret_cast<char*>(buf), got);
    }
    return out;
}

// Đọc stream (như thread RX của kênh) cho tới khi có đủ dữ liệu.
std::string read_stream(comm::IByteStream& s, std::size_t want, int rounds = 100) {
    std::string out;
    std::uint8_t buf[64];
    for (int i = 0; i < rounds && out.size() < want; ++i) {
        const std::size_t n = s.read(buf, sizeof(buf), 10);
        out.append(reinterpret_cast<char*>(buf), n);
    }
    return out;
}
}  // namespace

TEST(net_endpoint_parse) {
    net::Endpoint e{};
    CHECK(net::Endpoint::parse("192.168.1.20", 5760, e));
    CHECK(e.address == 0xC0A80114u && e.port == 5760);
    CHECK(!net::Endpoint::parse("300.1.1.1", 1, e));
    CHECK(!net::Endpoint::parse("abc", 1, e));
    CHECK(net::Endpoint::loopback(7).address == 0x7F000001u);
}

TEST(net_tcp_loopback_send_receive_close) {
    net::TcpListener listener;
    CHECK(core::is_ok(listener.open(0, true)));   // cổng trống bất kỳ, chỉ loopback
    CHECK(listener.local_port() != 0);

    net::TcpConnection server, client;
    CHECK(listener.accept(server, 20) == core::Status::Timeout);
    CHECK(core::is_ok(client.connect(net::Endpoint::loopback(listener.local_port()), 1000)));
    CHECK(core::is_ok(listener.accept(server, 1000)));

    const char hello[] = "hello";
    CHECK_EQ(client.send(reinterpret_cast<const std::uint8_t*>(hello), 5, 500), 5u);
    CHECK(receive_text(server, 5) == "hello");
    CHECK_EQ(server.send(reinterpret_cast<const std::uint8_t*>("ok"), 2, 500), 2u);
    CHECK(receive_text(client, 2) == "ok");

    std::uint8_t b[8];
    std::size_t got = 0;
    CHECK(server.receive(b, sizeof(b), got, 20) == core::Status::Timeout);
    client.close();
    CHECK(server.receive(b, sizeof(b), got, 500) == core::Status::Closed);   // phía kia đóng -> Closed

    net::TcpConnection refused;   // không ai lắng nghe
    listener.close();
    CHECK(!core::is_ok(refused.connect(net::Endpoint::loopback(1), 200)));
}

TEST(net_udp_loopback) {
    net::UdpSocket a, b;
    CHECK(core::is_ok(a.open(0, true)));
    CHECK(core::is_ok(b.open(0, true)));
    CHECK(core::is_ok(a.send_to(net::Endpoint::loopback(b.local_port()), reinterpret_cast<const std::uint8_t*>("ping"), 4)));
    std::uint8_t buf[16];
    std::size_t got = 0;
    net::Endpoint from{};
    CHECK(core::is_ok(b.receive_from(buf, sizeof(buf), got, from, 1000)));
    CHECK(got == 4 && std::memcmp(buf, "ping", 4) == 0);
    CHECK(from.port == a.local_port());
    CHECK(b.receive_from(buf, sizeof(buf), got, from, 20) == core::Status::Timeout);
}

TEST(net_tcp_server_stream_sessions) {
    comm::TcpServerStream s;
    CHECK(core::is_ok(s.open(0, true)));
    CHECK_EQ(s.write(reinterpret_cast<const std::uint8_t*>("x"), 1, 10), 0u);   // chưa có client: bỏ dữ liệu

    for (int session = 1; session <= 2; ++session) {   // client 1 ngắt -> client 2 được nhận
        net::TcpConnection client;
        CHECK(core::is_ok(client.connect(net::Endpoint::loopback(s.local_port()), 1000)));
        CHECK(mock::wait_until([&] {
            std::uint8_t b[4];
            s.read(b, sizeof(b), 10);
            return s.connected();
        }));
        CHECK_EQ(s.sessions(), static_cast<std::uint32_t>(session));
        CHECK_EQ(client.send(reinterpret_cast<const std::uint8_t*>("abc"), 3, 500), 3u);
        CHECK(read_stream(s, 3) == "abc");
        CHECK_EQ(s.write(reinterpret_cast<const std::uint8_t*>("reply"), 5, 500), 5u);
        CHECK(receive_text(client, 5) == "reply");
        client.close();
        CHECK(mock::wait_until([&] {
            std::uint8_t b[4];
            s.read(b, sizeof(b), 10);
            return !s.connected();
        }));
    }
}

TEST(net_tcp_client_stream_reconnects) {
    net::TcpListener listener;
    CHECK(core::is_ok(listener.open(0, true)));
    comm::TcpClientStream c;
    c.configure(net::Endpoint::loopback(listener.local_port()), 50);
    std::uint8_t b[8];
    c.read(b, sizeof(b), 50);   // kết nối
    CHECK(c.connected());
    net::TcpConnection server;
    CHECK(core::is_ok(listener.accept(server, 1000)));
    CHECK_EQ(c.write(reinterpret_cast<const std::uint8_t*>("hi"), 2, 500), 2u);
    CHECK(receive_text(server, 2) == "hi");

    server.close();   // server ngắt -> client phát hiện, tự kết nối lại sau retry_ms
    CHECK(mock::wait_until([&] {
        c.read(b, sizeof(b), 10);
        return !c.connected();
    }));
    CHECK(mock::wait_until([&] {
        c.read(b, sizeof(b), 10);
        return c.connected();
    }));
    CHECK(core::is_ok(listener.accept(server, 1000)));
}

TEST(net_udp_stream_remote_and_reply_to_sender) {
    net::UdpSocket gcs;
    CHECK(core::is_ok(gcs.open(0, true)));
    comm::UdpStream fixed;
    CHECK(core::is_ok(fixed.open(0, true)));
    fixed.set_remote(net::Endpoint::loopback(gcs.local_port()));
    CHECK_EQ(fixed.write(reinterpret_cast<const std::uint8_t*>("tm"), 2, 10), 2u);
    std::uint8_t buf[16];
    std::size_t got = 0;
    net::Endpoint from{};
    CHECK(core::is_ok(gcs.receive_from(buf, sizeof(buf), got, from, 1000)) && got == 2);

    comm::UdpStream server;   // không có remote cố định: trả lời người gửi gần nhất
    CHECK(core::is_ok(server.open(0, true)));
    CHECK_EQ(server.write(reinterpret_cast<const std::uint8_t*>("?"), 1, 10), 0u);
    gcs.send_to(net::Endpoint::loopback(server.local_port()), reinterpret_cast<const std::uint8_t*>("query"), 5);
    CHECK(read_stream(server, 5) == "query");
    CHECK_EQ(server.write(reinterpret_cast<const std::uint8_t*>("answer"), 6, 10), 6u);
    CHECK(core::is_ok(gcs.receive_from(buf, sizeof(buf), got, from, 1000)));
    CHECK(got == 6 && std::memcmp(buf, "answer", 6) == 0);
}

// ------------------------------------------------------------ WebServerStream
namespace {
void send_text(net::TcpConnection& c, const char* s) {
    c.send(reinterpret_cast<const std::uint8_t*>(s), std::strlen(s), 500);
}

// Khung client -> server (luôn che, RFC 6455 §5.3)
void send_ws(net::TcpConnection& c, std::uint8_t opcode, const std::string& payload) {
    std::string f;
    f += static_cast<char>(0x80 | opcode);
    if (payload.size() < 126) {
        f += static_cast<char>(0x80 | payload.size());
    } else {
        f += static_cast<char>(0x80 | 126);
        f += static_cast<char>(payload.size() >> 8);
        f += static_cast<char>(payload.size() & 0xFF);
    }
    const std::uint8_t mask[4] = {0x12, 0x34, 0x56, 0x78};
    for (std::uint8_t m : mask) f += static_cast<char>(m);
    for (std::size_t i = 0; i < payload.size(); ++i) f += static_cast<char>(payload[i] ^ mask[i & 3]);
    c.send(reinterpret_cast<const std::uint8_t*>(f.data()), f.size(), 500);
}

// Nâng cấp một kết nối mới lên WebSocket, `pump` cho server đọc trong lúc chờ.
template <typename Pump>
bool ws_connect(net::TcpConnection& c, std::uint16_t port, Pump pump) {
    if (!core::is_ok(c.connect(net::Endpoint::loopback(port), 1000))) return false;
    send_text(c, "GET /ws HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                 "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n");
    std::string resp;
    const bool ok = mock::wait_until([&] {
        pump();
        std::uint8_t b[256];
        std::size_t got = 0;
        if (core::is_ok(c.receive(b, sizeof(b), got, 5))) resp.append(reinterpret_cast<char*>(b), got);
        return resp.find("\r\n\r\n") != std::string::npos;
    });
    return ok && resp.find("101 Switching") != std::string::npos &&
           resp.find("Sec-WebSocket-Accept: s3pPLMBiTxaQ9kYGzzhZRbK+xOo=") != std::string::npos;
}
}  // namespace

TEST(net_web_stream_http_assets_and_websocket) {
    static const std::uint8_t kPage[] = "<html>hello</html>";
    const comm::WebAsset assets[]     = {{"/", "text/html", kPage, sizeof(kPage) - 1, false},
                                         {"/app.js", "text/javascript", kPage, 4, true}};
    comm::WebServerStream s;
    comm::WebServerStream::Config cfg;
    cfg.port          = 0;
    cfg.loopback_only = true;
    cfg.ws_path       = "/ws";
    cfg.assets        = assets;
    cfg.asset_count   = 2;
    CHECK(core::is_ok(s.open(cfg)));
    std::uint8_t rb[64];
    auto pump = [&] { s.read(rb, sizeof(rb), 5); };

    char acc[29];
    CHECK(comm::WebServerStream::accept_key("dGhlIHNhbXBsZSBub25jZQ==", acc));
    CHECK(std::strcmp(acc, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=") == 0);

    // HTTP: trang, gzip, query bị bỏ qua, 404, 405
    auto http = [&](const char* req) {
        net::TcpConnection c;
        if (!core::is_ok(c.connect(net::Endpoint::loopback(s.local_port()), 1000))) return std::string();
        send_text(c, req);
        std::string out;
        mock::wait_until([&] {
            pump();
            std::uint8_t b[256];
            std::size_t got       = 0;
            const core::Status st = c.receive(b, sizeof(b), got, 5);
            if (core::is_ok(st)) out.append(reinterpret_cast<char*>(b), got);
            return st == core::Status::Closed;
        });
        return out;
    };
    std::string r = http("GET /?x=1 HTTP/1.1\r\nHost: x\r\n\r\n");
    CHECK(r.find("200 OK") != std::string::npos && r.find("Content-Length: 18") != std::string::npos);
    CHECK(r.size() >= 18 && r.substr(r.size() - 18) == "<html>hello</html>");
    r = http("GET /app.js HTTP/1.1\r\n\r\n");
    CHECK(r.find("Content-Encoding: gzip") != std::string::npos && r.substr(r.size() - 4) == "<htm");
    CHECK(http("GET /nope HTTP/1.1\r\n\r\n").find("404") != std::string::npos);
    CHECK(http("POST / HTTP/1.1\r\n\r\n").find("405") != std::string::npos);
    CHECK_EQ(s.page_requests(), 2u);
    CHECK(!s.connected());

    // WebSocket: dữ liệu hai chiều, khung 16-bit, ping -> pong
    net::TcpConnection a;
    CHECK(ws_connect(a, s.local_port(), pump));
    CHECK(s.connected());
    CHECK_EQ(s.sessions(), 1u);
    send_ws(a, 0x2, "abc");
    CHECK(read_stream(s, 3) == "abc");
    const std::string big(300, 'z');   // độ dài 16 bit, tách qua nhiều lần read
    send_ws(a, 0x2, big);
    CHECK(read_stream(s, 300) == big);
    CHECK_EQ(s.write(reinterpret_cast<const std::uint8_t*>("reply"), 5, 500), 5u);
    CHECK(receive_text(a, 7) == std::string("\x82\x05reply", 7));   // binary, FIN, không che
    send_ws(a, 0x9, "pi");
    pump();
    CHECK(receive_text(a, 4) == std::string("\x8A\x02pi", 4));
    // trang vẫn phục vụ khi đang có client WebSocket
    CHECK(http("GET / HTTP/1.1\r\n\r\n").find("200 OK") != std::string::npos);
    CHECK(s.connected());

    // Client mới thay client cũ: client cũ nhận close 4001
    net::TcpConnection b;
    CHECK(ws_connect(b, s.local_port(), pump));
    CHECK(receive_text(a, 4) == std::string("\x88\x02\x0F\xA1", 4));
    CHECK_EQ(s.sessions(), 2u);
    send_ws(b, 0x1, "B");
    CHECK(read_stream(s, 1) == "B");

    // Client đóng: server trả close rồi ngắt; write sau đó bị bỏ
    send_ws(b, 0x8, std::string("\x03\xE8", 2));
    CHECK(mock::wait_until([&] {
        pump();
        return !s.connected();
    }));
    CHECK(receive_text(b, 4) == std::string("\x88\x02\x03\xE8", 4));
    CHECK_EQ(s.write(reinterpret_cast<const std::uint8_t*>("x"), 1, 10), 0u);

    // Khung không che -> lỗi giao thức (1002), ngắt
    net::TcpConnection c;
    CHECK(ws_connect(c, s.local_port(), pump));
    const std::uint8_t unmasked[] = {0x82, 0x01, 'x'};
    c.send(unmasked, sizeof(unmasked), 500);
    CHECK(mock::wait_until([&] {
        pump();
        return !s.connected();
    }));
    CHECK(receive_text(c, 4) == std::string("\x88\x02\x03\xEA", 4));
}
