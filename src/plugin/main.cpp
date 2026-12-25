// SPDX-License-Identifier: GPL-3.0-or-later
#include "Saturalia/Config.hpp"
#include "plugin/FestivalRuntime.hpp"

#include <Windows.h>

namespace
{
	Saturalia::Config g_config{};

	void ConfigAnchor() noexcept {}

	[[nodiscard]] spdlog::level::level_enum MapLogLevel(std::uint32_t a_level) noexcept
	{
		switch (a_level) {
		case 0:
			return spdlog::level::trace;
		case 1:
			return spdlog::level::debug;
		case 2:
			return spdlog::level::info;
		case 3:
			return spdlog::level::warn;
		case 4:
			return spdlog::level::err;
		default:
			return spdlog::level::info;
		}
	}

	void InitializeLog()
	{
		auto path = SKSE::log::log_directory();
		if (!path) {
			SKSE::stl::report_and_fail("Saturalia: Failed to resolve SKSE log directory."sv);
		}
		*path /= "Saturalia.log"sv;

		auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(path->string(), 1024u * 1024u, 2u, true);
		auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);

		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v"s);
		logger::info("Saturalia v1.0.0 (GPL-3.0-or-later) — The Twelve Gifts of Saturalia (Part 12 Finale)");
	}

	std::filesystem::path ResolveConfigPath()
	{
		HMODULE mod = nullptr;
		if (::GetModuleHandleExW(
				GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCWSTR>(&ConfigAnchor),
				&mod) &&
			mod != nullptr) {
			std::array<wchar_t, MAX_PATH> dllPath{};
			const DWORD                   len = ::GetModuleFileNameW(mod, dllPath.data(), static_cast<DWORD>(dllPath.size()));
			if (len > 0 && len < dllPath.size()) {
				return std::filesystem::path{ dllPath.data(), dllPath.data() + len }.parent_path() / L"Saturalia.ini";
			}
		}
		return std::filesystem::path{ L"Data\\SKSE\\Plugins\\Saturalia.ini" };
	}

	void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
	{
		if (!a_msg) {
			return;
		}
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			Saturalia::Runtime::OnDataLoaded();
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
			Saturalia::Runtime::OnPreLoadGame();
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			Saturalia::Runtime::OnPostLoadGame();
			break;
		case SKSE::MessagingInterface::kNewGame:
			Saturalia::Runtime::OnNewGame();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	if (!a_skse || a_skse->IsEditor()) {
		return false;
	}

	SKSE::Init(a_skse);
	InitializeLog();

	const auto runtime = a_skse->RuntimeVersion();
	logger::info(
		"Loaded on Skyrim runtime {}.{}.{}.{} ({}).",
		runtime.major(),
		runtime.minor(),
		runtime.patch(),
		runtime.build(),
		REL::Module::IsVR() ? "VR" : (REL::Module::IsAE() ? "AE" : "SE"));

	const auto configPath = ResolveConfigPath();
	if (std::filesystem::exists(configPath)) {
		g_config = Saturalia::LoadConfigFile(configPath);
		logger::info("Loaded configuration from {}", configPath.string());
	} else {
		g_config = Saturalia::Config{};
		logger::info("Configuration file not found at {}; using defaults.", configPath.string());
	}

	spdlog::set_level(MapLogLevel(g_config.logLevel));
	spdlog::flush_on(spdlog::level::warn);

	Saturalia::Runtime::Initialize(g_config);

	if (const auto* ser = SKSE::GetSerializationInterface()) {
		ser->SetUniqueID(0x53415452u);  // 'SATR'
		ser->SetRevertCallback(Saturalia::Runtime::OnRevert);
		ser->SetSaveCallback(Saturalia::Runtime::OnSave);
		ser->SetLoadCallback(Saturalia::Runtime::OnLoad);
	}

	if (const auto* messaging = SKSE::GetMessagingInterface()) {
		if (!messaging->RegisterListener("SKSE", MessageHandler)) {
			logger::error("Failed to register SKSE messaging listener.");
			return false;
		}
	}

	return true;
}
