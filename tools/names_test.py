#!/usr/bin/env python3
"""names.py's own cases: symbols and names back to the address names, edits
that keep the text in order. Run by `make selftest`."""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import names  # noqa: E402
from names import Code, Comments, Edit, Moved, Names, Ref, Row, aligned, old_elf, parameters, problems, wrapped  # noqa: E402

ROWS = [
    Row("Class_00000010", "Building", "class", "00000010", "a test"),
    Row("Type_00000020", "Position", "class", "-", "a test"),
    Row("*::FUN_00000030", "class_bits", "function", "00000030", "a test"),
    Row("Class_00000010::FUN_00000040", "pay", "function", "00000040", "a test"),
    Row("Class_00000010::FUN_00000060", "destruct", "function", "00000060", "a test"),
    Row("Held::FUN_00000080", "take", "function", "00000080", "a test"),
    Row("FUN_00000050", "measure_text", "function", "00000050", "a test"),
    Row("DAT_00000070", "g_players", "global", "00000070", "a test"),
    Row("Class_00000010::field_4", "money", "field", "+4", "a test"),
]

SYMBOLS = {
    "?pay@Building@@QAEXPAVPosition@@@Z": "?FUN_00000040@Class_00000010@@QAEXPAVType_00000020@@@Z",
    "?pay@Other@@QAEXXZ": "?pay@Other@@QAEXXZ",
    "?class_bits@Other@@UAEIXZ": "?FUN_00000030@Other@@UAEIXZ",
    "_measure_text@20": "_FUN_00000050@20",
    "@destruct@4": "@destruct@4",               # a function outside classes, not Building's
    "_g_players": "_DAT_00000070",
    "??0Building@@QAE@XZ": "??0Class_00000010@@QAE@XZ",
    "?vftable@Building@@2UVftable@@B": "?vftable@Class_00000010@@2UVftable@@B",
    "?get@?$Held@VBuilding@@@@QAEXXZ": "?get@?$Held@VClass_00000010@@@@QAEXXZ",
    "?take@?$Held@VBuilding@@@@QAEXXZ": "?FUN_00000080@?$Held@VClass_00000010@@@@QAEXXZ",
    "_?tiles@?1??pay@Building@@QAEXPAV2@HH@Z@4UKept@@A": "_?tiles@?1??FUN_00000040@Class_00000010@@QAEXPAV2@HH@Z@4UKept@@A",
    "_?line@?1??measure_text@@9@20@4ULocal@@A": "_?line@?1??FUN_00000050@@9@20@4ULocal@@A",
    "__real@4@4000": "__real@4@4000",
}
ELF = {
    "_ZN8Building3payEP8Position": "_ZN14Class_0000001012FUN_00000040EP13Type_00000020",
    "_ZN8Building8destructEv": "_ZN14Class_0000001012FUN_00000060Ev",
    ".text._ZN8Building3payEv": ".text._ZN14Class_0000001012FUN_00000040Ev",
    "_ZN4HeldI8BuildingE4takeEv": "_ZN4HeldI14Class_00000010E12FUN_00000080Ev",
    ".Lswitch.table._ZN8Building3payEv": ".Lswitch.table._ZN14Class_0000001012FUN_00000040Ev",
    "measure_text": "FUN_00000050",
    ".rodata..Lswitch.table.measure_text.1": ".rodata..Lswitch.table.FUN_00000050.1",
    ".text.moon_without_object__ZN8Building3payEv": ".text.moon_without_object__ZN14Class_0000001012FUN_00000040Ev",
    ".rodata.measure_text.str1.4": ".rodata.FUN_00000050.str1.4",
    ".rodata..L__const.measure_text.pay": ".rodata..L__const.FUN_00000050.pay",
    "strlen": "strlen",
}
NAMES = {
    "Building::pay": "Class_00000010::FUN_00000040",
    "Building::money": "Class_00000010::field_4",
    "measure_text": "FUN_00000050",
    "Building": "Class_00000010",
    "FUN_00000050": "FUN_00000050",
}


