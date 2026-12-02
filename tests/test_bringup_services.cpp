// Dịch vụ bring-up: dãy cổng serial (loopback/stream/nối chéo), giải mã IMU theo bảng định dạng, DI/DO.
#include <cmath>
#include <deque>
#include <vector>
#include <mutex>
#include <thread>

#include "mocks.hpp"
#include "osal/time.hpp"
#include "device/digital_io.hpp"
#include "device/hdlc_imu.hpp"
#include "messaging/topic.hpp"
#include "services/digital_outputs.hpp"
#include "services/sensor_scheduler.hpp"
#include "services/serial_port_bank.hpp"
#include "test_framework.hpp"

namespace {
void le16(std::uint8_t* p, std::uint16_t v) { p[0] = static_cast<std::uint8_t>(v); p[1] = static_cast<std::uint8_t>(v >> 8); }
void le32(std::uint8_t* p, std::int32_t s) {
    const auto v = static_cast<std::uint32_t>(s);
    for (int k = 0; k < 4; ++k) p[k] = static_cast<std::uint8_t>(v >> (8 * k));
}
std::uint16_t sum16(const std::uint8_t* p, std::size_t n) {
    std::uint32_t s = 0;
    for (std::size_t i = 0; i + 1 < n; i += 2) s += static_cast<std::uint32_t>(p[i] | (p[i + 1] << 8));
    return static_cast<std::uint16_t>(s);
}
// Stack tĩnh cho thread của SerialPortBank trong test: không lấy từ vùng stack dùng chung (cấp một chiều).
alignas(8) std::uint8_t g_port_stacks[10][2048];
svc::SerialPortBank::PortConfig port(hal::IUart* u, svc::SerialMode m, std::int8_t peer, int stack) {
    svc::SerialPortBank::PortConfig c;
    c.uart        = u;
    c.mode        = m;
    c.peer        = peer;
    c.name        = "tser";
    c.stack_bytes = sizeof(g_port_stacks[0]);
    c.stack_mem   = g_port_stacks[stack];
    return c;
}
bool near(float a, double b, double tol) { return std::fabs(static_cast<double>(a) - b) <= tol; }

// Khung "ln200": Δv z = -400 LSB, Δθ z = 229 LSB @400 Hz
std::vector<std::uint8_t> ln200_frame() {
    std::vector<std::uint8_t> f(26, 0);
    le16(&f[4], static_cast<std::uint16_t>(-400));   // Δv z
    le16(&f[10], 229);                               // Δθ z
    le16(&f[12], 0x00A5);                            // status
    le16(&f[24], sum16(f.data(), 24));
    return f;
}
}  // namespace

