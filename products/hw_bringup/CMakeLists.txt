add_library(ep_product STATIC product.cpp mavlink_dialect.cpp)
target_include_directories(ep_product PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# CLI (console) + MAVLink v1 với dialect bring-up (giao diện; kiểu bản tin do mavgen sinh). Không Modbus.
target_link_libraries(ep_product PUBLIC ep_business_bringup ep_proto_cli ep_proto_mavlink ep_mavlink_bringup)
# Target có mạng (EP_NET_PORT): thêm kênh MAVLink qua UDP cho phần mềm giao diện.
if(TARGET ep_comm_net)
  target_link_libraries(ep_product PUBLIC ep_comm_net)
  target_compile_definitions(ep_product PRIVATE EP_HAS_NET=1)
endif()

# Cổng logic của phần mềm giao diện và máy thu GNSS (theo board; -1 = không có).
#   linux_sim / linux_cpu: 0 / 1.  zynqmp_r5 (UART0 + mux, GUI trên AXI UART Lite cổng thứ 5): 4 / 1.
set(EP_BRINGUP_GCS_PORT 0 CACHE STRING "hw_bringup: serial index of the GUI (MAVLink) link")
set(EP_BRINGUP_GNSS_PORT 1 CACHE STRING "hw_bringup: serial index of the GNSS receiver")
target_compile_definitions(ep_product PRIVATE EP_BRINGUP_GCS_PORT=${EP_BRINGUP_GCS_PORT}
                                              EP_BRINGUP_GNSS_PORT=${EP_BRINGUP_GNSS_PORT})
