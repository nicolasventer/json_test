# AsyncCall

## Description

AsyncCall is a **C++ library** that **runs a callable on one background thread**, one call at a time. The caller polls with `try_get()`. `F` takes no arguments and must return a value: `void` does not compile. Copy and move are forbidden.

## Features

- One worker thread started by the constructor and reused for later calls
- Non-blocking `try_get()`: `std::nullopt` while idle or in flight, or the finished value
- First `try_get()` arms `F` and never sees that result
- After a consumed value or rethrown exception, the next `try_get()` starts `F` again
- Exceptions from `F` are captured on the worker and rethrown on the calling thread
- Destructor stops and joins the thread; a blocking `F` such as `std::getline` is not cancelled
- Unlike `std::async`, later calls reuse the same thread

## Requirements

- **C++17** or later
- Standard library only (`condition_variable`, `exception`, `mutex`, `optional`, `thread`, `type_traits`, `utility`)
- Header-only: include [`async_call.hpp`](async_call.hpp)

## Example

Content of [`example.cpp`](example.cpp):

```cpp
#include "async_call.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

int main()
{
	std::cout << "what is your name?\n";

	AsyncCall name([] {
		std::string text;
		std::getline(std::cin, text);
		return text;
	});

	while (true)
	{
		// returns at once: the name, or nothing while cin is still waiting
		if (auto text = name.try_get())
		{
			// name received; say hello and do not read another line
			std::cout << "Hello " << *text << '\n';
			break;
		}
		std::cout << "still waiting your name...\n";
		std::this_thread::sleep_for(std::chrono::seconds{3});
	}
}
```

**Output:**

```
what is your name?
still waiting your name...
Hello John
```

The terminal echo is not in this output. A longer wait adds a `still waiting your name...` line every 3 seconds.

The constructor starts the worker, which waits. The first `try_get()` arms the read of `std::cin` and returns `std::nullopt`, so the loop writes `still waiting your name...` and sleeps 3 seconds. The poll that later gets the name does not start `F` again, and the `break` leaves the loop, so the waiting messages stop too. Between the consumed value and the next poll, the thread waits. Nothing is running.

The name is consumed before `main` returns. The destructor then stops the worker without reading another line. Destroying `AsyncCall` while a read is still in progress blocks until `F` returns.

## Usage

### API

```cpp
// Return type of F. F must be callable with no arguments and must return a value.
using result_type = std::invoke_result_t<F>;

// Starts the worker thread. F is not called until the first try_get().
explicit AsyncCall(F function);

// Non-blocking poll. Returns the finished value, or rethrows the exception F threw.
// If nothing is ready, starts a call when none is in flight and returns nullopt.
// The first call arms F and never sees that result. Consuming a result does not start F again.
// An exception thrown by F is captured on the worker. The try_get() that consumes that result
// rethrows it on the calling thread. This call does not start F again. The next try_get() does.
std::optional<result_type> call.try_get();

// Requests stop, wakes the worker, and joins it. If F is running, waits until F returns.
// A blocking call such as std::getline is not cancelled.
~AsyncCall();
```

### std::future

`AsyncCall` and `std::future` provide the same features: retrieving the result without blocking, and rethrowing exceptions on the calling thread.

**The custom implementation is required by one major difference: `std::async` creates a new thread on every call.**

When many calls are expected, AsyncCall fits better than `std::async`, because it reuses one worker thread instead of opening a new thread for each call.
