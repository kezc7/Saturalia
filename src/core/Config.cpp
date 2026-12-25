// SPDX-License-Identifier: GPL-3.0-or-later
#include "Saturalia/Config.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace Saturalia
{
	namespace
	{
		[[nodiscard]] std::string_view Trim(std::string_view a_s) noexcept
		{
			while (!a_s.empty() && std::isspace(static_cast<unsigned char>(a_s.front()))) {
				a_s.remove_prefix(1);
			}
			while (!a_s.empty() && std::isspace(static_cast<unsigned char>(a_s.back()))) {
				a_s.remove_suffix(1);
			}
			return a_s;
		}

		[[nodiscard]] std::string ToLower(std::string_view a_s)
		{
			std::string out;
			out.reserve(a_s.size());
			for (char c : a_s) {
				out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
			}
			return out;
		}

		[[nodiscard]] bool ParseBool(std::string_view a_val, bool a_fallback)
		{
			const auto low = ToLower(Trim(a_val));
			if (low == "true" || low == "1" || low == "yes" || low == "on") {
				return true;
			}
			if (low == "false" || low == "0" || low == "no" || low == "off") {
				return false;
			}
			return a_fallback;
		}

		[[nodiscard]] std::uint32_t ParseUInt(std::string_view a_val, std::uint32_t a_fallback)
		{
			a_val = Trim(a_val);
			int base = 10;
			if (a_val.size() > 2 && a_val[0] == '0' && (a_val[1] == 'x' || a_val[1] == 'X')) {
				a_val.remove_prefix(2);
				base = 16;
			}
			std::uint32_t parsed = a_fallback;
			const auto    res = std::from_chars(a_val.data(), a_val.data() + a_val.size(), parsed, base);
			if (res.ec == std::errc{} && res.ptr == a_val.data() + a_val.size()) {
				return parsed;
			}
			return a_fallback;
		}

		[[nodiscard]] float ParseFloat(std::string_view a_val, float a_fallback)
		{
			std::string buf{ Trim(a_val) };
			if (buf.empty()) {
				return a_fallback;
			}
			char*       end = nullptr;
			const float parsed = std::strtof(buf.c_str(), &end);
			if (end == buf.c_str() + buf.size()) {
				return parsed;
			}
			return a_fallback;
		}
	}

	Config ParseConfigString(std::string_view a_text)
	{
		Config      cfg{};
		std::string section;

		std::size_t pos = 0;
		while (pos <= a_text.size()) {
			const std::size_t nl = a_text.find('\n', pos);
			std::string_view  line = (nl == std::string_view::npos)
			                             ? a_text.substr(pos)
			                             : a_text.substr(pos, nl - pos);
			pos = (nl == std::string_view::npos) ? a_text.size() + 1 : nl + 1;

			if (!line.empty() && line.back() == '\r') {
				line.remove_suffix(1);
			}
			line = Trim(line);
			if (line.empty() || line.front() == ';' || line.front() == '#') {
				continue;
			}
			if (line.front() == '[' && line.back() == ']') {
				section = ToLower(Trim(line.substr(1, line.size() - 2)));
				continue;
			}

			const std::size_t eq = line.find('=');
			if (eq == std::string_view::npos) {
				continue;
			}
			const auto key = ToLower(Trim(line.substr(0, eq)));
			auto       val = Trim(line.substr(eq + 1));

			const std::size_t semi = val.find(';');
			if (semi != std::string_view::npos) {
				val = Trim(val.substr(0, semi));
			}

			if (section == "general") {
				if (key == "enabled") {
					cfg.enabled = ParseBool(val, cfg.enabled);
				} else if (key == "loglevel") {
					cfg.logLevel = std::min<std::uint32_t>(ParseUInt(val, cfg.logLevel), 4u);
				}
			} else if (section == "festival") {
				if (key == "enableblessing") {
					cfg.enableBlessing = ParseBool(val, cfg.enableBlessing);
				} else if (key == "enablehearthcheer") {
					cfg.enableHearthCheer = ParseBool(val, cfg.enableHearthCheer);
				} else if (key == "cheerradius") {
					cfg.cheerRadius = std::clamp(ParseFloat(val, cfg.cheerRadius), 100.0f, 1800.0f);
				} else if (key == "cheercooldownsec") {
					cfg.cheerCooldownSec = std::clamp(ParseFloat(val, cfg.cheerCooldownSec), 5.0f, 300.0f);
				} else if (key == "cheerhealamount") {
					cfg.cheerHealAmount = std::clamp(ParseFloat(val, cfg.cheerHealAmount), 0.0f, 100.0f);
				} else if (key == "enablegreeting") {
					cfg.enableGreeting = ParseBool(val, cfg.enableGreeting);
				}
			} else if (section == "weather") {
				if (key == "enablesnowtoggle") {
					cfg.enableSnowToggle = ParseBool(val, cfg.enableSnowToggle);
				}
			} else if (section == "hotkey") {
				if (key == "unwraphotkeyscancode") {
					cfg.unwrapHotkeyScanCode = ParseUInt(val, cfg.unwrapHotkeyScanCode);
				} else if (key == "hotkeyrequireshift") {
					cfg.hotkeyRequireShift = ParseBool(val, cfg.hotkeyRequireShift);
				}
			}
		}

		return cfg;
	}

	Config LoadConfigFile(const std::filesystem::path& a_path)
	{
		std::ifstream in(a_path, std::ios::binary);
		if (!in) {
			return Config{};
		}
		std::ostringstream ss;
		ss << in.rdbuf();
		return ParseConfigString(ss.str());
	}
}
