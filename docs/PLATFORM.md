# The platform's interface

What the game's own code asks of Windows, by subject, and where the port
cuts it, so that phase 4 (docs/ROADMAP.md) can put SDL3 behind it. The
drawing has its own page, docs/RENDERER.md; DirectPlay and Winsock are cut
off as a whole (docs/SUBSYSTEMS.md, "The DirectPlay seam").

Names are `src/`'s. The calls come from

```
make imports                # every import, its users counted, their files
tools/imports.py GetTickCount 'Reg.*'   # who uses these
```

`tools/imports.py` reads them from the executable, so a function that isn't
in `src/` yet shows as `-`. It lists 172 functions of 11 libraries. It sees
the import table only: COM's methods, and what's found with
`GetProcAddress`, aren't in it. Statements about code with no file in
`src/` below come from Ghidra's reading alone.

Three words are used about each part:

- **the same**: a replay has to come out tick for tick, so the port must give
  the simulation the same bits here;
- **as good**: the player notices, no tick does;
- **free**: the port does it its own way or not at all.

## In short

| Subject | The seam | What must be the same |
| --- | --- | --- |
| window | `CreateMainWindow` and five small functions in `src/winmain.cpp`, `WindowProc` | nothing |
| frames and ticks | `run_frames`, `run_ticks`, `run_tick_thread`, `set_game_paused` | one tick at a time, never beside a frame |
| clock | `game_clock`, `measure_clock_rate` | nothing: only how often ticks come |
| input | `tick_input`, which calls `mouse_message` | nothing: orders reach a tick as data |
| sound | `start_sound`, `run_sound` and what the threads share | nothing |
| files | `FileStream`, `NameIndex::add_matching_in_directory` | which copy of a name wins, every byte |
| settings | `SettingsKey` | nothing |
| text | `GameFont` | nothing; the layout follows the metrics |
| resources | `LoadStringA`, the dialogs and the menus | the texts that name files |
| scripts' code | `LinkedScriptImage` | all of it: docs/SCRIPTS.md |
| films | `MoviePlayer`, `show_films`, `show_film` | nothing |
| numbers | the C runtime's `rand()`, the FPU's precision | both, where the ticks use them |

## The window and its messages

| Function | | Calls |
| --- | --- | --- |
| 0x40a860 `RegisterWindowClass` | the class | `RegisterClassA`, `LoadIconA`, `LoadCursorA` |
| 0x40a8d0 `CreateMainWindow` | the window, a semaphore and two events | `CreateWindowExA`, `CreateSemaphoreA`, `CreateEventA` |
| 0x40a9e0 `show_in_window` | with a frame, 640 by 480 inside | `SetWindowLongA`, `SetWindowPos`, `GetSystemMetrics` |
| 0x40aa50 `size_window_called` | that large inside | `AdjustWindowRect`, `MoveWindow` |
| 0x40aae0 `show_full_screen` | over the whole screen | `SetWindowLongA`, `ShowWindow` |
| 0x40ab20 `show_main_window` | shown, and in front | `ShowWindow`, `UpdateWindow`, `SetForegroundWindow` |
| 0x40b7a0 `move_window_called` | moved to a place | `MoveWindow` |
| 0x40b350 `dispatch_waiting_messages` | the messages waiting handled | `PeekMessageA`, `DispatchMessageA` |
| 0x40b3b0 `WindowProc` | the messages | `DefWindowProcA` |

There's one window, `g_hMainWindow`. WinMain (0x409a90) destroys it and
makes another each time it goes round: once at the start, and again after a
film that takes the game's place.

`WindowProc` does little, because the mouse and the keyboard don't come from
messages:

| Message | What it does |
| --- | --- |
| `WM_ACTIVATE` | takes the devices or lets go of them (`take_input`), and calls `g_window_activated` or `g_window_deactivated`, which only Glide's backend sets. As the window goes inactive it first tries to come back to the front, and does nothing more if it can |
| `WM_CLOSE` | ignored: the game ends by its own menus, through `PostQuitMessage` |
| `WM_SYSCOMMAND` | refuses the screen saver |
| `WM_POWERBROADCAST` | refuses to have the machine suspended |
| the mouse's | dropped while `g_mouse_is_ignored` is set, which is around the films |
| `WM_DEVICECHANGE` | to the index of the files (`NameIndex::device_changed`): a disc put in or taken out |
| `WM_USER` + 1 to + 3 | Winsock's answers: a host's address found, a socket ready |

A second procedure stands in front of it for the input method
(0x66ce70, see "The clipboard and the input method").

