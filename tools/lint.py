#!/usr/bin/env python3
"""The linters (docs/LINTING.md): new findings fail, the ones that were there
are counted in config/lint-baseline.tsv, which may only shrink.

  lint.py [check] [PART...]   all parts, or these:
        tidy     clang-tidy over src/ and port/ (.clang-tidy,
                 port/.clang-tidy) with clang's own warnings
        gcc      g++'s warnings, optimised, for what only that finds
        python   ruff over tools/ (pyproject.toml)
        go       go vet and staticcheck over port/net/hub
        shell    shellcheck over the scripts
        Fails when a file has more findings of a check than the baseline
        says; what it has for a file that's gone goes to files it doesn't know, so
        renaming is no finding. --all: also the ones that the baseline has. --quick, as
        make lint and CI's pull requests do: clang's analyzer only for files that
        differ from main themselves. On main CI has it look at all of them
  lint.py baseline [PART...]  the baseline written again, as far as it
        shrinks. g++'s findings only shrink in files that differ from main:
        CI's older g++ has some that a newer one doesn't. --grow: also where it
        grows, which wants a reason in the commit, and shrinks no further than without; --most: the larger number of
        both, for another compiler's findings beside this one's
  lint.py share K/N [PART...] looks only at every Nth of the C++ files, from the
        Kth on, and keeps what's found there (MOON_CACHE), for a check that
        then takes no time: CI's jobs side by side. --quick as above
  lint.py wide [COMMIT]       "wide" if what differs from main (or a commit) has
        more C++ files looked at again than one job of CI's does soon, by the headers it touches
  lint.py shrunk COMMIT       the baseline against a commit's: fails if any
        check has more findings in all now (moving them to another file is fine)

The Python linters, shellcheck and clang-tidy are pinned in uv.lock and run from
.env/ (make setup), staticcheck by its version here. What clang-tidy and g++ said
of a file is kept, for every worktree, as long as nothing it's made of changes
(tools/objcache.py; MOON_CACHE=off: not). MOON_JOBS: how many at once. Only what has to
be looked at anew waits for its turn (tools/heavy.py).
"""
from __future__ import annotations

import argparse
import functools
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import time
from collections import Counter
from collections.abc import Callable, Iterable, Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game  # noqa: E402
import heavy  # noqa: E402
import objcache  # noqa: E402
import mac  # noqa: E402
import port  # noqa: E402

ROOT = port.ROOT
BASELINE = ROOT / "config" / "lint-baseline.tsv"
HUB = port.PORT / "net" / "hub"
STATICCHECK = "honnef.co/go/tools/cmd/staticcheck@v0.8.2"

# Beside port/flags.txt's -Wall. What src/ does all over, as the original does, isn't asked for there
WARNINGS = ["-Wextra", "-Wno-missing-field-initializers", "-Wno-unused-parameter"]
OF_SRC = ["-Wno-sign-compare", "-Wno-cast-function-type"]
CLANG_PORT = ["-Wshadow"]
CLANG = ["-Wconditional-uninitialized", "-Wloop-analysis", "-Wthread-safety", "-Wformat-security"]
CLANG_SRC = ["-Wno-cast-function-type-mismatch", "-Wno-dynamic-class-memaccess", "-Wno-nontrivial-memcall"]
GCC = ["-O2", "-Wduplicated-cond", "-Wduplicated-branches", "-Wlogical-op", "-Wformat-security"]
GCC_SRC = ["-Wno-class-memaccess"]
if platform.machine() == "x86_64":      # some systems' g++ aims at newer processors, CI's too, and warns of other things then
    GCC.append("-march=x86-64")


class Finding(NamedTuple):
    file: str
    line: int
    check: str
    text: str


Key = tuple[str, str]                   # check, file


class Failed(Exception):
    """A linter that didn't run as it should."""


def tool(name: str) -> str:
    """One of the pinned programs."""
    path = ROOT / ".env" / "bin" / name
    if not path.exists():
        raise Failed(f"{name} isn't in .env/: make setup")
    return str(path)


