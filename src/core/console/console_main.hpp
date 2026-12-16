#pragma once

#include "core/gen/console_module.hpp"
#include "core/gen/console_types.hpp"
#include "core/device_module_core.hpp"
#include "jwrap/jwrap.hpp"

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

struct CommandResult
{
	std::string error_message;
	bool bQuit = false;
	bool bStop = false;
	std::size_t index = static_cast<std::size_t>(-1);
	std::optional<std::chrono::milliseconds> period;
};

struct ProgramOptions
{
	std::size_t history = 5;
	std::size_t messages = 15;
	std::optional<std::string> out_path;
};

// Fills message_str and receiveMessage from the JSON value and topicReceiveMap.
// The received line is written before OnReceive, so sends from the core follow it.
void updateConsoleEntry(ConsoleEntry& entry, const jw::Value& message_value, console::LineBuffer& messages);

// Paints over the previous frame: commands, list, history, the message log when show_messages
// is set, error_message when it is not empty, then the draft line. One write.
void redraw(const std::vector<ConsoleEntry>& entries,
	const std::string& error_message,
	const console::LineBuffer& command_history,
	const console::LineBuffer& message_log,
	bool show_messages,
	const std::string& draft);

// Turns the line into a CommandResult, without sending or touching the timer.
CommandResult handleCommand(const std::string& line, std::size_t entry_count);

// Sends, arms the repeat, or stops it, then appends the command line to the history.
void applyCommand(ConsoleEntry& entry,
	const CommandResult& result,
	const std::string& line,
	DeviceModuleCore& core,
	Timer& timer,
	console::LineBuffer& command_history);

// Reads -h <historique>, -m <messages>, and -o <fichier>. A missing limit keeps its default.
std::optional<ProgramOptions> parseProgramOptions(int argc, char** argv);
