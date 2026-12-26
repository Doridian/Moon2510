# Running the original

The hook DLL and the replay harness (docs/ROADMAP.md, phase 2) need the
original game running, on Linux under Wine, without a window on the
desktop. `tools/run.py` does that:

```
tools/run.py start            # Xvfb, the Wine prefix, the registry, the game; returns once its window is up
tools/run.py shot [FILE]      # a screenshot (default build/lostsouls/run/shot.png)
tools/run.py key s            # keys by X keysym name; `type TEXT`, `move DX DY`, `click`
tools/run.py stop             # the game, the prefix's Wine processes, the Xvfb
```

It needs Wine (a WoW64 build is fine), `Xvfb`, `xdotool` and ImageMagick's
`import`. On Arch: `pacman -S wine xorg-server-xvfb xdotool imagemagick`.
Under Xvfb, Direct3D goes through Wine's OpenGL to Mesa's software
renderer (llvmpipe): it works, but slowly. The main menu takes 30 s or
more to come up, so wait for it (`shot`) before sending keys.

Several games run side by side as instances: with `E2150_RUN=NAME`, every
`run.py` command works on its own run directory, `build/lostsouls/run-NAME/`,
and its own prefix, the default one's path with `-NAME` after it (made the
first time it's used). Each instance has its own Xvfb display.

The prefix is `~/.local/share/moon2510/wine-game-lostsouls`, or
`$E2150_WINEPREFIX` with `-lostsouls` after it. It holds only this game, so
`stop`'s `wineserver -k` touches nothing else. `build/lostsouls/run/` links
the player's files from `orig-lostsouls/`, and the game writes its own files
to `build/lostsouls/run/out/` (players, saves and its crash log,
`<computer>-Errors.txt`, with registers and a call stack). `start --hook` runs
the game through the hook DLL (docs/HOOK.md), `--hooks-off NAMES` leaves those
functions the original's (`*,!NAME`: all but NAME), `--speed N` runs the
game's time N times as fast, and `--trace FILE` turns the harness's probes on,
their trace in FILE, and with it `--orders FILE` gives recorded orders by tick
and `--record FILE` records the interface's (docs/HOOK.md, "Orders"). In a
game, hold a click (`click --hold 0.25`): the game reads the mouse through
DirectInput, which misses a quick one, and moving the cursor to the screen's
edge scrolls the map. `start --visible` runs on `$DISPLAY` instead of a fresh
Xvfb, and `--debug +relay,-heap` sets `WINEDEBUG` (the log is
`build/lostsouls/run/wine.log`). Relay traces grow fast: about 4 GB a minute
in the menu.

Without `--visible` the game is silent: its prefix has no sound driver.

`start --window` without `--visible` draws on the graphics card instead of
Xvfb: the game runs in `gamescope --backend headless`, on a display of its own
that nobody sees. `shot`, `key`, `move`, `click` and the harness work the same.
It's not the default. Processor time in a skirmish at 20 frames a second,
in cores (Ryzen 9 9950X3D, RTX 5090, Wine 11.23, the display server
included):

| | Xvfb | gamescope |
|---|---|---|
| Direct3D | 0.41 | 0.06 |
| OpenGL | 1.11 | 0.06 |

The game's window has the title `Lost Souls 2.1`. The menus, a skirmish, the
Lunar Corporation's first mission and the tutorial have been seen to run, with
Direct3D and with OpenGL (`--renderer opengl`), on Xvfb and in gamescope.

To play the original yourself, and have the game recorded for the replay
harness, use `tools/recording.py start` (docs/HOOK.md, "Recordings").

## What the game needs

Each of these comes from the code that reads it. The game reads its
settings from `HKCU\Software\Reality Pump\LostSouls\BaseGame` first and from
the same key under HKLM second. `run.py` writes the install's values
under HKLM and the player's under HKCU, as Steam and `Setup.exe` do.

- **The install check** (0x718a60) needs `FileSystem\DataPath` under the
  key in string resource 0x1f00 (`...\BaseGame`) to be a non-empty
  string. Without it, the game shows the message in string 0x1f40 and
  quits. The value and subkey names are strings 0x1f03 and 0x1f10.
