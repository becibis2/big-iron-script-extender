Scriptname BigIronExample:GunslingerQuest extends Quest
{Example mod built on Big Iron Script Extender.

Buffs the vanilla 10mm pistol from settings in Data\Config\BigIronExample.ini, counts the
player's kills in a saved aux variable, and logs to
Documents\My Games\Fallout4\F4SE\BigIron_BigIronExample.log.

Shows the usual Big Iron pattern for runtime edits: base-record changes reset when the game
restarts, so they are re-applied on every load, and the value written last is kept in an aux
variable so a load inside the same session doesn't stack the buff twice.}

String Property IniFile = "BigIronExample" AutoReadOnly
String Property LogName = "BigIronExample" AutoReadOnly
Int Property kTraitDamage = 0 AutoReadOnly
Int Property kTraitCapacity = 1 AutoReadOnly

Weapon Pistol

Event OnQuestInit()
	RegisterForRemoteEvent(Game.GetPlayer(), "OnPlayerLoadGame")
	RegisterForRemoteEvent(Game.GetPlayer(), "OnKill")
	Setup()
EndEvent

Event Actor.OnPlayerLoadGame(Actor akSender)
	Setup()
EndEvent

Event Actor.OnKill(Actor akSender, Actor akVictim)
	If !Pistol || akSender.GetEquippedWeapon() != Pistol
		Return
	EndIf
	Actor player = Game.GetPlayer()
	Float kills = BigIron.AuxVarGetFloat(player, "BigIronExample_PistolKills") + 1.0
	BigIron.AuxVarSetFloat(player, "BigIronExample_PistolKills", kills)
	Int every = BigIron.GetINIFloat("Gunslinger:iNotifyEvery", IniFile, 5.0) as Int
	If every > 0 && (kills as Int) % every == 0
		Debug.Notification("Gunslinger: " + kills as Int + " kills with the 10mm")
	EndIf
	BigIron.ModLogPrint(LogName, "Kill #" + kills as Int + ": " + akVictim.GetDisplayName() + " at " + BigIron.GetDistance3D(player, akVictim) as Int + " units, " + BigIron.GetCurrentAmmoRounds(player) + " rounds left")
EndEvent

Function Setup()
	If !BigIron.IsReady()
		Debug.MessageBox("Big Iron Example needs Big Iron Script Extender and PMM JIP F4SE (both with F4SE).")
		Return
	EndIf

	Pistol = Game.GetFormFromFile(0x00004822, "Fallout4.esm") as Weapon
	If !Pistol
		BigIron.ModLogPrint(LogName, "10mm pistol not found")
		Return
	EndIf

	Float damageMult = BigIron.GetINIFloat("Gunslinger:fDamageMult", IniFile, 1.5)
	Int magBonus = BigIron.GetINIFloat("Gunslinger:iMagazineBonus", IniFile, 4.0) as Int

	Int damage = ApplyTrait(kTraitDamage, "Damage", damageMult, 0)
	Int capacity = ApplyTrait(kTraitCapacity, "Capacity", 1.0, magBonus)

	; Big Iron events (F4SE keeps the registration; repeating it on load is harmless).
	BigIron.RegisterForPerkChanged(Self, "OnBigIronPerkChanged")
	BigIron.RegisterForLevelIncrease(Self, "OnBigIronLevelIncrease")
	BigIron.RegisterForLimbCrippled(Self, "OnBigIronLimbCrippled")

	Int kills = BigIron.AuxVarGetFloat(Game.GetPlayer(), "BigIronExample_PistolKills") as Int
	String msg = "Gunslinger active: 10mm damage " + damage + ", magazine " + capacity + ", " + kills + " kills so far"
	Debug.Notification(msg)
	BigIron.ModLogPrint(LogName, msg + " (Big Iron " + BigIron.GetVersionString() + ", difficulty " + BigIron.GetGameDifficulty() + ")")
EndFunction

; Sets trait = base * mult + add, where base is the record's own value. The value we last
; wrote is kept in an aux var on the weapon: if the record still holds it, the game was not
; restarted, so the original base (also kept) is used instead of re-buffing the buffed value.
Int Function ApplyTrait(Int aiTrait, String asKey, Float afMult, Int aiAdd)
	Float current = BigIron.GetWeaponTraitNumeric(Pistol, aiTrait)
	Float base = current
	If BigIron.AuxVarGetType(Pistol, "Applied" + asKey) == 1 && current == BigIron.AuxVarGetFloat(Pistol, "Applied" + asKey)
		base = BigIron.AuxVarGetFloat(Pistol, "Base" + asKey)
	EndIf
	Int target = Math.Floor(base * afMult + 0.5) + aiAdd
	BigIron.SetWeaponTraitNumeric(Pistol, aiTrait, target)
	BigIron.AuxVarSetFloat(Pistol, "Base" + asKey, base)
	BigIron.AuxVarSetFloat(Pistol, "Applied" + asKey, BigIron.GetWeaponTraitNumeric(Pistol, aiTrait))
	BigIron.ModLogPrint(LogName, asKey + ": base " + base as Int + " -> " + target, 2)
	Return target
EndFunction

; ---- Big Iron event callbacks ----------------------------------------------------------
Function OnBigIronPerkChanged(Actor akActor, Perk akPerk, Int aiRank, Bool abAdded)
	String verb = "lost"
	If abAdded
		verb = "gained"
	EndIf
	BigIron.ModLogPrint(LogName, "Perk " + verb + ": " + akPerk + " rank " + aiRank)
	If abAdded
		Debug.Notification("Big Iron saw a new perk: " + akPerk.GetName())
	EndIf
EndFunction

Function OnBigIronLevelIncrease(Int aiNewLevel)
	BigIron.ModLogPrint(LogName, "Reached level " + aiNewLevel)
EndFunction

Function OnBigIronLimbCrippled(ObjectReference akTarget, ActorValue akLimb, Bool abCrippled)
	If abCrippled
		BigIron.ModLogPrint(LogName, akTarget + " crippled " + akLimb)
	EndIf
EndFunction
