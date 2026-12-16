#include "core/utils/time.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace util::time
{

	std::string getLocalTimeStr()
	{
		const auto now = std::chrono::system_clock::now();
		const auto epoch_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
		const std::time_t time = std::chrono::system_clock::to_time_t(now);
		std::tm local{};
		localtime_s(&local, &time);
		std::ostringstream out;
		out << std::put_time(&local, "%H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << (epoch_ms % 1000);
		return out.str();
	}

} // namespace util::time