TEST(serial_bank_loopback_stream_and_pairs) {
    mock::Uart loop, silent(mock::Uart::Mode::Silent), broken(mock::Uart::Mode::OpenFails),
        corrupt(mock::Uart::Mode::Corrupt), gnss(mock::Uart::Mode::Silent), pa(mock::Uart::Mode::Silent),
        pb(mock::Uart::Mode::Silent);
    svc::SerialPortBank bank;
    bank.set_test_timing(5, 10);
    using M = svc::SerialMode;
    CHECK(core::is_ok(bank.add(port(&loop, M::Loopback, -1, 0))));
    CHECK(core::is_ok(bank.add(port(&silent, M::Loopback, -1, 1))));
    CHECK(core::is_ok(bank.add(port(&broken, M::Loopback, -1, 2))));
    CHECK(core::is_ok(bank.add(port(&corrupt, M::Loopback, -1, 3))));
    CHECK(core::is_ok(bank.add(port(&gnss, M::Stream, -1, 4))));
    CHECK(core::is_ok(bank.add(port(nullptr, M::External, -1, 5))));
    CHECK(core::is_ok(bank.add(port(&pa, M::Loopback, 7, 6))));   // cặp nối chéo 6 <-> 7 (mỗi bên tự "im lặng")
    CHECK(core::is_ok(bank.add(port(&pb, M::Loopback, 6, 7))));
    CHECK(bank.set_mode(5, M::Loopback) == core::Status::InvalidArg);
    CHECK(core::is_ok(bank.start()));

    gnss.inject("$GPGGA,1*00\r\n");
    CHECK(mock::wait_until([&] {
        return bank.stats(0).pass >= 3 && bank.stats(1).fail >= 2 && bank.stats(3).fail >= 2 && bank.stats(6).fail >= 1 &&
               bank.stats(7).fail >= 1;
    }, 3000));
    CHECK(bank.stats(0).last == svc::LoopResult::Pass && bank.stats(0).fail == 0);
    CHECK(bank.stats(1).last == svc::LoopResult::Timeout);
    CHECK(bank.stats(2).last == svc::LoopResult::OpenError);
    CHECK(bank.stats(3).last == svc::LoopResult::Mismatch);
    CHECK(bank.stats(5).mode == M::External && bank.stats(5).pass == 0 && bank.stats(5).fail == 0);
    CHECK(bank.stats(6).fail >= 1 && bank.stats(7).fail >= 1);   // cặp không nối -> cả 2 chiều đều lỗi

    // Stream: đọc được dữ liệu thiết bị ngoài, ghi được lệnh, đổi baudrate
    std::uint8_t buf[64];
    CHECK(mock::wait_until([&] { return bank.stats(4).rx_bytes >= 13; }));
    CHECK_EQ(bank.read(4, buf, sizeof(buf)), 13u);
    CHECK(std::memcmp(buf, "$GPGGA", 6) == 0);
    CHECK_EQ(bank.write(4, reinterpret_cast<const std::uint8_t*>("CFG\r\n"), 5), 5u);
    CHECK_EQ(bank.write(0, buf, 3), 0u);   // cổng Loopback không cho ghi
    CHECK(core::is_ok(bank.set_baudrate(4, 9600)));
    CHECK(mock::wait_until([&] { return gnss.baud.load() == 9600u && bank.stats(4).baudrate == 9600u; }));

    // Stream -> Loopback lúc chạy (kịch bản không có máy thu GNSS)
    CHECK(core::is_ok(bank.set_mode(4, M::Loopback)));
    CHECK(mock::wait_until([&] { return bank.stats(4).fail >= 1; }));
    bank.stop();

    // Khung thử: CRC đúng, khác nhau theo seq
    std::uint8_t a[svc::SerialPortBank::kFrameLen], b[svc::SerialPortBank::kFrameLen];
    svc::SerialPortBank::make_test_frame(2, 1, a);
    svc::SerialPortBank::make_test_frame(2, 2, b);
    CHECK(a[0] == 0x55 && a[1] == 0xAA && a[2] == 2 && a[3] == 1);
    CHECK(std::memcmp(a + 4, b + 4, 12) != 0);
    const std::uint16_t crc = utils::crc16_ccitt(a, sizeof(a) - 2);
    CHECK(a[16] == (crc >> 8) && a[17] == (crc & 0xFF));
}

TEST(serial_bank_cross_pair_pass) {
    // Hai cổng nối chéo thật: ghi trên cổng này xuất hiện ở cổng kia
    struct Cross final : hal::IUart {
        Cross* peer = nullptr;
        mock::Uart rx_side{mock::Uart::Mode::Silent};
        core::Status open(const hal::UartConfig&) override { return core::Status::Ok; }
        void close() override {}
        std::size_t write(const std::uint8_t* d, std::size_t n, std::uint32_t) override {
            peer->rx_side.inject(std::string(reinterpret_cast<const char*>(d), n));
            return n;
        }
        std::size_t read(std::uint8_t* d, std::size_t n, std::uint32_t t) override { return rx_side.read(d, n, t); }
    } a, b;
    a.peer = &b;
    b.peer = &a;
    svc::SerialPortBank bank;
    bank.set_test_timing(5, 20);
    bank.add(port(&a, svc::SerialMode::Loopback, 1, 8));
    bank.add(port(&b, svc::SerialMode::Loopback, 0, 9));
    bank.start();
    CHECK(mock::wait_until([&] { return bank.stats(0).pass >= 3 && bank.stats(1).pass >= 3; }, 3000));
    bank.stop();
    CHECK_EQ(bank.stats(0).fail + bank.stats(1).fail, 0u);
}

