"""The sounds in the review page (tools/review.py): several versions of each side by side, and what's chosen among them.

A directory with sounds has list.json and the files it names:
  {"versions": [{"id": "now", "label": "As it is", "own": false}, ...],
   "sounds": [{"id": "Sht/name", "kind": "Shots", "faction": "ED", "about": "...", "loop": false,
               "files": {"now": "files/now/Sht/name.wav", ...}}, ...]}
A version with "own" false needs no file in the game: choosing it keeps the original, and choosing it with others has
it take its turn. What's decided is in decisions.json there, {sound: {"what": "take", "original" or "again", "versions",
"heard", "note", "when"}}, what's written about a sound in feedback.json, {sound: {"text", "letters", "when"}}.

A sound that's in several directories has as many rounds, in the order in which their lists were made: the page shows the newest
and what was said in the one before, and only the newest counts."""
from __future__ import annotations

import json
import shutil
import threading
import time
from collections.abc import Callable
from pathlib import Path
from typing import Any

SOUND = "sounds/"                       # begins the page's names of the sounds and of their files


def is_list(at: Path) -> bool:
    """A directory with sounds to listen to, not one with pictures."""
    return (at / "list.json").is_file() and "sounds" in json.loads((at / "list.json").read_text())


class Sounds:
    """One directory: its list, and what has been decided."""

    def __init__(self, directory: Path, put: Callable[[Path, dict[str, Any]], None]) -> None:
        self.at = directory.resolve()
        self.put = put
        self.kept = self.at / "decisions.json"
        self.written = self.at / "feedback.json"

    def listed(self) -> dict[str, Any]:
        return json.loads((self.at / "list.json").read_text())

    def sound(self, name: str) -> dict[str, Any] | None:
        return next((s for s in self.listed()["sounds"] if s["id"] == name), None)

    def decisions(self) -> dict[str, dict[str, Any]]:
        every = json.loads(self.kept.read_text()) if self.kept.exists() else {}
        for one in every.values():      # (they had one version each once)
            if "version" in one:
                one["versions"] = [one.pop("version")]
        return every

    def feedback(self) -> dict[str, dict[str, Any]]:
        return json.loads(self.written.read_text()) if self.written.exists() else {}

    def own(self) -> set[str]:
        return {v["id"] for v in self.listed()["versions"] if v.get("own", True)}

    def verdict(self, name: str) -> dict[str, Any] | None:
        """What was decided about a sound, in the words the page has for everything: "version" is the one heard last, or the first of those taken."""
        one, sound = self.decisions().get(name), self.sound(name)
        if one is None or sound is None:
            return None
        if one["what"] == "again":
            return {"what": "change", "when": one.get("when"), "version": one.get("heard")}
        versions = one.get("versions") or [v["id"] for v in self.listed()["versions"] if v["id"] in sound["files"] and not v.get("own", True)][:1]
        return {"what": "good", "when": one.get("when"), "version": versions[0] if versions else None, "versions": versions}

    def said(self, name: str) -> dict[str, Any] | None:
        text = self.feedback().get(name, {}).get("text") or self.decisions().get(name, {}).get("note")
        return {"note": text} if text else None

    def decide(self, name: str, asked: dict[str, Any]) -> str | None:
        """One decision kept, or taken back; what's wrong with it otherwise."""
        sound, what, version = self.sound(name), asked.get("what"), asked.get("version")
        versions = asked.get("versions", [version])
        if sound is None:
            return "there is no such sound"
        if what not in ("good", "change", "open"):
            return "that is no verdict"
        if what == "good" and not (isinstance(versions, list) and versions and all(isinstance(v, str) and v in sound["files"] for v in versions)):
            return "there is no such version"
        every = self.decisions()
        if what == "open":
            every.pop(name, None)
        else:
            one: dict[str, Any] = {"what": "again" if what == "change" else "take", "note": "",
                                   "blind": bool(asked.get("blind")), "when": time.strftime("%Y-%m-%d %H:%M:%S")}
            if what == "change" and version in sound["files"]:
                one["heard"] = version
            if what == "good":
                one["versions"] = [v["id"] for v in self.listed()["versions"] if v["id"] in versions]
                if self.own().isdisjoint(versions):
                    one["what"] = "original"
            every[name] = one
        self.put(self.kept, every)
        return None

    def write(self, name: str, asked: dict[str, Any]) -> str | None:
        """What's written about a sound, kept beside the decision: none is needed for it. Empty takes it away."""
        sound, text, letters = self.sound(name), asked.get("note"), asked.get("letters")
        if sound is None:
            return "there is no such sound"
        if not isinstance(text, str) or not (letters is None or isinstance(letters, list) and all(isinstance(v, str) and v in sound["files"] for v in letters)):
            return "that is no feedback"
        every = self.feedback()
        if text.strip():
            every[name] = {"text": text.strip(), "when": time.strftime("%Y-%m-%d %H:%M:%S")}
            if letters:                 # the names were hidden: which version A, B and so on were
                every[name]["letters"] = letters
        else:
            every.pop(name, None)
            decided = self.decisions()
            if decided.get(name, {}).get("note"):       # (from when it was kept there too)
                decided[name]["note"] = ""
                self.put(self.kept, decided)
        self.put(self.written, every)
        return None


