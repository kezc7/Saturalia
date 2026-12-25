// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin/FestivalRuntime.hpp"

#include "Saturalia/FestivalEngine.hpp"

namespace Saturalia::Runtime
{
	namespace
	{
		constexpr std::string_view kPluginName = "Saturalia.esp";
		constexpr std::uint32_t    kRecordFest = 0x46455354u;  // 'FEST'
		constexpr std::uint32_t    kRecordVersion = 1u;

		// Verified vanilla Skyrim.esm templates (never mutated!)
		constexpr std::array<RE::FormID, 3> kArmorTemplates = {
			0x000166FDu,  // Gold & Ruby Circlet -> Wreath of the Pear Tree (0x801)
			0x00015516u,  // Emperor's Robes -> Mantle of Old Saturalia (0x802)
			0x000877C9u   // Gold Diamond Ring -> Starlight Signet (0x803)
		};

		struct SavedPayload
		{
			std::uint32_t unwrappedDays{ 0 };
			std::uint8_t  snowfallActive{ 0 };
			std::uint8_t  pad[3]{};
			float         appliedSpeech{ 0.0f };
			float         appliedStamMult{ 0.0f };
			float         appliedMagMult{ 0.0f };
			float         appliedHealMult{ 0.0f };
			float         appliedCarryWeight{ 0.0f };
		};

		struct RuntimeState
		{
			Config                                config{};
			std::array<RE::TESBoundObject*, 12>   giftForms{};  // index 0..11 maps 0x801..0x80C
			RE::TESWeather*                       gentleSnowWeather{ nullptr };
			bool                                  pluginReady{ false };
			bool                                  sinksRegistered{ false };
			FestivalState                         festival{};
			float                                 appliedSpeech{ 0.0f };
			float                                 appliedStamMult{ 0.0f };
			float                                 appliedMagMult{ 0.0f };
			float                                 appliedHealMult{ 0.0f };
			float                                 appliedCarryWeight{ 0.0f };
			std::atomic<bool>                     pendingUnwrap{ false };
			std::atomic<bool>                     pendingToggleSnow{ false };
			std::atomic<bool>                     shuttingDown{ false };
			std::mutex                            tickMutex{};
			std::condition_variable               tickCv{};
			std::thread                           tickThread{};
			std::chrono::steady_clock::time_point startTime{ std::chrono::steady_clock::now() };
		};

		RuntimeState g_state{};

		[[nodiscard]] double NowSec() noexcept
		{
			return std::chrono::duration<double>(std::chrono::steady_clock::now() - g_state.startTime).count();
		}

