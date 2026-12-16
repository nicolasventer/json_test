#pragma once

#include <memory>
#include <optional>
#include <string>

namespace console::util
{

struct KeyRead
{
	bool edited = false;
	bool eof = false;
	std::optional<std::string> line;
};

// Drops echo and line buffering so a redraw can reprint the keys we hold.
// Puts the previous input mode back on the way out.
class ConsoleInput
{
public:
	ConsoleInput();
	~ConsoleInput();

	ConsoleInput(const ConsoleInput&) = delete;
	ConsoleInput& operator=(const ConsoleInput&) = delete;

	// Reads every key already waiting. Printable characters grow draft, backspace shrinks it.
	// Enter returns the line and clears draft. End of input sets eof.
	KeyRead pollKeys(std::string& draft);

private:
	struct State;
	std::unique_ptr<State> state_;
};

} // namespace console::util
