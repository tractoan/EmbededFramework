#pragma once
// Lấy mẫu cảm biến theo kiểu plug-in (đóng với sửa đổi, mở để mở rộng):
//   ISensorTask       – MỘT nguồn dữ liệu: đọc device, đẩy kết quả ra msg::Topic<T>.
//   SensorScheduler   – một thread chạy một NHÓM task, theo dõi sức khỏe từng task, phát
//                       svc::evt::kSensorFault / kSensorRecovered lên EventBus. Không biết loại cảm biến nào.
//   SensorHub         – System giữ; sản phẩm đăng ký các nhóm, System khởi động/dừng chúng.
//
// Hai cơ chế lấy mẫu (ISensorTask::mode()):
//   Periodic : scheduler gọi sample() mỗi period_ms() – lịch không trôi; sample() phải trả về nhanh.
//              Nhiều task định kỳ dùng chung một thread (nhóm).        Adapter: SensorTask<>
//   Blocking : sample() tự CHỜ dữ liệu tối đa period_ms() (timeout) – driver chờ ngắt DRDY, dòng byte
//              UART (GNSS, máy thu RC)... Task chặn chiếm TRỌN thread của nhóm (nhóm chỉ có nó).
//              Hết timeout không có dữ liệu = lỗi (Timeout): N lần liên tiếp -> kSensorFault (dữ liệu cũ).
//                                                                       Adapter: BlockingSensorTask<>,
//                                                                                StreamSensorTask<>
//
//   static msg::Topic<ImuSample> imu_topic;
//   static svc::SensorTask<dev::IImu, ImuSample, &dev::IImu::read> imu{"imu", icm, imu_topic, 1};
//   static svc::SensorScheduler fast;   fast.add(&imu);
//   s.sensors.add(&fast, {"snsr_fast", osal::Priority::Realtime.lower(1), 2048, nullptr});
//
// Nhóm theo bus/nhịp, không theo loại cảm biến: task cùng nhóm chạy TUẦN TỰ trên một thread –
// cảm biến I2C chậm đặt chung với IMU 1 kHz sẽ làm trễ IMU.
// Độ phân giải lịch định kỳ: đồng hồ OSAL (1 ms). Nhanh hơn 1 kHz / jitter < 1 ms: dùng Blocking chờ ngắt DRDY.
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include "core/config.hpp"
#include "core/noncopyable.hpp"
#include "core/status.hpp"
#include "hal/uart.hpp"
#include "messaging/event_bus.hpp"
#include "messaging/topic.hpp"
#include "osal/mutex.hpp"
#include "osal/semaphore.hpp"
#include "osal/thread.hpp"
#include "osal/time.hpp"
#include "services/periodic_schedule.hpp"

#ifndef EP_CFG_MAX_SENSOR_TASKS
#define EP_CFG_MAX_SENSOR_TASKS 8   // mỗi nhóm
#endif
#ifndef EP_CFG_MAX_SENSOR_GROUPS
#define EP_CFG_MAX_SENSOR_GROUPS 4
#endif

