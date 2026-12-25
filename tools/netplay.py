#!/usr/bin/env python3
"""A network game among native programs on this machine, their traces compared
tick for tick with each other (docs/NETPLAY.md, "Playing it here").

  netplay.py [--players N] [--bits 32|64,...] [--ticks N] [--speed N]
             [--seed N] [--loss P] [--delay MS] [--jitter MS] [--map LINE]
             [--boxes ID:LINE,...]
             [--orders] [--cheat N] [--shot DIR] [--under N:COMMAND] [--hub] [--compare]
                    N programs (default 2) in one skirmish: each its own process
                    on a hidden display, with its own directory
                    (build/<game>/run-net0/ and on). The first is the host. They
                    talk through the hub in here, by a Unix socket
                    (port/net/testlink.cpp). --bits: each program's build, the
                    last for the rest. --loss: how many of a hundred unsure
                    messages are lost; --delay and --jitter: how long each takes,
                    and up to how much more, by which unsure ones pass each other;
                    all by --seed. --map: the map, by its line in the host's list.
                    --boxes: lines chosen in the boxes of its page
                    (port/harness/netgame.cpp). --orders: each program gives its units
                    orders by chance, which go through the turns. --cheat: program N
                    gives an order the others don't get, so the traces must differ:
                    whether this check can fail. --shot: the screens at the end. --under: one program run
                    under a debugger, 1:'gdb -batch -x SCRIPT --args'. --hub: over the port's
                    own hub in the first program (port/net/hub), for programs linked
                    with --net hub; --loss, --delay and --jitter are then of UDP's
                    packets, of the guests' connections. --compare: only the traces
                    there are, build/<game>/port/net/N.trace

What's compared is all that's traced of the world (tools/trace.py). Not the
hash, which has what a program's own interface shows, nor the second random
state, which is for the marks and looks of a program's own.

The program is tools/port.py link --window x11 --harness. It needs Xvfb and the
OpenGL of Mesa.
"""
from __future__ import annotations

import argparse
import heapq
import itertools
import os
import random
import re
import shlex
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game as which  # noqa: E402
import trace  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = which.THIS.build / "port" / "net"
STALLED = 90                    # seconds without a tick from any program

# port/net/link.h
MESSAGE, CAME, GONE, DATA, HOST_NOW, CHAT, SENT, LOST = range(1, 9)
LEFT, PUT_OUT, CUT = 1, 2, 3    # LINK_GONE's reasons
MESSAGE_MOST = 0x40000
PLAYERS_MOST = 16
# port/net/testlink.cpp
TO_HELLO, TO_SEND, TO_DATA, TO_PUT_OUT, TO_CHAT, TO_DESCRIBE, TO_BYE = range(1, 8)
WELCOME, REFUSED, EVENT, DESCRIPTION = range(64, 68)


def frame(kind: int, *numbers: int, data: bytes = b"") -> bytes:
    body = bytes([kind]) + struct.pack(f"<{len(numbers)}i", *numbers) + data
    return struct.pack("<I", len(body)) + body


class Member:
    """A program at the hub: what's on its way to it, by the time it's due."""

    def __init__(self, connection: socket.socket) -> None:
        self.connection = connection
        self.number = 0
        self.name = b""
        self.data = b""
        self.waiting: list[tuple[float, int, bytes, Counted | None]] = []
        self.last_sure = 0.0            # nothing sure comes before this
        self.over = False


class Counted:
    """A sure message to several, told of to its sender once the last has it."""

    def __init__(self, sender: Member, number: int, to: int, left: int) -> None:
        self.sender, self.number, self.to, self.left = sender, number, to, left


