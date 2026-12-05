#include "console/console_main.hpp"
#include "console/utils/console_input.hpp"
#include "console_module.hpp"
#include "device_module_core.hpp"
#include "jwrap/jwrap.hpp"
#include "utils/str.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

// Loads the entries, then alternates display, keyboard reads, and timer sleep.
int main(int argc, char** argv)
{
	const std::optional<ProgramOptions> options = parseProgramOptions(argc, argv);
	if (!options)
	{
		return 1;
	}

	constexpr const char console_messages_content[] = {
#embed "../console_messages.json" suffix(, )
		0};

	console::LineBuffer command_history;
	command_history.limit = options->history;
	console::LineBuffer messages;
	messages.limit = options->messages;
	std::ofstream message_file;
	std::vector<ConsoleEntry> console_messages;
	try
	{
		const jw::Value console_messages_value = jw::parse(console_messages_content);
		console_messages = jw::from_json<std::vector<ConsoleEntry>>(console_messages_value);
		for (std::size_t i = 0; i < console_messages_value.size(); ++i)
		{
			const jw::Value message_value = console_messages_value[i];
			updateConsoleEntry(console_messages[i], message_value, messages);
		}
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << std::endl;
		return 1;
	}

	if (options->out_path)
	{
		message_file.open(*options->out_path);
		if (!message_file)
		{
			std::cerr << "fichier refuse '" << *options->out_path << "'" << std::endl;
			return 1;
		}
		messages.sink = &message_file;
	}

	DeviceModuleCore core;
	ConsoleModule module{core, messages};
	module.Start();

	std::string error_message;
	std::string draft;
	console::util::ConsoleInput console_input;
	while (true)
	{
		const bool show_messages = messages.sink == nullptr;
		redraw(console_messages, error_message, command_history, messages, show_messages, draft);
		auto shown = messages.lines;
		std::optional<std::string> line;
		bool eof = false;
		while (!line.has_value() && !eof)
		{
			module.GetTimer().sleep(std::chrono::milliseconds{20});
			const console::util::KeyRead read = console_input.pollKeys(draft);
			eof = read.eof;
			line = read.line;
			if (eof || line.has_value())
			{
				break;
			}
			const bool messages_changed = show_messages && messages.lines != shown;
			if (read.edited || messages_changed)
			{
				redraw(console_messages, error_message, command_history, messages, show_messages, draft);
				shown = messages.lines;
			}
		}
		if (eof || !line.has_value())
		{
			break;
		}

		const std::string text = util::str::trim(*line);
		const CommandResult result = handleCommand(text, console_messages.size());
		if (result.bQuit)
		{
			break;
		}
		error_message = result.error_message;
		if (error_message.empty() && result.index != static_cast<std::size_t>(-1))
		{
			applyCommand(console_messages[result.index], result, text, core, module.GetTimer(), command_history);
		}
	}

	return 0;
}
