# Moon2510

A native port of *Earth 2150: Lost Souls* (TopWare/Reality Pump, 2004) for
Linux and Windows, built from a decompilation of its executable: the same game from
readable C++, with a Vulkan renderer and modern multiplayer.

**You need your own copy of the game** (Steam: *Earth 2150: Lost Souls*, app
259300, part of the Trilogy). None of the game's code or data is in this
repository, and none ever will be: the port reads the player's own install.

## Where it is

| | |
| --- | --- |
| Skirmishes, campaigns, saved games | work on Linux, and with the Windows version in Wine |
| Multiplayer | works, also between Linux and Windows, tested on one computer so far: host from the menu, others join with an invite. Not for the internet yet: its security review isn't finished |
| Picture | drawn with Vulkan, in any size, with anti-aliasing and texture filtering |
| Map editor | opens, hardly tested |
| Films, and the credits | skipped |
| macOS | on Apple's processors, new: whole recorded games play, few people have tried it. `tools/mac.py` builds the app (docs/PORT.md, "On a Mac") |
| Windows 10 and 11 (64 bits) | a zip with all it needs. Each build is started and tested on Windows by GitHub, but without the game. Nobody has played it on Windows yet, only in Wine on Linux: expect trouble there, and please report it |
| Downloads | not published yet. `make appimage` makes one file that runs on most Linux distributions, `make windows-zip` the zip for Windows, `tools/mac.py` the app on a Mac |

93.5 % of the game's functions (89.5 % by size) are decompiled. About 4,900
compile to exactly the original's code; the others were compared with it in an
emulator or by reading. Most of what's missing is left out on purpose: the old
Direct3D and Glide renderers, DirectPlay and the original's online lobby.

The original decides what's right: 17 recorded games and a person's 98-minute
match play tick for tick the same in the port. Expect bugs all the same:
few people have played it.

## Playing it on Windows

1. Install Lost Souls from Steam.
2. Unpack the whole zip to where you want it. There's no installer.
3. Start `moon2510.exe` in the folder. It isn't signed, so Windows may say that it
   protected your PC: choose "More info", then "Run anyway".
4. It finds the game in Steam's libraries, and asks for its folder if it doesn't.

You need a graphics card whose driver has Vulkan 1.3. When you host a game for others,
Windows asks whether to let Moon2510 through: choose "Allow". Settings, saved games
and the log are in `%LOCALAPPDATA%\moon2510-player`. `README.txt` in the folder has more.

There's no download yet. The zip is made on Linux, with Nix: `make windows-zip`
([docs/PORT.md](docs/PORT.md), "The zip for Windows").

## Playing it on Linux

With an install of Lost Souls and these:

- gcc with the C library's headers for 32 bits (`gcc-multilib` or `lib32-glibc`; the
  build asks the compiler how the original, a 32-bit program, lays things out), and
  the libraries SDL3, zlib and FreeType with their headers
- a graphics card whose driver has Vulkan 1.3
- Python 3.12 or later, and gdb (the build reads the types' layouts with it)
- Go 1.26 or later, for multiplayer; without it everything else still builds

With Nix, NixOS included, `nix develop` opens a shell with the compiler, the
libraries and Go in it (`flake.nix`): run the `make port` commands in there.

```
git clone https://github.com/Doridian/Moon2510 && cd Moon2510
make setup      # once: Python's packages, and a hook that keeps the game out of git
make import     # copies your Steam install and checks it (or GAME=/path/to/it)
make port-play  # builds the game and starts it
```

`make port-play ARGS="--anti-aliasing 8"` draws with smooth edges,
`ARGS=--help` lists the rest. Settings and saved games are in
`~/.local/share/moon2510-player`. More: [docs/PORT.md](docs/PORT.md).

## Rust skirmish prototype

[Build and play the Rust client](rust/README.md) in a terminal or a wgpu
window. It can run a small match on synthetic terrain or a level from your
installation. The playable C++ release and its build instructions above are unchanged.

## Working on it

[docs/CONTRIBUTING.md](docs/CONTRIBUTING.md) has the setup and the rules, for
people and for AI agents.

| Path | What |
| --- | --- |
| `src/` | the game, decompiled |
| `port/` | what's new: window, sound, files, the Vulkan renderer (`port/render`), multiplayer (`port/net`) |
| `config/` | our names for functions, classes and data, with evidence |
| `tools/` | analysis, the port's build, replays, the game's file formats |
| `docs/` | [the port](docs/PORT.md), [multiplayer](docs/NETPLAY.md), [file formats](docs/FORMATS.md), [the recorded games](docs/REPLAY.md), [the plan](docs/ROADMAP.md) |

Until the tag `vc6-last` each function was also compiled with the original's compiler,
compared with its code and played inside it. The work began on another game of the trilogy, *Escape from the Blue Planet*; the
tag `e2150-baseline` has that state.

## Licence and credits

AGPL-3.0; third-party code is listed in [NOTICES.md](NOTICES.md). The method
follows LEGO Island's isledecomp/isle-portable, re3 and OpenRCT2.

Earth 2150 is a trademark of its owners. This project isn't affiliated with or
endorsed by them.
