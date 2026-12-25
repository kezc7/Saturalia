// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Saturalia/Config.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace Saturalia
{
	inline constexpr std::uint32_t kTotalDays = 12;

	struct FestivalState
	{
		std::uint32_t unwrappedDays{ 0 };
		bool          snowfallActive{ false };
		double        lastCheerSec{ -1000.0 };
		bool          greetedThisSession{ false };
	};

	struct FestivalModifiers
	{
		float speechBonus{ 0.0f };
		float staminaRateMult{ 0.0f };
		float magickaRateMult{ 0.0f };
		float healRateMult{ 0.0f };
		float carryWeightBonus{ 0.0f };
	};

	struct UnwrapResult
	{
		bool          granted{ false };
		std::uint32_t dayNumber{ 0 };
		std::uint32_t localFormId{ 0 };
		std::string   notification;
	};

	[[nodiscard]] UnwrapResult UnwrapNextGift(FestivalState& a_state, const Config& a_cfg);

	[[nodiscard]] FestivalModifiers ComputeFestivalModifiers(
		const FestivalState& a_state,
		const Config&        a_cfg) noexcept;

	[[nodiscard]] float ComputeDelta(float a_target, float a_applied) noexcept;

	[[nodiscard]] bool IsSaturaliaSeason(
		std::uint32_t a_gameMonth,
		std::uint32_t a_gameDay,
		int           a_realMonth,
		int           a_realDay) noexcept;

	// Higher score = calmer, gentler pure snow weather; negative = unsuitable.
	[[nodiscard]] int ScoreSnowWeather(bool a_isSnow, bool a_isRain, std::uint8_t a_windByte) noexcept;

	[[nodiscard]] bool IsCheerfulHallCell(std::string_view a_cellName, std::string_view a_cellEdid) noexcept;

	[[nodiscard]] bool ShouldSpreadCheer(
		std::string_view     a_cellName,
		std::string_view     a_cellEdid,
		double               a_nowSec,
		const FestivalState& a_state,
		const Config&        a_cfg) noexcept;

	[[nodiscard]] std::string FormatFestivalSummary(const FestivalState& a_state, const Config& a_cfg);
}
