#include "async_call.hpp"
#include "console_module.hpp"
#include "device_logic.hpp"

#include <chrono>
#include <iostream>
#include <optional>
#include <string>

int main() {
  DeviceLogic logic;
  ConsoleModule module{logic};
  module.Start();

  auto showKeys = [] {
    std::cout << R"(a: CmdCommand { "value": "START" })" << std::endl;
    std::cout << R"(b: ConfigStatus { "interval_ms": 100, "threshold": 30.5 })" << std::endl;
    std::cout << "q: quitter" << std::endl;
    std::cout << "entrée: réafficher les commandes" << std::endl;
  };
  showKeys();
  AsyncCall lines([]() -> std::optional<std::string> {
    std::string line;
    if (!std::getline(std::cin, line)) {
      return std::nullopt;
    }
    return line;
  });
  while (true) {
    if (auto read = lines.try_get()) {
      const std::optional<std::string>& line = *read;
      if (!line || *line == "q") {
        break;
      }
      if (line->empty()) {
        showKeys();
      } else if (*line == "a") {
        std::cout << R"(receive CmdCommand { "value": "START" })" << std::endl;
        logic.onReceiveDeviceCmdCommand(CmdCommand{"START"});
      } else if (*line == "b") {
        std::cout << R"(receive ConfigStatus { "interval_ms": 100, "threshold": 30.5 })" << std::endl;
        logic.onReceiveDeviceConfigStatus(ConfigStatus{100, 30.5});
      } else {
        std::cout << "receive unknown line '" << *line << "'" << std::endl;
      }
    } else {
      module.getTimer().sleep(std::chrono::milliseconds{20});
    }
  }

  return 0;
}
