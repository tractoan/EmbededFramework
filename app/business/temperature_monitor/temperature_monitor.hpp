#pragma once
#include <array>
#include <atomic>

#include "app/module.hpp"
#include "app_events.hpp"
#include "messaging/topic.hpp"
#include "services/sensor_scheduler.hpp"

namespace app {

// Nghiệp vụ: hiệu chỉnh offset, lọc trung bình trượt, gom lô, báo lỗi cảm biến -> phát event cho module khác.
// KHÔNG đọc phần cứng: việc đọc I2C (chặn) chạy trên thread của nhóm cảm biến (svc::SensorScheduler), đẩy mẫu thô
// lên một msg::Topic và báo mỗi mẫu bằng events::kTemperatureRaw (SensorTaskBase::notify_samples). Module xử lý
// từng mẫu đúng một lần trên thread "app". Lỗi / hồi phục cảm biến: svc::evt::kSensorFault / kSensorRecovered của
// scheduler (đúng tên task) -> events::kSensorFault / kSensorRecovered.
// Tùy chọn gom mẫu thành lô (temp.batch_n > 0): phát kTemperatureBatch với payload lớn,
// kích thước thay đổi theo tham số, cấp phát qua msg::Buffer.
class TemperatureMonitor final : public IModule, public svc::ICommandHandler {
public:
    struct Config {   // cấu hình mặc định do SẢN PHẨM chọn (compile-time)
        std::int32_t sample_period_ms = 1000;
        std::int32_t filter_window    = 4;    // 1..8
        std::int32_t batch_size       = 0;    // số mẫu mỗi lô kTemperatureBatch (0 = tắt)
        std::int32_t max_batch_size   = 64;   // giới hạn của temp.batch_n – đặt theo pool của sản phẩm
    };
    // Nguồn dữ liệu do sản phẩm nối (product::setup): topic mẫu thô (0.1 °C) + task lấy mẫu của nó.
    // task->notify_samples(events::kTemperatureRaw) phải được bật; task nhận chu kỳ temp.period_ms.
    struct Source {
        msg::Topic<std::int32_t>* topic = nullptr;   // nullptr = board không có cảm biến -> on_init lỗi NotFound
        svc::SensorTaskBase* task       = nullptr;
    };

    TemperatureMonitor(const Config& cfg, Source source);

    const char* name() const override { return "temp_monitor"; }
    core::Status on_init(SystemContext& ctx) override;
    core::Status on_start() override;
    void on_stop() override { batch_.reset(); }
    void on_event(const msg::Event& e) override;

    int on_command(int argc, char** argv, svc::CommandReply& out) override;   // "temp"

private:
    static constexpr std::size_t kMaxWindow = 8;
    void apply_params();
    void on_sample();
    void on_sensor_status(const msg::Event& e, bool fault);
    std::int32_t filter(std::int32_t sample);
    void add_to_batch(std::int32_t value, std::uint64_t stamp_ms);

    Config cfg_;
    Source src_;
    std::array<svc::ParamDef, 4> defs_;
    SystemContext* ctx_ = nullptr;

    std::uint32_t period_ms_ = 1000;
    std::int32_t offset_     = 0;
    std::size_t window_      = 4;
    std::array<std::int32_t, kMaxWindow> history_{};
    std::size_t hist_count_ = 0;
    std::size_t hist_pos_   = 0;
    std::atomic<bool> faulted_{false};   // CLI đọc
    std::uint32_t last_seq_ = 0;

    std::size_t batch_n_          = 0;
    msg::Buffer batch_;               // lô đang gom (chỉ module này ghi; chuyển quyền khi publish)
    std::uint32_t batch_first_ms_ = 0;
    bool alloc_warned_            = false;

    // Đọc từ thread CLI -> atomic
    std::atomic<std::int32_t> last_value_{0};
    std::atomic<bool> has_value_{false};
    std::atomic<std::uint32_t> samples_{0};
    std::atomic<std::uint32_t> missed_{0};    // mẫu bị bỏ qua (hàng đợi app chậm hơn nhịp lấy mẫu)
    std::atomic<std::uint32_t> faults_{0};
    std::atomic<std::uint32_t> batches_{0};
    std::atomic<std::uint32_t> batch_failures_{0};
};

}  // namespace app
