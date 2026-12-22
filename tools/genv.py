"""Where Ghidra and its JDK are, and the project's paths.

Ghidra: $GHIDRA_INSTALL_DIR, else found through `ghidraRun`,
`analyzeHeadless` or `ghidra-analyzeHeadless` on PATH (symlinks followed,
so distribution packages such as Nix's work).

JDK (21 or later): $JAVA_HOME, else `java` on PATH, else the JDK that
Ghidra's own launcher is wrapped with (Nix).
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from contextlib import AbstractContextManager
from pathlib import Path
from types import ModuleType, TracebackType
from typing import TYPE_CHECKING, Any, NoReturn

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game  # noqa: E402

if TYPE_CHECKING:
    from ghidra.framework.model import Project
    from ghidra.program.model.listing import Program as GhidraProgram

ROOT = Path(__file__).resolve().parent.parent
ORIG_EXE = game.EXE
# $E2150_GHIDRA_DIR: another project directory (with -lostsouls after it for that game), e.g. a copy for a git worktree
# (Ghidra refuses paths with a component starting with a dot, like .claude/)
PROJECT_DIR = (Path(os.environ["E2150_GHIDRA_DIR"] + ("" if game.NAME == "e2150" else f"-{game.NAME}"))
               if os.environ.get("E2150_GHIDRA_DIR") else game.THIS.ghidra)
PROJECT_NAME = game.THIS.project
PROGRAM_PATH = f"/{game.THIS.exe}"
MAP_DIR = game.MAP
CONFIG = game.CONFIG


def die(msg: str) -> NoReturn:
    print(f"genv: {msg}", file=sys.stderr)
    sys.exit(1)


def ghidra_dir() -> Path:
    env = os.environ.get("GHIDRA_INSTALL_DIR")
    if env:
        return Path(env)
    for name in ("ghidraRun", "analyzeHeadless", "ghidra-analyzeHeadless", "ghidra"):
        exe = shutil.which(name)
        if not exe:
            continue
        real = Path(exe).resolve()
        for d in (real.parent, real.parent.parent, real.parent.parent / "lib" / "ghidra"):
            if (d / "Ghidra").is_dir() and (d / "support").is_dir():
                return d
    # packages whose launcher is a wrapper script rather than a link (Arch's)
    for d in (Path("/opt/ghidra"), Path("/usr/share/ghidra"), Path("/usr/lib/ghidra")):
        if (d / "Ghidra").is_dir() and (d / "support").is_dir():
            return d
    die("no Ghidra found: install Ghidra 11.4 or later, or set GHIDRA_INSTALL_DIR")


def java_home(gdir: Path | None = None) -> Path:
    env = os.environ.get("JAVA_HOME")
    if env:
        return Path(env)
    java = shutil.which("java")
    if java:
        return Path(java).resolve().parent.parent
    # Nix wraps Ghidra's launch.sh with its JDK on PATH
    launch = (gdir or ghidra_dir()) / "support" / "launch.sh"
    try:
        m = re.search(rb"(/nix/store/[^/\s'\"]+-(?:open)?jdk-[^/\s'\"]+)/bin", launch.read_bytes())
    except OSError:
        m = None
    if m:
        p = Path(m.group(1).decode())
        return p / "lib" / "openjdk" if (p / "lib" / "openjdk").is_dir() else p
    die("no JDK found: install a JDK 21 or later, or set JAVA_HOME")


def setup_env() -> Path:
    g = ghidra_dir()
    os.environ["GHIDRA_INSTALL_DIR"] = str(g)
    os.environ["JAVA_HOME"] = str(java_home(g))
    return g


def headless() -> str:
    g = setup_env()
    exe = g / "support" / "analyzeHeadless"
    return str(exe)


def start() -> ModuleType:
    """Start pyghidra quietly; returns the pyghidra module."""
    setup_env()
    import logging
    logging.getLogger("pyghidra").setLevel(logging.ERROR)
    import pyghidra
    # JPype's property hooks print harmless tracebacks with some JDKs: hush stderr while starting
    fd = os.dup(2)
    with open(os.devnull, "w") as null:
        os.dup2(null.fileno(), 2)
        try:
            pyghidra.start()
        finally:
            os.dup2(fd, 2)
            os.close(fd)
    return pyghidra


class Program:
    """with Program() as prog: the analysed executable in ghidra/ (make analyze)."""

    def __init__(self, write: bool = False) -> None:
        self.write = write

    def __enter__(self) -> GhidraProgram:
        if not (PROJECT_DIR / f"{PROJECT_NAME}.gpr").exists():
            die("no Ghidra project: run make analyze")
        pg = start()
        self._proj: Project = pg.open_project(str(PROJECT_DIR), PROJECT_NAME)
        self._pcm: AbstractContextManager[GhidraProgram] = pg.program_context(self._proj.__enter__(), PROGRAM_PATH)
        self.prog = self._pcm.__enter__()
        if self.write:
            self._tx: int = self.prog.startTransaction("moon2510")
        return self.prog

    def __exit__(self, et: type[BaseException] | None, ev: BaseException | None,
                 tb: TracebackType | None) -> bool:
        if self.write:
            self.prog.endTransaction(self._tx, et is None)
            if et is None:
                from ghidra.util.task import TaskMonitor
                self.prog.save("moon2510", TaskMonitor.DUMMY)
        self._pcm.__exit__(et, ev, tb)
        self._proj.__exit__(et, ev, tb)
        return False


def run(cmd: list[str], **kw: Any) -> subprocess.CompletedProcess[Any]:
    print("+", " ".join(cmd), file=sys.stderr)
    return subprocess.run(cmd, check=True, **kw)