namespace svc {

namespace evt {
inline constexpr msg::EventId kSensorFault     = msg::evt::kServiceBase + 2;   // payload: svc::SensorStatusEvent
inline constexpr msg::EventId kSensorRecovered = msg::evt::kServiceBase + 3;   // payload: svc::SensorStatusEvent
}  // namespace evt

// Payload của event báo mẫu mới (SensorTaskBase::notify_samples): giá trị nằm trên topic của task.
struct SensorSampleEvent {
    const char* name;         // tên task
    std::uint32_t sequence;   // TopicStamp::sequence của mẫu vừa publish
};

// Cách áp dụng cấu hình (SensorConfigurator::configure):
//   Immediate  – ghi thiết bị NGAY trên thread gọi (chờ khóa thiết bị có giới hạn), trả kết quả ghi.
//   NextSample – chỉ GỬI yêu cầu, trả ngay (không chặn, không đụng thiết bị); luồng lấy mẫu ghi ở đầu lần lấy
//                mẫu kế tiếp, ngay trước lần đọc. Nhiều yêu cầu trước nhịp: chỉ cái mới nhất được ghi.
//                Kết quả: last_status() / applied() / failures() / pending().
enum class ApplyMode : std::uint8_t { Immediate, NextSample };

// Payload của event kết quả cấu hình (SensorConfigurator::notify_results).
struct SensorConfigResult {
    const char* name;      // tên task
    core::Status status;   // kết quả Apply (Busy: không lấy được khóa thiết bị – chỉ Immediate)
    ApplyMode mode;
    std::uint16_t apply_ms;   // thời gian Apply của driver (ms, độ phân giải tick)
};

struct SensorStatusEvent {
    const char* name;          // tên task (chuỗi tĩnh, sống suốt chương trình)
    core::Status last_error;   // lỗi gần nhất (kSensorFault) / Ok (kSensorRecovered)
};

enum class SamplingMode : std::uint8_t { Periodic, Blocking };

using SensorClock = std::uint64_t (*)();   // thời gian ms (osal::now_ms hoặc đồng hồ giả trong test)

class ISensorTask {
public:
    virtual ~ISensorTask() = default;
    virtual const char* name() const = 0;
    virtual SamplingMode mode() const { return SamplingMode::Periodic; }
    // Periodic: chu kỳ lấy mẫu. Blocking: thời gian chờ dữ liệu tối đa (cũng là độ trễ tối đa khi dừng). > 0.
    virtual std::uint32_t period_ms() const = 0;
    // Đọc device + publish. clock() cho timestamp LÚC CÓ DỮ LIỆU (task chặn: sau khi chờ xong).
    // Lỗi / Timeout -> tính vào sức khỏe; topic giữ giá trị tốt cuối cùng.
    virtual core::Status sample(SensorClock clock) = 0;
};

class SensorScheduler;

// Cấu hình chờ nhịp: SensorConfigurator đăng ký với task; luồng lấy mẫu gọi apply_pending() đầu lần lấy mẫu kế
// tiếp, đang giữ khóa thiết bị.
class IDeferredConfig {
public:
    virtual void apply_pending() = 0;   // luồng lấy mẫu, ĐANG giữ khóa thiết bị
    virtual void after_unlock() {}      // luồng lấy mẫu, SAU khi nhả khóa (vd. phát event kết quả)

protected:
    ~IDeferredConfig() = default;
};


// Nền chung của các adapter: KHÓA THIẾT BỊ, chu kỳ đổi được lúc chạy, bỏ mẫu sau khi đổi cấu hình.
// Lấy mẫu và cấu hình (SensorConfigurator) không bao giờ chạm thiết bị cùng lúc: mỗi lần đọc giữ khóa,
// cấu hình chen vào GIỮA hai lần đọc – không chờ nhịp lấy mẫu kế tiếp. Task chặn chờ theo lát slice_ms()
// và nhả khóa giữa các lát -> cấu hình chờ tối đa ~một lát.
class SensorTaskBase : public ISensorTask {
public:
    static constexpr std::uint32_t kSliceMs = 10;   // lát chờ danh định; thực tế slice_ms() = max(kSliceMs, 2 tick)
    static std::uint32_t slice_ms();
    // Lần chờ wait_ms (bắt đầu start, kết thúc end) trả về SỚM hơn mức một tick: driver không biết chờ.
    static bool returned_early(std::uint64_t start, std::uint64_t end, std::uint32_t wait_ms);

    std::uint32_t period_ms() const override { return period_.load(); }
    // Đổi chu kỳ (task chặn: timeout) – có hiệu lực NGAY: đánh thức scheduler để tính lại lịch.
    core::Status set_period_ms(std::uint32_t ms);

