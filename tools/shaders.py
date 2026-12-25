#!/usr/bin/env python3
"""The port's shaders (port/render/shaders/*.vert, *.frag; docs/PORT.md,
"Vulkan") compiled to SPIR-V, as arrays in shaders.h there.

  shaders.py         compiled again if they aren't what shaders.h was made from
  shaders.py check   only whether it was made from them (CI; needs no compiler)

glslc (shaderc) or glslangValidator compiles them. shaders.h is in the
repository, with the hash of what it was made from, so that only who changes a
shader needs one of the two."""
import argparse
import hashlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

SHADERS = Path(__file__).resolve().parent.parent / "port" / "render" / "shaders"
HEADER = SHADERS / "shaders.h"


def files() -> list[Path]:
    return sorted(f for f in SHADERS.iterdir() if f.suffix in (".vert", ".frag"))


def hash_of_all() -> str:
    whole = hashlib.sha256()
    for file in files():
        whole.update(file.name.encode() + b"\0" + file.read_bytes() + b"\0")
    return whole.hexdigest()


def current() -> bool:
    """Whether shaders.h was made from the shaders as they are."""
    made = re.search(r"^// sha256 of the shaders: ([0-9a-f]{64})$", HEADER.read_text(), re.M) if HEADER.exists() else None
    return made is not None and made[1] == hash_of_all()


def spirv(file: Path) -> bytes:
    """One shader compiled, or an error for who reads it."""
    with tempfile.TemporaryDirectory() as directory:
        out = Path(directory) / "shader.spv"
        if glslc := shutil.which("glslc"):
            command = [glslc, "--target-env=vulkan1.3", "-O", "-Werror", str(file), "-o", str(out)]
        elif validator := shutil.which("glslangValidator"):
            command = [validator, "-V", "--target-env", "vulkan1.3", "-o", str(out), str(file)]
        else:
            raise SystemExit("shaders: a shader was changed, and neither glslc nor glslangValidator is here to compile it")
        done = subprocess.run(command, capture_output=True, text=True, check=False)
        if done.returncode:
            raise SystemExit(f"shaders: {file.name}:\n{done.stdout}{done.stderr}")
        return out.read_bytes()


def make() -> None:
    lines = ["// Made by tools/shaders.py from the shaders beside it. Not to be edited",
             f"// sha256 of the shaders: {hash_of_all()}", "#ifndef MOON_RENDER_SHADERS_H",
             "#define MOON_RENDER_SHADERS_H", "", "#include <stdint.h>", "", "namespace render {", ""]
    for file in files():
        code = spirv(file)
        words = struct.unpack(f"<{len(code) // 4}I", code)
        lines.append(f"const uint32_t {file.name.replace('.', '_')}[] = {{")
        lines += ["    " + " ".join(f"0x{word:08x}," for word in words[i:i + 8]) for i in range(0, len(words), 8)]
        lines += ["};", ""]
    HEADER.write_text("\n".join([*lines, "}", "", "#endif", ""]))
    print(f"shaders: {len(files())} compiled")


def ensure() -> None:
    if not current():
        make()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0] if __doc__ else None)
    parser.add_argument("what", nargs="?", choices=("make", "check"), default="make")
    if parser.parse_args().what == "make":
        ensure()
        return 0
    if not current():
        print("shaders: shaders.h wasn't made from the shaders as they are: tools/shaders.py")
        return 1
    print(f"shaders: {len(files())}, ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
