#!/usr/bin/env python3
"""One queue for this machine's heavy work: games, links, builds, linters, of every
worktree and whoever starts them (docs/PORT.md, "One queue"). They wait for their turn
instead of slowing each other down.

  heavy.py [status]                         what runs, and what waits
  heavy.py run [--threads N] [--name TEXT] COMMAND...
                                            any other command in its turn, exit code and all

The tools take their turns by themselves:

  with heavy.turn("game ui", heavy.GAME): ...     for as long as that lasts
  heavy.take("link", heavy.BUILD)                 until the program ends

A turn is for so many of the machine's threads. Whoever came first is next, so a
large one isn't passed by small ones for ever. The long jobs (LONG) have at most half of
the room together, and one that waits for that holds nobody else up. What a program starts while it has a
turn (a check that links first, a build's compilers) goes by that turn and never
waits, so nothing waits for itself.

A turn is a file in ~/.cache/moon2510/queue ($XDG_CACHE_HOME; MOON_QUEUE_DIR) that
its program has locked: when the program ends, however it does, the kernel lets go
and the next one goes on. MOON_QUEUE=N: turns for N threads in all, instead of seven
eighths of the machine's; MOON_QUEUE=off: no waiting. There's none in CI.
"""
from __future__ import annotations

import argparse
import atexit
import contextlib
import fcntl
import itertools
import os
import subprocess
import sys
import threading
import time
from collections.abc import Generator
from pathlib import Path
from typing import NamedTuple

ROOT = Path(__file__).resolve().parent.parent
GAME = 2                # threads that a game keeps busy
BUILD = 4               # a build: many at once where much has changed, but mostly one, which links
LINT = 8                # and the linters
LONG = ("lint",)        # what takes minutes, by a turn's first word
LOOK = 0.5              # seconds between two looks at the queue
HELD = "MOON_TURN"      # the environment's: the turn that the programs above have

_serial = itertools.count()
_mine = threading.local()       # .turns: how many this thread has
_all: list[tuple[Turn, bool]] = []              # this program's, and whether the main thread's: the others go by those


class Turn(NamedTuple):
    """A file in the queue."""
    path: Path
    threads: int
    what: str
    where: str

    def since(self) -> float:
        return time.time() - int(self.path.name.split(".")[0]) / 1e9

    def long(self) -> bool:
        return self.what.split(" ")[0] in LONG

    def __str__(self) -> str:
        return f"{self.what} ({self.where}, {self.since():.0f} s)"


def directory() -> Path:
    if given := os.environ.get("MOON_QUEUE_DIR"):
        return Path(given)
    return Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache") / "moon2510" / "queue"


