#!/usr/bin/env python3
"""A network game's turns in the port (src/turnqueue.cpp, docs/NETPLAY.md):
several machines over a made-up network, natively (port/tests/turns/).

  turns_check.py [--runs N] [--first N] [-j N] [--cxx g++]
        plays N games of tools/original_turns.py's and N rougher ones, with the
        address and undefined-behaviour sanitizers: every machine left has to
        carry out the same orders in the same turns, each order once, in the
        order it was given, and in the rough games all of them. And N in which
        one machine sends what makes no sense: the others mustn't break, and
        stay in step while an honest one decides. And N in which one's world is
        another from some time on, which has to be found, and never otherwise.
        And the made ones, each of a few events
  turns_check.py --mends [NAME...]
        takes each mend of the original's faults out again (the code after
        `#ifdef PORT  // mend: NAME`), or the named: some game has to go wrong
        without it that goes right with it. A made one (port/tests/turns/
        made_games.h), or else of 100 random ones of each kind, up to N
  turns_check.py --if-changed ...
        either of the two above, unless it passed before with the same sources,
        headers, compiler, games and this file (kept in ~/.cache/moon2510/passed)
  turns_check.py --original N
        plays N games without any mend beside the original in the emulator:
        the same orders and the same messages (needs the game, see
        tools/original_turns.py)
  turns_check.py --story N [--kind rough]
        one game, told
"""
from __future__ import annotations

import argparse
import hashlib
import functools
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import exe  # noqa: E402
import heavy  # noqa: E402
import objcache  # noqa: E402
import port  # noqa: E402

TEST = port.PORT / "tests" / "turns"
QUEUE = ["turnqueue", "turns", "turnthread"]
UNDER = ["gamesetup", "strings", "widestrings", "collection", "arrays", "window"]
RANDOM_KINDS = ("", "rough", "hostile", "drifting")
KINDS = (*RANDOM_KINDS, "made")
MADE_MOST = 100         # more than there are: port/tests/turns/made_games.h
MEND = re.compile(r"#(ifdef|ifndef) PORT\s+// mend: (\w+)")
# The queue reads numbers wherever they are in a message, as the original
# does, and copies nothing from nowhere
SANITIZE = ["-fsanitize=address,undefined", "-fno-sanitize=alignment,nonnull-attribute", "-fno-omit-frame-pointer"]


def mends() -> list[str]:
    """The mends' names, as they come in the source."""
    found: dict[str, None] = {}
    for name in QUEUE:
        for m in MEND.finditer((port.ROOT / "src" / f"{name}.cpp").read_text()):
            found[m[2]] = None
    return list(found)


def without(names: set[str], out: Path) -> list[Path]:
    """The queue's sources, copied without these mends."""
    if not names:
        return [port.ROOT / "src" / f"{n}.cpp" for n in QUEUE]
    out.mkdir(parents=True, exist_ok=True)

    def taken(m: re.Match[str]) -> str:
        if m[2] not in names:
            return m[0]
        return f"#if {int(m[1] == 'ifndef')} // mend: {m[2]}"

    made = []
    for name in QUEUE:
        text = MEND.sub(taken, (port.ROOT / "src" / f"{name}.cpp").read_text())
        # (src/ on the include path would hide the C library's string.h)
        text = re.sub(r'#include "', f'#include "{port.ROOT}/src/', text)
        path = out / f"{name}.cpp"
        if not path.exists() or path.read_text() != text:
            path.write_text(text)
        made.append(path)
    return made


def sources() -> list[Path]:
    """What the test is made of, but for its headers."""
    return [*(port.ROOT / "src" / f"{n}.cpp" for n in (*UNDER, *QUEUE)),
            *(port.PORT / "runtime" / f"{n}.cpp" for n in ("arrays", "turncheck", "worldcheck", "turnsframe")),
            *sorted(TEST.glob("*.cpp"))]


def build(names: set[str], label: str, cxx: str, sanitize: bool, pool: ThreadPoolExecutor) -> Path:
    """The test without these mends."""
    out = port.ROOT / "build" / "turns" / f"{Path(cxx).name}{'' if sanitize else '-plain'}"
    common = out / "common"
    own = out / label
    common.mkdir(parents=True, exist_ok=True)
    own.mkdir(parents=True, exist_ok=True)
    flags = [*port.flags(cxx), "-O1", "-g", "-w", *(SANITIZE if sanitize else [])]
    headers = max(h.stat().st_mtime for d in (port.ROOT / "src", port.PORT / "include", port.PORT / "runtime", TEST) for h in d.glob("*.h"))
    shared = [f for f in sources() if f.stem not in QUEUE or f.parent == TEST]

    def one(job: tuple[Path, Path]) -> Path:
        source, where = job
        obj = where / f"{source.parent.name}.{source.stem}.o"
        if not obj.exists() or obj.stat().st_mtime < max(headers, source.stat().st_mtime):
            # (its state with the queue's, one for each machine: port/tests/turns/machine.cpp)
            more = ['-DKEPT=__attribute__((section("machine")))'] if source.stem in ("worldcheck", "turnsframe") else []
            subprocess.run(["nice", "-n", "10", cxx, *flags, *more, "-c", str(source), "-o", str(obj)], check=True)
        return obj

    jobs = [(s, common) for s in shared] + [(s, own) for s in without(names, own / "src")]
    objects = list(pool.map(one, jobs))
    program = own / "turns"
    subprocess.run([cxx, *(SANITIZE if sanitize else []), "-Wl,--gc-sections", *map(str, objects),
                    "-o", str(program)], check=True)
    return program


