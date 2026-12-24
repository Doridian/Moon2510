#!/usr/bin/env python3
"""config/lostsouls/hooks.tsv from what our functions are found to be.

  hooktable.py check [-j N] [--runs N] [--time N] [--through CMD] [NAME...]
              equivcheck for each function in src/ that doesn't match (or
              those named) and hasn't been checked as it's compiled now. The
              verdicts are kept in build/lostsouls/equivcheck/verdicts.tsv by
              a hash of the function's code. --through: the command that runs
              it elsewhere, given equivcheck.py and its arguments (a script
              that copies the tree to a server first). The hashes are this
              tree's as it starts, so the tree may change while it runs
  hooktable.py write [--notes TSV...]
              the table: every function that matches the original's, those
              equivcheck agrees on (equiv, with the verdict; a reason first
              where a --notes line has one: address or name, ..., equiv,
              reason), and the fixes already in it. Left out: what
              config/lostsouls/hooks-out.tsv names, with why, what uses a name
              without a pair, what equivcheck reached little of, and the rest of a
              group of config/lostsouls/hooks-together.tsv that lacks one of
              them. Prints how many of each
  hooktable.py read NAME WHY
              a function equivcheck disagrees on, read by somebody who didn't
              write it, against the original block by block, and the same: what
              the difference really is goes into config/lostsouls/hooks-read.tsv
              with the hash of its code, and write takes it as an equivalent
              while that's its code

config/lostsouls/proven.tsv is for what equivcheck reaches little of: address,
name, what proves it, what that covered. Either a check of its own (then
equivcheck's verdict doesn't matter), or "read by" somebody who didn't write it,
or "equivcheck" itself with more runs or first values than check gives it (for
these two its verdict still has to agree as far as it gets). A family is one
line, "-" and a pattern as the name (RegisterGoal_*). The table's note says it.
It's true of the code as it was then: check or read it again when it changes.

After make hook-objects. The first game's table is written by hand.
"""
from __future__ import annotations

import argparse
import concurrent.futures
import fnmatch
import functools
import hashlib
import os
import re
import shlex
import subprocess
import sys
import textwrap
from collections import Counter
from collections.abc import Iterable, Iterator
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fcompare  # noqa: E402
import game  # noqa: E402
import names  # noqa: E402
import hook  # noqa: E402

ROOT = game.ROOT
OUT = game.CONFIG / "hooks-out.tsv"
PROVEN = game.CONFIG / "proven.tsv"
READ = game.CONFIG / "hooks-read.tsv"
SAME = game.CONFIG / "same.tsv"
VERDICTS = game.THIS.build / "equivcheck" / "verdicts.tsv"
LEAST = 60          # per cent of the blocks equivcheck has to reach, if proven.tsv has nothing
NOTE = 48           # characters of a noted reason: the guard refuses a table over 512 KB
AGREES = ("agrees", "agrees, part", "agrees, but")
SHOWN = re.compile(r"([0-9a-f]{8})  ([a-z, ]+), (\d+)% of the blocks reached .*, (\d+) of (\d+) runs ended: (.*)")
# Agreements that say too little: with what the virtual calls pop guessed again
# (its runs may agree by not ending), and with most runs not ended
GUESSED, UNENDED = "agrees, guessed", "agrees, unended"
GUESS = "what a virtual call takes off the stack, guessed again"


class Ours(NamedTuple):
    addr: int
    name: str
    match: bool
    code: str           # a hash of its code and what that uses


def compared(obj: Path) -> list[tuple[int, str, bool]]:
    """fcompare's lines for an object: (address, name, whether it matches)."""
    r = subprocess.run([sys.executable, "-I", str(ROOT / "tools" / "fcompare.py"), str(obj)],
                       capture_output=True, text=True)
    out: list[tuple[int, str, bool]] = []
    for line in r.stdout.splitlines():
        if m := re.match(r"\s*(match|reloc|\d+%)\s+([0-9a-f]{8})\s+(\S+)", line):
            out.append((int(m[2], 16), m[3], m[1] == "match"))
    return out


