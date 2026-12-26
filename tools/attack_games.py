#!/usr/bin/env python3
"""Real games (tools/netplay.py's: programs on hidden displays, a hub of ours over a Unix
socket) in which one program's messages are changed on their way, as a player with a program
of its own could send them (docs/NETPLAY.md, "What's checked"). Fails as long as the
attack works: another's program ends, or the game stands.

  attack_games.py ATTACK [--program PATH] [--ticks N] [netplay.py's options]

ATTACK:
  script-state   the host gives its guests a state that the script of the game's kind hasn't
  large-orders   the last guest's orders are filled up, two messages of them to one turn: it's larger than a message
                 may be (with --players 3 --garbage 2, which has it give orders)
  text-race      a guest is silent for three seconds of four and chats, 100 long lines a second, once turns are played: the
                 turns' thread showed who's waited for while the main thread laid out the lines, with the same buffers.
                 Mended ("drawn" in docs/NETPLAY.md); for a program linked with --sanitize address
  chat-marks     a guest's lines and name have every mark that a text can have, by chance (--seed): nothing found
  script-values  the host gives its guests values by chance (--seed) for the script's own variables, but the first two:
                 nothing found but worlds that differ, as they're set in one program only
"""
from __future__ import annotations

import random
import struct
import sys
import threading
import time
import zlib
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import netplay  # noqa: E402

FOR_SETUP, FOR_TURNS = 1, 2                     # port/net/session.cpp
SEVERAL = -1                                    # src/turnparts.h
PROGRAM_SUM, SUM, SUMS = 20, 8, 7               # port/runtime/samegame.h
CHOICES = PROGRAM_SUM + SUM * SUMS + 4          # with the mends; then two texts, and what's before the choices


def choices_at(state: bytes) -> tuple[int, int]:
    """Where the variables of the kind of game's script are in the host's state (host_state_is_good,
    port/runtime/setupcheck.cpp), and their size."""
    at = CHOICES
    for _ in range(2):
        at += 4 + struct.unpack_from("<i", state, at)[0]
    at += 16 + 4 + 4 + 15 * 4 + 15
    return at + 4, struct.unpack_from("<i", state, at)[0]


def host_choices(word: int, value: int) -> Callable[[netplay.Member, bytes], bytes]:
    def changed(member: netplay.Member, data: bytes) -> bytes:
        if member.number != 1 or data[0] != FOR_SETUP:
            return data
        state = bytearray(zlib.decompress(data[1:]))
        at, size = choices_at(bytes(state))
        if size < 4 * word + 4:                 # no kind chosen yet, or it has fewer
            return data
        struct.pack_into("<i", state, at + 4 * word, value)
        return data[:1] + zlib.compress(bytes(state))
    return changed


def filled_up(part: bytes) -> bytes:
    """A part of a follower's message (make_turn, src/turnqueue.cpp): its size, the first order's number, then
    each order with its size. Each made longer behind, so that what it says stays."""
    code = struct.unpack_from("<i", part, 4)[0]
    if code == SEVERAL:
        made, at = b"", 8
        while at < len(part):
            size = struct.unpack_from("<i", part, at)[0]
            inner = part[at:at + size]
            # (one part filled up is as much as a message takes)
            made += filled_up(inner) if len(made) < 0x10000 else inner
            at += size
    elif code >= 0:
        orders, at = [], 8
        while at < len(part):
            size = struct.unpack_from("<i", part, at)[0]
            orders.append(part[at + 4:at + size])
            at += size
        each = 220000 // max(1, len(orders))
        made = b"".join(struct.pack("<i", 4 + max(each, len(o))) + o.ljust(each, b"\0") for o in orders)
    else:
        return part
    return struct.pack("<ii", 8 + len(made), code) + made


def large_orders(member: netplay.Member, data: bytes) -> bytes:
    return data[:1] + filled_up(data[1:]) if member.number == 3 and data[0] == FOR_TURNS else data


def values_by_chance() -> Callable[[netplay.Member, bytes], bytes]:
    chance = random.Random(int(sys.argv[sys.argv.index("--seed") + 1]) if "--seed" in sys.argv else 1)
    words = {i: chance.choice([-1, 15, 16, 255, 0x10000, 0x10000000, -0x80000000, 0x7fffffff, chance.randrange(1 << 31)])
             for i in range(2, 64) if chance.random() < 0.5}

    def changed(member: netplay.Member, data: bytes) -> bytes:
        for word, value in words.items():
            data = host_choices(word, value)(member, data)
        return data
    return changed


