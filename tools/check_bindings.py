"""Checks that every native in BigIron.psc is bound in the DLL with matching argument and
return types, and that nothing is bound without a declaration. Exit code 1 on any problem."""
import glob, re, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
M = {"int": {"std::int32_t"}, "float": {"float"}, "bool": {"bool"}, "string": {"std::string_view", "std::string"},
     "int[]": {"std::vector<std::int32_t>"}, "float[]": {"std::vector<float>"}, "string[]": {"std::vector<std::string>"},
     "form[]": {"std::vector<RE::TESForm*>"}, "objectreference[]": {"std::vector<RE::TESObjectREFR*>"},
     "actor[]": {"std::vector<RE::Actor*>"},
     "form": {"RE::TESForm*"}, "objectreference": {"RE::TESObjectREFR*"}, "actor": {"RE::Actor*"},
     "weapon": {"RE::TESObjectWEAP*"}, "ammo": {"RE::TESAmmo*"}, "projectile": {"RE::BGSProjectile*"},
     "keyword": {"RE::BGSKeyword*"}, "formlist": {"RE::BGSListForm*"}, "none": {"void"}}
psc = (ROOT / "scripts/Source/User/BigIron.psc").read_text(encoding="utf-8")
src = "".join(Path(f).read_text(encoding="utf-8") + "\n" for f in glob.glob(str(ROOT / "src/**/*.cpp"), recursive=True))
binds = dict(re.findall(r'BindNativeMethod\(SCRIPT_NAME,\s*"(\w+)",\s*(\w+)', src))
bad, names = 0, set()
for m in re.finditer(r"^\s*(?:([\w\[\]]+)\s+)?Function\s+(\w+)\s*\(([^)]*)\)\s*Global\s+Native", psc, re.M | re.I):
    ret, name, args = m.groups(); ret = (ret or "None").lower(); names.add(name)
    if name in [n for n in names if n != name and n.lower() == name.lower()]:
        print("DUPLICATE", name); bad += 1
    ptypes = [a.strip().split()[0].lower() for a in args.split(",") if a.strip()]
    fn = binds.get(name)
    if not fn:
        print("UNBOUND", name); bad += 1; continue
    sig = re.search(r"([\w:<>\*]+(?:<[^>]*>)?)\s+" + fn + r"\(Static,?\s*([^)]*)\)", src)
    if not sig:
        print("NO SIGNATURE", name); bad += 1; continue
    cret = sig.group(1); cargs = [" ".join(a.split()[:-1]) for a in sig.group(2).split(",") if a.strip()]
    errs = []
    if cret not in M.get(ret, set()): errs.append(f"ret {ret} vs {cret}")
    for i, (p, c) in enumerate(zip(ptypes, cargs)):
        if c not in M.get(p, set()): errs.append(f"arg{i} {p} vs {c}")
    if len(ptypes) != len(cargs): errs.append(f"argc {len(ptypes)} vs {len(cargs)}")
    if errs: bad += 1; print(name, errs)
extra = set(binds) - names
if extra: print("BOUND BUT NOT DECLARED", extra); bad += len(extra)
print(f"{len(names)} natives declared, {len(binds)} bound, {bad} problems")
sys.exit(1 if bad else 0)
