// Sản phẩm "hw_bringup": firmware chạy trên CPU để bring-up phần cứng.
//  - 12 cổng serial RS232/485: cổng kGcsPort nối phần mềm giao diện qua MAVLink, cổng kGnssPort nối
//    máy thu GNSS (không có dữ liệu trong 5 s đầu -> chuyển sang kiểm tra loopback), 10 cổng còn lại
//    kiểm tra loopback liên tục.
//  - 20 DI / 20 DO, 2 IMU giao tiếp SDLC/HDLC.
//  - Lên giao diện: trạng thái loopback, trạng thái input, dữ liệu IMU, dữ liệu GNSS, sự kiện.
//    Từ giao diện: đặt output, lệnh cấu hình gửi tới máy thu GNSS, tham số.
#include <cstdio>

#include "app/product.hpp"
#include "bringup_config.hpp"
#include "comm/cli_protocol.hpp"
#include "can_bringup/can_bringup.hpp"
#include "imu_bringup/imu_bringup.hpp"
#include "io_bringup/io_bringup.hpp"
#include "mavlink/mavlink_protocol.hpp"
#include "mavlink_dialect.hpp"
#include "gnss_bringup/gnss_bringup.hpp"
#include "serial_bringup/serial_bringup.hpp"
#include "device/digital_io.hpp"
#include "device/hdlc_imu.hpp"
#include "messaging/topic.hpp"
#include "services/can_loopback.hpp"
#include "services/digital_outputs.hpp"
#include "services/sensor_scheduler.hpp"
#include "messaging/buffer_allocators.hpp"
#include "services/logger.hpp"
#include "services/serial_port_bank.hpp"
#include "services/serial_stream_port.hpp"

#if EP_HAS_NET
#include "comm/net_streams.hpp"
#include "comm/web_stream.hpp"
#include "web_assets.hpp"
#endif

