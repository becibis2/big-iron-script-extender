#pragma once

#include <REX/W32/KERNEL32.h>
#include <REX/W32/OLE32.h>
#include <REX/W32/SHELL32.h>

namespace BigIron::Paths
{
	// Folder holding Fallout4.exe.
	inline const std::filesystem::path& GameRoot()
	{
		static const std::filesystem::path root = [] {
			std::wstring buf(1024, L'\0');
			const auto   len = REX::W32::GetModuleFileNameW(nullptr, buf.data(), static_cast<std::uint32_t>(buf.size()));
			buf.resize(len);
			return std::filesystem::path(buf).parent_path();
		}();
		return root;
	}

	// Documents\My Games\Fallout4\F4SE
	inline std::filesystem::path LogDir()
	{
		static const std::filesystem::path dir = [] {
			wchar_t*              raw = nullptr;
			std::filesystem::path p;
			if (REX::W32::SHGetKnownFolderPath(REX::W32::FOLDERID_Documents, 0, nullptr, &raw) == 0 && raw) {
				p = std::filesystem::path(raw) / L"My Games" / L"Fallout4" / L"F4SE";
			}
			REX::W32::CoTaskMemFree(raw);
			return p;
		}();
		return dir;
	}

	// Resolves a script-supplied path relative to the game folder and refuses anything that
	// escapes it (absolute paths, "..", other drives). Returns nullopt if rejected.
	inline std::optional<std::filesystem::path> Sandbox(std::string_view a_relative)
	{
		if (a_relative.empty()) {
			return std::nullopt;
		}
		std::filesystem::path rel(std::u8string(a_relative.begin(), a_relative.end()));
		if (rel.is_absolute() || rel.has_root_name() || rel.has_root_directory()) {
			REX::WARN("Rejected absolute path \"{}\"", a_relative);
			return std::nullopt;
		}
		// Purely by name: asking Windows for the real path would give MO2's mod or overwrite folder
		// and reject every existing file. ':' covers drives and alternate streams; Windows drops
		// trailing dots and spaces, so ".. " would also mean "..".
		rel = rel.lexically_normal();
		for (const auto& part : rel) {
			const auto name = part.native();
			const bool dots = !name.empty() && name.find_first_not_of(L". ") == std::wstring::npos && name != L".";
			if (dots || name.find(L':') != std::wstring::npos) {
				REX::WARN("Rejected path outside the game folder \"{}\"", a_relative);
				return std::nullopt;
			}
		}
		return (GameRoot() / rel).lexically_normal();
	}
}
