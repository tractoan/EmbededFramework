# Target: phần khởi động của nền tảng đích được chọn bằng EP_TARGET.
# Interface chung: include/target/target.hpp; hiện thực: <EP_TARGET>/*.cpp|*.c
# + EP_TARGET_EXTRA_SOURCES (mã dùng chung giữa các target, vd. common/stm32f4/clock_config.c).
# Chỉ phụ thuộc trong platform (osal, hal) + SDK vendor – KHÔNG include app/.
# EP_TARGET_DIR (tùy chọn, đặt trong cmake/targets/<target>.cmake): dùng lại mã khởi động của target khác –
# vd. target kiểm thử sim_ucos2/sim_ucos3 chạy mã khởi động linux_sim.
if(NOT EP_TARGET_DIR)
  set(EP_TARGET_DIR ${EP_TARGET})
endif()
file(GLOB EP_TARGET_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/${EP_TARGET_DIR}/*.cpp
     ${CMAKE_CURRENT_SOURCE_DIR}/${EP_TARGET_DIR}/*.c)
if(NOT EP_TARGET_SOURCES)
  message(FATAL_ERROR "No startup sources in platform/target/${EP_TARGET_DIR}/")
endif()
add_library(ep_target STATIC ${EP_TARGET_SOURCES} ${EP_TARGET_EXTRA_SOURCES})
target_include_directories(ep_target PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ep_target PUBLIC ep_hal ep_osal PRIVATE ${EP_TARGET_LIBS})
