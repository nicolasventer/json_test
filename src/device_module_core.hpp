#pragma once

#include "IModuleWrapper.hpp"
#include "Timer.hpp"

#include <memory>

class DeviceModuleCore : public IModuleCore {
 public:
  void SetWrapper(IModuleWrapper& wrapper) override;
  void OnReceiveDeviceCmdCommand(const CmdCommand& message) override;
  void OnReceiveDeviceConfigStatus(const ConfigStatus& message) override;
  void OnReceiveDeviceCanMessageCommand(const CanMessageCommand& message) override;

 private:
  void onTick(int tick_ms);

  IModuleWrapper* wrapper_ = nullptr;
  ConfigStatus config_{};
  bool has_config_ = false;
  bool started_ = false;
  int processed_ticks_ = 0;
  std::unique_ptr<Timer::TaskHandle> tick_;
};
