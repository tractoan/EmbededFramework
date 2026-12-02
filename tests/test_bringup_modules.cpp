// Module bring-up: phát hiện máy thu GNSS trong 5 s, chuyển cổng sang loopback, chuyển tiếp dữ liệu/lệnh,
// đặt output, báo IMU. Dialect MAVLink: test_bringup_mavlink.cpp.
#include <cmath>

#include "bringup_events.hpp"
#include "imu_bringup/imu_bringup.hpp"
#include "io_bringup/io_bringup.hpp"
#include "mocks.hpp"
#include "services/digital_outputs.hpp"
#include "osal/time.hpp"
#include "gnss_bringup/gnss_bringup.hpp"
#include "serial_bringup/serial_bringup.hpp"
#include "services/serial_stream_port.hpp"
#include "services/sensor_scheduler.hpp"
#include "messaging/buffer_allocators.hpp"
#include "test_framework.hpp"

namespace {
namespace bu = app::bringup;

// Pool tĩnh cho Event::buffer trong test (giống pool sản phẩm cài lúc khởi động).
struct PoolScope {
    PoolScope() : prev_(msg::Buffer::default_allocator()) { msg::Buffer::set_default_allocator(&pools()); }
    ~PoolScope() { msg::Buffer::set_default_allocator(prev_); }
    static msg::PoolAllocator& pools() {
        static msg::StaticBlockPool<256, 96> small;
        static msg::StaticBlockPool<1024, 8> large;
        static msg::PoolAllocator p({&small, &large});
        return p;
    }

private:
    msg::IBufferAllocator* prev_;
};

// Dãy cổng giả: điều khiển hoàn toàn bởi test (không thread).
struct FakePorts final : svc::ISerialPorts {
    std::size_t n = 12;
    svc::SerialPortStats st[12]{};
    std::string rx[12], tx[12];
    std::uint32_t period = 0, timeout = 0;
    bool started = false;

    std::size_t count() const override { return n; }
    core::Status set_mode(std::size_t p, svc::SerialMode m) override { st[p].mode = m; return core::Status::Ok; }
    svc::SerialPortStats stats(std::size_t p) const override { return st[p]; }
    void reset_counters(std::size_t p) override { st[p].pass = st[p].fail = 0; }
    std::size_t write(std::size_t p, const std::uint8_t* d, std::size_t len) override {
        tx[p].append(reinterpret_cast<const char*>(d), len);
        st[p].tx_bytes += static_cast<std::uint32_t>(len);
        return len;
    }
    std::size_t read(std::size_t p, std::uint8_t* d, std::size_t max) override {
        const std::size_t k = std::min(max, rx[p].size());
        std::memcpy(d, rx[p].data(), k);
        rx[p].erase(0, k);
        return k;
    }
    core::Status set_baudrate(std::size_t p, std::uint32_t b) override { st[p].baudrate = b; return core::Status::Ok; }
    void set_test_timing(std::uint32_t p, std::uint32_t t) override { period = p; timeout = t; }
    core::Status start() override { started = true; return core::Status::Ok; }
    void stop() override { started = false; }
    void incoming(std::size_t p, const std::string& s) {
        rx[p] += s;
        st[p].rx_bytes += static_cast<std::uint32_t>(s.size());
    }
};

struct Ctx {
    PoolScope pool;
    msg::EventBus bus;
    svc::ParamStore params;
    svc::CommandService cli;
    svc::LedService leds;
    app::Devices devices;
    app::SystemContext ctx{bus, params, cli, leds, devices};
    mock::Recorder rec;
    Ctx() {
        params.init(nullptr, &bus);
        bus.subscribe(msg::evt::kAny, &rec);
    }
    const msg::Event* last_event(msg::EventId id) const {
        for (auto it = rec.events.rbegin(); it != rec.events.rend(); ++it) {
            if (it->id == id) return &*it;
        }
        return nullptr;
    }
    template <typename T>
    bool last(msg::EventId id, T& out) const {   // payload inline
        const msg::Event* e = last_event(id);
        return e != nullptr && e->get(out);
    }
    template <typename T>
    bool last_record(msg::EventId id, T& out) const {   // struct trong Event::buffer
        const msg::Event* e = last_event(id);
        return e != nullptr && bu::get_record(*e, out);
    }
    static std::string text_of(const msg::Event& e) {
        return std::string(reinterpret_cast<const char*>(e.buffer.data()), e.buffer.size());
    }
    bool has_text(const char* needle) const {
        for (const auto& e : rec.events) {
            if (e.id == bu::kStatusText && text_of(e).find(needle) != std::string::npos) return true;
        }
        return false;
    }
};

struct CaptureOut final : svc::CommandReply {
    std::string text;
    void write(const char* t, std::size_t n) override { text.append(t, n); }

};
}  // namespace

