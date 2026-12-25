"""The menu's pages for playing over a network, used as players use them.

  net_pages.py [--bits 32|64,...] [--place NAME] [--shots DIR] [--size WxH]

Two native programs (programs linked with --net hub: `tools/port.py link --bits N
--window x11 --harness --net hub`), each on a hidden display of its own, without
sound. The controls are clicked with the display's mouse and names typed with its
keys; what a page says is asked of the harness (port/harness/pages.cpp). The hub
listens on 127.0.0.1 only. One program hosts, the other tries what a guest can do
wrong, and joins:

- no invite at all, a text that's none, one of a hub that isn't there, one with
  another certificate, one with a key that isn't this session's
- the real one, copied by the host's button, pasted and sent off by the keyboard, with
  blanks around it
- after the host has put the guest out: the host's page has another invite, the
  old one is refused, the new one lets the guest in again
- the host leaves, after a question whether to, as somebody has joined: the guest is told that it has, and both can begin again

--shots: a picture of each page. No invite is ever printed.
"""
from __future__ import annotations

import argparse
import os
import re
import select
import subprocess
import sys
import time
from collections.abc import Callable
from pathlib import Path

import netplay

PLAYERS, SESSIONS, SESSIONS_AGAIN, HOSTS, GUESTS = "0x81", "0x84", "0x85", "0x86", "0x87"
NAME, ENTER = 0x4d9, 0x84                       # on the players' page: a new name, and on
REACHABLE, REACH_SAID, HOST, INVITE, PASTE, JOIN, SAID = range(0x5f0, 0x5f7)
HOSTS_INVITE, COPY, HOSTS_REACH = range(0x5f8, 0x5fb)
YES, NO = 6, 7                                  # a question's buttons
WAIT = 60


class Bad(Exception):
    pass


class Menu:
    """A program whose menu is used."""

    def __init__(self, index: int, bits: int, shots: Path | None) -> None:
        directory = netplay.directory_of(index)
        pipe = directory.with_name(directory.name + ".pages")
        self.name, self.shots, self.speed = ("host", "guest")[index], shots, 0.0
        for path in (pipe, Path(f"{pipe}.said")):
            path.unlink(missing_ok=True)
            path.parent.mkdir(parents=True, exist_ok=True)
            os.mkfifo(path, 0o600)
        self.asks = os.open(pipe, os.O_RDWR)
        self.says = os.open(f"{pipe}.said", os.O_RDWR | os.O_NONBLOCK)
        self.program = netplay.Program(index, bits, 1, [], {"MOON_PAGES": str(pipe)}, [], True)

    def ask(self, what: str) -> str:
        os.write(self.asks, what.encode() + b"\n")
        said, end = b"", time.monotonic() + WAIT
        while not said.endswith(b"\n"):
            self.program.check()
            if select.select([self.says], [], [], 1)[0]:
                said += os.read(self.says, 4096)
            elif time.monotonic() > end:
                raise Bad(f"the {self.name} doesn't answer: {what.split()[0]}")
        return said.decode(errors="replace").rstrip("\n")

    def wait(self, what: str, there: Callable[[], bool], seconds: int = WAIT) -> None:
        end = time.monotonic() + seconds
        while not there():
            if time.monotonic() > end:
                self.shot("stuck")
                raise Bad(f"the {self.name} waits for {what}: page {self.ask('page')}, it says {self.ask(f'text {SAID}')!r}")
            time.sleep(0.2)

    def page(self, number: str) -> None:
        self.wait(f"page {number}", lambda: self.ask("page") == number)

    def input(self, *arguments: str) -> None:
        subprocess.run(["xdotool", *arguments], env={**os.environ, "DISPLAY": self.program.display}, check=True)

    def pointer(self) -> list[int]:
        return [int(n) for n in self.ask("mouse").split()]

    def move(self, x: int, y: int) -> list[int]:
        """The mouse moved, and where the game's own pointer is some frames later."""
        before = self.pointer()
        self.input("mousemove_relative", "--", str(x), str(y))
        for _ in range(40):
            time.sleep(0.05)
            if (there := self.pointer()) != before:
                time.sleep(0.05)
                return self.pointer()
        return there

    def click(self, control: int, where: str = "place") -> None:
        if not self.speed:
            # The pointer goes further than the mouse, by how large the screen is
            before = self.pointer()
            self.speed = max(0.5, abs(self.move(-20, 0)[0] - before[0]) / 20)
        place, before = "", None
        while place != before:          # (pages slide in)
            place, before = self.ask(f"{where} {control}"), place
            time.sleep(0.5)
        if place == "-":
            self.shot("stuck")
            raise Bad(f"the {self.name}'s page has no {control:#x} that shows")
        for _ in range(20):
            wanted, there = [int(n) for n in place.split()], self.pointer()
            by = [max(-300, min(300, int((w - t) / self.speed))) for w, t in zip(wanted, there, strict=True)]
            if by == [0, 0]:
                break
            self.move(*by)
        else:
            raise Bad(f"the {self.name}'s pointer doesn't get to {control:#x}")
        self.input("mousedown", "1")
        time.sleep(0.1)                 # (it's no click to the game after 200 ms)
        self.input("mouseup", "1")
        time.sleep(0.3)

    def paste(self, text: str) -> None:
        self.ask("copy " + text.strip("\n"))
        self.click(PASTE)

    def shot(self, name: str) -> None:
        if self.shots:
            self.program.picture(self.shots / f"{self.name}-{name}.png")

    def enter(self) -> None:
        """From the menu's start to the page for sessions, as a new player."""
        self.wait("the menu", lambda: self.ask("page") != "-", 120)
        self.click(0x81)
        self.page(PLAYERS)
        self.click(NAME)
        self.input("type", "--delay", "80", self.name.capitalize())
        self.click(ENTER)
        self.page(SESSIONS)
        time.sleep(3)                   # (it slides in)

    def says_of(self, invite: str, expected: str) -> None:
        self.paste(invite)
        self.click(JOIN)
        self.wait(f"{expected!r}", lambda: expected in self.ask(f"text {SAID}"))
        print(f"net_pages: the guest is told: {self.ask(f'text {SAID}')}", flush=True)


    def told_on_the_way_back(self, expected: str) -> None:
        self.wait(f"{expected!r}", lambda: self.ask("page") == SESSIONS_AGAIN
                  and expected in self.ask(f"text {SAID}"))
        print(f"net_pages: the {self.name} is told: {self.ask(f'text {SAID}')}", flush=True)


