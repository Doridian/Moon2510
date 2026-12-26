#!/usr/bin/env python3
"""tools/objcache.py: exactly what changed is compiled again, and nothing
wrong comes from the cache. In made-up worktrees, with a compiler of the test's
own; the last check is g++'s, where there is one. Needs neither VC6 nor the game."""
from __future__ import annotations

import os
import shutil
import sys
import tempfile
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import objcache  # noqa: E402

FILES = {
    "src/a.cpp": '#include "few.h"\n#include <sys.h>\n',
    "src/b.cpp": '#include "many.h"\n',
    "src/c.cpp": '  # include /* the one */ "many.h"\n',
    "src/few.h": '#include "many.h"\n',
    "src/many.h": "int many;\n",
    "src/nobody.h": "int nobody;\n",
    "system/sys.h": '#include_next <sys.h>\n#define NAMED <named.h>\n#if __has_include(<absent.h>)\n#endif\n',
    "system/named.h": "",
}
ALL = {"a", "b", "c"}


class Tree:
    """A worktree, and what its last build compiled."""

    def __init__(self, at: Path) -> None:
        self.at = at.resolve()
        for name, text in FILES.items():
            self.write(name, text)
        self.compiled: set[str] = set()
        self.how: dict[str, str] = {}
        self.logs: dict[str, str] = {}

    def write(self, name: str, text: str) -> None:
        (self.at / name).parent.mkdir(parents=True, exist_ok=True)
        (self.at / name).write_text(text)

    def obj(self, name: str) -> Path:
        return self.at / "build" / f"{name}.o"

    def build(self, flags: tuple[str, ...] = (), identity: str = "one", finished: str = "", microsoft: bool = False,
              while_: Callable[[], None] = lambda: None, read: tuple[str, ...] = (), good: bool = True,
              says: str = "") -> set[str]:
        """What was compiled. The object is the source and flags, so that a wrong one shows."""
        objcache.ROOT = self.at

        def finish(obj: Path) -> None:
            obj.write_bytes(obj.read_bytes() + finished.encode())
        build = objcache.Build(finish, finished)
        tool = objcache.Tool(identity, (), (str(self.at / "first"), str(self.at / "system")), microsoft=microsoft)
        (self.at / "build").mkdir(exist_ok=True)
        self.compiled = set()
        for source in sorted((self.at / "src").glob("*.cpp")):
            inputs = build.headers.inputs(source, tool, ["cc", *flags, str(source)])

            def compile_(part: Path, source: Path = source, inputs: objcache.Inputs = inputs) -> objcache.Ran:
                self.compiled.add(source.stem)
                part.write_bytes(repr([source.name, flags, identity, [f.sha for f in inputs.files.values()]]).encode())
                while_()
                return objcache.Ran(good, says or f"{source}:1:1: warning: w", frozenset([*list(inputs.files)[:1], *read]))
            got = build.get(self.obj(source.stem), inputs, compile_)
            self.how[source.stem], self.logs[source.stem] = got.how, got.log
        build.end()
        return self.compiled


def entries(cache: Path) -> list[Path]:
    return [f for f in cache.rglob("*") if f.is_file()]


def what_is_compiled(tree: Tree, other: Tree, cache: Path) -> None:
    assert tree.build() == ALL
    assert tree.build() == set() and set(tree.how.values()) == {"there"}
    os.utime(tree.at / "src/many.h")            # touched, not changed
    assert tree.build() == set()
    tree.write("src/few.h", '#include "many.h"\nint few;\n')
    assert tree.build() == {"a"}
    tree.write("src/many.h", "int more;\n")
    assert tree.build() == ALL
    tree.write("src/nobody.h", "int other;\n")
    assert tree.build() == set()
    tree.write("system/named.h", "int named;\n")        # by a macro
    assert tree.build() == {"a"}
    tree.write("system/absent.h", "")           # what wasn't there
    assert tree.build() == {"a"}
    tree.write("first/sys.h", "int before;\n")          # in front of another
    assert tree.build() == {"a"}
    assert tree.build(flags=("-O2",)) == ALL
    assert tree.build(identity="two") == ALL
    assert tree.build() == set() and set(tree.how.values()) == {"cache"}
    os.environ["CPATH"] = "/somewhere"
    assert tree.build() == ALL
    del os.environ["CPATH"]
    assert tree.build(flags=("-fprofile-use",)) == ALL and tree.build(flags=("-fprofile-use",)) == ALL


def names_put_back(tree: Tree, other: Tree, cache: Path) -> None:
    """Another table of names: done again, to the object as it was compiled."""
    tree.build(finished="+one")
    first = tree.obj("a").read_bytes()
    assert tree.build(finished="+two") == set()
    assert first.endswith(b"+one") and tree.obj("a").read_bytes() == first.removesuffix(b"+one") + b"+two"