    // Khóa thiết bị cho CẤU HÌNH, chờ tối đa timeout_ms – block thật trên mutex (priority inheritance của OS
    // có tác dụng). Công bằng hai chiều: bên đang chờ báo hiệu, bên vừa nhả khóa nhường một nhịp ngắn –
    // task chặn không giành lại khóa ngay giữa hai lát khi có cấu hình chờ, và cấu hình liên tục không bỏ đói
    // việc lấy mẫu.
    bool lock_device(std::uint32_t timeout_ms);
    void unlock_device();
    void discard_next(std::uint32_t samples) { discard_.store(samples); }   // bỏ N mẫu kế tiếp (thời gian ổn định)

    void attach(SensorScheduler* owner) { owner_.store(owner); }   // SensorScheduler::add() gọi

    // Cấu hình chờ nhịp: một bộ cấu hình cho mỗi task. bind_deferred: false nếu task đã có bộ khác.
    bool bind_deferred(IDeferredConfig* c);
    void unbind_deferred(IDeferredConfig* c);
    void post_deferred() { deferred_pending_.store(true); }   // có yêu cầu mới: áp dụng ở lần lấy mẫu kế tiếp

    // Báo MỖI mẫu đã publish bằng event `id` (payload SensorSampleEvent) trên EventBus của nhóm – để module
    // nghiệp vụ xử lý từng mẫu đúng một lần trên thread của nó (không thăm dò topic, không lệch pha với tick).
    // CHỈ cho cảm biến nhịp thấp (≲ 50 Hz): mỗi event đi qua hàng đợi của mọi listener (DD-04). Gọi trước start.
    void notify_samples(msg::EventId id) {
        sample_event_  = id;
        notify_sample_ = true;
    }

    // Task chặn / dòng byte: chờ theo lát (mặc định) hay một lần cho cả timeout. Tắt chia lát cho driver mà mỗi
    // lần gọi Read có tác dụng phụ (vd. kích một lần chuyển đổi rồi chờ kết quả): khi đó cấu hình Immediate chờ
    // khóa tới hết timeout của task -> dùng ApplyMode::NextSample hoặc lock_timeout_ms ≥ timeout.
    void set_slicing(bool on) { slicing_.store(on); }
    bool slicing() const { return slicing_.load(); }

protected:
    explicit SensorTaskBase(std::uint32_t period_ms) : period_(period_ms) {}
    // Khóa thiết bị cho một lần đọc / một lát chờ (RAII).
    class SamplingGuard {
    public:
        explicit SamplingGuard(SensorTaskBase& t) : t_(t) { t_.sampling_lock(); }
        ~SamplingGuard() {
            t_.sampling_unlock();
            t_.after_sampling();   // việc của cấu hình chờ nhịp cần làm NGOÀI khóa (event kết quả)
        }
        SamplingGuard(const SamplingGuard&) = delete;
        SamplingGuard& operator=(const SamplingGuard&) = delete;

    private:
        SensorTaskBase& t_;
    };
    bool take_discard();   // true: mẫu này phải bỏ (đọc được nhưng không publish)
    void sample_published(std::uint32_t sequence);   // adapter gọi sau mỗi lần publish lên topic
    // Đầu MỖI lần lấy mẫu (sample()), đang giữ khóa thiết bị: áp dụng cấu hình chờ nhịp nếu có.
    void run_deferred() {
        if (deferred_pending_.load() && deferred_pending_.exchange(false)) {
            if (IDeferredConfig* d = deferred_.load()) {
                d->apply_pending();
                deferred_ran_ = true;
            }
        }
    }
    // Chờ của một lát: cả phần còn lại nếu tắt chia lát
    std::uint32_t wait_slice(std::uint32_t left) const {
        if (!slicing_.load()) return left;
        const std::uint32_t slice = slice_ms();
        return left < slice ? left : slice;
    }

private:
    void sampling_lock();
    void sampling_unlock();
    void after_sampling();
    osal::Mutex dev_mtx_{osal::MutexKind::PriorityInherit};   // configure() priority cao chờ luồng lấy mẫu
    std::atomic<std::uint32_t> config_waiting_{0};
    std::atomic<bool> sampler_waiting_{false};
    std::atomic<std::uint32_t> period_;
    std::atomic<std::uint32_t> discard_{0};
    std::atomic<SensorScheduler*> owner_{nullptr};
    std::atomic<IDeferredConfig*> deferred_{nullptr};
    std::atomic<bool> deferred_pending_{false};
    std::atomic<std::uint32_t> deferred_calls_{0};   // luồng lấy mẫu đang gọi vào bộ cấu hình (hủy an toàn)
    bool deferred_ran_ = false;                       // chỉ luồng lấy mẫu
    std::atomic<std::uint32_t> config_acquired_{0}, sampler_acquired_{0};   // đếm lần lấy khóa (nhường khóa)
    std::atomic<bool> slicing_{true};
    msg::EventId sample_event_ = 0;
    bool notify_sample_        = false;
};

// Định kỳ: Read là method của Device (có thể là interface, vd. &device::ITemperatureSensor::read_deci_celsius).
template <typename Device, typename Sample, core::Status (Device::*Read)(Sample&)>
class SensorTask final : public SensorTaskBase {
public:
    SensorTask(const char* name, Device& device, msg::Topic<Sample>& out, std::uint32_t period_ms)
        : SensorTaskBase(period_ms), name_(name), device_(device), out_(out) {}