def tracked(*patterns: str) -> list[Path]:
    said = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "--", *patterns], cwd=ROOT, capture_output=True, text=True, check=True)
    return [ROOT / name for name in sorted(set(said.stdout.splitlines())) if (ROOT / name).exists()]


# --- C++ -------------------------------------------------------------------------

def sources() -> list[Path]:
    """What the port is made of, by any of its options, and its tests. Not what's written
    against another system's own headers, which aren't here."""
    other = "linux" if mac.HERE else "mac"
    others = [*port.WITH_WINDOWS, port.PORT / "platform" / other, port.PORT / "platform" / "tests" / other]
    blocked = {*(ROOT / "src" / name for name in port.blocked()), *tracked(*(f"{d.relative_to(ROOT)}/*.cpp" for d in others))}
    found = [f for side in port.SIDES for net in port.NETS for f in port.sources(side, True, net)]
    return [f for f in dict.fromkeys([*found, *tracked("port/*.cpp")]) if f not in blocked]


def tree(source: Path) -> str:
    """src or port."""
    return source.relative_to(ROOT).parts[0]


def words(cxx: str, source: Path) -> list[str]:
    ours = tree(source) == "port"
    if cxx == "clang++":
        more = [*CLANG, *(CLANG_PORT if ours else CLANG_SRC)]
    else:
        more = [*GCC, *([] if ours else GCC_SRC)]
    return [*port.flags(cxx), *port.own_flags(source), *WARNINGS, *([] if ours else OF_SRC), *more]


SAID = re.compile(r"^(\S[^:\n]*):(\d+):\d+: (?:warning|(fatal error|error)): (.*?)(?: \[([^\]\n]+)\])?$", re.M)


def read(said: str, source: Path) -> list[Finding]:
    """A compiler's or clang-tidy's findings for a source, each once: in it, and in
    the headers of its own tree (another's are looked at with that one's checks)."""
    out: dict[Finding, None] = {}
    for file, line, error, text, check in SAID.findall(said):
        path = Path(os.path.normpath(ROOT / file))
        if error:
            raise Failed(f"{source.relative_to(ROOT)} doesn't compile: {file}:{line}: {text}")
        if path.is_relative_to(ROOT / tree(source)):
            name = check.split(",")[0].removesuffix("=")
            out[Finding(str(path.relative_to(ROOT)), int(line), name or "warning", text)] = None
    return list(out)


@functools.cache
def headers() -> objcache.Headers:
    return objcache.Headers()


LOOKED: list[Path] = []                 # at which a compiler looked anew
Run = Callable[[], list[Finding]]


def remembered(source: Path, command: Sequence[str], identity: str, run: Run | None) -> list[Finding] | None:
    """The findings for a source from before if it's made of the same, else run's; without
    run, None. command: with nothing of the worktree's in it but its path, as it is."""
    cache = objcache.shared()
    flags = [w for w in port.flags("g++") if w not in ("-include", "msvc.h")]
    with objcache.ASKING:
        looks = objcache.gnu("g++", (*flags, *(f for f in port.own_flags(source) if f.startswith("-I") or f.startswith("-isystem"))))
    forced = [b for a, b in zip(command, command[1:]) if a == "-include"]
    inputs = headers().inputs(source, looks, [*command, identity], forced)
    if cache is None or inputs.key is None:
        if run is None:
            return None
        LOOKED.append(source)
        return run()
    key = objcache.sha(b"moon2510 lint 1" + inputs.key.encode())
    if kept := cache.get(key):
        return [Finding(*row) for row in json.loads(kept.log)]
    if run is None:
        return None
    LOOKED.append(source)
    found = run()
    if headers().unchanged(inputs):
        cache.put(key, objcache.Kept(json.dumps(found), b""))
    return found


Share = tuple[int, int]                 # which, of how many
ALL: Share = (1, 1)


