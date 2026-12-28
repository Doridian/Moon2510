#!/usr/bin/env python3
"""tools/picture_review.py tried with a list and files made up here: what's said is kept, a new round begins when it should,
and nobody else is answered."""
import contextlib
import http.client
import io
import json
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import zlib
from pathlib import Path
from urllib.parse import quote

sys.path.insert(0, str(Path(__file__).resolve().parent))
import picture_review  # noqa: E402


def png(width: int, height: int) -> bytes:
    def part(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\0" + bytes(c for x in range(width) for c in (x * 255 // width, y * 255 // height, 90)) for y in range(height))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b"")


def item(name: str, new: str) -> dict[str, object]:
    return {"id": name, "name": name.title(), "group": "Things",
            "views": [{"id": "front", "label": "Front", "original": "things/original.png", "new": {"1": new}}, {"id": "back", "label": "Back", "original": "own.png"}]}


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
        review = picture_review.Review(at, art)
        assert review.add([item("tower", "things/first.png"), item("hall", "../things/first.png")]) is None
        for wrong in ({"id": "x"}, item("x", "things/none.png"), item("x", "../../outside.png"), item("x", "things/words.txt"), {**item("x", "own.png"), "views": []}):
            assert review.add([item("y", "things/first.png"), wrong]), wrong
        assert [one["id"] for one in review.items()] == ["tower", "hall"], "a refused one left something behind"

        handler = type("Here", (picture_review.Handler,), {"review": review})
        server = picture_review.http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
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
        assert b"http://" not in page and b"https://" not in page, "the page names something elsewhere"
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
            assert picture_review.again(review) == 0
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
            picture_review.again(review)
        assert "tower" not in told.getvalue(), "the last round's verdict counts for the new one"
        assert decide("tower", "good", round=2, version="1") == 200 and set(review.read(review.kept)["tower"]) == {"1", "2"}
        server.shutdown()

        # Ended from the page, and from no other: the program says how far it is
        with subprocess.Popen([sys.executable, "-I", str(Path(picture_review.__file__)), str(at), "--port", "0", "--no-open"], stdout=subprocess.PIPE, text=True) as program:
            assert program.stdout is not None
            port = int(program.stdout.readline().split("127.0.0.1:")[1].split("/")[0])
            assert ask("/done", {}, Origin="http://elsewhere.example")[0] == 403 and ask("/done", {"x": 1})[0] == 400 and program.poll() is None
            said = json.loads(ask("/done", {})[1])["said"]
            assert program.wait(20) == 0 and program.stdout.read().splitlines()[-1] == f"Everything is saved: {said}."
            assert said == "1 good, 0 to change, 1 still to look at", said
    print("picture_review: ok" + ("" if seen else " (without ImageMagick: the pictures of the pins weren't tried)"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
