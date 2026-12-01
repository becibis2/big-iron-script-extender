"""Builds docs/FUNCTION_MAP.md: every JIP LN and JohnnyGuitar NVSE function, sorted into
ported / covered by vanilla or F4SE / New Vegas only / planned, with a planned area.

Usage: python tools/triage.py <jip_cmds.txt> <jg_list.txt>
Each input is one function name per line.
"""
import re
import sys
from collections import defaultdict
from pathlib import Path

# NVSE name -> Big Iron name (phase 1, implemented).
PORTED = {
    "SetJohnnyOnAddPerkEventHandler": "event BigIron_OnPerkChanged",
    "SetJohnnyOnRemovePerkEventHandler": "event BigIron_OnPerkChanged",
    "SetJohnnyOnLimbGoneEventHandler": "event BigIron_OnLimbCrippled",
    "GetNumLevItems": "GetNumLevItems",
    "GetNthLevItem": "GetNthLevItem",
    "GetNthLevItemCount": "GetNthLevItemCount",
    "GetNthLevItemLevel": "GetNthLevItemLevel",
    "SetNthLevItemCount": "SetNthLevItemCount",
    "SetNthLevItemLevel": "SetNthLevItemLevel",
    "GetLevItemIndexByForm": "GetLevItemIndexByForm",
    "GetLevItemIndexByLevel": "GetLevItemIndexByLevel",
    "LeveledListHasFormDeep": "LeveledListHasFormDeep",
    "GetChanceNone": "GetChanceNone",
    "SetChanceNone": "SetChanceNone",
    "GetChanceNoneGlobal": "GetChanceNoneGlobal",
    "GetLeveledListFlags": "GetLeveledListFlags",
    "SetLeveledListFlags": "SetLeveledListFlags",
    "BaseGetItemCount": "BaseGetItemCount",
    "BaseAddItem": "BaseAddItem",
    "BaseRemoveItem": "BaseRemoveItem",
    "GetBaseItems": "GetBaseItems",
    "GetPickupSound": "GetPickupSound",
    "GetPutdownSound": "GetPutdownSound",
    "SetPickupSound": "SetPickupSound",
    "SetPutdownSound": "SetPutdownSound",
    "GetContainerOpenSound": "GetContainerOpenSound",
    "GetContainerCloseSound": "GetContainerCloseSound",
    "SetContainerOpenSound": "SetContainerOpenSound",
    "SetContainerCloseSound": "SetContainerCloseSound",
    "GetContainerRespawns": "GetContainerRespawns",
    "SetContainerRespawns": "SetContainerRespawns",
    "GetIsItem": "GetIsItem",
    "IsArmorAddon": "IsArmorAddon",
    "GetObjectDimensions": "GetObjectDimensions",
    "GetStringSetting": "GetStringSetting",
    "SetStringSetting": "SetStringSetting",
    "GetSessionTime": "GetSessionTime",
    "GetTimeStamp": "GetTimeStamp",
    "GetFormDescription": "GetFormDescription",
    "GetFormOverrideIndex": "GetFormOverrideIndex",
    "MD5File": "MD5File",
    "SHA1File": "SHA1File",
    "GetProjectileTraitNumeric": "GetProjectileTraitNumeric",
    "SetProjectileTraitNumeric": "SetProjectileTraitNumeric",
    "GetProjectileFlag": "GetProjectileFlag",
    "SetProjectileFlag": "SetProjectileFlag",
    "GetProjectileExplosion": "GetProjectileExplosion",
    "SetProjectileExplosion": "SetProjectileExplosion",
    "GetProjectileLight": "GetProjectileLight",
    "SetProjectileLight": "SetProjectileLight",
    "GetProjectileMuzzleFlash": "GetProjectileMuzzleFlash",
    "SetProjectileMuzzleFlash": "SetProjectileMuzzleFlash",
    "SetProjectileSound": "SetProjectileSound",
    "GetExplosionTraitNumeric": "GetExplosionTraitNumeric",
    "SetExplosionTraitNumeric": "SetExplosionTraitNumeric",
    "GetExplosionTraitForm": "GetExplosionTraitForm",
    "SetExplosionTraitForm": "SetExplosionTraitForm",
    "GetExplosionFlag": "GetExplosionFlag",
    "SetExplosionFlag": "SetExplosionFlag",
    "SetExplosionSound": "SetExplosionSound",
    "GetAmmoTraitNumeric": "GetAmmoTraitNumeric",
    "SetAmmoTraitNumeric": "SetAmmoTraitNumeric",
    "SetAmmoProjectile": "SetAmmoProjectile",
    "GetWeaponSound": "GetWeaponSound",
    "SetWeaponSound": "SetWeaponSound",
    "GetWeaponDetectionSoundLevel": "GetWeaponDetectionSoundLevel",
    "SetWeaponDetectionSoundLevel": "SetWeaponDetectionSoundLevel",
    "GetWeaponOnHitSetting": "GetWeaponOnHitSetting",
    "SetWeaponOnHitSetting": "SetWeaponOnHitSetting",
    "GetWeaponModel": "GetWeaponModel",
    "SetWeaponModel": "SetWeaponModel",
    "GetWeapon1stPersonModel": "GetWeapon1stPersonModel",
    "SetWeapon1stPersonModel": "SetWeapon1stPersonModel",
    "RefMapArraySetFloat": "RefMapArraySetFloat",
    "RefMapArraySetRef": "RefMapArraySetRef",
    "RefMapArraySetString": "RefMapArraySetString",
    "RefMapArrayGetFloat": "RefMapArrayGetFloat",
    "RefMapArrayGetRef": "RefMapArrayGetRef",
    "RefMapArrayGetString": "RefMapArrayGetString",
    "RefMapArrayGetType": "RefMapArrayGetType",
    "RefMapArrayGetSize": "RefMapArrayGetSize",
    "RefMapArrayGetKeys": "RefMapArrayGetKeys",
    "RefMapArrayGetFirst": "RefMapArrayGetFirst",
    "RefMapArrayGetNext": "RefMapArrayGetNext",
    "RefMapArrayErase": "RefMapArrayErase",
    "RefMapArrayValidate": "RefMapArrayValidate",
    "RefMapArrayDestroy": "RefMapArrayDestroy",
    "RefMapArrayGetAll": "RefMapArrayGetAll",
    "ReadArrayFromFile": "ReadArrayFromFile",
    "WriteArrayToFile": "WriteArrayToFile",
    "SetINISection": "SetINISection",
    "GetLoadedTypeArray": "GetLoadedTypeArray",
    "GetFormCountType": "GetFormCountType",
    "GetRefType": "GetRefType",
    "AssignKeyword": "AssignKeyword",
    "GetPosEx": "GetPosEx",
    "GetAngleEx": "GetAngleEx",
    "GetTeleportDoor": "GetTeleportDoor",
    "GetIngestibleFlag": "GetIngestibleFlag",
    "SetIngestibleFlag": "SetIngestibleFlag",
    "GetAddictionChance": "GetAddictionChance",
    "SetAddictionChance": "SetAddictionChance",
    "GetBookFlags": "GetBookFlags",
    "SetBookFlags": "SetBookFlags",
    "GetDestructionDataHealth": "GetDestructionDataHealth",
    "SetDestructionDataHealth": "SetDestructionDataHealth",
    "GetDestructionDataNumStages": "GetDestructionDataNumStages",
    "GetDestructionDataTargetable": "GetDestructionDataTargetable",
    "SetDestructionDataTargetable": "SetDestructionDataTargetable",
    "GetFactionFlags": "GetFactionFlags",
    "SetFactionFlags": "SetFactionFlags",
    "GetRaceFlag": "GetRaceFlag",
    "SetRaceFlag": "SetRaceFlag",
    "GetBaseEffectArchetype": "GetBaseEffectArchetype",
    "GetBaseEffectAV": "GetBaseEffectAV",
    "GetReferenceFlag": "GetReferenceFlag",
    "SetReferenceFlag": "SetReferenceFlag",
    "RefHasExtraData": "RefHasExtraData",
    "GetLifeState": "GetLifeState",
    "GetPixelFromBMP": "GetPixelFromBMP",
    "GetTextureWidth": "GetTextureWidth",
    "GetTextureHeight": "GetTextureHeight",
    "GetTextureMipMapCount": "GetTextureMipMapCount",
    "GetTextureFormat": "GetTextureFormat",
    "GetAllItems": "GetAllItems",
    "GetInventoryWeight": "GetInventoryWeight",
    "SetAmmoCasing": "SetAmmoCasingModel (model path)",
    "GetWeaponWorldModelPath": "GetWeaponModel",
    "SetWeaponWorldModelPath": "SetWeaponModel",
    "SetEquipType": "SetEquipSlot (equip slot form)",
    "LNIsPlayable": "IsPlayable",
    "Clamp": "Clamp", "Lerp": "Lerp", "Remap": "Remap", "Sign": "Sign",
    "fAtan2": "fAtan2", "GetVector3DDistance": "GetVector3DDistance",
    "GetMaxOf": "GetMaxOf", "GetMinOf": "GetMinOf", "HSVtoRGB": "HSVtoRGB", "RGBtoHSV": "RGBtoHSV",
    "GetStringHash": "GetStringHash", "sv_RegexMatch": "sv_RegexMatch",
    "sv_RegexReplace": "sv_RegexReplace", "sv_RegexSearch": "sv_RegexSearch",
    "FileExists": "FileExists", "ReadStringFromFile": "ReadStringFromFile",
    "WriteStringToFile": "WriteStringToFile", "GetFilesInFolder": "GetFilesInFolder",
    "GetFoldersInFolder": "GetFoldersInFolder", "GetINIFloat": "GetINIFloat",
    "GetINIString": "GetINIString", "SetINIFloat": "SetINIFloat", "SetINIString": "SetINIString",
    "RemoveINIKey": "RemoveINIKey", "IsDLLLoaded": "IsDLLLoaded", "ModLogPrint": "ModLogPrint",
    "GetINISection": "GetINISection (Key=Value strings)", "GetINISectionNames": "GetINISectionNames",
    "RemoveINISection": "RemoveINISection",
    "GetFormFlag": "GetFormFlag", "SetFormFlag": "SetFormFlag", "GetFormMods": "GetFormMods",
    "IsFormOverridden": "IsFormOverridden", "EditorIDToFormID": "EditorIDToForm",
    "GetEditorID": "GetEditorID", "GetDistance2D": "GetDistance2D", "GetDistance3D": "GetDistance3D",
    "GetLinearVelocity": "GetLinearVelocity", "GetCurrentAmmoRounds": "GetCurrentAmmoRounds",
    "GetGameDifficulty": "GetGameDifficulty", "CalculateShotsPerSec": "CalculateShotsPerSec",
    "GetActiveMenuMode": "GetOpenMenus", "GetAmmoProjectile": "GetWeaponProjectile",
    "GetWeaponSemiAutoFireDelay": "GetWeaponTraitNumeric (6)",
    "SetWeaponSemiAutoFireDelay": "SetWeaponTraitNumeric (6)",
    "GetWeaponCritFlags": "GetWeaponFlags", "SetWeaponCritFlags": "SetWeaponFlags",
    "AuxiliaryVariableGetFloat": "AuxVarGetFloat", "AuxiliaryVariableGetRef": "AuxVarGetForm",
    "AuxiliaryVariableGetString": "AuxVarGetString", "AuxiliaryVariableSetFloat": "AuxVarSetFloat",
    "AuxiliaryVariableSetRef": "AuxVarSetForm", "AuxiliaryVariableSetString": "AuxVarSetString",
    "AuxiliaryVariableGetType": "AuxVarGetType", "AuxiliaryVariableGetSize": "AuxVarGetSize",
    "AuxiliaryVariableErase": "AuxVarErase", "AuxiliaryVariableEraseAll": "AuxVarEraseAll",
    "AuxiliaryVariableGetAll": "AuxVarGetNames",
}

