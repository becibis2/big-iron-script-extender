Scriptname BigIron Native Hidden
{Big Iron Script Extender: JIP LN / JohnnyGuitar NVSE style functions for Fallout 4.
Requires BigIron.dll and PMM JIP F4SE (PMMJIP.dll + PMMJIP.psc), its companion for the other
JIP LN areas. Check BigIron.IsReady() once before relying on either.}

; ---- Info -----------------------------------------------------------------------------
Int Function GetVersion() Global Native
String Function GetVersionString() Global Native

; ---- Required companion: PMM JIP F4SE ----------------------------------------------------
Bool Function IsPMMJIPLoaded() Global Native
; "" when PMM JIP isn't loaded.
String Function GetPMMJIPVersionString() Global Native

; True when PMM JIP is loaded and its link to Big Iron passed its self-test, i.e. both
; plugins share one aux-variable store.
Bool Function IsPMMJIPLinked() Global
	Return IsPMMJIPLoaded() && PMMJIP.IsBigIronLinked()
EndFunction

; True when Big Iron and its required companion are both installed and linked. Mods built on
; Big Iron should check this once (e.g. in OnQuestInit) and tell the player if it's False.
Bool Function IsReady() Global
	Return GetVersion() > 0 && IsPMMJIPLinked()
EndFunction

; ---- Math (JG Clamp/Lerp/Remap/Sign/HSVtoRGB/RGBtoHSV/GetVector3DDistance, JIP fAtan2/GetMaxOf/GetMinOf)
; Below min -> min, else above max -> max (reversed bounds are not swapped, as in JG).
Float Function Clamp(Float afValue, Float afMin, Float afMax) Global Native
Float Function Lerp(Float afFrom, Float afTo, Float afT) Global Native
; Returns afOutMin when afInMin == afInMax (JG divides by zero).
Float Function Remap(Float afValue, Float afInMin, Float afInMax, Float afOutMin, Float afOutMax) Global Native
Int Function Sign(Float afValue) Global Native
; Result in degrees.
Float Function fAtan2(Float afY, Float afX) Global Native
Float Function GetVector3DDistance(Float afX1, Float afY1, Float afZ1, Float afX2, Float afY2, Float afZ2) Global Native
Float Function GetMaxOf(Float[] afValues) Global Native
Float Function GetMinOf(Float[] afValues) Global Native
; Hue in degrees (>= 360 counts as 0), saturation and value 0-1. Returns [R, G, B] 0-255.
Int[] Function HSVtoRGB(Float afHue, Float afSat, Float afVal) Global Native
; R, G, B 0-255. Returns [Hue (degrees), Sat (0-1), Val (0-1)].
Float[] Function RGBtoHSV(Float afR, Float afG, Float afB) Global Native

; ---- Strings (JIP GetStringHash, sv_Regex*) -------------------------------------------
; Same hash as JIP LN's GetStringHash: case-insensitive unless abCaseSensitive.
Int Function GetStringHash(String asText, Bool abCaseSensitive = False) Global Native
Bool Function sv_RegexMatch(String asText, String asPattern) Global Native
String Function sv_RegexReplace(String asText, String asPattern, String asReplacement) Global Native
; Every match (up to 128).
String[] Function sv_RegexSearch(String asText, String asPattern) Global Native

