// TemperatureMonitor nhận dữ liệu từ nhóm cảm biến (SensorScheduler + Topic), không đọc phần cứng.
// Tất định: scheduler chạy bằng run_due() với đồng hồ giả; event trên bus được "giao" cho module như
// ModuleManager làm (theo thứ tự).
#include <cstring>
#include <vector>

#include "app_params.hpp"
#include "messaging/buffer_allocators.hpp"
#include "mocks.hpp"
#include "temperature_monitor/temperature_monitor.hpp"
#include "test_framework.hpp"

namespace {
std::uint64_t g_now = 0;
std::uint64_t clock_now() { return g_now; }

using TempTask = svc::SensorTask<device::ITemperatureSensor, std::int32_t,
                                 &device::ITemperatureSensor::read_deci_celsius>;

struct Fixture {
    msg::EventBus bus;
    svc::ParamStore params;
    svc::CommandService cli;
    svc::LedService leds;
    app::Devices devices;
    app::SystemContext ctx{bus, params, cli, leds, devices};
    mock::TemperatureSensor sensor;
    msg::Topic<std::int32_t> raw;
    TempTask task{"tmp102", sensor, raw, 500};
    svc::SensorScheduler group{svc::SensorScheduler::Config{3, &clock_now}};
    mock::Recorder rec;   // mọi event trên bus, theo thứ tự

    Fixture() {
        g_now = 1000;
        params.init(nullptr, &bus);
        task.notify_samples(app::events::kTemperatureRaw);
        group.add(&task);
        group.set_event_bus(&bus);
        bus.subscribe(msg::evt::kAny, &rec);
    }
    // Một lượt của thread cảm biến: tới hạn lấy mẫu kế tiếp
    void sample() {
        g_now += task.period_ms();
        group.run_due();
    }
    // Giao các event mới cho module như ModuleManager (thread "app")
    void deliver(app::IModule& m, std::size_t& next) {
        while (next < rec.events.size()) m.on_event(rec.events[next++]);
    }
    std::vector<std::int32_t> temperatures() const {
        std::vector<std::int32_t> v;
        for (const auto& e : rec.events) {
            app::events::TemperatureSample t{};
            if (e.id == app::events::kTemperature && e.get(t)) v.push_back(t.deci_celsius);
        }
        return v;
    }
    std::int32_t last_temperature() const {   // -9999 = chưa có (không gọi back() trên vector rỗng)
        const auto v = temperatures();
        return v.empty() ? -9999 : v.back();
    }
};

app::TemperatureMonitor::Config cfg_window(std::int32_t w) {
    app::TemperatureMonitor::Config c;
    c.sample_period_ms = 500;
    c.filter_window    = w;
    return c;
}
}  // namespace

TEST(temperature_monitor_processes_each_sensor_sample_once) {
    Fixture f;
    app::TemperatureMonitor m(cfg_window(2), {&f.raw, &f.task});
    CHECK(core::is_ok(m.on_init(f.ctx)));
    CHECK(core::is_ok(m.on_start()));
    std::size_t next = f.rec.events.size();

    f.sensor.value = 200;
    f.sample();
    f.sensor.value = 300;
    f.sample();
    f.deliver(m, next);
    // Hai mẫu đã lên topic trước khi thread "app" kịp xử lý: event thứ nhất đọc mẫu mới nhất, event thứ hai
    // thấy cùng sequence -> không xử lý lại; mẫu giữa được đếm là bỏ lỡ.
    CHECK_EQ(f.temperatures().size(), 1u);
    CHECK_EQ(f.last_temperature(), 300);

    f.sensor.value = 400;
    f.sample();
    f.deliver(m, next);
    CHECK_EQ(f.temperatures().size(), 2u);
    CHECK_EQ(f.last_temperature(), 350);   // trung bình trượt cửa sổ 2: (300 + 400) / 2

    // Offset + cửa sổ lọc qua tham số; chu kỳ lấy mẫu áp lên task của nhóm cảm biến
    CHECK(core::is_ok(f.params.set(app::params::kTempOffsetDeci, -15)));
    CHECK(core::is_ok(f.params.set(app::params::kTempFilterWindow, 1)));
    CHECK(core::is_ok(f.params.set(app::params::kTempSamplePeriodMs, 250)));
    f.deliver(m, next);
    CHECK_EQ(f.task.period_ms(), 250u);
    f.sensor.value = 500;
    f.sample();
    f.deliver(m, next);
    CHECK_EQ(f.last_temperature(), 485);
}

