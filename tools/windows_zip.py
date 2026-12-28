#!/usr/bin/env python3
"""The port for Windows as one file to pass on: a zip (docs/PORT.md, "The zip for Windows").

  windows_zip.py              build/windows/moon2510-windows-x86_64.zip: one folder with the program,
                              the network library, the redrawn pictures, the licences and a README
  windows_zip.py needs FILE...    which libraries programs ask for, and whether Windows has them

It's built here, on Linux, by what `nix develop .#windows` has: started outside of that, it goes
there by itself. The same commit gives the same bytes. MOON_JOBS: how many things at once.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import heavy  # noqa: E402
import hub  # noqa: E402
import licences  # noqa: E402
import port  # noqa: E402
import windows  # noqa: E402
from windows_check import FOLDER, LIBRARY, MADE, PROGRAM  # noqa: E402

ROOT = port.ROOT
NAME = "moon2510-windows-x86_64.zip"
README = port.PORT / "windows" / "README"

# What Windows 10 and 11 have by themselves of what our programs ask for. The C runtime (UCRT) is
# a part of them, under names of its own (api-ms-win-crt-...). Whether they have each function,
# too, is asked on Windows itself (tools/windows_check.py, zip)
IN_WINDOWS = {"advapi32", "gdi32", "imm32", "kernel32", "ntdll", "ole32", "oleaut32", "setupapi", "shell32", "user32",
              "version", "winmm", "ws2_32"}
C_RUNTIME = "api-ms-win-crt-"


def needs(program: Path) -> list[str]:
    """The libraries that Windows loads with a program, or as it first calls them."""
    import pefile
    read = pefile.PE(str(program))
    return sorted({one.dll.decode().lower() for kind in ("DIRECTORY_ENTRY_IMPORT", "DIRECTORY_ENTRY_DELAY_IMPORT")
                   for one in getattr(read, kind, [])})


def not_for_windows(program: Path) -> str:
    """Why Windows wouldn't load a file as a program or library for x86-64; empty: it would. Wine doesn't
    show it: it starts programs for Linux, too, and doesn't mind a hole."""
    import pefile
    try:
        read = pefile.PE(str(program))
    except pefile.PEFormatError as error:
        return f"it's no program for Windows: {error}"
    if read.FILE_HEADER.Machine != pefile.MACHINE_TYPE["IMAGE_FILE_MACHINE_AMD64"]:
        return f"it's for another processor: {read.FILE_HEADER.Machine:#x}"
    # Each section has to begin where the one before ends. GNU's strip leaves a hole for what it
    # takes out of the middle, where Go's linker puts what's for debugging
    page = read.OPTIONAL_HEADER.SectionAlignment
    end = 0
    for number, section in enumerate(read.sections):
        start, size = int(section.VirtualAddress or 0), int(section.Misc_VirtualSize or 0)
        if end and start != end:
            return f"it has a hole before its section {number}: {end:#x} to {start:#x}"
        end = (start + size + page - 1) // page * page
    return "" if end == read.OPTIONAL_HEADER.SizeOfImage else "its size isn't its sections'"


def all_for_windows(files: list[Path]) -> bool:
    wrong = [f"windows_zip: Windows wouldn't start {file.name}: {why}" for file in files if (why := not_for_windows(file))]
    print("".join(line + "\n" for line in wrong), end="")
    return bool(files) and not wrong


def all_in_windows(files: list[Path]) -> bool:
    good = True
    for file in files:
        wanted = needs(file)
        missing = [n for n in wanted if n.removesuffix(".dll") not in IN_WINDOWS and not n.startswith(C_RUNTIME)]
        print(f"windows_zip: {file.name} asks for {len(wanted)} libraries, "
              + (f"and Windows hasn't got {', '.join(missing)}" if missing else "all of them Windows' own"))
        good = good and bool(wanted) and not missing
    return good


def put_licences(to: Path, version: str) -> None:
    libraries = windows.libraries()
    assert libraries
    licences.copy(to, version, windows.CXX)
    theirs = libraries / "share" / "licences"
    for file in [f for f in theirs.rglob("*") if f.is_file()]:
        place = to / file.relative_to(theirs)
        place.parent.mkdir(exist_ok=True)
        shutil.copyfile(file, place)
    # (by a name without an ending Windows doesn't know what to open it with)
    for file in [f for f in to.rglob("*") if f.is_file() and f.suffix not in (".md", ".txt", ".TXT")]:
        file.rename(file.with_name(file.name + ".txt"))


def readme(version: str) -> bytes:
    text = README.read_text().replace("@VERSION@", version).replace("@SOURCE@", licences.SOURCE)
    return text.replace("\n", "\r\n").encode("ascii")


def pack(folder: Path, to: Path) -> None:
    """The folder with nothing in the zip that another build of the same commit hasn't: neither
    the order of names, nor when, by whom and with which rights files were made."""
    made = max(int(licences.said("git", "show", "-s", "--format=%ct", "HEAD")), 315532800)      # (a zip knows no year before 1980)
    with zipfile.ZipFile(to, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as file:
        for one in sorted(f for f in folder.rglob("*") if f.is_file()):
            entry = zipfile.ZipInfo(f"{FOLDER}/{one.relative_to(folder).as_posix()}", time.gmtime(made)[:6])
            entry.compress_type = zipfile.ZIP_DEFLATED
            entry.create_system = 0         # as made on Windows, so no rights of Linux' are given
            file.writestr(entry, one.read_bytes())


def make() -> int:
    if why := windows.cannot_build("hub"):
        if os.environ.get("IN_NIX_SHELL") or not shutil.which("nix"):
            print(f"windows_zip: {why}")
            return 1
        return subprocess.run(["nix", "develop", f"{ROOT}#windows", "-c", "python3", "-I", Path(__file__).resolve()], check=False).returncode
    heavy.take("the zip for Windows", heavy.BUILD)
    if why := hub.missing() or (None if port.vulkan() else "Vulkan's headers aren't here"):
        print(f"windows_zip: {why}: not made")
        return 1
    if subprocess.run([sys.executable, "-I", ROOT / "tools" / "port.py", "link", "--target", "windows"], check=False).returncode:
        print("windows_zip: the program wasn't built")
        return 1
    built, folder, version = port.objects(windows.CXX), MADE / FOLDER, port.version()
    shutil.rmtree(folder, ignore_errors=True)
    (folder / "share" / "moon2510").mkdir(parents=True)
    # Without the debugging's names and places; the whole program stays where it was built
    subprocess.run([windows.tool(windows.CXX, "strip"), "-o", folder / PROGRAM, built / PROGRAM], check=True)
    shutil.copyfile(built / LIBRARY, folder / LIBRARY)
    shutil.copytree(ROOT / "art" / "pictures", folder / "share" / "moon2510" / "pictures")
    shutil.copytree(port.models.MADE, folder / "share" / "moon2510" / "models")
    put_licences(folder / "licences", version)
    (folder / "README.txt").write_bytes(readme(version))
    ours = [folder / PROGRAM, folder / LIBRARY]
    if not all_for_windows(ours) or not all_in_windows(ours):
        return 1
    made = MADE / NAME
    pack(folder, made)
    licences.warn_unpublished("windows_zip", version)
    print(f"windows_zip: {made}: {made.stat().st_size} bytes, sha256 {hashlib.sha256(made.read_bytes()).hexdigest()}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", nargs="?", choices=("make", "needs"), default="make")
    parser.add_argument("file", type=Path, nargs="*")
    args = parser.parse_args()
    return make() if args.command == "make" else int(not all_in_windows(args.file))


if __name__ == "__main__":
    sys.exit(main())
