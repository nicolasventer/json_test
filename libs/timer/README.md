# Timer

## Description

Timer is a **C++ library** that **schedules callbacks** on virtual time or real time. Callbacks run only from `sleep`, on the calling thread. `Timer` owns no thread: until someone calls `sleep`, nothing runs. Copy and move are forbidden.

## Features

- Virtual time: `sleep` advances the clock without waiting
- Real time: `sleep` blocks with `std::this_thread::sleep_for`, using `steady_clock`
- Repeating tasks with `executeAt` and `executeAtEx`
- One-shot tasks with `executeOnceAt` and `executeOnceAtEx`
- Internal handles, or a caller-owned `std::unique_ptr<TaskHandle>`
- `bImmediateExecute` to make the first deadline `now()`
- Cancel a task by destroying or releasing its handle
- Pause and resume a task; time spent paused does not fire as a burst
- Interrupt `sleep` with `CancellationToken`
- Catch-up of missed periods in a burst
- No owned thread; callbacks run on the thread that called `sleep`

## Requirements

- **C++17** or later, and **C++20** on MSVC because [`Timer.cpp`](Timer.cpp) uses designated initializers
- Standard library only (`chrono`, `thread`, `functional`, `memory`, `vector`)
- Include [`Timer.hpp`](Timer.hpp) and compile [`Timer.cpp`](Timer.cpp)

## Example

```cpp
#include "Timer.hpp"

#include <chrono>
#include <iostream>

int main()
{
	Timer timer;
	timer.startVirtual();

	int ticks = 0;
	timer.executeAt(std::chrono::milliseconds{100}, [&] {
		++ticks;
		std::cout << "tick " << ticks << " at " << timer.now().count() << " ms\n";
	});

	timer.sleep(std::chrono::milliseconds{350});
	std::cout << "now " << timer.now().count() << " ms\n";
}
```

**Output:**

```
tick 1 at 100 ms
tick 2 at 200 ms
tick 3 at 300 ms
now 350 ms
```

`startVirtual` resets the time to 0. The repeating task is due at 100 ms, then 200 ms, then 300 ms. `sleep(350)` advances virtual time and runs those three callbacks. The next deadline would be 400 ms, so `sleep` stops at 350 ms.

## Usage

### Important informations

- Callbacks run only during `sleep`. `executeAt` and the other schedule calls register a task; they do not invoke it.
- Callbacks run on the thread that called `sleep`. `Timer` owns no thread.
- In real time, `sleep` blocks that thread with `std::this_thread::sleep_for`. In virtual time, `sleep` advances the clock without waiting.
- `sleep(duration, token)` can return early when `token.cancel()` is called. `cancel()` and `cancelled()` run on the same thread as `sleep`, typically from a callback. Already cancelled at entry, `sleep` returns immediately. With no scheduled task, real-time cancel is seen only after the current `sleep_for` slice.
- Late periods catch up in a burst. At 10 Hz, if one callback lasts 1 s, the next poll runs the callback about 10 times.

Without `startVirtual` or `startReal`, the timer stays idle and `sleep` returns immediately. A negative duration does nothing. A period of 0 or less becomes 1 ms.

`std::this_thread::sleep_for` does not guarantee an exact wake-up. On Windows, the real rate oscillates around the requested period.

Destroying `Timer` calls no callback. The destructor detaches each `TaskHandle` still linked, then destroys its tasks. A `unique_ptr<TaskHandle>` that outlives the `Timer` does nothing.

### API

```cpp
// Switches to virtual time and resets it to 0. sleep advances that time without waiting.
void timer.startVirtual();

// Switches to real time. The origin is steady_clock::now(). sleep blocks the calling thread.
void timer.startReal();

// Virtual time, or elapsed time since startReal, in milliseconds. Stays 0 while idle.
std::chrono::milliseconds timer.now() const;

// Advances virtual time, or blocks, until duration has passed, firing due tasks along the way.
// No-op while idle or when duration is negative.
void timer.sleep(std::chrono::milliseconds duration);

// Same as sleep(duration). Returns early when token is cancelled, checked between existing steps.
// Already cancelled at entry: returns immediately. Virtual time stays at the last completed step.
void timer.sleep(std::chrono::milliseconds duration, const Timer::CancellationToken& token);

// Repeating task owned by the timer. First due at now() + period, or at now() when bImmediateExecute is true.
// Later fires stay one period apart. The callback runs from sleep, not from this call.
// Periods of 0 or less become 1 ms.
void timer.executeAt(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Same repeating task. The callback receives the handle and can call release().
void timer.executeAt(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);

// The caller owns the handle. The task lives until that handle is destroyed.
// First due at now() + period, or at now() when bImmediateExecute is true. Later fires stay one period apart.
// Ignoring the return destroys the temporary at the end of the statement, so the callback is removed immediately.
std::unique_ptr<Timer::TaskHandle> timer.executeAtEx(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Same caller-owned repeating task. The callback receives the handle and can call release().
std::unique_ptr<Timer::TaskHandle> timer.executeAtEx(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);

// One-shot task owned by the timer. Due once at now() + period, or at now() when bImmediateExecute is true, then release().
// The callback runs from sleep, not from this call. Periods of 0 or less become 1 ms.
void timer.executeOnceAt(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Same one-shot task. The callback receives the handle and can call release().
void timer.executeOnceAt(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);

// The caller owns the handle. The task fires once at now() + period, or at now() when bImmediateExecute is true, then release().
// Destroying the handle before that deadline cancels the task.
// Ignoring the return destroys the temporary at the end of the statement, so the callback is removed immediately.
std::unique_ptr<Timer::TaskHandle> timer.executeOnceAtEx(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

// Same caller-owned one-shot task. The callback receives the handle and can call release().
std::unique_ptr<Timer::TaskHandle> timer.executeOnceAtEx(std::chrono::milliseconds period, std::function<void(Timer::TaskHandle&)> callback, bool bImmediateExecute = false);
```

