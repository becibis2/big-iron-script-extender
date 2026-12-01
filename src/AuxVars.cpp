#include "AuxVars.h"

namespace BigIron::AuxVars
{
	namespace
	{
		constexpr std::uint32_t kUniqueID = 'BIRN';
		constexpr std::uint32_t kRecordType = 'AUXV';
		constexpr std::uint32_t kRecordVersion = 1;

		struct CaseInsensitiveHash
		{
			std::size_t operator()(const std::string& a_str) const noexcept
			{
				std::size_t h = 14695981039346656037ull;
				for (const unsigned char c : a_str) {
					h ^= static_cast<std::size_t>(std::tolower(c));
					h *= 1099511628211ull;
				}
				return h;
			}
		};

		struct CaseInsensitiveEqual
		{
			bool operator()(const std::string& a_lhs, const std::string& a_rhs) const noexcept
			{
				return a_lhs.size() == a_rhs.size() &&
				       std::equal(a_lhs.begin(), a_lhs.end(), a_rhs.begin(), [](unsigned char a, unsigned char b) {
						   return std::tolower(a) == std::tolower(b);
					   });
			}
		};

		using VarArray = std::vector<Value>;
		using VarMap = std::unordered_map<std::string, VarArray, CaseInsensitiveHash, CaseInsensitiveEqual>;

		std::shared_mutex                         g_lock;
		std::unordered_map<RE::TESFormID, VarMap> g_store;

		std::vector<RecordHandler>& Handlers()
		{
			static std::vector<RecordHandler> handlers;
			return handlers;
		}

		[[nodiscard]] bool IsTemporary(std::string_view a_name) { return !a_name.empty() && a_name.front() == '*'; }

		const VarArray* Find(RE::TESFormID a_owner, std::string_view a_name)
		{
			const auto owner = g_store.find(a_owner);
			if (owner == g_store.end()) {
				return nullptr;
			}
			const auto var = owner->second.find(std::string(a_name));
			return var != owner->second.end() ? &var->second : nullptr;
		}

		// ---- serialization ----------------------------------------------------------------

		template <class T>
		bool Write(const F4SE::SerializationInterface* a_intfc, const T& a_value)
		{
			return a_intfc->WriteRecordData(std::addressof(a_value), sizeof(T));
		}

		bool WriteString(const F4SE::SerializationInterface* a_intfc, const std::string& a_str)
		{
			const auto len = static_cast<std::uint32_t>(a_str.size());
			return Write(a_intfc, len) && (len == 0 || a_intfc->WriteRecordData(a_str.data(), len));
		}

		template <class T>
		bool Read(const F4SE::SerializationInterface* a_intfc, T& a_value)
		{
			return a_intfc->ReadRecordData(std::addressof(a_value), sizeof(T)) == sizeof(T);
		}

		bool ReadString(const F4SE::SerializationInterface* a_intfc, std::string& a_str)
		{
			std::uint32_t len = 0;
			if (!Read(a_intfc, len) || len > (1u << 24)) {
				return false;
			}
			a_str.resize(len);
			return len == 0 || a_intfc->ReadRecordData(a_str.data(), len) == len;
		}

		void OnSave(const F4SE::SerializationInterface* a_intfc)
		{
			std::shared_lock lock(g_lock);

			if (!a_intfc->OpenRecord(kRecordType, kRecordVersion)) {
				REX::ERROR("AuxVars: failed to open save record");
				return;
			}

			std::uint32_t ownerCount = 0;
			for (const auto& [owner, vars] : g_store) {
				for (const auto& [name, arr] : vars) {
					if (!IsTemporary(name)) {
						++ownerCount;
						break;
					}
				}
			}
			Write(a_intfc, ownerCount);

			for (const auto& [owner, vars] : g_store) {
				std::uint32_t varCount = 0;
				for (const auto& [name, arr] : vars) {
					varCount += IsTemporary(name) ? 0 : 1;
				}
				if (varCount == 0) {
					continue;
				}
				Write(a_intfc, owner);
				Write(a_intfc, varCount);
				for (const auto& [name, arr] : vars) {
					if (IsTemporary(name)) {
						continue;
					}
					WriteString(a_intfc, name);
					Write(a_intfc, static_cast<std::uint32_t>(arr.size()));
					for (const auto& value : arr) {
						const auto type = static_cast<std::uint8_t>(value.index());
						Write(a_intfc, type);
						switch (value.index()) {
						case 0:
							Write(a_intfc, std::get<0>(value));
							break;
						case 1:
							Write(a_intfc, std::get<1>(value));
							break;
						case 2:
							WriteString(a_intfc, std::get<2>(value));
							break;
						default:
							break;
						}
					}
				}
			}
		}

