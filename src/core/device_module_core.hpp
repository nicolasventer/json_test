#pragma once

#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "core/config.hpp"

#include <memory>

class DeviceModuleCore : public IModuleCore
{
public:
	explicit DeviceModuleCore(const core::Config& config);

	void SetWrapper(IModuleWrapper& wrapper) override;
	void OnReceiveDeviceCmdCommand(const core::CmdCommand& message) override;
	void OnReceiveDeviceConfigStatus(const core::ConfigStatus& message) override;
	void OnReceiveDeviceCanMessageCommand(const core::CanMessageCommand& message) override;

private:
	void onTick(int tick_ms);

	core::Config config_;
	IModuleWrapper* wrapper_ = nullptr;
	core::ConfigStatus config_status_{};
	bool has_config_status_ = false;
	bool started_ = false;
	int processed_ticks_ = 0;
	std::unique_ptr<Timer::TaskHandle> tick_;
};
