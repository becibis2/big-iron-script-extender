#pragma once

// Big Iron plugin-to-plugin interface.
//
// Other F4SE plugins (PMM JIP F4SE first) use this to share Big Iron's services instead of
// keeping their own copies, so that e.g. an aux variable set from either plugin is the same.
//
// How to get it: during F4SEPlugin_Load, register a listener for messages from "BigIron":
//
//     messaging->RegisterListener(OnBigIronMessage, "BigIron");
//
// When F4SE sends kPostLoad, Big Iron broadcasts one message of type kMessage_Interface whose
// data is a `const BigIronAPI::Interface001*`. Keep the pointer; it lives as long as the game.
// If Big Iron isn't installed, the message never arrives, so treat the link as optional.
//
// This header is plain C ABI (no STL types cross the DLL boundary). Copy it verbatim into
// client projects. New members are only ever appended; check `interfaceVersion` first.
#include <cstdint>

namespace BigIronAPI
{
	inline constexpr const char*   kPluginName = "BigIron";
	inline constexpr std::uint32_t kMessage_Interface = 0x50414942;  // 'BIAP'
	inline constexpr std::uint32_t kInterfaceVersion = 1;

	// Aux variable type codes, as returned by AuxVarGetType (same as JIP LN).
	enum AuxVarType : std::int32_t
	{
		kAuxVar_None = 0,
		kAuxVar_Float = 1,
		kAuxVar_Form = 2,
		kAuxVar_String = 4
	};

	// Owner is a form ID, or 0 for a global variable. Names starting with '*' are temporary
	// and never saved. Index rules are JIP's: see Big Iron's src/AuxVars.h.
	struct Interface001
	{
		std::uint32_t interfaceVersion;  // kInterfaceVersion of the Big Iron that filled this in

		std::int32_t (*GetBigIronVersion)();  // BigIron.GetVersion() (Papyrus API version)

		std::int32_t (*AuxVarGetType)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index);
		std::int32_t (*AuxVarGetSize)(std::uint32_t a_owner, const char* a_name);
		bool (*AuxVarGetFloat)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, float* a_out);
		bool (*AuxVarGetForm)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, std::uint32_t* a_outFormID);
		// Copies up to a_bufSize - 1 chars plus a terminator into a_buf (may be null when
		// a_bufSize is 0). Returns the full string length, or -1 if the value isn't a string.
		std::int32_t (*AuxVarGetString)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, char* a_buf, std::uint32_t a_bufSize);
		bool (*AuxVarSetFloat)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, float a_value);
		bool (*AuxVarSetForm)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, std::uint32_t a_formID);
		bool (*AuxVarSetString)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, const char* a_value);
		std::int32_t (*AuxVarErase)(std::uint32_t a_owner, const char* a_name, std::int32_t a_index);
	};
}
