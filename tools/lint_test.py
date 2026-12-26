#!/usr/bin/env python3
"""tools/lint.py's baseline, without a linter (make selftest)."""
from __future__ import annotations

import sys
from collections import Counter
from collections.abc import Sequence
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lint  # noqa: E402

HERE, THERE = "tools/lint.py", "tools/port.py"      # two files that are there


def main() -> int:
    K = Counter[lint.Key]
    known = K({("a", "src/gone.cpp"): 3, ("b", "src/gone.cpp"): 1, ("a", HERE): 2})
    # A file renamed takes what the old name had, check by check, and no more
    assert lint.moved(known, K({("a", "src/new.cpp"): 3, ("a", HERE): 2})) == K({("a", "src/new.cpp"): 3, ("a", HERE): 2})
    assert lint.moved(known, K({("a", "src/new.cpp"): 5, ("c", "src/new.cpp"): 1}))["a", "src/new.cpp"] == 3
    assert ("c", "src/new.cpp") not in lint.moved(known, K({("c", "src/new.cpp"): 1}))
    # One cut in two shares it; one that the baseline knows gets nothing
    halves = lint.moved(known, K({("a", "src/one.cpp"): 2, ("a", "src/two.cpp"): 2}))
    assert halves["a", "src/one.cpp"] + halves["a", "src/two.cpp"] == 3
    assert lint.moved(known, K({("a", HERE): 5}))["a", HERE] == 2
    # Nothing gone, nothing given
    assert lint.moved(K({("a", HERE): 1}), K({("a", THERE): 1})) == K({("a", HERE): 1})
    # Shares: every file in one of them
    all_of_them = lint.sources()
    assert sorted(f for k in range(4) for f in all_of_them[k::4]) == sorted(all_of_them)
    # What's kept of clang-tidy's is found from every worktree: nothing of its place in the key
    asked: list[str] = []

    def remembered(_source: Path, command: Sequence[str], _identity: str, _run: lint.Run | None) -> list[lint.Finding]:
        asked.extend(command)
        return []
    setattr(lint, "tool", lambda name: "true")
    setattr(lint, "remembered", remembered)
    assert lint.tidy(share=(1, len(all_of_them))) == []
    filters = [word for word in asked if word.startswith("--header-filter=")]
    assert [lint.objcache.placeless(word) for word in filters] == [f"--header-filter=^{lint.objcache.HERE}/{lint.tree(all_of_them[0])}/"], filters
    # A compiler's lines, and that a file that doesn't compile is no clean one
    source = lint.ROOT / "src" / "x.cpp"
    said = "src/x.cpp:7:3: warning: a [-Wb]\nsrc/x.cpp:7:3: warning: a [-Wb]\nport/y.h:1:1: warning: c [-Wd]\n"
    assert lint.read(said, source) == [lint.Finding("src/x.cpp", 7, "-Wb", "a")]
    try:
        lint.read("src/x.cpp:1:1: fatal error: no such file\n", source)
    except lint.Failed:
        print("lint_test: ok")
        return 0
    raise AssertionError("an error was taken for nothing")


if __name__ == "__main__":
    sys.exit(main())