ATTACKS: dict[str, Callable[[netplay.Member, bytes], bytes]] = {
    "script-state": host_choices(0, 0x10000000),
    "large-orders": large_orders,
    "script-values": values_by_chance(),
}


MARKS = ["<", ">", "<<", "<<>", "<a", "<a255>", "<a-1>", "<f9>", "<f->", "<ico", "<ico32b1,'a.tex'", "<ico-9999999j0,0,0,0,0,'x'>",
         "<ico", "%s", "%n", "%", "\\n", "\\\\n", "\n", "&", "&&", "<p", "<p,", "<pa,9,'x'>", "<p/>", "<pl,", "<0x", "<0xffffffff>", "<*>",
         "<s", "<sx>", "\x01", "\uffff", "\U0001f600", "\u3164", " ", "x" * 60]


def marked(chance: random.Random, most: int) -> bytes:
    made = b""
    while chance.random() < 0.9 and len(more := made + chance.choice(MARKS).encode()) <= most:
        made = more
    return made or b"x"


def talks(line: Callable[[], bytes], each: float, in_game: bool = False) -> None:
    """The last program's player says a line to all, once in so many seconds; or only once turns are played."""
    hubs: list[netplay.Hub] = []
    begin = netplay.Hub.hello

    def hello(self: netplay.Hub, member: netplay.Member, hosts: bool, name: bytes) -> None:
        begin(self, member, hosts, name)
        if not hubs:
            hubs.append(self)
            threading.Thread(target=talk, daemon=True).start()

    def talk() -> None:
        hub = hubs[0]
        playing.wait()
        while True:
            time.sleep(each)
            with hub.changed:
                if len(hub.members) < 2:
                    continue
                for number, member in hub.members.items():
                    if number != max(hub.members):
                        hub.put(member, netplay.frame(netplay.EVENT, netplay.CHAT, max(hub.members), 0, data=line()))

    netplay.Hub.hello = hello                   # type: ignore[method-assign]
    playing = threading.Event()
    if not in_game:
        playing.set()
    send = netplay.Hub.send

    def seen(self: netplay.Hub, member: netplay.Member, to: int, number: int, sure: bool, data: bytes) -> None:
        if data[0] == FOR_TURNS and not sure:
            playing.set()
        send(self, member, to, number, sure, data)

    netplay.Hub.send = seen                     # type: ignore[method-assign]


def silent_now_and_then() -> None:
    send = netplay.Hub.send

    def some(self: netplay.Hub, member: netplay.Member, to: int, number: int, sure: bool, data: bytes) -> None:
        if data[0] == FOR_TURNS and not sure and member.number == max(self.members) and time.monotonic() % 4 < 3:
            return
        send(self, member, to, number, sure, data)

    netplay.Hub.send = some                     # type: ignore[method-assign]


def main() -> int:
    which = sys.argv.pop(1) if len(sys.argv) > 1 else ""
    if which not in (*ATTACKS, "text-race", "chat-marks"):
        print(__doc__)
        return 2
    if which == "text-race":
        silent_now_and_then()
        talks(lambda: b"long words " * 60, 0.01, in_game=True)
        which = ""
    elif which == "chat-marks":
        chance = random.Random(int(sys.argv[sys.argv.index("--seed") + 1]) if "--seed" in sys.argv else 1)
        talks(lambda: marked(chance, 1000), 0.02)
        given = netplay.Hub.hello

        def hello(self: netplay.Hub, member: netplay.Member, hosts: bool, name: bytes) -> None:
            given(self, member, hosts, marked(chance, 60) if self.members else name)

        netplay.Hub.hello = hello               # type: ignore[method-assign]
        which = ""
    attack = ATTACKS.get(which, lambda _, data: data)
    send = netplay.Hub.send

    def altered(self: netplay.Hub, member: netplay.Member, to: int, number: int, sure: bool, data: bytes) -> None:
        send(self, member, to, number, sure, attack(member, data))

    netplay.Hub.send = altered                  # type: ignore[method-assign]
    return netplay.main()


if __name__ == "__main__":
    sys.exit(main())
