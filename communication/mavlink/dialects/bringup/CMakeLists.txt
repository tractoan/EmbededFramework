# Dialect "bringup" (tools/mavlink/bringup.xml) – mã C MAVLink v1 do mavgen sinh, commit trong generated/
# (sinh lại: tools/mavlink/generate_c.sh). Header-only. SYSTEM: không áp cờ cảnh báo của dự án lên mã sinh.
#   #include "bringup/mavlink.h"   -> mavlink_<msg>_t, mavlink_msg_<msg>_decode(), MAVLINK_MSG_ID_*, enum
add_library(ep_mavlink_bringup INTERFACE)
target_include_directories(ep_mavlink_bringup SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/generated)
target_link_libraries(ep_mavlink_bringup INTERFACE ep_proto_mavlink)
