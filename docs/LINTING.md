# The linters

`make lint` runs them all, and CI does for every pull request. They look for
faults, not for taste: nothing here has an opinion on where a brace goes.

| part | what | over | its settings |
|---|---|---|---|
| `tidy` | clang-tidy, with clang's analyzer and warnings | `src/`, `hook/`, `port/` | `.clang-tidy`, `port/.clang-tidy`, the warnings in `tools/lint.py` |
| `gcc` | g++'s warnings, optimised: it sees what's used unset, and arrays left | the same | `tools/lint.py` |
| `python` | ruff | `tools/` | `pyproject.toml` |
| `go` | go vet, staticcheck | `port/net/hub` | |
| `shell` | shellcheck | every `.sh`, the commit hook | |

`make typecheck` (ty) stays a check of its own.

`PART="python shell"` runs only these. clang-tidy, ruff and shellcheck come
pinned from `uv.lock` into `.env/` (`make setup`), staticcheck by its version in
`tools/lint.py`; g++ and Go are the machine's. The port's libraries have to be
there (docs/PORT.md), but nothing of the game.

## New findings fail

`config/lint-baseline.tsv` counts what was there when the linters came: how many
findings of a check a file has. More than that fails. `make lint ALL=1` lists the
known ones too.

- **Mend it**, if it's a fault.
- **If the code is right**, say so where it is, with the check's name and the
  reason: `// NOLINT(bugprone-integer-division): whole pixels`, `# noqa: BLE001`
  and a word why. In `src/`, first see what the original does: a fault of the
  original's in the simulation stays, as replays rest on it, and the port's own way
  is `#ifdef PORT`.
- **After mending old ones**, `make lint-baseline` writes the smaller numbers. It
  never makes them larger. g++'s are only lowered for files that differ from main:
  CI's g++ is older than many a machine's and has findings that a newer one doesn't,
  and a baseline without them fails there. Don't take rows out by hand. In a pull request, CI compares the sums for
  each check with main's: more in all is refused.
- **Renaming is no finding.** What the baseline has for a file that's gone goes to files
  it doesn't know, and `make lint-baseline` writes the new names. Names within the code
  aren't in it. Code that moves into a file that was there before takes its findings
  along with `tools/lint.py baseline --grow`.
- A g++ or C library newer than CI's may warn of other things. If main itself has new
  findings on your machine, that's it: `tools/lint.py baseline --most` keeps the
  larger number of both. When findings move because files were renamed or cut up all
  over, write it with `--most` too, and take out only what was mended.

## How long it takes

What clang-tidy and g++ said of a file is kept with the objects
(`~/.cache/moon2510`, tools/objcache.py) as long as nothing it's made of changes, for
every worktree of the machine, so a run takes seconds but for the files that a branch
changes, itself or by a header. Those wait for a turn (docs/HOOK.md, "One queue"). With
nothing kept it takes minutes of eight processors: clang's analyzer has most of it. `QUICK=1`, which CI uses, runs
the analyzer over `port/`, `hook/` and those of `src/`'s files that differ from
main; everything else runs over everything.

CI keeps what it found on main, so that a pull request only has those files looked at
again that it changes, itself or by a header. If that's more than 60 of them (a header
that everybody takes, or nothing kept yet), six jobs share them first
(`tools/lint.py wide`, `share K/6`), and the job `lint` puts together what they
found. The check itself is always the whole one.

## What isn't looked at

- `src/` is written to compile to the original's code. What it does everywhere for
  that is left out in `.clang-tidy`: signs mixed in bit operations, numbers cut to
  16 bits, `memset` over objects, pointers taken to be there that the original
  takes to be there too.
- The files in `port/blocked.tsv`, which the port isn't built from; `hook/`'s own for
  Windows; the C++ and C in `tools/`.
- Formatting. There's no `clang-format`: a first run over `src/` would touch nearly
  every line, and many open branches with it.
