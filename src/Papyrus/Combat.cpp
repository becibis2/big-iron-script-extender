// Projectiles, explosions, ammo and more weapon data, ported from JIP LN
// (functions_jip/jip_fn_projectile.h, jip_fn_explosion.h, jip_fn_ammo.h, jip_fn_weapon.h).
//
// JIP's *TraitNumeric IDs index New Vegas record fields; Fallout 4's records differ, so Big
// Iron numbers FO4's fields (listed in BigIron.psc). Flag functions take a bit number, as in
// JIP. Everything edits base records at runtime only: re-apply on game load.
#include "Papyrus/Registry.h"

namespace BigIron::Papyrus
{
	namespace
	{
		template <class T>
		T* Cast(RE::TESForm* a_form)
		{
			return a_form ? a_form->As<T>() : nullptr;
		}

		// Reads/writes one numeric field of any arithmetic type through a float.
		template <class F>
		float ReadNum(const F& a_field)
		{
			if constexpr (std::is_enum_v<F>) {
				return static_cast<float>(std::to_underlying(a_field));
			} else {
				return static_cast<float>(a_field);
			}
		}

		template <class F>
		void WriteNum(F& a_field, float a_value)
		{
			if constexpr (std::is_floating_point_v<F>) {
				a_field = a_value;
			} else if constexpr (std::is_enum_v<F>) {
				a_field = static_cast<F>(std::lround(a_value));
			} else {
				const auto v = std::clamp(std::round(a_value),
					static_cast<float>(std::numeric_limits<F>::min()), static_cast<float>(std::numeric_limits<F>::max()));
				a_field = static_cast<F>(v);
			}
		}

		bool GetBit(std::uint32_t a_flags, std::int32_t a_bit)
		{
			return a_bit >= 0 && a_bit <= 31 && (a_flags & (1u << a_bit));
		}

		bool SetBit(std::uint32_t& a_flags, std::int32_t a_bit, bool a_value)
		{
			if (a_bit < 0 || a_bit > 31) {
				return false;
			}
			a_value ? (a_flags |= (1u << a_bit)) : (a_flags &= ~(1u << a_bit));
			return true;
		}

		RE::BGSSoundDescriptorForm* AsSound(RE::TESForm* a_form) { return Cast<RE::BGSSoundDescriptorForm>(a_form); }

		// ---- projectiles -------------------------------------------------------------------
		// 0 gravity, 1 speed, 2 range, 3 explosion proximity, 4 explosion timer,
		// 5 muzzle flash duration, 6 fade out time, 7 force, 8 cone spread,
		// 9 collision radius, 10 lifetime, 11 relaunch interval, 12 tracer frequency.
		template <class Fn>
		auto VisitProjectile(RE::BGSProjectileData& d, std::int32_t a_trait, Fn&& fn)
		{
			switch (a_trait) {
			case 0: return fn(d.gravity);
			case 1: return fn(d.speed);
			case 2: return fn(d.range);
			case 3: return fn(d.explosionProximity);
			case 4: return fn(d.explosionTimer);
			case 5: return fn(d.muzzleFlashDuration);
			case 6: return fn(d.fadeOutTime);
			case 7: return fn(d.force);
			case 8: return fn(d.coneSpread);
			case 9: return fn(d.collisionRadius);
			case 10: return fn(d.lifetime);
			case 11: return fn(d.relaunchInterval);
			case 12: return fn(d.tracerFrequency);
			default: return decltype(fn(d.speed)){};
			}
		}

		float GetProjectileTraitNumeric(Static, RE::BGSProjectile* a_proj, std::int32_t a_trait)
		{
			return a_proj ? VisitProjectile(a_proj->data, a_trait, [](auto& f) -> float { return ReadNum(f); }) : 0.0f;
		}

		bool SetProjectileTraitNumeric(Static, RE::BGSProjectile* a_proj, std::int32_t a_trait, float a_value)
		{
			return a_proj && VisitProjectile(a_proj->data, a_trait, [a_value](auto& f) -> bool { WriteNum(f, a_value); return true; });
		}