TEST(imu_decode_formats) {
    device::ImuSample s{};
    auto f = ln200_frame();
    CHECK(device::decode_imu_frame(device::imu_formats::kLn200, f.data(), f.size(), s) == device::ImuDecodeResult::Ok);
    CHECK(near(s.accel[2], -400.0 / 16384.0 * 400.0, 1e-4));            // -9.7656 m/s²
    CHECK(near(s.gyro[2], 229.0 / 524288.0 * 400.0, 1e-6));            // 0.1747 rad/s
    CHECK(near(s.gyro[0], 0.0, 1e-9) && s.status == 0x00A5 && std::isnan(s.temperature));
    CHECK_EQ(s.raw_len, 26);

    f[3] ^= 1;   // sai checksum
    CHECK(device::decode_imu_frame(device::imu_formats::kLn200, f.data(), f.size(), s) == device::ImuDecodeResult::BadChecksum);
    CHECK(device::decode_imu_frame(device::imu_formats::kLn200, f.data(), 20, s) == device::ImuDecodeResult::BadLength);

    // "hg1700": byte nhận dạng 0x0E/0x01, int32, checksum từ byte 2
    std::vector<std::uint8_t> h(30, 0);
    h[0] = 0x0E; h[1] = 0x01;
    le32(&h[10], 14990000);   // Δθ z
    le32(&h[22], -43180000);  // Δv z (ft/s * 2^27)
    le16(&h[28], sum16(&h[2], 26));
    CHECK(device::decode_imu_frame(device::imu_formats::kHg1700, h.data(), h.size(), s) == device::ImuDecodeResult::Ok);
    CHECK(near(s.gyro[2], 14990000 * std::ldexp(1.0, -33) * 100.0, 1e-6));
    CHECK(near(s.accel[2], -43180000 * std::ldexp(1.0, -27) * 0.3048 * 100.0, 1e-3));
    h[1] = 0x02;   // bản tin khác (vd. bản tin điều khiển) -> không phải dữ liệu
    CHECK(device::decode_imu_frame(device::imu_formats::kHg1700, h.data(), h.size(), s) == device::ImuDecodeResult::NotDataMessage);
}

namespace {
// Cổng HDLC giả: trả lần lượt các khung đã nạp, hết thì trả 0 (như hết timeout).
struct FakeHdlc final : hal::IHdlcPort {
    std::deque<std::vector<std::uint8_t>> frames;
    bool fail_open = false;
    int opens = 0, reads = 0;
    core::Status open(const hal::HdlcConfig&) override {
        ++opens;
        return fail_open ? core::Status::NotFound : core::Status::Ok;
    }
    void close() override {}
    std::size_t read_frame(std::uint8_t* buf, std::size_t cap, std::uint32_t, hal::HdlcFrameStatus* st) override {
        ++reads;
        if (st != nullptr) *st = hal::HdlcFrameStatus{};
        if (frames.empty()) return 0;
        const auto f = frames.front();
        frames.pop_front();
        const std::size_t n = f.size() < cap ? f.size() : cap;
        std::memcpy(buf, f.data(), n);
        return n;
    }
    core::Status write_frame(const std::uint8_t*, std::size_t, std::uint32_t) override { return core::Status::Ok; }
};
std::uint64_t g_fake_ms = 0;
std::uint64_t fake_clock() { return g_fake_ms; }
}  // namespace