class Hub:
    """What the programs talk through, with the faults of a bad network."""

    def __init__(self, path: str, seed: int = 1, loss: float = 0, delay: float = 0, jitter: float = 0) -> None:
        self.random = random.Random(seed)
        self.loss, self.delay, self.jitter = loss / 100, delay / 1000, jitter / 1000
        self.changed = threading.Condition()
        self.members: dict[int, Member] = {}
        self.host = 0
        self.given = 0
        self.description = b""
        self.order = itertools.count()
        self.began = time.monotonic()
        self.counts = {"sure": 0, "unsure": 0, "lost": 0, "bytes": 0, "largest": 0}
        self.socket = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.listens = path
        self.socket.bind(path)
        self.socket.listen(PLAYERS_MOST)
        threading.Thread(target=self.accept, daemon=True).start()

    def accept(self) -> None:
        while True:
            try:
                connection, _ = self.socket.accept()
            except OSError:
                return
            member = Member(connection)
            threading.Thread(target=self.read, args=(member,), daemon=True).start()
            threading.Thread(target=self.write, args=(member,), daemon=True).start()

    def invite(self) -> str:
        """What the others join with; "" while there's no host."""
        return f"test:{self.listens}" if self.host else ""

    def everybody(self, players: int) -> bool:
        return len(self.members) >= players

    def say(self, text: str) -> None:
        print(f"netplay: {time.monotonic() - self.began:7.2f} s: {text}", flush=True)

    # --- to a program ----------------------------------------------------------------

    def put(self, member: Member, bytes_: bytes, sure: bool = True, counted: Counted | None = None) -> None:
        due = time.monotonic() + self.delay + self.random.random() * self.jitter
        if sure:
            due = member.last_sure = max(due, member.last_sure)
        heapq.heappush(member.waiting, (due, next(self.order), bytes_, counted))
        self.changed.notify_all()

    def tell(self, kind: int, player: int, value: int = 0, data: bytes = b"", but: int = 0) -> None:
        for member in self.members.values():
            if member.number != but:
                self.put(member, frame(EVENT, kind, player, value, data=data))

    def done(self, counted: Counted | None) -> None:
        if counted:
            counted.left -= 1
            if counted.left <= 0 and not counted.sender.over:
                self.put(counted.sender, frame(EVENT, SENT, counted.to, counted.number))

    def write(self, member: Member) -> None:
        with self.changed:
            while not member.over or member.waiting:
                now = time.monotonic()
                if not member.waiting or member.waiting[0][0] > now:
                    self.changed.wait(member.waiting[0][0] - now if member.waiting else 1)
                    continue
                _, _, bytes_, counted = heapq.heappop(member.waiting)
                self.changed.release()
                try:
                    member.connection.sendall(bytes_)
                except OSError:
                    pass
                finally:
                    self.changed.acquire()
                self.done(counted)
        try:
            member.connection.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass

    # --- from it -----------------------------------------------------------------------

    def read(self, member: Member) -> None:
        file = member.connection.makefile("rb")
        why = CUT
        while True:
            try:
                head = file.read(4)
                size = struct.unpack("<I", head)[0] if len(head) == 4 else 0
                body = file.read(size) if 0 < size <= MESSAGE_MOST + 64 else b""
            except OSError:
                break
            if not body or len(body) != size:
                break
            with self.changed:
                if member.over or body[0] == TO_BYE:
                    why = LEFT
                    break
                if not member.number and body[0] != TO_HELLO:
                    break
                self.take(member, body[0], body[1:])
        self.leave(member, why)

    def take(self, member: Member, kind: int, body: bytes) -> None:
        if kind == TO_HELLO:
            self.hello(member, body[:1] == b"\x01", body[1:])
        elif kind == TO_SEND:
            to, number, sure = struct.unpack_from("<iiB", body)
            self.send(member, to, number, bool(sure), body[9:])
        elif kind == TO_DATA:
            member.data = body
            self.tell(DATA, member.number, data=body, but=member.number)
        elif kind == TO_PUT_OUT:
            out = self.members.get(struct.unpack("<i", body)[0])
            if out and member.number == self.host:
                self.put(out, frame(EVENT, LOST, 0, 2))
                self.gone(out, PUT_OUT)
        elif kind == TO_CHAT:
            to = struct.unpack_from("<i", body)[0]
            for other in list(self.members.values()):
                if other is not member and to in (-1, other.number):
                    self.put(other, frame(EVENT, CHAT, member.number, 0, data=body[4:]))
        elif kind == TO_DESCRIBE and member.number == self.host:
            self.description = body
            self.say(f"the description is {body!r}")
            for other in self.members.values():
                if other is not member:
                    self.put(other, frame(DESCRIPTION, data=body))

    def hello(self, member: Member, hosts: bool, name: bytes) -> None:
        if member.number:
            return
        if hosts and self.members:
            why = b"there's a session already"
        elif not hosts and not self.members:
            why = b"there's no session here"
        elif len(self.members) >= PLAYERS_MOST:
            why = b"the session is full"
        else:
            self.given += 1
            member.number, member.name = self.given, name
            self.host = self.host or member.number
            self.put(member, frame(WELCOME, member.number, self.host))
            if member.number != self.host:
                self.put(member, frame(DESCRIPTION, data=self.description))
            for other in self.members.values():
                self.put(member, frame(EVENT, CAME, other.number, 0, data=other.name))
                if other.data:
                    self.put(member, frame(EVENT, DATA, other.number, 0, data=other.data))
            self.tell(CAME, member.number, data=name)
            self.members[member.number] = member
            self.say(f"player {member.number} came")
            return
        self.put(member, frame(REFUSED, data=why))
        member.over = True

    def send(self, member: Member, to: int, number: int, sure: bool, data: bytes) -> None:
        others = [m for m in self.members.values() if m is not member and to in (-1, m.number)]
        self.counts["sure" if sure else "unsure"] += 1
        self.counts["bytes"] += len(data)
        self.counts["largest"] = max(self.counts["largest"], len(data))
        if sure:
            if to != -1 and not others:
                self.put(member, frame(EVENT, SENT, to, -number))
                return
            counted = Counted(member, number, to, len(others))
            if not others:
                self.done(counted)
        for other in others:
            if not sure and self.random.random() < self.loss:
                self.counts["lost"] += 1
                continue
            self.put(other, frame(EVENT, MESSAGE, member.number, int(sure), data=data), sure,
                     counted if sure else None)

    def gone(self, member: Member, why: int) -> None:
        if self.members.pop(member.number, None) is None:
            return
        member.over = True
        for _, _, _, counted in member.waiting:
            self.done(counted)
        if why != PUT_OUT:
            member.waiting.clear()
        self.say(f"player {member.number} is gone: " + {LEFT: "it left", PUT_OUT: "the host put it out",
                                                        CUT: "its connection ended"}[why])
        self.tell(GONE, member.number, why)
        if member.number == self.host:
            self.host = min(self.members, default=0)
            if self.host:
                self.tell(HOST_NOW, self.host)
        self.changed.notify_all()

    def leave(self, member: Member, why: int) -> None:
        with self.changed:
            self.gone(member, why)
            member.over = True
            self.changed.notify_all()

    def cut(self, number: int) -> None:
        """A player's connection cut, as a cable is."""
        with self.changed:
            member = self.members.get(number)
        if member:
            member.connection.shutdown(socket.SHUT_RDWR)