; ---- Files & INI (JIP LN) ---------------------------------------------------------------
; Paths may use / or \\ and can never leave the Fallout 4 folder.
; FileExists / GetFilesInFolder / GetFoldersInFolder are relative to Data\ (as in JIP).
Bool Function FileExists(String asPath, Bool abIsFolder = False) Global Native
; Wildcard filter like "*.esp" (default "*"). Up to 128 names.
String[] Function GetFilesInFolder(String asPath, String asFilter = "*") Global Native
String[] Function GetFoldersInFolder(String asPath, String asFilter = "*") Global Native
; Read/WriteStringToFile are relative to the game folder (as in JIP), e.g. "Data\\MyMod\\notes.txt".
; aiStartLine is 1-based (<= 1 = from top); aiLineCount -1 = to end, 0 = nothing.
String Function ReadStringFromFile(String asPath, Int aiStartLine = 0, Int aiLineCount = -1) Global Native
Bool Function WriteStringToFile(String asPath, String asText, Bool abAppend = True) Global Native
; INI: asValueName is "Section:Key" (':' '/' or '\\' as separator). asFile is a name inside
; Data\Config\ whose extension is replaced by .ini, e.g. "MyMod.esp" -> Data\Config\MyMod.ini.
; JIP defaults the file to the calling plugin; Papyrus can't see that, so pass it.
Float Function GetINIFloat(String asValueName, String asFile, Float afDefault = 0.0) Global Native
String Function GetINIString(String asValueName, String asFile, String asDefault = "") Global Native
Bool Function SetINIFloat(String asValueName, Float afValue, String asFile) Global Native
Bool Function SetINIString(String asValueName, String asValue, String asFile) Global Native
Bool Function RemoveINIKey(String asValueName, String asFile) Global Native
; JIP returns a string map; this returns "Key=Value" strings (up to 128).
String[] Function GetINISection(String asSection, String asFile) Global Native
String[] Function GetINISectionNames(String asFile) Global Native
Bool Function RemoveINISection(String asSection, String asFile) Global Native
; JG IsDLLLoaded: ".dll" is always appended. Only DLLs loaded from inside the game folder
; count unless abCheckOutsideGameFolder.
Bool Function IsDLLLoaded(String asDllName, Bool abCheckOutsideGameFolder = False) Global Native
; Appends to Documents\My Games\Fallout4\F4SE\BigIron_<asModName>.log.
; aiIndent = number of leading spaces (max 40), like JIP's indent level.
Function ModLogPrint(String asModName, String asText, Int aiIndent = 0) Global Native

; ---- Forms (JIP GetFormFlag/SetFormFlag/GetFormMods/IsFormOverridden, JG EditorIDToFormID/GetEditorID)
Int Function GetFormFlags(Form akForm) Global Native
Bool Function GetFormFlag(Form akForm, Int aiMask) Global Native
; Runtime only; not saved.
Function SetFormFlag(Form akForm, Int aiMask, Bool abSet) Global Native
; Plugins that define/override the form, in load order.
String[] Function GetFormMods(Form akForm) Global Native
Bool Function IsFormOverridden(Form akForm) Global Native
; FO4 keeps editor IDs only for some form types (quests, globals, keywords...).
Form Function EditorIDToForm(String asEditorID) Global Native
String Function GetEditorID(Form akForm) Global Native
; Four-letter record type, e.g. "WEAP".
String Function GetFormTypeString(Form akForm) Global Native

; ---- References & actors (JIP GetDistance2D/3D/GetCurrentAmmoRounds/GetGameDifficulty, JG GetLinearVelocity)
; As JIP: 3.4028235e38 (FLT_MAX) if either is None or they aren't in the same cell/worldspace.
Float Function GetDistance2D(ObjectReference akFrom, ObjectReference akTo) Global Native
Float Function GetDistance3D(ObjectReference akFrom, ObjectReference akTo) Global Native
; [X, Y, Z] units per second, for the whole reference (JG reads a named node; not yet ported).
Float[] Function GetLinearVelocity(ObjectReference akRef) Global Native
; Rounds left in the equipped weapon's magazine (0 if none).
Int Function GetCurrentAmmoRounds(Actor akActor) Global Native
; 0 very easy ... 4 very hard, 5 survival.
Int Function GetGameDifficulty() Global Native
Int Function GetTeammateCount() Global Native
; Reference selected in the ~ console, or None.
ObjectReference Function GetConsoleRef() Global Native

