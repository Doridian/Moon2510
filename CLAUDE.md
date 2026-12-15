# Earth 2150 decompilation

A decompilation of Earth 2150: Escape from the Blue Planet (Windows, 2000,
MSVC 6 C++, i386), aimed at a native port, **Moon2510**, for Linux and
Windows, x86-64 first. The port's own names (executable, window,
packages, docs/PORT.md once it exists) say Moon2510, introduced as a port
of Earth 2150. The game, its files and the decompilation keep Earth 2150's
name (`e2150` in file names).

The siblings in `..` (FutureTankSR, DozerEncore, Fuse64, ...) have the
same goals and rules, and their tools and port code (SDL host, packaging,
netplay) are the first place to look before writing something new, with
an entry in NOTICES.md when something is adapted. They are console games
with byte-matching builds. This is a PC game, so the method is per-function
matching with VC6 and a hook DLL that keeps the game playable at every
step (docs/ROADMAP.md).

docs/ROADMAP.md has the phases. Phase 0 is done: the install imports and
checks, and the repository is guarded.

## Nothing of the game

The repository is public. Only our own work goes in it.

- The player's files live in `orig/` (`make import`, from Steam app
  253880 or any directory), checked against `e2150.sha1`. Never copy them,
  or anything extracted or converted from them, anywhere else in the tree.
- Derived output goes in ignored directories: `dump/` (extracted
  archives), `ghidra/` (the analysis database), `build/`, `scratch/`.
- No disassembly, decompiler output pasted wholesale, extracted assets,
  text from the game or its readme, or Microsoft/Intel/3dfx binaries
  (VC6, the CRT's objects, `ijl10.dll`, Glide) in the repository.
  Our written C++, our names and types, and our docs are what go in.
- `tools/guard.py` (the pre-commit hook from `make setup`, and CI) refuses
  the game's files by sha1, its kinds of file, the derived directories and
  anything over 512 KB. It's a backstop, not permission: think before
  `git add`, and never use `--no-verify` or `git add -f` on ignored paths.

## Build

```
make setup      # once: the pre-commit hook
make import     # orig/ from the Steam install, sha1-checked
make check      # orig/ still matches
make selftest   # the checks CI runs
```

Run long or heavy commands (Wine, Ghidra headless, builds) under
`nice -n 10`, headless.

Drafts worth keeping go in `scratch/<topic>/` of the main checkout, by
absolute path even from a worktree. It's ignored by git and survives
reboots. `/tmp` is a tmpfs here, and worktrees are deleted once merged.

## Rules

- **Per function, the original is the arbiter.** A decompiled function
  matches the original's code when compiled by VC6, or is marked as an
  equivalent non-match with its reason. Either way it gets played through
  the hook DLL and the replay harness before it counts (phase 2 on).
- **Don't guess names.** Real names only from evidence: the game's debug
  and script strings, the libraries' known code, the Win32/DirectX APIs.
  The evidence goes beside the name in `config/`. Everything else keeps
  its address name.
- **Everything typed, every field a field.** Classes with real fields
  and virtual functions, no byte offsets or `void *` placeholders. Each
  type defined once.
- **Port-safe from the start.** No addresses in the C++. On-disk and
  in-save layouts are read through explicit fixed-width readers, never by
  copying bytes into structs that hold pointers (64-bit). Port-only code
  is `#ifdef PORT`.
- **Multiplayer: the game's side only.** DirectPlay and Winsock aren't
  decompiled or ported. They're cut at an interface of ours, for a modern
  connector (docs/ROADMAP.md, "Multiplayer").
- **Work goes directly on `main`** (GitHub, `Doridian/Moon2510`) while the
  project is young, like the siblings. Agents work in worktree branches,
  merged once their checks pass.

## Pointers

- docs/LAYOUT.md: the install, the archives, the executable (sections,
  compiler, imports, renderers, scripts).
- docs/ROADMAP.md: phases 0-8, multiplayer.
