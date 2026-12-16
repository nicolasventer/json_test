#include "core/console/utils/console_input.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <conio.h>
#else
#include <cerrno>
#include <poll.h>
#include <signal.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace console::util
{

namespace
{

	// Enter finishes the line. Backspace shrinks it. Anything else printable is kept.
	// A true result means the caller should stop reading.
	bool applyKey(KeyRead& read, std::string& draft, int key)
	{
		if (key == '\r' || key == '\n')
		{
			read.line = draft;
			draft.clear();
			return true;
		}
		if (key == '\b' || key == 127)
		{
			if (!draft.empty())
			{
				draft.pop_back();
				read.edited = true;
			}
			return false;
		}
		if (key >= 32 && key < 127)
		{
			draft.push_back(static_cast<char>(key));
			read.edited = true;
		}
		return false;
	}

#ifndef _WIN32

	termios saved_mode{};
	termios raw_mode{};
	volatile sig_atomic_t raw_on = 0;

	struct sigaction previous_stop{};
	struct sigaction previous_continue{};
	struct sigaction previous_interrupt{};
	struct sigaction previous_terminate{};
	bool handlers_installed = false;

	void restoreTerminal()
	{
		if (raw_on != 0)
		{
			tcsetattr(STDIN_FILENO, TCSANOW, &saved_mode);
		}
	}

	void applyRaw()
	{
		if (raw_on != 0)
		{
			tcsetattr(STDIN_FILENO, TCSANOW, &raw_mode);
		}
	}

	// Ctrl+C and Ctrl+Z do not run destructors. Put the cooked mode back first,
	// or the shell keeps the raw terminal. SIGCONT turns raw mode on again after fg.
	void onStop(int)
	{
		restoreTerminal();
		struct sigaction action{};
		action.sa_handler = SIG_DFL;
		sigemptyset(&action.sa_mask);
		sigaction(SIGTSTP, &action, nullptr);

		sigset_t mask;
		sigemptyset(&mask);
		sigaddset(&mask, SIGTSTP);
		sigprocmask(SIG_UNBLOCK, &mask, nullptr);
		raise(SIGTSTP);

		struct sigaction again{};
		again.sa_handler = onStop;
		sigemptyset(&again.sa_mask);
		sigaction(SIGTSTP, &again, nullptr);
		applyRaw();
	}

	void onContinue(int)
	{
		applyRaw();
	}

	void onTerminate(int signo)
	{
		restoreTerminal();
		struct sigaction action{};
		action.sa_handler = SIG_DFL;
		sigemptyset(&action.sa_mask);
		sigaction(signo, &action, nullptr);

		sigset_t mask;
		sigemptyset(&mask);
		sigaddset(&mask, signo);
		sigprocmask(SIG_UNBLOCK, &mask, nullptr);
		raise(signo);
	}

	void installHandlers()
	{
		struct sigaction stop_action{};
		stop_action.sa_handler = onStop;
		sigemptyset(&stop_action.sa_mask);
		sigaction(SIGTSTP, &stop_action, &previous_stop);

		struct sigaction continue_action{};
		continue_action.sa_handler = onContinue;
		sigemptyset(&continue_action.sa_mask);
		sigaction(SIGCONT, &continue_action, &previous_continue);

		struct sigaction interrupt_action{};
		interrupt_action.sa_handler = onTerminate;
		sigemptyset(&interrupt_action.sa_mask);
		sigaction(SIGINT, &interrupt_action, &previous_interrupt);

		struct sigaction terminate_action{};
		terminate_action.sa_handler = onTerminate;
		sigemptyset(&terminate_action.sa_mask);
		sigaction(SIGTERM, &terminate_action, &previous_terminate);

		handlers_installed = true;
	}

	void restoreHandlers()
	{
		if (!handlers_installed)
		{
			return;
		}
		sigaction(SIGTSTP, &previous_stop, nullptr);
		sigaction(SIGCONT, &previous_continue, nullptr);
		sigaction(SIGINT, &previous_interrupt, nullptr);
		sigaction(SIGTERM, &previous_terminate, nullptr);
		handlers_installed = false;
	}

	// Held across the mode switch so a signal cannot kill the process
	// after the terminal is raw and before the cooked mode is back.
	void blockTerminalSignals(sigset_t& previous)
	{
		sigset_t blocked;
		sigemptyset(&blocked);
		sigaddset(&blocked, SIGINT);
		sigaddset(&blocked, SIGTERM);
		sigaddset(&blocked, SIGTSTP);
		sigaddset(&blocked, SIGCONT);
		sigprocmask(SIG_BLOCK, &blocked, &previous);
	}

	// One byte already sitting in the input buffer. A closed pipe sets closed.
	// An empty tty buffer does not: read() == 0 is just "nothing typed".
	bool takeByte(char& out, bool& closed)
	{
		for (;;)
		{
			pollfd waiting{};
			waiting.fd = STDIN_FILENO;
			waiting.events = POLLIN;
			const int ready = poll(&waiting, 1, 0);
			if (ready < 0)
			{
				if (errno == EINTR)
				{
					continue;
				}
				return false;
			}
			if (ready == 0)
			{
				return false;
			}
			if ((waiting.revents & POLLIN) == 0)
			{
				if ((waiting.revents & (POLLHUP | POLLERR | POLLNVAL)) != 0)
				{
					closed = true;
				}
				return false;
			}
			const ssize_t got = ::read(STDIN_FILENO, &out, 1);
			if (got == 1)
			{
				return true;
			}
			if (got == 0)
			{
				if (isatty(STDIN_FILENO) == 0)
				{
					closed = true;
				}
				return false;
			}
			if (errno == EINTR)
			{
				continue;
			}
			return false;
		}
	}

	// Arrow keys and the other CSI sequences arrive as ESC plus a few bytes.
	void skipEscape(bool& closed)
	{
		char next = 0;
		if (!takeByte(next, closed) || closed)
		{
			return;
		}
		const auto lead = static_cast<unsigned char>(next);
		if (lead != '[' && lead != 'O')
		{
			return;
		}
		char byte = 0;
		while (takeByte(byte, closed) && !closed)
		{
			const auto value = static_cast<unsigned char>(byte);
			if (value >= 0x40 && value <= 0x7e)
			{
				break;
			}
		}
	}

#endif

} // namespace

#ifdef _WIN32

struct ConsoleInput::State
{
	HANDLE input = nullptr;
	HANDLE output = nullptr;
	DWORD input_mode = 0;
	bool input_ok = false;
};

#else

struct ConsoleInput::State
{
	termios saved{};
	termios raw{};
	bool ok = false;
};

#endif

ConsoleInput::ConsoleInput() : state_(std::make_unique<State>())
{
#ifdef _WIN32
	state_->input = GetStdHandle(STD_INPUT_HANDLE);
	state_->output = GetStdHandle(STD_OUTPUT_HANDLE);
	if (state_->input != nullptr && state_->input != INVALID_HANDLE_VALUE && GetConsoleMode(state_->input, &state_->input_mode))
	{
		state_->input_ok = true;
		SetConsoleMode(state_->input, state_->input_mode & ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT));
	}
	DWORD output_mode = 0;
	if (state_->output != nullptr && state_->output != INVALID_HANDLE_VALUE && GetConsoleMode(state_->output, &output_mode))
	{
		SetConsoleMode(state_->output, output_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
	}
#else
	if (isatty(STDIN_FILENO) == 0 || tcgetattr(STDIN_FILENO, &state_->saved) != 0)
	{
		return;
	}
	state_->raw = state_->saved;
	state_->raw.c_lflag &= ~(ICANON | ECHO);
	state_->raw.c_cc[VMIN] = 0;
	state_->raw.c_cc[VTIME] = 0;
	sigset_t previous_mask;
	blockTerminalSignals(previous_mask);
	saved_mode = state_->saved;
	raw_mode = state_->raw;
	raw_on = 1;
	installHandlers();
	if (tcsetattr(STDIN_FILENO, TCSANOW, &state_->raw) != 0)
	{
		raw_on = 0;
		restoreHandlers();
		sigprocmask(SIG_SETMASK, &previous_mask, nullptr);
		return;
	}
	state_->ok = true;
	sigprocmask(SIG_SETMASK, &previous_mask, nullptr);
#endif
}

ConsoleInput::~ConsoleInput()
{
#ifdef _WIN32
	if (state_->input_ok)
	{
		SetConsoleMode(state_->input, state_->input_mode);
	}
#else
	sigset_t previous_mask;
	blockTerminalSignals(previous_mask);
	if (state_->ok)
	{
		tcsetattr(STDIN_FILENO, TCSANOW, &state_->saved);
		raw_on = 0;
		state_->ok = false;
	}
	restoreHandlers();
	sigprocmask(SIG_SETMASK, &previous_mask, nullptr);
#endif
}

KeyRead ConsoleInput::pollKeys(std::string& draft)
{
	KeyRead read;
#ifdef _WIN32
	while (_kbhit())
	{
		const int key = _getch();
		if (key == 0 || key == 224)
		{
			if (_kbhit())
			{
				_getch();
			}
			continue;
		}
		if (key == EOF || key == 26)
		{
			read.eof = true;
			return read;
		}
		if (applyKey(read, draft, key))
		{
			return read;
		}
	}
#else
	bool closed = false;
	char key = 0;
	while (takeByte(key, closed))
	{
		const auto value = static_cast<unsigned char>(key);
		if (value == 0x04 && isatty(STDIN_FILENO) != 0)
		{
			read.eof = true;
			return read;
		}
		if (value == 0x1b)
		{
			skipEscape(closed);
			if (closed)
			{
				read.eof = true;
				return read;
			}
			continue;
		}
		if (applyKey(read, draft, static_cast<int>(value)))
		{
			return read;
		}
	}
	if (closed)
	{
		read.eof = true;
	}
#endif
	return read;
}

} // namespace console::util
