// Ethernet PS (GEM, driver XEmacPs) + lwIP (thư viện lwip220/lwip213 của BSP, chế độ SOCKET) cho R5 + FreeRTOS.
// Bật bằng -DEP_ZYNQMP_R5_NET=ON (cmake/targets/zynqmp_r5_freertos.cmake) -> EP_NET_PORT = lwip: ep_net
// (TcpListener/TcpConnection/UdpSocket) chạy trên socket lwIP, sản phẩm tự có kênh mạng (hw_bringup: giao diện web
// http://<ip>/ + MAVLink UDP).
//
// Trình tự (theo ví dụ freertos_lwip của Xilinx): lwip_init() (bản Xilinx tạo thread tcpip, chờ xong) ngay trong
// task "init" trước app_main -> socket dùng được (bind/listen trước khi có link). Thread "net" làm phần chậm: thêm
// netif GEM (xemac_add: reset PHY, tự thương lượng tốc độ – tới vài giây), bật netif, tạo thread nhận gói
// (xemacif_input_thread), DHCP nếu bật; xong thì tự kết thúc. Thread của lwIP do sys_thread_new tạo (heap FreeRTOS:
// BSP cần configSUPPORT_DYNAMIC_ALLOCATION = 1) – ngoài vùng stack tĩnh của framework.
//
// Cấu hình (EP_XILINX_DEFINES):
//   EP_ZYNQMP_R5_EMAC_BASE  base GEM (mặc định XPAR_XEMACPS_0_BASEADDR; ZCU102/ZCU106 dùng GEM3 = 0xFF0E0000)
//   EP_ZYNQMP_R5_IP / _NETMASK / _GATEWAY   địa chỉ tĩnh dạng chuỗi (mặc định 192.168.1.10 / 255.255.255.0 / 192.168.1.1)
//   EP_ZYNQMP_R5_MAC        6 byte, vd. 0x00,0x0A,0x35,0x00,0x01,0x02 (PHẢI khác nhau giữa các board cùng mạng)
//   EP_ZYNQMP_R5_DHCP=1     xin địa chỉ DHCP (cần LWIP_DHCP=1 trong BSP); hết EP_ZYNQMP_R5_DHCP_TIMEOUT_MS -> IP tĩnh
#include "target_net.hpp"

#if EP_ZYNQMP_R5_NET
extern "C" {
#include "FreeRTOS.h"
#include "lwip/inet.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "lwip/sys.h"
#include "lwipopts.h"
#include "netif/xadapter.h"
#include "task.h"
#include "xil_printf.h"
#include "xparameters.h"
#if LWIP_DHCP
#include "lwip/dhcp.h"
#endif
}

#ifndef EP_ZYNQMP_R5_EMAC_BASE
#define EP_ZYNQMP_R5_EMAC_BASE XPAR_XEMACPS_0_BASEADDR
#endif
#ifndef EP_ZYNQMP_R5_IP
#define EP_ZYNQMP_R5_IP "192.168.1.10"
#endif
#ifndef EP_ZYNQMP_R5_NETMASK
#define EP_ZYNQMP_R5_NETMASK "255.255.255.0"
#endif
#ifndef EP_ZYNQMP_R5_GATEWAY
#define EP_ZYNQMP_R5_GATEWAY "192.168.1.1"
#endif
#ifndef EP_ZYNQMP_R5_MAC
#define EP_ZYNQMP_R5_MAC 0x00, 0x0A, 0x35, 0x00, 0x01, 0x02   // OUI Xilinx: đổi cho từng board
#endif
#ifndef EP_ZYNQMP_R5_DHCP
#define EP_ZYNQMP_R5_DHCP 0
#endif
#ifndef EP_ZYNQMP_R5_DHCP_TIMEOUT_MS
#define EP_ZYNQMP_R5_DHCP_TIMEOUT_MS 10000
#endif
#ifndef EP_ZYNQMP_R5_NET_THREAD_STACK
#define EP_ZYNQMP_R5_NET_THREAD_STACK 2048   // word (StackType_t), như THREAD_STACKSIZE của ví dụ Xilinx
#endif
#ifndef EP_ZYNQMP_R5_NET_THREAD_PRIO
#define EP_ZYNQMP_R5_NET_THREAD_PRIO (configMAX_PRIORITIES - 3)   // nhận gói: trên các thread ứng dụng
#endif
#if EP_ZYNQMP_R5_DHCP && !LWIP_DHCP
#error "EP_ZYNQMP_R5_DHCP=1 needs LWIP_DHCP=1 in the BSP (lwip settings: dhcp_options/lwip_dhcp = true)"
#endif