NUMBERED = re.compile(r"(?<=\$)[LTSE]\d+")      # the names the compiler numbers through a file: labels, constants, statics


def tables(sec: fcompare.Section, coff: fcompare.Coff, f: fcompare.Function, end: int) -> str:
    """What lies between a function's code and the next one's: its switches'
    tables, each address by its place in the function."""
    data = sec.data[f.end:end].rstrip(b"\x90\xcc")
    to = [f"{off - f.start}>{coff.symbols[si].value - f.start}" for off, (si, _) in sorted(sec.relocs.items())
          if f.end <= off < end and si in coff.symbols]
    raw = bytearray(data)
    for off in sec.relocs:
        if f.end <= off < f.end + len(raw):
            raw[off - f.end:off - f.end + 4] = b"\0\0\0\0"
    return f"{raw.hex()} {' '.join(to)}"


def hashes(obj: Path, imports: dict[str, int], named: dict[str, int]) -> dict[str, str]:
    """{function: a hash of its bytes and of where each name in it is}. A name
    the compiler has numbered goes by what it stands for, as its number changes
    with every function added above: a label by its place in the function, a
    constant by its bytes, a static of the function's by its order in it."""
    coff = fcompare.Coff(obj)
    out: dict[str, str] = {}
    functions = coff.functions()
    for f in functions:
        sec = coff.sections[f.sec - 1]
        h = hashlib.sha1(sec.data[f.start:f.end])
        seen: dict[str, int] = {}
        switches = False
        for off, (si, _) in sorted(sec.relocs.items()):
            if f.start <= off < f.end and si in coff.symbols:
                s = coff.symbols[si]
                name = s.name
                if m := NUMBERED.search(name):
                    if m[0][0] == "L" and s.sec == f.sec:
                        name = f"$L+{s.value - f.start}"
                        switches |= s.value >= f.end
                    elif m[0][0] == "T" and s.sec > 0:
                        held = coff.sections[s.sec - 1]
                        end = min([y.value for y in coff.symbols.values() if y.sec == s.sec and y.value > s.value]
                                  + [len(held.data)])
                        name = f"$T={held.data[s.value:end].hex()}"
                    else:
                        name = NUMBERED.sub(f"{m[0][0]}{seen.setdefault(name, len(seen))}", name)
                h.update(f"{off - f.start} {name} {hook.resolve(s.name, imports, named)}\n".encode())
        if switches:
            end = min([g.start for g in functions if g.sec == f.sec and g.start > f.start] + [len(sec.data)])
            h.update(tables(sec, coff, f, end).encode())
        out[fcompare.plain(f.name)] = h.hexdigest()[:16]
    return out


def objects() -> list[Path]:
    objs = sorted((hook.OBJ / "src").glob("*.obj"))
    if not objs:
        raise SystemExit("hooktable: no objects: make hook-objects")
    return objs


def all_ours() -> list[Ours]:
    _, imports, named = hook.original_addresses()
    objs = objects()
    out: dict[int, Ours] = {}
    with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as pool:
        for obj, rows in zip(objs, pool.map(compared, objs)):
            code = hashes(obj, imports, named)
            for addr, name, match in rows:
                # two of ours at one address: the one that matches
                if addr not in out or match and not out[addr].match:
                    out[addr] = Ours(addr, name, match, code[name])
    return [out[a] for a in sorted(out)]


def verdicts() -> dict[tuple[str, str], tuple[str, str]]:
    """{(name, hash): (verdict, how much was run)}"""
    if not VERDICTS.exists():
        return {}
    rows = (line.split("\t") for line in VERDICTS.read_text().splitlines())
    return {(r[0], r[1]): (r[2], r[3]) for r in rows}


