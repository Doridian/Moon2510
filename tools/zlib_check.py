#!/usr/bin/env python3
"""zlib 1.1.3 built with VC6, against the game's copy (make zlib-check).

The game links zlib 1.1.3 built from source with its own compiler
(config/regions.tsv). zlib is open source, so this is the toolchain's test:
fetch it (pinned sha256) into build/zlib/, compile each file with the flags
below through tools/vc6.sh, and compare every function config/symbols.tsv
names in the zlib region (tools/fcompare.py). Every one must match.

  --flags "..."   other cl flags, to try alternatives
"""
import argparse
import hashlib
import os
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
URL = "https://zlib.net/fossils/zlib-1.1.3.tar.gz"
SHA256 = "cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4"
FILES = ["adler32", "deflate", "infblock", "infcodes", "inffast", "inflate",
         "inftrees", "infutil", "trees", "zutil"]
# /O2 /Oy-: optimised, frame pointers kept. /Gz: __stdcall by default, which
# zlib's own helpers have in the game. ZLIB_DLL with _WINDOWS: its exports WINAPI.
FLAGS = "/nologo /c /W3 /O2 /Oy- /Gz /DZLIB_DLL /D_WINDOWS /DWIN32"


def fetch(dest):
    src = dest / "zlib-1.1.3"
    if src.is_dir():
        return src
    dest.mkdir(parents=True, exist_ok=True)
    tgz = dest / "zlib-1.1.3.tar.gz"
    if not tgz.exists():
        print(f"zlib-check: fetching {URL}")
        # curl first: it uses the system's certificates where Python's may not find them
        if subprocess.run(["curl", "-sSfL", "-o", str(tgz), URL]).returncode:
            urllib.request.urlretrieve(URL, tgz)
    if hashlib.sha256(tgz.read_bytes()).hexdigest() != SHA256:
        tgz.unlink()
        raise SystemExit("zlib-check: the download's sha256 is wrong")
    with tarfile.open(tgz) as t:
        t.extractall(dest, filter="data")
    return src


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--flags", default=FLAGS)
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()

    regions = symbols.load_regions()
    named = [s for s in symbols.load() if symbols.region_of(regions, s.address) == "zlib"]
    if not named:
        raise SystemExit("zlib-check: no zlib names in config/symbols.tsv")

    work = ROOT / "build" / "zlib"
    src = fetch(work)
    objdir = work / "obj"
    objdir.mkdir(exist_ok=True)
    for f in FILES:
        r = subprocess.run(["nice", "-n", "10", str(ROOT / "tools" / "vc6.sh"), *args.flags.split(),
                            f"/Fo{objdir / f}.obj", f"{f}.c"], cwd=src, capture_output=True, text=True)
        if r.returncode:
            sys.stdout.write(r.stdout + r.stderr)
            raise SystemExit(f"zlib-check: {f}.c didn't compile")

    bad = 0
    for f in FILES:
        cmd = [sys.executable, "-I", str(ROOT / "tools" / "fcompare.py"), str(objdir / f"{f}.obj")]
        if args.verbose:
            cmd.append("-v")
        r = subprocess.run(cmd, capture_output=True, text=True)
        for line in r.stdout.splitlines():
            if "not in config/symbols.tsv" in line and not args.verbose:
                continue
            print(line)
            st = line.split()[0] if line.split() else ""
            if st not in ("match", "-") and not line.startswith(" " * 8):
                bad += 1
    print("zlib-check: every named zlib function matches" if not bad
          else f"zlib-check: {bad} named functions don't match")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