TEST(hdlc_imu_driver_counters_and_software_fcs) {
    device::HdlcImu imu;
    device::HdlcImu::Config c;
    c.format       = &device::imu_formats::kLn200;
    c.software_fcs = true;
    CHECK(imu.init(nullptr, c) == core::Status::NotSupported);   // board không có cổng
    CHECK(std::string(imu.format_name()) == "ln200");
    CHECK(imu.open() == core::Status::NotSupported && imu.status() == core::Status::NotSupported);
    device::ImuSample s{};
    CHECK(imu.read(s, 10) == core::Status::NotSupported);

    auto f = ln200_frame();
    const std::uint16_t fcs = utils::crc16_x25(f.data(), f.size());
    f.push_back(static_cast<std::uint8_t>(fcs));
    f.push_back(static_cast<std::uint8_t>(fcs >> 8));
    hal::HdlcFrameStatus ok{}, bad{};
    bad.crc_error = true;

    std::uint64_t t = 1000;
    for (int i = 0; i < 400; ++i) CHECK(imu.process_frame(f.data(), f.size(), ok, t += 2, s));   // 500 Hz trong 0.8 s
    CHECK(!imu.process_frame(f.data(), f.size(), bad, t, s));                          // FCS lỗi do phần cứng báo
    auto g = f;
    g[0] ^= 0xFF;                                                                      // FCS phần mềm sai
    CHECK(!imu.process_frame(g.data(), g.size(), ok, t, s));
    CHECK(!imu.process_frame(f.data(), f.size() - 3, ok, t, s));                       // ngắn -> FCS sai
    imu.process_frame(nullptr, 0, ok, t + 300, s);                                     // hết cửa sổ 1 s
    const device::ImuStats st = imu.stats();
    CHECK_EQ(st.frames, 400u);
    CHECK_EQ(st.crc_errors, 3u);
    CHECK(st.rate_hz >= 350 && st.rate_hz <= 450);
    CHECK_EQ(s.status, 0x00A5);
}

TEST(hdlc_imu_blocking_read_with_sensor_scheduler) {
    FakeHdlc port;
    device::HdlcImu imu;
    device::HdlcImu::Config c;
    c.format = &device::imu_formats::kLn200;
    CHECK(core::is_ok(imu.init(&port, c)) && core::is_ok(imu.open()));

    // read(): bỏ qua khung không hợp lệ, trả mẫu hợp lệ đầu tiên; không có khung -> Timeout
    auto bad = ln200_frame();
    bad[0] ^= 1;   // sai checksum
    port.frames = {bad, ln200_frame()};
    device::ImuSample s{};
    CHECK(imu.read(s, 50) == core::Status::Ok && s.status == 0x00A5);
    CHECK(imu.read(s, 0) == core::Status::Timeout);
    CHECK_EQ(imu.stats().format_errors, 1u);

    // Nhóm SensorScheduler chế độ Blocking (đồng hồ giả, gọi run_due() trực tiếp – không thread)
    msg::Topic<device::ImuSample> topic;
    svc::BlockingSensorTask<device::IImu, device::ImuSample, &device::IImu::read> task("imu0", imu, topic, 100);
    svc::SensorScheduler::Config sc;
    sc.clock = &fake_clock;
    svc::SensorScheduler group(sc);
    msg::EventBus bus;
    mock::Recorder rec;
    bus.subscribe(msg::evt::kAny, &rec);
    group.set_event_bus(&bus);
    CHECK(core::is_ok(group.add(&task)) && group.blocking());

    port.frames = {ln200_frame()};
    g_fake_ms   = 5000;
    group.run_due();
    device::ImuSample got{};
    msg::TopicStamp stamp;
    CHECK(core::is_ok(topic.read(got, &stamp)) && stamp.sequence == 1 && got.status == 0x00A5);
    for (int k = 0; k < 3; ++k) group.run_due();   // 3 lần không có khung -> kSensorFault
    CHECK_EQ(rec.count(svc::evt::kSensorFault), 1u);
    port.frames = {ln200_frame()};
    group.run_due();
    CHECK_EQ(rec.count(svc::evt::kSensorRecovered), 1u);
    svc::SensorHealth h;
    CHECK(group.health(0, h) && h.samples_ok == 2 && h.errors == 3 && !h.faulted);
}