		void WireTemplates()
		{
			auto* dh = RE::TESDataHandler::GetSingleton();
			if (!dh) {
				logger::warn("TESDataHandler unavailable.");
				return;
			}

			std::uint32_t wired = 0;

			// 1. Wire 3 playable festive ARMO relics (0x801..0x803)
			for (std::size_t i = 0; i < 3; ++i) {
				auto* dst = dh->LookupForm<RE::TESObjectARMO>(0x801u + static_cast<RE::FormID>(i), kPluginName);
				auto* src = dh->LookupForm<RE::TESObjectARMO>(kArmorTemplates[i], "Skyrim.esm");
				if (!dst || !src) {
					continue;
				}
				dst->armorAddons.clear();
				for (auto* arma : src->armorAddons) {
					if (arma) {
						dst->armorAddons.push_back(arma);
					}
				}
				static_cast<RE::TESBipedModelForm*>(dst)->CopyComponent(static_cast<RE::TESBipedModelForm*>(src));
				dst->bipedModelData.bipedObjectSlots = src->bipedModelData.bipedObjectSlots;
				dst->bipedModelData.armorType = RE::BIPED_MODEL::ArmorType::kClothing;
				dst->SetEquipSlot(src->GetEquipSlot());
				dst->pickupSound = src->pickupSound;
				dst->putdownSound = src->putdownSound;
				dst->race = src->race;
				if (src->keywords && src->numKeywords > 0) {
					for (std::uint32_t k = 0; k < src->numKeywords; ++k) {
						if (auto* kw = src->keywords[k]) {
							dst->AddKeyword(kw);
						}
					}
				}
				g_state.giftForms[i] = dst;
				++wired;
			}

			// 2. Wire 3 festive lore books (0x804..0x806)
			RE::TESObjectBOOK* bookTpl = nullptr;
			for (auto* candidate : dh->GetFormArray<RE::TESObjectBOOK>()) {
				if (candidate && candidate->IsBookTome()) {
					const char* m = candidate->GetModel();
					if (m && m[0] != '\0') {
						bookTpl = candidate;
						break;
					}
				}
			}
			if (bookTpl) {
				for (std::size_t i = 0; i < 3; ++i) {
					if (auto* book = dh->LookupForm<RE::TESObjectBOOK>(0x804u + static_cast<RE::FormID>(i), kPluginName)) {
						book->SetModel(bookTpl->GetModel());
						book->inventoryModel = bookTpl->inventoryModel;
						book->pickupSound = bookTpl->pickupSound;
						book->putdownSound = bookTpl->putdownSound;
						g_state.giftForms[3 + i] = book;
						++wired;
					}
				}
			}

			// 3. Wire 6 collectible MISC keepsakes (0x807..0x80C) using live Skyrim.esm clutter models
			std::vector<RE::TESObjectMISC*> miscTemplates;
			for (auto* candidate : dh->GetFormArray<RE::TESObjectMISC>()) {
				if (!candidate) {
					continue;
				}
				const char* m = candidate->GetModel();
				if (!m || m[0] == '\0') {
					continue;
				}
				const float w = candidate->weight;
				if (candidate->value > 5 && w > 0.05f && w < 4.0f) {
					miscTemplates.push_back(candidate);
					if (miscTemplates.size() >= 6) {
						break;
					}
				}
			}
			for (std::size_t i = 0; i < 6; ++i) {
				if (auto* misc = dh->LookupForm<RE::TESObjectMISC>(0x807u + static_cast<RE::FormID>(i), kPluginName)) {
					if (!miscTemplates.empty()) {
						auto* tpl = miscTemplates[i % miscTemplates.size()];
						misc->SetModel(tpl->GetModel());
						misc->pickupSound = tpl->pickupSound;
						misc->putdownSound = tpl->putdownSound;
					}
					g_state.giftForms[6 + i] = misc;
					++wired;
				}
			}

			// 4. Find the calmest gentle snow weather dynamically (zero hardcoded FormIDs)
			int bestScore = -1;
			for (auto* w : dh->GetFormArray<RE::TESWeather>()) {
				if (!w) {
					continue;
				}
				const bool isSnow = w->data.flags.any(RE::TESWeather::WeatherDataFlag::kSnow);
				const bool isRain = w->data.flags.any(RE::TESWeather::WeatherDataFlag::kRainy);
				const int  score = ScoreSnowWeather(isSnow, isRain, static_cast<std::uint8_t>(w->data.windSpeed));
				if (score > bestScore) {
					bestScore = score;
					g_state.gentleSnowWeather = w;
				}
			}

			g_state.pluginReady = (wired == 12);
			logger::info(
				"Saturalia v1.0.0 ready ({}/12 gifts wired, gentleSnowWeather={:#010x}).",
				wired,
				g_state.gentleSnowWeather ? g_state.gentleSnowWeather->GetFormID() : 0u);
		}

		void ApplyDelta(RE::ActorValueOwner* a_avo, RE::ActorValue a_av, float a_target, float& a_applied)
		{
			const float delta = ComputeDelta(a_target, a_applied);
			if (delta != 0.0f) {
				a_avo->ModActorValue(a_av, delta);
				a_applied = a_target;
			}
		}

		void ReconcileBlessing(RE::PlayerCharacter* a_player)
		{
			auto* avo = a_player ? a_player->AsActorValueOwner() : nullptr;
			if (!avo) {
				return;
			}
			const auto mods = ComputeFestivalModifiers(g_state.festival, g_state.config);
			ApplyDelta(avo, RE::ActorValue::kSpeech, mods.speechBonus, g_state.appliedSpeech);
			ApplyDelta(avo, RE::ActorValue::kStaminaRateMult, mods.staminaRateMult, g_state.appliedStamMult);
			ApplyDelta(avo, RE::ActorValue::kMagickaRateMult, mods.magickaRateMult, g_state.appliedMagMult);
			ApplyDelta(avo, RE::ActorValue::kHealRateMult, mods.healRateMult, g_state.appliedHealMult);
			ApplyDelta(avo, RE::ActorValue::kCarryWeight, mods.carryWeightBonus, g_state.appliedCarryWeight);
		}

