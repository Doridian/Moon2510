"""The licences' texts that go with a built port, and where its source is: what the AppImage
(tools/appimage.py), the zip for Windows (tools/windows_zip.py) and the Mac's app (tools/mac.py) have in common (NOTICES.md).
"""
from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import hub
import port

SOURCE = "https://github.com/Doridian/Moon2510"


def said(*command: str | Path, cwd: Path = port.ROOT, env: dict[str, str] | None = None) -> str:
    return subprocess.run(command, check=True, stdout=subprocess.PIPE, text=True, cwd=cwd, env=env).stdout


def copy(to: Path, version: str, cxx: str = "g++") -> None:
    """A new directory with our own licence and notices, Vulkan's headers', and those of Go and of the
    modules that the network library has when `cxx` makes the program."""
    to.mkdir(parents=True)
    shutil.copy2(port.ROOT / "LICENSE", to / "LICENSE")
    shutil.copy2(port.ROOT / "NOTICES.md", to)
    (to / "SOURCE").write_text(f"Moon2510 {version}\n\nIts source: {SOURCE}\nThe commit: {said('git', 'rev-parse', 'HEAD')}")
    asked = said("go", "list", "-deps", "-f", "{{with .Module}}{{if not .Main}}{{.Path}} {{.Dir}}{{end}}{{end}}", "./library",
                 cwd=hub.HUB, env=hub.environment(cxx))
    texts = {f"go/{line.split()[0].replace('/', '_')}": Path(line.split()[1]) for line in asked.splitlines() if line}
    texts["go/go"] = Path(said("go", "env", "GOROOT").strip())
    for name, directory in texts.items():
        found = [f for f in directory.glob("*") if f.name.split(".")[0] in ("LICENSE", "COPYING", "PATENTS", "NOTICE")]
        if name == "go/go" and not found:       # (some distributions keep it elsewhere)
            found = [f for place in (Path("/usr/share/licenses/go"), directory.parent) for f in place.glob("LICENSE*")]
        if not found:
            raise SystemExit(f"licences: {name} has none in {directory}")
        (to / name).mkdir(parents=True)
        for file in found:
            shutil.copyfile(file, to / name / file.name)
    vulkan = port.vulkan()
    assert vulkan
    shutil.copy2(vulkan.parent / "LICENSE.md", to / "Vulkan-Headers.md")


def warn_unpublished(tool: str, version: str) -> None:
    """Whoever gets a build may have its source, too, so it has to be where SOURCE says."""
    if not said("git", "branch", "-r", "--contains", "HEAD").strip() or "changed" in version:
        print(f"{tool}: its source isn't on GitHub as it is: whoever gets the file has a right to it (AGPL)")