The drawing (0x5e2760 `draw_screen`) does nothing while the window isn't in
front (`GetForegroundWindow`). Ticks and sound go on.
0x719020 `set_execution_state` asks once for `SetThreadExecutionState`, so that
neither the display nor the machine sleeps. Before WinMain, the code at
0x40b800 makes a named mutex, and ends the program if there was one: the
game runs once at a time.

**The seam** is those functions, with an `SDL_Window` for the handle and
`SDL_PollEvent` in `dispatch_waiting_messages` and `run_frames`. All of it is free. A
port should not take the foreground back by force, and should let the window
be closed.

## The frames, the ticks and the clock

### The threads

`_beginthreadex` is called in three places.

| Thread | Started by | What it does |
| --- | --- | --- |
| the main one | | messages, input, the interface, the drawing: `run_frames` (0x40ab60) |
| the ticks' | 0x40b210 `run_tick_thread` | the simulation: `run_ticks` (0x40ad30) |
| the sounds' | 0x686e30 `start_sound` | the mixing: `run_sound` (0x689800), at the highest priority |
| the network's | 0x6ad4e0 | the turns of a game over the network: 0x6aee30. Beyond the seam |

DirectSound, DirectShow and DirectPlay have threads of their own. None calls
into the game's code that we've read.

### What they share

| Object | | Held by |
| --- | --- | --- |
| `g_tick_mutex`, a semaphore of 1 | **the world**: a frame or a tick, never both | `run_frames` around a frame, `run_ticks` around its ticks |
| `g_not_paused_event`, an event | set while the game goes on; reset, it's paused | waited for by the ticks' thread |
| `g_tick_thread_end`, an event | set: the ticks' thread is to end, or has | waited for beside both of the above |
| `g_channels_semaphore`, a semaphore of 1 | the sounds' channels | 0x6874d0, 0x6875f0, 0x688fa0, 0x689530, 0x6896b0, the sounds' thread |
| `g_messages_semaphore`, a semaphore of 1 | the line of the messages' window | 0x668620 `show_lasting_text` only |
| `g_turns_mutex`, `g_lines_mutex`, two semaphores of 1 | the network's queues | `src/turns.cpp`, `src/turnqueue.cpp`, `src/setupnetwork.cpp` |

The order is always the world first, then the sounds: both a frame and a
tick call `play_frame_sounds`, which waits for the channels without a limit. So a
sound thread that never lets go stops the whole game (docs/RUNNING.md,
"DirectShow and the music").

A frame reads and writes the interface, the cameras and the world's objects
without any other lock. The world's semaphore is all that makes it safe.
`run_frames` and `run_ticks` also read each other's 64-bit times
(`g_last_frame_start`, `g_next_tick_time`) without it, in two halves on i386; in the
port they are atomics.

### The order of things

A frame holds the world and does, in this order: the interface
(`tick_view_controls`, which reads the devices), the cameras (`move_pushed_cameras`), the
drawing (`draw_screen`), and the sounds while the ticks stand still. Then it
lets go, and sleeps for what's left of the shortest time between two frames
(`g_shortest_frame_interval`).

A tick holds the world and does: the console's orders for the ticks, the
network's (`tick_turns`), the sounds, the camera's part, and
`tick_world`, the simulation itself. `g_next_tick_time` moves on by one
interval. When it's behind the clock the thread goes on without letting go,
until the frame has waited for the longest time allowed (`g_longest_frame_interval`).
With that time 0, one frame follows one tick.

A tick's time isn't an argument of anything: the simulation counts ticks.

### The clock

| Function | | |
| --- | --- | --- |
| 0x70aa60 `game_clock` | the time stamp counter | the only reader of it but for the next |
| 0x70aa70 `measure_clock_rate` | its rate in kHz, into `g_clock_rate` | against `QueryPerformanceCounter`, while it's 0 |

16 functions read it: the two loops, the cameras, the drawing (which also
seeds its random numbers from it), the statistics, a voice's choice, and the
network's turns. `GetTickCount` is used for the input's times, and as a seed.
`GetSystemTime` belongs to the network, and to the dates of its games.

