"""The build for Windows (docs/PORT.md, "For Windows"): its compiler, its libraries,
and Wine, which runs its programs here.
"""
from __future__ import annotations

import os
import re
import shutil
import struct
import subprocess
from collections.abc import Iterable
from pathlib import Path

import game

CXX = "x86_64-w64-mingw32-g++"          # MinGW-w64's GCC, with the newer C runtime (flake.nix, windows)


STACK = 8 << 20                         # bytes of each thread's stack: Linux' usual, Windows' is 1 MB
# The system's that the port's own side asks (port/platform/windows/)
SYSTEM_LIBRARIES = ["-lshell32", "-lole32", "-luuid", "-ladvapi32"]
# And what SDL does
SDL_LIBRARIES = ["-lSDL3", "-luser32", "-lgdi32", "-lwinmm", "-limm32", "-loleaut32", "-lversion", "-lsetupapi"]
ICON = game.ROOT / "port" / "appimage" / "moon2510.svg"
ICON_SIZES = (16, 20, 24, 32, 40, 48, 64, 128, 256)     # those that Windows shows, by its scaling


def made_by(cxx: str) -> bool:
    """Whether what a compiler makes is for Windows."""
    return "mingw" in Path(cxx).name


def tool(cxx: str, name: str) -> str:
    """The nm, objcopy or the like that goes with a compiler."""
    return cxx.removesuffix("g++") + name if made_by(cxx) else name


def libraries() -> Path | None:
    """Where zlib, FreeType and mcfgthread are for Windows, with include/ and lib/."""
    said = os.environ.get("MOON_WINDOWS")
    return Path(said) if said else None


def names_taken(cxx: str, defined: Iterable[str]) -> list[str]:
    """Those of our objects' names that Windows' libraries have, too: port/include/windows_names.h
    lacks them. A library's call of its own would come to ours."""
    theirs: set[str] = set()
    for library in ("kernel32", "user32", "gdi32", "advapi32", "shell32", "ole32", "winmm", "version", "ucrtbase",
                    "imm32", "oleaut32", "setupapi"):
        file = subprocess.run([cxx, f"-print-file-name=lib{library}.a"], capture_output=True, text=True, check=True).stdout.strip()
        listed = subprocess.run([tool(cxx, "nm"), "-g", "--defined-only", file], capture_output=True, text=True, check=False).stdout
        theirs |= {line.split()[-1] for line in listed.splitlines() if len(line.split()) == 3}
    return sorted(theirs & set(defined))


def with_weak_tables(cxx: str, obj: Path, names: list[tuple[str, str]]) -> Path:
    """An object whose vtables give way to the original's, as they do on Linux where gcc's are
    weak already: itself if it has none, else a copy. Only those it has are named: one that it
    only uses would be weak too, and then nobody misses it."""
    tables = [name for kind, name in names if kind not in "Uw" and name.startswith("_ZTV")]
    if not tables:
        return obj
    copies = obj.parent / "weak"
    copies.mkdir(exist_ok=True)
    subprocess.run([tool(cxx, "objcopy"), *(f"--weaken-symbol={t}" for t in tables), str(obj), str(copies / obj.name)], check=True)
    return copies / obj.name


def icon(to: Path) -> None:
    """The port's icon as Windows has them: a PNG for each size, with a table before them."""
    pictures = [subprocess.run(["rsvg-convert", "-w", str(n), "-h", str(n), str(ICON)], capture_output=True, check=True).stdout
                for n in ICON_SIZES]
    at = 6 + 16 * len(pictures)
    table = struct.pack("<3H", 0, 1, len(pictures))
    for size, picture in zip(ICON_SIZES, pictures, strict=True):
        table += struct.pack("<4B2H2I", size % 256, size % 256, 0, 0, 1, 32, len(picture), at)
        at += len(picture)
    to.write_bytes(table + b"".join(pictures))


# What Windows is to know of the program: that it counts in the screen's own pixels whatever
# the scaling is (else it would be drawn small and enlarged), takes long paths, was made for
# Windows 10 and later, and wants message boxes of today's look
MANIFEST = """<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <application xmlns="urn:schemas-microsoft-com:asm.v3">
    <windowsSettings>
      <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true/pm</dpiAware>
      <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2, PerMonitor</dpiAwareness>
      <longPathAware xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">true</longPathAware>
    </windowsSettings>
  </application>
  <compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1">
    <application><supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/></application>
  </compatibility>
  <dependency><dependentAssembly>
    <assemblyIdentity type="win32" name="Microsoft.Windows.Common-Controls" version="6.0.0.0"
      processorArchitecture="amd64" publicKeyToken="6595b64144ccf1df" language="*"/>
  </dependentAssembly></dependency>
</assembly>
"""


