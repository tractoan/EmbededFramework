#pragma once
// Nối cảm biến nhiệt của board vào TemperatureMonitor qua svc::SensorScheduler (gọi trong product::setup()):
// đọc I2C (chặn) trên thread riêng của nhóm cảm biến, không trên thread "app"; mẫu thô lên topic, mỗi mẫu báo
// events::kTemperatureRaw; N lần đọc lỗi liên tiếp -> svc::evt::kSensorFault (TemperatureMonitor chuyển tiếp).
//
//   const auto src = app::temperature_source(s, {"snsr_env", osal::Priority::High, 2048, nullptr}, 500, 3);
//   static app::TemperatureMonitor temperature(cfg, src);
//
// Board không có cảm biến: trả Source rỗng (TemperatureMonitor::on_init báo NotFound như trước).
// Gọi tối đa MỘT lần (đối tượng tĩnh).
#include "app/product.hpp"
#include "temperature_monitor/temperature_monitor.hpp"

namespace app {

inline TemperatureMonitor::Source temperature_source(ProductSetup& s, const osal::ThreadConfig& thread,
                                                     std::uint32_t period_ms, std::uint32_t fault_threshold) {
    if (s.devices.temperature == nullptr) return {};
    using Task = svc::SensorTask<device::ITemperatureSensor, std::int32_t,
                                 &device::ITemperatureSensor::read_deci_celsius>;
    static msg::Topic<std::int32_t> raw;
    static Task task("tmp102", *s.devices.temperature, raw, period_ms);
    static svc::SensorScheduler group(svc::SensorScheduler::Config{fault_threshold, nullptr});
    task.notify_samples(events::kTemperatureRaw);
    if (!core::is_ok(group.add(&task)) || !core::is_ok(s.sensors.add(&group, thread))) return {};
    return {&raw, &task};
}

}  // namespace app
