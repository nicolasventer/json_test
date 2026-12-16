#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "core/config.hpp"
#include "core/device_module_core.hpp"
#include "test/gen/TestWrapperImpl.hpp"
#include "test/utils/test_util.hpp"

#include <gtest/gtest.h>

#include <chrono>

#define ABS_DIFF(a, b) (((a) >= (b)) ? ((a) - (b)) : ((b) - (a)))

namespace {

class SuiteDispositif : public testing::Test {
 protected:
  core::Config config = core::loadConfig();
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  void SetUp() override { wrapper.Start(); }
};

TEST_F(SuiteDispositif, DemarrageDuDispositif) {
  wrapper.expect.clear();

  // Réglage de l'intervalle et du seuil
  ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  core.OnReceiveDeviceConfigStatus(data_in_1);

  CmdCommand data_in_2{};
  data_in_2.value = "START";
  core.OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  // Le dispositif tourne depuis au moins 100 ms
  const StatusStatus* data_out_1 = wrapper.expect.find_as<StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_EQ(data_out_1->status, EStateStatus::RUNNING);
  EXPECT_GE(data_out_1->uptime_ms, 100);

  const StatusStatus* data_out_2 = wrapper.expect.find_as<StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_LE(ABS_DIFF(data_out_2->uptime_ms, 100), 20);

  wrapper.expect.clear();
  const AlarmStatus* data_out_3 = wrapper.expect.find_as<AlarmStatus>("/device/alarm/status");
  EXPECT_EQ(data_out_3, nullptr) << "un message \"/device/alarm/status\" inattendu";
}

TEST_F(SuiteDispositif, MesureSousLeSeuil) {
  wrapper.expect.clear();

  ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  core.OnReceiveDeviceConfigStatus(data_in_1);

  CmdCommand data_in_2{};
  data_in_2.value = "START";
  core.OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  const MeasureStatus* data_out_1 = wrapper.expect.find_as<MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_GE(data_out_1->temperature, 20);
  EXPECT_LT(data_out_1->humidity, 80);

  const MeasureStatus* data_out_2 = wrapper.expect.find_as<MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_LT(data_out_2->temperature, 30.5);
}

TEST_F(SuiteDispositif, SeuilDepasse) {
  wrapper.expect.clear();

  ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  core.OnReceiveDeviceConfigStatus(data_in_1);

  CmdCommand data_in_2{};
  data_in_2.value = "START";
  core.OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(200));

