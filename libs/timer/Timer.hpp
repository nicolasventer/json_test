#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

// Schedules callbacks. Time is either virtual (advanced by sleep) or real (the steady clock).
// Tasks fire from sleep. Not copyable or movable.
// Destroying a TaskHandle cancels its task.
class Timer
{
public:
	// Cancels its task when destroyed or when release() is called.
	// executeAt and executeOnceAt keep this internally; executeAtEx and executeOnceAtEx return it to the caller.
	// pause() freezes this task's countdown. resume() continues it with the same time remaining.
	class TaskHandle
	{
	public:
		~TaskHandle();
		void release();

		// Freezes this task. Time spent paused does not count toward its deadline.
		// A second call does nothing. A released handle does nothing.
		void pause();
		// Continues a paused task. Its deadline moves forward by the time it was paused.
		// Does nothing when the task is not paused, or when the handle is released.
		void resume();
		// True only while this task is paused.
		[[nodiscard]] bool paused() const;

		TaskHandle(const TaskHandle&) = delete;
		TaskHandle& operator=(const TaskHandle&) = delete;
		TaskHandle(TaskHandle&&) = delete;
		TaskHandle& operator=(TaskHandle&&) = delete;

	private:
		friend class Timer;
		TaskHandle(Timer& timer, size_t id);

		Timer* timer_ = nullptr;
		size_t id_ = 0;
	};

	// Stops a sleep that was given this token. cancel() and cancelled() run on the same thread as sleep.
	// The caller owns the token. It must outlive that sleep. Not copyable or movable.
	class CancellationToken
	{
	public:
		CancellationToken() = default;
		~CancellationToken() = default;

		// Marks the token cancelled. A second call does nothing. The flag stays set.
		void cancel();
		// True after cancel().
		[[nodiscard]] bool cancelled() const;

		CancellationToken(const CancellationToken&) = delete;
		CancellationToken& operator=(const CancellationToken&) = delete;
		CancellationToken(CancellationToken&&) = delete;
		CancellationToken& operator=(CancellationToken&&) = delete;

	private:
		bool cancelled_ = false;
	};

	Timer() = default;
	~Timer();

	Timer(const Timer&) = delete;
	Timer& operator=(const Timer&) = delete;
	Timer(Timer&&) = delete;
	Timer& operator=(Timer&&) = delete;

	// Switches to virtual time and resets it to 0.
	void startVirtual();
	// Switches to real time. The origin is steady_clock::now().
	void startReal();

	// Elapsed virtual time, or time since startReal.
	// Stays 0 in Idle.
	[[nodiscard]] std::chrono::milliseconds now() const;

	// Advances virtual time, or blocks, until duration has passed, firing due tasks along the way.
	// No-op in Idle or when duration is negative.
	void sleep(std::chrono::milliseconds duration);
	// Same as sleep(duration). Returns early when token is cancelled, checked between existing steps.
	// Already cancelled at entry: returns immediately. Virtual time stays at the last completed step.
	// A callback that calls cancel() finishes the current poll first. The caller reads token.cancelled().
	void sleep(std::chrono::milliseconds duration, const CancellationToken& token);

	// Repeating task owned by the timer.
	// First due at now() + period, or at now() when bImmediateExecute is true. Later fires stay one period apart.
	// The callback runs from sleep, not from this call. It can cancel through the handle.
	// Periods of 0 or less become 1 ms.
	void executeAt(std::chrono::milliseconds period, std::function<void(TaskHandle&)> callback, bool bImmediateExecute = false);
	// Repeating task owned by the timer.
	// First due at now() + period, or at now() when bImmediateExecute is true. Later fires stay one period apart.
	// The callback runs from sleep, not from this call.
	// Periods of 0 or less become 1 ms.
	void executeAt(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

	// The caller owns the handle. The task lives until that handle is destroyed.
	// First due at now() + period, or at now() when bImmediateExecute is true. Later fires stay one period apart.
	// The callback runs from sleep, not from this call. It can cancel through the handle.
	// Ignoring the return value destroys the temporary at the end of the statement, which removes the callback immediately.
	[[nodiscard]] std::unique_ptr<TaskHandle> executeAtEx(std::chrono::milliseconds period, std::function<void(TaskHandle&)> callback, bool bImmediateExecute = false);
	// The caller owns the handle. The task lives until that handle is destroyed.
	// First due at now() + period, or at now() when bImmediateExecute is true. Later fires stay one period apart.
	// The callback runs from sleep, not from this call.
	// Ignoring the return value destroys the temporary at the end of the statement, which removes the callback immediately.
	[[nodiscard]] std::unique_ptr<TaskHandle> executeAtEx(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

	// One-shot task owned by the timer. Due once at now() + period, or at now() when bImmediateExecute is true, then release().
	// The callback runs from sleep, not from this call. It can cancel through the handle.
	// Periods of 0 or less become 1 ms.
	void executeOnceAt(std::chrono::milliseconds period, std::function<void(TaskHandle&)> callback, bool bImmediateExecute = false);
	// One-shot task owned by the timer. Due once at now() + period, or at now() when bImmediateExecute is true, then release().
	// The callback runs from sleep, not from this call.
	// Periods of 0 or less become 1 ms.
	void executeOnceAt(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

	// The caller owns the handle. The task fires once at now() + period, or at now() when bImmediateExecute is true, then release().
	// The callback runs from sleep, not from this call. It also ends if the handle is destroyed before that.
	// Ignoring the return value destroys the temporary at the end of the statement, which removes the callback immediately.
	[[nodiscard]] std::unique_ptr<TaskHandle> executeOnceAtEx(std::chrono::milliseconds period, std::function<void(TaskHandle&)> callback, bool bImmediateExecute = false);
	// The caller owns the handle. The task fires once at now() + period, or at now() when bImmediateExecute is true, then release().
	// The callback runs from sleep, not from this call.
	// Ignoring the return value destroys the temporary at the end of the statement, which removes the callback immediately.
	[[nodiscard]] std::unique_ptr<TaskHandle> executeOnceAtEx(std::chrono::milliseconds period, std::function<void()> callback, bool bImmediateExecute = false);

private:
	enum class Mode
	{
		Idle,
		Virtual,
		Real
	};

	struct Task
	{
		size_t id = 0;
		std::chrono::milliseconds period{0};
		std::chrono::milliseconds next{0};
		std::function<void(TaskHandle&)> fn;
		std::unique_ptr<TaskHandle> owned;
		TaskHandle* handle = nullptr;
		bool cancelled = false;
		bool paused = false;
		std::chrono::milliseconds paused_at{0};
	};

	void sleepFor(std::chrono::milliseconds duration, const CancellationToken* token);
	[[nodiscard]] std::chrono::milliseconds timeUntilNext(std::chrono::milliseconds current) const;
	void poll();
	void pollAt(std::chrono::milliseconds current);
	void cancel(size_t id);
	void pause(size_t id);
	void resume(size_t id);
	[[nodiscard]] bool isPaused(size_t id) const;
	void reap();
	Task* find(size_t id);

	Mode mode_ = Mode::Idle;
	std::chrono::milliseconds virtual_now_{0};
	std::chrono::steady_clock::time_point real_origin_{};
	std::vector<Task> tasks_;
	std::vector<TaskHandle*> live_handles_;
	size_t next_id_ = 1;
};
