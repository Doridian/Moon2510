---
name: prove-change
description: Which of Moon2510's checks prove a change, by what was changed, how to run them side by side, and which can run on another machine. Use before committing or handing over any change to src/, port/, tools/ or config/, and when asked whether something is tested.
---

# Prove a change

Always: `make selftest typecheck lint`. Then by what changed:

| Changed | Run |
|---|---|
| `src/`, only its form (names, types, splitting) | the port's objects compared with those before (`tools/names.py proof BEFORE AFTER`): the machine code stays the same; where the compiler orders it otherwise, the replays |
| `src/`, what a function does | the original read where it's in question (`tools/exe.py NAME`), then the replays |
| anything the simulation may touch | `make port-replay GAME=skirmish`, `mission`, `lc`, `savelc`, `battle`, `battle2`: tick for tick the original's |
| `port/render/`, drawing | `make platform-check render-check`, the second with `ON=software` too; `tools/port_replay.py --pictures` before and after; a look with the skill `play-hidden` |
| `port/render/underground.cpp`, who sees whom | `make underground-check` too |
| `port/platform/`, window, input, files | `make platform-check`, `play-hidden`, and natively under Wayland |
| `art/pictures/` | `make pictures-check` where the game is (CI does it without), and a look with `play-hidden` |
| `port/platform/windows/`, `tools/windows*.py` | `make windows-zip windows-check`; `port_replay.py --windows` where the simulation may be touched |
| `port/net/`, turns, setup | `make hub-check turns-check setup-check same-check net-check orders-check` |
| what reads a file: `src/stream.cpp`, `index.cpp`, `mesh.cpp`, `paramfile.cpp` and the like, `port/platform/png.cpp`, `ownsounds.cpp` | `make files-check`; `MORE=--game` with the game's own files, which all have to be taken |
| `port/runtime/eco_*`, scripts | `make eco-c-test`, and the replays |
| the build, `flake.nix`, CI | a build from nothing (`MOON_CACHE=off`), `make port-facts-check`; the AppImage or the zip for Windows if it's concerned (`make windows-zip windows-check`) |

- **The replays, fast and in full.** While you work: `make port-replay FAST=1` (all the games in a minute or two; `GAME=skirmish,lc` for some). Before a merge: the same without `FAST=1`, which is the run that counts (docs/REPLAY.md, "Fast, and what counts"): it draws, and needs a graphics card with Vulkan; the fast one needs none, but for `goals` and `mouse`. Say which one ran.
- **Independent checks run side by side**, heavy ones under `nice -n 10`. A long one is split (games, seeds) rather than left out.
- **What needs nothing of the game** can run on another machine: the port's build, selftest, `hub-check`, `platform-check`, `render-check ON=software`, `turns-check`, `setup-check`, `files-check`, linters, fuzzing. See CLAUDE.md, "Heavy work".
- **What needs the game's files or its traces** (the replays, `same-check`, `net-check`, `orders-check`) runs where they are, unless their owner has allowed them for another machine by name: then see "The native replays on another machine".
- **A difference is explained, not tolerated.** Find its cause before anything is loosened. Try the check on the version before: it may have been there.
- Make sure the check can fail: with the mend taken out, it has to.
- **Report** what ran with its numbers (ticks, games), and what didn't run or wasn't reached, by name.

## The native replays on another machine

Only where the owner of the files has said that the game's files and the recorded games may go to that machine; never the player's own directory.

- It needs the tree, `orig-lostsouls/` and the original's traces in `build/lostsouls/port/original/`: `GAME.original.trace`, `GAME.original.trace.speed` and, where there is one, `GAME.original.input.log`.
- Once, before games run side by side: `nix develop -c python3 -I tools/port.py link --harness`. Then a game each: `E2150_RUN=r-skirmish python3 -I tools/port_replay.py --game skirmish`.
- **`E2150_RUN` is another one for each game that runs at the same time**: it's their run directory. Six at a time did well on 14 threads. The hidden screen is made by the tool.
- Without a graphics card there: `--fast`, and `goals` and `mouse` elsewhere.
- `python3 -I`, not `.env/bin/python`, which isn't there; for make `PY="python3 -I"`.
- What counts is the line "GAME: N ticks the original's", not only the exit code.
- A difference: the same game from a worktree at the commit before, on the same machine, says whether it's new.
- On 14 threads of a fast desktop: the link from nothing under a minute, a game 70 to 215 seconds, all 17 in 7 minutes; `turns-check` 2, `same-check` 3, `net-check` 10 minutes (it needs `link --harness --net hub` too).
- `port-slots` and `port-width` need clang++, which the flake's shell hasn't.
