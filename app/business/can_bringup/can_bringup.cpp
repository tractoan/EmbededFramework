#include "can_bringup/can_bringup.hpp"

#include <cstdlib>
#include <cstring>

#include "bringup_notify.hpp"

namespace app {

using bringup::Severity;

namespace {
constexpr const char* kTag = "can";
const char* state_name(hal::CanBusState s) {
    switch (s) {
        case hal::CanBusState::Active:  return "error-active";
        case hal::CanBusState::Warning: return "warning";
        case hal::CanBusState::Passive: return "error-passive";
        case hal::CanBusState::BusOff:  return "BUS-OFF";
        case hal::CanBusState::Stopped: return "stopped";
    }
    return "?";
}
}  // namespace

core::Status CanBringup::on_init(SystemContext& ctx) {
    ctx_ = &ctx;
    core::Status st = ctx.params.register_params(defs_, sizeof(defs_) / sizeof(defs_[0]));
    if (core::is_ok(st)) st = ctx.cli.register_command({"can", "[reset | on | off] - CAN loopback test", this});
    return st;
}

void CanBringup::apply_params() {
    const auto get = [&](svc::ParamId id, std::int32_t def) { return ctx_->params.get_or(id, def); };
    report_ms_ = static_cast<std::uint32_t>(get(params::kCanReportMs, 500));
    if (tester_ == nullptr) return;
    tester_->set_bitrate(static_cast<std::uint32_t>(get(params::kCanBitrate, 78850)));
    tester_->set_timing(static_cast<std::uint32_t>(get(params::kCanPeriodMs, 200)),
                        static_cast<std::uint32_t>(get(params::kCanTimeoutMs, 50)));
    tester_->set_ids(static_cast<std::uint32_t>(get(params::kCanTxId, 0x123)), get(params::kCanRxId, -1));
    tester_->set_enabled(present_ && get(params::kCanEnable, 1) != 0);
}

core::Status CanBringup::on_start() {
    apply_params();
    if (!present_) {
        bringup::notify(*ctx_, kTag, Severity::Warning, "CAN0: not available on this board");
        return core::Status::Ok;
    }
    return tester_ != nullptr ? tester_->start() : core::Status::Ok;
}

void CanBringup::on_stop() {
    if (tester_ != nullptr) tester_->stop();
}

void CanBringup::on_tick(std::uint64_t now) {
    bringup::CanStatus cs{};
    cs.time_ms = static_cast<std::uint32_t>(now);
    cs.present = present_ ? 1 : 0;
    if (tester_ != nullptr && present_) {
        const svc::CanLoopbackStats s = tester_->stats();
        cs.pass       = s.pass;
        cs.fail       = s.fail;
        cs.tx_frames  = s.tx_frames;
        cs.rx_frames  = s.rx_frames;
        cs.foreign    = s.foreign;
        cs.bitrate    = s.bitrate;
        cs.tx_id      = s.tx_id;
        cs.last_rx_id = s.last_rx_id;
        cs.latency_ms = static_cast<std::uint16_t>(s.latency_ms > 0xFFFF ? 0xFFFF : s.latency_ms);
        cs.result     = static_cast<std::uint8_t>(s.last);
        cs.bus_state  = static_cast<std::uint8_t>(s.bus.state);
        cs.tx_errors  = s.bus.tx_errors;
        cs.rx_errors  = s.bus.rx_errors;
        cs.enabled    = s.enabled ? 1 : 0;

        // PASS <-> FAIL (chống báo dồn dập khi chập chờn) và đổi trạng thái bus
        if (s.enabled && s.last != svc::CanResult::None) {
            const int ok = s.last == svc::CanResult::Pass ? 1 : 0;
            if (noticed_ < 0 || (ok != noticed_ && now >= notice_ms_ + kNoticeHoldMs)) {
                if (ok) {
                    bringup::notify(*ctx_, kTag, Severity::Info, "CAN0 loopback PASS (%lu ms)",
                                    static_cast<unsigned long>(s.latency_ms));
                } else {
                    bringup::notify(*ctx_, kTag, Severity::Error, "CAN0 loopback FAIL (%s)", svc::to_string(s.last));
                }
                noticed_   = ok;
                notice_ms_ = now;
            }
        }
        if (cs.bus_state != last_state_ && s.bus.state != hal::CanBusState::Stopped) {
            if (last_state_ != 0xFF || s.bus.state != hal::CanBusState::Active) {
                bringup::notify(*ctx_, kTag, s.bus.state == hal::CanBusState::Active ? Severity::Info : Severity::Warning,
                                "CAN0 bus %s (TEC %u, REC %u)", state_name(s.bus.state),
                                static_cast<unsigned>(s.bus.tx_errors), static_cast<unsigned>(s.bus.rx_errors));
            }
            last_state_ = cs.bus_state;
        }
    }
    ctx_->bus.publish(bringup::make_record(bringup::kCanStatus, cs));
}

void CanBringup::on_event(const msg::Event& e) {
    svc::ParamChanged pc{};
    if (e.id == svc::evt::kParamChanged && e.get(pc) && pc.id >= params::kCanEnable && pc.id <= params::kCanReportMs) {
        apply_params();
    }
}

int CanBringup::on_command(int argc, char** argv, svc::CommandReply& out) {
    if (!present_ || tester_ == nullptr) {
        out.print("CAN0: not available on this board\r\n");
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "reset") == 0) {
        tester_->reset_counters();
        out.print("counters cleared\r\n");
        return 0;
    }
    if (argc >= 2 && (std::strcmp(argv[1], "on") == 0 || std::strcmp(argv[1], "off") == 0)) {
        (void)ctx_->params.set(params::kCanEnable, argv[1][1] == 'n' ? 1 : 0);   // -> kParamChanged -> apply
        return 0;
    }
    const svc::CanLoopbackStats s = tester_->stats();
    out.print("CAN0 %s, %lu bit/s, tx id 0x%lX, bus %s (TEC %u, REC %u)\r\n", s.enabled ? "testing" : "off",
              static_cast<unsigned long>(s.bitrate), static_cast<unsigned long>(s.tx_id), state_name(s.bus.state),
              static_cast<unsigned>(s.bus.tx_errors), static_cast<unsigned>(s.bus.rx_errors));
    out.print("last %s, pass %lu, fail %lu, latency %lu ms, tx %lu, rx %lu, foreign %lu, last rx id 0x%lX\r\n",
              svc::to_string(s.last), static_cast<unsigned long>(s.pass), static_cast<unsigned long>(s.fail),
              static_cast<unsigned long>(s.latency_ms), static_cast<unsigned long>(s.tx_frames),
              static_cast<unsigned long>(s.rx_frames), static_cast<unsigned long>(s.foreign),
              static_cast<unsigned long>(s.last_rx_id));
    return 0;
}

}  // namespace app
