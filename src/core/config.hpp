#pragma once

#include "jwrap/jwrap.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

inline constexpr const char JSON_TEST_CONSOLE_MESSAGES_PATH[] = "src/core/console_messages.json";
inline constexpr const char JSON_TEST_CONFIG_PATH[] = "src/core/config.json";

inline void setProjectWorkingDirectory()
{
	namespace fs = std::filesystem;
	fs::path dir = fs::current_path();
	while (true)
	{
		if (fs::exists(dir / JSON_TEST_CONFIG_PATH))
		{
			fs::current_path(dir);
			return;
		}
		const fs::path parent = dir.parent_path();
		if (parent == dir)
		{
			break;
		}
		dir = parent;
	}
	throw std::runtime_error("repertoire du projet introuvable");
}

namespace core
{
	struct Config
	{
		std::string debugMessage = "ready";
	};
} // namespace core

JW_JSON_OBJECT(core::Config, debugMessage)

namespace core
{
	inline Config loadConfig()
	{
		setProjectWorkingDirectory();
		std::ifstream in(JSON_TEST_CONFIG_PATH);
		if (!in)
		{
			throw std::runtime_error(std::string("fichier refuse '") + JSON_TEST_CONFIG_PATH + "'");
		}
		const std::string content(std::istreambuf_iterator<char>(in), {});
		return jw::from_json<Config>(jw::parse(content));
	}
} // namespace core
