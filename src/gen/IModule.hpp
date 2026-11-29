#pragma once

#include "types.hpp"

class Timer;
class IModuleLogic;

class IModule
{
public:
	IModule() = default;
	virtual ~IModule() = default;

	IModule(const IModule&) = delete;
	IModule& operator=(const IModule&) = delete;
	IModule(IModule&&) = delete;
	IModule& operator=(IModule&&) = delete;

	virtual Timer& getTimer() = 0;
	virtual IModuleLogic& getLogic() = 0;
	virtual void Start() = 0;

	virtual void sendDeviceStatusStatus(const StatusStatus& message) = 0;
	virtual void sendDeviceMeasureStatus(const MeasureStatus& message) = 0;
	virtual void sendDeviceAlarmStatus(const AlarmStatus& message) = 0;
	virtual void sendDeviceCanMessageStatus(const CanMessageStatus& message) = 0;
};

class IModuleLogic
{
public:
	IModuleLogic() = default;
	virtual ~IModuleLogic() = default;

	IModuleLogic(const IModuleLogic&) = delete;
	IModuleLogic& operator=(const IModuleLogic&) = delete;
	IModuleLogic(IModuleLogic&&) = delete;
	IModuleLogic& operator=(IModuleLogic&&) = delete;

	virtual void setModule(IModule& module) = 0;
	virtual void onReceiveDeviceCmdCommand(const CmdCommand& message) = 0;
	virtual void onReceiveDeviceConfigStatus(const ConfigStatus& message) = 0;
	virtual void onReceiveDeviceCanMessageCommand(const CanMessageCommand& message) = 0;
};
