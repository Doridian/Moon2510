#!/usr/bin/env python3
"""config/symbols.tsv and config/regions.tsv: reading and checking them.

  tools/symbols.py --check   both well-formed, sorted, no duplicate
                             address or name, every line with evidence
                             (CI runs it; no game needed)
  tools/symbols.py --sort    sort symbols.tsv in place (after a merge)
"""
from __future__ import annotations

import os
import re
import sys
from collections.abc import Iterator
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SYMBOLS = game.CONFIG / "symbols.tsv"
REGIONS = game.CONFIG / "regions.tsv"
KINDS = {"func", "data", "vtable"}
NAME = re.compile(r"^[A-Za-z_?$@][A-Za-z0-9_?$@<>:~,]*$")
TEXT = game.THIS.text
IMAGE = game.THIS.image


class Symbol(NamedTuple):
    address: int
    kind: str
    name: str
    evidence: str
    line: int


class Region(NamedTuple):
    start: int
    end: int
    region: str
    evidence: str
    line: int


def _rows(path: Path) -> Iterator[tuple[int, list[str]]]:
    for i, raw in enumerate(path.read_text().splitlines(), 1):
        if not raw.strip() or raw.startswith("#"):
            continue
        yield i, raw.split("\t")


def load(errors: list[str] | None = None, path: Path | None = None) -> list[Symbol]:
    out: list[Symbol] = []
    for i, cols in _rows(path or SYMBOLS):
        if len(cols) != 4:
            (errors if errors is not None else []).append(f"symbols.tsv:{i}: want 4 tab-separated columns")
            continue
        try:
            a = int(cols[0], 16)
        except ValueError:
            (errors if errors is not None else []).append(f"symbols.tsv:{i}: bad address {cols[0]!r}")
            continue
        out.append(Symbol(a, cols[1], cols[2], cols[3], i))
    return out


def addresses(kind: str = "") -> dict[str, int]:
    """{name: address} of the names (of one kind) in the game the tools work
    on: its own config/symbols.tsv's and, in a game but the first, the first
    game's where the pairs say what they are there."""
    out: dict[str, int] = {}
    if game.THIS is not game.FIRST:
        for s in load(path=game.FIRST.config / "symbols.tsv"):
            at = game.here(s.address)
            if at is not None and kind in ("", s.kind):
                out[s.name] = at
    out.update({s.name: s.address for s in load() if kind in ("", s.kind)})
    return out


def load_regions(errors: list[str] | None = None) -> list[Region]:
    out: list[Region] = []
    for i, cols in _rows(REGIONS):
        if len(cols) != 4:
            (errors if errors is not None else []).append(f"regions.tsv:{i}: want 4 tab-separated columns")
            continue
        out.append(Region(int(cols[0], 16), int(cols[1], 16), cols[2], cols[3], i))
    return out


def region_of(regions: list[Region], addr: int) -> str:
    for r in regions:
        if r.start <= addr < r.end:
            return r.region
    return ""


def check(fatal: bool = False) -> bool:
    err: list[str] = []
    syms = load(err)
    seen_a: dict[int, int] = {}
    seen_n: dict[str, int] = {}
    prev = -1
    for s in syms:
        where = f"symbols.tsv:{s.line}"
        if s.kind not in KINDS:
            err.append(f"{where}: kind {s.kind!r} not one of {sorted(KINDS)}")
        if not NAME.match(s.name):
            err.append(f"{where}: name {s.name!r} isn't a C++ identifier")
        if re.match(r"^(FUN|DAT|LAB|thunk_FUN)_", s.name):
            err.append(f"{where}: {s.name} is Ghidra's default name; leave it out")
        if not s.evidence.strip() or s.evidence.strip().upper().startswith("TODO"):
            err.append(f"{where}: {s.name}: no evidence yet (say what the name rests on)")
        if s.address <= prev:
            err.append(f"{where}: not sorted by address (tools/symbols.py --sort)")
        prev = s.address
        lo, hi = TEXT if s.kind == "func" else IMAGE
        if not lo <= s.address < hi:
            err.append(f"{where}: {s.address:08x} outside {'.text' if s.kind == 'func' else 'the image'}")
        if s.address in seen_a:
            err.append(f"{where}: {s.address:08x} also on line {seen_a[s.address]}")
        if s.name in seen_n:
            err.append(f"{where}: {s.name} also on line {seen_n[s.name]}")
        seen_a[s.address] = s.line
        seen_n[s.name] = s.line
    regs = load_regions(err)
    if regs:
        if regs[0].start != TEXT[0] or regs[-1].end != TEXT[1]:
            err.append(f"regions.tsv: must cover .text, {TEXT[0]:08x}-{TEXT[1]:08x}")
        for a, b in zip(regs, regs[1:]):
            if a.end != b.start:
                err.append(f"regions.tsv:{b.line}: gap or overlap after {a.end:08x}")
        for r in regs:
            if not r.evidence.strip():
                err.append(f"regions.tsv:{r.line}: no evidence")
    for e in err:
        print(e, file=sys.stderr)
    if err and fatal:
        sys.exit(1)
    return not err


def sort() -> None:
    lines = SYMBOLS.read_text().splitlines()
    head = [l for l in lines if l.startswith("#") or not l.strip()]
    body = [l for l in lines if l.strip() and not l.startswith("#")]
    body.sort(key=lambda l: int(l.split("\t")[0], 16))
    SYMBOLS.write_text("\n".join(head + body) + "\n")


if __name__ == "__main__":
    if "--sort" in sys.argv:
        sort()
    ok = check()
    print("symbols: ok" if ok else "symbols: errors", file=sys.stderr)
    sys.exit(0 if ok else 1)
