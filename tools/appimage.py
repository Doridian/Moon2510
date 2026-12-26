#!/usr/bin/env python3
"""The port as one file to pass on: an AppImage (docs/PORT.md, "The AppImage").

  appimage.py [--again]      build/appimage/Moon2510-VERSION-x86_64.AppImage

It's built here, by tools/port.py, but its compiler runs in a container of an old
distribution (port/appimage/Containerfile), so that the program runs on any
since. The container sees this tree and Go's own files, and no network. It takes
podman, Go, and what `make port` takes. MOON_JOBS: how many things at once.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import heavy  # noqa: E402
import hub  # noqa: E402
import port  # noqa: E402
import vulkan_headers  # noqa: E402

ROOT = port.ROOT
MADE = ROOT / "build" / "appimage"
PARTS = port.PORT / "appimage"
IMAGE = "localhost/moon2510-appimage"
SOURCE = "https://github.com/Doridian/Moon2510"
FONTS = ("liberation-sans/LiberationSans-Regular.ttf", "liberation-sans/LiberationSans-Bold.ttf",
         "liberation-mono/LiberationMono-Regular.ttf")
# AppImage's own: what makes the file, and what the file starts with
APPIMAGE = "https://github.com/AppImage"
TOOLS = {
    "appimagetool": (f"{APPIMAGE}/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage",
                     "ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0"),
    "runtime": (f"{APPIMAGE}/type2-runtime/releases/download/20251108/runtime-x86_64",
                "2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d"),
}


def run(*command: str | Path, cwd: Path | None = None, env: dict[str, str] | None = None) -> str:
    done = subprocess.run(["nice", "-n", "10", *command], check=False, stdout=subprocess.PIPE, text=True, cwd=cwd, env=env)
    if done.returncode:
        raise SystemExit(f"appimage: {' '.join(map(str, command[:6]))} ... ended with {done.returncode}")
    return done.stdout


def tool(name: str) -> Path:
    """One of AppImage's, fetched once and checked."""
    url, wanted = TOOLS[name]
    path = MADE / "tools" / name
    if not path.exists() or hashlib.sha256(path.read_bytes()).hexdigest() != wanted:
        data = vulkan_headers.download(url)
        if hashlib.sha256(data).hexdigest() != wanted:
            raise SystemExit(f"appimage: {url} isn't the file it should be (sha256)")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        path.chmod(0o755)
    return path


class Container:
    """The compiler's, there from `with` to its end."""

    def __enter__(self) -> Container:
        self.image = run("podman", "build", "-q", "-t", IMAGE, PARTS).strip()
        run("go", "mod", "download", cwd=hub.HUB, env=hub.environment())    # the container has no network
        jobs = os.environ.get("MOON_JOBS")
        if jobs and int(jobs) >= (os.cpu_count() or 1):
            jobs = None                         # (GitHub's podman may have no say over processors)
        places = [ROOT, *(Path(p) for p in run("go", "env", "GOROOT", "GOMODCACHE").split())]
        for place in places:                    # (Go's modules have none before the first)
            place.mkdir(parents=True, exist_ok=True)
        self.name = run("podman", "run", "-d", "--rm", "--network", "none", *(["--cpus", jobs] if jobs else []),
                        "-v", f"{ROOT}:{ROOT}", *(a for p in places[1:] for a in ("-v", f"{p}:{p}:ro")), IMAGE).strip()
        return self

    def __exit__(self, *_: object) -> None:
        subprocess.run(["podman", "rm", "-f", "-t", "0", self.name], check=False, stdout=subprocess.DEVNULL)

    def compilers(self) -> Path:
        """A directory with programs that call the container's, where they're called."""
        directory = MADE / "bin"
        directory.mkdir(parents=True, exist_ok=True)
        for name in ("gcc", "g++", "pkg-config"):
            script = directory / name
            script.write_text(f'#!/bin/sh\nexec podman exec -i -w "$PWD" {self.name} {name} "$@"\n')
            script.chmod(0o755)
        return directory

    def do(self, *command: str | Path, env: dict[str, str] | None = None) -> str:
        given = [a for name, value in (env or {}).items() for a in ("-e", f"{name}={value}")]
        return run("podman", "exec", "-w", str(ROOT), *given, self.name, *command)


