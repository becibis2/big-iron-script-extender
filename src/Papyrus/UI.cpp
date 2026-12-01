// UI helpers: JIP GetActiveMenuMode counterpart for FO4's named menus.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		// Names of every menu currently open (HUDMenu, PipboyMenu, ...).
		std::vector<std::string> GetOpenMenus(Static)
		{
			std::vector<std::string> out;
			const auto               ui = RE::UI::GetSingleton();
			if (!ui) {
				return out;
			}
			RE::BSAutoReadLock lock(RE::UI::GetMenuMapRWLock());
			for (const auto& [name, entry] : ui->menuMap) {
				if (entry.menu && ui->GetMenuOpen(name)) {
					out.emplace_back(name.c_str());
				}
			}
			return out;
		}

		std::int32_t GetOpenMenuCount(Static)
		{
			const auto ui = RE::UI::GetSingleton();
			return ui ? static_cast<std::int32_t>(ui->menuStack.size()) : 0;
		}
	}

	void RegisterUI(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetOpenMenus", GetOpenMenus);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetOpenMenuCount", GetOpenMenuCount);
	}
}
