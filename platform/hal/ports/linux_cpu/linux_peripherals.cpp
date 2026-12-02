#include "linux_peripherals.hpp"

#include "linux/gpio_uapi.hpp"

#include <fcntl.h>
#include <linux/can.h>
#include <linux/can/error.h>
#include <linux/can/raw.h>
#include <linux/if.h>   // struct ifreq (không dùng <net/if.h>: trùng tiền tố lớp net/ với luật phân lớp)
#include <linux/if_packet.h>
#include <linux/sockios.h>
#include <linux/serial.h>
#include <linux/synclink.h>
#include <linux/tty.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#ifndef ETH_P_ALL
#define ETH_P_ALL 0x0003
#endif

namespace hal::linux_cpu {

using core::Status;

namespace {

void warn(const char* what, const std::string& dev) {
    std::fprintf(stderr, "[HAL] %s %s: %s\n", what, dev.c_str(), std::strerror(errno));
}

bool split(const std::string& spec, std::string& head, std::string& tail) {
    const std::size_t c = spec.find(':');
    if (c == std::string::npos) return false;
    head = spec.substr(0, c);
    tail = spec.substr(c + 1);
    return true;
}

speed_t to_speed(std::uint32_t baud) {
    switch (baud) {
        case 1200: return B1200;     case 2400: return B2400;     case 4800: return B4800;
        case 9600: return B9600;     case 19200: return B19200;   case 38400: return B38400;
        case 57600: return B57600;   case 115200: return B115200; case 230400: return B230400;
        case 460800: return B460800; case 500000: return B500000; case 576000: return B576000;
        case 921600: return B921600; case 1000000: return B1000000; case 1500000: return B1500000;
        case 2000000: return B2000000; case 3000000: return B3000000; case 4000000: return B4000000;
        default: return 0;
    }
}

// Chờ fd sẵn sàng (events) tối đa timeout_ms. true nếu sẵn sàng.
bool wait_fd(int fd, short events, std::uint32_t timeout_ms) {
    pollfd p{fd, events, 0};
    const int wait = timeout_ms > 60000u ? 60000 : static_cast<int>(timeout_ms);
    for (;;) {
        const int r = ::poll(&p, 1, wait);
        if (r < 0 && errno == EINTR) continue;
        return r > 0 && (p.revents & events);
    }
}

}  // namespace

// ============================================================ LinuxSerial
LinuxSerial::LinuxSerial(std::string spec) : spec_(std::move(spec)) {
    path_ = spec_;
    std::string head, tail;
    if (split(spec_, head, tail)) {
        path_       = head;
        rs485_      = tail.rfind("rs485", 0) == 0;
        rs485_echo_ = tail == "rs485-echo";
    }
}

Status LinuxSerial::open(const UartConfig& cfg) {
    close();
    const speed_t sp = to_speed(cfg.baudrate);
    if (sp == 0) return Status::InvalidArg;
    const int fd = ::open(path_.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        warn("open", path_);
        return Status::NotFound;
    }
    termios t{};
    if (::tcgetattr(fd, &t) != 0) {
        warn("tcgetattr", path_);
        ::close(fd);
        return Status::Error;
    }
    ::cfmakeraw(&t);
    t.c_cflag |= CLOCAL | CREAD;
    t.c_cflag &= ~(CSIZE | PARENB | PARODD | CSTOPB | CRTSCTS);
    t.c_cflag |= cfg.data_bits == 7 ? CS7 : CS8;
    if (cfg.parity != UartConfig::Parity::None) t.c_cflag |= PARENB | (cfg.parity == UartConfig::Parity::Odd ? PARODD : 0);
    if (cfg.stop_bits == 2) t.c_cflag |= CSTOPB;
    t.c_cc[VMIN]  = 0;
    t.c_cc[VTIME] = 0;
    ::cfsetispeed(&t, sp);
    ::cfsetospeed(&t, sp);
    if (::tcsetattr(fd, TCSANOW, &t) != 0) {
        warn("tcsetattr", path_);
        ::close(fd);
        return Status::Error;
    }
    if (rs485_) {
        serial_rs485 rs{};
        rs.flags = SER_RS485_ENABLED | SER_RS485_RTS_ON_SEND | (rs485_echo_ ? SER_RS485_RX_DURING_TX : 0);
        if (::ioctl(fd, TIOCSRS485, &rs) != 0) warn("TIOCSRS485 (driver không hỗ trợ RS485?)", path_);
    }
    ::tcflush(fd, TCIOFLUSH);
    fd_ = fd;
    return Status::Ok;
}

void LinuxSerial::close() {
    const int fd = fd_.exchange(-1);
    if (fd >= 0) ::close(fd);
}

std::size_t LinuxSerial::write(const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
    const int fd = fd_.load();
    if (fd < 0) return 0;
    std::size_t done = 0;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    while (done < len) {
        const ssize_t n = ::write(fd, data + done, len - done);
        if (n > 0) {
            done += static_cast<std::size_t>(n);
            continue;
        }
        if (n < 0 && errno != EAGAIN && errno != EINTR) break;
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        if (left.count() <= 0 || !wait_fd(fd, POLLOUT, static_cast<std::uint32_t>(left.count()))) break;
    }
    return done;
}

std::size_t LinuxSerial::read(std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
    const int fd = fd_.load();
    if (fd < 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(timeout_ms));
        return 0;
    }
    ssize_t n = ::read(fd, data, len);
    if (n <= 0 && timeout_ms > 0 && wait_fd(fd, POLLIN, timeout_ms)) n = ::read(fd, data, len);
    return n > 0 ? static_cast<std::size_t>(n) : 0;
}