namespace product {

namespace {
constexpr const char* kTag = "bringup";

// Ưu tiên task (0 thấp .. 15 cao): đọc IMU cao nhất (không để tràn FIFO HDLC), cổng GNSS (stream)
// và kênh giao diện trên nghiệp vụ; các cổng loopback và console thấp hơn; LED thấp nhất.
constexpr osal::Priority kImuPriority      = osal::Priority::High;      // 12
constexpr osal::Priority kGnssPortPriority = osal::Priority{10};
constexpr osal::Priority kGcsLinkPriority  = osal::Priority{9};
constexpr osal::Priority kAppPriority      = osal::Priority::Normal;    // 8
constexpr osal::Priority kLoopPriority     = osal::Priority{5};
constexpr osal::Priority kCanPriority      = osal::Priority{6};   // thử CAN0 qua thiết bị loopback
constexpr osal::Priority kConsolePriority  = osal::Priority::Low;       // 4

// Thiết bị/dịch vụ của sản phẩm – cấp phát tĩnh.
svc::SerialPortBank g_ports;
device::GpioInputBank g_inputs;
device::GpioOutputBank g_outputs;
svc::DigitalOutputs g_do{"do", g_outputs, {hw::kOutputCommandTimeoutMs, nullptr}};   // DO = Output loại Actuator
device::HdlcImu g_imu[hw::kImuCount];                     // driver (không thread)
msg::Topic<device::ImuSample> g_imu_topic[hw::kImuCount];   // mẫu mới nhất: nhóm lấy mẫu -> ImuBringup
// GNSS = một cảm biến của framework: cổng Stream của dãy cổng -> SerialStreamPort (IUart + tap thô)
// -> StreamSensorTask<NmeaFixParser> (nhóm SensorScheduler riêng, thread "gnss") -> Topic<GnssFix>.
svc::SerialStreamPort g_gnss_port{g_ports, static_cast<std::size_t>(hw::kGnssPort < 0 ? 0 : hw::kGnssPort)};
device::NmeaFixParser g_nmea;
svc::CanLoopback g_can;   // CAN0 + thiết bị loopback ngoài (thread "can")
msg::Topic<device::GnssFix> g_gnss_topic;

// Cổng phần mềm giao diện thực dùng (hw::kGcsPort, hoặc tự chọn theo board).
int g_gcs_port = hw::kGcsPort;

void choose_gcs_port(hal::IBoard& board) {
    std::size_t ch = 0;
    if (hw::kGcsPort == hw::kGcsPortAuto) {
        g_gcs_port = -1;
        for (std::size_t i = 0; i < hw::kSerialCount && i < board.serial_count(); ++i) {
            if (static_cast<int>(i) == hw::kGnssPort || board.serial(i) == nullptr || board.serial_mux(i, ch) != nullptr) continue;
            g_gcs_port = static_cast<int>(i);   // cổng đầu tiên có UART riêng
            break;
        }
        if (g_gcs_port < 0 && board.serial_count() == 0) g_gcs_port = 0;   // board không có cổng nào: báo lỗi như cũ
    }
    if (g_gcs_port < 0) {
        LOGE(kTag, "no serial port with its own UART for the GUI link (set EP_BRINGUP_GCS_PORT)");
        return;
    }
    if (board.serial_mux(static_cast<std::size_t>(g_gcs_port), ch) != nullptr) {
        LOGE(kTag, "GUI port %d is behind the serial mux (shared UART): MAVLink goes to whatever channel is selected"
                   " – set EP_BRINGUP_GCS_PORT to the board's own GUI UART", g_gcs_port);
    }
    LOGI(kTag, "GUI link (MAVLink) on serial port %d%s", g_gcs_port, hw::kGcsPort == hw::kGcsPortAuto ? " (auto)" : "");
}

core::Status setup_serial(hal::IBoard& board) {
    static char names[hw::kSerialCount][8];
    if (board.serial_count() < hw::kSerialCount) {
        LOGW(kTag, "board has %u serial ports, %u expected (missing ports report OPEN-ERR)",
             static_cast<unsigned>(board.serial_count()), static_cast<unsigned>(hw::kSerialCount));
    }
    for (std::size_t i = 0; i < hw::kSerialCount; ++i) {
        std::snprintf(names[i], sizeof(names[i]), "ser%u", static_cast<unsigned>(i));
        svc::SerialPortBank::PortConfig pc;
        pc.uart               = board.serial(i);
        std::size_t channel   = 0;
        pc.mux                = board.serial_mux(i, channel);   // cổng sau bộ chọn kênh (nhiều cổng chung một UART)
        pc.mux_channel        = static_cast<std::uint8_t>(channel);
        pc.uart_cfg.baudrate  = hw::kLoopbackBaudrate;
        pc.peer               = hw::kLoopbackPeer[i];
        pc.name               = names[i];
        pc.mode = static_cast<int>(i) == g_gcs_port       ? svc::SerialMode::External
                  : static_cast<int>(i) == hw::kGnssPort ? svc::SerialMode::Stream
                                                         : svc::SerialMode::Loopback;
        pc.priority    = static_cast<int>(i) == hw::kGnssPort ? kGnssPortPriority : kLoopPriority;
        pc.stack_bytes = 2048;   // stack_mem = nullptr -> vùng stack tĩnh lúc khởi động
        const core::Status st = g_ports.add(pc);
        if (!core::is_ok(st)) return st;
    }
    return core::Status::Ok;
}

void setup_io(hal::IBoard& board) {
    for (std::size_t i = 0; i < hw::kInputCount && i < board.digital_input_count(); ++i) g_inputs.add(board.digital_input(i));
    for (std::size_t i = 0; i < hw::kOutputCount && i < board.digital_output_count(); ++i) g_outputs.add(board.digital_output(i));
    g_inputs.set_invert_mask(hw::kInputInvertMask);
    if (g_inputs.count() < hw::kInputCount || g_outputs.count() < hw::kOutputCount) {
        LOGW(kTag, "board has %u DI / %u DO, %u / %u expected", static_cast<unsigned>(g_inputs.count()),
             static_cast<unsigned>(g_outputs.count()), static_cast<unsigned>(hw::kInputCount),
             static_cast<unsigned>(hw::kOutputCount));
    }
}

// IMU: driver không thread (device::HdlcImu) + mỗi IMU một nhóm SensorScheduler chế độ Blocking (thread riêng,
// priority cao, đọc khung liên tục) -> msg::Topic<ImuSample>. Nghiệp vụ (ImuBringup) chỉ đọc topic.
// Sức khỏe từng IMU: "sys sensors"; lỗi liên tiếp -> svc::evt::kSensorFault / kSensorRecovered.
core::Status setup_imu(app::ProductSetup& s) {
    using ImuTask = svc::BlockingSensorTask<device::IImu, device::ImuSample, &device::IImu::read>;
    static_assert(hw::kImuCount == 2, "add one ImuTask entry per IMU");
    static ImuTask tasks[hw::kImuCount] = {
        ImuTask{"imu0", g_imu[0], g_imu_topic[0], hw::kImuReadTimeoutMs},
        ImuTask{"imu1", g_imu[1], g_imu_topic[1], hw::kImuReadTimeoutMs},
    };
    static svc::SensorScheduler groups[hw::kImuCount];
    for (std::size_t i = 0; i < hw::kImuCount; ++i) {
        device::HdlcImu::Config c;
        c.format       = hw::kImuFormat[i];
        c.port         = hw::imu_port_config(i);
        c.software_fcs = hw::kImuSoftwareFcs;
        if (!core::is_ok(g_imu[i].init(s.board.hdlc(i), c))) {
            LOGW(kTag, "IMU%u: no SDLC/HDLC port %u on this board", static_cast<unsigned>(i), static_cast<unsigned>(i));
        } else if (!core::is_ok(g_imu[i].open())) {
            LOGW(kTag, "IMU%u: SDLC/HDLC port open failed: %s", static_cast<unsigned>(i), core::to_string(g_imu[i].status()));
        }
        // Đọc chặn tối đa kImuReadTimeoutMs mỗi lần; cổng hỏng/không có: lỗi -> nhóm nghỉ hết timeout rồi thử lại.
        core::Status st = groups[i].add(&tasks[i]);
        if (core::is_ok(st)) st = s.sensors.add(&groups[i], osal::ThreadConfig{tasks[i].name(), kImuPriority, 3072, nullptr});
        if (!core::is_ok(st)) return st;
    }
    return core::Status::Ok;
}

// Bộ nhớ cho Event::buffer: chỉ pool tĩnh (O(1), không phân mảnh, không heap). Sức chứa tính theo
// header 24 B trên host 64-bit. Xem mức dùng/thất bại bằng "sys buffers".
void setup_buffers() {
    static msg::StaticBlockPool<64, 32> tiny;      // BringupStatus, STATUSTEXT ngắn (loạt thông báo lúc khởi động)
    static msg::StaticBlockPool<128, 64> small;    // ImuSample, STATUSTEXT, lệnh GNSS
    static msg::StaticBlockPool<256, 16> medium;   // bảng loopback 12-16 cổng
    static msg::StaticBlockPool<1024, 16> large;   // gói dữ liệu GNSS (<= 512 B)
    static msg::PoolAllocator pools({&tiny, &small, &medium, &large});
    msg::Buffer::set_default_allocator(&pools);
}

void setup_tasks(app::TaskPlan& t) {
    t.app  = osal::ThreadConfig{"app", kAppPriority, 4096, nullptr};
    t.leds = osal::ThreadConfig{"led", osal::Priority::Low, 1024, nullptr};
}

// GNSS: nhóm cảm biến chặn riêng (thread "gnss", cùng mức ưu tiên với cổng GNSS). Mỗi lần chờ tối đa
// kGnssReadTimeoutMs một fix; 3 lần liên tiếp không có -> kSensorFault ("sys sensors"). Lệnh tới máy thu do
// worker "gnss_tx" của GnssBringup ghi. Không có máy thu: cổng chuyển Loopback, task trả về ngay và nghỉ.
core::Status setup_gnss(app::ProductSetup& s) {
    if (hw::kGnssPort < 0) return core::Status::Ok;
    using GnssTask = svc::StreamSensorTask<device::NmeaFixParser, device::GnssFix>;
    static GnssTask task{"gnss", g_gnss_port, g_nmea, g_gnss_topic, hw::kGnssReadTimeoutMs};
    static svc::SensorScheduler group;
    core::Status st = group.add(&task);
    if (core::is_ok(st)) st = s.sensors.add(&group, osal::ThreadConfig{"gnss", kGnssPortPriority, 2048, nullptr});
    return st;
}

hal::ICan* setup_can(hal::IBoard& board) {
    hal::ICan* can = board.can_count() > 0 ? board.can(0) : nullptr;
    svc::CanLoopback::Config c;
    c.can  = can;
    c.task = osal::ThreadConfig{"can", kCanPriority, 2048, nullptr};
    g_can.init(c);
    return can;
}

core::Status setup_modules(app::ModuleManager& modules, hal::ICan* can0) {
    static app::SerialBringup serial(app::SerialBringup::Config{&g_ports});
    static app::GnssBringup gnss(
        app::GnssBringup::Config{&g_ports, hw::kGnssPort, g_gcs_port, &g_gnss_port, &g_gnss_topic, &g_nmea});
    static app::IoBringup io(&g_inputs, &g_do);
    static const app::ImuBringup::Channel imus[hw::kImuCount] = {{&g_imu[0], &g_imu_topic[0]}, {&g_imu[1], &g_imu_topic[1]}};
    static app::ImuBringup imu(imus, hw::kImuCount);
    static app::CanBringup can(&g_can, can0 != nullptr);

    core::Status st = modules.add(&serial);
    if (core::is_ok(st)) st = modules.add(&gnss);
    if (core::is_ok(st)) st = modules.add(&io);
    if (core::is_ok(st)) st = modules.add(&imu);
    if (core::is_ok(st)) st = modules.add(&can);
    return st;
}

#if EP_HAS_NET
// Kênh MAVLink thứ hai qua UDP: phần mềm giao diện kết nối qua mạng (QGroundControl: UDP link tới
// <ip>:kGcsUdpPort). Mỗi kênh một instance giao thức; telemetry được gửi trên mọi kênh.
// Giao diện web: http://<ip>:kWebPort/ (trang nhúng trong firmware, web_assets.cpp) + WebSocket /mavlink chở
// MAVLink v1 như cổng serial -> trình duyệt dùng đúng các bản tin của dialect bring-up.
core::Status setup_network_link(app::ProductSetup& s) {
    if (hw::kGcsUdpPort != 0) {
        static comm::UdpStream udp;
        const core::Status st = udp.open(hw::kGcsUdpPort);
        if (core::is_ok(st)) {
            static mavlink::MavlinkV1Protocol udp_mavlink(mavlink_map());
            LOGI(kTag, "GUI link also on UDP port %u", static_cast<unsigned>(hw::kGcsUdpPort));
            const core::Status ast =
                s.links.add_channel("gcs_udp", &udp, {&udp_mavlink}, comm::proto::kMavlink, kGcsLinkPriority, 4096);
            if (!core::is_ok(ast)) return ast;
        } else {   // không chặn bring-up: cổng serial vẫn dùng được
            LOGW(kTag, "UDP %u unavailable (%s): GUI over UDP disabled", static_cast<unsigned>(hw::kGcsUdpPort),
                 core::to_string(st));
        }
    }
    if (hw::kWebPort != 0) {
        static comm::WebServerStream web;
        comm::WebServerStream::Config wc;
        wc.port        = hw::kWebPort;
        wc.ws_path     = "/mavlink";
        wc.assets      = bringup_web::kAssets;
        wc.asset_count = bringup_web::kAssetCount;
        const core::Status st = web.open(wc);
        if (!core::is_ok(st)) {
            LOGW(kTag, "web port %u unavailable (%s): web GUI disabled", static_cast<unsigned>(hw::kWebPort),
                 core::to_string(st));
            return core::Status::Ok;
        }
        static mavlink::MavlinkV1Protocol web_mavlink(mavlink_map());
        LOGI(kTag, "web GUI on http port %u", static_cast<unsigned>(hw::kWebPort));
        return s.links.add_channel("web", &web, {&web_mavlink}, comm::proto::kMavlink, kGcsLinkPriority, 6144);
    }
    return core::Status::Ok;
}
#else
core::Status setup_network_link(app::ProductSetup&) { return core::Status::Ok; }
#endif

core::Status setup_links(app::ProductSetup& s) {
    // Console (stdin/stdout hoặc UART debug): CLI để chẩn đoán tại chỗ.
    static comm::CliProtocol console_cli;
    core::Status st =
        s.links.add_channel("console", &s.console, {&console_cli}, comm::proto::kCli, kConsolePriority, 4096);
    if (!core::is_ok(st)) return st;

    // Cổng phần mềm giao diện: MAVLink (mặc định); CLI/auto chọn được bằng "link set gcs ...".
    static comm::UartStream gcs;
    hal::IUart* uart = s.board.serial(static_cast<std::size_t>(g_gcs_port));
    if (uart == nullptr) {
        LOGE(kTag, "no serial port %d for the GUI link", g_gcs_port);
        return core::Status::Ok;
    }
    hal::UartConfig ucfg;
    ucfg.baudrate = hw::kGcsBaudrate;
    st = uart->open(ucfg);
    if (!core::is_ok(st)) LOGE(kTag, "GUI port %d open failed: %s", g_gcs_port, core::to_string(st));
    gcs.attach(uart);

    static mavlink::MavlinkV1Protocol gcs_mavlink(mavlink_map());
    static comm::CliProtocol gcs_cli(true);
    st = s.links.add_channel("gcs", &gcs, {&gcs_mavlink, &gcs_cli}, comm::proto::kMavlink, kGcsLinkPriority, 4096);
    if (!core::is_ok(st)) return st;
    return setup_network_link(s);
}

}  // namespace

const char* name() { return "hw_bringup"; }

core::Status setup(app::ProductSetup& s) {
    setup_buffers();
    setup_tasks(s.tasks);
    choose_gcs_port(s.board);
    core::Status st = setup_serial(s.board);
    if (!core::is_ok(st)) return st;
    setup_io(s.board);
    st = s.outputs.add(&g_do);   // framework: an toàn lúc khởi động/tắt, giám sát, failsafe
    if (!core::is_ok(st)) return st;
    st = setup_gnss(s);
    if (!core::is_ok(st)) return st;
    st = setup_imu(s);
    if (!core::is_ok(st)) return st;
    st = setup_modules(s.modules, setup_can(s.board));
    return core::is_ok(st) ? setup_links(s) : st;
}

}  // namespace product
