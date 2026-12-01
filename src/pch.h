#pragma once

#include <RE/Fallout.h>
#include <F4SE/F4SE.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <format>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <regex>
#include <shared_mutex>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

using namespace std::literals;

namespace BigIron
{
	inline constexpr auto SCRIPT_NAME = "BigIron"sv;
	inline constexpr std::int32_t API_VERSION = 1;

	using VM = RE::BSScript::IVirtualMachine;
	using Static = std::monostate;
}