def of_microsofts(tree: Tree, other: Tree, cache: Path) -> None:
    """VC6's: any case, and beside the source for what a header elsewhere includes."""
    tree.write("src/a.cpp", '#include "../other\\\\Deep.H"\n'.replace("\\\\", "\\"))
    tree.write("other/deep.h", '#include "FEW.h"\n')
    tree.build(microsoft=True)
    tree.write("src/few.h", "int changed;\n")
    assert tree.build(microsoft=True) == {"a"}
    tree.write("other/few.h", "")
    assert tree.build(microsoft=True) == {"a"}
    tree.write("src/b.cpp", "#include WHAT\n")          # can't be told
    tree.build(microsoft=True)
    assert tree.build(microsoft=True) == {"b"}


def between_worktrees(tree: Tree, other: Tree, cache: Path) -> None:
    tree.build()
    assert other.build() == set() and set(other.how.values()) == {"cache"}
    for name in ALL:
        assert tree.obj(name).read_bytes() == other.obj(name).read_bytes()
        assert other.logs[name] == f"{other.at}/src/{name}.cpp:1:1: warning: w"
    assert other.build() == set() and other.logs["a"].startswith(str(other.at))
    other.write("src/few.h", "int here;\n")
    assert other.build() == {"a"} and tree.build() == set()


def damaged(tree: Tree, other: Tree, cache: Path) -> None:
    tree.build()
    whole = {name: tree.obj(name).read_bytes() for name in ALL}
    for harm in (lambda d: d[:-3], lambda d: b"", lambda d: d[:-1] + bytes([d[-1] ^ 1]), lambda d: d[:20]):
        for f in entries(cache):
            f.write_bytes(harm(f.read_bytes()))
        shutil.rmtree(tree.at / "build")
        assert tree.build() == ALL
        assert all(tree.obj(name).read_bytes() == data for name, data in whole.items())
    tree.obj("a").write_bytes(whole["a"][:5])           # cut off where it's used
    assert tree.build() == set() and tree.how["a"] == "cache" and tree.obj("a").read_bytes() == whole["a"]
    one, two = (max(entries(cache), key=lambda f, n=n: whole[n] in f.read_bytes()) for n in ("a", "b"))
    shutil.copyfile(one, two)                   # another's, under this one's name
    tree.obj("b").unlink()
    assert tree.build() == {"b"} and tree.obj("b").read_bytes() == whole["b"]


def not_kept(tree: Tree, other: Tree, cache: Path) -> None:
    """Changed while it was compiled; read what wasn't expected; ended."""
    def change() -> None:
        with open(tree.at / "src/many.h", "a") as f:
            f.write("//\n")
    tree.build(while_=change)
    assert not entries(cache) and tree.build() == ALL
    shutil.rmtree(cache)
    shutil.rmtree(tree.at / "build")
    tree.build(while_=lambda: tree.write("src/new.h", ""))
    assert not entries(cache)                   # it could be in front of another
    shutil.rmtree(tree.at / "build")
    tree.build(read=("/elsewhere.h",))
    assert not entries(cache) and tree.build() == ALL
    shutil.rmtree(cache)
    shutil.rmtree(tree.at / "build")
    refused = "x.cpp:1:2: error: no"
    for says, kept in ((refused, True), (f"{refused}\ng++: fatal error: Killed signal terminated program cc1plus", False),
                       ("x.cpp:1:2: fatal error: y.h: No such file", False), ("", False)):
        tree.build(good=False, says=says or " ")
        assert not tree.obj("a").exists() and bool(entries(cache)) == kept
        assert tree.build(good=False, says=says or " ") == (set() if kept else ALL) and tree.logs["a"] == (says or " ")
        shutil.rmtree(cache, ignore_errors=True)


def without_a_cache(tree: Tree, other: Tree, cache: Path) -> None:
    for place in ("off", "/dev/null/no"):       # none, and one that can't be written
        os.environ["MOON_CACHE"] = place
        shutil.rmtree(tree.at / "build", ignore_errors=True)
        assert tree.build() == ALL and tree.build() == set()
    os.environ["MOON_CACHE"] = str(cache)
    assert not cache.exists()


def size_kept(tree: Tree, other: Tree, cache: Path) -> None:
    tree.build()
    size = sum(f.stat().st_size for f in entries(cache))
    for n, f in enumerate(sorted(entries(cache))):
        os.utime(f, (1000 + n, 1000 + n))
    oldest = min(entries(cache), key=lambda f: f.stat().st_mtime)
    (oldest.parent / ".left").write_bytes(b"x")
    os.utime(oldest.parent / ".left", (1, 1))
    objcache.Cache(cache, size).trim()
    assert len(entries(cache)) == 3
    objcache.Cache(cache, size - 1).trim()
    assert len(entries(cache)) == 2 and not oldest.exists()


