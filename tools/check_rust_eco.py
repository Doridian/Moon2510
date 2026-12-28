#!/usr/bin/env python3
"""Check the ECO argument table against the C++ port. Use --write to regenerate."""
import argparse
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RUST = ROOT / "rust/src/eco/arity.rs"
TABLE = re.compile(r"^const ARGUMENTS: \[u8; \d+\] = \[\n.*?^\];", re.M | re.S)


def cpp_table() -> str:
    # port/runtime/natives.h builds one NativeKinds letter per function
    # parameter. port/runtime/scripts.cpp pops precisely that many words.
    header = (ROOT / "src/scriptnatives.h").read_text(encoding="utf-8")
    declarations = re.findall(r'extern "C" [^;()]*?\b(\w+)\((.*?)\);', header, re.S)
    counts = {name: 0 if params.strip() in ("", "void") else params.count(",") + 1
              for name, params in declarations}
    source = (ROOT / "src/scriptregister.cpp").read_text(encoding="utf-8")
    source = re.sub(r"//[^\n]*|/\*.*?\*/", "", source, flags=re.S)
    total = 0
    rows = []
    group = []
    for match in re.finditer(r"^\s*(?:(?:NATIVE|MARKED)\(\((.*?)\)\)|NUMBERED\((\w+)\);)",
                             source, re.M | re.S):
        registration, name = match.groups()
        if registration is not None:
            function, mode, _, _, *args, end = map(str.strip, registration.split(","))
            if mode not in ("WITH_OWNER", "ALONE") or end != "0" or function not in counts:
                raise ValueError(f"unrecognized native registration {registration}")
            # Check the C++ prototype against the script signature too. Compiler
            # helpers take just one argument. The list query also takes a weapon.
            expected = len(args) + (mode == "WITH_OWNER")
            if function.startswith("ScriptHelper_") or function == "FUN_006ccd70":
                expected = 1
            elif function == "native_list_weapon_waits_for_ammunition":
                expected = 3
            if counts[function] != expected:
                raise ValueError(f"{function} takes {counts[function]} arguments, expected {expected}")
            group.append(counts[function])
            continue
        # NUMBERED reverses just this type's registrations, including MARKED.
        if not group:
            raise ValueError(f"empty native list for {name}")
        group.reverse()
        rows.append(f"    // {name} {total}..={total + len(group) - 1}")
        for start in range(0, len(group), 24):
            rows.append("    " + ", ".join(map(str, group[start:start + 24])) + ",")
        total += len(group)
        group.clear()
    if group or total != 1346 or total != len(re.findall(r"\b(?:NATIVE|MARKED)\(\(", source)):
        raise ValueError(f"expected 1346 numbered registrations, found {total}")
    return "\n".join([f"const ARGUMENTS: [u8; {total}] = [", *rows, "];"])


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="replace the Rust table in place")
    args = parser.parse_args()
    source = RUST.read_text(encoding="utf-8")
    updated, n = TABLE.subn(cpp_table(), source)
    if n != 1:
        raise SystemExit("expected one Rust ARGUMENTS table")
    if updated != source:
        if not args.write:
            raise SystemExit("ECO native argument mismatch. Run python3 tools/check_rust_eco.py --write")
        RUST.write_text(updated, encoding="utf-8")
    print("ECO argument counts match all 1346 C++ registrations")


if __name__ == "__main__":
    main()
