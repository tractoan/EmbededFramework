# CHỈ ĐỂ KIỂM THỬ trên host: port OSAL freertos chạy trên kernel FreeRTOS GIẢ LẬP (tools/sim/freertos, pthread)
# + HAL mô phỏng Linux + mã khởi động linux_sim. Kiểm tra logic của port (ms -> tick, chờ có hạn, join...) bằng
# toàn bộ bộ test, kể cả ở tick thô (-DEP_SIM_TICK_HZ=100). Kernel giả không có priority thật.
set(EP_OSAL_PORT freertos)
set(EP_HAL_PORT  linux_sim)
set(EP_HAL_COMMON "posix;linux")
set(EP_TARGET_DIR linux_sim)
find_package(Threads REQUIRED)
add_library(sim_freertos STATIC ${PROJECT_SOURCE_DIR}/tools/sim/freertos/fake_freertos.cpp)
target_include_directories(sim_freertos PUBLIC ${PROJECT_SOURCE_DIR}/tools/sim/freertos)
target_include_directories(sim_freertos PRIVATE ${PROJECT_SOURCE_DIR}/platform/osal/include
                           ${PROJECT_SOURCE_DIR}/platform/core/include)
target_link_libraries(sim_freertos PUBLIC Threads::Threads)
set(EP_SIM_TICK_HZ "" CACHE STRING "Simulated kernel tick rate in Hz (empty = 1000)")
if(EP_SIM_TICK_HZ)
  target_compile_definitions(sim_freertos PUBLIC EP_SIM_TICK_HZ=${EP_SIM_TICK_HZ}u)
endif()
set(EP_OSAL_PORT_LIBS sim_freertos)
add_compile_definitions(EP_CFG_CLI_ECHO=0)
