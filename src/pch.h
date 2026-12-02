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

// CommonLibF4 gives Actor no TYPE_ID of its own, so it inherits ObjectReference's and natives
// that use Actor fail to bind.
namespace RE::BSScript
{
	template <>
	[[nodiscard]] constexpr std::uint32_t GetVMTypeID<RE::Actor>() noexcept
	{
		return static_cast<std::uint32_t>(kActor);
	}
}

namespace BigIron
{
	inline constexpr auto SCRIPT_NAME = "BigIron"sv;
	inline constexpr std::int32_t API_VERSION = 1;

	using VM = RE::BSScript::IVirtualMachine;
	using Static = std::monostate;
}
