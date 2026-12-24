#!/usr/bin/env python3
"""tools/replay.py's scripts of ours (docs/HOOK.md, "Scripts of ours") put into
a made-up run directory that has a person's files in it: none of those may be
changed or gone, whatever a game asks for. Needs nothing of the game's."""
from __future__ import annotations

import hashlib
import os
import sys
import tempfile
from pathlib import Path

os.environ["MOON_GAME"] = "lostsouls"
sys.path.insert(0, str(Path(__file__).resolve().parent))
import replay  # noqa: E402
import scriptmake  # noqa: E402

OURS = {"scripts/Units/tank.ecoMP": b"ours", "scripts/gametypes/single/type.ecoMP": b"ours too"}
PERSONS = {"scripts/Units/mine.ecoMP": b"a", "scripts/top.txt": b"b", "out/Players/me.sav": b"c"}
GAME = "natives"            # one that has scripts


def written(text: Path, directory: Path) -> tuple[list[Path], str]:
    """scriptmake.write's part, with no script of the player's: the first text's files."""
    if text.name != f"{GAME}.script":
        return [], ""
    for name, data in OURS.items():
        (directory / name).parent.mkdir(parents=True, exist_ok=True)
        (directory / name).write_bytes(data)
    return [directory / name for name in OURS], ""


def put(directory: Path, files: dict[str, bytes]) -> None:
    for name, data in files.items():
        (directory / name).parent.mkdir(parents=True, exist_ok=True)
        (directory / name).write_bytes(data)


def there(directory: Path) -> dict[str, bytes]:
    return {str(p.relative_to(directory)): p.read_bytes() for p in directory.rglob("*") if p.is_file()}


def refused() -> bool:
    try:
        replay.put_scripts(GAME)
    except replay.ReplayError:
        return True
    return False


def main() -> int:
    setattr(scriptmake, "write", written)
    with tempfile.TemporaryDirectory() as d:
        directory = Path(d)
        setattr(replay, "run_dir", lambda: directory)
        put(directory, PERSONS)

        os.environ["E2150_RUN"] = replay.RECORDING
        assert refused() and there(directory) == PERSONS, "the instance a person plays in"

        os.environ["E2150_RUN"] = "scripts-test"
        assert not refused()
        now = there(directory)
        assert all(now[n] == x for n, x in (OURS | PERSONS).items()), "put beside the person's"
        assert replay.scripts_put() == {n: hashlib.sha1(x).hexdigest() for n, x in OURS.items()}
        replay.clear_scripts()
        assert there(directory) == PERSONS, "and taken out again"
        assert not (directory / "scripts/gametypes").exists(), "with the directories made for them"

        taken = PERSONS | {next(iter(OURS)): b"the person's own"}
        put(directory, taken)
        assert refused() and there(directory) == taken, "a file that's there already"
        replay.clear_scripts()
        assert there(directory) == taken
        (directory / next(iter(OURS))).unlink()

        assert not refused()
        changed = {next(iter(OURS)): b"changed since"}
        put(directory, changed)
        replay.clear_scripts()
        assert there(directory) == PERSONS | changed, "one of ours a person has changed"
        setattr(replay, "run_dir", lambda: directory / "never" / "run")
        assert not refused() and there(directory / "never" / "run").keys() >= OURS.keys(), "an instance's first run"
    print("scripts_test: a person's files are left alone")
    return 0


if __name__ == "__main__":
    sys.exit(main())
