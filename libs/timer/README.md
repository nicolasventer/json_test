# Timer

[Français](README_fr.md)

## Virtual time

```cpp
Timer timer;
timer.startVirtual();

timer.executeAt(std::chrono::milliseconds{100}, [] {
    // once, at t = 100 ms of virtual time
});

timer.sleep(std::chrono::milliseconds{100});
```

## 100 Hz in real time

```cpp
Timer timer;
timer.startReal();

timer.executeAt(std::chrono::milliseconds{10}, [] {
    // about every 10 ms, on this thread
});

timer.sleep(std::chrono::hours{24}); // blocks here and runs the callback
```

`Timer` advances a time and, during `sleep`, runs the registered callbacks. It owns no thread: until someone calls `sleep`, nothing runs. Callbacks run on the calling thread.

Copy and move are forbidden.

## Start

Without a call to `startVirtual` or `startReal`, the timer stays inactive and `sleep` returns immediately.

- `startVirtual()` resets the time to 0. `sleep` advances that time without waiting.
- `startReal()` records `steady_clock::now()`. `sleep` blocks the calling thread with `std::this_thread::sleep_for`.

`now()` returns the virtual time, or the elapsed duration since `startReal`, in milliseconds.

## sleep

`sleep(duration)` is the only driver.

In virtual time, `virtual_now_` is incremented up to the target, stopping at each deadline. In real time, the thread sleeps in slices until the deadline. At each due deadline, `sleep` runs the callbacks.

A negative duration, or a timer that is still inactive, does nothing.

`sleep(duration, token)` uses the same driver. `CancellationToken::cancel()` asks that sleep to return. `cancelled()` is true after `cancel()`. A second `cancel()` does nothing. The flag stays set. `cancel()` and `cancelled()` run on the same thread as `sleep`, typically from a callback. The caller owns the token, and it must outlive that `sleep`. Copy and move are forbidden.

`sleep` checks the token between existing steps. Already cancelled at entry, it returns immediately: virtual time does not advance, and real time does not wait. In virtual time, `virtual_now_` stays at the last completed step. A callback that calls `cancel()` finishes the current poll first. Due tasks already at the current time still fire before the next check. In real time, cancel is observed after the current `sleep_for` slice. With no scheduled task, that slice can last the rest of the requested duration.

```cpp
Timer::CancellationToken stop;
timer.executeOnceAt(std::chrono::milliseconds{100}, [&stop] {
    stop.cancel();
});
timer.sleep(std::chrono::milliseconds{500}, stop);
```

## Tasks

`executeAt(period, callback)` registers a task. It becomes due at `now() + period`, then at every multiple of its period. A zero or negative period becomes 1 ms. Pass `bImmediateExecute` as `true` to move that first deadline to `now()`; the callback still runs only from `sleep`, and later fires stay one period apart.

- `executeAt` keeps the handle internally. `executeAtEx(period, callback)` returns `std::unique_ptr<TaskHandle>`. Destroying that pointer, or calling `release()`, removes the callback. Ignoring the return destroys the temporary at the end of the statement, so the callback is removed immediately.
- On both functions, the `void()` overload ignores the handle. The `void(const TaskHandle&)` overload receives it: `release()` removes the task, a second call does nothing, and the `TaskHandle` destructor calls `release()`. A one-argument lambda such as `[](const auto&) {}` selects the handle overload. A callable that fits both overloads is ambiguous.

`pause()` freezes that task's countdown. `sleep` keeps running other tasks and does not wait on a paused one. A second `pause()` does nothing, so the frozen instant stays put. `resume()` moves the deadline forward by the time spent paused, then the task continues with the same time remaining. Time spent paused does not fire as a burst. `resume()` while the task is running does nothing. Pausing from inside the callback freezes the next deadline, because that deadline was already advanced by one period. `paused()` is true only while the task is paused. A released handle ignores `pause()` and `resume()`.

`executeAt` and `executeAtEx` do not call the callback. Only a `sleep` that reaches the deadline does.

```cpp
auto tick = timer.executeAtEx(std::chrono::milliseconds{100}, [] {
    // every 100 ms, as long as tick is alive
});

timer.sleep(std::chrono::milliseconds{500});
tick->release(); // or let tick leave scope
```

`executeOnceAt(period, callback)` uses the same deadline, including `bImmediateExecute`, then stops. After the callback returns, or if it throws, the task calls `release()` and is not scheduled again. A clock jump does not burst extra runs.

`executeOnceAt` keeps the handle internally. `executeOnceAtEx(period, callback)` returns `std::unique_ptr<TaskHandle>`. Keep that pointer until the deadline; destroying it earlier cancels the task. After the single fire, `release()` detaches the handle, so destroying it later does nothing. Ignoring the return removes the callback immediately.

```cpp
timer.executeOnceAt(std::chrono::milliseconds{100}, [] {
    // once, at t = 100 ms
});
```

`std::this_thread::sleep_for` does not guarantee an exact wake-up. On Windows, the real rate oscillates around the requested period. If a callback lasts longer than its period, or if the clock passes several periods, the late deadlines fire in a burst.

## Destruction

No callback is called. The `Timer` destructor detaches each `TaskHandle` still linked, then destroys its tasks: the handle destructor does not call back into a timer already being destroyed. A `unique_ptr<TaskHandle>` that outlives the `Timer` does nothing.
