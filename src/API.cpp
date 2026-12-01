// Fills in BigIronAPI::Interface001 (include/BigIronAPI.h) and broadcasts it to listening
// plugins once every plugin has loaded.
#include "API.h"

#include "AuxVars.h"
#include "BigIronAPI.h"

namespace BigIron::API
{
	namespace
	{
		std::string_view Name(const char* a_name) { return a_name ? std::string_view{ a_name } : std::string_view{}; }

		std::int32_t GetBigIronVersion() { return API_VERSION; }

		std::int32_t AuxVarGetType(std::uint32_t a_owner, const char* a_name, std::int32_t a_index)
		{
			return static_cast<std::int32_t>(AuxVars::GetType(a_owner, Name(a_name), a_index));
		}

		std::int32_t AuxVarGetSize(std::uint32_t a_owner, const char* a_name)
		{
			return AuxVars::GetSize(a_owner, Name(a_name));
		}

		bool AuxVarGetFloat(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, float* a_out)
		{
			const auto v = AuxVars::Get(a_owner, Name(a_name), a_index);
			if (!v || !std::holds_alternative<float>(*v)) {
				return false;
			}
			if (a_out) {
				*a_out = std::get<float>(*v);
			}
			return true;
		}

		bool AuxVarGetForm(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, std::uint32_t* a_out)
		{
			const auto v = AuxVars::Get(a_owner, Name(a_name), a_index);
			if (!v || !std::holds_alternative<RE::TESFormID>(*v)) {
				return false;
			}
			if (a_out) {
				*a_out = std::get<RE::TESFormID>(*v);
			}
			return true;
		}

		std::int32_t AuxVarGetString(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, char* a_buf, std::uint32_t a_bufSize)
		{
			const auto v = AuxVars::Get(a_owner, Name(a_name), a_index);
			if (!v || !std::holds_alternative<std::string>(*v)) {
				return -1;
			}
			const auto& s = std::get<std::string>(*v);
			if (a_buf && a_bufSize > 0) {
				const auto n = std::min<std::size_t>(s.size(), a_bufSize - 1);
				std::memcpy(a_buf, s.data(), n);
				a_buf[n] = '\0';
			}
			return static_cast<std::int32_t>(s.size());
		}

		bool AuxVarSetFloat(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, float a_value)
		{
			return AuxVars::Store(a_owner, Name(a_name), a_index, a_value);
		}

		bool AuxVarSetForm(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, std::uint32_t a_formID)
		{
			return AuxVars::Store(a_owner, Name(a_name), a_index, static_cast<RE::TESFormID>(a_formID));
		}

		bool AuxVarSetString(std::uint32_t a_owner, const char* a_name, std::int32_t a_index, const char* a_value)
		{
			return AuxVars::Store(a_owner, Name(a_name), a_index, std::string(a_value ? a_value : ""));
		}

		std::int32_t AuxVarErase(std::uint32_t a_owner, const char* a_name, std::int32_t a_index)
		{
			return AuxVars::Erase(a_owner, Name(a_name), a_index);
		}

		constinit BigIronAPI::Interface001 g_interface{
			BigIronAPI::kInterfaceVersion,
			GetBigIronVersion,
			AuxVarGetType,
			AuxVarGetSize,
			AuxVarGetFloat,
			AuxVarGetForm,
			AuxVarGetString,
			AuxVarSetFloat,
			AuxVarSetForm,
			AuxVarSetString,
			AuxVarErase,
		};
	}

	void Broadcast()
	{
		const auto messaging = F4SE::GetMessagingInterface();
		if (!messaging) {
			return;
		}
		// msg->data points straight at g_interface. Receiver nullptr = every plugin that
		// registered a listener for "BigIron".
		const bool ok = messaging->Dispatch(BigIronAPI::kMessage_Interface, &g_interface, sizeof(g_interface), nullptr);
		REX::INFO("Broadcast plugin interface v{} ({})", BigIronAPI::kInterfaceVersion, ok ? "ok" : "no listeners");
	}
}
