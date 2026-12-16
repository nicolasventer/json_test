#pragma once

#include "core/gen/IModule.gen.hpp"
#include "Timer.hpp"
#include "jwrap/jwrap.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>

template <typename T> struct ConsoleMessage
{
	std::string topic;
	std::optional<std::string> alias;
	T message;
	std::string message_str;
	std::function<void(IModuleCore&)> receiveMessage;
	std::optional<std::chrono::milliseconds> period;
	std::unique_ptr<Timer::TaskHandle> repeat;
};

using ConsoleEntry = std::variant<ConsoleMessage<core::CmdCommand>, ConsoleMessage<core::ConfigStatus>, ConsoleMessage<core::CanMessageCommand>>;

JW_JSON_OBJECT(ConsoleMessage<core::CmdCommand>, topic, alias, message)
JW_JSON_OBJECT(ConsoleMessage<core::ConfigStatus>, topic, alias, message)
JW_JSON_OBJECT(ConsoleMessage<core::CanMessageCommand>, topic, alias, message)

// clang-format off
JW_JSON_VARIANT_TAG(ConsoleEntry, topic, /device/cmd/command, /device/config/status, /device/can_message/command)
// clang-format on

inline constexpr const char kTopicCmdCommand[] = "/device/cmd/command";
inline constexpr const char kTopicConfigStatus[] = "/device/config/status";
inline constexpr const char kTopicCanMessageCommand[] = "/device/can_message/command";
inline constexpr const char kTopicStatusStatus[] = "/device/status/status";
inline constexpr const char kTopicMeasureStatus[] = "/device/measure/status";
inline constexpr const char kTopicAlarmStatus[] = "/device/alarm/status";
inline constexpr const char kTopicCanMessageStatus[] = "/device/can_message/status";
inline constexpr const char kTopicDebugMessageStatus[] = "/device/debug_message/status";

constexpr std::size_t topicLength(const char* topic)
{
	return std::char_traits<char>::length(topic);
}

// Longest receive topic. Aligns the topic field in the command history.
inline constexpr std::size_t kInputTopicWidth = std::max(
	{topicLength(kTopicCmdCommand), topicLength(kTopicConfigStatus), topicLength(kTopicCanMessageCommand)});

// Longest receive or send topic. Aligns the topic field in the message log.
inline constexpr std::size_t kMessageTopicWidth = std::max({kInputTopicWidth,
	topicLength(kTopicStatusStatus),
	topicLength(kTopicMeasureStatus),
	topicLength(kTopicAlarmStatus),
	topicLength(kTopicCanMessageStatus),
	topicLength(kTopicDebugMessageStatus)});
