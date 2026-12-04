#pragma once
// WebServerStream: IByteStream qua WebSocket (RFC 6455) + máy chủ HTTP tĩnh tối thiểu trên CÙNG một cổng TCP.
//
//  - GET <đường dẫn tài nguyên>  -> trả tài nguyên nhúng trong firmware (trang web, có thể nén gzip), rồi đóng.
//  - GET <ws_path> + Upgrade     -> bắt tay WebSocket; từ đó mỗi khung binary/text là một khối byte của luồng
//                                   (trình duyệt gửi/nhận MAVLink như qua UART). write() = một khung binary.
//  - Một client WebSocket tại một thời điểm: client mới THAY client cũ (client cũ nhận khung close mã
//    kCloseReplaced để trang không tự kết nối lại tranh nhau). Yêu cầu trang vẫn phục vụ khi đang có client.
//
// Quy tắc luồng như TcpServerStream: read() chỉ do thread RX của kênh gọi, là nơi DUY NHẤT nhận kết nối, phục vụ
// HTTP và mở/đóng client; write() gọi được từ mọi thread (khóa chung với việc thay/đóng client).
// Không cấp phát: bộ đệm cố định trong đối tượng.
#include <atomic>
#include <cstddef>
#include <cstdint>

#include "comm/byte_stream.hpp"
#include "net/net.hpp"
#include "osal/mutex.hpp"

namespace comm {

struct WebAsset {
    const char* path;           // vd. "/", "/index.html"
    const char* content_type;   // vd. "text/html; charset=utf-8"
    const std::uint8_t* data;
    std::size_t size;
    bool gzip;                  // data đã nén gzip -> gửi kèm "Content-Encoding: gzip"
};

class WebServerStream final : public IByteStream, private core::NonCopyable {
public:
    static constexpr std::size_t kMaxRequest       = 1024;   // dòng yêu cầu + header HTTP
    static constexpr std::size_t kRxBuffer         = 512;
    static constexpr std::size_t kMaxControlLen    = 125;    // RFC 6455: payload khung điều khiển
    static constexpr std::uint16_t kCloseReplaced  = 4001;   // client bị client mới thay thế
    static constexpr std::uint16_t kCloseProtocol  = 1002;

    struct Config {
        std::uint16_t port            = 80;
        bool loopback_only            = false;
        const char* ws_path           = "/mavlink";
        const WebAsset* assets        = nullptr;
        std::size_t asset_count       = 0;
        std::uint32_t request_timeout_ms = 1000;   // chờ header HTTP của một kết nối mới
        std::uint32_t send_timeout_ms    = 2000;   // gửi một tài nguyên
    };

    core::Status open(const Config& cfg);
    std::uint16_t local_port() const { return listener_.local_port(); }
    bool connected() const { return connected_.load(); }
    std::uint32_t sessions() const { return sessions_.load(); }           // số client WebSocket đã từng nối
    std::uint32_t page_requests() const { return pages_.load(); }        // số yêu cầu HTTP đã trả 200
    std::uint32_t bad_requests() const { return bad_.load(); }           // 4xx / yêu cầu hỏng / quá thời gian

    std::size_t write(const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override;
    std::size_t read(std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override;

    // Tách ra để test: Sec-WebSocket-Accept (28 ký tự + '\0') của một Sec-WebSocket-Key.
    static bool accept_key(const char* key, char out[29]);

private:
    void serve(net::TcpConnection& c);   // một kết nối mới: HTTP hoặc nâng cấp WebSocket
    bool read_request(net::TcpConnection& c, char* buf, std::size_t& len);
    void respond(net::TcpConnection& c, int code, const char* reason);
    void drop(std::uint16_t close_code);   // gửi close (nếu còn kết nối) rồi đóng
    bool send_frame(std::uint8_t opcode, const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms);
    bool fill(std::uint32_t timeout_ms);   // nhận thêm byte vào rx_; false = mất kết nối / timeout
    void reset_rx();

    Config cfg_{};
    net::TcpListener listener_;
    net::TcpConnection conn_;
    osal::Mutex mtx_;   // conn_ khi gửi / thay / đóng
    std::atomic<bool> connected_{false};
    std::atomic<std::uint32_t> sessions_{0}, pages_{0}, bad_{0};
    // trạng thái nhận khung (chỉ thread read)
    std::uint8_t rx_[kRxBuffer]{};
    std::size_t rx_len_      = 0;
    std::uint64_t remain_    = 0;   // byte payload còn lại của khung dữ liệu hiện tại
    std::uint8_t mask_[4]{};
    std::size_t mask_pos_    = 0;
};

}  // namespace comm
