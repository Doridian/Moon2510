# The native port

What it takes to build `src/` for Linux and Windows without VC6, how far that
is, and in what order the rest goes (docs/ROADMAP.md, phases 4 and 5). The
tools at the end give its numbers again.

## In short

- **`src/` compiles**: 326 of its 333 files. The 7 others are DirectX's own
  side, the crash's report and the processor's features, and stay out for good
  (`port/blocked.tsv`).
- **Built by gcc for x86-64 it plays the original's games tick for tick**: a
  skirmish, a campaign's mission, the tutorial, saved games written and
  loaded, and 98 minutes that a person played ("The replay").
- It's drawn by Vulkan, on a window of SDL3's ("Vulkan"), with the picture that the
  original's OpenGL backend had there ("The pictures"). What isn't written is a stub that
  says its name.
- **It can be played** ("Playing it"), in a window or on the whole screen. Not
  yet: films and JPEG pictures.
- **Games of several over a network** work, hosted and joined from the menu
  (docs/NETPLAY.md, "The port's connection"), and can be saved and gone on with later ("Saved and gone on with"
  there).
- It's built for 64 bits only. Until December 2026 there was a 32-bit build beside
  it, which told the port's mistakes from those of 64 bits.

## The build

`port/CMakeLists.txt` makes an object library of `src/`, for x86-64. **Nothing
has been built with it yet**, only configured (`-DMOON_HEADLESS=ON`). What was run is
`tools/port.py compile`, which takes the same flags from the same file:

| File | What it is |
| --- | --- |
| `port/flags.txt` | the compiler's flags, each with its reason |
| `port/blocked.tsv` | the files left out, and why |
| `port/include/msvc.h` | VC6's dialect and its C runtime's names, included before every file |
| `port/include/*.h` | `windows.h` and the others, declaring only what `src/` uses |
| `src/port.h` | the few things `src/` has to say differently for the port |

The headers are ours. 172 constants and the 20 records of `windows.h` were
compared with VC6's headers by compiling the comparisons: all agree.
`windows.h` declares Windows' functions and defines none. That's deliberate:
an unresolved name is a list of work, a stub that returns 0 is a bug to find.

The flags that matter for how the code runs, not for whether it compiles:
`-fno-strict-aliasing`, `-fwrapv`, `-fno-delete-null-pointer-checks` (the
original tests `this` against 0), `-fno-lifetime-dse` (gcc's; the objects are
cleared by the allocator, before any constructor), `-fshort-wchar` (the
texts are UTF-16) and `-ffp-contract=off`. An address cast to a narrower
integer is an error, so none can be cut in silence by a cast.

`-Wall` is on. Turned off by name are `-Wunknown-pragmas` (VC6's own) and the
warnings about missing parentheses in `a & b | c`. What's left is about 110
places with clang and 180 with gcc, `-Wsign-compare` first among gcc's. Three
deserve reading soon: `-Wsometimes-uninitialized` (3),
`-Wtautological-constant-out-of-range-compare` (4) and `-Warray-bounds` (1).

## What stood in the way of compiling

Counted from clang's errors, each place once, as the headers grew:

| Cause | How much | What was done |
| --- | --- | --- |
| Windows' types, constants and functions | about 1000 places, 380 names | `port/include/` |
| a function's address given as `const void *` | 1350 | all in the natives' registration: a template in `src/scripttypes.h` |
| `__stdcall`, `__fastcall`, `__forceinline`, `__declspec`, `__int64` | 8000 uses | macros, and later taken out but for the last: the conventions mean nothing in the port |
| `typename` left out in templates | 15 | written |
| a temporary's address, or a reference to one | 70 | `TEMPORARY()` in `src/port.h`; an overload |
| a loop's variable used after it (VC6's `for` scope) | 13 | declared before the loop |
| `__try` | 20 | the block without its handler: "Faults caught" |
| `__asm` | 8 | all `fistp`: `moon_fistp()` in `port/include/msvc.h` |
| the arguments found by the last named one's address | 11 | `ARGUMENTS_AFTER()`: `va_start`. It compiled and would have read garbage |
| `long`, 64 bits wide on Linux | 32 | `LONG` and `DWORD` |
| addresses in 32-bit integers | about 100, 37 of them only printed | the printed ones: `SHOWN_ADDRESS()`; the others are below |

There's no `naked`, no implicit `int` and no other inline assembly. For VC6
every change is the code it saw before: a census of all 7864 compared
functions loses none of its 4777 matches, and no other function's score
changes.

## What's left out

`port/blocked.tsv` is the list. `input.cpp`, `sound.cpp`, `trackreader.cpp`,
`film.cpp` and `displaymode.cpp` are DirectInput, DirectSound, ACM, DirectShow
and DirectDraw. They're replaced, not ported: docs/PLATFORM.md says at which
functions. `crash.cpp` and `processor.cpp` have nothing to do here. The window calls that
`winmain.cpp` makes are answered by the platform layer. The original's three renderers
aren't in `src/`: the port has its own ("Vulkan").

Nothing else is left out. The 26 files that cut an address
to 32 bits were done in three ways: a slot or a function that took an object
as an `int` now takes the object, menus' items are a `size_t`, and where the
original really keeps an address in a word there's a handle ("Addresses in
32-bit words").

## Playing it

A 64-bit Linux build, with gcc, the libraries SDL3, zlib and FreeType, a graphics card with
Vulkan 1.3, and the player's own Lost Souls (`make import`):

```
make port-play          # builds it (make port) and starts it, in a window
```

With Nix, NixOS included, `nix develop` first: `flake.nix` has the compiler and
the libraries. Its nixpkgs is unstable
because the system's Vulkan drivers are loaded into the program, and
need a glibc no older than their own: `nix flake update` if a newer system's
don't load (`GLIBC_... not found`).

Players can play together if both built the same sources.

The program is `build/lostsouls/port/g++/moon2510`; `--install DIR`
names the install (`orig-lostsouls` with `make port-play`). Its window is SDL3's:
Wayland's own or X11's, as the desktop is (`SDL_VIDEO_DRIVER=x11` or `wayland`
says which).

- Settings (`moon2510.ini`), players, saved games and the log
  (`moon2510.log`, the one before it `moon2510.log.old`) go to
  `$XDG_DATA_HOME/moon2510-player`, which is `~/.local/share/moon2510-player`
  mostly, or to the directory `MOON_USER` names. Nothing else is in there:
  the game's index goes through all of it at the start. The install is only
  read. A link to a directory in either isn't gone into, and the log says so.
- Of a network game the log has when it began and ended, who came and left, and what
  stuttered (`port/runtime/pacelog.cpp`): "a frame took" is this machine, "the turns stood
  still" while its frames went on is another player's or the network.
- `make port-play ARGS="--fullscreen"`, or `--size 2560x1600`, `--size fit`,
  `--window`, `--frames 20`, `--anti-aliasing 8` (the picture's options are under
  "Vulkan"): what's asked for counts for that run and isn't saved. The game's
  options have the same under "Video", in the main menu too, and save it
  (`port/runtime/display.cpp`, `optionpages.cpp`): it's in force at once, and
  another size or full screen goes back by itself after 15 seconds
  unless the player keeps it. A value in the file that can't be is as if it
  weren't there. The page works during a game, too: a game alone waits behind
  it, a network game goes on. `tools/option_pages.py` clicks through the
  options, by parts: in the menu, in a skirmish, a mission and a network game.
  Without a size the picture is nine tenths of the monitor each way, in its
  shape, or all of it over the whole screen; the monitor is the one the window
  comes up on. The window can be made any size: the picture keeps its own, and
  is drawn as large as fits. Without a frame rate it's the monitor's, also when
  the window goes to another one. The pictures behind the menus are made for 4:3:
  on a wider screen they're cut off above and below what matters in each, by a
  table of their rows, and the menus' pages move with the pole in them that they
  hang on (`background.cpp`). The first one has the game's name painted in: on a
  screen wider than 2:1 or so that part is cut off, and the name is shown by itself
  (`art/pictures/Menu/GameTitle.png`).
- The keys page finds commands by a part of their name or by a key's name in
  its field, and by a key itself after "Press a key" (`keysearch.cpp`). A key
  that had another command says which one lost it.
- Alt and return goes to the whole screen and back. The mouse is held while
  the window has the keyboard: control, alt and G lets it go until a button
  is pressed in the window, and alt and tab does too. It moves as far as the
  desktop's does (the original goes by the picture's width). Closing the
  window ends the game.
- There are as many frames a second as the monitor shows. `--frames N` is another
  number, 20 to 240, 0 the monitor's again; 20 are the original's own frames. How
  it's done is below ("The frames between").
