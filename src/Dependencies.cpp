#include "Dependencies.h"

#include <REX/W32/USER32.h>

namespace BigIron::Deps
{
	namespace
	{
		std::optional<REL::Version> g_pmmjip;  // set by CheckRequirements

		std::optional<REL::Version> Query()
		{
			if (const auto info = F4SE::GetPluginInfo(kPMMJIPName)) {
				return REL::Version::unpack(info->version);
			}
			return std::nullopt;
		}

		void Warn(const std::string& a_text)
		{
			REX::CRITICAL("{}", a_text);
			constexpr std::uint32_t kOK_IconWarning = 0x00000030;  // MB_OK | MB_ICONWARNING
			REX::W32::MessageBoxA(nullptr, a_text.c_str(), "Big Iron Script Extender", kOK_IconWarning);
		}
	}

	void CheckRequirements()
	{
		g_pmmjip = Query();
		if (!g_pmmjip) {
			Warn("Big Iron Script Extender requires PMM JIP F4SE (Data\\F4SE\\Plugins\\PMMJIP.dll), "
			     "which was not loaded.\n\nInstall or enable PMM JIP F4SE. Big Iron's own functions "
			     "still work, but mods built on Big Iron expect the PMM JIP functions too.");
			return;
		}
		if (*g_pmmjip < kPMMJIPMinVersion) {
			Warn(std::format("Big Iron Script Extender requires PMM JIP F4SE {} or newer; version {} is installed.",
				kPMMJIPMinVersion.string("."), g_pmmjip->string(".")));
			return;
		}
		REX::INFO("PMM JIP F4SE {} found", g_pmmjip->string("."));
	}

	bool PMMJIPLoaded()
	{
		return (g_pmmjip ? g_pmmjip : Query()).has_value();
	}

	REL::Version PMMJIPVersion()
	{
		const auto v = g_pmmjip ? g_pmmjip : Query();
		return v.value_or(REL::Version{ 0, 0, 0, 0 });
	}
}
