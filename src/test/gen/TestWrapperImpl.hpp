#pragma once

#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "variant_map.hpp"

class TestModuleWrapper : public IModuleWrapper {
 public:
  VariantMap<core::StatusStatus, core::MeasureStatus, core::AlarmStatus, core::CanMessageStatus, core::DebugMessageStatus> expect;

  TestModuleWrapper(IModuleCore& core, bool useVirtualTime);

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
  bool use_virtual_time_;
};