def read_ones() -> dict[tuple[str, str], str]:
    """{(name, hash): what equivcheck's difference is}"""
    if not READ.exists():
        return {}
    rows = (line.split("\t") for line in READ.read_text().splitlines() if line and not line.startswith("#"))
    return {(r[0], r[1]): r[2] for r in rows}


def versions(name: str, code: str) -> list[str]:
    """The code, and what it was before by same.tsv (tools/samecheck.py), and
    before that: what proves any of these proves this one."""
    out = [code]
    for c in out:
        out += [b for b in before().get((name, c), []) if b not in out]
    return out


@functools.cache
def before() -> dict[tuple[str, str], list[str]]:
    """{(name, code): the codes it's shown to do the same as}"""
    out: dict[tuple[str, str], list[str]] = {}
    for line in SAME.read_text().splitlines() if SAME.exists() else []:
        if line and not line.startswith("#"):
            _, name, code, was, *_ = line.split("\t")
            out.setdefault((name, code), []).append(was)
    return out


def cmd_read(args: argparse.Namespace) -> int:
    code = next((o.code for o in all_ours() if o.name == args.name), None)
    if code is None:
        raise SystemExit(f"hooktable: no {args.name} in src/'s objects")
    kept = [line for line in READ.read_text().splitlines() if line.split("\t")[0] != args.name] if READ.exists() else [
        "# Functions of ours that equivcheck disagrees on and that were read against the original block by block:",
        "# what the difference is. Good for the code with this hash only (tools/hooktable.py read).",
        "# Columns: name\tcode\twhy"]
    head = [line for line in kept if line.startswith("#")]
    rows = sorted([line for line in kept if not line.startswith("#")] + [f"{args.name}\t{code}\t{args.why}"])
    READ.write_text("\n".join(head + rows) + "\n")
    return 0


def shown(lines: Iterable[str]) -> Iterator[tuple[str, str, str]]:
    """(name, verdict, how much was run) of each function in equivcheck's output."""
    last: tuple[str, str, str] | None = None
    for line in lines:
        if m := SHOWN.match(line):
            if last:
                yield last
            few = m[2] in AGREES and int(m[4]) * 2 < int(m[5])
            last = m[6].strip(), UNENDED if few else m[2], f"{m[4]} of {m[5]} runs, {m[3]}% of the blocks"
        elif last and line.strip() == GUESS and last[1] in AGREES:
            last = last[0], GUESSED, last[2]
    if last:
        yield last


def cmd_check(args: argparse.Namespace) -> int:
    known = verdicts()
    todo = {o.name: o for o in all_ours()
            if (o.name in args.function if args.function else
                not o.match and not any((o.name, c) in known for c in versions(o.name, o.code)))}
    print(f"hooktable: {len(todo)} to check", flush=True)
    if not todo:
        return 0
    VERDICTS.parent.mkdir(parents=True, exist_ok=True)
    first = shlex.split(args.through) if args.through else [sys.executable, "-I"]
    count: Counter[str] = Counter()
    left = dict(todo)
    with open(VERDICTS, "a") as f:
        while left:
            p = subprocess.Popen([*first, "tools/equivcheck.py", "-j", str(args.jobs), "--runs", str(args.runs),
                                  *(["--time", str(args.time)] if args.time else []), *left],
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, cwd=ROOT)
            assert p.stdout
            said: list[str] = []
            for name, verdict, ran in shown(kept(p.stdout, said)):
                if name in left:
                    f.write("\t".join((name, left.pop(name).code, verdict, ran)) + "\n")
                    f.flush()
                    count[verdict] += 1
            p.wait()
            # it refuses the whole list for a name it doesn't know: without those, once more
            refused = {n for line in said if line.startswith("equivcheck: not in") for n in line.replace(",", " ").split() if n in left}
            if not refused:
                break
            print("hooktable: equivcheck doesn't know " + ", ".join(sorted(refused)), flush=True)
            for n in refused:
                del left[n]
    print("hooktable: " + ", ".join(f"{n} {v}" for v, n in count.most_common()))
    if left:
        print(f"hooktable: {len(left)} without a verdict; equivcheck ended with {p.returncode}: " + "".join(said[-3:]))
    return 1 if left else 0


