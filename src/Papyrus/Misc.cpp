// Forms by type, keywords, equip slots and reference data, ported from JIP LN
// (jip_fn_miscellaneous.h, jip_fn_utility.h, jip_fn_misc_ref.h) and JohnnyGuitar.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		constexpr float kRadToDeg = 57.29577951308232f;

		// ---- forms by type ---------------------------------------------------------------------
		// Form types are Fallout 4's ENUM_FORM_ID values (JIP uses New Vegas type codes); see the
		// table in BigIron.psc. Returns up to 128 forms starting at aiStart, optionally only those
		// whose defining plugin is asPlugin.
		std::vector<RE::TESForm*> GetLoadedTypeArray(Static, std::int32_t a_type, std::string_view a_plugin, std::int32_t a_start)
		{
			std::vector<RE::TESForm*> out;
			const auto                dh = RE::TESDataHandler::GetSingleton();
			if (!dh || a_type < 0 || a_type >= std::to_underlying(RE::ENUM_FORM_ID::kTotal)) {
				return out;
			}
			const RE::TESFile* file = nullptr;
			if (!a_plugin.empty()) {
				file = dh->LookupModByName(a_plugin);
				if (!file) {
					return out;
				}
			}
			std::int32_t skip = std::max(0, a_start);
			for (const auto form : dh->formArrays[a_type]) {
				if (!form || (file && form->GetFile(0) != file)) {
					continue;
				}
				if (skip > 0) {
					--skip;
					continue;
				}
				out.push_back(form);
				if (out.size() >= 128) {
					break;
				}
			}
			return out;
		}

		std::int32_t GetFormCountType(Static, std::int32_t a_type)
		{
			const auto dh = RE::TESDataHandler::GetSingleton();
			if (!dh || a_type < 0 || a_type >= std::to_underlying(RE::ENUM_FORM_ID::kTotal)) {
				return 0;
			}
			return static_cast<std::int32_t>(dh->formArrays[a_type].size());
		}

		std::int32_t GetFormTypeID(Static, RE::TESForm* a_form)
		{
			return a_form ? static_cast<std::int32_t>(std::to_underlying(a_form->GetFormType())) : -1;
		}

		// JIP GetRefType: the form type of a reference's base object.
		std::int32_t GetRefType(Static, RE::TESObjectREFR* a_ref)
		{
			const auto base = a_ref ? a_ref->GetObjectReference() : nullptr;
			return base ? static_cast<std::int32_t>(std::to_underlying(base->GetFormType())) : -1;
		}

		// ---- keywords ----------------------------------------------------------------------------
		// JIP AssignKeyword: add a keyword to a base form's keyword list. Runtime only.
		bool AssignKeyword(Static, RE::TESForm* a_form, RE::BGSKeyword* a_keyword)
		{
			const auto kf = a_form ? a_form->As<RE::BGSKeywordForm>() : nullptr;
			if (!kf || !a_keyword) {
				return false;
			}
			if (kf->HasKeyword(a_keyword)) {
				return true;
			}
			kf->AddKeyword(a_keyword);
			return kf->HasKeyword(a_keyword);
		}

		// The base form's own keywords (up to 128).
		std::vector<RE::TESForm*> GetFormKeywords(Static, RE::TESForm* a_form)
		{
			std::vector<RE::TESForm*> out;
			const auto                kf = a_form ? a_form->As<RE::BGSKeywordForm>() : nullptr;
			if (kf) {
				kf->ForEachKeyword([&](RE::BGSKeyword* a_kw) {
					out.push_back(a_kw);
					return out.size() < 128 ? RE::BSContainer::ForEachResult::kContinue : RE::BSContainer::ForEachResult::kStop;
				});
			}
			return out;
		}

		// ---- equip slots (JG SetEquipType; FO4 uses Equip Slot forms) --------------------------
		RE::TESForm* GetEquipSlot(Static, RE::TESForm* a_item)
		{
			const auto et = a_item ? a_item->As<RE::BGSEquipType>() : nullptr;
			return et ? et->GetEquipSlot(nullptr) : nullptr;
		}

		bool SetEquipSlot(Static, RE::TESForm* a_item, RE::TESForm* a_slot)
		{
			const auto et = a_item ? a_item->As<RE::BGSEquipType>() : nullptr;
			const auto slot = a_slot ? a_slot->As<RE::BGSEquipSlot>() : nullptr;
			if (!et || (a_slot && !slot)) {
				return false;
			}
			et->SetEquipSlot(slot);
			return true;
		}

		// ---- references --------------------------------------------------------------------------
		// JIP GetPosEx / GetAngleEx: all three components at once. Angles in degrees.
		std::vector<float> GetPosEx(Static, RE::TESObjectREFR* a_ref)
		{
			if (!a_ref) {
				return { 0.0f, 0.0f, 0.0f };
			}
			const auto& p = a_ref->data.location;
			return { p.x, p.y, p.z };
		}

		std::vector<float> GetAngleEx(Static, RE::TESObjectREFR* a_ref)
		{
			if (!a_ref) {
				return { 0.0f, 0.0f, 0.0f };
			}
			const auto& a = a_ref->data.angle;
			return { a.x * kRadToDeg, a.y * kRadToDeg, a.z * kRadToDeg };
		}

		// JIP GetTeleportDoor: the door a load door leads to, or None.
		RE::TESObjectREFR* GetTeleportDoor(Static, RE::TESObjectREFR* a_door)
		{
			if (!a_door || !a_door->extraList) {
				return nullptr;
			}
			const auto tele = a_door->extraList->GetByType<RE::ExtraTeleport>();
			if (!tele || !tele->teleportData) {
				return nullptr;
			}
			return tele->teleportData->linkedDoor.get().get();
		}

		// Where a load door puts the player: [x, y, z, rotZ (degrees)].
		std::vector<float> GetTeleportDoorDestination(Static, RE::TESObjectREFR* a_door)
		{
			if (a_door && a_door->extraList) {
				if (const auto tele = a_door->extraList->GetByType<RE::ExtraTeleport>(); tele && tele->teleportData) {
					const auto& d = *tele->teleportData;
					return { d.position.x, d.position.y, d.position.z, d.rotation.z * kRadToDeg };
				}
			}
			return {};
		}

	}

	void RegisterMisc(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLoadedTypeArray", GetLoadedTypeArray);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormCountType", GetFormCountType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormTypeID", GetFormTypeID);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetRefType", GetRefType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "AssignKeyword", AssignKeyword);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormKeywords", GetFormKeywords);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetEquipSlot", GetEquipSlot);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetEquipSlot", SetEquipSlot);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPosEx", GetPosEx);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAngleEx", GetAngleEx);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTeleportDoor", GetTeleportDoor);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTeleportDoorDestination", GetTeleportDoorDestination);
	}
}
