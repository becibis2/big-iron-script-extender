# Big Iron mod log

Facts learned while building Big Iron. Newest first.

## 2026-12-01: plugin interface for PMM JIP F4SE
- New `include/BigIronAPI.h` (`Interface001`, plain C ABI): version + aux-variable get/set/erase.
  `src/API.cpp` broadcasts it on F4SE `kPostLoad` as message type 'BIAP' with a null receiver,
  so any plugin listening to "BigIron" gets `msg->data` = the struct.
- JIP areas actors, cells/world/weather, quests/messages, sound, nodes and events moved to
  PMM JIP F4SE (`PMM_AREAS` in tools/triage.py); 362 functions now show as "PMM JIP".

## 2026-12-01: reading JIP LN and JohnnyGuitar instead of decompiling

**Sources.** Both originals are open source, so they were read directly rather than decompiled:

- JIP LN NVSE: github.com/jazzisparis/JIP-LN-NVSE (GPL-3.0, last push 2024-06-10).
- JohnnyGuitar NVSE: github.com/carxt/JohnnyGuitarNVSE, `dev` branch (LGPL-2.1).

Local clones live in `%USERPROFILE%\nvse-reference\` and stay out of this repo.

**Matching the source to the DLL.** The source was checked against the `jip_nvse.pdb` that ships
with 57.30 (Nexus archive `JIP LN NVSE Plugin-58277-57-30-1716662080.7z`):

- The PDB has 1,117 `kCommandInfo_*` symbols. The source defines 1,121 commands with
  `DEFINE_COMMAND*` / `DEFINE_CMD*`.
- Every PDB command is in the source. The source adds PlaceModel, SetChanceNoneGlobal and
  SetWobblesRotation, so it is slightly newer than 57.30.

### Oracle check: GetStringHash
JIP's `StrHashCS` and `StrHashCI` (`internal/containers.cpp`) are hand-written x86 assembly. The
algorithm:

- Start from the seed `0xD39CA509`.
- For each byte `c` at index `i`: `h -= c << {4,12,20,0}[i % 4]`, then `h = h * 31`, written in the
  assembly as `(h << 5) - h`.
- The CI version maps each byte through `kLwrCaseConverter`, which only folds ASCII A-Z.
- An empty or null string hashes to 0.

To prove the port, JIP's assembly was compiled as x86 next to the C++ port (scratch
`hashoracle/oracle.cpp`) and run on 10 strings: 0 mismatches. Reference values:

| String | CS | CI |
|---|---|---|
| abc | A859B267 | A859B267 |
| Big Iron | 4762FA27 | A255F627 |
| BIG IRON | 8DDEFE07 | A255F627 |

JIP's default is case-insensitive. Big Iron used FNV-1a until this check and now matches JIP.

### Behaviour adopted from the source
| Function | JIP / JG behaviour (file) | Change in Big Iron |
|---|---|---|
| GetStringHash | Asm hash above, CI default, optional case flag (jip_fn_string.h) | Ported bit-exact; added `abCaseSensitive` |
| FileExists | Path relative to `Data\`, optional is-folder flag (ln_fn_utility.h) | Was game-root relative; now Data-relative + `abIsFolder` |
| GetFilesInFolder / GetFoldersInFolder | `Data\` relative, wildcard filter default `*` | Was extension filter; now wildcard |
| ReadStringFromFile | Game-root relative; start line 1-based; line count default -1 = all, 0 = nothing (jip_fn_utility.h) | Default count now -1, 0 returns "" |
| INI functions | `Data\Config\<file>` with the extension after the last '.' swapped for `ini`; value name `Section:Key` with `:` `/` `\` as separator (GetINIPath, GetValueDelim) | Was separate section/key args; now JIP's syntax and argument order |
| GetINISection / GetINISectionNames / RemoveINISection | Section helpers | Newly ported (section returns `Key=Value` strings, since Papyrus has no string map) |
| IsDLLLoaded (JG) | Always appends `.dll`; by default only DLLs whose path is under the game folder count | Same, plus `abCheckOutsideGameFolder` |
| ModLogPrint | `Mod Logs\<calling plugin>.log`, indent level 0-40 | Keeps an explicit mod name and the Documents log folder; added `aiIndent` |
| Aux variables | Type codes 1 float, 2 ref, **4 string**. Get with a negative index reads the last element. Set with a negative index or index == size appends; index > size fails; a new variable is only created at index <= 0. Erase returns the new size, or -1 (jip_fn_aux_variable.h, jip_core.h) | All adopted (string was 3; set used to pad) |
| GetDistance2D/3D | FLT_MAX if None or not `GetInSameCellOrWorld` (ln_fn_math.h) | Was -1 / ignored cells |
| GetCurrentAmmoRounds | 0 with no ammo info | Was -1 for None |
| Clamp (JG) | `v < min ? min : v > max ? max : v`, no swapping of bounds | Was swapping reversed bounds |
| HSVtoRGB / RGBtoHSV (JG) | Hue >= 360 counts as 0, s <= 0 is grey; RGB inputs are doubles and not clamped | Ported JG's formulas exactly |

### Known deliberate differences (documented in BigIron.psc)
- **Aux variable owner.** JIP keys an explicitly passed reference on its *base form*, and scopes
  variables per calling plugin unless the name starts with `_`. Papyrus natives can't see the
  calling plugin, so Big Iron keys on the reference itself and shares variables across mods.
  Big Iron also allows a None owner for global variables; JIP rejects owner 0.
- **INI default file.** JIP defaults the INI file to the calling plugin's name. Big Iron requires
  the file argument.
- **CalculateShotsPerSec.** JIP times the actor's attack animation for semi-autos, and uses
  `fireRate * animMult^2` for automatics, including weapon-mod effect 8. Big Iron only
  approximates from the base WEAP record for now.
- **GetLinearVelocity (JG).** JG reads a named node's Havok rigid body, and only for dynamic
  bodies. Big Iron returns the whole reference's velocity; the per-node form needs FO4's hknp bodies.
- **MO2 and IsDLLLoaded.** Under MO2's VFS, plugin DLLs load from the mods folder. JG's default
  check therefore reports them as outside the game folder; pass `abCheckOutsideGameFolder` to
  find them.

## 2026-12-01: CommonLibF4 API notes
- `F4SE::SerializationInterface::ResolveFormID(old)` returns `std::optional<TESFormID>`.
- The console's selected reference is `RE::Console::GetCurrentPickREFR()`, an `ObjectRefHandle`;
  call `.get()` for a `NiPointer`.
- Papyrus has no exponent literals (`1.0e30` won't compile).
- The 10mm pistol is `Fallout4.esm` `00004822`; its EDID is `10mm`.