TEST(digital_io_banks) {
    mock::Gpio o[3], i[3];
    device::GpioOutputBank out;
    device::GpioInputBank in;
    for (auto& p : o) out.add(&p);
    for (auto& p : i) in.add(&p);
    CHECK(out.add(nullptr) == core::Status::InvalidArg);
    CHECK(core::is_ok(out.write(0x5, 0x5)));
    CHECK(o[0].read() && !o[1].read() && o[2].read());
    CHECK(core::is_ok(out.write(0x1, 0x0)));   // chỉ kênh 0 đổi
    CHECK_EQ(out.state(), 0x4u);
    CHECK(out.write(0x8, 0x8) == core::Status::OutOfRange);
    i[1].write(true);
    CHECK_EQ(in.read(), 0x2u);
    in.set_invert_mask(0x3);
    CHECK_EQ(in.read(), 0x1u);
}

TEST(digital_outputs_is_a_safe_actuator) {
    mock::Gpio o[20];
    device::GpioOutputBank bank;
    for (auto& p : o) bank.add(&p);
    g_fake_ms = 1000;
    svc::DigitalOutputs dout("do", bank, {100, &fake_clock});   // deadman 100 ms
    CHECK(dout.output_class() == svc::OutputClass::Actuator && !dout.threaded() && dout.needs_supervision());
    CHECK_EQ(dout.all_mask(), 0xFFFFFu);

    bank.write(0xFFFFF, 0x3);            // mức bất kỳ trước khi khởi động
    dout.write_safe_now();               // OutputHub làm ngay sau product::setup()
    CHECK_EQ(dout.state(), 0u);
    CHECK(dout.set(0x1, 0x1) == core::Status::Busy);   // chưa arm: từ chối, không ghi
    CHECK(!o[0].read() && dout.status().rejected == 1);

    dout.arm();
    CHECK(dout.reason() == svc::SafeReason::NoCommand);
    CHECK(core::is_ok(dout.set(0x00C00, 0x00400)));    // chỉ các bit trong mask
    CHECK(o[10].read() && !o[11].read() && dout.reason() == svc::SafeReason::None);
    CHECK(core::is_ok(dout.set(0x1, 0xFFFFFFFF)));     // value ngoài mask bị bỏ
    CHECK_EQ(dout.state(), 0x401u);
    CHECK(dout.set(1u << 20, 1u << 20) == core::Status::InvalidArg);   // kênh không có
    CHECK(dout.set(0, 0) == core::Status::InvalidArg);

    g_fake_ms += 50;
    dout.supervise(g_fake_ms);
    CHECK_EQ(dout.state(), 0x401u);      // còn trong hạn deadman
    g_fake_ms += 60;
    dout.supervise(g_fake_ms);           // quá 100 ms không có lệnh -> mọi DO tắt
    CHECK(dout.state() == 0u && dout.reason() == svc::SafeReason::CommandTimeout);
    CHECK(core::is_ok(dout.set(0x2, 0x2)));            // lệnh mới -> xuất lại
    CHECK(dout.state() == 0x2u && dout.reason() == svc::SafeReason::None);

    dout.disarm();                       // failsafe / người vận hành
    CHECK(dout.state() == 0u && dout.set(0x2, 0x2) == core::Status::Busy);
    dout.stop();
}

// ---- Cổng sau bộ chọn kênh: nhiều cổng chung MỘT UART, một kênh mỗi lúc (vd. UART0 + core mux trong PL)
namespace {
class MuxUart final : public hal::IUart, public hal::ISerialMux {
public:
    enum class Ch { Loop, Silent, Source };   // Source: thiết bị ngoài phát liên tục (vd. máy thu GNSS)
    Ch ch[12] = {};
    std::atomic<int> selects{0}, opens{0}, wrong_channel{0};

