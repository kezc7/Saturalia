// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <string_view>

namespace Saturalia
{
	struct Config
	{
		bool          enabled{ true };
		std::uint32_t logLevel{ 2 };

		// [Festival]
		bool  enableBlessing{ true };
		bool  enableHearthCheer{ true };
		float cheerRadius{ 600.0f };
		float cheerCooldownSec{ 45.0f };
		float cheerHealAmount{ 20.0f };
		bool  enableGreeting{ true };

		// [Weather]
		bool enableSnowToggle{ true };

		// [Hotkey]
		std::uint32_t unwrapHotkeyScanCode{ 0x44 };  // DirectInput F10
		bool          hotkeyRequireShift{ true };
	};

	[[nodiscard]] Config ParseConfigString(std::string_view a_text);
	[[nodiscard]] Config LoadConfigFile(const std::filesystem::path& a_path);
}
