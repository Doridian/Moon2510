"""Saving a network game and going on with it, used as players use it: by clicks.

  save_pages.py [--place NAME] [--shots DIR] [--size WxH] [--windows 0|1|all]

Two native programs as net_pages.py has them (linked with --net hub, on hidden displays, without
sound, the hub on 127.0.0.1 only). One hosts a game and the other joins it. Then:

- the host saves it from the game's menu, under a title; the guest has no way to, and is told so
- a second save by the same title replaces the first, after a question
- both leave, and the host finds the game on the page of saved games, with its map and players
- it makes a session that goes on with it: each has their side again, without having chosen it, and
  the kind of game, the map and the choices can't be changed
- before, the host gives the guest's side to a computer, takes it itself, and gives it back
- the game goes on at the tick it was saved at
- a guest that hasn't got the save is told so, and the host too; so is one whose copy is damaged
- a save that can't be loaded, though it's as it says, ends the session with a message
- a later version's save isn't hosted
- a damaged save isn't hosted, and one is deleted, after a question

--shots: a picture of each step, which needs a graphics card.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import signal
import sys
import time
import zlib
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import heavy  # noqa: E402
import netplay  # noqa: E402
import save_check  # noqa: E402
from net_pages import COPY, GUESTS, HOST, HOSTS, JOIN, SESSIONS_AGAIN, YES, Bad, Menu  # noqa: E402

START, PLACES, LINES = 0x108, 0x52d, 0x55c   # the session's page
SAVES, LIST, ABOUT, HOST_IT, DELETE, WHY = 0x5f7, 0x5c0, 0x5c1, 0x5c2, 0x5c3, 0x5c4
OK = 1                          # a message's button
BAR, MENU_SAVE = 0, 0x2002                      # the game's menu
TITLE, SAVE, GAMES = 0x499, 0x9d84, 0x559       # the dialog to save by
TITLE_TYPED = "our game"        # (gamescope passes simulated keys on without Shift, at times)


def saves_of(menu: Menu) -> list[Path]:
    return sorted((menu.program.directory / "out").rglob("2?????.sav"))


def joins(host: Menu, guest: Menu) -> None:
    host.click(COPY)
    guest.paste(host.ask("clipboard"))
    guest.click(JOIN)


def starts(host: Menu, guest: Menu) -> int:
    """The game begun by the host's button: the world's tick then."""
    time.sleep(5)                       # (the guest has to say that it has all files)
    host.click(START)
    for menu in (host, guest):
        menu.wait("the game", lambda menu=menu: menu.ask("menu 0") != "-", 120)
    time.sleep(1)
    return int(host.ask("ticks").split()[0])


def opens_dialog(host: Menu) -> None:
    host.click(BAR, "menu")
    host.wait("the menu's item", lambda: host.ask(f"menu {MENU_SAVE}") != "-", 10)
    time.sleep(1)
    host.shot("game-menu")
    host.click(MENU_SAVE, "menu")
    host.wait("the dialog to save", lambda: host.ask(f"box {SAVE}") != "-", 10)


def types_title(host: Menu) -> None:
    host.click(TITLE, "box")
    host.input("key", "End")
    host.input("key", "--repeat", "45", "--delay", "60", "BackSpace")
    host.input("type", "--delay", "80", TITLE_TYPED)
    host.wait("the title typed", lambda: host.ask(f"box text {TITLE}").lower() == TITLE_TYPED.lower(), 5)


def saved(host: Menu, guest: Menu, before: int) -> int:
    """How many saves there are once both have one more than before, or as many again."""
    for menu in (host, guest):
        menu.wait("the save", lambda menu=menu: len(saves_of(menu)) == before, 15)
    return before


def saves(host: Menu, guest: Menu) -> None:
    opens_dialog(host)
    types_title(host)
    host.shot("save-dialog")
    host.click(SAVE, "box")
    saved(host, guest, 1)
    first = saves_of(guest)[0].stat().st_mtime_ns
    time.sleep(1)
    host.shot("saved")
    guest.shot("saved")
    print("save_pages: the host saves by the game's menu, and both have it", flush=True)
    guest.click(BAR, "menu")
    time.sleep(1)
    guest.click(MENU_SAVE, "menu")
    time.sleep(1)
    guest.shot("only-host")
    if guest.ask(f"box {SAVE}") != "-":
        raise Bad("a guest has the dialog to save by")
    # The same title again: the first is replaced
    opens_dialog(host)
    if host.ask(f"box lines {GAMES}") != "1":
        raise Bad("the dialog doesn't list the save")
    types_title(host)
    host.click(SAVE, "box")
    time.sleep(1.5)
    host.shot("replace-question")
    host.click(YES, "box")
    guest.wait("the second save", lambda: any(s.stat().st_mtime_ns > first for s in saves_of(guest)), 15)
    time.sleep(1)
    saved(host, guest, 1)
    print("save_pages: a save by the same title replaces it", flush=True)


def comes_back(host: Menu, guest: Menu) -> None:
    for menu in (host, guest):
        menu.wait("the menu", lambda menu=menu: menu.ask("page") != "-", 120)
        menu.returns()


def is_back(host: Menu) -> bool:
    """Whether the sessions' page is on the screen: the saved games' one, before it, has its number too."""
    place = host.ask(f"place {SAVES}").split()
    return len(place) == 2 and int(place[1]) > 0


def opens_saves(host: Menu) -> None:
    host.wait("the sessions' page", lambda: is_back(host), 10)
    host.click(SAVES)
    host.wait("the page of saved games", lambda: host.ask(f"box lines {LIST}") not in ("-", "0"), 20)
    time.sleep(2)


def gives_side(host: Menu) -> None:
    """The guest's side given to a computer, to the host itself, and back."""
    def sides() -> list[str]:
        return [host.ask(f"box chosen {PLACES + i}").partition(" ")[2].lower() for i in range(2)]

    def choose(line: int, wanted: Callable[[list[str]], bool], what: str) -> None:
        host.click(PLACES + 1, "box")
        time.sleep(0.5)
        host.click(line, f"box line {PLACES + 1}")
        host.wait(what, lambda: wanted(sides()), 10)
        time.sleep(0.5)

    choose(3, lambda now: now[1] not in ("", "guest", "waiting for guest", "host"), "a computer on the guest's side")
    host.shot("computers-side")
    choose(2, lambda now: now[1] == "host" and now[0] != "host", "the host on the guest's side")
    host.shot("changed-sides")
    host.click(PLACES, "box")
    time.sleep(0.5)
    host.click(2, f"box line {PLACES}")
    host.wait("the host on its own side", lambda: sides() == ["host", "waiting for guest"], 10)
    print("save_pages: the host gives the guest's side to a computer, to itself, and back", flush=True)


