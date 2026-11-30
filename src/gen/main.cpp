#include "IModule.hpp"
#include "Timer.hpp"
#include "async_call.hpp"
#include "console_module.hpp"
#include "device_logic.hpp"
#include "jwrap/jwrap.hpp"
#include "types.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <exception>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

template <typename T> struct ConsoleMessage
{
	std::string topic;
	std::optional<std::string> alias;
	T message;
	std::string message_str;
	std::function<void(IModuleLogic&)> receiveMessage;
	std::optional<std::chrono::milliseconds> period;
	std::unique_ptr<Timer::TaskHandle> repeat;
};

using ConsoleEntry = std::variant<ConsoleMessage<CmdCommand>, ConsoleMessage<ConfigStatus>, ConsoleMessage<CanMessageCommand>>;

JW_JSON_OBJECT(ConsoleMessage<CmdCommand>, topic, alias, message)
JW_JSON_OBJECT(ConsoleMessage<ConfigStatus>, topic, alias, message)
JW_JSON_OBJECT(ConsoleMessage<CanMessageCommand>, topic, alias, message)

// clang-format off
JW_JSON_VARIANT_TAG(ConsoleEntry, topic, /device/cmd/command, /device/config/status, /device/can_message/command)
// clang-format on

namespace
{

	using TopicReceive = std::function<void(IModuleLogic&, ConsoleEntry&)>;

	const std::map<std::string, TopicReceive> topicReceive = {
		{"/device/cmd/command",
			[](IModuleLogic& logic, ConsoleEntry& entry)
			{ logic.onReceiveDeviceCmdCommand(std::get<ConsoleMessage<CmdCommand>>(entry).message); }},
		{"/device/config/status",
			[](IModuleLogic& logic, ConsoleEntry& entry)
			{ logic.onReceiveDeviceConfigStatus(std::get<ConsoleMessage<ConfigStatus>>(entry).message); }},
		{"/device/can_message/command",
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

	template <typename T>
	concept StampIsUint64 = requires(T& message) {
		requires std::same_as<std::remove_cv_t<decltype(message.stamp)>, uint64_t>;
	};

	// Writes milliseconds since the Unix epoch when stamp is uint64_t.
	template <typename T>
	void assignStamp(T& message)
	{
		if constexpr (StampIsUint64<T>)
		{
			message.stamp = static_cast<uint64_t>(
				std::chrono::duration_cast<std::chrono::milliseconds>(
					std::chrono::system_clock::now().time_since_epoch())
					.count());
		}
	}

	// Strips leading and trailing whitespace.
	std::string trim(std::string text)
	{
		const auto not_space = [](char c) { return std::isspace(static_cast<unsigned char>(c)) == 0; };
		text.erase(text.begin(), std::find_if(text.begin(), text.end(), not_space));
		text.erase(std::find_if(text.rbegin(), text.rend(), not_space).base(), text.end());
		return text;
	}

	// Limits text to the column width, ending with "..." when it overflows.
	std::string fit(std::string text, std::size_t width)
	{
		if (text.size() <= width)
		{
			return text;
		}
		if (width <= 3)
		{
			return text.substr(0, width);
		}
		text.resize(width - 3);
		text += "...";
		return text;
	}

	// Fills message_str and receiveMessage from the JSON value and topicReceive.
	void updateConsoleEntry(ConsoleEntry& entry, const jw::Value& message_value)
	{
		std::visit(
			[&](auto& alternative)
			{
				alternative.message_str = jw::stringify(message_value["message"]);
				const auto found = topicReceive.find(alternative.topic);
				if (found == topicReceive.end())
				{
					throw std::runtime_error("topic inconnu '" + alternative.topic + "'");
				}
				const TopicReceive receive = found->second;
				using Alternative = std::decay_t<decltype(alternative)>;
				alternative.receiveMessage = [receive, &entry](IModuleLogic& logic)
				{
					assignStamp(std::get<Alternative>(entry).message);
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
		constexpr std::size_t kLabelWidth = 40;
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
							  << std::setw(static_cast<int>(kLabelWidth)) << fit(label, kLabelWidth) << " -" << rate << std::endl;
				},
				entries[i]);
		}
		std::cout.flags(flags);
	}

	// Clears the screen, prints the commands, the list, then error_message when it is not empty.
	void redraw(const std::vector<ConsoleEntry>& entries, const std::string& error_message)
	{
		std::cout << "\033[2J\033[H" << std::flush;
		showCommands();
		showEntries(entries);
		if (!error_message.empty())
		{
			std::cerr << error_message << std::endl;
		}
	}

	// Reads a "10ms" token. Returns nullopt when the form is not digits plus "ms".
	std::optional<long long> parseMilliseconds(const std::string& token)
	{
		const auto digits = [](const std::string& text)
		{
			return !text.empty()
				&& std::all_of(text.begin(), text.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
		};
		if (token.size() < 3 || token.compare(token.size() - 2, 2, "ms") != 0 || !digits(token.substr(0, token.size() - 2)))
		{
			return std::nullopt;
		}
		try
		{
			return std::stoll(token.substr(0, token.size() - 2));
		}
		catch (const std::exception&)
		{
			return std::nullopt;
		}
	}

	// Turns the line into a CommandResult, without sending or touching the timer.
	CommandResult handleCommand(const std::string& line, std::size_t entry_count)
	{
		CommandResult result;
		const std::string text = trim(line);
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

		const std::optional<long long> milliseconds = parseMilliseconds(tokens[1]);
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

	// Sends, arms the repeat, or stops it according to CommandResult.
	void applyCommand(ConsoleEntry& entry, const CommandResult& result, DeviceLogic& logic, Timer& timer)
	{
		std::visit(
			[&](auto& alternative)
			{
				if (result.bStop)
				{
					alternative.repeat.reset();
					alternative.period.reset();
					return;
				}
				alternative.receiveMessage(logic);
				if (!result.period)
				{
					return;
				}
				alternative.repeat.reset();
				alternative.period = result.period;
				alternative.repeat = //
					timer.executeAtEx(*result.period, [&alternative, &logic] { alternative.receiveMessage(logic); });
			},
			entry);
	}

} // namespace

// Loads the entries, then alternates display, keyboard reads, and timer sleep.
int main()
{
	constexpr const char console_messages_content[] = {
#embed "../console_messages.json" suffix(, )
		0};

	std::vector<ConsoleEntry> console_messages;
	try
	{
		const jw::Value console_messages_value = jw::parse(console_messages_content);
		console_messages = jw::from_json<std::vector<ConsoleEntry>>(console_messages_value);
		for (std::size_t i = 0; i < console_messages_value.size(); ++i)
		{
			const jw::Value message_value = console_messages_value[i];
			updateConsoleEntry(console_messages[i], message_value);
		}
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << std::endl;
		return 1;
	}

	DeviceLogic logic;
	ConsoleModule module{logic};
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
		redraw(console_messages, error_message);
		std::optional<std::optional<std::string>> read;
		while (!(read = lines.try_get()))
		{
			module.getTimer().sleep(std::chrono::milliseconds{20});
		}
		if (!read->has_value())
		{
			break;
		}

		const CommandResult result = handleCommand(**read, console_messages.size());
		if (result.bQuit)
		{
			break;
		}
		error_message = result.error_message;
		if (error_message.empty() && result.index != static_cast<std::size_t>(-1))
		{
			applyCommand(console_messages[result.index], result, logic, module.getTimer());
		}
	}

	return 0;
}
