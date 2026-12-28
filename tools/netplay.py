#!/usr/bin/env python3
"""A network game among native programs on this machine, their traces compared
tick for tick with each other (docs/NETPLAY.md, "Playing it here").

  netplay.py [--players N] [--ticks N] [--speed N]
             [--seed N] [--loss P] [--delay MS] [--jitter MS] [--map LINE]
             [--kind N] [--boxes ID:LINE,...] [--give-up N:TICKS] [--orders] [--cheat N] [--draw]
             [--leave N:TICKS] [--cut N:TICKS[:SECONDS]] [--hub-goes]
             [--pause N:TICKS:SECONDS] [--save TICKS [--absent N] [--other-name N] [--mends NAMES]]
             [--kinds] [--garbage N] [--program PATH] [--files N]
             [--shot DIR] [--under N:COMMAND] [--hub|--server]
             [--place NAME] [--windows N,...|all] [--shipped N,...]
                    N programs (default 2) in one skirmish: each its own process
                    on a hidden display, with its own directory
                    (build/lostsouls/run-net0/ and on). The first is the host. They
                    talk through the hub in here, by a Unix socket
                    (port/net/testlink.cpp). --loss: how many of a hundred unsure
                    messages are lost; --delay and --jitter: how long each takes,
                    and up to how much more, by which unsure ones pass each other;
                    all by --seed. --map: the map, by its line in the host's list.
                    --boxes: lines chosen in the boxes of its page
                    (port/harness/netgame.cpp). --orders: each program gives its units
                    orders by chance, which go through the turns. --cheat: program N
                    gives an order the others don't get, so the traces must differ:
                    whether this check can fail. The programs have to find it out
                    themselves as well. --draw: every frame is drawn, on the
                    graphics card. --leave: program N leaves the game after so
                    many ticks; --cut: its connection breaks then, for so many
                    seconds (over a hub of the port's), or for good. The others
                    have to go on, and stay the same, under a new host if it was
                    the first. --hub-goes: the hub goes with it, as one in the
                    host's program does: the others have to be told that the host
                    has left. A break of less than 20 seconds puts nobody out, and
                    all go on. --pause: program N pauses the game for so many
                    seconds, in which nobody's world may go on. --save: the
                    host saves the game for all after so many ticks. It's played
                    on for --ticks more, and ended; then all programs start
                    anew, go on with the save, and have to play the same ticks
                    again. --absent: program N doesn't come back, so a computer
                    plays for it, and --other-name: it comes under another
                    name. The first is compared only among those there, and
                    with --orders they give orders again.
                    --mends: the game is begun with these faults mended
                    ($MOON_MENDS), and gone on with without being asked to
                    --garbage: program N gives orders that make no
                    sense, which mustn't harm any program
                    (port/harness/garbage.cpp). --program: another build
                    (link --sanitize). --files: no game: one program sends itself
                    N files, whole and changed (port/harness/files.cpp). --kinds: instead of a game,
                    an order of each kind there can be, given by each program:
                    whether it arrives in all of them as it was given, and in the
                    same order. --shot: the screens at the end. --under: one
                    program run under a debugger, 1:'gdb -batch -x SCRIPT --args'.
                    --hub: over the port's own hub in the first program (port/net/hub),
                    for programs linked with --net hub; --loss, --delay and
                    --jitter are then of UDP's packets, of the guests' connections,
                    and the hub always goes with the first program.
                    --kind: the kind of game, by its line. --give-up: program
                    N's buildings destroy themselves after so many ticks, and it
                    gives no other orders. The game has to end, with a defeat for it
                    and a victory for the other. As a player is only defeated without
                    vehicles too, its own attack each other, and the other needs
                    --orders and armed ones for the last: --map 9 --kind 0 --boxes 0x461:0
                    --server: the same with the hub as a program of its own
                    (make hub), so that the game goes on when the host leaves.
                    --place: another name for the programs' directories (net), so
                    that two games can be played at once.
                    --shipped: these programs show the pictures and the models that come
                    with the port, the others the original's
                    --windows: these programs are the build for Windows, in Wine
                    (docs/PORT.md, "For Windows"), the others Linux'. Needs --hub or
                    --server

The traces are compared as they're written, and the game ends at the first
difference: a long one would fill a disk. What's compared is all that's
traced of the world (tools/trace.py). Not the hash, which has what a program's
own interface shows, nor the second random state, which is for the marks and
looks of a program's own. An order that's refused, which no program of these
should give, fails too, but with --garbage.

The program is tools/port.py link --harness. It needs Xvfb, but on a Mac. Nothing is drawn
(port/render/nothing.cpp) but with --draw and --shot, which need gamescope and
a graphics card.
"""
from __future__ import annotations

