// Weapon base-form data: the FO4 counterpart of JIP's per-field weapon getters/setters
// (GetWeaponSemiAutoFireDelay, GetWeaponImpulseDistance, ...), folded into one
// trait-numbered pair like JIP's *TraitNumeric functions.
//
// These read and write the base WEAP record. Weapon instances that carry their own
// instance data (modded guns) are not affected; use F4SE's InstanceData script for those.
// Changes are runtime only and reset when the game restarts.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		enum WeaponTrait : std::int32_t
		{
			kAttackDamage = 0,
			kAmmoCapacity = 1,
			kSpeed = 2,
			kReach = 3,
			kMinRange = 4,
			kMaxRange = 5,
			kAttackDelaySec = 6,
			kOutOfRangeDamageMult = 7,
			kSecondaryDamage = 8,
			kCriticalChargeBonus = 9,
			kCriticalDamageMult = 10,
			kWeight = 11,
			kValue = 12,
			kSoundLevelMult = 13,
			kAttackActionPointCost = 14,
			kFullPowerSeconds = 15,
			kMinPowerPerShot = 16,
			kReloadSpeed = 17,
			kAttackSeconds = 18,
			kAccuracyBonus = 19,
			kRank = 20,
			kDamageToWeaponMult = 21,
			// ranged data
			kFireSeconds = 22,
			kReloadSeconds = 23,
			kBoltChargeSeconds = 24,
			kSightedTransitionSeconds = 25,
			kNumProjectiles = 26,
		};

		template <class Fn>
		auto VisitTrait(RE::TESObjectWEAP::InstanceData& a_data, std::int32_t a_trait, Fn&& a_fn)
		{
			auto* ranged = a_data.rangedData;
			switch (a_trait) {
			case kAttackDamage: return a_fn(a_data.attackDamage);
			case kAmmoCapacity: return a_fn(a_data.ammoCapacity);
			case kSpeed: return a_fn(a_data.speed);
			case kReach: return a_fn(a_data.reach);
			case kMinRange: return a_fn(a_data.minRange);
			case kMaxRange: return a_fn(a_data.maxRange);
			case kAttackDelaySec: return a_fn(a_data.attackDelaySec);
			case kOutOfRangeDamageMult: return a_fn(a_data.outOfRangeDamageMult);
			case kSecondaryDamage: return a_fn(a_data.secondaryDamage);
			case kCriticalChargeBonus: return a_fn(a_data.criticalChargeBonus);
			case kCriticalDamageMult: return a_fn(a_data.criticalDamageMult);
			case kWeight: return a_fn(a_data.weight);
			case kValue: return a_fn(a_data.value);
			case kSoundLevelMult: return a_fn(a_data.soundLevelMult);
			case kAttackActionPointCost: return a_fn(a_data.attackActionPointCost);
			case kFullPowerSeconds: return a_fn(a_data.fullPowerSeconds);
			case kMinPowerPerShot: return a_fn(a_data.minPowerPerShot);
			case kReloadSpeed: return a_fn(a_data.reloadSpeed);
			case kAttackSeconds: return a_fn(a_data.attackSeconds);
			case kAccuracyBonus: return a_fn(a_data.accuracyBonus);
			case kRank: return a_fn(a_data.rank);
			case kDamageToWeaponMult: return a_fn(a_data.damageToWeaponMult);
			case kFireSeconds: if (ranged) { return a_fn(ranged->fireSeconds); } break;
			case kReloadSeconds: if (ranged) { return a_fn(ranged->reloadSeconds); } break;
			case kBoltChargeSeconds: if (ranged) { return a_fn(ranged->boltChargeSeconds); } break;
			case kSightedTransitionSeconds: if (ranged) { return a_fn(ranged->sightedTransitionSeconds); } break;
			case kNumProjectiles: if (ranged) { return a_fn(ranged->numProjectiles); } break;
			default: break;
			}
			return decltype(a_fn(a_data.speed)){};
		}

		float GetWeaponTraitNumeric(Static, RE::TESObjectWEAP* a_weapon, std::int32_t a_trait)
		{
			if (!a_weapon) {
				return 0.0f;
			}
			return VisitTrait(a_weapon->weaponData, a_trait, [](auto& a_field) -> float { return static_cast<float>(a_field); });
		}

		bool SetWeaponTraitNumeric(Static, RE::TESObjectWEAP* a_weapon, std::int32_t a_trait, float a_value)
		{
			if (!a_weapon) {
				return false;
			}
			return VisitTrait(a_weapon->weaponData, a_trait, [a_value](auto& a_field) -> bool {
				using T = std::remove_cvref_t<decltype(a_field)>;
				if constexpr (std::is_integral_v<T>) {
					const auto clamped = std::clamp(std::round(a_value),
						static_cast<float>(std::numeric_limits<T>::min()),
						static_cast<float>(std::numeric_limits<T>::max()));
					a_field = static_cast<T>(clamped);
				} else {
					a_field = static_cast<T>(a_value);
				}
				return true;
			});
		}

		std::int32_t GetWeaponFlags(Static, RE::TESObjectWEAP* a_weapon)
		{
			return a_weapon ? static_cast<std::int32_t>(a_weapon->weaponData.flags.underlying()) : 0;
		}

		void SetWeaponFlags(Static, RE::TESObjectWEAP* a_weapon, std::int32_t a_flags)
		{
			if (a_weapon) {
				a_weapon->weaponData.flags = static_cast<RE::WEAPON_FLAGS>(a_flags);
			}
		}

		// 0 hand-to-hand, 1 one-hand sword, 2 one-hand dagger, 3 one-hand axe, 4 one-hand mace,
		// 5 two-hand sword, 6 two-hand axe, 7 bow, 8 staff, 9 gun, 10 grenade, 11 mine.
		std::int32_t GetWeaponType(Static, RE::TESObjectWEAP* a_weapon)
		{
			return a_weapon ? static_cast<std::int32_t>(a_weapon->weaponData.type.underlying()) : -1;
		}

		RE::BGSProjectile* GetWeaponProjectile(Static, RE::TESObjectWEAP* a_weapon)
		{
			if (!a_weapon) {
				return nullptr;
			}
			return RE::TESObjectWEAP::GetProjectile(a_weapon, a_weapon->weaponData.ammo, std::addressof(a_weapon->weaponData));
		}

		RE::TESAmmo* GetWeaponAmmo(Static, RE::TESObjectWEAP* a_weapon)
		{
			return a_weapon ? a_weapon->weaponData.ammo : nullptr;
		}

		void SetWeaponAmmo(Static, RE::TESObjectWEAP* a_weapon, RE::TESAmmo* a_ammo)
		{
			if (a_weapon) {
				a_weapon->weaponData.ammo = a_ammo;
			}
		}

		// Approximation of JIP CalculateShotsPerSec from the base record only. JIP's version is
		// called on an actor and times the actor's attack animation (semi-auto) or uses
		// fireRate * animMult^2 (automatic), including weapon-mod effects; the FO4 animation
		// side is not ported yet.
		float CalculateShotsPerSec(Static, RE::TESObjectWEAP* a_weapon)
		{
			if (!a_weapon) {
				return 0.0f;
			}
			const auto& data = a_weapon->weaponData;
			if (data.rangedData && data.rangedData->fireSeconds > 0.0f) {
				return 1.0f / data.rangedData->fireSeconds;
			}
			return data.attackSeconds > 0.0f ? 1.0f / data.attackSeconds : 0.0f;
		}
	}

	void RegisterWeapons(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponTraitNumeric", GetWeaponTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponTraitNumeric", SetWeaponTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponFlags", GetWeaponFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponFlags", SetWeaponFlags);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponType", GetWeaponType);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponProjectile", GetWeaponProjectile);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponAmmo", GetWeaponAmmo);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponAmmo", SetWeaponAmmo);
		a_vm.BindNativeMethod(SCRIPT_NAME, "CalculateShotsPerSec", CalculateShotsPerSec);
	}
}
