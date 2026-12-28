#!/usr/bin/env python3
"""tools/sound_review.py tried with a list and files made up here: what's decided is kept, and nobody else is answered."""
import http.client
import json
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sound_review  # noqa: E402

FILES = {name: {of: f"files/{of}/{name}.wav" for of in ("now", "new", "other")} for name in ("one", "two", "three")}
LIST = {"versions": [{"id": "now", "label": "As it is", "own": False}, {"id": "new", "label": "New"}, {"id": "other", "label": "Other"}],
        "sounds": [{"id": f"Sht/{name}", "kind": "Shots", "faction": "", "about": "", "loop": False, "files": files}
                   for name, files in FILES.items()]}


def main() -> int:
    with tempfile.TemporaryDirectory() as made:
        at = Path(made) / "review"
        for files in FILES.values():
            for name in files.values():
                (at / name).parent.mkdir(parents=True, exist_ok=True)
                (at / name).write_bytes(name.encode())
        (at / "list.json").write_text(json.dumps(LIST))
        (Path(made) / "outside.wav").write_bytes(b"not to be had")
        review = sound_review.Review(at)
        handler = type("Here", (sound_review.Handler,), {"review": review})
        server = sound_review.http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
        port = server.server_address[1]
        handler.hosts = (f"127.0.0.1:{port}",)
        threading.Thread(target=server.serve_forever, daemon=True).start()

        def ask(path: str, body: object = None, **headers: str) -> tuple[int, bytes]:
            line = http.client.HTTPConnection("127.0.0.1", port, timeout=20)
            data = None if body is None else json.dumps(body).encode()
            line.request("POST" if data else "GET", path, data, {"Content-Type": "application/json", **headers})
            answer = line.getresponse()
            return answer.status, answer.read()

        def decide(name: str, what: str, **more: object) -> int:
            return ask("/decide", {"sound": f"Sht/{name}", "what": what, **more})[0]

        status, page = ask("/")
        assert status == 200 and b"<title>" in page
        assert b"http://" not in page and b"https://" not in page, "the page names something elsewhere"
        assert ask("/file/files/new/one.wav") == (200, b"files/new/one.wav")
        assert ask("/file/../outside.wav")[0] == 404 and ask("/file/list.json")[0] == 404
        assert ask("/list", Host="elsewhere.example")[0] == 403
        assert ask("/decide", {"sound": "Sht/one", "what": "original"}, Origin="http://elsewhere.example")[0] == 403

        assert decide("one", "take", version="new") == 200 and decide("two", "again", version="new", note=" less hiss ") == 200
        assert decide("three", "take", version="now") == 200        # which is the original
        assert decide("four", "original") == 400 and decide("one", "take", version="none") == 400 and decide("one", "burn") == 400
        kept = json.loads((at / "decisions.json").read_text())
        assert {name: one["what"] for name, one in kept.items()} == {"Sht/one": "take", "Sht/two": "again", "Sht/three": "original"}
        assert kept["Sht/two"]["note"] == "less hiss"
        def write(name: str, text: object, **more: object) -> int:
            return ask("/feedback", {"sound": f"Sht/{name}", "text": text, **more})[0]

        assert write("one", " too bright\nat the end ") == 200 and write("two", "B is best", letters=["new", "now"]) == 200
        assert write("four", "none") == 400 and write("one", 5) == 400 and write("one", "x", letters=["none"]) == 400
        assert ask("/feedback", {"sound": "Sht/one", "text": "x"}, Origin="http://elsewhere.example")[0] == 403
        said = json.loads(ask("/list")[1])["feedback"]
        assert said["Sht/one"]["text"] == "too bright\nat the end" and said["Sht/two"]["letters"] == ["new", "now"]
        assert write("one", " ") == 200 and list(review.feedback()) == ["Sht/two"]
        assert set(review.decisions()) == {"Sht/one", "Sht/two", "Sht/three"}, "feedback changed a decision"
        assert sound_review.take(review, Path(made) / "Sounds") == 0
        assert [f.name for f in (Path(made) / "Sounds").rglob("*.wav")] == ["one.wav"]
        # Several: in the list's order, and with the original none has the plain name
        assert decide("one", "take", versions=["other", "new"]) == 200 and decide("two", "take", versions=["new", "now", "other"]) == 200
        assert decide("three", "take", versions=[]) == 400 and decide("three", "take", versions=["new", "none"]) == 400
        assert review.decisions()["Sht/two"]["versions"] == ["now", "new", "other"]
        assert sound_review.take(review, Path(made) / "Several") == 0
        assert {f.name: f.read_text().split("/")[1] for f in (Path(made) / "Several").rglob("*.wav")} == {
            "one.wav": "new", "one.2.wav": "other", "two.2.wav": "new", "two.3.wav": "other"}
        # and as they were written before there could be several
        old = json.loads((at / "decisions.json").read_text())
        old["Sht/one"] = {"what": "take", "version": "other"}
        (at / "decisions.json").write_text(json.dumps(old))
        assert review.decisions()["Sht/one"]["versions"] == ["other"]
        assert decide("one", "open") == 200 and "Sht/one" not in review.decisions()
        server.shutdown()

        # Ended from the page, and from no other: the program says how far it is
        with subprocess.Popen([sys.executable, "-I", str(Path(sound_review.__file__)), str(at), "--port", "0", "--no-open"], stdout=subprocess.PIPE, text=True) as program:
            assert program.stdout is not None
            port = int(program.stdout.readline().split("127.0.0.1:")[1].split("/")[0])
            assert ask("/done", {}, Origin="http://elsewhere.example")[0] == 403 and ask("/done", {"x": 1})[0] == 400 and program.poll() is None
            said = json.loads(ask("/done", {})[1])["said"]
            assert program.wait(20) == 0 and program.stdout.read().splitlines()[-1] == f"Everything is saved: {said}."
            assert said == "2 of 3 decided, 0 of them to be done again", said
    print("sound_review: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
