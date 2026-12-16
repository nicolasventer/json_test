#include "core/console/line_buffer.hpp"

#include <utility>

namespace console
{

	void LineBuffer::push(std::string line)
	{
		if (sink != nullptr)
		{
			*sink << line << '\n';
			sink->flush();
		}
		lines.push_back(std::move(line));
		while (lines.size() > limit)
		{
			lines.pop_front();
		}
	}

} // namespace console
