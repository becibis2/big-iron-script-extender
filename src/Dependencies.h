#pragma once

// Big Iron requires PMM JIP F4SE (PMMJIP.dll), its companion plugin for the JIP LN areas Big
// Iron does not implement. The two share Big Iron's aux-variable store through
// include/BigIronAPI.h.
namespace BigIron::Deps
{
	inline constexpr auto          kPMMJIPName = "PMMJIP"sv;
	inline constexpr REL::Version  kPMMJIPMinVersion{ 0, 1, 0, 0 };

	// Call on F4SE kPostLoad, when every plugin is loaded. Logs, and warns the player with a
	// message box if PMM JIP is missing or too old. Big Iron keeps running either way so that
	// scripts calling it don't break.
	void CheckRequirements();

	[[nodiscard]] bool         PMMJIPLoaded();
	[[nodiscard]] REL::Version PMMJIPVersion();  // 0.0.0 when not loaded
}