# Already possible in FO4 without Big Iron.
VANILLA = {
    "fSin": "Math.Sin", "fCos": "Math.Cos", "fTan": "Math.Tan", "fAsin": "Math.asin",
    "fAcos": "Math.acos", "fAtan": "Math.atan", "fsqrt": "Math.sqrt",
    "GetRandomInRange": "Utility.RandomInt", "SetGlobalValue": "GlobalVariable.SetValue",
    "HasKeyword": "Form.HasKeyword", "SetRace": "Actor.SetRace", "FailQuest": "Quest.SetObjectiveFailed",
    "IsInCombatWith": "Actor.GetCombatTarget", "HasPerkRank": "Actor.HasPerk",
    "GetGameDaysPassed": "Utility.GetCurrentGameTime", "SetGameHour": "GameHour.SetValue",
    "Console": "F4SE Debug / ExecuteCommand", "GetModName": "F4SE Game.GetInstalledPlugins",
    "LNGetName": "F4SE Form.GetName", "LNSetName": "F4SE Form.SetName",
    "GetFormFromMod": "Game.GetFormFromFile", "SetFullNameAlt": "F4SE Form.SetName",
    "HolsterWeapon": "Actor.SetWeaponDrawn? / StartSneaking", "IsAttacking": "Actor.GetAnimationVariableBool",
    "GetIsRagdolled": "Actor.GetSitState / Is3DLoaded", "IsInWater": "Actor.IsSwimming",
    "IsPCInCombat": "Game.GetPlayer().IsInCombat", "IsMusicPlaying": "MusicType.Add/Remove",
    "PlayIdleEx": "Actor.PlayIdle", "StopIdle": "Actor.PlayIdleAction", "PushActorAwayAlt": "ObjectReference.PushActorAway",
    "KillActorAlt": "Actor.Kill", "SetLinkedReference": "ObjectReference.SetLinkedRef",
    "GetNumEffects": "F4SE MagicItem.GetMagicEffects", "GetCurrentWeather": "Weather.GetCurrentWeather",
    "ForceClimate": "Weather.ForceActive", "IsInKillCam": "Game.IsVATSPlaybackActive",
    "ToggleFirstPerson": "Game.ForceFirstPerson", "TapButton": "F4SE Input.TapKey",
    "HoldButton": "F4SE Input.HoldKey", "ReleaseButton": "F4SE Input.ReleaseKey",
    "IsButtonPressed": "F4SE Input.IsKeyPressed", "GetCursorPos": "F4SE UI.Get",
    "SetOnKeyDownEventHandler": "F4SE RegisterForKey", "SetOnKeyUpEventHandler": "F4SE RegisterForKey",
    "SetOnControlDownEventHandler": "F4SE RegisterForControl", "SetOnControlUpEventHandler": "F4SE RegisterForControl",
    "SetOnMenuOpenEventHandler": "RegisterForMenuOpenCloseEvent", "SetOnMenuCloseEventHandler": "RegisterForMenuOpenCloseEvent",
    "SetOnHitEventHandler": "RegisterForHitEvent", "SetOnQuestStageEventHandler": "Quest stage fragments",
    "SetOnFastTravelEventHandler": "RegisterForPlayerTeleport", "SetOnLocationDiscoverEventHandler": "Location events",
    "SetJohnnyOnDyingEventHandler": "Actor.OnDying", "SetJohnnyOnStartQuestEventHandler": "Quest.OnQuestInit",
    "SetJohnnyOnSleepWaitEventHandler": "RegisterForPlayerSleep / Wait", "TogglePipBoy": "Game.ShowPipboy? / UI",
    "GetPCUsingIronSights": "Actor.IsInIronSights", "IsMenuPaused": "Utility.IsInMenuMode",
    "ExitGameAlt": "Debug.QuitGame", "ExecuteScript": "CallFunction", "ScriptWait": "Utility.Wait",
    "GetTimePlayed": "Game.QueryStat", "GameGetSecondsPassed": "Utility.GetCurrentRealTime",
    "ar_Cat": "Papyrus array .Add loop", "ListToArray": "FormList.GetArray (F4SE)",
    "StringToRef": "Game.GetFormFromFile", "RefToString": "F4SE Form.GetFormID",
    "IsRaceInList": "FormList.HasForm(actor.GetRace())", "GetLeveledActorBase": "Actor.GetLeveledActorBase",
    "GetCurrentStablePackage": "Actor.GetCurrentPackage",
}