def together(one: Callable[[Path, bool], list[Finding] | None], share: Share) -> list[Finding]:
    """The files' findings; one in a header counts once, however many include it.
    one: a file's, and whether it may be looked at anew, else None if it has to be."""
    files = sources()[share[0] - 1::share[1]]
    with ThreadPoolExecutor(4) as pool:
        found = dict(zip(files, pool.map(lambda f: one(f, False), files)))
    if missing := [f for f in files if found[f] is None]:
        print(f"lint: {len(missing)} of {len(files)} files to look at anew", file=sys.stderr, flush=True)
        # (another worktree's linters may have looked at some of them until it's our turn)
        with heavy.turn("lint", heavy.LINT), ThreadPoolExecutor(min(game.JOBS, heavy.LINT) if heavy.room() else game.JOBS) as pool:
            found |= zip(missing, pool.map(lambda f: one(f, True), missing))
    return list(dict.fromkeys(f for its in found.values() for f in its or ()))


def tidy(quick: bool = False, share: Share = ALL) -> list[Finding]:
    """quick: the analyzer, which takes nine tenths of the time, looks only at the
    files that differ from main themselves, not by a header."""
    program = tool("clang-tidy")
    version = subprocess.run([program, "--version"], capture_output=True, text=True, check=True).stdout
    configs = version + "".join(f.read_text() for f in (ROOT / ".clang-tidy", port.PORT / ".clang-tidy"))

    touched = changed_lines() if quick else {}

    def one(source: Path, anew: bool) -> list[Finding] | None:
        less = ["--checks=-clang-analyzer-*"] if quick and str(source.relative_to(ROOT)) not in touched else []

        headers_at = str(ROOT / tree(source))

        def command(at: str) -> list[str]:
            return [program, "--quiet", *less, f"--header-filter=^{at}/", str(source), "--", *words("clang++", source)]

        def run() -> list[Finding]:
            done = subprocess.run(["nice", "-n", "10", *command(re.escape(headers_at))], capture_output=True, text=True, check=False)
            found = read(done.stdout, source)
            if done.returncode and not found:
                raise Failed(f"clang-tidy, {source.relative_to(ROOT)}: {done.stderr[-1000:]}")
            return found
        # (kept by the path as it is: escaped, it isn't known for the worktree's, and no other finds it)
        return remembered(source, command(headers_at), configs, run if anew else None)
    return together(one, share)


def gcc(share: Share = ALL) -> list[Finding]:
    def one(source: Path, anew: bool) -> list[Finding] | None:
        command = ["g++", *words("g++", source), "-S", "-o", "/dev/null", str(source)]

        def run() -> list[Finding]:
            done = subprocess.run(["nice", "-n", "10", *command], capture_output=True, text=True, check=False,
                                  env={**os.environ, "LC_ALL": "C"})
            found = read(done.stderr, source)
            if done.returncode:
                raise Failed(f"g++, {source.relative_to(ROOT)}: {done.stderr[-1000:]}")
            return [f._replace(check="gcc" + f.check.removeprefix("warning")) for f in found]
        return remembered(source, command, "gcc", run if anew else None)
    return together(one, share)


# --- the others --------------------------------------------------------------------

def reported(command: Sequence[str], cwd: Path, good: Iterable[int] = (0, 1)) -> str:
    done = subprocess.run(command, cwd=cwd, capture_output=True, text=True, check=False)
    if done.returncode not in good:
        raise Failed(f"{command[0]}: {(done.stderr or done.stdout)[-2000:]}")
    return done.stdout


def python() -> list[Finding]:
    said = json.loads(reported([tool("ruff"), "check", "--output-format", "json", "tools"], ROOT))
    return [Finding(str(Path(f["filename"]).relative_to(ROOT)), f["location"]["row"], f["code"] or "syntax", f["message"]) for f in said]


def shell() -> list[Finding]:
    files = [str(f.relative_to(ROOT)) for f in tracked("*.sh", "tools/hooks/*")]
    said = json.loads(reported([tool("shellcheck"), "-f", "json1", "-o", "avoid-nullary-conditions,check-set-e-suppressed,deprecate-which", *files], ROOT))
    return [Finding(c["file"], c["line"], f"SC{c['code']}", c["message"]) for c in said["comments"]]


