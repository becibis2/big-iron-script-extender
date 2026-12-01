Scriptname BigIronTest Hidden
{Self-test for Big Iron Script Extender. In game, open the console and run:
    cgf "BigIronTest.Run"
Results go to Documents\My Games\Fallout4\F4SE\BigIron_Test.log and the Papyrus log,
with a pass/fail summary in a message box.

Expected values come from JIP LN / JohnnyGuitar source behaviour (see MODLOG.md);
string hashes were checked against JIP's own assembly compiled as an oracle.

Save-game check for aux variables: run it, save, load that save, run it again.
"Persistent counter" must go up by one each run, and "*temp" must not survive the load.

Files written: Data\BigIronTest\test.txt and Data\Config\BigIronTest.ini
(under MO2 these land in the overwrite folder).}

; r[0] = passed, r[1] = failed
Function Check(Int[] r, String asName, Bool abOK, String asDetail = "") Global
	String line
	If abOK
		r[0] = r[0] + 1
		line = "PASS  " + asName
	Else
		r[1] = r[1] + 1
		line = "FAIL  " + asName
	EndIf
	If asDetail != ""
		line = line + "  (" + asDetail + ")"
	EndIf
	Note(line)
EndFunction

Function Note(String asText) Global
	Debug.Trace("[BigIronTest] " + asText)
	BigIron.ModLogPrint("Test", asText)
EndFunction

Bool Function Near(Float a, Float b, Float tolerance = 0.01) Global
	Return Math.Abs(a - b) <= tolerance
EndFunction

Function Run() Global
	Int[] r = new Int[2]
	Note("===== Big Iron self-test start =====")

	Int ver = BigIron.GetVersion()
	Check(r, "GetVersion", ver == 1, "got " + ver)
	If ver < 1
		Debug.MessageBox("BigIron.dll is not loaded (GetVersion returned " + ver + "). Check f4se.log.")
		Return
	EndIf
	String verStr = BigIron.GetVersionString()
	Check(r, "GetVersionString", verStr == "0.1.0", verStr)

	; Required companion: PMM JIP F4SE.
	Check(r, "IsPMMJIPLoaded", BigIron.IsPMMJIPLoaded())
	String pmmVer = BigIron.GetPMMJIPVersionString()
	Check(r, "GetPMMJIPVersionString", pmmVer != "", "got '" + pmmVer + "'")
	Check(r, "IsPMMJIPLinked (shared aux vars)", BigIron.IsPMMJIPLinked())
	Check(r, "IsReady", BigIron.IsReady())
	If BigIron.IsPMMJIPLinked()
		; A variable written by Big Iron must be visible to PMM JIP through the shared store.
		BigIron.AuxVarSetFloat(None, "*BigIronTest_Shared", 77.0)
		Note("INFO  PMMJIP.GetBigIronVersion() = " + PMMJIP.GetBigIronVersion())
		Check(r, "PMMJIP sees Big Iron version", PMMJIP.GetBigIronVersion() == BigIron.GetVersion())
		BigIron.AuxVarErase(None, "*BigIronTest_Shared")
	EndIf

	TestMath(r)
	TestStrings(r)
	TestFiles(r)
	TestForms(r)
	TestRefs(r)
	TestWeapons(r)
	TestUI(r)
	TestAuxVars(r)

	String summary = "Big Iron self-test: " + r[0] + " passed, " + r[1] + " failed."
	Note("===== " + summary + " =====")
	Debug.MessageBox(summary + "\nDetails: Documents\\My Games\\Fallout4\\F4SE\\BigIron_Test.log")
EndFunction

