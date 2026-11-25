#include "app/system.hpp"

#include <cstdlib>
#include <cstring>

#include "osal/memory.hpp"
#include "osal/time.hpp"
#include "messaging/buffer.hpp"

namespace app {

namespace {
constexpr const char* kTag = "system";

core::Status task_start_failed(const char* what, core::Status st) {
    const osal::StackPoolStats sp = osal::stack_pool_stats();
    LOGE(kTag, "cannot start %s task(s): %s (stack pool %lu/%lu B used) - check TaskPlan / EP_CFG_STACK_POOL_BYTES",
         what, core::to_string(st), static_cast<unsigned long>(sp.used), static_cast<unsigned long>(sp.capacity));
    return st;
}
}

core::Status System::init(const char* product_name, ProductSetupFn setup) {
    product_ = product_name;

    // 1. Phần cứng + log sớm nhất có thể
    core::Status st = board_.init();
    if (!core::is_ok(st)) return st;
    hal::IUart* console = board_.uart(hal::UartId::Console);
    log_sink_.attach(console);
    svc::Logger::instance().add_sink(&log_sink_);
    LOGI(kTag, "boot: product='%s' board='%s'", product_, board_.name());

    // 2. Services
    params_.init(board_.storage(), &bus_);
    param_cli_.init(&params_);
    commands_.register_command({"param", "list | get <n> | set <n> <v> | save | reset", &param_cli_});
    commands_.register_command({"sys", "info | modules | sensors | outputs | tasks | buffers | log <0-5> | reboot | quit", &sys_cli_});
    leds_.bind(svc::LedId::Status, board_.gpio(hal::GpioId::StatusLed));
    leds_.bind(svc::LedId::Alarm, board_.gpio(hal::GpioId::AlarmLed));
    // LED là một output loại Indicator: OutputHub lo vòng đời (an toàn lúc khởi động/tắt, thread 50 ms).
    st = outputs_.add(&leds_.output(), tasks_.leds);
    if (!core::is_ok(st)) return st;
    leds_.set(svc::LedId::Status, svc::LedPattern::Heartbeat);   // áp dụng khi thread LED chạy

    // 3. Communication: kênh & giao thức do sản phẩm khai báo ở bước 5
    console_stream_.attach(console);
    st = links_.init(comm_services_);
    if (!core::is_ok(st)) return st;

    // 4. Thiết bị (driver gắn lên bus HAL)
    bring_up_devices();

    // 5. Sản phẩm: module nghiệp vụ + kênh truyền thông
    if (setup == nullptr) return core::Status::InvalidArg;
    // Làn ưu tiên của hàng đợi "app": lỗi / an toàn không được mất khi hàng đợi thường đầy (sản phẩm thêm event
    // nghiệp vụ của nó trong setup()).
    for (const msg::EventId id : {svc::evt::kSensorFault, svc::evt::kSensorRecovered, svc::evt::kOutputSafe,
                                  svc::evt::kOutputResumed, sys::kSystemShutdown}) {
        modules_.add_priority_event(id);
    }
    ProductSetup product_setup{modules_, links_, board_, console_stream_, tasks_, sensors_, devices_, outputs_};
    st = setup(product_setup);
    outputs_.write_safe_all();   // sớm nhất có thể: mọi output (LED, actuator) an toàn trước khi có gì chạy
    if (!core::is_ok(st)) {
        LOGE(kTag, "product setup failed: %s", core::to_string(st));
        return st;
    }
    st = modules_.init_all(ctx_);
    if (!core::is_ok(st)) return st;

    // 6. Nạp cấu hình đã lưu (gồm cả lựa chọn giao thức của từng kênh) (sau khi mọi module đã đăng ký tham số)
    st = params_.load();
    if (core::is_ok(st)) {
        LOGI(kTag, "parameters loaded from NV (%u)", static_cast<unsigned>(params_.count()));
    } else {
        LOGW(kTag, "NV params unavailable (%s) -> defaults", core::to_string(st));
    }

    // 7. Chạy
    // Từ đây đã có thread đang chạy: lỗi khởi động phải dừng sạch chúng trước khi trả về,
    // nếu không, thread còn sống sẽ khiến việc hủy System bị treo.
    // Cảm biến trước module: tick/event đầu tiên của module đã có dữ liệu trên topic.
    // Output (thread riêng + giám sát nếu cần) sau cảm biến, trước module: sẵn sàng nhận lệnh (actuator chưa arm).
    st = sensors_.start(&bus_);
    if (core::is_ok(st)) {
        st = outputs_.start(&bus_, tasks_.output_supervisor);
        if (!core::is_ok(st)) task_start_failed("output", st);
    } else {
        task_start_failed("sensor", st);
    }
    if (core::is_ok(st)) {
        st = modules_.start(tasks_.app);
        if (core::is_ok(st)) {
            st = links_.start();
            if (!core::is_ok(st)) task_start_failed("comm channels", st);
        } else {
            task_start_failed("app", st);
        }
    }
    if (!core::is_ok(st)) {
        shutdown();
        return st;
    }

    bus_.publish(msg::Event::make(app::sys::kSystemStarted));
    // 8. Hết giai đoạn khởi động: mọi thread đã tạo, mọi bộ nhớ đã cấp.
    //    Từ đây cấp phát heap / lấy stack mới là vi phạm (xem osal/memory.hpp).
    osal::end_startup();
    const osal::StackPoolStats sp = osal::stack_pool_stats();
    LOGI(kTag, "system started: %u threads, stack pool %lu/%lu B, heap sealed",
         static_cast<unsigned>(osal::thread_count()), static_cast<unsigned long>(sp.used),
         static_cast<unsigned long>(sp.capacity));
    return core::Status::Ok;
}

void System::bring_up_devices() {
    if (hal::II2c* i2c = board_.i2c(hal::I2cId::Sensor)) {
        tmp102_.init(i2c, 0x48);
        devices_.temperature = &tmp102_;
    } else {
        LOGW(kTag, "no sensor bus on this board");
    }
}

void System::shutdown() {
    LOGI(kTag, "shutting down...");
    bus_.publish(msg::Event::make(app::sys::kSystemShutdown));
    links_.stop();
    outputs_.stop();   // ĐẦU TIÊN sau kênh: mọi output (kể cả LED) về an toàn trước khi dừng phần còn lại
    sensors_.stop();
    modules_.stop();
    LOGI(kTag, "halted");
}

int System::SysCli::on_command(int argc, char** argv, svc::CommandReply& out) {
    const char* sub = argc >= 2 ? argv[1] : "info";
    if (std::strcmp(sub, "info") == 0) {
        const std::uint64_t up = osal::now_ms();
        out.print("product : %s\r\nboard   : %s\r\nuptime  : %lu.%03lu s\r\nmodules : %u\r\ndropped : %lu events (+%lu priority)\r\n",
                  sys_.product_, sys_.board_.name(), static_cast<unsigned long>(up / 1000),
                  static_cast<unsigned long>(up % 1000), static_cast<unsigned>(sys_.modules_.count()),
                  static_cast<unsigned long>(sys_.modules_.dropped_events()),
                  static_cast<unsigned long>(sys_.modules_.dropped_priority_events()));
        return 0;
    }
    if (std::strcmp(sub, "modules") == 0) {
        for (std::size_t i = 0; i < sys_.modules_.count(); ++i) {
            IModule* m = sys_.modules_.at(i);
            out.print("  [%u] %-16s tick=%lu ms overruns=%lu", static_cast<unsigned>(i), m->name(),
                      static_cast<unsigned long>(m->tick_period_ms()),
                      static_cast<unsigned long>(sys_.modules_.tick_overruns(i)));
            if (const ModuleWorkerBase* w = m->worker()) {
                out.print("  worker=%s jobs=%lu dropped=%lu ticks=%lu queue=%u", w->config().name,
                          static_cast<unsigned long>(w->processed()), static_cast<unsigned long>(w->dropped()),
                          static_cast<unsigned long>(w->ticks()), static_cast<unsigned>(w->depth()));
            }
            out.print("\r\n");
        }
        return 0;
    }
    if (std::strcmp(sub, "sensors") == 0) {
        if (sys_.sensors_.count() == 0) out.print("  (no sensor groups)\r\n");
        for (std::size_t g = 0; g < sys_.sensors_.count(); ++g) {
            const svc::SensorScheduler* grp = sys_.sensors_.at(g);
            out.print("  group '%s' %s\r\n", sys_.sensors_.thread_name(g), grp->running() ? "running" : "stopped");
            svc::SensorHealth h;
            for (std::size_t i = 0; grp->health(i, h); ++i) {
                const bool blk = h.mode == svc::SamplingMode::Blocking;
                out.print("    %-10s %-8s %5lu ms ok=%lu err=%lu overrun=%lu max=%lu ms %s%s\r\n", h.name,
                          blk ? "blocking" : "periodic", static_cast<unsigned long>(h.period_ms),
                          static_cast<unsigned long>(h.samples_ok),
                          static_cast<unsigned long>(h.errors), static_cast<unsigned long>(h.overruns),
                          static_cast<unsigned long>(h.max_exec_ms), h.faulted ? "FAULT " : "",
                          h.errors ? core::to_string(h.last_error) : "");
            }
        }
        return 0;
    }
    if (std::strcmp(sub, "outputs") == 0) {
        if (sys_.outputs_.count() == 0) out.print("  (no outputs)\r\n");
        for (std::size_t i = 0; i < sys_.outputs_.count(); ++i) {
            const svc::OutputStatus o = sys_.outputs_.at(i)->status();
            out.print("  %-10s %-9s %-8s %-11s %s cmd=%lu rej=%lu upd=%lu overrun=%lu safe=%lu\r\n", o.name,
                      svc::to_string(o.cls), o.threaded ? "threaded" : "direct", svc::to_string(o.reason),
                      o.armed ? "armed   " : "disarmed", static_cast<unsigned long>(o.commands),
                      static_cast<unsigned long>(o.rejected), static_cast<unsigned long>(o.updates),
                      static_cast<unsigned long>(o.overruns), static_cast<unsigned long>(o.safe_events));
        }
        out.print("  supervisor: %s\r\n", sys_.outputs_.supervising() ? "running" : "not needed (indicators only)");
        return 0;
    }
    if (std::strcmp(sub, "tasks") == 0) {
        osal::ThreadInfo t{};
        for (std::size_t i = 0; osal::thread_info(i, t); ++i) {
            out.print("  %-10s prio=%2u stack=%5lu B %-6s", t.name, static_cast<unsigned>(t.priority.level()),
                      static_cast<unsigned long>(t.stack_bytes), t.pooled_stack ? "(pool)" : "");
            if (t.cpu_mask != 0) {
                out.print(" cpu=0x%lx", static_cast<unsigned long>(t.cpu_mask));
            }
            out.print("\r\n");
        }
        const osal::StackPoolStats sp = osal::stack_pool_stats();
        out.print("stack pool: %lu/%lu B used, %lu failures\r\nheap: %s, %lu violations\r\n",
                  static_cast<unsigned long>(sp.used), static_cast<unsigned long>(sp.capacity),
                  static_cast<unsigned long>(sp.failures), osal::startup_complete() ? "sealed" : "startup",
                  static_cast<unsigned long>(osal::heap_violations()));
        return 0;
    }
    if (std::strcmp(sub, "buffers") == 0) {
        const msg::IBufferAllocator* a = msg::Buffer::default_allocator();
        if (a == nullptr) {
            out.print("no buffer allocator configured\r\n");
            return 0;
        }
        for (std::size_t i = 0; i < a->pool_count(); ++i) {
            const msg::PoolStats p = a->pool_stats(i);
            out.print("  pool %5lu B used=%lu/%lu  peak=%lu  failures=%lu\r\n", static_cast<unsigned long>(p.block_size),
                      static_cast<unsigned long>(p.used), static_cast<unsigned long>(p.capacity),
                      static_cast<unsigned long>(p.peak), static_cast<unsigned long>(p.failures));
        }
        return 0;
    }
    if (std::strcmp(sub, "log") == 0 && argc >= 3) {
        const int lvl = std::atoi(argv[2]);
        if (lvl < 0 || lvl > 5) return -1;
        svc::Logger::instance().set_level(static_cast<svc::LogLevel>(lvl));
        out.print("log level = %d\r\n", lvl);
        return 0;
    }
    if (std::strcmp(sub, "reboot") == 0) sys_.board_.reset();
    if (std::strcmp(sub, "quit") == 0) {
        sys_.request_shutdown();
        return 0;
    }
    out.print("usage: sys info | modules | tasks | buffers | log <0-5> | reboot | quit\r\n");
    return -1;
}

}  // namespace app
