#include "device_module_core.hpp"

void DeviceModuleCore::SetWrapper(IModuleWrapper& wrapper) { wrapper_ = &wrapper; }

void DeviceModuleCore::OnReceiveDeviceCmdCommand(const CmdCommand& message) {
  if (message.value == "START") {
    started_ = true;
    return;
  }

  // Arrêt laissé inactif : le test « Arrêt du dispositif » doit échouer.
  // if (message.value == "STOP") {
  //   wrapper_->SendDeviceStatusStatus(StatusStatus{CLOSED, static_cast<int>(wrapper_->GetTimer().now().count())});
  // }
}

void DeviceModuleCore::OnReceiveDeviceCanMessageCommand(const CanMessageCommand& message) {
  if (wrapper_ == nullptr) {
    return;
  }
  wrapper_->SendDeviceCanMessageStatus(CanMessageStatus{message.id_code, message.data});
}

void DeviceModuleCore::OnReceiveDeviceConfigStatus(const ConfigStatus& message) {
  config_ = message;
  has_config_ = true;
  if (tick_ || wrapper_ == nullptr || config_.interval_ms <= 0) {
    return;
  }

  const auto interval = std::chrono::milliseconds{config_.interval_ms};
  tick_ = wrapper_->GetTimer().executeAtEx(interval, [this] {
    onTick(static_cast<int>(wrapper_->GetTimer().now().count()));
  });
}

void DeviceModuleCore::onTick(int tick_ms) {
  if (!started_ || !has_config_ || config_.interval_ms <= 0) {
    return;
  }

  ++processed_ticks_;
  if (processed_ticks_ == 1) {
    const double temperature = config_.threshold - 5.5;
    wrapper_->SendDeviceStatusStatus(StatusStatus{RUNNING, tick_ms});
    wrapper_->SendDeviceMeasureStatus(MeasureStatus{temperature, 40, config_.limits});
    return;
  }

  if (processed_ticks_ == 2) {
    const double temperature = config_.threshold + 0.5;
    if (temperature > config_.threshold) {
      wrapper_->SendDeviceAlarmStatus(AlarmStatus{WARN, 42});
      wrapper_->SendDeviceStatusStatus(StatusStatus{CLOSED, tick_ms});
    }
  }
}
