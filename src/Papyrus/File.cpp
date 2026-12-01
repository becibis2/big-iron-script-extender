// File and INI access, ported from JIP LN (functions_ln/ln_fn_utility.h,
// functions_jip/jip_fn_utility.h) and JohnnyGuitar (fn_utility.cpp).
//
// Path rules follow JIP:
//   FileExists / GetFilesInFolder / GetFoldersInFolder  -> relative to Data\
//   ReadStringFromFile / WriteStringToFile               -> relative to the game folder
//   INI functions                                        -> Data\Config\<file>.ini
// '/' and '\' are both accepted. Unlike JIP, nothing may escape the game folder.
#include "Paths.h"
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		std::mutex g_fileLock;

		std::optional<std::filesystem::path> DataPath(std::string_view a_relative)
		{
			return Paths::Sandbox("Data/" + std::string(a_relative));
		}

		std::vector<std::string> ReadLines(const std::filesystem::path& a_path)
		{
			std::vector<std::string> lines;
			std::ifstream            in(a_path);
			for (std::string line; std::getline(in, line);) {
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}
				lines.push_back(std::move(line));
			}
			return lines;
		}

		bool IEquals(std::string_view a, std::string_view b)
		{
			return a.size() == b.size() &&
			       std::equal(a.begin(), a.end(), b.begin(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
		}

		std::string_view Trim(std::string_view s)
		{
			const auto b = s.find_first_not_of(" \t");
			if (b == std::string_view::npos) {
				return {};
			}
			const auto e = s.find_last_not_of(" \t");
			return s.substr(b, e - b + 1);
		}

		// Windows FindFirstFile-style wildcard: '*' any run, '?' one char, case-insensitive.
		bool WildcardMatch(std::string_view a_pattern, std::string_view a_name)
		{
			std::size_t p = 0, n = 0, star = std::string_view::npos, mark = 0;
			while (n < a_name.size()) {
				if (p < a_pattern.size() && (a_pattern[p] == '?' || std::tolower(static_cast<unsigned char>(a_pattern[p])) == std::tolower(static_cast<unsigned char>(a_name[n])))) {
					++p, ++n;
				} else if (p < a_pattern.size() && a_pattern[p] == '*') {
					star = p++;
					mark = n;
				} else if (star != std::string_view::npos) {
					p = star + 1;
					n = ++mark;
				} else {
					return false;
				}
			}
			while (p < a_pattern.size() && a_pattern[p] == '*') {
				++p;
			}
			return p == a_pattern.size();
		}

		// ---- INI ---------------------------------------------------------------------------

		// JIP GetINIPath: Data\Config\<file>, with the extension after the last '.' replaced by
		// "ini" (or ".ini" appended). JIP falls back to the calling mod's name when no file is
		// given; Papyrus natives can't see the caller's plugin, so Big Iron requires the file.
		std::optional<std::filesystem::path> IniPath(std::string_view a_file)
		{
			if (a_file.empty()) {
				REX::WARN("INI functions need a file name");
				return std::nullopt;
			}
			std::string name(a_file);
			std::ranges::replace(name, '/', '\\');
			const auto dot = name.find_last_of('.');
			const auto slash = name.find_last_of('\\');
			if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) {
				name.resize(dot + 1);
				name += "ini";
			} else {
				name += ".ini";
			}
			return Paths::Sandbox("Data\\Config\\" + name);
		}

		// JIP GetValueDelim: "Section:Key", also accepting '/' or '\' as the separator.
		std::optional<std::pair<std::string, std::string>> SplitSectionKey(std::string_view a_valueName)
		{
			const auto delim = a_valueName.find_first_of(":/\\");
			if (delim == std::string_view::npos) {
				REX::WARN("INI value name \"{}\" needs the form Section:Key", a_valueName);
				return std::nullopt;
			}
			return std::make_pair(std::string(Trim(a_valueName.substr(0, delim))), std::string(Trim(a_valueName.substr(delim + 1))));
		}

		struct IniSection
		{
			std::size_t header;  // line index of [section]
			std::size_t end;     // one past the last line belonging to it
		};

		std::optional<IniSection> FindSection(const std::vector<std::string>& a_lines, std::string_view a_section)
		{
			for (std::size_t i = 0; i < a_lines.size(); ++i) {
				const auto line = Trim(a_lines[i]);
				if (!line.starts_with('[')) {
					continue;
				}
				const auto close = line.find(']');
				if (close == std::string_view::npos || !IEquals(Trim(line.substr(1, close - 1)), a_section)) {
					continue;
				}
				std::size_t end = i + 1;
				for (std::size_t j = i + 1; j < a_lines.size(); ++j) {
					const auto l = Trim(a_lines[j]);
					if (l.starts_with('[')) {
						break;
					}
					if (!l.empty()) {
						end = j + 1;
					}
				}
				return IniSection{ i, end };
			}
			return std::nullopt;
		}

		// Returns [key, value] pairs of a section's lines, skipping comments.
		std::optional<std::pair<std::string, std::string>> ParseKeyLine(std::string_view a_line)
		{
			const auto line = Trim(a_line);
			if (line.empty() || line.starts_with(';') || line.starts_with('#')) {
				return std::nullopt;
			}
			const auto eq = line.find('=');
			if (eq == std::string_view::npos) {
				return std::nullopt;
			}
			return std::make_pair(std::string(Trim(line.substr(0, eq))), std::string(Trim(line.substr(eq + 1))));
		}

		std::optional<std::string> IniRead(std::string_view a_valueName, std::string_view a_file)
		{
			const auto path = IniPath(a_file);
			const auto sk = SplitSectionKey(a_valueName);
			if (!path || !sk) {
				return std::nullopt;
			}
			std::scoped_lock lock(g_fileLock);
			const auto       lines = ReadLines(*path);
			const auto       sec = FindSection(lines, sk->first);
			if (!sec) {
				return std::nullopt;
			}
			for (std::size_t i = sec->header + 1; i < sec->end; ++i) {
				if (const auto kv = ParseKeyLine(lines[i]); kv && IEquals(kv->first, sk->second)) {
					return kv->second;
				}
			}
			return std::nullopt;
		}

		bool WriteLines(const std::filesystem::path& a_path, const std::vector<std::string>& a_lines)
		{
			std::error_code ec;
			std::filesystem::create_directories(a_path.parent_path(), ec);
			std::ofstream out(a_path, std::ios::trunc);
			for (const auto& l : a_lines) {
				out << l << '\n';
			}
			return static_cast<bool>(out);
		}

		// Sets (a_value) or removes (nullopt) Section:Key.
		bool IniWrite(std::string_view a_valueName, std::string_view a_file, std::optional<std::string> a_value)
		{
			const auto path = IniPath(a_file);
			const auto sk = SplitSectionKey(a_valueName);
			if (!path || !sk || sk->first.empty() || sk->second.empty()) {
				return false;
			}
			std::scoped_lock lock(g_fileLock);
			auto             lines = ReadLines(*path);
			const auto       sec = FindSection(lines, sk->first);
			const auto       newLine = a_value ? std::format("{}={}", sk->second, *a_value) : std::string{};

			if (sec) {
				for (std::size_t i = sec->header + 1; i < sec->end; ++i) {
					if (const auto kv = ParseKeyLine(lines[i]); kv && IEquals(kv->first, sk->second)) {
						if (a_value) {
							lines[i] = newLine;
						} else {
							lines.erase(lines.begin() + i);
						}
						return WriteLines(*path, lines);
					}
				}
				if (!a_value) {
					return false;
				}
				lines.insert(lines.begin() + sec->end, newLine);
			} else {
				if (!a_value) {
					return false;
				}
				if (!lines.empty() && !lines.back().empty()) {
					lines.emplace_back();
				}
				lines.push_back(std::format("[{}]", sk->first));
				lines.push_back(newLine);
			}
			return WriteLines(*path, lines);
		}

		// JIP FltToStr-like: shortest form that round-trips, no trailing zeros.
		std::string FormatFloat(double a_value)
		{
			return std::format("{}", a_value);
		}

		// ---- natives --------------------------------------------------------------------

		// JIP: path is relative to Data\. abIsFolder checks for a folder instead of a file.
		bool FileExists(Static, std::string_view a_path, bool a_isFolder)
		{
			const auto      p = DataPath(a_path);
			std::error_code ec;
			if (!p) {
				return false;
			}
			return a_isFolder ? std::filesystem::is_directory(*p, ec) : std::filesystem::is_regular_file(*p, ec);
		}

		// JIP: relative to the game folder. aiStartLine is 1-based (<= 1 = from the top);
		// aiLineCount -1 reads to the end, 0 reads nothing.
		std::string ReadStringFromFile(Static, std::string_view a_path, std::int32_t a_startLine, std::int32_t a_lineCount)
		{
			if (a_lineCount == 0) {
				return {};
			}
			const auto p = Paths::Sandbox(a_path);
			if (!p) {
				return {};
			}
			std::scoped_lock  lock(g_fileLock);
			const auto        lines = ReadLines(*p);
			const std::size_t first = a_startLine > 1 ? static_cast<std::size_t>(a_startLine - 1) : 0;
			const std::size_t last = a_lineCount > 0 ? std::min(lines.size(), first + a_lineCount) : lines.size();
			std::string       out;
			for (std::size_t i = first; i < last; ++i) {
				if (i > first) {
					out += '\n';
				}
				out += lines[i];
			}
			return out;
		}

		// JIP: relative to the game folder.
		bool WriteStringToFile(Static, std::string_view a_path, std::string_view a_text, bool a_append)
		{
			const auto p = Paths::Sandbox(a_path);
			if (!p) {
				return false;
			}
			std::scoped_lock lock(g_fileLock);
			std::error_code  ec;
			std::filesystem::create_directories(p->parent_path(), ec);
			std::ofstream out(*p, a_append ? std::ios::app : std::ios::trunc);
			out << a_text;
			return static_cast<bool>(out);
		}

		std::vector<std::string> ListFolder(std::string_view a_path, std::string_view a_filter, bool a_dirs)
		{
			std::vector<std::string> out;
			const auto               p = DataPath(a_path);
			std::error_code          ec;
			if (!p || !std::filesystem::is_directory(*p, ec)) {
				return out;
			}
			const std::string_view filter = a_filter.empty() ? "*"sv : a_filter;
			for (const auto& entry : std::filesystem::directory_iterator(*p, ec)) {
				if (entry.is_directory(ec) != a_dirs) {
					continue;
				}
				auto name = entry.path().filename().string();
				if (!WildcardMatch(filter, name)) {
					continue;
				}
				out.push_back(std::move(name));
				if (out.size() >= 128) {  // Papyrus array limit
					break;
				}
			}
			return out;
		}

		// JIP: folder relative to Data\, filter is a wildcard such as "*.esp" (default "*").
		std::vector<std::string> GetFilesInFolder(Static, std::string_view a_path, std::string_view a_filter)
		{
			return ListFolder(a_path, a_filter, false);
		}

		std::vector<std::string> GetFoldersInFolder(Static, std::string_view a_path, std::string_view a_filter)
		{
			return ListFolder(a_path, a_filter, true);
		}

		// JIP returns 0 for a missing key; afDefault is a Big Iron addition.
		float GetINIFloat(Static, std::string_view a_valueName, std::string_view a_file, float a_default)
		{
			const auto v = IniRead(a_valueName, a_file);
			if (!v || v->empty()) {
				return a_default;
			}
			try {
				return std::stof(*v);
			} catch (...) {
				return a_default;
			}
		}

		std::string GetINIString(Static, std::string_view a_valueName, std::string_view a_file, std::string_view a_default)
		{
			return IniRead(a_valueName, a_file).value_or(std::string(a_default));
		}

		bool SetINIFloat(Static, std::string_view a_valueName, float a_value, std::string_view a_file)
		{
			return IniWrite(a_valueName, a_file, FormatFloat(a_value));
		}

		bool SetINIString(Static, std::string_view a_valueName, std::string_view a_value, std::string_view a_file)
		{
			return IniWrite(a_valueName, a_file, std::string(a_value));
		}

		bool RemoveINIKey(Static, std::string_view a_valueName, std::string_view a_file)
		{
			return IniWrite(a_valueName, a_file, std::nullopt);
		}

		// JIP returns a string map; Papyrus has none, so this returns "Key=Value" strings.
		std::vector<std::string> GetINISection(Static, std::string_view a_section, std::string_view a_file)
		{
			std::vector<std::string> out;
			const auto               path = IniPath(a_file);
			if (!path) {
				return out;
			}
			std::scoped_lock lock(g_fileLock);
			const auto       lines = ReadLines(*path);
			if (const auto sec = FindSection(lines, a_section)) {
				for (std::size_t i = sec->header + 1; i < sec->end && out.size() < 128; ++i) {
					if (const auto kv = ParseKeyLine(lines[i])) {
						out.push_back(kv->first + "=" + kv->second);
					}
				}
			}
			return out;
		}

		std::vector<std::string> GetINISectionNames(Static, std::string_view a_file)
		{
			std::vector<std::string> out;
			const auto               path = IniPath(a_file);
			if (!path) {
				return out;
			}
			std::scoped_lock lock(g_fileLock);
			for (const auto& l : ReadLines(*path)) {
				const auto line = Trim(l);
				if (line.starts_with('[')) {
					if (const auto close = line.find(']'); close != std::string_view::npos) {
						out.emplace_back(Trim(line.substr(1, close - 1)));
						if (out.size() >= 128) {
							break;
						}
					}
				}
			}
			return out;
		}

		bool RemoveINISection(Static, std::string_view a_section, std::string_view a_file)
		{
			const auto path = IniPath(a_file);
			if (!path) {
				return false;
			}
			std::scoped_lock lock(g_fileLock);
			auto             lines = ReadLines(*path);
			const auto       sec = FindSection(lines, a_section);
			if (!sec) {
				return false;
			}
			lines.erase(lines.begin() + sec->header, lines.begin() + sec->end);
			return WriteLines(*path, lines);
		}

		// JIP SetINISection: replaces a section's contents with "Key=Value" lines (JIP takes a
		// string map; Papyrus passes an array). The section is created if missing.
		bool SetINISection(Static, std::string_view a_section, std::vector<std::string> a_pairs, std::string_view a_file)
		{
			const auto path = IniPath(a_file);
			if (!path || a_section.empty()) {
				return false;
			}
			std::vector<std::string> body;
			for (const auto& kv : a_pairs) {
				const auto parsed = ParseKeyLine(kv);
				if (!parsed || parsed->first.empty()) {
					return false;
				}
				body.push_back(parsed->first + "=" + parsed->second);
			}
			std::scoped_lock lock(g_fileLock);
			auto             lines = ReadLines(*path);
			if (const auto sec = FindSection(lines, a_section)) {
				lines.erase(lines.begin() + sec->header + 1, lines.begin() + sec->end);
				lines.insert(lines.begin() + sec->header + 1, body.begin(), body.end());
			} else {
				if (!lines.empty() && !lines.back().empty()) {
					lines.emplace_back();
				}
				lines.push_back(std::format("[{}]", a_section));
				lines.insert(lines.end(), body.begin(), body.end());
			}
			return WriteLines(*path, lines);
		}

		// JIP Read/WriteArrayToFile handle NVSE arrays as delimited columns. Papyrus arrays hold
		// one type, so Big Iron stores one string per line. Paths are relative to the game folder.
		std::vector<std::string> ReadArrayFromFile(Static, std::string_view a_path)
		{
			std::vector<std::string> out;
			const auto               p = Paths::Sandbox(a_path);
			if (!p) {
				return out;
			}
			std::scoped_lock lock(g_fileLock);
			for (auto& line : ReadLines(*p)) {
				out.push_back(std::move(line));
				if (out.size() >= 128) {
					break;
				}
			}
			return out;
		}

		bool WriteArrayToFile(Static, std::string_view a_path, std::vector<std::string> a_lines, bool a_append)
		{
			const auto p = Paths::Sandbox(a_path);
			if (!p) {
				return false;
			}
			std::scoped_lock lock(g_fileLock);
			std::error_code  ec;
			std::filesystem::create_directories(p->parent_path(), ec);
			std::ofstream out(*p, a_append ? std::ios::app : std::ios::trunc);
			for (const auto& l : a_lines) {
				out << l << '\n';
			}
			return static_cast<bool>(out);
		}

		// JohnnyGuitar: ".dll" is always appended; by default only DLLs loaded from inside
		// the game folder count, unless abCheckOutsideGameFolder is true.
		bool IsDLLLoaded(Static, std::string_view a_dll, bool a_checkOutsideGameFolder)
		{
			const std::string name = std::string(a_dll) + ".dll";
			const auto        module = REX::W32::GetModuleHandleA(name.c_str());
			if (!module) {
				return false;
			}
			if (a_checkOutsideGameFolder) {
				return true;
			}
			std::wstring buf(1024, L'\0');
			buf.resize(REX::W32::GetModuleFileNameW(module, buf.data(), static_cast<std::uint32_t>(buf.size())));
			std::wstring root = Paths::GameRoot().wstring();
			auto lower = [](std::wstring s) { std::ranges::transform(s, s.begin(), ::towlower); return s; };
			return lower(buf).starts_with(lower(root));
		}

		// JIP writes "Mod Logs\<plugin>.log" in the game folder for the calling plugin.
		// Papyrus can't see the caller's plugin, so the name is passed in, and the log goes
		// where Fallout 4 logs live: Documents\My Games\Fallout4\F4SE\BigIron_<name>.log.
		// aiIndent (JIP's indent level) prefixes that many spaces, capped at 40.
		void ModLogPrint(Static, std::string_view a_modName, std::string_view a_text, std::int32_t a_indent)
		{
			std::string mod(a_modName);
			std::erase_if(mod, [](char c) { return !(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'); });
			if (mod.empty()) {
				mod = "Default";
			}
			const auto dir = Paths::LogDir();
			if (dir.empty()) {
				return;
			}
			std::scoped_lock lock(g_fileLock);
			std::error_code  ec;
			std::filesystem::create_directories(dir, ec);
			std::ofstream out(dir / std::format("BigIron_{}.log", mod), std::ios::app);
			const auto    now = std::chrono::zoned_time{ std::chrono::current_zone(), std::chrono::system_clock::now() };
			out << std::format("[{:%Y-%m-%d %H:%M:%S}] ", now) << std::string(static_cast<std::size_t>(std::clamp(a_indent, 0, 40)), ' ') << a_text << '\n';
		}
	}

	void RegisterFile(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "FileExists", FileExists, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "ReadStringFromFile", ReadStringFromFile, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "WriteStringToFile", WriteStringToFile, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFilesInFolder", GetFilesInFolder, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetFoldersInFolder", GetFoldersInFolder, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetINIFloat", GetINIFloat, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetINIString", GetINIString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetINIFloat", SetINIFloat, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetINIString", SetINIString, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RemoveINIKey", RemoveINIKey, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetINISection", GetINISection, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetINISectionNames", GetINISectionNames, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "RemoveINISection", RemoveINISection, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetINISection", SetINISection, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "ReadArrayFromFile", ReadArrayFromFile, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "WriteArrayToFile", WriteArrayToFile, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "IsDLLLoaded", IsDLLLoaded, true);
		a_vm.BindNativeMethod(SCRIPT_NAME, "ModLogPrint", ModLogPrint, true);
	}
}
