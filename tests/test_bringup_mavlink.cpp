// MAVLink v1 của hw_bringup qua MavlinkV1Protocol + dialect dùng kiểu mavgen sinh. Đối chiếu ĐỘC LẬP bằng chính
// thư viện C do mavgen sinh: khung firmware gửi được mavlink_parse_char() giải (CRC_EXTRA, độ dài, thứ tự trường),
// khung do mavlink_msg_<x>_pack() đóng gói được firmware nhận.
#include <cstring>
#include <string>
#include <vector>

#include "bringup/mavlink.h"
#include "bringup_events.hpp"
#include "mavlink/mavlink_protocol.hpp"
#include "mavlink_dialect.hpp"
#include "messaging/buffer_allocators.hpp"
#include "mocks.hpp"
#include "test_framework.hpp"

namespace {
namespace bu = app::bringup;

struct Pools {
    Pools() : prev_(msg::Buffer::default_allocator()) { msg::Buffer::set_default_allocator(&pools()); }
    ~Pools() { msg::Buffer::set_default_allocator(prev_); }
    static msg::PoolAllocator& pools() {
        static msg::StaticBlockPool<256, 32> small;
        static msg::PoolAllocator p({&small});
        return p;
    }

private:
    msg::IBufferAllocator* prev_;
};

struct Rig {
    Pools pools;
    msg::EventBus bus;
    svc::ParamStore params;
    svc::CommandService commands;
    comm::Services services{bus, params, commands};
    mock::ScriptedStream io;
    mock::Recorder rec;
    mavlink::MavlinkV1Protocol mav{product::mavlink_map()};
    Rig() {
        params.init(nullptr, &bus);
        bus.subscribe(msg::evt::kAny, &rec);
        mav.attach(io, services);   // giao thức nghe bus: Event -> bản tin
    }
    ~Rig() { mav.detach(); }
    // Giải toàn bộ byte firmware đã gửi bằng parser C của mavgen.
    std::vector<mavlink_message_t> sent() {
        std::vector<mavlink_message_t> out;
        mavlink_message_t m;
        mavlink_status_t st;
        for (std::uint8_t b : io.tx()) {
            if (mavlink_parse_char(MAVLINK_COMM_1, b, &m, &st)) out.push_back(m);
        }
        io.clear_tx();
        return out;
    }
    std::vector<mavlink_message_t> sent(std::uint8_t id) {
        std::vector<mavlink_message_t> out;
        for (const auto& m : sent()) {
            if (m.msgid == id) out.push_back(m);
        }
        return out;
    }
    // Bản tin do mavgen đóng gói (như phần mềm giao diện viết bằng thư viện C) -> firmware.
    void receive(const mavlink_message_t& m) {
        std::uint8_t buf[MAVLINK_MAX_PACKET_LEN];
        const std::uint16_t n = mavlink_msg_to_send_buffer(buf, &m);
        mav.on_rx(buf, n);
    }
    const msg::Event* last(msg::EventId id) const {
        for (auto it = rec.events.rbegin(); it != rec.events.rend(); ++it) {
            if (it->id == id) return &*it;
        }
        return nullptr;
    }
};
}  // namespace

