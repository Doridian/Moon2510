"""The hub's test programs run (port/net/tests/hublink.cpp, which tools/hub.py builds): by hub.py here,
and on Windows itself by tools/windows_check.py, where most other tools don't run.
"""
from __future__ import annotations

import os
import subprocess
import tempfile
from collections.abc import Sequence
from pathlib import Path

WINE = ("wine",)
SECONDS = 60                    # for each


def alone(program: Path, by: Sequence[str] = ()) -> bool:
    """What a program does by itself: without the library, with one that doesn't fit,
    and with faults of its own while a session runs. by: what runs it."""
    good = True
    for_windows = program.suffix == ".exe"

    def tried(where: Path, mode: str) -> tuple[int | None, str]:
        try:
            done = subprocess.run([*by, where, mode], capture_output=True, check=False, timeout=SECONDS)
        except subprocess.TimeoutExpired as late:
            return None, ((late.stdout or b"") + (late.stderr or b"")).decode(errors="replace") + f"\nnot over after {SECONDS} s"
        except OSError as error:
            return None, f"it doesn't start: {error}"
        return done.returncode, (done.stdout + done.stderr).decode(errors="replace")

    def expect(what: str, where: Path, mode: str, status: int, *says: str) -> None:
        nonlocal good
        ended, text = tried(where, mode)
        missed = [s for s in says if text.count(s) != 1]
        fits = ended == status and not missed
        how = f"BAD: {'no end by itself' if ended is None else f'ended with {ended:#x}'}, not said once: {missed}"
        print(f"  {what:44} {'good' if fits else how}")
        if not fits:
            print(text)
        good = good and fits

    def remembered(mode: str, status: int, by_mistake: bool) -> None:
        """What the next start makes of the log: of the whole one, and of one whose report stopped after two lines."""
        nonlocal good
        with tempfile.TemporaryDirectory() as name:
            log = Path(name) / "game.log"

            def last() -> bool:
                told = subprocess.run([*by, program, "last", log.name], cwd=name, capture_output=True, check=False, timeout=SECONDS)
                return told.stdout.split() == (b"ended by a mistake" if by_mistake else b"ended as it was to").split()

            ended = subprocess.run([*by, program, mode, log.name], cwd=name, capture_output=True, check=False, timeout=SECONDS)
            fits = ended.returncode == status and last()
            log.write_bytes(b"".join(log.read_bytes().splitlines(keepends=True)[:2]))
            fits = last() and fits
        print(f"  {f'what the next start knows of it: {mode}':44} {'good' if fits else 'BAD'}")
        good = good and fits

    expect("no library beside the program", program.parents[1] / "without" / program.name, "refused", 0,
           "isn't in this build")
    expect("a library of another version", program.parents[1] / "other" / program.name, "refused", 0,
           "is of another version than the program")
    expect("nothing of Go's before a session", program, "before", 0)
    remembered("before", 0, by_mistake=False)
    if for_windows:
        for mode, code, name in (("fault", 0xc0000005, "access violation"), ("fault-thread", 0xc0000005, "access violation"),
                                 ("division", 0xc0000094, "division by zero")):
            # (Wine ends with the last byte of an exception's code)
            expect(f"the game's own report: {mode}", program, mode, code & 0xff if by else code,
                   f"moon2510: exception {code:#x} ({name})", "the way back:")
        expect("the game's own report: abort", program, "abort", 3, "moon2510: ended by abort", "the way back:")
        if by:                          # Wine leaves the report no room on a stack that has run out (SetThreadStackGuarantee)
            print("  the game's own report: overflow              not tried: Wine can't")
        else:
            expect("the game's own report: overflow", program, "overflow", 0xc00000fd, "moon2510: exception 0xc00000fd (", "the way back:")
        remembered("fault", 0xc0000005 & 0xff if by else 0xc0000005, by_mistake=True)
        remembered("abort", 3, by_mistake=True)
        return good
    for mode, signal in (("fault", 11), ("fault-thread", 11), ("overflow", 11), ("division", 8), ("abort", 6)):
        expect(f"the game's own report: {mode}", program, mode, -signal, f"moon2510: signal {signal} ", "the way back:")
    expect("told to end (SIGQUIT)", program, "quit", 3, "told to end (SIGQUIT)")
    for mode, status in (("fault", -11), ("abort", -6)):
        remembered(mode, status, by_mistake=True)
    remembered("quit", 3, by_mistake=False)
    return good


def session(host: Sequence[str | Path], guest: Sequence[str | Path], name: str = "two programs") -> bool:
    """Two programs and their sessions; the invites go by pipes, not by arguments that
    others see."""
    started: list[subprocess.Popen[bytes]] = []
    try:
        started.append(subprocess.Popen([*host, "host"], stdin=subprocess.PIPE, stdout=subprocess.PIPE))
        started.append(subprocess.Popen([*guest, "guest"], stdin=started[0].stdout, stdout=subprocess.DEVNULL))
    except OSError as error:
        for one in started:
            one.kill()
            one.wait()
        print(f"  {name + ', four sessions':44} BAD: one doesn't start: {error}")
        return False
    first, second = started
    if os.name == "nt" and first.stdout:
        first.stdout.close()            # (else this program holds the pipe open too)
    try:
        ends = second.wait(SECONDS), first.wait(SECONDS)
    except subprocess.TimeoutExpired:
        ends = (-1, -1)
        for one in (first, second):
            one.kill()
            one.wait()
    print(f"  {name + ', four sessions':44} {'good' if ends == (0, 0) else f'BAD: guest {ends[0]}, host {ends[1]}'}")
    return ends == (0, 0)
