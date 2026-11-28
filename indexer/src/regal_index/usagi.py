"""Verbindung zum XP-Rechner über den xpctl-Client (Unterprozess, nur stdlib)."""
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

SKIP_GROUPS = {"Tools", "(Desktop)"}


def _env(host: str) -> dict[str, str]:
    env = dict(os.environ)
    env["XPCTL_HOST"] = host
    env["PYTHONIOENCODING"] = "utf-8"
    return env


def _xpctl(xpctl: Path, host: str, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run([sys.executable, str(xpctl), *args], env=_env(host), capture_output=True,
                          text=True, encoding="utf-8", timeout=300)


def parse_desk_list(text: str) -> list[tuple[str, str]]:
    """Zeilen 'Gruppe | Name | Icon' aus `xpctl desk list`; Tools, lose Verknüpfungen und Summe fallen weg."""
    out = []
    for line in text.splitlines():
        parts = [p.strip() for p in line.split("|")]
        if len(parts) < 2 or parts[0] in SKIP_GROUPS or parts[0].startswith("Summe"):
            continue
        out.append((parts[0], parts[1]))
    return out


def list_shortcuts(xpctl: Path, host: str) -> list[tuple[str, str]]:
    r = _xpctl(xpctl, host, "desk", "list")
    if r.returncode != 0:
        raise RuntimeError(f"xpctl desk list: {r.stderr.strip()}")
    return parse_desk_list(r.stdout)


def _sha1(p: Path) -> str:
    return hashlib.sha1(p.read_bytes()).hexdigest()


def push(xpctl: Path, host: str, files: list[Path], dest: str, state: Path) -> int:
    """Schiebt nur geänderte Dateien (sha1 gegen `state`). Liefert die Anzahl übertragener Dateien."""
    done = json.loads(state.read_text(encoding="utf-8")) if state.exists() else {}
    sent = 0
    for i, f in enumerate(files):
        h = _sha1(f)
        if done.get(f.name) == h:
            continue
        args = ["put", str(f), dest.rstrip("\\") + "\\"]
        if sent == 0:
            args.append("--mkdir")
        r = _xpctl(xpctl, host, *args)
        if r.returncode != 0:
            raise RuntimeError(f"xpctl put {f.name}: {r.stderr.strip()}")
        done[f.name] = h
        sent += 1
        state.write_text(json.dumps(done, indent=0), encoding="utf-8")
    return sent
