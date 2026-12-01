// Ref-map arrays: port of JIP LN's RefMapArray* family (functions_jip/jip_fn_ref_map.h).
//
// A ref map is a named map from a form (usually a reference) to one value (float, form or
// string). Names are case-insensitive; names starting with '*' are temporary and are not
// saved. Maps persist in the F4SE co-save (record 'RMAP') next to the aux variables.
// As with aux variables, Papyrus can't see the calling plugin, so maps are shared by all mods
// (JIP scopes them per plugin unless the name starts with '_').
#include "AuxVars.h"
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		using AuxVars::Value;

		struct CI
		{
			std::size_t operator()(const std::string& s) const noexcept
			{
				std::size_t h = 14695981039346656037ull;
				for (const unsigned char c : s) {
					h = (h ^ static_cast<std::size_t>(std::tolower(c))) * 1099511628211ull;
				}
				return h;
			}
			bool operator()(const std::string& a, const std::string& b) const noexcept
			{
				return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
			}
		};

		using KeyMap = std::map<RE::TESFormID, Value>;  // ordered, so iteration is stable

		struct Map
		{
			KeyMap                       entries;
			std::optional<RE::TESFormID> cursor;  // last key returned by GetFirst/GetNext
		};

		constexpr std::uint32_t kRecord = 'RMAP';
		constexpr std::uint32_t kVersion = 1;

		std::shared_mutex                              g_lock;
		std::unordered_map<std::string, Map, CI, CI> g_maps;

		bool IsTemp(std::string_view a_name) { return !a_name.empty() && a_name.front() == '*'; }

		Map* Find(std::string_view a_name)
		{
			const auto it = g_maps.find(std::string(a_name));
			return it != g_maps.end() ? &it->second : nullptr;
		}

		RE::TESFormID KeyOf(const RE::TESForm* a_key) { return a_key ? a_key->GetFormID() : 0; }

		// ---- serialization ------------------------------------------------------------------
		void Save(const F4SE::SerializationInterface* a_intfc)
		{
			std::shared_lock lock(g_lock);
			if (!a_intfc->OpenRecord(kRecord, kVersion)) {
				REX::ERROR("RefMaps: failed to open save record");
				return;
			}
			std::uint32_t count = 0;
			for (const auto& [name, map] : g_maps) {
				count += IsTemp(name) ? 0 : 1;
			}
			a_intfc->WriteRecordData(&count, sizeof(count));
			for (const auto& [name, map] : g_maps) {
				if (IsTemp(name)) {
					continue;
				}
				AuxVars::WriteName(a_intfc, name);
				const auto n = static_cast<std::uint32_t>(map.entries.size());
				a_intfc->WriteRecordData(&n, sizeof(n));
				for (const auto& [key, value] : map.entries) {
					a_intfc->WriteRecordData(&key, sizeof(key));
					AuxVars::WriteValue(a_intfc, value);
				}
			}
		}

		void Load(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_version)
		{
			std::unique_lock lock(g_lock);
			g_maps.clear();
			if (a_version != kVersion) {
				REX::WARN("RefMaps: unknown record version {}", a_version);
				return;
			}
			std::uint32_t count = 0;
			if (a_intfc->ReadRecordData(&count, sizeof(count)) != sizeof(count)) {
				return;
			}
			for (std::uint32_t m = 0; m < count; ++m) {
				std::string   name;
				std::uint32_t n = 0;
				if (!AuxVars::ReadName(a_intfc, name) || a_intfc->ReadRecordData(&n, sizeof(n)) != sizeof(n)) {
					REX::ERROR("RefMaps: truncated record");
					return;
				}
				Map map;
				for (std::uint32_t i = 0; i < n; ++i) {
					RE::TESFormID key = 0;
					Value         value;
					if (a_intfc->ReadRecordData(&key, sizeof(key)) != sizeof(key) || !AuxVars::ReadValue(a_intfc, value)) {
						REX::ERROR("RefMaps: truncated entry");
						return;
					}
					// Keys from removed plugins are dropped, like JIP's load-time cleanup.
					if (const auto resolved = a_intfc->ResolveFormID(key)) {
						map.entries[*resolved] = std::move(value);
					}
				}
				if (!map.entries.empty()) {
					g_maps.emplace(std::move(name), std::move(map));
				}
			}
			REX::INFO("RefMaps: loaded {} maps", g_maps.size());
		}

		void Revert()
		{
			std::unique_lock lock(g_lock);
			g_maps.clear();
		}

		// ---- natives --------------------------------------------------------------------------
		bool Set(std::string_view a_name, RE::TESForm* a_key, Value a_value)
		{
			if (a_name.empty() || !a_key) {
				return false;
			}
			std::unique_lock lock(g_lock);
			g_maps[std::string(a_name)].entries[KeyOf(a_key)] = std::move(a_value);
			return true;
		}

		std::optional<Value> Get(std::string_view a_name, RE::TESForm* a_key)
		{
			std::shared_lock lock(g_lock);
			const auto       map = Find(a_name);
			if (!map || !a_key) {
				return std::nullopt;
			}
			const auto it = map->entries.find(KeyOf(a_key));
			return it != map->entries.end() ? std::optional<Value>(it->second) : std::nullopt;
		}

		bool RefMapArraySetFloat(Static, std::string_view a_name, RE::TESForm* a_key, float a_value) { return Set(a_name, a_key, a_value); }
		bool RefMapArraySetRef(Static, std::string_view a_name, RE::TESForm* a_key, RE::TESForm* a_value) { return Set(a_name, a_key, KeyOf(a_value)); }
		bool RefMapArraySetString(Static, std::string_view a_name, RE::TESForm* a_key, std::string_view a_value) { return Set(a_name, a_key, std::string(a_value)); }

		float RefMapArrayGetFloat(Static, std::string_view a_name, RE::TESForm* a_key)
		{
			const auto v = Get(a_name, a_key);
			return v && std::holds_alternative<float>(*v) ? std::get<float>(*v) : 0.0f;
		}

		RE::TESForm* RefMapArrayGetRef(Static, std::string_view a_name, RE::TESForm* a_key)
		{
			const auto v = Get(a_name, a_key);
			return v && std::holds_alternative<RE::TESFormID>(*v) ? RE::TESForm::GetFormByID(std::get<RE::TESFormID>(*v)) : nullptr;
		}

		std::string RefMapArrayGetString(Static, std::string_view a_name, RE::TESForm* a_key)
		{
			const auto v = Get(a_name, a_key);
			return v && std::holds_alternative<std::string>(*v) ? std::get<std::string>(*v) : std::string{};
		}

		// JIP type codes: 0 none, 1 float, 2 form, 4 string.
		std::int32_t RefMapArrayGetType(Static, std::string_view a_name, RE::TESForm* a_key)
		{
			const auto v = Get(a_name, a_key);
			if (!v) {
				return 0;
			}
			return v->index() == 0 ? 1 : v->index() == 1 ? 2 : 4;
		}

		std::int32_t RefMapArrayGetSize(Static, std::string_view a_name)
		{
			std::shared_lock lock(g_lock);
			const auto       map = Find(a_name);
			return map ? static_cast<std::int32_t>(map->entries.size()) : 0;
		}

		// Keys whose form still exists (up to 128).
		std::vector<RE::TESForm*> RefMapArrayGetKeys(Static, std::string_view a_name)
		{
			std::vector<RE::TESForm*> out;
			std::shared_lock          lock(g_lock);
			if (const auto map = Find(a_name)) {
				for (const auto& [key, value] : map->entries) {
					if (const auto form = RE::TESForm::GetFormByID(key)) {
						out.push_back(form);
						if (out.size() >= 128) {
							break;
						}
					}
				}
			}
			return out;
		}

		// Iteration as in JIP: GetFirst starts over, GetNext continues; None at the end.
		RE::TESForm* Step(std::string_view a_name, bool a_first)
		{
			std::unique_lock lock(g_lock);
			const auto       map = Find(a_name);
			if (!map) {
				return nullptr;
			}
			auto it = a_first || !map->cursor ? map->entries.begin() : map->entries.upper_bound(*map->cursor);
			for (; it != map->entries.end(); ++it) {
				map->cursor = it->first;
				if (const auto form = RE::TESForm::GetFormByID(it->first)) {
					return form;
				}
			}
			map->cursor.reset();
			return nullptr;
		}

		RE::TESForm* RefMapArrayGetFirst(Static, std::string_view a_name) { return Step(a_name, true); }
		RE::TESForm* RefMapArrayGetNext(Static, std::string_view a_name) { return Step(a_name, false); }

		// JIP: returns the map's remaining size (0 once it is emptied and removed), or -1 if
		// the key wasn't there.
		std::int32_t RefMapArrayErase(Static, std::string_view a_name, RE::TESForm* a_key)
		{
			std::unique_lock lock(g_lock);
			const auto       it = g_maps.find(std::string(a_name));
			if (it == g_maps.end() || !a_key || !it->second.entries.erase(KeyOf(a_key))) {
				return -1;
			}
			const auto size = static_cast<std::int32_t>(it->second.entries.size());
			if (size == 0) {
				g_maps.erase(it);
			}
			return size;
		}

		// Drops keys whose form no longer exists; returns the remaining size.
		std::int32_t RefMapArrayValidate(Static, std::string_view a_name)
		{
			std::unique_lock lock(g_lock);
			const auto       it = g_maps.find(std::string(a_name));
			if (it == g_maps.end()) {
				return 0;
			}
			std::erase_if(it->second.entries, [](const auto& kv) { return RE::TESForm::GetFormByID(kv.first) == nullptr; });
			const auto size = static_cast<std::int32_t>(it->second.entries.size());
			if (size == 0) {
				g_maps.erase(it);
			}
			return size;
		}

		bool RefMapArrayDestroy(Static, std::string_view a_name)
		{
			std::unique_lock lock(g_lock);
			return g_maps.erase(std::string(a_name)) > 0;
		}

		// JIP returns a map of name -> keys; this returns the names (up to 128).
		std::vector<std::string> RefMapArrayGetAll(Static)
		{
			std::vector<std::string> out;
			std::shared_lock         lock(g_lock);
			for (const auto& [name, map] : g_maps) {
				out.push_back(name);
				if (out.size() >= 128) {
					break;
				}
			}
			return out;
		}
	}

	void RegisterRefMaps(VM& a_vm)
	{
		static std::once_flag once;
		std::call_once(once, [] { AuxVars::AddRecordHandler({ kRecord, Save, Load, Revert }); });

		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArraySetFloat", RefMapArraySetFloat, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArraySetRef", RefMapArraySetRef, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArraySetString", RefMapArraySetString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetFloat", RefMapArrayGetFloat, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetRef", RefMapArrayGetRef, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetString", RefMapArrayGetString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetType", RefMapArrayGetType, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetSize", RefMapArrayGetSize, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetKeys", RefMapArrayGetKeys, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetFirst", RefMapArrayGetFirst, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetNext", RefMapArrayGetNext, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayErase", RefMapArrayErase, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayValidate", RefMapArrayValidate, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayDestroy", RefMapArrayDestroy, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RefMapArrayGetAll", RefMapArrayGetAll, true);
	}
}