def passed_before(args: argparse.Namespace, pool: ThreadPoolExecutor) -> Path:
    """The file that's there if this check has passed with all that it's made of as it is now."""
    def read(source: Path) -> bytes:
        # (as the compiler reads it, its headers and the system's with it)
        return subprocess.run([args.cxx, *port.flags(args.cxx), "-w", "-E", "-P", str(source)],
                              capture_output=True, check=True).stdout

    all_of_it = hashlib.sha256()
    asked = [args.first, args.runs, args.mends, args.cxx, SANITIZE]
    version = subprocess.run([args.cxx, "--version"], capture_output=True, check=True).stdout
    for part in (repr(asked).encode(), version, Path(__file__).read_bytes(), Path(port.__file__).read_bytes(),
                 # (what's taken out with a mend isn't in what the compiler reads)
                 *((port.ROOT / "src" / f"{n}.cpp").read_bytes() for n in QUEUE),
                 *(h.read_bytes() for h in sorted(TEST.glob("*.h"))), *pool.map(read, sources())):
        all_of_it.update(len(part).to_bytes(8, "little") + part)
    return Path.home() / ".cache" / "moon2510" / "passed" / f"turns-{all_of_it.hexdigest()}"


def play(program: Path, first: int, count: int, kind: str, pool: ThreadPoolExecutor,
         *more: str) -> list[str]:
    """What went wrong in these games, a line each."""
    step = 50
    parts = [(at, min(step, first + count - at)) for at in range(first, first + count, step)]

    def one(part: tuple[int, int]) -> str:
        done = subprocess.run(["nice", "-n", "10", str(program), *([f"--{kind}"] if kind else []), *more, *map(str, part)],
                              capture_output=True, text=True, errors="replace",
                              env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0", "UBSAN_OPTIONS": "halt_on_error=1"})
        if done.returncode not in (0, 1):
            raise RuntimeError(f"{program}: {done.returncode} {done.stderr[-2000:]}")
        return done.stdout

    return [line for text in pool.map(one, parts) for line in text.splitlines() if line.startswith("game ")]


def show_mends(args: argparse.Namespace, pool: ThreadPoolExecutor) -> int:
    """Each mend taken out: the games that go wrong without it, and don't with all."""
    whole = build(set(), "all", args.cxx, True, pool)
    if bad := play(whole, 0, MADE_MOST, "made", pool):
        print("turns: with all mends\n    " + "\n    ".join(bad))
        return 1

    def shown(program: Path, first: int, count: int, kind: str) -> list[str]:
        # (a game that goes wrong with all mends as well says nothing of this one)
        return [w for w in play(program, first, count, kind, pool)
                if not play(whole, int(w[5:].split(":")[0]), 1, kind, pool)]

    made_for = re.findall(r'^\{"(\w+)"', (TEST / "made_games.h").read_text(), re.M)
    if stray := set(made_for) - set(mends()):
        print(f"turns: made games for no mend: {', '.join(sorted(stray))}")
        return 1

    def without_it(name: str) -> tuple[bool, str]:
        """Whether a game goes wrong without this mend, and what's said of it."""
        program = build({name}, f"without-{name}", args.cxx, True, pool)
        if name in made_for:
            wrong_one = [w for w in shown(program, 0, MADE_MOST, "made") if w.split(": ")[1] == name]
            return bool(wrong_one), f"without {name}: its made game goes " + (
                f"wrong, and right with it: {wrong_one[0][:200]}" if wrong_one else "right")
        played, count = 0, min(100, args.runs)
        wrong: dict[str, list[str]] = {}
        while played < args.runs and not any(wrong.values()):
            wrong = {kind: shown(program, args.first + played, count, kind) for kind in RANDOM_KINDS}
            played += count
            count = min(2 * count, args.runs - played)
        return any(wrong.values()), (
            f"without {name}: right with it and wrong without, of {played} games of each kind: "
            + ", ".join(f"{len(w)} {kind or 'plain'}" for kind, w in wrong.items())
            + "".join(f"\n    {kind or 'plain'} {w[0][:150]}" for kind, w in wrong.items() if w))

    unshown = []
    names = args.mends or mends()
    # (several at once; their games take turns in the one pool, so no more run than asked for)
    with ThreadPoolExecutor(args.jobs) as several:
        for name, (goes_wrong, said) in zip(names, several.map(without_it, names)):
            print(said, flush=True)
            if not goes_wrong:
                unshown.append(name)
    if unshown:
        print(f"turns: nothing goes wrong without {', '.join(unshown)}")
    return bool(unshown)


def beside_original(program: Path, first: int, count: int, jobs: int, pool: ThreadPoolExecutor) -> int:
    """The same games by the original, in tools/original_turns.py's emulator."""
    import multiprocessing
    ours = {}
    for line in play(program, first, count, "", pool, "--lines"):
        number, rest = line[5:].split(": ", 1)
        ours[int(number)] = rest
    same = orders = stopped = 0
    with multiprocessing.get_context("fork").Pool(jobs) as processes:
        for number, line, ended in processes.imap(original_line, range(first, first + count)):
            if ended:
                stopped += 1
                print(f"  game {number}: the original's {ended}; ours: {ours[number][:120]}")
            elif ours[number].endswith(line):
                same += 1
            elif [p.split(":")[:2] for p in ours[number].split()[-len(line.split()):]] == [
                    p.split(":")[:2] for p in line.split()]:
                orders += 1             # (what it read past an array's end was something else)
            else:
                print(f"  game {number}: the original's{line}\n    ours: {ours[number]}")
    print(f"turns: {count} games beside the original: {same} the same, {orders} by their orders"
          f" and not by every message, {stopped} that the original doesn't end")
    return same + orders + stopped != count


@functools.cache
def executable() -> exe.Exe:
    return exe.Exe()


def original_line(number: int) -> tuple[int, str, str]:
    import original_turns

    def total(parts: list[bytes]) -> int:
        so_far = 2166136261
        for part in parts:
            for c in part:
                so_far = (so_far ^ c) * 16777619 & 0xffffffff
            so_far = (so_far ^ len(part)) * 16777619 & 0xffffffff
        return so_far

    net = original_turns.Network(executable(), number)
    ended = net.play()
    line = ""
    for p in net.players:
        sent = [t[-1] for t in p.trace if t[0] in ("sent", "sent by the thread's way") and isinstance(t[-1], bytes)]
        line += f" {len(p.orders)}:{total(p.orders):08x}:{len(sent)}:{total(sent):08x}"
    return number, line, ended


def check(args: argparse.Namespace) -> int:
    """What was asked for, looked at; 0 if it's all right."""
    heavy.take("turns-check", args.jobs)
    with ThreadPoolExecutor(args.jobs) as pool:
        if args.original:
            return beside_original(build(set(mends()), "as-original", args.cxx, False, pool), args.first,
                                   args.original, args.jobs, pool)
        if args.mends is not None:
            return show_mends(args, pool)
        program = build(set(), "all", args.cxx, True, pool)
        if args.story is not None:
            return subprocess.run([str(program), "--story", *([f"--{args.kind}"] if args.kind else []), str(args.story), "1"],
                                  env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"}, check=False).returncode
        bad = 0
        for kind in KINDS:
            wrong = play(program, 0, MADE_MOST, kind, pool) if kind == "made" else play(
                program, args.first, args.runs, kind, pool)
            bad += len(wrong)
            played = "the" if kind == "made" else str(args.runs)
            print(f"turns: {played} {kind + ' ' if kind else ''}games, {len(wrong)} go wrong")
            for line in wrong[:10]:
                print("  " + line[:300])
        return bool(bad)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--runs", type=int, default=1000)
    ap.add_argument("--first", type=int, default=0, help="the first game's number")
    ap.add_argument("-j", "--jobs", type=int, default=3)
    ap.add_argument("--cxx", default="g++")
    ap.add_argument("--mends", nargs="*", metavar="NAME")
    ap.add_argument("--if-changed", action="store_true", help="not if it passed before with all the same")
    ap.add_argument("--original", type=int, metavar="N")
    ap.add_argument("--story", type=int, metavar="N")
    ap.add_argument("--kind", choices=KINDS, default="", help="with --story")
    args = ap.parse_args()
    if args.if_changed and args.original is None and args.story is None:
        with ThreadPoolExecutor(args.jobs) as pool:
            passed = passed_before(args, pool)
        if passed.exists():
            print("turns: passed before, and nothing that it's made of has changed since")
            return 0
        failed = check(args)
        if not failed:
            passed.parent.mkdir(parents=True, exist_ok=True)
            objcache.write_whole(passed, b"")
        return failed
    return check(args)


if __name__ == "__main__":
    sys.exit(main())
