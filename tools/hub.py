#!/usr/bin/env python3
"""The network game's hub (port/net/hub, which is Go; docs/NETPLAY.md, "The hub").

  hub.py build                    the library beside the native program,
        build/lostsouls/port/g++/libmoon2510-net.so, and the hub as a
        program, build/hub/moon2510-hub. Without Go they're left out, and said to be.
        --target windows: the library as moon2510-net.dll beside the program for Windows, and
        moon2510-hub.exe
  hub.py check [--cxx g++] [--if-changed] [--target windows]   the hub's own tests, with the race
        detector, then port/net/tests/hublink.cpp: two programs in a session by
        link.h, and what the library does to the program it's in. On this machine's loopback only. Before them, where there's a
        network, whether the modules have known holes (govulncheck). --if-changed:
        the hub's own tests, which wait in real time, not if they passed before with
        the same sources, modules, Go and this file (~/.cache/moon2510/passed).
        --target windows: only what's Windows' own, in Wine: hublink.cpp, and a session of a program for each system
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
from collections.abc import Sequence
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import port  # noqa: E402
import windows  # noqa: E402

HUB = port.PORT / "net" / "hub"
NAME = "libmoon2510-net.so"
NAME_ON_WINDOWS = "moon2510-net.dll"        # both as in port/platform/*/program.cpp, NET_LIBRARY
GOVULNCHECK = "golang.org/x/vuln/cmd/govulncheck@v1.11.0"
HOLES_FOUND = 3                 # what it ends with then
# The same bytes from the same sources, Go and C compiler, wherever the tree is
REPRODUCIBLE = ["-trimpath", "-buildvcs=false", "-mod=readonly", "-ldflags=-s -w -buildid="]


def environment(cxx: str = "g++") -> dict[str, str]:
    """For the go command: no other Go than the one that's here is fetched. What it makes is for
    the system that the program's compiler makes programs for."""
    for_windows = {"GOOS": "windows", "CC": windows.tool(cxx, "gcc"),
                   # (so that it needs no library beside it but Windows' own)
                   "CGO_LDFLAGS": f"-static -L{windows.libraries()}/lib"} if windows.made_by(cxx) else {}
    return {**os.environ, "GOTOOLCHAIN": "local", "GOOS": "linux", "GOARCH": "amd64", "CGO_ENABLED": "1",
            "CGO_CFLAGS": "-O2", "CGO_LDFLAGS": "", "GOWORK": "off", "GOFLAGS": "", **for_windows}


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


def go(arguments: list[str], cxx: str = "g++") -> bool:
    return subprocess.run(["go", *arguments], cwd=HUB, env=environment(cxx), check=False).returncode == 0


def library(out: Path, cxx: str = "g++") -> bool:
    """The library made in `out`, or a word about why it's left out. False: it's
    there to be built, and doesn't."""
    path = out / (NAME_ON_WINDOWS if windows.made_by(cxx) else NAME)
    why = missing()
    if why:
        path.unlink(missing_ok=True)
        print(f"port: playing over a network is left out: {why}")
        return True
    if not go(["build", *REPRODUCIBLE, "-buildmode=c-shared", "-o", str(path), "./library"], cxx):
        return False
    path.with_suffix(".h").unlink(missing_ok=True)      # (cgo's; port/net/hublink.cpp has its own)
    print(f"port: {path.relative_to(port.ROOT)}: {path.stat().st_size} bytes")
    return True


def cmd_build(cxx: str) -> int:
    out = port.objects(cxx)
    out.mkdir(parents=True, exist_ok=True)
    if not library(out, cxx):
        return 1
    if missing():
        return 0
    program = port.ROOT / "build" / "hub" / ("moon2510-hub" + (".exe" if windows.made_by(cxx) else ""))
    return 0 if go(["build", *REPRODUCIBLE, "-o", str(program), "./server"], cxx) else 1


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


WAITING = 12                            # tests at once: those that are allowed to mostly wait in real time


