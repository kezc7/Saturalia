// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Saturalia
{
	struct EspValidationResult
	{
		bool                     ok{ false };
		std::string              error;
		bool                     isEsl{ false };
		std::uint16_t            formVersion{ 0 };
		float                    hedrVersion{ 0.0f };
		std::vector<std::string> masters;
		std::vector<std::string> groups;
		std::uint32_t            armoCount{ 0 };
		std::uint32_t            bookCount{ 0 };
		std::uint32_t            miscCount{ 0 };
		std::uint32_t            cobjCount{ 0 };
		std::uint32_t            recordCount{ 0 };
	};

	[[nodiscard]] EspValidationResult ValidateEspFile(const std::filesystem::path& a_path);
}
