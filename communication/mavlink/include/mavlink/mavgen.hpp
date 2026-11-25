#pragma once
// Dùng kiểu bản tin do mavgen sinh (C, wire protocol 1.0) với MavlinkV1Protocol – header-only, KHÔNG include mã sinh
// (sản phẩm include "<dialect>/mavlink.h" của mình rồi include file này).
//
//   Bảng message cho giao thức (mọi message của dialect, tự động):
//     static const std::uint8_t kLen[256] = MAVLINK_MESSAGE_LENGTHS;
//     static const std::uint8_t kCrc[256] = MAVLINK_MESSAGE_CRCS;
//     static const mavlink::MessageSet kSet{kLen, kCrc};          // -> Map::messages
//   Nhận (IDialect::on_message):
//     mavlink_message_t m;  mavlink::mavgen::to_message(frame, m);
//     mavlink_output_set_t o;  mavlink_msg_output_set_decode(&m, &o);
//   Gửi struct (IDialect::on_event):
//     mavlink_io_status_t s{};  ...;  EP_MAVGEN_SEND(tx, IO_STATUS, s);
//   Gửi mavlink_message_t đã đóng gói bằng mavlink_msg_<x>_pack()/encode():
//     mavlink::mavgen::send_message(tx, m);   // giao thức đóng khung lại (seq, sysid/compid, CRC của kênh)
//     Lưu ý: pack()/encode() của mavgen tăng seq trong mảng trạng thái TOÀN CỤC của thư viện (không thread-safe);
//     gửi struct bằng EP_MAVGEN_SEND không chạm trạng thái đó.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include "mavlink/dialect.hpp"

namespace mavlink {
namespace mavgen {

// Khung đã giải mã -> mavlink_message_t (để gọi mavlink_msg_<x>_decode / _get_<field>).
template <typename MavlinkMessage>
void to_message(const Frame& f, MavlinkMessage& m) {
    static_assert(std::is_trivially_copyable<MavlinkMessage>::value, "expects mavgen's mavlink_message_t");
    std::memset(&m, 0, sizeof(m));
    m.len    = f.len;
    m.seq    = f.seq;
    m.sysid  = f.sysid;
    m.compid = f.compid;
    m.msgid  = f.msgid;
    std::memcpy(m.payload64, f.payload, f.len);
}

// Struct mavlink_<x>_t -> bản tin. Mã mavgen v1 xếp trường theo kích thước giảm dần (= thứ tự trên dây, không có
// đệm giữa các trường): trên CPU little-endian, `len` byte đầu của struct chính là payload – đúng như mã sinh làm
// (memcpy khi !MAVLINK_NEED_BYTE_SWAP). CPU big-endian: dùng mavlink_msg_<x>_pack() + send_message().
template <typename Struct>
bool send(Sender& tx, std::uint8_t msgid, const Struct& s, std::size_t len) {
    static_assert(std::is_trivially_copyable<Struct>::value, "expects a mavgen mavlink_<msg>_t struct");
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__)
    static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "struct send needs a little-endian CPU; use send_message()");
#endif
    if (len > sizeof(Struct)) return false;
    return tx.send(msgid, reinterpret_cast<const std::uint8_t*>(&s), len);
}

// mavlink_message_t đã đóng gói bởi mã mavgen -> bản tin (giao thức tự đóng khung).
template <typename MavlinkMessage>
bool send_message(Sender& tx, const MavlinkMessage& m) {
    return tx.send(m.msgid, reinterpret_cast<const std::uint8_t*>(m.payload64), m.len);
}

}  // namespace mavgen
}  // namespace mavlink

// EP_MAVGEN_SEND(tx, IO_STATUS, s): id và độ dài lấy từ macro của mavgen (MAVLINK_MSG_ID_IO_STATUS[_LEN]).
#define EP_MAVGEN_SEND(tx, NAME, s) ::mavlink::mavgen::send((tx), MAVLINK_MSG_ID_##NAME, (s), MAVLINK_MSG_ID_##NAME##_LEN)
