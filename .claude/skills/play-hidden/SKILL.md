---
name: play-hidden
description: Runs Moon2510's native game on a hidden display with its own player's directory and no sound, clicks through it and takes pictures. Use to see a change in the real game, to reproduce a bug from the menus or a skirmish, to take before and after pictures, or to try several versions side by side, without touching anybody's screen or saved games.
---

# Play hidden

`tools/hidden_play.py` does it (its `--help` has every action). From the worktree with the change:

```
P=".env/bin/python -I tools/hidden_play.py"
.env/bin/python -I tools/port.py link       # the program, if it isn't built
$P start --name mine -- --install orig-lostsouls      # 1024x768; --size for others
$P do --name mine @/path/menu.png                      # look, then click
$P do --name mine 280,363 +2500 @/path/skirmish.png
$P log --name mine
$P stop --name mine
```

- **Look at each picture** before the next click: places aren't guessed, and they change with the size. Wait after what loads.
- Several at once under different names, e.g. one built from main and one with the change (`--program`), with the same clicks.
- The player's directory is new each time. For somebody's settings or saved games give a copy's source with `--player DIR`.
- `--windows` starts the build for Windows in Wine (docs/PORT.md, "For Windows"; `MOON_WINE` names Wine's directory). It takes longer to start, and the Print key makes no screenshot there.
- Always `stop`. Never start the game on the display of the person at the machine unless they asked for it.
- Pictures show the game: they stay out of the repository, issues and pull requests.
- It's drawn by the graphics card, in a gamescope of its own that no screen shows (`DISABLE_GAMESCOPE_WSI` is set).
- Wayland, a window manager, real sound and the display's true frame rate aren't covered: say so.
- A game that has to be the same to the tick is proven by a replay, not by looking: skill `prove-change`.
