#include "IModule.hpp"
#include "Timer.hpp"
#include "async_call.hpp"
#include "console_module.hpp"
#include "console_types.hpp"
#include "device_logic.hpp"
#include "jwrap/jwrap.hpp"
#include "types.hpp"
#include "utils/str.hpp"
#include "utils/time.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <exception>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

namespace
{

	using TopicReceive = std::function<void(IModuleLogic&, ConsoleEntry&)>;

	const std::map<std::string, TopicReceive> topicReceiveMap = {
		{kTopicCmdCommand,
			[](IModuleLogic& logic, ConsoleEntry& entry)
			{ logic.onReceiveDeviceCmdCommand(std::get<ConsoleMessage<CmdCommand>>(entry).message); }},
		{kTopicConfigStatus,
			[](IModuleLogic& logic, ConsoleEntry& entry)
			{ logic.onReceiveDeviceConfigStatus(std::get<ConsoleMessage<ConfigStatus>>(entry).message); }},
		{kTopicCanMessageCommand,
			[](IModuleLogic& logic, ConsoleEntry& entry)
			{ logic.onReceiveDeviceCanMessageCommand(std::get<ConsoleMessage<CanMessageCommand>>(entry).message); }},
	};

	struct CommandResult
	{
		std::string error_message;
		bool bQuit = false;
		bool bStop = false;
		std::size_t index = static_cast<std::size_t>(-1);
		std::optional<std::chrono::milliseconds> period;
	};

	// Width shared by the entry list and the command history.
	constexpr std::size_t kLabelWidth = 40;

	// Fills message_str and receiveMessage from the JSON value and topicReceiveMap.
	// The received line is written before onReceive, so sends from the logic follow it.
	void updateConsoleEntry(ConsoleEntry& entry, const jw::Value& message_value, LineLog& messages)
	{
		std::visit(
			[&](auto& alternative)
			{
				alternative.message_str = jw::stringify(message_value["message"]);
				const auto found = topicReceiveMap.find(alternative.topic);
				if (found == topicReceiveMap.end())
				{
					throw std::runtime_error("topic inconnu '" + alternative.topic + "'");
				}
				const TopicReceive receive = found->second;
				using Alternative = std::decay_t<decltype(alternative)>;
				alternative.receiveMessage = [receive, &entry, &messages](IModuleLogic& logic)
				{
					auto& current = std::get<Alternative>(entry);
					util::time::assignStamp(current.message);
					std::ostringstream line;
					line << '[' << util::time::getLocalTimeStr() << "] <<< " << std::left
						 << std::setw(static_cast<int>(kMessageTopicWidth)) << current.topic << " - " << current.message_str;
					messages.push(line.str());
					receive(logic, entry);
				};
			},
			entry);
	}

	// Prints the keyboard commands accepted by the loop.
	void showCommands()
	{
		std::cout << "commandes :" << std::endl;
		const std::ios::fmtflags flags = std::cout.flags();
		const auto line = [](const char* example, const char* description)
		{ std::cout << std::left << std::setw(8) << example << " : " << description << std::endl; };
		line("'quit'", "stop le programme");
		line("'1'", "envoie le message '1' une fois");
		line("'1 10ms'", "envoie le message '1' en continu avec 10 ms d'intervalle");
		line("'1 stop'", "stop l'envoi du message '1'");
		std::cout.flags(flags);
		std::cout << std::endl;
	}

	// Prints the aligned list, alias or JSON, and the interval or "stop" when none is set.
	void showEntries(const std::vector<ConsoleEntry>& entries)
	{
		std::size_t topic_width = 0;
		for (const ConsoleEntry& entry : entries)
		{
			std::visit([&](const auto& alternative) { topic_width = std::max(topic_width, alternative.topic.size()); }, entry);
		}

		const int index_width = static_cast<int>(std::to_string(std::max<std::size_t>(entries.size(), 1)).size());
		const std::ios::fmtflags flags = std::cout.flags();
		for (std::size_t i = 0; i < entries.size(); ++i)
		{
			std::visit(
				[&](const auto& alternative)
				{
					const std::string& label
						= alternative.alias && !alternative.alias->empty() ? *alternative.alias : alternative.message_str;
					const std::string rate
						= alternative.period ? " " + std::to_string(alternative.period->count()) + "ms" : " stop";
					std::cout << std::right << std::setw(index_width) << (i + 1) << ": " << std::left
							  << std::setw(static_cast<int>(topic_width)) << alternative.topic << " - "
							  << std::setw(static_cast<int>(kLabelWidth)) << util::str::fit(label, kLabelWidth) << " -" << rate << std::endl;
				},
				entries[i]);
		}
		std::cout.flags(flags);
	}

	// Prints each stored line. The logs already hold only their last entries.
	void printLog(const LineLog& log)
	{
		for (const std::string& line : log.lines)
		{
			std::cout << line << std::endl;
		}
	}

	// Clears the screen, prints the commands, the list, the history, the message log when show_messages
	// is set, then error_message when it is not empty.
	void redraw(const std::vector<ConsoleEntry>& entries,
		const std::string& error_message,
		const LineLog& command_history,
		const LineLog& message_log,
		bool show_messages)
	{
		std::cout << "\033[2J\033[H" << std::flush;
		showCommands();
		showEntries(entries);
		std::cout << std::endl << "historique :" << std::endl;
		printLog(command_history);
		if (show_messages)
		{
			std::cout << "messages :" << std::endl;
			printLog(message_log);
		}
		if (!error_message.empty())
		{
			std::cerr << error_message << std::endl;
		}
	}