# Systems that only exist in Fallout: New Vegas, or have no FO4 counterpart.
FNV_ONLY = [
    r"Casino", r"Karma", r"Reputation", r"^CCC", r"Challenge", r"Hardcore", r"Recipe",
    r"Creature", r"BodyPart", r"LevelUp", r"BJ17", r"DonnerReed", r"RockIt", r"MiniMap",
    r"UIComponent", r"UIXML", r"Tile", r"TextInput", r"Barber", r"Credits", r"Terminal(UIModel|Lock)",
    r"Note(?!s)", r"Holotape", r"ItemMod", r"ModType", r"BookSkill", r"IsSkillMagazine", r"IsTrait",
    r"CombatSkill", r"KarmaTitle", r"Mine", r"Radio", r"PipboyLight", r"PipBoyLight", r"WeaponPoison",
    r"Poison", r"Hotkey", r"RepairMenu", r"Font", r"SystemColor", r"VanityWheel", r"WheelDisabled",
    r"AsmBreak", r"RefAddr", r"GetIsLAA", r"GetDefaultHeapSize", r"JohnnyPatch", r"OptionalPatch",
    r"LNVersion", r"NVSEVersion", r"ArmorClass", r"ArmorRCT", r"DamageToArmorMaxPercent", r"AddictionChance",
    r"ScopeUIModel", r"ScopeModelPath", r"FaceGen", r"CRESkeleton", r"DeadZone", r"Stick(?!y)",
    r"SuppressQuestMessages", r"CraftingMessages", r"ImprovedRecipeMenu", r"ItemFilter",
]

