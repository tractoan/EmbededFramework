#pragma once
// "Cột MAVLink" của hw_bringup (MAVLink v1): ánh xạ Event bring-up <-> bản tin của dialect "bringup".
// Bản tin dùng ĐÚNG kiểu do mavgen sinh từ tools/mavlink/bringup.xml (communication/mavlink/dialects/bringup).
#include "mavlink/dialect.hpp"
#include "mavlink/mavlink_map.hpp"

namespace product {

class BringupDialect final : public mavlink::IDialect {
public:
    void on_event(const msg::Event& e, mavlink::Sender& tx) override;
    void on_message(const mavlink::Frame& f, comm::Services& s, mavlink::Sender& tx) override;
};

// Map cho MavlinkV1Protocol: heartbeat, lệnh (DO_SET_RELAY, COMPONENT_ARM_DISARM, PREFLIGHT_STORAGE),
// STATUSTEXT, bảng message của dialect (độ dài/CRC_EXTRA do mavgen sinh) + BringupDialect.
const mavlink::Map& mavlink_map();

}  // namespace product
