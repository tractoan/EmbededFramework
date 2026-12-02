#pragma once
// Dịch vụ kiểm tra CAN qua thiết bị loopback bên ngoài (thiết bị gửi trả mọi khung nhận được).
// Thread riêng: mỗi chu kỳ gửi MỘT khung thử (ID cấu hình được, 8 byte: 0xCA, seq, mẫu LFSR, CRC16) rồi chờ khung
// trả về có CÙNG dữ liệu (và ID mong đợi nếu cấu hình) trong thời gian chờ; đếm PASS/FAIL, độ trễ, khung lạ,
// trạng thái bus. Chỉ là CƠ CHẾ: bật/tắt, thời gian, ID do nghiệp vụ đặt (app::CanBringup).
#include <atomic>
#include <cstdint>

#include "core/noncopyable.hpp"
#include "hal/can.hpp"
#include "osal/thread.hpp"

namespace svc {

enum class CanResult : std::uint8_t { None = 0, Pass, Timeout, Mismatch, OpenError, BusOff, TxError };
const char* to_string(CanResult r);

struct CanLoopbackStats {
    bool enabled              = false;
    CanResult last            = CanResult::None;
    std::uint32_t pass        = 0;
    std::uint32_t fail        = 0;
    std::uint32_t tx_frames   = 0;
    std::uint32_t rx_frames   = 0;    // mọi khung nhận được
    std::uint32_t foreign     = 0;    // khung không phải phản hồi của lần thử (ID/dữ liệu khác, khung muộn)
    std::uint32_t latency_ms  = 0;    // độ trễ lần PASS gần nhất
    std::uint32_t last_rx_id  = 0;
    std::uint32_t tx_id       = 0;
    std::uint32_t bitrate     = 0;    // tốc độ thực của bộ điều khiển (0 = không biết)
    hal::CanStatus bus{};
};

class CanLoopback : core::NonCopyable {
public:
    static constexpr std::size_t kFrameLen = 8;
    static constexpr std::int32_t kAnyId   = -1;

    struct Config {
        hal::ICan* can = nullptr;
        osal::ThreadConfig task{"can", osal::Priority::Normal, 2048, nullptr};
    };

    core::Status init(const Config& cfg);
    core::Status start();   // thread; chưa bật thì chỉ ngủ
    void stop();

    // Đặt lúc chạy (thread-safe). Đổi bitrate -> mở lại bộ điều khiển ở vòng kế tiếp.
    void set_enabled(bool on) { enabled_ = on; }
    void set_bitrate(std::uint32_t bps) { bitrate_req_ = bps; }
    void set_timing(std::uint32_t period_ms, std::uint32_t timeout_ms) {
        period_ms_  = period_ms;
        timeout_ms_ = timeout_ms;
    }
    // tx_id > 0x7FF -> khung mở rộng 29 bit; rx_id = kAnyId: chấp nhận mọi ID có đúng dữ liệu.
    void set_ids(std::uint32_t tx_id, std::int32_t rx_id) {
        tx_id_ = tx_id;
        rx_id_ = rx_id;
    }
    CanLoopbackStats stats() const;
    void reset_counters();

    // Một vòng (public để test không cần thread): mở nếu cần, gửi một khung thử, chờ phản hồi.
    void process_once();
    static void make_test_frame(std::uint8_t seq, std::uint8_t* out);

private:
    void run();
    bool ensure_open();
    void record(CanResult r);

    Config cfg_{};
    osal::Thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<bool> enabled_{false};
    std::atomic<std::uint32_t> bitrate_req_{0};
    std::atomic<std::uint32_t> period_ms_{200}, timeout_ms_{50};
    std::atomic<std::uint32_t> tx_id_{0x123};
    std::atomic<std::int32_t> rx_id_{kAnyId};
    // thread dịch vụ
    bool open_                  = false;
    std::uint32_t open_bitrate_ = 0;
    std::uint64_t retry_open_ms_ = 0;
    std::uint8_t seq_           = 0;
    // thống kê (đọc từ thread khác)
    std::atomic<CanResult> last_{CanResult::None};
    std::atomic<std::uint32_t> pass_{0}, fail_{0}, tx_frames_{0}, rx_frames_{0}, foreign_{0}, latency_{0}, last_rx_id_{0};
    std::atomic<std::uint32_t> actual_bitrate_{0};
};

}  // namespace svc
