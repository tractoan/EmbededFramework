#pragma once
// Các chiến lược cấp phát cho msg::Buffer – TẤT CẢ dùng bộ nhớ tĩnh, không dùng heap.
//
//   PoolAllocator  – nhiều lớp kích thước cố định, bộ nhớ tĩnh: O(1), không phân mảnh,
//                    tất định. Lớp vừa nhất hết chỗ -> dùng lớp lớn hơn.
//   ChainAllocator – thử allocator chính trước, hết thì dùng allocator dự phòng
//                    (vd. pool chung -> pool dự trữ riêng cho dữ liệu quan trọng).
//
//   static msg::StaticBlockPool<64, 16>   small;
//   static msg::StaticBlockPool<512, 8>   medium;
//   static msg::StaticBlockPool<2048, 4>  large;
//   static msg::PoolAllocator pools({&small, &medium, &large});
//   msg::Buffer::set_default_allocator(&pools);
#include <array>
#include <atomic>
#include <cstddef>
#include <initializer_list>

#include "core/config.hpp"
#include "core/noncopyable.hpp"
#include "messaging/buffer.hpp"

#ifndef EP_CFG_MAX_BUFFER_POOLS
#define EP_CFG_MAX_BUFFER_POOLS 8
#endif

namespace msg {

// Một pool các block cùng kích thước. Danh sách rỗi LOCK-FREE (DEF-005): stack chỉ số, đầu stack là một atomic
// 32 bit {tag 16 bit | chỉ số 16 bit} – tag tăng mỗi lần đổi đầu, chống ABA; liên kết `next` nằm trong mảng
// riêng (không nằm trong block: block vừa bị thread khác lấy đi có thể đang bị ghi dữ liệu). Nhiều lõi lấy/trả
// block không khóa kernel, không tắt ngắt. Nền tảng không có atomic 32 bit lock-free (vd. Nios II không có lệnh
// atomic) -> PoolAllocator bọc bằng vùng găng như trước. Tối đa 65534 block mỗi pool.
class BlockPool : core::NonCopyable {
public:
#if defined(EP_BLOCKPOOL_LOCKED)   // ép dùng vùng găng (kiểm thử nhánh dành cho CPU không có atomic lock-free)
    static constexpr bool kLockFree = false;
#else
    static constexpr bool kLockFree = std::atomic<std::uint32_t>::is_always_lock_free;
#endif

    std::size_t block_size() const { return block_size_; }
    std::size_t count() const { return count_; }
    bool owns(const void* p) const;

    void* take();
    void give(void* p);
    PoolStats stats() const {
        return PoolStats{block_size_, count_, used_.load(), peak_.load(), failures_.load()};
    }
    void note_failure() { failures_.fetch_add(1); }

protected:
    BlockPool(std::uint8_t* storage, std::atomic<std::uint16_t>* links, std::size_t block_size, std::size_t count)
        : storage_(storage), links_(links), block_size_(block_size), count_(count) {}
    void format();   // xây danh sách rỗi – gọi từ constructor lớp con khi storage đã sẵn sàng

private:
    static constexpr std::uint16_t kNil = 0xFFFF;
    std::uint8_t* storage_;
    std::atomic<std::uint16_t>* links_;   // links_[i] = block rỗi kế tiếp sau block i
    std::size_t block_size_;
    std::size_t count_;
    std::atomic<std::uint32_t> head_{kNil};   // (tag << 16) | chỉ số
    std::atomic<std::size_t> used_{0};
    std::atomic<std::size_t> peak_{0};
    std::atomic<std::uint32_t> failures_{0};
};

template <std::size_t BlockSize, std::size_t Count>
class StaticBlockPool final : public BlockPool {
    static_assert(BlockSize >= sizeof(void*) && BlockSize % 8 == 0, "BlockSize must be a multiple of 8");
    static_assert(Count > 0 && Count < 0xFFFF, "Count must be 1..65534");

public:
    StaticBlockPool() : BlockPool(storage_, links_, BlockSize, Count) { format(); }

private:
    alignas(8) std::uint8_t storage_[BlockSize * Count];
    std::atomic<std::uint16_t> links_[Count];
};

class PoolAllocator final : public IBufferAllocator, private core::NonCopyable {
public:
    explicit PoolAllocator(std::initializer_list<BlockPool*> pools);   // tự sắp xếp theo kích thước

    void* allocate(std::size_t bytes, std::size_t& capacity) override;
    void release(void* block) override;
    bool owns(const void* block) const override;
    std::size_t pool_count() const override { return count_; }
    PoolStats pool_stats(std::size_t index) const override;

private:
    std::array<BlockPool*, EP_CFG_MAX_BUFFER_POOLS> pools_{};
    std::size_t count_ = 0;
};

class ChainAllocator final : public IBufferAllocator, private core::NonCopyable {
public:
    ChainAllocator(IBufferAllocator& primary, IBufferAllocator& fallback) : primary_(primary), fallback_(fallback) {}

    void* allocate(std::size_t bytes, std::size_t& capacity) override;
    void release(void* block) override;
    bool owns(const void* block) const override { return primary_.owns(block) || fallback_.owns(block); }
    std::size_t pool_count() const override { return primary_.pool_count() + fallback_.pool_count(); }
    PoolStats pool_stats(std::size_t index) const override;

private:
    IBufferAllocator& primary_;
    IBufferAllocator& fallback_;
};

}  // namespace msg
