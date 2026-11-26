#pragma once
#include "core/noncopyable.hpp"
#include "core/status.hpp"
#include "osal/types.hpp"
#include "osal_port_types.hpp"

namespace osal {

// Constructor constexpr (thay cho aggregate có giá trị mặc định trong khai báo): GCC 11 cảnh báo nhầm
// `-Wuninitialized` ("C.N is used uninitialized") khi copy aggregate tạm {"tên", prio, stack, nullptr} mà trường
// không ghi (cpu_mask) lấy giá trị mặc định – lỗi với -Werror ở -O2/-O3. Cách viết của người dùng giữ nguyên:
//   osal::ThreadConfig{"app", osal::Priority::High, 4096, nullptr}       // + tùy chọn cpu_mask ở cuối
struct ThreadConfig {
    constexpr ThreadConfig(const char* name_ = "ep", Priority priority_ = Priority::Normal,
                           std::size_t stack_bytes_ = 2048, void* stack_mem_ = nullptr,
                           std::uint32_t cpu_mask_ = 0) noexcept
        : name(name_), priority(priority_), stack_bytes(stack_bytes_), stack_mem(stack_mem_), cpu_mask(cpu_mask_) {}

    const char* name;
    Priority priority;
    std::size_t stack_bytes;
    void* stack_mem;   // != nullptr -> cấp phát tĩnh (khuyến nghị trên MCU)
    // Lõi được phép chạy (SMP): bit i = lõi i; 0 = mọi lõi (mặc định). Linux/QNX: thread tự ghim trước khi chạy
    // entry; FreeRTOS SMP (configUSE_CORE_AFFINITY): xTaskCreateStaticAffinitySet; RTOS lõi đơn: chỉ nhận mask
    // chứa lõi 0. Mask có lõi không tồn tại (>= cpu_count()) -> start() trả InvalidArg, không tạo thread.
    std::uint32_t cpu_mask;
};

// Số lõi CPU mà OSAL có thể lập lịch (≥ 1).
std::uint32_t cpu_count();
// Mask hợp lệ: 0, hoặc chỉ gồm lõi < cpu_count()
inline bool cpu_mask_valid(std::uint32_t mask) {
    const std::uint32_t n = cpu_count();
    return mask == 0 || n >= 32 || (mask >> n) == 0;
}

class Thread : core::NonCopyable {
public:
    using Entry = void (*)(void* arg);

    Thread() = default;
    ~Thread();

    core::Status start(const ThreadConfig& cfg, Entry entry, void* arg);
    void join();

    // Tiện ích: chạy method T::Method() làm thân thread.
    //   thread.start(cfg, &osal::Thread::invoke<Foo, &Foo::run>, this);
    template <typename T, void (T::*Method)()>
    static void invoke(void* self) {
        (static_cast<T*>(self)->*Method)();
    }

private:
    static void trampoline(void* self);

    port::ThreadHandle h_{};
    Entry entry_  = nullptr;
    void* arg_    = nullptr;
    bool started_ = false;
};

}  // namespace osal