TEST(serial_bringup_loopback_report_and_roles) {
    Ctx c;
    FakePorts ports;
    ports.st[0].mode = svc::SerialMode::External;   // giao diện
    ports.st[1].mode = svc::SerialMode::Stream;     // máy thu GNSS
    app::SerialBringup m({&ports});
    CHECK(core::is_ok(m.on_init(c.ctx)));
    CHECK(core::is_ok(m.on_start()));
    CHECK(ports.started && ports.period == 200u && m.tick_period_ms() == 500u);

    ports.st[2].mode = svc::SerialMode::Loopback; ports.st[2].last = svc::LoopResult::Pass; ports.st[2].pass = 7;
    ports.st[3].mode = svc::SerialMode::Loopback; ports.st[3].last = svc::LoopResult::Timeout; ports.st[3].fail = 2;
    m.on_tick(osal::now_ms());
    bu::LoopbackHeader ls{};
    CHECK(c.last(bu::kLoopbackStatus, ls));
    CHECK_EQ(ls.count, 12);
    const msg::Event* le = c.last_event(bu::kLoopbackStatus);
    bu::PortResult pr[12]{};
    CHECK(le != nullptr && le->buffer.size() == sizeof(pr));
    if (le != nullptr && le->buffer.size() == sizeof(pr)) std::memcpy(pr, le->buffer.data(), sizeof(pr));
    CHECK(pr[0].role == static_cast<std::uint8_t>(bu::SerialRole::Gcs));
    CHECK(pr[1].role == static_cast<std::uint8_t>(bu::SerialRole::Gnss));
    CHECK(pr[2].role == static_cast<std::uint8_t>(bu::SerialRole::Loopback));
    CHECK(pr[4].role == static_cast<std::uint8_t>(bu::SerialRole::Disabled));
    CHECK((ls.ok_mask & 0x4) && !(ls.ok_mask & 0x8) && (ls.tested_mask & 0xC) == 0xC && !(ls.tested_mask & 0x3));
    CHECK_EQ(pr[2].pass, 7u);
    CHECK(c.has_text("Serial 2 loopback PASS") && c.has_text("Serial 3 loopback FAIL (TIMEOUT)"));

    // GNSS vắng -> cổng thành Loopback -> được báo như cổng loopback thường
    ports.st[1].mode = svc::SerialMode::Loopback; ports.st[1].last = svc::LoopResult::Pass;
    m.on_tick(osal::now_ms());
    CHECK(c.last(bu::kLoopbackStatus, ls) && (ls.ok_mask & 0x2) && c.has_text("Serial 1 loopback PASS"));
}

namespace {
const char kRmc[] = "$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A\r\n";
const char kGga[] = "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47\r\n";

// Đường GNSS của sản phẩm, không thread: cổng giả -> SerialStreamPort -> (task cảm biến) -> Topic.
struct GnssRig {
    FakePorts ports;
    svc::SerialStreamPort stream{ports, 1, 1};
    device::NmeaFixParser nmea;
    msg::Topic<device::GnssFix> topic;
    app::GnssBringup m{{&ports, 1, 0, &stream, &topic, &nmea}};
    GnssRig() { ports.st[1].mode = svc::SerialMode::Stream; }
};

alignas(8) std::uint8_t g_gnss_tx_stack[2048];
// Chạy worker "gnss_tx" của module tới khi xử lý xong `jobs` việc rồi dừng (join -> test đọc kết quả an toàn).
void run_worker_until(app::IModule& m, std::uint32_t jobs) {
    app::ModuleWorkerBase* w = m.worker();
    CHECK(w != nullptr);
    if (w == nullptr) return;
    const osal::ThreadConfig cfg{"gnss_tx", osal::Priority::Normal, sizeof(g_gnss_tx_stack), g_gnss_tx_stack};
    CHECK(core::is_ok(w->start(&cfg)));
    for (int i = 0; i < 500 && w->processed() < jobs; ++i) osal::sleep_ms(2);
    w->stop();
}
}  // namespace

