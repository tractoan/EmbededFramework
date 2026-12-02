#include "services/can_loopback.hpp"

#include <cstring>

#include "osal/time.hpp"
#include "utils/crc.hpp"

namespace svc {

const char* to_string(CanResult r) {
    switch (r) {
        case CanResult::None:      return "-";
        case CanResult::Pass:      return "PASS";
        case CanResult::Timeout:   return "TIMEOUT";
        case CanResult::Mismatch:  return "MISMATCH";
        case CanResult::OpenError: return "OPEN-ERR";
        case CanResult::BusOff:    return "BUS-OFF";
        case CanResult::TxError:   return "TX-ERR";
    }
    return "?";
}

void CanLoopback::make_test_frame(std::uint8_t seq, std::uint8_t* out) {
    out[0] = 0xCA;
    out[1] = seq;
    std::uint8_t x = static_cast<std::uint8_t>(seq ^ 0x5A);   // mẫu đổi theo seq: phát hiện dính bit / khung cũ
    for (std::size_t i = 2; i < kFrameLen - 2; ++i) {
        x      = static_cast<std::uint8_t>((x << 1) | (((x >> 7) ^ (x >> 5) ^ (x >> 4) ^ (x >> 3)) & 1u));
        out[i] = x;
    }
    const std::uint16_t crc = utils::crc16_ccitt(out, kFrameLen - 2);
    out[kFrameLen - 2]      = static_cast<std::uint8_t>(crc >> 8);
    out[kFrameLen - 1]      = static_cast<std::uint8_t>(crc & 0xFF);
}

core::Status CanLoopback::init(const Config& cfg) {
    if (running_) return core::Status::Busy;
    cfg_ = cfg;
    return core::Status::Ok;
}

core::Status CanLoopback::start() {
    if (running_) return core::Status::Ok;
    if (cfg_.can == nullptr) return core::Status::Ok;   // board không có CAN: không tạo thread
    running_ = true;
    const core::Status st = thread_.start(cfg_.task, &osal::Thread::invoke<CanLoopback, &CanLoopback::run>, this);
    if (!core::is_ok(st)) running_ = false;
    return st;
}

void CanLoopback::stop() {
    if (!running_) return;
    running_ = false;
    thread_.join();
    if (open_ && cfg_.can != nullptr) cfg_.can->close();
    open_ = false;
}

CanLoopbackStats CanLoopback::stats() const {
    CanLoopbackStats s;
    s.enabled    = enabled_.load();
    s.last       = last_.load();
    s.pass       = pass_.load();
    s.fail       = fail_.load();
    s.tx_frames  = tx_frames_.load();
    s.rx_frames  = rx_frames_.load();
    s.foreign    = foreign_.load();
    s.latency_ms = latency_.load();
    s.last_rx_id = last_rx_id_.load();
    s.tx_id      = tx_id_.load();
    s.bitrate    = actual_bitrate_.load();
    if (cfg_.can != nullptr) s.bus = cfg_.can->status();
    return s;
}

void CanLoopback::reset_counters() {
    pass_ = fail_ = tx_frames_ = rx_frames_ = foreign_ = latency_ = 0;
    last_ = CanResult::None;
}

void CanLoopback::record(CanResult r) {
    last_ = r;
    (r == CanResult::Pass ? pass_ : fail_).fetch_add(1);
}

bool CanLoopback::ensure_open() {
    const std::uint32_t want = bitrate_req_.load();
    if (open_ && want == open_bitrate_) return true;
    if (open_) {   // đổi tốc độ: mở lại
        cfg_.can->close();
        open_ = false;
    }
    const std::uint64_t now = osal::now_ms();
    if (now < retry_open_ms_) return false;
    hal::CanConfig c;
    c.bitrate = want;
    if (!core::is_ok(cfg_.can->open(c))) {
        retry_open_ms_ = now + 1000;
        return false;
    }
    open_         = true;
    open_bitrate_ = want;
    actual_bitrate_ = cfg_.can->status().bitrate;
    return true;
}

void CanLoopback::process_once() {
    if (cfg_.can == nullptr) return;
    if (!enabled_.load()) {
        if (open_) {
            cfg_.can->close();
            open_ = false;
        }
        return;
    }
    if (!ensure_open()) {
        record(CanResult::OpenError);
        return;
    }
    if (cfg_.can->status().state == hal::CanBusState::BusOff) {
        record(CanResult::BusOff);
        return;
    }

    hal::CanFrame f;
    while (cfg_.can->read(f, 0) == core::Status::Ok) {   // bỏ khung cũ (phản hồi muộn của lần trước, khung lạ)
        rx_frames_.fetch_add(1);
        foreign_.fetch_add(1);
        last_rx_id_ = f.id;
    }

    hal::CanFrame tx;
    tx.id       = tx_id_.load();
    tx.extended = tx.id > 0x7FFu;
    tx.len      = kFrameLen;
    make_test_frame(seq_++, tx.data);
    const std::uint64_t t0 = osal::now_ms();
    const core::Status ws  = cfg_.can->write(tx, 20);
    if (!core::is_ok(ws)) {
        record(cfg_.can->status().state == hal::CanBusState::BusOff ? CanResult::BusOff : CanResult::TxError);
        return;
    }
    tx_frames_.fetch_add(1);

    // Chờ: thời gian cấu hình + 2 lần thời gian truyền một khung (đi + về, ~130 bit kể cả bit nhồi)
    const std::uint32_t br       = actual_bitrate_.load() != 0 ? actual_bitrate_.load() : (open_bitrate_ != 0 ? open_bitrate_ : 125000);
    const std::uint64_t deadline = t0 + timeout_ms_.load() + (2u * 130u * 1000u) / br + 1;
    const std::int32_t want_id   = rx_id_.load();
    bool mismatch                = false;
    for (std::uint64_t now = osal::now_ms(); now < deadline; now = osal::now_ms()) {
        if (cfg_.can->read(f, static_cast<std::uint32_t>(deadline - now)) != core::Status::Ok) break;
        rx_frames_.fetch_add(1);
        last_rx_id_ = f.id;
        const bool same_data = f.len == kFrameLen && std::memcmp(f.data, tx.data, kFrameLen) == 0;
        const bool id_ok     = want_id == kAnyId || f.id == static_cast<std::uint32_t>(want_id);
        if (same_data && id_ok) {
            latency_ = static_cast<std::uint32_t>(osal::now_ms() - t0);
            record(CanResult::Pass);
            return;
        }
        // Phản hồi của CHÍNH lần thử này (cùng mã + seq) nhưng sai dữ liệu/ID -> MISMATCH; còn lại là khung lạ.
        if (f.len >= 2 && f.data[0] == tx.data[0] && f.data[1] == tx.data[1]) {
            mismatch = true;
        } else if (same_data) {
            mismatch = true;   // đúng dữ liệu, sai ID
        } else {
            foreign_.fetch_add(1);
        }
    }
    record(mismatch ? CanResult::Mismatch : CanResult::Timeout);
}

void CanLoopback::run() {
    while (running_) {
        process_once();
        osal::sleep_ms(enabled_.load() ? period_ms_.load() : 100);
    }
}

}  // namespace svc
