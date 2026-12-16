#include "core/utils/str.hpp"

#include <algorithm>
#include <cctype>
#include <exception>

namespace util::str
{

	std::string trim(std::string text)
	{
		const auto not_space = [](char c) { return std::isspace(static_cast<unsigned char>(c)) == 0; };
		text.erase(text.begin(), std::find_if(text.begin(), text.end(), not_space));
		text.erase(std::find_if(text.rbegin(), text.rend(), not_space).base(), text.end());
		return text;
	}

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

	std::optional<long long> parseSuffixedInteger(const std::string& token, std::string_view suffix)
	{
		const auto digits = [](std::string_view text)
		{
			return !text.empty()
				&& std::all_of(text.begin(), text.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
		};
		if (suffix.size() >= token.size() || token.compare(token.size() - suffix.size(), suffix.size(), suffix) != 0
			|| !digits(std::string_view{token}.substr(0, token.size() - suffix.size())))
		{
			return std::nullopt;
		}
		try
		{
			return std::stoll(token.substr(0, token.size() - suffix.size()));
		}
		catch (const std::exception&)
		{
			return std::nullopt;
		}
	}

} // namespace util::str