TEST(serial_stream_port_reads_taps_and_yields_to_loopback) {
    FakePorts ports;
    ports.st[1].mode = svc::SerialMode::Stream;
    svc::SerialStreamPort sp(ports, 1, 1);
    CHECK(core::is_ok(sp.open(hal::UartConfig{9600})) && ports.st[1].baudrate == 9600);
    std::uint8_t buf[64];
    sp.set_raw_tap(true);
    ports.incoming(1, "ABCDEF");
    CHECK_EQ(sp.read(buf, 4, 50), 4u);
    CHECK_EQ(sp.read(buf, sizeof(buf), 50), 2u);
    CHECK(sp.read_raw(buf, sizeof(buf)) == 6u && std::memcmp(buf, "ABCDEF", 6) == 0);   // tap: mọi byte đã đọc

    std::uint64_t t0 = osal::now_ms();
    CHECK_EQ(sp.read(buf, sizeof(buf), 30), 0u);          // Stream, không có byte: chờ hết timeout
    CHECK(osal::now_ms() - t0 >= 25);
    CHECK(sp.write(reinterpret_cast<const std::uint8_t*>("CMD"), 3, 100) == 3u && ports.tx[1] == "CMD");

    ports.st[1].mode = svc::SerialMode::Loopback;         // cổng đã thuộc loopback
    ports.incoming(1, "X");
    t0 = osal::now_ms();
    CHECK_EQ(sp.read(buf, sizeof(buf), 1000), 0u);        // trả về NGAY, không tranh byte
    CHECK(osal::now_ms() - t0 < 100 && ports.rx[1] == "X");
    CHECK_EQ(sp.write(reinterpret_cast<const std::uint8_t*>("Y"), 1, 100), 0u);   // dãy cổng chặn ghi ngoài Stream
}

TEST(gnss_sensor_task_over_serial_stream_port) {
    FakePorts ports;
    ports.st[1].mode = svc::SerialMode::Stream;
    svc::SerialStreamPort sp(ports, 1, 1);
    device::NmeaFixParser nmea;
    msg::Topic<device::GnssFix> topic;
    svc::StreamSensorTask<device::NmeaFixParser, device::GnssFix> task("gnss", sp, nmea, topic, 50);
    ports.incoming(1, std::string(kRmc) + kGga);
    CHECK(core::is_ok(task.sample(&osal::now_ms)));
    device::GnssFix f{};
    msg::TopicStamp st{};
    CHECK(core::is_ok(topic.read(f, &st)) && st.sequence == 1 && f.year == 1994);   // chưa thấy GGA: RMC ra fix
    CHECK(core::is_ok(task.sample(&osal::now_ms)));
    CHECK(core::is_ok(topic.read(f, &st)) && st.sequence == 2 && f.alt_mm == 545400);
    CHECK(task.sample(&osal::now_ms) == core::Status::Timeout);   // hết dữ liệu
    ports.st[1].mode = svc::SerialMode::Loopback;
    const std::uint64_t t0 = osal::now_ms();
    CHECK(task.sample(&osal::now_ms) == core::Status::Timeout && osal::now_ms() - t0 < 40);   // trả ngay
    CHECK(nmea.nmea().sentences() == 2 && nmea.fixes() == 2);
}

TEST(gnss_bringup_absent_switches_port_to_loopback) {
    Ctx c;
    GnssRig r;
    app::GnssBringup& m = r.m;
    CHECK(core::is_ok(m.on_init(c.ctx)));
    c.params.set(app::params::kGnssBaud, 9600);   // tham số đã nạp từ NV trước on_start
    CHECK(core::is_ok(m.on_start()));
    const std::uint64_t t0 = osal::now_ms();
    CHECK(r.ports.st[1].mode == svc::SerialMode::Stream && r.ports.st[1].baudrate == 9600 && r.stream.raw_tap());

    m.on_tick(t0 + 4900);
    CHECK(m.state() == bu::GnssState::Detecting);
    m.on_tick(t0 + 5100);   // hết cửa sổ 5 s, cổng chưa nhận byte nào
    CHECK(m.state() == bu::GnssState::Absent && !r.stream.raw_tap());
    CHECK(r.ports.st[1].mode == svc::SerialMode::Loopback);
    CHECK(c.has_text("port 1 -> loopback"));

    // Lệnh GNSS khi không có máy thu bị bỏ, có thông báo
    m.on_event(msg::Event::make(bu::kGnssTxRequest, bu::GnssTxHeader{0}, msg::Buffer::copy_of("ABC", 3)));
    CHECK(c.has_text("command dropped"));
    run_worker_until(m, 1);
    CHECK(r.ports.tx[1].empty());
    bu::BringupStatus bs{};
    CHECK(c.last_record(bu::kBringupStatus, bs) && bs.gnss_state == bu::GnssState::Absent && bs.gnss_port == 1 &&
          bs.gcs_port == 0 && bs.serial_count == 12);
}

