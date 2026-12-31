#!/usr/bin/env python3
"""New pictures, models and sounds beside the original's: looked at or listened to, chosen, and said what's wrong
with them (docs/PORT.md, "Looking at and listening to what's new").

  review.py [DIR...] [--port 2512] [--no-open]
                      a page in the browser, for this computer only. Each verdict is written to
                      decisions.json in DIR at once, and what's written about an item to
                      feedback.json there, so stop and go on whenever: "Done" on the page ends the program,
                      Control and C as well. New items show up by themselves
  review.py again [DIR...]             what is to be changed, with the notes; for each pin a
                      picture DIR/again/ITEM-rROUND-pPIN.png: the place in the original at the left,
                      in the new picture at the right (needs ImageMagick). For a sound: its name, the
                      version heard last and the note
  review.py add DIR FILE...            puts items into DIR/list.json (made if it isn't there), each
                      FILE one item, a list of them, or {"items": [...]}; - reads standard input.
                      An item that's there already is replaced. If something was decided or written about
                      it, that begins its next round: the notes so far are shown beside the
                      new pictures, and it's asked for anew
  review.py model NAME FOLDER... [--to DIR]
                      a new model beside the original's, in 3D, in one step: NAME is the original's mesh
                      (LCBHQ), FOLDER whatever has the new NAME.msh and its textures in it or anywhere
                      below (.tex, NAME_000.png and on; what isn't there is the game's). Several folders
                      are several versions to choose from. What's needed is copied into DIR/models, so
                      FOLDER may change afterwards; the same command again is the next round. If the folder
                      has the building as it's built (EDBBxx for EDBxx) or its wreck (NEX...) too, those
                      are further views. --title, --group and --about say what the page shows,
                      --label what a version is called (once for each), --side the direction it's seen from at
                      first, --id the item (default: NAME-model)

  review.py take [DIR...] --to DIR     the sounds that were chosen, copied to where the game
                      finds them: Sounds in the player's directory. Several of one sound get the
                      names that have the game play them in turn: name.wav, name.2.wav and so on

Without DIR it's scratch/art/review of the main checkout for pictures and models, and every
scratch/sounds/review* there for sounds. With them, only those: one for pictures, any number for sounds, whose
lists look otherwise (tools/review_sounds.py says how).

DIR has list.json for pictures and models:
  {"items": [{"id": "LCBBA", "name": "Solar Battery", "group": "LC drawings",
              "about": "stores energy", "known": "what's known to be wrong already",
              "versions": [{"id": "1", "label": "Close to the original"}, {"id": "2", "label": "Freer"}],
              "views": [{"id": "front", "label": "Front", "original": "buildings3/lc/orig-views/BA-20.png",
                         "new": {"1": "buildings3/lc/calls3/BA-1/out/concept.png", "2": "..."}},
                        {"id": "back", "label": "Back", "original": "..."}]}, ...]}
Needed: id, name, group, views; of a view id, label and a picture, "original" or one in "new". Without
"versions" there's one, "1"; one with "old": true is there to compare, and another is shown as chosen at first. A picture's path is below DIR, or below scratch/art (relative to either,
or absolute): PNG, JPEG or WebP. The page lays pictures over one another by their height and
their middle, so they should show the thing at the same place in the frame; the width may differ.
A view of the "kind" "model" shows models instead: "original" is "game:LCBHQ", the mesh in the player's
files, or a path; those in "new" are paths of .msh files, their textures beside them. "side" is where it's
seen from at first, in degrees (45; 0 is from +x, 90 from +y as tools/msh.py obj writes the mesh).
"round" (1 if it isn't there) and a view's "last" (the pictures of the round before) are written by add.

decisions.json: {item: {round: {"what": "good" or "change", "version": "1", "when": ...}}}
feedback.json:  {item: {round: {"note": "...", "pins": {number: {"view", "version" (or "original"),
                 "x", "y" (in the picture's own pixels), "size", "picture", "text", "when"}}}}}
  On a model a pin has "node" (which part, from 0), "texture", "place" (x, y, z as tools/msh.py obj writes them),
  "local" (in the part's own axes, as the mesh has them), "camera", "state" (of damage, from 0) and "frame" instead of x, y and size.

The pictures are the game's or made from it: DIR stays out of the repository (tools/guard.py)."""
from __future__ import annotations

