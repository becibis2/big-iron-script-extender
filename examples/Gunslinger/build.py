"""Builds the Big Iron example mod "Gunslinger" and optionally installs it into MO2.

    python build.py            -> build into examples/Gunslinger/out/
    python build.py --install  -> also copy into the MO2 mod folder and enable it

Paths come from the FO4_DIR (game folder) and MO2_INSTANCE (MO2 instance folder) environment
variables.

What it does, the same way a mod author's setup would:
  1. Compiles Scripts/Source/User/BigIronExample/GunslingerQuest.psc with the Creation Kit's
     PapyrusCompiler, importing BigIron.psc from the *installed* Big Iron mod (not from this
     repo), so it proves a modder with only the release can compile against it.
  2. Writes BigIronExample.esl: one start-game-enabled quest with the script attached.
"""
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE / "out"
# Set FO4_DIR and MO2_INSTANCE to match your setup.
GAME = Path(os.environ.get("FO4_DIR", r"C:\Program Files (x86)\Steam\steamapps\common\Fallout 4"))
MO2 = Path(os.environ.get("MO2_INSTANCE", Path(os.environ.get("LOCALAPPDATA", "")) / "ModOrganizer" / "Fallout 4"))
BIGIRON_MOD = MO2 / "mods" / "Big Iron Script Extender"
MOD_NAME = "Big Iron Example - Gunslinger"
PLUGIN = "BigIronExample.esl"
SCRIPT = "BigIronExample:GunslingerQuest"
QUEST_EDID = "BigIronExample_GunslingerQuest"
QUEST_FID = 0x01000800  # first light-plugin object, master index 01 (Fallout4.esm is 00)


# ---------------------------------------------------------------- plugin writing (FO4, form version 131)
def sub(t, data):
    if isinstance(data, str):
        data = data.encode("cp1252") + b"\0"
    return t.encode() + struct.pack("<H", len(data)) + data


def record(t, fid, subs, flags=0, ver=131):
    body = b"".join(subs)
    return t.encode() + struct.pack("<IIIIHH", len(body), flags, fid, 0, ver, 0) + body


def group(label, records):
    body = b"".join(records)
    return b"GRUP" + struct.pack("<I4siHHHH", 24 + len(body), label.encode(), 0, 0, 0, 0, 0) + body


def wstr(s):
    b = s.encode("cp1252")
    return struct.pack("<H", len(b)) + b


def vmad(script):
    # version 6, object format 2, 1 script, status 0, 0 properties
    return struct.pack("<hhH", 6, 2, 1) + wstr(script) + b"\x00" + struct.pack("<H", 0)


def build_plugin():
    quest = record("QUST", QUEST_FID, [
        sub("EDID", QUEST_EDID),
        sub("VMAD", vmad(SCRIPT)),
        sub("FULL", "Big Iron Example: Gunslinger"),
        # Same DNAM as vanilla EMSystemQuest: start game enabled, run once off. Proven layout
        # from the Fallout 34 Casino Games plugin.
        sub("DNAM", bytes.fromhex("110100000000000000000000")),
        sub("NEXT", b""),
        sub("ANAM", struct.pack("<I", 0)),
    ])
    tes4 = record("TES4", 0, [
        sub("HEDR", struct.pack("<fiI", 1.0, 1, 0x801)),
        sub("CNAM", "Big Iron"),
        sub("SNAM", "Example mod for Big Iron Script Extender: buffs the 10mm pistol from an INI and counts kills."),
        sub("MAST", "Fallout4.esm"),
        sub("DATA", bytes(8)),
    ], flags=0x200)  # 0x200 = light (ESL) flag
    return tes4 + group("QUST", [quest])