TEST(gnss_bringup_connected_publishes_fix_raw_and_commands) {
    Ctx c;
    GnssRig r;
    app::GnssBringup& m = r.m;
    m.on_init(c.ctx);
    m.on_start();
    const std::uint64_t t0 = osal::now_ms();
    r.ports.incoming(1, std::string(100, 'N'));   // byte bất kỳ = có máy thu
    std::uint8_t sink[128];
    CHECK_EQ(r.stream.read(sink, sizeof(sink), 0), 100u);   // nhóm cảm biến đọc cổng (ở đây: test) -> tap
    m.on_tick(t0 + 1200);
    CHECK(m.state() == bu::GnssState::Connected && r.ports.st[1].mode == svc::SerialMode::Stream);
    CHECK_EQ(c.rec.count(bu::kGnssRxData), 1u);   // 100 byte trong một buffer
    const msg::Event* ge = c.last_event(bu::kGnssRxData);
    CHECK(ge != nullptr && Ctx::text_of(*ge) == std::string(100, 'N'));
    m.on_tick(t0 + 9000);   // đã kết nối: không bao giờ chuyển sang loopback
    CHECK(m.state() == bu::GnssState::Connected);

    // Fix mới (số thứ tự của Topic tăng) -> đúng một kGnssFix; không đổi -> không phát lại
    device::GnssFix fx{};
    fx.lat_e7 = 481173000; fx.lon_e7 = 115166667; fx.time_ms = 45319000;
    fx.flags  = device::GnssFix::kTimeValid | device::GnssFix::kPositionValid;
    r.topic.publish(fx, t0);
    m.on_tick(t0 + 9020);
    m.on_tick(t0 + 9040);
    device::GnssFix fix{};
    CHECK(c.last_record(bu::kGnssFix, fix) && fix.lat_e7 == 481173000 && c.rec.count(bu::kGnssFix) == 1u);

    // Lệnh tới máy thu -> worker "gnss_tx" đổi baud rồi ghi (không chặn thread ứng dụng)
    m.on_event(msg::Event::make(bu::kGnssTxRequest, bu::GnssTxHeader{38400}, msg::Buffer::copy_of("CFG\r\n", 5)));
    for (int k = 0; k < 8; ++k) m.on_event(msg::Event::make(bu::kGnssTxRequest, bu::GnssTxHeader{0}, msg::Buffer::copy_of("Q", 1)));
    CHECK(c.has_text("tx queue full"));   // hàng đợi 8 việc: việc thứ 9 bị bỏ
    run_worker_until(m, 8);
    CHECK(r.ports.tx[1] == "CFG\r\nQQQQQQQ" && r.ports.st[1].baudrate == 38400);

    // CLI "gnss send ..." -> event yêu cầu; "gnss" -> trạng thái + fix
    char line[] = "gnss send $PCMD,1 2";
    CaptureOut out;
    c.cli.execute(line, out);
    const msg::Event* q = c.last_event(bu::kGnssTxRequest);
    CHECK(q != nullptr && Ctx::text_of(*q) == "$PCMD,1 2\r\n");
    char gl[] = "gnss";
    CaptureOut fo;
    c.cli.execute(gl, fo);
    CHECK(fo.text.find("state=CONNECTED") != std::string::npos && fo.text.find("UTC 12:35:19.000") != std::string::npos &&
          fo.text.find("lat 48.1173000 lon 11.5166667") != std::string::npos && fo.text.find("tx_dropped=1") != std::string::npos);

    // gnss.forward = 0 -> tắt tap, không chuyển tiếp
    c.params.set(app::params::kGnssForward, 0);
    for (const auto& e : std::vector<msg::Event>(c.rec.events)) m.on_event(e);
    CHECK(!r.stream.raw_tap());
    const std::size_t before = c.rec.count(bu::kGnssRxData);
    r.ports.incoming(1, "XYZ");
    r.stream.read(sink, sizeof(sink), 0);
    m.on_tick(t0 + 9100);
    CHECK_EQ(c.rec.count(bu::kGnssRxData), before);
}

