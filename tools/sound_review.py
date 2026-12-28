#!/usr/bin/env python3
"""Listening to several versions of the game's sounds side by side, and choosing (docs/PORT.md, "Sounds of the player's own").

  sound_review.py [DIR] [--port 2511] [--no-open]
                      a page in the browser, for this computer only. Each decision is
                      written to DIR/decisions.json at once, and what's written about a sound to
                      DIR/feedback.json, so stop and go on whenever: "Done" on the page ends the program,
                      Control and C as well
  sound_review.py again [DIR]          what is to be done again, with the notes: a list for the next round
  sound_review.py take [DIR] --to DIR  the versions that were taken, copied to where the game
                      finds them: Sounds in the player's directory. Several of one sound get the
                      names that have the game play them in turn: name.wav, name.2.wav and so on

DIR (default: scratch/sounds/review of the main checkout) has list.json and the files it names:
  {"versions": [{"id": "now", "label": "As it is", "own": false}, ...],
   "sounds": [{"id": "Sht/name", "kind": "Shots", "faction": "ED", "about": "...", "loop": false,
               "files": {"now": "files/now/Sht/name.wav", ...}}, ...]}
A version with "own" false needs no file in the game: choosing it keeps the original, and
choosing it with others has it take its turn.

The sounds are the game's or made from it: DIR stays out of the repository (tools/guard.py)."""
from __future__ import annotations

import argparse
import http.server
import json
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
PAGE = Path(__file__).with_name("sound_review.html")
MOST = 1 << 16                          # bytes of a decision, or of what's written


def main_checkout() -> Path:
    """The repository's own directory, from a worktree as well: scratch/ is there."""
    found = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                           capture_output=True, text=True, check=False).stdout.strip()
    return Path(found).parent if found else ROOT


class Review:
    """The list, and what has been decided."""

    def __init__(self, directory: Path) -> None:
        self.at = directory.resolve()
        self.lock = threading.Lock()
        self.kept = self.at / "decisions.json"
        self.written = self.at / "feedback.json"

    def listed(self) -> dict[str, Any]:
        return json.loads((self.at / "list.json").read_text())

    def decisions(self) -> dict[str, dict[str, Any]]:
        every = json.loads(self.kept.read_text()) if self.kept.exists() else {}
        for one in every.values():      # (they had one version each once)
            if "version" in one:
                one["versions"] = [one.pop("version")]
        return every

    def feedback(self) -> dict[str, dict[str, Any]]:
        return json.loads(self.written.read_text()) if self.written.exists() else {}

    def summary(self) -> str:
        """How far it is, in a few words."""
        decided, sounds = self.decisions(), self.listed()["sounds"]
        said = [decided[sound["id"]]["what"] for sound in sounds if sound["id"] in decided]
        return f"{len(said)} of {len(sounds)} decided, {said.count('again')} of them to be done again"

    def file(self, name: str) -> Path | None:
        """A file the list names, and no other."""
        if not any(name in sound["files"].values() for sound in self.listed()["sounds"]):
            return None
        path = (self.at / name).resolve()
        return path if path.is_relative_to(self.at) and path.is_file() else None

    def decide(self, asked: dict[str, Any]) -> str | None:
        """One decision kept, or taken back; what's wrong with it otherwise."""
        listed = self.listed()
        sound = next((s for s in listed["sounds"] if s["id"] == asked.get("sound")), None)
        if sound is None:
            return "there is no such sound"
        what, version, note = asked.get("what"), asked.get("version"), asked.get("note", "")
        versions = asked.get("versions", [version])
        if what not in ("take", "original", "again", "open") or not isinstance(note, str):
            return "that is no decision"
        if what == "take" and not (isinstance(versions, list) and versions and all(v in sound["files"] for v in versions)):
            return "there is no such version"
        own = {v["id"] for v in listed["versions"] if v.get("own", True)}
        if what == "take" and own.isdisjoint(versions):
            what = "original"
        with self.lock:
            every = self.decisions()
            if what == "open":
                every.pop(sound["id"], None)
            else:
                every[sound["id"]] = {"what": what, "note": note.strip(), "blind": bool(asked.get("blind")),
                                      "when": time.strftime("%Y-%m-%d %H:%M:%S")}
                if what == "take":
                    every[sound["id"]]["versions"] = [v["id"] for v in listed["versions"] if v["id"] in versions]
                if what == "again" and version in sound["files"]:
                    every[sound["id"]]["heard"] = version
            self.put(self.kept, every)
        return None

    def write(self, asked: dict[str, Any]) -> str | None:
        """What's written about a sound, kept beside the decision: none is needed for it. Empty takes it away."""
        sound = next((s for s in self.listed()["sounds"] if s["id"] == asked.get("sound")), None)
        text, letters = asked.get("text"), asked.get("letters")
        if sound is None:
            return "there is no such sound"
        if not isinstance(text, str) or not (letters is None or isinstance(letters, list) and set(letters) <= set(sound["files"])):
            return "that is no feedback"
        with self.lock:
            every = self.feedback()
            if text.strip():
                every[sound["id"]] = {"text": text.strip(), "when": time.strftime("%Y-%m-%d %H:%M:%S")}
                if letters:             # the names were hidden: which version A, B and so on were
                    every[sound["id"]]["letters"] = letters
            else:
                every.pop(sound["id"], None)
            self.put(self.written, every)
        return None

    @staticmethod
    def put(path: Path, every: dict[str, dict[str, Any]]) -> None:
        """Whole, or as it was."""
        new = path.with_suffix(".new")
        with new.open("w") as f:
            json.dump(every, f, indent=1, sort_keys=True, ensure_ascii=False)
            f.flush()
            os.fsync(f.fileno())
        new.replace(path)