def room() -> int:
    """For how many threads there are turns, just now: a desktop may keep some of the
    machine's for the game that its owner plays. 0: there's no queue."""
    said = os.environ.get("MOON_QUEUE", "off" if "CI" in os.environ else "")
    if said == "off":
        return 0
    if said:
        try:
            return max(0, int(said))
        except ValueError:
            raise SystemExit(f"heavy: MOON_QUEUE is a number of threads or off, not {said!r}") from None
    return max(1, (len(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else os.cpu_count() or 1) * 7 // 8)


def alive(path: Path) -> bool:
    """Whether the program that has a turn still runs: it has the file locked."""
    try:
        with path.open() as f:
            fcntl.flock(f, fcntl.LOCK_SH | fcntl.LOCK_NB)
    except BlockingIOError:
        return True
    except FileNotFoundError:
        return False
    return False


def turns(state: str) -> list[Turn]:
    """The live ones that wait or run, the oldest first; dead ones are cleared away.
    Only at the gate."""
    out: list[Turn] = []
    for path in sorted((directory() / state).iterdir()):
        if not alive(path):
            path.unlink(missing_ok=True)
            continue
        threads, what, where = path.read_text().split("\t")
        out.append(Turn(path, int(threads), what, where))
    return out


def held_back(it: Turn, running: list[Turn], most: int) -> bool:
    """Whether it waits for another long job, however much room there is."""
    others = sum(t.threads for t in running if t.long())
    return it.long() and others > 0 and others + it.threads > most // 2


@contextlib.contextmanager
def gate() -> Generator[None]:
    """One program at a time looks at the queue and changes it."""
    with (directory() / "gate").open("w") as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        yield


def listed(some: list[Turn]) -> str:
    return ", ".join(map(str, some[:6])) + (f" and {len(some) - 6} more" if len(some) > 6 else "")


def has_one() -> bool:
    """Whether this thread goes by a turn already: its own, the main thread's, or
    one of a program above. (Another thread's of this program doesn't count.)"""
    if getattr(_mine, "turns", 0) or any(of_main for _, of_main in _all):
        return True
    above = Path(os.environ.get(HELD, ""))
    return above.name != "" and above.name.split(".")[1] != str(os.getpid()) and alive(above)


@contextlib.contextmanager
def turn(what: str, threads: int = 1) -> Generator[None]:
    """Waits for a turn for so many threads, and has it until the block ends."""
    most = room()
    if not most or has_one():
        yield
        return
    threads = max(1, min(threads, most))
    try:
        for state in ("waits", "runs"):
            (directory() / state).mkdir(parents=True, exist_ok=True)
    except OSError as e:
        print(f"heavy: no queue, {e}", file=sys.stderr)
        yield
        return
    pid = os.getpid()
    name = f"{time.time_ns():020d}.{pid}.{next(_serial)}"
    waits, runs = (directory() / state / name for state in ("waits", "runs"))
    me = Turn(runs, threads, " ".join(what.split()), ROOT.name)
    began, said = time.monotonic(), False
    with gate():
        lock = waits.open("w")
        fcntl.flock(lock, fcntl.LOCK_EX)
        lock.write(f"{threads}\t{me.what}\t{me.where}")
        lock.flush()
    try:
        while True:
            most = room()
            with gate():
                running = turns("runs")
                before = [t for t in turns("waits") if t.path.name < name and not held_back(t, running, most)]
                if not before and not held_back(me, running, most) and (
                        not running or sum(t.threads for t in running) + threads <= most):
                    waits.rename(runs)
                    break
            if not said:
                said = True
                print(f"heavy: {what}: waits for its turn, {len(before)} before it; there run: {listed(running)}",
                      file=sys.stderr, flush=True)
            time.sleep(LOOK)
        if said:
            print(f"heavy: {what}: its turn, after {time.monotonic() - began:.0f} s", file=sys.stderr, flush=True)
        with holding(me):
            yield
    finally:
        # (a forked child has the lock too, but the turn is its parent's)
        if os.getpid() == pid:
            waits.unlink(missing_ok=True)
            runs.unlink(missing_ok=True)
        lock.close()


@contextlib.contextmanager
def holding(it: Turn) -> Generator[None]:
    """What this program starts goes by the turn; its other threads only if the main one has it."""
    owner = threading.current_thread()
    one = it, owner is threading.main_thread()
    _mine.turns = getattr(_mine, "turns", 0) + 1
    _all.append(one)
    os.environ[HELD] = str(it.path)
    try:
        yield
    finally:
        # (at the program's end the main thread gives back the others' turns too)
        if threading.current_thread() is owner:
            _mine.turns -= 1
        _all.remove(one)
        os.environ.pop(HELD, None)
        if _all:
            os.environ[HELD] = str(_all[-1][0].path)


def take(what: str, threads: int = 1) -> None:
    """Waits for a turn and has it until the program ends."""
    it = turn(what, threads)
    it.__enter__()
    atexit.register(it.__exit__, None, None, None)


def cmd_status() -> int:
    if not room():
        print("heavy: no queue here (MOON_QUEUE, or CI)")
        return 0
    running: list[Turn] = []
    waiting: list[Turn] = []
    if (directory() / "gate").exists():
        with gate():
            running, waiting = turns("runs"), turns("waits")
    print(f"heavy: {sum(t.threads for t in running)} of {room()} threads taken by {len(running)}, {len(waiting)} wait")
    for word, some in (("runs", running), ("waits", waiting)):
        for t in some:
            print(f"  {word:5s} {t.threads:3d}  {t}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd")
    sub.add_parser("status")
    s = sub.add_parser("run")
    s.add_argument("--threads", type=int, default=BUILD)
    s.add_argument("--name")
    s.add_argument("command", nargs=argparse.REMAINDER)
    args = ap.parse_args()
    if args.cmd != "run":
        return cmd_status()
    command: list[str] = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not command:
        s.error("no command")
    with turn(args.name or Path(command[0]).name, args.threads):
        try:
            done = subprocess.run(command, check=False).returncode
        except OSError as e:
            print(f"heavy: {e}", file=sys.stderr)
            return 127
    return done if done >= 0 else 128 - done


if __name__ == "__main__":
    sys.exit(main())
