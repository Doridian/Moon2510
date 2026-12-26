---
name: prove-change
description: Which of Moon2510's checks prove a change, by what was changed, how to run them side by side, and which can run on another machine. Use before committing or handing over any change to src/, port/, hook/, tools/ or config/, and when asked whether something is tested.
---

# Prove a change

Always: `make selftest typecheck lint`. Then by what changed:

| Changed | Run |
|---|---|
| `src/`, only its form (names, types, splitting) | `make hook-objects`, and the objects compared with those before: the machine code stays the same |
| `src/`, a function's code | `make compare`; if it doesn't match, `make equivcheck FN=NAME` and `make tellcheck`; then the replays |
| anything the simulation may touch | `make port-replay GAME=skirmish`, `mission`, `lc`, `savelc`, `battle`, `battle2`: tick for tick the original's |
| `port/render/`, drawing | `make platform-check`; `tools/port_replay.py --pictures` before and after; a look with the skill `play-hidden` |
| `port/platform/`, window, input, files | `make platform-check`, `play-hidden`, and natively under Wayland |
| `port/net/`, turns, setup | `make hub-check turns-check setup-check same-check net-check orders-check` |
| `port/runtime/eco_*`, scripts | `make eco-c-test`, and the replays |
| the build, `flake.nix`, CI | a build from nothing (`MOON_CACHE=off`), `make port-facts-check`; the AppImage if it's concerned |

- **Independent checks run side by side**, heavy ones under `nice -n 10`. A long one is split (games, seeds) rather than left out.
- **What needs nothing of the game** can run on another machine: the port's build, selftest, `hub-check`, `platform-check`, `turns-check`, `setup-check`, `same-check`, `queuecheck`, linters, fuzzing. See CLAUDE.md, "Heavy work".
- **What needs the game's files, its traces or VC6** runs where they are: the replays, `compare`, `equivcheck`, `frames-check`, `orders-check`.
- **A difference is explained, not tolerated.** Find its cause before anything is loosened. Try the check on the version before: it may have been there.
- Make sure the check can fail: with the mend taken out, it has to.
- **Report** what ran with its numbers (ticks, games), and what didn't run or wasn't reached, by name.