def kept(lines: Iterable[str], last: list[str]) -> Iterator[str]:
    """The lines, and the last of them in LAST too."""
    for line in lines:
        last.append(line)
        del last[:-20]
        yield line


def reasons(files: list[str]) -> dict[str, str]:
    """{name: why it's an equivalent} from the notes: the name and the status
    in the first columns, whichever way round the address and the name are."""
    out: dict[str, str] = {}
    for file in files:
        for line in Path(file).read_text(errors="replace").splitlines():
            c = [x.strip() for x in line.split("\t")]
            if "equiv" in c[:-1]:
                at = c.index("equiv")
                why = " ".join(c[at + 1:]).split("; equivcheck")[0].strip(" ;")
                for name in c[:at]:
                    if why and not re.fullmatch(r"(0x)?[0-9a-f]{8}", name):
                        out[name] = why
    return out


def proven(ours: list[Ours]) -> dict[str, tuple[str, str]]:
    """{name: (what proves it, what that covered)}; a line for nothing of ours is refused."""
    out: dict[str, tuple[str, str]] = {}
    if not PROVEN.exists():
        return out
    for line in PROVEN.read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        c = [x.strip() for x in line.split("\t")]
        if len(c) != 4 or not all(c) or not re.fullmatch(r"[0-9a-f]{8}|-", c[0]):
            raise SystemExit(f"hooktable: {PROVEN.name}: not address, name, check, what it covered: {line!r}")
        named = [o.name for o in ours if (fnmatch.fnmatchcase(o.name, c[1]) if c[0] == "-" else
                                          (f"{o.addr:08x}", o.name) == (c[0], c[1]))]
        if not named:
            raise SystemExit(f"hooktable: {PROVEN.name}: not ours at that address: {c[0]} {c[1]}")
        for name in named:
            out.setdefault(name, (c[2], c[3]))
    return out