def resources(cxx: str, out: Path, program: str, version: str) -> Path:
    """An object with the program's icon, its version as the file's properties show it, and MANIFEST."""
    directory = out / "resources"
    directory.mkdir(exist_ok=True)
    icon(directory / "moon2510.ico")
    (directory / "moon2510.manifest").write_text(MANIFEST)
    day = re.match(r"(\d{4})(\d\d)(\d\d)-", version)
    number = ",".join(str(int(n)) for n in day.groups()) + ",0" if day else "0,0,0,0"
    said = {"ProductName": "Moon2510", "FileDescription": "Moon2510", "FileVersion": version, "ProductVersion": version,
            "OriginalFilename": program, "LegalCopyright": "GNU Affero General Public License, version 3 or later"}
    values = "\n".join(f'      VALUE "{name}", "{text}"' for name, text in said.items())
    # (24: a manifest, 1: the program's; 0x40004: Windows; 1: a program; 0409 04b0: American, in UTF-16)
    (directory / "moon2510.rc").write_text(f"""1 ICON "moon2510.ico"
1 24 "moon2510.manifest"
1 VERSIONINFO
FILEVERSION {number}
PRODUCTVERSION {number}
FILEOS 0x40004
FILETYPE 1
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904b0"
    BEGIN
{values}
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1200
  END
END
""")
    subprocess.run([tool(cxx, "windres"), "-I", str(directory), str(directory / "moon2510.rc"), str(directory / "moon2510.o")], check=True)
    return directory / "moon2510.o"


def cannot_build(net: str) -> str:
    """Why a build isn't there for Windows, or nothing."""
    if net not in ("", "none"):
        return "the build for Windows has no network game yet: --net none"
    if shutil.which(CXX) is None or libraries() is None or shutil.which("rsvg-convert") is None:
        return f"{CXX}, its libraries and rsvg-convert aren't here: nix develop .#windows has them"
    return ""


# --- Wine ------------------------------------------------------------------------------

def prefix() -> Path:
    """Its directory for these programs, never the player's own: $MOON_WINE, or one in build/."""
    return Path(os.environ.get("MOON_WINE") or game.BUILD / "wine").resolve()


# No way to a sound device: Wine takes the next one where one fails, up to the hardware by
# ALSA, and keeps SDL's variables (SDL_AUDIO_DRIVER) from its programs
SILENT = {"PULSE_SERVER": "unix:/nonexistent", "PIPEWIRE_REMOTE": "none", "ALSA_CONFIG_PATH": "/dev/null"}


# This system's validation layers under Wine's Vulkan, with what the port asks of them by itself
# elsewhere, and without the one thing that Wine does wrong: it asks for an extension of its own
# (VK_EXT_external_memory_dma_buf) without what that needs. For ours, Linux' build is checked for the same
CHECKED = {"MOON_VULKAN_CHECK": "2", "VK_INSTANCE_LAYERS": "VK_LAYER_KHRONOS_validation", "VK_LAYER_VALIDATE_SYNC": "1",
           "VK_LAYER_MESSAGE_ID_FILTER": "VUID-vkCreateDevice-ppEnabledExtensionNames-01387"}


def environment() -> dict[str, str]:
    """What Wine needs to know: where its directory is, that nothing is to be said or heard, and
    that it needs neither of the packages it would ask for (.NET, a browser)."""
    return {"WINEPREFIX": str(prefix()), "WINEDEBUG": os.environ.get("WINEDEBUG", "-all"), "WINEDLLOVERRIDES": "mscoree,mshtml=",
            **SILENT}


def prepare() -> None:
    """Its directory made, if it isn't there, and once told what no program of ours gets around: no
    sound's driver at all, and a mouse that goes as far as it's moved, whatever its speed."""
    done = prefix() / "moon2510-prepared"
    if done.exists():
        return
    prefix().mkdir(parents=True, exist_ok=True)
    env = {**os.environ, **environment(), "DISPLAY": "", "WAYLAND_DISPLAY": ""}
    for key, name, value in ((r"Software\Wine\Drivers", "Audio", ""), (r"Control Panel\Mouse", "MouseSpeed", "0"),
                             (r"Control Panel\Mouse", "MouseThreshold1", "0"), (r"Control Panel\Mouse", "MouseThreshold2", "0")):
        subprocess.run(["wine", "reg", "add", f"HKCU\\{key}", "/v", name, "/d", value, "/f"], env=env, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.run(["wineserver", "-w"], env=env, check=True)       # (it's written to the disk by then)
    done.touch()


def own_prefix(to: Path) -> dict[str, str]:
    """A copy of it for a program with a window, and what tells Wine of it. Programs that share one
    share its desktop, which is on the display of the first."""
    prepare()
    subprocess.run(["cp", "-a", "--reflink=auto", str(prefix()), str(to)], check=True)
    return {"WINEPREFIX": str(to)}


def path(of: Path | str) -> str:
    """A path of this system as a program in Wine has it."""
    return "Z:" + str(of)


def fonts() -> Path:
    """Where this system has the fonts the game's texts are drawn with: a prefix of Wine's has none,
    and the player's directory may (docs/PORT.md, "The text")."""
    r = subprocess.run(["fc-match", "-f", "%{file}", "Liberation Sans:style=Regular"], capture_output=True, text=True, check=True)
    found = Path(r.stdout)
    if found.name != "LiberationSans-Regular.ttf":
        raise FileNotFoundError("Liberation Sans isn't installed, which the game's texts are drawn with")
    return found.parent
