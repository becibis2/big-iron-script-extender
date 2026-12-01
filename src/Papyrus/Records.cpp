// Record flags and data: ingestibles, books, destruction data, factions, races, magic
// effects, reference flags and extra data, life state, plus BMP/DDS file readers.
// Ported from JIP LN (jip_fn_inventory.h, jip_fn_destruction_data.h, jip_fn_misc_ref.h) and
// JohnnyGuitar (fn_form.cpp, fn_file.cpp). Base-record edits are runtime only.
#include "Paths.h"
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		template <class T>
		T* Cast(RE::TESForm* a_form)
		{
			return a_form ? a_form->As<T>() : nullptr;
		}

		template <class I>
		bool TestBit(I a_flags, std::int32_t a_bit)
		{
			return a_bit >= 0 && a_bit < static_cast<std::int32_t>(sizeof(I) * 8) && (static_cast<std::uint64_t>(static_cast<std::make_unsigned_t<I>>(a_flags)) >> a_bit) & 1;
		}

		template <class I>
		bool WriteBit(I& a_flags, std::int32_t a_bit, bool a_value)
		{
			if (a_bit < 0 || a_bit >= static_cast<std::int32_t>(sizeof(I) * 8)) {
				return false;
			}
			using U = std::make_unsigned_t<I>;
			auto u = static_cast<U>(a_flags);
			u = a_value ? static_cast<U>(u | (U{ 1 } << a_bit)) : static_cast<U>(u & ~(U{ 1 } << a_bit));
			a_flags = static_cast<I>(u);
			return true;
		}

		// ---- ingestibles (ALCH) ------------------------------------------------------------
		bool GetIngestibleFlag(Static, RE::TESForm* a_item, std::int32_t a_bit)
		{
			const auto a = Cast<RE::AlchemyItem>(a_item);
			return a && TestBit(a->data.flags, a_bit);
		}

		bool SetIngestibleFlag(Static, RE::TESForm* a_item, std::int32_t a_bit, bool a_value)
		{
			const auto a = Cast<RE::AlchemyItem>(a_item);
			return a && WriteBit(a->data.flags, a_bit, a_value);
		}

		// 0-1 in FO4 (JIP's New Vegas version also uses a 0-1 fraction).
		float GetAddictionChance(Static, RE::TESForm* a_item)
		{
			const auto a = Cast<RE::AlchemyItem>(a_item);
			return a ? a->data.addictionChance : 0.0f;
		}

		bool SetAddictionChance(Static, RE::TESForm* a_item, float a_chance)
		{
			const auto a = Cast<RE::AlchemyItem>(a_item);
			if (!a || a_chance < 0.0f || a_chance > 1.0f) {
				return false;
			}
			a->data.addictionChance = a_chance;
			return true;
		}

		RE::TESForm* GetIngestibleConsumeSound(Static, RE::TESForm* a_item)
		{
			const auto a = Cast<RE::AlchemyItem>(a_item);
			return a ? a->data.consumptionSound : nullptr;
		}

		// ---- books (JG GetBookFlags / SetBookFlags) ------------------------------------------
		std::int32_t GetBookFlags(Static, RE::TESForm* a_book)
		{
			const auto b = Cast<RE::TESObjectBOOK>(a_book);
			return b ? static_cast<std::uint8_t>(b->data.flags) : 0;
		}

		bool SetBookFlags(Static, RE::TESForm* a_book, std::int32_t a_flags)
		{
			const auto b = Cast<RE::TESObjectBOOK>(a_book);
			if (!b || a_flags < 0 || a_flags > 0xFF) {
				return false;
			}
			b->data.flags = static_cast<std::int8_t>(a_flags);
			return true;
		}

		// ---- destruction data (JIP) ---------------------------------------------------------
		RE::DestructibleObjectData* Destruction(RE::TESForm* a_form)
		{
			if (a_form) {
				if (const auto ref = a_form->As<RE::TESObjectREFR>()) {
					a_form = ref->GetObjectReference();
				}
			}
			const auto d = Cast<RE::BGSDestructibleObjectForm>(a_form);
			return d ? d->data : nullptr;
		}

		std::int32_t GetDestructionDataHealth(Static, RE::TESForm* a_form)
		{
			const auto d = Destruction(a_form);
			return d ? static_cast<std::int32_t>(d->health) : 0;
		}

		bool SetDestructionDataHealth(Static, RE::TESForm* a_form, std::int32_t a_health)
		{
			const auto d = Destruction(a_form);
			if (!d || a_health < 0) {
				return false;
			}
			d->health = static_cast<std::uint32_t>(a_health);
			return true;
		}

		std::int32_t GetDestructionDataNumStages(Static, RE::TESForm* a_form)
		{
			const auto d = Destruction(a_form);
			return d ? d->numStages : 0;
		}

		// DEST flag 0x01: VATS targetable.
		bool GetDestructionDataTargetable(Static, RE::TESForm* a_form)
		{
			const auto d = Destruction(a_form);
			return d && (d->flags & 1);
		}

		bool SetDestructionDataTargetable(Static, RE::TESForm* a_form, bool a_value)
		{
			const auto d = Destruction(a_form);
			return d && WriteBit(d->flags, 0, a_value);
		}

		// ---- factions, races, magic effects (JG) -----------------------------------------------
		std::int32_t GetFactionFlags(Static, RE::TESForm* a_faction)
		{
			const auto f = Cast<RE::TESFaction>(a_faction);
			return f ? static_cast<std::int32_t>(f->data.flags) : 0;
		}

		bool SetFactionFlags(Static, RE::TESForm* a_faction, std::int32_t a_flags)
		{
			const auto f = Cast<RE::TESFaction>(a_faction);
			if (!f) {
				return false;
			}
			f->data.flags = static_cast<std::uint32_t>(a_flags);
			return true;
		}

		bool GetRaceFlag(Static, RE::TESForm* a_race, std::int32_t a_bit)
		{
			const auto r = Cast<RE::TESRace>(a_race);
			return r && TestBit(r->data.flags, a_bit);
		}

		bool SetRaceFlag(Static, RE::TESForm* a_race, std::int32_t a_bit, bool a_value)
		{
			const auto r = Cast<RE::TESRace>(a_race);
			return r && WriteBit(r->data.flags, a_bit, a_value);
		}

		// Effect archetype ID (FO4's EffectArchetypes order, e.g. 0 value modifier, 1 script).
		std::int32_t GetBaseEffectArchetype(Static, RE::TESForm* a_effect)
		{
			const auto e = Cast<RE::EffectSetting>(a_effect);
			return e ? static_cast<std::int32_t>(e->data.archetype.underlying()) : -1;
		}

		RE::TESForm* GetBaseEffectAV(Static, RE::TESForm* a_effect)
		{
			const auto e = Cast<RE::EffectSetting>(a_effect);
			return e ? e->data.primaryAV : nullptr;
		}

		// ---- references ------------------------------------------------------------------------
		// JIP Get/SetReferenceFlag (ln_fn_misc_ref.h): aiMask is a flag mask; Get is true when
		// any of its bits is set.
		bool GetReferenceFlag(Static, RE::TESObjectREFR* a_ref, std::int32_t a_mask)
		{
			return a_ref && (a_ref->formFlags & static_cast<std::uint32_t>(a_mask)) != 0;
		}

		void SetReferenceFlag(Static, RE::TESObjectREFR* a_ref, std::int32_t a_mask, bool a_value)
		{
			if (a_ref) {
				const auto mask = static_cast<std::uint32_t>(a_mask);
				a_value ? (a_ref->formFlags |= mask) : (a_ref->formFlags &= ~mask);
			}
		}

		// ---- inventory ---------------------------------------------------------------------------
		// JIP GetAllItems: the distinct items a reference holds (up to 128), optionally only one
		// FO4 form type (-1 = all).
		std::vector<RE::TESForm*> GetAllItems(Static, RE::TESObjectREFR* a_ref, std::int32_t a_formType)
		{
			std::vector<RE::TESForm*> out;
			if (!a_ref || !a_ref->inventoryList) {
				return out;
			}
			RE::BSAutoReadLock lock(a_ref->inventoryList->rwLock);
			for (const auto& item : a_ref->inventoryList->data) {
				if (!item.object || item.GetCount() == 0) {
					continue;
				}
				if (a_formType >= 0 && std::to_underlying(item.object->GetFormType()) != a_formType) {
					continue;
				}
				out.push_back(item.object);
				if (out.size() >= 128) {
					break;
				}
			}
			return out;
		}

		// JIP GetInventoryWeight: total weight of everything the reference carries (base weights;
		// weapon/armor mods that change weight are not included).
		float GetInventoryWeight(Static, RE::TESObjectREFR* a_ref)
		{
			if (!a_ref || !a_ref->inventoryList) {
				return 0.0f;
			}
			float              total = 0.0f;
			RE::BSAutoReadLock lock(a_ref->inventoryList->rwLock);
			for (const auto& item : a_ref->inventoryList->data) {
				if (const auto w = item.object ? item.object->As<RE::TESWeightForm>() : nullptr) {
					total += w->GetFormWeight() * static_cast<float>(item.GetCount());
				}
			}
			return total;
		}

		// JIP RefHasExtraData: FO4 EXTRA_DATA_TYPE values (not New Vegas codes).
		bool RefHasExtraData(Static, RE::TESObjectREFR* a_ref, std::int32_t a_type)
		{
			if (!a_ref || !a_ref->extraList || a_type < 0 || a_type >= std::to_underlying(RE::EXTRA_DATA_TYPE::kCount)) {
				return false;
			}
			return a_ref->extraList->HasType(static_cast<RE::EXTRA_DATA_TYPE>(a_type));
		}

		// JG GetLifeState: 0 alive, 1 dying, 2 dead, 3 unconscious, 4 reanimate, 5 recycle,
		// 6 restrained, 7 essential down, 8 bleedout.
		std::int32_t GetLifeState(Static, RE::Actor* a_actor)
		{
			return a_actor ? static_cast<std::int32_t>(a_actor->lifeState) : -1;
		}

		// JIP LNIsPlayable: the form's playable flag.
		bool IsPlayable(Static, RE::TESForm* a_form)
		{
			return a_form && a_form->GetPlayable(nullptr);
		}

		// ---- image files (JG) --------------------------------------------------------------------
		// GetPixelFromBMP: [R, G, B] of a pixel in an uncompressed 24-bit BMP, path relative to the
		// game folder; x, y from the top-left. Empty on error.
		std::vector<std::int32_t> GetPixelFromBMP(Static, std::string_view a_path, std::int32_t a_x, std::int32_t a_y)
		{
			const auto p = Paths::Sandbox(a_path);
			if (!p || a_x < 0 || a_y < 0) {
				return {};
			}
			std::ifstream in(*p, std::ios::binary);
			std::array<std::uint8_t, 54> h{};
			if (!in.read(reinterpret_cast<char*>(h.data()), h.size()) || h[0] != 'B' || h[1] != 'M') {
				return {};
			}
			auto u32 = [&](std::size_t o) { return static_cast<std::uint32_t>(h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24); };
			const std::uint32_t offset = u32(10);
			const std::int32_t  width = static_cast<std::int32_t>(u32(18));
			const std::int32_t  height = static_cast<std::int32_t>(u32(22));
			const std::uint16_t bpp = static_cast<std::uint16_t>(h[28] | h[29] << 8);
			if (bpp != 24 || u32(30) != 0 || a_x >= width || a_y >= std::abs(height)) {
				return {};
			}
			const std::uint32_t row = (static_cast<std::uint32_t>(width) * 3 + 3) & ~3u;
			const std::int32_t  fileRow = height > 0 ? height - 1 - a_y : a_y;  // positive height = bottom-up
			in.seekg(offset + static_cast<std::streamoff>(fileRow) * row + static_cast<std::streamoff>(a_x) * 3);
			std::array<std::uint8_t, 3> bgr{};
			if (!in.read(reinterpret_cast<char*>(bgr.data()), 3)) {
				return {};
			}
			return { bgr[2], bgr[1], bgr[0] };
		}

		// DDS header fields of a loose texture, path relative to Data\Textures\ (JG resolves the
		// same way). Files inside .ba2 archives are not read.
		std::optional<std::array<std::uint32_t, 32>> DDSHeader(std::string_view a_path)
		{
			std::string rel(a_path);
			std::ranges::replace(rel, '/', '\\');
			std::string lower = rel;
			std::ranges::transform(lower, lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (lower.starts_with("data\\")) {
				rel = rel.substr(5);
				lower = lower.substr(5);
			}
			if (!lower.starts_with("textures\\")) {
				rel = "textures\\" + rel;
			}
			const auto p = Paths::Sandbox("Data\\" + rel);
			if (!p) {
				return std::nullopt;
			}
			std::ifstream                 in(*p, std::ios::binary);
			std::array<std::uint32_t, 32> h{};
			if (!in.read(reinterpret_cast<char*>(h.data()), sizeof(h)) || h[0] != 0x20534444) {  // "DDS "
				return std::nullopt;
			}
			return h;
		}

		std::int32_t GetTextureWidth(Static, std::string_view a_path)
		{
			const auto h = DDSHeader(a_path);
			return h ? static_cast<std::int32_t>((*h)[4]) : 0;
		}

		std::int32_t GetTextureHeight(Static, std::string_view a_path)
		{
			const auto h = DDSHeader(a_path);
			return h ? static_cast<std::int32_t>((*h)[3]) : 0;
		}

		std::int32_t GetTextureMipMapCount(Static, std::string_view a_path)
		{
			const auto h = DDSHeader(a_path);
			return h ? static_cast<std::int32_t>(std::max(1u, (*h)[7])) : 0;
		}

		// FourCC of the pixel format, e.g. "DXT1", "DXT5", "DX10" (or "" for uncompressed).
		std::string GetTextureFormat(Static, std::string_view a_path)
		{
			const auto h = DDSHeader(a_path);
			if (!h) {
				return {};
			}
			const std::uint32_t cc = (*h)[21];  // ddspf.dwFourCC
			if (!cc) {
				return {};
			}
			return std::string{ static_cast<char>(cc & 0xFF), static_cast<char>((cc >> 8) & 0xFF), static_cast<char>((cc >> 16) & 0xFF), static_cast<char>(cc >> 24) };
		}
	}

	void RegisterRecords(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetIngestibleFlag", GetIngestibleFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetIngestibleFlag", SetIngestibleFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAddictionChance", GetAddictionChance);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetAddictionChance", SetAddictionChance);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetIngestibleConsumeSound", GetIngestibleConsumeSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBookFlags", GetBookFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetBookFlags", SetBookFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetDestructionDataHealth", GetDestructionDataHealth);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetDestructionDataHealth", SetDestructionDataHealth);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetDestructionDataNumStages", GetDestructionDataNumStages);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetDestructionDataTargetable", GetDestructionDataTargetable);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetDestructionDataTargetable", SetDestructionDataTargetable);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFactionFlags", GetFactionFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetFactionFlags", SetFactionFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetRaceFlag", GetRaceFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetRaceFlag", SetRaceFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBaseEffectArchetype", GetBaseEffectArchetype);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetBaseEffectAV", GetBaseEffectAV);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetReferenceFlag", GetReferenceFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetReferenceFlag", SetReferenceFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefHasExtraData", RefHasExtraData);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAllItems", GetAllItems);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetInventoryWeight", GetInventoryWeight);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLifeState", GetLifeState);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsPlayable", IsPlayable);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetPixelFromBMP", GetPixelFromBMP, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureWidth", GetTextureWidth, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureHeight", GetTextureHeight, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureMipMapCount", GetTextureMipMapCount, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTextureFormat", GetTextureFormat, true);
	}
}
