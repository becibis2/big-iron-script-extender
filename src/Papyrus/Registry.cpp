#include "Dependencies.h"
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		std::int32_t GetVersion(Static) { return API_VERSION; }

		std::string GetVersionString(Static)
		{
			const auto v = F4SE::GetPluginVersion();
			return std::format("{}.{}.{}", v.major(), v.minor(), v.patch());
		}

		// The required companion plugin, PMM JIP F4SE (PMMJIP.dll).
		bool IsPMMJIPLoaded(Static)
		{
			return Deps::PMMJIPLoaded();
		}

		std::string GetPMMJIPVersionString(Static)
		{
			if (!Deps::PMMJIPLoaded()) {
				return {};
			}
			const auto v = Deps::PMMJIPVersion();
			return std::format("{}.{}.{}", v.major(), v.minor(), v.patch());
		}
	}

	void RegisterInfo(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetVersion", GetVersion, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetVersionString", GetVersionString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsPMMJIPLoaded", IsPMMJIPLoaded, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPMMJIPVersionString", GetPMMJIPVersionString, true);
	}

	bool RegisterAll(VM* a_vm)
	{
		if (!a_vm) {
			return false;
		}
		RegisterInfo(*a_vm);
		RegisterMath(*a_vm);
		RegisterString(*a_vm);
		RegisterFile(*a_vm);
		RegisterForms(*a_vm);
		RegisterRefs(*a_vm);
		RegisterWeapons(*a_vm);
		RegisterUI(*a_vm);
		RegisterAuxVars(*a_vm);
		RegisterItems(*a_vm);
		RegisterData(*a_vm);
		RegisterCombat(*a_vm);
		RegisterRefMaps(*a_vm);
		RegisterMisc(*a_vm);
		RegisterRecords(*a_vm);
		REX::INFO("Registered Papyrus functions on script {}", SCRIPT_NAME);
		return true;
	}
}