    const char* name() const override { return name_; }
    core::Status sample(SensorClock clock) override {
        Sample s{};
        core::Status st;
        {
            SamplingGuard g(*this);
            run_deferred();
            st = (device_.*Read)(s);
        }
        if (core::is_ok(st) && !take_discard()) {
            out_.publish(s, clock());
            sample_published(out_.sequence());
        }
        return st;
    }

private:
    const char* name_;
    Device& device_;
    msg::Topic<Sample>& out_;
};

// Chặn: driver có hàm đọc chờ dữ liệu với timeout, vd. chờ semaphore do ISR DRDY give_from_isr().
// Read trả Ok khi có mẫu, Timeout khi hết thời gian chờ. Gọi Read theo lát slice_ms() (nhả khóa giữa các lát).
template <typename Device, typename Sample, core::Status (Device::*Read)(Sample&, std::uint32_t)>
class BlockingSensorTask final : public SensorTaskBase {
public:
    BlockingSensorTask(const char* name, Device& device, msg::Topic<Sample>& out, std::uint32_t timeout_ms)
        : SensorTaskBase(timeout_ms), name_(name), device_(device), out_(out) {}

    const char* name() const override { return name_; }
    SamplingMode mode() const override { return SamplingMode::Blocking; }
    core::Status sample(SensorClock clock) override {
        const std::uint64_t deadline = clock() + period_ms();
        for (bool first = true;; first = false) {
            const std::uint64_t now  = clock();
            const std::uint32_t left = now < deadline ? static_cast<std::uint32_t>(deadline - now) : 0u;
            const std::uint32_t wait = wait_slice(left);
            Sample s{};
            core::Status st;
            {
                SamplingGuard g(*this);
                if (first) run_deferred();   // nhịp = một lần sample(), không phải một lát
                st = (device_.*Read)(s, wait);
            }
            if (core::is_ok(st)) {
                if (!take_discard()) {
                    out_.publish(s, clock());
                    sample_published(out_.sequence());
                }
                return st;
            }
            if (st != core::Status::Timeout || left == 0 || clock() >= deadline) return st;   // lỗi thật / hết hạn
            if (returned_early(now, clock(), wait)) return st;   // Timeout trả về SỚM: driver không chờ -> không quay bận
        }
    }

private:
    const char* name_;
    Device& device_;
    msg::Topic<Sample>& out_;
};

// Chặn, dòng byte: đọc UART và đưa từng byte vào Parser cho tới khi ra MỘT mẫu hoàn chỉnh hoặc hết timeout.
// Parser (thường ở lớp device: NMEA/UBX, SBUS/CRSF...) chỉ cần:  bool feed(std::uint8_t byte, Sample& out);
//   trả true khi `out` vừa được điền một mẫu hoàn chỉnh; parser tự giữ trạng thái giữa các lần gọi
//   (mẫu bị cắt ngang giữa hai lần đọc vẫn ghép đúng). Nhiều mẫu trong một lần đọc: publish từng mẫu.
// Đọc theo lát slice_ms(), giữ khóa thiết bị (UART + parser) trong mỗi lát.
template <typename Parser, typename Sample>
class StreamSensorTask final : public SensorTaskBase {
public:
    static constexpr std::size_t kChunk = 32;   // byte mỗi lần đọc UART (buffer trên stack)

