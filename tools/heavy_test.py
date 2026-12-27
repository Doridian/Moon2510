#!/usr/bin/env python3
"""tools/heavy.py's queue, by programs of its own in a queue of its own: never more
threads than there's room for, first come first served, nothing waits for itself,
and a program gives its turn back on exit or when killed."""
from __future__ import annotations

import os
import signal
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

HEAVY = Path(__file__).resolve().parent / "heavy.py"
sys.path.insert(0, str(HEAVY.parent))
import heavy  # noqa: E402

# Writes "+N" to the log, waits, and writes "-N"
WORK = """import sys, time, os
log = os.open(sys.argv[1], os.O_WRONLY | os.O_APPEND)
os.write(log, f"+{sys.argv[2]}\\n".encode())
time.sleep(float(sys.argv[3]))
os.write(log, f"-{sys.argv[2]}\\n".encode())"""


def queued(log: Path, threads: int, seconds: float, name: str = "work") -> subprocess.Popen[bytes]:
    return subprocess.Popen([sys.executable, "-I", str(HEAVY), "run", "--threads", str(threads), "--name", name, "--",
                             sys.executable, "-I", "-c", WORK, str(log), str(threads), str(seconds)],
                            stderr=subprocess.DEVNULL)


def until(what: str, done: object, seconds: float = 30) -> None:
    assert callable(done)
    end = time.monotonic() + seconds
    while not done():
        assert time.monotonic() < end, what
        time.sleep(0.05)


def state() -> tuple[list[int], list[int]]:
    with heavy.gate():
        return [t.threads for t in heavy.turns("runs")], [t.threads for t in heavy.turns("waits")]


def never_too_many(log: Path) -> None:
    works = [queued(log, 1 + i % 3, 0.2) for i in range(12)]
    assert [w.wait(120) for w in works] == [0] * len(works)
    lines = [int(line) for line in log.read_text().split()]
    assert len(lines) == 24 and sum(lines) == 0
    now = 0
    for line in lines:
        now += line
        assert now <= 4, lines


def in_order(log: Path) -> None:
    """A large one isn't passed by a small one that came after it and would fit."""
    works = [queued(log, 3, 3)]
    until("the first runs", lambda: state() == ([3], []))
    works.append(queued(log, 4, 0))
    until("the second waits", lambda: state()[1] == [4])
    works.append(queued(log, 1, 0))
    assert [w.wait(60) for w in works] == [0, 0, 0]
    assert log.read_text().split() == ["+3", "-3", "+4", "-4", "+1", "-1"]


def killed(log: Path) -> None:
    first = queued(log, 4, 10)
    until("the first runs", lambda: state() == ([4], []))
    waits = queued(log, 4, 0)
    until("the second waits", lambda: state()[1] == [4])
    third = queued(log, 2, 0)
    until("the third waits", lambda: state()[1] == [4, 2])
    for program in waits, first:
        program.send_signal(signal.SIGKILL)
        program.wait()
    assert third.wait(30) == 0 and state() == ([], [])


def long_ones(log: Path) -> None:
    """Linters have half of the room, and one that waits for that lets others by; but
    a large one goes alone, too."""
    works = [queued(log, 2, 10, "lint")]
    until("the first linter runs", lambda: state() == ([2], []))
    works.append(queued(log, 1, 0, "lint"))
    until("the second waits", lambda: state()[1] == [1])
    game = queued(log, 2, 0, "game")
    assert game.wait(8) == 0 and state() == ([2], [1])
    works.append(queued(log, 4, 0, "lint"))
    assert [w.wait(60) for w in works] == [0, 0, 0]
    assert log.read_text().split() == ["+2", "+2", "-2", "-2", "+1", "-1", "+4", "-4"]


def goes_by_the_one_above() -> None:
    nested = [sys.executable, "-I", str(HEAVY), "run", "--threads", "4", "--"]
    done = subprocess.run([*nested, *nested, "true"], timeout=30, check=False)
    assert done.returncode == 0
    with heavy.turn("a", 4), heavy.turn("b", 4):
        assert state() == ([4], [])
        assert subprocess.run([*nested, "true"], timeout=30, check=False).returncode == 0
    assert heavy.HELD not in os.environ and state() == ([], [])


def room_that_shrinks(log: Path) -> None:
    """A turn that's larger than what's left of the machine by now goes alone; and one that
    waited for room goes on when there's more."""
    now = heavy.room
    said = [4, 4, 1]
    first = queued(log, 1, 1)
    until("the first runs", lambda: state() == ([1], []))
    try:
        setattr(heavy, "room", lambda: said.pop(0) if len(said) > 1 else said[0])
        with heavy.turn("wide", 4):
            assert state() == ([4], [])
        assert first.wait(30) == 0
        first = queued(log, 2, 10)
        until("the next runs", lambda: state() == ([2], []))
        said[:] = [2, 2, 4]
        with heavy.turn("waits for more", 2):
            assert state() == ([2, 2], [])
    finally:
        setattr(heavy, "room", now)
    first.kill()
    first.wait()


def threads_take_their_own() -> None:
    most, now = 0, 0
    lock = threading.Lock()

    def one() -> None:
        nonlocal most, now
        with heavy.turn("thread", 2):
            with lock:
                now += 1
                most = max(most, now)
            time.sleep(0.2)
            with lock:
                now -= 1

    threads = [threading.Thread(target=one) for _ in range(5)]
    for t in threads:
        t.start()
    for t in threads:
        t.join(60)
    assert (most, now) == (2, 0), (most, now)


def taken_until_exit() -> None:
    start = f"""import sys, threading
sys.path.insert(0, {str(HEAVY.parent)!r})
import heavy
"""
    for code, status in [
        ("heavy.take('work')", 0),
        ("heavy.take('work'); sys.exit(3)", 3),
        ("heavy.take('work'); raise RuntimeError('done')", 1),
        ("t = threading.Thread(target=heavy.take, args=('work',)); t.start(); t.join()", 0),
    ]:
        done = subprocess.run([sys.executable, "-I", "-c", start + code], capture_output=True, text=True, timeout=30,
                              check=False)
        assert done.returncode == status, done.stderr
        assert "Exception ignored" not in done.stderr and "AttributeError" not in done.stderr, done.stderr
        # turns() would clear away a file the program left behind.
        for folder in ("runs", "waits"):
            assert not any((heavy.directory() / folder).iterdir()), code


def main() -> int:
    for name in (heavy.HELD, "CI"):
        os.environ.pop(name, None)
    with tempfile.TemporaryDirectory() as d:
        os.environ |= {"MOON_QUEUE": "4", "MOON_QUEUE_DIR": f"{d}/queue"}
        taken_until_exit()
        for i, check in enumerate((never_too_many, in_order, killed, long_ones)):
            log = Path(d) / f"log{i}"
            log.touch()
            check(log)
        goes_by_the_one_above()
        room_that_shrinks(Path(d) / "log0")
        threads_take_their_own()
        os.environ["MOON_QUEUE"] = "off"
        with heavy.turn("off", 100):
            assert state() == ([], [])
    print("heavy_test: the queue holds, in order; long jobs leave room; the killed, the nested and the ended don't stop it")
    return 0


if __name__ == "__main__":
    sys.exit(main())