def passed_before() -> Path:
    """The file that's there if the hub's tests have passed with all that they're made of as it is now."""
    version = subprocess.run(["go", "version"], cwd=HUB, env=environment(), capture_output=True, check=True).stdout
    all_of_it = hashlib.sha256()
    for part in (version, Path(__file__).read_bytes(),
                 *(b for f in sorted(HUB.rglob("*")) if f.is_file() for b in (str(f.relative_to(HUB)).encode(), f.read_bytes()))):
        all_of_it.update(len(part).to_bytes(8, "little") + part)
    return Path.home() / ".cache" / "moon2510" / "passed" / f"hub-{all_of_it.hexdigest()}"


def own_tests(if_changed: bool) -> bool:
    passed = passed_before()
    if if_changed and passed.exists():
        print("hub: its own tests passed before, and nothing that they're made of has changed since")
        return True
    if not go(["vet", "./..."]) or not go(["test", "-race", "-count=1", f"-parallel={WAITING}", "."]):
        return False
    passed.parent.mkdir(parents=True, exist_ok=True)
    passed.touch()
    return True


def test_programs(cxx: str) -> Path | None:
    """tests/hublink.cpp with the library beside it, and in directories beside that without one and
    with one of another version."""
    tests = port.PORT / "net" / "tests"
    out = port.ROOT / "build" / "hub" / Path(cxx).name
    for name in ("whole", "without", "other"):
        (out / name).mkdir(parents=True, exist_ok=True)
    on_windows = windows.made_by(cxx)
    system = port.system_of(cxx)
    program = out / "whole" / ("hublink.exe" if on_windows else "hublink")
    sources = [tests / "hublink.cpp", tests / system / "around.cpp", port.PORT / "net" / "hublink.cpp",
               port.PORT / "runtime" / "crash.cpp",
               *(port.PORT / "platform" / f for f in ("error.cpp", "clock.cpp", "headless/ask.cpp")),
               *sorted(port.PORT.glob(f"platform/{system}/*.cpp"))]
    libraries = ["-static", f"-L{windows.libraries()}/lib", *windows.SYSTEM_LIBRARIES, "-mconsole"] if on_windows else \
        ["-rdynamic", "-pthread", "-ldl"]
    made = []
    for source in sources:
        made.append(out / f"{source.parent.name}.{source.stem}.o")
        compiled([cxx, *port.all_flags(cxx, source), "-O1", "-g", "-c", source, "-o", made[-1]])
    compiled([cxx, *made, *libraries, "-o", program])
    if not library(out / "whole", cxx):
        return None
    for name in ("without", "other"):
        shutil.copy2(program, out / name / program.name)
    compiled([windows.tool(cxx, "gcc"), "-shared", *([] if on_windows else ["-fPIC"]), tests / "otherlibrary.c",
              "-o", out / "other" / (NAME_ON_WINDOWS if on_windows else NAME)])
    return program


def cmd_check(cxx: str, if_changed: bool) -> int:
    why = missing()
    if why:
        print(f"hub: not checked: {why}")
        return 0
    if windows.made_by(cxx):
        return check_on_windows(cxx)
    if not known_holes() or not own_tests(if_changed):
        return 1
    program = test_programs(cxx)
    if not program:
        return 1
    good = alone(program)
    good = session([program], [program]) and good
    good = what_others_send(cxx, program.parents[1]) and good
    print("hub: " + ("all as it should be" if good else "NOT as it should be"))
    return 0 if good else 1


def what_others_send(cxx: str, out: Path) -> bool:
    """port/net/session.cpp by itself, against players that send what they like."""
    program = out / "session"
    compiled([cxx, *port.flags(cxx), "-w", "-O1", "-g", "-no-pie", port.PORT / "net" / "tests" / "session.cpp",
              port.PORT / "platform" / "linux" / "program.cpp",
              "-pthread", "-Wl,--unresolved-symbols=ignore-all", "-o", program])
    done = subprocess.run([program], capture_output=True, text=True, check=False, timeout=60)
    print(f"  {'what other players send':44} {'good' if not done.returncode else 'BAD'}")
    if done.returncode:
        print(done.stdout + done.stderr)
    return done.returncode == 0


