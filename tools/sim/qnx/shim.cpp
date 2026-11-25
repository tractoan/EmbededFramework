// Giả lập tối thiểu API QNX trên Linux để chạy port QNX: bus I2C có TMP102 @0x48, thanh ghi GPIO giả.
#include <devctl.h>
#include <errno.h>
#include <fcntl.h>
#include <hw/i2c.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <atomic>
#include <thread>
#include <chrono>

static uint8_t g_ptr = 0;
static uint16_t g_regs[4] = {0x1900 /*25.0 C*/, 0x60A0, 0x4B00, 0x5000};
// EP_SHIM_TEMP=<độ C>: nhiệt độ TMP102 giả (12 bit, 0.0625 C/LSB, căn trái)
__attribute__((constructor)) static void init_temp() {
    if (const char* t = getenv("EP_SHIM_TEMP")) g_regs[0] = (uint16_t)(((int)(atof(t) / 0.0625)) << 4);
}
static std::atomic<unsigned> g_calls{0};
// Thanh ghi giả theo địa chỉ vật lý: map nhiều lần cùng địa chỉ -> CÙNG vùng nhớ (như QNX thật).
alignas(4096) static uint8_t g_mmio[2][4096 * 4];
static uint64_t g_phys[2] = {~0ull, ~0ull};
static int g_maps = 0;

static int bus(uint32_t addr, uint32_t fmt) { return (fmt == I2C_ADDRFMT_7BIT && addr == 0x48) ? EOK : EIO; }

extern "C" int devctl(int fd, int dcmd, void* data, size_t nbytes, int* info) {
    (void)fd; (void)info;
    g_calls++;
    if (getenv("EP_SHIM_TRACE")) fprintf(stderr, "[shim] devctl %08x n=%zu\n", (unsigned)dcmd, nbytes);
    if (dcmd == DCMD_I2C_SET_BUS_SPEED) return EOK;
    if (dcmd == DCMD_I2C_SEND) {
        i2c_send_t* h = (i2c_send_t*)data; uint8_t* b = (uint8_t*)(h + 1);
        if (nbytes != sizeof(*h) + h->len) return EINVAL;
        int e = bus(h->slave.addr, h->slave.fmt); if (e) return e;
        if (h->len >= 1) g_ptr = b[0] & 3;
        if (h->len >= 3) g_regs[g_ptr] = (uint16_t)((b[1] << 8) | b[2]);
        return EOK;
    }
    if (dcmd == DCMD_I2C_RECV) {
        i2c_recv_t* h = (i2c_recv_t*)data; uint8_t* b = (uint8_t*)(h + 1);
        if (nbytes != sizeof(*h) + h->len) return EINVAL;
        int e = bus(h->slave.addr, h->slave.fmt); if (e) return e;
        for (uint32_t i = 0; i < h->len; ++i) b[i] = (uint8_t)(g_regs[g_ptr] >> (i % 2 ? 0 : 8));
        return EOK;
    }
    if (dcmd == DCMD_I2C_SENDRECV) {
        i2c_sendrecv_t* h = (i2c_sendrecv_t*)data; uint8_t* b = (uint8_t*)(h + 1);
        size_t body = h->send_len > h->recv_len ? h->send_len : h->recv_len;
        if (nbytes != sizeof(*h) + body) return EINVAL;
        int e = bus(h->slave.addr, h->slave.fmt); if (e) return e;
        if (h->send_len >= 1) g_ptr = b[0] & 3;
        for (uint32_t i = 0; i < h->recv_len; ++i) b[i] = (uint8_t)(g_regs[g_ptr] >> (i % 2 ? 0 : 8));
        return EOK;
    }
    return ENOTTY;
}

extern "C" void* mmap_device_memory(void* addr, size_t len, int prot, int flags, uint64_t phys) {
    (void)addr; (void)prot; (void)flags;
    if (phys % 4096 != 0 || len > sizeof(g_mmio[0])) { errno = EINVAL; return MAP_FAILED; }
    if (getenv("EP_SHIM_DENY_MMIO")) { errno = EPERM; return MAP_FAILED; }
    g_maps++;
    for (int i = 0; i < 2; ++i) if (g_phys[i] == phys) return g_mmio[i];
    for (int i = 0; i < 2; ++i) if (g_phys[i] == ~0ull) { g_phys[i] = phys; return g_mmio[i]; }
    errno = ENOMEM; return MAP_FAILED;
}
extern "C" int munmap_device_memory(void*, size_t) { return 0; }

// Lấy mẫu thanh ghi out mỗi 5 ms: đếm số lần đổi trạng thái của bit 7 (alarm) và bit 23 (status).
static std::atomic<unsigned> g_edges7{0}, g_edges23{0};
static std::atomic<bool> g_run{true};
__attribute__((constructor)) static void start_sampler() {
    std::thread([] {
        uint32_t prev = 0;
        while (g_run.load()) {
            const uint32_t v = ((volatile uint32_t*)g_mmio[0])[0x40 / 4];
            if ((v ^ prev) & (1u << 7)) g_edges7++;
            if ((v ^ prev) & (1u << 23)) g_edges23++;
            prev = v;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }).detach();
}

// Báo cáo khi kết thúc: số lần devctl và thanh ghi GPIO giả (để kiểm tra LED đã được lái).
__attribute__((destructor)) static void report() {
    const uint32_t* r = (const uint32_t*)g_mmio[0];
    g_run = false;
    fprintf(stderr, "[shim] devctl calls=%u maps=%d gpio dir=%08x oen=%08x out=%08x edges bit7=%u bit23=%u\n",
            g_calls.load(), g_maps, r[0x204 / 4], r[0x208 / 4], r[0x40 / 4], g_edges7.load(), g_edges23.load());
}

// QNX: chờ mutex tới thời điểm tuyệt đối theo CLOCK_MONOTONIC.
extern "C" int pthread_mutex_timedlock_monotonic(pthread_mutex_t* m, const struct timespec* abstime) {
    return pthread_mutex_clocklock(m, CLOCK_MONOTONIC, abstime);
}

// QNX: ThreadCtl(_NTO_TCTL_RUNMASK, mask) – mask lõi của thread gọi. Giả lập bằng sched_setaffinity (Linux).
#include <sched.h>
#include <sys/neutrino.h>
extern "C" int ThreadCtl(int cmd, void* data) {
    if (cmd != _NTO_TCTL_RUNMASK) return -1;
    const auto mask = static_cast<unsigned>(reinterpret_cast<uintptr_t>(data));
    cpu_set_t set;
    CPU_ZERO(&set);
    for (unsigned i = 0; i < 32; ++i) {
        if ((mask >> i) & 1u) CPU_SET(i, &set);
    }
    return sched_setaffinity(0, sizeof(set), &set);
}
