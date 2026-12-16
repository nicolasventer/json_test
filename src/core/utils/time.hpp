#pragma once

#include <chrono>
#include <concepts>
#include <cstdint>
#include <string>
#include <type_traits>

namespace util::time
{

	// Local time as HH:MM:SS.mmm.
	std::string getLocalTimeStr();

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
				std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
					.count());
		}
	}

} // namespace util::time