def go() -> list[Finding]:
    import hub
    if why := hub.missing():
        if "CI" in os.environ:
            raise Failed(f"go: {why}")
        print(f"lint: go left out: {why}")
        return []
    out: list[Finding] = []
    vet = subprocess.run(["go", "vet", "./..."], cwd=HUB, env=hub.environment(), capture_output=True, text=True, check=False)
    lines = [("vet", vet.stderr if vet.returncode else "")]
    ran = subprocess.run(["go", "run", STATICCHECK, "./..."], cwd=HUB, env=hub.environment(), capture_output=True, text=True, check=False)
    if ran.returncode and not re.search(r"^\S+:\d+:\d+: ", ran.stdout, re.M):
        raise Failed(f"staticcheck: {(ran.stderr or ran.stdout)[-2000:]}")
    lines.append(("staticcheck", ran.stdout))
    for name, said in lines:
        found = re.findall(r"^(?:vet: )?(\S+?):(\d+):\d+: (.*?)(?: \((\w+)\))?$", said, re.M)
        if said and not found:
            raise Failed(f"{name}: {said[-2000:]}")
        out += [Finding(str((HUB / file).resolve().relative_to(ROOT)), int(line), check or name, text) for file, line, text, check in found]
    return out


PARTS: dict[str, Callable[[], list[Finding]]] = {"tidy": tidy, "gcc": gcc, "python": python, "go": go, "shell": shell}


def part_of(check: str, file: str) -> str:
    """Whose finding it is, by its name."""
    if check.startswith("gcc"):
        return "gcc"
    if file.endswith(".go"):
        return "go"
    if check.startswith("SC"):
        return "shell"
    return "python" if file.endswith(".py") else "tidy"


# --- the baseline --------------------------------------------------------------------

HEAD = """# Findings of the linters that were there when they came (tools/lint.py, docs/LINTING.md): how many of a check
# a file may have. It only shrinks: `tools/lint.py baseline` after mending some.
# check\tfile\tcount
"""


def parsed(text: str) -> Counter[Key]:
    rows = (line.split("\t") for line in text.splitlines() if line and not line.startswith("#"))
    return Counter({(check, file): int(count) for check, file, count in rows})


def baseline() -> Counter[Key]:
    return parsed(BASELINE.read_text()) if BASELINE.exists() else Counter()


def moved(known: Counter[Key], counts: Counter[Key]) -> Counter[Key]:
    """The baseline with what it has for files that are gone given to files that
    it doesn't know, check by check: a file renamed or cut in two isn't new."""
    out = Counter({key: n for key, n in known.items() if (ROOT / key[1]).exists()})
    spare: Counter[str] = Counter()
    for (check, file), n in known.items():
        if (check, file) not in out:
            spare[check] += n
    files = {file for _, file in known}
    for (check, file), n in sorted(counts.items()):
        if file not in files and (given := min(n, spare[check])):
            out[check, file] = given
            spare[check] -= given
    return out


def from_main() -> str:
    """The newest commit of this branch that is as main is or was. That's where it left main, also
    if main has the branch's earlier work in one commit (squashed): git's merge base is then far
    back, and all files changed since would count as touched here."""
    def git(*words: str) -> str:
        return subprocess.run(["git", *words], cwd=ROOT, capture_output=True, text=True, check=False).stdout.strip()
    mains = set(git("log", "-300", "--format=%T", "origin/main").split())
    for line in git("log", "-3000", "--format=%H %T", "HEAD").splitlines():
        commit, tree = line.split()
        if tree in mains:
            return commit
    return git("merge-base", "HEAD", "origin/main")