import argparse
import fcntl
import hashlib
import http.server
import json
import math
import os
import shutil
import subprocess
import sys
import threading
import time
import webbrowser
from collections.abc import Callable
from pathlib import Path
from typing import Any
from urllib.parse import parse_qs, unquote, urlsplit

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402
import review_models  # noqa: E402
import review_sounds  # noqa: E402
from review_sounds import SOUND  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
PAGE = Path(__file__).with_name("review.html")
SCRIPTS = {name: Path(__file__).with_name(f"review_{name}") for name in ("models.js", "sounds.js")}
MOST = 1 << 16                          # bytes of a verdict, or of what's written,
MOST_PICTURE = 1 << 22                  # and of a picture the page made of a model
KINDS = {".png": "image/png", ".jpg": "image/jpeg", ".jpeg": "image/jpeg", ".webp": "image/webp"}
MODEL = ".msh"
SIDE = 700                              # pixels of each half of a pin's picture
AROUND = 0.3                            # how much of the picture's height it shows


def main_checkout() -> Path:
    """The repository's own directory, from a worktree as well: scratch/ is there."""
    found = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                           capture_output=True, text=True, check=False).stdout.strip()
    return Path(found).parent if found else ROOT


def now() -> str:
    return time.strftime("%Y-%m-%d %H:%M:%S")


def round_of(item: dict[str, Any]) -> int:
    return item.get("round", 1)


def versions_of(item: dict[str, Any]) -> list[str]:
    return [v["id"] for v in item.get("versions", [{"id": "1"}])]


def pictures_of(view: dict[str, Any]) -> list[str]:
    return [*([view["original"]] if view.get("original") else []), *view.get("new", {}).values(), *view.get("last", {}).values()]


def is_model(name: str) -> bool:
    return name.startswith(review_models.GAME) or name.lower().endswith(MODEL)


def plain(name: str) -> str:
    """An item's id as a file may be called."""
    return "".join(c if c.isalnum() or c in "-_" else "_" for c in name)


