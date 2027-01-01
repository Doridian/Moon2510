# Rust port handoff

Updated 31 December 2026 for [`rust-port` at `77b7c518`](https://github.com/Doridian/Moon2510/tree/77b7c518/rust).
The last reviewed C++ revision on `main` is `22fd7c3b`.

**Start with the installed Windows UI and a real cross-platform LAN match.**
Keep improving the skirmish client and shared simulation while hardware is
unavailable. **Leave the remaining campaign work until the end.**

The working estimate is **82–84% overall, including campaigns, and about
75% for UI equivalence**. These are judgments about remaining effort.
The 3D client is playable, but the renderer and UI still need visual review.
Hold the next player-facing demo until the UI is ready.

## What must stay true

- Determinism and cross-platform play come first. With the same build,
  opening and orders, Rust peers must agree on every tick, recording and
  save. Find the first divergent tick and add a regression test before
  changing an expected result.
- Keep simulation decisions independent of frame rate, floating-point
  rendering, wall clocks, local models, audio, camera and UI settings.
  Preserve strict Clippy and keep validation at file and network boundaries.
- Use C++ as a behavioral reference. Intentional departures are welcome.
  Rust peers play each other. C++ save and wire compatibility are out of scope.
- Current versions are rules **155**, world snapshot **155**, save **3**
  and TCP **11**. Review the affected versions when changing a contract.
  Local profiles read versions 1–4 and write v4. Older clients cannot read v4.

## Remaining work in priority order

### 1. Verify multiplayer on separate machines

The [CI run for this checkpoint](https://github.com/Doridian/Moon2510/actions/runs/53038342356)
passed all three native jobs, graphics, Windows live loopback and the
artifact comparison at rules 154. Repeat it after every rules change.

- [ ] Use native Windows MSVC and a Mac or Linux machine on a LAN. Start
  with two humans and two host-controlled bots. Fetch the host settings,
  try a seat conflict, refresh, join and issue distinct orders on both sides.
- [ ] Interrupt a turn. From a Home match, export with **F7**, reopen with
  **R** and use **H** on both machines when offered. Check the new endpoint,
  player slots and bots. Confirm on the host first. Repeat with each peer
  one turn behind. Only the player who lost a turn should see a warning.
- [ ] Play with real latency and give orders while a turn is pending. Cut
  one guest's network in the lobby and see that its seat opens again.
  The [rules 154 notes](PROGRESS.md#bug-hunt-at-rules-154) list what these
  fixes have not been tried on, and the bugs still open.
- [ ] Reissue a rolled-back credit gift and verify exactly one debit.
  Compare confirmed saves and tick traces with an uninterrupted control.
  Record the builds, map, seed, slots, agreed tick and outcome.

Use the [connection guide](README.md#play-between-machines) and
[loopback scenarios](src/display/browser/setup/fetch_tests.rs). The
[recovery code](src/peer/recovery.rs) permits at most one turn of rollback.
Equal-tick disagreements must stop the match.

### 2. Finish the skirmish client

- [ ] **Windows input and layout.** Run both hidden checks below, then
  test real pointer targets, DPI changes, focus and F11 with Save As,
  Options and leave confirmation open. Check all three installed skins.
  Preserve selection, pending orders and pause state across dialogs.
- [ ] **Menus and HUD.** Work through the unchecked items in [UI.md](UI.md).
  Compare setup and waiting-room transitions, command buttons, mixed
  production queues and refunds, save and replay browsing, display options
  and final standings. Keep hidden information private during replay review.
- [ ] **Panel against C++.** [An installed test](src/display/interface/tests.rs)
  draws a queued vehicle and a group with all three schemes, and an LC
  factory that also offers couriers. Set `MOON_MENU_OUTPUT` to a directory
  to save its pictures, then compare them with the C++ client.
- [ ] **Renderer and audio.** Compare the same map, camera and selection in
  both clients. Start on Aegean Sea with four players, seed 12 and yaw 330.
  Inspect camera movement, lighting, water, effects, clipping, fog and
  picking on both layers. Check replacement model fallback, damage variants,
  asset precedence and missing sound controls. Verify identical tick traces
  with graphics and sound disabled.

Start in [browser](src/display/browser/), [HUD](src/display/interface/),
[scene](src/display/scene/), [wgpu](src/display/gpu/) and
[models](src/display/models/). The [client guide](README.md) lists controls.

### 3. Close shared gameplay gaps

- [ ] Mixed weapon mounts. In the installed missions 192 of 1,766 placed
  vehicles carry ground guns that stay silent. All but the 30 on map 522
  are in campaign missions, so do this with the campaigns. Most
  pair a heavy and a light beam, or a cannon and a rocket launcher. Each
  mount needs its own reload, magazine and check in the save. Start with
  two guns, save after the first shot and compare both after restoring.
- [ ] Check terrain-dependent movement, aircraft altitude and range,
  landing conflicts, supply and production choices. Cover fog and save
  boundaries. Document intentional differences and their test cases.
- [ ] Expand bot behavior and check malformed data as more formats and
  designs become usable. Track open choices in the
  [combat and movement comparison](DRIFT.md#combat-movement-and-data).

Use [world](src/world/), [skirmish](src/skirmish.rs),
[session](src/session.rs), [peer](src/peer.rs) and [replay](src/replay.rs).
Keep these changes separate from visual work so failures are easy to isolate.

### 4. Finish campaigns last

All 30 numbered missions and six tutorials have a playable objective path.
Some use simplified mechanics. Keep their regression tests running now.
For the final pass, work through [campaign drift](DRIFT.md#campaign-behavior)
and [deployment](src/deployment/) one mission at a time.

- [ ] Finish factory choices, home-base logistics, credit shipments,
  research persistence and unit transfers across mission boundaries.
- [ ] Generalize campaign flight and supply. Verify mission-specific
  triggers, reinforcements, victory, defeat and recovery against installed
  scripts. Record which scenarios were played through to completion.
- [ ] Revisit campaign screens and separately scope editor, video and mod
  management after skirmish UI work.

## Run and verify

Start at the repository root on stable Rust. Check for concurrent work
before editing. The shared checkout had separate model, art and packaging
edits at handoff. Stage only your own changes.

```sh
git status -sb
python3 tools/check_rust_eco.py
cd rust
cargo fmt --all --check
cargo clippy --locked --all-targets --all-features -- -D warnings
cargo test --locked --no-default-features
cargo test --locked --features sound --bin moon2510
```

For a fast two-client check without installed assets, run
`cargo test --locked --features graphics --bin moon2510 arena_network_first_turn`.
Peer tests require loopback access. For the installed checks, set `WD`
to the local `WDFiles` directory. Run from `rust/` with a desktop and GPU
or software Vulkan. Linux hidden checks need X11, Xwayland or Xvfb.

```sh
cargo run --locked --release --features sound -- menu --check "$WD"
cargo run --locked --release --features sound -- menu --check-network "$WD"
```

See [extended checks](PROGRESS.md#before-pushing-a-checkpoint) and
[native CI](../.github/workflows/rust.yml) for installed fixtures and
cross-platform artifacts. Keep installed assets and derived files local.

## Leave the next checkpoint usable

1. From the repository root, run `git fetch origin main` and
   `git log --first-parent --oneline 22fd7c3b..FETCH_HEAD`. On later
   passes use the reviewed revision at the top of [DRIFT.md](DRIFT.md).
2. Record each behavior change, its C++ reference, whether it is intentional
   or open, and how to reproduce it. Aggregate confirmed C++ bugs in
   [issue #266](https://github.com/Doridian/Moon2510/issues/266).
3. Update [PROGRESS.md](PROGRESS.md#current-work) with what passed, what
   remains unverified and the next concrete task. Update [UI.md](UI.md)
   for UI checks and this file when priorities change.
4. After staging, run `git diff --cached --check` and `python3 tools/guard.py`
   from the repository root. Push tested checkpoints to `rust-port`.
