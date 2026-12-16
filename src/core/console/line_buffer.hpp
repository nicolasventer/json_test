#pragma once

#include <cstddef>
#include <deque>
#include <ostream>
#include <string>

namespace console
{

	// Keeps the last `limit` lines.
	// When `sink` is set, each line is written there before it enters the buffer.
	struct LineBuffer
	{
		std::deque<std::string> lines;
		std::size_t limit = 0;
		std::ostream* sink = nullptr;

		void push(std::string line);
	};

} // namespace console
