#include "IModuleWrapper.hpp"
#include "Timer.hpp"
#include "config.hpp"
#include "device_module_core.hpp"
#include "override_value_mock.hpp"
#include "test_module_wrapper.hpp"
#include "utils.hpp"

#include <gtest/gtest.h>

#include <chrono>

#define ABS_DIFF(a, b) (((a) >= (b)) ? ((a) - (b)) : ((b) - (a)))

namespace {

class SuiteOverride : public testing::Test {
 protected:
  core::Config config = core::loadConfig();
  int config_override = (jw::override_json(config, jw::parse(R"json({"debugMessage":"override"})json")), 0);
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  void SetUp() override { wrapper.Start(); }
};

TEST_F(SuiteOverride, MessageDeDebug) {
  const DebugMessageStatus* data_out_1 = wrapper.expect.find_as<DebugMessageStatus>("/device/debug_message/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/debug_message/status\" envoyé";
  EXPECT_EQ(data_out_1->value, "override");
}

}  // namespace
