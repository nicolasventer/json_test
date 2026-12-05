#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "enum_ostream.hpp"
#include "jwrap/jwrap.hpp"

enum EStateStatus
{
	INIT,
	RUNNING,
	CLOSED
};

ENUM_OSTREAM(EStateStatus, INIT, RUNNING, CLOSED)
JW_JSON_ENUM(EStateStatus, INIT, RUNNING, CLOSED)

enum EAlarmLevel
{
	INFO,
	WARN,
	FAULT
};

ENUM_OSTREAM(EAlarmLevel, INFO, WARN, FAULT)
JW_JSON_ENUM(EAlarmLevel, INFO, WARN, FAULT)

enum EProbeKind
{
	TEMP,
	HUMID
};

ENUM_OSTREAM(EProbeKind, TEMP, HUMID)
JW_JSON_ENUM(EProbeKind, TEMP, HUMID)

struct Probe
{
	EProbeKind kind;
};

JW_JSON_OBJECT(Probe, kind)

struct Limit
{
	EAlarmLevel level;
	double value;
};

JW_JSON_OBJECT(Limit, level, value)

struct CmdCommand
{
	std::string value;
};

JW_JSON_OBJECT(CmdCommand, value)

struct ConfigStatus
{
	int interval_ms;
	double threshold;
	Probe probe;
	std::vector<Limit> limits;
};

JW_JSON_OBJECT(ConfigStatus, interval_ms, threshold, probe, limits)

struct StatusStatus
{
	EStateStatus status;
	int uptime_ms;
};

JW_JSON_OBJECT(StatusStatus, status, uptime_ms)

struct MeasureStatus
{
	double temperature;
	int humidity;
	std::vector<Limit> samples;
};

JW_JSON_OBJECT(MeasureStatus, temperature, humidity, samples)

struct AlarmStatus
{
	EAlarmLevel level;
	int code;
};

JW_JSON_OBJECT(AlarmStatus, level, code)

struct CanMessageCommand
{
	uint32_t id_code;
	uint64_t data;
};

JW_JSON_OBJECT(CanMessageCommand, id_code, data)

struct CanMessageStatus
{
	uint32_t id_code;
	uint64_t data;
};

JW_JSON_OBJECT(CanMessageStatus, id_code, data)

struct DebugMessageStatus
{
	std::string value;
};

JW_JSON_OBJECT(DebugMessageStatus, value)