Function TestMath(Int[] r) Global
	Check(r, "Clamp", Near(BigIron.Clamp(5.0, 0.0, 3.0), 3.0) && Near(BigIron.Clamp(-2.0, 0.0, 3.0), 0.0) && Near(BigIron.Clamp(1.5, 0.0, 3.0), 1.5))
	; JG does not swap reversed bounds: -1 < min(3) -> 3.
	Check(r, "Clamp reversed bounds (JG)", Near(BigIron.Clamp(-1.0, 3.0, 0.0), 3.0))
	Check(r, "Lerp", Near(BigIron.Lerp(0.0, 10.0, 0.5), 5.0))
	Check(r, "Remap", Near(BigIron.Remap(5.0, 0.0, 10.0, 0.0, 100.0), 50.0))
	Check(r, "Remap zero range", Near(BigIron.Remap(5.0, 1.0, 1.0, 7.0, 9.0), 7.0))
	Check(r, "Sign", BigIron.Sign(-2.0) == -1 && BigIron.Sign(0.0) == 0 && BigIron.Sign(7.0) == 1)
	Float a = BigIron.fAtan2(1.0, 1.0)
	Check(r, "fAtan2", Near(a, 45.0), "got " + a)
	Check(r, "GetVector3DDistance", Near(BigIron.GetVector3DDistance(0.0, 0.0, 0.0, 3.0, 4.0, 0.0), 5.0))

	Float[] vals = new Float[3]
	vals[0] = 1.0
	vals[1] = 5.0
	vals[2] = 3.0
	Check(r, "GetMaxOf", Near(BigIron.GetMaxOf(vals), 5.0))
	Check(r, "GetMinOf", Near(BigIron.GetMinOf(vals), 1.0))

	Int[] rgb = BigIron.HSVtoRGB(0.0, 1.0, 1.0)
	Check(r, "HSVtoRGB red", rgb.Length == 3 && rgb[0] == 255 && rgb[1] == 0 && rgb[2] == 0, rgb as String)
	rgb = BigIron.HSVtoRGB(360.0, 1.0, 1.0)
	Check(r, "HSVtoRGB hue 360 = 0 (JG)", rgb[0] == 255 && rgb[1] == 0 && rgb[2] == 0, rgb as String)
	rgb = BigIron.HSVtoRGB(200.0, 0.0, 0.5)
	Check(r, "HSVtoRGB grey", rgb[0] == 128 && rgb[1] == 128 && rgb[2] == 128, rgb as String)
	Float[] hsv = BigIron.RGBtoHSV(0.0, 255.0, 0.0)
	Check(r, "RGBtoHSV", hsv.Length == 3 && Near(hsv[0], 120.0) && Near(hsv[1], 1.0) && Near(hsv[2], 1.0), hsv as String)
EndFunction

Function TestStrings(Int[] r) Global
	; Values produced by JIP LN's StrHashCS/StrHashCI assembly (oracle run, MODLOG.md).
	Int h = BigIron.GetStringHash("abc")
	Check(r, "GetStringHash abc", h == -1470516633, "got " + h)                ; 0xA859B267
	h = BigIron.GetStringHash("Big Iron")
	Check(r, "GetStringHash CI", h == -1571424729, "got " + h)                 ; 0xA255F627
	Check(r, "GetStringHash CI ignores case", BigIron.GetStringHash("BIG IRON") == h)
	h = BigIron.GetStringHash("Big Iron", True)
	Check(r, "GetStringHash CS", h == 1197668903, "got " + h)                  ; 0x4762FA27
	Check(r, "GetStringHash empty", BigIron.GetStringHash("") == 0)

	Check(r, "sv_RegexMatch", BigIron.sv_RegexMatch("Big Iron", "B.g .*") && !BigIron.sv_RegexMatch("Big Iron", "^Iron"))
	String rep = BigIron.sv_RegexReplace("a1b2", "[0-9]", "")
	Check(r, "sv_RegexReplace", rep == "ab", "got " + rep)
	String[] found = BigIron.sv_RegexSearch("a1b22c333", "[0-9]+")
	Check(r, "sv_RegexSearch", found.Length == 3 && found[2] == "333", found as String)
	Check(r, "bad regex is safe", !BigIron.sv_RegexMatch("x", "(unclosed"))
EndFunction