class OwnHub:
    """The port's own hub, in the first program, and between it and the guests a
    network that loses packets and holds them up."""

    listens = "127.0.0.1:0"

    def __init__(self, log: Path, seed: int, loss: float, delay: float, jitter: float) -> None:
        self.log, self.random = log, random.Random(seed)
        self.loss, self.delay, self.jitter = loss / 100, delay / 1000, jitter / 1000
        self.counts = {"packets": 0, "lost": 0, "bytes": 0}
        self.text = ""
        self.late: list[tuple[float, int, socket.socket, bytes, tuple[str, int]]] = []
        self.order = itertools.count()
        self.changed = threading.Condition()

    def invite(self) -> str:
        """The host's, once its program has said it; "" before."""
        if not self.text and self.log.exists():
            found = re.search(r"https://(\S+?)(/\S+#\S+)", self.log.read_text(errors="replace"))
            if found:
                address, rest = found.groups()
                if self.loss or self.delay or self.jitter:
                    host, port = address.rsplit(":", 1)
                    address = self.between((host, int(port)))
                self.text = f"https://{address}{rest}"
        return self.text

    def everybody(self, players: int) -> bool:
        return True                     # (what the hub knows of them isn't seen from here)

    def between(self, hub: tuple[str, int]) -> str:
        front = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        front.bind(("127.0.0.1", 0))
        backs: dict[tuple[str, int], socket.socket] = {}

        def answers(back: socket.socket, guest: tuple[str, int]) -> None:
            while True:
                self.hold(front, back.recv(65536), guest)

        def asks() -> None:
            while True:
                packet, guest = front.recvfrom(65536)
                if guest not in backs:
                    backs[guest] = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                    backs[guest].bind(("127.0.0.1", 0))
                    threading.Thread(target=answers, args=(backs[guest], guest), daemon=True).start()
                self.hold(backs[guest], packet, hub)

        threading.Thread(target=asks, daemon=True).start()
        threading.Thread(target=self.pass_on, daemon=True).start()
        return f"127.0.0.1:{front.getsockname()[1]}"

    def hold(self, by: socket.socket, packet: bytes, to: tuple[str, int]) -> None:
        with self.changed:
            self.counts["packets"] += 1
            self.counts["bytes"] += len(packet)
            if self.random.random() < self.loss:
                self.counts["lost"] += 1
                return
            at = time.monotonic() + self.delay + self.random.random() * self.jitter
            heapq.heappush(self.late, (at, next(self.order), by, packet, to))
            self.changed.notify()

    def pass_on(self) -> None:
        while True:
            with self.changed:
                while not self.late or self.late[0][0] > time.monotonic():
                    self.changed.wait(self.late[0][0] - time.monotonic() if self.late else None)
                _, _, by, packet, to = heapq.heappop(self.late)
            by.sendto(packet, to)


