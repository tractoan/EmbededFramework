#pragma once
#include <array>
#include <atomic>

#include "app/module.hpp"
#include "osal/queue.hpp"
#include "osal/semaphore.hpp"
#include "osal/thread.hpp"
#include "services/periodic_schedule.hpp"

namespace app {

// Active Object cho toàn bộ tầng ứng dụng:
//  - Nhận MỌI event từ EventBus (từ bất kỳ thread/service nào) -> đưa vào queue riêng.
//  - Một thread duy nhất lấy event ra, phân phối tới các module, và gọi on_tick đúng chu kỳ.
// => Nghiệp vụ chạy tuần tự, xác định, không race condition.
//  - Module cần thread riêng (IModule::worker()) được khởi động/dừng cùng vòng đời này.
//  - on_tick theo lịch KHÔNG trôi (svc::PeriodicSchedule): mốc kế tiếp = mốc trước + chu kỳ; lỡ trọn một chu kỳ
//    -> đếm overrun, đặt lại lịch, không chạy dồn.
//  - Làn ưu tiên: event có id đăng ký bằng add_priority_event() đi hàng đợi riêng (EP_CFG_APP_PRIO_QUEUE_DEPTH),
//    được xử lý TRƯỚC event thường và vẫn qua khi hàng đợi thường đầy (quá tải không làm mất lỗi / cảnh báo).
class ModuleManager final : public msg::IEventListener, private core::NonCopyable {
public:
    // worker_task: (tùy chọn) priority/stack cho thread riêng của module, ghi đè cấu hình mặc định của module.
    core::Status add(IModule* module, const osal::ThreadConfig* worker_task = nullptr);
    core::Status init_all(SystemContext& ctx);
    // task: priority/stack của thread nghiệp vụ (stack_mem == nullptr -> lấy từ vùng stack tĩnh)
    core::Status start(const osal::ThreadConfig& task = osal::ThreadConfig{"app", osal::Priority::Normal, 4096, nullptr});
    void stop();

    void on_event(const msg::Event& e) override;   // gọi từ thread bất kỳ, không chặn
    // Event đi làn ưu tiên (gọi trước start). NoMemory nếu quá EP_CFG_APP_MAX_PRIO_EVENTS.
    core::Status add_priority_event(msg::EventId id);

    // Một vòng xử lý (chờ tối đa max_wait_ms). Dùng cho super-loop bare-metal hoặc test.
    void process(std::uint32_t max_wait_ms);

    std::size_t count() const { return count_; }
    IModule* at(std::size_t i) const { return i < count_ ? slots_[i].module : nullptr; }
    std::uint32_t dropped_events() const { return dropped_.load(); }            // làn thường đầy
    std::uint32_t dropped_priority_events() const { return prio_dropped_.load(); }
    std::uint32_t tick_overruns(std::size_t i) const { return i < count_ ? slots_[i].overruns.load() : 0u; }

private:
    void run();

    struct Slot {
        IModule* module = nullptr;
        svc::PeriodicSchedule schedule;
        std::uint32_t period = 0;                  // chu kỳ đang lập lịch (module đổi được lúc chạy)
        std::uint64_t last_tick = 0;
        std::atomic<std::uint32_t> overruns{0};
        osal::ThreadConfig worker_task{nullptr};   // name == nullptr: dùng cấu hình của module
    };
    bool is_priority(msg::EventId id) const;
    void dispatch(const msg::Event& e);
    void stop_workers();
    std::array<Slot, core::cfg::kMaxModules> slots_{};
    std::size_t count_ = 0;
    osal::Queue<msg::Event, core::cfg::kAppQueueDepth> queue_;
    osal::Queue<msg::Event, core::cfg::kAppPrioQueueDepth> prio_queue_;
    // Một token cho mỗi event đã xếp hàng (cả hai làn): thread "app" chờ trên đây rồi lấy làn ưu tiên trước.
    osal::Semaphore pending_{0, static_cast<std::uint32_t>(core::cfg::kAppQueueDepth + core::cfg::kAppPrioQueueDepth)};
    std::array<msg::EventId, core::cfg::kAppMaxPrioEvents> prio_ids_{};
    std::size_t prio_count_ = 0;
    osal::Thread thread_;
    std::atomic<bool> running_{false};
    std::atomic<std::uint32_t> dropped_{0};
    std::atomic<std::uint32_t> prio_dropped_{0};
    SystemContext* ctx_ = nullptr;
};

}  // namespace app