    std::size_t channels() const override { return 12; }
    core::Status select(std::size_t c) override {
        std::lock_guard<std::mutex> g(m_);
        sel_ = static_cast<int>(c);
        rx_.clear();   // byte của kênh cũ không sang kênh mới
        ++selects;
        return core::Status::Ok;
    }
    core::Status open(const hal::UartConfig&) override {
        ++opens;
        return core::Status::Ok;
    }
    void close() override {}
    std::size_t write(const std::uint8_t* d, std::size_t n, std::uint32_t) override {
        std::lock_guard<std::mutex> g(m_);
        if (sel_ < 0) ++wrong_channel;
        else if (ch[sel_] == Ch::Loop) rx_.insert(rx_.end(), d, d + n);
        return n;
    }
    std::size_t read(std::uint8_t* d, std::size_t n, std::uint32_t timeout_ms) override {
        std::unique_lock<std::mutex> lk(m_);
        if (sel_ >= 0 && ch[sel_] == Ch::Source && rx_.empty()) {
            static const char kNmea[] = "$GPGGA,000000,,,,,0,00,,,M,,M,,*66\r\n";
            rx_.insert(rx_.end(), kNmea, kNmea + sizeof(kNmea) - 1);
        }
        if (rx_.empty()) {
            lk.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(timeout_ms < 5 ? timeout_ms : 5));
            lk.lock();
        }
        std::size_t k = 0;
        while (k < n && !rx_.empty()) {
            d[k++] = rx_.front();
            rx_.pop_front();
        }
        return k;
    }

private:
    std::mutex m_;
    int sel_ = -1;
    std::deque<std::uint8_t> rx_;
};

svc::SerialPortBank::PortConfig muxed(MuxUart& u, std::uint8_t channel, svc::SerialMode m, int stack) {
    svc::SerialPortBank::PortConfig c = port(&u, m, -1, stack);
    c.mux         = &u;
    c.mux_channel = channel;
    return c;
}

template <typename Pred>
bool wait_until(Pred p, int ms) {
    for (int i = 0; i < ms / 10; ++i) {
        if (p()) return true;
        osal::sleep_ms(10);
    }
    return p();
}
}  // namespace

TEST(serial_bank_muxed_ports_take_turns_and_stream_pins_channel) {
    MuxUart u;
    u.ch[2] = MuxUart::Ch::Silent;   // kênh 2 không có giắc loopback
    u.ch[1] = MuxUart::Ch::Source;   // kênh 1: máy thu GNSS
    svc::SerialPortBank bank;
    CHECK(core::is_ok(bank.add(muxed(u, 0, svc::SerialMode::Loopback, 0))));
    CHECK(core::is_ok(bank.add(muxed(u, 1, svc::SerialMode::Stream, 1))));   // ghim mux ngay khi chạy
    CHECK(core::is_ok(bank.add(muxed(u, 2, svc::SerialMode::Loopback, 2))));
    CHECK(core::is_ok(bank.add(muxed(u, 3, svc::SerialMode::Loopback, 3))));
    svc::SerialPortBank::PortConfig bad = muxed(u, 12, svc::SerialMode::Loopback, 4);
    CHECK(bank.add(bad) == core::Status::InvalidArg);   // kênh ngoài mux
    bank.set_test_timing(20, 10);
    CHECK(core::is_ok(bank.start()));

    // Đang ghim cho cổng Stream: chỉ cổng 1 dùng UART, các cổng khác bỏ lượt (không có kết quả)
    // (lúc khởi động, cổng khác có thể kịp thử một lượt trước khi cổng Stream ghim – vài ms)
    CHECK(wait_until([&] { return bank.stats(1).rx_bytes > 100 && bank.stats(0).skipped > 2; }, 2000));
    const std::uint32_t p0 = bank.stats(0).pass, p3 = bank.stats(3).pass, f2 = bank.stats(2).fail;
    CHECK(wait_until([&] { return bank.stats(3).skipped > 5; }, 2000));
    CHECK(bank.stats(0).pass == p0 && bank.stats(3).pass == p3 && bank.stats(2).fail == f2);
    std::uint8_t buf[64];
    CHECK(bank.read(1, buf, sizeof(buf)) > 0 && buf[0] == '$');
    CHECK(bank.write(1, buf, 3) == 3u);   // ghi tới máy thu: đang ghim đúng kênh
    CHECK(bank.stats(0).muxed);

    // Rời Stream (vd. không có máy thu -> loopback): nhả kênh, các cổng được thử lần lượt
    CHECK(core::is_ok(bank.set_mode(1, svc::SerialMode::Loopback)));
    CHECK(wait_until([&] { return bank.stats(0).pass > 3 && bank.stats(3).pass > 3 && bank.stats(2).fail > 3; }, 3000));
    CHECK(bank.write(1, buf, 3) == 0u);   // không còn Stream
    bank.stop();
    const svc::SerialPortStats s0 = bank.stats(0), s3 = bank.stats(3), s2 = bank.stats(2);
    CHECK(s0.fail == 0 && s3.fail == 0);   // giao dịch không bao giờ bị đổi kênh giữa chừng
    CHECK(s2.last == svc::LoopResult::Timeout && s2.pass == 0);
    CHECK(u.wrong_channel.load() == 0 && u.selects.load() > 6);
}