		void OnLoad(const F4SE::SerializationInterface* a_intfc)
		{
			std::unique_lock lock(g_lock);
			g_store.clear();

			std::uint32_t type = 0, version = 0, length = 0;
			while (a_intfc->GetNextRecordInfo(type, version, length)) {
				if (const auto h = std::ranges::find(Handlers(), type, &RecordHandler::type); h != Handlers().end()) {
					h->load(a_intfc, version);
					continue;
				}
				if (type != kRecordType || version != kRecordVersion) {
					REX::WARN("AuxVars: skipping unknown record {:08X} v{}", type, version);
					continue;
				}

				std::uint32_t ownerCount = 0;
				if (!Read(a_intfc, ownerCount)) {
					break;
				}
				for (std::uint32_t o = 0; o < ownerCount; ++o) {
					RE::TESFormID owner = 0;
					std::uint32_t varCount = 0;
					if (!Read(a_intfc, owner) || !Read(a_intfc, varCount)) {
						REX::ERROR("AuxVars: truncated record");
						return;
					}

					// A global owner (0) always resolves; a form whose plugin was removed does not.
					RE::TESFormID resolvedOwner = 0;
					bool          ownerValid = owner == 0;
					if (!ownerValid) {
						if (const auto r = a_intfc->ResolveFormID(owner)) {
							resolvedOwner = *r;
							ownerValid = true;
						}
					}

					for (std::uint32_t v = 0; v < varCount; ++v) {
						std::string   name;
						std::uint32_t count = 0;
						if (!ReadString(a_intfc, name) || !Read(a_intfc, count)) {
							REX::ERROR("AuxVars: truncated variable");
							return;
						}
						VarArray arr;
						arr.reserve(count);
						for (std::uint32_t i = 0; i < count; ++i) {
							std::uint8_t valueType = 0;
							if (!Read(a_intfc, valueType)) {
								return;
							}
							switch (valueType) {
							case 0:
								{
									float f = 0.0f;
									Read(a_intfc, f);
									arr.emplace_back(f);
								}
								break;
							case 1:
								{
									RE::TESFormID id = 0;
									Read(a_intfc, id);
									const auto resolved = id != 0 ? a_intfc->ResolveFormID(id) : std::nullopt;
									arr.emplace_back(RE::TESFormID{ resolved.value_or(0) });
								}
								break;
							case 2:
								{
									std::string s;
									ReadString(a_intfc, s);
									arr.emplace_back(std::move(s));
								}
								break;
							default:
								REX::ERROR("AuxVars: bad value type {}", valueType);
								return;
							}
						}
						if (ownerValid) {
							g_store[owner == 0 ? 0 : resolvedOwner][std::move(name)] = std::move(arr);
						}
					}
				}
			}

			REX::INFO("AuxVars: loaded variables for {} owners", g_store.size());
		}

		void OnRevert(const F4SE::SerializationInterface*)
		{
			{
				std::unique_lock lock(g_lock);
				g_store.clear();
			}
			for (const auto& h : Handlers()) {
				h.revert();
			}
		}

		void OnSaveAll(const F4SE::SerializationInterface* a_intfc)
		{
			OnSave(a_intfc);
			for (const auto& h : Handlers()) {
				h.save(a_intfc);
			}
		}
	}

	void AddRecordHandler(const RecordHandler& a_handler)
	{
		Handlers().push_back(a_handler);
	}

	bool WriteValue(const F4SE::SerializationInterface* a_intfc, const Value& a_value)
	{
		const auto t = static_cast<std::uint8_t>(a_value.index());
		if (!Write(a_intfc, t)) {
			return false;
		}
		switch (a_value.index()) {
		case 0: return Write(a_intfc, std::get<0>(a_value));
		case 1: return Write(a_intfc, std::get<1>(a_value));
		default: return WriteString(a_intfc, std::get<2>(a_value));
		}
	}

	bool ReadValue(const F4SE::SerializationInterface* a_intfc, Value& a_out)
	{
		std::uint8_t t = 0;
		if (!Read(a_intfc, t)) {
			return false;
		}
		switch (t) {
		case 0:
			{
				float f = 0.0f;
				if (!Read(a_intfc, f)) {
					return false;
				}
				a_out = f;
				return true;
			}
		case 1:
			{
				RE::TESFormID id = 0;
				if (!Read(a_intfc, id)) {
					return false;
				}
				const auto r = id ? a_intfc->ResolveFormID(id) : std::nullopt;
				a_out = RE::TESFormID{ r.value_or(0) };
				return true;
			}
		case 2:
			{
				std::string s;
				if (!ReadString(a_intfc, s)) {
					return false;
				}
				a_out = std::move(s);
				return true;
			}
		default:
			return false;
		}
	}

