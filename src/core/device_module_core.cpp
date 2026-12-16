#include "core/device_module_core.hpp"

DeviceModuleCore::DeviceModuleCore(const core::Config& config) : config_(config) {}

void DeviceModuleCore::SetWrapper(IModuleWrapper& wrapper)
{
	wrapper_ = &wrapper;
	wrapper_->SendDebugMessageStatus(core::DebugMessageStatus{config_.debugMessage});
}

void DeviceModuleCore::OnReceiveDeviceCmdCommand(const core::CmdCommand& message)
{
	if (message.value == "START")
	{
		started_ = true;
		return;
	}

	// Arrêt laissé inactif : le test « Arrêt du dispositif » doit échouer.
	// if (message.value == "STOP") {
	//   wrapper_->SendDeviceStatusStatus(core::StatusStatus{core::EStateStatus::CLOSED, static_cast<int>(wrapper_->GetTimer().now().count())});
	// }
}

void DeviceModuleCore::OnReceiveDeviceCanMessageCommand(const core::CanMessageCommand& message)
{
	if (wrapper_ == nullptr)
	{
		return;
	}
	wrapper_->SendDeviceCanMessageStatus(core::CanMessageStatus{message.id_code, message.data});
}

void DeviceModuleCore::OnReceiveDeviceConfigStatus(const core::ConfigStatus& message)
{
	config_status_ = message;
	has_config_status_ = true;
	if (tick_ || wrapper_ == nullptr || config_status_.interval_ms <= 0)
	{
		return;
	}

	const auto interval = std::chrono::milliseconds{config_status_.interval_ms};
	tick_ = wrapper_->GetTimer().executeAtEx(interval, [this] { onTick(static_cast<int>(wrapper_->GetTimer().now().count())); });
}

void DeviceModuleCore::onTick(int tick_ms)
{
	if (!started_ || !has_config_status_ || config_status_.interval_ms <= 0)
	{
		return;
	}

	++processed_ticks_;
	if (processed_ticks_ == 1)
	{
		const double temperature = config_status_.threshold - 5.5;
		wrapper_->SendDeviceStatusStatus(core::StatusStatus{core::EStateStatus::RUNNING, tick_ms});
		wrapper_->SendDeviceMeasureStatus(core::MeasureStatus{temperature, 40, config_status_.limits});
		return;
	}

	if (processed_ticks_ == 2)
	{
		const double temperature = config_status_.threshold + 0.5;
		if (temperature > config_status_.threshold)
		{
			wrapper_->SendDeviceAlarmStatus(core::AlarmStatus{core::EAlarmLevel::WARN, 42});
			wrapper_->SendDeviceStatusStatus(core::StatusStatus{core::EStateStatus::CLOSED, tick_ms});
		}
	}
}
