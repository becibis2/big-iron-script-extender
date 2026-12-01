// String helpers: JIP GetStringHash, sv_RegexMatch / sv_RegexReplace / sv_RegexSearch.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		std::optional<std::regex> Compile(std::string_view a_pattern)
		{
			try {
				return std::regex(a_pattern.begin(), a_pattern.end(), std::regex::ECMAScript);
			} catch (const std::regex_error& e) {
				REX::WARN("Bad regex \"{}\": {}", a_pattern, e.what());
				return std::nullopt;
			}
		}

		// Bit-exact port of JIP LN's StrHashCS / StrHashCI (internal/containers.cpp), so a
		// hash matches the one the NVSE function returns for the same string. Bytes are
		// taken 4 at a time; each is shifted left by 4, 12, 20, 0 in turn, subtracted, and
		// the running value multiplied by 31. JIP is case-insensitive unless asked otherwise,
		// folding only ASCII A-Z.
		std::int32_t GetStringHash(Static, std::string_view a_str, bool a_caseSensitive)
		{
			if (a_str.empty()) {
				return 0;
			}
			constexpr std::array<std::uint32_t, 4> kShifts{ 4, 12, 20, 0 };
			std::uint32_t                          h = 0xD39CA509u;
			std::size_t                            i = 0;
			for (unsigned char c : a_str) {
				if (c == 0) {
					break;
				}
				if (!a_caseSensitive && c >= 'A' && c <= 'Z') {
					c = static_cast<unsigned char>(c + ('a' - 'A'));
				}
				h -= static_cast<std::uint32_t>(c) << kShifts[i++ & 3];
				h = (h << 5) - h;
			}
			return static_cast<std::int32_t>(h);
		}

		bool sv_RegexMatch(Static, std::string_view a_str, std::string_view a_pattern)
		{
			const auto re = Compile(a_pattern);
			return re && std::regex_match(a_str.begin(), a_str.end(), *re);
		}

		std::string sv_RegexReplace(Static, std::string_view a_str, std::string_view a_pattern, std::string_view a_replacement)
		{
			const auto re = Compile(a_pattern);
			if (!re) {
				return std::string(a_str);
			}
			return std::regex_replace(std::string(a_str), *re, std::string(a_replacement));
		}

		// Returns every match of the pattern (the whole match, not capture groups).
		std::vector<std::string> sv_RegexSearch(Static, std::string_view a_str, std::string_view a_pattern)
		{
			std::vector<std::string> out;
			const auto               re = Compile(a_pattern);
			if (!re) {
				return out;
			}
			const std::string s(a_str);
			for (auto it = std::sregex_iterator(s.begin(), s.end(), *re); it != std::sregex_iterator(); ++it) {
				out.push_back(it->str());
				if (out.size() >= 128) {  // Papyrus arrays cap at 128 elements
					break;
				}
			}
			return out;
		}
	}

	void RegisterString(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetStringHash", GetStringHash, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "sv_RegexMatch", sv_RegexMatch, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "sv_RegexReplace", sv_RegexReplace, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "sv_RegexSearch", sv_RegexSearch, true);
	}
}