		void MaybeShowSeasonalGreeting()
		{
			if (!g_state.config.enableGreeting || g_state.festival.greetedThisSession) {
				return;
			}
			g_state.festival.greetedThisSession = true;

			std::uint32_t gMonth = 0;
			std::uint32_t gDay = 1;
			if (const auto* cal = RE::Calendar::GetSingleton()) {
				gMonth = cal->GetMonth();
				gDay = static_cast<std::uint32_t>(std::max(1.0f, cal->GetDay()));
			}
			const std::time_t nowT = std::time(nullptr);
			std::tm           localTm{};
			::localtime_s(&localTm, &nowT);

			if (IsSaturaliaSeason(gMonth, gDay, localTm.tm_mon + 1, localTm.tm_mday)) {
				RE::DebugNotification("Happy Saturalia! Press Shift+F10 to unwrap your Twelve Gifts.");
			}
		}

		void TickOnMainThread()
		{
			if (!g_state.config.enabled) {
				return;
			}
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player) {
				return;
			}

			if (g_state.pendingToggleSnow.exchange(false) && g_state.config.enableSnowToggle) {
				if (auto* sky = RE::Sky::GetSingleton()) {
					if (!g_state.festival.snowfallActive && g_state.gentleSnowWeather) {
						sky->SetWeather(g_state.gentleSnowWeather, true, true);
						g_state.festival.snowfallActive = true;
						RE::DebugNotification("A gentle Saturalia snowfall settles over Skyrim.");
					} else {
						sky->ResetWeather();
						g_state.festival.snowfallActive = false;
						RE::DebugNotification("The Saturalia snowfall fades, returning Skyrim to its natural sky.");
					}
				}
			}

			if (g_state.pendingUnwrap.exchange(false)) {
				const auto res = UnwrapNextGift(g_state.festival, g_state.config);
				if (res.granted && res.localFormId >= 0x801u && res.localFormId <= 0x80Cu) {
					const auto idx = static_cast<std::size_t>(res.localFormId - 0x801u);
					if (g_state.giftForms[idx]) {
						player->AddObjectToContainer(g_state.giftForms[idx], nullptr, 1, nullptr);
					}
				}
				if (!res.notification.empty()) {
					RE::DebugNotification(res.notification.c_str());
				}
			}

			auto* ui = RE::UI::GetSingleton();
			if (!ui || ui->GameIsPaused()) {
				return;
			}

			MaybeShowSeasonalGreeting();
			ReconcileBlessing(player);

