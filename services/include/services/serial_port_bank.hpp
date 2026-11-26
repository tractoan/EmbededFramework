#pragma once
// Dịch vụ quản lý một dãy cổng serial (RS232/RS485) cho bring-up/kiểm tra sản xuất.
// Mỗi cổng có một thread riêng và một chế độ, đổi được lúc chạy:
//   Off       : không dùng
//   Loopback  : định kỳ gửi khung thử (có số thứ tự + CRC) và chờ nhận lại đúng khung đó
//               (giắc TX->RX trên chính cổng, hoặc nối chéo với một cổng "peer")
//   Stream    : thiết bị ngoài (vd. máy thu GNSS): byte nhận vào ring buffer, ghi được từ thread khác
//   External  : cổng do thành phần khác sở hữu (vd. kênh MAVLink tới phần mềm giao diện) – không đụng tới
//
// Cổng sau bộ chọn kênh (PortConfig::mux: nhiều cổng chung MỘT UART, nối một kênh mỗi lúc):
//   - mỗi lần thử loopback là MỘT giao dịch trong khóa của nhóm mux: chọn kênh -> mở/đặt baud -> bỏ byte cũ ->
//     gửi khung -> chờ phản hồi -> nhả. Các cổng cùng mux được thử lần lượt (không chồng nhau).
//   - cổng Stream (vd. máy thu GNSS) GHIM mux vào kênh của nó: các cổng khác của nhóm bỏ lượt thử (kết quả
//     giữ nguyên, đếm skipped) cho tới khi cổng đó rời Stream. write() của cổng Stream chỉ ghi khi đang ghim.
//   - không ghép cặp loopback (peer) giữa hai cổng sau mux (một kênh mỗi lúc).
#include <array>
#include <atomic>
#include <cstdint>

#include "core/noncopyable.hpp"
#include "hal/serial_mux.hpp"
#include "hal/uart.hpp"
#include "osal/mutex.hpp"
#include "osal/thread.hpp"
#include "utils/ring_buffer.hpp"

namespace svc {

enum class SerialMode : std::uint8_t { Off = 0, Loopback, Stream, External };
enum class LoopResult : std::uint8_t { None = 0, Pass, Timeout, Mismatch, OpenError };

const char* to_string(SerialMode m);
const char* to_string(LoopResult r);

struct SerialPortStats {
    SerialMode mode       = SerialMode::Off;
    LoopResult last       = LoopResult::None;
    std::uint32_t pass    = 0;
    std::uint32_t fail    = 0;
    std::uint32_t tx_bytes = 0;
    std::uint32_t rx_bytes = 0;
    std::uint32_t overflow = 0;   // Stream: byte bị mất do ring buffer đầy
    std::uint32_t skipped  = 0;   // cổng sau mux: lượt thử bị bỏ vì mux đang ghim cho cổng Stream khác
    bool muxed             = false;
    std::uint32_t baudrate = 0;
    std::uint64_t last_rx_ms = 0;
    std::int8_t peer       = -1;
};

class ISerialPorts {
public:
    virtual ~ISerialPorts() = default;
    virtual std::size_t count() const = 0;
    virtual core::Status set_mode(std::size_t port, SerialMode mode) = 0;
    virtual SerialPortStats stats(std::size_t port) const          = 0;
    virtual void reset_counters(std::size_t port)                   = 0;
    // Chế độ Stream:
    virtual std::size_t write(std::size_t port, const std::uint8_t* data, std::size_t len) = 0;
    virtual std::size_t read(std::size_t port, std::uint8_t* data, std::size_t max)        = 0;   // không chặn
    virtual core::Status set_baudrate(std::size_t port, std::uint32_t baud)                  = 0;
    // Loopback: chu kỳ một lần thử và thời gian chờ phản hồi (cộng thêm thời gian truyền khung).
    virtual void set_test_timing(std::uint32_t period_ms, std::uint32_t timeout_ms) = 0;
    virtual core::Status start() = 0;
    virtual void stop()          = 0;
};

class SerialPortBank final : public ISerialPorts, private core::NonCopyable {
public:
    static constexpr std::size_t kMaxPorts       = 16;
    static constexpr std::size_t kFrameLen       = 18;   // 55 AA port seq + 12 byte mẫu + CRC16
    static constexpr std::size_t kStreamBuffer   = 4096;
    static constexpr std::size_t kMaxMuxGroups   = 2;

