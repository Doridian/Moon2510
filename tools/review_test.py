#!/usr/bin/env python3
"""tools/review.py tried with a list and files made up here: what's said is kept, a new round begins when it should,
and nobody else is answered."""
import argparse
import base64
import contextlib
import http.client
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import zlib
from pathlib import Path
from typing import Any
from urllib.parse import quote

sys.path.insert(0, str(Path(__file__).resolve().parent))
import msh  # noqa: E402
import review as page_review  # noqa: E402
import tex  # noqa: E402


def png(width: int, height: int) -> bytes:
    def part(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\0" + bytes(c for x in range(width) for c in (x * 255 // width, y * 255 // height, 90)) for y in range(height))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b"")


def mesh(texture: str) -> bytes:
    """One face with a texture, one tile wide."""
    corners = [(0, 0, 0, 0, 0, 1, 0, 0), (1, 0, 0, 0, 0, 1, 1, 0), (0, 1, 0, 0, 0, 1, 0, 1), (0,) * 8]
    block = b"".join(struct.pack("<4f", *(c[part] for c in corners)) for part in range(8)) + bytes(msh.VERTEX_BLOCK - 128)
    node = msh.Node(3, block, 0, f"Textures\\{texture}.tex".encode(), [struct.pack("<4H", 0, 1, 2, 3), b"", b"", b""], 0, bytes(12), 0, 0)
    return msh.pack(msh.Mesh(bytes(msh.HEADER - 8), 0, [node]))


def models(made: Path) -> None:
    """New models put in: copied with their textures, served by their names, pins kept with their place."""
    folder, review = made / "new", page_review.Review(made / "models", made / "nowhere")
    review.models.game.root = made / "nowhere"      # (as where the game isn't)
    (folder / "meshes").mkdir(parents=True)
    (folder / "meshes/thing.msh").write_bytes(mesh("Paint"))
    paint = tex.Image(tex.IMAGE | tex.WIDTH | tex.HEIGHT, tex.RGBA8888, 4, 4, data=bytes(64))
    (folder / "paint.tex").write_bytes(tex.Texture(tex.COUNTS[1], (1, 2, 1), [paint, paint]).pack())
    for n in range(4):
        (folder / f"PAINT_{n:03}.png").write_bytes(png(4 + n, 4))
    (folder / "other.png").write_bytes(png(4, 4))
    given = argparse.Namespace(id=None, title=None, group=None, about="a thing", label=[], side=45.0)
    told = io.StringIO()
    with contextlib.redirect_stdout(told):
        assert page_review.model(review, "THING", [str(folder)], given) == 0
        assert page_review.model(review, "NONE", [str(folder)], given) == 1 and page_review.model(review, "THING", [str(made / "none")], given) == 1
    [one] = review.items()
    [view] = one["views"]
    name = view["new"]["1"]
    assert one["id"] == "THING-model" and view["kind"] == "model" and "original" not in view and review.stamp(name)
    assert {p.name for p in (review.at / name).parent.iterdir()} == {"thing.msh", "paint.tex", *(f"PAINT_{n:03}.png" for n in range(4))}
    shown = json.loads(review.models.everything(name) or b"")
    assert shown["textures"]["paint"]["states"] == 2
    corners = struct.unpack("<24f", base64.b64decode(shown["nodes"][0]["corners"]))
    assert shown["nodes"][0]["texture"] == "paint" and corners[8:16] == (1, 0, 0, 0, 0, 1, 1, 0)
    assert review.models.image(name, "paint", 2) == png(6, 4) and review.models.image(name, "paint", 9) is None and review.models.image(name, "other", 0) is None

    pin = {"view": "model", "version": "1", "node": 0, "texture": "paint", "place": [.25, -.25, 0], "local": [.25, .25, 0], "state": 1, "frame": 0,
           "camera": {"turn": 45, "tilt": 44.4, "zoom": 1, "x": 0, "y": 0, "z": 0}, "text": "a hole"}
    asked = {"item": "THING-model", "round": 1, "number": 1}
    assert review.write({**asked, "pin": pin}) is None
    assert review.write({**asked, "pin": {**pin, "hideGround": True}}) is None
    assert review.read(review.written)["THING-model"]["1"]["pins"]["1"]["hideGround"] is True
    for wrong in ({"place": [1, 2]}, {"camera": {"turn": 45}}, {"camera": None}, {"node": "0"}, {"local": [1, 2, float("nan")]}, {"texture": None}):
        assert review.write({**asked, "pin": {**pin, **wrong}}), wrong
    picture = b"\xff\xd8\xff made up"
    assert review.keep_picture("/pin", {"item": "THING-model", "round": "1", "number": "1"}, picture) is None and review.keep_picture("/small", {"model": name}, picture) is None
    for where, about, data in (("/pin", {"item": "none", "round": "1", "number": "1"}, picture), ("/pin", {"item": "THING-model", "round": "1", "number": "../1"}, picture),
                               ("/small", {"model": "../../outside.png"}, picture), ("/small", {"model": name}, png(1, 1)), ("/else", {"model": name}, picture)):
        assert review.keep_picture(where, about, data), (where, about)
    assert review.small_model(name).is_file() and review.decide({"item": "THING-model", "round": 1, "what": "change"}) is None
    told = io.StringIO()
    with contextlib.redirect_stdout(told):
        page_review.again(review)
        (folder / "meshes/thing.msh").write_bytes(mesh("Other"))
        assert page_review.model(review, "THING", [str(folder)], given) == 0
    assert "x 0.250, y -0.250" in told.getvalue() and "THING-model-r1-p1.jpg" in told.getvalue(), told.getvalue()
    [one] = review.items()
    assert one["round"] == 2 and one["about"] == "a thing" and one["views"][0]["last"] == {"1": name} != one["views"][0]["new"]


def item(name: str, new: str) -> dict[str, object]:
    return {"id": name, "name": name.title(), "group": "Things",
            "views": [{"id": "front", "label": "Front", "original": "things/original.png", "new": {"1": new}}, {"id": "back", "label": "Back", "original": "own.png"}]}


FILES = {name: {of: f"files/{of}/{name}.wav" for of in ("now", "new", "other")} for name in ("one", "two", "three")}
SOUNDS: dict[str, Any] = {"versions": [{"id": "now", "label": "As it is", "own": False}, {"id": "new", "label": "New"}, {"id": "other", "label": "Other"}],
                          "sounds": [{"id": f"Sht/{name}", "kind": "Shots", "faction": "", "about": "", "loop": False, "files": files} for name, files in FILES.items()]}


def sounds(made: Path) -> None:
    """The sounds' part, over two directories: each round is kept in its own, in the form it had before there was one page for all."""
    at, later = made / "sounds-1", made / "sounds-2"
    for where, names in ((at, FILES), (later, {"three": FILES["three"]})):
        for files in names.values():
            for name in files.values():
                (where / name).parent.mkdir(parents=True, exist_ok=True)
                (where / name).write_bytes(f"{where.name} {name}".encode())
        (where / "list.json").write_text(json.dumps({**SOUNDS, "sounds": [one for one in SOUNDS["sounds"] if one["id"].removeprefix("Sht/") in names]}))
    os.utime(at / "list.json", (1, 1))
    os.utime(later / "list.json", (2, 2))
    (made / "outside.wav").write_bytes(b"not to be had")
    before = {"Sht/three": {"what": "original", "note": "", "blind": False, "when": "2026-12-26 20:00:00"}, "Sht/two": {"what": "again", "note": " less hiss ", "heard": "new"},
              "Sht/one": {"what": "take", "version": "other"}}          # (as it was when each had one version)
    (at / "decisions.json").write_text(json.dumps(before))
    assert not page_review.review_sounds.is_list(made) and page_review.review_sounds.is_list(at)
    review = page_review.Review(made / "none", made / "none", lambda: [later, at])

    def kept() -> dict[str, dict[str, object]]:
        return json.loads((at / "decisions.json").read_text())

    def say(name: str, what: str, number: int = 1, **more: object) -> str | None:
        return review.decide({"item": f"sounds/Sht/{name}", "round": number, "what": what, **more})

    def write(name: str, text: object, number: int = 1, **more: object) -> str | None:
        return review.write({"item": f"sounds/Sht/{name}", "round": number, "note": text, **more})

    every = review.everything()
    assert {one["id"]: one["round"] for one in every["items"]} == {"sounds/Sht/one": 1, "sounds/Sht/two": 1, "sounds/Sht/three": 2}
    assert every["decisions"]["sounds/Sht/one"]["1"]["versions"] == ["other"] and every["decisions"]["sounds/Sht/three"] == {
        "1": {"what": "good", "when": "2026-12-26 20:00:00", "version": "now", "versions": ["now"]}}, "an earlier round's verdict"
    assert every["feedback"]["sounds/Sht/two"]["1"]["note"] == " less hiss " and kept() == before, "looking changed something"
    assert review.summary() == "1 good, 1 to change, 1 still to listen to"
    file = review.sounds.file("sounds/sounds-2/files/new/three.wav")
    assert file and file.read_text() == "sounds-2 files/new/three.wav"
    for wrong in ("sounds/sounds-2/files/new/one.wav", "sounds/sounds-1/list.json", "sounds/sounds-1/../outside.wav", "sounds/none/files/new/one.wav"):
        assert review.sounds.file(wrong) is None, wrong

    assert say("two", "change", version="new") is None and say("one", "good", versions=["now"]) is None
    assert say("four", "good", versions=["new"]) and say("one", "good", versions=["none"]) and say("one", "good", versions=[]) and say("one", "good", versions=[["new"]])
    assert say("one", "burn") and say("one", "good", 2, versions=["new"]) and say("one", "good", 0, versions=["new"])
    assert {name: one["what"] for name, one in kept().items()} == {"Sht/one": "original", "Sht/two": "again", "Sht/three": "original"}
    assert write("one", " too bright\nat the end ") is None and write("two", "B is best", letters=["new", "now"]) is None
    assert write("four", "none") and write("one", 5) and write("one", "x", letters=["none"]) and write("one", "x", letters=[["new"]])
    said = json.loads((at / "feedback.json").read_text())
    assert said["Sht/one"]["text"] == "too bright\nat the end" and said["Sht/two"]["letters"] == ["new", "now"]
    assert write("one", " ") is None and list(json.loads((at / "feedback.json").read_text())) == ["Sht/two"]
    told = io.StringIO()
    with contextlib.redirect_stdout(told):
        page_review.again(review)
    assert told.getvalue() == "Sht/two\tnew\tB is best\n", told.getvalue()

    # Several: in the list's order, and with the original none has the plain name. Only the last round counts
    assert say("one", "good", versions=["other", "new"]) is None and say("two", "good", versions=["new", "now", "other"]) is None
    assert kept()["Sht/two"]["versions"] == ["now", "new", "other"]
    assert say("three", "good", versions=["new"]) is None and say("three", "good", 2, versions=["other"], blind=True) is None
    assert json.loads((later / "decisions.json").read_text())["Sht/three"]["blind"] is True and kept()["Sht/three"]["versions"] == ["new"]
    with contextlib.redirect_stdout(io.StringIO()):
        assert review.sounds.take(made / "Sounds") == 0
    assert {f.name: f.read_text() for f in (made / "Sounds").rglob("*.wav")} == {
        "one.wav": "sounds-1 files/new/one.wav", "one.2.wav": "sounds-1 files/other/one.wav", "two.2.wav": "sounds-1 files/new/two.wav",
        "two.3.wav": "sounds-1 files/other/two.wav", "three.wav": "sounds-2 files/other/three.wav"}
    assert say("one", "open") is None and "Sht/one" not in kept()


def main() -> int:
    with tempfile.TemporaryDirectory() as made:
        art = Path(made) / "art"
        at = art / "review"
        (art / "things").mkdir(parents=True)
        at.mkdir()
        for name, size in (("things/original.png", (60, 40)), ("things/first.png", (40, 40)), ("things/second.png", (40, 40)), ("review/own.png", (40, 40))):
            (art / name).write_bytes(png(*size))
        (Path(made) / "outside.png").write_bytes(png(2, 2))
        (art / "things/words.txt").write_text("no picture")
        review = page_review.Review(at, art)
        assert review.add([item("tower", "things/first.png"), item("hall", "../things/first.png")]) is None
        for wrong in ({"id": "x"}, item("x", "things/none.png"), item("x", "../../outside.png"), item("x", "things/words.txt"), {**item("x", "own.png"), "views": []}, item("sounds/x", "own.png")):
            assert review.add([item("y", "things/first.png"), wrong]), wrong
        assert [one["id"] for one in review.items()] == ["tower", "hall"], "a refused one left something behind"

        handler = type("Here", (page_review.Handler,), {"review": review})
        server = page_review.http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
        port = server.server_address[1]
        handler.hosts = (f"127.0.0.1:{port}",)
        threading.Thread(target=server.serve_forever, daemon=True).start()

        def ask(path: str, body: object = None, **headers: str) -> tuple[int, bytes]:
            line = http.client.HTTPConnection("127.0.0.1", port, timeout=20)
            data = None if body is None else json.dumps(body).encode()
            line.request("POST" if data else "GET", path, data, {"Content-Type": "application/json", **headers})
            answer = line.getresponse()
            return answer.status, answer.read()

        def picture(name: str, where: str = "picture") -> int:
            return ask(f"/{where}/{quote(name, safe='')}?1")[0]

        def decide(name: str, what: str, **more: object) -> int:
            return ask("/decide", {"item": name, "round": 1, "what": what, **more})[0]

        def write(name: str, **more: object) -> int:
            return ask("/feedback", {"item": name, "round": 1, **more})[0]

        status, page = ask("/")
        assert status == 200 and b"<title>" in page
        status, drawing = ask("/models.js")
        status_too, playing = ask("/sounds.js")
        assert status == status_too == 200 and not any(b"http" + end in text for text in (page, drawing, playing) for end in (b"://", b"s://")), "the page names something elsewhere"
        assert picture("things/original.png") == picture("../things/first.png") == picture("own.png") == picture("own.png", "small") == 200
        assert picture("things/second.png") == picture("../../outside.png") == picture("list.json") == picture("things/words.txt") == 404
        assert ask("/list", Host="elsewhere.example")[0] == 403
        assert ask("/decide", {"item": "tower", "round": 1, "what": "change"}, Origin="http://elsewhere.example")[0] == 403

        assert decide("tower", "change") == 200 and decide("hall", "good", version="1") == 200
        assert decide("none", "change") == decide("hall", "good", version="2") == decide("hall", "burn") == decide("hall", "change", round=2) == 400
        assert decide("hall", "open") == 200 and set(review.read(review.kept)) == {"tower"}
        pin = {"view": "front", "version": "1", "x": 10, "y": 20.4, "size": [40, 40], "text": " too\nthin "}
        assert write("tower", note=" too clean ") == write("tower", number=1, pin=pin) == write("tower", number=2, pin={**pin, "version": "original"}) == 200
        assert write("tower", number=3, pin={**pin, "x": -1}) == write("tower", number=3, pin={**pin, "view": "side"}) == write("tower", number=3, pin={**pin, "size": [0, 40]}) == 400
        assert write("tower", number=3, pin={**pin, "text": " "}) == write("tower", pin=pin) == write("tower") == write("tower", note="x", number=1, pin=pin) == 400
        assert write("tower", number=2, pin={}) == 200
        said = json.loads(ask("/list")[1])["feedback"]["tower"]["1"]
        assert said["note"] == "too clean" and set(said["pins"]) == {"1"}
        assert {k: said["pins"]["1"][k] for k in ("x", "y", "text", "picture")} == {"x": 10, "y": 20, "text": "too\nthin", "picture": "things/first.png"}
        assert write("hall", note="x") == write("hall", note=" ") == 200 and set(review.read(review.written)) == {"tower"}

        told = io.StringIO()
        with contextlib.redirect_stdout(told):
            assert page_review.again(review) == 0
        assert "tower\t" in told.getvalue() and "too thin" in told.getvalue() and "hall" not in told.getvalue()
        seen = shutil.which("magick") is not None
        assert (at / "again/tower-r1-p1.png").exists() == seen

        # What was said about begins a new round, with the pictures of the last one; the other is only replaced
        assert review.add([item("tower", "things/second.png"), item("hall", "things/second.png")]) is None
        tower, hall = review.items()
        assert tower["round"] == 2 and tower["views"][0]["last"] == {"1": "things/first.png"} and hall["round"] == 1 and "last" not in hall["views"][0]
        assert picture("things/first.png") == picture("things/second.png") == 200
        told = io.StringIO()
        with contextlib.redirect_stdout(told):
            page_review.again(review)
        assert "tower" not in told.getvalue(), "the last round's verdict counts for the new one"
        assert decide("tower", "good", round=2, version="1") == 200 and set(review.read(review.kept)["tower"]) == {"1", "2"}
        server.shutdown()

        # Ended from the page, and from no other: the program says how far it is
        with subprocess.Popen([sys.executable, "-I", str(Path(page_review.__file__)), str(at), "--port", "0", "--no-open"], stdout=subprocess.PIPE, text=True) as program:
            assert program.stdout is not None
            port = int(program.stdout.readline().split("127.0.0.1:")[1].split("/")[0])
            assert ask("/done", {}, Origin="http://elsewhere.example")[0] == 403 and ask("/done", {"x": 1})[0] == 400 and program.poll() is None
            said = json.loads(ask("/done", {})[1])["said"]
            assert program.wait(20) == 0 and program.stdout.read().splitlines()[-1] == f"Everything is saved: {said}."
            assert said == "1 good, 0 to change, 1 still to look at", said
        models(Path(made))
        sounds(Path(made))
    print("review: ok" + ("" if seen else " (without ImageMagick: the pictures of the pins weren't tried)"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