def cmd_write(args: argparse.Namespace) -> int:
    ours = all_ours()
    known = verdicts()
    why = reasons(args.notes)
    other = proven(ours)
    read = read_ones()
    out_of = {line.split("\t")[0] for line in OUT.read_text().splitlines()
              if line.strip() and not line.startswith("#")} if OUT.exists() else set[str]()
    fixes = {r[1]: line for line in hook.TABLE.read_text().splitlines()
             if len(r := line.split("\t")) > 3 and r[2] == "fix"}
    objs = objects()
    defined, undefined = hook.defined_and_undefined(objs)
    symbol = hook.functions(defined)
    _, imports, named = hook.original_addresses()
    # what has no address: a name src/ doesn't define, or a function of its own
    # that the original must have somewhere
    missing = {n for n in undefined if n != "__fltused" and hook.resolve(n, imports, named) is None}
    missing |= {s for p, s in symbol.items() if re.search(r"(FUN|LS)_[0-9a-f]{8}$", p)
                and hook.resolve(s, imports, named) is None}
    stuck = hook.without_address(objs, missing)
    exe = fcompare.Exe()
    rows: list[str] = []
    listed: set[str] = set()
    count: Counter[str] = Counter()
    lacking: Counter[str] = Counter()
    for o in ours:
        size = exe.sizes.get(o.addr, 5)
        # the newest version that was run or read against the original (same.tsv for the ones before)
        codes = versions(o.name, o.code)
        ran_as = next((c for c in codes if (o.name, c) in known), o.code)
        read_as = next((c for c in codes if (o.name, c) in read), o.code)
        verdict, ran = known.get((o.name, ran_as), ("not checked", ""))
        carried = "" if ran_as == o.code else "; since then the same by samecheck"
        by = None if o.match else other.get(o.name)
        reached = verdict in AGREES and int(ran.split(", ")[1].split("%")[0]) >= LEAST
        if by and by[0].startswith(("read by ", "equivcheck")) and (
                reached or verdict not in (*AGREES, GUESSED, UNENDED)):
            by = None                   # not needed, or a difference was seen, which neither outweighs
        if o.name in fixes:
            rows.append(fixes[o.name])
            count["fix"] += 1
        elif o.name not in symbol:
            count["left out: static in its file, so no hook finds it"] += 1
        elif o.name in out_of:
            count["left out (hooks-out.tsv)"] += 1
        elif not o.match and not by and verdict not in AGREES and (o.name, read_as) in read and size >= 5 \
                and symbol[o.name] not in stuck and o.name not in listed:
            rows.append(f"{o.addr:08x}\t{o.name}\tequiv\tread: {read[o.name, read_as]}"
                        + ("" if read_as == o.code else "; since then the same by samecheck"))
            count["equiv, read"] += 1
            listed.add(o.name)
        elif not o.match and not by and verdict not in AGREES:
            count[f"left out: {verdict}"] += 1
        elif not o.match and not by and not reached:
            count[f"left out: under {LEAST}% of the blocks run"] += 1
        elif o.name in listed:
            count["left out: the same name twice"] += 1
        elif size < 5 and any(b not in (0x90, 0xCC) for b in exe.read(o.addr + size, 5 - size)):
            count["left out: no room for a jump"] += 1
        elif symbol[o.name] in stuck:
            count["left out: uses a name without a pair"] += 1
            lacking[fcompare.plain(stuck[symbol[o.name]])] += 1
        else:
            status = "match" if o.match else "equiv"
            count["equiv by proven.tsv" if by else status] += 1
            note = "" if o.match else "\t" + "; ".join(
                filter(None, (textwrap.shorten(why.get(o.name, ""), NOTE, placeholder=" ..."), ": ".join(by) if by else f"{verdict}: {ran.removesuffix(' of the blocks')}{carried}")))
            rows.append(f"{o.addr:08x}\t{o.name}\t{status}{note}")
            listed.add(o.name)
    for group, _ in hook.together():
        some = [r for r in rows if int(r[:8], 16) in group]
        if len(some) < len(group):
            rows = [r for r in rows if r not in some]
            count["left out: not all of its group (hooks-together.tsv)"] += len(some)
            for r in some:
                count[r.split("\t")[2]] -= 1
    head = [line for line in hook.TABLE.read_text().splitlines() if line.startswith("#")]
    hook.TABLE.write_text("\n".join(head + rows) + "\n")
    print(f"hooktable: {len(rows)} in {hook.TABLE.relative_to(ROOT)}: "
          + ", ".join(f"{n} {k}" for k, n in count.most_common()))
    if lacking:
        print("hooktable: without a pair: " + ", ".join(f"{k} ({n})" for k, n in lacking.most_common()))
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("check")
    s.add_argument("function", nargs="*", type=names.old)
    s.add_argument("-j", "--jobs", type=int, default=8)
    s.add_argument("--runs", type=int, default=600)
    s.add_argument("--time", type=int, metavar="N")
    s.add_argument("--through", metavar="CMD")
    s = sub.add_parser("write")
    s.add_argument("--notes", nargs="*", default=[])
    s = sub.add_parser("read")
    s.add_argument("name", type=names.old)
    s.add_argument("why")
    args = ap.parse_args()
    if game.THIS is game.FIRST:
        raise SystemExit("hooktable: MOON_GAME=lostsouls: the first game's table is written by hand")
    return {"check": cmd_check, "write": cmd_write, "read": cmd_read}[args.cmd](args)


if __name__ == "__main__":
    sys.exit(main())