class Review:
    """The list, and what has been said about it; and those with sounds."""

    def __init__(self, directory: Path, art: Path | None = None, sounds: Callable[[], list[Path]] = list) -> None:
        self.at = directory.resolve()
        self.art = (art or main_checkout() / "scratch/art").resolve()
        self.lock = threading.Lock()
        self.list = self.at / "list.json"
        self.kept = self.at / "decisions.json"
        self.written = self.at / "feedback.json"
        self.making = threading.Semaphore(4)
        orig = game.ORIG if game.ORIG.is_dir() else main_checkout() / game.ORIG.name
        self.sounds = review_sounds.Rounds(sounds, self.put)
        self.models = review_models.Models(self.find, orig)

    @staticmethod
    def read(path: Path) -> dict[str, Any]:
        return json.loads(path.read_text()) if path.exists() else {}

    def items(self) -> list[dict[str, Any]]:
        return self.read(self.list).get("items", [])

    def find(self, name: str) -> Path | None:
        """A picture's file, wherever it may lie."""
        for start in (self.at, self.art):
            path = (start / name).resolve()
            if (path.is_relative_to(self.at) or path.is_relative_to(self.art)) and path.suffix.lower() in (*KINDS, MODEL) and path.is_file():
                return path
        return None

    def named(self, name: str) -> bool:
        return any(name in pictures_of(view) for item in self.items() for view in item["views"])

    def file(self, name: str) -> Path | None:
        """A picture the list names, and no other."""
        return self.find(name) if not is_model(name) and self.named(name) else None

    def stamp(self, name: str) -> int | None:
        """A number that changes with what's shown; None if it isn't there."""
        if is_model(name):
            return self.models.stamp(name)
        path = self.find(name)
        return path.stat().st_mtime_ns // 1000 if path else None

    def small_model(self, name: str) -> Path:
        """Where the small picture of a model is, which the page makes."""
        return self.at / "small" / f"{hashlib.sha256(f'{name} {self.stamp(name)}'.encode()).hexdigest()[:24]}.jpg"

    def pin_picture(self, item: str, number: str, which: str) -> Path:
        """Where the picture of a pin's place is."""
        return self.at / "again" / f"{plain(item)}-r{number}-p{which}.png"

    def keep_picture(self, where: str, asked: dict[str, str], data: bytes) -> str | None:
        """A picture the page made: a model, small, for the list, or the place of a pin on one."""
        name, about = asked.get("model", ""), self.asked_about({"item": asked.get("item"), "round": int(asked["round"]) if asked.get("round", "").isdecimal() else 0})
        if not data.startswith(b"\xff\xd8\xff"):
            return "that is no picture"
        if where == "/small" and is_model(name) and self.named(name) and self.stamp(name):
            to = self.small_model(name)
        elif where == "/pin" and about and asked.get("number", "").isdecimal():
            to = self.pin_picture(about[0]["id"], about[1], str(int(asked["number"]))).with_suffix(".jpg")
        else:
            return "there is no such item"
        to.parent.mkdir(exist_ok=True)
        new = to.with_name(f"{to.stem}-{threading.get_ident()}.new")
        new.write_bytes(data)
        new.replace(to)
        return None

    def small(self, path: Path) -> Path:
        """The same, small, for the list at the side; the picture itself without ImageMagick."""
        name = hashlib.sha256(f"{path} {path.stat().st_mtime_ns}".encode()).hexdigest()[:24]
        made = self.at / "small" / f"{name}.jpg"
        if made.exists() or not shutil.which("magick"):
            return path if not made.exists() else made
        with self.making:
            made.parent.mkdir(exist_ok=True)
            new = made.with_name(f"{name}-{threading.get_ident()}.jpg")
            done = subprocess.run(["magick", str(path), "-thumbnail", "160x160^", "-gravity", "center", "-extent", "160x160", str(new)],
                                  capture_output=True, check=False)
            if done.returncode:
                return path
            new.replace(made)
        return made

    def everything(self) -> dict[str, Any]:
        """What the page shows. A picture's stamp changes with the file; one without is missing."""
        items, (sounds, decisions, feedback) = self.items(), self.sounds.everything()
        stamps = {name: stamp for item in items for view in item["views"] for name in pictures_of(view) if (stamp := self.stamp(name))}
        stamps |= {name: path.stat().st_mtime_ns // 1000 for item in sounds for name in item["views"][0]["new"].values() if (path := self.sounds.file(name))}
        return {"items": items + sounds, "stamps": stamps, "decisions": self.read(self.kept) | decisions, "feedback": self.read(self.written) | feedback}

    def summary(self) -> str:
        """How far it is, in a few words."""
        every, open_ones = self.everything(), {False: 0, True: 0}
        said = [every["decisions"].get(item["id"], {}).get(str(round_of(item)), {}).get("what") for item in every["items"]]
        for item, what in zip(every["items"], said):
            open_ones[item["id"].startswith(SOUND)] += what is None
        return ", ".join([f"{said.count('good')} good", f"{said.count('change')} to change",
                          *(f"{open_ones[sound]} still to {what}" for sound, what in ((False, "look at"), (True, "listen to")) if open_ones[sound])])

    def asked_about(self, asked: dict[str, Any]) -> tuple[dict[str, Any], str] | None:
        """The item, and its round: an earlier one too, if somebody still had that before them."""
        item = next((i for i in self.items() if i["id"] == asked.get("item")), None)
        number = asked.get("round")
        return (item, str(number)) if item and type(number) is int and 1 <= number <= round_of(item) else None

    def decide(self, asked: dict[str, Any]) -> str | None:
        """One verdict kept, or taken back; what's wrong with it otherwise."""
        if str(asked.get("item")).startswith(SOUND):
            return self.sounds.keep(asked, writes=False)
        about, what, version = self.asked_about(asked), asked.get("what"), asked.get("version")
        if about is None:
            return "there is no such item"
        item, number = about
        if what not in ("good", "change", "open"):
            return "that is no verdict"
        if what == "good" and version not in versions_of(item):
            return "there is no such version"
        with self.lock:
            every = self.read(self.kept)
            rounds = every.setdefault(item["id"], {})
            if what == "open":
                rounds.pop(number, None)
            else:
                rounds[number] = {"what": what, "when": now(), **({"version": version} if version in versions_of(item) else {})}
            if not rounds:
                del every[item["id"]]
            self.put(self.kept, every)
        return None

    def write(self, asked: dict[str, Any]) -> str | None:
        """The note of an item ("note"), or one pin of it ("pin", with its "number"). Empty takes it away."""
        if str(asked.get("item")).startswith(SOUND):
            return self.sounds.keep(asked, writes=True)
        about = self.asked_about(asked)
        if about is None:
            return "there is no such item"
        item, number = about
        note, pin, which = asked.get("note"), asked.get("pin"), asked.get("number")
        if isinstance(note, str) == isinstance(pin, dict) or pin is not None and not (type(which) is int and 0 < which < 1000):
            return "that is no feedback"
        if isinstance(pin, dict) and pin:
            made = self.pin(item, pin)
            if isinstance(made, str):
                return made
            pin = made
        with self.lock:
            every = self.read(self.written)
            here = every.setdefault(item["id"], {}).setdefault(number, {})
            if isinstance(note, str):
                here["note"] = note.strip()
            elif pin:
                here.setdefault("pins", {})[str(which)] = pin
            else:
                here.get("pins", {}).pop(str(which), None)
            for key in ("note", "pins"):
                if not here.get(key):
                    here.pop(key, None)
            if not here:
                del every[item["id"]][number]
            if not every[item["id"]]:
                del every[item["id"]]
            self.put(self.written, every)
        return None

    @staticmethod
    def pin(item: dict[str, Any], pin: dict[str, Any]) -> dict[str, Any] | str:
        """A pin as it's kept, or what's wrong with it."""
        view = next((v for v in item["views"] if v["id"] == pin.get("view")), None)
        version, text, size = pin.get("version"), pin.get("text"), pin.get("size")
        if view is None or not (version == "original" or version in versions_of(item)) or not isinstance(text, str) or not text.strip():
            return "that is no pin"
        picture = view.get("original") if version == "original" else view.get("new", {}).get(version)
        said: dict[str, Any] = {"view": view["id"], "version": version, "picture": picture, "text": text.strip(), "when": now()}
        if view.get("kind") == "model":
            camera, names = pin.get("camera"), ("turn", "tilt", "zoom", "x", "y", "z")
            numbers = [pin.get(key) for key in ("node", "state", "frame")]
            places = [pin.get(key) for key in ("place", "local")] + [[camera.get(key) for key in names] if isinstance(camera, dict) else None]
            every = [n for one in (numbers, *places) if isinstance(one, list) for n in one if isinstance(n, int | float) and math.isfinite(n) and abs(n) < 1e6]
            if len(every) != 15 or [len(one) if isinstance(one, list) else 0 for one in places] != [3, 3, 6] or not isinstance(pin.get("texture"), str):
                return "that is no place on a model"
            node, state, frame = (round(n) for n in every[:3])
            if isinstance(pin.get("hideGround"), bool):
                said["hideGround"] = pin["hideGround"]
            x, y, z, *rest = (round(n, 4) for n in every[3:])
            return {**said, "node": node, "state": state, "frame": frame, "texture": pin["texture"][:100], "place": [x, y, z],
                    "local": rest[:3], "camera": dict(zip(names, rest[3:]))}
        given = [pin.get("x"), pin.get("y"), *(size if isinstance(size, list) else [])]
        place = [round(n) for n in given if isinstance(n, int | float) and math.isfinite(n) and 0 <= n < 1e6]
        if len(place) != 4 or len(given) != 4 or not all(place[2:]):
            return "that is no place in a picture"
        x, y, width, height = place
        return {**said, "x": x, "y": y, "size": [width, height]}

    def add(self, items: list[dict[str, Any]]) -> str | None:
        """Items put in, all or none; what's wrong with them otherwise."""
        for item in items:
            if wrong := self.wrong_with(item):
                return wrong
        self.at.mkdir(parents=True, exist_ok=True)
        with (self.at / ".adding").open("w") as alone:
            fcntl.flock(alone, fcntl.LOCK_EX)
            every, kept, written = self.items(), self.read(self.kept), self.read(self.written)
            for item in items:
                at = next((n for n, old in enumerate(every) if old["id"] == item["id"]), None)
                if at is None:
                    every.append({**item, "round": round_of(item)})
                    continue
                old = every[at]
                number = str(round_of(old))
                said = number in kept.get(item["id"], {}) or number in written.get(item["id"], {})
                every[at] = {**item, "round": round_of(old) + 1 if said else round_of(old)}
                for view in every[at]["views"]:
                    was: dict[str, Any] = next((v for v in old["views"] if v["id"] == view["id"]), {})
                    last = was.get("new") if said else was.get("last")
                    # (drawn over in the same file, the old one can't be shown any more)
                    view["last"] = {k: name for k, name in (last or {}).items() if name not in view.get("new", {}).values()}
                    if not view["last"]:
                        del view["last"]
            self.put(self.list, {**self.read(self.list), "items": every})
        return None

    def wrong_with(self, item: object) -> str | None:
        if not isinstance(item, dict) or not all(isinstance(item.get(key), str) and item[key] for key in ("id", "name", "group")):
            return "an item needs id, name and group"
        if item["id"].startswith(SOUND):
            return f"no id may begin with {SOUND}"
        views = item.get("views")
        if not isinstance(views, list) or not views:
            return f"{item['id']} has no views"
        for view in views:
            if not isinstance(view, dict) or not view.get("id") or not view.get("label") or not pictures_of(view):
                return f"{item['id']}: a view needs id, label and a picture"
            if strange := set(view.get("new", {})) - set(versions_of(item)):
                return f"{item['id']}: {', '.join(sorted(strange))} isn't among its versions"
            for name in pictures_of(view):
                if is_model(name) != (view.get("kind") == "model"):
                    return f"{item['id']}: {name} is no {'model' if view.get('kind') == 'model' else 'picture'}"
                if not self.stamp(name):
                    return (f"{item['id']}: no mesh {name.removeprefix(review_models.GAME)} in the game's files ({self.models.game.root})"
                            if name.startswith(review_models.GAME) else f"{item['id']}: no {'model' if is_model(name) else 'picture'} {name} below {self.at} or {self.art}")
        if len({view["id"] for view in views}) < len(views):
            return f"{item['id']}: two views have the same id"
        return None

    @staticmethod
    def put(path: Path, every: dict[str, Any]) -> None:
        """Whole, or as it was."""
        new = path.with_suffix(".new")
        with new.open("w") as f:
            json.dump(every, f, indent=1, sort_keys=path.name != "list.json", ensure_ascii=False)
            f.flush()
            os.fsync(f.fileno())
        new.replace(path)


class Handler(http.server.BaseHTTPRequestHandler):
    review: Review
    hosts: tuple[str, ...]
    protocol_version = "HTTP/1.1"

    def answer(self, status: int, data: bytes, kind: str, keep: bool = False) -> None:
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        # (a picture's address has its file's time in it)
        self.send_header("Cache-Control", "private, max-age=86400, immutable" if keep else "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        # Nothing from anywhere else, whatever the page says
        self.send_header("Content-Security-Policy", "default-src 'none'; connect-src 'self'; script-src 'self' 'unsafe-inline'; "
                                                    "style-src 'unsafe-inline'; img-src 'self' data:; frame-ancestors 'none'")
        self.end_headers()
        self.wfile.write(data)

    def say(self, status: int, what: object) -> None:
        self.answer(status, json.dumps(what).encode(), "application/json")

    def from_here(self) -> bool:
        """Asked by our own page: another site's could name this address as well."""
        origin = self.headers.get("Origin")
        return self.headers.get("Host") in self.hosts and (origin is None or urlsplit(origin).netloc in self.hosts)

    def do_GET(self) -> None:
        where, _, name = unquote(urlsplit(self.path).path).removeprefix("/").partition("/")
        if not self.from_here():
            self.say(403, {"error": "not from here"})
        elif where == "":
            self.answer(200, PAGE.read_bytes(), "text/html; charset=utf-8")
        elif where in SCRIPTS and not name:
            self.answer(200, SCRIPTS[where].read_bytes(), "text/javascript; charset=utf-8")
        elif where == "sound" and (file := self.review.sounds.file(name)):
            self.answer(200, file.read_bytes(), "audio/wav", keep=True)
        elif where == "list" and not name:
            self.say(200, self.review.everything())
        elif where in ("model", "texture", "small") and is_model(name):
            self.model(where, name)
        elif where in ("picture", "small") and (file := self.review.file(name)):
            file = self.review.small(file) if where == "small" else file
            self.answer(200, file.read_bytes(), KINDS[file.suffix.lower()], keep=True)
        else:
            self.say(404, {"error": "there is no such file"})

    def model(self, where: str, name: str) -> None:
        """A model's shape, one image of a texture of it, or its small picture."""
        review, asked, data, kind = self.review, parse_qs(urlsplit(self.path).query), None, "image/png"
        if review.named(name):
            if where == "model":
                data, kind = review.models.everything(name), "application/json"
            elif where == "small":
                small = review.small_model(name)
                data, kind = small.read_bytes() if small.is_file() else None, "image/jpeg"
            elif (number := asked.get("image", [""])[0]).isdecimal():
                data = review.models.image(name, asked.get("texture", [""])[0], int(number))
        if data:
            self.answer(200, data, kind, keep=True)
        else:
            self.say(404, {"error": "there is no such file"})

    def do_POST(self) -> None:
        size, kind = int(self.headers.get("Content-Length") or 0), self.headers.get("Content-Type")
        most = {"application/json": MOST, "image/jpeg": MOST_PICTURE}.get(kind or "", 0)
        if not self.from_here() or not 0 < size <= most:
            self.close_connection = True
            self.say(403, {"error": "not from here"})
            return
        if kind == "image/jpeg":
            where = urlsplit(self.path)
            wrong = self.review.keep_picture(where.path, {key: value[0] for key, value in parse_qs(where.query).items()}, self.rfile.read(size))
            self.say(400 if wrong else 200, {"error": wrong} if wrong else {})
            return
        try:
            asked = json.loads(self.rfile.read(size))
        except ValueError:
            asked = None
        if self.path == "/done" and asked == {}:
            self.close_connection = True
            self.say(200, {"said": self.review.summary()})
            self.server.shutdown()      # (serve() goes on from there, and ends the program)
            return
        keep = {"/decide": self.review.decide, "/feedback": self.review.write}.get(self.path)
        wrong = keep(asked) if keep and isinstance(asked, dict) else "that is no verdict"
        self.say(400 if wrong else 200, {"error": wrong} if wrong else {})

    def log_message(self, format: str, *args: object) -> None:
        pass


def serve(review: Review, port: int, show: bool) -> int:
    handler = type("Here", (Handler,), {"review": review})
    try:
        server = http.server.ThreadingHTTPServer(("127.0.0.1", port), handler)
    except OSError:                     # taken: any other
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
    port = server.server_address[1]
    handler.hosts = (f"127.0.0.1:{port}", f"localhost:{port}")
    print(f"The page is at http://127.0.0.1:{port}/ (only from this computer). The button Done there ends this program, Control and C here too.", flush=True)
    print(f"Nothing is lost either way: verdicts and what you write are saved at once, in {', '.join(str(at) for at in [review.at, *review.sounds.found()] if at.is_dir())}.", flush=True)
    if show:
        threading.Timer(0.3, webbrowser.open, (f"http://127.0.0.1:{port}/",)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print()
    with review.lock, review.sounds.lock:       # what's being written is written to its end
        print(f"Everything is saved: {review.summary()}.", flush=True)
    return 0


def crop(review: Review, item: dict[str, Any], pin: dict[str, Any], to: Path) -> bool:
    """The place of a pin with a ring round it: in the original, and in the new picture beside it."""
    view = next((v for v in item["views"] if v["id"] == pin["view"]), None)
    if view is None or not shutil.which("magick"):
        return False
    new = view.get("new", {})
    fresh = [v["id"] for v in item.get("versions", []) if v["id"] in new and not v.get("old")]
    version = pin["version"] if pin["version"] in new else next(iter(fresh or new), None)
    width, height = pin["size"]
    across, down = (pin["x"] - width / 2) / height, pin["y"] / height
    command: list[str] = ["magick"]
    for name in (view.get("original"), new.get(version)):
        path = review.find(name) if name else None
        if path is None:
            continue
        size = subprocess.run(["magick", "identify", "-format", "%w %h ", str(path)], capture_output=True, text=True, check=True).stdout.split()
        wide, high = int(size[0]), int(size[1])
        side = round(AROUND * high)
        left, top = round(across * high + wide / 2 - side / 2), round(down * high - side / 2)
        command += ["(", str(path), "-background", "#14171a", "-extent", f"{side}x{side}{left:+d}{top:+d}", "+repage",
                    "-resize", f"{SIDE}x{SIDE}!", "-bordercolor", "#14171a", "-border", "4", ")"]
    middle = SIDE // 2 + 4
    rings = [f"circle {middle + n * (SIDE + 8)},{middle} {middle + n * (SIDE + 8)},{middle - 60}" for n in range(command.count("("))]
    if not rings:
        return False
    to.parent.mkdir(exist_ok=True)
    command += ["+append", "-fill", "none", "-stroke", "#ff3df2", "-strokewidth", "3", "-draw", " ".join(rings), str(to)]
    subprocess.run(command, check=True)
    return True


def again(review: Review) -> int:
    decided, written, good, unsaid = review.read(review.kept), review.read(review.written), [], []
    for item in review.items():
        number = str(round_of(item))
        verdict = decided.get(item["id"], {}).get(number, {})
        said = written.get(item["id"], {}).get(number, {})
        if verdict.get("what") != "change":
            if said:
                (good if verdict else unsaid).append(item["id"])
            continue
        print(f"{item['id']}\t{item['name']} ({item['group']}), round {number}")
        if said.get("note"):
            print("  note: " + " ".join(said["note"].split()))
        for which, pin in sorted(said.get("pins", {}).items(), key=lambda one: int(one[0])):
            on_model = "camera" in pin
            print(f"  pin {which}, view {pin['view']}, {'the original' if pin['version'] == 'original' else 'version ' + pin['version']}, "
                  + (f"{review_models.about_pin(pin)} of {pin['picture']}: " if on_model else f"at {pin['x']},{pin['y']} of {pin['picture']}: ")
                  + " ".join(pin["text"].split()))
            to = review.pin_picture(item["id"], number, which)
            if on_model:
                to = to.with_suffix(".jpg")
                print(f"    {to}" if to.is_file() else "    (no picture of the place was made)")
                continue
            print(f"    {to}" if crop(review, item, pin, to) else "    (no picture made of the place: is ImageMagick there, and the view still in the list?)")
        if not said:
            print("  nothing was written about it")
    sounds, decided, written = review.sounds.everything()
    for item in sounds:                 # the sound, the version heard last and the note, with tabs between
        name, number = item["id"].removeprefix(SOUND), str(round_of(item))
        verdict, said = decided.get(item["id"], {}).get(number, {}), written.get(item["id"], {}).get(number, {})
        if verdict.get("what") == "change":
            print(f"{name}\t{verdict['version'] or ''}\t{' '.join(said.get('note', '').split())}")
        elif said:
            (good if verdict else unsaid).append(name)
    for names, what in ((good, "Good, but something is written about them"), (unsaid, "No verdict yet, but something is written about them")):
        if names:
            print(f"{what} ({review.written.name}): {', '.join(names)}")
    return 0


def add(review: Review, files: list[str]) -> int:
    items: list[dict[str, Any]] = []
    for name in files:
        given = json.loads(sys.stdin.read() if name == "-" else Path(name).read_text())
        items += given if isinstance(given, list) else given["items"] if "items" in given else [given]
    if wrong := review.add(items):
        print(f"Nothing was put in: {wrong}")
        return 1
    print(f"{len(items)} put into {review.list}")
    return 0


def model(review: Review, name: str, folders: list[str], given: argparse.Namespace) -> int:
    """A new model put in, each folder a version of it."""
    name = name.upper()
    others = {i["id"]: i for i in review.items()}
    item: dict[str, Any] = {"id": given.id or f"{name}-model", "name": given.title or others.get(name, {}).get("name") or name,
                            "group": given.group or {"UCS": "UCS models", "LCB": "LC models", "EDB": "ED models"}.get(name[:3], "Models")}
    old = others.get(item["id"], {})
    item |= {key: old[key] for key in ("name", "group", "about", "known") if key in old and not getattr(given, "title" if key == "name" else key, None)}
    if given.about:
        item["about"] = given.about
    labels = [*given.label, *(f"Version {n + 1}" if len(folders) > 1 else "New" for n in range(len(given.label), len(folders)))]
    item["versions"] = [{"id": str(n + 1), "label": label} for n, label in enumerate(labels[:len(folders)])]
    meshes = [(name, "model", "In 3D"), (f"EDBB{name[3:]}", "building", "Being built")] if name.startswith("EDB") else [(name, "model", "In 3D")]
    views: list[dict[str, Any]] = []
    for mesh, view, label in [*meshes, (f"NEX{name}", "wreck", "Wreck")]:
        new = {}
        for n, folder in enumerate(folders):
            if not Path(folder).is_dir():
                print(f"There is no folder {folder}")
                return 1
            kept = review_models.keep_model(mesh, Path(folder), review.at / "models")
            if kept:
                new[str(n + 1)] = str(kept.relative_to(review.at))
            elif view == "model":
                print(f"There is no {mesh}.msh in {folder}")
                return 1
        if new:
            views.append({"id": view, "label": label, "kind": "model", "original": review_models.GAME + mesh, "new": new, "side": given.side})
    if not review.stamp(review_models.GAME + name):
        print(f"The game's files have no mesh {name}, or they aren't there ({review.models.game.root}): it's shown without an original")
    for view in views:
        if not review.stamp(view["original"]):
            del view["original"]
    if wrong := review.add([{**item, "views": views}]):
        print(f"Nothing was put in: {wrong}")
        return 1
    print(f"{item['id']} put into {review.list}: {', '.join(view['label'] for view in views)}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("words", nargs="*", metavar="[again|add|model|take] [DIR|NAME] [FILE|FOLDER...]")
    parser.add_argument("--port", type=int, default=2512)
    parser.add_argument("--no-open", action="store_true", help="don't show the page in the browser")
    parser.add_argument("--to", type=Path, metavar="DIR", help="for model: the review it's put in (default: scratch/art/review); for take: where the sounds go")
    of_model = parser.add_argument_group("for model")
    for key in ("title", "group", "about", "id"):
        of_model.add_argument(f"--{key}")
    of_model.add_argument("--label", action="append", default=[])
    of_model.add_argument("--side", type=float, default=45, metavar="DEGREES")
    parser.add_argument("--root", type=Path, help="game directory containing WDFiles for original models")
    arguments = parser.parse_args()
    if arguments.root:
        game.ORIG = arguments.root.resolve()
    words = list(arguments.words)
    command = words.pop(0) if words and words[0] in ("again", "add", "model", "take") else "serve"
    if command in ("add", "model") and len(words) < 2 or command == "take" and not arguments.to:
        parser.error("see --help")
    scratch = main_checkout() / "scratch"
    usual = scratch / "art/review"
    if command == "add":
        return add(Review(Path(words[0])), words[1:])
    if command == "model":
        return model(Review(arguments.to or usual), words[0], words[1:], arguments)

    given = [Path(word) for word in words]
    sounds = [at for at in given if review_sounds.is_list(at)]
    pictures = [at for at in given if at not in sounds]
    if len({at.resolve().name for at in sounds}) < len(sounds):
        parser.error("two directories with sounds have the same name")
    if len(pictures) > 1:
        parser.error("one directory for pictures at a time")
    # (only sounds: then there are none of the others)
    review = Review(pictures[0] if pictures else sounds[0] / "pictures" if sounds else usual,
                    sounds=(lambda: sounds) if given else lambda: [at for at in (scratch / "sounds").glob("review*") if review_sounds.is_list(at)])
    if command == "take":
        return review.sounds.take(arguments.to)
    if pictures and not review.list.is_file() or not review.everything()["items"]:
        print(f"There is nothing to look at or listen to yet: no {review.list}")
        return 1
    return again(review) if command == "again" else serve(review, arguments.port, not arguments.no_open)


if __name__ == "__main__":
    sys.exit(main())