def at_once(tree: Tree, other: Tree, cache: Path) -> None:
    """Many writers and readers of the same few entries."""
    kept = objcache.shared()
    assert kept and kept.at == cache
    want = objcache.Kept("said", os.urandom(1 << 20))
    key = "ab" * 32

    def one(n: int) -> bool:
        if n % 3 == 0:
            kept.put(key, want)
        return kept.get(key) in (None, want)
    with ThreadPoolExecutor(6) as pool:
        assert all(pool.map(one, range(60)))
    assert kept.get(key) == want
    # Sources written again while others are read, as port.py's probes are
    objcache.ROOT = tree.at
    headers, tool = objcache.Headers(), objcache.Tool("one", (), (str(tree.at / "system"),))

    def probe(n: int) -> bool:
        source = tree.at / "src" / f"probe{n % 40}.cpp"
        keys = []
        for text in ("few", "many"):
            source.write_text(f'#include "{text}.h"\n#include <sys.h>\n')
            headers.forget(source)
            keys.append(headers.inputs(source, tool, ["cc"]))
        return [str(tree.at / "src/few.h") in k.files for k in keys] == [True, False]
    interval = sys.getswitchinterval()
    sys.setswitchinterval(1e-6)                 # the threads in each other's way
    for _ in range(10):
        with ThreadPoolExecutor(6) as pool:
            assert all(pool.map(probe, range(40)))
    sys.setswitchinterval(interval)


def by_gnu(tree: Tree, other: Tree, cache: Path) -> None:
    """A real compiler: the same object from two worktrees, byte for byte."""
    if not shutil.which("g++"):
        print("objcache: no g++, so not tried with one")
        return
    hows, objects = [], []
    for place in ("off", str(cache)):
        os.environ["MOON_CACHE"] = place
        for t in (tree, other):
            objcache.ROOT = t.at
            os.chdir(t.at)                      # as the builds do: the debug information names the directory
            shutil.rmtree(t.at / "build", ignore_errors=True)
            (t.at / "build").mkdir()
            t.write("src/a.cpp", '#include <string.h>\n#include "few.h"\nconst char *here() { return __FILE__; }\n'
                                 "int f(const char *a) { int unused; return strlen(a); }\n")
            # (-gz=none: a path must be seen here where g++ compresses it otherwise)
            words = ["g++", "-Wall", "-O1", "-g", "-gz=none", f"-ffile-prefix-map={t.at}=."]
            build = objcache.Build()
            got = objcache.compile_gnu(build, words, t.at / "src/a.cpp", t.obj("a"))
            assert got.good and f"{t.at}/src/a.cpp:4:" in got.log
            hows.append(got.how)
            objects.append(t.obj("a").read_bytes())
            assert objcache.compile_gnu(objcache.Build(), words, t.at / "src/a.cpp", t.obj("a")).how == "there"
    os.environ["MOON_COMPILER"] = "an image"    # by its name then, not by this machine's files
    words = ["g++", "-O1", f"-ffile-prefix-map={tree.at}=."]
    objcache.gnu.cache_clear()
    objcache.ROOT = tree.at
    inputs = objcache.Headers().inputs(tree.at / "src/a.cpp", objcache.gnu("g++", tuple(words[1:])), words)
    assert all(f.startswith(f"{tree.at}/") for f in inputs.files)
    assert [objcache.compile_gnu(objcache.Build(), words, tree.at / "src/a.cpp", tree.obj("a")).how for _ in "12"] == ["compiled", "there"]
    del os.environ["MOON_COMPILER"]
    objcache.gnu.cache_clear()
    assert hows == ["compiled", "compiled", "compiled", "cache"], hows
    assert len(set(objects)) == 1 and os.fsencode(tree.at.parent) not in objects[0]


def main() -> None:
    root = objcache.ROOT
    for test in (what_is_compiled, names_put_back, of_microsofts, between_worktrees, damaged, not_kept, without_a_cache,
                 size_kept, at_once, by_gnu):
        if "--no-compiler" in sys.argv and test is by_gnu:
            continue
        with tempfile.TemporaryDirectory() as directory:
            at = Path(directory).resolve()
            os.environ["MOON_CACHE"] = str(at / "cache")
            os.chdir(at)
            test(Tree(at / "one"), Tree(at / "two"), at / "cache")
            os.chdir(root)
    print("objcache: ok")


if __name__ == "__main__":
    main()