import argparse
import hashlib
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
from collections import deque
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game as which  # noqa: E402
import heavy  # noqa: E402
import mac  # noqa: E402
import port  # noqa: E402
import port_replay  # noqa: E402
import trace  # noqa: E402
import windows  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = which.BUILD / "port" / "net"
KEPT = 100                      # a program's last ticks, kept if they differ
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
        self.left: list[int] = []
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

    def ready(self) -> bool:
        return bool(self.host)

    def invite(self, number: int) -> str:
        """What the others join with."""
        return f"test:{self.listens}"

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
        self.left.append(member.number)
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

    def end(self) -> None:
        """The hub gone in good order, as it goes with the host's program."""
        with self.changed:
            self.say("the hub ends")
            for member in list(self.members.values()):
                self.put(member, frame(EVENT, LOST, 0, 3))
                member.over = True
            self.members.clear()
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

    def __init__(self, file: Path, seed: int, loss: float, delay: float, jitter: float) -> None:
        self.file, self.random = file, random.Random(seed)
        self.loss, self.delay, self.jitter = loss / 100, delay / 1000, jitter / 1000
        self.counts = {"packets": 0, "lost": 0, "bytes": 0}
        self.seconds: dict[tuple[str, tuple[str, int]], dict[int, int]] = {}    # bytes by second
        self.left: list[int] = []       # (nor who has left)
        self.late: list[tuple[float, int, socket.socket, bytes, tuple[str, int]]] = []
        self.order = itertools.count()
        self.changed = threading.Condition()
        self.cut_off: set[int] = set()  # players whose packets go nowhere
        threading.Thread(target=self.pass_on, daemon=True).start()

    def said(self) -> str:
        """Where the hub's invite is written, as it is now."""
        return self.file.read_text(errors="replace") if self.file.exists() else ""

    def ready(self) -> bool:
        return "#" in self.said()

    def invite(self, number: int) -> str:
        """The hub's, for one player, whose packets go through a network of its own."""
        address, rest = re.findall(r"https://(\S+?)(/\S+#\S+)\n", self.said())[-1]
        host, port = address.rsplit(":", 1)
        return f"https://{self.between((host, int(port)), number)}{rest}"

    def everybody(self, players: int) -> bool:
        return True                     # (what the hub knows of them isn't seen from here)

    def end(self) -> None:
        """It went with the first program."""

    def cut(self, number: int) -> None:
        """What a player sends and gets goes nowhere from now on."""
        self.cut_off.add(number)

    def mend(self, number: int) -> None:
        """It arrives again."""
        self.cut_off.discard(number)

    def between(self, hub: tuple[str, int], number: int) -> str:
        front = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        front.bind(("127.0.0.1", 0))
        backs: dict[tuple[str, int], socket.socket] = {}

        def answers(back: socket.socket, guest: tuple[str, int]) -> None:
            while True:
                packet = back.recv(65536)
                self.count("to a guest", guest, packet)
                if number not in self.cut_off:
                    self.hold(front, packet, guest)

        def asks() -> None:
            while True:
                packet, guest = front.recvfrom(65536)
                if guest not in backs:
                    backs[guest] = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                    backs[guest].bind(("127.0.0.1", 0))
                    threading.Thread(target=answers, args=(backs[guest], guest), daemon=True).start()
                self.count("from a guest", guest, packet)
                if number not in self.cut_off:
                    self.hold(backs[guest], packet, hub)

        threading.Thread(target=asks, daemon=True).start()
        return f"127.0.0.1:{front.getsockname()[1]}"

    def count(self, way: str, guest: tuple[str, int], packet: bytes) -> None:
        with self.changed:
            seconds = self.seconds.setdefault((way, guest), {})
            now = int(time.monotonic())
            seconds[now] = seconds.get(now, 0) + len(packet)

    def rates(self) -> list[str]:
        """The bytes a second each way, of the guest with the most: on average, and in the busiest."""
        found = []
        with self.changed:
            for way in ("from a guest", "to a guest"):
                of_way = [seconds for (this, _), seconds in self.seconds.items() if this == way]
                if of_way:
                    mean = max(sum(s.values()) / len(s) for s in of_way)
                    most = max(max(s.values()) for s in of_way)
                    found.append(f"{way} {mean:.0f} bytes a second, {most} in the busiest")
        return found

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


class ServerHub(OwnHub):
    """The port's hub as a program of its own (moon2510-hub): it stays when a host leaves."""

    def __init__(self, *how: float) -> None:
        program = port.ROOT / "build" / "hub" / "moon2510-hub"
        if not program.exists():
            raise Failed(f"no {program}: make hub")
        self.process = subprocess.Popen([program, "-listen", self.listens], stdin=subprocess.DEVNULL,
                                        stdout=subprocess.PIPE, text=True)
        self.lines = ""
        threading.Thread(target=self.listen, daemon=True).start()
        super().__init__(Path(os.devnull), int(how[0]), *how[1:])

    def listen(self) -> None:
        assert self.process.stdout
        for line in self.process.stdout:
            self.lines += line

    def said(self) -> str:
        return self.lines

    def end(self) -> None:
        self.process.terminate()
        self.process.wait(10)


class Failed(Exception):
    pass


PLACE = "net"                                 # --place


def directory_of(index: int) -> Path:
    return which.BUILD / f"run-{PLACE}{index}"