    StreamSensorTask(const char* name, hal::IUart& uart, Parser& parser, msg::Topic<Sample>& out,
                     std::uint32_t timeout_ms)
        : SensorTaskBase(timeout_ms), name_(name), uart_(uart), parser_(parser), out_(out) {}

    const char* name() const override { return name_; }
    SamplingMode mode() const override { return SamplingMode::Blocking; }
    core::Status sample(SensorClock clock) override {
        const std::uint64_t deadline = clock() + period_ms();
        bool got                     = false;
        for (bool first = true; !got; first = false) {
            const std::uint64_t now  = clock();
            const std::uint32_t left = now < deadline ? static_cast<std::uint32_t>(deadline - now) : 0u;
            const std::uint32_t wait = wait_slice(left);
            std::size_t n;
            bool published = false;
            {
                SamplingGuard g(*this);
                if (first) run_deferred();
                std::uint8_t buf[kChunk];
                n = uart_.read(buf, sizeof(buf), wait);
                for (std::size_t i = 0; i < n; ++i) {
                    Sample s{};
                    if (parser_.feed(buf[i], s)) {
                        if (!take_discard()) {
                            out_.publish(s, clock());
                            published = true;
                        }
                        got = true;
                    }
                }
            }
            // Báo mẫu NGOÀI khóa thiết bị (listener có thể gọi configure() trên chính task này). Nhiều mẫu trong
            // một lần đọc: báo một lần với mẫu mới nhất (topic chỉ giữ giá trị mới nhất).
            if (published) sample_published(out_.sequence());
            bytes_ += static_cast<std::uint32_t>(n);
            if (got || left == 0) break;
            // 0 byte mà trả về SỚM hơn thời gian chờ: UART không chờ được (đóng/lỗi) -> dừng, không quay bận;
            // scheduler nghỉ phần còn lại của timeout.
            if (n == 0 && returned_early(now, clock(), wait)) break;
        }
        return got ? core::Status::Ok : core::Status::Timeout;
    }
    std::uint32_t bytes() const { return bytes_; }   // tổng byte đã nhận (chẩn đoán)

private:
    const char* name_;
    hal::IUart& uart_;
    Parser& parser_;
    msg::Topic<Sample>& out_;
    std::uint32_t bytes_ = 0;
};

// Cấu hình cảm biến, hai cách (ApplyMode):
//   Immediate (mặc định) – áp dụng NGAY trên thread người gọi: chiếm khóa thiết bị của task (chờ tối đa
//     lock_timeout_ms – một lần đọc đang dở / một lát chờ của task chặn), gọi Apply, nhả khóa; trả kết quả ghi.
//   NextSample – gửi yêu cầu rồi trả ngay; luồng lấy mẫu gọi Apply đầu lần lấy mẫu kế tiếp (trước lần đọc).
//     Không chặn người gọi (hợp với listener EventBus, ISR-thread, vòng điều khiển), không tranh khóa; cấu hình
//     luôn rơi vào ĐÚNG ranh giới giữa hai mẫu. Trước khi scheduler chạy: áp dụng ở mẫu đầu tiên.
// Thành công (cả hai cách): bỏ settle_samples mẫu kế tiếp (thời gian ổn định). Yêu cầu sau thắng yêu cầu trước:
// một lần Immediate thành công hủy yêu cầu NextSample gửi TRƯỚC nó.
// Thời gian Apply của driver được đo (last_apply_ms / max_apply_ms): NextSample chạy Apply trên luồng lấy mẫu –
// Apply chậm (reset chip, self-test) làm trễ cả nhóm và tính vào overrun. notify_results(): phát event kết quả
// (SensorConfigResult) sau mỗi lần áp dụng, NGOÀI khóa thiết bị – NextSample: trên luồng lấy mẫu, ngay sau lần
// đọc đầu tiên với cấu hình mới.
//   static svc::SensorConfigurator<device::Tmp102, device::Tmp102Config, &device::Tmp102::apply> tmp_cfg{task, tmp102};
//   tmp_cfg.configure(cfg);                               // Ok / lỗi bus / Busy – đã nằm trên chip
//   tmp_cfg.configure(cfg, svc::ApplyMode::NextSample);   // Ok = đã nhận; kết quả: last_status()
template <typename Device, typename Config, core::Status (Device::*Apply)(const Config&)>
class SensorConfigurator : core::NonCopyable, private IDeferredConfig {
public:
    SensorConfigurator(SensorTaskBase& task, Device& device, std::uint32_t settle_samples = 0,
                       std::uint32_t lock_timeout_ms = 50)
        : task_(task), device_(device), settle_(settle_samples), lock_timeout_ms_(lock_timeout_ms) {}
    ~SensorConfigurator() { task_.unbind_deferred(this); }

