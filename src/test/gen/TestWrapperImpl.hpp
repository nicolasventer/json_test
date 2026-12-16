#pragma once

#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "variant_map.hpp"

class TestModuleWrapper : public IModuleWrapper {
 public:
  VariantMap<StatusStatus, MeasureStatus, AlarmStatus, CanMessageStatus, DebugMessageStatus> expect;

  TestModuleWrapper(IModuleCore& core, bool useVirtualTime);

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
  bool use_virtual_time_;
};