; ---- Weapons (base WEAP record, runtime only) -------------------------------------------
; Trait IDs:
;  0 AttackDamage        1 AmmoCapacity        2 Speed               3 Reach
;  4 MinRange            5 MaxRange            6 AttackDelaySec      7 OutOfRangeDamageMult
;  8 SecondaryDamage     9 CriticalChargeBonus 10 CriticalDamageMult 11 Weight
; 12 Value              13 SoundLevelMult     14 AttackAPCost       15 FullPowerSeconds
; 16 MinPowerPerShot    17 ReloadSpeed        18 AttackSeconds      19 AccuracyBonus
; 20 Rank               21 DamageToWeaponMult
; 22 FireSeconds        23 ReloadSeconds      24 BoltChargeSeconds  25 SightedTransitionSeconds
; 26 NumProjectiles     (22-26 only for ranged weapons)
Float Function GetWeaponTraitNumeric(Weapon akWeapon, Int aiTrait) Global Native
Bool Function SetWeaponTraitNumeric(Weapon akWeapon, Int aiTrait, Float afValue) Global Native
Int Function GetWeaponFlags(Weapon akWeapon) Global Native
Function SetWeaponFlags(Weapon akWeapon, Int aiFlags) Global Native
; 0 hand-to-hand, 1-4 one-handed melee, 5-6 two-handed melee, 9 gun, 10 grenade, 11 mine.
Int Function GetWeaponType(Weapon akWeapon) Global Native
Projectile Function GetWeaponProjectile(Weapon akWeapon) Global Native
Ammo Function GetWeaponAmmo(Weapon akWeapon) Global Native
Function SetWeaponAmmo(Weapon akWeapon, Ammo akAmmo) Global Native
; Approximation from the base record (1 / fire seconds). JIP's version also times the
; actor's attack animation; that part is not ported yet.
Float Function CalculateShotsPerSec(Weapon akWeapon) Global Native

; ---- UI -------------------------------------------------------------------------------
String[] Function GetOpenMenus() Global Native
Int Function GetOpenMenuCount() Global Native

; ---- Auxiliary variables (JIP AuxiliaryVariable*) --------------------------------------
; Named arrays attached to a form (None = global, a Big Iron addition). Saved in the F4SE
; co-save unless the name starts with "*". Names are case-insensitive.
; Index rules match JIP: Get with a negative index reads the last element. Set with a
; negative index (or index == size) appends, index < size overwrites, index > size fails.
; Differences from JIP: a reference owner keys on the reference itself (JIP uses its base
; form when passed explicitly), and variables are shared by all mods (JIP scopes by plugin
; unless the name starts with "_").
Float Function AuxVarGetFloat(Form akOwner, String asName, Int aiIndex = 0) Global Native
Form Function AuxVarGetForm(Form akOwner, String asName, Int aiIndex = 0) Global Native
String Function AuxVarGetString(Form akOwner, String asName, Int aiIndex = 0) Global Native
Bool Function AuxVarSetFloat(Form akOwner, String asName, Float afValue, Int aiIndex = 0) Global Native
Bool Function AuxVarSetForm(Form akOwner, String asName, Form akValue, Int aiIndex = 0) Global Native
Bool Function AuxVarSetString(Form akOwner, String asName, String asValue, Int aiIndex = 0) Global Native
; JIP codes: 0 none, 1 float, 2 form, 4 string.
Int Function AuxVarGetType(Form akOwner, String asName, Int aiIndex = 0) Global Native
Int Function AuxVarGetSize(Form akOwner, String asName) Global Native
; aiIndex >= 0 removes that element and returns the new size; negative removes the whole
; variable (returns 0). Returns -1 if nothing was erased.
Int Function AuxVarErase(Form akOwner, String asName, Int aiIndex = -1) Global Native
Function AuxVarEraseAll(Form akOwner) Global Native
String[] Function AuxVarGetNames(Form akOwner) Global Native