TEST(bringup_mavlink_v1_telemetry_decodes_with_mavgen_library) {
    Rig r;
    bu::ImuSample s{};
    s.imu = 1; s.type = 2; s.frames = 77; s.gyro[0] = 1.5f; s.accel[2] = -9.8f; s.rate_hz = 100; s.raw_len = 3; s.raw[2] = 0x5A;
    r.bus.publish(bu::make_record(bu::kImuSample, s));
    auto imu = r.sent(MAVLINK_MSG_ID_IMU_DATA);
    CHECK_EQ(imu.size(), 1u);
    if (!imu.empty()) {
        mavlink_imu_data_t d;
        mavlink_msg_imu_data_decode(&imu[0], &d);
        CHECK(imu[0].sysid == 1 && imu[0].compid == 1 && imu[0].magic == MAVLINK_STX);   // khung v1 (0xFE)
        CHECK(d.frame_count == 77 && d.gyro[0] == 1.5f && d.accel[2] == -9.8f && d.rate_hz == 100);
        CHECK(d.imu_id == 1 && d.imu_type == 2 && d.raw_len == 3 && d.raw[2] == 0x5A);
    }

    const std::string gnss = "$GPG" + std::string(96, 'x');   // 100 byte -> 2 SERIAL_CONTROL (70 + 30)
    r.bus.publish(msg::Event::make(bu::kGnssRxData, bu::GnssDataHeader{100}, msg::Buffer::copy_of(gnss.data(), gnss.size())));
    auto sc = r.sent(MAVLINK_MSG_ID_SERIAL_CONTROL);
    CHECK_EQ(sc.size(), 2u);
    if (sc.size() == 2) {
        mavlink_serial_control_t a, b;
        mavlink_msg_serial_control_decode(&sc[0], &a);
        mavlink_msg_serial_control_decode(&sc[1], &b);
        CHECK(a.device == SERIAL_CONTROL_DEV_GPS1 && a.flags == SERIAL_CONTROL_FLAG_REPLY && a.count == 70 && a.data[0] == '$');
        CHECK(b.count == 30 && b.data[29] == 'x');
    }

    bu::PortResult pr[16]{};   // 16 cổng -> bản tin chỉ chở 12 cổng đầu
    pr[11].pass = 9; pr[0].role = 1;
    r.bus.publish(msg::Event::make(bu::kLoopbackStatus, bu::LoopbackHeader{0xFFFC, 0xFFFF, 16}, msg::Buffer::copy_of(pr, sizeof(pr))));
    auto lb = r.sent(MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS);
    CHECK_EQ(lb.size(), 1u);
    if (!lb.empty()) {
        mavlink_serial_loopback_status_t l;
        mavlink_msg_serial_loopback_status_decode(&lb[0], &l);
        CHECK(l.port_count == 12 && l.pass_count[11] == 9 && l.ok_mask == 0x0FFC && l.role[0] == 1);
    }

    r.bus.publish(msg::Event::make(bu::kStatusText, bu::StatusHeader{bu::Severity::Error}, msg::Buffer::copy_of("boom", 4)));
    auto tx = r.sent(MAVLINK_MSG_ID_STATUSTEXT);
    CHECK_EQ(tx.size(), 1u);
    if (!tx.empty()) {
        mavlink_statustext_t t;
        mavlink_msg_statustext_decode(&tx[0], &t);
        CHECK(t.severity == MAV_SEVERITY_ERROR && std::strncmp(t.text, "boom", sizeof(t.text)) == 0);
    }

    bu::IoStatus io{};
    io.inputs = 0x80001; io.outputs = 0x400; io.input_count = 20; io.output_count = 20; io.output_state = 1;
    r.bus.publish(msg::Event::make(bu::kIoStatus, io));
    auto ios = r.sent(MAVLINK_MSG_ID_IO_STATUS);
    CHECK_EQ(ios.size(), 1u);
    if (!ios.empty()) {
        mavlink_io_status_t d;
        mavlink_msg_io_status_decode(&ios[0], &d);
        CHECK(d.input_mask == 0x80001 && d.output_mask == 0x400 && d.output_count == 20 && d.output_state == 1);
    }

    bu::CanStatus cs{};
    cs.pass = 5; cs.fail = 2; cs.bitrate = 78802; cs.tx_id = 0x123; cs.last_rx_id = 0x124; cs.latency_ms = 3;
    cs.result = 1; cs.bus_state = 2; cs.tx_errors = 130; cs.rx_errors = 7; cs.enabled = 1; cs.present = 1;
    r.bus.publish(bu::make_record(bu::kCanStatus, cs));
    auto cans = r.sent(MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS);
    CHECK_EQ(cans.size(), 1u);
    if (!cans.empty()) {
        mavlink_can_loopback_status_t d;
        mavlink_msg_can_loopback_status_decode(&cans[0], &d);
        CHECK(d.pass_count == 5 && d.fail_count == 2 && d.bitrate == 78802 && d.tx_id == 0x123 && d.last_rx_id == 0x124);
        CHECK(d.result == BRINGUP_CAN_RESULT_PASS && d.bus_state == BRINGUP_CAN_BUS_STATE_ERROR_PASSIVE &&
              d.tx_error_count == 130 && d.rx_error_count == 7 && d.latency_ms == 3 &&
              d.flags == (BRINGUP_CAN_FLAGS_ENABLED | BRINGUP_CAN_FLAGS_PRESENT));
    }

    device::GnssFix gf{};
    gf.time_ms = 45319000; gf.year = 1994; gf.month = 3; gf.day = 23; gf.lat_e7 = 481173000; gf.lon_e7 = -115166667;
    gf.alt_mm = 545400; gf.quality = 1; gf.satellites = 8; gf.hdop_x100 = 90;
    gf.flags = device::GnssFix::kTimeValid | device::GnssFix::kDateValid | device::GnssFix::kPositionValid |
               device::GnssFix::kAltitudeValid;
    r.bus.publish(bu::make_record(bu::kGnssFix, gf));
    auto all = r.sent();
    CHECK(all.size() == 2 && all[0].msgid == MAVLINK_MSG_ID_GNSS_FIX && all[1].msgid == MAVLINK_MSG_ID_GPS_RAW_INT);
    if (all.size() == 2) {
        mavlink_gnss_fix_t g;
        mavlink_msg_gnss_fix_decode(&all[0], &g);
        CHECK(g.time_unix_usec == 764426119000000ull && g.time_utc_ms == 45319000u && g.lon == -115166667);
        CHECK(g.year == 1994 && g.month == 3 && g.day == 23 && g.satellites == 8 && g.flags == 15);
        mavlink_gps_raw_int_t raw;
        mavlink_msg_gps_raw_int_decode(&all[1], &raw);
        CHECK(raw.fix_type == GPS_FIX_TYPE_3D_FIX && raw.satellites_visible == 8 && raw.lat == 481173000 && raw.eph == 90);
    }
}

