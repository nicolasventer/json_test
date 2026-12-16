#include "core/config.hpp"
#include "core/console/console_main.hpp"
#include "core/console/utils/console_input.hpp"
#include "core/gen/console_module.hpp"
#include "core/device_module_core.hpp"
#include "jwrap/jwrap.hpp"
#include "core/utils/str.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{

std::string readFile(const std::string& path)
{
	std::ifstream in(path);
	if (!in)
	{
		throw std::runtime_error("fichier refuse '" + path + "'");
	}
	return std::string(std::istreambuf_iterator<char>(in), {});
}

} // namespace

// Loads the entries, then alternates display, keyboard reads, and timer sleep.
int main(int argc, char** argv)
{
	const std::optional<ProgramOptions> options = parseProgramOptions(argc, argv);
	if (!options)
	{
		return 1;
	}

	console::LineBuffer command_history;
	command_history.limit = options->history;
	console::LineBuffer messages;
	messages.limit = options->messages;
	std::ofstream message_file;
	core::Config config;
	std::vector<ConsoleEntry> console_messages;
	try
	{
		setProjectWorkingDirectory();
		const std::string console_messages_content = readFile(JSON_TEST_CONSOLE_MESSAGES_PATH);
		const jw::Value console_messages_value = jw::parse(console_messages_content);
		console_messages = jw::from_json<std::vector<ConsoleEntry>>(console_messages_value);
		for (std::size_t i = 0; i < console_messages_value.size(); ++i)
		{
			const jw::Value message_value = console_messages_value[i];
			updateConsoleEntry(console_messages[i], message_value, messages);
		}
		config = core::loadConfig();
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

	DeviceModuleCore core{config};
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