; ---- Leveled lists (JIP LN) ------------------------------------------------------------
; akList is a LeveledItem or LeveledActor. Indexes cover the record's own entries, then any
; added at runtime with LeveledItem.AddForm. Setters are runtime only (re-apply on load).
Int Function GetNumLevItems(Form akList) Global Native
Form Function GetNthLevItem(Form akList, Int aiIndex) Global Native
Int Function GetNthLevItemCount(Form akList, Int aiIndex) Global Native
Int Function GetNthLevItemLevel(Form akList, Int aiIndex) Global Native
Bool Function SetNthLevItemCount(Form akList, Int aiIndex, Int aiCount) Global Native
Bool Function SetNthLevItemLevel(Form akList, Int aiIndex, Int aiLevel) Global Native
; First entry whose form / level matches exactly, else -1.
Int Function GetLevItemIndexByForm(Form akList, Form akForm) Global Native
Int Function GetLevItemIndexByLevel(Form akList, Int aiLevel) Global Native
; Also searches nested leveled lists.
Bool Function LeveledListHasFormDeep(Form akList, Form akForm) Global Native
Int Function GetChanceNone(Form akList) Global Native
; 0-100; other values are ignored (returns False), as in JIP.
Bool Function SetChanceNone(Form akList, Int aiChance) Global Native
Form Function GetChanceNoneGlobal(Form akList) Global Native
; 1 calculate from all levels, 2 calculate for each item in count, 4 use all.
Int Function GetLeveledListFlags(Form akList) Global Native
Function SetLeveledListFlags(Form akList, Int aiFlags) Global Native

; ---- Base containers (JIP LN) ------------------------------------------------------------
; akBase is a Container or ActorBase, or a reference (its base object is used). These edit
; the base record, so every reference of it is affected. Runtime only.
Int Function BaseGetItemCount(Form akItem, Form akBase) Global Native
Bool Function BaseAddItem(Form akItem, Int aiCount, Form akBase) Global Native
Bool Function BaseRemoveItem(Form akItem, Int aiCount, Form akBase) Global Native
; Distinct items (up to 128); get counts with BaseGetItemCount.
Form[] Function GetBaseItems(Form akBase) Global Native

; ---- Item and container sounds (JIP LN) ----------------------------------------------------
; Sounds are Sound Descriptor forms; None clears. Runtime only.
Form Function GetPickupSound(Form akItem) Global Native
Form Function GetPutdownSound(Form akItem) Global Native
Bool Function SetPickupSound(Form akItem, Form akSound) Global Native
Bool Function SetPutdownSound(Form akItem, Form akSound) Global Native
Form Function GetContainerOpenSound(Form akContainer) Global Native
Form Function GetContainerCloseSound(Form akContainer) Global Native
Bool Function SetContainerOpenSound(Form akContainer, Form akSound) Global Native
Bool Function SetContainerCloseSound(Form akContainer, Form akSound) Global Native
Bool Function GetContainerRespawns(Form akContainer) Global Native
Function SetContainerRespawns(Form akContainer, Bool abRespawns) Global Native

; ---- Object queries (JIP LN) ---------------------------------------------------------------
; True for carryable item types (weapon, armor, ammo, aid, book, misc, key, note, ingredient, component).
Bool Function GetIsItem(Form akForm) Global Native
Bool Function IsArmorAddon(Form akForm) Global Native
; Size along "X", "Y" or "Z" from the object bounds, times the scale of a reference.
Float Function GetObjectDimensions(Form akObject, String asAxis) Global Native

; ---- Game settings, time, descriptions, hashes --------------------------------------------
; String game settings (JIP), e.g. GetStringSetting("sHealth"). Runtime only.
String Function GetStringSetting(String asName) Global Native
Bool Function SetStringSetting(String asName, String asValue) Global Native
; Numeric game settings (NVSE core names): float, int, uint, bool and char settings.
Float Function GetNumericGameSetting(String asName) Global Native
Bool Function SetNumericGameSetting(String asName, Float afValue) Global Native
; Seconds since the game started (JIP).
Float Function GetSessionTime() Global Native
; Local time as "HH-MM-SS" (JIP).
String Function GetTimeStamp() Global Native
String Function GetFormDescription(Form akForm) Global Native
; Load-order index of the last plugin that edits the form (JG); 254 = a light plugin, 255 = none.
Int Function GetFormOverrideIndex(Form akForm) Global Native
; Uppercase hex hash of a file relative to the game folder (JG), "" if missing.
String Function MD5File(String asPath) Global Native
String Function SHA1File(String asPath) Global Native

