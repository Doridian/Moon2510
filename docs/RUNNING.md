# What the original needs to run

What the original program asks of Windows as it starts, and what goes wrong with it
today. The port has its own ways for all of it (docs/PLATFORM.md); this says what they
stand for. Under Wine it ran on a hidden display with a tool of ours, which left the
repository in December 2026 (tag `vc6-last`, `tools/run.py`).

## Its settings

Each of these comes from the code that reads it. The game reads its
settings from `HKCU\Software\Reality Pump\LostSouls\BaseGame` first and from
the same key under HKLM second. Steam writes the install's values under HKLM,
`Setup.exe` the player's under HKCU.

- **The install check** (0x718a60) needs `FileSystem\DataPath` under the
  key in string resource 0x1f00 (`...\BaseGame`) to be a non-empty
  string. Without it, the game shows the message in string 0x1f40 and
  quits. The value and subkey names are strings 0x1f03 and 0x1f10.
- **`DataPath`** (read at start-up by 0x70e3d0, which 0x40bb90 calls with
  the names in strings 0x1f03, 0x1f10 and 0x1f11): a `;`-separated list of
  `<directory>/<pattern>` entries. The directory must be absolute (a
  drive letter or `\\`) and contain no wildcard. A `/` in the pattern
  becomes `\`, and an entry without `/` is skipped. Each pair goes to the
  archive search (docs/SUBSYSTEMS.md). Steam writes `<install>/>`. `OutputDir` (string 0x1f11) is where the game writes.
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
  OpenGL's is `OpenGL Hardware` (0x5fef40, with one monitor), `RendererType` 1.
- **OpenGL**: 0x5ffc90 skips the enumeration when `OpenGL` under
  `Graphics\Enumeration` is 0, and 0x5fef40 lists `OpenGL Hardware` only
  when `Hardware` there isn't. It takes a pixel format that supports OpenGL
  with RGBA, two buffers, 16 bits of depth or more and 16, 24 or 32 of
  colour; its modes are a fixed list, 640x480 to 1280x1024. Under Wine and
  Xvfb it plays on Mesa's software renderer. Its start (0x5fb620) calls
  `scanf` where it means `sscanf`, so it reads the version of OpenGL from
  the standard input, and waits if there's nothing.
- **The rest** (gamma, sound, interface, processor) is written as
  `Setup.exe` saves it by default. The game runs without these values but
  falls back to defaults of its own.

## Wine

- **The mouse** is read through DirectInput as relative motion, so the game's cursor
  doesn't follow absolute positions: it moved about 1.6 game pixels per pointer pixel
  (measured, not derived).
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

- **The films** don't play under Wine 11.23 either way. They're AVIs (Indeo
  5), and a script's film (0x5743c0) opens through 0x68c0d0, which connects
  the splitter's first pin to the audio decoder and the second to the
  video's. Wine's `quartz` crashes on the first (a null
  pointer, as it looks for a decoder).

## Fast CPUs

On a CPU whose time stamp counter runs at 4.295 GHz or more, the original
runs its simulation as fast as it can: the day passes in seconds and a
skirmish is lost before it's seen. It's a 32-bit overflow in the game's
tick interval, not Wine (docs/GAME.md, "The clock"), mended in `src/clock.cpp`.