# JIP LN areas owned by the companion plugin PMM JIP F4SE (../pmm-jip-f4se). Planned JIP
# functions in these areas are implemented there, never here; JohnnyGuitar ones stay here.
PMM_AREAS = {
    "Actors & AI", "Cells, world & weather", "Quests & messages", "Sound & music",
    "Models, nodes & textures", "Events",
}

AREAS = [
    ("Events", r"EventHandler|SetOn|SetJohnnyOn"),
    ("Weapons & ammo", r"Weapon|Ammo|Projectile|Casing|Explosion|Fire|Reload|Crit"),
    ("Actors & AI", r"Actor|Combat|Package|Teammate|Follower|Detect|Faction|Race|Voice|Perk|Lifestate|Life|Pathing|PathTo|Kill|Death|Effect|Spell|AV$|ActorValue|Alarm|Dialog|Topic|Response|Said|Idle|Anim|Sequence"),
    ("References & physics", r"Ref|Velocity|Pos|Angle|Collision|Ragdoll|Gravity|Push|Move|Rotate|Contact|Havok|Mass|Phantom|Turn|Jump|Navmesh|NavMesh|Ray|Reticle|Crosshair|Grabbable|Persistent|Linked|Owner"),
    ("Cells, world & weather", r"Cell|Worldspace|WorldSpace|Weather|Climate|Region|Water|Sky|Moon|Sun|Cloud|Wind|Lightning|Land|Grass|Terrain|Zone|Lighting|ImageSpace|IMOD|Acoustic|Location|MapMarker|Map|LoadScreen|Light"),
    ("Models, nodes & textures", r"Nif|NiNode|Ni[A-Z]|Node|Model|Texture|Material|Shader|Alpha|Stencil|Primitive|Particle|Emitter|Switch|LOD|Biped|Skeleton|Update3D|Scenegraph|Splatter|Highlight|AltTexture|Camera|FOV|Viewmodel|WorldToScreen|ProjectUITile"),
    ("Items & inventory", r"Item|Inventory|Equip|Container|Barter|Merchant|Book|Ingestible|Addiction|Key|Armor|Pickup|Putdown|Unique|Lev|ChanceNone|Drop"),
    ("Sound & music", r"Sound|Music|Media|Audio|Volume"),
    ("Quests & messages", r"Quest|Objective|Message|Cinematic|UIString|Subtitle"),
    ("UI & input", r"Menu|UI|HUD|Button|Control|Trigger|Mouse|Cursor|Click|Key|Input"),
    ("Forms & data", r"Form|Flag|Trait|Global|GameSetting|Setting|String|Script|Variable|Array|Map|List|Search|Hash|File|INI|Log|Time|Session|Difficulty|Debug|Class|Package|Service|Destruction|Impact|Grass"),
]