; ---- Projectiles (JIP LN; trait IDs are Fallout 4's fields) ---------------------------------
; Traits: 0 gravity, 1 speed, 2 range, 3 explosion proximity, 4 explosion timer,
; 5 muzzle flash duration, 6 fade out time, 7 force, 8 cone spread, 9 collision radius,
; 10 lifetime, 11 relaunch interval, 12 tracer frequency. Runtime only.
Float Function GetProjectileTraitNumeric(Projectile akProjectile, Int aiTrait) Global Native
Bool Function SetProjectileTraitNumeric(Projectile akProjectile, Int aiTrait, Float afValue) Global Native
; aiFlag is a bit number (0-31), as in JIP.
Bool Function GetProjectileFlag(Projectile akProjectile, Int aiFlag) Global Native
Bool Function SetProjectileFlag(Projectile akProjectile, Int aiFlag, Bool abValue) Global Native
; Setters take None to clear and return False for a form of the wrong type.
Form Function GetProjectileExplosion(Projectile akProjectile) Global Native
Bool Function SetProjectileExplosion(Projectile akProjectile, Form akExplosion) Global Native
Form Function GetProjectileLight(Projectile akProjectile) Global Native
Bool Function SetProjectileLight(Projectile akProjectile, Form akLight) Global Native
Form Function GetProjectileMuzzleFlash(Projectile akProjectile) Global Native
Bool Function SetProjectileMuzzleFlash(Projectile akProjectile, Form akLight) Global Native
Form Function GetProjectileSound(Projectile akProjectile) Global Native
Bool Function SetProjectileSound(Projectile akProjectile, Form akSound) Global Native
Form Function GetProjectileDefaultWeapon(Projectile akProjectile) Global Native

; ---- Explosions (JIP LN; Fallout 4 fields) ---------------------------------------------------
; Numeric: 0 force, 1 damage, 2 inner radius, 3 outer radius, 4 image space radius,
; 5 vertical offset mult, 6 projectile spread, 7 projectile count, 8 placed object fade delay,
; 9 sound level (0-4), 10 stagger magnitude.
Float Function GetExplosionTraitNumeric(Form akExplosion, Int aiTrait) Global Native
Bool Function SetExplosionTraitNumeric(Form akExplosion, Int aiTrait, Float afValue) Global Native
; Form: 0 light, 1 sound 1, 2 sound 2, 3 impact data set, 4 placed object, 5 spawned projectile.
Form Function GetExplosionTraitForm(Form akExplosion, Int aiTrait) Global Native
Bool Function SetExplosionTraitForm(Form akExplosion, Int aiTrait, Form akValue) Global Native
Bool Function GetExplosionFlag(Form akExplosion, Int aiFlag) Global Native
Bool Function SetExplosionFlag(Form akExplosion, Int aiFlag, Bool abValue) Global Native
Bool Function SetExplosionSound(Form akExplosion, Form akSound) Global Native

; ---- Ammo (JIP LN) ---------------------------------------------------------------------------
; Traits: 0 damage, 1 health, 2 flags.
Float Function GetAmmoTraitNumeric(Ammo akAmmo, Int aiTrait) Global Native
Bool Function SetAmmoTraitNumeric(Ammo akAmmo, Int aiTrait, Float afValue) Global Native
Bool Function SetAmmoProjectile(Ammo akAmmo, Projectile akProjectile) Global Native
; JIP SetAmmoCasing: FO4 stores a shell casing model path (relative to Data\Meshes).
String Function GetAmmoCasingModel(Ammo akAmmo) Global Native
Bool Function SetAmmoCasingModel(Ammo akAmmo, String asPath) Global Native

; ---- More weapon data (JIP LN) ----------------------------------------------------------------
; Sound types: 0 attack, 1 attack 2D, 2 attack loop, 3 dry fire, 4 idle, 5 equip, 6 unequip, 7 fast equip.
Form Function GetWeaponSound(Weapon akWeapon, Int aiType) Global Native
Bool Function SetWeaponSound(Weapon akWeapon, Int aiType, Form akSound) Global Native
; 0 loud, 1 normal, 2 silent, 3 very loud, 4 quiet.
Int Function GetWeaponDetectionSoundLevel(Weapon akWeapon) Global Native
Bool Function SetWeaponDetectionSoundLevel(Weapon akWeapon, Int aiLevel) Global Native
; 0 normal, 1 dismember only, 2 explode only, 3 no dismember or explode.
Int Function GetWeaponOnHitSetting(Weapon akWeapon) Global Native
Bool Function SetWeaponOnHitSetting(Weapon akWeapon, Int aiSetting) Global Native
; Model paths relative to Data\Meshes. World model = JIP GetWeaponModel/GetWeaponWorldModelPath.
String Function GetWeaponModel(Weapon akWeapon) Global Native
Bool Function SetWeaponModel(Weapon akWeapon, String asPath) Global Native
String Function GetWeapon1stPersonModel(Weapon akWeapon) Global Native
Bool Function SetWeapon1stPersonModel(Weapon akWeapon, String asPath) Global Native
Form Function GetWeaponSpellEffect(Weapon akWeapon) Global Native
Form Function GetWeaponImpactDataSet(Weapon akWeapon) Global Native

; ---- Ref-map arrays (JIP LN RefMapArray*) -------------------------------------------------
; A named map from a form/reference to one value. Saved in the F4SE co-save unless the name
; starts with "*". Names are case-insensitive and shared by all mods.
Bool Function RefMapArraySetFloat(String asName, Form akKey, Float afValue) Global Native
Bool Function RefMapArraySetRef(String asName, Form akKey, Form akValue) Global Native
Bool Function RefMapArraySetString(String asName, Form akKey, String asValue) Global Native
Float Function RefMapArrayGetFloat(String asName, Form akKey) Global Native
Form Function RefMapArrayGetRef(String asName, Form akKey) Global Native
String Function RefMapArrayGetString(String asName, Form akKey) Global Native
; JIP codes: 0 none, 1 float, 2 form, 4 string.
Int Function RefMapArrayGetType(String asName, Form akKey) Global Native
Int Function RefMapArrayGetSize(String asName) Global Native
; Keys whose form still exists (up to 128).
Form[] Function RefMapArrayGetKeys(String asName) Global Native
; Iterate: GetFirst starts over, GetNext continues, None at the end.
Form Function RefMapArrayGetFirst(String asName) Global Native
Form Function RefMapArrayGetNext(String asName) Global Native
; Returns the remaining size (0 when the map is now empty), -1 if the key wasn't there.
Int Function RefMapArrayErase(String asName, Form akKey) Global Native
; Drops keys whose form no longer exists; returns the remaining size.
Int Function RefMapArrayValidate(String asName) Global Native
Bool Function RefMapArrayDestroy(String asName) Global Native
; Names of all maps (JIP returns name -> keys).
String[] Function RefMapArrayGetAll() Global Native

; ---- Files: arrays and INI sections (JIP LN) ----------------------------------------------
; One string per line, paths relative to the game folder (JIP writes delimited NVSE arrays).
String[] Function ReadArrayFromFile(String asPath) Global Native
Bool Function WriteArrayToFile(String asPath, String[] asLines, Bool abAppend = False) Global Native
; Replaces a section with "Key=Value" entries (JIP takes a string map).
Bool Function SetINISection(String asSection, String[] asPairs, String asFile) Global Native

; ---- Forms by type, keywords, equip slots -------------------------------------------------
; Form types are Fallout 4's: 4 KYWD, 8 CMPO, 11 GLOB, 14 FACT, 17 RACE, 21 MGEF, 24 ENCH,
; 25 SPEL, 27 ACTI, 29 ARMO, 30 BOOK, 31 CONT, 32 DOOR, 33 INGR, 34 LIGH, 35 MISC, 36 STAT,
; 41 FLOR, 42 FURN, 43 WEAP, 44 AMMO, 45 NPC_, 46 LVLN, 47 KEYM, 48 ALCH, 50 NOTE, 51 PROJ,
; 55 TERM, 56 LVLI, 57 WTHR, 63 CELL, 64 REFR, 65 ACHR, 74 WRLD, 80 QUST, 90 EXPL, 94 FLST,
; 95 PERK, 105 ARMA, 107 LCTN, 108 MESG, 124 EQUP, 132 SNDR, 143 COBJ, 144 OMOD.
; Up to 128 loaded forms of a type from aiStart on, optionally only those defined by asPlugin.
Form[] Function GetLoadedTypeArray(Int aiFormType, String asPlugin = "", Int aiStart = 0) Global Native
Int Function GetFormCountType(Int aiFormType) Global Native
Int Function GetFormTypeID(Form akForm) Global Native
; Form type of a reference's base object (JIP GetRefType).
Int Function GetRefType(ObjectReference akRef) Global Native
; Adds a keyword to a base form (JIP AssignKeyword). Runtime only.
Bool Function AssignKeyword(Form akForm, Keyword akKeyword) Global Native
Form[] Function GetFormKeywords(Form akForm) Global Native
; Equip slot form of an item (JG SetEquipType; FO4 uses Equip Slot forms). Runtime only.
Form Function GetEquipSlot(Form akItem) Global Native
Bool Function SetEquipSlot(Form akItem, Form akSlot) Global Native

; ---- References (JIP LN) -----------------------------------------------------------------
Float[] Function GetPosEx(ObjectReference akRef) Global Native
; Degrees.
Float[] Function GetAngleEx(ObjectReference akRef) Global Native
; The door a load door leads to, or None.
ObjectReference Function GetTeleportDoor(ObjectReference akDoor) Global Native
; [X, Y, Z, rotation Z in degrees] where the door places the player; empty if not a load door.
Float[] Function GetTeleportDoorDestination(ObjectReference akDoor) Global Native

; ---- Ingestibles and books ------------------------------------------------------------------
; Flags take a bit number (0-31), as in JIP. Runtime only.
Bool Function GetIngestibleFlag(Form akIngestible, Int aiFlag) Global Native
Bool Function SetIngestibleFlag(Form akIngestible, Int aiFlag, Bool abValue) Global Native
; 0-1.
Float Function GetAddictionChance(Form akIngestible) Global Native
Bool Function SetAddictionChance(Form akIngestible, Float afChance) Global Native
Form Function GetIngestibleConsumeSound(Form akIngestible) Global Native
; JG book flags (whole byte).
Int Function GetBookFlags(Form akBook) Global Native
Bool Function SetBookFlags(Form akBook, Int aiFlags) Global Native

; ---- Destruction data (JIP LN) ---------------------------------------------------------------
; akObject is a base form or a reference (its base is used). Runtime only.
Int Function GetDestructionDataHealth(Form akObject) Global Native
Bool Function SetDestructionDataHealth(Form akObject, Int aiHealth) Global Native
Int Function GetDestructionDataNumStages(Form akObject) Global Native
Bool Function GetDestructionDataTargetable(Form akObject) Global Native
Bool Function SetDestructionDataTargetable(Form akObject, Bool abTargetable) Global Native

; ---- Factions, races, magic effects (JohnnyGuitar) ---------------------------------------------
Int Function GetFactionFlags(Form akFaction) Global Native
Bool Function SetFactionFlags(Form akFaction, Int aiFlags) Global Native
Bool Function GetRaceFlag(Form akRace, Int aiFlag) Global Native
Bool Function SetRaceFlag(Form akRace, Int aiFlag, Bool abValue) Global Native
; FO4 effect archetype ID (0 value modifier, 1 script, ...).
Int Function GetBaseEffectArchetype(Form akEffect) Global Native
; The effect's primary actor value (an ActorValue form).
Form Function GetBaseEffectAV(Form akEffect) Global Native

; ---- Reference flags, extra data, life state -----------------------------------------------------
; aiMask is a flag mask (JIP): Get is True when any of its bits is set. Runtime only.
Bool Function GetReferenceFlag(ObjectReference akRef, Int aiMask) Global Native
Function SetReferenceFlag(ObjectReference akRef, Int aiMask, Bool abValue) Global Native
; Distinct items held (up to 128); aiFormType -1 = all (FO4 type IDs, see GetLoadedTypeArray).
Form[] Function GetAllItems(ObjectReference akRef, Int aiFormType = -1) Global Native
; Total base weight of everything carried.
Float Function GetInventoryWeight(ObjectReference akRef) Global Native
; aiType is a Fallout 4 extra data type ID (not New Vegas's).
Bool Function RefHasExtraData(ObjectReference akRef, Int aiType) Global Native
; 0 alive, 1 dying, 2 dead, 3 unconscious, 4 reanimate, 5 recycle, 6 restrained,
; 7 essential down, 8 bleedout.
Int Function GetLifeState(Actor akActor) Global Native
; JIP LNIsPlayable.
Bool Function IsPlayable(Form akForm) Global Native

; ---- Image files (JohnnyGuitar) -----------------------------------------------------------------
; [R, G, B] of a pixel in an uncompressed 24-bit BMP (path relative to the game folder, x/y from
; the top-left). Empty if the file can't be read.
Int[] Function GetPixelFromBMP(String asPath, Int aiX, Int aiY) Global Native
; Loose .dds files under Data\Textures\ (textures inside .ba2 archives aren't read).
Int Function GetTextureWidth(String asPath) Global Native
Int Function GetTextureHeight(String asPath) Global Native
Int Function GetTextureMipMapCount(String asPath) Global Native
; Compression FourCC, e.g. "DXT1", "DXT5", "DX10"; "" for uncompressed.
String Function GetTextureFormat(String asPath) Global Native

; ---- Events (F4SE external events) ----------------------------------------------------------
; Subscribe a script (quest, alias, effect...) with the helpers below or with F4SE's
; akReceiver.RegisterForExternalEvent(<event name>, <callback name>). F4SE keeps the
; registration in its co-save. The callback is a Function on the receiving script:
;
;   "BigIron_OnPerkChanged"   Function X(Actor akActor, Perk akPerk, Int aiRank, Bool abAdded)
;                              Player perks gained or lost (JG SetJohnnyOnAddPerk/OnRemovePerk).
;   "BigIron_OnLimbCrippled"  Function X(ObjectReference akTarget, ActorValue akLimb, Bool abCrippled)
;                              Any actor's limb crippled or restored (JG SetJohnnyOnLimbGone).
;   "BigIron_OnLevelIncrease" Function X(Int aiNewLevel)
;   "BigIron_OnLockPicked"    Function X()
;   "BigIron_OnTerminalHacked" Function X(ObjectReference akTerminal)
Function RegisterForPerkChanged(ScriptObject akReceiver, String asCallback) Global
	akReceiver.RegisterForExternalEvent("BigIron_OnPerkChanged", asCallback)
EndFunction
Function RegisterForLimbCrippled(ScriptObject akReceiver, String asCallback) Global
	akReceiver.RegisterForExternalEvent("BigIron_OnLimbCrippled", asCallback)
EndFunction
Function RegisterForLevelIncrease(ScriptObject akReceiver, String asCallback) Global
	akReceiver.RegisterForExternalEvent("BigIron_OnLevelIncrease", asCallback)
EndFunction
Function RegisterForLockPicked(ScriptObject akReceiver, String asCallback) Global
	akReceiver.RegisterForExternalEvent("BigIron_OnLockPicked", asCallback)
EndFunction
Function RegisterForTerminalHacked(ScriptObject akReceiver, String asCallback) Global
	akReceiver.RegisterForExternalEvent("BigIron_OnTerminalHacked", asCallback)
EndFunction
; asEventName is one of the names above.
Function UnregisterForBigIronEvent(ScriptObject akReceiver, String asEventName) Global
	akReceiver.UnregisterForExternalEvent(asEventName)
EndFunction