- Sound goes to the default device, by SDL3 (`SDL_AUDIO_DRIVER` names another way
  to it). Without a device the game is silent. WAV files in the directory
  `Sounds` of the player's directory are heard in place of the game's ("Sounds of
  the player's own").
- What isn't there yet is said, and the game goes on: films are skipped, and a function that
  isn't written is a line of the log ("gone on without") and gives 0.
  `MOON_GO_ON=0` ends the program there instead, as the replay does.
- A crash writes where it was and the last hundred things done (keys, buttons,
  files opened) into the log. The next start says that the last one ended so, names the
  file (`moon2510.log.old` by then) and has a button for its folder. It knows by the report's
  first two lines, so also where the rest was never written. It's the next start and not a
  second program watching this one: nothing more runs, the crashed program does nothing more, and
  the message never comes over a full screen that hangs. The harness says nothing.
- For a game that stands still, control and `\` in
  the terminal (SIGQUIT) writes where each thread is, and ends it.
- For tests: `MOON_PACE=10` says the frames and ticks a second every ten
  seconds, `MOON_BETWEEN=2` draws as many frames between whatever the clock
  says, `MOON_FRAME_LOG=FILE` writes where the windows, the pointer, the camera,
  vehicles and shots were drawn in each frame, `MOON_SOUND_COPY=FILE` keeps what the mixer gave the device (left and
  right by turns, floats of 32 bits, 48000 of each a second).

## The frames between

The original draws at most 20 frames a second, one for each tick at the game's usual
speed, and counts them: panels slide by a step in each, marks blink, a key turns a
view by so much, and the mouse is read once. Those 20 are still there, each at its
time (`port/runtime/between.cpp`; `run_frames` in `src/winmain.cpp`). Between them the
port draws the others, and all of them, the counted ones too, show things on their way:

| What | Where it's drawn |
|---|---|
| the mouse, the keys, turning and scrolling a view | read in each frame; a key's or an edge's share of 1/20 s (`moon_frame_share`) |
| units, what's on them, shots, effects, smoke, beams | between their places and angles at the last two ticks (`smooth_objects.cpp`) |
| the parts of a mesh, tracks, rotors | between their last two animation frames (`smooth_meshes.cpp`) |
| cameras that a script moves, or that follow a unit | with the ticks too |
| windows and panels that slide | on their way to the next step, and those go by a clock of their own (`smooth_windows.cpp`) |
| the credits | between their last two steps |
| rain and snow | fall on in each frame, with chances of their own |

- **The world isn't touched.** What drawing needs elsewhere is put there with the ticks
  standing still, and is back before they go on (`moon_views_drawn`,
  `moon_frame_over`). The game's random numbers go on by the counted frames only.
- **It's up to a tick late**: 1/20 s at the usual speed, less at a faster one. What's
  under the pointer is found by drawing, so it's what's seen there. A window that
  slides takes clicks where its last step has put it.
- **Windows slide a little faster than the original's**: `SLIDE_SPEED` in
  `smooth_windows.cpp`, 1.15, is for all of them. The steps are the original's, from the
  theme's looks (kind 3 in `Interface\dialogs*.dat`): 10 for ordinary windows, 5 or 10
  for the game's panels, depending on the theme. The first is there in the frame of the click.
- **What jumps isn't shown as a way**: an object that's new, has another mesh, changed
  between the surface and the tunnels, wasn't seen for four ticks or went farther than
  any does in a tick; a camera that's put somewhere; an animation that starts anew. An
  object's memory is often the next one's, so `MapObject::construct` tells of each.
- **The ticks don't wait**: a frame that a tick would have to wait for lets it go first,
  and ticks that are behind go before any extra frame.
  `MOON_PACE` says how many waited all the same, and how long.
- With 20 frames a second and in the replay harness there's none of this: the pictures
  are the original's. `MOON_BETWEEN=N` draws N between each two there, for the replays to
  show that they change nothing.
- **What stays at 20 a second or less**: pictures that are few by themselves (the original's water,
  with "Better water" off, has 5 a second, animated buttons, the cursor), the shaking of the view, the globe before a
  mission, and what flashes or blinks.

### Mods

A mod is a `.wd` archive or a folder in the directory `mods` of the player's
(`~/.local/share/moon2510-player/mods`). The page "Mods" of the main menu
(`port/runtime/modspage.cpp`) switches them on and off and puts them into an
order. The choice is in the settings, and counts from the next start on, as the
game fills its index then.

- A file of a mod takes the place of the game's of that name, and of those of
  mods before it, whatever the dates are (`port/runtime/mods.cpp`,
  `moon_stamp`). Within one mod the newer file wins, as in the original. Names
  in a folder count from the folder: `mods/X/Scripts/...` is `Scripts\...`.
- What the game's index couldn't take in is refused (`port/runtime/archivecheck.cpp`):
  an archive that's damaged, empty or no archive, a name of more than 120
  characters, a path of more than 240, a file that says another archive has it.
  The mod is never on then, and the page and the log say why. An empty file in a
  folder is passed over. The same goes for `CustomWDFiles`.
- Two mods with parameters of the same name (`.par`: units, weapons, research) can't
  be mixed: the last one's are used, and the page says so.
- Only the game's kinds of file are taken from a folder. Programs, modules and
  their settings do nothing.
- A model that a mod names and nobody has is shown as the game's stand-in, a
  black box with red edges. The original looks for the stand-in too, but reads it
  as the wrong kind of file, and making such a unit ends it (`read_mesh_file`,
  src/meshes.cpp). OperationX has 11 of them without the unofficial patch 2.2.
- `CustomWDFiles` in the player's directory works as in the original: always
  on, the newer file wins. The page shows what's there.
- A mod with scripts, units, models or maps changes the game. The names of
  those, with a sum over their files, are written after the end of a saved
  game, where the original's code doesn't look. A game saved with a mod that isn't on isn't loaded, and it's
  said which one is needed; with another version, or more mods than then, the
  player is asked first.
- In a network game the host tells its mods with the sums of the other data
  (`port/runtime/samegame.cpp`), and who has others is told so and leaves. Mods
  with only graphics, sounds or texts don't count.

### Damaged files

A file that's damaged, or made to do harm, must not end the program or write past
a buffer. Whoever reads one looks at each count, size and number where it's
read, before there's memory for it (`Stream::holds`: whether that much can still come).
A file that isn't right isn't used:

- The log has a line `files: NAME isn't used: WHY` for each of the first 50
  (`port/runtime/filefaults.h`). In its place there's what the game has for a file that isn't there:
  the stand-in for a model or a texture, no sound, no map.
- Without parameters there's no game, and a campaign's script takes its maps for
  loaded. If one of those can't be read, the program says so, and where the mods are,
  and ends. A skirmish goes back to the main menu.
- A line of a mission that says an object where there's no tile is left out, as the
  original leaves out one whose object it doesn't know.

`make files-check` (`tools/files_check.py`, `port/tests/files/`) shows it. The
port's own readers, built with the address and undefined-behaviour sanitizers, get small files that the
tool makes, and changed ones: `.wd` archives, meshes, trees, textures,
parameters, texts, sounds and their packs, tile sets, lands and missions, and the player's PNG
and WAV files. What comes of a file is used, too: a mesh is drawn, a map loaded.
None may end the program or take more than 10 seconds, and the good ones have to be taken.

- The same number gives the same files (`--first`). A changed file that leads
  somewhere new in the code is kept and changed further.
- It needs nothing of the game. `--game` begins with the game's files as well, and with its data.
- `--from DIR` begins with a mod's files, in archives or loose. With `--every --runs 0`
  each is read once as it is, and all have to be taken.
- `--seconds 600 -j 6 --each 2` runs for longer, with other files in each program.
- What ends it is left in `build/files/KIND/PART/faults/` with what the sanitizer says, and
  `--one FILE KIND` reads that file again.
- Not covered: the scripts (`.ecoMP`, `make eco-c-test`), and the texts that the
  original makes meshes of (`.aod`), which nobody has. Saved games have `tools/save_check.py damaged`
  instead (docs/NETPLAY.md, "What a player could learn from a save").

## The AppImage

`make appimage` makes `build/appimage/Moon2510-DAY-COMMIT-x86_64.AppImage`: the
64-bit program with multiplayer and Vulkan as one file, for somebody who has the
game and nothing of ours. It's made executable and started. `tools/appimage.py`
builds it as `make port` does, but its compiler runs in a container
(`port/appimage/Containerfile`), so it takes podman and Go, and no display.

- **What it runs on**: anything with glibc 2.28 (2018) or later. The compiler is
  gcc 14 on AlmaLinux 8; what its C++ library has over that system's is linked in.
  Another major version of it would ask for a newer glibc: `renovate.json` keeps it.
- **What's in it**: the program with SDL3 in it (built there from its source, as
  that system has none), `libmoon2510-net.so` beside it, Liberation Sans
  and Mono for whoever has no Arial, and the licences with where the source is
  (`usr/share/doc/moon2510`). **What isn't**: Vulkan's loader,
  libstdc++, FreeType and zlib. Every desktop has them, and drivers bring their
  own idea of some (AppImage's exclude list). X11's and Wayland's libraries,
  libdecor, ALSA's and PulseAudio's are opened by SDL as it runs, those that are
  there; PipeWire is reached as PulseAudio.
- `moon2510 --version` and the first line of `moon2510.log` say which build it is.
  Who plays together needs the same one: the same file is.
- **Nothing of the game is in it.** `tools/game_in.py` looks for the executable's
  bytes and texts in the finished file, and `make appimage` fails if there's one
  without a reason. The names that `src/` has (settings, files, formats) are in
  both, and so are a few tables that others have too (zlib's, MPEG's).
- The AGPL gives whoever gets the file a right to its source: pass on a build of a
  commit that's on GitHub. The tool says so if it isn't.

### Finding the game

`port/runtime/findgame.cpp`, for every build. `--install DIR` or `MOON_INSTALL` is
taken if there's one, and nothing else is looked at. Else, in this order:

1. the folder the player chose before (`Install` under `[Moon2510]` in
   `moon2510.ini`);
2. the current directory, then the program's or the AppImage's own;
3. Steam's libraries (`port/platform/steam.cpp`): Steam's own place, also as
   Debian's package, a Flatpak or a snap, then every library in its
   `libraryfolders.vdf`, on any drive, with app 259300's manifest;
4. the player, who chooses the folder in the desktop's own window for that (its
   portal's, or zenity's). What's wrong with a folder is said, and another can be
   chosen; the right one is kept. Where there's no such window, a message says to
   put the port into the game's folder, or to use `--install`.

Only the known `LostSouls.exe` counts, by its sha1. `make platform-check` tries
all but the choosing, over directories made up there.

## Linking

`make port` (`tools/port.py link`) makes
`build/lostsouls/port/g++/moon2510`:

```
MOON_USER=DIRECTORY build/lostsouls/port/g++/moon2510 --install orig-lostsouls
```

It compiles `src/`, `port/runtime/` and `port/platform/`, links, reads what's
undefined, writes that as assembly (`tools/port_link.py`) and links again
until nothing is. Only what changed is compiled, and what another worktree has
compiled already is taken from there ("What is compiled again" below).
The objects name their sources from the repository's root (`./src/unit.cpp`), so
start gdb there, or tell it `set substitute-path . DIRECTORY`.