PROGRAM: str | None = None                    # --program
OWN_HUB = False                               # --hub
CARD: bool = False                                 # drawn, on the graphics card (as in port_replay.py), or not at all
SIZE: str = "1024x768"                             # of the displays
ON_WINDOWS: set[int] = set()                       # --windows


def choose_windows(said: str, players: int) -> None:
    """The programs that are the build for Windows: their numbers with commas between, or all."""
    ON_WINDOWS.update(range(players) if said == "all" else map(int, filter(None, said.split(","))))


def trace_of(index: int) -> Path:
    return OUT / f"{'' if PLACE == 'net' else PLACE}{index}.trace"


class Program:
    """A native program in the game."""

    def __init__(self, index: int, speed: int, arguments: list[str], extra: dict[str, str],
                 under: list[str], draw: bool, files: dict[str, bytes] | None = None, *,
                 goes_on: bool = False, player: str = "") -> None:
        self.index = index
        self.directory = directory_of(index)
        self.trace = trace_of(index)
        user = self.directory / "out"
        if goes_on:                     # with what its player has saved, and nothing else
            for old in self.directory.iterdir():
                if old != user and old.is_file():
                    old.unlink()
            if player:                  # each player has their own saves: this one gets a copy, as by hand
                for save in list(user.glob("Players/*/2?????.sav")):
                    (user / "Players" / f"{player}{save.parent.suffix}").mkdir(exist_ok=True)
                    shutil.copyfile(save, user / "Players" / f"{player}{save.parent.suffix}" / save.name)
        else:
            shutil.rmtree(self.directory, ignore_errors=True)
            user.mkdir(parents=True)
        for name, content in (files or {}).items():     # of its player's own
            (user / name).parent.mkdir(parents=True, exist_ok=True)
            (user / name).write_bytes(content)
        self.in_wine = index in ON_WINDOWS
        place = windows.path if self.in_wine else str
        self.screen: subprocess.Popen[bytes] | None = None
        self.display = "" if CARD or mac.HERE else self.start_screen()
        e = {**os.environ, "DISPLAY": self.display, "WAYLAND_DISPLAY": "", "SDL_VIDEO_DRIVER": "dummy" if mac.HERE else "x11", "MOON_USER": place(user),
             "E2150_TRACE": place(self.trace), "E2150_HOOK_LOG": place(self.directory / "hook.log"),
             "E2150_SPEED": str(speed), "MOON_GO_ON": "1", **({} if draw else {"MOON_NET_DRAWN": "1000"}),
             "MOON_NET_INVITE": place(self.directory / "invite"), **extra}
        e |= {"MOON_VULKAN_CHECK": "1", "DISABLE_GAMESCOPE_WSI": "1"} if CARD else {"MOON_DRAW_NOTHING": "1"}
        own = "-hub" if OWN_HUB else ""
        self.wine = {**windows.environment(), **windows.own_prefix(self.directory / "wine")} if self.in_wine else {}
        e |= self.wine
        if self.in_wine and not goes_on:    # (which has no fonts of its own)
            (user / "fonts").symlink_to(windows.fonts())
        made = f"{windows.CXX}/moon2510-harness{own}.exe" if self.in_wine else f"{mac.CXX if mac.HERE else 'g++'}/moon2510-harness{own}"
        path = Path(PROGRAM) if PROGRAM and not self.in_wine else which.BUILD / "port" / made
        if not path.exists():
            raise Failed(f"no {path}: tools/port.py link --harness"
                         + (" --net hub" if OWN_HUB else "") + (" --target windows" if self.in_wine else ""))
        arguments = [place(Path(a)) if a.startswith("/") else a for a in arguments]
        command = ["nice", "-n", "10", *under, *(["wine"] if self.in_wine else []), str(path), "--install", place(which.ORIG), "--size", SIZE,
                   "--window", "--name", player or f"player{index + 1}", *arguments]
        if CARD:
            for screen in ("DISPLAY", "WAYLAND_DISPLAY"):       # it has none of ours
                e.pop(screen)
            checked = [f"{name}={value}" for name, value in windows.CHECKED.items()] if self.in_wine else []
            command = [*port_replay.on_the_card(*SIZE.split("x"), in_wine=self.in_wine), *checked, *command]
        with open(self.directory / "log.txt", "wb") as log:
            self.process = subprocess.Popen(command, env=e, stdin=subprocess.DEVNULL, stdout=log, stderr=log,
                                            start_new_session=True)
        for _ in range(100 if CARD else 0):
            if display := port_replay.display_of(self.process.pid, path):
                self.display = display
                break
            time.sleep(0.2)
        if CARD and not self.display:
            self.stop()
            raise Failed("gamescope made no display")

    def start_screen(self) -> str:
        r, w = os.pipe()
        self.screen = subprocess.Popen(["Xvfb", "-r", "-displayfd", str(w), "-screen", "0", f"{SIZE}x24",
                                        "-extension", "RANDR", "-nolisten", "tcp"], pass_fds=(w,), stdout=subprocess.DEVNULL,
                                       stderr=subprocess.DEVNULL)
        os.close(w)
        with os.fdopen(r) as f:
            return f":{f.readline().strip()}"

    def is_host(self) -> bool:
        return "part in the session is 0x4" in (self.directory / "log.txt").read_text(errors="replace")

    def check(self) -> None:
        if self.process.poll() is not None:
            last = (self.directory / "log.txt").read_text(errors="replace").strip().splitlines()[-3:]
            raise Failed(f"program {self.index} ended ({self.process.returncode}, {self.directory}/log.txt): "
                         + " / ".join(last))

    def has_left(self) -> bool:
        """Whether it has left the game, as --leave has it do."""
        log = self.directory / "hook.log"
        return log.exists() and "the game is left" in log.read_text(errors="replace")

    def picture(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        port_replay.window_picture(self.display, str(path))

    def stop(self) -> None:
        for process in (self.process, self.screen):
            if process and process.poll() is None:
                ours = process.pid if process is self.process else 0    # the session we gave it: gamescope's too
                os.killpg(ours, signal.SIGTERM) if ours else process.send_signal(signal.SIGTERM)
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    os.killpg(ours, signal.SIGKILL) if ours else process.kill()
        if self.in_wine:                # what Wine has beside the program, in this program's own directory of it
            subprocess.run(["wineserver", "-k"], env={**os.environ, **self.wine}, check=False)


class Comparison:
    """The programs' traces, read as they're written and compared tick for tick."""

    def __init__(self, paths: list[Path], before: dict[int, bytes] | None = None) -> None:
        self.paths = paths
        self.before = before                    # what each tick was in the game that went on
        self.sums: dict[int, bytes] = {}
        self.changed = threading.Condition()
        self.waiting: dict[int, dict[int, tuple[trace.Tick, bytes]]] = {}   # by tick and program
        self.reading = set(range(len(paths)))
        self.left: set[int] = set()
        self.had = [0] * len(paths)             # ticks come,
        self.last = [0] * len(paths)            # and the last one's number
        self.kept: list[deque[bytes]] = [deque(maxlen=KEPT) for _ in paths]
        self.header = b""
        self.over = False                       # nothing more is compared
        self.same = 0                           # ticks that all have, and are the same
        self.only_hash = 0                      # of them those where a program's own differs
        self.difference = ""
        self.happened: list[str] = []
        self.objects: tuple[int, int] = (0, 0)  # when it was last looked at: how many, their hit points
        self.hurt = self.gone = 0
        for index, path in enumerate(paths):
            path.unlink(missing_ok=True)
            os.mkfifo(path)
            threading.Thread(target=self.read, args=(index, path), daemon=True).start()

    def read(self, index: int, path: Path) -> None:
        with open(path, "rb") as f:
            header = f.read(trace.HEADER.size)
            if len(header) == trace.HEADER.size:
                trace.check_header(header, path)
                self.header = header
                psize, osize = trace.HEADER.unpack(header)[3:]
                while len(head := f.read(trace.RECORD.size)) == trace.RECORD.size:
                    fields = trace.RECORD.unpack(head)
                    size = fields[6] * psize + fields[7] * osize
                    if len(body := f.read(size)) != size:
                        break
                    self.take(index, trace.Tick(*fields, body), head + body)
        with self.changed:
            self.reading.discard(index)
            for world in list(self.waiting):
                self.look(world)

    def without(self, index: int) -> None:
        """A program that has left isn't waited for, and what it does isn't looked at."""
        with self.changed:
            self.reading.discard(index)
            self.left.add(index)
            for world in sorted(self.waiting):
                self.waiting[world].pop(index, None)
                self.look(world)

    def finish(self) -> None:
        """Before the first program is stopped. The others go on while it ends: for them it
        has left, by a turn that it was past itself, and its last ticks aren't theirs."""
        with self.changed:
            self.over = True

    def take(self, index: int, tick: trace.Tick, raw: bytes) -> None:
        with self.changed:
            if self.over or self.difference or index in self.left:
                return
            if self.had[index] and tick.world != self.last[index] + 1:
                self.difference = f"program {index} goes from tick {self.last[index]} to {tick.world}"
            self.had[index] += 1
            self.last[index] = tick.world
            self.kept[index].append(raw)
            self.waiting.setdefault(tick.world, {})[index] = tick, raw
            self.look(tick.world)

    def look(self, world: int) -> None:
        """A tick compared, once all have it that are still there."""
        ticks = self.waiting[world]
        if self.difference or not self.reading <= ticks.keys():
            return
        del self.waiting[world]
        if len(ticks) < 2:
            return
        (first, (a, _)), *others = sorted(ticks.items())
        for index, (b, _) in others:
            if a._replace(random1=0, object_hash=0) != b._replace(random1=0, object_hash=0):
                what = [w for w in trace.differ(a, b) if not w.startswith("random1")]
                self.difference = f"programs {first} and {index} differ at tick {world}: {'; '.join(what)}"
                self.keep()
                return
            self.only_hash += a.object_hash != b.object_hash
        self.same += 1
        self.sums[world] = hashlib.sha1(repr(a._replace(random1=0, object_hash=0)[:-1]).encode() + a.body).digest()
        if self.before and self.before.get(world, self.sums[world]) != self.sums[world]:
            self.difference = f"tick {world} isn't as it was in the game that went on"
            self.keep()
            return
        self.watch(a)

    def watch(self, tick: trace.Tick) -> None:
        """What happens in the game, so that one where nothing does is seen."""
        if self.same % 20 == 1:
            count, points = tick.n_objects, sum(o.hp for o in tick.objects)
            self.hurt += max(0, self.objects[1] - points)
            self.gone += max(0, self.objects[0] - count)
            self.objects = count, points
        if self.same % 2000 == 1:
            print(f"netplay: tick {tick.world}: {tick.n_objects} objects, {self.gone} gone, {self.hurt} hit points"
                  f" lost, money {[p.money for p in tick.players]}", flush=True)

    def keep(self) -> None:
        for path, raw in zip(self.paths, self.kept, strict=True):
            path.with_suffix(".last").write_bytes(self.header + b"".join(raw))
        print(f"netplay: the last ticks of each: {OUT}/N.last, for tools/trace.py diff", flush=True)

    def tell(self, ticks: int) -> int:
        with self.changed:
            if self.difference:
                print(f"netplay: {self.difference}")
            print(f"netplay: {self.same} ticks the same in all the programs that were there, {self.gone} objects gone,"
                  f" {self.hurt} hit points lost; the hash alone differs in {self.only_hash}")
            return int(bool(self.difference) or self.same < ticks)


def wait(programs: list[Program], what: str, ready: Callable[[], object], limit: float) -> None:
    deadline = time.monotonic() + limit
    while not ready():
        for program in programs:
            program.check()
        if time.monotonic() > deadline:
            raise Failed(f"{what}: not in {limit:.0f} seconds")
        time.sleep(0.2)


def a_break(hub: Hub | OwnHub | ServerHub, programs: list[Program], traces: Comparison, who: int, at: int, seconds: int) -> None:
    """A player's connection gone for a time that nobody is put out for."""
    if not isinstance(hub, OwnHub):
        raise Failed("a break that ends needs --hub or --server")
    wait(programs, f"tick {at}", lambda: traces.same >= at, 300)
    hub.cut(who + 1)
    time.sleep(seconds)
    had = min(traces.had)
    hub.mend(who + 1)
    mended = time.monotonic()
    wait(programs, "the game after the break", lambda: traces.same > had + 100, 60)
    print(f"netplay: program {who} was cut off for {seconds} seconds at tick {had}; all go on, "
          f"100 ticks more {time.monotonic() - mended:.0f} seconds after")


def a_pause(programs: list[Program], traces: Comparison, who: int, at: int, seconds: int) -> None:
    """The game paused by one, and let go on (port/harness/netgame.cpp says both)."""
    def said(words: str) -> list[str]:
        return [found[0] if (found := re.findall(words + r" at tick (\d+)", (p.directory / "hook.log").read_text(
            errors="replace"))) else "" for p in programs]
    wait(programs, "the pause", lambda: all(said("paused")), 300)
    time.sleep(1)                       # (a turn that was on its way)
    had = list(traces.had)
    time.sleep(max(0, seconds - 3))
    if traces.had != had:
        raise Failed(f"a world went on in the pause: from {had} to {traces.had}")
    wait(programs, "the pause's end", lambda: all(said("on again")), 60)
    print(f"netplay: program {who} paused the game for {seconds} seconds, at the ticks {', '.join(said('paused'))}; "
          f"on again at {', '.join(said('on again'))}")


def told_of_the_host(programs: list[Program]) -> int:
    """Whether each says that the host has left."""
    def told() -> bool:
        return all("The host has left" in (p.directory / "log.txt").read_text(errors="replace") for p in programs)
    wait(programs, "the others told that the host has left", told, 30)
    print("netplay: all the others were told that the host has left")
    return 0


def told_of_the_worlds(programs: list[Program]) -> None:
    """The two whose worlds aren't the same find out by their sums (port/runtime/worldsum.cpp)."""
    began = time.monotonic()

    def told() -> bool:
        texts = [(p.directory / "log.txt").read_text(errors="replace") for p in programs]
        return "world isn't this one" in texts[0] and any("world isn't this one" in text for text in texts[1:])
    wait(programs, "the programs find out that their worlds aren't the same", told, 60)
    print(f"netplay: the programs have found out themselves, {time.monotonic() - began:.1f} seconds later")
    time.sleep(2)                       # the line for the players comes by the turns


def kinds_arrive(programs: list[Program]) -> int:
    """Whether each program has got each order and design of every program's as given."""
    def lines(program: Program) -> list[str]:
        file = program.directory / "kinds"
        return file.read_text().splitlines() if file.exists() else []

    def of(program: Program, what: str) -> list[str]:
        return [line.removeprefix(what + " ") for line in lines(program) if line.startswith(what)]

    wait(programs, "an order of each kind given", lambda: all("all given" in lines(p) for p in programs), 600)
    given = {line.split()[0]: of(p, "given") for p in programs for line in of(p, "given")[:1]}
    wait(programs, "what was given last arrives", lambda: all(
        len(of(p, "arrived")) >= sum(map(len, given.values())) for p in programs), 30)
    wrong = 0
    for program in programs:
        arrived = of(program, "arrived")
        for player, wanted in given.items():
            got = [line for line in arrived if line.split()[0] == player]
            different = [(a, b) for a, b in itertools.zip_longest(wanted, got) if a != b]
            wrong += len(different)
            for a, b in different[:3]:
                print(f"netplay: program {program.index}: given   {a}\n                    arrived {b}")
    orders = {line.split()[2] for wanted in given.values() for line in wanted if line.split()[1] == "order"}
    designs = sum(line.split()[1] == "design" for wanted in given.values() for line in wanted)
    print(f"netplay: {sum(map(len, given.values()))} orders of {len(orders)} kinds and {designs} designs among them,"
          f" in {len(programs)} programs: {wrong} arrived otherwise than given")
    return int(bool(wrong) or not given or not designs)


def saved_at(index: int) -> int:
    """The tick at which a program has saved the game, or 0."""
    log = directory_of(index) / "log.txt"
    said = re.findall(r"the network game was saved at tick (\d+), in (\d+) ms", log.read_text(errors="replace"))
    return int(said[-1][0]) if said else 0


def save_and_go_on(args: argparse.Namespace) -> int:
    """A game that's saved and played on, then the same ticks again from the save."""
    ticks = args.ticks
    args.ticks = args.save + ticks
    first: dict[int, bytes] = {}
    if play(args, sums=first):
        return 1
    at = [saved_at(i) for i in range(args.players)]
    print(f"netplay: saved at the ticks {at}")
    if not at[0] or len(set(at)) != 1:
        print("netplay: not all have saved the game at the same tick")
        return 1
    args.ticks = ticks - 40
    who = [i for i in range(args.players) if i != args.absent]
    before = None if args.absent is not None else {tick: value for tick, value in first.items() if tick > at[0]}
    second: dict[int, bytes] = {}
    failed = play(args, sums=second, before=before, who=who)
    if args.mends and not all("mended that it was begun with" in (directory_of(i) / "log.txt").read_text(errors="replace") for i in who):
        print("netplay: not all go on with the faults mended that the game was begun with")
        failed = 1
    print(f"netplay: gone on with from tick {min(second, default=0)}: "
          + (f"{len(second.keys() & before.keys())} ticks beside those of the game that went on" if before else "a computer for one"))
    return failed or int(not second or min(second) != at[0] + 1)


def play(args: argparse.Namespace, sums: dict[int, bytes] | None = None, before: dict[int, bytes] | None = None,
         who: list[int] | None = None) -> int:
    """who: those who come back to a game that was saved, of its players."""
    global CARD
    goes_on = who is not None
    who = who or list(range(args.players))
    CARD = bool(args.draw or args.shot)
    OUT.mkdir(parents=True, exist_ok=True)
    programs: list[Program] = []
    wanted = args.ticks
    with tempfile.TemporaryDirectory(prefix="netplay") as directory:
        traces = Comparison([trace_of(i) for i in who], before)
        how = args.seed, args.loss, args.delay, args.jitter
        hub = (ServerHub(*how) if args.server else OwnHub(directory_of(0) / "invite", *how) if args.hub
               else Hub(f"{directory}/hub", *how))
        try:
            which_one, _, command = args.under.partition(":")
            under = {int(which_one): shlex.split(command)} if command else {}
            extra = {"MOON_NET_START": str(len(who))}
            if args.map is not None:
                extra["MOON_NET_MAP"] = str(args.map)
            if args.kind is not None:
                extra["MOON_NET_KIND"] = str(args.kind)
            if args.boxes:
                extra["MOON_NET_BOXES"] = args.boxes
            own = [{"MOON_NET_ORDERS": str(args.seed * 100 + i + 1)} if args.orders else {}
                   for i in range(args.players)]
            if args.kinds:
                for i, of_program in enumerate(own):
                    of_program |= {"MOON_NET_ORDERS": str(args.seed * 100 + i + 1),
                                   "MOON_NET_KINDS": str(directory_of(i) / "kinds")}
            if args.garbage is not None:
                own[args.garbage]["MOON_NET_GARBAGE"] = str(args.seed)
            if args.cheat is not None:
                own[args.cheat]["MOON_NET_CHEAT"] = "1"
            for one in args.shipped.split(",") if args.shipped else []:
                own[int(one)]["MOON_SHIPPED"] = "1"
            if args.leave:
                own[int(args.leave.split(":")[0])]["MOON_NET_LEAVE"] = args.leave.split(":")[1]
            if args.pause:
                own[int(args.pause.split(":")[0])]["MOON_NET_PAUSE"] = args.pause.split(":", 1)[1]
            if args.mends and not goes_on:
                extra["MOON_MENDS"] = args.mends
                own = [{**of_program, "MOON_MENDS": args.mends} for of_program in own]
            if goes_on:
                extra["MOON_NET_GO_ON"] = "1"
                own = own if args.absent is not None else [{} for _ in own]
            elif args.save is not None:
                for of_program in own:
                    of_program["MOON_NET_SAVE"] = str(args.save)
            if args.give_up:
                loser = own[int(args.give_up.split(":")[0])]
                loser["MOON_NET_GIVE_UP"] = args.give_up.split(":")[1]
                loser.pop("MOON_NET_ORDERS", None)
            extra.update(own[0])
            if isinstance(hub, ServerHub):
                # Who joins first is the host
                wait(programs, "the hub", hub.ready, 20)
                programs.append(Program(0, args.speed, ["--join", hub.invite(1)], extra,
                                        under.get(0, []), args.draw))
                wait(programs, "the host at the hub", programs[0].is_host, 60)
            else:
                programs.append(Program(0, args.speed, ["--host", hub.listens], extra,
                                        under.get(0, []), args.draw, goes_on=goes_on))
                wait(programs, "the host at the hub", hub.ready, 60)
            for i in who[1:]:
                programs.append(Program(i, args.speed, ["--join", hub.invite(i + 1)], own[i],
                                        under.get(i, []), args.draw, goes_on=goes_on,
                                        player="another" if goes_on and i == args.other_name else ""))
            wait(programs, "all at the hub", lambda: hub.everybody(len(who)), 60)

            def begun() -> bool:
                if not hub.everybody(len(who)):
                    raise Failed("a program left before the game")
                return all(traces.had)

            wait(programs, "the game", begun, 180)
            print(f"netplay: {len(who)} programs play")
            if args.kinds:
                failed = kinds_arrive(programs)
                wanted = 0
                return failed | traces.tell(wanted)
            last, since = [0], time.monotonic()
            leaves, leaves_at, *breaks = (int(n) for n in (args.leave or args.cut or "-1:0").split(":"))
            if breaks:
                a_break(hub, programs, traces, leaves, leaves_at, breaks[0])
                leaves = -1
            if args.pause:
                a_pause(programs, traces, *(int(n) for n in args.pause.split(":")))
            while traces.same < wanted and not traces.difference:
                for program in programs:
                    program.check()
                cut = args.cut is not None and leaves >= 0 and leaves not in traces.left and traces.same >= leaves_at
                if cut:
                    # From here on both sides decide turns of their own
                    hub.cut(leaves + 1)
                gone = cut or leaves >= 0 and (leaves + 1 in hub.left or programs[leaves].has_left())
                if gone and leaves not in traces.left:
                    traces.without(leaves)
                    print(f"netplay: program {leaves} has left after {traces.same} ticks", flush=True)
                    if args.hub_goes or (args.hub and not args.server and leaves == 0):
                        hub.end()
                        return told_of_the_host(programs[1:]) | traces.tell(leaves_at)
                    if cut:
                        wait(programs, "the one cut off is told", lambda: "Connection lost." in (
                            programs[leaves].directory / "log.txt").read_text(errors="replace"), 60)
                        print(f"netplay: program {leaves} was told that its connection is lost")
                    if len(programs) - 1 < 2:
                        goes_on = traces.had[1 - leaves] + args.ticks - leaves_at
                        wait(programs[1 - leaves:2 - leaves], "the game goes on alone",
                             lambda: traces.had[1 - leaves] >= goes_on, 300)
                        print(f"netplay: program {1 - leaves} goes on alone: {traces.had[1 - leaves]} ticks")
                        wanted = 0
                elif len(hub.left) > (leaves >= 0):
                    raise Failed(f"player {hub.left[-1]} is gone, which nobody asked for")
                if traces.had != last:
                    last, since = list(traces.had), time.monotonic()
                elif time.monotonic() - since > STALLED:
                    raise Failed(f"no tick for {STALLED} seconds, after {last}")
                time.sleep(0.5)
            failed = 0
            if args.cheat is not None and traces.difference:
                told_of_the_worlds(programs)
            if leaves >= 0 and leaves not in traces.left:
                raise Failed(f"program {leaves} hasn't left")
        except (Failed, KeyboardInterrupt) as e:
            print(f"netplay: {e}")
            failed = 1
            time.sleep(2)               # what the programs still say of it
        finally:
            traces.finish()
            for program in programs:
                if args.shot:
                    program.picture(Path(args.shot) / f"net{program.index}.png")
            for program in programs:
                program.stop()
            if isinstance(hub, ServerHub):
                hub.end()
            if any(hub.counts.values()):
                print("netplay: the hub: " + ", ".join(f"{v} {k}" for k, v in hub.counts.items()))
            if isinstance(hub, OwnHub):
                for line in hub.rates():
                    print(f"netplay: {line}")
    if sums is not None:
        sums.update(traces.sums)
    effects(args)
    return failed | ended(args) | refused(args) | traces.tell(wanted)


def effects(args: argparse.Namespace) -> None:
    """What the programs last said of whether orders change something (--orders)."""
    given: dict[int, list[int]] = {}
    if not args.orders:
        return
    for i in range(args.players):
        last: dict[int, tuple[int, int, int]] = {}
        log = directory_of(i) / "hook.log"
        for kind, *counts in re.findall(r"effect of (\S+): (\d+) looked at, (\d+) changed, (\d+) taken up",
                                        log.read_text(errors="replace")):
            last[int(kind, 16)] = int(counts[0]), int(counts[1]), int(counts[2])
        for number, those in last.items():
            total = given.setdefault(number, [0, 0, 0])
            for at, count in enumerate(those):
                total[at] += count
        made = len(re.findall("has come out of a factory", log.read_text(errors="replace")))
        print(f"netplay: program {i}: {made} units have come out of its factories")
    if given:
        looked, changed, _ = given.pop(1, [0, 0, 0])
        print(f"netplay: something changed within 100 ticks at {changed} of {looked} units taken by chance, and at those ordered: "
              + ", ".join(f"{kind:#x} {changed} of {looked}, taken up {taken}" for kind, (looked, changed, taken) in sorted(given.items())))


def ended(args: argparse.Namespace) -> int:
    """Whether the game that was given up has ended for each as it should."""
    if not args.give_up:
        return 0
    loser, failed = int(args.give_up.split(":")[0]), 0
    for i in range(args.players):
        log = (directory_of(i) / "hook.log").read_text(errors="replace")
        said = re.findall(r"tick (\d+): the game ends for this player: (\w+)", log)
        print(f"netplay: program {i}: " + (f"{said[0][1]} at tick {said[0][0]}" if said else "the game hasn't ended"))
        failed |= not said or said[0][1] != ("defeat" if i == loser else "victory")
    return int(failed)


def refused(args: argparse.Namespace) -> int:
    """Whether a program refused what another one sent: what should have an effect has none then."""
    lines = [f"program {i}: {line}" for i in range(args.players)
             for line in (directory_of(i) / "log.txt").read_text(errors="replace").splitlines()
             if "refused:" in line]
    for line in lines[:10]:
        print(f"netplay: {line}")
    if lines:
        print(f"netplay: {len(lines)} messages refused")
    if args.garbage is None:
        return int(bool(lines))
    # Those that have ended a program once are given first (port/harness/garbage.cpp)
    known = [line for line in (directory_of(args.garbage) / "hook.log").read_text(errors="replace").splitlines()
             if line.startswith("known bad order")]
    through = [line for line in known if "LET THROUGH" in line]
    print(f"netplay: {len(known)} orders known to be bad, {len(through)} let through")
    print("\n".join(through))
    return int(bool(through) or not known)


def files(args: argparse.Namespace) -> int:
    """The files' test, in one program."""
    OUT.mkdir(parents=True, exist_ok=True)
    program = Program(0, 1, [], {"MOON_TEST_FILES": str(args.files)}, [], True)
    try:
        ended = program.process.wait(600)
    finally:
        program.stop()
    print("\n".join(line for line in (program.directory / "log.txt").read_text(errors="replace").splitlines()
                    if not line.startswith("moon2510: ")))
    return ended


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--players", type=int, default=2)
    ap.add_argument("--ticks", type=int, default=2400)
    ap.add_argument("--speed", type=int, default=4)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--loss", type=float, default=0)
    ap.add_argument("--delay", type=float, default=0)
    ap.add_argument("--jitter", type=float, default=0)
    ap.add_argument("--map", type=int)
    ap.add_argument("--kind", type=int)
    ap.add_argument("--give-up")
    ap.add_argument("--boxes")
    ap.add_argument("--orders", action="store_true")
    ap.add_argument("--cheat", type=int)
    ap.add_argument("--leave")
    ap.add_argument("--cut")
    ap.add_argument("--pause")
    ap.add_argument("--save", type=int)
    ap.add_argument("--absent", type=int)
    ap.add_argument("--other-name", type=int)
    ap.add_argument("--mends")
    ap.add_argument("--hub-goes", action="store_true")
    ap.add_argument("--kinds", action="store_true")
    ap.add_argument("--draw", action="store_true")
    ap.add_argument("--garbage", type=int)
    ap.add_argument("--program")
    ap.add_argument("--files", type=int)
    ap.add_argument("--shot")
    ap.add_argument("--under", default="")
    ap.add_argument("--place", default="net")
    ap.add_argument("--windows", default="")
    ap.add_argument("--shipped", default="")
    ap.add_argument("--server", action="store_true")
    ap.add_argument("--hub", action="store_true")
    args = ap.parse_args()
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that the programs are stopped
    global PROGRAM, PLACE, OWN_HUB
    args.hub |= args.server
    OWN_HUB = args.hub
    PLACE = args.place
    PROGRAM = args.program
    choose_windows(args.windows, args.players)
    if ON_WINDOWS and not args.hub:
        ap.error("--windows needs --hub or --server: the tests' own socket is Linux'")
    heavy.take(f"network game of {args.players}", args.players * heavy.GAME)
    if args.files is not None:
        return files(args)
    if args.save is not None:
        return save_and_go_on(args)
    return play(args)


if __name__ == "__main__":
    sys.exit(main())
