#!/usr/bin/env python3
"""tools/replay.py's comparison of what the windows showed (compare_shown), on
made-up logs: the same ones agree, and every planted difference is found.
Needs nothing of the game's.

  shown_test.py                       the made-up logs
  shown_test.py GAME OURS ORIGINAL    two real logs, as they are and with a
                                      difference planted in each part of a line"""
from __future__ import annotations

import contextlib
import io
import os
import re
import sys
import tempfile
from pathlib import Path

os.environ["MOON_GAME"] = "lostsouls"
sys.path.insert(0, str(Path(__file__).resolve().parent))
import replay  # noqa: E402

LINE = ("{f} tick {t} windows 132 8d63f576 game f1d2c155 selected 1 811c9dc5 camera 5e001c41 mouse 500,300 00"
        " over 00000000 at 0,0,0 tile 26,93 doing 0 command 2 dialog 0")
# what's changed in a line, and to what: its frame, and all it holds but the mouse's buttons
PLANTED = [(r"^\d+", "1"), (r"tick \d+", "tick 1"), (r"windows \d+", "windows 1"),
           (r"(windows \d+) \S+", r"\1 00000001"), (r"game \S+", "game 00000001"),
           (r"selected \d+", "selected 77"), (r"(selected \d+) \S+", r"\1 00000001"),
           (r"camera \S+", "camera 00000001"), (r"mouse \S+", "mouse 1,1"), (r"over \S+", "over 00000001"),
           (r"at \S+", "at 1,1,1"), (r"tile \S+", "tile 1,1"), (r"doing \d+", "doing 77"),
           (r"command \d+", "command 77"), (r"dialog \d+", "dialog 77")]


def compared(game: str, ours: list[str], original: list[str]) -> tuple[int, str]:
    """compare_shown's answer and what it says."""
    with tempfile.TemporaryDirectory() as d:
        a, b = Path(d) / "ours", Path(d) / "original"
        a.write_text("".join(f"{x}\n" for x in ours))
        b.write_text("".join(f"{x}\n" for x in original))
        with contextlib.redirect_stdout(io.StringIO()) as said:
            answer = replay.compare_shown(game, a, b)
    return answer, said.getvalue()


def check(game: str, ours: list[str], original: list[str]) -> str:
    """The logs as they are agree; with one thing changed in one line, the
    middle one and the last that's compared, they don't, and that line is named."""
    answer, said = compared(game, ours, original)
    assert answer == 0, said
    lines = min(len(ours), len(original))
    full = [i for i in range(lines) if " tick " in ours[i]]     # not "done", where the input ends
    for at in (full[len(full) // 2], full[-1]):
        for what, to in PLANTED:
            changed = list(ours)
            changed[at] = re.sub(what, to, ours[at], count=1)
            assert changed[at] != ours[at], f"nothing planted by {what} in {ours[at]}"
            answer, wrong = compared(game, changed, original)
            assert answer == 1 and f"differ at line {at + 1}:" in wrong, f"{what} at line {at + 1} not found: {wrong}"
    answer, wrong = compared(game, ours[:lines // 2] + ours[lines // 2 + 1:], original)
    assert answer == 1, "a line that's missing"
    return said


def main() -> int:
    if len(sys.argv) == 4:
        print(check(sys.argv[1], *(Path(p).read_text().splitlines() for p in sys.argv[2:])), end="")
        print(f"shown_test: {len(PLANTED)} differences planted in two lines, each found")
        return 0
    log = [LINE.format(f=2 * i, t=6144 + 2 * i) for i in range(20)]
    assert "agree over 20 lines, to frame 38" in check("ui", log, log)
    done = [*log[:10], "19 done", *log[10:]]
    assert "agree over 21 lines" in check("ui", done, done)
    assert compared("ui", done, log)[0] == 1, "the input's end, in one of them only"
    said = check("ui", log, log[:15])
    assert "agree over 15 lines, to frame 28 (the longer log has 5 more, not compared)" in said, said
    buttons = [x.replace("500,300 00", "500,300 01") if i == 3 else x for i, x in enumerate(log)]
    assert "buttons aren't the same in 1" in check("ui", buttons, log)
    for a, b in (([], log), (log, []), ([], [])):
        assert compared("ui", a, b)[0] == 1, "an empty log compares nothing"
    # a game played on after its end has to come to its input's last frame
    last = replay.inputs.read_tsv(replay.ORDERS / "keys.input.tsv")[-1].frame
    whole = [LINE.format(f=f, t=6144) for f in range(last - 9, last + 1)]
    assert compared("keys", whole, [*whole, LINE.format(f=last + 1, t=6145)])[0] == 0
    assert compared("keys", whole, whole[:-1])[0] == 1, "one that stops short"
    print("shown_test: what the windows showed is compared line by line")
    return 0


if __name__ == "__main__":
    sys.exit(main())