# ---------------------------------------------------------------- scripts
def compile_scripts():
    base = OUT / "_vanilla_src"
    if not (base / "ScriptObject.psc").exists():
        import zipfile
        with zipfile.ZipFile(GAME / r"Data\Scripts\Source\Base\Base.zip") as z:
            z.extractall(base)
    bigiron_src = BIGIRON_MOD / r"Scripts\Source\User"
    if not (bigiron_src / "BigIron.psc").exists():
        sys.exit(f"Big Iron is not installed: {bigiron_src / 'BigIron.psc'} missing")
    pmmjip_src = MO2 / "mods" / "PMM JIP F4SE" / r"Scripts\Source\User"
    if not (pmmjip_src / "PMMJIP.psc").exists():
        sys.exit(f"PMM JIP F4SE (required by Big Iron) is not installed: {pmmjip_src / 'PMMJIP.psc'} missing")
    imports = ";".join(str(p) for p in [HERE / r"Scripts\Source\User", bigiron_src, pmmjip_src,
                                        GAME / r"Data\Scripts\Source", base])
    cmd = [str(GAME / r"Papyrus Compiler\PapyrusCompiler.exe"),
           # Namespaced scripts are passed relative to an import folder, as the CK does.
           r"BigIronExample\GunslingerQuest.psc",
           "-f=Institute_Papyrus_Flags.flg", f"-i={imports}", f"-o={OUT / 'Scripts'}"]
    r = subprocess.run(cmd, capture_output=True, text=True)
    print(r.stdout.strip().splitlines()[-1] if r.stdout.strip() else "")
    if r.returncode != 0:
        print(r.stdout, r.stderr)
        sys.exit("Papyrus compile failed")
    pex = OUT / "Scripts" / "BigIronExample" / "GunslingerQuest.pex"
    if not pex.exists():
        sys.exit(f"expected {pex}")
    return pex


def install():
    dst = MO2 / "mods" / MOD_NAME
    (dst / "Scripts" / "BigIronExample").mkdir(parents=True, exist_ok=True)
    (dst / r"Scripts\Source\User\BigIronExample").mkdir(parents=True, exist_ok=True)
    (dst / "Config").mkdir(parents=True, exist_ok=True)
    shutil.copy2(OUT / PLUGIN, dst / PLUGIN)
    shutil.copy2(OUT / r"Scripts\BigIronExample\GunslingerQuest.pex", dst / r"Scripts\BigIronExample")
    shutil.copy2(HERE / r"Scripts\Source\User\BigIronExample\GunslingerQuest.psc", dst / r"Scripts\Source\User\BigIronExample")
    shutil.copy2(HERE / r"Config\BigIronExample.ini", dst / "Config")

    print(f"installed files to {dst}")
    if mo2_running():
        # MO2 keeps the mod and plugin lists in memory and rewrites the profile files itself,
        # so editing them under a running MO2 can be silently undone.
        print("MO2 is running, so the profile was left alone. In MO2: press F5, tick\n"
              f"  '{MOD_NAME}' and 'Big Iron Script Extender' in the left pane, and\n"
              f"  '{PLUGIN}' in the Plugins tab.")
        return
    profile = MO2 / "profiles" / "Default"
    enable_line(profile / "modlist.txt", "+" + MOD_NAME, after="+Big Iron Script Extender")
    enable_line(profile / "plugins.txt", "*" + PLUGIN)
    enable_line(profile / "loadorder.txt", PLUGIN)
    print("enabled in the Default profile")


def mo2_running():
    r = subprocess.run(["tasklist", "/FI", "IMAGENAME eq ModOrganizer.exe", "/NH"], capture_output=True, text=True)
    return "ModOrganizer.exe" in r.stdout


def enable_line(path, line, after=None):
    raw = path.read_bytes()
    bom = raw.startswith(b"\xef\xbb\xbf")
    text = raw.decode("utf-8-sig")
    nl = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines()
    if line in lines:
        return
    key = line.lstrip("+-*").lower()
    lines = [l for l in lines if l.lstrip("+-*").lower() != key]  # drop a disabled copy
    if not (path.parent / (path.name + ".bak-bigironexample")).exists():
        shutil.copy2(path, path.parent / (path.name + ".bak-bigironexample"))
    if after and after in lines:
        lines.insert(lines.index(after), line)  # modlist: above = higher priority
    else:
        lines.append(line)
    data = (nl.join(lines) + nl).encode("utf-8")
    path.write_bytes((b"\xef\xbb\xbf" if bom else b"") + data)


def main():
    OUT.mkdir(exist_ok=True)
    pex = compile_scripts()
    (OUT / PLUGIN).write_bytes(build_plugin())
    print(f"built {OUT / PLUGIN} ({(OUT / PLUGIN).stat().st_size} bytes) and {pex.name}")
    if "--install" in sys.argv:
        install()


if __name__ == "__main__":
    main()
