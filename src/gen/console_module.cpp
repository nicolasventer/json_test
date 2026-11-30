#include "console_module.hpp"

#include "console_types.hpp"
#include "jwrap/jwrap.hpp"
#include "utils/time.hpp"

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

ConsoleModule::ConsoleModule(IModuleLogic& logic, console::LineBuffer& messages) : logic_(logic), messages_(messages) {
  logic_.setModule(*this);
}

Timer& ConsoleModule::getTimer() { return timer_; }

IModuleLogic& ConsoleModule::getLogic() { return logic_; }

void ConsoleModule::Start() { timer_.startReal(); }

void ConsoleModule::sendDeviceStatusStatus(const StatusStatus& message) {
  writeSent(messages_, kTopicStatusStatus, message);
}

void ConsoleModule::sendDeviceMeasureStatus(const MeasureStatus& message) {
  writeSent(messages_, kTopicMeasureStatus, message);
}

void ConsoleModule::sendDeviceAlarmStatus(const AlarmStatus& message) {
  writeSent(messages_, kTopicAlarmStatus, message);
}

void ConsoleModule::sendDeviceCanMessageStatus(const CanMessageStatus& message) {
  writeSent(messages_, kTopicCanMessageStatus, message);
}