TEST(temperature_monitor_forwards_sensor_fault_of_its_own_task_only) {
    Fixture f;
    app::TemperatureMonitor m(cfg_window(1), {&f.raw, &f.task});
    CHECK(core::is_ok(m.on_init(f.ctx)));
    CHECK(core::is_ok(m.on_start()));
    std::size_t next = f.rec.events.size();
    f.sample();
    f.deliver(m, next);

    // Fault của cảm biến KHÁC: bỏ qua
    m.on_event(msg::Event::make(svc::evt::kSensorFault, svc::SensorStatusEvent{"baro", core::Status::Timeout}));
    CHECK_EQ(f.rec.count(app::events::kSensorFault), 0u);

    f.sensor.fail = true;
    for (int i = 0; i < 5; ++i) f.sample();   // ngưỡng 3 -> scheduler phát svc::evt::kSensorFault MỘT lần
    f.deliver(m, next);
    CHECK_EQ(f.rec.count(svc::evt::kSensorFault), 1u);
    CHECK_EQ(f.rec.count(app::events::kSensorFault), 1u);
    const std::size_t temps = f.temperatures().size();

    f.sensor.fail  = false;
    f.sensor.value = 270;
    f.sample();
    f.deliver(m, next);
    CHECK_EQ(f.rec.count(app::events::kSensorRecovered), 1u);
    CHECK_EQ(f.temperatures().size(), temps + 1);
    CHECK_EQ(f.last_temperature(), 270);
}

TEST(temperature_monitor_batches_use_sensor_timestamps) {
    msg::StaticBlockPool<64, 2> blocks;   // khai báo trước Fixture: sống lâu hơn các buffer Recorder giữ
    msg::PoolAllocator pool({&blocks});
    msg::Buffer::set_default_allocator(&pool);
    Fixture f;
    app::TemperatureMonitor::Config c = cfg_window(1);
    c.batch_size = 3;
    app::TemperatureMonitor m(c, {&f.raw, &f.task});
    CHECK(core::is_ok(m.on_init(f.ctx)));
    CHECK(core::is_ok(m.on_start()));
    std::size_t next = f.rec.events.size();
    const std::uint64_t first = g_now + f.task.period_ms();   // thời điểm ĐỌC mẫu đầu tiên
    for (int i = 0; i < 3; ++i) {
        f.sensor.value = 100 + i;
        f.sample();
        f.deliver(m, next);
        g_now += 7;   // thread "app" xử lý trễ: không được làm lệch timestamp của lô
    }
    CHECK_EQ(f.rec.count(app::events::kTemperatureBatch), 1u);
    for (const auto& e : f.rec.events) {
        app::events::TemperatureBatch b{};
        if (e.id != app::events::kTemperatureBatch || !e.get(b)) continue;
        CHECK_EQ(b.count, 3u);
        CHECK_EQ(b.first_sample_ms, static_cast<std::uint32_t>(first));
        std::int16_t v[3] = {};
        CHECK(e.buffer.size() == sizeof(v));
        std::memcpy(v, e.buffer.data(), sizeof(v));
        CHECK(v[0] == 100 && v[1] == 101 && v[2] == 102);
    }
    f.rec.events.clear();
    m.on_stop();
    msg::Buffer::set_default_allocator(nullptr);
}

TEST(temperature_monitor_without_sensor_fails_init) {
    Fixture f;
    app::TemperatureMonitor m(cfg_window(1), {});
    CHECK(m.on_init(f.ctx) == core::Status::NotFound);
}