// ============================================================== LinuxGpio
LinuxGpio::LinuxGpio(std::string spec, bool output) : spec_(std::move(spec)), output_(output) {}

LinuxGpio::~LinuxGpio() {
    if (line_fd_ >= 0) ::close(line_fd_);
}

Status LinuxGpio::configure(PinMode mode) {
    if (line_fd_ >= 0) {
        ::close(line_fd_);
        line_fd_ = -1;
    }
    // "gpiochip0:17[:low]"
    std::string chip, rest, line, opt;
    if (!split(spec_, chip, rest)) return Status::InvalidArg;
    if (!split(rest, line, opt)) line = rest;
    const std::string dev = chip.rfind("/dev/", 0) == 0 ? chip : "/dev/" + chip;
    const int chip_fd = ::open(dev.c_str(), O_RDWR | O_CLOEXEC);
    if (chip_fd < 0) {
        warn("open", dev);
        return Status::NotFound;
    }
    host::gpio::LineRequest req;   // uAPI v2 hoặc v1 tùy header/kernel (common/linux/gpio_uapi.hpp)
    req.offset     = static_cast<unsigned>(std::atoi(line.c_str()));
    req.consumer   = "ep_bringup";
    req.output     = mode == PinMode::Output || mode == PinMode::OutputOpenDrain;
    req.initial    = false;   // output tắt ngay khi xin line
    req.open_drain = mode == PinMode::OutputOpenDrain;
    req.active_low = opt == "low";
    req.bias       = mode == PinMode::InputPullUp ? host::gpio::Bias::PullUp
                     : mode == PinMode::InputPullDown ? host::gpio::Bias::PullDown : host::gpio::Bias::None;
    const int fd = host::gpio::request_line(chip_fd, req, abi_);
    ::close(chip_fd);
    if (fd < 0) {
        warn("GPIO line request", spec_);
        return Status::Error;
    }
    line_fd_ = fd;
    output_  = req.output;
    level_   = false;
    return Status::Ok;
}

Status LinuxGpio::write(bool level) {
    if (!output_ || line_fd_ < 0) return Status::NotSupported;
    if (!host::gpio::set_value(line_fd_, abi_, level)) return Status::Error;
    level_ = level;
    return Status::Ok;
}

