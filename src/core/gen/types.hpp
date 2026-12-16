#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "enum_ostream.hpp"
#include "jwrap/jwrap.hpp"

namespace core
{

enum EStateStatus
{
	INIT,
	RUNNING,
	CLOSED
};

ENUM_OSTREAM(EStateStatus, INIT, RUNNING, CLOSED)

enum EAlarmLevel
{
	INFO,
	WARN,
	FAULT
};

ENUM_OSTREAM(EAlarmLevel, INFO, WARN, FAULT)

enum EProbeKind
{
	TEMP,
	HUMID
};

ENUM_OSTREAM(EProbeKind, TEMP, HUMID)

struct Probe
{
	EProbeKind kind;
};

struct Limit
{
	EAlarmLevel level;
	double value;
};

struct CmdCommand
{
	std::string value;
};

struct ConfigStatus
{
	int interval_ms;
	double threshold;
	Probe probe;
	std::vector<Limit> limits;
};

struct StatusStatus
{
	EStateStatus status;
	int uptime_ms;
};

struct MeasureStatus
{
	double temperature;
	int humidity;
	std::vector<Limit> samples;
};

struct AlarmStatus
{
	EAlarmLevel level;
	int code;
};

struct CanMessageCommand
{
	uint32_t id_code;
	uint64_t data;
};

struct CanMessageStatus
{
	uint32_t id_code;
	uint64_t data;
};

struct DebugMessageStatus
{
	std::string value;
};

} // namespace core

JW_JSON_ENUM(core::EStateStatus, INIT, RUNNING, CLOSED)
JW_JSON_ENUM(core::EAlarmLevel, INFO, WARN, FAULT)
JW_JSON_ENUM(core::EProbeKind, TEMP, HUMID)

JW_JSON_OBJECT(core::Probe, kind)
JW_JSON_OBJECT(core::Limit, level, value)
JW_JSON_OBJECT(core::CmdCommand, value)
JW_JSON_OBJECT(core::ConfigStatus, interval_ms, threshold, probe, limits)
JW_JSON_OBJECT(core::StatusStatus, status, uptime_ms)
JW_JSON_OBJECT(core::MeasureStatus, temperature, humidity, samples)
JW_JSON_OBJECT(core::AlarmStatus, level, code)
JW_JSON_OBJECT(core::CanMessageCommand, id_code, data)
JW_JSON_OBJECT(core::CanMessageStatus, id_code, data)
JW_JSON_OBJECT(core::DebugMessageStatus, value)
