#pragma once
// Bản đồ thanh ghi ĐỀ XUẤT cho core giải mã HDLC/SDLC của IMU trong PL (AXI4-Lite, thanh ghi 32 bit,
// little-endian). Mỗi IMU một instance core; driver: ImuCorePort (zynqmp_r5_board.cpp).
//
// Core lo toàn bộ lớp đường truyền: cờ 0x7E, bit-stuffing, mã hóa (NRZ/NRZI...), clock, kiểm FCS-16. R5 nhận
// KHUNG đã giải mã (byte giữa hai cờ, KHÔNG gồm FCS) qua cửa sổ dữ liệu; lớp device (HdlcImu + ImuFormat) giải mã
// nội dung khung thành gyro/accel như với mọi bộ điều khiển HDLC khác.
//
//  Offset  Tên         Truy cập  Mô tả
//  0x00    ID          RO        Hằng nhận dạng core (gợi ý 0x494D5543 = "IMUC"); driver không bắt buộc kiểm
//  0x04    CTRL        RW        bit0 ENABLE   : 1 = nhận khung (0: bỏ mọi khung, giữ FIFO đường truyền sạch)
//                                bit1 IRQ_EN   : 1 = xuất ngắt khi STATUS.RX_READY = 1
//                                bit2 CNT_CLR  : ghi 1 = xóa FRAME_CNT/ERR_CNT/DROP_CNT (tự về 0)
//  0x08    STATUS      RO/W1C    bit0 RX_READY : có MỘT khung hợp lệ trong cửa sổ DATA. Ghi 1 = R5 đã đọc xong ->
//                                                core được ghi khung kế tiếp vào cửa sổ, ngắt hạ xuống
//                                bit1 OVERRUN  : (sticky) có khung bị bỏ vì cửa sổ chưa được nhả; ghi 1 để xóa
//                                bit2 FCS_ERR  : (sticky) có khung sai FCS bị loại kể từ lần xóa trước; ghi 1 để xóa
//                                bit3 ABORT    : (sticky) có khung bị abort/độ dài sai; ghi 1 để xóa
//  0x0C    RX_LEN      RO        Số byte hợp lệ của khung trong cửa sổ (1..256), chỉ có nghĩa khi RX_READY = 1
//  0x10    FRAME_CNT   RO        Tổng khung tốt (đếm vòng 32 bit)
//  0x14    ERR_CNT     RO        Tổng khung lỗi (FCS, abort, quá dài)
//  0x18    DROP_CNT    RO        Tổng khung bỏ do cửa sổ chưa được nhả (= số lần OVERRUN)
//  0x100   DATA[0..63] RO        Cửa sổ khung 256 byte: byte i của khung ở byte (i % 4) của word tại 0x100 + 4*(i/4)
//                                (little-endian). Nội dung giữ nguyên tới khi R5 ghi STATUS.RX_READY = 1.
//
// Ngắt: mức cao (level) khi CTRL.IRQ_EN = 1 và STATUS.RX_READY = 1; nối vào IRQ_F2P của PS, khai báo ID GIC bằng
// EP_ZYNQMP_R5_IMU<n>_IRQ (vd. XPAR_FABRIC_<TÊN_CORE>_IRQ_INTR trong xparameters.h).
// Thứ tự ISR của driver: đọc STATUS -> RX_LEN -> DATA -> ghi STATUS (RX_READY | cờ sticky đã thấy).
// Khuyến nghị: core có 2 bộ đệm khung (ping-pong) để khung đến trong lúc R5 đang đọc không bị bỏ.
#include <cstdint>

namespace imucore {

inline constexpr std::uint32_t kId       = 0x00;
inline constexpr std::uint32_t kCtrl     = 0x04;
inline constexpr std::uint32_t kStatus   = 0x08;
inline constexpr std::uint32_t kRxLen    = 0x0C;
inline constexpr std::uint32_t kFrameCnt = 0x10;
inline constexpr std::uint32_t kErrCnt   = 0x14;
inline constexpr std::uint32_t kDropCnt  = 0x18;
inline constexpr std::uint32_t kData     = 0x100;
inline constexpr std::uint32_t kDataBytes = 256;

inline constexpr std::uint32_t kCtrlEnable   = 1u << 0;
inline constexpr std::uint32_t kCtrlIrqEnable = 1u << 1;
inline constexpr std::uint32_t kCtrlCntClear = 1u << 2;

inline constexpr std::uint32_t kStatusRxReady  = 1u << 0;
inline constexpr std::uint32_t kStatusOverrun  = 1u << 1;
inline constexpr std::uint32_t kStatusFcsError = 1u << 2;
inline constexpr std::uint32_t kStatusAbort    = 1u << 3;
inline constexpr std::uint32_t kStatusW1cMask  = kStatusRxReady | kStatusOverrun | kStatusFcsError | kStatusAbort;

}  // namespace imucore