// ---- CAN: bit timing + kiểm tra qua thiết bị loopback
#include "services/can_loopback.hpp"

TEST(can_bit_timing_standard_and_odd_rates) {
    hal::CanTiming t;
    CHECK(hal::can_bit_timing(100000000u, 500000u, t) && t.actual == 500000u && t.error_ppm == 0);
    CHECK_EQ(100000000u / (t.prescaler * (1u + t.tseg1 + t.tseg2)), 500000u);
    const unsigned sp = (1u + t.tseg1) * 1000u / (1u + t.tseg1 + t.tseg2);
    CHECK(sp >= 750 && sp <= 875 && t.sjw >= 1 && t.sjw <= 4 && t.tseg1 <= 16 && t.tseg2 <= 8);
    CHECK(hal::can_bit_timing(100000000u, 1000000u, t) && t.actual == 1000000u);
    // 78 850 bit/s (không chuẩn): sai số < 0,1 %
    CHECK(hal::can_bit_timing(100000000u, 78850u, t));
    CHECK(t.error_ppm > -1000 && t.error_ppm < 1000 && t.prescaler >= 1 && t.prescaler <= 256);
    CHECK_EQ(t.actual, 100000000u / (t.prescaler * (1u + t.tseg1 + t.tseg2)));
    CHECK(!hal::can_bit_timing(100000000u, 100u, t));    // prescaler vượt 256
    CHECK(!hal::can_bit_timing(100000000u, 0u, t));
}

namespace {
// Bộ điều khiển CAN giả + thiết bị echo trên bus (không thread).
struct FakeCan final : hal::ICan {
    enum class Dev { Echo, Silent, Corrupt, WrongId, BusOff } dev = Dev::Echo;
    bool open_ok = true, is_open = false;
    std::uint32_t opened_bitrate = 0;
    int opens = 0;
    std::deque<hal::CanFrame> rx;
    std::vector<hal::CanFrame> sent;
    core::Status open(const hal::CanConfig& c) override {
        ++opens;
        opened_bitrate = c.bitrate;
        is_open        = open_ok;
        return open_ok ? core::Status::Ok : core::Status::NotFound;
    }
    void close() override { is_open = false; }
    core::Status write(const hal::CanFrame& f, std::uint32_t) override {
        if (dev == Dev::BusOff) return core::Status::Error;
        sent.push_back(f);
        hal::CanFrame e = f;
        if (dev == Dev::Silent) return core::Status::Ok;
        if (dev == Dev::Corrupt) e.data[5] ^= 0x40;
        if (dev == Dev::WrongId) e.id += 1;
        rx.push_back(e);
        return core::Status::Ok;
    }
    core::Status read(hal::CanFrame& f, std::uint32_t) override {
        if (rx.empty()) return core::Status::Timeout;
        f = rx.front();
        rx.pop_front();
        return core::Status::Ok;
    }
    hal::CanStatus status() const override {
        hal::CanStatus s;
        s.state   = !is_open ? hal::CanBusState::Stopped : dev == Dev::BusOff ? hal::CanBusState::BusOff : hal::CanBusState::Active;
        s.bitrate = is_open ? opened_bitrate : 0;
        return s;
    }
};
}  // namespace