def changed_lines(since: str = "") -> dict[str, set[int]]:
    """{file: its lines that differ from main's}, to show those first."""
    base = since or from_main()
    said = subprocess.run(["git", "diff", "-U0", base or "HEAD"], cwd=ROOT, capture_output=True, text=True, errors="replace", check=False).stdout
    out: dict[str, set[int]] = {}
    file = ""
    for line in said.splitlines():
        if line.startswith("+++ b/"):
            file = line[6:]
        elif m := re.match(r"@@ -\S+ \+(\d+)(?:,(\d+))? @@", line):
            out.setdefault(file, set()).update(range(int(m[1]), int(m[1]) + int(m[2] or 1)))
    return out


def cmd_check(parts: list[str], everything: bool, quick: bool) -> int:
    bad = 0
    fewer: Counter[str] = Counter()
    touched = changed_lines()
    for part in parts:
        start = time.monotonic()
        LOOKED.clear()
        found = sorted(tidy(quick) if part == "tidy" else PARTS[part]())
        counts = Counter((f.check, f.file) for f in found)
        known = moved(baseline(), counts)
        more = {key for key, n in counts.items() if n > known[key]}
        new = 0
        for key in sorted(more):
            of = [f for f in found if (f.check, f.file) == key]
            fresh = [f for f in of if f.line in touched.get(f.file, ())]
            new += counts[key] - known[key]
            print(f"{key[1]}: {counts[key] - known[key]} more of {key[0]} than the {known[key]} there were"
                  + ("" if fresh or not known[key] else "; which are new can't be told, these are all"))
            for f in fresh or of:
                print(f"  {f.file}:{f.line}: {f.text}")
        if everything:
            for f in found:
                if (f.check, f.file) not in more:
                    print(f"{f.file}:{f.line}: {f.text} [{f.check}]")
        gone = sum(n - counts[key] for key, n in known.items() if part_of(*key) == part and n > counts[key])
        if gone and not (quick and part == "tidy"):
            fewer[part] = gone
        print(f"lint: {part}: {f'{new} NEW, ' if new else ''}{len(found) - new} known"
              + (f"; {len(LOOKED)} of {len(sources())} files looked at anew" if part in ("tidy", "gcc") else "")
              + f", {time.monotonic() - start:.0f} s")
        bad += new
    if fewer and not bad:
        print(f"lint: {sum(fewer.values())} fewer than the baseline has ({', '.join(fewer)}): tools/lint.py baseline writes it again")
    if gone := sorted({file for _, file in baseline() if not (ROOT / file).exists()}):
        print(f"lint: {len(gone)} of the baseline's files are gone or renamed ({', '.join(gone[:3])}{', ...' if len(gone) > 3 else ''}): tools/lint.py baseline")
    if bad:
        print("lint: mend them, or say at the place why it's right (docs/LINTING.md)")
    return bad > 0


def cmd_baseline(parts: list[str], grow: bool, most: bool) -> int:
    known = baseline()
    out: Counter[Key] = Counter({key: n for key, n in known.items() if part_of(*key) not in parts})
    grown = 0
    touched = changed_lines()
    for part in parts:
        counts = Counter((f.check, f.file) for f in PARTS[part]())
        old = Counter({key: n for key, n in moved(known, counts).items() if part_of(*key) == part})
        if part == "gcc":               # (what this g++ doesn't say, CI's may)
            counts |= Counter({key: n for key, n in old.items() if key[1] not in touched})
        if most:
            out |= counts | old
        elif grow:
            out |= counts
        else:
            out |= counts & old
            grown += sum((counts - old).values())
    BASELINE.write_text(HEAD + "".join(f"{check}\t{file}\t{n}\n" for (check, file), n in sorted(out.items()) if n > 0))
    print(f"lint: {sum(out.values())} findings in the baseline, {sum(known.values())} before"
          + (f"; {grown} new ones are not in it" if grown else ""))
    return grown > 0


