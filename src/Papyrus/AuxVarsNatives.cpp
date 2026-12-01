// Papyrus side of the auxiliary variable store (JIP AuxiliaryVariable* family).
// Owner None means a global variable. Names starting with '*' are not saved.
#include "AuxVars.h"
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		RE::TESFormID OwnerID(const RE::TESForm* a_owner) { return a_owner ? a_owner->GetFormID() : 0; }

		float AuxVarGetFloat(Static, RE::TESForm* a_owner, std::string_view a_name, std::int32_t a_index)
		{
			const auto v = AuxVars::Get(OwnerID(a_owner), a_name, a_index);
			return v && std::holds_alternative<float>(*v) ? std::get<float>(*v) : 0.0f;
		}

		RE::TESForm* AuxVarGetForm(Static, RE::TESForm* a_owner, std::string_view a_name, std::int32_t a_index)
		{
			const auto v = AuxVars::Get(OwnerID(a_owner), a_name, a_index);
			return v && std::holds_alternative<RE::TESFormID>(*v) ? RE::TESForm::GetFormByID(std::get<RE::TESFormID>(*v)) : nullptr;
		}

		std::string AuxVarGetString(Static, RE::TESForm* a_owner, std::string_view a_name, std::int32_t a_index)
		{
			const auto v = AuxVars::Get(OwnerID(a_owner), a_name, a_index);
			return v && std::holds_alternative<std::string>(*v) ? std::get<std::string>(*v) : std::string{};
		}

		bool AuxVarSetFloat(Static, RE::TESForm* a_owner, std::string_view a_name, float a_value, std::int32_t a_index)
		{
			return AuxVars::Store(OwnerID(a_owner), a_name, a_index, a_value);
		}

		bool AuxVarSetForm(Static, RE::TESForm* a_owner, std::string_view a_name, RE::TESForm* a_value, std::int32_t a_index)
		{
			return AuxVars::Store(OwnerID(a_owner), a_name, a_index, OwnerID(a_value));
		}

		bool AuxVarSetString(Static, RE::TESForm* a_owner, std::string_view a_name, std::string_view a_value, std::int32_t a_index)
		{
			return AuxVars::Store(OwnerID(a_owner), a_name, a_index, std::string(a_value));
		}

		// 0 none, 1 float, 2 form, 4 string (JIP codes).
		std::int32_t AuxVarGetType(Static, RE::TESForm* a_owner, std::string_view a_name, std::int32_t a_index)
		{
			return static_cast<std::int32_t>(AuxVars::GetType(OwnerID(a_owner), a_name, a_index));
		}

		std::int32_t AuxVarGetSize(Static, RE::TESForm* a_owner, std::string_view a_name)
		{
			return AuxVars::GetSize(OwnerID(a_owner), a_name);
		}

		std::int32_t AuxVarErase(Static, RE::TESForm* a_owner, std::string_view a_name, std::int32_t a_index)
		{
			return AuxVars::Erase(OwnerID(a_owner), a_name, a_index);
		}

		void AuxVarEraseAll(Static, RE::TESForm* a_owner)
		{
			AuxVars::EraseAll(OwnerID(a_owner));
		}

		std::vector<std::string> AuxVarGetNames(Static, RE::TESForm* a_owner)
		{
			auto names = AuxVars::GetNames(OwnerID(a_owner));
			if (names.size() > 128) {
				names.resize(128);
			}
			return names;
		}
	}

	void RegisterAuxVars(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarGetFloat", AuxVarGetFloat, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarGetForm", AuxVarGetForm, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarGetString", AuxVarGetString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarSetFloat", AuxVarSetFloat, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarSetForm", AuxVarSetForm, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarSetString", AuxVarSetString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarGetType", AuxVarGetType, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarGetSize", AuxVarGetSize, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarErase", AuxVarErase, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarEraseAll", AuxVarEraseAll, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AuxVarGetNames", AuxVarGetNames, true);
	}
}