def better_names(cases: list[tuple[str, object, object]]) -> None:
    earlier = {"Building": "House", "pay": "charge", "g_players": "g_people"}
    before = Names([r._replace(name=earlier.get(r.name, r.name)) for r in ROWS])
    after = Names(ROWS)
    for old, new in [("_Z5visitP5House", "_Z5visitP8Building"),
                     ("_ZN5House6chargeEv", "_ZN8Building3payEv"), ("g_people", "g_players")]:
        cases.append((old, old_elf(before, old), old_elf(after, new)))

    compiler = shutil.which("g++") or shutil.which("clang++") or shutil.which("c++")
    if not compiler:
        print("names-test: no C++ compiler, skipped the proof on objects")
        return

    def build(folder: Path, owner: str, method: str, players: str, amount: int = 1) -> None:
        folder.mkdir(exist_ok=True)
        code = f"""int {players};
struct {owner} {{ void {method}(); }};
void {owner}::{method}() {{ {players} += {amount}; }}
"""
        subprocess.run([compiler, "-x", "c++", "-c", "-", "-o", str(folder / "test.o")],
                       input=code, text=True, check=True)

    with (tempfile.TemporaryDirectory() as d,
          patch.object(names, "at_revision", return_value=before),
          patch.object(names, "names", return_value=after)):
        a, b = Path(d) / "before", Path(d) / "after"
        build(a, "House", "charge", "g_people")
        build(b, "Building", "pay", "g_players")
        cases.append(("better names", names.proof(a, b), []))
        build(a, "Class_00000010", "FUN_00000040", "DAT_00000070")
        cases.append(("address names", names.proof(a, b), []))
        build(b, "Building", "pay", "g_players", 2)
        cases.append(("different code", bool(names.proof(a, b)), True))


def main() -> None:
    known = Names(ROWS)
    cases: list[tuple[str, object, object]] = []
    better_names(cases)
    cases += [(s, known.old_symbol(s), want) for s, want in SYMBOLS.items()]
    cases += [(s, old_elf(known, s), want) for s, want in ELF.items()]
    cases += [(s, known.old(s), want) for s, want in NAMES.items()]
    cases += [(want, known.shown(want), s) for s, want in NAMES.items() if s != want]
    text = "#define AT(x, y) \\\n    (x) + here.field_0 + (y)\n#define TO(z) z.field_2\n"
    at = text.index("field_0")
    edit = {Edit(at, at + 7, "x")}
    cases.append(("a macro's parameter", Moved(text, edit | parameters(text, edit)).text,
                  text.replace("(x)", "(x_)").replace("AT(x,", "AT(x_,").replace("field_0", "x")))
    text = "    FUN_00000050(a,\n                 b);     // both\n    int c;                // c\n"
    at = text.index("FUN")
    one = Edit(at, at + 12, "pay")
    cases.append(("a call's second line", Moved(text, [one, *aligned(text, [one])]).text.splitlines()[1][:9], "        b"))
    long = "a_name_that_is_very_long_indeed"
    for what, before, after, want_ in [
        ("a long call", "    x->f(a, b, c);\n", f"    x->{long}({long}, {long}, {long});\n",
         f"    x->{long}({long}, {long},\n{' ' * 39}{long});\n"),
        ("a long condition's second line", "    if (a\n        && b && c && d) {\n",
         f"    if (a\n        && {long} && {long} && {long} && {long}) {{\n",
         f"    if (a\n        && {long} && {long}\n        && {long} && {long}) {{\n"),
        ("a long text", "    f(1, 2);\n", f"    f(1, \"{long}, {long}, {long}, {long}\");\n", None),
        ("a macro's long line", "#define A(x) \\\n    f(x, x)\n", f"#define A(x) \\\n    f({long}, {long}, {long}, {long})\n", None),
        ("a long comment", "    f(1, 2);    // so\n", f"    f({long}, {long});    // {'so ' * 20}\n", None),
    ]:
        cases.append((what, wrapped(before, after)[0], after if want_ is None else want_))
    text = f"    int f(int);     // {'so ' * 30}\n                    // and so on\n"
    cases.append(("a comment that goes on", wrapped(text.replace("so ", "", 9), text)[0].splitlines()[1],
                  "                    // so and so on"))
    rows = [*ROWS, Row("FUN_00423470", "find_tile", "function", "-", "a test")]
    text = ("struct Building {\n    int field_4;    // Other's field_4\n    // field_4, as 0x423470 has it (vtable 0x423470;\n"
            "    // 0x423470 to 0x423500)\n}")
    said = Comments(Names(rows), Code(set()), {Ref("a", text.index("field_4"), "field_4", "field", "Building", "declared", "4")})
    cases.append(("what a comment says", [e.text for e in sorted(said.edits("a", text))], ["money", "find_tile"]))
    bad = [Row("Class_00000010", "building", "class", "-", "x"), Row("FUN_00000050", "Pay", "function", "-", "x"),
           Row("FUN_00000051", "delete", "function", "-", "x"), Row("FUN_00000052", "right", "function", "-", "")]
    cases.append(("a table's faults", len(problems(bad)), 4))
    wrong = [f"{what}: {got!r}, not {want!r}" for what, got, want in cases if got != want]
    print("\n".join([*wrong, f"names-test: {len(cases) - len(wrong)} of {len(cases)} right"]))
    sys.exit(bool(wrong))


if __name__ == "__main__":
    main()