**It doesn't need the game**: a machine that never had it builds the same
program. Python, gdb (it reads the types' layouts), gcc with the C library's
headers for 32 bits, Go and the libraries' headers do.

The 32 bits are the original's: every address of its data counts 4 bytes a
pointer. So the compiler is asked for the size of each global, and for the place of
each part of it, once for i386 (`-m32`, tools/port.py's `flags(original=True)`) and once
for the port. Nothing that runs is made from the first.

| File in `tables/` | What |
| --- | --- |
| `vtables.s` | the original's tables with our functions, under both our name for them (`X::vftable`) and the compiler's |
| `data.s` | the globals, all zero, with the size `src/` declares; some lie inside another |
| `load.s` | what to copy into them from the player's executable (names, addresses, sizes, no contents), which words are addresses, and what's ours at which address |
| `startup.s` | the functions the C runtime calls before `WinMain`, in its order |
| `stubs.s` | the rest: each says its name and who called it, and stops |
| `notes.txt`, `stubs.txt` | what had to be assumed, and the stubs |

What the link has to know of the original comes from three places:

- **`src/` and `config/`**: which function and which global has which address
  (the names, `pairs*.tsv`), the globals' sizes and which of their words are
  addresses (the types).
- **The player's executable, as the program starts**
  (`port/runtime/places.cpp`): every value and every text, and what an address
  in them is of. One of a global, a vtable or a function of ours becomes that;
  one of a text that no name is for stays in the file's copy; one of a variable
  that's zero and that nothing in `src/` names gets a word of its own.
- **`config/port-*.tsv`**, for what neither can say
  (`tools/port_facts.py`): addresses, offsets and sizes only, as in
  `classes.tsv`. `make port-facts` writes them where the game is, `make
  port-facts-check` compares, and sees that no vtable the executable's code stores is
  missing, cut or run together. `make selftest` sees that they're whole and have every
  slot that `src/`'s classes declare.

| Table | Rows | Why not from `src/` |
| --- | --- | --- |
| `port-slots.tsv` | 3245 | a derived class's function doesn't override its base's as far as C++ knows ("Vtables"). Real overrides will end it |
| `port-starts.tsv` | 500 | the order is the original's linker's; the last is a function that only a global's first value points at |
| `port-fields.tsv` | 51 | which functions only give a field back: in the port each class needs its own ("Vtables") |

`game.py` has where the file's data ends (`filled`): past it all is zero.

`port/runtime/` is the other half: it checks the executable's sha1, fills the
globals, runs the start-up functions and calls `WinMain`. It also has VC6's
`rand`, `qsort` and 16-bit texts, the resources, and `replaced.cpp`: what the
port does without so far (JPEG pictures, films, Direct3D, Glide, DirectPlay).
`unwritten.cpp` stands in for functions `src/` hasn't got yet, start-up functions
among them. 60 of the original's 499 aren't there at all: they only store zeros or
make what nothing in `src/` uses, and one registers Glide's console commands.
`port/starts-left-out.tsv` lists them with what they make, and the link ends with an
error if `src/` comes to use some of that, or if one is neither ours nor listed.

The game has no JPEG pictures to read. A `.tex` can hold them (format
0x20000888, `TextureImage::read_jpeg`, by Intel's library), but none of
the 6090 images in the game's `.tex` files
does: all are 0x8888. Nothing else in `src/` uses the library. So `load_image_library`
keeps saying it isn't there, and the port needs no JPEG library unless it's to
read other people's `.tex` files. For that, `stb_image` or libjpeg-turbo does:
nothing needs Intel's exact pixels.

Written wrong, these fail without a word:

- a C function that fills a member's slot gets a small step before it that
  drops the object; one marked `OBJECT_FIRST` (`port/include/msvc.h`) takes it as a member does.
- 79 functions of classes stand in tables of data or among the start-up
  functions, or are called by a C name. A symbol doesn't tell a static member
  from one with an object, so these go in as they are, and `notes.txt` lists
  them ("called without its object"). They've been looked through by name
  only, not each at its callers.
- the executable's sections are larger in memory than in the file. What's
  past the file's end is zero, not an error.

### Built on GitHub

`.github/workflows/build.yml` makes the AppImage (`make appimage`), the zip for Windows
(`make windows-zip`) and, by `mac.yml`, the one for Macs ("On a Mac") on each push to `main` and by
hand, and keeps them with the run for 30 days. What needs nothing of the game is then run on Windows
itself ("Tried on Windows"), and on the Mac that made its zip. A tag `v*` makes a release with all
three and their sha256, if that went well. GitHub never has the game, not as a secret or in a cache
either: what the build knows of it is what the repository has.

So nothing there can compare what's made with the game. That's done here, where the
game is: `make release-check` before a tag is pushed builds both from the
commit alone, in a clean copy without the game, looks for the game's bytes and texts
in them (`tools/game_in.py`), and checks `port-*.tsv` against the executable. `make
release-check FILE=x.AppImage`, or `x.zip`, does it to one that GitHub built. **The Mac's zip** can't be
built here, so before a tag it's always that: `gh run download RUN -n moon2510-macos-arm64` from the run
of the same commit on `main`, then `make release-check FILE=` it.

The zip's compiler and libraries come through Nix (`flake.lock`). Nix' own cache has the compiler,
but not SDL3, FreeType and zlib as `flake.nix` has them: GitHub keeps those, some 10 MB packed, until
one of the two files changes, and builds them then. With 4 threads on a busy machine here and nothing
kept, the libraries and the compiler's download took 3 minutes, the zip 6 and the tests 1.

## For Windows

It can be played in Wine as on Linux, alone and with others on either system, and plays all the
recorded games there. On Windows itself GitHub tries what needs nothing of the game ("Tried on
Windows"). Nobody has played there yet.

```
nix develop .#windows -c python3 -I tools/port.py link --target windows
nix develop .#windows -c python3 -I tools/port.py link --harness --target windows
export MOON_WINE=DIR
python3 -I tools/hidden_play.py start --windows -- --install orig-lostsouls
python3 -I tools/port_replay.py --windows --original DIR --jobs 5
nix develop .#windows -c python3 -I tools/hub.py check --target windows
make net-check-windows
```

The first makes `build/lostsouls/port/x86_64-w64-mingw32-g++/moon2510.exe`, on Linux, the
second the one with the harness. The others need `wine` for programs of 64 bits. Its directory
(`MOON_WINE`) is made if it isn't there, and is never `~/.wine`. Each program with a window
gets a copy of it, since programs that share one share its desktop, on one display.
Wine has no sound device there (`tools/windows.py`): it keeps SDL's variables from its programs, so
`SDL_AUDIO_DRIVER` turns nothing off.

- **The player's files** are in `%LOCALAPPDATA%\moon2510-player`: settings, players, saved games,
  mods, pictures and the log. It's the place for what belongs to one computer; `%APPDATA%`, which
  goes along with a user of a company's network, would take the saved games over it at each login.
  `MOON_USER` names another, as on Linux.
- **The game** is looked for as on Linux ("Finding the game"). Steam's directory comes from the
  registry (`port/platform/windows/files.cpp`).
- **What comes with the program** (`share/moon2510`, with the pictures) may lie in the program's own
  directory, too.
- **The window** is SDL3's, linked into the program, without what the port doesn't use of it. **Vulkan** is
  looked for as the program starts (`vulkan-1.dll`, which comes with the card's driver); without it
  a message says so.
- **The program's file** has the AppImage's icon, a version, and a manifest: it knows about
  the display's scaling, so that Windows doesn't enlarge its picture, and about long paths. It opens
  no console. From one, `moon2510.exe --help` writes there, otherwise into a message. The harness is a
  program of the console.
- **Network games** need `moon2510-net.dll` beside the program (docs/NETPLAY.md, "The hub"), which the
  link step puts there, for the harness with `--net hub`. It needs nothing but Windows' own libraries. Without it, hosting
  and joining say that it's missing. Programs built from the same files count as the same version on both systems.
- **Windows' firewall** asks whether to let the program through when a session is first hosted with other computers
  allowed, as the program listens then (seen on Windows 11 26H2). Who says no there can't be joined from another computer; the
  answer can be changed in Windows' settings. It allows the kind of network the computer is in at that moment, public or
  private; a network that Windows counts as the other kind later is blocked again.
- **The picture** is Linux' to the pixel on the same card, but for the minimap, where a few edges are a
  point further: `ceilf` is a call here, which rounds what it's given to a float, and an
  instruction on Linux, which doesn't. The game's own code has no such call but for the layout of buttons.

- **The compiler** is MinGW-w64's GCC, with the C runtime that Windows 10 and later
  have (UCRT). It, zlib and FreeType come from a shell of their own in
  `flake.nix`, and go into the program, which needs nothing beside it but Windows' own libraries.
- **What the link step makes** (`tools/port_link.py`, class `Windows`): the same tables as for
  Linux, with the sections and symbols of Windows' objects. A function called with another's arguments
  has them in `rcx`, `rdx`, `r8` and `r9`. Bit fields lie as on Linux
  (`-mno-ms-bitfields`). A vtable of the compiler's gives way to the
  original's in a copy of the object (`weak/`), as only ELF has that unasked.
- **The original's layout** is still asked of the g++ for Linux with `-m32`.
- **Names that Windows has too** (`SetTimer`, `CreateFileA`: 129) are ours under
  another, `moon_` before it: `port/include/windows_names.h`. The link step looks for new ones and says so.
- **Addresses above 4 GB**: the program lies there on Windows, and below on Linux. A
  pointer cut to 32 bits, which goes well on Linux, stops the program here.
- **Member pointers**: one passed where a function's address is expected goes well with
  Linux' calling convention, but not here, where it's passed by its address.
- **A crash's report** gives places as `moon2510-harness.exe+0x4f9b3c`, since the
  program lies elsewhere each time. `x86_64-w64-mingw32-addr2line -Cfpe PROGRAM
  0x1404f9b3c` tells the line: 0x140000000 more. What our threads do goes through `run_watched`
  (`port/platform/system.h`), since the C++ library ends the program at a fault in one before a report
  is asked for. Where the stack has run out, there's no report in Wine: it leaves the report no room,
  though it's asked to (`SetThreadStackGuarantee`). Windows does.

### The zip for Windows

`make windows-zip` (`tools/windows_zip.py`) makes `build/windows/moon2510-windows-x86_64.zip` on
Linux, with Nix, for somebody who has the game and nothing of ours: unpacked anywhere, `moon2510.exe`
is started, and nothing is installed.

- **What's in it**: one folder, `Moon2510`, with the program (SDL3, FreeType, zlib and the C++ library
  in it), `moon2510-net.dll`, the redrawn pictures (`share/moon2510/pictures`), the licences with where the
  source is, and `README.txt` (from `port/windows/README`). No fonts: Windows has Arial, and Consolas
  for the console.
- **It needs nothing beside it** but what Windows 10 and 11 have. The build asks each program which
  libraries it wants and fails for one that isn't Windows' own (`windows_zip.py needs FILE`); each
  function is looked for on Windows itself. It also fails for a file that Windows would not load but Wine does:
  one for Linux, or one with a hole between its sections, as GNU's `strip` leaves in Go's programs.
- **It isn't signed**, so Windows warns at the first start. The README says what to choose.
- **The same commit gives the same bytes**, wherever it's built. So a crash's places in a
  published program are looked up in one built from its commit, which has the names.
- `make windows-zip` fails, too, if there's something of the game in it, where the game is there to compare.

### Tried on Windows

`tools/windows_check.py run` starts what was built on Windows itself, on GitHub's machine for each
push to `main`, or in Wine here (`make windows-check`). It takes Python alone, and nothing of the game:

| Part | What it shows |
| --- | --- |
| `zip` | it's packed as it should be; Windows has every library and function that its programs ask for |
| `program` | `moon2510.exe` from a path with a space and an umlaut: `--version`, `--help` in a terminal and from the desktop, what it says where the game isn't, and Windows' own window for choosing a folder. Its windows are answered (`port/tests/windows/starter.cpp`) |
| `platform` | the platform layer's tests; what they say to the registry goes to a key of their own |
| `desktop` | SDL3's side without a screen, and the clipboard between two programs |
| `hub` | the network library's own tests, two programs in a session, a crash's report |
| `maths` | sines, cosines and slopes as Linux has them ("Numbers"), the numbers for addresses, what other machines send |

Each program has its time and is ended after it, so nothing waits for ever. What only a player's
Windows can show: the picture, sound, the game itself, Windows' warning and the firewall's question.

### What's missing there

Said by the program where it's asked for: the harness's trials of the script natives.
A program that stands still can't be asked for a report, and what's called at the
end isn't told the exit code.

## On a Mac

For Apple's own processors, as an app: `tools/mac.py`.

```
tools/mac.py build      # what's missing of the libraries and the layouts, then the program
tools/mac.py pack       # build/mac/Moon2510/ with the app and a README, and a zip of it
```

It wants Apple's command line tools, Python 3.12, cmake, pkg-config and Go (Homebrew has them), and
Docker for the layouts. Whoever plays needs none of these.

- **The layouts.** The original's data is laid out for 32 bits, and the link asks a compiler for i386
  and gdb where each part of it is ("Linking"). Apple's tools have neither, so a container with
  Linux answers it, `mac.py layouts`; nothing of 32 bits gets into the program. The answer is kept in
  `build/mac/layouts.json` with a checksum of the sources it's of, and `mac.py build` asks again
  when they have changed. `port.py link --layouts-to FILE` and `--layouts-from FILE` are the two
  halves; CI (`.github/workflows/mac.yml`) does the first on a machine with Linux.
- **The link** is the same but for the tables' form (`tools/port_link.py`) and what GNU's tools do to an
  object and Apple's don't (`tools/macho.py`).
- **Libraries.** SDL3 and FreeType are built from their releases and linked in; MoltenVK, which makes
  Metal of Vulkan, lies beside the program.
- **Arguments behind "..." are on the stack there**, not in registers as on every other system of
  ours. So a function defined with `...` and declared without them works everywhere else, and so
  does an address field (`src/address.h`) given to one without a cast. The second is an error with clang now
  (`-Wclass-varargs`, `port/flags.txt`); the first is only found by looking.
- **The game's files.** Steam's Lost Souls for the Mac is an app with Wine in it, and the game inside is the
  known version, 2.1.0.1, every file the same. The port looks into it by itself, and `make import` too.
- **The zip** has a folder with the app and `README.txt` (from `port/mac/README`). Packing fails if a
  program asks for a library that's neither the system's nor in the app. The same commit doesn't give
  the same bytes: when files were made is in it.
- **The signature** is one without a developer's name ("ad hoc"), so macOS refuses the app at first when
  it was downloaded: System Settings, Privacy & Security, "Open Anyway"; or
  `xattr -dr com.apple.quarantine Moon2510.app`.
- **Tests.** `port_replay.py --fast` and `netplay.py` play without a window; `--pictures` and
  `render_check.py` show one for as long as they last, and a key or a click in it goes to the game. The mouse's
  recordings (goals, mouse) can't be played there. Where traces of Linux' are compared,
  `MOON_FONTS=DIR` has the texts drawn with Liberation's fonts: Apple's Arial isn't the same to the pixel, and what
  the windows show is in the ticks' hash.

## What's missing to link

From `tools/port.py missing`:

| | Names | |
| --- | --- | --- |
| functions nobody has written | 156 | 124 addresses |
| written under another name | 555 | 151 addresses: a stub that fills many slots has a name in each |
| vtables | 442 | generated |
| the original's data | 2730 | generated |

The lists go to `build/lostsouls/port/`. The unwritten ones include the
drawing's (0x5c1440 to 0x5fb430), DirectPlay's side and the
films', so not all of them need writing.

## Decisions

### Vtables

A class in `src/` declares its slots once, in the class that adds them. A
derived class's own function for a base's slot has its own name and doesn't
override anything as far as C++ knows. The object gets the right table because
`set_vftable` (872 uses in 163 files) stores the address of the original's.
So **the compilers' own vtables are wrong**, and calling a slot of an object
with one would run the base's function.

1. **First, the original's tables, generated.** clang and gcc call a slot as
   VC6 does: the object's first word points at an array of code addresses.
   A tool writes that array for each of the 436 `X::vftable`, naming for each
   slot our function at the address the executable has there. No source
   changes, `set_vftable` stays, and the table can be checked against the
   executable slot by slot. Of 19827 slots in 431 tables, 1158 are filled by
   only 20 functions we don't have. Nothing here uses RTTI, `virtual`
   destructors or virtual bases. Classes with a second vtable inside
   (`parts` in config/classes.tsv) get theirs the same way.
2. **The slots' types.** A call goes by the declaration, the callee by its
   own. On x86-64 an `int` argument leaves the upper half of the register
   undefined, so a function expecting an address there crashes, and no
   compiler says so. 911 slots, 52 distinct pairs, had a number on one side and
   an address on the other. In 790 the function never looks at it; the others
   are declared right now, but for 18 that hold another class's function, one
   body the linker kept for several (119 such functions in 359 slots). There
   the generator has to make a function for the slot's own class: the layouts
   differ at 64 bits. It refuses a mismatch.
   `port.py slots` lists what doesn't fit. A shared body is compared
   by the fields the original's code looks at: the same places in both classes
   at 64 bits, and the same behind an address (`alike`, tools/port_slots.py).
   That settles 274 of 279; a function that only gives a field is made anew for
   its class. The five left are fine as they are: three of `SortedObjectArray`,
   which only ever is a local of `Found`'s and is neither saved nor deleted by
   its table; a base's deleting destructor (0x476970) that is its derived
   class's; and 0x46c890, which only gives the elements' block back.
   Results too: 202 functions give nothing back in a slot declared with a
   result, and where a caller reads it, it gets what the compiler left in the
   register. In the original that was another function's answer. Four such
   slots were read, one of them each time a weapon found a target (0x4b8bc0,
   what the unit's script says to it), and `battle2` was another game with each
   compiler. They give it back now. That the other 198 aren't read rests on
   this check alone (`port_width.py --kind result`: the virtual calls whose
   result is looked at, by the class that declares the slot), which can't see:
   - a slot called by another declaration of it than the one the check
     compares: the one the vtable's own class inherits or makes. A cast to a
     class that isn't among its bases calls by that one's;
   - a call through a stored pointer to a member or a function;
   - slots filled by a C function: their names have no types;
   - a result handed on by a function that is itself declared to give nothing.
3. **Later, real overrides.** Derived functions renamed to the slot they fill
   and `set_vftable` replaced by constructors. That touches most of `src/`,
   VC6 would write its own vtable stores, and matches would move. It buys
   readability, not function. Not before the port plays.

The compilers may also call a slot directly when they think they know an
object's class (gcc has `-fno-devirtualize`, clang has no such switch). Local
objects of a class with slots are where to look.

### The original's data

By what the executable starts them with:

| | Names | Bytes | |
| --- | --- | --- | --- |
| zeros | 1835 | 3037930 | only need defining |
| texts | 548 | 8982 | |
| numbers | 233 | 3486 | constants and small tables |
| holding addresses | 37 | 9620 | tables of texts, functions or other data |
| size not declared | 19 | | arrays without a length, to be read |

The values are the game's, so they can't be in the repository. **They're read
from the player's own executable when the port starts**, checked by its sha1:
22 KB copied by a list of names, addresses, sizes and kinds that `config/` and
`src/`'s declarations give. The list is ours and can be shipped. The 37 with
addresses are converted entry by entry, by their type: an address in the
table becomes our object's or function's, found by the same list. Those
tables need real element types, where `src/` hasn't given them.

The definitions are generated as well, each name with the size its
declaration has for the width being built. 61 names lie inside 30 others (a
field or a row of an array with a name of its own). The original's code
relies on both being the same bytes, so these must be aliases, at the offset
the field has in the new layout. In 64 bits that's only safe if `src/` says
which field it is.

On x86-64 the compilers count on an array of 16 bytes or more being at a
multiple of 16 (clang++ reads them with `movaps`), and an alias is where its
owner puts it. So a global that reaches past the end of the one it starts in is
no alias but has room of its own: the two only touch because the original's loop
counts from before its array (`g_archive_ids`). And an owner that isn't an array
itself is moved for the one inside it to be at 16 (`g_next_order_numbers`, the turns).
What can't be helped is in the linker's notes ("arrays ... that aren't at 16").

Before `WinMain` the C runtime calls 376 functions from a table to make the
static objects; 261 are in `src/`. The port calls them itself, in the
table's order, after the data is loaded. C++ must not construct those objects
again.

### 64-bit layouts and saves

601 of 851 records that `src/` defines change size with the pointers' width.
Nearly none matters: objects are saved field by field, through `read_value`
and `write_value` or the stream's two functions under them, and refer to each
other by number. All instances of those calls were listed with the type they
move, and what wrote an address is done:

- a script's functions are places in its code, so its slots are 20 bytes and
  its events and states 4, as in the file (`src/script.h`);
- an object's number in a save is its `ADDRESS_WORD` (next section);
- lists that write each link only to say that there's one more write 1
  (`SAVED_LINK`), and read a number. The 1 is an `int`: as a `bool` it was one
  byte where four are read, and no save with such a list loaded. The meshes' nodes (`src/mesh.cpp`) still
  read 4 bytes into the link itself, which its constructor cleared.

`read_value` and `write_value` refuse addresses with a `static_assert`, so it
stays so. Still to read: blocks given as `void *` with a size, 8 calls outside
`src/serial.h`, and its helpers' callers. The goal is the original's saves,
byte for byte but for those numbers, both ways: it makes the replay harness's
saved games usable as tests.

### 64 bits

What counts on an address having 4 bytes mostly compiles without a word.
`make port-width` (`tools/port_width.py`) lists it from clang's syntax trees,
templates as they're used among them. Every line is a question; the kinds that
found mistakes:

| Kind | What was wrong |
| --- | --- |
| `cut` | a dialog's name through an `int`, by a cast to `size_t` in between |
| `field` | an array's vtable declared as a `DWORD`; the music's file names in a parameter record |
| `size` | arrays of addresses made and moved with the size of an `int`; any function that takes a `void *` and a number is looked at, the game's own `memmove` too |
| `zero` | the 0 after the last text of a `...`; a word that is an address (`AddressWord`) given for `...` |
| `abi` | a C function declared otherwise than where it is: four numbers for a `RECT`, a class by its bytes for one with a copying of its own, a number for an address |
| `union` | a console variable of 4 bytes read and written as one of 8 |

The table of the keys' names came from the linker's notes ("addresses that
start as a number"). What's left in the list has been read once and is one of
these: room on the stack of the class's own size, objects of which only the
vtable is used, unions whose parts are read as they were written, and results
nobody reads.

`port.py link --sanitize address` builds the program with gcc's
checker, and `port_replay.py --program` plays with it. Two things of
the original's are let through: a `strcpy` of a text onto itself
(`src/gamesetup.cpp`; `suppressions=` with `interceptor_name:strcpy`), and a
key's character given to `MultiByteToWideChar` without an end, which ours
doesn't read past.

### Addresses in 32-bit words

Three things keep an address in a word that has to stay 32 bits:

- a script's variables and what its functions are given: `.eco` code and saves
  count on 4 bytes each;
- a parameter record's values, a number or a text: the code finds them by
  their byte offset, 4 bytes a value;
- what a dialog's procedure is given when it's made (the options', the
  briefing's).

`src/address.h` has the one pair of conversions, `ADDRESS_WORD` and
`WORD_ADDRESS`, and `ADDRESS_FIELD` for a field that is such a word. For VC6
the word is the address, so no code changes. In the port
it's a handle from `port/runtime/addresses.cpp`:

- one address has one handle, the same until its block is given back. The
  game's memory release (0x735d24) calls `forget_address` for every block;
  nearly all have no handle, which is known without the lock;
- 20 bits are the place in the table and 11 count how often it was taken, so
  an old handle isn't mistaken for the block that came after. A place rests
  behind 1024 others before it's taken again;
- 0 stands for none, addresses under 64 K are numbers and stand for
  themselves, and handles are positive;
- a wrong or an old handle gives 0 and a line on stderr.

Whether scripts can bear it was checked over the 119 scripts Lost Souls loads,
by following each value through their code. Objects are only compared for
being the same, with 0 or with each other: never added to, never ordered, and
never given to a native as a number. Each variable that holds one is saved by
the helper for objects (`ScriptHelper_SerializePlayer`, `_SerializeCounted`),
none by the integers'. Strings are constants given straight to a native, never
kept in a variable. A save refers to an object by its address as a number and
only matches those numbers with each other as it's read, so a handle there
reads the same, in the original too.

`make address-check` tests the table without the game.

### Numbers

The original computes on the x87 at 53 bits: a `float` expression keeps
`double` precision until it's stored. SSE rounds each step to `float`, so the
same source gives other last bits, and a tick that differs in one bit is a
different game (docs/PLATFORM.md, "Numbers").

- The build by gcc uses the x87 for `src/` (`-mfpmath=387 -msse3`), with the control
  word set to 0x027f in each thread: Linux starts at 64 bits. The first flag alone
  isn't enough: a `float` expression made a whole number went through a `float` in
  memory, for SSE's conversion. SSE3 has an instruction of the x87's own for it
  (`fisttp`). With SSE the skirmish, the saved game and the tutorial were
  the original's all the same, and the campaign's mission wasn't: a point on a
  vehicle, `(int)(sine * a + cosine * b)`, came out a hair under a whole number
  on the x87 and on it in `float`s (`position_of_slot`).
- clang has no x87 for that, but `-ffp-eval-method=double`: every operation
  on `float`s is done on `double`s, and only what's stored, given or returned
  is a `float`. By its description that's the x87 at 53 bits but for the
  exponent's range, on processors that have no x87 too, with `src/` as it is.
  Not proven yet: no game has been played to its end with it.
- A `float` made a 32-bit `int` that has no such value: the original's `_ftol`
  makes 64 bits and takes the lower half, which is 0 for a NaN, an infinity and
  what's beyond 64 bits too. A plain `(int)` gives 0x80000000 there, by both
  compilers. Where a game can bring one (0 / 0 in a bar without a
  range, the sun's height at sunrise) `src/` says `(int)(__int64)`: VC6's code is
  the same, and the port gets the lower half (tried with g++ and clang++,
  `-O0` and `-O2`). The rounding `fistp` is the other way round: it
  gives 0x80000000, and `lrintf`, whose `long` has 64 bits on Linux, didn't:
  `moon_fistp()`. `port.py link --sanitize float-cast-overflow` finds them.
- `port_width.py --kind float` lists the 825 places where it matters: 56
  compare the result of an operation on `float`s, 220 make a whole number of
  it, 179 a `double`, and 370 store, give or return the result of several.
  Nearly all are the drawing's and the interface's. gcc has no such switch for
  SSE.
- `sin`, `cos`, `atan2` and the others: VC6's are the FPU's instructions. The
  port calls the C library's, and no game played has shown a difference. Libraries
  differ in the last digit of a `double`, a part in 10^16, and the game's
  logic takes these functions in two places: the tables of
  `src/mathtables.cpp`, rounded to `float`s, and a slope's angle
  (`tilt_of` in `src/unitroot.cpp`), cut to a whole number. `make maths-check` looks at every
  value those can have: the nearest to where the rounding changes is 3.6e-11 of itself
  away in the tables and 2.6e-12 in the angles. So any library that's right to a
  part in 10^13 gives the game the same numbers. Not covered: the
  angles in a mesh given as text (`src/meshtext.cpp`), which depend on the file.

### Where a global ends

The original's globals are separate names here, each with the size its largest
declaration gives it; one that lies in another's range is a place in that one.
A name declared small in `src/` and large in `port/` (`g_mouse_position`, the
mouse's place) was cut in two, and only worked while the two halves happened to
lie next to each other. The linker's generator asks all files now. Globals of
16 bytes or more are at a multiple of 16 on x86-64: the compilers count on it
(clang's SSE code stopped on one that wasn't).

An array declared without its size (27 of them, in the linker's notes) ends
where the next name begins, and is one with it only as long as nothing lies
between. The arctangents (`g_arc_tangents`) were cut like that by a name inside
them, and once that one was at a multiple of 16 their last 22 were read four
bytes off: `battle2`'s shots turned otherwise. It has its 257 now. The other
26 haven't been read.

### Faults caught

20 `__try` blocks, 6 of them in `sound.cpp`, let the original go on after a
bad pointer: it reads freed objects and survives. The port's `__try` runs the
block and catches nothing. The 14 others are in `cameras`, `meshbutton`,
`mounts`, `partorders` (2), `scrolled`, `transport`, `unitlist` (3),
`unitsearch`, `vehiclegone`, `vehicletick` and `windowstack`. For each, find
what faults and test for it. Catching the signal instead would hide the
port's own bugs, and jumping out of it isn't defined.

A script that goes wrong is one such fault. The original runs off into the
script's variables and faults there; the port's machine stops that run, says
so and counts it (`g_scripts_stopped`, `src/script.h`). `unitlist`'s tick
(0x4c4b50, its handler at 0x4c50ca) asks the count after its
script and gives up its platoon as the original does: a platoon's script that
called native 356 as it's registered (docs/SCRIPTS.md) ended so in both, and
the 957 ticks were the same. Elsewhere the port goes on where the original's
fault may be nobody's, which ends the game, or `Vehicle`'s tick's, which gives
up the vehicle: no script of the game's does that.

### Scripts

The scripts' i386 code is read and carried out one instruction at a time
(`port/runtime/eco_machine.h`, called by `port/runtime/scripts.cpp`): 25
instructions, and four that only players' mods have (docs/FORMATS.md, "The code"),
whose memory operands are the script's variables and the function's frame only. No memory is made executable, and nothing of a script
is compiled into the port.

A script's cell stays 32 bits. An object in one is a handle ("Addresses in
32-bit words"); a text and a variable's address are offsets from a base of
their own. A text of 16-bit characters can be either: the game's scripts only
hand on a player's name, which a native gave them, but one of ours (`goals`)
gives texts of its own. A function is a place in the code (`ScriptFunction`, the offset +
1), and every entry from the game goes through `run_script` (`src/script.h`).
Each native is called by its C++ types: a template makes the call where it's
registered (`port/runtime/natives.h`). Anything the scripts' compiler doesn't
make, or that leaves the code, the stack or the variables, ends that call: the
log names the script and the place, and the player is told once for each script.

`make eco-c-test` runs every script's every entry through it beside the
original's code, with the same made-up natives: 190 scripts, 102,624 runs, 3.2
million native calls, no difference; 79% of the blocks were reached.
`tools/eco_machine_test.py` (in `make selftest`) needs nothing of the game: the
mods' four instructions beside the processor, code that tries to leave its
stack, and code changed at random, under the compiler's checks.

A script that a mod brings may be damaged or meant to do harm. Its image is
only taken if its counts, texts, calls and descriptors are in it
(`script_image_sound`), its code can't leave its own memory, and no native
starts a program, or writes a file but through the platform's files, which
change nothing outside the user's directory. Before a native
is called, its arguments are looked at (`call_native`, `port/runtime/scripts.cpp`):

- an object has to be there still and be of the kind the native's type says
  (a mission, a player's part, a unit, a group, something on the map), a text
  one of the script's or one a native gave, a variable the script's own;
- a script can't give back an object more often than scripts took it, and what
  keeps a script's variables in a saved game only works while one is saved or
  loaded;
- a number that a native uses without looking has to be one it has room for
  (`port/runtime/nativenumbers.cpp`: a timer, a player, a goal, a text that has
  to be there).

A call that isn't good ends the script's call with the usual message, and the
game goes on. A tile that's in no table isn't an error: nothing is done, and
the script gets a 0. The game's own scripts give no fixed number that's refused.

`MOON_TRY_NATIVES=TICK:RUNS[:NATIVE]` with the harness
(`port/harness/natives.cpp`) calls every native with arguments by chance in
copies of a running game, and says which of them ended a copy. What it found
is where the numbers' rules come from. It isn't a proof: what a native writes a
little beside its place doesn't always end a program, and what a series of good calls
can do isn't tried. Mods are for players to trust, like any program.

The natives' numbers are the order VC6 makes them in, the last argument first.
C++17 makes the first first, so in the port `src/scriptregister.cpp` turns each
type's numbers round once its list is made.

### Mended faults

Most faults of the original's are mended where that changes no game.
Some can only be mended by letting a game go another way. Each of those has a name in
`port/runtime/fixes.h` and is on for players. In the replay harness all are off, so the
replays and `make net-check` go on comparing with the original.

| Name | What's mended |
|---|---|
| `held-research` | what a mission holds back stays so when a script hands one player's research to another. The game's missions only hand it to computer players |
| `second-weapon` | the range that the panel shows, and how far a building's attack cursor reaches, count a weapon that sits on another and reaches further |
| `formation` | a platoon told by its script to keep its places keeps those that its units have. No script of the game's asks for it: it's for mods |
| `builder-way` | the computer player plans a building only where one of its builders can come, and sends that one. The original also sends its first builder where it has no way, or has built itself in, and then builds nothing more |
| `first-target` | a building it's told to attack comes before the kinds of building it's told to (no script of the game's gives it both) |
| `hero-at-home` | in "capture the flag" the computer player sees that a hero stands at its starting point already, and sends its transporters for another. In the original they fetch the same one again and again |
| `shadow-units` | the UCS's computer player makes the units that hide its groups from others, one a group, once it has the research. In the original their turn never comes |

`MOON_MENDS` chooses others, in the harness and for players: `all`, `none`,
`formation,held-research`, `all,-formation`. All players of a network game need the
same; who has others is told so and doesn't get in (docs/NETPLAY.md, "The same game").
A saved game doesn't say which were on: it goes on with those of the program that
loads it.

One of the original's slips stays, as its mend gained nothing: a vehicle on its way that's sent to
a place shortly before its old goal goes on by the old way until three map regions are left, and
only then looks for the new one (`has_to_look`, `src/vehicleway.cpp`). In a trial five tanks all
stopped where they should, and with the mend arrived no earlier.

A new one: its name in `fixes.h` and `fixes.cpp`, then `is_mended(MEND_...)` in `src/`
with the original's way beside it, and in
`config/replay/mends.script` a scene that shows the fault without it and none with it:
`make mends-check` plays it both ways (`tools/mends_check.py`). The computer player's show in
whole games of its own, `tools/computers.py`: every place of a skirmish is the computer's, and
the log says how each does, what it's sent to do and what fails. `--seed 2` is another game,
the same seed the same one. How to have one played to its end is in the tool's own help.

### Behind the two seams

- docs/RENDERER.md: the renderer's table of functions, which the port's own renderer
  fills ("Vulkan").
- docs/PLATFORM.md (written on the branch `platform`): window, clock, input,
  sound, files, settings, text, clipboard, films. The port replaces whole
  functions of the game's there. It shouldn't imitate Windows, except for
  the few calls spread through the code (`PtInRect`, `OffsetRect`,
  `lstrlenW`, events and semaphores), which get small versions of ours.
- The C runtime: VC6's `rand`, `qsort`, `_vsnprintf` and the 16-bit character
  functions that `port/include/msvc.h` declares, written by us.

### The platform layer

`port/platform/` stands between the game and the system. Its headers have
neither SDL nor Windows in them:

| Header | What |
| --- | --- |
| `clock.h` | ticks at 10 MHz, sleep, dates; it can stand still and be stepped by hand |
| `threads.h` | semaphores, signals (Windows' events), threads, waiting for any of several |
| `files.h` | the game's paths: `G:` is the player's install, never written, `U:` the user's own directory; case ignored |
| `settings.h` | the registry's keys and values, the player's in an .ini file |
| `window.h` | the one window, what's pressed in it, the window as the renderer takes it, the clipboard, the choice of a folder, one shown |
| `sound.h`, `track.h` | the device, the mixer of the game's 32 channels, our own reader of the music (MPEG-1 layer II) |
| `rates.h` | one rate of samples made another |
| `ownsounds.h` | WAV files read, and the player's own sounds found and chosen |
| `error.h` | message boxes, the log |
| `png.h` | PNG files read, for the player's own pictures |
| `font.h` | characters as pictures of one bit a pixel, and their widths |
| `system.h` | what the port asks of the operating system: files, directories, libraries, a crash's report (docs/PLATFORM.md, "The system under the port") |

The program is built from `port/platform/*.cpp`, the system's directory (`linux/`, `windows/`)
and one of two directories
(`tools/port.py link --window`):

- `headless/`, without a library: no window, events only by
  `push_event`, and as many samples made each frame as the clock has gone on.
- `sdl/`, with SDL3, which is the default. `make platform-check` tries it with
  SDL's drivers that show and play nothing, and the clipboard between two programs
  on a hidden display. The picture keeps its size and is
  drawn as large as fits. A window of Wayland's only gets the
  keyboard once it has a picture, and the game only draws with the keyboard, so
  until it first has it `window_focused()` says it does. The harness has this
  window with `headless/`'s sound and message boxes.

A player's first settings, which the original's own setup program leaves, are
written at the first start (`port/runtime/main.cpp`); docs/PLATFORM.md says what
became of each. What the player hasn't chosen isn't written but found at each start
(`port/runtime/display.cpp`): the size by the monitor, and as many frames a second as the monitor shows.

Over them come `game_input.cpp` and `game_sound.cpp`, which define the
functions of the three files left out, and `windows_*.cpp`, the functions of
`windows.h` that belong here. A handle there is an object of ours.

How the original behaves is kept, but for these:

- The device asks for samples from its own thread. The original's own wrote
  some 280 ms ahead, so a sound is heard sooner here. A sound's memory is let
  go of only by the game's threads.
- All is mixed at 48000 samples a second, as floats ("The sound's quality").
  Sums that are too large are rounded off, not wrapped.
- A track that can't be read is logged once, not tried again each time.
- Closing the window quits, as the game's own way out does; the original
  ignores it. The window doesn't take the front back by force.
- Keys are told their characters by the player's layout and the code page
  `set_code_page` chose (1252 at first; 1250 and 1251 are there), one byte
  each, as the original has them.

`main` calls `files_start` and `settings_start`, and writes the machine's
settings (`DataPath`, `OutputDir`), before anything of the game's runs.
Resources, menus, libraries and processes are in `port/runtime/executable.cpp`,
whose reads end where the file does: the tests give it an executable made up
there, cut short everywhere and with each byte changed.

`make platform-check` builds the layer with its tests (`port/platform/tests/`)
and runs them, without the game. `game_sound.cpp` needs
the game to link, so it's only compiled so far.

### The sound's quality

The game's sounds have 22050 samples a second, so nothing above 11 kHz is in
them, and the original mixes all at that rate or, with files it doesn't come with,
at 44100. Its music has 44100. Here (`mixer.cpp`, `rates.cpp`):

- **Each sound is brought to 48000 by itself**, with a windowed sinc of 64 samples:
  up to 10 kHz it's as it was, and images of it above 11.8 kHz are 70 dB down.
  SDL's own filter, which did this before for the finished mix, lost 1 dB at 9 kHz
  and 2.7 dB at 10 kHz, and its images at 12 kHz were only 11 dB down.
- **The music goes from 44100 to 48000 directly.** It was brought down to 22050
  first, which took away all above 11 kHz.
- **A sound that's repeated** is read across its seam: what comes after its end is
  its start, for the filter too.
- What's quiet isn't rounded to 16 bits any more. The volumes at the game's first
  start leave the music some 12 of them.
- 32 sounds at once take 2 to 4 % of a processor.

**How late a sound is heard**: the original writes about 280 ms ahead of what's
heard. Here a sound begins with the next samples the device asks for: SDL asks for
1024 at a time, 21 ms, and the system has some of its own besides. Before that come
up to 50 ms until the tick whose sound it is has been played, as in the original.
That's counted from the code, not measured at a loudspeaker.

The simulation has no part in any of this: nothing in a tick asks what plays.

### Sounds of the player's own

A WAV file in the directory `Sounds` of the player's directory is heard in place of
one of the game's. Its name is the sound's own, as the packs have it (`tools/wpk.py info`):

    Sounds/Sht/dz_d.wav      for Sht\dz_d.wav

Case is ignored. The same can be in a directory further down
(`Sounds/Anything/Sht/...`), so that collections lie side by side: what's in none
comes first, then the first of them by name. Speech is found like all others.

A sound can depend on what makes it, and several can take turns:

    Sounds/Sht/dz_d@EDWEQ.wav      only for objects whose name begins with EDWEQ
    Sounds/Sht/ppm1.2.wav          in turn with ppm1.wav, and so are ppm1.3.wav and so on
    Sounds/Sht/dz_d@EDWEQ.2.wav    both: in turn with dz_d@EDWEQ.wav

- The names are the parameters' (`tools/par.py dump`): a weapon's for its shot, else the
  unit's, the building's or the explosion's. The longest that fits is taken, then
  `dz_d.wav`, then the game's. Several weapons that are to have the same sound need a file each.
- That's for what's played once. A sound that's repeated is played once for all who make it,
  speech and the interface's sounds are nobody's: for these it's the file without `@`.
- Any number will do. Without a `ppm1.wav` the game's own takes its turn. Which is next is
  chance, but never the last one again; one that's repeated stays as it began. Each file is
  looked for by itself, so those that take turns may be in several collections.
- No sound of the game's has a name with `@` or a number after a dot.

For all of them:

- One channel (two are made one), 8, 16, 24 or 32 bits or floats of 32, at any usual
  rate from 8000 to 192000: 48000 is what's put out.
- It's played as loud as the game's would be, so it should be as loud as that one.
- A sound that's repeated (engines, rain, wind) goes from its last sample to its
  first: it has to run on there, and be as long as the game's if it's to keep its beat.
- The game still reads its own sound and holds it; only the mixer takes its samples
  from the other one. So nothing that's played can differ, and in a network game each
  player may have others. The turns are by a generator of their own.
- One that's longer than the game's is heard to its end if it isn't repeated. It keeps its
  channel for as long, of the 16 there are; a louder one still takes it.
- What can't be used is said once in `moon2510.log` with the reason, and the game's own
  is played, or the next that fits. `--own-sounds off` leaves them all, for that run.

`port/platform/ownsounds.cpp` finds and reads them; its tests are in `make
platform-check`. Sounds made from the game's own aren't ours to pass on: none are in
the repository. A collection that somebody does hand out has to name what made it if
that asks for it: UniverSR's weights are CC BY 4.0, so a text file beside the sounds says
"made with UniverSR (woongzip1/universr-audio), CC BY 4.0, changed", with links to both.

### Looking at and listening to what's new

`tools/review.py` is a page in the browser, for this computer only, where new pictures, models and sounds are beside
the original's, in one list of what's still open. Good or Change is said with a key. Verdicts and notes are saved
at once in `decisions.json` and `feedback.json`, and Done ends the program.

- Pictures zoom and move together, can be swapped in place or compared by a slider, and a click puts a
  numbered pin where something's wrong. `add` puts them in, or in again for the next round.
- Versions of a sound are changed while they play, equally loud, and their names can be hidden. Several can be
  chosen for one sound, to take turns. `take --to DIR` copies what was chosen, under the names above.
- `again` lists what is to be changed, with a picture of each pin's place in the original and the new one.

Its `--help` says how the lists look, for sounds `tools/review_sounds.py`.

`tools/review.py model LCBHQ FOLDER` puts in a new model, which the page shows in 3D beside the original
mesh from the player's files: turned and moved together, from the game's camera to begin with, with the four states
of damage, the moving parts, wires, plain grey, night, and a check that marks what has nothing opposite it. Pins
stay on the surface. `tools/review_models.py` reads the meshes and textures, `tools/review_models.js` draws them as the
game does: lit at each corner by the noon's or the midnight's sun, faces from behind left out, what's partly clear last. What's different:
no shadow, land, fog, snow or lights from the map, no beams of the spot lights and no guns, which are models of their own; a wide texture
isn't bent as the game's are, which it doesn't correct for the distance. Laid over the game's own picture from the same
camera, LC's Headquarters agrees within a few pixels.

A review lies outside the repository with its pictures and sounds, as they're made from the game's.

### The text

The game has Windows draw each character once, one bit a pixel, and makes its
textures from that (`src/fontfile.cpp`, `src/text.cpp`). Nothing of that
changes: `windows_gdi.cpp` is the few GDI functions it calls, over `font.h`.

What it asks for: Arial, regular and bold, at 10, 12, 14 and 16 pixels to the
em square, times the screen's height over 480; and FIXEDSYS, 8 by 16, for the
console (`src/screen.cpp`). What the layout follows: `GetCharWidthW` of each
character, plus one, and the metrics' height, ascent and descent.

**Which library.** FreeType, linked as the system has it (FreeType License, a
BSD-like one with a credit in the documentation, or GPL 2). stb_truetype is
smaller, but has no hinting, and characters of 10 to 16 pixels in one bit are
ragged without it.

**Which font.** The player's own Arial (`arial.ttf`, `arialbd.ttf`) if it's
there. Else Liberation Sans (SIL Open Font License 1.1), made with Arial's
widths, which is also what Wine takes. FIXEDSYS gets Liberation Mono, at the
size that is 8 wide. They're looked for by file name: in `fonts` in the
user's directory, then in the user's and the system's font directories
(NixOS' too, where `fonts.fontDir.enable` is set), then in
`../share/moon2510/fonts` from the program, where the AppImage has them.
Without any the player is told, and the characters are boxes.

**How close.** Compared with what Wine's GDI gives for Liberation Sans, at 12
sizes from 10 to 32, regular and bold: the height, ascent and descent are
the same, so are the widths of characters 0 to 0x4ff but one (0x7f), and so
is every dot of 319 characters. Seven texts of the original's menus, in
pictures taken under Wine at 1024x768, are the same dots at the same
distances.

With the real Arial on Windows Server 2025, at all 126 sizes from 10 to 72, regular and bold: the height,
ascent and descent are the same (the platform layer's tests look at that there). Between 3 and 20 of 100
characters are wider or narrower mostly by one to three points, never more than 4: Windows takes the widths
that Arial's own hinting makes, the port the outline's. All letters together are between 1 % narrower and
4 % wider than there, so a text can be a little longer than the original's on Windows, or break
elsewhere. The dots haven't been compared.

A width is the outline's, rounded, not what the hinting makes of it. The game
keeps widths in files (`FontsCache`); the port turns that off
(`UseFontsCache`), since they'd be wrong once another font is found.

**`#ifdef PORT // mend: NAME`**, in `src/turnqueue.cpp`, `src/turns.cpp` and
`src/turnthread.cpp`, isn't a leftover of another build. Each such block mends a fault of the
original's in the network game, and `make turns-check` takes them out one by one, to show that
the game goes wrong without it, or all, to compare the turns with the original's
(docs/NETPLAY.md, "What the port does otherwise"). `PORT` is always defined otherwise.

## What is compiled again

`tools/port.py` compiles a file only if something its object is
made from changed: the file, a header it can include, the flags, the compiler
(`tools/objcache.py`). Dates don't count, only contents. So a header has only its
users compiled again.

Objects are shared by all worktrees, in `~/.cache/moon2510/objects`
(`$XDG_CACHE_HOME`; `MOON_CACHE=DIRECTORY` for another place). `MOON_CACHE=off`
does without: to have everything compiled, set it and delete the objects'
directory in `build/`. The cache keeps to 10 GB (`MOON_CACHE_GB`), the longest
unused go first, and it can be deleted at any time. `MOON_JOBS` says how many
files are compiled at once.

## One queue

Games, links, the linters and the checks that run many jobs
(`-j`) wait for their turn in a queue that the machine has once, for every
worktree and whoever started them. Side by side without it, they only slow each
other down. The tools do it by themselves (`tools/heavy.py`): there's nothing to
remember, only a line when there is a wait, which says what runs meanwhile.

    heavy: game ui: waits for its turn, 2 before it; there run: port.py link (w-x, 12 s), ...

- `tools/heavy.py` shows what runs and what waits. `tools/heavy.py run --threads
  4 -- COMMAND` puts anything else in it.
- A turn is for some of the machine's threads, seven eighths of which are given
  out: 2 for a game, 4 for a build, 8 for the linters, `-j`'s for the others.
  `MOON_QUEUE=N` for another number (on a machine of which only a part is
  yours), `MOON_QUEUE=off` for no waiting. A desktop that keeps some for
  a game its owner plays makes it fewer, for as long as that lasts. CI has no queue.
- First come, first served, but for the linters, which take minutes: together
  they have at most half of the threads, and one that waits for another holds
  nobody else up. What a tool with a turn starts goes by that turn.
- A turn is a locked file in `~/.cache/moon2510/queue`: a program that dies
  gives it back.
- A limit on a tool's time (`timeout 600 ...`) counts the waiting too.

## The replay

`make port-replay` plays the recorded games (docs/REPLAY.md) with the
native build and compares its traces with the original's, tick for tick:

```
make port-replay                        # all the games
make port-replay GAME=skirmish ORIGINAL=DIR SHOT=scratch/end.png
```

The original's traces are kept outside the repository and can't be made again
(docs/REPLAY.md, "The original's traces"). They were played with its OpenGL
renderer, whose arithmetic the port still has (`src/meshproject.cpp`,
`src/grounddraw.cpp`): what's under the mouse is the renderer's answer, and
the original's Direct3D and OpenGL don't always give the same one. Both sides play at
the same `--speed`, too: the pinned clock's step follows it, and seeds the shaking of the view.
The speed of each trace is in a file beside it (`G.original.trace.speed`), and
the native build plays at the original's. A trace without that file, or of
another speed, is refused.

The program is `tools/port.py link --harness`: the port with `port/harness/`
in it, whose `play/` has the trace and the orders.
The linker sends the world tick's call to the probe. `tools/port_replay.py`
plays them on a hidden display, with `MOON_GO_ON=1`: it names what the program
went on without, which in the skirmish is one of the effects among the trees
(`draw_smoke`), only drawn.

With `--fast` (docs/REPLAY.md, "Fast, and what counts") the program goes through
the menus by itself (`MOON_START`, `port/harness/start.cpp`): each page is told
what a click on its button tells it, so that a game is set up by the same code.
That takes a second, where the mouse takes about one minute. `goals` and `mouse` are
started with the mouse all the same. Where only the traces are asked for, the
program draws nothing (`MOON_DRAW_NOTHING`, `port/render/nothing.cpp`), its clock
and what it sleeps run 16 times as fast (`MOON_CLOCK`), and a
game without input has a frame a second (`MOON_DRAWN`) and none between two
(`MOON_BETWEEN=0`). With pictures, `--card`, options or a build of
its own (`--program`) it draws as always, on the graphics card.

A game is played as far as the original's trace goes, and its windows'.

| Game | Ticks | Against the original's trace |
| --- | --- | --- |
| skirmish | 2423 | the same: every object, player and random state, and what the interface shows |
| lc | 2402 | the same |
| tutorial | 2406 | the same |
| save | 2405 | the same, before the save and after it's loaded |
| savelc | 2423 | the same, before and after |
| ui | 7301 | the same |
| ui2 | 5007 | the same |
| battle | 5001 | the same |
| battle2 | 3902 | the same |
| battle3 | 4402 | the same |
| mission | 2810 | the same |

`tools/port_replay.py --recording DIR` plays a person's game
(tools/recording.py) from its saved game on. The one of 98 minutes, 117,955
ticks and 1,095 events, is the same to its end, in 7 minutes.

That's the build by g++. What it took, besides what `src/` and the
tables already had (each was a difference or a crash in one of these games):

- **Objects' room** by the original's sizes (`src/kinds.cpp`, `src/pool.cpp`).
  A pointer to a member function is 8 bytes here, so a shot and a building are
  4 larger, and ran over what's behind them. `ROOM_OF` (`src/address.h`).
- **A list's link in a save** was a `bool`, one byte for four (`SAVED_LINK`).
- **A static member in a slot** got the object as its first argument. The
  generator reads which are static from the source, and gives them their
  arguments without it. It was a crash far from its cause: each
  line of a building page's tip (slot 44 of `BuildPage`) counted itself
  up in the page's vtable, taken for its text, and the page's destructor was
  then called five bytes in, as the windows closed for a load.
- **A vtable named by its address** (`const Vftable DAT_...`) was a global of
  zeros.
- **Classes handed over by value**: the compiler passes one with a copy
  constructor by its address, so two declarations of a C function with
  different classes don't agree, and nothing says so.
- The generated vtables are read-only, as the original's: a write into one
  stops where it's done, not where the table is used.
- **`memcpy` over itself.** An array that loses an element copies the rest
  down. VC6 copies upwards; here it's `memmove` (`port/include/msvc.h`).
  A `strcpy` of a line without its leading spaces over itself is the same.
- **`RAND_MAX`** is 0x7fff: the table of random bytes was all zeros.
- **Numbers that look like addresses.** The tables' generator took bytes of
  the curves' table for an address. A global of numbers, or whose fields are
  all shorter than four bytes, has none now.
- **`there ? one : Type()`** makes a copy of `one` where VC6 makes none, and
  its destructor lets go of what nobody held. `-Wdeprecated-copy-dtor` finds
  them.

### The pictures

The port had the original's OpenGL renderer first, which drew five frames of the skirmish as
the original's: all 6,400 to 6,900 calls of each, and every pixel (December 2026,
docs/REPLAY.md, "Pictures"). Vulkan's was then compared with that one ("Vulkan"), and has
been the only one since.

**What's played isn't quite the original's picture.** The original lays its interface
out for Direct3D, whose pixels' middles are at whole numbers. OpenGL's are half
a pixel further, and at its start the original measures, by drawing a picture and
reading it back, what to add to the edges (0x609ed0): nothing by Direct3D, half a pixel less
by OpenGL. Each picture then begins a column too far left, with what's beside
its part of the texture: lines through the menus' panels and the minimap, coloured
edges on the options' buttons. The port draws where Direct3D does and
measures nothing (`PIXEL_MIDDLE` in `port/render/renderer.cpp`), so that every driver gives the
same. The menus and the panel are then the original Direct3D's to a few levels
of colour.

**The fog is Direct3D's too.** The game works out each cell's fog whatever
draws, but the original's OpenGL doesn't draw it and says so, and the game then
makes the fog of war black, without any haze. The port draws it
and says that it can, so a new player gets the
game's own default, "Environmental". Options that a player saved stay what they
are: whoever has "Black" from before finds the other on the options' page
Graphics. It's only in the picture: nothing that's played reads it.
With `MOON_ORIGINAL_PIXELS=1` it says that it can't, as in the recorded games.

**The landscapes' light.** Two slips of the original's are mended, only in the picture:

- A landscape's light file is read to its end, so that its rain, snow and fog count
  (docs/FORMATS.md, "The landscapes' light"). None of the game's own landscapes changes by
  it, but those of mods can now have a fog of their own.
- The ground under water gets the light that the things standing on it get
  (`src/meshproject.cpp`, `LIGHT`): with the depth the sun's light goes away from the sun's, and
  the light everywhere from that. The original takes both off the light everywhere, so the
  bed turns black too soon where the sun is low or behind a slope.

`MOON_ORIGINAL_LOOK=1` leaves both as they were, to compare (`original_look`,
`src/port.h`), and `MOON_ORIGINAL_PIXELS=1` does too.

**Textures get smaller as Direct3D's do.** The original's OpenGL uploads each
texture's smaller levels and never looks at them, so what's drawn smaller than
its texture is noisy. The port blends the two nearest levels.

**Explosions fade.** The game gives shock waves, smoke, craters and tracks an
alpha that goes down to nothing. The original's OpenGL leaves it out and draws
them in full until they're gone. The port draws it, as Direct3D does.

The colours of some lit triangles differed, until `rounded()`
(`src/terrain.h`) went through memory: gcc keeps a `float` expression's extra
bits on the x87 even when it's cast to `float`.

VC6 keeps some values in memory as a `float` where gcc goes on with the x87's
53 bits. Where that shows, `STORED` (`src/port.h`) keeps them so too.

`MOON_GO_ON=1` makes a function that isn't written say so once and give 0,
instead of stopping.

### The minimap

The original keeps the minimap as a picture of one point a tile, or of one for
several, in one of two sizes (128 or 256 points), and the renderer gets what
changed in it every 11th tick: about twice a second at the usual speed. The port draws
its own in every frame (`port/runtime/minimap.cpp`):

- It's as large as its window has room for (about 430 points instead of 256 at
  3840x2160), always shows the whole level, and has no bars to scroll it. The level's
  border is on it: the view shows it too, it's uncovered like the rest, and some
  levels have buildings there.
- The ground is worked out for each point from the heights at the tiles' corners, so
  shores and slopes are smooth, and only again where a tile changed. All tiles are
  compared with what was drawn, so nothing has to say that it changed.
- Units are where they are, not on the middle of a tile, and shots are on it too, as
  white points: those that the player sees in the view as well.
- What may be seen is asked of the game's own code (`show_on_tile`). A tile that isn't
  seen shows nothing.

No thread is needed: it takes 0.3 ms a frame at 1280x960 and 0.5 ms at 3840x2160 in a
saved battle with some 700 marks (`MOON_PACE` says how long), and 7 ms once, when a
level starts. It's drawn while the ticks wait, reads the game's arrays and writes none.

The original's is still kept behind it, as saves have what it shows.
`MOON_ORIGINAL_MINIMAP=1` shows it, and `MOON_ORIGINAL_PIXELS=1` does too. The replay's
games that are played by the mouse need it: they click where it is, and the
windows' places are compared (`tools/port_replay.py` sets it for them).

### The research tree

The original's tree has one large square for each research, in the size of the screen of its
time: about ten in sight, and no more on a large screen. The port has its own window for
it (`port/runtime/researchcards.cpp`); the list of the research centre is the original's:

- Each research is a card with its picture and its name. A tree goes to the right, with lines
  from a card to those that need it. Trees stand beside one another where there's room, under the
  names of the four kinds, with a wider gap between two trees than inside one.
- The window is as large as the trees need. The cards' texts are as large as they can be with
  everything in what the panels leave free, up to the size of the other windows' texts. If the
  smallest size doesn't fit there, it takes the whole screen, and if that isn't enough either,
  it's scrolled by whole rows and columns: with the buttons, the wheel, the
  arrow keys, Page Up and Down, Home and End, or by dragging with the right button.
- A card shows whether its research is done, available, being researched (with how far it
  is), waiting (with its number in the queue), paused or locked. What that looks like is under the
  cards. The card under the pointer is lit, with all that it needs and what follows it.
- The frames, colours, buttons and sounds are the interface theme's own. One theme has no frame
  for these cards, and gets an outline.
- What a click does is what it did: the same commands go out, by the same functions, so
  recorded and network games don't differ.

`MOON_ORIGINAL_RESEARCH=1` shows the original's, and `MOON_ORIGINAL_PIXELS=1` does too. The
replay's games that are played by the mouse need it, as with the minimap.

### Vulkan

The port draws with its own renderer, `port/render/`. It has Glide's place among the
original's three: the three functions of Glide's that the game calls are ours. It needs a
driver with Vulkan 1.3. Without one the game says what's missing in a message and ends
(`tell_no_vulkan`). A card is taken before Mesa's Vulkan in software (lavapipe), which draws
too where there's nothing else, slowly. The choice between this and OpenGL, `--renderer` and
the setting `Renderer`, went in December 2026; a settings file that still has it loads as any.

| Part | What |
| --- | --- |
| `renderer.cpp` | the game's table of functions (docs/RENDERER.md): triangles gathered, textures, states. Nothing of Vulkan |
| `options.cpp` | what a player may choose about the picture, in `moon2510.ini` and by name |
| `device.h` | all that it needs of a graphics card, and all that WebGPU would have to fill in |
| `vulkan/` | that by Vulkan, whose library is looked for as the program runs |
| `without/` | that where Vulkan's headers can't be had: it says so, and such a program only plays the tests that draw nothing |
| `models.cpp` | the models that the card puts on the screen itself (docs/RENDERER.md, "The models on the card") |
| `underground.cpp` | the vehicles in the tunnels, seen from the surface ("Units underground") |
| `water.cpp`, `waves.cpp` | the water with waves and soft shores, and the picture of the waves ("Better water") |
| `times.cpp` | where a frame's time goes |
| `shaders/` | in GLSL, and `shaders.h`, which `tools/shaders.py` makes of them |

- What isn't drawing is the original's own code: the transforms, their light and
  what's under the mouse in `src/meshproject.cpp`, the ground in `src/grounddraw.cpp`, whose
  corners go to the renderer one by one (`moon_take_corner`). Its functions were the original's
  OpenGL renderer's (`project_node_near_lights`, `draw_cells_in_sight` and ten more): their
  addresses in `config/names-functions.tsv` are.
- Triangles are drawn in the game's order. Those that come one after the other
  with the same texture and state are one draw; none is moved to join others.
- All is drawn on a picture of the game's size, which is then laid on the
  window. So the window's size, or that it's hidden, changes nothing for the
  game, and what it reads back is always there.
- Vulkan's headers aren't in the repository: `tools/vulkan_headers.py` fetches
  them once, checked, as `tools/port.py` builds. Changing a shader takes `glslc`
  or `glslangValidator`; building doesn't. `tools/shaders.py check` says whether
  `shaders.h` is up to date.

What the original doesn't have is off until it's asked for, and kept then:

| Option | What |
| --- | --- |
| `--anti-aliasing 2`, `4`, `8`, `off` | smooth edges: so many samples a pixel (`AntiAliasing`) |
| `--texture-filtering 16`, `2`, `4`, `8`, `standard` | anisotropic: ground and walls seen at a slant are sharper (`TextureFiltering`) |
| `--own-pictures on`, `off` | the redrawn pictures that come with the port, and the player's own, in place of the game's (below); on at first (`NoOwnPictures`) |
| `--texture-detail full`, `standard` | each texture is uploaded in its full detail, whatever the game asks for by the distance (`TextureDetail`) |
| `--show-underground on`, `off` | the vehicles in the tunnels are seen from the surface (below); on at first (`NoUnderground`) |
| `--better-water on`, `off` | water with waves, soft shores and the sky in it, in place of the original's pictures (below); on at first (`NoBetterWater`) |

- With several samples a pixel, rectangles are put on whole pixels
  (`put_on_borders`): they're the interface's, whose edges are on the middle of
  a pixel, and would be half there. So the interface stays as it
  is without. Trees, fences and the like have no hard holes, their textures are
  blended, so nothing else is needed for them (no alpha to coverage).
- A card that has fewer samples, or no room for them, takes what it can, and
  the log says so.

### Units underground

The original draws the surface or the tunnels, whichever the camera is in, and nothing of the
other. With the camera on the surface the port also shows the vehicles in the tunnels, as flat
shapes with a line round them, in their player's colour on the map (`port/render/underground.cpp`).
"Show underground units from the surface" on the Video page turns it off.

- **Whom**: those that `is_seen_by` gives to the player. The game asks the same to draw them when
  the camera is in the tunnels (`gather_objects`), so whoever isn't drawn there isn't shown here, and
  nobody learns more than by changing the view. The console's cheat that draws
  what isn't seen isn't followed.
- **Where**: at their place on the map, on the ground or the water above them. The tunnels' floor is
  at one height everywhere, so at its own height a unit would seem to be under another tile.
- **What covers them**: all that stands on the ground. They're drawn after the ground and before the objects.
  Water comes later still and lies over them, so there they're fainter.
- **The pointer doesn't find them**: a click on one is a click on the ground.
- Only what's below the ground. What's behind buildings and hills stays hidden.
- Not in the editor, nor with `MOON_ORIGINAL_PIXELS=1`.

How it's drawn is in docs/RENDERER.md ("Shapes of models"). `tools/underground_check.py`
(`make underground-check`) shows that nobody is given away: in a battle with units of both sides
below, seen and not, also as allies, and in a network game of two, where the setting may differ between the
players and the worlds stay the same. It also has the pointer over a shape, where nothing is found. Who sees whom it takes from what the ticks keep in each unit
(`port/harness/underground.cpp`).

### Better water

The original draws water as pictures of 64x64 pixels, of which there are four, five a second, and the
shores as pictures too, with a hard edge. The port has a shader for it (`port/render/water.cpp`,
`shaders/water.frag`). "Better water" on the Video page turns it off, and then it's the
original's to the pixel.

- **Where water is, and when it's drawn** stays the original's (`draw_water` in `src/terrain.cpp`),
  which only gives each corner's height, depth and light to the port. What's under water,
  what floats on it and the grid of the tiles are drawn as before. Lava stays as it is.
- **The shore** is where the ground comes out of the water, not where a tile ends: the water covers less
  the shallower it is, down to nothing, and never more than the original's does. A thin line of foam
  is at its edge.
- **The colour** is that of the game's picture, lighter and greener where it's shallow, darker and bluer where
  it's deep. The light on it is the game's: the hour, the lamps, the fog of war, `Graph.WaterColor`.
- **The waves** are one picture, worked out as the first water is drawn (`waves.cpp`), nothing of the game's. It lies over the
  map three times, in three sizes, and each moves its own way.
- **They go by the world's ticks**, between two of them too, so they stand still in a pause and are faster in a
  faster game. After 4096 ticks all of them are where they were. Nothing of it is read by the
  game, nor are the game's random numbers used.
- **What's seen in it**: the sky's colour, by the light of the hour, the more the flatter one looks; small
  glints of the sun, the moon and lamps. Buildings and units aren't mirrored: that would take
  drawing them once more, upside down, into a picture of its own.
- With `MOON_ORIGINAL_PIXELS=1` it's off.

A screen full of water at 3456x1440 takes 0.04 ms of an RTX 5090 (the original's 0.02), 0.6 ms of a Radeon RX 7700S
(0.2) and 1.6 ms of a Radeon 780M (0.6). The processor has less to do than before: it's one draw instead of one
for each cell with another picture.

`--scene water` of `tools/port_replay.py` has pictures of it (docs/REPLAY.md).

### The port's own models

`art/models/` has buildings made anew (art/README.md, "The models"). They're shown in place of the game's by
themselves; `--own-pictures off` brings the original's back, together with the pictures, from the next start on.

- The game's mesh is read as ever, then the port's of the same name (`own_model`, src/meshes.cpp), which takes its place only
  if all that the simulation reads is the same: the whole header (where guns, gates and exits are, footprint, heights, extent,
  lamps, how long each animation lasts) and each node's barrel. Nodes, their kinds and how many keys each has must be the original's, too, and
  every texture there. Else the original's is shown, and `moon2510.log` says why.
- So nothing that's played can differ: a game can be saved with them and loaded without, or the other way round, and those who
  play together needn't both have them. They're no mod, and in none of the sums that are compared.
- A mod's mesh of that name, or one in `CustomWDFiles`, comes first (`moon_model_file`, port/runtime/models.cpp).
- `tools/models.py make`, which `tools/port.py link` does as well, makes `share/moon2510/models` from `art/models/`: the pictures with no side
  over 1024 (`MOST`), while the repository keeps them in full size, and for each texture that the game hasn't got a small
  `.tex`, an eighth of the picture. That one is drawn until the picture has been unpacked. Only what has changed is made again, and the same pixels come
  out each time (the files' bytes are up to the zlib that's there). The AppImage and the zip for Windows have that directory.
- `tools/port_replay.py --shipped` plays the recorded games with the port's pictures and models, `tools/netplay.py --shipped 1` a network game in which
  one has them and the other hasn't.

### Pictures of the player's own

A PNG file in the directory `Pictures` of the player's directory takes the
place of one image of a texture, as large as it likes. Its name is the
texture's path without its ending, and the image's number:

    Pictures/Interface/dial32UCSs_009.png      for Interface\dial32UCSs.tex, its image 9

A texture of one image does without the number too. Case is ignored. The same
can be in a directory further down (`Pictures/Anything/Interface/...`), so that
collections lie side by side: what's in none comes first, then the first of
them by name. Links to directories aren't followed. `tools/tex.py info` says
which images a texture has.

The pictures that come with the port (`art/pictures/`, art/README.md) are found
the same way, after the player's: in `share/moon2510/pictures` beside the program's
directory, where a build has a link to them and the AppImage a copy. The harness's programs
don't look there: what they compare is the original's.

What the game lays side by side needn't be the same again every 64 pixels:
`dial64UCSs_003_32x4.png` is one picture for 32 of the image across and 4 down.
A part that's as wide as its image runs on over all the 32, one that's as high over
all the 4, wherever the game repeats it: grounds, frames' sides, bars, long
buttons. Across, which of them comes first goes by the place on the screen, so that
it stays put and windows beside each other don't begin alike; down, they begin
at the window's top, so a ground can have an upper edge. Parts smaller than
the image are taken from the first one, at the upper left. The picture's left
and right edges should join, and its upper and lower ones.

- Those of the world's textures (`Textures\`) are unpacked by threads beside the game, and the
  original's is drawn until one is there. The interface's are waited for, and all are in the test program.
- Only what the renderer uploads is another (`port/render/larger.cpp`). The
  game's image keeps its size, pixels and texture coordinates, so nothing that's
  played can differ, and the file needn't be the same for all in a network game.
- The picture must have the original's proportions: a sheet of 2 by 2 cursors
  is one of 2 by 2, only larger. A power of two times the original's size is
  best: it's then halved down to that size without mixing what is beside each other in
  the sheet (`make_levels`), as interface pictures are drawn smaller than they are.
- Transparent pixels take the colour of their neighbours, so edges have no
  fringe whatever a painting program left there. A picture can be transparent where
  the original's is opaque.
- It's always drawn smooth, and in its full detail.
- A button that's longer than its look has its arrow again and again in the
  original, as the middle is repeated. With a picture of the player's it's there
  once, in the middle (`put_one_arrow`, src/windowframe.cpp).
- What can't be used is said once in `moon2510.log` with the reason (another
  shape, interlaced, damaged, over 8192 pixels), and the original's is drawn. So
  it is where the game has drawn on an image since it was read.

`port/platform/png.cpp` reads the files; its tests are in `make platform-check`.
`tools/pictures.py check DIR` looks a whole pack through before it's played with (art/README.md,
"Checking a pack").
`tools/port_replay.py --own-pictures DIR` plays with such a directory.

For tests: `MOON_VULKAN_CHECK=1` has the validation layers look on, with their
check of what's done at the same time; each thing they say is a line of the
log, `vulkan check: ...`. `MOON_LOSE_DEVICE=N` loses the card with the Nth frame
(`tools/port_replay.py` says that it was lost, and fails),
`MOON_VULKAN_MEMORY=N` leaves N MB for textures, and
`MOON_VULKAN_LIBRARY=FILE` looks for another library. In Wine it's `MOON_VULKAN_CHECK=2`, with
`VK_INSTANCE_LAYERS` naming the layers of the system under it, as Wine's Vulkan lists none
(`tools/windows.py`, `CHECKED`).

`make render-check` tries the drawing without the game (`port/render/tests/`): triangles,
textures and a model made up there go through `device.h`, and pixels of the picture read back, and of
the window, are looked at: the smaller levels, blending, fog, depth, several samples, another size, the
stop and a second start. It draws on the graphics card, in a gamescope, or in software by Mesa's
Vulkan, in an Xvfb (`ON=card`, `ON=software`; CI does the second), and fails on whatever the validation
layers say, where they're installed. It does all that once more without them, as players have it: a driver
may give a new buffer the name of one that's gone, which the layers never do. `renderer.cpp` isn't in it, as it takes the game's own code:
`tools/port_replay.py --card` tries that.

`MOON_FRAME_TIMES=5` says every five seconds where a frame's time went, on the processor and on
the card, with the triangles and draws of each part (`port/render/times.h`).

`tools/port_replay.py --card` has its games drawn, always with
those layers, and fails on whatever they say: in a gamescope without a screen, on
the graphics card. `--pictures DIR --scene NAME,...` makes
the pictures of `tools/frames.py`'s scenes, and `tools/frames.py pictures A B`
says what differs between two such directories.

Against the renderer by OpenGL on the same card (NVIDIA, 1024x768, all ten scenes, 150
pictures, 25 December 2026): the traces are the same, the validation layers say
nothing, and 0.007 to 0.017 % of a scene's pixels differ, by 1 of 255 (2 in some of
the effects', and one pixel of all by 40). So little is the last bit of the
drivers' own arithmetic with floats. It takes two things to come so near: a
corner's place is rounded after its multiplication and after its addition, as
OpenGL's matrix does it, not once for both; and the picture's first row is
the lowest, as in OpenGL's windows, which decides between two rows when an
edge is on the middle of one. Against Mesa's
OpenGL, which computes in software, a fifth to a third of the skirmish's pixels
differ, nearly all by 1: compare on the same card.

After a lost card, or when there's no room for all textures, the ground can be
a little less sharp than before: the game uploads a texture from the level of
detail on that it asks for just then, and had kept a finer one.

In a player's saved battle at 1920x1200 the thread that draws works 2.3 ms
a frame; with OpenGL it was 4.2 ms.

## The order

1. `make` the CMake build where there's a CMake. The program is built in CI by
   `tools/port.py` ("Built on GitHub").
2. The generators: data definitions with their aliases and the loader's list,
   then vtables with the type check. *Done.*
3. The unwritten functions that no seam replaces.
4. `port/runtime`: the C runtime's part, files, clock, threads. First run:
   without window or sound, loading the archives and the
   parameters. *Done.*
5. The scripts' runtime. First test: a level loaded and ticked, its hashes
   against the original's replays. *Done* for the skirmish ("The replay").
6. The window, the input and the original's OpenGL backend. First pictures,
   against the original's frames. *Done*; that backend has gone since.
7. 64 bits: the saves' blocks, the numbers. The same replays.
8. Sound, films, the Vulkan renderer ("Vulkan"), settings, packages.

## For a quiet moment

Edits too wide to make while many work on `src/`:

- the `extern` globals declared in several `.cpp` files, each into one
  header, so the generators read one declaration;
- the arrays without a length that aren't texts (19).

New code can help now: no address in an `int`, no `&last + 1` for the
arguments, `DWORD` and `LONG` for `long`, `typename` where a template needs
it, no loop variable used after its loop. `tools/port.py compile` tells.

## For the owner to decide

1. **How the scripts run.** (a) A compiler on the player's machine turns
   `eco-c`'s output into a library at first run; (b) the port reads the
   scripts' 25 instructions and interprets them; (c) the C is generated and
   built into the packages, which would distribute the game's scripts.
   Recommended: (b) for what's shipped, sharing `eco_c.py`'s decoding and
   tested against (a), which developers use. (c) breaks "nothing of the game".
2. **How long the 32-bit build lives.** *Decided*: gone in December 2026, as 64
   bits pass the replays.
3. **The numbers on x86-64.** gcc's x87 for the ticks, which rules out clang
   and arm64, or `double` intermediates from the start, which is slow work.
   Recommended: the first until the replays pass, then the second.
4. **Whether old saves must load.** Recommended: yes, both ways, as above.
5. **Which executable the data comes from.** Recommended: only the one in
   `lostsouls.sha1`; another version is refused with a message that says so.

## The tools

```
make port-check      # every file of src/ compiled, against port/blocked.tsv (CXX=g++)
make port-play       # the native game built and started ("Playing it")
make appimage        # the port as one file for others ("The AppImage")
make windows-zip     # the port for Windows as a zip for others ("The zip for Windows")
make windows-check   # that zip and the tests for Windows in Wine, without the game ("Tried on Windows")
make release-check   # both files built without the game, then compared with it ("Built on GitHub")
make port-replay     # the replay's games by the native build, against the original's traces
make address-check   # the handles for addresses in 32-bit words, without the game (CXX=g++)
make maths-check     # whether another C library's sines could change a game, without the game ("Numbers")
make port            # the program
make port-width      # where src/ counts on addresses of 4 bytes (KIND=cut,abi)
make port-facts-check  # config/port-*.tsv against the executable; port-facts writes them
make port-missing    # what's missing to link, by kind; needs orig-lostsouls/ and make map
make platform-check  # the platform layer's tests, headless and SDL3's side, without the game (CXX=g++)
make render-check    # the drawing by Vulkan, without the game: on the card, or ON=software (CXX=g++)
cmake -S port -B build/port && cmake --build build/port      # untested so far
```
