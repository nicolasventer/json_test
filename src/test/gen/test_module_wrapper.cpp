#include "test/gen/TestWrapperImpl.hpp"

TestModuleWrapper::TestModuleWrapper(IModuleCore& core, bool useVirtualTime)
    : core_(core), use_virtual_time_(useVirtualTime) {
  core_.SetWrapper(*this);
}

Timer& TestModuleWrapper::GetTimer() { return timer_; }

IModuleCore& TestModuleWrapper::GetCore() { return core_; }

void TestModuleWrapper::Start() {
  if (use_virtual_time_) {
    timer_.startVirtual();
  } else {
    timer_.startReal();
  }
}

void TestModuleWrapper::SendDeviceStatusStatus(const StatusStatus& message) {
  expect["/device/status/status"] = message;
}

void TestModuleWrapper::SendDeviceMeasureStatus(const MeasureStatus& message) {
  expect["/device/measure/status"] = message;
}

void TestModuleWrapper::SendDeviceAlarmStatus(const AlarmStatus& message) {
  expect["/device/alarm/status"] = message;
}

void TestModuleWrapper::SendDeviceCanMessageStatus(const CanMessageStatus& message) {
  expect[std::string("/device/can_message/status/") + std::to_string(message.id_code)] = message;
}

void TestModuleWrapper::SendDebugMessageStatus(const DebugMessageStatus& message) {
  expect["/device/debug_message/status"] = message;
}