			// Hearth Cheer goodwill aura in friendly inns/halls
			if (auto* cell = player->GetParentCell(); cell && cell->IsInteriorCell()) {
				const double now = NowSec();
				const char*  cn = cell->GetFullName();
				const char*  ce = cell->GetFormEditorID();
				if (ShouldSpreadCheer(cn ? cn : "", ce ? ce : "", now, g_state.festival, g_state.config)) {
					g_state.festival.lastCheerSec = now;
					std::uint32_t cheered = 0;
					if (auto* lists = RE::ProcessLists::GetSingleton()) {
						const auto origin = player->GetPosition();
						for (const auto& h : lists->highActorHandles) {
							auto actor = h.get();
							if (!actor || actor.get() == player || actor->IsDead(true) || actor->IsHostileToActor(player)) {
								continue;
							}
							if (origin.GetDistance(actor->GetPosition()) > g_state.config.cheerRadius) {
								continue;
							}
							if (auto* avo = actor->AsActorValueOwner()) {
								avo->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kHealth, g_state.config.cheerHealAmount);
								avo->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kStamina, g_state.config.cheerHealAmount);
								++cheered;
							}
						}
					}
					if (cheered > 0) {
						RE::DebugNotification("The Spirit of Saturalia warms the hearts gathered around the hearth.");
					}
				}
			}
		}

		class InputSink final : public RE::BSTEventSink<RE::InputEvent*>
		{
		public:
			static InputSink* GetSingleton()
			{
				static InputSink instance;
				return &instance;
			}

			RE::BSEventNotifyControl ProcessEvent(
				RE::InputEvent* const* a_event,
				RE::BSTEventSource<RE::InputEvent*>*) override
			{
				if (!a_event || !*a_event || !g_state.config.enabled) {
					return RE::BSEventNotifyControl::kContinue;
				}
				bool shiftHeld = false;
				bool ctrlHeld = false;
				bool keyDown = false;
				for (auto* ev = *a_event; ev; ev = ev->next) {
					if (ev->device != RE::INPUT_DEVICE::kKeyboard) {
						continue;
					}
					auto* btn = ev->AsButtonEvent();
					if (!btn) {
						continue;
					}
					const auto code = btn->GetIDCode();
					if ((code == 0x2Au || code == 0x36u) && btn->IsPressed()) {
						shiftHeld = true;
					}
					if ((code == 0x1Du || code == 0x9Du) && btn->IsPressed()) {
						ctrlHeld = true;
					}
					if (code == g_state.config.unwrapHotkeyScanCode && btn->IsDown()) {
						keyDown = true;
					}
				}
				if (keyDown && (!g_state.config.hotkeyRequireShift || shiftHeld)) {
					if (ctrlHeld) {
						g_state.pendingToggleSnow.store(true);
					} else {
						g_state.pendingUnwrap.store(true);
					}
					g_state.tickCv.notify_all();
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		void StartTickThread()
		{
			if (g_state.tickThread.joinable()) {
				return;
			}
			g_state.shuttingDown.store(false);
			g_state.tickThread = std::thread([]() {
				while (!g_state.shuttingDown.load()) {
					{
						std::unique_lock<std::mutex> lock(g_state.tickMutex);
						g_state.tickCv.wait_for(lock, std::chrono::milliseconds(500), []() {
							return g_state.shuttingDown.load() || g_state.pendingUnwrap.load() || g_state.pendingToggleSnow.load();
						});
					}
					if (g_state.shuttingDown.load()) {
						break;
					}
					if (auto* tasks = SKSE::GetTaskInterface()) {
						tasks->AddTask([]() {
							TickOnMainThread();
						});
					}
				}
			});
		}
	}

	void Initialize(const Config& a_cfg)
	{
		g_state.config = a_cfg;
		g_state.startTime = std::chrono::steady_clock::now();
	}

	void OnDataLoaded()
	{
		WireTemplates();
		if (!g_state.sinksRegistered) {
			if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
				input->AddEventSink(InputSink::GetSingleton());
			}
			g_state.sinksRegistered = true;
		}
		StartTickThread();
	}

	void OnPreLoadGame()
	{
		g_state.festival.greetedThisSession = false;
	}

	void OnPostLoadGame()
	{
	}

	void OnNewGame()
	{
		g_state.festival = FestivalState{};
		g_state.appliedSpeech = 0.0f;
		g_state.appliedStamMult = 0.0f;
		g_state.appliedMagMult = 0.0f;
		g_state.appliedHealMult = 0.0f;
		g_state.appliedCarryWeight = 0.0f;
	}

	void OnRevert(SKSE::SerializationInterface*)
	{
		OnNewGame();
	}

	void OnSave(SKSE::SerializationInterface* a_intfc)
	{
		if (!a_intfc) {
			return;
		}
		if (!a_intfc->OpenRecord(kRecordFest, kRecordVersion)) {
			logger::warn("Failed to open SKSE co-save record 'FEST'.");
			return;
		}
		SavedPayload p{
			.unwrappedDays = g_state.festival.unwrappedDays,
			.snowfallActive = g_state.festival.snowfallActive ? 1u : 0u,
			.appliedSpeech = g_state.appliedSpeech,
			.appliedStamMult = g_state.appliedStamMult,
			.appliedMagMult = g_state.appliedMagMult,
			.appliedHealMult = g_state.appliedHealMult,
			.appliedCarryWeight = g_state.appliedCarryWeight
		};
		a_intfc->WriteRecordData(&p, sizeof(p));
	}

	void OnLoad(SKSE::SerializationInterface* a_intfc)
	{
		if (!a_intfc) {
			return;
		}
		std::uint32_t type = 0;
		std::uint32_t version = 0;
		std::uint32_t length = 0;
		while (a_intfc->GetNextRecordInfo(type, version, length)) {
			if (type == kRecordFest && version == kRecordVersion && length == sizeof(SavedPayload)) {
				SavedPayload p{};
				if (a_intfc->ReadRecordData(&p, sizeof(p)) == sizeof(p)) {
					g_state.festival.unwrappedDays = std::min(p.unwrappedDays, kTotalDays);
					g_state.festival.snowfallActive = (p.snowfallActive != 0);
					g_state.appliedSpeech = p.appliedSpeech;
					g_state.appliedStamMult = p.appliedStamMult;
					g_state.appliedMagMult = p.appliedMagMult;
					g_state.appliedHealMult = p.appliedHealMult;
					g_state.appliedCarryWeight = p.appliedCarryWeight;
				}
			}
		}
	}

	void Shutdown()
	{
		g_state.shuttingDown.store(true);
		g_state.tickCv.notify_all();
		if (g_state.tickThread.joinable()) {
			g_state.tickThread.join();
		}
	}
}