TEST(io_bringup_outputs_and_inputs) {
    Ctx c;
    mock::Gpio o[20], i[20];
    device::GpioOutputBank outs;
    device::GpioInputBank ins;
    for (auto& p : o) outs.add(&p);
    for (auto& p : i) ins.add(&p);
    svc::DigitalOutputs dout("do", outs);
    dout.set_event_bus(&c.bus);
    dout.write_safe_now();
    app::IoBringup m(&ins, &dout);
    CHECK(core::is_ok(m.on_init(c.ctx)));
    m.on_start();                        // io.do_arm = 1: tự arm
    CHECK(dout.armed() && c.has_text("outputs armed"));
    m.on_tick(1000);
    bu::IoStatus s{};
    CHECK(c.last(bu::kIoStatus, s) && s.input_count == 20 && s.output_count == 20 && s.inputs == 0);
    CHECK_EQ(s.output_state, static_cast<std::uint8_t>(svc::SafeReason::NoCommand));

    m.on_event(msg::Event::make(bu::kOutputSetRequest, bu::OutputSetRequest{0x00C00, 0x00400}));
    CHECK(o[10].read() && !o[11].read());
    CHECK(c.last(bu::kIoStatus, s) && s.outputs == 0x400u && s.output_state == 0);

    const std::size_t n = c.rec.count(bu::kIoStatus);
    m.on_tick(1020);                     // không đổi, chưa tới chu kỳ báo cáo
    CHECK_EQ(c.rec.count(bu::kIoStatus), n);
    i[19].write(true);                   // input đổi -> báo ngay
    m.on_tick(1040);
    CHECK(c.last(bu::kIoStatus, s) && s.inputs == (1u << 19));

    m.on_event(msg::Event::make(bu::kOutputSetRequest, bu::OutputSetRequest{1u << 25, 1u << 25}));   // kênh không có
    CHECK(c.has_text("output set"));

    // Disarm (giao diện / CLI): mọi DO tắt, lệnh bị từ chối, người vận hành được báo
    m.on_event(msg::Event::make(bu::kOutputArmRequest, bu::OutputArmRequest{0}));
    CHECK(!dout.armed() && !o[10].read());
    const msg::Event* safe = c.last_event(svc::evt::kOutputSafe);
    CHECK(safe != nullptr);
    if (safe != nullptr) m.on_event(*safe);
    CHECK(c.has_text("outputs safe"));
    CHECK(c.last(bu::kIoStatus, s) && s.outputs == 0 && s.output_state == static_cast<std::uint8_t>(svc::SafeReason::NotArmed));
    m.on_event(msg::Event::make(bu::kOutputSetRequest, bu::OutputSetRequest{0x1, 0x1}));
    CHECK(!o[0].read() && c.has_text("rejected"));
    m.on_event(msg::Event::make(bu::kOutputArmRequest, bu::OutputArmRequest{1}));
    m.on_event(msg::Event::make(bu::kOutputSetRequest, bu::OutputSetRequest{0x1, 0x1}));
    CHECK(o[0].read());
    dout.stop();
}

TEST(imu_bringup_reports_samples_and_failures) {
    struct FakeImu final : device::IImu {
        core::Status port = core::Status::Ok;
        device::ImuStats st{};
        const char* format_name() const override { return "ln200"; }
        std::uint8_t type_id() const override { return 1; }
        core::Status status() const override { return port; }
        core::Status read(device::ImuSample&, std::uint32_t) override { return core::Status::Timeout; }
        device::ImuStats stats() const override { return st; }
    } a, b;
    b.port = core::Status::NotFound;
    msg::Topic<device::ImuSample> ta, tb;   // mẫu do nhóm lấy mẫu publish (ở đây: test publish)
    const app::ImuBringup::Channel list[] = {{&a, &ta}, {&b, &tb}};
    Ctx c;
    app::ImuBringup m(list, 2);
    CHECK(core::is_ok(m.on_init(c.ctx)));
    CHECK(core::is_ok(m.on_start()));   // IMU lỗi không làm hỏng khởi động
    CHECK(c.has_text("IMU1 (ln200): port failed"));
    CHECK_EQ(m.tick_period_ms(), 100u);

    const std::uint64_t now = osal::now_ms() + 1000;
    a.st.frames = 400; a.st.rate_hz = 400; a.st.last_frame_ms = now - 10;
    device::ImuSample sa{};
    sa.gyro[2] = 0.17f; sa.raw_len = 2; sa.raw[0] = 0xAB;
    ta.publish(sa, now - 10);
    m.on_tick(now);
    int seen = 0;
    for (const auto& e : c.rec.events) {
        bu::ImuSample ev{};
        if (e.id != bu::kImuSample || !bu::get_record(e, ev)) continue;
        ++seen;
        if (ev.imu == 0) {
            CHECK(ev.flags == (bu::kImuFresh | bu::kImuEverReceived) && ev.rate_hz == 400 && ev.gyro[2] == 0.17f);
            CHECK(ev.raw_len == 2 && ev.raw[0] == 0xAB && ev.type == 1);
        } else {
            CHECK(ev.flags == bu::kImuStartFailed && std::isnan(ev.temperature));
        }
    }
    CHECK_EQ(seen, 2);
    CHECK(c.has_text("IMU0 (ln200): data OK"));
    a.st.last_frame_ms = 1;   // khung cuối từ rất lâu -> mất dữ liệu
    m.on_tick(now + 100);
    CHECK(c.has_text("IMU0 (ln200): no valid frame"));
}

