# Unit test chạy trên host (port posix). Không cần framework ngoài.
add_executable(ep_tests
  test_main.cpp
  test_utils.cpp
  test_buffer.cpp
  test_osal.cpp
  test_memory.cpp
  test_event_bus.cpp
  test_param_store.cpp
  test_module_manager.cpp
  test_module_worker.cpp
  test_sensor_scheduler.cpp
  test_sensor_blocking.cpp
  test_sensor_config.cpp
  test_output.cpp
  test_led_output.cpp
  test_alarm_controller.cpp
  test_temperature_monitor.cpp
  test_cli_protocol.cpp
  test_modbus.cpp
  test_link_manager.cpp
  test_mavlink.cpp
  test_bringup_services.cpp
  test_nmea.cpp
  test_bringup_modules.cpp
  test_bringup_mavlink.cpp
  ${PROJECT_SOURCE_DIR}/products/hw_bringup/mavlink_dialect.cpp)
target_include_directories(ep_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(ep_tests PRIVATE ${PROJECT_SOURCE_DIR}/products/hw_bringup)   # dialect MAVLink của hw_bringup
target_link_libraries(ep_tests PRIVATE ep_heap_guard ep_business ep_business_bringup ep_proto_cli ep_proto_modbus
                      ep_proto_mavlink ep_mavlink_bringup)
add_test(NAME ep_tests COMMAND ep_tests)

# Test TCP/IP chỉ khi target có mạng
if(TARGET ep_comm_net)
  target_sources(ep_tests PRIVATE test_net.cpp)
  target_link_libraries(ep_tests PRIVATE ep_comm_net)
endif()

# Logic HAL header-only, không phụ thuộc OS (GPIO thanh ghi, PIO Nios II, flash NOR) – test trên mọi host
target_sources(ep_tests PRIVATE test_mmio_gpio.cpp test_nios2_pio.cpp test_flash_region_storage.cpp)
target_include_directories(ep_tests PRIVATE ${PROJECT_SOURCE_DIR}/platform/hal/ports/common
                                            ${PROJECT_SOURCE_DIR}/platform/hal/ports)

# HAL dùng chung theo OS (EP_HAL_COMMON của target): posix (UART termios, FileStorage), linux, qnx
if("posix" IN_LIST EP_HAL_COMMON)
  # FdUart (dùng bởi Nios II) chỉ cần open/read/write: kiểm tra bằng pty trên host POSIX
  target_sources(ep_tests PRIVATE test_posix_hal.cpp test_fd_uart.cpp
                 ${PROJECT_SOURCE_DIR}/platform/hal/ports/common/fdio/fd_uart.cpp)
endif()
if("linux" IN_LIST EP_HAL_COMMON)
  target_sources(ep_tests PRIVATE test_linux_hal.cpp)
endif()
if("qnx" IN_LIST EP_HAL_COMMON)
  target_sources(ep_tests PRIVATE test_qnx_hal.cpp)
endif()

# Kiểm tra chéo độ dài / CRC_EXTRA: XML dialect bring-up (tools/mavlink) <-> mã mavgen đã commit <-> bảng của giao thức.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_test(NAME mavlink_dialect_check
           COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/mavlink/mavlink_dialect.py --check)
  # Trang web nhúng (products/hw_bringup/web_assets.cpp) khớp web/index.html + dialect hiện tại
  add_test(NAME web_assets_check
           COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/web/build_web.py --check)
endif()
