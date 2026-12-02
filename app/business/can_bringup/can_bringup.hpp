#pragma once
// Bring-up CAN (CHÍNH SÁCH; cơ chế gửi/chờ khung thử ở svc::CanLoopback):
//  - tham số can.* (bật, tốc độ, chu kỳ, thời gian chờ, ID gửi / ID mong đợi) -> áp vào dịch vụ, đổi được lúc chạy
//  - báo kCanStatus mỗi can.report_ms (-> CAN_LOOPBACK_STATUS lên giao diện)
//  - thông báo người vận hành khi kết quả đổi PASS <-> FAIL (tối đa 1 lần / 5 s) và khi bus đổi trạng thái
//  - lệnh CLI "can"
#include "app/module.hpp"
#include "app_params.hpp"
#include "bringup_events.hpp"
#include "services/can_loopback.hpp"

namespace app {

class CanBringup final : public IModule, public svc::ICommandHandler {
public:
    explicit CanBringup(svc::CanLoopback* tester, bool present) : tester_(tester), present_(present) {}

    const char* name() const override { return "can_bringup"; }
    core::Status on_init(SystemContext& ctx) override;
    core::Status on_start() override;
    void on_stop() override;
    void on_event(const msg::Event& e) override;
    std::uint32_t tick_period_ms() const override { return report_ms_; }
    void on_tick(std::uint64_t now_ms) override;

    int on_command(int argc, char** argv, svc::CommandReply& out) override;   // "can"

private:
    void apply_params();

    svc::CanLoopback* tester_;
    bool present_;
    SystemContext* ctx_ = nullptr;
    std::uint32_t report_ms_ = 500;
    static constexpr std::uint32_t kNoticeHoldMs = 5000;
    int noticed_ = -1;   // -1 chưa báo, 0 FAIL, 1 PASS
    std::uint64_t notice_ms_ = 0;
    std::uint8_t last_state_ = 0xFF;

    const svc::ParamDef defs_[7] = {
        {params::kCanEnable, "can.enable", 1, 0, 1, "0/1"},
        {params::kCanBitrate, "can.bitrate", 78850, 10000, 1000000, "bps"},
        {params::kCanPeriodMs, "can.period_ms", 200, 10, 10000, "ms"},
        {params::kCanTimeoutMs, "can.timeout_ms", 50, 2, 2000, "ms"},
        {params::kCanTxId, "can.tx_id", 0x123, 0, 0x1FFFFFFF, ""},
        {params::kCanRxId, "can.rx_id", -1, -1, 0x1FFFFFFF, ""},
        {params::kCanReportMs, "can.report_ms", 500, 100, 10000, "ms"},
    };
};

}  // namespace app