def area_of(name: str) -> str:
    for area, pat in AREAS:
        if re.search(pat, name):
            return area
    return "Misc"


def main() -> None:
    jip = [l.strip() for l in Path(sys.argv[1]).read_text().splitlines() if l.strip()]
    jg = [l.strip() for l in Path(sys.argv[2]).read_text().splitlines() if l.strip()]

    rows = []
    for src, names in (("JIP", jip), ("JG", jg)):
        for n in names:
            if n in PORTED:
                rows.append((src, n, "Ported", PORTED[n], area_of(n)))
            elif n in VANILLA:
                rows.append((src, n, "Vanilla/F4SE", VANILLA[n], area_of(n)))
            elif any(re.search(p, n) for p in FNV_ONLY):
                rows.append((src, n, "FNV-only", "", area_of(n)))
            elif src == "JIP" and area_of(n) in PMM_AREAS:
                rows.append((src, n, "PMM JIP", "see pmm-jip-f4se", area_of(n)))
            else:
                rows.append((src, n, "Planned", "", area_of(n)))

    counts = defaultdict(int)
    for r in rows:
        counts[r[2]] += 1

    out = [
        "# Big Iron function map",
        "",
        "Every function exported by JIP LN NVSE (57.30, read from its PDB) and JohnnyGuitar NVSE",
        "(GECK wiki category), and where it stands in Big Iron. Generated by `tools/triage.py`;",
        "edit the tables in that script, not this file.",
        "",
        "| Status | Count | Meaning |",
        "|---|---|---|",
        f"| Ported | {counts['Ported']} | Implemented in BigIron.psc (Big Iron name in the last column) |",
        f"| Vanilla/F4SE | {counts['Vanilla/F4SE']} | FO4 or F4SE already does this; the column names the equivalent |",
        f"| FNV-only | {counts['FNV-only']} | The system doesn't exist in FO4 (karma, casino, challenges, NV UI tiles...) |",
        f"| Planned | {counts['Planned']} | Has an FO4 counterpart; to be reimplemented, grouped by area below |",
        f"| PMM JIP | {counts['PMM JIP']} | JIP function in an area owned by PMM JIP F4SE (companion plugin); not ported here |",
        "",
    ]
    order = ["Ported", "Planned", "PMM JIP", "Vanilla/F4SE", "FNV-only"]
    for status in order:
        group = [r for r in rows if r[2] == status]
        if not group:
            continue
        out.append(f"## {status} ({len(group)})")
        out.append("")
        by_area = defaultdict(list)
        for r in group:
            by_area[r[4]].append(r)
        for area in sorted(by_area):
            out.append(f"### {area}")
            out.append("")
            out.append("| Source | NVSE function | Big Iron / equivalent |")
            out.append("|---|---|---|")
            for src, n, _, eq, _ in sorted(by_area[area], key=lambda r: r[1].lower()):
                out.append(f"| {src} | {n} | {eq} |")
            out.append("")

    dest = Path(__file__).resolve().parent.parent / "docs" / "FUNCTION_MAP.md"
    dest.parent.mkdir(exist_ok=True)
    dest.write_text("\n".join(out), encoding="utf-8")
    print(dict(counts), "->", dest)


if __name__ == "__main__":
    main()
