// Board port: Zynq UltraScale+ MPSoC – RPU (Cortex-R5F) với Xilinx standalone BSP (Vitis), thường
// chạy FreeRTOS. Dùng driver PS của Xilinx: XGpioPs, XUartPs, XIicPs (polled).
//
// Mặc định theo ZCU102 khi RPU chạy cạnh Linux trên APU (APU giữ UART0) – kiểm tra với design Vivado
// (xparameters.h) và schematic của board, rồi ghi đè bằng -D lúc build nếu cần:
//   EP_ZYNQMP_R5_CONSOLE_UART  PS UART1          LED trạng thái  : MIO23
//   EP_ZYNQMP_R5_AUX_UART      (không có)        LED cảnh báo    : EMIO0 = pin 78 (design PL nối tới LED)
//   EP_ZYNQMP_R5_SENSOR_I2C    PS I2C1           Nút nhấn        : MIO22
//   EEPROM tham số             M24C08 @0x54 trên I2C1 sau mux TCA9548 @0x74 kênh 0 (vùng tham số: cả chip,
//                              đổi bằng EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET / _PARAM_SIZE)
//
// Hai luồng cấu hình của embeddedsw đều được hỗ trợ: xparameters cổ điển (XPAR_*_DEVICE_ID) và
// System Device Tree (SDT, XPAR_*_BASEADDR).
// Chờ trong driver (UART chờ dữ liệu, EEPROM chờ chu kỳ ghi) dùng hal::wait_ms() -> target cài
// osal::sleep_ms nên task nhường CPU; chưa cài thì quay chờ bằng usleep() của BSP.
extern "C" {
#include "sleep.h"
#include "xgpiops.h"
#include "xiicps.h"
#include "xil_io.h"
#include "xparameters.h"
#include "xstatus.h"
#include "xuartps.h"
}

#include <atomic>
#include <cstring>

#include "hal/board.hpp"
#include "hal/wait.hpp"
#if EP_ZYNQMP_R5_BRINGUP
#include "hal/irq.hpp"
#include "imu_core_regs.hpp"
extern "C" {
#include "xcanps.h"
#include "xuartlite.h"
}
#endif

#ifdef SDT
#define EP_ZYNQMP_R5_KEY(dev, n) XPAR_##dev##_##n##_BASEADDR
#else
#define EP_ZYNQMP_R5_KEY(dev, n) XPAR_##dev##_##n##_DEVICE_ID
#endif

#ifndef EP_ZYNQMP_R5_GPIO
#define EP_ZYNQMP_R5_GPIO EP_ZYNQMP_R5_KEY(XGPIOPS, 0)
#endif
#ifndef EP_ZYNQMP_R5_CONSOLE_UART
#define EP_ZYNQMP_R5_CONSOLE_UART EP_ZYNQMP_R5_KEY(XUARTPS, 1)
#endif
#ifndef EP_ZYNQMP_R5_SENSOR_I2C
#define EP_ZYNQMP_R5_SENSOR_I2C EP_ZYNQMP_R5_KEY(XIICPS, 1)
#endif
#ifndef EP_ZYNQMP_R5_I2C_SCLK_HZ
#define EP_ZYNQMP_R5_I2C_SCLK_HZ 100000u
#endif
#ifndef EP_ZYNQMP_R5_LED_STATUS
#define EP_ZYNQMP_R5_LED_STATUS 23u
#endif
#ifndef EP_ZYNQMP_R5_BRINGUP
#define EP_ZYNQMP_R5_BRINGUP 0   // 1: tài nguyên bring-up (products/hw_bringup) – xem khối "Bring-up" bên dưới
#endif
#ifndef EP_ZYNQMP_R5_LED_ALARM
#if EP_ZYNQMP_R5_BRINGUP
#define EP_ZYNQMP_R5_LED_ALARM 0xFFFFFFFFu   // EMIO dành cho DI/DO -> không có LED cảnh báo (đặt số chân nếu có)
#else
#define EP_ZYNQMP_R5_LED_ALARM 78u
#endif
#endif
#ifndef EP_ZYNQMP_R5_BUTTON
#define EP_ZYNQMP_R5_BUTTON 22u
#endif
// EEPROM lưu tham số (đặt EP_ZYNQMP_R5_EEPROM_ADDR = 0 để tắt)
#ifndef EP_ZYNQMP_R5_EEPROM_ADDR
#define EP_ZYNQMP_R5_EEPROM_ADDR 0x54u
#endif
#ifndef EP_ZYNQMP_R5_EEPROM_SIZE
#define EP_ZYNQMP_R5_EEPROM_SIZE 1024u       // M24C08
#endif
#ifndef EP_ZYNQMP_R5_EEPROM_PAGE
#define EP_ZYNQMP_R5_EEPROM_PAGE 16u
#endif
#ifndef EP_ZYNQMP_R5_EEPROM_ADDR_BYTES
#define EP_ZYNQMP_R5_EEPROM_ADDR_BYTES 1u    // 1: 24C01..24C16 (bit khối trong địa chỉ thiết bị); 2: 24C32+
#endif
#ifndef EP_ZYNQMP_R5_I2C_MUX_ADDR
#define EP_ZYNQMP_R5_I2C_MUX_ADDR 0x74u      // 0 = không có mux
#endif
#ifndef EP_ZYNQMP_R5_EEPROM_MUX_MASK
#define EP_ZYNQMP_R5_EEPROM_MUX_MASK 0x01u   // kênh 0
#endif
// Vùng của EEPROM dành cho tham số (ParamStore chỉ thấy và chỉ xóa vùng này; phần còn lại của chip – thông tin
// board, số serial... – không bị đụng tới). Mặc định: cả chip.
//   EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET : byte đầu tiên của vùng (địa chỉ trong chip)
//   EP_ZYNQMP_R5_EEPROM_PARAM_SIZE   : cỡ vùng (byte); 0 = tới hết chip. Vùng nhỏ -> param save nhanh hơn
//                                      (save xóa cả vùng: ~5 ms mỗi 16 byte)
#ifndef EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET
#define EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET 0u
#endif
#ifndef EP_ZYNQMP_R5_EEPROM_PARAM_SIZE
#define EP_ZYNQMP_R5_EEPROM_PARAM_SIZE 0u
#endif

