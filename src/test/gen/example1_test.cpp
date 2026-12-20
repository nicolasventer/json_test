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

std::string can_key(const std::string& topic, core::T_PgnType pgn) {
  return topic + std::to_string(static_cast<int>(pgn));
}

class SuiteDispositif : public testing::Test {
 protected:
  core::Config config = core::loadConfig();
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  void SetUp() override { wrapper.Start(); }
};

// clang-format off
// References: []
TEST_F(SuiteDispositif, DemarrageDuDispositif) {
  wrapper.expect.clear();

  // Réglage de l'intervalle et du seuil
  core::ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  wrapper.GetCore().OnReceiveDeviceConfigStatus(data_in_1);

  core::CmdCommand data_in_2{};
  data_in_2.value = "START";
  wrapper.GetCore().OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  // Le dispositif tourne depuis au moins 100 ms
  const core::StatusStatus* data_out_1 = wrapper.expect.find_as<core::StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_EQ(data_out_1->status, core::EStateStatus::RUNNING);
  EXPECT_GE(data_out_1->uptime_ms, 100);

  const core::StatusStatus* data_out_2 = wrapper.expect.find_as<core::StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_LE(ABS_DIFF(data_out_2->uptime_ms, 100), 20);

  wrapper.expect.clear();
  const core::AlarmStatus* data_out_3 = wrapper.expect.find_as<core::AlarmStatus>("/device/alarm/status");
  EXPECT_EQ(data_out_3, nullptr) << "un message \"/device/alarm/status\" inattendu";
}

// References: []
TEST_F(SuiteDispositif, MesureSousLeSeuil) {
  wrapper.expect.clear();

  core::ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  wrapper.GetCore().OnReceiveDeviceConfigStatus(data_in_1);

  core::CmdCommand data_in_2{};
  data_in_2.value = "START";
  wrapper.GetCore().OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  const core::MeasureStatus* data_out_1 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_GE(data_out_1->temperature, 20);
  EXPECT_LT(data_out_1->humidity, 80);

  const core::MeasureStatus* data_out_2 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_LT(data_out_2->temperature, 30.5);
}

// References: []
TEST_F(SuiteDispositif, SeuilDepasse) {
  wrapper.expect.clear();

  core::ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  wrapper.GetCore().OnReceiveDeviceConfigStatus(data_in_1);

  core::CmdCommand data_in_2{};
  data_in_2.value = "START";
  wrapper.GetCore().OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(200));

  const core::AlarmStatus* data_out_1 = wrapper.expect.find_as<core::AlarmStatus>("/device/alarm/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/alarm/status\" envoyé";
  EXPECT_EQ(data_out_1->level, core::EAlarmLevel::WARN);
  EXPECT_EQ(data_out_1->code, 42);

  const core::StatusStatus* data_out_2 = wrapper.expect.find_as<core::StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_EQ(data_out_2->status, core::EStateStatus::CLOSED);
}

// References: []
TEST_F(SuiteDispositif, ArretDuDispositif) {
  wrapper.expect.clear();

  core::ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  wrapper.GetCore().OnReceiveDeviceConfigStatus(data_in_1);

  core::CmdCommand data_in_2{};
  data_in_2.value = "START";
  wrapper.GetCore().OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  core::CmdCommand data_in_3{};
  data_in_3.value = "STOP";
  wrapper.GetCore().OnReceiveDeviceCmdCommand(data_in_3);

  const core::StatusStatus* data_out_1 = wrapper.expect.find_as<core::StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_EQ(data_out_1->status, core::EStateStatus::CLOSED);
}

