// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Saturalia/Config.hpp"

namespace Saturalia::Runtime
{
	void Initialize(const Config& a_cfg);
	void OnDataLoaded();
	void OnPreLoadGame();
	void OnPostLoadGame();
	void OnNewGame();
	void OnRevert(SKSE::SerializationInterface* a_intfc);
	void OnSave(SKSE::SerializationInterface* a_intfc);
	void OnLoad(SKSE::SerializationInterface* a_intfc);
	void Shutdown();
}
