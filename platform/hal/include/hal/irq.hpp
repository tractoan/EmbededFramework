#pragma once
// Nối ngắt cho driver HAL mà KHÔNG phụ thuộc OSAL/RTOS (đảo phụ thuộc, như hal/wait.hpp).
// Bộ điều khiển ngắt thường do RTOS sở hữu (vd. GIC của port FreeRTOS Xilinx: xPortInstallInterruptHandler),
// nên target cài hàm nối ngắt khi kernel đã sẵn sàng:
//     hal::set_irq_connect_function(&rtos_connect_irq);
// Chưa cài: connect_irq() trả false -> driver tự thăm dò (polling) thanh ghi trạng thái.
#include <cstdint>

namespace hal {

using IrqHandler         = void (*)(void* ctx);   // chạy trong ngữ cảnh ngắt: ngắn, không chờ
using IrqConnectFunction = bool (*)(std::uint32_t irq, IrqHandler handler, void* ctx);

void set_irq_connect_function(IrqConnectFunction fn);
bool connect_irq(std::uint32_t irq, IrqHandler handler, void* ctx);   // nối + bật ngắt; false nếu không làm được

}  // namespace hal