Function TestFiles(Int[] r) Global
	; Read/Write: relative to the game folder.
	String path = "Data\\BigIronTest\\test.txt"
	Check(r, "WriteStringToFile", BigIron.WriteStringToFile(path, "line1\nline2\nline3", False))
	String line2 = BigIron.ReadStringFromFile(path, 2, 1)
	Check(r, "ReadStringFromFile (line 2)", line2 == "line2", "got '" + line2 + "'")
	Check(r, "ReadStringFromFile count 0 = nothing", BigIron.ReadStringFromFile(path, 1, 0) == "")
	BigIron.WriteStringToFile(path, "\nline4", True)
	String all = BigIron.ReadStringFromFile(path)
	Check(r, "WriteStringToFile append", BigIron.sv_RegexMatch(all, "[\\s\\S]*line4$"), all)
	Check(r, "forward slashes", BigIron.ReadStringFromFile("Data/BigIronTest/test.txt", 1, 1) == "line1")

	; FileExists / folder listing: relative to Data\ (JIP).
	Check(r, "FileExists (Data-relative)", BigIron.FileExists("BigIronTest\\test.txt"))
	Check(r, "FileExists folder flag", BigIron.FileExists("BigIronTest", True) && !BigIron.FileExists("BigIronTest\\test.txt", True))
	String[] files = BigIron.GetFilesInFolder("BigIronTest", "*.txt")
	Check(r, "GetFilesInFolder *.txt", files.Find("test.txt") >= 0, files as String)
	Check(r, "GetFilesInFolder filter miss", BigIron.GetFilesInFolder("BigIronTest", "*.esp").Length == 0)
	String[] folders = BigIron.GetFoldersInFolder("", "BigIron*")
	Check(r, "GetFoldersInFolder wildcard", folders.Find("BigIronTest") >= 0, folders as String)

	Check(r, "sandbox blocks ..", !BigIron.FileExists("..\\..\\..\\Windows\\win.ini") && !BigIron.WriteStringToFile("..\\escape.txt", "x"))
	Check(r, "sandbox blocks absolute", !BigIron.FileExists("C:\\Windows\\win.ini"))

	; INI: "Section:Key", file in Data\Config with extension swapped for .ini.
	Check(r, "SetINIFloat", BigIron.SetINIFloat("Main:fValue", 2.5, "BigIronTest"))
	Float f = BigIron.GetINIFloat("Main:fValue", "BigIronTest", -1.0)
	Check(r, "GetINIFloat", Near(f, 2.5), "got " + f)
	Check(r, "SetINIString '/' delim + .esp name", BigIron.SetINIString("Strings/sName", "Big Iron", "BigIronTest.esp"))
	String s = BigIron.GetINIString("Strings:sName", "BigIronTest", "missing")
	Check(r, "GetINIString", s == "Big Iron", "got " + s)
	Check(r, "INI name without delimiter fails", BigIron.GetINIString("NoDelimiter", "BigIronTest", "dflt") == "dflt")
	String[] secs = BigIron.GetINISectionNames("BigIronTest")
	Check(r, "GetINISectionNames", secs.Find("Main") >= 0 && secs.Find("Strings") >= 0, secs as String)
	String[] kv = BigIron.GetINISection("Strings", "BigIronTest")
	Check(r, "GetINISection", kv.Find("sName=Big Iron") >= 0, kv as String)
	Check(r, "RemoveINIKey", BigIron.RemoveINIKey("Main:fValue", "BigIronTest"))
	f = BigIron.GetINIFloat("Main:fValue", "BigIronTest", -1.0)
	Check(r, "INI default after remove", Near(f, -1.0), "got " + f)
	Check(r, "RemoveINISection", BigIron.RemoveINISection("Strings", "BigIronTest") && BigIron.GetINISectionNames("BigIronTest").Find("Strings") < 0)

	; Under MO2 the DLL is loaded from the mods folder, which JG counts as "outside the game
	; folder"; so only the abCheckOutsideGameFolder form is asserted.
	Check(r, "IsDLLLoaded BigIron (anywhere)", BigIron.IsDLLLoaded("BigIron", True))
	Note("INFO  IsDLLLoaded(BigIron) game-folder-only = " + BigIron.IsDLLLoaded("BigIron"))
	Check(r, "IsDLLLoaded missing", !BigIron.IsDLLLoaded("NotARealDll123", True))
	BigIron.ModLogPrint("Test", "indented by 4 (ModLogPrint aiIndent)", 4)
EndFunction

Function TestForms(Int[] r) Global
	Actor player = Game.GetPlayer()
	Form playerBase = player.GetBaseObject()
	String[] mods = BigIron.GetFormMods(playerBase)
	Check(r, "GetFormMods", mods.Length >= 1 && mods[0] == "Fallout4.esm", mods as String)
	Note("INFO  IsFormOverridden(player base) = " + BigIron.IsFormOverridden(playerBase))
	String t = BigIron.GetFormTypeString(playerBase)
	Check(r, "GetFormTypeString", t == "NPC_", "got " + t)
	Note("INFO  GetFormFlags(player base) = " + BigIron.GetFormFlags(playerBase))
	Check(r, "GetFormFlag(0) is false", !BigIron.GetFormFlag(playerBase, 0))

	Form pistol = Game.GetFormFromFile(0x00004822, "Fallout4.esm")
	If pistol
		Bool had = BigIron.GetFormFlag(pistol, 0x00000002)
		BigIron.SetFormFlag(pistol, 0x00000002, !had)
		Bool flipped = BigIron.GetFormFlag(pistol, 0x00000002) != had
		BigIron.SetFormFlag(pistol, 0x00000002, had)
		Check(r, "SetFormFlag", flipped && BigIron.GetFormFlag(pistol, 0x00000002) == had)
	EndIf

	Form q = BigIron.EditorIDToForm("MQ101")
	Check(r, "EditorIDToForm(MQ101)", q != None, q as String)
	If q
		String eid = BigIron.GetEditorID(q)
		Check(r, "GetEditorID(MQ101)", eid == "MQ101", "got '" + eid + "'")
	EndIf
	Check(r, "EditorIDToForm(missing)", BigIron.EditorIDToForm("NoSuchEditorID_BigIron") == None)