    core::Status configure(const Config& cfg, ApplyMode mode = ApplyMode::Immediate) {
        return mode == ApplyMode::NextSample ? request(cfg) : apply_now(cfg);
    }
    bool pending() const {   // còn yêu cầu NextSample chưa áp dụng
        osal::LockGuard g(mtx_);
        return has_pending_;
    }
    bool current(Config& out) const {   // cấu hình đang áp dụng (lần thành công gần nhất)
        osal::LockGuard g(mtx_);
        if (have_) out = current_;
        return have_;
    }
    core::Status last_status() const { return static_cast<core::Status>(last_status_.load()); }   // lần ghi gần nhất
    std::uint32_t applied() const { return applied_.load(); }
    std::uint32_t failures() const { return failures_.load(); }
    std::uint32_t last_apply_ms() const { return last_apply_ms_.load(); }
    std::uint32_t max_apply_ms() const { return max_apply_ms_.load(); }
    // Phát event `id` (payload SensorConfigResult) sau mỗi lần áp dụng (cả hai cách). Gọi trước khi dùng.
    void notify_results(msg::EventBus* bus, msg::EventId id) {
        bus_      = bus;
        event_id_ = id;
    }

private:
    core::Status request(const Config& cfg) {
        if (!task_.bind_deferred(this)) return core::Status::Busy;   // task đã có bộ cấu hình khác
        {
            osal::LockGuard g(mtx_);
            pending_     = cfg;
            pending_seq_ = ++seq_;
            has_pending_ = true;
        }
        task_.post_deferred();
        return core::Status::Ok;
    }

    core::Status apply_now(const Config& cfg) {
        std::uint32_t my_seq;
        {
            osal::LockGuard g(mtx_);
            my_seq = ++seq_;
        }
        if (!task_.lock_device(lock_timeout_ms_)) {
            failures_.fetch_add(1);
            last_status_.store(static_cast<std::int8_t>(core::Status::Busy));
            publish(core::Status::Busy, ApplyMode::Immediate, 0);
            return core::Status::Busy;   // thiết bị bận quá lâu (vd. driver kẹt)
        }
        std::uint32_t ms      = 0;
        const core::Status st = finish(timed_apply(cfg, ms), cfg, my_seq);
        task_.unlock_device();
        publish(st, ApplyMode::Immediate, ms);
        return st;
    }

    // Luồng lấy mẫu, đang giữ khóa thiết bị.
    void apply_pending() override {
        Config cfg;
        std::uint32_t seq;
        {
            osal::LockGuard g(mtx_);
            if (!has_pending_) return;
            cfg          = pending_;
            seq          = pending_seq_;
            has_pending_ = false;
        }
        std::uint32_t ms = 0;
        deferred_status_ = finish(timed_apply(cfg, ms), cfg, seq);
        deferred_ms_     = ms;
        deferred_done_   = true;   // event phát trong after_unlock(), khi đã nhả khóa
    }

