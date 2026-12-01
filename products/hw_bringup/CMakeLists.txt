add_library(ep_product STATIC product.cpp mavlink_dialect.cpp)
target_include_directories(ep_product PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# CLI (console) + MAVLink v1 với dialect bring-up (giao diện; kiểu bản tin do mavgen sinh). Không Modbus.
target_link_libraries(ep_product PUBLIC ep_business_bringup ep_proto_cli ep_proto_mavlink ep_mavlink_bringup)
# Target có mạng (EP_NET_PORT): thêm kênh MAVLink qua UDP cho phần mềm giao diện.
if(TARGET ep_comm_net)
  target_link_libraries(ep_product PUBLIC ep_comm_net)
  target_compile_definitions(ep_product PRIVATE EP_HAS_NET=1)
endif()

# Cổng logic của phần mềm giao diện và máy thu GNSS (-1 = không có). GUI mặc định "auto": cổng đầu tiên có UART
# riêng theo board (linux_sim / linux_cpu: 0; zynqmp_r5 bring-up: cổng AXI UART Lite = 4).
set(EP_BRINGUP_GCS_PORT auto CACHE STRING "hw_bringup: serial index of the GUI (MAVLink) link, or auto")
set(EP_BRINGUP_GNSS_PORT 1 CACHE STRING "hw_bringup: serial index of the GNSS receiver")
if(EP_BRINGUP_GCS_PORT STREQUAL "auto")
  set(_ep_gcs_port -2)   # hw::kGcsPortAuto
else()
  set(_ep_gcs_port ${EP_BRINGUP_GCS_PORT})
endif()
if(EP_XILINX_DEFINES MATCHES "EP_BRINGUP_")
  message(WARNING "EP_BRINGUP_* trong EP_XILINX_DEFINES không có tác dụng: dùng -DEP_BRINGUP_GCS_PORT=... (CMake)")
endif()
target_compile_definitions(ep_product PRIVATE EP_BRINGUP_GCS_PORT=${_ep_gcs_port}
                                              EP_BRINGUP_GNSS_PORT=${EP_BRINGUP_GNSS_PORT})
