#!/usr/bin/env python3
"""Which functions use which platform API (make subsystems).

Each function in the game region is tagged with the API families it
reaches directly:

- imports, through their thunks (DDRAW, DINPUT, DSOUND, MSACM32, the
  registry, file I/O, the window and message loop, GDI, ...);
- entry points the game loads at run time: GetProcAddress's results are
  stored in globals, either one call at a time or from a table of
  (name, slot) pairs walked in a loop (OpenGL's and Glide's), and each
  function that uses such a global gets the family of its name;
- COM: the GUIDs (CLSIDs, IIDs) it passes, identified by name from the SDK
  headers on this machine: VC6's (tools/get_vc6.sh) and Wine's, read at run
  time, nothing copied into the repository;
- zlib: calls into the zlib region (config/regions.tsv), which is how the
  .wd archives are read.

Writes build/map/subsystems.tsv (build/lostsouls/map/ for that game; address, size, name, tags, what each tag
rests on) and subsystems.txt beside it (per family: functions, first and
last address, and the runs they form in link order).

  --family NAME   list that family's functions and evidence
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import struct
import sys
from collections import defaultdict
from collections.abc import Iterable
from pathlib import Path
from typing import TYPE_CHECKING

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import genv  # noqa: E402
import symbols  # noqa: E402

if TYPE_CHECKING:
    from ghidra.program.model.address import Address
    from ghidra.program.model.listing import Program

# imports by DLL, or (DLL, name pattern)
IMPORT_FAMILIES: list[tuple[str, str | None, str]] = [
    ("DDRAW.DLL", None, "ddraw"),
    ("DINPUT.DLL", None, "dinput"),
    ("DSOUND.DLL", None, "dsound"),
    ("MSACM32.DLL", None, "acm"),
    ("VERSION.DLL", None, "version"),
    ("IMM32.DLL", None, "ime"),
    ("ADVAPI32.DLL", r"^Reg", "registry"),
    ("GDI32.DLL", r"^(SetPixelFormat)$", "opengl"),
    ("GDI32.DLL", r"^(SetDeviceGammaRamp)$", "gamma"),
    ("GDI32.DLL", None, "gdi"),
    ("KERNEL32.DLL", r"^(CreateFileA|ReadFile|WriteFile|SetFilePointer|GetFileSize|FindFirstFileA|FindNextFileA|"
                     r"FindClose|DeleteFileA|CreateDirectoryA|RemoveDirectoryA|CopyFileA|GetTempFileNameA|"
                     r"GetTempPathA|GetFileTime|FlushFileBuffers)$", "file"),
    ("KERNEL32.DLL", r"^(QueryPerformanceCounter|QueryPerformanceFrequency|GetTickCount)$", "timer"),
    ("KERNEL32.DLL", r"^(GetDriveTypeA|GetVolumeInformationA)$", "cdrom"),
    ("KERNEL32.DLL", r"^(CreateProcessA)$", "process"),
    ("USER32.DLL", r"^(RegisterClassA|CreateWindowExA|DefWindowProcA|PeekMessageA|DispatchMessageA|"
                   r"TranslateMessage|ShowWindow|SetWindowPos|MoveWindow|AdjustWindowRect|GetWindowLongA|"
                   r"SetWindowLongA|UpdateWindow|DestroyWindow|PostQuitMessage|LoadIconA|LoadCursorA)$", "window"),
    ("USER32.DLL", r"Clipboard", "clipboard"),
    ("USER32.DLL", r"^(GetKeyboardState|GetAsyncKeyState|MapVirtualKeyA|keybd_event)$", "keyboard"),
    ("USER32.DLL", r"^(LoadStringA)$", "strings"),
    ("USER32.DLL", r"^(LoadMenuA|GetMenuItemCount|GetMenuItemInfoA)$", "menus"),
    ("USER32.DLL", r"^(ShowCursor|SetCursorPos|ClientToScreen)$", "cursor"),
    ("USER32.DLL", r"^(MessageBoxA)$", "messagebox"),
    ("OLE32.DLL", r"^(CoCreateGuid)$", "guid"),
]

# names resolved at run time, by pattern
DYNAMIC_FAMILIES: list[tuple[str, str]] = [
    (r"^(gl|wgl)[A-Z]", "opengl"),
    (r"^_?gr[A-Z]|^_?gu[A-Z]", "glide"),
    (r"^ijl", "jpeg"),
    (r"^(accept|bind|closesocket|connect|gethostbyname|gethostname|getsockname|htonl|htons|inet_addr|inet_ntoa|"
     r"ioctlsocket|listen|ntohl|ntohs|recv|recvfrom|select|send|sendto|setsockopt|socket|WSA\w+|__WSAFDIsSet)$", "net"),
    (r"^DirectDraw", "ddraw"),
    (r"^(GetMonitorInfoA|EnumDisplayMonitors|MonitorFromWindow)$", "monitor"),
    (r"^ShellExecute", "shell"),
    (r"^Variant", "oleaut"),
    (r"^SetThreadExecutionState$", "power"),
]

# SDK headers by family, for GUIDs
HEADER_FAMILIES: list[tuple[str, str]] = [
    (r"^(ddraw|ddrawex|dvp|d3d\w*|d3drm\w*)\.h$", "ddraw"),
    (r"^dsound\.h$", "dsound"),
    (r"^dinput\.h$", "dinput"),
    (r"^(dplay|dplay8|dplobby|dplobby8|dpaddr|dvoice)\.h$", "dplay"),
    (r"^(strmif|uuids|amstream|mmstream|ddstream|austream|control|evcode|amvideo|vfwmsgs|qedit)\.h$", "video"),
]

GUID_RE = re.compile(
    r"DEFINE_GUID\s*\(\s*(\w+)\s*,\s*(0x[0-9A-Fa-f]+)L?\s*,\s*(0x[0-9A-Fa-f]+)\s*,\s*(0x[0-9A-Fa-f]+)\s*,"
    r"\s*((?:0x[0-9A-Fa-f]+\s*,\s*){7}0x[0-9A-Fa-f]+)\s*\)")
UUIDS_RE = re.compile(
    r"OUR_GUID_ENTRY\s*\(\s*(\w+)\s*,\s*(0x[0-9A-Fa-f]+)\s*,\s*(0x[0-9A-Fa-f]+)\s*,\s*(0x[0-9A-Fa-f]+)\s*,"
    r"\s*((?:0x[0-9A-Fa-f]+\s*,\s*){7}0x[0-9A-Fa-f]+)\s*\)")

# a tagged function: entry, size, name, family -> the names it rests on
Row = tuple[int, int, str, dict[str, list[str]]]


def header_dirs() -> list[Path]:
    out: list[Path] = []
    vc = Path(os.environ.get("VC6_DIR", Path(os.environ.get("XDG_DATA_HOME", Path.home() / ".local/share"))
                              / "moon2510" / "vc6")) / "vc98" / "include"
    if vc.is_dir():
        out.append(vc)
    wine = shutil.which("wine")
    if wine:
        w = Path(wine).resolve().parent.parent / "include" / "wine" / "windows"
        if w.is_dir():
            out.append(w)
    return out


def guid_table() -> dict[bytes, tuple[str, str]]:
    """{16 bytes: (name, family)} from the SDK headers found."""
    table: dict[bytes, tuple[str, str]] = {}
    for d in header_dirs():
        for h in d.iterdir():
            fam = next((f for pat, f in HEADER_FAMILIES if re.match(pat, h.name.lower())), None)
            if fam is None:
                continue
            text = h.read_text(errors="replace")
            for m in list(GUID_RE.finditer(text)) + list(UUIDS_RE.finditer(text)):
                name, l, w1, w2, rest = m.groups()
                b8 = bytes(int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]+", rest))
                key = struct.pack("<IHH", int(l, 16), int(w1, 16), int(w2, 16)) + b8
                if key.count(0) >= 12:  # GUID_NULL and its aliases match any zeroed memory
                    continue
                table.setdefault(key, (name, fam))
    return table


def family_of_import(dll: str, name: str) -> str | None:
    for d, pat, fam in IMPORT_FAMILIES:
        if d == dll.upper() and (pat is None or re.search(pat, name)):
            return fam
    return None


def family_of_dynamic(name: str) -> str | None:
    for pat, fam in DYNAMIC_FAMILIES:
        if re.search(pat, name):
            return fam
    return None


def analyse(prog: Program) -> tuple[list[Row], int, int]:
    fm = prog.getFunctionManager()
    rm = prog.getReferenceManager()
    st = prog.getSymbolTable()
    lst = prog.getListing()
    mem = prog.getMemory()
    sp = prog.getAddressFactory().getDefaultAddressSpace()
    regions = symbols.load_regions()
    tags: defaultdict[int, defaultdict[str, set[str]]] = defaultdict(lambda: defaultdict(set))  # entry -> family -> evidence

    def entry_of(a: Address) -> int | None:
        f = fm.getFunctionContaining(a)
        if f is None or f.isThunk():
            return None
        return f.getEntryPoint().getOffset()

    def cstr(addr: int) -> str | None:
        bs = bytearray()
        try:
            for i in range(96):
                v = mem.getByte(sp.getAddress(addr + i)) & 0xFF
                if v == 0:
                    break
                if not 0x20 < v < 0x7F:
                    return None
                bs.append(v)
        except Exception:
            return None
        return bs.decode() if len(bs) >= 2 else None

    # 1. imports, through thunks and pointers to the IAT
    gpa_users: set[int] = set()
    for sym in st.getExternalSymbols():
        dll = sym.getParentNamespace().getName()
        name = sym.getName()
        fam = family_of_import(dll, name)
        is_gpa = name in ("GetProcAddress",)
        if fam is None and not is_gpa:
            continue
        seen, stack = set(), [sym.getAddress()] + [r.getFromAddress() for r in rm.getReferencesTo(sym.getAddress())]
        while stack:
            a = stack.pop()
            if a in seen:
                continue
            seen.add(a)
            for r in rm.getReferencesTo(a):
                f = fm.getFunctionContaining(r.getFromAddress())
                if f is None:
                    continue
                if f.isThunk():
                    stack.append(f.getEntryPoint())
                    continue
                e = f.getEntryPoint().getOffset()
                if is_gpa:
                    gpa_users.add(e)
                elif fam is not None:  # always: only GetProcAddress has none
                    tags[e][fam].add(name)
            e = entry_of(a) if a != sym.getAddress() else None
            if e is not None:
                if is_gpa:
                    gpa_users.add(e)
                elif fam is not None:
                    tags[e][fam].add(name)

    # 2. run-time entry points: globals that receive GetProcAddress's result
    slots: dict[int, str] = {}  # global address -> name
    # 2a. tables of (char *name, void **slot) pairs in initialized data
    # .rdata and .data hold the names and the slots; .data1, after them, slots only
    data_lo, data_hi, data_end = (mem.getBlock(n).getStart().getOffset() for n in (".rdata", ".data1", ".rsrc"))
    for blk in mem.getBlocks():
        if blk.isExecute() or not blk.isInitialized():
            continue
        a = blk.getStart().getOffset()
        end = blk.getEnd().getOffset() - 7
        run: list[tuple[str, int]] = []
        while a <= end:
            p, q = mem.getInt(sp.getAddress(a)) & 0xFFFFFFFF, mem.getInt(sp.getAddress(a + 4)) & 0xFFFFFFFF
            s = cstr(p) if data_lo <= p < data_hi else None
            if s and family_of_dynamic(s) and data_lo <= q < data_end:
                run.append((s, q))
                a += 8
                continue
            if len(run) >= 4:
                for s_, q_ in run:
                    slots[q_] = s_
            run = []
            a += 4
    # 2b. one call at a time: the name pushed, GetProcAddress called, EAX stored
    for e in gpa_users:
        f = fm.getFunctionAt(sp.getAddress(e))
        last = None
        pending = None
        for ins in lst.getInstructions(f.getBody(), True):
            mn = ins.getMnemonicString()
            for r in ins.getReferencesFrom():
                t = r.getToAddress().getOffset()
                s = cstr(t) if data_lo <= t < data_hi else None
                if s and family_of_dynamic(s):
                    last = s
            if mn == "CALL" and last:
                pending = last
                last = None
                continue
            if pending and mn == "MOV" and ins.getNumOperands() == 2 and str(ins.getOpObjects(1)[0]) == "EAX":
                for r in ins.getReferencesFrom():
                    if r.getReferenceType().isWrite():
                        slots[r.getToAddress().getOffset()] = pending
                pending = None
        # the loader itself
        for s in set(slots.values()):
            pass
    for q, s in slots.items():
        fam = family_of_dynamic(s)
        assert fam is not None  # slots only take names with a family
        for r in rm.getReferencesTo(sp.getAddress(q)):
            e = entry_of(r.getFromAddress())
            if e is not None:
                tags[e][fam].add(s)

    # 3. GUIDs passed by address
    table = guid_table()
    if table:
        for f in fm.getFunctions(True):
            if f.isExternal() or f.isThunk():
                continue
            for ins in lst.getInstructions(f.getBody(), True):
                for r in ins.getReferencesFrom():
                    t = r.getToAddress()
                    if not t.isMemoryAddress() or not data_lo <= t.getOffset() < data_hi:
                        continue
                    try:
                        b = bytes((mem.getByte(t.add(i)) & 0xFF) for i in range(16))
                    except Exception:
                        continue
                    hit = table.get(b)
                    if hit:
                        tags[f.getEntryPoint().getOffset()][hit[1]].add(hit[0])

    # 4. zlib's callers
    for f in fm.getFunctions(True):
        e = f.getEntryPoint().getOffset()
        if symbols.region_of(regions, e) != "zlib":
            continue
        for r in rm.getReferencesTo(f.getEntryPoint()):
            c = entry_of(r.getFromAddress())
            if c is not None and symbols.region_of(regions, c) == "game":
                tags[c]["zlib"].add(f.getName())

    rows: list[Row] = []
    for f in fm.getFunctions(True):
        e = f.getEntryPoint().getOffset()
        if e not in tags or symbols.region_of(regions, e) != "game":
            continue
        rows.append((e, int(f.getBody().getNumAddresses()), f.getName(),
                     {k: sorted(v) for k, v in tags[e].items()}))
    return rows, len(table), len(slots)


def runs(addrs: Iterable[int], all_entries: list[int], max_gap: int = 8) -> list[list[int]]:
    """Runs of tagged functions in link order, allowing max_gap untagged
    functions between members."""
    idx = {a: i for i, a in enumerate(all_entries)}
    out: list[list[int]] = []
    for a in sorted(addrs):
        if out and idx[a] - idx[out[-1][-1]] <= max_gap + 1:
            out[-1].append(a)
        else:
            out.append([a])
    return out


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--family")
    args = ap.parse_args()
    with genv.Program() as prog:
        rows, nguids, nslots = analyse(prog)
        entries = sorted(f.getEntryPoint().getOffset() for f in prog.getFunctionManager().getFunctions(True)
                         if not f.isExternal())
    out = genv.MAP_DIR
    out.mkdir(parents=True, exist_ok=True)
    with open(out / "subsystems.tsv", "w") as w:
        w.write("address\tsize\tname\ttags\tevidence\n")
        for e, size, name, t in rows:
            ev = "; ".join(f"{k}: {','.join(v[:6])}{',...' if len(v) > 6 else ''}" for k, v in sorted(t.items()))
            w.write(f"{e:08x}\t{size}\t{name}\t{','.join(sorted(t))}\t{ev}\n")
    fams: defaultdict[str, list[int]] = defaultdict(list)
    for e, _, _, t in rows:
        for k in t:
            fams[k].append(e)
    lines = [f"SDK GUIDs known: {nguids}; run-time entry-point slots found: {nslots}",
             f"{'family':10s} {'funcs':>5s}  {'first':8s} {'last':8s}  runs (start-end:count, link order, gaps of up to 8)"]
    for k in sorted(fams, key=lambda k: min(fams[k])):
        rs = runs(fams[k], entries)
        rtxt = " ".join(f"{r[0]:08x}-{r[-1]:08x}:{len(r)}" for r in rs[:8]) + (" ..." if len(rs) > 8 else "")
        lines.append(f"{k:10s} {len(fams[k]):5d}  {min(fams[k]):08x} {max(fams[k]):08x}  {rtxt}")
    (out / "subsystems.txt").write_text("\n".join(lines) + "\n")
    print("\n".join(lines))
    if args.family:
        for e, size, name, t in rows:
            if args.family in t:
                print(f"{e:08x} {size:6d} {name:28s} {', '.join(t[args.family][:10])}")


if __name__ == "__main__":
    main()
