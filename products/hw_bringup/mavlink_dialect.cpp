#include "mavlink_dialect.hpp"

#include <cmath>
#include <cstring>

#include "bringup/mavlink.h"   // mã mavgen sinh (MAVLink v1): mavlink_<msg>_t, decode, MAVLINK_MSG_ID_*, enum
#include "bringup_events.hpp"
#include "mavlink/mavgen.hpp"
#include "services/can_loopback.hpp"

namespace product {

namespace bu = app::bringup;

// Enum trong XML (BRINGUP_CAN_*) phải khớp enum của framework mà dialect gửi thẳng giá trị
static_assert(BRINGUP_CAN_RESULT_TX_ERROR == static_cast<int>(svc::CanResult::TxError) &&
                  BRINGUP_CAN_RESULT_BUS_OFF == static_cast<int>(svc::CanResult::BusOff) &&
                  BRINGUP_CAN_RESULT_PASS == static_cast<int>(svc::CanResult::Pass),
              "BRINGUP_CAN_RESULT (bringup.xml) lệch svc::CanResult");
static_assert(BRINGUP_CAN_BUS_STATE_STOPPED == static_cast<int>(hal::CanBusState::Stopped) &&
                  BRINGUP_CAN_BUS_STATE_BUS_OFF == static_cast<int>(hal::CanBusState::BusOff) &&
                  BRINGUP_CAN_BUS_STATE_ERROR_PASSIVE == static_cast<int>(hal::CanBusState::Passive),
              "BRINGUP_CAN_BUS_STATE (bringup.xml) lệch hal::CanBusState");

namespace {
// GGA quality -> GPS_FIX_TYPE của MAVLink
std::uint8_t gps_fix_type(const device::GnssFix& f) {
    if (!(f.flags & device::GnssFix::kPositionValid)) return GPS_FIX_TYPE_NO_FIX;
    switch (f.quality) {
        case 2: return GPS_FIX_TYPE_DGPS;
        case 4: return GPS_FIX_TYPE_RTK_FIXED;
        case 5: return GPS_FIX_TYPE_RTK_FLOAT;
        case 6: return GPS_FIX_TYPE_2D_FIX;   // ước lượng (dead reckoning)
        default: return (f.flags & device::GnssFix::kAltitudeValid) ? GPS_FIX_TYPE_3D_FIX : GPS_FIX_TYPE_2D_FIX;
    }
}

template <typename T, std::size_t N>
constexpr std::size_t countof(const T (&)[N]) { return N; }
}  // namespace

void BringupDialect::on_event(const msg::Event& e, mavlink::Sender& tx) {
    switch (e.id) {
        case bu::kBringupStatus: {
            bu::BringupStatus s{};
            if (!bu::get_record(e, s)) return;
            mavlink_bringup_status_t m{};
            m.time_boot_ms  = s.uptime_ms;
            m.gnss_rx_bytes = s.gnss_rx_bytes;
            m.gnss_tx_bytes = s.gnss_tx_bytes;
            m.gnss_baudrate = s.gnss_baudrate;
            m.gnss_state    = static_cast<std::uint8_t>(s.gnss_state);
            m.gcs_port      = s.gcs_port;
            m.gnss_port     = s.gnss_port;
            m.serial_count  = s.serial_count;
            EP_MAVGEN_SEND(tx, BRINGUP_STATUS, m);
            return;
        }
        case bu::kLoopbackStatus: {
            bu::LoopbackHeader h{};
            if (!e.get(h) || e.buffer.size() != h.count * sizeof(bu::PortResult)) return;
            mavlink_serial_loopback_status_t m{};
            const std::size_t cap = countof(m.role);   // bản tin chứa tối đa 12 cổng
            const std::size_t n   = h.count < cap ? h.count : cap;
            for (std::size_t i = 0; i < n; ++i) {
                bu::PortResult r{};
                std::memcpy(&r, e.buffer.data() + i * sizeof(r), sizeof(r));
                m.pass_count[i] = r.pass;
                m.fail_count[i] = r.fail;
                m.role[i]       = r.role;
                m.result[i]     = r.result;
            }
            const auto mask = static_cast<std::uint16_t>((1u << n) - 1u);
            m.ok_mask     = static_cast<std::uint16_t>(h.ok_mask & mask);
            m.tested_mask = static_cast<std::uint16_t>(h.tested_mask & mask);
            m.port_count  = static_cast<std::uint8_t>(n);
            EP_MAVGEN_SEND(tx, SERIAL_LOOPBACK_STATUS, m);
            return;
        }
        case bu::kIoStatus: {
            bu::IoStatus s{};
            if (!e.get(s)) return;
            mavlink_io_status_t m{};
            m.time_boot_ms = s.time_ms;
            m.input_mask   = s.inputs;
            m.output_mask  = s.outputs;
            m.input_count  = s.input_count;
            m.output_count = s.output_count;
            m.output_state = s.output_state;
            EP_MAVGEN_SEND(tx, IO_STATUS, m);
            return;
        }
        case bu::kImuSample: {
            bu::ImuSample s{};
            if (!bu::get_record(e, s)) return;
            mavlink_imu_data_t m{};
            m.time_boot_ms = s.time_ms;
            m.frame_count  = s.frames;
            m.error_count  = s.errors;
            std::memcpy(m.gyro, s.gyro, sizeof(m.gyro));
            std::memcpy(m.accel, s.accel, sizeof(m.accel));
            m.temperature = s.temperature;
            m.status      = s.status;
            m.rate_hz     = s.rate_hz;
            m.imu_id      = s.imu;
            m.imu_type    = s.type;
            m.flags       = s.flags;
            m.raw_len     = s.raw_len;
            std::memcpy(m.raw, s.raw, sizeof(m.raw));
            EP_MAVGEN_SEND(tx, IMU_DATA, m);
            return;
        }
        case bu::kGnssRxData: {   // dữ liệu máy thu -> SERIAL_CONTROL trả lời (chuẩn MAVLink cho "serial passthrough")
            const std::uint8_t* p = e.buffer.data();
            mavlink_serial_control_t m{};
            const std::size_t cap = sizeof(m.data);   // 70 byte mỗi bản tin
            for (std::size_t off = 0, n = e.buffer.size(); off < n; off += cap) {
                m        = mavlink_serial_control_t{};
                m.device = SERIAL_CONTROL_DEV_GPS1;
                m.flags  = SERIAL_CONTROL_FLAG_REPLY;
                m.count  = static_cast<std::uint8_t>(n - off < cap ? n - off : cap);
                std::memcpy(m.data, p + off, m.count);
                EP_MAVGEN_SEND(tx, SERIAL_CONTROL, m);
            }
            return;
        }
        case bu::kGnssFix: {   // NMEA đã giải mã -> bản tin riêng (đủ ngày/giờ UTC) + GPS_RAW_INT chuẩn
            device::GnssFix f{};
            if (!bu::get_record(e, f)) return;
            mavlink_gnss_fix_t m{};
            m.time_unix_usec = f.unix_time_us();
            m.time_utc_ms    = f.time_ms;
            m.lat            = f.lat_e7;
            m.lon            = f.lon_e7;
            m.alt            = f.alt_mm;
            m.year           = f.year;
            m.month          = f.month;
            m.day            = f.day;
            m.hdop           = f.hdop_x100;
            m.speed          = f.speed_cms;
            m.course         = f.cog_cdeg;
            m.fix_quality    = f.quality;
            m.satellites     = f.satellites;
            m.flags          = f.flags;
            EP_MAVGEN_SEND(tx, GNSS_FIX, m);

            mavlink_gps_raw_int_t g{};
            g.time_usec          = m.time_unix_usec;
            g.lat                = f.lat_e7;
            g.lon                = f.lon_e7;
            g.alt                = f.alt_mm;
            g.eph                = f.hdop_x100;
            g.epv                = UINT16_MAX;
            g.vel                = f.speed_cms;
            g.cog                = f.cog_cdeg;
            g.satellites_visible = f.satellites;
            g.fix_type           = gps_fix_type(f);
            EP_MAVGEN_SEND(tx, GPS_RAW_INT, g);
            return;
        }
        case bu::kCanStatus: {
            bu::CanStatus s{};
            if (!bu::get_record(e, s)) return;
            mavlink_can_loopback_status_t m{};
            m.time_boot_ms   = s.time_ms;
            m.pass_count     = s.pass;
            m.fail_count     = s.fail;
            m.tx_frames      = s.tx_frames;
            m.rx_frames      = s.rx_frames;
            m.foreign_frames = s.foreign;
            m.bitrate        = s.bitrate;
            m.tx_id          = s.tx_id;
            m.last_rx_id     = s.last_rx_id;
            m.latency_ms     = s.latency_ms;
            m.result         = s.result;
            m.bus_state      = s.bus_state;
            m.tx_error_count = s.tx_errors;
            m.rx_error_count = s.rx_errors;
            m.flags          = static_cast<std::uint8_t>((s.enabled ? BRINGUP_CAN_FLAGS_ENABLED : 0) |
                                                         (s.present ? BRINGUP_CAN_FLAGS_PRESENT : 0));
            EP_MAVGEN_SEND(tx, CAN_LOOPBACK_STATUS, m);
            return;
        }
        default: return;   // STATUSTEXT: bảng status_texts của Map (giao thức gửi)
    }
}

void BringupDialect::on_message(const mavlink::Frame& f, comm::Services& s, mavlink::Sender& tx) {
    mavlink_message_t m;
    mavlink::mavgen::to_message(f, m);
    if (f.msgid == MAVLINK_MSG_ID_OUTPUT_SET) {
        mavlink_output_set_t o;
        mavlink_msg_output_set_decode(&m, &o);
        if ((o.target_system != 0 && o.target_system != tx.system_id()) ||
            (o.target_component != 0 && o.target_component != tx.component_id())) {
            return;
        }
        s.bus.publish(msg::Event::make(bu::kOutputSetRequest, bu::OutputSetRequest{o.mask, o.value}));
        return;
    }
    if (f.msgid == MAVLINK_MSG_ID_SERIAL_CONTROL) {
        mavlink_serial_control_t sc;
        mavlink_msg_serial_control_decode(&m, &sc);
        if (sc.device != SERIAL_CONTROL_DEV_GPS1 || (sc.flags & SERIAL_CONTROL_FLAG_REPLY)) return;
        const std::size_t count = sc.count < sizeof(sc.data) ? sc.count : sizeof(sc.data);
        if (count == 0 && sc.baudrate == 0) return;
        msg::Buffer data;
        if (count > 0) {
            data = msg::Buffer::copy_of(sc.data, count);
            if (!data) return;   // hết pool buffer: bỏ lệnh (GUI không nhận được phản hồi -> gửi lại)
        }
        s.bus.publish(msg::Event::make(bu::kGnssTxRequest, bu::GnssTxHeader{sc.baudrate}, std::move(data)));
    }
}

namespace {
BringupDialect g_dialect;

// Bảng message của dialect ĐÚNG như mavgen sinh (độ dài + CRC_EXTRA cho mọi msgid; 0 = không có).
const std::uint8_t kLengths[256] = MAVLINK_MESSAGE_LENGTHS;
const std::uint8_t kCrcs[256]    = MAVLINK_MESSAGE_CRCS;
const mavlink::MessageSet kMessages{kLengths, kCrcs};

std::uint8_t set_relay(comm::Services& s, const float (&p)[7]) {   // param1 = kênh output, param2 = 0/1
    const long ch = std::lround(p[0]);
    if (ch < 0 || ch > 31) return MAV_RESULT_DENIED;
    const std::uint32_t bit = 1u << ch;
    s.bus.publish(msg::Event::make(bu::kOutputSetRequest, bu::OutputSetRequest{bit, p[1] >= 0.5f ? bit : 0u}));
    return MAV_RESULT_ACCEPTED;
}

std::uint8_t arm_disarm(comm::Services& s, const float (&p)[7]) {   // param1 = 1 arm / 0 disarm nhóm DO
    s.bus.publish(msg::Event::make(bu::kOutputArmRequest, bu::OutputArmRequest{p[0] >= 0.5f ? std::uint8_t{1} : std::uint8_t{0}}));
    return MAV_RESULT_ACCEPTED;
}

std::uint8_t storage(comm::Services& s, const float (&p)[7]) {   // param1: 0 đọc NV, 1 lưu NV, 2 mặc định
    const long action = std::lround(p[0]);
    core::Status st   = core::Status::InvalidArg;
    if (action == 0) st = s.params.load();
    if (action == 1) st = s.params.save();
    if (action == 2) st = s.params.reset_defaults();
    if (st == core::Status::InvalidArg) return MAV_RESULT_DENIED;
    return core::is_ok(st) ? MAV_RESULT_ACCEPTED : MAV_RESULT_FAILED;
}

bool status_text(const msg::Event& e, std::uint8_t& severity, char* text, std::size_t size) {
    bu::StatusHeader h{};
    if (!e.get(h)) return false;
    severity            = static_cast<std::uint8_t>(h.severity);
    const std::size_t n = e.buffer.size() < size - 1 ? e.buffer.size() : size - 1;
    std::memcpy(text, e.buffer.data(), n);
    text[n] = '\0';
    return true;
}

const mavlink::Command kCommands[] = {
    {MAV_CMD_DO_SET_RELAY, &set_relay},
    {MAV_CMD_COMPONENT_ARM_DISARM, &arm_disarm},
    {MAV_CMD_PREFLIGHT_STORAGE, &storage},
};
const mavlink::StatusText kStatusTexts[] = {{bu::kStatusText, &status_text}};

const mavlink::Map kMap{
    1,      // system_id
    1,      // component_id (MAV_COMP_ID_AUTOPILOT1: GUI coi là thiết bị chính)
    mavlink::mav::kTypeOnboardController,
    1000,   // heartbeat_ms
    nullptr, 0,                                     // telemetry NAMED_VALUE_FLOAT: không dùng
    kStatusTexts, mavlink::count_of(kStatusTexts),
    nullptr, 0,                                     // system_status cố định ACTIVE
    kCommands, mavlink::count_of(kCommands),
    &kMessages,
    &g_dialect,
};
}  // namespace

const mavlink::Map& mavlink_map() { return kMap; }

}  // namespace product
