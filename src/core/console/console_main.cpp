#include "core/console/console_main.hpp"

#include "core/gen/IModule.gen.hpp"
#include "core/utils/str.hpp"
#include "core/utils/time.hpp"

#include <algorithm>
#include <cctype>
#include <exception>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <type_traits>

namespace
{

	using TopicReceive = std::function<void(IModuleCore&, ConsoleEntry&)>;

	const std::map<std::string, TopicReceive> topicReceiveMap = {
		{kTopicCmdCommand,
			[](IModuleCore& core, ConsoleEntry& entry)
			{ core.OnReceiveDeviceCmdCommand(std::get<ConsoleMessage<core::CmdCommand>>(entry).message); }},
		{kTopicConfigStatus,
			[](IModuleCore& core, ConsoleEntry& entry)
			{ core.OnReceiveDeviceConfigStatus(std::get<ConsoleMessage<core::ConfigStatus>>(entry).message); }},
		{kTopicCanMessageCommand,
			[](IModuleCore& core, ConsoleEntry& entry)
			{ core.OnReceiveDeviceCanMessageCommand(std::get<ConsoleMessage<core::CanMessageCommand>>(entry).message); }},
	};

	// Width shared by the entry list and the command history.
	constexpr std::size_t kLabelWidth = 40;

	// Pads the typed command so "15 1000ms" and shorter lines share one column.
	constexpr std::size_t kCommandWidth = std::char_traits<char>::length("15 1000ms");

	// Ends a frame line and clears whatever used to sit past it.
	void endLine(std::ostream& out)
	{
		out << "\033[K\n";
	}

	// Prints the keyboard commands accepted by the loop.
	void showCommands(std::ostream& out)
	{
		out << "commandes :";
		endLine(out);
		const std::ios::fmtflags flags = out.flags();
		const auto line = [&](const char* example, const char* description)
		{
			out << std::left << std::setw(8) << example << " : " << description;
			endLine(out);
		};
		line("'quit'", "stop le programme");
		line("'1'", "envoie le message '1' une fois");
		line("'1 10ms'", "envoie le message '1' en continu avec 10 ms d'intervalle");
		line("'1 stop'", "stop l'envoi du message '1'");
		out.flags(flags);
		endLine(out);
	}

	// Prints the aligned list, alias or JSON, and the interval or "stop" when none is set.
	void showEntries(std::ostream& out, const std::vector<ConsoleEntry>& entries)
	{
		std::size_t topic_width = 0;
		for (const ConsoleEntry& entry : entries)
		{
			std::visit([&](const auto& alternative) { topic_width = std::max(topic_width, alternative.topic.size()); }, entry);
		}

		const int index_width = static_cast<int>(std::to_string(std::max<std::size_t>(entries.size(), 1)).size());
		const std::ios::fmtflags flags = out.flags();
		for (std::size_t i = 0; i < entries.size(); ++i)
		{
			std::visit(
				[&](const auto& alternative)
				{
					const std::string& label
						= alternative.alias && !alternative.alias->empty() ? *alternative.alias : alternative.message_str;
					const std::string rate
						= alternative.period ? " " + std::to_string(alternative.period->count()) + "ms" : " stop";
					out << std::right << std::setw(index_width) << (i + 1) << ": " << std::left
						<< std::setw(static_cast<int>(topic_width)) << alternative.topic << " - "
						<< std::setw(static_cast<int>(kLabelWidth)) << util::str::fit(label, kLabelWidth) << " -" << rate;
					endLine(out);
				},
				entries[i]);
		}
		out.flags(flags);
	}

	// Prints each stored line. The logs already hold only their last entries.
	void printLog(std::ostream& out, const console::LineBuffer& log)
	{
		for (const std::string& line : log.lines)
		{
			out << line;
			endLine(out);
		}
	}

} // namespace

void updateConsoleEntry(ConsoleEntry& entry, const jw::Value& message_value, console::LineBuffer& messages)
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
			alternative.receiveMessage = [receive, &entry, &messages](IModuleCore& core)
			{
				auto& current = std::get<Alternative>(entry);
				util::time::assignStamp(current.message);
				std::ostringstream line;
				line << '[' << util::time::getLocalTimeStr() << "] <<< " << std::left
					 << std::setw(static_cast<int>(kMessageTopicWidth)) << current.topic << " - " << current.message_str;
				messages.push(line.str());
				receive(core, entry);
			};
		},
		entry);
}

void redraw(const std::vector<ConsoleEntry>& entries,
	const std::string& error_message,
	const console::LineBuffer& command_history,
	const console::LineBuffer& message_log,
	bool show_messages,
	const std::string& draft)
{
	std::ostringstream frame;
	frame << "\033[?2026h\033[H";
	showCommands(frame);
	showEntries(frame, entries);
	frame << "\033[K\nhistorique :\033[K\n";
	printLog(frame, command_history);
	if (show_messages)
	{
		frame << "messages :\033[K\n";
		printLog(frame, message_log);
	}
	if (!error_message.empty())
	{
		frame << error_message << "\033[K\n";
	}
	frame << "> " << draft << "\033[K\033[J\033[?2026l";
	std::cout << frame.str() << std::flush;
}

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

void applyCommand(ConsoleEntry& entry,
	const CommandResult& result,
	const std::string& line,
	DeviceModuleCore& core,
	Timer& timer,
	console::LineBuffer& command_history)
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
				alternative.receiveMessage(core);
				if (result.period)
				{
					alternative.repeat.reset();
					alternative.period = result.period;
					alternative.repeat = //
						timer.executeAtEx(*result.period, [&alternative, &core] { alternative.receiveMessage(core); });
				}
			}
			const std::string rate = result.period ? std::to_string(result.period->count()) + "ms" : "stop";
			std::ostringstream history_line;
			history_line << '[' << util::time::getLocalTimeStr() << "] " << std::left
						 << std::setw(static_cast<int>(kCommandWidth)) << line << " - "
						 << std::setw(static_cast<int>(kInputTopicWidth)) << alternative.topic << " - "
						 << util::str::fit(alternative.message_str, kLabelWidth) << " - " << rate;
			command_history.push(history_line.str());
		},
		entry);
}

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
