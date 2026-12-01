// Items, leveled lists and base containers, ported from JIP LN
// (functions_ln/ln_fn_leveled_list.h, functions_jip/jip_fn_inventory.h, jip_fn_misc_ref.h).
//
// Edits to base records are runtime only: re-apply them on game load.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		// ---- leveled lists ------------------------------------------------------------------
		// JIP's GetLvlList: the TESLeveledList component of LVLI / LVLN forms.
		RE::TESLeveledList* LvlList(RE::TESForm* a_form)
		{
			return a_form ? a_form->As<RE::TESLeveledList>() : nullptr;
		}

		// JIP indexes the whole list. In FO4 that is the record's own entries followed by the
		// ones added at runtime with LeveledItem.AddForm.
		std::int32_t Count(const RE::TESLeveledList* a_list)
		{
			return a_list->baseListCount + a_list->scriptListCount;
		}

		RE::LEVELED_OBJECT* Nth(RE::TESLeveledList* a_list, std::int32_t a_index)
		{
			if (!a_list || a_index < 0) {
				return nullptr;
			}
			if (a_index < a_list->baseListCount) {
				return a_list->leveledLists ? &a_list->leveledLists[a_index] : nullptr;
			}
			a_index -= a_list->baseListCount;
			if (a_index < a_list->scriptListCount && a_list->scriptAddedLists) {
				return a_list->scriptAddedLists[a_index];
			}
			return nullptr;
		}

		std::int32_t GetNumLevItems(Static, RE::TESForm* a_list)
		{
			const auto list = LvlList(a_list);
			return list ? Count(list) : 0;
		}

		RE::TESForm* GetNthLevItem(Static, RE::TESForm* a_list, std::int32_t a_index)
		{
			const auto e = Nth(LvlList(a_list), a_index);
			return e ? e->form : nullptr;
		}

		std::int32_t GetNthLevItemCount(Static, RE::TESForm* a_list, std::int32_t a_index)
		{
			const auto e = Nth(LvlList(a_list), a_index);
			return e ? e->count : 0;
		}

		std::int32_t GetNthLevItemLevel(Static, RE::TESForm* a_list, std::int32_t a_index)
		{
			const auto e = Nth(LvlList(a_list), a_index);
			return e ? e->level : 0;
		}

		bool SetNthLevItemCount(Static, RE::TESForm* a_list, std::int32_t a_index, std::int32_t a_count)
		{
			const auto e = Nth(LvlList(a_list), a_index);
			if (!e || a_count < 1 || a_count > 0xFFFF) {
				return false;
			}
			e->count = static_cast<std::uint16_t>(a_count);
			return true;
		}

		bool SetNthLevItemLevel(Static, RE::TESForm* a_list, std::int32_t a_index, std::int32_t a_level)
		{
			const auto e = Nth(LvlList(a_list), a_index);
			if (!e || a_level < 0 || a_level > 0xFFFF) {
				return false;
			}
			e->level = static_cast<std::uint16_t>(a_level);
			return true;
		}

		// As JIP's TESLeveledList::GetItemIndexByForm / ByLevel: first exact match, else -1.
		std::int32_t GetLevItemIndexByForm(Static, RE::TESForm* a_list, RE::TESForm* a_form)
		{
			const auto list = LvlList(a_list);
			for (std::int32_t i = 0; list && i < Count(list); ++i) {
				if (const auto e = Nth(list, i); e && e->form == a_form) {
					return i;
				}
			}
			return -1;
		}

		std::int32_t GetLevItemIndexByLevel(Static, RE::TESForm* a_list, std::int32_t a_level)
		{
			const auto list = LvlList(a_list);
			for (std::int32_t i = 0; list && i < Count(list); ++i) {
				if (const auto e = Nth(list, i); e && e->level == a_level) {
					return i;
				}
			}
			return -1;
		}

		bool HasFormDeep(RE::TESLeveledList* a_list, const RE::TESForm* a_form, std::vector<const RE::TESForm*>& a_seen)
		{
			for (std::int32_t i = 0; i < Count(a_list); ++i) {
				const auto e = Nth(a_list, i);
				if (!e || !e->form) {
					continue;
				}
				if (e->form == a_form) {
					return true;
				}
				// Recurse into nested lists once each (JIP's tmpFormLst guards against cycles).
				if (const auto sub = LvlList(e->form); sub && std::ranges::find(a_seen, e->form) == a_seen.end()) {
					a_seen.push_back(e->form);
					if (HasFormDeep(sub, a_form, a_seen)) {
						return true;
					}
				}
			}
			return false;
		}

		bool LeveledListHasFormDeep(Static, RE::TESForm* a_list, RE::TESForm* a_form)
		{
			const auto list = LvlList(a_list);
			if (!list || !a_form) {
				return false;
			}
			std::vector<const RE::TESForm*> seen{ a_list };
			return HasFormDeep(list, a_form, seen);
		}

		std::int32_t GetChanceNone(Static, RE::TESForm* a_list)
		{
			const auto list = LvlList(a_list);
			return list ? list->chanceNone : 0;
		}

		// JIP ignores values above 100.
		bool SetChanceNone(Static, RE::TESForm* a_list, std::int32_t a_chance)
		{
			const auto list = LvlList(a_list);
			if (!list || a_chance < 0 || a_chance > 100) {
				return false;
			}
			list->chanceNone = static_cast<std::uint8_t>(a_chance);
			return true;
		}

		RE::TESForm* GetChanceNoneGlobal(Static, RE::TESForm* a_list)
		{
			const auto list = LvlList(a_list);
			return list ? list->chanceGlobal : nullptr;
		}

		// 1 calculate from all levels, 2 calculate for each item in count, 4 use all.
		std::int32_t GetLeveledListFlags(Static, RE::TESForm* a_list)
		{
			const auto list = LvlList(a_list);
			return list ? static_cast<std::int32_t>(list->llFlags.underlying()) : 0;
		}

		void SetLeveledListFlags(Static, RE::TESForm* a_list, std::int32_t a_flags)
		{
			if (const auto list = LvlList(a_list)) {
				list->llFlags = static_cast<RE::TESLeveledList::Flag>(a_flags & 0xFF);
			}
		}

		// ---- base containers (CONT, NPC_) ---------------------------------------------------
		RE::TESContainer* Container(RE::TESForm* a_base)
		{
			if (!a_base) {
				return nullptr;
			}
			// A reference means its base object, as JIP's `thisObj->baseForm`.
			if (const auto ref = a_base->As<RE::TESObjectREFR>()) {
				a_base = ref->GetObjectReference();
			}
			return a_base ? a_base->As<RE::TESContainer>() : nullptr;
		}

		std::int32_t BaseGetItemCount(Static, RE::TESForm* a_item, RE::TESForm* a_base)
		{
			const auto cont = Container(a_base);
			if (!cont || !a_item) {
				return 0;
			}
			std::int32_t count = 0;
			cont->ForEachContainerObject([&](RE::ContainerObject& a_obj) {
				if (a_obj.obj == a_item) {
					count += a_obj.count;
				}
				return true;
			});
			return count;
		}

		bool BaseAddItem(Static, RE::TESForm* a_item, std::int32_t a_count, RE::TESForm* a_base)
		{
			const auto cont = Container(a_base);
			const auto obj = a_item ? a_item->As<RE::TESBoundObject>() : nullptr;
			if (!cont || !obj || a_count < 1) {
				return false;
			}
			return cont->AddObject(obj, a_count, nullptr);
		}

		// As JIP: subtracts, and drops the entry when the count falls below 1.
		bool BaseRemoveItem(Static, RE::TESForm* a_item, std::int32_t a_count, RE::TESForm* a_base)
		{
			const auto cont = Container(a_base);
			if (!cont || !a_item || a_count < 1) {
				return false;
			}
			for (std::uint32_t i = 0; i < cont->numContainerObjects; ++i) {
				const auto entry = cont->containerObjects[i];
				if (!entry || entry->obj != a_item) {
					continue;
				}
				entry->count -= a_count;
				if (entry->count < 1) {
					std::vector<RE::ContainerObject*> keep;
					keep.reserve(cont->numContainerObjects - 1);
					for (std::uint32_t j = 0; j < cont->numContainerObjects; ++j) {
						if (j != i) {
							keep.push_back(cont->containerObjects[j]);
						}
					}
					cont->CopyObjectList(keep);
					delete entry;
				}
				return true;
			}
			return false;
		}

		// Distinct items in a base container (JIP returns a form->count map; use
		// BaseGetItemCount for the counts).
		std::vector<RE::TESForm*> GetBaseItems(Static, RE::TESForm* a_base)
		{
			std::vector<RE::TESForm*> out;
			if (const auto cont = Container(a_base)) {
				cont->ForEachContainerObject([&](RE::ContainerObject& a_obj) {
					if (a_obj.obj && std::ranges::find(out, a_obj.obj) == out.end()) {
						out.push_back(a_obj.obj);
					}
					return out.size() < 128;
				});
			}
			return out;
		}

		// ---- sounds ---------------------------------------------------------------------------
		RE::BGSPickupPutdownSounds* PickupSounds(RE::TESForm* a_form)
		{
			return a_form ? a_form->As<RE::BGSPickupPutdownSounds>() : nullptr;
		}

		RE::TESForm* GetPickupSound(Static, RE::TESForm* a_form)
		{
			const auto s = PickupSounds(a_form);
			return s ? s->pickupSound : nullptr;
		}

		RE::TESForm* GetPutdownSound(Static, RE::TESForm* a_form)
		{
			const auto s = PickupSounds(a_form);
			return s ? s->putdownSound : nullptr;
		}

		RE::BGSSoundDescriptorForm* AsSound(RE::TESForm* a_sound)
		{
			return a_sound ? a_sound->As<RE::BGSSoundDescriptorForm>() : nullptr;
		}

		// akSound None clears the sound.
		bool SetPickupSound(Static, RE::TESForm* a_form, RE::TESForm* a_sound)
		{
			const auto s = PickupSounds(a_form);
			if (!s || (a_sound && !AsSound(a_sound))) {
				return false;
			}
			s->pickupSound = AsSound(a_sound);
			return true;
		}

		bool SetPutdownSound(Static, RE::TESForm* a_form, RE::TESForm* a_sound)
		{
			const auto s = PickupSounds(a_form);
			if (!s || (a_sound && !AsSound(a_sound))) {
				return false;
			}
			s->putdownSound = AsSound(a_sound);
			return true;
		}

		RE::TESObjectCONT* Cont(RE::TESForm* a_form)
		{
			if (a_form) {
				if (const auto ref = a_form->As<RE::TESObjectREFR>()) {
					a_form = ref->GetObjectReference();
				}
			}
			return a_form ? a_form->As<RE::TESObjectCONT>() : nullptr;
		}

		RE::TESForm* GetContainerOpenSound(Static, RE::TESForm* a_cont)
		{
			const auto c = Cont(a_cont);
			return c ? c->openSound : nullptr;
		}

		RE::TESForm* GetContainerCloseSound(Static, RE::TESForm* a_cont)
		{
			const auto c = Cont(a_cont);
			return c ? c->closeSound : nullptr;
		}

		bool SetContainerOpenSound(Static, RE::TESForm* a_cont, RE::TESForm* a_sound)
		{
			const auto c = Cont(a_cont);
			if (!c || (a_sound && !AsSound(a_sound))) {
				return false;
			}
			c->openSound = AsSound(a_sound);
			return true;
		}

		bool SetContainerCloseSound(Static, RE::TESForm* a_cont, RE::TESForm* a_sound)
		{
			const auto c = Cont(a_cont);
			if (!c || (a_sound && !AsSound(a_sound))) {
				return false;
			}
			c->closeSound = AsSound(a_sound);
			return true;
		}

		// CONT DATA flag 0x02 = respawns.
		constexpr std::int8_t kContRespawns = 0x02;

		bool GetContainerRespawns(Static, RE::TESForm* a_cont)
		{
			const auto c = Cont(a_cont);
			return c && (c->data.contFlags & kContRespawns);
		}

		void SetContainerRespawns(Static, RE::TESForm* a_cont, bool a_respawns)
		{
			if (const auto c = Cont(a_cont)) {
				c->data.contFlags = static_cast<std::int8_t>(a_respawns ? (c->data.contFlags | kContRespawns) : (c->data.contFlags & ~kContRespawns));
			}
		}

		// ---- item / object queries ------------------------------------------------------------
		// JIP's kInventoryType table, for FO4's carryable form types.
		bool GetIsItem(Static, RE::TESForm* a_form)
		{
			if (!a_form) {
				return false;
			}
			if (const auto ref = a_form->As<RE::TESObjectREFR>()) {
				a_form = ref->GetObjectReference();
				if (!a_form) {
					return false;
				}
			}
			using F = RE::ENUM_FORM_ID;
			switch (a_form->GetFormType()) {
			case F::kWEAP:
			case F::kARMO:
			case F::kAMMO:
			case F::kALCH:
			case F::kBOOK:
			case F::kMISC:
			case F::kKEYM:
			case F::kNOTE:
			case F::kINGR:
			case F::kCMPO:
				return true;
			default:
				return false;
			}
		}

		bool IsArmorAddon(Static, RE::TESForm* a_form)
		{
			return a_form && a_form->GetFormType() == RE::ENUM_FORM_ID::kARMA;
		}

		// JIP GetObjectDimensions: size along an axis ("X", "Y" or "Z") from the object bounds,
		// times the reference's scale when a reference is given.
		float GetObjectDimensions(Static, RE::TESForm* a_form, std::string_view a_axis)
		{
			if (!a_form || a_axis.empty()) {
				return 0.0f;
			}
			const int axis = std::toupper(static_cast<unsigned char>(a_axis.front())) - 'X';
			if (axis < 0 || axis > 2) {
				return 0.0f;
			}
			float scale = 1.0f;
			RE::TESForm* base = a_form;
			if (const auto ref = a_form->As<RE::TESObjectREFR>()) {
				scale = ref->refScale / 100.0f;  // refScale is stored as percent
				base = ref->GetObjectReference();
			}
			const auto bound = base ? base->As<RE::TESBoundObject>() : nullptr;
			if (!bound) {
				return 0.0f;
			}
			const auto& b = bound->boundData;
			const std::int16_t mins[3] = { b.boundMin.x, b.boundMin.y, b.boundMin.z };
			const std::int16_t maxs[3] = { b.boundMax.x, b.boundMax.y, b.boundMax.z };
			return std::fabs(static_cast<float>(maxs[axis] - mins[axis]) * scale);
		}
	}

	void RegisterItems(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNumLevItems", GetNumLevItems);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthLevItem", GetNthLevItem);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthLevItemCount", GetNthLevItemCount);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNthLevItemLevel", GetNthLevItemLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthLevItemCount", SetNthLevItemCount);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNthLevItemLevel", SetNthLevItemLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLevItemIndexByForm", GetLevItemIndexByForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLevItemIndexByLevel", GetLevItemIndexByLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "LeveledListHasFormDeep", LeveledListHasFormDeep);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetChanceNone", GetChanceNone);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetChanceNone", SetChanceNone);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetChanceNoneGlobal", GetChanceNoneGlobal);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLeveledListFlags", GetLeveledListFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetLeveledListFlags", SetLeveledListFlags);

		a_vm.BindNativeMethod(SCRIPT_NAME, "BaseGetItemCount", BaseGetItemCount);
		a_vm.BindNativeMethod(SCRIPT_NAME, "BaseAddItem", BaseAddItem);
		a_vm.BindNativeMethod(SCRIPT_NAME, "BaseRemoveItem", BaseRemoveItem);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBaseItems", GetBaseItems);

		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPickupSound", GetPickupSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPutdownSound", GetPutdownSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetPickupSound", SetPickupSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetPutdownSound", SetPutdownSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetContainerOpenSound", GetContainerOpenSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetContainerCloseSound", GetContainerCloseSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetContainerOpenSound", SetContainerOpenSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetContainerCloseSound", SetContainerCloseSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetContainerRespawns", GetContainerRespawns);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetContainerRespawns", SetContainerRespawns);

		a_vm.BindNativeMethod(SCRIPT_NAME, "GetIsItem", GetIsItem);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsArmorAddon", IsArmorAddon);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetObjectDimensions", GetObjectDimensions);
	}
}
