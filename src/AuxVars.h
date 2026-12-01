#pragma once

// Auxiliary variables (port of JIP LN's AuxiliaryVariable* family).
//
// A variable is a named, resizable array of values (float, form or string) attached to
// an owner form, or to no owner (global). Names that start with '*' are temporary and are
// never written to the save; every other variable persists in the F4SE co-save.
namespace BigIron::AuxVars
{
	// Codes match JIP's AuxVariableValue::type (internal/jip_core.h).
	enum class Type : std::int32_t
	{
		kNone = 0,
		kFloat = 1,
		kForm = 2,
		kString = 4
	};

	using Value = std::variant<float, RE::TESFormID, std::string>;

	void InstallSerialization();

	// Other stores (RefMaps) save their own co-save records through the same callbacks.
	struct RecordHandler
	{
		std::uint32_t type;
		void (*save)(const F4SE::SerializationInterface*);
		void (*load)(const F4SE::SerializationInterface*, std::uint32_t a_version);
		void (*revert)();
	};
	void AddRecordHandler(const RecordHandler& a_handler);

	// Shared value encoding: u8 type (0 float, 1 form ID, 2 string) then the payload.
	bool WriteValue(const F4SE::SerializationInterface* a_intfc, const Value& a_value);
	bool ReadValue(const F4SE::SerializationInterface* a_intfc, Value& a_out);  // resolves form IDs
	bool WriteName(const F4SE::SerializationInterface* a_intfc, const std::string& a_str);
	bool ReadName(const F4SE::SerializationInterface* a_intfc, std::string& a_out);

	[[nodiscard]] Type                     GetType(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index);
	[[nodiscard]] std::int32_t             GetSize(RE::TESFormID a_owner, std::string_view a_name);
	[[nodiscard]] std::optional<Value>     Get(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index);
	[[nodiscard]] std::vector<std::string> GetNames(RE::TESFormID a_owner);

	// Index rules follow JIP's AuxVarInfo::GetValue (functions_jip/jip_fn_aux_variable.h):
	//   Get: a negative index reads the last element.
	//   Set: a negative index, or index == size, appends; index < size overwrites;
	//        index > size fails (no padding). A new variable is only created at index <= 0.
	bool Store(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index, Value a_value);

	// JIP AuxiliaryVariableErase: a_index >= 0 removes that element and returns the new
	// size; a negative index removes the whole variable (returns 0). -1 if nothing erased.
	std::int32_t Erase(RE::TESFormID a_owner, std::string_view a_name, std::int32_t a_index);
	void EraseAll(RE::TESFormID a_owner);
}