bool LinuxGpio::read() const {
    if (line_fd_ < 0) return false;
    if (output_) return level_;
    bool level = false;
    return host::gpio::get_value(line_fd_, abi_, level) && level;
}

// ============================================================== LinuxHdlc
Status LinuxHdlc::open_synclink(const std::string& path, const HdlcConfig& cfg) {
    const int fd = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
        warn("open", path);
        return Status::NotFound;
    }
    MGSL_PARAMS p{};
    p.mode = MGSL_MODE_HDLC;
    p.loopback = 0;
    p.flags = cfg.clock == HdlcConfig::Clock::External
                  ? static_cast<unsigned short>(HDLC_FLAG_RXC_RXCPIN | HDLC_FLAG_TXC_TXCPIN)
                  : static_cast<unsigned short>(HDLC_FLAG_RXC_BRG | HDLC_FLAG_TXC_BRG);
    switch (cfg.encoding) {
        case HdlcConfig::Encoding::Nrz:        p.encoding = HDLC_ENCODING_NRZ; break;
        case HdlcConfig::Encoding::Nrzi:       p.encoding = HDLC_ENCODING_NRZI_SPACE; break;
        case HdlcConfig::Encoding::Fm0:        p.encoding = HDLC_ENCODING_BIPHASE_SPACE; break;
        case HdlcConfig::Encoding::Fm1:        p.encoding = HDLC_ENCODING_BIPHASE_MARK; break;
        case HdlcConfig::Encoding::Manchester: p.encoding = HDLC_ENCODING_BIPHASE_LEVEL; break;
    }
    p.clock_speed = cfg.clock == HdlcConfig::Clock::Internal ? cfg.bitrate : 0;
    p.addr_filter = cfg.address ? cfg.address : 0xFF;
    p.crc_type = cfg.crc == HdlcConfig::Crc::None         ? HDLC_CRC_NONE
                 : cfg.crc == HdlcConfig::Crc::Crc16Ccitt ? HDLC_CRC_16_CCITT
                                                          : HDLC_CRC_32_CCITT;
    p.preamble_length = HDLC_PREAMBLE_LENGTH_8BITS;
    p.preamble        = HDLC_PREAMBLE_PATTERN_NONE;
    int ldisc = N_HDLC;
    if (::ioctl(fd, MGSL_IOCSPARAMS, &p) < 0 || ::ioctl(fd, TIOCSETD, &ldisc) < 0 || ::ioctl(fd, MGSL_IOCRXENABLE, 1) < 0) {
        warn("synclink configure", path);
        ::close(fd);
        return Status::Error;
    }
    fd_ = fd;
    return Status::Ok;
}

LinuxHdlc::LinuxHdlc(std::string spec) : spec_(std::move(spec)) {
    if (!split(spec_, kind_, target_)) kind_.clear();   // tách sẵn: open() không cấp phát động
}

Status LinuxHdlc::open(const HdlcConfig& cfg) {
    close();
    const std::string& kind   = kind_;
    const std::string& target = target_;
    if (kind.empty()) return Status::InvalidArg;
    if (kind == "synclink") return open_synclink(target, cfg);
    if (kind == "nhdlc" || kind == "chardev") {
        const int fd = ::open(target.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            warn("open", target);
            return Status::NotFound;
        }
        int ldisc = N_HDLC;
        if (kind == "nhdlc" && ::ioctl(fd, TIOCSETD, &ldisc) < 0) {
            warn("TIOCSETD N_HDLC", target);
            ::close(fd);
            return Status::Error;
        }
        fd_ = fd;
        return Status::Ok;
    }
    if (kind == "packet") {
        const int fd = ::socket(AF_PACKET, SOCK_DGRAM | SOCK_CLOEXEC, htons(ETH_P_ALL));
        if (fd < 0) {
            warn("socket(AF_PACKET) (cần CAP_NET_RAW)", target);
            return Status::Error;
        }
        sockaddr_ll sll{};
        sll.sll_family   = AF_PACKET;
        sll.sll_protocol = htons(ETH_P_ALL);
        ifreq ifr{};   // chỉ số giao diện qua SIOCGIFINDEX (= if_nametoindex)
        std::strncpy(ifr.ifr_name, target.c_str(), IFNAMSIZ - 1);
        sll.sll_ifindex = ::ioctl(fd, SIOCGIFINDEX, &ifr) == 0 ? ifr.ifr_ifindex : 0;
        if (sll.sll_ifindex == 0 || ::bind(fd, reinterpret_cast<sockaddr*>(&sll), sizeof(sll)) < 0) {
            warn("bind", target);
            ::close(fd);
            return Status::NotFound;
        }
        fd_ = fd;
        return Status::Ok;
    }
    return Status::InvalidArg;
}

