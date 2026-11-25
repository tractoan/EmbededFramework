#pragma once
// Dialect của sản phẩm cho MAVLink v1: bản tin riêng (ngoài HEARTBEAT / PARAM_* / COMMAND_* / NAMED_VALUE_FLOAT /
// STATUSTEXT mà giao thức tự lo) – ánh xạ Event <-> bản tin. Giao thức không biết nghiệp vụ; sản phẩm khai báo
// bảng message (Map::messages, thường lấy từ mã mavgen sinh) và hiện thực IDialect (Map::dialect).
// Kiểu bản tin do mavgen sinh dùng được trực tiếp qua mavlink/mavgen.hpp.
#include <cstddef>
#include <cstdint>

#include "comm/protocol.hpp"
#include "mavlink/mavlink_v1.hpp"

namespace mavlink {

// Gửi một bản tin (payload đúng độ dài của message). Thread-safe; false nếu message lạ / độ dài sai / chưa nối.
class Sender {
public:
    virtual ~Sender() = default;
    virtual bool send(std::uint8_t msgid, const std::uint8_t* payload, std::size_t len) = 0;
    virtual std::uint8_t system_id() const    = 0;
    virtual std::uint8_t component_id() const = 0;
};

class IDialect {
public:
    virtual ~IDialect() = default;
    // Mọi Event trên bus (gọi từ thread phát Event): đổi sang bản tin và gửi qua tx.
    virtual void on_event(const msg::Event& /*e*/, Sender& /*tx*/) {}
    // Bản tin hợp lệ mà giao thức không tự xử lý (thread RX của kênh). Frame chỉ hợp lệ trong lúc gọi.
    virtual void on_message(const Frame& /*f*/, comm::Services& /*s*/, Sender& /*tx*/) {}
};

}  // namespace mavlink
