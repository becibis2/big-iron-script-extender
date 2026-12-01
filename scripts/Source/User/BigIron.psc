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
