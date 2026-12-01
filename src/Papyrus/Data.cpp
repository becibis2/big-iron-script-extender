// Game data helpers: JIP GetStringSetting / SetStringSetting / GetSessionTime /
// GetTimeStamp / GetFormDescription, NVSE-core GetNumericGameSetting /
// SetNumericGameSetting, JohnnyGuitar GetFormOverrideIndex / MD5File / SHA1File.
#include "Paths.h"
#include "Papyrus/Registry.h"

#include <REX/W32/BCRYPT.h>

namespace BigIron::Papyrus
{
	namespace
	{
		const auto g_sessionStart = std::chrono::steady_clock::now();

		RE::Setting* FindSetting(std::string_view a_name)
		{
			const auto gmst = RE::GameSettingCollection::GetSingleton();
			return gmst && !a_name.empty() ? gmst->GetSetting(a_name) : nullptr;
		}

		// ---- game settings --------------------------------------------------------------------
		// String GMSTs (names starting with 's'), e.g. "sHealth".
		std::string GetStringSetting(Static, std::string_view a_name)
		{
			const auto s = FindSetting(a_name);
			return s && s->GetType() == RE::Setting::SETTING_TYPE::kString ? std::string(s->GetString()) : std::string{};
		}

		bool SetStringSetting(Static, std::string_view a_name, std::string_view a_value)
		{
			const auto s = FindSetting(a_name);
			if (!s || s->GetType() != RE::Setting::SETTING_TYPE::kString) {
				return false;
			}
			// The engine keeps the char* for the rest of the session, so Big Iron owns the
			// storage. Each distinct value is stored once; old values are never freed because
			// the game may still be holding them.
			static std::mutex                           lock;
			static std::unordered_set<std::string>      pool;
			std::scoped_lock                            guard(lock);
			const auto [it, _] = pool.emplace(a_value);
			s->SetString(const_cast<char*>(it->c_str()));
			return true;
		}

		// Numeric GMSTs: f (float), i (int), u (uint), b (bool), c/h (char). 0 if not found.
		float GetNumericGameSetting(Static, std::string_view a_name)
		{
			const auto s = FindSetting(a_name);
			if (!s) {
				return 0.0f;
			}
			using T = RE::Setting::SETTING_TYPE;
			switch (s->GetType()) {
			case T::kFloat: return s->GetFloat();
			case T::kInt: return static_cast<float>(s->GetInt());
			case T::kUInt: return static_cast<float>(s->GetUInt());
			case T::kBinary: return s->GetBinary() ? 1.0f : 0.0f;
			case T::kChar: return static_cast<float>(s->GetChar());
			case T::kUChar: return static_cast<float>(s->GetUChar());
			default: return 0.0f;
			}
		}

		bool SetNumericGameSetting(Static, std::string_view a_name, float a_value)
		{
			const auto s = FindSetting(a_name);
			if (!s) {
				return false;
			}
			using T = RE::Setting::SETTING_TYPE;
			switch (s->GetType()) {
			case T::kFloat: s->SetFloat(a_value); return true;
			case T::kInt: s->SetInt(static_cast<std::int32_t>(std::lround(a_value))); return true;
			case T::kUInt: s->SetUInt(static_cast<std::uint32_t>(std::max(0L, std::lround(a_value)))); return true;
			case T::kBinary: s->SetBinary(a_value != 0.0f); return true;
			case T::kChar: s->SetChar(static_cast<char>(std::lround(a_value))); return true;
			case T::kUChar: s->SetUChar(static_cast<std::uint8_t>(std::clamp(std::lround(a_value), 0L, 255L))); return true;
			default: return false;
			}
		}

		// ---- time ----------------------------------------------------------------------------
		// JIP: seconds since the plugin loaded (game start), not since the save loaded.
		float GetSessionTime(Static)
		{
			return std::chrono::duration<float>(std::chrono::steady_clock::now() - g_sessionStart).count();
		}

		// JIP format: "HH-MM-SS" local time.
		std::string GetTimeStamp(Static)
		{
			const auto now = std::chrono::zoned_time{ std::chrono::current_zone(), std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) };
			return std::format("{:%H-%M-%S}", now);
		}

		// ---- forms ---------------------------------------------------------------------------
		std::string GetFormDescription(Static, RE::TESForm* a_form)
		{
			const auto desc = a_form ? a_form->As<RE::TESDescription>() : nullptr;
			if (!desc) {
				return {};
			}
			RE::BSString text;
			desc->GetDescription(text, a_form);
			return std::string(text.c_str() ? text.c_str() : "");
		}

		// JG: load-order index of the last plugin to touch the form, 255 if none. Light
		// plugins (ESL) report 254 (0xFE), the shared light-plugin slot.
		std::int32_t GetFormOverrideIndex(Static, RE::TESForm* a_form)
		{
			const auto file = a_form ? a_form->GetFile(-1) : nullptr;
			return file ? file->GetCompileIndex() : 0xFF;
		}

		// ---- file hashes -----------------------------------------------------------------------
		std::string HashFile(std::string_view a_path, const wchar_t* a_algorithm)
		{
			// JG: relative to the game folder; it rejects "..\". Big Iron also sandboxes.
			const auto path = Paths::Sandbox(a_path);
			if (!path) {
				return {};
			}
			std::ifstream in(*path, std::ios::binary);
			if (!in) {
				return {};
			}
			REX::W32::BCRYPT_ALG_HANDLE  alg{};
			REX::W32::BCRYPT_HASH_HANDLE hash{};
			std::string                  out;
			if (REX::W32::BCryptOpenAlgorithmProvider(&alg, a_algorithm) == 0) {
				std::uint32_t len = 0, got = 0;
				REX::W32::BCryptGetProperty(alg, L"HashDigestLength", reinterpret_cast<std::uint8_t*>(&len), sizeof(len), &got);
				if (len > 0 && REX::W32::BCryptCreateHash(alg, &hash) == 0) {
					std::vector<char> buf(1 << 16);
					bool              ok = true;
					while (in) {
						in.read(buf.data(), buf.size());
						const auto n = static_cast<std::uint32_t>(in.gcount());
						if (n && REX::W32::BCryptHashData(hash, reinterpret_cast<std::uint8_t*>(buf.data()), n) != 0) {
							ok = false;
							break;
						}
					}
					std::vector<std::uint8_t> digest(len);
					if (ok && REX::W32::BCryptFinishHash(hash, digest.data(), len) == 0) {
						for (const auto b : digest) {
							out += std::format("{:02X}", b);  // JG: uppercase hex
						}
					}
					REX::W32::BCryptDestroyHash(hash);
				}
				REX::W32::BCryptCloseAlgorithmProvider(alg);
			}
			return out;
		}

		std::string MD5File(Static, std::string_view a_path)
		{
			return HashFile(a_path, REX::W32::BCRYPT_MD5_ALGORITHM);
		}

		std::string SHA1File(Static, std::string_view a_path)
		{
			return HashFile(a_path, REX::W32::BCRYPT_SHA1_ALGORITHM);
		}
	}

	void RegisterData(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetStringSetting", GetStringSetting);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetStringSetting", SetStringSetting);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetNumericGameSetting", GetNumericGameSetting);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetNumericGameSetting", SetNumericGameSetting);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetSessionTime", GetSessionTime, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTimeStamp", GetTimeStamp, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormDescription", GetFormDescription);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFormOverrideIndex", GetFormOverrideIndex);
		a_vm.BindNativeMethod(SCRIPT_NAME, "MD5File", MD5File, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SHA1File", SHA1File, true);
	}
}