// ---------------------------------------------------------------- Bring-up (EP_ZYNQMP_R5_BRINGUP = 1)
// Mặc định theo design: core mux trong PL là MA TRẬN hai chiều nối core UART (side A, 16) với cổng serial (side B, 20):
//   thanh ghi A_RX[k] (k = core UART) = cổng side B có chân RX nối vào RX của core k
//   thanh ghi B_TX[b] (b = cổng, nằm liền sau 16 thanh ghi A_RX) = core UART có TX nối ra TX của cổng b
// Nối core k <-> cổng b (hai chiều): A_RX[k] = b, B_TX[b] = k (UartCrossbar::connect).
// Cổng có luồng liên tục có UART riêng, firmware nối lúc khởi động: GNSS (cổng 1) <-> AXI UART Lite #2, giao diện
// (cổng 4) <-> AXI UART Lite #1. Các cổng LOOPBACK dùng chung PS UART0: mỗi lần thử nối UART0 <-> cổng đó.
// DI/DO trên EMIO; 2 IMU qua core giải mã HDLC (AXI-Lite + ngắt,
// bản đồ thanh ghi: imu_core_regs.hpp). Địa chỉ/ngắt của IP trong PL BẮT BUỘC đặt bằng -D (từ xparameters.h).
#if EP_ZYNQMP_R5_BRINGUP
#ifndef EP_ZYNQMP_R5_SERIAL_COUNT
#define EP_ZYNQMP_R5_SERIAL_COUNT 12u
#endif
#ifndef EP_ZYNQMP_R5_SERIAL_UART
#define EP_ZYNQMP_R5_SERIAL_UART EP_ZYNQMP_R5_KEY(XUARTPS, 0)   // UART PS dùng chung sau mux
#endif
#ifdef EP_ZYNQMP_R5_UART_MUX_ADDR
#error "EP_ZYNQMP_R5_UART_MUX_ADDR đã thay bằng EP_ZYNQMP_R5_UART_XBAR_BASE (base của ma trận A_RX/B_TX)"
#endif
#ifndef EP_ZYNQMP_R5_UART_XBAR_BASE
#error "EP_ZYNQMP_R5_BRINGUP: đặt EP_ZYNQMP_R5_UART_XBAR_BASE = địa chỉ base AXI của core mux (thanh ghi A_RX[0])"
#endif
#ifndef EP_ZYNQMP_R5_XBAR_A_COUNT
#define EP_ZYNQMP_R5_XBAR_A_COUNT 16u   // số core UART (side A) = số thanh ghi A_RX
#endif
#ifndef EP_ZYNQMP_R5_XBAR_B_COUNT
#define EP_ZYNQMP_R5_XBAR_B_COUNT 20u   // số cổng serial (side B) = số thanh ghi B_TX
#endif
#ifndef EP_ZYNQMP_R5_XBAR_STRIDE
#define EP_ZYNQMP_R5_XBAR_STRIDE 4u     // byte giữa hai thanh ghi liên tiếp
#endif
#ifndef EP_ZYNQMP_R5_XBAR_UART0
#define EP_ZYNQMP_R5_XBAR_UART0 0u      // chỉ số side A của PS UART0 (UART chung của các cổng loopback)
#endif
#ifndef EP_ZYNQMP_R5_XBAR_UARTLITE
#define EP_ZYNQMP_R5_XBAR_UARTLITE 1u   // chỉ số side A của AXI UART Lite #1 (giao diện)
#endif
#ifndef EP_ZYNQMP_R5_XBAR_UARTLITE2
#define EP_ZYNQMP_R5_XBAR_UARTLITE2 2u  // chỉ số side A của AXI UART Lite #2 (GNSS)
#endif
#ifndef EP_ZYNQMP_R5_XBAR_PORT0
#define EP_ZYNQMP_R5_XBAR_PORT0 0u      // cổng logic i = cổng side B (XBAR_PORT0 + i)
#endif
// (tùy chọn) EP_ZYNQMP_R5_XBAR_TX_IDLE: giá trị B_TX của cổng loopback vừa thử xong (ngắt TX của UART0 khỏi cổng đó).
// Không đặt: TX của UART0 vẫn nối ra các cổng đã thử trước (vô hại cho kết quả: RX chỉ nhận từ cổng đang thử).
// Cổng có UART riêng (không qua mux). Baudrate của AXI UART Lite cố định lúc tổng hợp IP (open() không đổi được).
#ifndef EP_ZYNQMP_R5_UARTLITE_PORT
#define EP_ZYNQMP_R5_UARTLITE_PORT 4    // cổng logic (0..11) dùng AXI UART Lite #1 (giao diện, cổng thứ 5); -1 = không
#endif
#ifndef EP_ZYNQMP_R5_UARTLITE
#define EP_ZYNQMP_R5_UARTLITE EP_ZYNQMP_R5_KEY(XUARTLITE, 0)
#endif
#ifndef EP_ZYNQMP_R5_UARTLITE2_PORT
#define EP_ZYNQMP_R5_UARTLITE2_PORT 1   // cổng logic dùng AXI UART Lite #2 (máy thu GNSS); -1 = không
#endif
#ifndef EP_ZYNQMP_R5_UARTLITE2
#define EP_ZYNQMP_R5_UARTLITE2 EP_ZYNQMP_R5_KEY(XUARTLITE, 1)
#endif
#ifndef EP_ZYNQMP_R5_EMIO_PIN0
#define EP_ZYNQMP_R5_EMIO_PIN0 78u      // số chân XGpioPs của EMIO 0 (ZynqMP: bank 3 bắt đầu ở 78)
#endif
#ifndef EP_ZYNQMP_R5_DI_EMIO
#define EP_ZYNQMP_R5_DI_EMIO 0u         // DI i = EMIO (DI_EMIO + i)
#endif
#ifndef EP_ZYNQMP_R5_DI_COUNT
#define EP_ZYNQMP_R5_DI_COUNT 15u
#endif
#ifndef EP_ZYNQMP_R5_DO_EMIO
#define EP_ZYNQMP_R5_DO_EMIO 15u        // DO i = EMIO (DO_EMIO + i)
#endif
#ifndef EP_ZYNQMP_R5_DO_COUNT
#define EP_ZYNQMP_R5_DO_COUNT 19u
#endif
#ifndef EP_ZYNQMP_R5_IMU0_BASE
#define EP_ZYNQMP_R5_IMU0_BASE 0u       // base AXI-Lite của core giải mã IMU 0; 0 = không có
#endif
#ifndef EP_ZYNQMP_R5_IMU0_IRQ
#define EP_ZYNQMP_R5_IMU0_IRQ 0u        // ID ngắt GIC (XPAR_FABRIC_..._INTR); 0 = thăm dò thanh ghi
#endif
#ifndef EP_ZYNQMP_R5_IMU1_BASE
#define EP_ZYNQMP_R5_IMU1_BASE 0u
#endif
#ifndef EP_ZYNQMP_R5_IMU1_IRQ
#define EP_ZYNQMP_R5_IMU1_IRQ 0u
#endif
// CAN của PS (XCanPs, thăm dò FIFO) – mặc định CAN0; clock tham chiếu CAN để tính bit timing.
#ifndef EP_ZYNQMP_R5_CAN0
#define EP_ZYNQMP_R5_CAN0 EP_ZYNQMP_R5_KEY(XCANPS, 0)
#endif
#ifndef EP_ZYNQMP_R5_CAN_CLK_HZ
#ifdef XPAR_XCANPS_0_CAN_CLK_FREQ_HZ
#define EP_ZYNQMP_R5_CAN_CLK_HZ XPAR_XCANPS_0_CAN_CLK_FREQ_HZ
#else
#define EP_ZYNQMP_R5_CAN_CLK_HZ 100000000u
#endif
#endif
static_assert(EP_ZYNQMP_R5_SERIAL_COUNT >= 1 && EP_ZYNQMP_R5_SERIAL_COUNT <= 16, "EP_ZYNQMP_R5_SERIAL_COUNT: 1..16");
static_assert(EP_ZYNQMP_R5_XBAR_PORT0 + EP_ZYNQMP_R5_SERIAL_COUNT <= EP_ZYNQMP_R5_XBAR_B_COUNT,
              "cổng logic vượt quá số cổng side B của core mux");
