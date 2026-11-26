# Kiểm tra phân lớp ở mức #include, lúc configure. Bổ sung cho kiểm tra ở mức link (mỗi lớp chỉ link lớp dưới):
# link KHÔNG bắt được include sai bên trong cùng một thư viện (vd. device link osal nên include được
# osal/thread.hpp – vi phạm "device không tạo thread"). Vi phạm -> FATAL_ERROR, chỉ rõ file và dòng.
#
#   ep_forbid_includes(<tên luật> DIRS <thư mục>... FORBID <tiền tố include>... REASON "<lý do>")
# Tiền tố khớp đầu đường dẫn trong #include "..." / <...>, vd. "osal/" (cả thư mục) hoặc "osal/thread.hpp".
function(ep_forbid_includes rule)
  cmake_parse_arguments(A "" "REASON" "DIRS;FORBID" ${ARGN})
  set(files)
  foreach(d IN LISTS A_DIRS)
    file(GLOB_RECURSE f CONFIGURE_DEPENDS ${d}/*.h ${d}/*.hpp ${d}/*.c ${d}/*.cpp ${d}/*.inc)
    list(APPEND files ${f})
  endforeach()
  foreach(f IN LISTS files)
    file(STRINGS ${f} lines REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"]")
    foreach(line IN LISTS lines)
      string(REGEX REPLACE "^[ \t]*#[ \t]*include[ \t]*[<\"]([^>\"]*)[>\"].*$" "\\1" path "${line}")
      foreach(p IN LISTS A_FORBID)
        string(LENGTH "${p}" n)
        string(SUBSTRING "${path}" 0 ${n} head)
        if(head STREQUAL p)
          file(RELATIVE_PATH rel ${PROJECT_SOURCE_DIR} ${f})
          message(FATAL_ERROR "Layer rule '${rule}' violated: ${rel} includes \"${path}\" (${A_REASON})")
        endif()
      endforeach()
    endforeach()
  endforeach()
endfunction()

set(_up_platform services/ messaging/ comm/ app/ mavlink/ modbus/ net/)
ep_forbid_includes(core DIRS ${PROJECT_SOURCE_DIR}/platform/core
  FORBID osal/ hal/ device/ utils/ ${_up_platform} REASON "core is the bottom layer")
ep_forbid_includes(utils DIRS ${PROJECT_SOURCE_DIR}/utils
  FORBID osal/ hal/ device/ ${_up_platform} REASON "utils depends on core only")
ep_forbid_includes(osal DIRS ${PROJECT_SOURCE_DIR}/platform/osal
  FORBID hal/ device/ ${_up_platform} REASON "OSAL does not know HAL, devices or upper layers")
ep_forbid_includes(hal DIRS ${PROJECT_SOURCE_DIR}/platform/hal
  FORBID osal/ device/ ${_up_platform} REASON "HAL must not depend on the OS layer (waits go through hal::wait_ms)")
ep_forbid_includes(device-no-thread DIRS ${PROJECT_SOURCE_DIR}/platform/device
  FORBID osal/thread.hpp osal/osal.hpp osal/queue.hpp
  REASON "DD-05: devices never create threads; the service/product layer provides them")
ep_forbid_includes(device DIRS ${PROJECT_SOURCE_DIR}/platform/device
  FORBID ${_up_platform} REASON "devices report errors with core::Status, never publish events")
ep_forbid_includes(messaging DIRS ${PROJECT_SOURCE_DIR}/messaging
  FORBID hal/ device/ services/ comm/ app/ REASON "messaging is below services")
ep_forbid_includes(services DIRS ${PROJECT_SOURCE_DIR}/services
  FORBID comm/ app/ mavlink/ modbus/ net/ REASON "services are below communication and app")
ep_forbid_includes(communication DIRS ${PROJECT_SOURCE_DIR}/communication
  FORBID app/ REASON "protocols do not know business modules (mapping lives in the product)")

# Code chạy trên target không include <cmath>/<math.h>: libstdc++ của toolchain nhúng có thể build thiếu phần C99
# (`std::lround`...) hoặc <cmath> hỏng với libc của vendor (`'fabs' has not been declared in '::'`). Dùng
# utils/fmath.hpp. Được phép: HAL mô phỏng / Linux / QNX (chạy trên OS đầy đủ), test, tools.
ep_forbid_includes(no-cmath-on-target
  DIRS ${PROJECT_SOURCE_DIR}/utils ${PROJECT_SOURCE_DIR}/platform/core ${PROJECT_SOURCE_DIR}/platform/osal
       ${PROJECT_SOURCE_DIR}/platform/device ${PROJECT_SOURCE_DIR}/platform/target
       ${PROJECT_SOURCE_DIR}/platform/hal/include ${PROJECT_SOURCE_DIR}/platform/hal/src
       ${PROJECT_SOURCE_DIR}/platform/hal/ports/nios2 ${PROJECT_SOURCE_DIR}/platform/hal/ports/stm32f4
       ${PROJECT_SOURCE_DIR}/platform/hal/ports/zynqmp_r5 ${PROJECT_SOURCE_DIR}/platform/hal/ports/common/flash
       ${PROJECT_SOURCE_DIR}/platform/hal/ports/common/fdio ${PROJECT_SOURCE_DIR}/platform/hal/ports/common/mmio
       ${PROJECT_SOURCE_DIR}/messaging ${PROJECT_SOURCE_DIR}/services ${PROJECT_SOURCE_DIR}/communication
       ${PROJECT_SOURCE_DIR}/app ${PROJECT_SOURCE_DIR}/products
  FORBID cmath math.h
  REASON "target code must not depend on <cmath>; use utils/fmath.hpp")
