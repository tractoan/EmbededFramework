#pragma once
// Ethernet PS + lwIP của target R5 (net_emacps.cpp). Chỉ có khi build với EP_ZYNQMP_R5_NET=1.
#ifndef EP_ZYNQMP_R5_NET
#define EP_ZYNQMP_R5_NET 0
#endif

#if EP_ZYNQMP_R5_NET
namespace target {
enum class NetState { Off, Starting, Up, Failed };
void net_start();   // gọi từ task "init" (scheduler đã chạy), TRƯỚC app_main
NetState net_state();
}  // namespace target
#endif