    void after_unlock() override {   // luồng lấy mẫu, ngoài khóa thiết bị
        if (!deferred_done_) return;
        deferred_done_ = false;
        publish(deferred_status_, ApplyMode::NextSample, deferred_ms_);
    }

    core::Status timed_apply(const Config& cfg, std::uint32_t& ms) {
        const std::uint64_t t0 = osal::now_ms();
        const core::Status st  = (device_.*Apply)(cfg);
        const std::uint64_t t1 = osal::now_ms();
        ms                     = t1 > t0 ? static_cast<std::uint32_t>(t1 - t0) : 0u;
        last_apply_ms_.store(ms);
        std::uint32_t prev = max_apply_ms_.load();
        while (ms > prev && !max_apply_ms_.compare_exchange_weak(prev, ms)) {
        }
        return st;
    }

    void publish(core::Status st, ApplyMode mode, std::uint32_t ms) {
        if (bus_ == nullptr) return;
        const SensorConfigResult r{task_.name(), st, mode, static_cast<std::uint16_t>(ms > 0xFFFFu ? 0xFFFFu : ms)};
        bus_->publish(msg::Event::make(event_id_, r));
    }

    // Gọi khi đang giữ khóa thiết bị.
    core::Status finish(core::Status st, const Config& cfg, std::uint32_t seq) {
        if (core::is_ok(st)) {
            {
                osal::LockGuard g(mtx_);
                current_ = cfg;
                have_    = true;
                if (has_pending_ && pending_seq_ < seq) has_pending_ = false;   // yêu cầu cũ hơn: đã bị thay
            }
            if (settle_ != 0) task_.discard_next(settle_);
            applied_.fetch_add(1);
        } else {
            failures_.fetch_add(1);
        }
        last_status_.store(static_cast<std::int8_t>(st));
        return st;
    }

    SensorTaskBase& task_;
    Device& device_;
    std::uint32_t settle_;
    std::uint32_t lock_timeout_ms_;
    mutable osal::Mutex mtx_;   // current_, pending_, seq
    Config current_{};
    Config pending_{};
    bool have_               = false;
    bool has_pending_        = false;
    std::uint32_t seq_       = 0;
    std::uint32_t pending_seq_ = 0;
    std::atomic<std::int8_t> last_status_{0};
    std::atomic<std::uint32_t> applied_{0}, failures_{0};
    std::atomic<std::uint32_t> last_apply_ms_{0}, max_apply_ms_{0};
    msg::EventBus* bus_   = nullptr;
    msg::EventId event_id_ = 0;
    // Kết quả NextSample chờ phát (chỉ luồng lấy mẫu ghi/đọc)
    core::Status deferred_status_ = core::Status::Ok;
    std::uint32_t deferred_ms_    = 0;
    bool deferred_done_           = false;
};

struct SensorHealth {
    const char* name               = nullptr;
    std::uint32_t period_ms        = 0;
    std::uint32_t samples_ok       = 0;
    std::uint32_t errors           = 0;   // tổng số lần đọc lỗi
    std::uint32_t consecutive      = 0;   // lỗi liên tiếp hiện tại
    std::uint32_t overruns         = 0;   // định kỳ: số lần lỡ ít nhất một chu kỳ (lịch bị đặt lại)
    std::uint32_t max_exec_ms      = 0;   // thời gian sample() dài nhất (task chặn: gồm cả thời gian chờ)
    SamplingMode mode              = SamplingMode::Periodic;
    std::uint64_t last_ok_ms       = 0;
    core::Status last_error        = core::Status::Ok;
    bool faulted                   = false;
};

class SensorScheduler : core::NonCopyable {
public:
    using Clock = std::uint64_t (*)();
    struct Config {
        std::uint32_t fault_threshold = 3;   // số lỗi liên tiếp -> kSensorFault
        Clock clock = nullptr;               // nullptr = osal::now_ms (test: đồng hồ giả, tất định)
    };

