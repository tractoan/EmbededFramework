# CHỈ ĐỂ KIỂM THỬ trên host: port OSAL ucos2 chạy trên kernel uC/OS-II GIẢ LẬP (tools/sim/ucos2, pthread)
# + HAL mô phỏng Linux + mã khởi động linux_sim. Kiểm tra logic của port (không chờ = Accept, timeout 0 = chờ mãi,
# priority duy nhất, join, vùng găng...) bằng toàn bộ bộ test. Kernel giả không có priority thật / không có tick.
set(EP_OSAL_PORT ucos2)
set(EP_HAL_PORT  linux_sim)
set(EP_HAL_COMMON "posix;linux")
set(EP_TARGET_DIR linux_sim)
find_package(Threads REQUIRED)
add_library(sim_ucos2 STATIC ${PROJECT_SOURCE_DIR}/tools/sim/ucos2/fake_ucos2.cpp)
target_include_directories(sim_ucos2 PUBLIC ${PROJECT_SOURCE_DIR}/tools/sim/ucos2)
target_include_directories(sim_ucos2 PRIVATE ${PROJECT_SOURCE_DIR}/platform/osal/include
                           ${PROJECT_SOURCE_DIR}/platform/core/include ${PROJECT_SOURCE_DIR}/platform/osal/ports/ucos2/include)
target_link_libraries(sim_ucos2 PUBLIC Threads::Threads)
set(EP_SIM_TICK_HZ "" CACHE STRING "Simulated kernel tick rate in Hz (empty = 1000)")
if(EP_SIM_TICK_HZ)
  target_compile_definitions(sim_ucos2 PUBLIC EP_SIM_TICK_HZ=${EP_SIM_TICK_HZ}u)
endif()
set(EP_OSAL_PORT_LIBS sim_ucos2)
add_compile_definitions(EP_CFG_CLI_ECHO=0)