namespace target {

namespace {
netif g_netif;
volatile NetState g_state = NetState::Off;

void print_ip(const char* what) {
    const ip4_addr_t* a = netif_ip4_addr(&g_netif);
    xil_printf("net: %s %s", what, ip4addr_ntoa(a));
    xil_printf(" mask %s", ip4addr_ntoa(netif_ip4_netmask(&g_netif)));
    xil_printf(" gw %s\r\n", ip4addr_ntoa(netif_ip4_gw(&g_netif)));
}

void set_static(ip4_addr_t& ip, ip4_addr_t& mask, ip4_addr_t& gw) {
    if (!inet_aton(EP_ZYNQMP_R5_IP, &ip) || !inet_aton(EP_ZYNQMP_R5_NETMASK, &mask) ||
        !inet_aton(EP_ZYNQMP_R5_GATEWAY, &gw)) {
        xil_printf("net: invalid EP_ZYNQMP_R5_IP/_NETMASK/_GATEWAY\r\n");
    }
}

void net_thread(void*) {
    unsigned char mac[6] = {EP_ZYNQMP_R5_MAC};
    ip4_addr_t ip{}, mask{}, gw{};
#if !EP_ZYNQMP_R5_DHCP
    set_static(ip, mask, gw);
#endif
    if (xemac_add(&g_netif, &ip, &mask, &gw, mac, EP_ZYNQMP_R5_EMAC_BASE) == nullptr) {
        xil_printf("net: xemac_add failed (EMAC 0x%lx)\r\n", static_cast<unsigned long>(EP_ZYNQMP_R5_EMAC_BASE));
        g_state = NetState::Failed;
        vTaskDelete(nullptr);
        return;
    }
    netif_set_default(&g_netif);
    netif_set_up(&g_netif);
    sys_thread_new("xemacif_input", reinterpret_cast<lwip_thread_fn>(xemacif_input_thread), &g_netif,
                   EP_ZYNQMP_R5_NET_THREAD_STACK, EP_ZYNQMP_R5_NET_THREAD_PRIO);
#if EP_ZYNQMP_R5_DHCP
    dhcp_start(&g_netif);
    for (std::uint32_t ms = 0; ms < EP_ZYNQMP_R5_DHCP_TIMEOUT_MS && ip4_addr_isany_val(*netif_ip4_addr(&g_netif)); ms += 100) {
        vTaskDelay(pdMS_TO_TICKS(100) == 0 ? 1 : pdMS_TO_TICKS(100));
    }
    if (ip4_addr_isany_val(*netif_ip4_addr(&g_netif))) {   // hết thời gian: dừng DHCP, dùng IP tĩnh
        dhcp_stop(&g_netif);
        set_static(ip, mask, gw);
        netif_set_addr(&g_netif, &ip, &mask, &gw);
        print_ip("DHCP timed out, static");
    } else {
        print_ip("DHCP");
    }
#else
    print_ip("static");
#endif
    g_state = NetState::Up;
    vTaskDelete(nullptr);
}
}  // namespace

void net_start() {
    if (g_state != NetState::Off) return;
    lwip_init();   // bản Xilinx (chế độ socket): tcpip_init + chờ thread tcpip sẵn sàng
    g_state = NetState::Starting;
    sys_thread_new("net", &net_thread, nullptr, EP_ZYNQMP_R5_NET_THREAD_STACK, EP_ZYNQMP_R5_NET_THREAD_PRIO);
}

NetState net_state() { return g_state; }

}  // namespace target

#endif  // EP_ZYNQMP_R5_NET