- **`DataPath`** (read at start-up by 0x70e3d0, which 0x40bb90 calls with
  the names in strings 0x1f03, 0x1f10 and 0x1f11): a `;`-separated list of
  `<directory>/<pattern>` entries. The directory must be absolute (a
  drive letter or `\\`) and contain no wildcard. A `/` in the pattern
  becomes `\`, and an entry without `/` is skipped. Each pair goes to the
  archive search (docs/SUBSYSTEMS.md). Steam writes `<install>/>`, and so
  does `run.py`. `OutputDir` (string 0x1f11) is where the game writes.
- **`Graphics\Default`**: 0x60b490 returns `RendererType` when all of
  `Renderer`, `Width`, `Height`, `BitDepth` and `RendererType` exist. WinMain
  (0x409a90) then enumerates that one family: 1 is OpenGL (0x5ffc90,
  `opengl32.dll`), 2 is Glide (0x5ef9f0, which loads `glide3x.dll`), 3 is
  DirectDraw and Direct3D (0x5ccb50, 0x5cd240, 0x5ccbd0). 0x60aea0 then
  looks for the enumerated device whose name is `Renderer` and whose modes
  include `Width`×`Height`×`BitDepth`, and reads `FullScreen` if present.
  If no device matches, WinMain starts `Setup.exe` (string 0x2080) with the
  game's path and exits. So with a wrong renderer, the game seems to quit
  silently unless `Setup.exe` sits beside it. Under Wine the Direct3D device
  is `display Direct3D HAL`, the name `Setup.exe` saves.
  OpenGL's is `OpenGL Hardware` (0x5fef40, with one monitor), and
  `run.py start --renderer opengl` writes `RendererType` 1 and that name.
- **OpenGL**: 0x5ffc90 skips the enumeration when `OpenGL` under
  `Graphics\Enumeration` is 0, and 0x5fef40 lists `OpenGL Hardware` only
  when `Hardware` there isn't. It takes a pixel format that supports OpenGL
  with RGBA, two buffers, 16 bits of depth or more and 16, 24 or 32 of
  colour; its modes are a fixed list, 640x480 to 1280x1024. Under Wine and
  Xvfb it plays on Mesa's software renderer. Its start (0x5fb620) calls
  `scanf` where it means `sscanf`, so it reads the version of OpenGL from
  the standard input: `run.py` starts the game with an empty one.
- **The rest** (gamma, sound, interface, processor) is written as
  `Setup.exe` saves it by default. The game runs without these values but
  falls back to defaults of its own.

## Wine

- **WoW64.** A 32-bit program's `HKLM\Software` is
  `HKLM\Software\Wow6432Node` in a WoW64 prefix, so `run.py` imports its
  `.reg` with `C:\windows\syswow64\regedit.exe`.
- **One display per Wine session.** A Wine session started on one display
  (by `wineboot` or `regedit`) keeps that display's size. The next program
  in the session then gets a desktop as big as that display, and the game
  sits off-screen. So `run.py` runs its setup on the display the game will
  use, and waits for the session to end before starting the game.
- **A Wine desktop.** Xvfb has no window manager, so Wine never makes the
  game the foreground window. DirectInput then delivers no input. In a
  Wine desktop (`explorer /desktop=...`) Wine manages the foreground
  itself.
- **The mouse** is read through DirectInput as relative motion, so the
  game's cursor doesn't follow absolute positions. `run.py move` sends
  relative motion. Here the cursor moved about 1.6 game pixels per pointer
  pixel (measured, not derived).
- **DirectShow and the music.** The game plays its music (`Music/*.mp2`)
  and some interface sounds through DirectShow: `amstream`'s
  multimedia stream and `quartz`'s filter graph (0x68c0d0 and the music
  thread in 0x684fb0). Wine's DirectShow decodes through GStreamer,
  which needs `mpegaudioparse` and `mpg123audiodec` (gst-plugins-good) for
  MPEG audio. Without them two things go wrong:
  - The music thread retries the graph forever, and the main thread
    stops in 0x688fa0, waiting with no timeout on a semaphore
    (g_channels_semaphore). The game freezes on its first frame. With DirectShow
    disabled it doesn't, but the link between the two threads hasn't been
    traced.
  - 0x68c0d0 checks only its first `CoCreateInstance`. When `amstream`
    succeeds and `quartz` fails, it dereferences null.

  So by default `run.py` disables both DLLs. The first call then fails,
  and the music and the sounds are skipped cleanly. `start --music` keeps
  them, for a system with gst-plugins-good. With those plugins the game
  plays its music (heard as samples in a sound server of the test's own,
  which `E2150_AUDIO=pulse` and `PULSE_SERVER` give a hidden game).
- **The films** don't play under Wine 11.23 either way. They're AVIs (Indeo
  5), and a script's film (0x5743c0) opens through 0x68c0d0, which connects
  the splitter's first pin to the audio decoder and the second to the
  video's. With `--music` Wine's `quartz` crashes on the first (a null
  pointer, as it looks for a decoder). So the hook DLL's `probe_film`
  (hook/recording.cpp), when it traces, passes films over.

## Fast CPUs

On a CPU whose time stamp counter runs at 4.295 GHz or more, the original
runs its simulation as fast as it can: the day passes in seconds and a
skirmish is lost before it's seen. It's a 32-bit overflow in the game's
tick interval, not Wine (docs/HOOK.md, "The clock"). `start --hook` runs
with the fix. On such a processor (a Ryzen 9 9950X3D) a skirmish without
the hook DLL is lost within half a minute, and the menu keeps nine cores busy
on Xvfb, where with the DLL it takes 0.4 of one.