EndFunction

Function TestRefs(Int[] r) Global
	Actor player = Game.GetPlayer()
	Check(r, "GetDistance3D self", Near(BigIron.GetDistance3D(player, player), 0.0))
	Check(r, "GetDistance2D self", Near(BigIron.GetDistance2D(player, player), 0.0))
	Float huge = 1000000000.0 * 1000000000.0 * 1000000000.0  ; 1e27; Papyrus has no exponent literals
	Check(r, "GetDistance None = FLT_MAX (JIP)", BigIron.GetDistance3D(None, player) > huge && BigIron.GetDistance2D(player, None) > huge)
	Float[] v = BigIron.GetLinearVelocity(player)
	Check(r, "GetLinearVelocity", v.Length == 3, v as String)
	Int rounds = BigIron.GetCurrentAmmoRounds(player)
	Check(r, "GetCurrentAmmoRounds", rounds >= 0, "got " + rounds + " (equip a gun for a meaningful value)")
	Int diff = BigIron.GetGameDifficulty()
	Check(r, "GetGameDifficulty", diff >= 0 && diff <= 6, "got " + diff)
	Int mates = BigIron.GetTeammateCount()
	Check(r, "GetTeammateCount", mates >= 0, "got " + mates)
	Note("INFO  GetConsoleRef = " + BigIron.GetConsoleRef() + " (click a ref in the console before running to test)")
EndFunction

Function TestWeapons(Int[] r) Global
	Weapon pistol = Game.GetFormFromFile(0x00004822, "Fallout4.esm") as Weapon
	If !pistol
		Check(r, "10mm pistol lookup", False, "Fallout4.esm 00004822 is not a Weapon")
		Return
	EndIf
	Note("INFO  testing on " + pistol.GetName())

	Float dmg = BigIron.GetWeaponTraitNumeric(pistol, 0)
	Check(r, "GetWeaponTraitNumeric damage", dmg > 0.0, "got " + dmg)
	Float cap = BigIron.GetWeaponTraitNumeric(pistol, 1)
	Check(r, "GetWeaponTraitNumeric capacity", cap > 0.0, "got " + cap)

	Float speed = BigIron.GetWeaponTraitNumeric(pistol, 2)
	Bool setOK = BigIron.SetWeaponTraitNumeric(pistol, 2, speed + 1.0)
	Float speed2 = BigIron.GetWeaponTraitNumeric(pistol, 2)
	BigIron.SetWeaponTraitNumeric(pistol, 2, speed)
	Check(r, "SetWeaponTraitNumeric round trip", setOK && Near(speed2, speed + 1.0) && Near(BigIron.GetWeaponTraitNumeric(pistol, 2), speed))
	Check(r, "SetWeaponTraitNumeric bad trait", !BigIron.SetWeaponTraitNumeric(pistol, 999, 1.0))

	Int type = BigIron.GetWeaponType(pistol)
	Check(r, "GetWeaponType gun", type == 9, "got " + type)
	Int wflags = BigIron.GetWeaponFlags(pistol)
	BigIron.SetWeaponFlags(pistol, wflags)
	Check(r, "Get/SetWeaponFlags", BigIron.GetWeaponFlags(pistol) == wflags, "flags " + wflags)

	Ammo am = BigIron.GetWeaponAmmo(pistol)
	Check(r, "GetWeaponAmmo", am != None, am as String)
	BigIron.SetWeaponAmmo(pistol, am)
	Check(r, "SetWeaponAmmo", BigIron.GetWeaponAmmo(pistol) == am)
	Projectile proj = BigIron.GetWeaponProjectile(pistol)
	Check(r, "GetWeaponProjectile", proj != None, proj as String)
	Float sps = BigIron.CalculateShotsPerSec(pistol)
	Check(r, "CalculateShotsPerSec", sps >= 0.0, "got " + sps)
