#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace util::str
{

	// Strips leading and trailing whitespace.
	std::string trim(std::string text);

	// Limits text to the column width, ending with "..." when it overflows.
	std::string fit(std::string text, std::size_t width);

	// Reads digits followed by suffix. Returns nullopt when the form does not match.
	std::optional<long long> parseSuffixedInteger(const std::string& token, std::string_view suffix);

} // namespace util::str