static_assert(EP_ZYNQMP_R5_XBAR_UART0 < EP_ZYNQMP_R5_XBAR_A_COUNT && EP_ZYNQMP_R5_XBAR_UARTLITE < EP_ZYNQMP_R5_XBAR_A_COUNT &&
                  EP_ZYNQMP_R5_XBAR_UARTLITE2 < EP_ZYNQMP_R5_XBAR_A_COUNT &&
                  EP_ZYNQMP_R5_XBAR_UART0 != EP_ZYNQMP_R5_XBAR_UARTLITE &&
                  EP_ZYNQMP_R5_XBAR_UART0 != EP_ZYNQMP_R5_XBAR_UARTLITE2 &&
                  EP_ZYNQMP_R5_XBAR_UARTLITE != EP_ZYNQMP_R5_XBAR_UARTLITE2,
              "chỉ số side A của các core UART phải khác nhau và < EP_ZYNQMP_R5_XBAR_A_COUNT");
static_assert(static_cast<long>(EP_ZYNQMP_R5_UARTLITE_PORT) < static_cast<long>(EP_ZYNQMP_R5_SERIAL_COUNT) &&
                  static_cast<long>(EP_ZYNQMP_R5_UARTLITE2_PORT) < static_cast<long>(EP_ZYNQMP_R5_SERIAL_COUNT) &&
                  (static_cast<long>(EP_ZYNQMP_R5_UARTLITE_PORT) < 0 ||
                   static_cast<long>(EP_ZYNQMP_R5_UARTLITE_PORT) != static_cast<long>(EP_ZYNQMP_R5_UARTLITE2_PORT)),
              "EP_ZYNQMP_R5_UARTLITE_PORT / _UARTLITE2_PORT: chỉ số cổng khác nhau, < EP_ZYNQMP_R5_SERIAL_COUNT");
static_assert(EP_ZYNQMP_R5_CONSOLE_UART != EP_ZYNQMP_R5_SERIAL_UART,
              "console và các cổng sau mux không được dùng chung một PS UART (đổi EP_ZYNQMP_R5_CONSOLE_UART)");
static_assert(EP_ZYNQMP_R5_DI_COUNT <= 32 && EP_ZYNQMP_R5_DO_COUNT <= 32, "DI/DO: tối đa 32 kênh mỗi loại");
static_assert(EP_ZYNQMP_R5_DI_EMIO + EP_ZYNQMP_R5_DI_COUNT <= EP_ZYNQMP_R5_DO_EMIO ||
                  EP_ZYNQMP_R5_DO_EMIO + EP_ZYNQMP_R5_DO_COUNT <= EP_ZYNQMP_R5_DI_EMIO,
              "vùng EMIO của DI và DO chồng nhau");
static_assert(EP_ZYNQMP_R5_DI_EMIO + EP_ZYNQMP_R5_DI_COUNT <= 96 && EP_ZYNQMP_R5_DO_EMIO + EP_ZYNQMP_R5_DO_COUNT <= 96,
              "ZynqMP có 96 EMIO");
#endif

static_assert(EP_ZYNQMP_R5_EEPROM_PAGE >= 1 && EP_ZYNQMP_R5_EEPROM_PAGE <= 64,
              "EP_ZYNQMP_R5_EEPROM_PAGE: 1..64 (chip có trang lớn hơn: đặt 64 – vẫn đúng vì chia hết)");
static_assert(EP_ZYNQMP_R5_EEPROM_ADDR_BYTES == 1 || EP_ZYNQMP_R5_EEPROM_ADDR_BYTES == 2,
              "EP_ZYNQMP_R5_EEPROM_ADDR_BYTES: 1 (24C01..24C16) hoặc 2 (24C32+)");
static_assert(EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET < EP_ZYNQMP_R5_EEPROM_SIZE,
              "EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET phải nhỏ hơn EP_ZYNQMP_R5_EEPROM_SIZE");
static_assert(EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET + EP_ZYNQMP_R5_EEPROM_PARAM_SIZE <= EP_ZYNQMP_R5_EEPROM_SIZE,
              "vùng tham số vượt quá EP_ZYNQMP_R5_EEPROM_SIZE");

namespace hal {

namespace {

using core::Status;
#ifdef SDT
using Key = UINTPTR;
#else
using Key = u16;
#endif

// Chờ ~1 ms: nhường CPU nếu target đã cài hàm chờ, ngược lại quay chờ bằng BSP.
void wait_1ms() {
    if (!wait_ms(1)) usleep(1000);
}

// ---------------------------------------------------------------- GPIO
class PsGpio final : public IGpio {
public:
    static constexpr u32 kNone = 0xFFFFFFFFu;
    PsGpio() = default;
    PsGpio(XGpioPs& dev, const bool& ready, u32 pin) { bind(dev, ready, pin); }
    void bind(XGpioPs& dev, const bool& ready, u32 pin) {
        dev_   = &dev;
        ready_ = &ready;
        pin_   = pin;
    }
    bool present() const { return dev_ != nullptr && pin_ != kNone; }

    Status configure(PinMode mode) override {
        if (!ok()) return Status::NotSupported;
        output_ = mode == PinMode::Output || mode == PinMode::OutputOpenDrain;
        // Pull-up/pull-down của MIO do psu_init (FSBL) cấu hình, không qua driver GPIO.
        XGpioPs_SetDirectionPin(dev_, pin_, output_ ? 1u : 0u);
        XGpioPs_SetOutputEnablePin(dev_, pin_, output_ ? 1u : 0u);
        return Status::Ok;
    }
    Status write(bool level) override {
        if (!ok() || !output_) return Status::NotSupported;
        XGpioPs_WritePin(dev_, pin_, level ? 1u : 0u);
        return Status::Ok;
    }
    bool read() const override { return ok() && XGpioPs_ReadPin(dev_, pin_) != 0; }

private:
    bool ok() const { return present() && *ready_; }
    XGpioPs* dev_        = nullptr;
    const bool* ready_   = nullptr;
    u32 pin_             = kNone;
    bool output_         = false;
};

// ---------------------------------------------------------------- UART
class PsUart final : public IUart {
public:
    explicit PsUart(Key key) : key_(key) {}