TEST(can_loopback_results_and_frame_checks) {
    FakeCan can;
    svc::CanLoopback t;
    svc::CanLoopback::Config cfg;
    cfg.can = &can;
    CHECK(core::is_ok(t.init(cfg)));
    t.set_bitrate(78850);
    t.set_timing(10, 0);
    t.process_once();                       // chưa bật: không mở, không gửi
    CHECK(can.opens == 0 && can.sent.empty());

    t.set_enabled(true);
    t.process_once();
    svc::CanLoopbackStats s = t.stats();
    CHECK(s.last == svc::CanResult::Pass && s.pass == 1 && can.opened_bitrate == 78850 && s.bitrate == 78850);
    CHECK(can.sent.size() == 1 && can.sent[0].id == 0x123 && !can.sent[0].extended && can.sent[0].len == 8);
    std::uint8_t ref[8];
    svc::CanLoopback::make_test_frame(0, ref);
    CHECK(std::memcmp(can.sent[0].data, ref, 8) == 0 && ref[0] == 0xCA && ref[1] == 0);
    t.process_once();                       // seq tăng: dữ liệu khác lần trước
    CHECK(can.sent.size() == 2 && can.sent[1].data[1] == 1 && std::memcmp(can.sent[0].data, can.sent[1].data, 8) != 0);

    can.dev = FakeCan::Dev::Silent;         // không có thiết bị
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::Timeout);
    can.dev = FakeCan::Dev::Corrupt;        // thiết bị trả sai dữ liệu
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::Mismatch);
    can.dev = FakeCan::Dev::WrongId;        // trả đúng dữ liệu, ID khác: chấp nhận khi rx_id = mọi ID
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::Pass && t.stats().last_rx_id == 0x124);
    t.set_ids(0x18FF0010, 0x18FF0011);      // ID mở rộng 29 bit, mong đợi ID cụ thể
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::Pass && can.sent.back().extended && can.sent.back().id == 0x18FF0010);
    t.set_ids(0x123, 0x200);                // ID trả về không đúng mong đợi
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::Mismatch);

    can.dev = FakeCan::Dev::Echo;
    t.set_ids(0x123, svc::CanLoopback::kAnyId);
    hal::CanFrame junk;                     // khung lạ còn sót trên bus: bỏ trước khi thử, đếm foreign
    junk.id  = 0x7E0;
    junk.len = 2;
    can.rx.push_back(junk);
    const std::uint32_t foreign = t.stats().foreign;
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::Pass && t.stats().foreign == foreign + 1);

    can.dev = FakeCan::Dev::BusOff;
    t.process_once();
    CHECK(t.stats().last == svc::CanResult::BusOff);

    can.dev = FakeCan::Dev::Echo;           // đổi tốc độ: mở lại
    const int opens = can.opens;
    t.set_bitrate(500000);
    t.process_once();
    CHECK(can.opens == opens + 1 && can.opened_bitrate == 500000 && t.stats().last == svc::CanResult::Pass);
    s = t.stats();
    CHECK(s.pass + s.fail == 10u && s.fail == 4u);
    t.reset_counters();
    CHECK(t.stats().pass == 0 && t.stats().last == svc::CanResult::None);

    FakeCan bad;
    bad.open_ok = false;                    // không mở được: OPEN-ERR, thử lại sau 1 s
    svc::CanLoopback t2;
    cfg.can = &bad;
    t2.init(cfg);
    t2.set_bitrate(78850);
    t2.set_enabled(true);
    t2.process_once();
    t2.process_once();
    CHECK(t2.stats().last == svc::CanResult::OpenError && bad.opens == 1);

    t.set_enabled(false);                   // tắt: đóng bộ điều khiển
    t.process_once();
    CHECK(!can.is_open);
}