def cmd_share(share: str, parts: list[str], quick: bool) -> int:
    """No verdict: a header's findings are only all there with every file's."""
    which, of = map(int, share.split("/"))
    if not 1 <= which <= of:
        raise Failed(f"no such share: {share}")
    if objcache.shared() is None:
        raise Failed("share keeps what it finds, but nothing is kept (MOON_CACHE)")
    if "tidy" in parts:
        tidy(quick, (which, of))
    if "gcc" in parts:
        gcc((which, of))
    print(f"lint: share {share}, {len(sources()[which - 1::of])} files; looked at anew: {len(LOOKED)}, for {' and '.join(p for p in parts if p in ('tidy', 'gcc'))}")
    return 0


WIDE = 60                               # files: some two minutes of one of GitHub's machines


def cmd_wide(since: str) -> int:
    """By names alone, so that it needs no compiler: every file that takes a header that
    was touched, itself or by another; and all, if how they're looked at has changed."""
    touched = set(changed_lines(since))
    everything = re.compile(r"(?:.*/)?\.clang-tidy|tools/(?:lint|port|objcache)\.py|port/(?:flags\.txt|include/.*)|uv\.lock|\.github/workflows/ci\.yml")
    if any(everything.fullmatch(f) for f in touched):
        print("wide")
        return 0
    files = tracked("*.cpp", "*.h", "*.hpp")
    takes = {f: {Path(name).name.lower() for name in re.findall(r'^\s*#\s*include\s+"([^"]+)"', f.read_text(errors="replace"), re.M)} for f in files}
    names = {Path(f).name.lower() for f in touched if f.endswith((".h", ".hpp"))}
    while more := {f.name.lower() for f, its in takes.items() if f.suffix != ".cpp" and its & names} - names:
        names |= more
    again = {f for f, its in takes.items() if f.suffix == ".cpp" and (its & names or str(f.relative_to(ROOT)) in touched)}
    print("wide" if len(again) > WIDE else "narrow")
    print(f"lint: {len(again)} files to look at again", file=sys.stderr)
    return 0


def cmd_shrunk(commit: str) -> int:
    said = subprocess.run(["git", "show", f"{commit}:{BASELINE.relative_to(ROOT)}"], cwd=ROOT, capture_output=True, text=True, check=False)
    if said.returncode:
        print(f"lint: {commit} has no baseline yet")
        return 0

    def sums(counts: Counter[Key]) -> Counter[str]:
        out: Counter[str] = Counter()
        for (check, _), n in counts.items():
            out[check] += n
        return out
    before, now = sums(parsed(said.stdout)), sums(baseline())
    grown = now - before
    for check, n in sorted(grown.items()):
        print(f"lint: the baseline has {n} more of {check} than {commit}'s")
    if not grown:
        print(f"lint: the baseline: {sum(now.values())} findings, {sum(before.values())} at {commit}")
    return bool(grown)


def main() -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").split("\n")[0])
    parser.add_argument("words", nargs="*", metavar="WORD", help="check (default), baseline, share, wide or shrunk, then parts")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--quick", action="store_true")
    parser.add_argument("--grow", action="store_true")
    parser.add_argument("--most", action="store_true")
    args = parser.parse_args()
    command = args.words.pop(0) if args.words and args.words[0] in ("check", "baseline", "share", "wide", "shrunk") else "check"
    if command == "shrunk":
        if len(args.words) != 1:
            parser.error("shrunk takes one commit")
        return cmd_shrunk(args.words[0])
    if command == "wide":
        return cmd_wide(args.words[0] if args.words else "")
    share = args.words.pop(0) if command == "share" and args.words else ""
    if command == "share" and not re.fullmatch(r"\d+/\d+", share):
        parser.error("share takes which of how many: 1/4")
    if unknown := set(args.words) - set(PARTS):
        parser.error(f"no such part: {', '.join(sorted(unknown))}")
    parts = args.words or list(PARTS)
    if not shutil.which("g++"):
        parser.error("g++ is needed: clang-tidy takes its headers")
    try:
        if share:
            return cmd_share(share, parts, args.quick)
        return cmd_check(parts, args.all, args.quick) if command == "check" else cmd_baseline(parts, args.grow, args.most)
    except Failed as e:
        print(f"lint: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