	// Turns the line into a CommandResult, without sending or touching the timer.
	CommandResult handleCommand(const std::string& line, std::size_t entry_count)
	{
		CommandResult result;
		const std::string text = util::str::trim(line);
		std::istringstream input(text);
		std::vector<std::string> tokens;
		std::string token;
		while (input >> token)
		{
			tokens.push_back(std::move(token));
		}
		if (tokens.empty())
		{
			return result;
		}
		if (tokens.size() == 1 && tokens[0] == "quit")
		{
			result.bQuit = true;
			return result;
		}
		const auto digits = [](const std::string& token_text)
		{
			return !token_text.empty()
				&& std::all_of(token_text.begin(),
					token_text.end(),
					[](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
		};
		if (tokens.size() > 2 || !digits(tokens[0]))
		{
			result.error_message = "commande inconnue '" + text + "'";
			return result;
		}

		unsigned long number = 0;
		try
		{
			number = std::stoul(tokens[0]);
		}
		catch (const std::exception&)
		{
			result.error_message = "index hors liste '" + tokens[0] + "'";
			return result;
		}
		if (number == 0 || number > entry_count)
		{
			result.error_message = "index hors liste '" + tokens[0] + "'";
			return result;
		}

		result.index = static_cast<std::size_t>(number - 1);
		if (tokens.size() == 1)
		{
			return result;
		}
		if (tokens[1] == "stop")
		{
			result.bStop = true;
			return result;
		}

		const std::optional<long long> milliseconds = util::str::parseSuffixedInteger(tokens[1], "ms");
		if (!milliseconds)
		{
			result.error_message = "commande inconnue '" + text + "'";
			result.index = static_cast<std::size_t>(-1);
			return result;
		}
		if (*milliseconds <= 0)
		{
			result.error_message = "intervalle refuse '" + tokens[1] + "'";
			result.index = static_cast<std::size_t>(-1);
			return result;
		}
		result.period = std::chrono::milliseconds{*milliseconds};
		return result;
	}

	// Sends, arms the repeat, or stops it, then appends the command line to the history.
	void applyCommand(ConsoleEntry& entry,
		const CommandResult& result,
		const std::string& line,
		DeviceLogic& logic,
		Timer& timer,
		LineLog& command_history)
	{
		std::visit(
			[&](auto& alternative)
			{
				if (result.bStop)
				{
					alternative.repeat.reset();
					alternative.period.reset();
				}
				else
				{
					alternative.receiveMessage(logic);
					if (result.period)
					{
						alternative.repeat.reset();
						alternative.period = result.period;
						alternative.repeat = //
							timer.executeAtEx(*result.period, [&alternative, &logic] { alternative.receiveMessage(logic); });
					}
				}
				const std::string rate = result.period ? std::to_string(result.period->count()) + "ms" : "stop";
				std::ostringstream history_line;
				history_line << '[' << util::time::getLocalTimeStr() << "] " << line << " - " << std::left
							 << std::setw(static_cast<int>(kInputTopicWidth)) << alternative.topic << " - "
							 << util::str::fit(alternative.message_str, kLabelWidth) << " - " << rate;
				command_history.push(history_line.str());
			},
			entry);
	}

	struct ProgramOptions
	{
		std::size_t history = 5;
		std::size_t messages = 15;
		std::optional<std::string> out_path;
	};

	// Reads -h <historique>, -m <messages>, and -o <fichier>. A missing limit keeps its default.
	std::optional<ProgramOptions> parseProgramOptions(int argc, char** argv)
	{
		ProgramOptions options;
		bool history_set = false;
		bool messages_set = false;
		bool out_set = false;
		const auto digits = [](const std::string& text)
		{
			return !text.empty()
				&& std::all_of(text.begin(), text.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
		};
		for (int i = 1; i < argc; ++i)
		{
			const std::string option = argv[i];
			const bool is_history = option == "-h";
			const bool is_messages = option == "-m";
			const bool is_out = option == "-o";
			if (!is_history && !is_messages && !is_out)
			{
				std::cerr << "option inconnue '" << option << "'" << std::endl;
				return std::nullopt;
			}
			if ((is_history && history_set) || (is_messages && messages_set) || (is_out && out_set))
			{
				std::cerr << "option répétée '" << option << "'" << std::endl;
				return std::nullopt;
			}
			if (i + 1 >= argc)
			{
				std::cerr << "valeur manquante '" << option << "'" << std::endl;
				return std::nullopt;
			}
			const std::string value = argv[++i];
			if (is_out)
			{
				options.out_path = value;
				out_set = true;
				continue;
			}
			const char* label = is_history ? "historique" : "messages";
			if (!digits(value))
			{
				std::cerr << label << " refuse '" << value << "'" << std::endl;
				return std::nullopt;
			}
			unsigned long number = 0;
			try
			{
				number = std::stoul(value);
			}
			catch (const std::exception&)
			{
				std::cerr << label << " refuse '" << value << "'" << std::endl;
				return std::nullopt;
			}
			if (number == 0)
			{
				std::cerr << label << " refuse '" << value << "'" << std::endl;
				return std::nullopt;
			}
			if (is_history)
			{
				options.history = static_cast<std::size_t>(number);
				history_set = true;
			}
			else
			{
				options.messages = static_cast<std::size_t>(number);
				messages_set = true;
			}
		}
		return options;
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
