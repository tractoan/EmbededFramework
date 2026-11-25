#include "services/sensor_scheduler.hpp"

#include "osal/time.hpp"
#include "services/logger.hpp"

namespace svc {

namespace {
constexpr const char* kTag     = "sensors";
constexpr std::uint32_t kPollMs = 50;   // chờ tối đa mỗi vòng để kịp thấy yêu cầu dừng

// Nhường khóa thiết bị cho bên đang chờ (vừa nhả khóa xong). Thử yield trước: đủ khi bên kia cùng/cao priority
// hoặc mutex trao quyền thẳng cho bên chờ (PI futex Linux). Chỉ khi bên kia VẪN chưa lấy được khóa mới ngủ 1 tick
// (bên chờ priority thấp hơn: yield không cho nó chạy).
void hand_off(const std::atomic<std::uint32_t>& acquired, std::uint32_t before) {
    osal::yield();
    if (acquired.load() != before) return;
    osal::sleep_ms(1);
}
}  // namespace

// ------------------------------------------------------- SensorTaskBase
core::Status SensorTaskBase::set_period_ms(std::uint32_t ms) {
    if (ms == 0) return core::Status::InvalidArg;
    period_.store(ms);
    if (SensorScheduler* s = owner_.load()) s->notify();   // tính lại lịch ngay, không chờ hết lượt ngủ cũ
    return core::Status::Ok;
}

bool SensorTaskBase::lock_device(std::uint32_t timeout_ms) {
    config_waiting_.fetch_add(1);   // báo cho luồng lấy mẫu: nhường khóa giữa hai lát
    // Chờ THẬT trên mutex (không thử + ngủ): OS biết thread này đang chờ khóa nên nâng priority luồng lấy mẫu
    // đang giữ khóa (priority inheritance) – thread priority trung bình không chen vào làm cấu hình hết hạn.
    const bool ok = dev_mtx_.try_lock(timeout_ms);
    if (ok) config_acquired_.fetch_add(1);
    config_waiting_.fetch_sub(1);
    return ok;
}

std::uint32_t SensorTaskBase::slice_ms() {
    const std::uint32_t two_ticks = 2u * osal::tick_ms();   // ≥ 2 tick: phân biệt được "chờ đủ" với "trả về ngay"
    return kSliceMs > two_ticks ? kSliceMs : two_ticks;
}

bool SensorTaskBase::returned_early(std::uint64_t start, std::uint64_t end, std::uint32_t wait_ms) {
    // Chờ N tick trên RTOS có thể kết thúc sớm tới gần một tick (ranh giới tick) -> cho phép sai một tick.
    return end + osal::tick_ms() < start + wait_ms;
}

void SensorTaskBase::unlock_device() {
    const bool waiting         = sampler_waiting_.load();
    const std::uint32_t before = sampler_acquired_.load();
    dev_mtx_.unlock();
    if (waiting) hand_off(sampler_acquired_, before);   // cấu hình liên tục không được bỏ đói việc lấy mẫu
}

void SensorTaskBase::sampling_lock() {
    sampler_waiting_.store(true);
    dev_mtx_.lock();
    sampler_acquired_.fetch_add(1);
    sampler_waiting_.store(false);
}

void SensorTaskBase::sampling_unlock() {
    const bool waiting         = config_waiting_.load() > 0;
    const std::uint32_t before = config_acquired_.load();
    dev_mtx_.unlock();
    if (waiting) hand_off(config_acquired_, before);   // cho cấu hình đang chờ chen vào trước lát kế tiếp
}

void SensorTaskBase::after_sampling() {
    if (!deferred_ran_) return;
    deferred_ran_ = false;
    deferred_calls_.fetch_add(1);   // unbind_deferred() chờ tới khi không còn lời gọi nào vào bộ cấu hình
    if (IDeferredConfig* d = deferred_.load()) d->after_unlock();
    deferred_calls_.fetch_sub(1);
}

void SensorTaskBase::sample_published(std::uint32_t sequence) {
    if (!notify_sample_) return;
    SensorScheduler* s = owner_.load();
    msg::EventBus* bus = s != nullptr ? s->event_bus() : nullptr;
    if (bus != nullptr) bus->publish(msg::Event::make(sample_event_, SensorSampleEvent{name(), sequence}));
}

bool SensorTaskBase::bind_deferred(IDeferredConfig* c) {
    IDeferredConfig* expected = nullptr;
    return deferred_.compare_exchange_strong(expected, c) || expected == c;
}

void SensorTaskBase::unbind_deferred(IDeferredConfig* c) {
    // Hủy bộ cấu hình an toàn khi luồng lấy mẫu đang chạy: apply_pending() chạy dưới khóa thiết bị -> gỡ dưới
    // khóa; after_unlock() chạy ngoài khóa -> chờ lời gọi đang dở kết thúc.
    dev_mtx_.lock();
    IDeferredConfig* expected = c;
    deferred_.compare_exchange_strong(expected, nullptr);
    dev_mtx_.unlock();
    while (deferred_calls_.load() != 0) osal::yield();
}

bool SensorTaskBase::take_discard() {
    std::uint32_t n = discard_.load();
    while (n > 0 && !discard_.compare_exchange_weak(n, n - 1)) {
    }
    return n > 0;
}

// ------------------------------------------------------- SensorScheduler
core::Status SensorScheduler::add(SensorTaskBase* task) {
    const core::Status st = add(static_cast<ISensorTask*>(task));
    if (core::is_ok(st)) task->attach(this);
    return st;
}

core::Status SensorScheduler::add(ISensorTask* task) {
    if (task == nullptr || task->period_ms() == 0) return core::Status::InvalidArg;
    if (running_.load()) return core::Status::Busy;
    // Task chặn chiếm trọn thread: không trộn với task khác (nó sẽ làm trễ cả nhóm).
    const bool is_blocking = task->mode() == SamplingMode::Blocking;
    if (count_ > 0 && (is_blocking || slots_[0].task->mode() == SamplingMode::Blocking)) {
        LOGE(kTag, "'%s': a blocking sensor task needs its own SensorScheduler", task->name());
        return core::Status::InvalidArg;
    }
    if (count_ >= slots_.size()) return core::Status::NoMemory;
    Slot& s            = slots_[count_++];
    s.task             = task;
    s.health.name      = task->name();
    s.health.period_ms = task->period_ms();
    s.health.mode      = task->mode();
    return core::Status::Ok;
}

std::uint64_t SensorScheduler::now() const { return cfg_.clock != nullptr ? cfg_.clock() : osal::now_ms(); }
SensorClock SensorScheduler::clock() const { return cfg_.clock != nullptr ? cfg_.clock : &osal::now_ms; }

std::uint32_t SensorScheduler::run_blocking_once() {
    const std::uint64_t start  = now();
    const core::Status st      = slots_[0].task->sample(clock());   // tự chờ dữ liệu, tối đa timeout của task
    const std::uint64_t after  = now();
    const std::uint32_t exec   = after > start ? static_cast<std::uint32_t>(after - start) : 0u;
    const std::uint32_t period = slots_[0].task->period_ms();
    record(0, st, after, exec, false);
    // Lỗi trả về NGAY (UART đóng, bus lỗi...) thay vì chờ: nghỉ phần còn lại của timeout, nếu không thread
    // priority cao sẽ quay liên tục và chiếm CPU. Có dữ liệu thì đọc tiếp ngay.
    return (!core::is_ok(st) && exec < period) ? period - exec : 0u;
}

std::uint32_t SensorScheduler::run_due() {
    if (count_ == 0) return kPollMs;
    if (blocking()) return run_blocking_once();
    for (std::size_t i = 0; i < count_; ++i) {
        Slot& s                     = slots_[i];
        const std::uint64_t start   = now();
        const std::uint32_t period  = s.task->period_ms();
        if (s.period != 0 && period != s.period) {   // chu kỳ vừa đổi: lần kế tiếp = lần trước + chu kỳ MỚI
            s.schedule.reschedule(s.last_start + period);
            osal::LockGuard g(health_mtx_);
            s.health.period_ms = period;
        }
        s.period = period;
        if (!s.schedule.due(start)) continue;   // lần đầu: lấy mẫu ngay
        s.last_start              = start;
        const core::Status st     = s.task->sample(clock());
        const std::uint64_t after = now();
        const std::uint32_t exec  = after > start ? static_cast<std::uint32_t>(after - start) : 0u;
        const bool overrun        = s.schedule.advance(after, period);   // không trôi, không chạy dồn
        record(i, st, start, exec, overrun);
    }
    const std::uint64_t t = now();
    std::uint32_t wait    = kPollMs;
    for (std::size_t i = 0; i < count_; ++i) {
        const std::uint32_t until = slots_[i].schedule.wait(t, kPollMs);
        if (until < wait) wait = until;
    }
    return wait;
}

void SensorScheduler::record(std::size_t i, core::Status st, std::uint64_t now_ms, std::uint32_t exec_ms,
                             bool overrun) {
    Slot& s          = slots_[i];
    bool fault_now   = false;
    bool recover_now = false;
    {
        osal::LockGuard g(health_mtx_);
        SensorHealth& h = s.health;
        if (exec_ms > h.max_exec_ms) h.max_exec_ms = exec_ms;
        if (overrun) ++h.overruns;
        if (core::is_ok(st)) {
            ++h.samples_ok;
            h.consecutive = 0;
            h.last_ok_ms  = now_ms;
            if (h.faulted) {
                h.faulted   = false;
                recover_now = true;
            }
        } else {
            ++h.errors;
            ++h.consecutive;
            h.last_error = st;
            if (!h.faulted && h.consecutive >= cfg_.fault_threshold) {
                h.faulted = true;
                fault_now = true;
            }
        }
    }
    // Phát event ngoài khóa: listener (vd. ModuleManager) chỉ đẩy vào hàng đợi của nó.
    if (fault_now) {
        LOGW(kTag, "'%s' faulted after %lu consecutive errors (%s)", s.task->name(),
             static_cast<unsigned long>(cfg_.fault_threshold), core::to_string(st));
        if (bus_ != nullptr) bus_->publish(msg::Event::make(evt::kSensorFault, SensorStatusEvent{s.task->name(), st}));
    } else if (recover_now) {
        LOGI(kTag, "'%s' recovered", s.task->name());
        if (bus_ != nullptr) {
            bus_->publish(msg::Event::make(evt::kSensorRecovered, SensorStatusEvent{s.task->name(), core::Status::Ok}));
        }
    }
}

bool SensorScheduler::health(std::size_t index, SensorHealth& out) const {
    if (index >= count_) return false;
    osal::LockGuard g(health_mtx_);
    out = slots_[index].health;
    return true;
}

core::Status SensorScheduler::start(const osal::ThreadConfig& thread, msg::EventBus* bus) {
    if (running_.load()) return core::Status::Busy;
    if (count_ == 0) return core::Status::InvalidArg;
    bus_     = bus;
    running_ = true;
    const core::Status st = thread_.start(thread, &osal::Thread::invoke<SensorScheduler, &SensorScheduler::run>, this);
    if (!core::is_ok(st)) running_ = false;
    return st;
}

void SensorScheduler::stop() {
    running_ = false;
    wake_.give();
    thread_.join();   // an toàn khi chưa từng start
}

void SensorScheduler::run() {
    while (running_.load()) {
        std::uint32_t wait = run_due();
        if (wait == 0) {
            osal::yield();
            continue;
        }
        while (wait > 0 && running_.load()) {   // ngủ ĐỦ, chia lát để kịp thấy yêu cầu dừng
            const std::uint32_t step = wait < kPollMs ? wait : kPollMs;
            if (wake_.take(step)) break;           // notify(): chu kỳ đổi -> tính lại lịch ngay
            wait -= step;
        }
    }
}

// ------------------------------------------------------------- SensorHub
core::Status SensorHub::add(SensorScheduler* group, const osal::ThreadConfig& thread) {
    if (group == nullptr) return core::Status::InvalidArg;
    if (count_ >= groups_.size()) return core::Status::NoMemory;
    groups_[count_++] = Group{group, thread};
    return core::Status::Ok;
}

core::Status SensorHub::start(msg::EventBus* bus) {
    for (std::size_t i = 0; i < count_; ++i) {
        const core::Status st = groups_[i].group->start(groups_[i].thread, bus);
        if (!core::is_ok(st)) {
            LOGE(kTag, "sensor group '%s' failed to start: %s", groups_[i].thread.name, core::to_string(st));
            stop();
            return st;
        }
    }
    return core::Status::Ok;
}

void SensorHub::stop() {
    for (std::size_t i = count_; i-- > 0;) groups_[i].group->stop();
}

}  // namespace svc
