#!/usr/bin/env python3
"""The network game's hub (port/net/hub, which is Go; docs/NETPLAY.md, "The hub").

  hub.py build [--bits 64]...     the library beside the native program,
        build/<game>/port/g++-<bits>/libmoon2510-net.so, and the hub as a
        program, build/hub/moon2510-hub. Without Go they're left out, and said to be.
  hub.py check [--bits 64]... [--cxx g++]   the hub's own tests, with the race
        detector, then port/net/tests/hublink.cpp: two programs in a session by
        link.h, one of each width too, and what the library does to the program
        it's in. On this machine's loopback only. Before them, where there's a
        network, whether the modules have known holes (govulncheck).
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402

HUB = port.PORT / "net" / "hub"
NAME = "libmoon2510-net.so"
GOVULNCHECK = "golang.org/x/vuln/cmd/govulncheck@v1.11.0"
HOLES_FOUND = 3                 # what it ends with then
GOARCH = {32: "386", 64: "amd64"}
# The same bytes from the same sources, Go and C compiler, wherever the tree is
REPRODUCIBLE = ["-trimpath", "-buildvcs=false", "-mod=readonly", "-ldflags=-s -w -buildid="]


def environment(bits: int = 64) -> dict[str, str]:
    """For the go command: no other Go than the one that's here is fetched."""
    width = f"-m{bits}"
    return {**os.environ, "GOTOOLCHAIN": "local", "GOOS": "linux", "GOARCH": GOARCH[bits], "CGO_ENABLED": "1",
            "CGO_CFLAGS": f"-O2 {width}", "CGO_LDFLAGS": width, "GOWORK": "off", "GOFLAGS": ""}


def missing() -> str | None:
    """Why the hub can't be built here; None if it can."""
    if not shutil.which("go"):
        return "there's no Go here"
    wanted = re.search(r"^go (\d+)\.(\d+)", (HUB / "go.mod").read_text(), re.M)
    told = subprocess.run(["go", "env", "GOVERSION"], cwd=port.ROOT, env=environment(), capture_output=True, text=True, check=False)
    found = re.match(r"go(\d+)\.(\d+)", told.stdout)
    if not wanted or not found:
        return "its Go doesn't say its version"
    if tuple(map(int, found.groups())) < tuple(map(int, wanted.groups())):
        return f"Go {'.'.join(found.groups())} is here, and it takes {'.'.join(wanted.groups())}"
    # (from Go's module proxy the first time, checked against go.sum)
    if subprocess.run(["go", "mod", "download"], cwd=HUB, env=environment(), capture_output=True, check=False).returncode:
        return "its modules aren't here and can't be fetched (go mod download in port/net/hub)"
    return None


def go(arguments: list[str], bits: int = 64) -> bool:
    return subprocess.run(["go", *arguments], cwd=HUB, env=environment(bits), check=False).returncode == 0


def library(bits: int, out: Path) -> bool:
    """The library made in `out`, or a word about why it's left out. False: it's
    there to be built, and doesn't."""
    path = out / NAME
    why = missing()
    if why:
        path.unlink(missing_ok=True)
        print(f"port: playing over a network is left out: {why}")
        return True
    if not go(["build", *REPRODUCIBLE, "-buildmode=c-shared", "-o", str(path), "./library"], bits):
        return False
    path.with_suffix(".h").unlink(missing_ok=True)      # (cgo's; port/net/hublink.cpp has its own)
    print(f"port: {path.relative_to(port.ROOT)}: {path.stat().st_size} bytes")
    return True


def cmd_build(widths: list[int]) -> int:
    for bits in widths:
        out = port.objects("g++", bits)
        out.mkdir(parents=True, exist_ok=True)
        if not library(bits, out):
            return 1
    if missing():
        return 0
    return 0 if go(["build", *REPRODUCIBLE, "-o", str(port.ROOT / "build" / "hub" / "moon2510-hub"), "./server"]) else 1


def known_holes() -> bool:
    """False if a module, or Go's own library, has a published hole that the hub can
    run into. The list is asked for at vuln.go.dev, by the modules' names."""
    tools = port.ROOT / "build" / "hub" / "tools"
    program = tools / "govulncheck"
    installed = subprocess.run(["go", "install", GOVULNCHECK], cwd=port.ROOT, env={**environment(), "GOBIN": str(tools)},
                               capture_output=True, text=True, check=False)
    if installed.returncode:
        print("hub: known holes not looked for: govulncheck isn't here and can't be fetched")
        return True
    told = subprocess.run([program, "./..."], cwd=HUB, env=environment(), capture_output=True, text=True, check=False)
    if told.returncode in (0, HOLES_FOUND):
        print(told.stdout.strip())
        return told.returncode == 0
    print(f"hub: known holes not looked for: {told.stderr.strip()}")
    return True


def compiled(command: list[str | Path]) -> None:
    subprocess.run(command, check=True)