def check_on_windows(cxx: str) -> int:
    """What's Windows' own of all this, in Wine."""
    windows.prepare()
    os.environ.update(windows.environment() | {"DISPLAY": "", "WAYLAND_DISPLAY": ""})
    program, other = test_programs(cxx), test_programs("g++")
    if not program or not other:
        return 1
    tests = port.ROOT / "build" / "hub" / "hub-test.exe"
    good = go(["test", "-c", "-o", str(tests), "."], cxx) and subprocess.run(
        ["wine", tests, f"-test.parallel={WAITING}"], check=False).returncode == 0
    print(f"  {'its own tests':44} {'good' if good else 'BAD'}")
    good = alone(program) and good
    for name, host, guest in (("Windows with Windows", ["wine", program], ["wine", program]),
                              ("Windows hosts, Linux joins", ["wine", program], [other]),
                              ("Linux hosts, Windows joins", [other], ["wine", program])):
        good = session(host, guest, name) and good
    print("hub: " + ("all as it should be" if good else "NOT as it should be"))
    return 0 if good else 1


def alone(program: Path) -> bool:
    """What a program does by itself: without the library, with one that doesn't fit,
    and with faults of its own while a session runs."""
    good = True
    on_windows = program.suffix == ".exe"

    def expect(what: str, where: Path, mode: str, status: int, *says: str) -> None:
        nonlocal good
        done = subprocess.run([*(["wine"] if on_windows else []), where, mode], capture_output=True, text=True, check=False, timeout=60)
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
    if on_windows:                      # (the last byte of an exception's code is what Wine ends with)
        # Wine leaves the report no room on a stack that has run out (SetThreadStackGuarantee)
        print("  the game's own report: overflow              not tried: Wine can't")
        for mode, code, name in (("fault", 0xc0000005, "access violation"), ("fault-thread", 0xc0000005, "access violation"),
                                 ("division", 0xc0000094, "division by zero")):
            expect(f"the game's own report: {mode}", program, mode, code & 0xff, f"moon2510: exception {code:#x} ({name})", "the way back:")
        expect("the game's own report: abort", program, "abort", 3, "moon2510: ended by abort", "the way back:")
        return good
    for mode, signal in (("fault", 11), ("fault-thread", 11), ("overflow", 11), ("division", 8), ("abort", 6)):
        expect(f"the game's own report: {mode}", program, mode, -signal, f"moon2510: signal {signal} ", "the way back:")
    expect("told to end (SIGQUIT)", program, "quit", 3, "told to end (SIGQUIT)")
    return good


def session(host: Sequence[str | Path], guest: Sequence[str | Path], name: str = "two programs") -> bool:
    """Two programs and their sessions; the invites go by pipes, not by arguments that
    others see."""
    first = subprocess.Popen([*host, "host"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    second = subprocess.Popen([*guest, "guest"], stdin=first.stdout, stdout=subprocess.DEVNULL)
    try:
        ends = second.wait(60), first.wait(60)
    except subprocess.TimeoutExpired:
        ends = (-1, -1)
        for one in (first, second):
            one.kill()
            one.wait()
    print(f"  {name + ', four sessions':44} {'good' if ends == (0, 0) else f'BAD: guest {ends[0]}, host {ends[1]}'}")
    return ends == (0, 0)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    parser.add_argument("command", choices=("build", "check"))
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--target", choices=("linux", "windows"), default="linux")
    parser.add_argument("--if-changed", action="store_true", help="the hub's own tests not if they passed before with all the same")
    arguments = parser.parse_args()
    cxx = windows.CXX if arguments.target == "windows" else arguments.cxx
    if windows.made_by(cxx) and (why := windows.cannot_build("hub")):
        print(f"hub: {why}")
        return 1
    return cmd_build(cxx) if arguments.command == "build" else cmd_check(cxx, arguments.if_changed)


if __name__ == "__main__":
    sys.exit(main())
