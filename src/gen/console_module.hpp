#pragma once

#include "IModule.hpp"
#include "Timer.hpp"
#include "console/line_buffer.hpp"

class ConsoleModule : public IModule {
 public:
  ConsoleModule(IModuleLogic& logic, console::LineBuffer& messages);

  Timer& getTimer() override;
  IModuleLogic& getLogic() override;
  void Start() override;

  void sendDeviceStatusStatus(const StatusStatus& message) override;
  void sendDeviceMeasureStatus(const MeasureStatus& message) override;
  void sendDeviceAlarmStatus(const AlarmStatus& message) override;
  void sendDeviceCanMessageStatus(const CanMessageStatus& message) override;

 private:
  Timer timer_;
  IModuleLogic& logic_;
  console::LineBuffer& messages_;
};
