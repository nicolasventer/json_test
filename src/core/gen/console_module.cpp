#include "core/gen/console_module.hpp"

#include "core/gen/console_types.hpp"
#include "jwrap/jwrap.hpp"
#include "core/utils/time.hpp"

#include <iomanip>
#include <sstream>

namespace {

template <typename T>
void writeSent(console::LineBuffer& out, const char* topic, const T& message) {
  std::ostringstream line;
  line << '[' << util::time::getLocalTimeStr() << "] >>> " << std::left << std::setw(static_cast<int>(kMessageTopicWidth))
       << topic << " - " << jw::stringify(jw::to_value(message));
  out.push(line.str());
}

}  // namespace

ConsoleModule::ConsoleModule(IModuleCore& core, console::LineBuffer& messages) : core_(core), messages_(messages) {
  core_.SetWrapper(*this);
}

Timer& ConsoleModule::GetTimer() { return timer_; }

IModuleCore& ConsoleModule::GetCore() { return core_; }

void ConsoleModule::Start() { timer_.startReal(); }

void ConsoleModule::SendDeviceStatusStatus(const core::StatusStatus& message) {
  writeSent(messages_, kTopicStatusStatus, message);
}

void ConsoleModule::SendDeviceMeasureStatus(const core::MeasureStatus& message) {
  writeSent(messages_, kTopicMeasureStatus, message);
}

void ConsoleModule::SendDeviceAlarmStatus(const core::AlarmStatus& message) {
  writeSent(messages_, kTopicAlarmStatus, message);
}

void ConsoleModule::SendDeviceCanMessageStatus(const core::CanMessageStatus& message) {
  writeSent(messages_, kTopicCanMessageStatus, message);
}

void ConsoleModule::SendDebugMessageStatus(const core::DebugMessageStatus& message) {
  writeSent(messages_, kTopicDebugMessageStatus, message);
}