    Status open(const UartConfig& cfg) override {
        XUartPs_Config* c = XUartPs_LookupConfig(key_);
        if (c == nullptr || XUartPs_CfgInitialize(&dev_, c, c->BaseAddress) != XST_SUCCESS) return Status::NotFound;
        XUartPsFormat f{};
        f.BaudRate = cfg.baudrate;
        f.DataBits = cfg.data_bits == 7 ? XUARTPS_FORMAT_7_BITS : cfg.data_bits == 6 ? XUARTPS_FORMAT_6_BITS
                                                                                     : XUARTPS_FORMAT_8_BITS;
        f.Parity   = cfg.parity == UartConfig::Parity::Even  ? XUARTPS_FORMAT_EVEN_PARITY
                   : cfg.parity == UartConfig::Parity::Odd   ? XUARTPS_FORMAT_ODD_PARITY
                                                             : XUARTPS_FORMAT_NO_PARITY;
        f.StopBits = cfg.stop_bits == 2 ? XUARTPS_FORMAT_2_STOP_BIT : XUARTPS_FORMAT_1_STOP_BIT;
        if (XUartPs_SetDataFormat(&dev_, &f) != XST_SUCCESS) return Status::InvalidArg;
        XUartPs_SetOperMode(&dev_, XUARTPS_OPER_MODE_NORMAL);
        ready_ = true;
        return Status::Ok;
    }
    void close() override { ready_ = false; }