def goes_on(host: Menu, guest: Menu, saved_at: int) -> None:
    opens_saves(host)
    host.shot("saved-games")
    about = host.ask(f"box text {ABOUT}")
    if TITLE_TYPED.lower() not in host.ask(f"box line text {LIST} 0").lower() or "host, guest" not in about.lower():
        raise Bad(f"the page doesn't say what the game is: {about}")
    host.click(HOST_IT, "box")
    host.page(HOSTS)
    time.sleep(3)
    host.shot("waiting")
    if host.ask(f"box chosen {PLACES + 1}").lower() != "0 waiting for guest":
        raise Bad(f"the page doesn't wait for the guest: {host.ask(f'box chosen {PLACES + 1}')}")
    gives_side(host)
    joins(host, guest)
    guest.page(GUESTS)
    host.wait("the guest on its side", lambda: host.ask(f"box chosen {PLACES + 1}")[1:].lower() == " guest")
    time.sleep(2)
    host.shot("sides")
    guest.shot("sides")
    tick = starts(host, guest)
    if not saved_at <= tick < saved_at + 200:
        raise Bad(f"the game was saved at tick {saved_at} and goes on at {tick}")
    host.shot("goes-on")
    guest.shot("goes-on")
    print(f"save_pages: the game goes on at tick {saved_at}, each on their side", flush=True)


def lacks_it(host: Menu, guest: Menu, said: str) -> None:
    """The guest's copy is gone or damaged: both are told, and it doesn't begin."""
    opens_saves(host)
    host.click(HOST_IT, "box")
    host.page(HOSTS)
    joins(host, guest)
    guest.wait(f"{said!r}", lambda: said in told(guest))
    time.sleep(2)
    host.shot(f"guest-{said.split()[-1].strip('.')}")
    guest.shot(f"guest-{said.split()[-1].strip('.')}")
    print(f"save_pages: the guest is told: {said}", flush=True)
    guest.input("key", "Escape")
    guest.page(SESSIONS_AGAIN)
    time.sleep(1)
    host.input("key", "Escape")
    host.page(SESSIONS_AGAIN)


def told(menu: Menu) -> str:
    """All that stands among what the players say."""
    lines = menu.ask(f"box lines {LINES}")
    return " ".join(menu.ask(f"box line text {LINES} {i}") for i in range(int(lines))) if lines.isdecimal() else ""


