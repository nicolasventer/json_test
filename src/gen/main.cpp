#include "async_call.hpp"
#include "console_main.hpp"
#include "console_module.hpp"
#include "device_logic.hpp"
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

	LineLog command_history;
	command_history.limit = options->history;
	LineLog messages;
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

	DeviceLogic logic;
	ConsoleModule module{logic, messages};
	module.Start();

	std::string error_message;
	AsyncCall lines(
		[]() -> std::optional<std::string>
		{
			std::string line;
			if (!std::getline(std::cin, line))
			{
				return std::nullopt;
			}
			return line;
		});
	while (true)
	{
		redraw(console_messages, error_message, command_history, messages, messages.sink == nullptr);
		std::optional<std::optional<std::string>> read;
		std::size_t shown = messages.added;
		while (!(read = lines.try_get()))
		{
			module.getTimer().sleep(std::chrono::milliseconds{20});
			if (messages.sink == nullptr && messages.added > shown)
			{
				const std::size_t fresh = messages.added - shown;
				const std::size_t start = fresh < messages.lines.size() ? messages.lines.size() - fresh : 0;
				for (std::size_t i = start; i < messages.lines.size(); ++i)
				{
					std::cout << messages.lines[i] << std::endl;
				}
				shown = messages.added;
			}
		}
		if (!read->has_value())
		{
			break;
		}

		const std::string line = util::str::trim(**read);
		const CommandResult result = handleCommand(line, console_messages.size());
		if (result.bQuit)
		{
			break;
		}
		error_message = result.error_message;
		if (error_message.empty() && result.index != static_cast<std::size_t>(-1))
		{
			applyCommand(console_messages[result.index], result, line, logic, module.getTimer(), command_history);
		}
	}

	return 0;
}