void LinuxHdlc::close() {
    const int fd = fd_.exchange(-1);
    if (fd >= 0) ::close(fd);
}

std::size_t LinuxHdlc::read_frame(std::uint8_t* buf, std::size_t cap, std::uint32_t timeout_ms, HdlcFrameStatus* st) {
    if (st != nullptr) *st = HdlcFrameStatus{};
    const int fd = fd_.load();
    if (fd < 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(timeout_ms));
        return 0;
    }
    if (!wait_fd(fd, POLLIN, timeout_ms)) return 0;
    const ssize_t n = ::read(fd, buf, cap);   // N_HDLC / chardev / packet: mỗi read = 1 khung
    if (n < 0) {
        // N_HDLC: khung lớn hơn cap -> EOVERFLOW (khung bị bỏ)
        if (errno == EOVERFLOW && st != nullptr) st->overrun = true;
        return errno == EOVERFLOW ? 1 : 0;   // 1 byte giả để lớp trên đếm lỗi
    }
    return static_cast<std::size_t>(n);
}

Status LinuxHdlc::write_frame(const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
    const int fd = fd_.load();
    if (fd < 0) return Status::NotSupported;
    if (!wait_fd(fd, POLLOUT, timeout_ms)) return Status::Timeout;
    return ::write(fd, data, len) == static_cast<ssize_t>(len) ? Status::Ok : Status::Error;
}

// ------------------------------------------------------------------ CAN
core::Status LinuxCan::open(const CanConfig& cfg) {
    close();
    const int fd = ::socket(PF_CAN, SOCK_RAW | SOCK_CLOEXEC, CAN_RAW);
    if (fd < 0) {
        if (errno != last_err_) warn("socket(PF_CAN)", ifname_);
        last_err_ = errno;
        return Status::NotSupported;
    }
    ifreq ifr{};
    std::strncpy(ifr.ifr_name, ifname_.c_str(), IFNAMSIZ - 1);
    sockaddr_can addr{};
    addr.can_family  = AF_CAN;
    addr.can_ifindex = ::ioctl(fd, SIOCGIFINDEX, &ifr) == 0 ? ifr.ifr_ifindex : 0;
    if (addr.can_ifindex == 0 || ::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        const int err = errno != 0 ? errno : ENODEV;
        if (err != last_err_) warn("bind", ifname_);
        last_err_ = err;
        ::close(fd);
        return Status::NotFound;
    }
    last_err_ = 0;
    const can_err_mask_t errs = CAN_ERR_BUSOFF | CAN_ERR_CRTL | CAN_ERR_RESTARTED | CAN_ERR_ACK;
    ::setsockopt(fd, SOL_CAN_RAW, CAN_RAW_ERR_FILTER, &errs, sizeof(errs));
    (void)cfg;   // bitrate: cấu hình bằng "ip link" (xem linux_peripherals.hpp)
    state_ = static_cast<std::uint8_t>(CanBusState::Active);
    fd_    = fd;
    return Status::Ok;
}

void LinuxCan::close() {
    const int fd = fd_.exchange(-1);
    if (fd >= 0) ::close(fd);
    state_ = static_cast<std::uint8_t>(CanBusState::Stopped);
}

