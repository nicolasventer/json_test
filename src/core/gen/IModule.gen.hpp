#pragma once

#include "core/gen/types.hpp"

class Timer;
class IModuleCore;

class IModuleWrapper
{
public:
	IModuleWrapper() = default;
	virtual ~IModuleWrapper() = default;

	IModuleWrapper(const IModuleWrapper&) = delete;
	IModuleWrapper& operator=(const IModuleWrapper&) = delete;
	IModuleWrapper(IModuleWrapper&&) = delete;
	IModuleWrapper& operator=(IModuleWrapper&&) = delete;

	virtual Timer& GetTimer() = 0;
	virtual IModuleCore& GetCore() = 0;
	virtual void Start() = 0;

	virtual void SendDeviceStatusStatus(const core::StatusStatus& message) = 0;
	virtual void SendDeviceMeasureStatus(const core::MeasureStatus& message) = 0;
	virtual void SendDeviceAlarmStatus(const core::AlarmStatus& message) = 0;
	virtual void SendDeviceCanMessageStatus(const core::CanMessageStatus& message) = 0;
	virtual void SendDebugMessageStatus(const core::DebugMessageStatus& message) = 0;
};

class IModuleCore
{
public:
	IModuleCore() = default;
	virtual ~IModuleCore() = default;

	IModuleCore(const IModuleCore&) = delete;
	IModuleCore& operator=(const IModuleCore&) = delete;
	IModuleCore(IModuleCore&&) = delete;
	IModuleCore& operator=(IModuleCore&&) = delete;

	virtual void SetWrapper(IModuleWrapper& wrapper) = 0;
	virtual void OnReceiveDeviceCmdCommand(const core::CmdCommand& message) = 0;
	virtual void OnReceiveDeviceConfigStatus(const core::ConfigStatus& message) = 0;
	virtual void OnReceiveDeviceCanMessageCommand(const core::CanMessageCommand& message) = 0;
};
