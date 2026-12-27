#!/usr/bin/env python3
"""tools/netplay.py's comparison of the programs' traces, on made-up ones: the same ticks agree,
a tick that differs is found, and what a program does once the first is stopped isn't compared.
Needs nothing of the game's."""
from __future__ import annotations

import contextlib
import io
import sys
import tempfile
import time
from pathlib import Path
from typing import BinaryIO

sys.path.insert(0, str(Path(__file__).resolve().parent))
import netplay  # noqa: E402
import trace  # noqa: E402


def tick(world: int, chance: int = 1) -> bytes:
    return trace.RECORD.pack(world, 0, 2, chance, 0, 0, 0, 0, 0, bytes(16), bytes(4))


def until(what: str, done: object) -> None:
    assert callable(done)
    end = time.monotonic() + 30
    while not done():
        assert time.monotonic() < end, what
        time.sleep(0.01)


def played(directory: Path, *steps: str) -> tuple[int, int, str]:
    """Two programs' traces: "all": both play a tick; "ahead": the first alone; "apart": the
    second plays it otherwise; "finish": they're about to be stopped. What tell() answers for
    two ticks, how many were the same, and the difference."""
    paths = [directory / name for name in ("0.trace", "1.trace")]
    compared = netplay.Comparison(paths)
    files: list[BinaryIO] = [path.open("wb", buffering=0) for path in paths]
    next_tick = [0, 0]

    def write(program: int, chance: int = 1) -> None:
        files[program].write(tick(next_tick[program], chance))
        next_tick[program] += 1

    for file in files:
        file.write(trace.HEADER.pack(trace.MAGIC, trace.VERSION, trace.RECORD.size, trace.PLAYER.size, trace.OBJECT.size))
    for step in steps:
        if step == "finish":
            until("the ticks are read", lambda: compared.had == next_tick)
            compared.finish()
        if step in ("all", "ahead"):
            write(0)
        if step in ("all", "apart"):
            write(1, 2 if step == "apart" else 1)
    for file in files:
        file.close()
    until("the traces end", lambda: not compared.reading)
    return compared.tell(2), compared.same, compared.difference


def main() -> int:
    cases: list[tuple[str, tuple[str, ...], tuple[int, int, bool]]] = [
        ("the same", ("all", "all", "all"), (0, 3, False)),
        ("too few", ("all",), (1, 1, False)),
        ("a tick that differs", ("all", "all", "ahead", "apart"), (1, 2, True)),
        # the host is a tick ahead as it's stopped; the other plays that tick without it
        ("stopped", ("all", "all", "ahead", "finish", "apart"), (0, 2, False)),
        ("it differs before it's stopped", ("all", "all", "ahead", "apart", "finish"), (1, 2, True)),
    ]
    wrong = []
    for what, steps, want in cases:
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(io.StringIO()):
            answer, same, difference = played(Path(d), *steps)
        if (got := (answer, same, bool(difference))) != want:
            wrong.append(f"{what}: {got}, not {want}")
    print("\n".join([*wrong, f"netplay_test: {len(cases) - len(wrong)} of {len(cases)} right"]))
    return int(bool(wrong))


if __name__ == "__main__":
    sys.exit(main())