class Failed(Exception):
    pass


class Program:
    """A native program in the game."""

    def __init__(self, index: int, bits: int, speed: int, arguments: list[str], extra: dict[str, str],
                 under: list[str]) -> None:
        self.index = index
        self.directory = which.THIS.build / f"run-net{index}"
        self.trace = OUT / f"{index}.trace"
        shutil.rmtree(self.directory, ignore_errors=True)
        user = self.directory / "out"
        user.mkdir(parents=True)
        self.trace.unlink(missing_ok=True)
        r, w = os.pipe()
        self.screen = subprocess.Popen(["Xvfb", "-r", "-displayfd", str(w), "-screen", "0", "1024x768x24",
                                        "-nolisten", "tcp"], pass_fds=(w,), stdout=subprocess.DEVNULL,
                                       stderr=subprocess.DEVNULL)
        os.close(w)
        with os.fdopen(r) as f:
            self.display = f":{f.readline().strip()}"
        e = {**os.environ, "DISPLAY": self.display, "WAYLAND_DISPLAY": "", "MOON_USER": str(user),
             "LIBGL_ALWAYS_SOFTWARE": "1", "__GLX_VENDOR_LIBRARY_NAME": "mesa", "LP_NUM_THREADS": "1",
             "E2150_TRACE": str(self.trace), "E2150_HOOK_LOG": str(self.directory / "hook.log"),
             "E2150_SPEED": str(speed), "MOON_GO_ON": "1", **extra}
        path = which.THIS.build / "port" / f"g++-{bits}" / "moon2510-x11-harness"
        if not path.exists():
            raise Failed(f"no {path}: tools/port.py link --bits {bits} --window x11 --harness")
        with open(self.directory / "log.txt", "wb") as log:
            self.process = subprocess.Popen(["nice", "-n", "10", *under, str(path), "--install", str(which.THIS.orig),
                                             "--size", "1024x768", "--window", "--name", f"player{index + 1}",
                                             *arguments], env=e, stdin=subprocess.DEVNULL, stdout=log, stderr=log)
        self.counter = trace.Counter(self.trace)

    def ticks(self) -> int:
        return self.counter.count()

    def check(self) -> None:
        if self.process.poll() is not None:
            last = (self.directory / "log.txt").read_text(errors="replace").strip().splitlines()[-3:]
            raise Failed(f"program {self.index} ended ({self.process.returncode}, {self.directory}/log.txt): "
                         + " / ".join(last))

    def picture(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["import", "-window", "root", str(path)], env={**os.environ, "DISPLAY": self.display},
                       check=False)

    def stop(self) -> None:
        for process in (self.process, self.screen):
            if process.poll() is None:
                process.send_signal(signal.SIGTERM)
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    process.kill()


def world_differs(a: trace.Tick, b: trace.Tick) -> list[str]:
    return [w for w in trace.differ(a, b) if not w.startswith(("hash", "random1"))]


def compare(paths: list[Path], ticks: int) -> int:
    """The traces with the first's: 0 if all are the same over the ticks asked for."""
    first = {t.world: t for t in trace.load(paths[0])}
    bad = 0
    for path in paths[1:]:
        both = 0
        what: list[str] = []
        for tick in trace.load(path):
            if tick.world not in first:
                continue
            what = world_differs(first[tick.world], tick)
            if what:
                print(f"netplay: {paths[0].name} and {path.name} differ at tick {tick.world}: {'; '.join(what)}")
                break
            both += 1
        if not what:
            print(f"netplay: {paths[0].name} and {path.name}: {both} ticks the same")
        bad |= bool(what) or both < ticks
    return bad