	bool WriteName(const F4SE::SerializationInterface* a_intfc, const std::string& a_str) { return WriteString(a_intfc, a_str); }
	bool ReadName(const F4SE::SerializationInterface* a_intfc, std::string& a_out) { return ReadString(a_intfc, a_out); }

	void InstallSerialization()
	{
		const auto serialization = F4SE::GetSerializationInterface();
		if (!serialization) {
			REX::ERROR("AuxVars: no serialization interface; variables will not persist");
			return;
		}
		serialization->SetUniqueID(kUniqueID);
		serialization->SetSaveCallback(OnSaveAll);
		serialization->SetLoadCallback(OnLoad);
		serialization->SetRevertCallback(OnRevert);
	}

	namespace
	{
		// JIP GetValue read path: negative -> last element, past the end -> none.
		const Value* At(const VarArray* a_arr, std::int32_t a_index)
		{
			if (!a_arr || a_arr->empty()) {
				return nullptr;
			}
			if (a_index < 0) {
				return &a_arr->back();
			}
			return static_cast<std::size_t>(a_index) < a_arr->size() ? &(*a_arr)[a_index] : nullptr;
		}

		Type TypeOf(const Value& a_value)
		{
			switch (a_value.index()) {
			case 0: return Type::kFloat;
			case 1: return Type::kForm;
			default: return Type::kString;
			}
		}
	}

	Type GetType(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index)
	{
		std::shared_lock lock(g_lock);
		const auto       v = At(Find(a_owner, a_name), a_index);
		return v ? TypeOf(*v) : Type::kNone;
	}

	std::int32_t GetSize(RE::TESFormID a_owner, std::string_view a_name)
	{
		std::shared_lock lock(g_lock);
		const auto       arr = Find(a_owner, a_name);
		return arr ? static_cast<std::int32_t>(arr->size()) : 0;
	}

	std::optional<Value> Get(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index)
	{
		std::shared_lock lock(g_lock);
		const auto       v = At(Find(a_owner, a_name), a_index);
		return v ? std::optional<Value>(*v) : std::nullopt;
	}

	std::vector<std::string> GetNames(RE::TESFormID a_owner)
	{
		std::shared_lock         lock(g_lock);
		std::vector<std::string> names;
		if (const auto owner = g_store.find(a_owner); owner != g_store.end()) {
			names.reserve(owner->second.size());
			for (const auto& [name, arr] : owner->second) {
				names.push_back(name);
			}
		}
		return names;
	}

	bool Store(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index, Value a_value)
	{
		if (a_name.empty()) {
			return false;
		}
		std::unique_lock lock(g_lock);
		VarArray*        arr = nullptr;
		if (a_index <= 0) {
			arr = &g_store[a_owner][std::string(a_name)];
		} else if (const auto owner = g_store.find(a_owner); owner != g_store.end()) {
			if (const auto var = owner->second.find(std::string(a_name)); var != owner->second.end()) {
				arr = &var->second;
			}
		}
		if (!arr) {
			return false;
		}
		const auto size = static_cast<std::int32_t>(arr->size());
		if (a_index < 0 || a_index == size) {
			arr->push_back(std::move(a_value));
			return true;
		}
		if (a_index < size) {
			(*arr)[a_index] = std::move(a_value);
			return true;
		}
		return false;
	}

	std::int32_t Erase(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index)
	{
		std::unique_lock lock(g_lock);
		const auto       owner = g_store.find(a_owner);
		if (owner == g_store.end()) {
			return -1;
		}
		const auto var = owner->second.find(std::string(a_name));
		if (var == owner->second.end()) {
			return -1;
		}
		std::int32_t result = 0;
		if (a_index < 0) {
			owner->second.erase(var);
		} else if (static_cast<std::size_t>(a_index) < var->second.size()) {
			var->second.erase(var->second.begin() + a_index);
			result = static_cast<std::int32_t>(var->second.size());
			if (var->second.empty()) {
				owner->second.erase(var);
			}
		} else {
			return -1;
		}
		if (owner->second.empty()) {
			g_store.erase(owner);
		}
		return result;
	}

	void EraseAll(RE::TESFormID a_owner)
	{
		std::unique_lock lock(g_lock);
		g_store.erase(a_owner);
	}
}
