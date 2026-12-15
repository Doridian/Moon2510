#!/usr/bin/env python3
"""Compare our compiled functions with the original's (make compare).

  tools/fcompare.py OBJ                       every function in OBJ whose name is
                                              in config/symbols.tsv
  tools/fcompare.py OBJ SYMBOL ADDRESS        one function, by its symbol in OBJ
                                              and the original's address
  -v                                          the instructions side by side

OBJ is an i386 COFF object (what VC6's cl /c writes). Each function is
disassembled from the object and from orig/Earth2150.exe (its size from
build/map/functions.tsv), and every operand that is an address is replaced
by what it points at: in ours the relocation's symbol, in the original the
name config/symbols.tsv or the map gives the target. Then:

  match      same instructions, same bytes, every address naming the same thing
  reloc      same instructions and bytes, but some addresses name something
             else, or something we can't name on one side (a data label not
             named yet): check them
  NN%        the instructions' similarity (difflib), for a near miss
"""
import argparse
import difflib
import os
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symbols  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "orig" / "Earth2150.exe"
MAP = ROOT / "build" / "map" / "functions.tsv"
IMAGE = (0x00400000, 0x00A7E000)


# --- COFF objects -------------------------------------------------------------

class Coff:
    def __init__(self, path):
        d = Path(path).read_bytes()
        machine, nsec, _, symoff, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", d, 0)
        if machine != 0x14C:
            raise SystemExit(f"fcompare: {path}: not an i386 COFF object (machine {machine:#x})")
        strtab = symoff + 18 * nsym
        self.sections = []
        for i in range(nsec):
            o = 20 + optsz + 40 * i
            name = d[o:o + 8].rstrip(b"\0").decode("latin-1")
            if name.startswith("/"):
                name = self._str(d, strtab + int(name[1:]))
            size, rawoff, reloff, _, nrel, _, chars = struct.unpack_from("<IIIIHHI", d, o + 16)
            relocs = {}
            for k in range(nrel):
                va, si, typ = struct.unpack_from("<IIH", d, reloff + 10 * k)
                relocs[va] = (si, typ)
            self.sections.append(dict(name=name, data=d[rawoff:rawoff + size] if rawoff else b"\0" * size,
                                      relocs=relocs, code=bool(chars & 0x20)))
        self.symbols = {}
        i = 0
        while i < nsym:
            o = symoff + 18 * i
            raw = d[o:o + 8]
            name = self._str(d, strtab + struct.unpack_from("<I", raw, 4)[0]) if raw[:4] == b"\0\0\0\0" \
                else raw.rstrip(b"\0").decode("latin-1")
            value, secno, typ, cls, aux = struct.unpack_from("<IhHBB", d, o + 8)
            self.symbols[i] = dict(name=name, value=value, sec=secno, func=(typ >> 4) == 2, cls=cls)
            i += 1 + aux

    @staticmethod
    def _str(d, o):
        return d[o:d.index(b"\0", o)].decode("latin-1")

    def functions(self):
        """(name, section index, start, end) for each function defined here."""
        out = []
        for sec_i, sec in enumerate(self.sections, 1):
            if not sec["code"]:
                continue
            syms = sorted({(s["value"], s["name"]) for s in self.symbols.values()
                           if s["sec"] == sec_i and s["cls"] in (2, 3) and not s["name"].startswith((".", "$"))
                           and (s["func"] or s["cls"] == 2)})
            for k, (v, n) in enumerate(syms):
                end = syms[k + 1][0] if k + 1 < len(syms) else len(sec["data"])
                out.append((n, sec_i, v, end))
        return out


def plain(name):
    """A COFF symbol as the name config/symbols.tsv uses: _f -> f, @f@8 -> f,
    _f@8 -> f, ?f@Class@@... -> Class::f, ??0Class@@... -> Class::Class."""
    if name.startswith("??0") or name.startswith("??1"):
        cls = name[3:].split("@", 1)[0]
        return f"{cls}::{'~' if name[2] == '1' else ''}{cls}"
    if name.startswith("?"):
        parts = name[1:].split("@@", 1)[0].split("@")
        return "::".join(reversed(parts[1:])) + "::" + parts[0] if len(parts) > 1 else parts[0]
    n = name[1:] if name[:1] in "_@" else name
    return re.sub(r"@\d+$", "", n)


# --- the original ---------------------------------------------------------------

class Exe:
    def __init__(self):
        import pefile
        self.pe = pefile.PE(str(EXE), fast_load=True)
        self.sizes, self.names = {}, {}
        if MAP.exists():
            for line in MAP.read_text().splitlines()[1:]:
                c = line.split("\t")
                a = int(c[0], 16)
                self.sizes[a] = int(c[1])
                self.names[a] = c[3]
        for s in symbols.load():
            self.names[s.address] = s.name

    def read(self, addr, size):
        return self.pe.get_data(addr - self.pe.OPTIONAL_HEADER.ImageBase, size)

    def name(self, addr):
        # Ghidra's default names for what nobody has named yet, so our C can
        # declare `extern int DAT_00767b28;` and still compare equal
        return self.names.get(addr, f"DAT_{addr:08x}")