def other(invite: str, part: str) -> str:
    """An invite with its hash or its key changed in one character."""
    start, _, rest = invite.partition("#")
    digest, _, key = rest.partition(".")

    def changed(text: str) -> str:
        return ("B" if text[0] != "B" else "C") + text[1:]

    return start + "#" + (changed(digest) if part == "hash" else digest) + "." + (changed(key) if part == "key" else key)


def play(host: Menu, guest: Menu) -> None:
    host.enter()
    host.shot("sessions")
    if "Only programs on this computer" not in host.ask(f"text {REACH_SAID}"):
        raise Bad("the page doesn't begin with this computer only")
    host.click(REACHABLE)
    if "over the network" not in (said := host.ask(f"text {REACH_SAID}")) or "UDP port 2510" not in said:
        raise Bad("the page doesn't say that others can reach it")
    host.shot("reachable")
    # Such a session's page; the harness has it on 127.0.0.1 all the same
    host.click(HOST)
    host.page(HOSTS)
    host.wait("who can join", lambda: "UDP port 2510" in host.ask(f"text {HOSTS_REACH}"))
    if not host.ask(f"text {HOSTS_INVITE}").startswith("https://127.0.0.1:"):
        raise Bad("a test's session is at another address than 127.0.0.1")
    time.sleep(3)
    host.shot("reachable-session")
    host.input("key", "Escape")         # nobody has joined: no question
    host.page(SESSIONS_AGAIN)
    host.click(REACHABLE)
    if "Only programs on this computer" not in host.ask(f"text {REACH_SAID}"):
        raise Bad("the choice can't be taken back")
    host.click(HOST)
    host.page(HOSTS)
    host.wait("its invite", lambda: "#" in host.ask(f"text {HOSTS_INVITE}"))
    host.click(COPY)
    host.wait("a word that it's copied", lambda: host.ask(f"text {HOSTS_REACH}") == "Copied.", 2)
    host.shot("copied")
    invite = host.ask("clipboard")
    if invite != host.ask(f"text {HOSTS_INVITE}") or not invite.startswith("https://127.0.0.1:"):
        raise Bad("what's copied isn't the invite of a hub on 127.0.0.1")
    host.wait("who can join again", lambda: "Only programs on this computer" in host.ask(f"text {HOSTS_REACH}"), 10)
    host.shot("session")
    print("net_pages: the host has a session and its invite in the clipboard", flush=True)

    guest.enter()
    guest.input("key", "Escape")
    guest.page(PLAYERS)
    guest.click(ENTER)
    guest.page(SESSIONS)
    guest.click(JOIN)
    guest.wait("a word on an empty invite", lambda: "Paste the invite" in guest.ask(f"text {SAID}"))
    guest.says_of("hello", "no invite")
    guest.says_of(other(invite, "hash"), "a game that's over")
    guest.says_of(other(invite, "key"), "no good any more")
    guest.paste(re.sub(r":\d+/", ":9/", invite))
    if guest.ask(f"text {SAID}") not in ("", "-"):
        raise Bad("what was said of the last invite still stands beside another one")
    guest.click(JOIN)
    guest.wait("a word that it connects", lambda: "Connecting" in guest.ask(f"text {SAID}"), 5)
    guest.shot("connecting")
    guest.wait("'Nobody answers'", lambda: "Nobody answers" in guest.ask(f"text {SAID}"))
    print(f"net_pages: the guest is told: {guest.ask(f'text {SAID}')}", flush=True)
    guest.shot("nobody")
    # By the keyboard: all in the field selected, the invite pasted over it, and Enter
    guest.ask(f"copy   {invite} ")
    guest.click(INVITE)
    guest.input("key", "ctrl+a")
    time.sleep(0.5)
    guest.input("key", "ctrl+v")
    guest.wait("the invite in its field", lambda: guest.ask(f"text {INVITE}") == invite)
    if guest.ask(f"text {SAID}") not in ("", "-"):
        raise Bad("'Nobody answers' still stands beside another invite")
    guest.shot("invite")
    guest.input("key", "Return")
    guest.page(GUESTS)
    host.wait("the guest", lambda: host.ask("player 1") != "-")
    guest.shot("session")
    host.shot("joined")
    print("net_pages: the guest is in the session", flush=True)

    if (did := host.ask("put out 1")) != "put out":
        raise Bad(f"the guest can't be put out: {did}")
    host.wait("another invite", lambda: host.ask(f"text {HOSTS_INVITE}") not in ("", invite))
    host.click(COPY)
    then = host.ask("clipboard")
    if then == invite or then != host.ask(f"text {HOSTS_INVITE}"):
        raise Bad("the invite that's copied is the old one")
    guest.told_on_the_way_back("put you out")
    guest.shot("put-out")
    print("net_pages: the guest is put out, and the host's page has another invite", flush=True)
    guest.says_of(invite, "no good any more")
    guest.paste(then)
    guest.click(JOIN)
    guest.page(GUESTS)
    host.wait("the guest again", lambda: host.ask("player 1") != "-")
    print("net_pages: the guest is in the session again, by the new invite", flush=True)

    # The others would lose it, so the page asks first: no by a click, then yes
    host.input("key", "Escape")
    time.sleep(1.5)
    host.shot("question")
    if host.ask("page") != HOSTS:
        raise Bad("the host's page goes without a question")
    host.click(NO, "box")
    time.sleep(1)
    if host.ask("page") != HOSTS or host.ask("player 1") == "-":
        raise Bad("the session is closed after a no")
    host.input("key", "Escape")
    time.sleep(1.5)
    host.click(YES, "box")
    host.page(SESSIONS_AGAIN)
    guest.told_on_the_way_back("The host has left")
    guest.shot("host-left")
    host.click(HOST)
    host.page(HOSTS)
    host.click(COPY)
    guest.paste(host.ask("clipboard"))
    guest.click(JOIN)
    guest.page(GUESTS)
    print("net_pages: another session is made and joined after it", flush=True)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bits", default="32")
    ap.add_argument("--place", default="pages")
    ap.add_argument("--shots", type=Path)
    ap.add_argument("--size", default=netplay.SIZE)
    args = ap.parse_args()
    netplay.PLACE, netplay.OWN_HUB, netplay.SIZE = args.place, True, args.size
    netplay.OUT.mkdir(parents=True, exist_ok=True)
    bits = [int(b) for b in args.bits.split(",")]
    menus: list[Menu] = []
    try:
        for i in range(2):
            menus.append(Menu(i, bits[min(i, len(bits) - 1)], args.shots))
        play(*menus)
    except (Bad, netplay.Failed) as e:
        print(f"net_pages: {e}")
        return 1
    finally:
        for menu in menus:
            menu.program.stop()
    print("net_pages: all of it as it should be")
    return 0


if __name__ == "__main__":
    sys.exit(main())
