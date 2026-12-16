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

void TestModuleWrapper::SendDeviceStatusStatus(const core::StatusStatus& message) {
  expect["/device/status/status"] = message;
}

void TestModuleWrapper::SendDeviceMeasureStatus(const core::MeasureStatus& message) {
  expect["/device/measure/status"] = message;
}

void TestModuleWrapper::SendDeviceAlarmStatus(const core::AlarmStatus& message) {
  expect["/device/alarm/status"] = message;
}

void TestModuleWrapper::SendDeviceCanMessageStatus(const core::CanMessageStatus& message) {
  expect[std::string("/device/can_message/status/") + std::to_string(static_cast<int>(message.pgn))] = message;
}

void TestModuleWrapper::SendDebugMessageStatus(const core::DebugMessageStatus& message) {
  expect["/device/debug_message/status"] = message;
}
