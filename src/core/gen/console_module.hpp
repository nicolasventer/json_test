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

  void SendDeviceStatusStatus(const StatusStatus& message) override;
  void SendDeviceMeasureStatus(const MeasureStatus& message) override;
  void SendDeviceAlarmStatus(const AlarmStatus& message) override;
  void SendDeviceCanMessageStatus(const CanMessageStatus& message) override;
  void SendDebugMessageStatus(const DebugMessageStatus& message) override;

 private:
  Timer timer_;
  IModuleCore& core_;
  console::LineBuffer& messages_;
};
