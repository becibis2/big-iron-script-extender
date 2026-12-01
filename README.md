# Big Iron Script Extender

An F4SE plugin that brings the JIP LN NVSE and JohnnyGuitar NVSE function libraries to
Fallout 4 Papyrus. Scripts call them as globals on the `BigIron` script:

```papyrus
Float dps = BigIron.CalculateShotsPerSec(MyGun) * BigIron.GetWeaponTraitNumeric(MyGun, 0)
BigIron.AuxVarSetFloat(Game.GetPlayer(), "KillsWithBigIron", 1.0)
BigIron.ModLogPrint("MyMod", "Fired " + BigIron.GetCurrentAmmoRounds(Game.GetPlayer()) + " left")
```

The NVSE functions are rewritten against Fallout 4's engine. Only the names and behaviour are
carried over; no NVSE code is used. See [docs/FUNCTION_MAP.md](docs/FUNCTION_MAP.md) for the
status of all ~1,450 JIP and JohnnyGuitar functions.

## Making a mod with Big Iron

Big Iron 0.1.0 has **72 Papyrus functions**: 70 natives plus the script-level helpers
`IsPMMJIPLinked` and `IsReady`. Of those, 58 port JIP LN / JohnnyGuitar NVSE functions and 14 are
Big Iron additions:
- weapon type, ammo get/set;
- open-menu count, console ref, teammate count;
- form flags, form type;
- version info;
- PMM JIP status and readiness.

1. Install Big Iron (it ships `Scripts\Source\User\BigIron.psc`, so the Creation Kit finds it).
2. Call the functions as globals from any script: `BigIron.GetINIFloat("Main:fMult", "MyMod")`.
3. Guard against a missing DLL. A native call without BigIron.dll logs a Papyrus error and
   returns 0/None, so check `BigIron.GetVersion() > 0` once, in your quest's init.
4. Changes to base records (`SetWeaponTraitNumeric`, `SetFormFlag`, ...) last only until the
   game restarts. Re-apply them in `OnPlayerLoadGame`. Aux variables *are* saved.
5. List Big Iron as a requirement. Your mod doesn't need to bundle anything from it.

A complete example is in [`examples/Gunslinger`](examples/Gunslinger). It's a light plugin (ESL)
with one start-game-enabled quest that:
- reads settings with `GetINIFloat`;
- buffs the 10mm pistol with `SetWeaponTraitNumeric`, re-applying on every load without
  stacking (it keeps the original values in aux variables);
- counts kills with saved aux variables;
- logs with `ModLogPrint`.

`python examples/Gunslinger/build.py --install` compiles it against the installed BigIron.psc
and builds the ESL. The self-test (`cgf "BigIronTest.Run"` in the console) exercises every function.

## Companion: PMM JIP F4SE

[PMM JIP F4SE](https://github.com/becibis2/pmm-jip-f4se) ports the JIP LN areas listed in `PMM_AREAS` in
`tools/triage.py` (actors, cells/world/weather, quests/messages, sound, nodes, events); those show
as "PMM JIP" in the function map and are not ported here. Big Iron shares its services with it
(and any other plugin) through `include/BigIronAPI.h`, broadcast over F4SE messaging on
`kPostLoad`.

## Requirements

- Fallout 4 1.11.240 (Anniversary / next-gen) and F4SE 0.7.x
- [Address Library for F4SE](https://www.nexusmods.com/fallout4/mods/47327)
- **[PMM JIP F4SE](https://github.com/becibis2/pmm-jip-f4se)** 0.1.0 or newer: required. At load, Big Iron checks with F4SE that
  `PMMJIP.dll` is loaded. If it's missing or too old, Big Iron shows a warning box and logs it
  (Big Iron itself keeps working). In Papyrus, `BigIron.IsReady()` is true only when both plugins
  are loaded and linked. `BigIron.psc` calls `PMMJIP.psc`, so compiling against Big Iron also
  needs PMM JIP's `Scripts\Source\User\PMMJIP.psc` on the import path.

## Building

Needs Visual Studio 2022+ with the C++ workload and [xmake](https://xmake.io) 3.0+.

```bat
git clone --recurse-submodules https://github.com/becibis2/big-iron-script-extender
cd big-iron-script-extender
xmake build
```

The DLL lands in `build\windows\x64\releasedbg\BigIron.dll`.
`scripts\Source\User\BigIron.psc` compiles with the Creation Kit's PapyrusCompiler
(`Institute_Papyrus_Flags.flg`, importing the vanilla and F4SE script sources).

## Install layout

```
Data\F4SE\Plugins\BigIron.dll
Data\Scripts\BigIron.pex
Data\Scripts\Source\User\BigIron.psc
```

## Layout

| Path | What |
|---|---|
| `src/main.cpp` | Plugin entry, Papyrus registration, co-save hookup |
| `src/Papyrus/*.cpp` | One file per function group |
| `src/AuxVars.*` | Auxiliary variable store, saved in the F4SE co-save |
| `scripts/Source/User/BigIron.psc` | Papyrus declarations |
| `tools/triage.py` | Regenerates `docs/FUNCTION_MAP.md` |

## License

GPL-3.0-or-later with the CommonLibF4 modding exception (see `extern/commonlibf4/EXCEPTIONS`),
because the plugin links CommonLibF4.