EndFunction

Function TestUI(Int[] r) Global
	String[] menus = BigIron.GetOpenMenus()
	Check(r, "GetOpenMenus", menus.Length > 0, menus as String)
	Int count = BigIron.GetOpenMenuCount()
	Check(r, "GetOpenMenuCount", count > 0, "got " + count)
EndFunction

Function TestAuxVars(Int[] r) Global
	Actor player = Game.GetPlayer()

	Float runs = BigIron.AuxVarGetFloat(None, "BigIronTest_Runs") + 1.0
	BigIron.AuxVarSetFloat(None, "BigIronTest_Runs", runs)
	Note("INFO  Persistent counter = " + runs as Int + " (save, reload, run again: it should go up by 1)")
	Note("INFO  *temp survived from a previous run before load? " + (BigIron.AuxVarGetSize(None, "*BigIronTest_Temp") > 0))
	BigIron.AuxVarSetFloat(None, "*BigIronTest_Temp", 1.0)

	Form owner = Game.GetFormFromFile(0x00004822, "Fallout4.esm")
	BigIron.AuxVarEraseAll(owner)

	Check(r, "AuxVarSet returns true", BigIron.AuxVarSetFloat(owner, "f", 1.5) && BigIron.AuxVarSetString(owner, "s", "hello") && BigIron.AuxVarSetForm(owner, "r", player))
	Check(r, "AuxVar float", Near(BigIron.AuxVarGetFloat(owner, "f"), 1.5))
	Check(r, "AuxVar string", BigIron.AuxVarGetString(owner, "s") == "hello")
	Check(r, "AuxVar form", BigIron.AuxVarGetForm(owner, "r") == player)
	Check(r, "AuxVar names case-insensitive", Near(BigIron.AuxVarGetFloat(owner, "F"), 1.5))
	Check(r, "AuxVarGetType JIP codes", BigIron.AuxVarGetType(owner, "f") == 1 && BigIron.AuxVarGetType(owner, "r") == 2 && BigIron.AuxVarGetType(owner, "s") == 4 && BigIron.AuxVarGetType(owner, "none") == 0)

	BigIron.AuxVarSetFloat(owner, "arr", 10.0, -1)
	BigIron.AuxVarSetFloat(owner, "arr", 20.0, -1)
	BigIron.AuxVarSetFloat(owner, "arr", 30.0, 2)      ; index == size appends
	Check(r, "AuxVar append (-1 and index==size)", BigIron.AuxVarGetSize(owner, "arr") == 3 && Near(BigIron.AuxVarGetFloat(owner, "arr", 2), 30.0))
	Check(r, "AuxVar get -1 = last (JIP)", Near(BigIron.AuxVarGetFloat(owner, "arr", -1), 30.0))
	Check(r, "AuxVar set past end fails (JIP)", !BigIron.AuxVarSetFloat(owner, "arr", 5.0, 7) && BigIron.AuxVarGetSize(owner, "arr") == 3)
	Check(r, "AuxVar new var at index > 0 fails (JIP)", !BigIron.AuxVarSetFloat(owner, "fresh", 5.0, 3) && BigIron.AuxVarGetSize(owner, "fresh") == 0)
	Int left = BigIron.AuxVarErase(owner, "arr", 0)
	Check(r, "AuxVarErase index returns new size", left == 2 && Near(BigIron.AuxVarGetFloat(owner, "arr", 0), 20.0), "got " + left)
	Check(r, "AuxVarErase missing = -1", BigIron.AuxVarErase(owner, "nope") == -1)

	String[] names = BigIron.AuxVarGetNames(owner)
	Check(r, "AuxVarGetNames", names.Length == 4, names as String)
	Check(r, "AuxVarErase whole", BigIron.AuxVarErase(owner, "s") == 0 && BigIron.AuxVarGetSize(owner, "s") == 0)
	BigIron.AuxVarEraseAll(owner)
	Check(r, "AuxVarEraseAll", BigIron.AuxVarGetNames(owner).Length == 0)
	Check(r, "AuxVar wrong type read", Near(BigIron.AuxVarGetFloat(None, "BigIronTest_Runs"), runs) && BigIron.AuxVarGetString(None, "BigIronTest_Runs") == "")
EndFunction