# --- comparing --------------------------------------------------------------------

def disasm(code, base, addr_name):
    """[(bytes with addresses masked, text with addresses named)].
    addr_name(offset, value, is_rel) names the address an operand at `offset`
    of the function holds, or returns None if the operand isn't an address."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    out = []
    for ins in md.disasm(code, base):
        b = bytearray(ins.bytes)
        text = f"{ins.mnemonic} {ins.op_str}".strip()
        off = ins.address - base
        # operand positions: displacement and immediate fields
        fields = []
        if ins.disp_size == 4:
            fields.append((ins.disp_offset, False))
        if ins.imm_size == 4 and ins.imm_offset:
            rel = ins.group(capstone.x86.X86_GRP_BRANCH_RELATIVE)
            fields.append((ins.imm_offset, rel))
        for fo, rel in fields:
            val = struct.unpack_from("<I", b, fo)[0]
            nm = addr_name(off + fo, (ins.address + ins.size + val) & 0xFFFFFFFF if rel else val, rel)
            if nm is None:
                continue
            b[fo:fo + 4] = b"\0\0\0\0"
            for v in {val, (ins.address + ins.size + val) & 0xFFFFFFFF}:
                # capstone writes values under 10 in decimal
                lit = rf"\b0x{v:x}\b" if v >= 10 else rf"(?<![\w+-]){v}\b"
                text = re.sub(lit, f"<{nm}>", text)
        out.append((bytes(b), text))
    return out


def compare(obj, fn, exe, addr, verbose=False):
    name, sec_i, start, end = fn
    sec = obj.sections[sec_i - 1]
    ours_code = sec["data"][start:end]

    def ours_name(off, val, rel):
        r = sec["relocs"].get(start + off)
        if r is None:
            return None if not rel else f"{(val - 0) & 0xFFFFFFFF:08x}?"
        return plain(obj.symbols[r[0]]["name"])

    size = exe.sizes.get(addr)
    if size is None:
        size = len(ours_code)
        note = " (no size in the map: ours used)"
    else:
        note = ""
    orig_code = exe.read(addr, size)

    def orig_name(off, val, rel):
        if rel or IMAGE[0] <= val < IMAGE[1]:
            return exe.name(val)
        return None

    a = disasm(ours_code, 0, ours_name)
    # the compiler's padding to the next function isn't part of this one
    while a and re.fullmatch(r"(nop|int3)\b.*", a[-1][1]) and len(a) > 1:
        a.pop()
    b = disasm(orig_code, addr, orig_name)
    # our own relative branches inside the function: compare by offset
    a = [(x, re.sub(r"<([0-9a-f]{8})\?>", lambda m: f"+{int(m.group(1), 16):x}", t)) for x, t in a]
    b = [(x, re.sub(r"<([0-9a-f]{8})>", lambda m: f"+{int(m.group(1), 16) - addr:x}"
                    if addr <= int(m.group(1), 16) < addr + size else m.group(0), t)) for x, t in b]
    same_bytes = [x for x, _ in a] == [x for x, _ in b]
    same_text = [t for _, t in a] == [t for _, t in b]
    ratio = difflib.SequenceMatcher(None, [x for x, _ in a], [x for x, _ in b], autojunk=False).ratio()
    status = "match" if same_bytes and same_text else "reloc" if same_bytes else f"{ratio * 100:.0f}%"
    print(f"{status:>6}  {addr:08x}  {plain(name)}{note}")
    if verbose and status != "match":
        ta = [t for _, t in a]
        tb = [t for _, t in b]
        for line in difflib.unified_diff(tb, ta, "original", "ours", lineterm="", n=3):
            print("        " + line)
    return status


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("obj")
    ap.add_argument("symbol", nargs="?")
    ap.add_argument("address", nargs="?")
    ap.add_argument("-v", "--verbose", action="store_true")
    args = ap.parse_args()
    if not EXE.exists():
        raise SystemExit("fcompare: no orig/Earth2150.exe: run make import")
    obj = Coff(args.obj)
    exe = Exe()
    fns = obj.functions()
    results = []
    if args.symbol:
        fn = [f for f in fns if f[0] == args.symbol or plain(f[0]) == args.symbol]
        if not fn:
            raise SystemExit(f"fcompare: no function {args.symbol} in {args.obj}: {[f[0] for f in fns]}")
        results.append(compare(obj, fn[0], exe, int(args.address, 16), args.verbose))
    else:
        by_name = {s.name: s.address for s in symbols.load() if s.kind == "func"}
        for fn in fns:
            a = by_name.get(plain(fn[0]))
            if a is None:
                print(f"     -            {plain(fn[0])} (not in config/symbols.tsv)")
                continue
            results.append(compare(obj, fn, exe, a, args.verbose))
    return 0 if results and all(r == "match" for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())