The interval of a tick is the rate times 1000 over `g_ticks_a_second` (20 a
second, less or more by the player's speed), **in 32 bits**. It wraps on a
processor at 4.295 GHz or more, and the game then races. `src/clock.cpp` has
the cure, the performance counter, whose rate is small enough. In the port:
`SDL_GetPerformanceCounter`, and the rate must stay under 4,294,967 kHz
(SDL's is 1,000,000 kHz where it counts nanoseconds) or the product be made
in 64 bits.

**The seam** is `game_clock` and `measure_clock_rate` for the time, and the four
functions of "In short" for the threads, with `SDL_Semaphore`, `SDL_Thread`
and a condition variable for the two events (SDL has no
`WaitForMultipleObjects`). The two threads could as well be one that does a
frame and then the ticks due, since they never run together. That's simpler,
but a slow frame then delays the ticks, which it already does.

**The same**: ticks one by one, in the order above, with the orders given
between the same two of them. When a tick comes, and how many frames lie
between, is free, and the replays pin the clock to be rid of it
(docs/REPLAY.md, "Pictures").

## The input

| Function | | Calls |
| --- | --- | --- |
| 0x683b00 `init_direct_input` | the devices opened | `DirectInputCreateA` (version 7, or 3), `GetKeyboardState` |
| 0x683f60 `close_direct_input` | closed, and the three locks put back | `keybd_event` |
| 0x684060 `take_input` | taken, or let go of | `Acquire`, `GetDeviceState` |
| 0x684270 `tick_input` | all that's come since, once a frame | `GetDeviceData`, `SetCursorPos` |
| 0x6845d0 `mouse_button_event` | one of the mouse's events | |
| 0x6848c0 `keyboard_event` | one of the keyboard's | |
| 0x684d70 `characters_of_key` | a key's number and its characters | `MapVirtualKeyA`, `TranslateMessage`, `PeekMessageA` |

The mouse is held alone (`DISCL_EXCLUSIVE`), the keyboard isn't, both only
while the window is in front, with room for 256 events. The two devices'
events are told in the order of their sequence numbers. After them come the
buttons and keys whose state differs from what the events said, and then the
keys held down again: the first time after 250 ms, then every 150 ms.

**The mouse** is counted by the game. Relative motion, times two constants
(`g_wheel_zoom_speed`, `g_mouse_scale`), is added to a place in eighths of a
pixel, and Windows' own cursor is put there. A button let go of within
200 ms, and less than 16 eighths from where it was pressed, is a click. A
second one within 400 ms of the first and 24 eighths is a double click. The
wheel's turns are added up as the device gives them.

**The keyboard** gives DirectInput's scan codes, and the commands' keys are
kept by them, in the players' files too (`src/keys.h`,
`src/optionkeys.cpp`). `characters_of_key` adds Windows' number for the key
and the character it gives in the current layout, in 8 bits, by handing
itself a `WM_KEYDOWN` and looking for the `WM_CHAR` that comes of it. The
number pad's keys and the arrows come from two tables of the game's.

Everything goes on through one call:

```
int mouse_message(unsigned message, const InputMessage *event, BYTE keys);
```

| `message` | `event` | |
| --- | --- | --- |
| `WM_KEYDOWN`, `WM_KEYUP` | scan code; Windows' number and the character above it; a time | `keys` 0x80: told again |
| `WM_LBUTTONDOWN` + 3n, + 1, + 2 | x, y in pixels | pressed, let go of, a double click |
| 0x210 + n | x, y | a click |
| 0x20a | x, y, the turn | the wheel |

`keys` has the `MK_` bits of the buttons, shift and control, 0x20 for alt
and 0x40 for any key held.

**The seam** is `tick_input`. The port fills the same calls from SDL's
events, and keeps `g_mouse_position` (the place), `g_mouse_buttons` (the bits) and
`g_keyboard` (the keys' states by scan code), which other code reads. SDL's
scan codes need a table to DirectInput's, since the players' files hold
those. Characters come from `SDL_EVENT_TEXT_INPUT`, apart from the keys.

As good: the times of clicks and repeats, and the mouse's speed. Free: the
devices, the locks' putting back, and the 8 bits of a character. No tick
reads a device. What the player does becomes an order in a queue, and that's
what a replay records.

## The sound

| Function | | Calls |
| --- | --- | --- |
| 0x686e30 `start_sound` | started: rate, kind, channels | `DirectSoundCreate`, `CreateSemaphoreA`, `SetThreadPriority` |
| 0x689800 `run_sound` | the thread | `Sleep`, `CoInitialize` |
| 0x687b50 `fill_mixed_buffer` | our mixing written into the buffer | `GetCurrentPosition`, `Lock`, `Unlock` |
| `refill_track_buffer` | or one buffer for each sound | the same |
| 0x6874d0 `play_repeated`, 0x6875f0 `play_on_channel` | a sound played | |
| 0x688fa0 `play_frame_sounds` | what's heard of the level | |
| 0x689530 `play_track_next`, 0x6896b0 `tick_track` | a track chosen, and started | `_findfirst` |

**The format** is 16 bits, two channels, at 22050 or 44100 a second (the
settings' `Frequency`; nothing else is taken). The buffer loops and holds
2^18 bytes at 22050, 2^19 at 44100: some 3 seconds. The thread wakes every
5 ms and keeps it filled 3/32 of its length ahead of the place DirectSound
writes at. That is about 280 ms, which is how late a sound is heard.

**The channels** (`g_channels`, 0x3c bytes each) are at most 32, or 8 on a
processor without MMX. A sound with no free channel takes a quieter one's
place. Each has a sound counted by references, a place in it, a volume for
either side, and whether it starts again. A sound is one channel of samples
(`SoundSamples`, `src/sound.h`); a track is two (`StreamedTrack`), and
there is one at a time.

**The mixers** (`choose_mixers`) are the original's assembly, for MMX, for
SSE or plain, chosen by the processor and the setting `MixerType`. The plain
one, `mix_without_mmx` (0x687a40), is in `src/`: it adds the 16-bit samples
times their volumes in 32 bits and keeps the high 16, without a limit. The
others haven't been read.

**The distance**: `play_frame_sounds` runs in each tick, and in a frame while the
ticks stand still. It goes over the objects near where the current view
looks and gives each noise two volumes, for the left and the right. Rain and
wind are two sounds of their own, held from the start.

**The packs** are `.wpk` files (docs/FORMATS.md), read whole by
`src/soundfiles.cpp` through the game's streams.

**The music** is read as it plays, by `StreamedTrack`. 0x684fb0
(`open_with_direct_show`, not written) opens the file with DirectShow's filters, made
one by one with `CoCreateInstance`. The filters give PCM, or through
`acmStreamOpen` ACM turns what they give into the mixer's format.
0x685b90 (`own_loop_position`, not written) reads the next piece. The file has to
be a file of its own, not an archive's member. `src/music.cpp` chooses it.

**The seam** can be put in either of two places. The higher one is better:

- **the calls the rest makes**: `start_sound`, `shut_down_sound`,
  `play_repeated`, `play_on_channel`, `play_track_next`, `stop_track_at_once`,
  `say_unit_message`, `say_part_message`, `play_sound`, `play_sound_of_kind`. The
  channels and the mixer below them stay ours, and the mixer is called from
  an `SDL_AudioStream`'s callback in place of the thread. `g_channels_semaphore`
  becomes a mutex, held only while the channels are read;
- **DirectSound's buffer**: only `fill_mixed_buffer` writes there, but its
  280 ms would stay.

For the tracks, `own_load_file` (opened) and `own_loop_position` (the next piece)
are all that a decoder has to replace. minimp3 reads Layer II and III.
The kind with one buffer for each sound (`refill_track_buffer`) isn't needed.
What the port does is in docs/PORT.md ("The sound's quality").

As good: the volumes, the sides and the order of taking a channel. Free: the
rest. Nothing in a tick asks whether a sound plays, but `play_frame_sounds` and
the choice of a voice (0x68bce0, which seeds `rand()` from the clock) run in
the ticks' thread. They must stay off the simulation's own random numbers,
as they are now.

## The files

Everything the game reads goes through two classes of `src/stream.h`:

- `FileStream`, a file by its path. 0x70c700 opens it with
  `CreateFileA`, 0x70c880 reads, 0x70ca00 writes, and 0x70cbf0 makes the
  directories of a path;
- `IndexedFile`, a name through the index (0x70e3d0, `src/index.cpp`),
  which is a file of its own or part of an archive.

**The lookup.** At the start the index walks `DataPath` with
`FindFirstFileA` and enters every file and every archive's members. From then
on a name is looked up in a hash table, with case ignored
(docs/FORMATS.md, "The index"). So Linux needs no search by case for
reading. The index keeps each file's path as the walk found it, and that's
what is opened. What does need care:

- a `\` in names, in the index's keys and in what's written after the data
  directory. The keys should stay as they are, and be changed only where a
  path is handed to the system;
- `DataPath`'s items must begin with a drive or a share (`X:` or `\\`), or
  0x70e3d0 skips them;
- `toupper` in 0x70fd60 and in the hash is the C runtime's, for ASCII;
- paths are kept in 260 bytes;
- 0x689530 looks for a track once more with `_findfirst`.

**Which copy wins** is decided by stamps: a loose file's is the time of its
last write, an archive's is in its directory (docs/FORMATS.md, "Which copy
wins"). **The same**: another copy of a level, a script or the parameters is
another game. The port has to read that time to a `FILETIME`'s 100 ns and
compare it the same way, or decide it by a rule of its own that gives the
same copies for an untouched install. Files copied without their times
already change this in the original.

**Where it writes.** Always below `OutputDir` (`g_data_directory`), and a file
closed well goes into the index at once (`IndexedFile::own_finish`):

| What | By |
| --- | --- |
| the players' files, `Players\` | `src/profiles.cpp`, which also deletes them and their directory |
| the saved games, in the player's directory | `src/saved.cpp` |
| the fonts' widths, `FontsCache\` | `src/fontfile.cpp` |
| levels | `src/levelfile.cpp`, `src/maps.cpp` |
| files taken over the network, `Temp\` | 0x6ae740 |
| the errors | 0x70b260, see "Errors" |

In the port a file written anew stays beside its place (`.unfinished`) until
it's closed, and then takes the place of the old one, if all of it was
written (`File`, port/platform/files.h). If a write fails, or the game gives
it up (`GIVE_UP_FILE`, src/port.h), or the program ends, the old one is still
there, where the original leaves a cut off file or none. A map's land and
its mission belong together, as the mission names its land by an id that each
save makes anew: both take their places at the end, or neither
(`files_together`). The log says what was given up.

One thing goes elsewhere: 0x6ae370 makes a file in `GetTempPathA`'s
directory, for the network.

`copy_indexed_file` copies with `CopyFileA`, `delete_file_called` deletes.

**The seam** is `FileStream`'s six functions, `add_matching_in_directory` (the walk),
`add_file` (a file's time and size), `make_directories_called`, and the four calls
that delete, copy and remove. SDL has them all (`SDL_IOStream`,
`SDL_EnumerateDirectory`, `SDL_GetPathInfo`). `OutputDir` becomes
`SDL_GetPrefPath`, which must be a part of the search, or saved games won't
be found at the next start.

## The settings

The two keys are opened before WinMain (0x40b8a0): `HKEY_CURRENT_USER` and
`HKEY_LOCAL_MACHINE`, both with the name in string 0x1f00,
`Software\Reality Pump\LostSouls\BaseGame`. `SettingsKey`
(`src/settings.h`) opens a key below both. A value is the player's, else the
machine's, else the default given, **which is then written** as the
player's. All of it is inline, so its calls show in 28 functions.

| Key | Values | Read by |
| --- | --- | --- |
| `FileSystem` | `DataPath`, `OutputDir` | 0x70e3d0; 0x718a60 checks that the machine has the first |
| `Graphics` | `GammaCorrection` | 0x608d10 |
| `Graphics\Default` | `Renderer`, `RendererType`, `Width`, `Height`, `BitDepth`, `FullScreen` | 0x60aea0, 0x60b490 |
| `Graphics\Enumeration` | `OpenGL`, `Direct3D`, `Glide`, `Software`, `Hardware` | WinMain and each backend |
| `Graphics\Textures` | `ManualAdjust`, eight `Adjust..` | 0x608d10 |
| `Graphics\Direct3D` | `UseTrueColorTextures` | 0x5c1a50 |
| `Graphics\Glide` | `MemoryFixed2Megs`, `SwitchCardIfNeeded`, `ForceRestartVoodoo`, `ForceVooDoo1Fog` | 0x5eefc0, 0x5e5990 |
| `Processor` | `Katmai` | 0x608d10 |
| `Sound` | `Frequency`, `SoundType`, `HardwareChannels`, `SoftwareChannels` | WinMain |
| `Sound` | `EnumerateEmulatedDrivers`, `MixerType` | 0x686e30, 0x689800 |
| `Intro` | `ShowOnStart` | WinMain |
| `Interface` | `Charset`, `UseFontsCache` | 0x66f400, 0x66f940 |
| `Interface` | `TranslateNumKeys` | 0x683b00 |
| `Interface` | `ShowNoCDMessage` | 0x666d10, 0x666f00 |
| `Network\..` | `Serial`, `IPX`, `Modem`, `TCP/IP`, `EarthNet`, `DPLobby` | the network's |

The names under `FileSystem`, `Interface` and `Network` are string resources
(but for `UseFontsCache`), the others are in the code.

The options' page isn't here: what the player sets in the game is in the
player's file (`Options`, `src/keys.h`).

**The setup program** (`Setup.exe`) has three pages, and writes these. The port
has no use for it: what still matters is among the game's options ("Video",
"Sound").

| On its pages | Value | In the port |
| --- | --- | --- |
| Renderer | `Graphics\Default\RendererType`, `Renderer` | not needed: there's one, by Vulkan |
| Video mode | `Width`, `Height` | on the page "Video" |
| its colours | `BitDepth` | not needed: always 32 bits |
| Full screen | `FullScreen` | on the page "Video" |
| Sound: detected, hardware, software, none | `Sound\SoundType` | not needed: the port mixes by itself. Without a sound device it goes on silently, and the volumes are on the page "Sound" |
| Play the intro | `Intro\ShowOnStart` | nothing to choose yet: the port shows no films. With them it needs a place |
| Start from the disc by itself | `NotStartAutorun` | not needed: Windows' and the disc's |

What it writes besides is found out or a default, not chosen: its own buttons
(`Graphics\Setup`, `Sound\Setup`, `Intro\Setup`), which renderers there are
(`Graphics\Enumeration`), old cards' ways (`Graphics\Glide`,
`Graphics\Direct3D`), `Processor\Katmai`, `Graphics\GammaCorrection` and
`Graphics\Textures`. The game writes the last three itself where they're missing.

**The seam** is `SettingsKey`: five small functions (`read`, `read_or`,
`has`, a text's `read`, the keys' names) over a file. 0x70e3d0, 0x40b8a0 and
0x718a60 call the registry themselves. Free, but for `DataPath`, which says
what the game is made of. The port needs of it all `DataPath`, `OutputDir`,
the sound's rate and the size of the screen.

## The text

One class, `GameFont` (`src/widgets.h`), is a font. It holds a device
context, a GDI font and the glyphs' places in its textures.

| Function | | Calls |
| --- | --- | --- |
| 0x66e190 `read_looks_file` | the look's file read | `CreateCompatibleDC` |
| 0x66f400 `load` | a font made | `CreateFontA`, `GetTextMetricsA` |
| 0x66f940 `get_font_widths` | the widths of 65,535 characters | `GetCharWidthW` |
| 0x670290 `draw_glyphs` | a glyph drawn, when it's first needed | `TextOutW`, `GetDIBits`, `BitBlt` |
| 0x670980 `draw_character` | a glyph's part of the texture | `GetTextCharacterExtra` |
| 0x623aa0 `make_console_textures` | the small font of the console's text | `CreateFontA`, `TextOutA`, `GetBitmapBits` |

Only four numbers of Windows' decide how a text is laid out:

| | From | Used for |
| --- | --- | --- |
| a character's width | `GetCharWidthW` + 1, kept in a **byte** | every width: 0x6785d0, 0x678e70, lines broken, columns |
| `tmHeight` | `GetTextMetricsA` | a line's height, a glyph's rows |
| `tmAscent` | | lines with two fonts, or with pictures, set on one base |
| `tmDescent` | | pictures that hang below it |

`GetTextCharacterExtra` is always 0, since nothing sets it. There's no
kerning. A space and character 0xf0 have the same width.

`CreateFontA` gets the face, the weight and whether it's italic from the
look's file, and the height as minus the file's times the screen's scale
(`g_dialog_unit_scale`): the height of the letters without the leading. The
character set is the setting `Charset` (1, the default one). The quality is
0, so Windows may smooth, but the glyph is read back **as one bit a pixel**
and drawn twice: in the shadow's colour, then in its own. Italic and wide
glyphs are cut at their width.

The widths are kept in `FontsCache`, found again by height, weight, italic
and name but not by the character set.

**The seam** is the four functions of `GameFont` in the table (0x66f400
to 0x670980). FreeType, or stb_truetype, gives the same four numbers when the
height is asked for in the same way: negative means the em square, positive
would be ascent and descent. They have to be rounded as GDI rounds them, or
texts break elsewhere: some windows' heights, and the briefing's lines
(`src/briefinglines.cpp`), follow from them. As good, not the same: no tick
reads a text's size. The faces themselves are Windows' fonts by name; the
port needs faces with those metrics, and has to say so when it falls back.

The console's font (0x623aa0) is separate, one page of characters read with
`GetBitmapBits`.

**Encodings.** Texts are UTF-16 (`WideText`) and names of files are
bytes (`ByteText`). Between them stand `MultiByteToWideChar` and
`WideCharToMultiByte` with the system's code page, at 0x717cd0, 0x717dd0 and
0x715ee0 in `src/widestrings.cpp`, and in 8 other functions.
`lstrlenW` (406 functions) is `wcslen` that forgives a null. `WCHAR` is 2
bytes in the game's files and saved games, and 4 in Linux's `wchar_t`: the
port needs a type of 16 bits, and with it its own `wcslen`, `swscanf` and
`wsprintf`. The code page has to be one the port chooses, not the
system's, as player's names become names of files.

## The clipboard and the input method

The clipboard is text only, `CF_UNICODETEXT`, in two functions:

- 0x6472b0 `copy_selection` (`src/widgets.cpp`) puts a text there;
- 0x647410 `paste` (`src/editing.cpp`) takes one.

`SDL_SetClipboardText` and `SDL_GetClipboardText` with UTF-8 do it.

**The input method** (IMM) is for Chinese, Japanese
and Korean. 0x66be60 puts 0x66ce70 in front of `WindowProc`, and the block
from there back to 0x66be60 (0x66be60 to 0x66d670, 12 `Imm..` functions, not
written) keeps an input context, asks for the text being composed and the
candidates, and draws them itself. The rest of the game touches it in few
places: an edited text calls `set_control` as it gets the focus and
`give_up_control` as it loses it (`src/editing.cpp`), and hands it its keys with
`choose_candidate` (`src/widgets.cpp`).

In the port these three become `SDL_StartTextInput`, `SDL_StopTextInput` and
nothing, and the system draws the candidates. Free, all of it.

## The resources

The executable's own resources are used at run time, so the port needs them
from the player's `LostSouls.exe`, read as a PE file. They aren't ours to
ship.

| Kind | How many | Used by |
| --- | --- | --- |
| strings | 23 blocks | `LoadStringA` in 54 functions, with `g_instance` or 0 |
| dialogs | 54 | 0x632a80 `make_from_resource` reads the template itself; 0x65f360 |
| menus | 5 | `LoadMenuA`, then `GetMenuItemInfoA` in 0x67f870 `make_items` |

The strings aren't messages, but for a few. They are names of files and
directories (`*.sav`, `Textures`, `Interface`), patterns and the settings'
keys. The files the simulation reads are among them (the parameters' name is
string 0x1403), so those must be the same. The dialogs give the interface's
windows and their controls their places, in dialog units.

**The seam** is `LoadStringA`, `FindResourceA` with `LoadResource`, and the
one function that reads a menu. A small reader of a PE's resource directory
does all three.

`GetSystemMetrics` gives a framed window of the game's own (0x634330) the
widths of Windows' borders. Constants will do.

## The scripts' code

An `.eco` holds i386 code (docs/FORMATS.md). 0x6e6a20 reads it into memory
from the game's allocator, 0x6e67d0 points its calls at the natives, and it's
called right there. **Nothing marks that memory as executable**: the game's
code never calls `VirtualAlloc` or `VirtualProtect`, and the executable
doesn't declare that it can live with `NX`. It runs because Windows leaves
the heap executable for such a program.

So whoever ran the original's scripts as they are would have to make the allocation in
`LinkedScriptImage` one that's executable, and it's the only
place. The port runs the scripts as C (`make eco-c`, docs/SCRIPTS.md) and has
no such memory. The same, wholly: every value a script gets and gives is part
of the simulation.

## The films

There are three ways to a film, all through DirectShow, none of them written:

| | Opened by | Where it plays |
| --- | --- | --- |
| in the game's place | WinMain: 0x5cdb10 `can_show_films` (the screen made ready), 0x5cdbd0 `show_film` (one shown), `restore_window_after_film` (and back) | a DirectDraw surface of 640 by 480 in 16 bits. 0x5cd8c0 plays it until its end or Escape (`GetAsyncKeyState`), with the mouse kept in a corner |
| on a texture | `MoviePlayer` (0x68c0d0 opens): the interface's `MovieControl` (`src/controls.cpp`) | a texture of 256 by 256, a new picture each frame |
| in a window of the interface's | 0x68d440 `show_films`, from 0x48b080 and 0x48b1d0 | the messages' films, one after another |

**Around the first kind** WinMain does this. At the start, before the
renderer is there, it shows up to eight films by number, if
`Intro\ShowOnStart` isn't 0 and the network's lobby didn't start the game.
Later a script leaves a film's name (`set_movie`,
`src/natives_mission.cpp`). When the main loop ends, WinMain ends the sound
and the renderer, looks at the name, shows the film with the mouse's messages
ignored, forgets the name, and goes round again: a new window, a new
renderer, the sound, the interface. The films' paths come from the index
(`find_file_path`), which gives none for an archive's member.

**The seam** is `can_show_films`, `show_film` and `restore_window_after_film` for the
first, `MoviePlayer`'s seven functions for the second, and
`show_films` for the third. pl_mpeg gives pictures and samples, and the
samples can go to the mixer as a track. With one renderer for all, the port
can show the first kind without ending anything, but WinMain's round also
lets go of the game's objects, so it should first be kept.

As good. No function tells the ticks whether a film plays. They go on under
the second and third kind. A film that can't be opened is passed over, which
is what happens under Wine (docs/RUNNING.md).

## Errors

| | |
| --- | --- |
| 0x409a90 WinMain | `SetErrorMode`: no box for a drive without a disc |
| 0x40b860, 0x40bd30 | before WinMain, 0x718a60 checks the install twice: that the machine's key has a `DataPath`; then that the index has the game's archives (strings 0x2000 on), by their ids. If not, it shows a box (`MessageBoxA`) and ends the program |
| 0x666d10, 0x666f00, 0x6671c0 | files that aren't there, told in a window of the game's (`src/missingfiles.cpp`) |
| 0x70acd0 | `SetUnhandledExceptionFilter`: 0x70ad30 then writes the registers and the stack's addresses |
| 0x70b260 | the text appended to a file in `OutputDir`, its name begun with the computer's (`GetComputerNameA`) |
| 0x409a90 | without the renderer the settings name, the settings' program is started in the game's place (`CreateProcessA`) |
| 0x70ac90 | `OutputDebugStringA` kept for the console |

The other `MessageBoxA` is in the drawing (0x5df420). Memory that can't be
had gives a null pointer (0x70aca0 `allocate_cleared` is `malloc`).

The sound and the tracks catch exceptions of their own (`__try` in
0x685db0 and 0x689800): a fault in DirectSound or DirectShow ends the
sound, not the game. A port without those libraries doesn't need it.

**The seam**: `SDL_ShowSimpleMessageBox` for 0x718a60, a page of settings
for the program that's started, a crash handler of the port's own or none.
Free.

## Numbers

Not the system's, but as much a part of what a replay needs:

- **`rand()`**, the C runtime's, with a state **for each thread**. It must be
  VC6's (times 0x343fd, plus 0x269ec3, bits 16 to 30) for the 256 bytes of
  `g_random_bytes` that `src/mathtables.cpp` fills at the start from the seed
  17, and which the scenery and the effects read. The game's choice of the
  skirmish's sides (`src/gamesetup.cpp`) is seeded from `GetTickCount`, and
  the drawing from the clock. Those may differ, but neither may touch the
  first one's results. The simulation has three states of its own
  (`g_random_state`, `g_second_random_state`, `g_land_random_state`, docs/REPLAY.md).
- **The FPU's precision.** The game's code never loads a control word, so it
  keeps what each thread starts with on Windows: 53 bits, rounding to the
  nearest (0x027f). Two things follow for x86-64. SSE's doubles round the
  same way, but the original keeps `float` results in `double` between
  stores, so an expression has to be written with its intermediates as
  `double`. And the compiler mustn't fuse or reorder
  (`-ffp-contract=off`, no `-ffast-math`). Direct3D may set 24 bits in the
  thread that starts it, which is the drawing's; the ticks have their own.
- **The C library's functions** (`sin`, `atan2`, `sqrt`, and `_ftol`, which
  cuts towards zero): VC6's use the FPU's instructions, whose last bits
  glibc's don't always give. Which of them a tick reaches isn't listed here.
- **`qsort`**: VC6's isn't stable, and where equal elements end depends on
  its steps. Where a tick sorts, the port needs the same one.

## The system under the port

What the port itself asks of the operating system goes through one header,
`port/platform/system.h` (namespace `platform::os`). `port/platform/linux/` has it for
Linux, `port/platform/mac/` for a Mac (docs/PORT.md, "On a Mac"), `port/platform/posix/`
what these two have alike, and `port/platform/windows/` has it for Windows (docs/PORT.md,
"For Windows"); another system gets a directory of its own, and nothing else changes.

- **Only what's called is in it**: files by their numbers, what a path is, directories,
  replacing a file in one step, where fonts and Steam are, libraries, a terminal, sleep, the
  end, and a crash's report. A function comes in with its first caller and goes with its last.
- **The rules aren't in it.** The three drives, case that's ignored, a file that takes its
  place only when it's whole (`files.cpp`), the settings' file (`settings.cpp`), the log kept from
  before (`error.cpp`), what a crash's report has and in which order (`port/runtime/crash.cpp`):
  one copy, for every system.
- **Paths are UTF-8 with "/"**, given and taken. So are the program's arguments and
  the environment's values (`take_arguments`, `environment`), which Windows has as UTF-16.
- Headers of a system's own (`unistd.h`, `dirent.h`, `dlfcn.h`, `signal.h`, `sys/`) are
  included in its directory, the harness, the tests and their connection
  (`port/net/testlink.cpp`), and nowhere else in `port/`.

## What's left to read

0x66be60 to 0x66d670 (the input method), 0x684fb0 and 0x685b90 (the tracks'
reader), 0x5cd8c0 to 0x5cdbd0 and 0x68c0d0 to 0x68f710 (the films) are known
here from their calls. A port replaces them, so they needn't be written, only
their callers' side kept.
