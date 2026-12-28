#!/usr/bin/env python3
"""Looking at new pictures of the game's things beside the original's, and saying what's wrong (docs/PORT.md, "Looking at new pictures").

  picture_review.py [DIR] [--port 2512] [--no-open]
                      a page in the browser, for this computer only. Each verdict is written to
                      DIR/decisions.json at once, and what's written about a picture to
                      DIR/feedback.json, so stop and go on whenever: "Done" on the page ends the program,
                      Control and C as well. New items show up by themselves
  picture_review.py again [DIR]        what is to be changed, with the notes, and for each pin a
                      picture DIR/again/ITEM-rROUND-pPIN.png: the place in the original at the left,
                      in the new picture at the right (needs ImageMagick)
  picture_review.py add DIR FILE...    puts items into DIR/list.json (made if it isn't there), each
                      FILE one item, a list of them, or {"items": [...]}; - reads standard input.
                      An item that's there already is replaced. If something was decided or written about
                      it, that begins its next round: the notes so far are shown beside the
                      new pictures, and it's asked for anew

DIR (default: scratch/art/review of the main checkout) has list.json:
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
"round" (1 if it isn't there) and a view's "last" (the pictures of the round before) are written by add.

decisions.json: {item: {round: {"what": "good" or "change", "version": "1", "when": ...}}}
feedback.json:  {item: {round: {"note": "...", "pins": {number: {"view", "version" (or "original"),
                 "x", "y" (in the picture's own pixels), "size", "picture", "text", "when"}}}}}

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
from pathlib import Path
from typing import Any
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parent.parent
PAGE = Path(__file__).with_name("picture_review.html")
MOST = 1 << 16                          # bytes of a verdict, or of what's written
KINDS = {".png": "image/png", ".jpg": "image/jpeg", ".jpeg": "image/jpeg", ".webp": "image/webp"}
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


class Review:
    """The list, and what has been said about it."""

    def __init__(self, directory: Path, art: Path | None = None) -> None:
        self.at = directory.resolve()
        self.art = (art or main_checkout() / "scratch/art").resolve()
        self.lock = threading.Lock()
        self.list = self.at / "list.json"
        self.kept = self.at / "decisions.json"
        self.written = self.at / "feedback.json"
        self.making = threading.Semaphore(4)

    @staticmethod
    def read(path: Path) -> dict[str, Any]:
        return json.loads(path.read_text()) if path.exists() else {}

    def items(self) -> list[dict[str, Any]]:
        return self.read(self.list).get("items", [])

    def find(self, name: str) -> Path | None:
        """A picture's file, wherever it may lie."""
        for start in (self.at, self.art):
            path = (start / name).resolve()
            if (path.is_relative_to(self.at) or path.is_relative_to(self.art)) and path.suffix.lower() in KINDS and path.is_file():
                return path
        return None

    def file(self, name: str) -> Path | None:
        """A picture the list names, and no other."""
        named = any(name in pictures_of(view) for item in self.items() for view in item["views"])
        return self.find(name) if named else None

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
        items = self.items()
        stamps = {name: path.stat().st_mtime_ns // 1000 for item in items for view in item["views"] for name in pictures_of(view)
                  if (path := self.find(name))}
        return {"items": items, "stamps": stamps, "decisions": self.read(self.kept), "feedback": self.read(self.written)}

    def summary(self) -> str:
        """How far it is, in a few words."""
        decided = self.read(self.kept)
        said = [decided.get(item["id"], {}).get(str(round_of(item)), {}).get("what") for item in self.items()]
        return f"{said.count('good')} good, {said.count('change')} to change" + (f", {said.count(None)} still to look at" if None in said else "")

    def asked_about(self, asked: dict[str, Any]) -> tuple[dict[str, Any], str] | None:
        """The item, and its round: an earlier one too, if somebody still had that before them."""
        item = next((i for i in self.items() if i["id"] == asked.get("item")), None)
        number = asked.get("round")
        return (item, str(number)) if item and type(number) is int and 1 <= number <= round_of(item) else None

    def decide(self, asked: dict[str, Any]) -> str | None:
        """One verdict kept, or taken back; what's wrong with it otherwise."""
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
        given = [pin.get("x"), pin.get("y"), *(size if isinstance(size, list) else [])]
        if view is None or not (version == "original" or version in versions_of(item)) or not isinstance(text, str) or not text.strip():
            return "that is no pin"
        place = [round(n) for n in given if isinstance(n, int | float) and math.isfinite(n) and 0 <= n < 1e6]
        if len(place) != 4 or len(given) != 4 or not all(place[2:]):
            return "that is no place in a picture"
        picture = view.get("original") if version == "original" else view.get("new", {}).get(version)
        x, y, width, height = place
        return {"view": view["id"], "version": version, "x": x, "y": y, "size": [width, height], "picture": picture, "text": text.strip(), "when": now()}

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
        views = item.get("views")
        if not isinstance(views, list) or not views:
            return f"{item['id']} has no views"
        for view in views:
            if not isinstance(view, dict) or not view.get("id") or not view.get("label") or not pictures_of(view):
                return f"{item['id']}: a view needs id, label and a picture"
            if strange := set(view.get("new", {})) - set(versions_of(item)):
                return f"{item['id']}: {', '.join(sorted(strange))} isn't among its versions"
            for name in pictures_of(view):
                if not self.find(name):
                    return f"{item['id']}: no picture {name} below {self.at} or {self.art}"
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
        self.send_header("Content-Security-Policy", "default-src 'none'; connect-src 'self'; script-src 'unsafe-inline'; "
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
        elif where == "list" and not name:
            self.say(200, self.review.everything())
        elif where in ("picture", "small") and (file := self.review.file(name)):
            file = self.review.small(file) if where == "small" else file
            self.answer(200, file.read_bytes(), KINDS[file.suffix.lower()], keep=True)
        else:
            self.say(404, {"error": "there is no such file"})

    def do_POST(self) -> None:
        size = int(self.headers.get("Content-Length") or 0)
        if not self.from_here() or self.headers.get("Content-Type") != "application/json" or not 0 < size <= MOST:
            self.close_connection = True
            self.say(403, {"error": "not from here"})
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
    print(f"The pictures are at http://127.0.0.1:{port}/ (only from this computer). The button Done there ends this program, Control and C here too.", flush=True)
    print(f"Nothing is lost either way: verdicts are saved at once in {review.kept}, what you write in {review.written.name} beside it.", flush=True)
    if show:
        threading.Timer(0.3, webbrowser.open, (f"http://127.0.0.1:{port}/",)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print()
    with review.lock:                   # what's being written is written to its end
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
            print(f"  pin {which}, view {pin['view']}, {'the original' if pin['version'] == 'original' else 'version ' + pin['version']}, "
                  f"at {pin['x']},{pin['y']} of {pin['picture']}: " + " ".join(pin["text"].split()))
            to = review.at / "again" / f"{''.join(c if c.isalnum() or c in '-_' else '_' for c in item['id'])}-r{number}-p{which}.png"
            print(f"    {to}" if crop(review, item, pin, to) else "    (no picture made of the place: is ImageMagick there, and the view still in the list?)")
        if not said:
            print("  nothing was written about it")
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


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("words", nargs="*", metavar="[again|add] [DIR] [FILE...]")
    parser.add_argument("--port", type=int, default=2512)
    parser.add_argument("--no-open", action="store_true", help="don't show the page in the browser")
    arguments = parser.parse_args()
    words = list(arguments.words)
    command = words.pop(0) if words and words[0] in ("again", "add") else "serve"
    if (len(words) < 2) if command == "add" else (len(words) > 1):
        parser.error("see --help")
    review = Review(Path(words[0]) if words else main_checkout() / "scratch/art/review")
    if command == "add":
        return add(review, words[1:])
    if not review.list.is_file():
        print(f"There is nothing to look at yet: no {review.list}")
        return 1
    return again(review) if command == "again" else serve(review, arguments.port, not arguments.no_open)


if __name__ == "__main__":
    sys.exit(main())
