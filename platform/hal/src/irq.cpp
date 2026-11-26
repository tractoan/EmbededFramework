#include "hal/irq.hpp"

#include <atomic>

namespace hal {

namespace {
std::atomic<IrqConnectFunction> g_connect{nullptr};
}

void set_irq_connect_function(IrqConnectFunction fn) { g_connect.store(fn); }

bool connect_irq(std::uint32_t irq, IrqHandler handler, void* ctx) {
    const IrqConnectFunction fn = g_connect.load();
    return fn != nullptr && handler != nullptr && fn(irq, handler, ctx);
}

}  // namespace hal