    struct PortConfig {
        hal::IUart* uart = nullptr;            // nullptr: cổng không có trên board -> luôn OpenError
        hal::UartConfig uart_cfg{};
        SerialMode mode = SerialMode::Off;     // chế độ ban đầu
        std::int8_t peer = -1;                 // Loopback nối chéo với cổng này (-1: giắc trên chính cổng)
        hal::ISerialMux* mux = nullptr;        // cổng sau bộ chọn kênh (uart dùng chung trong nhóm mux)
        std::uint8_t mux_channel = 0;
        const char* name = "ser";              // tên thread
        // Task của cổng (không dùng với External). stack_mem == nullptr -> vùng stack tĩnh lúc khởi động.
        osal::Priority priority = osal::Priority::Normal;
        std::size_t stack_bytes = 2048;
        void* stack_mem         = nullptr;
    };

    core::Status add(const PortConfig& cfg);

    std::size_t count() const override { return count_; }
    core::Status set_mode(std::size_t port, SerialMode mode) override;
    SerialPortStats stats(std::size_t port) const override;
    void reset_counters(std::size_t port) override;
    std::size_t write(std::size_t port, const std::uint8_t* data, std::size_t len) override;
    std::size_t read(std::size_t port, std::uint8_t* data, std::size_t max) override;
    core::Status set_baudrate(std::size_t port, std::uint32_t baud) override;
    void set_test_timing(std::uint32_t period_ms, std::uint32_t timeout_ms) override {
        period_ms_  = period_ms;
        timeout_ms_ = timeout_ms;
    }
    core::Status start() override;
    void stop() override;

    // Dựng khung thử (public để test).
    static void make_test_frame(std::uint8_t port, std::uint8_t seq, std::uint8_t* out);

private:
    // Các cổng chung một mux: UART dùng chung, kênh đang chọn, cổng đang ghim (Stream).
    struct MuxGroup : core::NonCopyable {
        hal::ISerialMux* mux = nullptr;
        hal::IUart* uart     = nullptr;
        osal::Mutex mtx;                          // giữ trọn một giao dịch
        std::atomic<int> pinned{-1};              // chỉ số cổng Stream đang giữ kênh, -1 = không
        int selected        = -1;                 // các trường dưới: chỉ đổi khi giữ mtx
        bool is_open        = false;
        std::uint32_t baud  = 0;
    };

    struct Port : core::NonCopyable {
        void run();
        void run_muxed(SerialMode m);
        bool mux_acquire();                       // khóa nhóm (chờ có hạn, dừng được); false = không lấy được
        bool mux_prepare();                       // trong khóa: chọn kênh + mở UART đúng baud của cổng
        bool ensure_open();
        void loopback_once(Port& rx_side, Port& stats_side);
        void stream_once();

        SerialPortBank* bank = nullptr;
        MuxGroup* group      = nullptr;
        std::uint8_t index   = 0;
        PortConfig cfg{};
        osal::Thread thread;
        std::atomic<SerialMode> mode{SerialMode::Off};
        std::atomic<std::uint32_t> baud_request{0};
        bool is_open = false;
        std::uint64_t retry_open_ms = 0;
        std::uint8_t seq = 0;
        bool pair_dir = false;   // nối chéo: luân phiên chiều A->B / B->A

        std::atomic<LoopResult> last{LoopResult::None};
        std::atomic<std::uint32_t> pass{0}, fail{0}, tx_bytes{0}, rx_bytes{0}, overflow{0}, baud{0}, skipped{0};
        std::atomic<std::uint64_t> last_rx_ms{0};
        utils::RingBuffer<std::uint8_t, kStreamBuffer> rx;   // Stream: thread cổng -> thread đọc
    };

    std::array<Port, kMaxPorts> ports_;
    std::size_t count_ = 0;
    std::array<MuxGroup, kMaxMuxGroups> groups_;
    std::size_t group_count_ = 0;
    std::atomic<bool> running_{false};
    std::atomic<std::uint32_t> period_ms_{200};
    std::atomic<std::uint32_t> timeout_ms_{50};
};

}  // namespace svc