    // Polled: XUartPs_Send/Recv chỉ đẩy/lấy từ FIFO rồi trả về ngay.
    std::size_t write(const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override {
        if (!ready_) return 0;
        std::size_t sent = 0;
        for (std::uint32_t waited = 0; sent < len;) {
            sent += XUartPs_Send(&dev_, const_cast<u8*>(data + sent), static_cast<u32>(len - sent));
            if (sent >= len || waited++ >= timeout_ms) break;
            wait_1ms();   // FIFO TX đầy: chờ
        }
        return sent;
    }
    std::size_t read(std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override {
        if (!ready_) {
            for (std::uint32_t i = 0; i < timeout_ms; ++i) wait_1ms();
            return 0;
        }
        for (std::uint32_t waited = 0;; ++waited) {
            const u32 n = XUartPs_Recv(&dev_, data, static_cast<u32>(len));
            if (n > 0 || waited >= timeout_ms) return n;
            wait_1ms();
        }
    }

private:
    Key key_;
    XUartPs dev_{};
    bool ready_ = false;
};

// ----------------------------------------------------------------- I2C
// Dùng chung được giữa nhiều thread (vd. cảm biến ở thread nghiệp vụ + EEPROM ở thread CLI):
// khóa giữ trọn một giao dịch (kể cả bước chọn kênh mux) – spin rồi nhường CPU qua hal::wait_ms.
class PsI2c final : public II2c {
public:
    class Guard {
    public:
        explicit Guard(PsI2c& bus) : bus_(bus) {
            while (bus_.busy_.test_and_set(std::memory_order_acquire)) wait_1ms();
        }
        ~Guard() { bus_.busy_.clear(std::memory_order_release); }
        Guard(const Guard&)            = delete;
        Guard& operator=(const Guard&) = delete;

    private:
        PsI2c& bus_;
    };

    explicit PsI2c(Key key) : key_(key) {}

    Status open(std::uint32_t sclk_hz) {
        XIicPs_Config* c = XIicPs_LookupConfig(key_);
        if (c == nullptr || XIicPs_CfgInitialize(&dev_, c, c->BaseAddress) != XST_SUCCESS) return Status::NotFound;
        if (XIicPs_SetSClk(&dev_, sclk_hz) != XST_SUCCESS) return Status::InvalidArg;
        ready_ = true;
        return Status::Ok;
    }

    Status write(std::uint8_t addr, const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override {
        Guard g(*this);
        return send(addr, data, len, timeout_ms);
    }
    Status read(std::uint8_t addr, std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override {
        Guard g(*this);
        return recv(addr, data, len, timeout_ms);
    }
    Status write_read(std::uint8_t addr, const std::uint8_t* tx, std::size_t tx_len, std::uint8_t* rx,
                      std::size_t rx_len, std::uint32_t timeout_ms) override {
        Guard g(*this);
        return send_recv(addr, tx, tx_len, rx, rx_len, timeout_ms);
    }

    // Thao tác thô – người gọi phải giữ Guard (dùng bởi Eeprom24Storage)
    Status send(std::uint8_t addr, const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
        if (!ready_) return Status::NotSupported;
        if (!wait_idle(timeout_ms)) return Status::Timeout;
        return XIicPs_MasterSendPolled(&dev_, const_cast<u8*>(data), static_cast<s32>(len), addr) == XST_SUCCESS
                   ? Status::Ok : Status::Error;   // NACK / mất trọng tài
    }
    Status recv(std::uint8_t addr, std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) {
        if (!ready_) return Status::NotSupported;
        if (!wait_idle(timeout_ms)) return Status::Timeout;
        return XIicPs_MasterRecvPolled(&dev_, data, static_cast<s32>(len), addr) == XST_SUCCESS ? Status::Ok
                                                                                             : Status::Error;
    }
    Status send_recv(std::uint8_t addr, const std::uint8_t* tx, std::size_t tx_len, std::uint8_t* rx,
                     std::size_t rx_len, std::uint32_t timeout_ms) {
        if (!ready_) return Status::NotSupported;
        if (!wait_idle(timeout_ms)) return Status::Timeout;
        // Repeated start giữa phần ghi địa chỉ thanh ghi và phần đọc (theo cách dùng của driver Xilinx)
        XIicPs_SetOptions(&dev_, XIICPS_REP_START_OPTION);
        const s32 st = XIicPs_MasterSendPolled(&dev_, const_cast<u8*>(tx), static_cast<s32>(tx_len), addr);
        XIicPs_ClearOptions(&dev_, XIICPS_REP_START_OPTION);
        if (st != XST_SUCCESS) return Status::Error;
        return XIicPs_MasterRecvPolled(&dev_, rx, static_cast<s32>(rx_len), addr) == XST_SUCCESS ? Status::Ok
                                                                                                : Status::Error;
    }

private:
    bool wait_idle(std::uint32_t timeout_ms) {
        for (std::uint32_t waited = 0; XIicPs_BusIsBusy(&dev_); ++waited) {
            if (waited >= timeout_ms) return false;
            wait_1ms();
        }
        return true;
    }

    Key key_;
    XIicPs dev_{};
    bool ready_ = false;
    std::atomic_flag busy_ = ATOMIC_FLAG_INIT;
};

// ------------------------------------------------------- EEPROM 24Cxx
class Eeprom24Storage final : public INvStorage {
public:
    // chip_size: cả chip; [base, base + size) là vùng INvStorage (offset 0 của storage = byte `base` của chip).
    Eeprom24Storage(PsI2c& bus, std::uint8_t addr, std::size_t chip_size, std::size_t page, std::uint8_t addr_bytes,
                    std::uint8_t mux_addr, std::uint8_t mux_mask, std::size_t base, std::size_t size)
        : bus_(bus), addr_(addr), base_(base), size_(size != 0 ? size : chip_size - base), page_(page),
          addr_bytes_(addr_bytes), mux_addr_(mux_addr), mux_mask_(mux_mask) {}

    std::size_t size() const override { return size_; }

    Status read(std::size_t offset, void* data, std::size_t len) override {
        if (offset > size_ || len > size_ - offset) return Status::OutOfRange;
        offset += base_;   // địa chỉ trong chip
        PsI2c::Guard g(bus_);
        Status st = select_mux();
        auto* out = static_cast<std::uint8_t*>(data);
        while (core::is_ok(st) && len > 0) {
            // 1 byte địa chỉ: không đọc vượt khối 256 byte (bit khối nằm trong địa chỉ thiết bị)
            const std::size_t chunk = addr_bytes_ == 1 ? min(len, 256u - (offset & 0xFFu)) : len;
            std::uint8_t a[2];
            st = bus_.send_recv(device(offset), a, encode(offset, a), out, chunk, 50);
            offset += chunk;
            out += chunk;
            len -= chunk;
        }
        return st;
    }

    Status write(std::size_t offset, const void* data, std::size_t len) override {
        if (offset > size_ || len > size_ - offset) return Status::OutOfRange;
        offset += base_;   // địa chỉ trong chip
        PsI2c::Guard g(bus_);
        Status st     = select_mux();
        const auto* p = static_cast<const std::uint8_t*>(data);
        while (core::is_ok(st) && len > 0) {
            const std::size_t chunk = min(len, page_ - (offset % page_));   // không ghi vượt ranh giới trang
            std::uint8_t buf[2 + 64];
            const std::size_t a = encode(offset, buf);
            std::memcpy(buf + a, p, chunk);
            st = bus_.send(device(offset), buf, a + chunk, 50);
            if (core::is_ok(st)) st = wait_write_cycle(offset);
            offset += chunk;
            p += chunk;
            len -= chunk;
        }
        return st;
    }

    Status erase() override {   // chỉ vùng tham số
        std::uint8_t blank[16];
        std::memset(blank, 0xFF, sizeof(blank));
        for (std::size_t off = 0; off < size_; off += sizeof(blank)) {
            const Status st = write(off, blank, min(sizeof(blank), size_ - off));
            if (!core::is_ok(st)) return st;
        }
        return Status::Ok;
    }

private:
    static std::size_t min(std::size_t a, std::size_t b) { return a < b ? a : b; }

    std::uint8_t device(std::size_t offset) const {
        return addr_bytes_ == 1 ? static_cast<std::uint8_t>(addr_ | ((offset >> 8) & 0x07u)) : addr_;
    }
    std::size_t encode(std::size_t offset, std::uint8_t* out) const {
        if (addr_bytes_ == 1) {
            out[0] = static_cast<std::uint8_t>(offset & 0xFFu);
            return 1;
        }
        out[0] = static_cast<std::uint8_t>((offset >> 8) & 0xFFu);
        out[1] = static_cast<std::uint8_t>(offset & 0xFFu);
        return 2;
    }
    Status select_mux() {
        if (mux_addr_ == 0) return Status::Ok;
        return bus_.send(mux_addr_, &mux_mask_, 1, 50);
    }
    // Sau khi ghi, EEPROM không ACK cho tới khi xong chu kỳ ghi nội bộ (~5 ms): thăm dò ACK tối đa 20 ms.
    Status wait_write_cycle(std::size_t offset) {
        std::uint8_t a[2];
        const std::size_t n = encode(offset, a);
        for (int i = 0; i < 20; ++i) {
            if (core::is_ok(bus_.send(device(offset), a, n, 5))) return Status::Ok;
            wait_1ms();
        }
        return Status::Timeout;
    }

    PsI2c& bus_;
    std::uint8_t addr_;
    std::size_t base_;
    std::size_t size_;
    std::size_t page_;
    std::uint8_t addr_bytes_;
    std::uint8_t mux_addr_;
    std::uint8_t mux_mask_;
};

#if EP_ZYNQMP_R5_BRINGUP
// --------------------------------------------------- AXI UART Lite (PL)
// Baudrate cố định lúc tổng hợp (XUartLite_Config::BaudRate): open() không đổi được tốc độ.
class AxiUartLite final : public IUart {
public:
    explicit AxiUartLite(Key key) : key_(key) {}

    Status open(const UartConfig& /*cfg*/) override {
        XUartLite_Config* c = XUartLite_LookupConfig(key_);
        if (c == nullptr || XUartLite_CfgInitialize(&dev_, c, c->RegBaseAddr) != XST_SUCCESS) return Status::NotFound;
        XUartLite_ResetFifos(&dev_);
        ready_ = true;
        return Status::Ok;
    }
    void close() override { ready_ = false; }
    std::size_t write(const std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override {
        if (!ready_) return 0;
        std::size_t sent = 0;
        for (std::uint32_t waited = 0; sent < len;) {
            sent += XUartLite_Send(&dev_, const_cast<u8*>(data + sent), static_cast<unsigned>(len - sent));
            if (sent >= len || waited++ >= timeout_ms) break;
            wait_1ms();   // FIFO TX (16 byte) đầy
        }
        return sent;
    }
    std::size_t read(std::uint8_t* data, std::size_t len, std::uint32_t timeout_ms) override {
        if (!ready_) {
            for (std::uint32_t i = 0; i < timeout_ms; ++i) wait_1ms();
            return 0;
        }
        for (std::uint32_t waited = 0;; ++waited) {
            const unsigned n = XUartLite_Recv(&dev_, data, static_cast<unsigned>(len));
            if (n > 0 || waited >= timeout_ms) return n;
            wait_1ms();
        }
    }

private:
    Key key_;
    XUartLite dev_{};
    bool ready_ = false;
};

// ------------------------------------------------------------- CAN (PS)
// Thăm dò FIFO (64 khung RX): ở 78,85 kbit/s một khung ~1,6 ms -> nhịp đọc 1 ms đủ.
class PsCan final : public ICan {
public:
    explicit PsCan(Key key) : key_(key) {}

    Status open(const CanConfig& cfg) override {
        CanTiming t;   // XCanPs: BRP 1..256, TS1 1..16, TS2 1..8, SJW 1..4
        if (!can_bit_timing(EP_ZYNQMP_R5_CAN_CLK_HZ, cfg.bitrate, t)) return Status::InvalidArg;
        XCanPs_Config* c = XCanPs_LookupConfig(key_);
        if (c == nullptr || XCanPs_CfgInitialize(&dev_, c, c->BaseAddr) != XST_SUCCESS) return Status::NotFound;
        XCanPs_EnterMode(&dev_, XCANPS_MODE_CONFIG);
        while (XCanPs_GetMode(&dev_) != XCANPS_MODE_CONFIG) {}
        XCanPs_SetBaudRatePrescaler(&dev_, static_cast<u8>(t.prescaler - 1));
        XCanPs_SetBitTiming(&dev_, static_cast<u8>(t.sjw - 1), static_cast<u8>(t.tseg2 - 1), static_cast<u8>(t.tseg1 - 1));
        const u8 mode = cfg.listen_only ? XCANPS_MODE_SNOOP : XCANPS_MODE_NORMAL;
        XCanPs_EnterMode(&dev_, mode);
        for (int i = 0; i < 100 && XCanPs_GetMode(&dev_) != mode; ++i) wait_1ms();   // chờ đồng bộ bus (11 bit lặn)
        bitrate_ = t.actual;
        ready_   = XCanPs_GetMode(&dev_) == mode;
        return ready_ ? Status::Ok : Status::Timeout;
    }
    void close() override {
        if (ready_) XCanPs_EnterMode(&dev_, XCANPS_MODE_CONFIG);
        ready_ = false;
    }

    Status write(const CanFrame& f, std::uint32_t timeout_ms) override {
        if (!ready_) return Status::NotSupported;
        if (state() == CanBusState::BusOff) return Status::Error;
        for (std::uint32_t waited = 0; XCanPs_IsTxFifoFull(&dev_); ++waited) {
            if (waited >= timeout_ms) return Status::Timeout;
            wait_1ms();
        }
        u32 frame[4];
        frame[0] = f.extended ? XCanPs_CreateIdValue((f.id >> 18) & 0x7FFu, 1u, 1u, f.id & 0x3FFFFu, f.rtr ? 1u : 0u)
                              : XCanPs_CreateIdValue(f.id & 0x7FFu, f.rtr ? 1u : 0u, 0u, 0u, 0u);
        const u32 len = f.len > 8 ? 8u : f.len;
        frame[1]      = XCanPs_CreateDlcValue(len);
        frame[2]      = pack(f.data);       // DW1: DB0 ở bit 31:24 ... DB3 ở bit 7:0
        frame[3]      = pack(f.data + 4);   // DW2: DB4..DB7
        return XCanPs_Send(&dev_, frame) == XST_SUCCESS ? Status::Ok : Status::Busy;
    }

    Status read(CanFrame& f, std::uint32_t timeout_ms) override {
        if (!ready_) return Status::NotSupported;
        for (std::uint32_t waited = 0; XCanPs_IsRxEmpty(&dev_); ++waited) {
            if (waited >= timeout_ms) return Status::Timeout;
            wait_1ms();
        }
        u32 frame[4];
        if (XCanPs_Recv(&dev_, frame) != XST_SUCCESS) return Status::Error;
        f.extended = (frame[0] & XCANPS_IDR_IDE_MASK) != 0;
        const u32 id1 = (frame[0] & XCANPS_IDR_ID1_MASK) >> XCANPS_IDR_ID1_SHIFT;
        if (f.extended) {
            f.id  = (id1 << 18) | ((frame[0] & XCANPS_IDR_ID2_MASK) >> XCANPS_IDR_ID2_SHIFT);
            f.rtr = (frame[0] & XCANPS_IDR_RTR_MASK) != 0;
        } else {
            f.id  = id1;
            f.rtr = (frame[0] & XCANPS_IDR_SRR_MASK) != 0;
        }
        const u32 dlc = (frame[1] & XCANPS_DLCR_DLC_MASK) >> XCANPS_DLCR_DLC_SHIFT;
        f.len         = static_cast<std::uint8_t>(dlc > 8 ? 8 : dlc);
        unpack(frame[2], f.data);
        unpack(frame[3], f.data + 4);
        return Status::Ok;
    }

    CanStatus status() const override {
        CanStatus s;
        s.bitrate = bitrate_;
        if (!ready_) return s;   // Stopped
        u8 rx = 0, tx = 0;
        XCanPs_GetBusErrorCounter(const_cast<XCanPs*>(&dev_), &rx, &tx);
        s.rx_errors = rx;
        s.tx_errors = tx;
        s.state     = state();
        return s;
    }

private:
    static u32 pack(const std::uint8_t* d) {
        return (static_cast<u32>(d[0]) << 24) | (static_cast<u32>(d[1]) << 16) | (static_cast<u32>(d[2]) << 8) | d[3];
    }
    static void unpack(u32 w, std::uint8_t* d) {
        d[0] = static_cast<std::uint8_t>(w >> 24);
        d[1] = static_cast<std::uint8_t>(w >> 16);
        d[2] = static_cast<std::uint8_t>(w >> 8);
        d[3] = static_cast<std::uint8_t>(w);
    }
    CanBusState state() const {
        const u32 sr = XCanPs_ReadReg(dev_.CanConfig.BaseAddr, XCANPS_SR_OFFSET);
        switch ((sr & XCANPS_SR_ESTAT_MASK) >> XCANPS_SR_ESTAT_SHIFT) {   // 01 active, 11 passive, 10 bus-off, 00 config
            case 1:  return (sr & XCANPS_SR_ERRWRN_MASK) != 0 ? CanBusState::Warning : CanBusState::Active;
            case 3:  return CanBusState::Passive;
            case 2:  return CanBusState::BusOff;
            default: return CanBusState::Stopped;
        }
    }

    Key key_;
    XCanPs dev_{};
    volatile bool ready_ = false;
    std::uint32_t bitrate_ = 0;
};

// ----------------------------------------- core mux = ma trận UART <-> cổng (PL, AXI)
class UartCrossbar {
public:
    // Nối hai chiều core UART `uart` (side A) <-> cổng `port` (side B).
    static void connect(u32 uart, u32 port) {
        write(uart, port);                               // A_RX[uart] = port : RX của core <- chân RX của cổng
        write(EP_ZYNQMP_R5_XBAR_A_COUNT + port, uart);   // B_TX[port] = uart : chân TX của cổng <- TX của core
    }
    static void set_tx(u32 port, u32 uart_or_idle) { write(EP_ZYNQMP_R5_XBAR_A_COUNT + port, uart_or_idle); }

private:
    static void write(u32 index, u32 value) {
        Xil_Out32(static_cast<UINTPTR>(EP_ZYNQMP_R5_UART_XBAR_BASE) + index * EP_ZYNQMP_R5_XBAR_STRIDE, value);
    }
};

// Các cổng loopback dùng chung PS UART0: "kênh" = cổng logic; select() nối UART0 <-> cổng đó trong ma trận.
class UartChannelMux final : public ISerialMux {
public:
    std::size_t channels() const override { return EP_ZYNQMP_R5_SERIAL_COUNT; }
    Status select(std::size_t channel) override {
        if (channel >= channels()) return Status::OutOfRange;
#ifdef EP_ZYNQMP_R5_XBAR_TX_IDLE
        if (current_ >= 0) UartCrossbar::set_tx(port_of(static_cast<std::size_t>(current_)), EP_ZYNQMP_R5_XBAR_TX_IDLE);
#endif
        UartCrossbar::connect(EP_ZYNQMP_R5_XBAR_UART0, port_of(channel));
        current_ = static_cast<int>(channel);
        return Status::Ok;
    }

private:
    static u32 port_of(std::size_t logical) { return static_cast<u32>(EP_ZYNQMP_R5_XBAR_PORT0 + logical); }
    int current_ = -1;   // chỉ đổi khi SerialPortBank giữ khóa nhóm mux
};

// ------------------------------------- core giải mã HDLC/SDLC của IMU (PL)
// Core lo cờ/bit-stuffing/FCS; R5 nhận KHUNG đã giải mã qua cửa sổ dữ liệu AXI-Lite (imu_core_regs.hpp).
// Có ngắt: ISR chép khung vào vòng đệm rồi nhả cửa sổ (core nhận khung kế tiếp ngay); read_frame() lấy từ vòng
// đệm, chờ theo nhịp 1 ms (HAL không dùng đối tượng đồng bộ của RTOS). Không có ngắt (IRQ = 0 hoặc target
// không cài hal::set_irq_connect_function): read_frame() thăm dò STATUS mỗi 1 ms.
class ImuCorePort final : public IHdlcPort {
public:
    ImuCorePort(UINTPTR base, std::uint32_t irq) : base_(base), irq_(irq) {}
    bool present() const { return base_ != 0; }

    Status open(const HdlcConfig& /*cfg*/) override {   // đường truyền (bitrate, mã hóa, FCS) do core cấu hình
        if (base_ == 0) return Status::NotFound;
        reg_write(imucore::kCtrl, 0);
        reg_write(imucore::kStatus, imucore::kStatusW1cMask);   // xóa khung/cờ cũ
        head_ = tail_ = 0;
        if (!irq_connected_ && irq_ != 0) irq_connected_ = connect_irq(irq_, &ImuCorePort::isr, this);
        reg_write(imucore::kCtrl, imucore::kCtrlEnable | (irq_connected_ ? imucore::kCtrlIrqEnable : 0u));
        open_ = true;
        return Status::Ok;
    }
    void close() override {
        open_ = false;
        if (base_ != 0) reg_write(imucore::kCtrl, 0);
    }

    std::size_t read_frame(std::uint8_t* buf, std::size_t cap, std::uint32_t timeout_ms,
                           HdlcFrameStatus* status) override {
        if (!open_) return 0;
        for (std::uint32_t waited = 0;; ++waited) {
            if (!irq_connected_) take_from_core();   // thăm dò
            const std::uint32_t t = tail_.load(std::memory_order_relaxed);
            if (t != head_.load(std::memory_order_acquire)) {
                const Slot& s       = ring_[t % kSlots];
                const std::size_t n = s.len < cap ? s.len : cap;
                std::memcpy(buf, s.data, n);
                if (status != nullptr) {
                    status->crc_error = (s.flags & imucore::kStatusFcsError) != 0;
                    status->aborted   = (s.flags & imucore::kStatusAbort) != 0;
                    status->overrun   = (s.flags & imucore::kStatusOverrun) != 0 || s.len > cap;
                }
                tail_.store(t + 1, std::memory_order_release);
                return n;
            }
            if (waited >= timeout_ms) return 0;
            wait_1ms();
        }
    }
    Status write_frame(const std::uint8_t*, std::size_t, std::uint32_t) override { return Status::NotSupported; }

    std::uint32_t dropped() const { return dropped_.load(); }   // khung bỏ do vòng đệm đầy

private:
    static constexpr std::size_t kSlots = 4;
    struct Slot {
        std::uint16_t len   = 0;
        std::uint32_t flags = 0;
        std::uint8_t data[imucore::kDataBytes];
    };

    static void isr(void* self) { static_cast<ImuCorePort*>(self)->take_from_core(); }

    // ISR (hoặc thread khi thăm dò): một khung trong cửa sổ -> vòng đệm, rồi nhả cửa sổ (hạ ngắt).
    void take_from_core() {
        const u32 st = reg_read(imucore::kStatus);
        if ((st & imucore::kStatusRxReady) == 0) return;
        const std::uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) < kSlots) {
            Slot& s     = ring_[h % kSlots];
            u32 len     = reg_read(imucore::kRxLen);
            if (len > imucore::kDataBytes) len = imucore::kDataBytes;
            for (u32 i = 0; i < len; i += 4) {   // cửa sổ đọc theo word 32 bit, little-endian
                const u32 w = reg_read(imucore::kData + i);
                for (u32 b = 0; b < 4 && i + b < len; ++b) s.data[i + b] = static_cast<std::uint8_t>(w >> (8 * b));
            }
            s.len   = static_cast<std::uint16_t>(len);
            s.flags = st;
            head_.store(h + 1, std::memory_order_release);
        } else {
            dropped_.fetch_add(1, std::memory_order_relaxed);
        }
        reg_write(imucore::kStatus, st & imucore::kStatusW1cMask);   // nhả cửa sổ + xóa cờ đã đọc
    }

    u32 reg_read(u32 off) const { return Xil_In32(base_ + off); }
    void reg_write(u32 off, u32 v) const { Xil_Out32(base_ + off, v); }

    UINTPTR base_;
    std::uint32_t irq_;
    bool irq_connected_ = false;
    volatile bool open_ = false;
    Slot ring_[kSlots]{};
    std::atomic<std::uint32_t> head_{0}, tail_{0};
    std::atomic<std::uint32_t> dropped_{0};
};
#endif

// --------------------------------------------------------------- Board
class ZynqMpR5Board final : public IBoard {
public:
    Status init() override {
        XGpioPs_Config* gc = XGpioPs_LookupConfig(EP_ZYNQMP_R5_GPIO);
        gpio_ready_        = gc != nullptr && XGpioPs_CfgInitialize(&gpio_, gc, gc->BaseAddr) == XST_SUCCESS;
        status_led_.configure(PinMode::Output);
        if (alarm_led_.present()) alarm_led_.configure(PinMode::Output);
        button_.configure(PinMode::InputPullUp);
#if EP_ZYNQMP_R5_BRINGUP
        // Cổng có UART riêng: nối cố định trong ma trận trước khi mở UART (UART0 nối khi thử từng cổng loopback).
        if (static_cast<long>(EP_ZYNQMP_R5_UARTLITE_PORT) >= 0) {
            UartCrossbar::connect(EP_ZYNQMP_R5_XBAR_UARTLITE, EP_ZYNQMP_R5_XBAR_PORT0 + EP_ZYNQMP_R5_UARTLITE_PORT);
        }
        if (static_cast<long>(EP_ZYNQMP_R5_UARTLITE2_PORT) >= 0) {
            UartCrossbar::connect(EP_ZYNQMP_R5_XBAR_UARTLITE2, EP_ZYNQMP_R5_XBAR_PORT0 + EP_ZYNQMP_R5_UARTLITE2_PORT);
        }
        for (std::size_t i = 0; i < EP_ZYNQMP_R5_DI_COUNT; ++i) {
            di_[i].bind(gpio_, gpio_ready_, EP_ZYNQMP_R5_EMIO_PIN0 + EP_ZYNQMP_R5_DI_EMIO + i);
            di_[i].configure(PinMode::Input);
        }
        for (std::size_t i = 0; i < EP_ZYNQMP_R5_DO_COUNT; ++i) {
            do_[i].bind(gpio_, gpio_ready_, EP_ZYNQMP_R5_EMIO_PIN0 + EP_ZYNQMP_R5_DO_EMIO + i);
            do_[i].configure(PinMode::Output);
            do_[i].write(false);   // an toàn: mọi DO tắt cho tới khi nghiệp vụ arm
        }
#endif
        sensor_ok_ = core::is_ok(sensor_i2c_.open(EP_ZYNQMP_R5_I2C_SCLK_HZ));
#ifdef EP_ZYNQMP_R5_AUX_UART
        aux_ok_ = core::is_ok(aux_.open(UartConfig{}));
#endif
        return console_.open(UartConfig{});
    }

    const char* name() const override { return "zynqmp-r5"; }

    IGpio* gpio(GpioId id) override {
        switch (id) {
            case GpioId::StatusLed:  return &status_led_;
            case GpioId::AlarmLed:   return alarm_led_.present() ? &alarm_led_ : nullptr;
            case GpioId::UserButton: return &button_;
            default:                 return nullptr;
        }
    }
    IUart* uart(UartId id) override {
        if (id == UartId::Console) return &console_;
#ifdef EP_ZYNQMP_R5_AUX_UART
        if (id == UartId::Aux && aux_ok_) return &aux_;
#endif
        return nullptr;
    }
    II2c* i2c(I2cId id) override { return id == I2cId::Sensor && sensor_ok_ ? &sensor_i2c_ : nullptr; }
    INvStorage* storage() override { return EP_ZYNQMP_R5_EEPROM_ADDR != 0 && sensor_ok_ ? &eeprom_ : nullptr; }

#if EP_ZYNQMP_R5_BRINGUP
    // ---- tài nguyên dạng mảng (products/hw_bringup)
    std::size_t serial_count() const override { return EP_ZYNQMP_R5_SERIAL_COUNT; }
    IUart* serial(std::size_t i) override {
        if (i >= EP_ZYNQMP_R5_SERIAL_COUNT) return nullptr;
        if (is_port(i, EP_ZYNQMP_R5_UARTLITE_PORT)) return &uartlite_;
        if (is_port(i, EP_ZYNQMP_R5_UARTLITE2_PORT)) return &uartlite2_;
        return &serial_uart_;   // cổng loopback: UART0 chung, sau mux
    }
    ISerialMux* serial_mux(std::size_t i, std::size_t& channel) override {
        if (i >= EP_ZYNQMP_R5_SERIAL_COUNT || is_port(i, EP_ZYNQMP_R5_UARTLITE_PORT) ||
            is_port(i, EP_ZYNQMP_R5_UARTLITE2_PORT)) {
            return nullptr;   // UART riêng
        }
        channel = i;   // kênh mux = số cổng
        return &mux_;
    }
    std::size_t digital_input_count() const override { return EP_ZYNQMP_R5_DI_COUNT; }
    IGpio* digital_input(std::size_t i) override { return i < EP_ZYNQMP_R5_DI_COUNT ? &di_[i] : nullptr; }
    std::size_t digital_output_count() const override { return EP_ZYNQMP_R5_DO_COUNT; }
    IGpio* digital_output(std::size_t i) override { return i < EP_ZYNQMP_R5_DO_COUNT ? &do_[i] : nullptr; }
    std::size_t can_count() const override { return 1; }
    ICan* can(std::size_t i) override { return i == 0 ? &can0_ : nullptr; }
    std::size_t hdlc_count() const override { return 2; }
    IHdlcPort* hdlc(std::size_t i) override {
        if (i >= 2 || !imu_[i].present()) return nullptr;
        return &imu_[i];
    }
#endif

    [[noreturn]] void reset() override {
        // PS soft reset: CRL_APB.RESET_CTRL (0xFF5E0218) bit SOFT_RESET. Cần quyền ghi (XPPU) từ RPU;
        // hệ thống dùng PMU firmware có thể thay bằng XPm_ResetAssert/XPm_SystemShutdown (xilpm).
        Xil_Out32(0xFF5E0218u, 0x10u);
        for (;;) {}
    }

private:
    XGpioPs gpio_{};
    bool gpio_ready_ = false;
    PsGpio status_led_{gpio_, gpio_ready_, EP_ZYNQMP_R5_LED_STATUS};
    PsGpio alarm_led_{gpio_, gpio_ready_, EP_ZYNQMP_R5_LED_ALARM};
    PsGpio button_{gpio_, gpio_ready_, EP_ZYNQMP_R5_BUTTON};
    PsUart console_{static_cast<Key>(EP_ZYNQMP_R5_CONSOLE_UART)};
#if EP_ZYNQMP_R5_BRINGUP
    static constexpr bool is_port(std::size_t i, long port) { return port >= 0 && i == static_cast<std::size_t>(port); }
    PsUart serial_uart_{static_cast<Key>(EP_ZYNQMP_R5_SERIAL_UART)};   // chung cho mọi cổng sau mux
    AxiUartLite uartlite_{static_cast<Key>(EP_ZYNQMP_R5_UARTLITE)};    // giao diện
    AxiUartLite uartlite2_{static_cast<Key>(EP_ZYNQMP_R5_UARTLITE2)};  // máy thu GNSS
    PsCan can0_{static_cast<Key>(EP_ZYNQMP_R5_CAN0)};
    UartChannelMux mux_;
    PsGpio di_[EP_ZYNQMP_R5_DI_COUNT > 0 ? EP_ZYNQMP_R5_DI_COUNT : 1];
    PsGpio do_[EP_ZYNQMP_R5_DO_COUNT > 0 ? EP_ZYNQMP_R5_DO_COUNT : 1];
    ImuCorePort imu_[2] = {ImuCorePort{static_cast<UINTPTR>(EP_ZYNQMP_R5_IMU0_BASE), EP_ZYNQMP_R5_IMU0_IRQ},
                           ImuCorePort{static_cast<UINTPTR>(EP_ZYNQMP_R5_IMU1_BASE), EP_ZYNQMP_R5_IMU1_IRQ}};
#endif
#ifdef EP_ZYNQMP_R5_AUX_UART
    PsUart aux_{static_cast<Key>(EP_ZYNQMP_R5_AUX_UART)};
    bool aux_ok_ = false;
#endif
    PsI2c sensor_i2c_{static_cast<Key>(EP_ZYNQMP_R5_SENSOR_I2C)};
    bool sensor_ok_ = false;
    Eeprom24Storage eeprom_{sensor_i2c_,
                            EP_ZYNQMP_R5_EEPROM_ADDR,
                            EP_ZYNQMP_R5_EEPROM_SIZE,
                            EP_ZYNQMP_R5_EEPROM_PAGE,
                            EP_ZYNQMP_R5_EEPROM_ADDR_BYTES,
                            EP_ZYNQMP_R5_I2C_MUX_ADDR,
                            EP_ZYNQMP_R5_EEPROM_MUX_MASK,
                            EP_ZYNQMP_R5_EEPROM_PARAM_OFFSET,
                            EP_ZYNQMP_R5_EEPROM_PARAM_SIZE};
};

}  // namespace

IBoard& board() {
    static ZynqMpR5Board instance;
    return instance;
}

}  // namespace hal
