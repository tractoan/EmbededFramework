#include "app/module_manager.hpp"

#include "osal/time.hpp"
#include "services/logger.hpp"

namespace app {

namespace {
constexpr const char* kTag = "modules";
}

core::Status ModuleManager::add(IModule* module, const osal::ThreadConfig* worker_task) {
    if (module == nullptr) return core::Status::InvalidArg;
    if (count_ >= slots_.size()) return core::Status::NoMemory;
    if (worker_task != nullptr && module->worker() == nullptr) return core::Status::InvalidArg;   // module không có worker
    Slot& s  = slots_[count_++];
    s.module = module;
    if (worker_task != nullptr) s.worker_task = *worker_task;
    return core::Status::Ok;
}

core::Status ModuleManager::init_all(SystemContext& ctx) {
    ctx_ = &ctx;
    for (std::size_t i = 0; i < count_; ++i) {
        const core::Status st = slots_[i].module->on_init(ctx);
        if (!core::is_ok(st)) {
            LOGE(kTag, "init '%s' failed: %s", slots_[i].module->name(), core::to_string(st));
            return st;
        }
        LOGD(kTag, "init '%s' ok", slots_[i].module->name());
    }
    return ctx.bus.subscribe(msg::evt::kAny, this);
}

core::Status ModuleManager::start(const osal::ThreadConfig& task) {
    const std::uint64_t now = osal::now_ms();
    for (std::size_t i = 0; i < count_; ++i) {
        const core::Status st = slots_[i].module->on_start();
        if (!core::is_ok(st)) {
            LOGE(kTag, "start '%s' failed: %s", slots_[i].module->name(), core::to_string(st));
            return st;
        }
        Slot& sl  = slots_[i];
        sl.period = sl.module->tick_period_ms();
        sl.schedule.reschedule(now + sl.period);   // tick đầu tiên sau một chu kỳ
        sl.last_tick = now;
    }
    // Worker chạy trước thread ứng dụng: việc post từ on_event đầu tiên đã có người nhận.
    for (std::size_t i = 0; i < count_; ++i) {
        ModuleWorkerBase* w = slots_[i].module->worker();
        if (w == nullptr) continue;
        const core::Status st = w->start(&slots_[i].worker_task);
        if (!core::is_ok(st)) {
            LOGE(kTag, "worker of '%s' failed to start: %s", slots_[i].module->name(), core::to_string(st));
            stop_workers();
            return st;
        }
        LOGD(kTag, "worker '%s' of '%s' started", w->config().name, slots_[i].module->name());
    }
    running_ = true;
    LOGI(kTag, "%u module(s) running", static_cast<unsigned>(count_));
    const core::Status st = thread_.start(task, &osal::Thread::invoke<ModuleManager, &ModuleManager::run>, this);
    if (!core::is_ok(st)) {
        running_ = false;
        stop_workers();
    }
    return st;
}

void ModuleManager::stop() {
    if (ctx_ != nullptr) ctx_->bus.unsubscribe(msg::evt::kAny, this);
    running_ = false;
    thread_.join();   // dừng thread ứng dụng trước: không còn ai post việc mới cho worker
    stop_workers();   // rồi worker: on_stop() chạy khi module không còn thread nào khác
    for (std::size_t i = count_; i-- > 0;) slots_[i].module->on_stop();
}

void ModuleManager::stop_workers() {
    for (std::size_t i = count_; i-- > 0;) {
        if (ModuleWorkerBase* w = slots_[i].module->worker()) w->stop();
    }
}

core::Status ModuleManager::add_priority_event(msg::EventId id) {
    if (running_.load()) return core::Status::Busy;
    if (is_priority(id)) return core::Status::Ok;
    if (prio_count_ >= prio_ids_.size()) return core::Status::NoMemory;
    prio_ids_[prio_count_++] = id;
    return core::Status::Ok;
}

bool ModuleManager::is_priority(msg::EventId id) const {
    for (std::size_t i = 0; i < prio_count_; ++i) {
        if (prio_ids_[i] == id) return true;
    }
    return false;
}

void ModuleManager::on_event(const msg::Event& e) {
    if (is_priority(e.id)) {
        if (!prio_queue_.send(e, osal::kNoWait)) {
            prio_dropped_.fetch_add(1);
            return;
        }
    } else if (!queue_.send(e, osal::kNoWait)) {
        dropped_.fetch_add(1);
        return;
    }
    pending_.give();   // một token cho mỗi event đã xếp hàng
}

void ModuleManager::dispatch(const msg::Event& e) {
    for (std::size_t i = 0; i < count_; ++i) slots_[i].module->on_event(e);
}

void ModuleManager::process(std::uint32_t max_wait_ms) {
    std::uint64_t now = osal::now_ms();
    std::uint32_t wait = max_wait_ms;
    for (std::size_t i = 0; i < count_; ++i) {
        Slot& sl                   = slots_[i];
        const std::uint32_t period = sl.module->tick_period_ms();
        if (period == 0) continue;
        if (sl.period == 0) {   // chưa có lịch (super-loop gọi process() không qua start) / module bật tick lúc chạy
            sl.schedule.reschedule(now);   // đến hạn ngay, như trước
        } else if (period != sl.period) {   // đổi chu kỳ: lần kế tiếp = lần trước + chu kỳ MỚI
            sl.schedule.reschedule(sl.last_tick + period);
        }
        sl.period = period;
        const std::uint32_t w = sl.schedule.wait(now, wait);
        if (w < wait) wait = w;
    }

    // Một event mỗi vòng, làn ưu tiên trước (tick đến hạn vẫn được xét ở dưới, kể cả khi hàng đợi luôn đầy).
    if (pending_.take(wait)) {
        msg::Event e;
        if (prio_queue_.receive(e, osal::kNoWait) || queue_.receive(e, osal::kNoWait)) dispatch(e);
    }

    now = osal::now_ms();
    for (std::size_t i = 0; i < count_; ++i) {
        Slot& sl = slots_[i];
        if (sl.period == 0) {
            continue;
        }
        if (sl.module->tick_period_ms() == 0) {   // module tắt tick
            sl.period = 0;
            continue;
        }
        if (!sl.schedule.due(now)) continue;
        sl.last_tick = now;
        sl.module->on_tick(now);
        if (sl.schedule.advance(osal::now_ms(), sl.period)) sl.overruns.fetch_add(1);   // không trôi, không chạy dồn
    }
}

void ModuleManager::run() {
    while (running_) process(50);
}

}  // namespace app
