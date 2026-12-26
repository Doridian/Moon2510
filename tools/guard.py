#!/usr/bin/env python3
"""Keep the game out of the repository.

Checks every file git would commit (the index, or with --tracked every
tracked file) and fails if one is any of:

- a file of the game: its sha1 is in lostsouls.sha1;
- of a kind the game ships or the analysis produces (executables, archives,
  music, video, disassembly, Ghidra/IDA databases, ...), by extension;
- under a directory that holds the player's files or generated output;
- bigger than MAX_SIZE, unless listed in ALLOW_BIG (nothing of ours should
  be: the port reads the player's own files at run time) or one of the redrawn
  pictures, the PNG files in PICTURES (art/README.md).

Run by the pre-commit hook (tools/hooks/pre-commit, `make setup` installs
it) and by CI (`--tracked`).
"""
from __future__ import annotations

import hashlib
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAX_SIZE = 512 * 1024
ALLOW_BIG = {"LICENSE"}
PICTURES = "art/pictures/"

BANNED_EXT = {
    # the game's own kinds
    ".exe", ".dll", ".wd", ".wd1", ".mp2", ".mp3", ".wav", ".ogg",
    ".tex", ".msh", ".lnd", ".eco", ".ec", ".fnt", ".pcx", ".tga", ".jpg",
    ".jpeg", ".bmp", ".dds", ".avi", ".mpg", ".mpeg", ".vdf", ".acf",
    # the analysis' and the build's
    ".obj", ".lib", ".pdb", ".ilk", ".map", ".idb", ".i64", ".gzf", ".gpr",
    ".rep", ".bin", ".zip", ".7z", ".rar", ".cab", ".iso",
}
BANNED_DIRS = ("orig/", "orig-lostsouls/", "build/", "scratch/", "ghidra/", "ghidra-lostsouls/", "dump/")
SUMS = ("lostsouls.sha1",)


def known_hashes() -> set[str]:
    sums: set[str] = set()
    for name in SUMS:
        for line in (ROOT / name).read_text().splitlines():
            if line and not line.startswith("#"):
                sums.add(line.split()[0].lower())
    return sums


def git_files(tracked: bool) -> list[str]:
    if tracked:
        cmd = ["git", "ls-files", "-z"]
    else:
        cmd = ["git", "diff", "--cached", "--name-only", "--diff-filter=ACMR", "-z"]
    out = subprocess.run(cmd, cwd=ROOT, check=True, capture_output=True).stdout
    return [p for p in out.decode().split("\0") if p]


def blob(path: str, tracked: bool) -> bytes:
    # what would be committed: the index's copy, not the working tree's
    spec = f":{path}"
    return subprocess.run(["git", "show", spec], cwd=ROOT, check=True,
                          capture_output=True).stdout


def main() -> int:
    tracked = "--tracked" in sys.argv[1:]
    sums = known_hashes()
    bad: list[tuple[str, str]] = []
    for path in git_files(tracked):
        low = path.lower()
        if any(low.startswith(d) or f"/{d}" in low or low == d.rstrip("/") for d in BANNED_DIRS):
            bad.append((path, "in a directory that is never committed"))
            continue
        if Path(low).suffix in BANNED_EXT:
            bad.append((path, f"a {Path(low).suffix} file"))
            continue
        data = blob(path, tracked)
        if hashlib.sha1(data).hexdigest() in sums:
            bad.append((path, "a file of the game (its sha1 is in lostsouls.sha1)"))
        elif path.startswith(PICTURES):
            if not data.startswith(b"\x89PNG\r\n\x1a\n"):
                bad.append((path, "not a PNG file"))
        elif len(data) > MAX_SIZE and path not in ALLOW_BIG:
            bad.append((path, f"{len(data)} bytes, over {MAX_SIZE}"))
    for path, why in bad:
        print(f"guard: {path}: {why}", file=sys.stderr)
    if bad:
        print("guard: refusing; nothing of the game may be committed (CLAUDE.md)",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
