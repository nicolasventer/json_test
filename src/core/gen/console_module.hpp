#pragma once

#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "core/console/line_buffer.hpp"

class ConsoleModule : public IModuleWrapper {
 public:
  ConsoleModule(IModuleCore& core, console::LineBuffer& messages);

  Timer& GetTimer() override;
  IModuleCore& GetCore() override;
  void Start() override;

  void SendDeviceStatusStatus(const core::StatusStatus& message) override;
  void SendDeviceMeasureStatus(const core::MeasureStatus& message) override;
  void SendDeviceAlarmStatus(const core::AlarmStatus& message) override;
  void SendDeviceCanMessageStatus(const core::CanMessageStatus& message) override;
  void SendDebugMessageStatus(const core::DebugMessageStatus& message) override;

 private:
  Timer timer_;
  IModuleCore& core_;
  console::LineBuffer& messages_;
};