def cmd_check(widths: list[int], cxx: str) -> int:
    why = missing()
    if why:
        print(f"hub: not checked: {why}")
        return 0
    if not known_holes():
        return 1
    if not go(["vet", "./..."]) or not go(["test", "-race", "-count=1", "."]):
        return 1
    tests = port.PORT / "net" / "tests"
    programs: dict[int, Path] = {}
    for bits in widths:
        out = port.ROOT / "build" / "hub" / f"{Path(cxx).name}-{bits}"
        for name in ("whole", "without", "other"):
            (out / name).mkdir(parents=True, exist_ok=True)
        program = out / "whole" / "hublink"
        sources = [tests / "hublink.cpp", port.PORT / "net" / "hublink.cpp", port.PORT / "runtime" / "crash.cpp",
                   *(port.PORT / "platform" / f for f in ("error.cpp", "clock.cpp", "headless/ask.cpp"))]
        flags = [f for f in port.flags(cxx, bits)]
        compiled([cxx, *flags, "-O1", "-g", "-rdynamic", *sources, "-pthread", "-ldl", "-o", program])
        if not library(bits, out / "whole"):
            return 1
        for name in ("without", "other"):
            shutil.copy2(program, out / name / "hublink")
        compiled(["gcc", f"-m{bits}", "-shared", "-fPIC", tests / "otherlibrary.c", "-o", out / "other" / NAME])
        programs[bits] = program
    good = True
    for bits, program in programs.items():
        print(f"{Path(cxx).name}, {bits} bits")
        good = alone(program) and good
        good = session(program, program) and good
        good = what_others_send(cxx, bits, program.parents[1]) and good
    if len(programs) == 2:
        print("a host of 32 bits, a guest of 64, and the other way round")
        good = session(programs[32], programs[64]) and session(programs[64], programs[32]) and good
    print("hub: " + ("all as it should be" if good else "NOT as it should be"))
    return 0 if good else 1


def what_others_send(cxx: str, bits: int, out: Path) -> bool:
    """port/net/session.cpp by itself, against players that send what they like."""
    program = out / "session"
    compiled([cxx, *port.flags(cxx, bits), "-w", "-O1", "-g", "-no-pie", port.PORT / "net" / "tests" / "session.cpp",
              "-pthread", "-Wl,--unresolved-symbols=ignore-all", "-o", program])
    done = subprocess.run([program], capture_output=True, text=True, check=False, timeout=60)
    print(f"  {'what other players send':44} {'good' if not done.returncode else 'BAD'}")
    if done.returncode:
        print(done.stdout + done.stderr)
    return done.returncode == 0


def alone(program: Path) -> bool:
    """What a program does by itself: without the library, with one that doesn't fit,
    and with faults of its own while a session runs."""
    good = True

    def expect(what: str, where: Path, mode: str, status: int, *says: str) -> None:
        nonlocal good
        done = subprocess.run([where, mode], capture_output=True, text=True, check=False, timeout=60)
        text = done.stdout + done.stderr
        missed = [s for s in says if text.count(s) != 1]
        fits = done.returncode == status and not missed
        print(f"  {what:44} {'good' if fits else f'BAD: ended with {done.returncode}, not said once: {missed}'}")
        if not fits:
            print(text)
        good = good and fits

    expect("no library beside the program", program.parents[1] / "without" / program.name, "refused", 0,
           "isn't in this build")
    expect("a library of another version", program.parents[1] / "other" / program.name, "refused", 0,
           "is of another version than the program")
    expect("nothing of Go's before a session", program, "before", 0)
    for mode, signal in (("fault", 11), ("fault-thread", 11), ("overflow", 11), ("division", 8), ("abort", 6)):
        expect(f"the game's own report: {mode}", program, mode, -signal, f"moon2510: signal {signal} ", "the way back:")
    expect("told to end (SIGQUIT)", program, "quit", 3, "told to end (SIGQUIT)")
    return good


def session(host: Path, guest: Path) -> bool:
    """Two programs and their sessions; the invites go by pipes, not by arguments that
    others see."""
    first = subprocess.Popen([host, "host"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    second = subprocess.Popen([guest, "guest"], stdin=first.stdout, stdout=subprocess.DEVNULL)
    try:
        ends = second.wait(60), first.wait(60)
    except subprocess.TimeoutExpired:
        ends = (-1, -1)
        for one in (first, second):
            one.kill()
            one.wait()
    print(f"  {'two programs, four sessions':44} {'good' if ends == (0, 0) else f'BAD: guest {ends[0]}, host {ends[1]}'}")
    return ends == (0, 0)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    parser.add_argument("command", choices=("build", "check"))
    parser.add_argument("--bits", type=int, action="append", choices=(32, 64))
    parser.add_argument("--cxx", default="g++")
    arguments = parser.parse_args()
    widths = arguments.bits or [64]
    return cmd_build(widths) if arguments.command == "build" else cmd_check(widths, arguments.cxx)


if __name__ == "__main__":
    sys.exit(main())
