#!/usr/bin/env python3
"""Checks before a release goes to Nexus Mods. Needs Python 3.11, nothing else.

  check_release.py                      the version is the same everywhere in the repository
  check_release.py 1.2.21 FILE.zip      also: this zip is the one the repository vouches for
  check_release.py --changelog 1.2.21   print what is new in that version, as plain text
"""
import hashlib, re, sys, tomllib, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODS = ("stl_steel", "stl_steel_code", "stl_grid", "stl_grid_code", "stl_survey")
MAP = "Optional showcase map"
EXTRA = ("stl_demo", "taco_valley")          # the showcase map, since 1.2.25
TEXTS = ("START_HERE.txt", "OPTIONAL_installer.bat", "README_TACO_VALLEY.txt", "CHANGELOG.txt", "README_GRID.txt", "README_STEEL_KIT.txt", "VERIFY.txt")
bad = []


def need(ok, text):
    print(("ok     " if ok else "WRONG  ") + text)
    if not ok:
        bad.append(text)


def read(name):
    return (ROOT / name).read_text(encoding="utf-8")


def changelog(version):
    m = re.search(rf"^## {re.escape(version)}\b[^\n]*\n(.*?)(?=^## |\Z)", read("CHANGELOG.md"), re.M | re.S)
    if not m:
        sys.exit(f"CHANGELOG.md has no section for {version}")
    lines = (re.sub(r"\*\*|`", "", line).strip() for line in m[1].splitlines())
    return "\n".join(line for line in lines if line)


def repository():
    n = int(re.search(r"STLG_VersionV1\(void\)\s*\{\s*return (\d+)", read("src/api.h"))[1])
    version = f"{n // 10000}.{n // 100 % 100}.{n % 100}"
    print(f"src/api.h says {version}")
    top = re.search(r"^## (\d+\.\d+\.\d+)", read("CHANGELOG.md"), re.M)[1]
    need(top == version, f"CHANGELOG.md starts with {top}")
    for rc in sorted((ROOT / "src").glob("*.rc")):
        found = set(re.findall(r'"(?:File|Product)Version", "([\d.]+)"', rc.read_text(encoding="utf-8")))
        need(found == {version}, f"src/{rc.name} says {', '.join(sorted(found))}")
    return version


def package(version, path):
    sums = ROOT / "checksums" / f"{version}.sha256"
    need(sums.exists(), f"checksums/{version}.sha256 is there")
    listed = dict(reversed(line.split()) for line in sums.read_text().splitlines() if line.strip()) if sums.exists() else {}
    got = hashlib.sha256(path.read_bytes()).hexdigest()
    need(listed.get(path.name) == got, f"{path.name} has the listed SHA-256 ({got[:12]}...)")
    with zipfile.ZipFile(path) as z:
        need(z.testzip() is None, "the zip is whole")
        names = [n for n in z.namelist() if not n.endswith("/")]
        top = "mods/" if any(n.startswith("mods/") for n in names) else ""       # one folder to drag, since 1.2.25
        ours = tuple(f"{top}{m}/" for m in (*MODS, *EXTRA)) + (() if top else (f"{MAP}/",))
        stray = [n for n in names if n not in TEXTS and (not n.startswith(ours) or ".." in n or "\\" in n)]
        need(not stray, f"only the kit's own files ({len(names)})" + "".join(f"\n         {n}" for n in stray[:10]))
        for mod in MODS:
            try:
                has = tomllib.loads(z.read(f"{top}{mod}/mod.toml").decode("utf-8-sig")).get("version")
            except KeyError:
                has = "no mod.toml"
            need(has == version, f"{mod}: {has}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["--changelog"]:
        print(changelog(a[1]))
        sys.exit()
    version = repository()
    if a:
        need(a[0] == version, f"the release is {a[0]}")
        package(a[0], Path(a[1]))
        changelog(a[0])
    print(f"\n{len(bad)} wrong" if bad else "\nAll good")
    sys.exit(bool(bad))