		bool GetProjectileFlag(Static, RE::BGSProjectile* a_proj, std::int32_t a_bit)
		{
			return a_proj && GetBit(a_proj->data.flags, a_bit);
		}

		bool SetProjectileFlag(Static, RE::BGSProjectile* a_proj, std::int32_t a_bit, bool a_value)
		{
			return a_proj && SetBit(a_proj->data.flags, a_bit, a_value);
		}

		RE::TESForm* GetProjectileExplosion(Static, RE::BGSProjectile* a_proj) { return a_proj ? a_proj->data.explosionType : nullptr; }
		RE::TESForm* GetProjectileLight(Static, RE::BGSProjectile* a_proj) { return a_proj ? a_proj->data.light : nullptr; }
		RE::TESForm* GetProjectileMuzzleFlash(Static, RE::BGSProjectile* a_proj) { return a_proj ? a_proj->data.muzzleFlashLight : nullptr; }
		RE::TESForm* GetProjectileSound(Static, RE::BGSProjectile* a_proj) { return a_proj ? a_proj->data.activeSoundLoop : nullptr; }
		RE::TESForm* GetProjectileDefaultWeapon(Static, RE::BGSProjectile* a_proj) { return a_proj ? a_proj->data.defaultWeaponSource : nullptr; }

		// Each setter takes None to clear and rejects a form of the wrong type.
		bool SetProjectileExplosion(Static, RE::BGSProjectile* a_proj, RE::TESForm* a_form)
		{
			const auto e = Cast<RE::BGSExplosion>(a_form);
			if (!a_proj || (a_form && !e)) {
				return false;
			}
			a_proj->data.explosionType = e;
			return true;
		}

		bool SetProjectileLight(Static, RE::BGSProjectile* a_proj, RE::TESForm* a_form)
		{
			const auto l = Cast<RE::TESObjectLIGH>(a_form);
			if (!a_proj || (a_form && !l)) {
				return false;
			}
			a_proj->data.light = l;
			return true;
		}

		bool SetProjectileMuzzleFlash(Static, RE::BGSProjectile* a_proj, RE::TESForm* a_form)
		{
			const auto l = Cast<RE::TESObjectLIGH>(a_form);
			if (!a_proj || (a_form && !l)) {
				return false;
			}
			a_proj->data.muzzleFlashLight = l;
			return true;
		}

		bool SetProjectileSound(Static, RE::BGSProjectile* a_proj, RE::TESForm* a_form)
		{
			const auto s = AsSound(a_form);
			if (!a_proj || (a_form && !s)) {
				return false;
			}
			a_proj->data.activeSoundLoop = s;
			return true;
		}

		// ---- explosions --------------------------------------------------------------------
		// 0 force, 1 damage, 2 inner radius, 3 outer radius, 4 image space radius,
		// 5 vertical offset mult, 6 projectile spread, 7 projectile count,
		// 8 placed object fade delay, 9 sound level, 10 stagger magnitude.
		template <class Fn>
		auto VisitExplosion(RE::BGSExplosionData& d, std::int32_t a_trait, Fn&& fn)
		{
			switch (a_trait) {
			case 0: return fn(d.force);
			case 1: return fn(d.damage);
			case 2: return fn(d.innerRadius);
			case 3: return fn(d.outerRadius);
			case 4: return fn(d.imageSpaceRadius);
			case 5: return fn(d.verticalOffsetMult);
			case 6: return fn(d.projectileSpread);
			case 7: return fn(d.projectileCount);
			case 8: return fn(d.placedObjectFadeDelay);
			default: return decltype(fn(d.force)){};
			}
		}