    SensorScheduler() = default;
    explicit SensorScheduler(Config cfg) : cfg_(cfg) {}
    ~SensorScheduler() { stop(); }

    // Trước start(). Task Blocking phải đứng một mình trong nhóm (InvalidArg nếu trộn).
    core::Status add(ISensorTask* task);
    core::Status add(SensorTaskBase* task);   // + nhận thông báo đổi chu kỳ để áp dụng ngay
    core::Status add(std::nullptr_t) { return core::Status::InvalidArg; }
    void notify() { wake_.give(); }          // đánh thức thread để tính lại lịch (vd. đổi chu kỳ)
    bool blocking() const { return count_ == 1 && slots_[0].task->mode() == SamplingMode::Blocking; }
    // bus: nơi phát kSensorFault / kSensorRecovered (nullptr = không phát)
    core::Status start(const osal::ThreadConfig& thread, msg::EventBus* bus);
    void stop();
    bool running() const { return running_.load(); }
    // Nơi phát kSensorFault / kSensorRecovered khi dùng run_due() trực tiếp (start() tự gắn).
    void set_event_bus(msg::EventBus* bus) { bus_ = bus; }
    msg::EventBus* event_bus() const { return bus_; }

    // Một vòng: nhóm định kỳ – chạy mọi task đến hạn (theo Config::clock), trả số ms tới hạn kế tiếp;
    // nhóm chặn – một lần sample() (chờ tối đa timeout của task), trả 0 (hoặc thời gian nghỉ nếu lỗi trả về sớm).
    // Thread của scheduler gọi hàm này; test / super-loop bare-metal gọi trực tiếp (không cần start()).
    std::uint32_t run_due();

    std::size_t count() const { return count_; }
    bool health(std::size_t index, SensorHealth& out) const;   // bản chụp nhất quán (an toàn từ thread khác)

private:
    void run();
    void record(std::size_t i, core::Status st, std::uint64_t now_ms, std::uint32_t exec_ms, bool overrun);
    std::uint64_t now() const;
    SensorClock clock() const;
    std::uint32_t run_blocking_once();

    struct Slot {
        ISensorTask* task       = nullptr;
        PeriodicSchedule schedule;
        std::uint32_t period    = 0;   // chu kỳ dùng cho lần lập lịch trước (phát hiện đổi chu kỳ)
        std::uint64_t last_start = 0;
        SensorHealth health{};
    };
    Config cfg_{};
    std::array<Slot, EP_CFG_MAX_SENSOR_TASKS> slots_{};
    std::size_t count_      = 0;
    msg::EventBus* bus_     = nullptr;
    mutable osal::Mutex health_mtx_;   // chỉ bảo vệ Slot::health (đọc từ CLI); giữ rất ngắn
    osal::Thread thread_;
    std::atomic<bool> running_{false};
    osal::Semaphore wake_{0, 1};
};

// Các nhóm cảm biến của sản phẩm; System khởi động trước module và dừng sau kênh truyền thông.
class SensorHub : core::NonCopyable {
public:
    core::Status add(SensorScheduler* group, const osal::ThreadConfig& thread);
    core::Status start(msg::EventBus* bus);   // lỗi: dừng các nhóm đã chạy rồi trả lỗi
    void stop();
    std::size_t count() const { return count_; }
    SensorScheduler* at(std::size_t i) const { return i < count_ ? groups_[i].group : nullptr; }
    const char* thread_name(std::size_t i) const { return i < count_ ? groups_[i].thread.name : nullptr; }

private:
    struct Group {
        SensorScheduler* group = nullptr;
        osal::ThreadConfig thread{};
    };
    std::array<Group, EP_CFG_MAX_SENSOR_GROUPS> groups_{};
    std::size_t count_ = 0;
};

}  // namespace svc
