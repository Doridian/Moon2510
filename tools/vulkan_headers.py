#!/usr/bin/env python3
"""Vulkan's headers for the port's renderer (docs/PORT.md, "Vulkan"): fetched
once from Khronos' repository, a pinned release, each file checked by its
sha256, into build/vulkan-headers/ (NOTICES.md).

  vulkan_headers.py    fetched if they aren't there; says where they are

tools/port.py calls it before it compiles. Without them (no network, the first
time) the port is built without Vulkan, and draws nothing: for tests only."""
import hashlib
import io
import os
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

RELEASE = "vulkan-sdk-1.3.296.0"
COMMIT = "29f979ee5aa58b7b005f805ea8df7a855c39ff37"
# (one archive: raw.githubusercontent.com often refuses CI, file by file)
FROM = f"https://codeload.github.com/KhronosGroup/Vulkan-Headers/tar.gz/{COMMIT}"
TO = Path(__file__).resolve().parent.parent / "build" / "vulkan-headers" / RELEASE

# What the port includes, and what that includes
FILES = {
    "LICENSE.md":
        "ac24e5ea920e4318e4d02c4086ae51f53cfb03feed06c18df1019e7ada1ec7bc",
    "include/vk_video/vulkan_video_codec_av1std.h":
        "f3ab53dbfdeb36a349f674656d50bd507f2e4b3c883343da74aace0df4f02a02",
    "include/vk_video/vulkan_video_codec_av1std_decode.h":
        "96f923dc01cd3e266c081d88fa020525a20d63ffe4ce09a4c807a04ef3aaf97e",
    "include/vk_video/vulkan_video_codec_h264std.h":
        "072ee6eac80e73d93bb4bfe0059f99e581fc8b55b1437236185bb4ff377914b1",
    "include/vk_video/vulkan_video_codec_h264std_decode.h":
        "e1708b3996a740eeedb79f51d0f0e379f9bcae13566538375acaf73301023b58",
    "include/vk_video/vulkan_video_codec_h264std_encode.h":
        "052a6e357be8d88bf4be0db1b3da5a9cc1a6011cf4b3533759ff588e1e26f9f1",
    "include/vk_video/vulkan_video_codec_h265std.h":
        "0cbdfd6c45ee8ca902e9c961cd7e49a4d601d443ea0ef2a60a8496b127ed397c",
    "include/vk_video/vulkan_video_codec_h265std_decode.h":
        "800946aa19d83d305d504e2e4141bc938f989e0cf8872cef97480238eefef1ea",
    "include/vk_video/vulkan_video_codec_h265std_encode.h":
        "7239f9f4e811546639111e562a8be1ec73ad5bef1c23d5fad80889f35e125e9c",
    "include/vk_video/vulkan_video_codecs_common.h":
        "78cf3c99d3d57afa7ab1782ec6018b4bcdbe273f2843d76e3375282db875b71e",
    "include/vulkan/vk_platform.h":
        "c4cabbcf699c90cde344095ae54da9435d117951aad114ba3a540c5997d7906f",
    "include/vulkan/vulkan_core.h":
        "50af5a157c8aab7d90dcd929a05758b4dc3e78a619f46552bfd5cde67b2d46c1",
    "include/vulkan/vulkan_wayland.h":
        "ebf1981d5b6cf3119f9945759e11f900918d911724bdd25ddf1706f1e323ac09",
    "include/vulkan/vulkan_win32.h":
        "fa3a9263d1764b82b634180ec5d3010adc216108bae11c02b157f733073f87f8",
    "include/vulkan/vulkan_xlib.h":
        "e8878c1efe85ce965d3e5019c1ca48043671e1a782804c4ec68eb460d45f7042",
}


def download(url: str, seconds: int = 30) -> bytes:
    """What's at the address; OSError if it can't be had."""
    # curl where there is one: it uses the system's certificates where Python's
    # may not find them (uv's Python on NixOS)
    if shutil.which("curl"):
        got = subprocess.run(["curl", "-sSfL", "--max-time", str(seconds), "--retry", "4", "--retry-all-errors", url], capture_output=True)
        if got.returncode:
            raise OSError(got.stderr.decode(errors="replace").strip())
        return got.stdout
    with urllib.request.urlopen(url, timeout=seconds) as answer:
        return answer.read()


def is_there(name: str, wanted: str) -> bool:
    file = TO / name
    return file.exists() and hashlib.sha256(file.read_bytes()).hexdigest() == wanted


def fetch() -> None:
    """The files out of the release's archive, each checked before it gets its name."""
    with tarfile.open(fileobj=io.BytesIO(download(FROM))) as archive:
        for name, wanted in FILES.items():
            member = archive.extractfile(f"Vulkan-Headers-{COMMIT}/{name}")
            data = member.read() if member else b""
            if hashlib.sha256(data).hexdigest() != wanted:
                raise SystemExit(f"vulkan_headers: {name} isn't the file it should be (sha256)")
            file = TO / name
            file.parent.mkdir(parents=True, exist_ok=True)
            part = file.with_name(f"{file.name}.{os.getpid()}.part")
            part.write_bytes(data)
            part.replace(file)


def include() -> Path | None:
    """The directory to include from, with the headers in it; None: they can't be had."""
    try:
        if not all(is_there(name, wanted) for name, wanted in FILES.items()):
            fetch()
    except (OSError, KeyError, tarfile.TarError) as error:
        print(f"vulkan_headers: not fetched ({error}): the port is built without Vulkan")
        return None
    return TO / "include"


def main() -> int:
    found = include()
    if found:
        print(f"vulkan_headers: {RELEASE}, {found}")
    return 0 if found else 1


if __name__ == "__main__":
    sys.exit(main())
