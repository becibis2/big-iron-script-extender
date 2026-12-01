// Reference and actor helpers: JIP GetDistance2D / GetDistance3D / GetCurrentAmmoRounds /
// GetGameDifficulty / GetTeammateCount, JG GetLinearVelocity, JIP-style GetConsoleRef.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		// JIP TESObjectREFR::GetInSameCellOrWorld: same interior cell, or both in exterior
		// cells of the same worldspace.
		bool InSameCellOrWorld(const RE::TESObjectREFR* a_lhs, const RE::TESObjectREFR* a_rhs)
		{
			const auto c1 = a_lhs->parentCell, c2 = a_rhs->parentCell;
			if (!c1 || !c2) {
				return false;
			}
			if (c1 == c2) {
				return true;
			}
			return c1->IsExterior() && c2->IsExterior() && c1->worldSpace && c1->worldSpace == c2->worldSpace;
		}

		// As JIP: FLT_MAX when either ref is None or they are not in the same cell/world.
		float GetDistance2D(Static, RE::TESObjectREFR* a_from, RE::TESObjectREFR* a_to)
		{
			if (!a_from || !a_to || !InSameCellOrWorld(a_from, a_to)) {
				return std::numeric_limits<float>::max();
			}
			const auto a = a_from->GetPosition(), b = a_to->GetPosition();
			return std::hypot(b.x - a.x, b.y - a.y);
		}

		float GetDistance3D(Static, RE::TESObjectREFR* a_from, RE::TESObjectREFR* a_to)
		{
			if (!a_from || !a_to || !InSameCellOrWorld(a_from, a_to)) {
				return std::numeric_limits<float>::max();
			}
			const auto a = a_from->GetPosition(), b = a_to->GetPosition();
			const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
			return std::sqrt(dx * dx + dy * dy + dz * dz);
		}

		// [x, y, z] in game units per second, of the reference as a whole. JohnnyGuitar's
		// version instead reads one named node's Havok rigid body; FO4 uses hknp bodies, so
		// that per-node form is still planned.
		std::vector<float> GetLinearVelocity(Static, RE::TESObjectREFR* a_ref)
		{
			if (!a_ref) {
				return { 0.0f, 0.0f, 0.0f };
			}
			RE::NiPoint3 v{};
			a_ref->GetLinearVelocity(v);
			return { v.x, v.y, v.z };
		}

		// Rounds left in the magazine of the actor's equipped weapon. JIP returns 0 when there
		// is no ammo info.
		std::int32_t GetCurrentAmmoRounds(Static, RE::Actor* a_actor)
		{
			if (!a_actor) {
				return 0;
			}
			RE::BGSEquipIndex index{};
			index.index = 0;
			return static_cast<std::int32_t>(a_actor->GetCurrentAmmoCount(index));
		}

		// 0 very easy ... 4 very hard, 5 survival.
		std::int32_t GetGameDifficulty(Static)
		{
			const auto player = RE::PlayerCharacter::GetSingleton();
			return player ? static_cast<std::int32_t>(player->GetDifficultyLevel()) : -1;
		}

		std::int32_t GetTeammateCount(Static)
		{
			const auto player = RE::PlayerCharacter::GetSingleton();
			return player ? static_cast<std::int32_t>(player->teammateCount) : 0;
		}

		// The reference currently selected in the ~ console, or None.
		RE::TESObjectREFR* GetConsoleRef(Static)
		{
			const auto ref = RE::Console::GetCurrentPickREFR().get();
			return ref.get();
		}
	}

	void RegisterRefs(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetDistance2D", GetDistance2D);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetDistance3D", GetDistance3D);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetLinearVelocity", GetLinearVelocity);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetCurrentAmmoRounds", GetCurrentAmmoRounds);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetGameDifficulty", GetGameDifficulty);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetTeammateCount", GetTeammateCount);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetConsoleRef", GetConsoleRef);
	}
}
