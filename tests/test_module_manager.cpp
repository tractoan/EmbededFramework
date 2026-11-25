#include <cstdio>
#include <vector>

#include "app/module_manager.hpp"
#include "osal/time.hpp"
#include "mocks.hpp"
#include "test_framework.hpp"

namespace {
class CountingModule final : public app::IModule {
public:
    const char* name() const override { return "counting"; }
    core::Status on_init(app::SystemContext&) override {
        ++inits;
        return core::Status::Ok;
    }
    void on_event(const msg::Event& e) override {
        if (e.id == 0x2100) ++events;
    }
    std::uint32_t tick_period_ms() const override { return 10; }
    void on_tick(std::uint64_t) override { ++ticks; }
    int inits = 0, events = 0, ticks = 0;
};
}  // namespace

TEST(module_manager_dispatches_events_and_ticks) {
    msg::EventBus bus;
    svc::ParamStore params;
    svc::CommandService cli;
    svc::LedService leds;
    app::Devices devices;
    app::SystemContext ctx{bus, params, cli, leds, devices};

    app::ModuleManager mm;
    CountingModule m;
    CHECK(core::is_ok(mm.add(&m)));
    CHECK(core::is_ok(mm.init_all(ctx)));
    CHECK_EQ(m.inits, 1);

    bus.publish(msg::Event::make(0x2100));   // từ "thread khác" -> vào queue
    bus.publish(msg::Event::make(0x2200));
    CHECK_EQ(m.events, 0);                    // chưa xử lý cho tới khi app thread chạy
    mm.process(0);
    mm.process(0);
    CHECK_EQ(m.events, 1);
    CHECK(m.ticks >= 1);
    const int t = m.ticks;
    for (int i = 0; i < 5; ++i) mm.process(20);
    CHECK(m.ticks > t);
}

namespace {
// on_tick tốn `work_ms`; ghi thời điểm mỗi tick
class TimedTicker final : public app::IModule {
public:
    TimedTicker(std::uint32_t period, std::uint32_t work_ms) : period_(period), work_ms_(work_ms) {}
    const char* name() const override { return "ticker"; }
    core::Status on_init(app::SystemContext&) override { return core::Status::Ok; }
    void on_event(const msg::Event& e) override { order.push_back(e.id); }
    std::uint32_t tick_period_ms() const override { return period_; }
    void on_tick(std::uint64_t now) override {
        stamps.push_back(now);
        osal::sleep_ms(work_ms_);
    }
    std::vector<std::uint64_t> stamps;
    std::vector<msg::EventId> order;

private:
    std::uint32_t period_, work_ms_;
};

struct MmFixture {
    msg::EventBus bus;
    svc::ParamStore params;
    svc::CommandService cli;
    svc::LedService leds;
    app::Devices devices;
    app::SystemContext ctx{bus, params, cli, leds, devices};
    app::ModuleManager mm;
};
}  // namespace

TEST(module_manager_ticks_do_not_drift) {
    MmFixture f;
    TimedTicker m(20, 6);   // mỗi tick tốn 6 ms: lịch cũ "now + period" trôi thành 26 ms
    CHECK(core::is_ok(f.mm.add(&m)));
    CHECK(core::is_ok(f.mm.init_all(f.ctx)));
    CHECK(core::is_ok(f.mm.start({"app", osal::Priority::High, 4096, nullptr})));
    osal::sleep_ms(1000);
    f.mm.stop();
    CHECK(m.stamps.size() >= 10);
    const std::uint64_t span = m.stamps.back() - m.stamps.front();
    const double avg = static_cast<double>(span) / static_cast<double>(m.stamps.size() - 1);
    std::printf("    module tick period 20 ms, 6 ms work: %u ticks, average interval %.1f ms, overruns %u\n",
                static_cast<unsigned>(m.stamps.size()), avg, f.mm.tick_overruns(0));
    CHECK(avg > 19.0 && avg < 21.5);   // trôi: ~26 ms
}

TEST(module_manager_tick_overrun_is_counted_not_replayed) {
    MmFixture f;
    TimedTicker m(10, 35);   // tick tốn 35 ms > chu kỳ 10 ms: lỡ chu kỳ, không được chạy dồn bù
    CHECK(core::is_ok(f.mm.add(&m)));
    CHECK(core::is_ok(f.mm.init_all(f.ctx)));
    CHECK(core::is_ok(f.mm.start({"app", osal::Priority::High, 4096, nullptr})));
    osal::sleep_ms(400);
    f.mm.stop();
    CHECK(f.mm.tick_overruns(0) >= 5);
    std::uint64_t min_gap = ~0ull;
    for (std::size_t i = 1; i < m.stamps.size(); ++i) {
        const std::uint64_t g = m.stamps[i] - m.stamps[i - 1];
        if (g < min_gap) min_gap = g;
    }
    std::printf("    overrun: %u ticks in 400 ms, %u overruns, min gap %lu ms\n", static_cast<unsigned>(m.stamps.size()),
                f.mm.tick_overruns(0), static_cast<unsigned long>(min_gap));
    CHECK(min_gap >= 35);   // không có tick dồn sát nhau
}

TEST(module_manager_priority_lane_survives_full_queue) {
    MmFixture f;
    TimedTicker m(0, 0);
    constexpr msg::EventId kNormal = 0x2400, kUrgent = 0x2401;
    CHECK(core::is_ok(f.mm.add(&m)));
    CHECK(core::is_ok(f.mm.add_priority_event(kUrgent)));
    CHECK(core::is_ok(f.mm.init_all(f.ctx)));
    for (std::size_t i = 0; i < core::cfg::kAppQueueDepth + 5; ++i) f.bus.publish(msg::Event::make(kNormal));
    CHECK_EQ(f.mm.dropped_events(), 5u);   // làn thường đầy
    f.bus.publish(msg::Event::make(kUrgent));   // vẫn qua
    CHECK_EQ(f.mm.dropped_priority_events(), 0u);
    f.mm.process(0);
    CHECK(!m.order.empty() && m.order.front() == kUrgent);   // xử lý TRƯỚC các event thường đã xếp hàng
    for (std::size_t i = 0; i < core::cfg::kAppQueueDepth + 2; ++i) f.mm.process(0);
    CHECK_EQ(m.order.size(), core::cfg::kAppQueueDepth + 1);
    for (std::size_t i = 0; i < core::cfg::kAppPrioQueueDepth + 2; ++i) f.bus.publish(msg::Event::make(kUrgent));
    CHECK_EQ(f.mm.dropped_priority_events(), 2u);   // làn ưu tiên cũng có giới hạn (đếm riêng)
}