class Handler(http.server.BaseHTTPRequestHandler):
    review: Review
    hosts: tuple[str, ...]
    protocol_version = "HTTP/1.1"

    def answer(self, status: int, data: bytes, kind: str) -> None:
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        # Nothing from anywhere else, whatever the page says
        self.send_header("Content-Security-Policy", "default-src 'none'; connect-src 'self'; script-src 'unsafe-inline'; "
                                                    "style-src 'unsafe-inline'; img-src data:; frame-ancestors 'none'")
        self.end_headers()
        self.wfile.write(data)

    def say(self, status: int, what: object) -> None:
        self.answer(status, json.dumps(what).encode(), "application/json")

    def from_here(self) -> bool:
        """Asked by our own page: another site's could name this address as well."""
        origin = self.headers.get("Origin")
        return self.headers.get("Host") in self.hosts and (origin is None or urlsplit(origin).netloc in self.hosts)

    def do_GET(self) -> None:
        path = unquote(urlsplit(self.path).path)
        if not self.from_here():
            self.say(403, {"error": "not from here"})
        elif path == "/":
            self.answer(200, PAGE.read_bytes(), "text/html; charset=utf-8")
        elif path == "/list":
            self.say(200, {**self.review.listed(), "decisions": self.review.decisions(), "feedback": self.review.feedback()})
        elif path.startswith("/file/") and (file := self.review.file(path.removeprefix("/file/"))):
            self.answer(200, file.read_bytes(), "audio/wav")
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
        wrong = keep(asked) if keep and isinstance(asked, dict) else "that is no decision"
        self.say(400 if wrong else 200, {"error": wrong} if wrong else
                 {"decisions": self.review.decisions(), "feedback": self.review.feedback()})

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
    print(f"The sounds are at http://127.0.0.1:{port}/ (only from this computer). The button Done there ends this program, Control and C here too.", flush=True)
    print(f"Nothing is lost either way: what you choose is saved at once in {review.kept}, what you write in {review.written.name} beside it.", flush=True)
    if show:
        threading.Timer(0.3, webbrowser.open, (f"http://127.0.0.1:{port}/",)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print()
    with review.lock:                   # what's being written is written to its end
        print(f"Everything is saved: {review.summary()}.", flush=True)
    return 0


def again(review: Review) -> int:
    written = review.feedback()
    for sound, one in review.decisions().items():
        if one["what"] == "again":
            note = " ".join((written[sound]["text"] if sound in written else one["note"]).split())
            print(f"{sound}\t{one.get('heard', '')}\t{note}")
    return 0


def take(review: Review, to: Path) -> int:
    listed, decided, count = review.listed(), review.decisions(), 0
    own = {v["id"] for v in listed["versions"] if v.get("own", True)}
    for sound in listed["sounds"]:
        one = decided.get(sound["id"])
        if not one or one["what"] != "take":
            continue
        # Without a file of the plain name the game's own takes its turn
        first = 1 if own.issuperset(one["versions"]) else 2
        made = []
        for number, version in enumerate((v for v in one["versions"] if v in own), first):
            target = to / (f"{sound['id']}.wav" if number == 1 else f"{sound['id']}.{number}.wav")
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(review.at / sound["files"][version], target)
            made.append(target)
        count += len(made)
        at = to / sound["id"]
        for other in sorted({at.with_name(at.name + ".wav"), *at.parent.glob(f"{at.name}.*.wav")} - set(made)):
            if other.exists():
                print(f"{other} isn't one of those taken, but the game plays it: delete it if it's from before")
    print(f"{count} copied to {to}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("words", nargs="*", metavar="[again|take] [DIR]")
    parser.add_argument("--port", type=int, default=2511)
    parser.add_argument("--no-open", action="store_true", help="don't show the page in the browser")
    parser.add_argument("--to", type=Path)
    arguments = parser.parse_args()
    words = list(arguments.words)
    command = words.pop(0) if words and words[0] in ("again", "take") else "serve"
    if len(words) > 1 or (command == "take") != (arguments.to is not None):
        parser.error("see --help")
    review = Review(Path(words[0]) if words else main_checkout() / "scratch/sounds/review")
    if not (review.at / "list.json").is_file():
        print(f"There is nothing to listen to yet: no {review.at / 'list.json'}")
        return 1
    if command == "again":
        return again(review)
    if command == "take":
        return take(review, arguments.to)
    return serve(review, arguments.port, not arguments.no_open)


if __name__ == "__main__":
    sys.exit(main())
