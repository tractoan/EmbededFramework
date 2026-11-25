#pragma once
#include "core/noncopyable.hpp"
#include "osal/types.hpp"
#include "osal_port_types.hpp"   // do port cung cấp: osal::port::MutexHandle

namespace osal {

// PriorityInherit: mutex mà thread priority cao có thể phải chờ trong khi thread priority thấp giữ (khóa thiết bị
// cảm biến, khóa I/O output). FreeRTOS, uC/OS-III, POSIX (Linux/QNX): MỌI mutex đều có priority inheritance – hai
// loại như nhau. uC/OS-II: chỉ mutex PriorityInherit nhận PIP từ EP_UCOS2_MUTEX_PIP_COUNT (mỗi mutex một priority
// riêng – tài nguyên hiếm); Normal không tốn PIP.
enum class MutexKind : std::uint8_t { Normal, PriorityInherit };

// Mutex không đệ quy. Không dùng trong ISR.
class Mutex : core::NonCopyable {
public:
    Mutex() : Mutex(MutexKind::Normal) {}
    explicit Mutex(MutexKind kind);
    ~Mutex();

    void lock();
    bool try_lock(std::uint32_t timeout_ms = kNoWait);
    void unlock();

private:
    port::MutexHandle h_;
};

class LockGuard : core::NonCopyable {
public:
    explicit LockGuard(Mutex& m) : m_(m) { m_.lock(); }
    ~LockGuard() { m_.unlock(); }

private:
    Mutex& m_;
};

}  // namespace osal
