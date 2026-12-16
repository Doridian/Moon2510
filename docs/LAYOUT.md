# Layout: the game as shipped

What the Steam install holds, and what is known so far about each part.
Everything here comes from looking at the player's own files in `orig/`;
none of them is in the repository (CLAUDE.md, "Nothing of the game").

## The release

| | |
| --- | --- |
| Game | Earth 2150: Escape from the Blue Planet (TopWare/Reality Pump, 2000) |
| Store | Steam, app 253880 ("Earth 2150 Trilogy"), depot build 7010838 |
| Version | 2.8.7.1 (the executable's version resource) |
| Files | 113, 765 MB, every one's sha1 in `e2150.sha1` |

The trilogy's other two games, The Moon Project and Lost Souls, are
separate Steam apps on the same engine, and aren't installed yet. They're
later targets (docs/ROADMAP.md, phase 8).

## The install

| path | what | notes |
| --- | --- | --- |
| `Earth2150.exe` | the game | 3.5 MB, PE32 i386, see below |
| `ijl10.dll` | Intel JPEG Library 1.0 | third-party; the port replaces it with stb_image |
| `Setup.exe` | settings launcher | writes the registry; the port puts these settings in its own config file |
| `WDFiles/*.wd` | the data archives | 21 archives, 255 MB: a header, the members (zlib streams, or stored), and a directory at the end. The format is in docs/FORMATS.md, and `tools/wd.py` lists, extracts and rebuilds them |
| `Video/*.wd1` | cutscenes | 58 files, 447 MB, MPEG-1 program streams (`00 00 01 BA`) under another extension |
| `Music/*.mp2` | music | 31 files, 61 MB, MPEG-1 Layer II audio, per faction (ED, LC, UCS) and mood (day, night, war, ambient, stat) |
| `ReadMe.txt` | the publisher's readme | |
| `reg/` | Steam's install script | the registry values Steam sets: data path, which renderers are on. Not hashed: Steam rewrites it |

The archives' names say what is in them: `Interface`/`InterfaceEx`,
`Language`, `Levels`, `Meshes`, `Parameters`, `Players`, `Scripts`,
`Sounds`, `Terrains`/`TerrainsEx`, `Textures`, and two patches
(`Update001`, `Update002`). Paths in the executable (`Textures\*.tex`,
`Terrains\*.tex`, `Scripts\Campaigns\`, `Scripts\AIPlayers\`, `*.eco`)
are the names inside them.

## The executable

| | |
| --- | --- |
| Format | PE32, i386, GUI, image base `0x00400000`, entry `0x00720BA3` |
| Link time | 2000-07-26 |
| Linker | 6.00 (Visual C++ 6) |
| Rich header | C++ compiled with 12.00.8447 (179 objects), C with 12.00.8168, plus MASM, resources and import libraries; the exact VC6 service pack is still to be pinned (phase 1) |
| Sections | `.text` 3.3 MB at `0x401000`; `.rdata` 84 KB; `.data` 104 KB on disk, 3.2 MB in memory (mostly bss); `.data1` 1.4 KB; `.rsrc` 62 KB |
| C++ | classes and virtual calls, no RTTI (compiled without `/GR`); about 135 `Class::member` strings, from the script interface and the debug output |
| Static libraries | the MSVC 6 C runtime; zlib 1.1.3 (its copyright strings) |

### .text, cut by what made it

`config/regions.tsv` has the ranges and their evidence. `make
regions-check` confirms that no library code calls into the game's, which
is what fixes the first boundary. The counts are from `make analyze`
(build/map/summary.txt):

| range | region | functions | what |
| --- | --- | --- | --- |
| `00401000`-`00701030` | game | 8411 | the developers' C++, 3.0 MB: everything we decompile |
| `00701030`-`00706bd0` | zlib | 39 | zlib 1.1.3, built from source with the game's compiler (adler32 first), only its inflate and deflate halves (no gzio, no crc32). 25 functions match a VC6 build byte for byte and are named (`make zlib-check`, docs/DECOMPILING.md) |
| `00706bd0`-`0071d204` | asm | 134 | hand-written MMX routines (38 MASM objects), entered through a table of 132 pointers that one game function fills: probably the software renderer's span drawers. The port replaces the software renderer, so these are likely never decompiled |
| `0071d204`-`0071e2bc` | imports | 12 | jmp thunks for DirectDraw, DirectInput, ACM and VERSION, from their import libraries |
| `0071e2bc`-`0072a92a` | crt | 311 | the MSVC 6 C runtime (RTM's static library, 12.00.8168); 38 named by Ghidra's Function ID. The port uses the platform's C library |

The link order is the game's objects, zlib's, the asm, then the libraries.
Within the game region the objects are still in link order, so a source
file's functions sit together. The boundaries between objects are still to
be found (phase 1, "the map").

Ghidra also finds 412 candidate vtables (build/map/vtables.tsv). There's
no RTTI, so the classes have to be named from their constructors, their
strings and the script interface.

### What it imports

- **Graphics**: `DDRAW` (DirectDraw, and Direct3D through its COM
  interfaces), `opengl32` loaded at run time (`wgl*`), and 3dfx Glide 2
  and 3 (`glide2x.dll`, `glide3x.dll`) loaded at run time. Four
  renderers behind one interface, chosen in the registry under
  `Graphics\Enumeration`. `GDI32` for fonts and gamma.
- **Sound**: `DSOUND`, and `MSACM32` (the ACM codec) to decode the MP2
  music.
- **Input**: `DINPUT`, plus `USER32`'s keyboard state.
- **Video**: the MPEG-1 cutscenes, through COM (`CoCreateInstance`):
  DirectShow is likely, to be confirmed.
- **Network**: DirectPlay through COM, and `ws2_32` loaded at run time.
  **Neither gets ported** (docs/ROADMAP.md, "Multiplayer").
- **JPEG**: `ijl10.dll`.
- **System**: the registry (`HKLM\SOFTWARE\Topware\Earth 2150\BaseGame`)
  for settings and the data path, `VERSION`, the clipboard.

### Scripts

Campaigns, missions and the AI players are scripts, compiled to `.eco`
files in `Scripts.wd`. The executable runs them and reports their errors
by function name and arguments (`Error in script -> ...`). An `.eco`
file is i386 machine code with relocation tables, linked against the
game's natives when it loads (docs/FORMATS.md). Much of the game's logic
lives in the scripts, so the port has to run the original `.eco` files:
translated to C or interpreted, because it can't call 32-bit code.
