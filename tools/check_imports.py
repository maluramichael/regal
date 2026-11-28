"""Prüft, ob eine Exe auf XP startet: PE-Kopf meldet 5.x und jeder Import steht in den Exporten der echten XP-DLLs.

Aufruf (in WSL): python3 tools/check_imports.py build/regal.exe _xpdll
_xpdll enthält die DLLs aus C:\\WINDOWS\\system32 von usagi (per `xpctl get`, nicht im Repo).
"""
import re
import subprocess
import sys
from pathlib import Path

OBJDUMP = "i686-w64-mingw32-objdump"


def dump(path: Path) -> str:
    return subprocess.run([OBJDUMP, "-p", str(path)], capture_output=True, text=True, check=True).stdout


def imports(text: str) -> dict[str, set[str]]:
    out: dict[str, set[str]] = {}
    cur = None
    for line in text.splitlines():
        m = re.match(r"\s*DLL Name: (\S+)", line)
        if m:
            cur = m.group(1).lower()
            out[cur] = set()
            continue
        if cur and not line.strip():
            if out[cur]:
                cur = None
            continue
        m = re.match(r"\s*[0-9a-f]+\s+\d+\s+(\S+)$", line)
        if cur and m:
            out[cur].add(m.group(1))
    return out


def exports(text: str) -> set[str]:
    table = text.split("[Ordinal/Name Pointer] Table", 1)
    return set(re.findall(r"^\s*\[\s*\d+\] (\S+)", table[1], re.M)) if len(table) == 2 else set()


def main() -> int:
    exe, dlldir = Path(sys.argv[1]), Path(sys.argv[2])
    text = dump(exe)
    bad = 0
    for field in ("MajorOSystemVersion", "MajorSubsystemVersion"):
        m = re.search(rf"{field}\s+(\d+)", text)
        if not m or int(m.group(1)) > 5:
            print(f"FEHLER {field} = {m.group(1) if m else '?'} (XP braucht 5)")
            bad += 1
    for dll, names in sorted(imports(text).items()):
        f = dlldir / dll
        if not f.exists():
            print(f"FEHLER {dll}: nicht in {dlldir} (gibt es auf XP nicht oder fehlt)")
            bad += 1
            continue
        missing = names - exports(dump(f))
        for n in sorted(missing):
            print(f"FEHLER {dll}: {n} fehlt auf XP")
        bad += len(missing)
        print(f"ok {dll}: {len(names) - len(missing)} von {len(names)} Importen vorhanden")
    print("XP-tauglich" if not bad else f"{bad} Probleme")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