#include "can_bringup/can_bringup.hpp"

namespace {
struct EchoCan final : hal::ICan {
    bool echo = true, is_open = false;
    std::uint32_t br = 0;
    std::deque<hal::CanFrame> q;
    core::Status open(const hal::CanConfig& c) override {
        is_open = true;
        br   = c.bitrate;
        return core::Status::Ok;
    }
    void close() override { is_open = false; }
    core::Status write(const hal::CanFrame& f, std::uint32_t) override {
        if (echo) q.push_back(f);
        return core::Status::Ok;
    }
    core::Status read(hal::CanFrame& f, std::uint32_t) override {
        if (q.empty()) return core::Status::Timeout;
        f = q.front();
        q.pop_front();
        return core::Status::Ok;
    }
    hal::CanStatus status() const override {
        hal::CanStatus s;
        s.state   = is_open ? hal::CanBusState::Active : hal::CanBusState::Stopped;
        s.bitrate = is_open ? br : 0;
        return s;
    }
};
}  // namespace

TEST(can_bringup_params_status_and_notices) {
    Ctx c;
    EchoCan can;
    svc::CanLoopback tester;
    svc::CanLoopback::Config cfg;
    cfg.can = &can;
    tester.init(cfg);
    app::CanBringup m(&tester, true);
    CHECK(core::is_ok(m.on_init(c.ctx)));
    // tham số -> dịch vụ (không chạy thread trong test: gọi process_once trực tiếp)
    c.params.set(app::params::kCanTxId, 0x321);
    for (const auto& e : std::vector<msg::Event>(c.rec.events)) m.on_event(e);
    tester.process_once();
    CHECK(can.br == 78850 && tester.stats().tx_id == 0x321 && tester.stats().last == svc::CanResult::Pass);
    m.on_tick(1000);
    bu::CanStatus cs{};
    CHECK(c.last_record(bu::kCanStatus, cs) && cs.present == 1 && cs.enabled == 1 && cs.pass == 1 &&
          cs.result == static_cast<std::uint8_t>(svc::CanResult::Pass) && cs.tx_id == 0x321 && cs.bitrate == 78850);
    CHECK(c.has_text("CAN0 loopback PASS"));

    can.echo = false;                         // thiết bị loopback bị rút
    tester.process_once();
    m.on_tick(2000);                          // < 5 s sau lần báo trước: chưa báo FAIL (chống dồn dập)
    CHECK(!c.has_text("CAN0 loopback FAIL"));
    m.on_tick(7000);
    CHECK(c.has_text("CAN0 loopback FAIL (TIMEOUT)"));

    char off[] = "can off";                   // CLI -> tham số -> dịch vụ tắt
    CaptureOut out;
    c.cli.execute(off, out);
    for (const auto& e : std::vector<msg::Event>(c.rec.events)) m.on_event(e);
    CHECK(!tester.stats().enabled);
    char st[] = "can";
    CaptureOut so;
    c.cli.execute(st, so);
    CHECK(so.text.find("CAN0 off") != std::string::npos && so.text.find("fail 1") != std::string::npos);

    Ctx c2;                                   // board không có CAN
    app::CanBringup none(nullptr, false);
    none.on_init(c2.ctx);
    none.on_start();
    none.on_tick(100);
    CHECK(c2.has_text("not available") && c2.last_record(bu::kCanStatus, cs) && cs.present == 0);
}
