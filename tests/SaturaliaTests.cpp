// SPDX-License-Identifier: GPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Saturalia/Config.hpp"
#include "Saturalia/EspValidator.hpp"
#include "Saturalia/FestivalEngine.hpp"

#include <filesystem>
#include <set>
#include <string>

using Catch::Approx;

TEST_CASE("Config parser reads INI settings and clamps safely", "[config]")
{
	const std::string ini = R"(
[General]
Enabled = true
LogLevel = 2

[Festival]
EnableBlessing = true
CheerRadius = 750.0
CheerCooldownSec = 60.0

[Weather]
EnableSnowToggle = true

[Hotkey]
UnwrapHotkeyScanCode = 0x44
HotkeyRequireShift = true
)";

	const auto cfg = Saturalia::ParseConfigString(ini);
	REQUIRE(cfg.enabled);
	REQUIRE(cfg.enableBlessing);
	REQUIRE(cfg.cheerRadius == Approx(750.0f));
	REQUIRE(cfg.cheerCooldownSec == Approx(60.0f));
	REQUIRE(cfg.enableSnowToggle);
	REQUIRE(cfg.unwrapHotkeyScanCode == 0x44u);
	REQUIRE(cfg.hotkeyRequireShift);
}

TEST_CASE("Twelve Days unwrapping yields 12 unique gifts and scales blessing", "[festival]")
{
	Saturalia::Config        cfg{};
	Saturalia::FestivalState state{};
	std::set<std::uint32_t>  seenIds;

	for (std::uint32_t day = 1; day <= Saturalia::kTotalDays; ++day) {
		const auto res = Saturalia::UnwrapNextGift(state, cfg);
		REQUIRE(res.granted);
		REQUIRE(res.dayNumber == day);
		REQUIRE(seenIds.insert(res.localFormId).second);
		REQUIRE_FALSE(res.notification.empty());
	}

	// Day 12 ends on Saturalia Wreath of the Pear Tree (0x801)
	const auto mods = Saturalia::ComputeFestivalModifiers(state, cfg);
	REQUIRE(mods.speechBonus == Approx(15.0f));
	REQUIRE(mods.staminaRateMult == Approx(15.0f));
	REQUIRE(mods.magickaRateMult == Approx(15.0f));
	REQUIRE(mods.healRateMult == Approx(15.0f));
	REQUIRE(mods.carryWeightBonus == Approx(25.0f));

	// Day 13 does not grant duplicates
	const auto extra = Saturalia::UnwrapNextGift(state, cfg);
	REQUIRE_FALSE(extra.granted);
	REQUIRE(extra.notification.find("12/12 Gifts Unwrapped") != std::string::npos);
}

TEST_CASE("Saturalia season and calm snow weather scoring behave accurately", "[season]")
{
	REQUIRE(Saturalia::IsSaturaliaSeason(11, 25, 6, 1));   // Evening Star 25
	REQUIRE(Saturalia::IsSaturaliaSeason(3, 10, 12, 25));  // Real-world Dec 25
	REQUIRE_FALSE(Saturalia::IsSaturaliaSeason(5, 10, 6, 15));

	const int calmSnow = Saturalia::ScoreSnowWeather(true, false, 30);
	const int blizzard = Saturalia::ScoreSnowWeather(true, false, 220);
	const int rain = Saturalia::ScoreSnowWeather(false, true, 10);
	REQUIRE(calmSnow > blizzard);
	REQUIRE(rain < 0);
}

TEST_CASE("Hearth Cheer respects hall filter, cooldown, and unwrapped gifts", "[cheer]")
{
	Saturalia::Config        cfg{};
	Saturalia::FestivalState state{};

	// No unwrapped gifts yet -> no cheer
	REQUIRE_FALSE(Saturalia::ShouldSpreadCheer("The Bannered Mare", "WhiterunBanneredMare", 100.0, state, cfg));

	state.unwrappedDays = 3;
	REQUIRE(Saturalia::ShouldSpreadCheer("The Bannered Mare", "WhiterunBanneredMare", 100.0, state, cfg));
	REQUIRE_FALSE(Saturalia::ShouldSpreadCheer("Bleak Falls Barrow", "BleakFallsBarrow01", 100.0, state, cfg));

	state.lastCheerSec = 100.0;
	REQUIRE_FALSE(Saturalia::ShouldSpreadCheer("The Bannered Mare", "WhiterunBanneredMare", 110.0, state, cfg));
	REQUIRE(Saturalia::ShouldSpreadCheer("The Bannered Mare", "WhiterunBanneredMare", 160.0, state, cfg));
}

TEST_CASE("Generated Saturalia.esp passes binary TES5 ESL validation", "[assets]")
{
	const std::filesystem::path espPath = std::filesystem::path{ SATR_ASSETS_DIR } / "Saturalia.esp";
	REQUIRE(std::filesystem::exists(espPath));

	const auto res = Saturalia::ValidateEspFile(espPath);
	INFO(res.error);
	REQUIRE(res.ok);
	REQUIRE(res.isEsl);
	REQUIRE(res.formVersion == 44);
	REQUIRE(res.hedrVersion == Approx(1.70f));
	REQUIRE(res.masters.size() == 1);
	REQUIRE(res.masters[0] == "Skyrim.esm");
	REQUIRE(res.armoCount == 3);
	REQUIRE(res.bookCount == 3);
	REQUIRE(res.miscCount == 6);
	REQUIRE(res.cobjCount == 3);
	REQUIRE(res.recordCount == 15);
}