def wait(programs: list[Program], what: str, ready: Callable[[], object], limit: float) -> None:
    deadline = time.monotonic() + limit
    while not ready():
        for program in programs:
            program.check()
        if time.monotonic() > deadline:
            raise Failed(f"{what}: not in {limit:.0f} seconds")
        time.sleep(0.2)


def play(args: argparse.Namespace) -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    bits = [int(b) for b in args.bits.split(",")]
    bits += bits[-1:] * (args.players - len(bits))
    programs: list[Program] = []
    with tempfile.TemporaryDirectory(prefix="netplay") as directory:
        how = args.seed, args.loss, args.delay, args.jitter
        hub = OwnHub(which.THIS.build / "run-net0" / "log.txt", *how) if args.hub else Hub(f"{directory}/hub", *how)
        try:
            which_one, _, command = args.under.partition(":")
            under = {int(which_one): shlex.split(command)} if command else {}
            extra = {"MOON_NET_START": str(args.players)}
            if args.map is not None:
                extra["MOON_NET_MAP"] = str(args.map)
            if args.boxes:
                extra["MOON_NET_BOXES"] = args.boxes
            own = [{"MOON_NET_ORDERS": str(args.seed * 100 + i + 1)} if args.orders else {}
                   for i in range(args.players)]
            if args.cheat is not None:
                own[args.cheat]["MOON_NET_CHEAT"] = "1"
            extra.update(own[0])
            programs.append(Program(0, bits[0], args.speed, ["--host", hub.listens], extra, under.get(0, [])))
            wait(programs, "the host at the hub", hub.invite, 60)
            for i in range(1, args.players):
                programs.append(Program(i, bits[i], args.speed, ["--join", hub.invite()], own[i],
                                        under.get(i, [])))
            wait(programs, "all at the hub", lambda: hub.everybody(args.players), 60)

            def begun() -> bool:
                if not hub.everybody(args.players):
                    raise Failed("a program left before the game")
                return all(p.ticks() for p in programs)

            wait(programs, "the game", begun, 180)
            print(f"netplay: {args.players} programs play")
            last, since = [0], time.monotonic()
            while min(now := [p.ticks() for p in programs]) < args.ticks:
                for program in programs:
                    program.check()
                if now != last:
                    last, since = now, time.monotonic()
                elif time.monotonic() - since > STALLED:
                    raise Failed(f"no tick for {STALLED} seconds, after {now}")
                time.sleep(0.5)
            failed = 0
        except (Failed, KeyboardInterrupt) as e:
            print(f"netplay: {e}")
            failed = 1
            time.sleep(2)               # what the programs still say of it
        finally:
            for program in programs:
                if args.shot:
                    program.picture(Path(args.shot) / f"net{program.index}.png")
            for program in programs:
                program.stop()
            if any(hub.counts.values()):
                print("netplay: the hub: " + ", ".join(f"{v} {k}" for k, v in hub.counts.items()))
    traces = [p.trace for p in programs if p.trace.exists()]
    if len(traces) > 1:
        failed |= compare(traces, args.ticks)
    return failed


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--players", type=int, default=2)
    ap.add_argument("--bits", default="32")
    ap.add_argument("--ticks", type=int, default=2400)
    ap.add_argument("--speed", type=int, default=4)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--loss", type=float, default=0)
    ap.add_argument("--delay", type=float, default=0)
    ap.add_argument("--jitter", type=float, default=0)
    ap.add_argument("--map", type=int)
    ap.add_argument("--boxes")
    ap.add_argument("--orders", action="store_true")
    ap.add_argument("--cheat", type=int)
    ap.add_argument("--shot")
    ap.add_argument("--under", default="")
    ap.add_argument("--hub", action="store_true")
    ap.add_argument("--compare", action="store_true")
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that the programs are stopped
    if args.compare:
        return compare([OUT / f"{i}.trace" for i in range(args.players)], 1)
    return play(args)


if __name__ == "__main__":
    sys.exit(main())