def damage(file: Path) -> None:
    content = bytearray(file.read_bytes())
    content[len(content) // 2] ^= 0x55
    file.write_bytes(content)


def cut_short(file: Path) -> None:
    """What the port adds is cut off in its middle, and all that the save says of itself is put right."""
    content = file.read_bytes()
    size = int.from_bytes(content[-4:], "little")
    save, note = content[:-4 - size], content[-4 - size:-4]
    at, unpacked, _ = save_check.packed_at(save)
    added = unpacked.rindex(save_check.ADDED)
    save = save[:at] + zlib.compress(unpacked[:(added + len(unpacked)) // 2])
    note = re.sub(rb"\nsize\t\d+\nsum\t\w+", f"\nsize\t{len(save)}\nsum\t{hashlib.sha1(save).hexdigest()}".encode(), note)
    file.write_bytes(save + note + len(note).to_bytes(4, "little"))


def cant_be_loaded(host: Menu, guest: Menu) -> None:
    """One that's as it says, but that can't be loaded: found out as the game starts."""
    cut_short(saves_of(host)[0])
    opens_saves(host)
    host.click(HOST_IT, "box")
    host.page(HOSTS)
    joins(host, guest)
    guest.page(GUESTS)
    time.sleep(5)
    host.click(START)
    host.wait("the message that it can't", lambda: host.ask(f"box {OK}") != "-", 60)
    log = host.program.directory / "log.txt"
    if "the saved game can't be gone on with" not in log.read_text(errors="replace"):
        raise Bad("another window than the message that the save can't be loaded")
    time.sleep(1)
    host.shot("not-loaded")
    host.click(OK, "box")
    host.wait("the game's end", lambda: "the network game has ended" in log.read_text(errors="replace"), 60)
    print("save_pages: a save that can't be loaded ends the session with a message", flush=True)


def damaged(host: Menu) -> None:
    # One that a later version saved, with a fault mended that this one doesn't know; then a damaged one
    file = saves_of(host)[0]
    whole = file.read_bytes()
    file.write_bytes(re.sub(rb"\nmends\t[^\n]{4}", b"\nmends\tlate", whole))
    opens_saves(host)
    host.click(HOST_IT, "box")
    host.wait("that it's another version's", lambda: "another version" in host.ask(f"box text {WHY}"), 10)
    host.shot("later-version")
    print("save_pages: a later version's save isn't hosted", flush=True)
    host.input("key", "Escape")
    host.page(SESSIONS_AGAIN)
    file.write_bytes(whole)
    damage(file)
    opens_saves(host)
    host.click(HOST_IT, "box")
    host.wait("that it's damaged", lambda: "damaged" in host.ask(f"box text {WHY}"), 10)
    host.shot("damaged")
    host.click(DELETE, "box")
    time.sleep(1.5)
    host.shot("delete-question")
    host.click(YES, "box")
    host.wait("an empty list", lambda: host.ask(f"box lines {LIST}") == "0", 10)
    host.shot("no-saves")
    if saves_of(host):
        raise Bad("the save is still there")
    host.input("key", "Escape")
    host.page(SESSIONS_AGAIN)
    print("save_pages: a damaged save isn't hosted, and it's deleted", flush=True)


def saved_tick(menu: Menu) -> int:
    log = (menu.program.directory / "log.txt").read_text(errors="replace")
    return int(re.findall(r"the network game was saved at tick (\d+)", log)[-1])


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--place", default="savepages")
    ap.add_argument("--shots", type=Path)
    ap.add_argument("--size", default=netplay.SIZE)
    ap.add_argument("--windows", default="")
    args = ap.parse_args()
    netplay.PLACE, netplay.OWN_HUB, netplay.SIZE = args.place, True, args.size
    netplay.CARD = args.shots is not None
    netplay.choose_windows(args.windows, 2)
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))       # so that the programs are stopped
    heavy.take("save_pages", 2 * heavy.GAME)
    netplay.OUT.mkdir(parents=True, exist_ok=True)
    if args.shots:
        args.shots.mkdir(parents=True, exist_ok=True)
    menus: list[Menu] = []

    def begin(goes_on: bool) -> tuple[Menu, Menu]:
        for menu in menus:
            menu.program.stop()
        menus[:] = [Menu(i, args.shots, goes_on) for i in range(2)]
        if goes_on:
            comes_back(menus[0], menus[1])
        else:
            menus[0].enter()
            menus[1].enter()
        return menus[0], menus[1]

    try:
        host, guest = begin(False)
        host.shot("sessions")
        host.click(HOST)
        host.page(HOSTS)
        joins(host, guest)
        guest.page(GUESTS)
        starts(host, guest)
        saves(host, guest)
        at = saved_tick(host)
        host, guest = begin(True)
        goes_on(host, guest, at)
        host, guest = begin(True)
        whole = saves_of(host)[0].read_bytes()
        cant_be_loaded(host, guest)
        saves_of(host)[0].write_bytes(whole)
        host, guest = begin(True)
        damage(saves_of(guest)[0])
        lacks_it(host, guest, "damaged.")
        saves_of(guest)[0].unlink()
        lacks_it(host, guest, "isn't on this computer.")
        damaged(host)
    except (Bad, netplay.Failed) as e:
        print(f"save_pages: {e}")
        return 1
    finally:
        for menu in menus:
            menu.program.stop()
    print("save_pages: all of it as it should be")
    return 0


if __name__ == "__main__":
    sys.exit(main())