  const AlarmStatus* data_out_1 = wrapper.expect.find_as<AlarmStatus>("/device/alarm/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/alarm/status\" envoyé";
  EXPECT_EQ(data_out_1->level, EAlarmLevel::WARN);
  EXPECT_EQ(data_out_1->code, 42);

  const StatusStatus* data_out_2 = wrapper.expect.find_as<StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_EQ(data_out_2->status, EStateStatus::CLOSED);
}

TEST_F(SuiteDispositif, ArretDuDispositif) {
  wrapper.expect.clear();

  ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  core.OnReceiveDeviceConfigStatus(data_in_1);

  CmdCommand data_in_2{};
  data_in_2.value = "START";
  core.OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  CmdCommand data_in_3{};
  data_in_3.value = "STOP";
  core.OnReceiveDeviceCmdCommand(data_in_3);

  const StatusStatus* data_out_1 = wrapper.expect.find_as<StatusStatus>("/device/status/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/status/status\" envoyé";
  EXPECT_EQ(data_out_1->status, EStateStatus::CLOSED);
}

TEST_F(SuiteDispositif, TrameMoteur) {
  wrapper.expect.clear();

  // Vitesse sur les bits à partir de start_bit
  // { "id": "ENGINE", "start_bit": 4, "data": "1011" }
  CanMessageCommand data_in_1{};
  data_in_1.id_code = 256u;
  data_in_1.data = fromCan("1011", 4);
  core.OnReceiveDeviceCanMessageCommand(data_in_1);

  // { "id": "ENGINE", "start_bit": 4, "data": [">=", 11] }
  const CanMessageStatus* data_out_1 = wrapper.expect.find_as<CanMessageStatus>(std::string("/device/can_message/status/") + std::to_string(256));
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"ENGINE\" envoyé";
  EXPECT_EQ(data_out_1->id_code, 256u);
  EXPECT_GE(data_out_1->data, fromCan(11, 4));

  // { "id": "ENGINE", "start_bit": 4, "data": ["~=", "1011", 0] }
  const CanMessageStatus* data_out_2 = wrapper.expect.find_as<CanMessageStatus>(std::string("/device/can_message/status/") + std::to_string(256));
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"ENGINE\" envoyé";
  EXPECT_EQ(data_out_2->id_code, 256u);
  EXPECT_LE(ABS_DIFF(data_out_2->data, fromCan("1011", 4)), 0ULL);

  wrapper.expect.clear();
  // { "id": "ALARM" }
  const CanMessageStatus* data_out_3 = wrapper.expect.find_as<CanMessageStatus>(std::string("/device/can_message/status/") + std::to_string(512));
  EXPECT_EQ(data_out_3, nullptr) << "un message \"ALARM\" inattendu";
}

TEST_F(SuiteDispositif, SondesEtSeuils) {
  wrapper.expect.clear();

  // Sonde de température et deux seuils
  ConfigStatus data_in_1{};
  data_in_1.interval_ms = 100;
  data_in_1.threshold = 30.5;
  data_in_1.probe.kind = EProbeKind::TEMP;
  data_in_1.limits.resize(2);
  data_in_1.limits[0].level = EAlarmLevel::WARN;
  data_in_1.limits[0].value = 30.5;
  data_in_1.limits[1].level = EAlarmLevel::FAULT;
  data_in_1.limits[1].value = 40;
  core.OnReceiveDeviceConfigStatus(data_in_1);

  CmdCommand data_in_2{};
  data_in_2.value = "START";
  core.OnReceiveDeviceCmdCommand(data_in_2);

  wrapper.GetTimer().sleep(std::chrono::milliseconds(100));

  // Les deux seuils sont présents, dans un autre ordre
  const MeasureStatus* data_out_1 = wrapper.expect.find_as<MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_1, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_GE(data_out_1->temperature, 20);
  EXPECT_CONTAINS(data_out_1->samples,
    [](const auto& item) { return item.level == EAlarmLevel::FAULT && ABS_DIFF(item.value, 40) <= 0.1; },
    [](const auto& item) { return item.level == EAlarmLevel::WARN && item.value >= 30; });

  const MeasureStatus* data_out_2 = wrapper.expect.find_as<MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_2, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_NOT_CONTAINS(data_out_2->samples,
    [](const auto& item) { return item.level == EAlarmLevel::INFO; });

  // Même longueur et même ordre
  const MeasureStatus* data_out_3 = wrapper.expect.find_as<MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_3, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  ASSERT_EQ(data_out_3->samples.size(), 2);
  EXPECT_EQ(data_out_3->samples[0].level, EAlarmLevel::WARN);
  EXPECT_DOUBLE_EQ(data_out_3->samples[0].value, 30.5);
  EXPECT_EQ(data_out_3->samples[1].level, EAlarmLevel::FAULT);
  EXPECT_EQ(data_out_3->samples[1].value, 40);

  // L'ordre inverse n'est pas égal
  const MeasureStatus* data_out_4 = wrapper.expect.find_as<MeasureStatus>("/device/measure/status");
  ASSERT_NE(data_out_4, nullptr) << "aucun message \"/device/measure/status\" envoyé";
  EXPECT_LIST_NE(data_out_4->samples,
    [](const auto& item) { return item.level == EAlarmLevel::FAULT && item.value == 40; },
    [](const auto& item) { return item.level == EAlarmLevel::WARN && item.value == 30.5; });
}

TEST(DeviceModuleCore, SendsDefaultDebugMessage) {
  const core::Config config = core::loadConfig();
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  const DebugMessageStatus* sent = wrapper.expect.find_as<DebugMessageStatus>("/device/debug_message/status");
  ASSERT_NE(sent, nullptr) << "aucun message \"/device/debug_message/status\" envoyé";
  EXPECT_EQ(sent->value, config.debugMessage);
  EXPECT_EQ(sent->value, core::Config{}.debugMessage);
}

}  // namespace