On each schedule function, the `void()` overload ignores the handle. The `void(TaskHandle&)` overload receives it. A one-argument lambda such as `[](const auto&) {}` selects the handle overload. A callable that fits both overloads is ambiguous.

`bImmediateExecute` as `true` moves the first deadline to `now()`. The callback still runs only from `sleep`, and later fires of a repeating task stay one period apart.

### TaskHandle

`executeAt` and `executeOnceAt` keep the handle internally. `executeAtEx` and `executeOnceAtEx` return `std::unique_ptr<TaskHandle>`. Destroying that pointer, or calling `release()`, removes the callback. A second `release()` does nothing. The destructor calls `release()`. Copy and move are forbidden.

```cpp
auto handle = timer.executeAtEx(std::chrono::milliseconds{100}, [] {
	// every 100 ms, as long as handle is alive
});

timer.sleep(std::chrono::milliseconds{500});
handle->release(); // or let handle leave scope
```

`executeOnceAt` fires once, then `release()`. After the callback returns, or if it throws, the task is not scheduled again. A clock jump does not burst extra runs. Keep an `executeOnceAtEx` pointer until the deadline; destroying it earlier cancels the task. After that single fire, destroying a leftover handle does nothing.

```cpp
timer.executeOnceAt(std::chrono::milliseconds{100}, [] {
	// once, at t = 100 ms
});
```

```cpp
// Removes this task. A second call does nothing.
void handle.release();

// Freezes this task. Time spent paused does not count toward its deadline.
// A second call does nothing. A released handle does nothing.
void handle.pause();

// Continues a paused task. Its deadline moves forward by the time it was paused.
// Does nothing when the task is not paused, or when the handle is released.
void handle.resume();

// True only while this task is paused.
bool handle.paused() const;
```

### CancellationToken

The caller owns the token. It must outlive that `sleep`. Copy and move are forbidden. `cancel()` marks the token cancelled. A second call does nothing. The flag stays set. `cancel()` and `cancelled()` run on the same thread as `sleep`.

```cpp
Timer::CancellationToken stop;
timer.executeOnceAt(std::chrono::milliseconds{100}, [&stop] {
	stop.cancel();
});
timer.sleep(std::chrono::milliseconds{500}, stop);
```

`sleep` checks the token between existing steps. Already cancelled at entry, it returns immediately: virtual time does not advance, and real time does not wait. In virtual time, the clock stays at the last completed step. A callback that calls `cancel()` finishes the current poll first. Due tasks already at the current time still fire before the next check. In real time, cancel is observed after the current `sleep_for` slice. With no scheduled task, that slice can last the rest of the requested duration.

```cpp
// Marks the token cancelled. A second call does nothing. The flag stays set.
void stop.cancel();

// True after cancel().
bool stop.cancelled() const;
```

### Pause/Resume

`pause()` freezes that task's countdown. `sleep` keeps running other tasks and does not wait on a paused one. A second `pause()` does nothing, so the frozen instant stays put. `resume()` moves the deadline forward by the time spent paused, then the task continues with the same time remaining. Time spent paused does not fire as a burst. `resume()` while the task is running does nothing. Pausing from inside the callback freezes the next deadline, because that deadline was already advanced by one period. `paused()` is true only while the task is paused. A released handle ignores `pause()` and `resume()`.

```cpp
auto handle = timer.executeAtEx(std::chrono::milliseconds{100}, [] {
	// every 100 ms while this task is running
});

timer.sleep(std::chrono::milliseconds{250});
handle->pause();
timer.sleep(std::chrono::milliseconds{400}); // this task stays silent
handle->resume();
timer.sleep(std::chrono::milliseconds{100});
```
