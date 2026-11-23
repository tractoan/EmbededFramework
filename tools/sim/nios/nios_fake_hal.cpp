// HAL Nios II giả lập trên host – CHỈ để chạy firmware target nios2_ucos2 trên PC:
//   thanh ghi (ldwio/stwio) trong bộ nhớ, flash on-chip giả lưu ra file, I2C OpenCores + TMP102 giả.
// Biên dịch với header thật của BSP (alt_flash_dev.h...).
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <atomic>
#include <map>
#include <mutex>
#include <vector>

extern "C" {
#include "i2c_opencores.h"
#include "sys/alt_cache.h"
#include "sys/alt_flash_dev.h"
#include "system.h"
#include "ucos_ii.h"
}

namespace {
std::mutex g_io;
std::map<uintptr_t, uint32_t> g_regs;
uint32_t g_status = 1;   // PIE bật
std::atomic<unsigned> g_led_writes{0}, g_status_edges{0}, g_alarm_edges{0};
uint32_t g_last_led = 0;

// ---- flash on-chip giả: 1 vùng 64 KB, block 4 KB, lưu ra file (NIOS_FAKE_FLASH) để thử khởi động lại
std::vector<uint8_t> g_flash(65536, 0xFF);
const char* flash_file() { return getenv("NIOS_FAKE_FLASH"); }
void flash_save() {
    if (const char* f = flash_file()) {
        if (FILE* fp = fopen(f, "wb")) { fwrite(g_flash.data(), 1, g_flash.size(), fp); fclose(fp); }
    }
}
void flash_load() {
    if (const char* f = flash_file()) {
        if (FILE* fp = fopen(f, "rb")) { size_t n = fread(g_flash.data(), 1, g_flash.size(), fp); (void)n; fclose(fp); }
    }
}
int f_read(alt_flash_dev*, int off, void* dst, int len) {
    if (off < 0 || off + len > (int)g_flash.size()) return -1;
    memcpy(dst, &g_flash[off], len);
    return 0;
}
int f_info(alt_flash_dev* d, flash_region** info, int* n) { *info = d->region_info; *n = d->number_of_regions; return 0; }
int f_erase(alt_flash_dev*, int off) {
    if (off % 4096) return -1;
    memset(&g_flash[off], 0xFF, 4096);
    flash_save();
    return 0;
}
int f_write_block(alt_flash_dev*, int block, int off, const void* src, int len) {
    if (off < block || off + len > block + 4096) return -1;
    const uint8_t* s = static_cast<const uint8_t*>(src);
    for (int i = 0; i < len; ++i) g_flash[off + i] &= s[i];   // NOR: chỉ kéo bit xuống 0
    flash_save();
    return 0;
}
alt_flash_dev g_dev = [] {
    alt_flash_dev d{};
    d.name = "/dev/onchip_flash";
    d.read = &f_read;
    d.get_info = &f_info;
    d.erase_block = &f_erase;
    d.write_block = &f_write_block;
    d.base_addr = g_flash.data();
    d.length = 65536;
    d.number_of_regions = 1;
    d.region_info[0] = flash_region{0, 65536, 16, 4096};
    return d;
}();

// ---- I2C OpenCores + TMP102 @0x48 (con trỏ thanh ghi, repeated start)
std::mutex g_i2c;
uint16_t g_tmp_regs[4] = {0x1900, 0x60A0, 0x4B00, 0x5000};
uint8_t g_ptr = 0;
bool g_addr_ok = false, g_writing = false, g_first = false;
int g_rd_byte = 0, g_wr_byte = 0;
std::atomic<unsigned> g_repeated_starts{0}, g_i2c_txn{0};
bool g_in_txn = false;

void on_exit_signal(int) {
    fprintf(stderr, "[nios-fake] led writes=%u status edges=%u alarm edges=%u i2c txn=%u repeated starts=%u\n",
            g_led_writes.load(), g_status_edges.load(), g_alarm_edges.load(), g_i2c_txn.load(), g_repeated_starts.load());
    _exit(0);
}

// Mô phỏng alt_main(): BSP gọi ALT_OS_INIT() = OSInit() TRƯỚC main(); target không được gọi lại.
__attribute__((constructor)) void fake_alt_main() {
    if (const char* t = getenv("NIOS_FAKE_TEMP")) g_tmp_regs[0] = (uint16_t)(((int)(atof(t) / 0.0625)) << 4);
    signal(SIGTERM, on_exit_signal);
    signal(SIGINT, on_exit_signal);
    OSInit();
}
}  // namespace

extern "C" {
uint32_t ep_shim_ldwio(uintptr_t a) { std::lock_guard<std::mutex> l(g_io); return g_regs[a]; }
void ep_shim_stwio(uintptr_t a, uint32_t v) {
    std::lock_guard<std::mutex> l(g_io);
    g_regs[a] = v;
    if (a == LED_BASE) {   // thanh ghi DATA của PIO LED: đếm cạnh của bit trạng thái (0) và cảnh báo (1)
        ++g_led_writes;
        if ((v ^ g_last_led) & 1u) ++g_status_edges;
        if ((v ^ g_last_led) & 2u) ++g_alarm_edges;
        g_last_led = v;
    }
}
uint32_t ep_shim_rdctl(int r) { return r == 0 ? g_status : 0; }
void ep_shim_wrctl(int r, uint32_t v) { if (r == 0) g_status = v; }
void alt_dcache_flush(void*, alt_u32) {}

alt_flash_fd* alt_flash_open_dev(const char* name) {
    if (strcmp(name, g_dev.name) != 0) return nullptr;
    static bool loaded = false;   // nạp nội dung "flash" khi mở (sau khởi tạo tĩnh, như thiết bị thật)
    if (!loaded) { flash_load(); loaded = true; }
    return &g_dev;
}
void alt_flash_close_dev(alt_flash_fd*) {}

void I2C_init(alt_u32, alt_u32, alt_u32) {}
int I2C_start(alt_u32, alt_u32 add, alt_u32 read) {
    std::lock_guard<std::mutex> l(g_i2c);
    if (g_in_txn) ++g_repeated_starts; else { g_in_txn = true; ++g_i2c_txn; }
    g_addr_ok = add == 0x48;
    g_writing = read == 0;
    g_first = true;
    g_rd_byte = 0;
    g_wr_byte = 0;
    if (!g_addr_ok) g_in_txn = false;
    return g_addr_ok ? I2C_ACK : I2C_NOACK;
}
alt_u32 I2C_write(alt_u32, alt_u8 data, alt_u32 last) {
    std::lock_guard<std::mutex> l(g_i2c);
    if (last) g_in_txn = false;
    if (!g_addr_ok) return I2C_NOACK;
    if (g_first) { g_ptr = data & 3; g_first = false; return I2C_ACK; }
    if (g_wr_byte == 0) g_tmp_regs[g_ptr] = (uint16_t)((data << 8) | (g_tmp_regs[g_ptr] & 0xFF));
    else g_tmp_regs[g_ptr] = (uint16_t)((g_tmp_regs[g_ptr] & 0xFF00) | data);
    ++g_wr_byte;
    return I2C_ACK;
}
alt_u32 I2C_read(alt_u32, alt_u32 last) {
    std::lock_guard<std::mutex> l(g_i2c);
    if (last) g_in_txn = false;
    const alt_u32 b = (g_rd_byte % 2 == 0) ? (g_tmp_regs[g_ptr] >> 8) : (g_tmp_regs[g_ptr] & 0xFF);
    ++g_rd_byte;
    return b;
}
}