class Rounds:
    """All the directories with sounds, those with the oldest lists first. found: asked anew each time, so new ones show up."""

    def __init__(self, found: Callable[[], list[Path]], put: Callable[[Path, dict[str, Any]], None]) -> None:
        self.found, self.put = found, put
        self.lock = threading.Lock()

    def every(self) -> list[Sounds]:
        return sorted((Sounds(at, self.put) for at in self.found()), key=lambda one: ((one.at / "list.json").stat().st_mtime_ns, str(one.at)))

    def of(self, name: str) -> list[Sounds]:
        """The rounds of one sound."""
        return [one for one in self.every() if one.sound(name)]

    def everything(self) -> tuple[list[dict[str, Any]], dict[str, Any], dict[str, Any]]:
        """The sounds as the page has all it shows: the items, the decisions and the feedback, by their rounds."""
        items: dict[str, dict[str, Any]] = {}
        decisions: dict[str, Any] = {}
        feedback: dict[str, Any] = {}
        for one in self.every():
            listed = one.listed()
            for sound in listed["sounds"]:
                item = SOUND + sound["id"]
                number = items[item]["round"] + 1 if item in items else 1
                files = {v: f"{SOUND}{one.at.name}/{name}" for v, name in sound["files"].items()}
                items[item] = {"id": item, "name": sound["id"].rpartition("/")[2], "about": sound.get("about", ""), "round": number, "loop": bool(sound.get("loop")),
                               "group": "Sounds: " + ", ".join(filter(None, (sound.get("kind"), sound.get("faction")))),
                               "versions": [{"id": v["id"], "label": v["label"], "old": not v.get("own", True)} for v in listed["versions"] if v["id"] in files],
                               "views": [{"id": "sound", "label": "Sound", "kind": "sound", "new": files}]}
                if verdict := one.verdict(sound["id"]):
                    decisions.setdefault(item, {})[str(number)] = verdict
                if said := one.said(sound["id"]):
                    feedback.setdefault(item, {})[str(number)] = said
        return list(items.values()), decisions, feedback

    def file(self, name: str) -> Path | None:
        """A file one of the lists names, and no other."""
        where, _, inside = name.removeprefix(SOUND).partition("/")
        for one in self.every():
            if one.at.name == where and any(inside in sound["files"].values() for sound in one.listed()["sounds"]):
                path = (one.at / inside).resolve()
                return path if path.is_relative_to(one.at) and path.is_file() else None
        return None

    def keep(self, asked: dict[str, Any], writes: bool) -> str | None:
        """A verdict, or what's written, kept with the round it's about."""
        name, number = asked["item"].removeprefix(SOUND), asked.get("round")
        with self.lock:
            rounds = self.of(name)
            if type(number) is not int or not 1 <= number <= len(rounds):
                return "there is no such sound"
            one = rounds[number - 1]
            return one.write(name, asked) if writes else one.decide(name, asked)

    def newest(self) -> dict[str, Sounds]:
        """Each sound's last round."""
        return {sound["id"]: one for one in self.every() for sound in one.listed()["sounds"]}

    def take(self, to: Path) -> int:
        """The versions that were taken, copied to where the game finds them."""
        count = 0
        for name, one in self.newest().items():
            decided, sound, own = one.decisions().get(name), one.sound(name), one.own()
            if not decided or not sound or decided["what"] != "take":
                continue
            # Without a file of the plain name the game's own takes its turn
            first = 1 if own.issuperset(decided["versions"]) else 2
            made = []
            for number, version in enumerate((v for v in decided["versions"] if v in own), first):
                target = to / (f"{name}.wav" if number == 1 else f"{name}.{number}.wav")
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(one.at / sound["files"][version], target)
                made.append(target)
            count += len(made)
            at = to / name
            for other in sorted({at.with_name(at.name + ".wav"), *at.parent.glob(f"{at.name}.*.wav")} - set(made)):
                if other.exists():
                    print(f"{other} isn't one of those taken, but the game plays it: delete it if it's from before")
        print(f"{count} copied to {to}")
        return 0
