// Form helpers: JIP GetFormFlag / SetFormFlag / GetFormMods / IsFormOverridden,
// JG EditorIDToFormID / GetEditorID.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		std::int32_t GetFormFlags(Static, RE::TESForm* a_form)
		{
			return a_form ? static_cast<std::int32_t>(a_form->GetFormFlags()) : 0;
		}

		// a_mask is one or more record flag bits; true when all of them are set.
		bool GetFormFlag(Static, RE::TESForm* a_form, std::int32_t a_mask)
		{
			const auto mask = static_cast<std::uint32_t>(a_mask);
			return a_form && mask && (a_form->formFlags & mask) == mask;
		}

		// Changes are runtime only; they are not saved. Re-apply them on game load.
		void SetFormFlag(Static, RE::TESForm* a_form, std::int32_t a_mask, bool a_set)
		{
			if (!a_form) {
				return;
			}
			const auto mask = static_cast<std::uint32_t>(a_mask);
			if (a_set) {
				a_form->formFlags |= mask;
			} else {
				a_form->formFlags &= ~mask;
			}
		}

		// Every plugin that defines or overrides the form, in load order. The last one wins.
		std::vector<std::string> GetFormMods(Static, RE::TESForm* a_form)
		{
			std::vector<std::string> out;
			if (!a_form || !a_form->sourceFiles.array) {
				return out;
			}
			for (const auto file : *a_form->sourceFiles.array) {
				if (file) {
					out.emplace_back(file->GetFilename());
				}
			}
			return out;
		}

		bool IsFormOverridden(Static, RE::TESForm* a_form)
		{
			return a_form && a_form->sourceFiles.array && a_form->sourceFiles.array->size() > 1;
		}

		// Fallout 4 discards most editor IDs at load; this works for the form types the engine
		// keeps them for (quests, globals, keywords, and a few others).
		RE::TESForm* EditorIDToForm(Static, std::string_view a_editorID)
		{
			return a_editorID.empty() ? nullptr : RE::TESForm::GetFormByEditorID(RE::BSFixedString(a_editorID));
		}

		std::string GetEditorID(Static, RE::TESForm* a_form)
		{
			if (!a_form) {
				return {};
			}
			const auto id = a_form->GetFormEditorID();
			return id ? std::string(id) : std::string{};
		}

		std::string GetFormTypeString(Static, RE::TESForm* a_form)
		{
			return a_form ? std::string(a_form->GetFormTypeString()) : std::string{};
		}
	}

	void RegisterForms(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormFlags", GetFormFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormFlag", GetFormFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetFormFlag", SetFormFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormMods", GetFormMods);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsFormOverridden", IsFormOverridden);
		a_vm.BindNativeMethod(SCRIPT_NAME, "EditorIDToForm", EditorIDToForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetEditorID", GetEditorID);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormTypeString", GetFormTypeString);
	}
}
