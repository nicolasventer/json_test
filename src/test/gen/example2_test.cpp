#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "core/config.hpp"
#include "core/device_module_core.hpp"
#include "test/gen/TestWrapperImpl.hpp"
#include "test/utils/test_util.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <string>

#define ABS_DIFF(a, b) (((a) >= (b)) ? ((a) - (b)) : ((b) - (a)))

namespace {

class SuiteOverride : public testing::Test {
 protected:
  core::Config config = core::loadConfig();
  int config_override = (jw::override_from_json(config, jw::parse(R"json({"debugMessage":"override"})json")), 0);
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  void SetUp() override { wrapper.Start(); }
};

// clang-format off
// References: []
TEST_F(SuiteOverride, MessageDeDebug) {
  const core::DebugMessageStatus* data_out_1 = wrapper.expect.find_as<core::DebugMessageStatus>("/device/debug_message/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/debug_message/status\" envoyé";
  EXPECT_EQ(data_out_1->value, "override");
}

// clang-format on
}  // namespace