		float GetExplosionTraitNumeric(Static, RE::TESForm* a_expl, std::int32_t a_trait)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			if (!e) {
				return 0.0f;
			}
			if (a_trait == 9) {
				return static_cast<float>(e->data.soundLevel.underlying());
			}
			if (a_trait == 10) {
				return static_cast<float>(e->data.staggerMagnitude.underlying());
			}
			return VisitExplosion(e->data, a_trait, [](auto& f) -> float { return ReadNum(f); });
		}

		bool SetExplosionTraitNumeric(Static, RE::TESForm* a_expl, std::int32_t a_trait, float a_value)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			if (!e) {
				return false;
			}
			if (a_trait == 9) {
				e->data.soundLevel = static_cast<RE::SOUND_LEVEL>(std::clamp<long>(std::lround(a_value), 0, 4));
				return true;
			}
			if (a_trait == 10) {
				e->data.staggerMagnitude = static_cast<RE::STAGGER_MAGNITUDE>(std::max<long>(0, std::lround(a_value)));
				return true;
			}
			return VisitExplosion(e->data, a_trait, [a_value](auto& f) -> bool { WriteNum(f, a_value); return true; });
		}

		// 0 light, 1 sound 1, 2 sound 2, 3 impact data set, 4 placed object, 5 spawned projectile.
		RE::TESForm* GetExplosionTraitForm(Static, RE::TESForm* a_expl, std::int32_t a_trait)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			if (!e) {
				return nullptr;
			}
			switch (a_trait) {
			case 0: return e->data.light;
			case 1: return e->data.sound1;
			case 2: return e->data.sound2;
			case 3: return e->data.impactDataSet;
			case 4: return e->data.impactPlacedObject;
			case 5: return e->data.spawnProjectile;
			default: return nullptr;
			}
		}

		bool SetExplosionTraitForm(Static, RE::TESForm* a_expl, std::int32_t a_trait, RE::TESForm* a_form)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			if (!e) {
				return false;
			}
			auto assign = [a_form](auto*& a_field) -> bool {
				using T = std::remove_pointer_t<std::remove_reference_t<decltype(a_field)>>;
				const auto f = Cast<T>(a_form);
				if (a_form && !f) {
					return false;
				}
				a_field = f;
				return true;
			};
			switch (a_trait) {
			case 0: return assign(e->data.light);
			case 1: return assign(e->data.sound1);
			case 2: return assign(e->data.sound2);
			case 3: return assign(e->data.impactDataSet);
			case 4: return assign(e->data.impactPlacedObject);
			case 5: return assign(e->data.spawnProjectile);
			default: return false;
			}
		}

		bool GetExplosionFlag(Static, RE::TESForm* a_expl, std::int32_t a_bit)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			return e && GetBit(e->data.flags, a_bit);
		}

		bool SetExplosionFlag(Static, RE::TESForm* a_expl, std::int32_t a_bit, bool a_value)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			return e && SetBit(e->data.flags, a_bit, a_value);
		}

		// JIP SetExplosionSound sets the first sound.
		bool SetExplosionSound(Static, RE::TESForm* a_expl, RE::TESForm* a_sound)
		{
			const auto e = Cast<RE::BGSExplosion>(a_expl);
			const auto s = AsSound(a_sound);
			if (!e || (a_sound && !s)) {
				return false;
			}
			e->data.sound1 = s;
			return true;
		}

		// ---- ammo ---------------------------------------------------------------------------
		// 0 damage, 1 health (shots per casing item), 2 flags.
		float GetAmmoTraitNumeric(Static, RE::TESAmmo* a_ammo, std::int32_t a_trait)
		{
			if (!a_ammo) {
				return 0.0f;
			}
			switch (a_trait) {
			case 0: return a_ammo->data.damage;
			case 1: return static_cast<float>(a_ammo->data.health);
			case 2: return static_cast<float>(static_cast<std::uint8_t>(a_ammo->data.flags));
			default: return 0.0f;
			}
		}

		bool SetAmmoTraitNumeric(Static, RE::TESAmmo* a_ammo, std::int32_t a_trait, float a_value)
		{
			if (!a_ammo) {
				return false;
			}
			switch (a_trait) {
			case 0: a_ammo->data.damage = a_value; return true;
			case 1: WriteNum(a_ammo->data.health, a_value); return true;
			case 2: a_ammo->data.flags = static_cast<std::int8_t>(std::clamp<long>(std::lround(a_value), 0, 255)); return true;
			default: return false;
			}
		}

		bool SetAmmoProjectile(Static, RE::TESAmmo* a_ammo, RE::BGSProjectile* a_proj)
		{
			if (!a_ammo) {
				return false;
			}
			a_ammo->data.projectile = a_proj;
			return true;
		}

		std::string GetAmmoCasingModel(Static, RE::TESAmmo* a_ammo)
		{
			return a_ammo ? std::string(a_ammo->shellCasing.GetModel()) : std::string{};
		}

		// JIP SetAmmoCasing; FO4 stores a casing model path rather than a form.
		bool SetAmmoCasingModel(Static, RE::TESAmmo* a_ammo, std::string_view a_path)
		{
			if (!a_ammo) {
				return false;
			}
			a_ammo->shellCasing.SetModel(std::string(a_path).c_str());
			return true;
		}

		// ---- weapons --------------------------------------------------------------------------
		// 0 attack, 1 attack 2D, 2 attack loop, 3 attack fail (dry fire), 4 idle, 5 equip,
		// 6 unequip, 7 fast equip.
		RE::BGSSoundDescriptorForm** WeaponSoundSlot(RE::TESObjectWEAP* a_weap, std::int32_t a_type)
		{
			if (!a_weap) {
				return nullptr;
			}
			auto& d = a_weap->weaponData;
			switch (a_type) {
			case 0: return &d.attackSound;
			case 1: return &d.attackSound2D;
			case 2: return &d.attackLoop;
			case 3: return &d.attackFailSound;
			case 4: return &d.idleSound;
			case 5: return &d.equipSound;
			case 6: return &d.unEquipSound;
			case 7: return &d.fastEquipSound;
			default: return nullptr;
			}
		}

		RE::TESForm* GetWeaponSound(Static, RE::TESObjectWEAP* a_weap, std::int32_t a_type)
		{
			const auto slot = WeaponSoundSlot(a_weap, a_type);
			return slot ? *slot : nullptr;
		}

		bool SetWeaponSound(Static, RE::TESObjectWEAP* a_weap, std::int32_t a_type, RE::TESForm* a_sound)
		{
			const auto slot = WeaponSoundSlot(a_weap, a_type);
			const auto s = AsSound(a_sound);
			if (!slot || (a_sound && !s)) {
				return false;
			}
			*slot = s;
			return true;
		}

		// 0 loud, 1 normal, 2 silent, 3 very loud, 4 quiet.
		std::int32_t GetWeaponDetectionSoundLevel(Static, RE::TESObjectWEAP* a_weap)
		{
			return a_weap ? static_cast<std::int32_t>(a_weap->weaponData.soundLevel.underlying()) : -1;
		}

		bool SetWeaponDetectionSoundLevel(Static, RE::TESObjectWEAP* a_weap, std::int32_t a_level)
		{
			if (!a_weap || a_level < 0 || a_level > 4) {
				return false;
			}
			a_weap->weaponData.soundLevel = static_cast<RE::SOUND_LEVEL>(a_level);
			return true;
		}

		// 0 normal, 1 dismember only, 2 explode only, 3 no dismember or explode.
		std::int32_t GetWeaponOnHitSetting(Static, RE::TESObjectWEAP* a_weap)
		{
			return a_weap ? static_cast<std::int32_t>(a_weap->weaponData.hitBehavior.underlying()) : -1;
		}

		bool SetWeaponOnHitSetting(Static, RE::TESObjectWEAP* a_weap, std::int32_t a_value)
		{
			if (!a_weap || a_value < 0 || a_value > 3) {
				return false;
			}
			a_weap->weaponData.hitBehavior = static_cast<RE::WEAPONHITBEHAVIOR>(a_value);
			return true;
		}

		// World model (JIP GetWeaponModel / GetWeaponWorldModelPath) and first-person model.
		std::string GetWeaponModel(Static, RE::TESObjectWEAP* a_weap)
		{
			const auto m = a_weap ? a_weap->As<RE::TESModel>() : nullptr;
			return m ? std::string(m->GetModel()) : std::string{};
		}

		bool SetWeaponModel(Static, RE::TESObjectWEAP* a_weap, std::string_view a_path)
		{
			const auto m = a_weap ? a_weap->As<RE::TESModel>() : nullptr;
			if (!m) {
				return false;
			}
			m->SetModel(std::string(a_path).c_str());
			return true;
		}

		std::string GetWeapon1stPersonModel(Static, RE::TESObjectWEAP* a_weap)
		{
			return a_weap && a_weap->firstPersonModel ? std::string(a_weap->firstPersonModel->GetModel()) : std::string{};
		}

		bool SetWeapon1stPersonModel(Static, RE::TESObjectWEAP* a_weap, std::string_view a_path)
		{
			if (!a_weap || !a_weap->firstPersonModel) {
				return false;
			}
			a_weap->firstPersonModel->SetModel(std::string(a_path).c_str());
			return true;
		}

		RE::TESForm* GetWeaponSpellEffect(Static, RE::TESObjectWEAP* a_weap)
		{
			return a_weap ? a_weap->weaponData.effect : nullptr;
		}

		RE::TESForm* GetWeaponImpactDataSet(Static, RE::TESObjectWEAP* a_weap)
		{
			return a_weap ? a_weap->weaponData.impactDataSet : nullptr;
		}
	}

	void RegisterCombat(VM& a_vm)
	{
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileTraitNumeric", GetProjectileTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetProjectileTraitNumeric", SetProjectileTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileFlag", GetProjectileFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetProjectileFlag", SetProjectileFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileExplosion", GetProjectileExplosion);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetProjectileExplosion", SetProjectileExplosion);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileLight", GetProjectileLight);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetProjectileLight", SetProjectileLight);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileMuzzleFlash", GetProjectileMuzzleFlash);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetProjectileMuzzleFlash", SetProjectileMuzzleFlash);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileSound", GetProjectileSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetProjectileSound", SetProjectileSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetProjectileDefaultWeapon", GetProjectileDefaultWeapon);

		a_vm.BindNativeMethod(SCRIPT_NAME, "GetExplosionTraitNumeric", GetExplosionTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetExplosionTraitNumeric", SetExplosionTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetExplosionTraitForm", GetExplosionTraitForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetExplosionTraitForm", SetExplosionTraitForm);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetExplosionFlag", GetExplosionFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetExplosionFlag", SetExplosionFlag);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetExplosionSound", SetExplosionSound);

		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAmmoTraitNumeric", GetAmmoTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetAmmoTraitNumeric", SetAmmoTraitNumeric);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetAmmoProjectile", SetAmmoProjectile);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetAmmoCasingModel", GetAmmoCasingModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetAmmoCasingModel", SetAmmoCasingModel);

		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponSound", GetWeaponSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponSound", SetWeaponSound);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponDetectionSoundLevel", GetWeaponDetectionSoundLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponDetectionSoundLevel", SetWeaponDetectionSoundLevel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponOnHitSetting", GetWeaponOnHitSetting);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponOnHitSetting", SetWeaponOnHitSetting);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponModel", GetWeaponModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeaponModel", SetWeaponModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeapon1stPersonModel", GetWeapon1stPersonModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "SetWeapon1stPersonModel", SetWeapon1stPersonModel);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponSpellEffect", GetWeaponSpellEffect);
		a_vm.BindNativeMethod(SCRIPT_NAME, "GetWeaponImpactDataSet", GetWeaponImpactDataSet);
	}
}
