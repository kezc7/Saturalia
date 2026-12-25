// SPDX-License-Identifier: GPL-3.0-or-later
#include "Saturalia/FestivalEngine.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace Saturalia
{
	namespace
	{
		struct GiftSpec
		{
			std::uint32_t    day;
			std::uint32_t    localFormId;
			std::string_view verse;
		};

		constexpr std::array<GiftSpec, kTotalDays> kTwelveGifts = { {
			{ 1, 0x807u, "Day 1 of Saturalia: Golden Snow-Pear Keepsake — \"and a Snow-Pear in a Whiterun tree!\"" },
			{ 2, 0x808u, "Day 2 of Saturalia: Snowberry Hearth-Tin — spiced warmth for cold Nordic roads!" },
			{ 3, 0x809u, "Day 3 of Saturalia: Carved Silver Skeever — a cheeky trinket from Solitude!" },
			{ 4, 0x80Au, "Day 4 of Saturalia: Painted Frost-Troll Figurine — much friendlier on a shelf!" },
			{ 5, 0x80Bu, "Day 5 of Saturalia: Five Golden Septims Pouch — lucky coin for the new year!" },
			{ 6, 0x80Cu, "Day 6 of Saturalia: Sovngarde Star-Lantern — may your path always stay bright!" },
			{ 7, 0x804u, "Day 7 of Saturalia: The Twelve Days of Saturalia — sing it beside the fire!" },
			{ 8, 0x805u, "Day 8 of Saturalia: Almanac of Evening Star — traditions of all Nine Holds!" },
			{ 9, 0x806u, "Day 9 of Saturalia: The Ledger of Twelve Miracles — every winter gift remembered!" },
			{ 10, 0x803u, "Day 10 of Saturalia: Starlight Signet of Evening Star — gleam like frostlight!" },
			{ 11, 0x802u, "Day 11 of Saturalia: Mantle of Old Saturalia — crimson velvet fit for a feast!" },
			{ 12, 0x801u, "Day 12 of Saturalia: Saturalia Wreath of the Pear Tree — Happy Saturalia to all!" },
		} };

		[[nodiscard]] bool ContainsCI(std::string_view a_haystack, std::string_view a_needle) noexcept
		{
			if (a_needle.empty() || a_haystack.size() < a_needle.size()) {
				return false;
			}
			const auto limit = a_haystack.size() - a_needle.size();
			for (std::size_t i = 0; i <= limit; ++i) {
				bool ok = true;
				for (std::size_t j = 0; j < a_needle.size(); ++j) {
					if (std::tolower(static_cast<unsigned char>(a_haystack[i + j])) !=
						std::tolower(static_cast<unsigned char>(a_needle[j]))) {
						ok = false;
						break;
					}
				}
				if (ok) {
					return true;
				}
			}
			return false;
		}
	}

	UnwrapResult UnwrapNextGift(FestivalState& a_state, const Config& a_cfg)
	{
		UnwrapResult out{};
		if (!a_cfg.enabled) {
			return out;
		}
		if (a_state.unwrappedDays >= kTotalDays) {
			out.notification = FormatFestivalSummary(a_state, a_cfg);
			return out;
		}
		const auto& spec = kTwelveGifts[a_state.unwrappedDays];
		++a_state.unwrappedDays;
		out.granted = true;
		out.dayNumber = spec.day;
		out.localFormId = spec.localFormId;
		out.notification.assign(spec.verse);
		return out;
	}

	FestivalModifiers ComputeFestivalModifiers(const FestivalState& a_state, const Config& a_cfg) noexcept
	{
		FestivalModifiers out{};
		if (!a_cfg.enabled || !a_cfg.enableBlessing || a_state.unwrappedDays == 0) {
			return out;
		}
		const float frac = std::clamp(static_cast<float>(a_state.unwrappedDays) / static_cast<float>(kTotalDays), 0.0f, 1.0f);
		out.speechBonus = frac * 15.0f;
		out.staminaRateMult = frac * 15.0f;
		out.magickaRateMult = frac * 15.0f;
		out.healRateMult = frac * 15.0f;
		out.carryWeightBonus = frac * 25.0f;
		return out;
	}

	float ComputeDelta(float a_target, float a_applied) noexcept
	{
		const float d = a_target - a_applied;
		return (std::fabs(d) < 0.05f) ? 0.0f : d;
	}

	bool IsSaturaliaSeason(
		std::uint32_t a_gameMonth,
		std::uint32_t a_gameDay,
		int           a_realMonth,
		int           a_realDay) noexcept
	{
		const bool tamrielSeason = (a_gameMonth == 11u) && (a_gameDay >= 20u && a_gameDay <= 31u);
		const bool realHoliday = (a_realMonth == 12) && (a_realDay >= 24 && a_realDay <= 26);
		return tamrielSeason || realHoliday;
	}

	int ScoreSnowWeather(bool a_isSnow, bool a_isRain, std::uint8_t a_windByte) noexcept
	{
		if (!a_isSnow || a_isRain) {
			return -1;
		}
		// Higher score favors gentler wind speed.
		return 255 - static_cast<int>(a_windByte);
	}

	bool IsCheerfulHallCell(std::string_view a_cellName, std::string_view a_cellEdid) noexcept
	{
		static constexpr std::array<std::string_view, 12> kHalls = {
			"bannered mare", "winking skeever", "bee and barb", "sleeping giant",
			"candlehearth", "frozen hearth", "silver-blood", "moorside",
			"dragonsreach", "blue palace", "temple of", "breezehome"
		};
		for (const auto token : kHalls) {
			if (ContainsCI(a_cellName, token) || ContainsCI(a_cellEdid, token)) {
				return true;
			}
		}
		return false;
	}

	bool ShouldSpreadCheer(
		std::string_view     a_cellName,
		std::string_view     a_cellEdid,
		double               a_nowSec,
		const FestivalState& a_state,
		const Config&        a_cfg) noexcept
	{
		if (!a_cfg.enabled || !a_cfg.enableHearthCheer || a_state.unwrappedDays == 0) {
			return false;
		}
		if ((a_nowSec - a_state.lastCheerSec) < static_cast<double>(a_cfg.cheerCooldownSec)) {
			return false;
		}
		return IsCheerfulHallCell(a_cellName, a_cellEdid);
	}

	std::string FormatFestivalSummary(const FestivalState& a_state, const Config& a_cfg)
	{
		const auto mods = ComputeFestivalModifiers(a_state, a_cfg);
		char       buf[224]{};
		std::snprintf(
			buf,
			sizeof(buf),
			"Saturalia: %u/12 Gifts Unwrapped | Spirit: +%.0f Speech, +%.0f Carry%s",
			a_state.unwrappedDays,
			mods.speechBonus,
			mods.carryWeightBonus,
			a_state.snowfallActive ? " [Snow]" : "");
		return std::string{ buf };
	}
}
