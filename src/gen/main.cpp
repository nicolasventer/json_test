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

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <conio.h>

namespace
{

	// Drops echo and line buffering so a redraw can reprint the keys we hold.
	// Puts the previous input mode back on the way out.
	class ConsoleInput
	{
	public:
		ConsoleInput()
		{
			input_ = GetStdHandle(STD_INPUT_HANDLE);
			output_ = GetStdHandle(STD_OUTPUT_HANDLE);
			if (input_ != nullptr && input_ != INVALID_HANDLE_VALUE && GetConsoleMode(input_, &input_mode_))
			{
				input_ok_ = true;
				SetConsoleMode(input_, input_mode_ & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT));
			}
			DWORD output_mode = 0;
			if (output_ != nullptr && output_ != INVALID_HANDLE_VALUE && GetConsoleMode(output_, &output_mode))
			{
				SetConsoleMode(output_, output_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
			}
		}

		~ConsoleInput()
		{
			if (input_ok_)
			{
				SetConsoleMode(input_, input_mode_);
			}
		}

		ConsoleInput(const ConsoleInput&) = delete;
		ConsoleInput& operator=(const ConsoleInput&) = delete;

	private:
		HANDLE input_ = nullptr;
		HANDLE output_ = nullptr;
		DWORD input_mode_ = 0;
		bool input_ok_ = false;
	};

	// Reads every key already waiting. Printable characters grow draft, backspace shrinks it.
	// Enter returns the line and clears draft. Ctrl+Z reports end of input.
	struct KeyRead
	{
		bool edited = false;
		bool eof = false;
		std::optional<std::string> line;
	};

	KeyRead pollKeys(std::string& draft)
	{
		KeyRead read;
		while (_kbhit())
		{
			const int key = _getch();
			if (key == 0 || key == 224)
			{
				if (_kbhit())
				{
					_getch();
				}
				continue;
			}
			if (key == EOF || key == 26)
			{
				read.eof = true;
				return read;
			}
			if (key == '\r' || key == '\n')
			{
				read.line = draft;
				draft.clear();
				return read;
			}
			if (key == '\b' || key == 127)
			{
				if (!draft.empty())
				{
					draft.pop_back();
					read.edited = true;
				}
				continue;
			}
			if (key >= 32 && key < 127)
			{
				draft.push_back(static_cast<char>(key));
				read.edited = true;
			}
		}
		return read;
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
	std::string draft;
	[[maybe_unused]] const ConsoleInput console_input;
	while (true)
	{
		const bool show_messages = messages.sink == nullptr;
		redraw(console_messages, error_message, command_history, messages, show_messages, draft);
		auto shown = messages.lines;
		std::optional<std::string> line;
		bool eof = false;
		while (!line.has_value() && !eof)
		{
			module.getTimer().sleep(std::chrono::milliseconds{20});
			const KeyRead read = pollKeys(draft);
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
			applyCommand(console_messages[result.index], result, text, logic, module.getTimer(), command_history);
		}
	}

	return 0;
}