def build(container: Container, again: bool, *more: str) -> Path:
    """The program, and the network game's library beside it; where they are."""
    compilers = container.compilers()
    temporary = MADE / "tmp"                    # Go's, where the container sees it
    temporary.mkdir(exist_ok=True)
    env = {**os.environ, "MOON_BUILD": "-appimage", "PATH": f"{compilers}:{os.environ['PATH']}",
           "TMPDIR": str(temporary), "GOCACHE": str(MADE / "gocache"), "CC": "gcc",
           "MOON_COMPILER": container.image}     # (tools/objcache.py)
    done = subprocess.run([sys.executable, ROOT / "tools" / "port.py", "link", "--cxx", "g++",
                           *(["--again"] if again else []), *more], env=env, check=False)
    if done.returncode:
        raise SystemExit("appimage: the program wasn't built")
    out = port.OUT / "g++-appimage"
    if not (out / hub.NAME).exists():
        raise SystemExit("appimage: without Go there's no network game in it: not made")
    if not port.vulkan():
        raise SystemExit("appimage: without Vulkan's headers there's no Vulkan in it: not made")
    return out


def licences(container: Container, to: Path, version: str) -> None:
    """The texts of the licences of all that's in the file, and where its source is."""
    to.mkdir(parents=True)
    shutil.copy2(ROOT / "LICENSE", to / "LICENSE")
    shutil.copy2(ROOT / "NOTICES.md", to)
    (to / "SOURCE").write_text(f"Moon2510 {version}\n\nIts source: {SOURCE}\n"
                               f"The commit: {run('git', '-C', ROOT, 'rev-parse', 'HEAD')}")
    asked = run("go", "list", "-deps", "-f", "{{with .Module}}{{if not .Main}}{{.Path}} {{.Dir}}{{end}}{{end}}", "./library",
                cwd=hub.HUB, env=hub.environment())
    texts = {f"go/{line.split()[0].replace('/', '_')}": Path(line.split()[1]) for line in asked.splitlines() if line}
    texts["go/go"] = Path(run("go", "env", "GOROOT").strip())
    for name, directory in texts.items():
        found = [f for f in directory.glob("*") if f.name.split(".")[0] in ("LICENSE", "COPYING", "PATENTS", "NOTICE")]
        if name == "go/go" and not found:       # (some distributions keep it elsewhere)
            found = [f for f in Path("/usr/share/licenses/go").glob("LICENSE*")]
        if not found:
            raise SystemExit(f"appimage: {name} has no licence in {directory}")
        (to / name).mkdir(parents=True)
        for file in found:
            shutil.copyfile(file, to / name / file.name)
    vulkan = port.vulkan()
    assert vulkan
    shutil.copy2(vulkan.parent / "LICENSE.md", to / "Vulkan-Headers.md")
    for name, file in (("Liberation-fonts", "liberation-fonts-common/LICENSE"), ("SDL3.txt", "SDL3/LICENSE.txt")):
        (to / name).write_text(container.do("cat", f"/usr/share/licenses/{file}"))


def make(again: bool) -> Path:
    version = port.version()
    with Container() as container:
        out = build(container, again)
        tree = MADE / "Moon2510.AppDir"
        shutil.rmtree(tree, ignore_errors=True)
        programs, shared = tree / "usr" / "bin", tree / "usr" / "share"
        programs.mkdir(parents=True)
        # Without the debugging's names and places; the whole program stays in `out`
        container.do("strip", "-o", programs / "moon2510", out / "moon2510")
        shutil.copy2(out / hub.NAME, programs)
        (tree / "AppRun").symlink_to("usr/bin/moon2510")
        for file in ("moon2510.desktop", "moon2510.svg"):
            shutil.copy2(PARTS / file, tree)
        fonts = shared / "moon2510" / "fonts"
        fonts.mkdir(parents=True)
        container.do("cp", *(f"/usr/share/fonts/{f}" for f in FONTS), fonts)
        shutil.copytree(ROOT / "art" / "pictures", shared / "moon2510" / "pictures")
        licences(container, shared / "doc" / "moon2510", version)
        made = MADE / f"Moon2510-{version}-x86_64.AppImage"
        seconds = run("git", "-C", ROOT, "show", "-s", "--format=%ct", "HEAD").strip()
        container.do(tool("appimagetool"), "--appimage-extract-and-run", "--no-appstream", "--runtime-file", tool("runtime"), tree, made,
                     env={"ARCH": "x86_64", "VERSION": version, "SOURCE_DATE_EPOCH": seconds})
    made.chmod(0o755)
    if not run("git", "-C", ROOT, "branch", "-r", "--contains", "HEAD").strip() or "changed" in version:
        print("appimage: its source isn't on GitHub as it is: whoever gets the file has a right to it (AGPL)")
    print(f"appimage: {made}: {made.stat().st_size} bytes")
    return made


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--again", action="store_true", help="only what changed is compiled")
    args = parser.parse_args()
    heavy.take("the AppImage", heavy.BUILD)
    make(args.again)
    return 0


if __name__ == "__main__":
    sys.exit(main())