core::Status LinuxCan::write(const CanFrame& f, std::uint32_t timeout_ms) {
    const int fd = fd_.load();
    if (fd < 0) return Status::NotSupported;
    if (state_.load() == static_cast<std::uint8_t>(CanBusState::BusOff)) return Status::Error;
    pollfd p{fd, POLLOUT, 0};
    if (::poll(&p, 1, static_cast<int>(timeout_ms)) <= 0) return Status::Timeout;
    can_frame cf{};
    cf.can_id = (f.extended ? (f.id & CAN_EFF_MASK) | CAN_EFF_FLAG : f.id & CAN_SFF_MASK) | (f.rtr ? CAN_RTR_FLAG : 0u);
    cf.can_dlc = f.len > 8 ? 8 : f.len;
    std::memcpy(cf.data, f.data, cf.can_dlc);
    const ssize_t n = ::write(fd, &cf, sizeof(cf));
    if (n == static_cast<ssize_t>(sizeof(cf))) return Status::Ok;
    return errno == ENOBUFS || errno == EAGAIN ? Status::Busy : Status::Error;
}

core::Status LinuxCan::read(CanFrame& f, std::uint32_t timeout_ms) {
    const int fd = fd_.load();
    if (fd < 0) return Status::NotSupported;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        pollfd p{fd, POLLIN, 0};
        if (::poll(&p, 1, left.count() > 0 ? static_cast<int>(left.count()) : 0) <= 0) return Status::Timeout;
        can_frame cf{};
        if (::read(fd, &cf, sizeof(cf)) != static_cast<ssize_t>(sizeof(cf))) return Status::Error;
        if (cf.can_id & CAN_ERR_FLAG) {   // khung lỗi: cập nhật trạng thái, đọc tiếp
            on_error_frame(cf.data, cf.can_id);
            continue;
        }
        f.extended = (cf.can_id & CAN_EFF_FLAG) != 0;
        f.rtr      = (cf.can_id & CAN_RTR_FLAG) != 0;
        f.id       = cf.can_id & (f.extended ? CAN_EFF_MASK : CAN_SFF_MASK);
        f.len      = cf.can_dlc > 8 ? 8 : cf.can_dlc;
        std::memcpy(f.data, cf.data, f.len);
        return Status::Ok;
    }
}

void LinuxCan::on_error_frame(const std::uint8_t* d, std::uint32_t id) {
    if (id & CAN_ERR_BUSOFF) {
        state_ = static_cast<std::uint8_t>(CanBusState::BusOff);
    } else if (id & CAN_ERR_RESTARTED) {
        state_ = static_cast<std::uint8_t>(CanBusState::Active);
    } else if (id & CAN_ERR_CRTL) {
        if (d[1] & (CAN_ERR_CRTL_TX_PASSIVE | CAN_ERR_CRTL_RX_PASSIVE)) {
            state_ = static_cast<std::uint8_t>(CanBusState::Passive);
        } else if (d[1] & (CAN_ERR_CRTL_TX_WARNING | CAN_ERR_CRTL_RX_WARNING)) {
            state_ = static_cast<std::uint8_t>(CanBusState::Warning);
        }
#ifdef CAN_ERR_CRTL_ACTIVE
        if (d[1] & CAN_ERR_CRTL_ACTIVE) state_ = static_cast<std::uint8_t>(CanBusState::Active);
#endif
    }
#ifdef CAN_ERR_CNT
    if (id & CAN_ERR_CNT) {
        tec_ = d[6];
        rec_ = d[7];
    }
#endif
}

CanStatus LinuxCan::status() const {
    CanStatus s;
    s.state     = static_cast<CanBusState>(state_.load());
    s.tx_errors = tec_.load();
    s.rx_errors = rec_.load();
    s.bitrate   = 0;   // do "ip link" đặt, firmware không đọc
    return s;
}

}  // namespace hal::linux_cpu
