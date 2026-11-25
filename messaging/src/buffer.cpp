#include "messaging/buffer.hpp"

#include <cstring>
#include <new>

#include "osal/critical.hpp"
#include "messaging/buffer_allocators.hpp"

namespace msg {

// ================================================================== Buffer
namespace {
std::atomic<IBufferAllocator*> g_default{nullptr};
}

void Buffer::set_default_allocator(IBufferAllocator* allocator) { g_default.store(allocator); }
IBufferAllocator* Buffer::default_allocator() { return g_default.load(); }

Buffer Buffer::allocate(std::size_t bytes) {
    IBufferAllocator* a = g_default.load();
    return a != nullptr ? allocate(*a, bytes) : Buffer{};
}

Buffer Buffer::allocate(IBufferAllocator& allocator, std::size_t bytes) {
    if (bytes > 0xFFFFFFFFu - kHeaderSize) return Buffer{};
    std::size_t cap = 0;
    void* block     = allocator.allocate(kHeaderSize + bytes, cap);
    if (block == nullptr) return Buffer{};
    Buffer b;
    b.h_ = new (block) Header{{1u}, static_cast<std::uint32_t>(cap - kHeaderSize), static_cast<std::uint32_t>(bytes),
                              &allocator};
    return b;
}

Buffer Buffer::copy_of(const void* data, std::size_t len) {
    Buffer b = allocate(len);
    if (b && len > 0) std::memcpy(b.data(), data, len);
    return b;
}

Buffer& Buffer::operator=(const Buffer& other) {
    if (this != &other) {
        Header* h = other.h_;
        if (h != nullptr) h->refs.fetch_add(1, std::memory_order_relaxed);
        reset();
        h_ = h;
    }
    return *this;
}

Buffer& Buffer::operator=(Buffer&& other) noexcept {
    if (this != &other) {
        reset();
        h_       = other.h_;
        other.h_ = nullptr;
    }
    return *this;
}

std::uint8_t* Buffer::data() { return h_ ? reinterpret_cast<std::uint8_t*>(h_) + kHeaderSize : nullptr; }
const std::uint8_t* Buffer::data() const {
    return h_ ? reinterpret_cast<const std::uint8_t*>(h_) + kHeaderSize : nullptr;
}

bool Buffer::resize(std::size_t n) {
    if (h_ == nullptr || n > h_->capacity) return false;
    h_->length = static_cast<std::uint32_t>(n);
    return true;
}

void Buffer::reset() {
    Header* h = h_;
    h_        = nullptr;
    if (h != nullptr && h->refs.fetch_sub(1, std::memory_order_acq_rel) == 1) {
        IBufferAllocator* owner = h->owner;
        h->~Header();
        owner->release(h);
    }
}

// =============================================================== BlockPool
void BlockPool::format() {
    for (std::size_t i = 0; i < count_; ++i) {
        links_[i].store(i + 1 < count_ ? static_cast<std::uint16_t>(i + 1) : kNil, std::memory_order_relaxed);
    }
    head_.store(0u, std::memory_order_release);   // tag 0, đầu = block 0
    used_.store(0);
}

bool BlockPool::owns(const void* p) const {
    const auto* b = static_cast<const std::uint8_t*>(p);
    return b >= storage_ && b < storage_ + block_size_ * count_;
}

void* BlockPool::take() {
    std::uint32_t h = head_.load(std::memory_order_acquire);
    for (;;) {
        const std::uint16_t idx = static_cast<std::uint16_t>(h & 0xFFFFu);
        if (idx == kNil) return nullptr;
        const std::uint32_t next = links_[idx].load(std::memory_order_relaxed);
        const std::uint32_t tag  = ((h >> 16) + 1u) & 0xFFFFu;
        if (head_.compare_exchange_weak(h, (tag << 16) | next, std::memory_order_acq_rel, std::memory_order_acquire)) {
            const std::size_t u = used_.fetch_add(1) + 1;
            std::size_t p       = peak_.load();
            while (u > p && !peak_.compare_exchange_weak(p, u)) {
            }
            return storage_ + static_cast<std::size_t>(idx) * block_size_;
        }
    }
}

void BlockPool::give(void* p) {
    const auto idx = static_cast<std::uint16_t>((static_cast<std::uint8_t*>(p) - storage_) / block_size_);
    std::uint32_t h = head_.load(std::memory_order_acquire);
    for (;;) {
        links_[idx].store(static_cast<std::uint16_t>(h & 0xFFFFu), std::memory_order_relaxed);
        const std::uint32_t tag = ((h >> 16) + 1u) & 0xFFFFu;
        if (head_.compare_exchange_weak(h, (tag << 16) | idx, std::memory_order_acq_rel, std::memory_order_acquire)) {
            break;
        }
    }
    used_.fetch_sub(1);
}

// =========================================================== PoolAllocator
PoolAllocator::PoolAllocator(std::initializer_list<BlockPool*> pools) {
    for (BlockPool* p : pools) {
        if (p == nullptr || count_ == pools_.size()) continue;
        std::size_t i = count_++;
        while (i > 0 && pools_[i - 1]->block_size() > p->block_size()) {   // chèn giữ thứ tự tăng dần
            pools_[i] = pools_[i - 1];
            --i;
        }
        pools_[i] = p;
    }
}

// Free-list lock-free (BlockPool::kLockFree): không khóa. Không có atomic 32 bit lock-free: vùng găng như trước.
namespace {
template <bool LockFree>
struct PoolGuardT {
    osal::CriticalSection cs;
};
template <>
struct PoolGuardT<true> {};
using PoolGuard = PoolGuardT<BlockPool::kLockFree>;
}  // namespace

void* PoolAllocator::allocate(std::size_t bytes, std::size_t& capacity) {
    [[maybe_unused]] const PoolGuard guard{};
    BlockPool* first_fit = nullptr;
    for (std::size_t i = 0; i < count_; ++i) {
        BlockPool* p = pools_[i];
        if (p->block_size() < bytes) continue;
        if (first_fit == nullptr) first_fit = p;
        if (void* block = p->take()) {   // lớp vừa nhất hết chỗ -> thử lớp lớn hơn
            capacity = p->block_size();
            return block;
        }
    }
    if (first_fit != nullptr) first_fit->note_failure();
    return nullptr;
}

void PoolAllocator::release(void* block) {
    [[maybe_unused]] const PoolGuard guard{};
    for (std::size_t i = 0; i < count_; ++i) {
        if (pools_[i]->owns(block)) {
            pools_[i]->give(block);
            return;
        }
    }
}

bool PoolAllocator::owns(const void* block) const {
    for (std::size_t i = 0; i < count_; ++i) {
        if (pools_[i]->owns(block)) return true;
    }
    return false;
}

PoolStats PoolAllocator::pool_stats(std::size_t index) const {
    return index < count_ ? pools_[index]->stats() : PoolStats{0, 0, 0, 0, 0};
}

// ========================================================== ChainAllocator
void* ChainAllocator::allocate(std::size_t bytes, std::size_t& capacity) {
    if (void* b = primary_.allocate(bytes, capacity)) return b;
    return fallback_.allocate(bytes, capacity);
}

void ChainAllocator::release(void* block) {
    if (primary_.owns(block)) {
        primary_.release(block);
    } else {
        fallback_.release(block);
    }
}

PoolStats ChainAllocator::pool_stats(std::size_t index) const {
    const std::size_t n = primary_.pool_count();
    return index < n ? primary_.pool_stats(index) : fallback_.pool_stats(index - n);
}

}  // namespace msg