TEST(bringup_mavlink_v1_accepts_mavgen_packed_messages) {
    Rig r;
    mavlink_message_t m;
    // OUTPUT_SET (giao diện sysid 255 / compid 190, đích: firmware 1/1)
    mavlink_msg_output_set_pack(255, 190, &m, 0xC00, 0x400, 1, 1);
    CHECK(r.mav.probe(reinterpret_cast<const std::uint8_t*>(&m), 0) == false);   // probe cần byte khung, không phải struct
    std::uint8_t frame[MAVLINK_MAX_PACKET_LEN];
    const std::uint16_t flen = mavlink_msg_to_send_buffer(frame, &m);
    CHECK(r.mav.probe(frame, flen));                                          // chọn giao thức tự động nhận ra dialect
    r.receive(m);
    bu::OutputSetRequest o{};
    const msg::Event* e = r.last(bu::kOutputSetRequest);
    CHECK(e != nullptr && e->get(o) && o.mask == 0xC00 && o.value == 0x400);
    const std::size_t n0 = r.rec.events.size();
    mavlink_msg_output_set_pack(255, 190, &m, 0x1, 0x1, 7, 1);   // gửi hệ thống khác: bỏ qua
    r.receive(m);
    CHECK_EQ(r.rec.events.size(), n0);

    // SERIAL_CONTROL tới máy thu GNSS (không phải REPLY) -> kGnssTxRequest; REPLY bị bỏ qua
    const std::uint8_t data[70] = {'O', 'K'};
    mavlink_msg_serial_control_pack(255, 190, &m, SERIAL_CONTROL_DEV_GPS1, SERIAL_CONTROL_FLAG_RESPOND, 0, 9600, 2, data);
    r.receive(m);
    bu::GnssTxHeader req{};
    e = r.last(bu::kGnssTxRequest);
    CHECK(e != nullptr && e->get(req) && req.baudrate == 9600 && e->buffer.size() == 2 && e->buffer.data()[0] == 'O');
    const std::size_t n1 = r.rec.events.size();
    mavlink_msg_serial_control_pack(255, 190, &m, SERIAL_CONTROL_DEV_GPS1, SERIAL_CONTROL_FLAG_REPLY, 0, 0, 2, data);
    r.receive(m);
    CHECK_EQ(r.rec.events.size(), n1);

    // COMMAND_LONG: DO_SET_RELAY / COMPONENT_ARM_DISARM / PREFLIGHT_STORAGE -> COMMAND_ACK
    r.sent();
    auto ack_of = [&](std::uint16_t cmd) {
        for (const auto& a : r.sent(MAVLINK_MSG_ID_COMMAND_ACK)) {
            mavlink_command_ack_t k;
            mavlink_msg_command_ack_decode(&a, &k);
            if (k.command == cmd) return static_cast<int>(k.result);
        }
        return -1;
    };
    mavlink_msg_command_long_pack(255, 190, &m, 1, 1, MAV_CMD_DO_SET_RELAY, 0, 5, 1, 0, 0, 0, 0, 0);
    r.receive(m);
    CHECK_EQ(ack_of(MAV_CMD_DO_SET_RELAY), static_cast<int>(MAV_RESULT_ACCEPTED));
    e = r.last(bu::kOutputSetRequest);
    CHECK(e != nullptr && e->get(o) && o.mask == 0x20 && o.value == 0x20);
    mavlink_msg_command_long_pack(255, 190, &m, 1, 1, MAV_CMD_DO_SET_RELAY, 0, 40, 1, 0, 0, 0, 0, 0);
    r.receive(m);
    CHECK_EQ(ack_of(MAV_CMD_DO_SET_RELAY), static_cast<int>(MAV_RESULT_DENIED));
    mavlink_msg_command_long_pack(255, 190, &m, 1, 1, MAV_CMD_COMPONENT_ARM_DISARM, 0, 0, 0, 0, 0, 0, 0, 0);
    r.receive(m);
    CHECK_EQ(ack_of(MAV_CMD_COMPONENT_ARM_DISARM), static_cast<int>(MAV_RESULT_ACCEPTED));
    bu::OutputArmRequest ar{};
    e = r.last(bu::kOutputArmRequest);
    CHECK(e != nullptr && e->get(ar) && ar.arm == 0);
    mavlink_msg_command_long_pack(255, 190, &m, 1, 1, MAV_CMD_PREFLIGHT_STORAGE, 0, 2, 0, 0, 0, 0, 0, 0);
    r.receive(m);
    CHECK_EQ(ack_of(MAV_CMD_PREFLIGHT_STORAGE), static_cast<int>(MAV_RESULT_ACCEPTED));   // về mặc định

    // HEARTBEAT của giao diện (bản tin của giao thức, đóng gói bằng mavgen)
    mavlink_msg_heartbeat_pack(255, 190, &m, 6, 8, 0, 0, 4);
    r.receive(m);
    CHECK(r.mav.gcs_connected());
    const std::uint32_t rejected = r.mav.frames_rejected();
    frame[5] = 186;   // msgid không thuộc dialect: không kiểm được CRC -> bỏ
    r.mav.on_rx(frame, flen);
    CHECK(r.mav.frames_rejected() > rejected);
}
