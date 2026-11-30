#pragma once

#include "IModule.hpp"
#include "Timer.hpp"

#include <cstddef>
#include <deque>
#include <string>
#include <utility>

// Keeps the last `limit` lines. `added` counts every push, including lines already dropped.
struct LineLog {
  std::deque<std::string> lines;
  std::size_t limit = 0;
  std::size_t added = 0;

  void push(std::string line) {
    lines.push_back(std::move(line));
    while (lines.size() > limit) {
      lines.pop_front();
    }
    ++added;
  }
};

class ConsoleModule : public IModule {
 public:
  ConsoleModule(IModuleLogic& logic, LineLog& messages);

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
  LineLog& messages_;
};
