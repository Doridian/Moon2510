# Layout: the game as shipped

What the Steam install holds, and what is known so far about each part.
Everything here comes from looking at the player's own files in
`orig-lostsouls/`; none of them is in the repository (CLAUDE.md, "Nothing of
the game").

## The release

| | |
| --- | --- |
| Game | Earth 2150: Lost Souls (TopWare/Reality Pump; this version 2004) |
| Store | Steam, app 259300 |
| Version | 2.1.0.1 (the executable's version resource) |
| Files | 137, 603 MB, every one's sha1 in `lostsouls.sha1` |

## The install

| path | what | notes |
| --- | --- | --- |
| `LostSouls.exe` | the game | 3.6 MB, PE32 i386, see below |
| `IJL10.DLL` | Intel JPEG Library 1.0 | third-party; the port replaces it with stb_image |
| `Setup.exe` | settings launcher | writes the registry; the port puts these settings in its own config file |
| `WDFiles/*.wd` | the data archives | 17 archives, 215 MB: a header, the members (zlib streams, or stored), and a directory at the end. The format is in docs/FORMATS.md, and `tools/wd.py` lists, extracts and rebuilds them |
| `Interface/*.tex`, `Language/*.lan` | files on their own | 28 textures and 3 language tables, read as an archive's members are; which copy of a name wins is in docs/FORMATS.md |
| `Video/*.wd1` | cutscenes | 44 files, 259 MB, AVIs (Indeo 5 and ADPCM, 256 by 192) under another extension |
| `Music/*.mp2` | music | 40 files, 84 MB, MPEG-1 Layer II audio, per faction (ED, LC, UCS) and mood (day, night, war, ambient, stat) |
| `Readme.txt`, `v21_Info.txt` | the publisher's readme | |
| `reg/` | Steam's install script | the registry values Steam sets: data path, which renderers are on. Not hashed: Steam rewrites it |

The archives' names say what is in them: `Interface`/`InterfaceEx`,
`Language`, `Levels`, `Meshes`, `Parameters`, `Players`, `Scripts`,
`Sounds`, `Terrains`/`TerrainsEx`, `Textures`, `Wave22kH`, and the patches
(`Update001`, `update002`, `Language21`, `Update21`). Paths in the executable
(`Textures\*.tex`, `Terrains\*.tex`, `Scripts\Campaigns\`,
`Scripts\AIPlayers\`, `*.ecoMP`) are the names inside them.

## The executable

| | |
| --- | --- |
| Format | PE32, i386, GUI, image base `0x00400000`, entry `0x00738F14` |
| Link time | 2004-06-29 |
| Linker | 6.00 (Visual C++ 6) |
| Rich header | C++ compiled with 12.00.9044 (183 objects), C with 12.00.9044 (10, zlib's) and 12.00.8047 (160, the C runtime's), plus MASM, resources and import libraries (docs/DECOMPILING.md, "The compiler") |
| Sections | `.text` 3.4 MB at `0x401000`; `.rdata` 96 KB; `.data` 116 KB on disk, 3.3 MB in memory (mostly bss); `.data1` 1.4 KB; `.rsrc` 63 KB |
| C++ | classes and virtual calls, no RTTI (compiled without `/GR`); about 130 `Class::member` strings, from the script interface and the debug output |
| Static libraries | the MSVC 6 C runtime; zlib 1.1.3 (its copyright strings) |

### .text, cut by what made it

`config/lostsouls/regions.tsv` has the ranges and their evidence. `make
regions-check` confirms that no library code calls into the game's, which
is what fixes the first boundary. The counts are from `make analyze`
(build/lostsouls/map/summary.txt):

| range | region | functions | what |
| --- | --- | --- | --- |
| `00401000`-`00719110` | game | 8781 | the developers' C++, 3.2 MB: everything we decompile |
| `00719110`-`0071ea10` | zlib | 39 | zlib 1.1.3, built from source with the game's compiler (adler32 first), only its inflate and deflate halves (no gzio, no crc32). 21 functions match our VC6's build byte for byte (`make zlib-check`, docs/DECOMPILING.md) |
| `0071ea10`-`00734c24` | asm | 138 | hand-written MMX routines (37 MASM objects), entered through a table of 132 pointers that one game function fills: probably the software renderer's span drawers. The port replaces the software renderer, so these are likely never decompiled |
| `00734c24`-`00735d24` | imports | 24 | jmp thunks for DirectDraw, DirectInput, ACM, IMM32 and VERSION, from their import libraries |
| `00735d24`-`0074577a` | crt | 372 | the MSVC 6 C runtime (12.00.8047); 38 named by Ghidra's Function ID. The port uses the platform's C library |

The link order is the game's objects, zlib's, the asm, then the libraries.
Within the game region the objects are still in link order, so a source
file's functions sit together (docs/SUBSYSTEMS.md, "Objects").

Ghidra also finds 424 candidate vtables (build/lostsouls/map/vtables.tsv).
There's no RTTI, so the classes have to be named from their constructors,
their strings and the script interface.

### What it imports

- **Graphics**: `DDRAW` (DirectDraw, and Direct3D through its COM
  interfaces), `opengl32` loaded at run time (`wgl*`), and 3dfx Glide 2
  and 3 (`glide2x.dll`, `glide3x.dll`) loaded at run time. Four
  renderers behind one interface, chosen in the registry under
  `Graphics\Enumeration`. `GDI32` for fonts and gamma.
- **Sound**: `DSOUND`, and `MSACM32` (the ACM codec) to decode the MP2
  music.
- **Input**: `DINPUT`, plus `USER32`'s keyboard state, and `IMM32` for input
  methods.
- **Video**: the cutscenes, through DirectShow's multimedia streams
  (`CoCreateInstance`).
- **Network**: DirectPlay through COM, and `ws2_32` loaded at run time.
  **Neither gets ported** (docs/ROADMAP.md, "Multiplayer").
- **JPEG**: `ijl10.dll`.
- **System**: the registry (`HKLM\Software\Reality Pump\LostSouls\BaseGame`)
  for settings and the data path, `VERSION`, the clipboard.

### Scripts

Campaigns, missions and the AI players are scripts, compiled to `.ecoMP` files
in `Scripts.wd`. The executable runs them and reports their errors by function
name and arguments (`Error in script -> ...`). An `.ecoMP` file is i386
machine code with relocation tables, linked against the game's natives when it
loads (docs/FORMATS.md). Much of the game's logic lives in the scripts, so the
port has to run the original `.ecoMP` files: translated to C or interpreted,
because it can't call 32-bit code.