// References: []
TEST_F(SuiteDispositif, TrameMoteur) {
  wrapper.expect.clear();

  // Vitesse sur les bits à partir de start_bit
  // { "pgn": "P_578", "start_bit": 4, "data": "1011" }
  core::CanMessageCommand data_in_1{};
  data_in_1.pgn = core::T_PgnType::P_578;
  data_in_1.data = utils::test::from_can("1011", 4);
  wrapper.GetCore().OnReceiveDeviceCanMessageCommand(data_in_1);

  // { "pgn": "P_578", "start_bit": 4, "bit_count": 4, "data": [">=", 11] }
  const core::CanMessageStatus* data_out_1 = wrapper.expect.find_as<core::CanMessageStatus>(can_key("/device/can_message/status/", core::T_PgnType::P_578));
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"P_578\" envoyé";
  EXPECT_EQ(data_out_1->pgn, core::T_PgnType::P_578);
  EXPECT_GE(utils::test::masked_from_can(data_out_1->data, 4, 4), utils::test::from_can(11, 4));

  // { "pgn": "P_578", "start_bit": 4, "data": ["~=", "1011", 0] }
  const core::CanMessageStatus* data_out_2 = wrapper.expect.find_as<core::CanMessageStatus>(can_key("/device/can_message/status/", core::T_PgnType::P_578));
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"P_578\" envoyé";
  EXPECT_EQ(data_out_2->pgn, core::T_PgnType::P_578);
  EXPECT_LE(ABS_DIFF(utils::test::masked_from_can(data_out_2->data, 4, 4), utils::test::from_can("1011", 4)), 0ULL);

  // Deux signaux dans la même trame
  // { "pgn": "P_578", "start_bit": 0, "bit_count": 4, "data": 5 }
  // { "pgn": "P_578", "start_bit": 4, "data": "1011" }
  core::CanMessageCommand data_in_2{};
  data_in_2.pgn = core::T_PgnType::P_578;
  data_in_2.data = utils::test::from_can(5, 0) | utils::test::from_can("1011", 4);
  wrapper.GetCore().OnReceiveDeviceCanMessageCommand(data_in_2);

  // { "pgn": "P_578", "start_bit": 0, "bit_count": 4, "data": 5 }
  // { "pgn": "P_578", "start_bit": 4, "bit_count": 4, "data": [">=", 11] }
  const core::CanMessageStatus* data_out_3 = wrapper.expect.find_as<core::CanMessageStatus>(can_key("/device/can_message/status/", core::T_PgnType::P_578));
  ASSERT_NE(data_out_3, nullptr) << "aucun message \"P_578\" envoyé";
  EXPECT_EQ(data_out_3->pgn, core::T_PgnType::P_578);
  EXPECT_EQ(utils::test::masked_from_can(data_out_3->data, 0, 4), utils::test::from_can(5, 0));
  EXPECT_GE(utils::test::masked_from_can(data_out_3->data, 4, 4), utils::test::from_can(11, 4));

  wrapper.expect.clear();
  // { "pgn": "P_48545" }
  const core::CanMessageStatus* data_out_4 = wrapper.expect.find_as<core::CanMessageStatus>(can_key("/device/can_message/status/", core::T_PgnType::P_48545));
  EXPECT_EQ(data_out_4, nullptr) << "un message \"P_48545\" inattendu";
}

// References: []
TEST_F(SuiteDispositif, SondesEtSeuils) {
  wrapper.expect.clear();

  // Sonde de température et deux seuils
  core::ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  data_in_1.probe.kind = core::EProbeKind::TEMP;
  data_in_1.limits.resize(2);
  data_in_1.limits[0].level = core::EAlarmLevel::WARN;
  data_in_1.limits[0].value = 30.5;
  data_in_1.limits[1].level = core::EAlarmLevel::FAULT;
  data_in_1.limits[1].value = 40;
  wrapper.GetCore().OnReceiveDeviceConfigStatus(data_in_1);

  core::CmdCommand data_in_2{};
  data_in_2.value = "START";
  wrapper.GetCore().OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  // Les deux seuils sont présents, dans un autre ordre
  const core::MeasureStatus* data_out_1 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_GE(data_out_1->temperature, 20);
  EXPECT_CONTAINS(data_out_1->samples,
    [](const auto& item) { return item.level == core::EAlarmLevel::FAULT && ABS_DIFF(item.value, 40) <= 0.1; },
    [](const auto& item) { return item.level == core::EAlarmLevel::WARN && item.value >= 30; });

  const core::MeasureStatus* data_out_2 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_NOT_CONTAINS(data_out_2->samples,
    [](const auto& item) { return item.level == core::EAlarmLevel::INFO; });

  // Même longueur et même ordre
  const core::MeasureStatus* data_out_3 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_3, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  ASSERT_EQ(data_out_3->samples.size(), 2);
  EXPECT_EQ(data_out_3->samples[0].level, core::EAlarmLevel::WARN);
  EXPECT_FLOAT_EQ(data_out_3->samples[0].value, 30.5);
  EXPECT_EQ(data_out_3->samples[1].level, core::EAlarmLevel::FAULT);
  EXPECT_EQ(data_out_3->samples[1].value, 40);

  // L'ordre inverse n'est pas égal
  const core::MeasureStatus* data_out_4 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_4, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_LIST_NE(data_out_4->samples,
    [](const auto& item) { return item.level == core::EAlarmLevel::FAULT && item.value == 40; },
    [](const auto& item) { return item.level == core::EAlarmLevel::WARN && item.value == 30.5; });
}

// clang-format on
TEST(DeviceModuleCore, SendsDefaultDebugMessage) {
  const core::Config config = core::loadConfig();
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  const core::DebugMessageStatus* sent = wrapper.expect.find_as<core::DebugMessageStatus>("/device/debug_message/status");
  ASSERT_NE(sent, nullptr) << "aucun message \"/device/debug_message/status\" envoyé";
  EXPECT_EQ(sent->value, config.debugMessage);
  EXPECT_EQ(sent->value, core::Config{}.debugMessage);
}

}  // namespace
