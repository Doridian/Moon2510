# Rust port handoff

Work on [`rust-port`](https://github.com/Doridian/Moon2510/tree/rust-port).
The C++ port remains playable on `main`. Check `git status -sb` before
editing. Other agents may be changing files in this worktree.
The [client guide](README.md) covers controls and command lines.
The [behavior drift log](DRIFT.md) tracks C++ changes, intentional
differences, open gaps and the scenarios that exercise them.

## Completion estimate, 31 December 2026

Estimated completion is **82–84%** for the full port and about **75%**
for UI equivalence. The overall estimate weighs shared systems,
campaign coverage and verification. A mission counts here once the Rust client can play its
objectives and check the result against the installed script. It may still
use simplified mechanics. Running a skirmish on its map does not count.

The installed client now has a perspective surface and depth-tested
3D models. Camera controls, lighting, effects and the interface still
differ visibly from C++. The estimate includes the remaining visual work.

| Area | Working | Open |
| --- | --- | --- |
| Multiplayer | Deterministic turns, recordings, saves, rollback, host changes, host-controlled bots, team vision and credit transfers. Rules 153 passed the [native Apple silicon, Linux and Windows comparison](https://github.com/Doridian/Moon2510/actions/runs/52893513534) at `9a60ca3d`. | A separate Windows machine over a LAN. Recheck the native matrix after every rules change. |
| Campaign | All 30 numbered missions, all six tutorials, home research, selectable factory designs on nine ED, nine UCS and six LC maps, credit shipments on eleven maps and two shared home carriers on seven ED maps. | Other factories, base logistics and general transfers. |
| Simulation | Fog, land, tunnels, ships, construction, combat and aircraft in generic placements and selected campaign missions. | General campaign flight, more weapon combinations, projectile timing and supply. |
| Client | Terminal and wgpu tactical view, map and team selection, network setup, in-game saves, control groups, built-in 3D skirmish models, local models and terrain and optional live combat sounds. | Complete menus, more production choices, rendering and audio. |

See [current work](#current-work) for the rules version and recent checks.
Run `campaigns "$WD"` to inspect the registered maps. Each main campaign
has ten numbered missions plus separate bases.

The [complete native run at `f536af50`](https://github.com/Doridian/Moon2510/actions/runs/53000292761)
passed on Windows MSVC, Linux and Apple silicon. Graphics, Windows
live loopback and the native comparison also passed. Changes after
that run are recorded below. The C++ baseline remains `22fd7c3b`.

## Earlier checkpoints

| Checkpoint | Result | Remaining limits |
| --- | --- | --- |
| `e9a6c5d1` | A live three-player skirmish moved from a Mac host to Linux at tick 40, then to the Windows GNU build under Wine at tick 80. All 135 ticks and final saves matched an uninterrupted run. | Planned checkpoint handoff only. Native Windows still needs a live match. |
| `3bfb0dfd` | The [native build matrix](../.github/workflows/rust.yml) passed on Windows MSVC and Linux. | Another push superseded this run while macOS was queued. Check Actions for the latest full comparison. |
| `56743d8c` | Land preserves the tile set ID or name. Archive tests check duplicate IDs, missing artwork and identical simulation grids across tile set changes. | Artwork comes from the local installation. |
| `20d9f681` | Added armor, hull HP, the first supported ground weapon, textured terrain and the ED goal 9 timer. Tested 149 mission/land pairs, 131 skirmish resumes and 3,392 placements in 99 deployments. A local ED run, replay and resume at tick 250 matched through tick 1,700. | This checkpoint gives the unarmed builder a generic weapon. The run verifies timing and persistence only. |
| `1ac43322` | The builder now builds power and production facilities. Added strict Clippy rules, controls and synthetic exercise coverage. | One plant, one factory, one armed design and one combat goal. |
| `cdad738c` | Added the clickable minimap and rejected inconsistent construction, production and cargo saves. Reran the full installed ED exercise, replay, six restarts and host handoff. | The minimap shows all units. Save checks cover known invariants and cannot prove an arbitrary snapshot was reachable. |
| `cde3ca21` | The [native comparison](https://github.com/Doridian/Moon2510/actions/runs/52276221263) passed on Linux, Windows MSVC and Apple silicon, including the factory save fault test. | Synthetic maps only. |
| `b8f6b4e7` | UCS mission 1 reaches timed victory and handles vehicle loss. | Surface route only. No tunnel diversion, cutscenes or reinforcements. |
| `41dcdd96` | Added fog, persistent exploration, scouting bots and ED goal 8. [The earlier UCS build](https://github.com/Doridian/Moon2510/actions/runs/52277427814) passed the native comparison. | Daytime radius model. Fog is opt-in. |
| `9262a187` | Group orders and reconnect with rollback to a common turn. [The fog comparison](https://github.com/Doridian/Moon2510/actions/runs/52278272498) passed on all three targets. | Manual reconnect. Reissue orders from a rolled-back turn. |

The [native recovery comparison](https://github.com/Doridian/Moon2510/actions/runs/52279259338)
and [interpreter build at 1c0a3794](https://github.com/Doridian/Moon2510/actions/runs/52281282117)
passed on Linux, native Windows MSVC and Apple silicon.

The [native comparison at 20d9f681](https://github.com/Doridian/Moon2510/actions/runs/52273651766)
passed on Linux, native Windows and Apple silicon. It covered the synthetic
battle and delivery. The [run at 1b878a62](https://github.com/Doridian/Moon2510/actions/runs/52274756593)
added construction. The local Apple silicon build at `cdad738c` replayed
all three native Windows MSVC and Linux recordings from that run and resumed
both tick 40 battle saves. The final saves matched byte for byte.

The [native matrix at 37a8f96e](https://github.com/Doridian/Moon2510/actions/runs/52299023430)
passed on all three platforms.

With the GitHub Mac runner queued, the local Apple silicon build matched
all 52 Windows MSVC and Linux files at [c5df650f](https://github.com/Doridian/Moon2510/actions/runs/52300442577)
and all 56 at [a4b5f31a](https://github.com/Doridian/Moon2510/actions/runs/52302093996).
Both runs passed the local recovery exercise using the three platforms' files.

## Current work

Rules 156, world snapshot 156, save format 3 and TCP protocol 12 are in use.
Use a matching build on every peer. Earlier saves and recordings are incompatible.

### Work order

Focus on cross-platform multiplayer, general skirmish systems and the
client. **Defer remaining campaign work until the end of the port.**
All 30 numbered objectives and six tutorials have a playable path.
Existing campaign regression checks can run with the suite. Leave
mission-specific polish, more factory choices, home-base logistics
and transfers for the final pass. Keep recording behavior differences
in [DRIFT.md](DRIFT.md) as shared mechanics change.

The latest estimate reflects improvements to skirmish controls, player
settings, replay review and multiplayer setup. It still includes the
deferred campaign work. The estimates are judgments about remaining
work, independent of the percentage of tests passing.

1. Compare the installed Windows UI against [the checklist](UI.md).
   Run both hidden menu checks first. Inspect physical pointer targets,
   especially the dock, mixed queues and scaled host and guest forms.
2. Test two native machines over a LAN. Use two humans and two bots,
   interrupt a turn, export on both sides with F7 and open R. Switch
   hosts with H on both machines and check who gets the rollback warning.
   Reissue the lost turn and compare saves against a control game.
3. Continue skirmish UI work on save and replay browsing, display
   options and results. Review the perspective renderer with the same
   map, camera and selection in each client. Keep visuals local and
   preserve the same simulation outputs with graphics disabled.

### Starting credits at rules 156

Installed builder matches can start with 5,000, 10,000, 20,000, 30,000,
50,000 or 100,000 credits. The [world](src/world/construction.rs) keeps the
choice in its save. The host's preview carries it in four more bytes, so
TCP moved to 12. 20,000 stays the default. In C++ the amount belongs to
the chosen game type, which Rust does not have.

### No default turn limit in a window at rules 155

Every skirmish started from the menu used to stop after 200 turns, which
is 50 seconds and less than it takes to build two vehicles. Builder games
and missions had longer limits that could still end them midway. Games in
a window now have no limit without [--turns](src/options.rs). Runs without
a window keep their defaults, so scripts and tests still end. A host in a
window advertises no limit to its guests.

### Builder games by default at rules 155

New profiles start skirmishes with builders. Most installed maps place a
single unarmed builder for each side, so the former default, placements,
was a draw at tick 0 on all but three of them. With builders two bots can
start on all 31 maps tried, and 26 matches ended with a winner by tick
57,000. Existing profiles keep their choice. B still switches in setup.

Five maps stall with two bots: Grimaldi, x_amsterdam, x_münchen, x_newyork
and x_sofia. Both sides run out of ore nearby and sell what they would
need to mine elsewhere. Keeping the refinery, moving the mine and selling
the factory for it was tried in four variants and ended no more matches.
A better plan has to reserve the price of a mine before the last vehicles.
A human opponent is not affected.

### Bots that ran out of money at rules 155

Full bot matches showed that two Basin sides could trade their last tanks,
run out of ore and wait forever with 120 credits each. A builder bot with
no armed unit, no income and too little for a vehicle now [sells](src/skirmish/resume.rs)
its spent mine, then the refinery and the base, if that pays for one. Of
twelve full matches three never ended before. With more seeds, 18 on Basin
and three with builders on Mare Nectaris all ended.

### Ion targets and long pauses at rules 155

Automatic fire from an [ion gun](src/world/electronics.rs) now skips
buildings, unarmed vehicles and anything already shut down. An advance
used to end at the first of them. Bots choose targets by the same rule.

A paused player no longer ends a network match after five minutes. Once
all have joined there is no read deadline and keepalive finds lost
machines. [Leaving](src/display/interface/leave.rs) breaks off a turn
that has not come after ten seconds. Tests cover both over loopback.
The first version closed the socket to wake the waiting thread. Windows
CI showed that this does not interrupt a blocked read there, so the wait
now [polls](src/peer.rs) and checks a flag instead.

An ED4 victory between two carrier landings can now be saved and loaded.
The [session](src/session.rs) accepts a missed landing only once the
mission is decided, as it did for the other landing pads.

### Bug hunt at rules 154

A review of the shared simulation, bots, networking, saves, interface and
renderer found the problems below. Except where noted, each fix has a test
that failed first. The first two changed the rules.

- An empty vehicle stopped on attack-move or patrol for a target it could
  not shoot. It now keeps [travelling](src/world/firing.rs).
- An idle guard asked to make room lost its beam but kept the prepaid
  firing time in its [reload](src/world/path/room.rs).
- [Fogged bots](src/skirmish.rs) stopped searching in builder games once
  everything was explored, and on any map with ground nobody could reach.
  The [patrol](src/skirmish/patrol.rs) also skipped two corners of maps
  with an even number of rows.
- Clicks and keys given while a network turn was being exchanged were
  lost. The client [holds them](src/display/held.rs) for the confirmed
  turn. The test covers the queue. The window's event loop has none, so
  try this with real latency.
- An accepted guest left the [lobby](src/peer.rs) after five minutes. It now
  waits for the last seat. TCP keepalive is on so a vanished machine frees
  its seat. Loopback cannot show that part. Test it by cutting a network.
- Diagonal hulls and barrels pointed up to 14 degrees off in perspective.
  [Headings](src/display/facing.rs) are now map angles.
- The selection page returned to 1 every turn. Ctrl or Command with S, B
  and other letters gave the plain order.
- `--save` and `--save-journal` are [checked before play](src/recovery_file.rs).
  At the end one failed output no longer prevents the others. The second
  part has no test.
- A lost sound device is replaced, and a covered menu repaints when it is
  shown again. Neither was tried on hardware.

The [native comparison at `77b7c518`](https://github.com/Doridian/Moon2510/actions/runs/53038342356)
passed on Windows MSVC, Linux and Apple silicon, with graphics and
Windows live loopback.

Still open from the same review:

- A crash during a profile save leaves `moon2510.profile.part`, which
  blocks later saves until it is deleted.
- `ucs_campaign_completes` fails before and after this change. The automatic
  player loses its command vehicle in UCS mission 2. For the campaign pass.

The hidden menu check and two installed tests were out of date and work
again. Installed tests that need recordings from other machines did not run.

### Network shortcuts at rules 153

The F1 overlay previously offered local bookmarks, speed changes and
Save As during live network play. It now explains quicksave, recovery
export and the difference between Home and direct reconnects. Opening
help still lets network turns progress.

### Fullscreen input at rules 153

The match window handles a fresh physical F11 press before Save As,
Options or leave confirmation can consume it. The resize goes through
the existing surface and pointer reset code. Verify this with a real
window on each native desktop. See [UI.md](UI.md).

### Replay frame checks after elimination at rules 153

The existing Arena check assumed every 3D frame contains at least
one model. A four-player match with fog exposed a valid exception.
The [frame test](src/display/watch_test.rs) now requires **zero**
models when the viewer has no visible units. It still checks every
world checksum and the final save. Empty frames cannot satisfy the
model and symbol coverage requirement.

The local graphical client matched a 150-tick three-player recording
and a 230-tick fogged two-team recording from an earlier rules 153
build. The 150-tick game also matched a restart from tick 60. CI now
records the team case on each platform and compares the checksum for
each tick and the final save. The graphical frames themselves may differ.
A local run using all three CI viewports found four empty frames for
each eliminated viewer (P0 and P2) and none for P1.

### Recessed command labels at rules 153

An offscreen Metal capture on Aegean Sea showed the Cancel One and
Show Rally labels crossing the frame rails. Text now has a nine-unit
horizontal inset. Hover and refund checks still use the full cell.
The [installed command test](src/display/interface/commands.rs) measures
the text vertices at three sizes in all three schemes. Eight focused
tests, strict Clippy and the offscreen dock test passed. The repeat
capture confirmed that both labels fit. The Apple silicon test used
the installed assets and a build from committed sources, excluding
the separate model work in the shared checkout.

### Native host change comparison at rules 153

[CI](../.github/workflows/rust.yml) runs the three graphical recovery
tests with the same output directory as the disconnect export. It checks
that tick 15 saves match for equal checkpoints, a new host one turn behind
and a guest one turn behind. The existing full directory comparison also
checks those saves across Windows MSVC, Linux and Apple silicon. This
exercise uses two clients on one machine per build. It cannot verify
physical connectivity between different computers. The 11 tests passed
locally with one and three test threads. Both produced identical files.
The remote comparison at `f536af50` predates these additional files.

### Recovery seat hints at rules 153

The network form can show the player named in an F7 export next to
the local tick. Reopening a file never silently changes host or guest
assignments. The [shared parser](src/display/quicksave.rs) checks the
tick and export suffix. Named saves still support custom labels. A
renamed recovery file with a custom label gives no hint. The latest
Mac checks passed 56 file, setup and save tests, 31 networking and
disconnect tests, three installed interface checks, formatting and
strict all-feature Clippy. The installed checks use local assets.

### Resume file details at rules 153

[Resume](src/display/browser/home/files.rs) shows each file's size
and age. All rows share one clock reading during drawing. Hovering a
long name temporarily expands it below the list without changing the
Open target. Only a visible file row changes the preview. Hovering
Previous or Next used to show a name from another page even before
clicking the button. Selection, warnings and decoding still use the checked file.
Nine file list tests cover paging, timestamps, opening a rotated file,
double clicks and long names at three scales. The combined local run
passed 76 interface and 31 network tests, including the installed
frame checks. Formatting and strict all-target Clippy also passed.

### Recovery with unequal checkpoints at rules 153

The graphical client reports a rollback on the affected machine. The
setup form shows how to use H immediately after an export. A successful
export previously hid this hint behind a status message.

The [recovery tests](src/display/browser/setup/fetch_tests.rs) swap
hosts with either P0 or P3 one turn behind. The two peers agree on
tick 5, replay a 100-credit gift and match the uninterrupted game
through tick 15 with one debit. Equal checkpoints produce no warning.
All 69 focused tests, the installed network controls check, formatting
and strict Clippy passed locally. These tests use loopback TCP.

### Two-peer host change at rules 153

H switches host and guest for an identified pair without changing
the controlled sides. It carries the known bot roster and focuses the
address for review. A third network seat, unknown bot assignments
or manual edits to the roster disable this shortcut. The lower-level
recovery protocol remains unchanged.

Extended the loopback check below. After rejoining P3 at tick 5, both
clients export again, switch hosts and reconnect to P0 at tick 10.
Both saves match an independent uninterrupted game through tick 15.
The test includes a human, an automatic guest and two host-run bots.

### Recovery in the same window at rules 153

After exporting with F7 from a stopped Home game, R opens recovery
setup. Enter remains a separate confirmation. The host keeps its bot
assignments. The guest discards the old seat list and keeps its player,
endpoint and control mode. Escape still returns to the original setup.

The new loopback test removes both exports before reopening setup.
P3 hosts again with two bots. P0 joins at tick 5 and both saves match
after the next turn. All 29 focused networking and disconnect tests,
14 configuration and recovery panel tests, the installed skin check
and strict Clippy passed. Check a physical disconnect and host switch
on separate machines before declaring LAN coverage complete.

### HUD profiles at rules 153

Home settings now remember compass visibility, order markers and
health bars in local profile format 4. Versions 1–3 still load with
the previous defaults. Older clients cannot read a newly saved v4
profile. Match options only change the running window. Profile data
does not enter network messages, saves or recordings.

Twenty focused tests and strict Clippy passed. Tests cover all 256
flag bytes in both v3 and v4. Two installed checks cover profile
hitboxes, replay controls and the compass drawing and picking area
at three window sizes with all three installed skins.

### Layer and view controls at rules 153

The installed bar now toggles tunnels and opens the Views tab. The
clock, Home, and the resource and speed controls keep their positions.
Checks cover pending tunnel entry, both layers, pause and resume,
spectators, and the checked and unchecked textures for EDsolid,
UCSsolid and LC.

### Refresh after losing a seat at rules 153

F and Refresh Seats request a new list from a failed guest lobby.
Escape expires the previous roster and returns to setup. A new
[loopback test](src/display/browser/setup/fetch_tests.rs) previews
P1 from three guests before joining. The host accepts one and rejects
two duplicate requests. Cancelling refresh leaves the list expired.
The other guest sees P2 and confirms separately. All three admitted
clients have identical opening saves. The focused network run passed
17 tests including IPv4, IPv6 and repeated joins.

### Graphical IPv6 at rules 153

The skirmish form accepts IPv4 and unscoped IPv6. The running host
offers its bound endpoint while guest seats are open. Clipboard and
manual entry share validation. Hexadecimal characters edit the address
while it has focus. Tab moves to Port and restores B and F shortcuts.
No changes to the network protocol or simulation.

The local IPv6 loopback case bound `[::1]`, pasted the actual invite,
fetched the four-seat lobby and joined P0 with a P3 host and two bots.
Opening and first-turn saves matched the independent simulation.
The same IPv4 scenario passed. The focused network and waiting-room
checks, installed interface check and strict Clippy passed. A real LAN
with separate Windows hardware still needs verification.

### Harvest markers at rules 153

The minimap and main view now share each loaded harvester's return
destination. A collector with one eligible factory points home while
loaded. Multiple factories leave the original source marked. Tests
check pending, confirmed, loaded and stopped states, including another
player's view and the other layer.

### Skirmish controls at rules 153

F1 then Tab shows vehicle filters, camera slots and transport controls.
Installed interfaces also show the three menu and panel cards. The
Views tab accepts the same shortcuts as the map. Wheel and pinch
events over the fallback HUD no longer zoom the board. All 34 focused
tests, the installed help and results check on EDsolid, UCSsolid and
LC, and strict Clippy passed. Replay has its own single page.

### Harvest routes at rules 153

R and Shift+R inspect a single collector's source and delivery site.
The carrier return line now follows the simulation's powered refinery
for that mine. The command grid and keys respect pending orders and
undo. Tests cover multiple factories, power failure and rerouting.
The new world helpers only read state.

### Low ground at the fog boundary at rules 153

The [perspective surface](src/display/scene/heightfield.rs) previously
jumped to height eight in unseen areas. On a flat height-four map a
click on visible tile (11, 4) could resolve to hidden tile (15, 4).
A pair of sweeps now caps the rise into unseen space at one quarter
tile per grid step from explored corners. The influence is bounded to
32 tiles. Tests check three zoom levels, overlapping views, hidden
terrain changes and an installed bridge. Forty-two focused tests and
the installed bridge check passed locally.

### Roster tabs and scrolling at rules 153

Use Tab or Shift+Tab in the skirmish menu, then Page Up or Down
or a wheel over the list. The map picker and roster share fractional
wheel handling. Tests cover both display scales, a cancelled swipe,
clamping, reverse tab order, selection and pending commands. Thirty-five
focused tests passed on macOS.

### Match health and shield options at rules 153

[Unit indicators](src/display/art.rs) can stay visible over damaged
or all owned units, use the existing automatic behavior or turn off.
Tests check a damaged vehicle, a different viewer, clean frames,
symbols and models. Fifteen focused tests, three installed-data tests
and strict Clippy passed locally.

### Saved views at rules 153

[Menu → Views](src/display/interface/selection/roster.rs) lists positions
and zoom for the current layer. Save and Replace hold the rendered
focus even while following a unit. Go To releases tracking. Alt+digit
recalls, Ctrl+Alt+digit saves. Keyboard and scaled click tests cover
all ten positions, control group isolation, tunnels and replay keys.
Thirty-three focused tests and strict Clippy passed on macOS.

### Variable team gifts at rules 153

The [team gift controls](src/display/scene/gifts.rs) share the same
available balance as the dock and top bar. Cycling the amount never
sends an order. Tests cover both click targets, several recipients,
the affordability limit and undo, with Ctrl+G still selecting ground
vehicles. No simulation or network format change.

### Shared saves with different terrain sources at rules 153

The [CLI guest](src/host_settings.rs) now accepts a loose terrain file
when resuming a standard installed mission and vice versa. Both
[map admission tests](tests/find_map.rs) passed on loopback. The new
case checks three pairings, including browsing a local catalogue with
different start markers. Wrong terrain and a different save at the same
tick are rejected before admission. Each valid pair compares 15 ticks,
a save, a recording and a recovery file. Native cross-OS testing remains
separate. No protocol change.

### Production roster at rules 153

The [in-game list](src/display/interface/selection/roster.rs) has a
Production tab for the current layer. It reuses dock calculations for
paid work, pending cancellations, sales, progress, power and Auto.
When there are switches to preview the page copies the world once
for the grid. Tests check opening a site at four window sizes with
unsent orders, a pending pause, repeat and undo. Twenty-nine focused
tests and strict Clippy passed on macOS.

### Power labels outside factories at rules 153

[Selection details](src/display/interface/selection.rs) now use the
same owner-only switch preview for the plant and its consumers.
Verify the power button, supply and Auto state, then undo a shutdown
and a restart before submission. Thirty-seven focused tests and
strict Clippy passed on macOS.

### Order markers and long projected paths at rules 153

[Order display](src/display/scene/order_display.rs) supports selection
plus pending orders, all owned units or no markers. Ctrl+O cycles the
same setting as Match Options. Off-screen dashes previously generated
vertices along the entire line even at maximum perspective zoom. On a
256-tile fixture the new test requires zero vertices for an off-screen
order and fewer than 1,000 for a full-width crossing. Forty-four focused
tests and strict Clippy passed locally. The GPU comparison remains in CI.

### Editing a factory queue during launch at rules 153

Reproduced a spurious 100-credit refund and incorrect Auto toggle by
buying twice, enabling repeat, then cancelling at displayed tick 16
of confirmed tick 20. The [queue planner](src/display/scene/builders.rs)
now bases edits on the owned queue that actually receives them. Undo
and unrelated sites continue to follow the displayed frame. The courier
tip distinguishes one exclusive slot from a blocking ground queue.
Thirty-four focused tests, three installed checks and strict Clippy
passed. Simulation rules and the protocol are unchanged.

### Smaller multiplayer rosters at rules 153

[Fetching a host](src/host_settings.rs) clears the local preview seat
if it falls outside the new player count. Previously a stale P3 could
block a two-player fetch before the guest form saw the available seats.
Ten local loopback tests passed, including a P3 reset and a retained P1,
joining each host and comparing the opening saves.

### Reviewing recent combat at rules 153

F3 still selects the minimap pulse. Shift+F3 steps through up to three
distinct [visible locations](src/display/facing.rs). The tests exercise
four battles with an idle opponent, duplicate alerts, sight loss,
wraparound and preservation of queued commands. Replay reconstruction
uses the same observations. No events were added to the simulation.

### Perspective factory clicks at rules 153

The [sprite hit test](src/display/scene/actor_hit.rs) covers the painted
parts of a factory that extend beyond its projected tile. At 45 degrees
the right stack could select empty land and send a move instead of an
attack. The same predicate now drives hover and selection. Visible
occupants retain priority. Tests cover the sight boundary, forced moves,
three levels of detail and mesh exclusion. Twenty focused tests passed
locally and the GPU depth check remains in graphics CI.

### Native TCP opening turn at rules 153

The [two-client test](src/display/browser/home/desktop/network.rs)
now runs without installed data using a fogged Arena. It launches from
the setup screens over loopback, confirms distinct orders and compares
both saves against the same turn submitted directly to the simulation.
It checks seat assignments, order sequences, cleared queues and save
restore. Both Arena and installed-map variants passed locally without
windows. Physical LAN and desktop interaction remain separate checks.

### Consistent wheel zoom at rules 153

[Camera navigation](src/display/scene/navigation.rs) converts precise
scroll deltas to logical points with the current window's display scale.
Check one wheel line against 40, 60 and 80 physical pixels at 1×, 1.5×
and 2×. Fractional steps retain the cursor anchor. Cancelled wheel
gestures leave zoom alone. Pinching still uses the native magnification.

### Finding a rally point at rules 153

The [rally control](src/display/rally.rs) reads the displayed producer
and the latest local order, including a clear. R and the dock work even
at the order limit. Tests cover ownership, layer, undo, confirmation,
queued changes and the refinery shortcut. Nineteen focused tests, three
installed-data tests and strict Clippy passed on macOS.

### Continuous camera rotation at rules 153

[Navigation](src/display/scene/navigation.rs) chooses pan or turn on
middle-button press. Shift starts a turn in perspective. A native
trackpad twist uses the same yaw convention as the existing controls.
The tests cover three display scales, coalesced mouse movements,
modifier release, following a moving unit, commands and modal guards.
Thirty-nine focused tests passed locally. Physical trackpad and mouse
feel still need desktop verification.

### Balances and queued power changes at rules 153

The [resource tip](src/display/interface/resources.rs) uses the same
spendable balance as purchases. Power totals remain tied to the displayed
world. The factory progress bar and purchase button now agree after
pending switches at other sites. Twenty-three focused tests and strict
all-feature, all-target Clippy passed on macOS.

Linux hidden menu checks explicitly request X11 because winit 0.30.13
ignores window visibility on Wayland. Ordinary launches keep the
platform default. Recheck with both display variables present on Linux.

### Alternative maps at rules 153

[Skirmish setup](src/display/browser/setup.rs) can find another map
when a placement warns of a stalemate or the match starts in a draw.
Keep the current preview if the search fails. Thirteen focused and
two installed tests passed on macOS, including Aegean Sea with
custom teams, plus strict all-target, all-feature Clippy. The
[native comparison](https://github.com/Doridian/Moon2510/actions/runs/52990254485)
passed on the earlier vehicle filter checkpoint. The [Windows live
job](https://github.com/Doridian/Moon2510/actions/runs/52990958609)
passed on the replay checkpoint. Check the latest branch run separately.

### Perspective picking and Resume refresh at rules 153

Tracks, wakes, scorch marks, [salvos](src/display/scene/salvo.rs) and
single projectiles now turn with the map. The camera projects the
quarter-tile separation between aircraft and ground units. Tests click
both centers on an installed map and check the far edge on flat terrain.

[Resume](src/display/browser/home/files.rs) rescans with F5 or Refresh.
Open compares the selected row to the file handle passed into the
decoder. Changes to length or modification time require another Open.
Identical metadata cannot distinguish all replacements. This is a
freshness check, with the usual checkpoint and replay validation intact.
Thirty-six focused and three installed tests passed locally, as did
strict all-target, all-feature Clippy.

### Waiting rooms and rotated combat lighting at rules 153

The [waiting room](src/display/browser/waiting/panel.rs) distinguishes
bots from connected humans using the existing admission settings. The
host sees how many more guests must join. Guest views avoid claiming
a live connection count. Three local TCP tests passed on macOS,
including manual admission with a shared save and a fetched preview.

[Ground flashes](src/display/scene/flash.rs) now project map tiles,
respect hidden neighbors and preserve the light falloff at HUD edges.
Sprite muzzles and 3D muzzles each rotate once. Sixteen focused tests
and strict all-target, all-feature Clippy passed. The new checks use
CPU geometry. Native GPU review and physical LAN tests remain open.

### Find a vehicle or building at rules 153

The [roster](src/display/interface/selection/roster.rs) is part of the
installed skirmish menu. It pages through owned units on the displayed
layer. N and Shift+N cycle vehicles outside the viewport as well.
Choosing a row centers once and preserves queued commands and undo.
Tests cover 23 vehicles, a factory, enemy exclusion, wraparound,
layer changes, spectator exclusion and four viewport shapes. Local
checks passed for 21 focused tests, two installed cases and strict
Clippy across all features and targets.

### Compare designs and exercise both seats at rules 153

An idle mixed builder factory now offers Default and Alt in fixed
positions. [Comparison](src/display/scene/builders/product.rs) reads
the saved profiles, including weapon effect and ammunition. The two
buttons share the existing switch command. Five installed and thirteen
focused client checks and strict client Clippy passed on macOS.

The [network check](src/display/browser/home/desktop/network.rs)
now sends different orders from each seat. The installed headless
loopback test passed, including exact saves and both effects on each
peer at tick 5. Re-run the hidden-window check with the updated turn.
A physical LAN and installed Windows UI remain open.

### Review after playback at rules 153

The [replay reader](src/replay.rs) now distinguishes a consumed,
validated terminator from a turn limit or a successful lookahead scan.
Only a settled Home replay with a verified end can offer final results.
The dock lets the viewer revisit retained frames, return to Latest,
reopen a report or leave. The live session stays at the last checkpoint.
Check [review navigation](src/display/review.rs) and the home_replay
tests before changing the frame cursor. Nineteen targeted client tests,
eleven replay library tests and strict client Clippy passed locally.

### Selection filters and queue refunds at rules 153

Ctrl+A, G, F, M or C selects visible vehicles by role. Ctrl+Home
centers once. Use Menu for the same actions by mouse. The dock now
shows a right-click refund for the matching production button. Check
[filters](src/display/interface/filters.rs) and
[commands](src/display/interface/commands.rs) before changing routing.
Nine focused and three installed-data tests passed locally, including
a landed courier, mixed jobs, camera motion and stale launch previews.
Strict sound-enabled client Clippy passed. The [previous branch
checkpoint](https://github.com/Doridian/Moon2510/actions/runs/52900536737)
passed the native matrix. Items 1 and 2 in the previous handoff are done.

### Handoff after group paging at rules 153

The dock now pages through large groups. The 25-unit regression
checks selection, Shift removal, the order queue and saved state.
macOS passed strict graphics and all-feature Clippy, 792 sound-enabled
client tests, 58 installed and GPU checks and 10 screenshot tests.
The optimized Mac build passed `menu --check "$WD"` and
`menu --check-network "$WD"` with installed data. Linux ARM64 passed
11 targeted client tests including group paging. The installed Windows
UI and a physical LAN remain unverified.

The vehicle filters, one-shot centering, right-click refunds and Home
replay review from this handoff are implemented. See the [current work
order](#work-order) and [UI checklist](UI.md) for what remains.

Separate worktree edits to replacement models and art were excluded.
The local mixed-model test needs `Picture::installed` for stock textures.
That local correction passed with the 224-mesh rebuild pack. Recheck
the model changes separately when ready to integrate them.

### Menu scrolling, Resume and bottom bar at rules 153

The browser handles mouse wheels and scaled pixel gestures. Only the
highlight moves. A second click on the same Resume row can now open
it. Test the [input accumulation](src/display/browser/wheel.rs) and
[bar hints](src/display/interface/strip_hints.rs) before moving controls.
macOS ran 792 sound-enabled client tests, six targeted installed checks
and strict Clippy. The installed desktop navigation and 12 targeted
tests passed on Linux ARM64 Xvfb. The local desktop check now cancels
a map selection after a wheel event and checks the unchanged opening.

### Two-window network check at rules 153

Use `menu --check-network "$WD"` to run the [desktop host and guest](src/display/browser/home/desktop/network.rs)
on the same machine. The check exercises hidden windows on both sides,
the waiting room, a separate fetch and admission, a manual turn and
return to both setup previews. The opening and confirmed state matched
byte for byte on each of macOS Metal and Linux ARM64 Xvfb. Linux also
passed 20 input tests and two installed power and placement checks.
[Native comparison at 6407f9e3](https://github.com/Doridian/Moon2510/actions/runs/52895350401)
passed after merging C++ main. It ran without the installed game data.

### Waiting-room invites and input corrections at rules 153

The host in setup can copy the bound address while seats remain open.
Escape cancels ground or orbital placement before leaving. A replay
reviewed after the turn limit can return to Latest by mouse. Diagnostic
and installed production controls now share pending power checks.
macOS passed 785 sound-enabled client tests, 58 installed and GPU
checks and strict graphics and all-feature Clippy.

### Final standings and native mouse checks at rules 153

The [post-match report](src/display/scene/results.rs) compares surviving
forces and the economy on two new pages. Check the installed report
test for all three schemes and 16 slots. The 781 macOS client tests
and 56 targeted installed and GPU checks passed. The hidden window
test on macOS and Linux now clicks through the dock, Options, Save As
and Leave and verifies an unchanged opening. Physical input and the
installed desktop on Windows remain open.

### Match options at rules 153

Choose Options from the installed dock menu or use O while the menu
is open. The [input handler](src/display/interface/options_action.rs)
consumes changes locally, including pointer events. Sound builds start
live output on demand. Linux ARM64 Xvfb presented the one-window
round trip and passed 13 save, option and group tests. macOS passed
779 client tests with sound and strict graphics and all-feature Clippy.

### Named skirmish saves and control groups at rules 153

F7 opens Save As in a live local skirmish. The [writer](src/display/quicksave.rs)
and [Resume](src/display/browser/home/resume.rs) share label validation.
Check the reserved-name and occupied-name tests before changing either.
The group strip uses the keyboard dispatch path and consumes its own clicks.
macOS passed 771 sound-enabled client tests, 56 targeted installed and GPU
checks, 10 screenshot tests and strict all-feature Clippy.

### Native window check, portrait details and scrolling at rules 153

Run `menu --check "$WD"` in the installed desktop environment. The
[check](src/display/browser/home/desktop.rs) creates one hidden window,
presents each page and the 3D skirmish, then verifies the rematch
preview after recreating the surface. Passed on Apple silicon with
Metal and Linux ARM64 under Xvfb with Mesa. Windows remains to verify.
A hidden window exercises the window and graphics APIs. Native pointer
feel and physical keyboard input still need a person at a desktop.

The portrait switches between model and stats. Optional edge scrolling
uses the local presentation clock. Profile version 3 loads versions 1
and 2 with scrolling off. Strict Clippy, 760 graphical client tests, 56
installed and GPU checks and 10 screenshot tests passed. Linux also
passed 18 tests for network return, scrolling, replay and profiles.

### Multiplayer return and recovery at rules 153

A game launched from the home menu can return to the network form.
Disconnect waits for any submitted turn. If confirmation fails, the
recovery panel offers the last confirmed checkpoint before leaving.
Returning releases the old worker and invalidates guest availability.
The loopback tests replay that flow with a host in P3 and a changed
guest slot. Both peers compare their confirmed opening and turn data.
Local strict Clippy, 753 client tests, 54 installed and GPU checks and
10 screenshot tests passed. Check native port reuse on Windows.

### Settings, resume and replay controls at rules 153

The menu has six new local presentation options. Version 2 profiles
read version 1 and migrate on save. Resume supports filters and sorting.
The watch panel offers camera controls and recording review. Home games
wait at completion, and a hidden HUD cannot receive a Step click.
Local checks passed with 747 graphical client tests, 50 installed and
GPU tests, 10 screenshot tests and strict Clippy. The [menu test](src/display/browser/home/tests.rs)
checks settings targets at three sizes and switches the replay viewer
without changing the confirmed game.

### Order feedback and multiplayer seats at rules 153

The dock now draws the map and panel toggle icons, paid and pending
queue changes, progress and blocked commands. Tests exercise power
changes, cancellations and replacement, hover reasons and the boundary
between board drags and bar buttons. A local notice survives mouse
release. The guest form shows the last fetched seat list for 2–16
players and explains how to refresh after a failed claim.

The local suite passed with 737 graphical client tests, 47 installed
and GPU checks, two additional installed factory checks, 10 screenshot
tests and strict Clippy. The [earlier dock checkpoint](https://github.com/Doridian/Moon2510/actions/runs/52891893583)
passed on the three native platforms including comparison.

### Starting rules, seats and invites at rules 153

Use B on a fresh installed map to cycle the supported rules and P to
choose a local seat. The [installed tests](src/display/browser/home/tests.rs)
start P15 on Mare Nectaris with 16 builders and compare the opening and
returned preview with a direct launch. The roster tests cover fixed
factions, split products, actual starts, watch mode and private saves.
[Invite tests](src/display/browser/setup/network/invite.rs) check IPv4
addresses, invalid input and stale host previews. Native clipboard
interaction and the complete desktop flow still need platform checks.
The [UI checklist](UI.md) tracks the remaining client work.

### Selection portrait, order cursors and command hints at rules 153

The dock draws an owned unit with its loaded mesh and displayed state in
a separate GPU pass. The portrait has its own depth, camera and lighting.
It stays below later overlays, including bookmarks and help. A group or
symbol view uses the previous layout. Command tips reflect queued input
and available resources. Optional faction pointer frames use the visible
hover hit and the same move and attack gates as the tactical controls.

Local checks include the offscreen portrait test with and without MSAA
and the five-size installed dock test. The latter compares a factory
button with the matching key and undoes each purchase without changing
the save. Cursor frame decoding and selection are tested. The operating
system's native cursor still needs visual checks on each platform.

### Home menu and local match round trip at rules 153

The [first native rules 153 run](https://github.com/Doridian/Moon2510/actions/runs/52889270110)
passed on macOS, Linux and Windows. No simulation or wire changes here.
Run `menu WDFILES` from a directory suitable for local saves. The [menu
guide](README.md#game-menu) lists keyboard and mouse entry points. The
home screen wraps the existing setup, network, replay and mission launch
paths. A local match can return to the same setup in one window. Settings
can be stored with a local profile. Optional system fonts fall back to
the bitmap alphabet. The main menu and setup use local background tiles,
including update overlays. The active artwork stays out of saves.

Local verification used strict Clippy, headless tests, the graphics client,
Metal, and installed files. Filter ignored tests by installed_main_menu
to compare the 16-builder Mare Nectaris opening against direct launch and
to exercise the Aegean Sea setup, team editor, network form and return.
Set MOON_MENU_OUTPUT to a fresh directory for individual PNGs. These
tests exercise the picker and offscreen draw paths. They do not automate
native window events. See [UI.md](UI.md) for remaining checks.

### Installed skirmish controls at rules 153

See the [interface checklist](UI.md) for the next milestones. The native
[16-builder comparison](https://github.com/Doridian/Moon2510/actions/runs/52888401438)
passed on Windows, macOS and Linux at rules 152. This interface change
keeps rules 153 and TCP 11 unchanged.

Manual installed skirmishes now read faction frames from the WD overlay,
including Update21. A bounded texture sheet supplies the minimap surround,
compass, menu, bottom strip, selection and command panels. The same panel
layout handles drawing and clicks. The map and panel can collapse separately.
The diagnostic view remains available on Slash. Group buttons show at most
24 members. The other screens and bitmap labels still need work.

Run the regular tests and strict Clippy. With MOON_WD set, run the ignored
library test installed_interface_overlay and the graphics tests filtered by
display::interface and offscreen_triangle_interface. The installed dock test
renders a manual Aegean Sea start on the GPU and checks geometry, pause,
navigation and saved state at three window sizes. Set MOON_UI_OUTPUT to a
new PNG path for visual review.

### Rotating the camera at rules 153

- `--yaw DEG` and live camera keys rotate the view, the sun relative
  to the camera and moving or fixed meshes. The minimap stays north
  up. Tested cursor zoom and drag on a raised Basin tile, selection
  and arrow-key panning in rotated views. The model pass now uses
  terrain depth to hide meshes and shadows behind ridges. A stencil
  prevents repeated blending on overlapping shadow triangles.
- Checked release replays of Mare Nectaris, Aegean Sea, and Mare
  Vaporum at 330 degrees. Tested [terrain occlusion](src/display/gpu.rs)
  with one and four samples. The new test is named
  `offscreen_triangle_ridge_hides_mesh_and_shadow_but_leaves_overlays`.
  The local 16-client Arena run and the native Windows and WSL job at
  [rules 152](https://github.com/Doridian/Moon2510/actions/runs/52888401438)
  both passed. A physical Windows LAN match is still open.

### Perspective surface at rules 153

- The [camera](src/display/scene/projection.rs) and [height cache](src/display/scene/heightfield.rs)
  use map tiles for horizontal distance and 256 height units per tile.
  Both rendering and pointer rays sample the same visible surface.
  Keep unknown points out of the cache when adding terrain effects.
- The [model pass](src/display/gpu/model.rs) shares depth across
  instances. The terrain pass supplies perspective-correct texture
  coordinates. Check both with the ignored Metal or Vulkan tests
  `offscreen_triangle_perspective` and `offscreen_triangle_projected_terrain`.
- Verified 25 Metal tests, nine screenshot tests, the Mare Nectaris
  opening and replay, Aegean Sea factory picking and foliage, and the
  ED bridge deck. The sloped-ground input test checks the issued move
  at three zooms and verifies the save before committing the turn.
  The camera does not change rules, TCP or save bytes.

### Factory assignments through slot 15 at rules 153

- [Setup](src/display/browser/setup/design.rs) accepts **0–9** for
  P0–P9 and **F1–F6** for P10–P15. Gold marks the custom vehicle.
  The command line accepts the same slots through `--factory-slots`.
- The [host preview](src/peer/settings.rs) carries a 16-bit opening
  assignment. Saves keep later factory switches separately. Use
  protocol 11 even for matches without factories.
- [Browser join tests](tests/join_installed.rs) cover shared designs
  and slot 15 alone on Mare Nectaris, with a host change from P0 to
  P15. The live `--wide` check now assigns the alternate to P0 and P15.
- Local ARM64 Mac and Docker Linux matched through tick 1,100 with
  both assignments and through tick 205 in a separate 16-client match.
  All 503 local comparison files were generated. The new `wideproducts`
  case switches P7 and P15 in opposite directions after launch and
  resumes both production lines from a mid-order save.
- Strict Clippy, the headless suite, 652 client tests, 23 Metal readbacks,
  nine screenshot tests, 68 installed client tests and eight installed
  joins passed.

### Sixteen builders at rules 152

- [Installed map checks](tests/builder_saves.rs) found room for 16
  builders on 32 of 36 public maps. On Mare Nectaris, all 16 players
  earned income by tick 2,500 under fog. Saves restored byte for byte
  at ticks 400, 1,100 and 2,500. Basin still supports up to four.
- [Live tests](tests/live_docker.py) passed two host changes each.
  With `--wide`, four peers and 12 bots on Mare Nectaris matched
  through tick 1,100 on Mac with both ARM64 and emulated x86-64 Linux.
  With `--roster`, 16 simultaneous Arena clients on Mac and ARM64 Linux
  agreed through victory at tick 205.
- Passed strict Clippy, 213 installed library tests, seven installed
  joins, 66 installed GUI checks, 23 Metal readbacks and nine screenshot
  tests. Generated 499 local comparison files. The previous native
  comparison used rules 151.
- More than three possible mining routes on one team can delay a draw.
  Larger builder matches share one opening design at this revision.

### Starting island warning at rules 151

- Confirmed separated ED and UCS bases on Aegean Sea with both map
  and parameter revisions. [The browser](src/display/browser/setup.rs)
  and terminal warn before the first move. Local and network setup
  still allow the match. Adding LC clears the warning. Passed the
  installed launch and fog checks, strict Clippy and 645 client tests.
- The updated Aegean Sea bot also passed the Mac and Linux ARM64
  Update 21 night run. The three batteries supplied 1,640 per tick
  through two host changes.

### Public bot income at rules 151

- [The planner](src/skirmish/ore.rs) keeps loaded workers on their
  routes. The [orehaul recording](src/world/public_supply/tests/ore.rs)
  restores the last 100 ore in transit on tick 15 and pays for a
  700-credit vehicle by tick 30. Installed checks covered all four
  players under fog in both parameter versions and a hidden deposit.
- [The live test](tests/production_live.rs) checks balances against
  deliveries, production and surviving launches. Aegean Sea now has
  710 surviving units at tick 1,210. Mac and Linux ARM64 matched
  through both production handoffs and all four courier handoffs.
- Mac generated 495 comparison files. Passed 1,349 headless tests,
  strict Clippy and 645 client tests.

### Linked rocket rendering at rules 151

- [The renderer](src/display/scene/salvo.rs) draws up to eight rockets
  from one tracked segment. It keeps a single marker at low zoom, on
  first sight or if the extra streaks would leave the visible tiles.
  No new save or wire fields. Checked actual Metal frames at ticks
  1,196, 1,198 and 1,199 of the linked handoff.
- Passed 1,348 headless tests, strict Clippy, 645 client tests, 23 Metal
  readbacks, nine screenshots and five installed client checks.

### Starting vehicle ammunition at rules 151

- [The archive tests](src/deployment/tower_test/vehicles.rs) cover
  27 vehicles, both parameter revisions and all five loadouts. They
  restore four simultaneous flights and compare each tick through
  impact. The two clients show the owner per-gun stocks and costs.
- [The linked launcher tests](src/world/belt/tests.rs) check that
  seven rounds cannot buy an eight-rocket volley. The last airborne
  volley can delay a draw. The [live test](tests/live_docker.py)
  switches hosts before the last launch and again during flight.
  Mac with Linux ARM64 and emulated Linux x86-64 agreed on all
  checkpoints, recordings and traces through tick 1,220.
- Mac generated 491 comparison files. The [first rules 150 run](https://github.com/Doridian/Moon2510/actions/runs/52883086080)
  lost its queued Mac job. All 483 files from each of Windows and
  Linux matched the local Mac for that revision.
- A four-peer Mac and Linux ARM64 Mare Nectaris match passed two host
  changes through tick 310. Passed 1,348 headless tests, 210 installed
  library tests, strict Clippy, 642 client tests, 23 Metal readbacks,
  nine screenshots, 62 installed client checks and six joins.

### Takeover logistics at rules 150

- The [bot](src/skirmish/supply.rs) reserves inherited flights and
  keeps recipients in place through service. The new fogged takeover
  recording restores an ongoing load at tick 390. The Mac suite now
  produces 487 comparison files.
- Found two ways takeover could strand a side. Bots now switch on a
  disabled center for a waiting courier when power permits. Without
  a depot, an empty tank no longer prevents a refund that would
  pay for its replacement. Both cases have save and restore tests.
- Passed 1,343 headless tests, the installed takeover regression,
  strict Clippy and 639 client tests. All 207 installed library tests
  passed before the two recovery fixes. Aegean Sea remained identical
  across four Mac and Linux ARM64 peers during courier handoffs.

### Aircraft visibility at rules 150

- [Rotor wash](src/display/scene/air_wash.rs) stays over the visible
  ground tile during spin-up, ascent and descent. A direction marker
  on the altitude strip disappears with the HUD. Both use the
  displayed tick. Neither adds replay or simulation state.
- Checked the Aegean Sea recording of courier 703 at ticks 323 and
  394 on Metal. Tests covered both symbols and models. Passed 639
  client tests, 23 Metal readbacks, nine screenshots, 60 installed
  client checks and six joins alongside the bot changes.

### Courier landing controls at rules 150

- [The landing search](src/world/delivery.rs) uses the same service
  priority as the tick loop. The terminal and the tactical view send
  one normal move. Changes to power, traffic or the recipient's position
  during flight can still interrupt delivery.
- The [Aegean Sea test](tests/production_live.rs) now routes courier
  703 to depot 691 through the terminal. With both Linux ARM64 and
  emulated Linux x86-64, all four peers agreed across four host changes
  including a partial load at tick 420 and a full one at 435.
- All 483 Mac files matched the previous rules 150 build. Passed 1,339
  headless tests, strict Clippy, 637 client tests and seven installed
  courier and supply client tests.

### Vehicle ammunition at rules 150

- [Factory launches](src/world/production/placed_test.rs) exhaust an ED
  cannon in 60 shots, restore empty and move without firing. Snapshots
  reject overfills and kills beyond the number of shots fired.
- The [mobileammo recording](src/world/public_supply/tests.rs) spends
  rounds on a grounded and then airborne courier, restores five ticks
  before delivery and retains the cooldown after the refill. Mac
  generated 483 comparison files. All 475 from rules 148 on
  [Windows and Linux](https://github.com/Doridian/Moon2510/actions/runs/52881406262)
  matched the Mac byte for byte.
- Mac and Linux ARM64 completed the installed Aegean Sea defenses
  run through tick 1,210 and the four courier handoffs through tick
  440. Local checks passed strict Clippy, 635 client tests, 23 Metal
  readbacks, nine screenshots, 59 installed client checks and six
  joins. All 1,132 headless library tests passed on the final code.

### Defense resupply at rules 149

- [Service](src/world/delivery.rs) runs before fire and visits couriers
  in ID order. The [resupply recording](src/world/public_supply/tests.rs)
  restores a handoff at 25 of 30 ticks, spends 34 rounds on a twin
  tower and preserves its three-tick cooldown. Another test restores
  a full launcher with a rocket still flying.
- Four Mac and Linux ARM64 peers matched through four host changes
  to tick 440 on Aegean Sea. The UCS courier handed over with 21 of
  40 loading ticks and finished with 500 rounds. Mac generated 479
  comparison files. Local checks passed 1,332 headless tests, strict
  Clippy, 634 client tests, 23 Metal readbacks, nine screenshots,
  56 installed client checks and six joins.

### Public couriers at rules 148

- Aegean Sea now has 700 units occupying 936 tiles. The six airfields
  come after the 694 previous placements. LC uses its four existing
  factories. Production uses the existing C command and wire tag 16.
- The [installed tests](src/deployment/courier_test.rs) cover all four
  catalogs, every eligible site, cancellations after power loss and
  flight after restore. The [courierflight](src/world/public_supply/tests.rs)
  recording covers a paid order at tick 295, a grounded LC launch at
  300 and another vehicle leaving below the aircraft.
- The first live handoff exposed a takeover bot cancelling its courier
  to fund a tank. Bots now keep the order if a depot and fixed defense
  survive. The repeat run matched all four Mac and Linux ARM64 peers
  through ticks 290, 300 and 320. The separate five-vehicle production
  match matched through tick 1,210.
- Local checks passed 1,328 headless tests, 633 client tests, strict
  Clippy, 23 Metal readbacks, nine screenshots, 54 installed client
  tests and six joins. Mac verified 475 comparison files. The bot fix
  also passed all nine funding tests and another strict Clippy run.
- Rules 149 added loading and delivery for fixed defenses.

### Per-factory orders at rules 147

- Public [factories](src/world/placed.rs) keep their own net payments
  and launch counts through destruction. Restore checks each queue and
  its work clock independently. The owner and factory ID must still
  match the original map when the client reconnects.
- All 1,124 archive-free library tests and headless Clippy passed.
  [New checks](src/world/snapshot/placed_tests.rs) include a forged
  first exit at the wrong factory, a refund charged to another queue,
  destruction on the first launch tick and a destroyed vehicle.

### Repair and trees at rules 146

- The [installed repair checks](src/deployment/repair_test.rs) cover
  all four parameter archives. Besides the four existing LC factories,
  128 sites on Aegean Sea, ten on Mare Vaporum and eight on Mare Nectaris
  now repair. The native `siterepair` case exercises power loss and
  switch changes. Mac and Linux ARM64 matched through two host changes
  on Mare Nectaris, ending at tick 310.
- Aegean Sea has 710 trees sharing 25 meshes. The [scene checks](src/display/scene/foliage/tests.rs)
  exercise fog, interpolation, reservations and F10. Rendering the same
  four-player replay at (128, 127) and (147, 40) preserved the headless
  tick trace and final save byte for byte.
- Mac reproduced all 471 comparison files. The local suite passed 1,322
  headless tests, strict all-feature Clippy, 633 graphical client tests,
  23 Metal readbacks, nine screenshots, 201 installed library tests,
  50 installed client checks and six joins. Two HUD checks needed a
  rerun to include the owner's repair rate. The rules 144 [Windows
  and Linux runs](https://github.com/Doridian/Moon2510/actions/runs/52877784235)
  matched all 463 files from the local Mac.

### Supply centers at rules 145

- [Placement tests](src/deployment/supply_test.rs) cover 694 units
  occupying 904 tiles on Aegean Sea and 43 units on 68 tiles on Mare
  Nectaris. The latter retains four grids whose only consumer is a
  supply center. Existing deployments keep their IDs.
- [Power tests](src/world/grid/supply_test.rs) include a native
  `depots` recording. Turning off a center frees 50 power, which can
  bring a defense back online. Courier production remains open.
- Mac and Linux ARM64 matched both host changes through tick 1,210
  on base Aegean Sea. With Update 21 the grid draws 1,640 power per
  night tick. Three batteries provided 508,400 over the 310-tick test.
- The local suite passed 1,320 headless tests, 200 installed library
  checks across two runs, strict Clippy, 631 client tests, 22 Metal
  readbacks, nine screenshots, 47 installed client checks and six
  joins. Mac generated and verified 467 comparison files.

### Idle guard at rules 144

- Press J in a skirmish or issue `guard on` from the terminal. This
  player setting defaults to off. [Tests](src/world/guard_tests.rs)
  cover fog, ground and naval combat, dry ammunition, explicit orders
  and the new native `idlefire` scenario. Replays use command 35.
- [Live guard](tests/guard_live.rs) checks two handoffs and scripted
  input. A stationary guard reduces its target to 171 HP and then 143,
  leaves it at 143 while off, and resumes fire to reach 119. Four Mac
  and Linux ARM64 peers matched through ticks 5, 15 and 20.

- The same live guard checks passed between Apple silicon and an emulated
  Linux x86-64 guest. The local suite passed 1,317 headless tests, strict
  Clippy, 631 client tests, 22 Metal readbacks, nine screenshots, 41
  installed client checks and six joins. The native matrix produced 463
  files for comparison.

### Public factory footprints at rules 143

- [Deployment](src/deployment.rs) now reserves the occupied tiles before
  accepting an installed factory. The four-player Aegean opening keeps
  all 686 IDs and occupies 870 cells. [Shape checks](src/parameters/production/tests.rs)
  compare all four rotations to the installed meshes.
- [The live production test](tests/production_live.rs) changed at tick
  1,210. Both LC hovercraft now survive, so all five vehicles remain.
  Mac and Linux ARM64 matched after both host changes, including the
  occupied tiles of all 13 factories.
- The [replay](src/world/production/placed_test.rs) checks launch cells
  and firing at the corner of a building when the anchor is out of range.
  [Client checks](src/display/placement_test.rs) cover hover, selection,
  partial visibility and restoring the correct models.

- Local verification passed 1,304 headless tests, 198 installed library
  tests, strict Clippy, 627 client tests, 22 Metal readbacks, nine
  screenshots, 41 installed client checks and six joins. The native
  comparison produced 459 files on Mac.

### Placed factory power at rules 142

- [Installed checks](src/deployment/production_test.rs) exercise all
  13 Aegean Sea factories and source-only grids. ED and UCS reserve
  50 power per factory, LC 100. Idle production consumes power.
  Switching off frees it without losing a paid order.
- The [native replay](src/world/production/placed_test.rs) now saves
  while a factory is off, then reconnects it. Snapshots reject sales
  on all deployed factories. A bot inheriting an owner's seat turns
  disabled factories back on.

- Live Mac and Linux ARM64 matches agreed across two host changes
  in each of two archive configurations. With base data they matched
  the five launches through tick 1,210. With Update 21 the batteries
  supplied 1,540 power per tick from tick 7,300 to 7,610.
- Local verification passed 1,300 headless tests, 195 installed library
  checks, strict Clippy, 627 client tests, 22 Metal readbacks, nine
  screenshots, 40 installed client checks and six joins.

### Mixed ED towers at rules 141

- Both [Windows and Linux artifacts](https://github.com/Doridian/Moon2510/actions/runs/52876083162)
  at `f1895712` matched the 459 local Apple silicon files.

- [Four-player Aegean Sea](src/deployment/tower_test.rs) opens with
  686 units. There are 543 armed sites with 809 barrels. They start
  with 143,700 rounds in the base game and 142,900 in Update 21.
- [Heavy-tower replay](src/world/grid/heavy_test.rs) saves after a
  grounded target starts taking off. Against 75 armor the first volley
  does 13 damage and the airborne volley does six. Separate tests
  exhaust both belts in opposite orders and reject invalid saves.
- [Muzzle selection](src/display/scene/tower_test.rs) distinguishes
  the center cannon from the two flanks. Only the owner sees the two
  ammunition bars and whether the site has power.

- Local checks passed on 1,296 headless tests, 192 installed library
  tests, strict Clippy, 627 client tests, 22 Metal readbacks, nine
  screenshots, 37 installed client tests and six joins. The local matrix
  produced 459 files. Mac and Linux ARM64 agreed at ticks 390, 690
  and 1,210 across two host changes with all 686 opening placements.

### Aircraft shadows and vehicle status at rules 140

- [Aircraft](src/display/scene/air_shadow.rs) now cast smaller shadows
  in flight, offset away from the sun. Underground models use constant
  ambient lighting. The [owner's chip](src/display/art/electronics.rs)
  distinguishes recoverable damage from permanent shutdown.
- Strict Clippy, 625 client tests, 22 Metal readbacks, nine screenshots,
  35 installed client checks and six joins passed on Mac.

### Public factory production at rules 140

- [Aegean Sea](src/deployment/production_test.rs) now has 13 factories
  producing four owners' installed designs. All players get 600 credits
  so ED can afford one tank. The base archives let LC buy two vehicles,
  Update 21 one. [Profiles](src/world/placed.rs) survive factory losses.
- [Save checks](src/world/snapshot/placed.rs) compare payments, launch
  IDs, build time and outstanding orders. Unknown opening losses can
  include destroyed factories with prepaid queues. The native
  `placedfactory` recording restores one launched vehicle and another
  owner's partially completed order.
- [Four-player test](tests/production_live.rs) on Mac and Linux ARM64
  checks the opening through tick 1,210. First handoff at tick 390
  before either LC launch, second at 690 before the UCS launches.
  Five vehicles left factories. Four remained at the final checkpoint.

- Local Mac verification covered 1,290 headless tests, 191 installed
  library checks, strict all-feature Clippy, 621 client tests, 22 Metal
  readbacks, nine screenshots, 35 installed client checks, six join
  tests and 455 files for native comparison.

### Rank, weapon reach and shared vision at rules 139

- Both x86-64 artifacts from [Windows and Linux](https://github.com/Doridian/Moon2510/actions/runs/52874114927)
  at `fc127d9c` matched all 451 local Apple silicon files byte for byte.

- The [fourth kill](src/world/promotion_tests.rs) adds one tile,
  the 60th adds a second. Keep pre-promotion reloads and the
  [launch rank](src/world/projectile/rank_test.rs) for each rocket.
  The native comparison includes `rankedreach` and `rocketreach`.
- [Vision checks](src/world/vision/promotion_tests.rs) cover the
  28th kill, allies, day and night and saves missing newly explored
  cells. Direct attacks and target pursuit use the same range.
- Mac passed strict Clippy, 1,281 headless tests, 621 graphical tests,
  22 Metal checks, nine screenshot checks, 33 installed client checks,
  six installed joins and 189 installed library checks. The local
  comparison set contains 451 files.

### Finite ammunition for placed defenses at rules 138

- [Installed checks](src/deployment/tower_test.rs) count 710 barrels
  on 510 Aegean Sea sites with 126,400 rounds in Update 21. On Mare
  Vaporum only 1,200 of 6,360 rounds have power behind them.
- [Simulation checks](src/world/belt/tests.rs) carry a shared belt
  across aircraft takeoff and host checkpoints, test friendly cover,
  empty guns and late rocket impacts. [Snapshot checks](src/world/snapshot/belt_tests.rs)
  reject missing or impossible ammunition counts and prevent changed
  capacity from silently matching a local opening.
- Keep the campaign delivery system and builder towers separate. Work
  on dispatch and courier production before enabling public resupply.
- The four-player Mac and Linux ARM64 `--belt` match agreed on all
  three checkpoints from ticks 2,120 to 2,430. The ED tower ran dry
  under the second host. The third host preserved its one-HP target.
- Mac passed strict Clippy, 1,274 headless tests, 621 graphical tests,
  22 Metal checks, nine screenshot checks, 33 installed client checks,
  six installed joins and 188 installed library checks. The local
  comparison set contains 443 files.

### ED and UCS power networks at rules 137

- [Public deployment](src/deployment/tower_test.rs) keeps the first
  386 IDs on Aegean Sea and appends 189 defenses and 78 grid sites.
  The four-player opening has 653 units. The UCS triple at (147, 194)
  and single gun at (148, 196) are out of reach. The other 265 new
  sites have power. Mare Vaporum adds four unpowered triples for 46 units.
- [Network tests](src/world/grid/energy.rs) cover overlapping ED
  coverage, pooled supply, relay loss and attached reactors. The
  [interchange case](src/world/grid/tests.rs) destroys a relay while
  the quad gun reloads, restores at tick ten and checks the outage
  through tick 35. The four hits round independently against armor.
- [Client checks](src/display/scene/tower_test.rs) exercise ownership,
  muzzle positions, target classes and the two isolated UCS guns.
  Use `--camera 151 199 2` with perspective 3 to inspect that network.
- Mac and Linux ARM64 matched through two host changes on each of
  two four-player runs. Base archives ran through tick 310. The
  Update 21 night run spanned ticks 7,300 to 7,610 and drew 353,400
  power-ticks from the three LC batteries.
- Mac passed strict Clippy, 1,260 headless tests, 620 graphical tests,
  22 Metal checks, nine screenshot checks, 31 installed client checks,
  six installed joins and 188 installed library checks. The local
  comparison set contains 439 files.

### LC solar grids in skirmishes at rules 136

- [Deployments](src/deployment/tower_test.rs) keep the first 260 IDs
  on Aegean Sea and append 126 LC sites, bringing the total to 386.
  Mare Vaporum adds ten towers to reach 42. Grid-only groups on other
  maps and scripted deployments are unchanged. Use the installed map
  with `--perspective 2 --camera 81 124 2` to inspect the LC base.
- [Storage](src/world/lc/energy.rs) balances per owner once per tick.
  Shared vision grants no control or access to charge readouts.
  [Rocket tests](src/world/lc/placed_test.rs) save after panel loss
  and check both hits. Restore rejects a rocket displaced from a
  surviving fixed launcher. The draw check distinguishes insufficient
  peak supply from temporary darkness.
- [Live test](tests/solar_live.rs) with `--solar` and Update 21 on
  Mac and Linux ARM64 matched from tick 7,300 to 7,610. Batteries
  delivered 353,400 power-ticks during two host changes. The
  `--towers` base-archive run also matched from tick zero through 310.
- Mac passed strict Clippy, 1,249 headless tests, 619 graphical tests,
  22 Metal checks, nine screenshot checks, 28 installed client checks,
  six installed joins and 186 installed library checks. The local
  comparison set contains 435 files.

### Preplaced small towers at rules 135

- Public deployments add 247 ED and UCS guns across two maps. They
  keep their original hull bearing and rotate the turret independently.
  Capture Aegean Sea with `--camera 155 211 2.25` to inspect a UCS base.
  Keep hidden campaign maps on their own deployment paths.
- Four-player Aegean Sea opened with 260 units. The new `--towers`
  [Docker exercise](tests/live_docker.py) matched on Mac with Linux
  ARM64 and emulated x86-64 through tick 310 and two host changes.
  [Sentry tests](src/world/tower_test.rs) also cover a fixed-gun duel
  without factories or mobile units, including a tick 20 save.
- Mac passed strict Clippy, 1,241 headless tests plus two new fixed-gun
  tests, 619 graphical tests, 22 Metal checks, nine screenshot tests,
  25 installed client checks, six installed joins and 184 installed
  library checks. The local comparison set contains 431 files.
- All 423 [protocol 10 files from Windows and Linux](https://github.com/Doridian/Moon2510/actions/runs/52867435615)
  matched local Apple silicon output at `55c12a56`.

### Installed builder defenses at rules 134

- [Tower plans](src/parameters/tower.rs) use EDBST with its built-in
  chain gun. Place with **K** or `tower BUILDER_ID X Y`. Keep this
  optional plan separate from the five standard industrial plans
  and campaign-only structures. Building tag 7, command tag 34 and
  recipe bit 5 identify tower state. Validate the plan against the
  local installation when loading or joining.
- [Construction](src/world/construction.rs) serializes the builder's
  work. Completed towers may sell concurrently. The draw check accounts
  for refunds, remaining industrial capacity and affordable towers.
  A friendly structure blocking the last shot can still be sold.
  Reject a reload or sale that predates the tower's earliest possible
  completion in that player's construction order.
  Off-grid guns share their reload between ground and AA fire.
- Run `cargo test --locked --lib tower_interchange` with a new
  `MOON_TEST_OUTPUT` for four files. [The fixture](src/world/tower_test.rs)
  saves a rebuilt tower at tick 120 with 16 ticks left to reload.
  [Live play](tests/factory_live.rs) starts from a shared tick 2,905
  save on Mare Nectaris. Mac matched Linux ARM64 and emulated x86-64
  through two host changes,
  a factory switch, a tank order and a completed tower at tick 3,415.
- Mac passed 1,241 headless tests, 618 graphical tests, strict Clippy,
  22 Metal checks, nine screenshots, 20 installed client checks and
  six installed joins. All 181 installed library checks passed. The
  native comparison set has 427 files. All 419 [rules 132 files](https://github.com/Doridian/Moon2510/actions/runs/52865618559)
  from Windows and Linux matched local Apple silicon output.

### Manual host limits and shallow water at protocol 10

- [Manual joins](src/peer.rs) and [recovery](src/peer/recovery.rs) carry
  the optional host turn limit after confirmation. Check zero turns,
  guests with no limit, shorter runs and rollback from different ticks
  with `cargo test --locked --test recovery_cli`. A manual Linux guest
  in [live Docker tests](tests/live_docker.py) now asks for one extra
  turn. Four peers agreed through two host changes and tick 310 on
  Mare Nectaris with Mac and Linux ARM64.
- [Shallow water](src/display/scene/water.rs) shows the local terrain
  beneath wave crests. Compare San Francisco Bay at `--camera 117 162 4`
  with a tick zero replay. Installed coverage checks that fog hides
  the texture. Metal checks also cover atlas filtering and blending.
- The Mac passed 1,229 headless tests, 615 graphical tests, strict
  Clippy, 22 Metal checks, nine screenshots, 17 installed client
  checks and six installed joins. Regenerate the handshake fixture
  when comparing with older native output.

### Weapon damage and loading at rules 133

- [Rank scaling](src/world/veterancy.rs) works on individual rounds and
  excludes fixed burst time from the reload discount. Keep the base
  weapon in the profile for archive comparisons. Validate existing
  reloads against the longest legal delay before promotion.
- [Sustained fire](src/world/firing.rs) records the rank for a successful
  burst. [Rockets](src/world/projectile.rs) store launch rank above the
  four player bits. Restore checks include launch order, delay between
  shots, ammunition, deaths and the rank of a surviving launcher.
- Run `cargo test --locked --lib promotion_interchange` with an empty
  `MOON_TEST_OUTPUT` directory for both the hull and weapon fixtures.
  The four new `veteran` files cover a tick 35 save with rank zero and
  rank one rockets in flight. The victim finishes with 48 HP.
- Mac passed strict Clippy, 1,227 headless tests, 613 graphical tests,
  22 Metal checks, nine screenshots, 16 installed client checks, six
  installed joins and 179 installed library checks. The local comparison
  has 423 files. Mac matched Linux ARM64 and emulated Linux x86-64
  through tick 310 on Mare Nectaris with two host changes. The ARM64
  factory match also agreed through tick 3,215 after switching designs.
- The 415 files from [rules 131 Windows and Linux](https://github.com/Doridian/Moon2510/actions/runs/52863950881)
  matched the local Mac output byte for byte.

### Earned vehicle ranks at rules 132

- [Veterancy](src/world/veterancy.rs) scales the maximum hull HP of
  profiled skirmish vehicles. Keep the installed profile unchanged.
  Conventional fire, heat and projectiles record the actual source.
  Only survivors receive credit. Owner-only displays read the
  presented frame in the window and the confirmed tick in the roster.
- The optional kill column uses bit 24. [Restore checks](src/world/snapshot/kills_tests.rs)
  cover rank bounds, aircraft launch timing, dead unit counts and
  invalid scenarios. Run `cargo test --locked --lib promotion_interchange`
  with a new `MOON_TEST_OUTPUT` directory. The four native files save
  after two kills and cross the second promotion during playback.
- Mac passed 1,219 headless tests, 613 graphical tests, strict Clippy,
  22 Metal checks, nine screenshot checks, 16 installed client checks,
  six installed joins and 179 installed library checks. The local
  comparison set has 419 files. Mac and Linux ARM64 matched through
  tick 310 on Mare Nectaris, including two host changes.
- [Rules 131 Windows live play](https://github.com/Doridian/Moon2510/actions/runs/52863950881)
  passed with both systems hosting. Check the native jobs separately.

### Translucent factory lights at rules 131

- [Installed textures](src/display/models/sheet.rs) retain the first
  image's unlit and alpha flags. The [model pass](src/display/gpu/model.rs)
  draws complete light cards after opaque objects and excludes those
  surfaces from the shadow pass. Construction and preview masks remain.
- All 22 Metal checks, strict Clippy and the installed ED, LC and UCS
  factory checks passed. Compare the same tick-zero Aegean Sea replay
  with `--perspective 0 --camera 46 163 3 --no-hud` and replacement packs
  disabled. In a 1280 by 768 readback the update changed 47 pixels in
  the row of three factories.

### Recovery refusal details at rules 131

- [Recovery](src/peer/recovery.rs) reports a reserved or duplicate
  slot, incompatible history or missing common checkpoint. Successful
  handshakes have the same wire format.
- Mac passed 64 peer tests, 20 integration checks and strict Clippy.
  [Lobby tests](src/peer/tests/recovery_lobby.rs) include a fragmented
  request, a legitimate retry and identical playback of a host bot’s
  turn after rollback.

### Optional live effects at rules 131

- Use `--features sound` and `--sound "$WD"` as in the
  [client guide](README.md#combat-sounds-in-the-window). No archive
  or device is required on a peer that leaves sound off. The
  [presentation gate](src/display/effects/presentation.rs) runs only
  for a newly displayed tick. Keep queue writes nonblocking.
- Mac passed strict Clippy, 1,205 headless tests, 600 graphical tests
  with sound disabled and 609 with sound enabled, 21 Metal checks,
  nine screenshot checks and the installed effects decoder.
  [Linux CI](../.github/workflows/rust.yml) sets ALSA to a null
  device for the callback test. That test and the 22 focused audio
  checks passed locally in Linux ARM64 Docker.
- Mac speaker playback remains unverified. CoreAudio opened a 48 kHz
  stereo stream here without requesting samples. The built-in player
  timed out on a silent file too. Try `cargo test --locked --features sound --bin moon2510 silent_output_device_consumes_cues -- --ignored`
  on a Mac with working audio. It uses digital silence.
- All 411 native Windows and Linux files from [4fa561b0](https://github.com/Doridian/Moon2510/actions/runs/52861553520)
  matched the local Mac set at rules 130. The hosted Mac job was
  superseded on that run.
- [C++ rank boundary report](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8238270780)
  covers the 1,020th hostile kill. Keep ranks within 0 through 8
  when implementing promotions. The issue was verified by inspecting
  the C++ loop and installed thresholds, without a full match.

### Chasing a moving target at rules 131

- Explicit attacks keep a pending target check during a short retreat.
  [Chase tests](src/world/firing/chase_test.rs) save on tick 5 when the
  gun has one tick of reload and six ticks left on its target check.
  The runner returns on tick 7 and the next round fires on tick 12.
- Run `MOON_TEST_OUTPUT=verified cargo test --locked --lib firing_chase_interchange`
  in a clean output directory. The four new `chase` files join the
  [native comparison](../.github/workflows/rust.yml). Snapshot tests
  reject a fresh or impossibly distant chase, a live beam and a guard
  retaining a lost target.
- Mac passed 1,203 headless tests, 598 graphical tests, strict Clippy,
  21 Metal checks, nine screenshot checks, 179 installed library checks,
  12 installed client checks and six installed joins. The local native
  set contains 415 files. Check Actions for other systems.

### Direct fire on aircraft and manual lobby fallback

- [Shot endpoints](src/display/scene.rs) follow visible units, including
  stationary aircraft sharing a tile with a ground vehicle. The last
  tick carries the actual intercepted unit ID for drawing only. Keep
  the tile fallback for casualties, buildings and unassigned impacts.
  The area blast now records its source so later traces stay aligned.
- A custom save can have an idle machine with no player. Keep these
  saves on manual joins. The automatic seat mask assumes a complete
  roster. Run `cargo test --locked --features graphics sparse_shared_save`
  for the terminal and graphical hosts.
- Mac passed both sparse lobby checks, the direct shot placement
  and interception tests, two installed aircraft checks and strict Clippy.

### Windows live test at rules 130

- [Windows CI](../.github/workflows/rust.yml) runs two native MSVC
  peers and two Linux musl peers under WSL 1, all over loopback.
  The [harness](tests/live_docker.py) switches hosts twice and
  checks the same files and traces as the Docker Desktop matches.
  It covers both a fresh opening and a shared tick 15 checkpoint.
- The Mac client and the static x86-64 musl build on emulated
  Linux passed the repair match through tick 145. Mac and Linux
  ARM64 also passed after the harness changes.
- [Native MSVC and WSL 1 at 6545bf09](https://github.com/Doridian/Moon2510/actions/runs/52862269426/job/163646569754)
  matched to tick 145 from the save and 225 from a fresh start. Each
  had three concurrent guest assignments and host changes 0 → 3 → 2.
  The Linux processes share the Windows kernel. A different physical
  Windows host over a LAN remains a separate check.
- The rules 129 Windows and Linux sets matched all 407 files
  generated on this Mac. Regenerating the rules 130 set after
  the shared lobby work preserved all 411 files.

### Shared save previews at rules 130

- Use `join ADDRESS --from-host --load FILE` or F on the loaded guest
  form. Both verify the same save, terrain and tick before admission.
  The graphical form keeps the checkpoint it displayed even if its
  file is removed. Recovery still requires explicit seats.
- [Admission tests](tests/join_settings.rs) reject a different command
  history at the same tick, then admit two guests and compare against
  an uninterrupted demo. [Settings](src/peer/settings.rs) keeps the
  fresh wire format and uses flag 8 for a saved tick instead of a seed.
- [Preflight](src/recovery_file.rs) checks Unicode name collisions for
  the record, saves and rotating temporary file before network setup.
  The checks leave existing files alone.
- The four-peer factory match on Mac and Docker Linux ARM64 and the
  repair match on Mac and emulated Linux x86-64 both passed with three
  simultaneous guests loading their own saves. Two later host changes
  used recovery files. All traces and files agreed through ticks 3,215
  and 145 respectively.
- Mac passed strict Clippy, 1,197 headless tests, 596 graphics tests,
  21 Metal checks, nine screenshot checks, 12 installed client checks
  and six installed joins.

### Visible shield hits at rules 130

- The [shield rim](src/display/scene/shield.rs) follows the visible
  unit for six ticks. A break produces eight arcs. Observation history
  resets on gaps in sight, changes of owner or viewer and skipped ticks.
- [Presentation tests](src/display/shield_test.rs) fire three rounds
  at a 15-point shield. The Metal check compares a continuous observer
  with a new observer at the same displayed tick and checks the save
  after redrawing. Draw the rim above symbols so the hull cannot hide it.
- Mac passed 591 graphics tests, 21 Metal checks and strict Clippy.

### Surface firing lanes at rules 130

- [First contact](src/world/screen.rs) now tests terrain between
  occupied cells on imported skirmish maps. Deck heights participate
  in the terrain checksum. Keep bridge name and orientation local.
- Run `cargo test --locked --lib traced_fire_interchange` with a fresh
  `MOON_TEST_OUTPUT` directory to generate `screen` and `ridgefire`.
  The latter saves with a blocked gun, moves the target out of cover
  and checks the first retry. With the same directory, run
  `cargo test --locked --features graphics --bin moon2510 friendly_cover -- --ignored`
  to check both clients.
- [Bot detours](src/skirmish/targeting/ridges.rs) need a known route
  and a currently visible firing line. A slow vehicle may temporarily
  leave range. The fogged channel test covers a closer enemy on a
  different bank. Assuming an unseen crossing can strand the gunner.
- Verified 1,190 headless tests, 587 graphics tests, 20 Metal checks,
  nine screenshot checks, 12 installed client checks, six installed
  joins, strict Clippy and the 411-file Mac replay set. All 179 installed library checks passed
  again after the channel routing correction. Live Mare Nectaris on Mac and Docker Linux
  ARM64 and emulated x86-64 matched through tick 310 with host changes
  at ticks 40 and 80.

### Switching installed factory designs at rules 129

- Start with `--factory-design` and a nonempty proper subset in
  `--factory-slots`. Use D in the window or `design UNIT alternate`
  and `design UNIT default` in the terminal. Commands 32 and 33
  select an explicit product. The opening mask stays fixed.
- [Production](src/world/production.rs) tracks ordered and launched
  vehicles separately for each design. Check the mixed production
  tests, [split snapshots](src/world/snapshot/split_tests.rs) and
  [dead launcher test](src/world/projectile/builder_test.rs) when
  changing refunds, work time or projectile validation.
- [factoryexchange](src/world/tests/factory_exchange.rs) restores
  an in-progress purchase at tick 15 and resumes at tick 20 with
  the first tank alive. It switches back, launches the other design
  and verifies both weapons, credits and order sequences.
- The four-peer [Docker check](tests/live_docker.py) with `--factory "$WD"`
  passed on Mac with Linux ARM64 and emulated Linux x86-64. It starts
  at tick 2,905 with one tank of each design. The first host switched
  back and bought another tank. Recovery moved the host to slots 3
  and 2 at ticks 2,945 and 2,985. All replays, traces, saves and
  recovery files matched through tick 3,215.
- Mac passed 1,174 headless tests, 585 graphics tests, 20 Metal checks,
  nine screenshot checks, 179 installed library checks, 12 installed
  client checks, six installed joins and strict all-target Clippy.
  The local comparison set contains 407 files. The installed opening
  kits each cost 600, so synthetic tests cover unequal prices.
- Windows and Linux outputs for
  [e0da83ed](https://github.com/Doridian/Moon2510/actions/runs/52855433364)
  matched all 403 files generated locally on Apple silicon at rules 128.

### Placement lobbies at rules 128

- Host and guests can use `--placements "$WD"` with a pinned mission.
  The setup screen and `join --from-host` can search with `--browse`.
  Setup counts usable owners and displays a vehicle marker for a side
  without a factory. A stale or mismatched opening cannot claim a slot.
- The optional lobby query adds map type 6, keeping the existing
  66-byte reply. No path or mission name travels between machines.
  Explicitly request placements on each side. A saved game already
  contains its roster.
- All six installed joins, three placement and setup checks, strict
  Clippy, 1,164 headless tests, 583 graphics tests, 20 Metal checks
  and nine screenshot checks passed on Mac. The four-peer
  `--mare "$WD"` test matched through tick 310, with host changes
  at 40 and 80 and a fifth side run by the current host. Tested
  Mac with Docker Linux ARM64 and emulated Linux x86-64 using the
  base Levels.wd and Parameters.wd. The repair test also passed.
- Downloaded the Windows and Linux outputs from
  [rules 127](https://github.com/Doridian/Moon2510/actions/runs/52854172771).
  All 399 files per platform matched the local Mac set.

### Consistent team colors at rules 128

- Player 2 had gold markers and green stripes on the LCUMO1.
  Apply the HUD color to the two team palettes while preserving
  shade, wear and alpha. Basin uses the same path exactly once.
- The installed LC vehicle and factory test and synthetic 16-player
  palette test passed. At tick 50 of the same Aegean Sea recording,
  P2 and P3 show their own colors. The P2 trace and final save
  matched the original. Strict Clippy, 582 client tests, 20 Metal
  checks and nine screenshot tests passed.

### Concurrent joins at rules 128

- Implicit `join --from-host` now retries originally open seats only on
  an explicit occupied-seat response. A successful join prints its
  assigned slot to stderr. The protocol remains TCP 9.
- All five `host_settings::tests` cases passed. A competing guest
  claims P0 between query and admission, with P1 a bot and P2 host.
  The new guest joins P3, gives P0 100 credits and advances only P3's
  sequence. The host, guest, replay and recovery file agree. The
  other tests protect fixed seats and changed or exhausted previews.
- `python3 -I tests/live_docker.py --auto-join` passed with Mac and
  Docker Linux ARM64, then with emulated Linux x86-64. Three guests
  took seats 2,1,3 and 3,1,2 respectively. Both matches recovered at
  ticks 40 and 80 and finished at 225 with identical outputs across
  peers. Strict Clippy, headless tests, 581 graphics tests, 20 Metal
  checks, nine screenshot tests and four installed joins passed.

### Firing lanes and factory orientation at rules 128

- The general skirmish bot can switch to a clear shot, or move one
  visible tile to open a firing lane. It was also dropping the last
  pulse of a beam when a closer contact appeared. See the restored
  engagements in `skirmish::targeting`.
- The renderer fits fixed models at their placed angles. On Aegean
  Sea, LC factories face west and the southern UCS factories face
  south. Both survived a tick 50 replay with a matching trace and
  final save. Surviving custom factories keep their art even after
  all original profiled vehicles die. Island draw rules are unchanged.
- The full headless suite passed 1,156 checks. Strict Clippy, 576
  client tests, 20 Metal checks, nine screenshot checks, two installed
  placement checks, eight installed client checks and four installed
  joins passed. Live four-peer repair and rocket tests matched through
  tick 145 on Mac with Docker Linux ARM64 and emulated x86-64.
- Compared all 395 [rules 126 native artifacts](https://github.com/Doridian/Moon2510/actions/runs/52852462224)
  byte for byte between Windows, Linux and Apple silicon. The
  separate graphics step timed out as documented below.

### Screened beams and patrols at rules 128

- Run `cargo test --locked --lib -- screen beam firing::`. On an
  explicit attack a friendly screen leaves a ten-tick retry without
  ammo debit, reload or unpaid beam pulses. A first-tick retry with
  full ammunition and zero reload must survive a save even if the
  blocker subsequently dies. The forged-reload regression still runs.
- The native `beamcover` case resumes at tick 5, moves the blocker and
  checks the first 72 damage at tick 12, then 72 and 2 at ticks 17
  and 19. Guards and moving groups can choose another clear shot.
- The earlier electric retarget check had placed a second enemy
  directly behind the first. It now tests both an intercepted shot
  and a clear lane, preserving the original reload expectations.
- On Mac the full headless suite, all 179 installed library checks in
  release mode, strict Clippy, 575 graphics tests, 20 Metal checks,
  nine screenshot checks, eight installed client tests and four
  installed join tests passed.

### Cancelling a lobby and rendering placement angles

- The graphical lobby creates recording and recovery files when the
  event loop accepts the connection. Cancelling after the handshake
  used to leave a partial recording and a recovery file. Tests in
  `display::browser::waiting::reconnect` retry with identical paths
  and exercise a file appearing during connection. The terminal
  still opens files before the first turn.
- At tick zero the renderer uses per-unit mission angles for visible
  mobile placements. The installed Mare Nectaris check covers fresh
  and replayed views. Synthetic tests cover one mesh shared between
  units, order precedence and gaps in sight. Buildings still use their
  default rotation.
- Strict Clippy, 575 graphics tests, both installed placement tests,
  20 Metal checks, nine screenshot tests and five standard recovery CLI
  tests passed. These changes preserve rules 127.

### Linked weapons on placement maps at rules 127

- Reproduce with `cargo test --locked --lib linked`, then run
  `cargo test --locked --lib installed_mare_nectaris_links -- --ignored`
  with `MOON_WD` set. Each of the three LCUFG3s has four LCWSR3
  launchers. Each launcher fires two rounds of 20 before defenses.
- The `linked` interchange recording resumes while the rockets are in
  flight. Move the original target away and the replacement tank takes
  eight 9-point hits reduced to 6 each by armor. It ends at 52 HP.
  The separate air weapon still fires a single pair.
- The live `--repair` test also resumes with four linked launchers'
  rockets in flight. The owner can see the gun count in both clients.
  See [drift](DRIFT.md) for the remaining mixed-loadout limits.
- This build passed 1,146 ordinary headless checks, 179 installed
  release library checks, strict Clippy, 571 graphical client tests,
  20 Metal checks and nine screenshot tests. Four live peers on Mac
  and Docker Linux (ARM64, then emulated x86-64) switched hosts at
  ticks 55 and 95, finishing at 145. Each leg's traces, recordings,
  saves and recovery files matched. Native Windows live play is open.
- On [rules 126](https://github.com/Doridian/Moon2510/actions/runs/52852462224)
  all nine Vulkan screenshot checks passed in 171 seconds. With
  compilation the step took 181 seconds, exceeding its three-minute
  limit and skipping the Xvfb check. Allow five minutes for this step.
- Downloaded both Windows and Linux results from
  [rules 125](https://github.com/Doridian/Moon2510/actions/runs/52850711623).
  Each of the 391 files matched the local Mac set byte for byte.

### Models for vehicles produced during a placed skirmish

The window now resolves each owner's stock tank from the side of their
first supported opening factory in unit ID order. The installed Aegean
Sea test produces vehicles for four owners (UCS, ED, LC, UCS) and checks
fresh and restored games with fog on and off. Run the ignored graphics
tests matching `placement_test` with `MOON_WD` set.

### Restoring the artwork of a placed skirmish

- A replay or restored skirmish can use the mission name to reconstruct
  a local roster. [Roster tests](src/deployment/roster_test.rs) keep the
  opening IDs across movement, damage, casualties and new vehicles.
  Mismatches leave the game playable with tactical symbols.
- The [Mare Nectaris test](src/display/placement_test.rs) checks the
  model geometry, textures and drawn instances of a live five-player
  opening against the replay. Run `installed_mare_nectaris_placement`
  with graphics and `--ignored`. The full installed initial model test
  also passed. To inspect P4, use `--perspective 4 --camera 86 121 3`.

### Electrical damage after hull repairs

- [A tick-16 save](src/world/electronics/tests.rs) rejected by the first
  local implementation now restores. The electronics field covers the
  part of a hit that hull repair has already healed. Dropping one point
  of that excess still fails validation. All 31 electronics checks and
  17 repair checks passed.
- Rules 126 first shipped together with this fix. Skip the intermediate
  local commits `1f951249` and `d77de126` for standalone matches.

### Repair rate in unit details

- Only the owner sees `REPAIR +N/16T` in the terminal and skirmish
  window. This indicates the hull's ability even at full HP. It does
  not predict the next pulse. The three-side ship fixture checks
  owner, ally and opponent with fog disabled.

### Stationary repairs at rules 126

- The installed placement survey found self-repair on 80 of 225
  opening units across 22 of 24 maps with two or more usable sides
  and names that do not start with `!`. Counts depend on installation.
  [Mare Nectaris](src/deployment/repair_test.rs) exercises 29 placements
  including eleven with repair and a save during flight.
- [Repair tests](src/world/tests/self_repair.rs) cover tick 16 before
  a lethal shot, tick 32 on arrival, disablement, HP limits and invalid
  snapshots. The native job compares `repair.rec`, `repair.txt`,
  `repair-mid.save` and `repair.save`. The checkpoint is at tick 15.
- The installed release library suite passed all 178 checks including
  the scripted regression cases.
- `python3 -I tests/live_docker.py --repair` passed on the Mac and
  Linux ARM64. All four peers agreed through tick 180 after changing
  hosts at ticks 55 and 95. Replaying all three legs matched the
  uninterrupted trace and final save.

### Closing during a network turn

- [Close tests](src/display/rescue_test.rs) replay one confirmed turn
  before the next proposal arrives and check that late writes cannot
  modify the file. Closing still skips the final save while waiting.
  A read-only file exercises the flush error path.
- Apple silicon and emulated Linux x86-64 also passed the four-peer
  Docker test on rules 125 with the shared recording handle. Hosts
  changed at ticks 40 and 80. All peers matched through tick 225.

### Selecting a vehicle type

- Double click in a manual skirmish to select matching vehicles whose
  centers are on the board. Hold Shift to add them. Only owned vehicles
  on this layer participate. [Selection tests](src/display/selection.rs)
  cover timing, panning, selection and pending orders. The filter uses
  simulation profiles independently of the selected model pack.
- Rules 125 passed all 177 installed release library checks. The native
  Mac run produced 391 comparison files including the new guard replay.

### Heat on visible models

- Finished models turn redder near the thermal limit for their owner.
  The [offscreen test](src/display/gpu/heat_test.rs) draws two instances
  of the same mesh under linear and sRGB output. It checks that heat
  changes only red on the correct hull, clears on the next cool frame
  and stays off previews and construction sites.

### Guard, attack-move and patrol targeting at rules 125

- [Target selection](src/world/firing.rs) now measures targets in half
  tiles like firing range. Keep valid firing cycles and resolve true ties
  by unit ID. The change can alter damage and casualty order.
- [Order tests](src/world/advance_tests.rs) check both spawn orders on
  ties and a diagonal that looks nearer in grid steps. The [interchange
  test](tests/advance.rs) records `guard.rec`, `guard-mid.save` and
  `guard.save` for replay and recovery across native platforms.
- At `ed0aa994`, [the four-peer test](tests/live_docker.py) passed on
  Apple silicon and Linux ARM64 through tick 225. All three host legs,
  traces, replays, saves and recovery files matched.

### Orienting ridge textures

- Uniform rock tiles turn with the high edge in installed terrain.
  [Tests](src/display/terrain.rs) cover peak ties, clockwise wraparound,
  flagged variants and fallback, and a hidden peak before and after
  scouting. This changes presentation only.

### Local control after a multiplayer save

- Use `play --load FILE --slot N` with the original terrain flags to
  resume a skirmish as a saved player. The default remains P0. The
  window's setup screen already has a side selector.
- [Local slot tests](tests/local_slot.rs) check that P3 can pause its
  own production while allied units remain outside its control. Invalid
  slots and scripted saves reject the override.

### Resuming a Flat map from the skirmish window

- A windowed guest could fetch a headless host's default Flat map but
  the next skirmish window assumed Arena on load. With no map specified,
  setup now checks the terrain ID and restores Flat or Arena. An explicit
  `--arena` still rejects a Flat checkpoint. Fresh games still open Arena.
- [Setup tests](src/display/browser/setup/saved.rs) open saves and
  recovery bundles for both maps with three players, teams and fog.
  The resumed game must reproduce the full saved state.

### Camera views in manual skirmishes

- Store two fixed views on each layer with Ctrl or Command and either
  bracket. Tap the bracket alone to return, even after tracking a vehicle.
  The position uses the visible frame between turns. Recall ends tracking
  and preserves selection, pending orders and undo history.
- [Navigation tests](src/display/scene/navigation.rs) cover the two layers,
  empty slots, moving units, help and automatic play. Views stay in the
  window. They never enter saves, replays or network messages.

### Repeatable live host changes at rules 124

- From `rust/`, [run the four-peer test](tests/live_docker.py) with
  `python3 -I tests/live_docker.py` and Docker Desktop. See the
  [client guide](README.md#live-play-across-operating-systems).
  The script uses generated Arena data and release binaries.
- At `1295ed98` Apple silicon played against Linux ARM64, then against
  emulated Linux x86-64 with `DOCKER_DEFAULT_PLATFORM=linux/amd64`.
  Both matches switched hosts on ticks 40 and 80 and ended at 225.
  All peers matched on every trace, recording, save and recovery file.
  Both platforms replayed each leg. The uninterrupted game matched the
  combined trace and final save. Live Windows coverage is still open.

### Fogged orders at rules 124

- The local order planner uses the displayed tick for target sight,
  direct harvesting and construction checks. Human mine hints consider
  only visible ore with known corners. Bot and execution rules stay
  unchanged. Tests cover enemy movement in both directions across a
  sight boundary, a confirmed casualty, a four-cell construction mask,
  a real right-click during movement and a terminal harvest probe.
- Strict Clippy, 1,116 headless tests, 558 client tests, 19 Metal
  checks and nine screenshot checks passed.
- All 388 rules 123 files from Linux x86-64 and Windows MSVC matched
  the local Mac. The [hosted comparison](https://github.com/Doridian/Moon2510/actions/runs/52843792917)
  passed including replay of mixed native recovery files.

### Mirrored terrain and rules 124 verification

- The [terrain test](src/display/terrain.rs) checks every ordered pair of
  texture and cell keys with the same canonical corners. Before the fix
  6,048 of 28,344 failed. All pass with reflection after rotation.
  Compared Every Army at tick 7, camera (32, 19), zoom 2. The sand and
  gravel edges near the eastern deposit now meet.
- Strict Clippy, 556 client tests, 19 Metal checks and nine screenshot
  exports passed. The prior [rules 122 comparison](https://github.com/Doridian/Moon2510/actions/runs/52843029996)
  also passed the hosted mixed replay and recovery step.
- At `89b4b7e2` all **177 installed library checks passed**.
  Four live local TCP peers on macOS and Linux ARM64 matched the
  uninterrupted fogged team run through tick 225, including saves
  and replays. Hosting moved Mac to Linux at 40 and back at 80.
  All 386 headless Linux ARM64 files matched the Mac byte for byte.
  The Mac also produced the two graphical checks `presented.txt`
  and `rescue.resume`. Native Windows live play remains untested.

### Keep painted rough timing in skirmishes at rules 124

- Rules 123 passed 173 of 177 installed library checks. The four
  affected missions now pass with and without fog. Separate release
  tests checked all four against the installed scripts. ED8 also
  passed [three-peer recovery](tests/recovery_cli.rs) across the first
  center transfer at tick 56,105. See [drift](DRIFT.md) for results.
- Strict Clippy, 1,111 headless tests and 555 client tests passed.
  Recheck the optional installed sweep after shared movement or
  combat changes with `MOON_WD` set to the local archive directory.

```sh
cargo test --release --locked --lib -- --ignored installed_
cargo test --release --locked --bin moon2510 -- --ignored installed_verify_ed6 installed_verify_ed8 installed_verify_lc8 installed_verify_lc10
cargo test --release --locked --test recovery_cli installed_ed8_capture_recovery -- --ignored
```

### Minimap cliffs at rules 123

- The board, terminal and minimap share [known cliff checks](src/world/tile_travel.rs).
  Fine runs preserve narrow ridges and channels inside a single fog cell.
  The [minimap tests](src/display/scene/minimap) exercise scouting,
  withdrawal, two-tile ridges and clipping at three window scales.
- Strict Clippy, 1,111 headless tests, 555 client tests, 19 Metal checks,
  nine screenshot tests and 18 terrain checks including the installed
  water sweep passed. Reviewed a tick 7 Metal frame on Every Army.
- The 384 files produced locally for rules 122 matched the corresponding
  Windows MSVC and Linux x86-64 outputs byte for byte.
- The optional installed assault sweep exposed differences in ED6, ED8,
  LC8 and LC10. Keep the victory, fog, restoration and capture checks
  intact while investigating. Additional campaign coverage stays deferred.

### Live skirmish controls at rules 123

- Confirmed game state gates input. The displayed tick controls the
  HUD, idle selection and pending Hold marker. The live tests check
  the actual command and turn buttons throughout a final turn.
- Strict Clippy, 552 client tests, 19 Metal checks and nine screenshot
  tests passed. The [selection regression](src/display/selection.rs)
  checks Hold and an explicit attack-move to the same destination
  across an undo and the rest of the animation.

### Script deployment recovery and rules 123 cross-play

- A [raw scripted roster](src/world/tile_travel_test.rs) now retains
  scenario tag 45 even on a flat map. The regression saves after five
  ticks, then checks each snapshot through shore and deck arrivals.
  The public session constructor rejects an unbound roster. UCS2
  binds the defense objective as part of session creation.
- Strict Clippy, 1,111 headless tests, ten UCS2 checks, 32 deployment
  checks and the installed mission and terrain sweep passed.
- At `63e02f06`, four local TCP peers running macOS and Linux ARM64
  in Docker played a fogged team match. Hosting moved from Mac slot 0
  to Linux slot 3 at tick 40, then Mac slot 2 at tick 80. Traces,
  replay and final saves matched the uninterrupted run at tick 225.
  All 28 Linux movement, handoff and firing files matched the local
  Mac files. The [hosted run](https://github.com/Doridian/Moon2510/actions/runs/52843792917)
  covers x86-64 Windows and Linux as well as the Mac.

### Skirmish deck and shore travel at rules 123

- Strict Clippy, 1,110 headless tests, 549 client tests, 19 Metal
  checks, nine screenshot tests and 32 deployment checks passed.
  Installed data covered 149 mission pairs, 131 resumed skirmishes,
  103 deployments and 220 builder openings.
- The [crossing test](src/interchange/deck.rs) checks a normal step,
  a shore step, five deck steps and another normal step. The preview
  and simulation agree on 40 ticks. At tick 15 the vehicle has spent
  nine ticks on a 13-tick shore step. It restores with all nine.
- [Travel data](src/parameters.rs) and [world snapshots](src/world/snapshot.rs)
  validate all four land timings against the diagonal limit. The
  movement and firing CI cases now include four `deck` files.
- Rules 121 passed the full [native comparison](https://github.com/Doridian/Moon2510/actions/runs/52839780479)
  at `a66ed314`. The [rules 122 run](https://github.com/Doridian/Moon2510/actions/runs/52843029996)
  covers slope movement and fog fixes.

### Planning orders into fog

- Strict Clippy, 1,108 headless tests, 549 client tests and 19 Metal
  checks passed. The order planner changes local feedback only.
- [OrderPreview](src/world/planning.rs) checks a private copy against
  the displayed sight boundary. Unexplored ground can receive a
  tentative move, attack-move, waypoint, patrol or rally point.
  The [formation planner](src/skirmish/formation.rs) keeps visible
  traffic and avoids disclosing the rest of a partially seen building.
- [Window tests](src/display/scene/blind_test.rs) compare a hidden peak
  with flat ground for one and two units. The clicks produce identical
  commands. After confirmation the invalid commands consume their
  sequence numbers and preserve the previous orders. A restored game
  matches the saved bytes. [Terminal tests](src/terminal/fog_tests.rs)
  also cover validation of duplicate stops and zero-length patrols.

### Fog at a cliff edge

- [Terminal views](src/terminal/fog_tests.rs) of two maps with a
  different unseen peak render identical bytes until a scout sees the
  last corner. After the scout withdraws, the cliff remains marked.
  The window terrain, cliff faces and terminal use the same
  [corner check](src/world/tile_travel.rs).

### Dry slope timing at rules 122

- Passed strict Clippy, 1,103 headless and 544 client tests, 19 Metal
  checks, nine exports and 32 installed deployments. Of 4,152 units
  and factories in 103 deployments, 46 started with a different dry
  departure time, up from 12. The archive sweep checked 149 pairs and
  resumed 131 skirmishes. All 220 supported builder openings passed
  the tick 2,500 income, power and recovery checks.
- [Classify](src/land/cliffs.rs) complete dry cells on imported maps
  before planning. Skirmish movement and Alt inspection share the
  rough departure time for rises 94–179. The test covers every rise
  from 0 to 180 in all four corner orientations, plus a deck and shore.
- The first [checkpoint test](src/interchange/slope.rs) exposed a
  validation error. The loader checked progress while assuming script
  placement. It now checks after decoding the scenario. A vehicle
  12 ticks into a 13-tick step restores correctly on a rise of 94.
  The same world data fails on a rise of 93.
- With `MOON_WD` set, run `cargo test --locked --lib installed_every_army_slope -- --ignored`.
  The EDUST1 leaves (53,39) after 14 ticks, including a save at tick
  13. The [test](src/world/slope_test.rs) reads the map and PAR data
  directly from the local archives. Its flat time is 12 ticks.
- For rules 121, all 380 files from the Windows MSVC and Linux x86-64
  jobs at `a66ed314` matched each other and a local Apple silicon build.

### Route previews at rules 121

- Hold Alt or Option while aiming a single attack-move or patrol.
  [Tests](src/world/path/preview_test.rs) compare all six steps of
  the ship's 45-tick crossing with movement. The preview also covers
  an explored but currently hidden guard, a missing corner and a
  gap in explored terrain. The renderer clips the arrows around the
  minimap and the status bars. No simulation version change.

### Live host changes at a66ed314

- Two macOS and two Linux ARM64 processes played 2v2 over TCP on
  one Apple silicon machine using Docker Desktop. Host slot 0 on
  macOS ran ticks 1–40, slot 3 on Linux ran 41–80 and slot 2 on
  macOS finished at 225. Saves, recordings, recovery files and
  traces matched across peers for every leg. Replaying on both
  operating systems matched the uninterrupted game and final save.
- Reproduce with `--arena --teams 0,1,0,1 --fog --seed 12 --auto`.
  Use `--turns 8` for each of the first two legs, then `--turns 46`.
  Supply per-peer `--trace`, `--autosave`, `--record` and `--save`.
  Resume from each peer's file with `--arena --recover` and change
  `--host-slot` on every peer. A live native Windows game is still open.
- The ARM64 Linux build separately matched all 20 local Mac files
  generated by the movement and firing tests. The hosted x86-64
  Linux and Windows builds are covered by the
  [rules 121 workflow](https://github.com/Doridian/Moon2510/actions/runs/52839780479).

### Destination warnings at rules 121

- A red X and a message flag blocked terrain and zero-length patrols
  for an individual vehicle. The [tests](src/display/scene/advance_test.rs)
  distinguish the displayed sight boundary from the confirmed position.
  The [command bar tests](src/display/scene/commands.rs) check both
  markers on land and water and confirm that aiming sends no orders.
- The terrain readout passed 1,095 headless and 538 client tests,
  19 Metal checks and nine exports. The same 40 local files matched
  the rules 121 build without the readout. The destination warning
  brings the client total to 541 passing tests.

### Ship handoff at rules 121

- [The TCP regression](src/interchange/timing/handoff.rs) starts from
  the opening of `depth.rec`. The guest sends the move and becomes
  host with a checkpoint five ticks behind. Both peers recover tick
  40 with three ticks of progress on the last diagonal, replay ticks
  41–45 and match the original arrival save. Passed on Mac loopback.
- Generate `timed_movement_interchange` with `MOON_TEST_OUTPUT` set,
  then run `cargo test --locked --lib depth_handoff_interchange -- --ignored`
  with the same directory. CI also rotates the source builds for the
  opening, checkpoint and reference files. These are local sockets.
  A live connection to native Windows remains open.

### Terrain inspection at rules 121

- [Alt or Option](src/display/scene/commands.rs) shows straight and
  diagonal departure times for one armed skirmish vehicle. The
  [terrain query](src/world/tile_travel.rs) checks ownership and all
  four explored corners. It ignores traffic. Dragging, panning and
  the minimap suppress the readout.
- The [fog test](src/world/path/timing_test.rs) compares an unseen
  guard with clear terrain through tick 13. The guard stops the
  third step at tick 14. A visible guard changes the very first step.

### Skirmish route costs at rules 121

- Passed strict Clippy, 1,091 headless tests, 536 client tests,
  19 Metal checks, nine exports and 32 installed deployments. The
  archive sweep checked 149 pairs and resumed 131 skirmishes. All 220
  supported builder openings ran to tick 2,500 with income and five
  powered buildings for each of 655 players.
- [Search](src/world/path/timing.rs) shares the actual departure times,
  terrain and occupancy rules with movement. Equal times favor fewer
  steps. Equal step counts use the existing direction order. No route
  cache or floating-point state enters a save.
- The [dry crossing](src/world/path/timing_test.rs) takes the direct
  path at 17 or 18 ticks and detours when the direct cost rises to 19.
  A guard beside the northern diagonal forces the southern route.
  [The ship fixture](src/interchange/timing.rs) reaches its destination
  in 45 ticks via shallow water, compared with 60 straight across.
  `timed_movement_interchange` now generates the four `depth` files.
- The hovercraft on Arena reaches (12,4) at tick 40 via the north
  shore. Its old direct route took 47. The invalid checkpoint tests
  now restore one tick before completing the 17-tick diagonal.
- [Rules 120 at 4b9a0778](https://github.com/Doridian/Moon2510/actions/runs/52836961103)
  passed graphics and produced 376 identical Linux and Windows files.
  All 28 corresponding local Mac files matched, including the terrain
  and firing recordings. The full hosted Mac job was queued.

### Friendly cover warnings

- The [combat trace](src/world/screen.rs) also drives the owner-only
  gold X and terminal warning. Tests use two identical views with and
  without a hidden enemy, an explored gap, partial building contact and
  a teammate moving out of the way. No additional state is exchanged.
- The [native job](../.github/workflows/rust.yml) uses the same
  `screen-mid.save` to test the terminal and the window. To repeat
  locally, generate the firing fixture below, then run
  `cargo test --locked --features graphics --bin moon2510 friendly_cover -- --ignored`
  with the same `MOON_TEST_OUTPUT`.
- Local tests passed strict Clippy, 1,086 headless tests, 536 client
  tests, 19 Metal readbacks and nine exports. All 16 files from the
  firing, rough ground, cliff and travel fixtures matched `4b9a0778`.

### Construction openings after blocking cliffs

The release check in [builder_saves.rs](tests/builder_saves.rs) ran
76 two-player, 73 three-player and 71 four-player openings to tick
2,500. All 655 players had income and five powered buildings. All
220 saves reloaded. Compared with `702fc419`, four configurations lost
their required space. See [the affected maps](DRIFT.md#construction-openings-on-cliff-maps).

### Ground fire through occupied cells at rules 120

- The installed catalog has 41 ordinary kind 4 mounts including EDWCA1
  and EDWCH1. Their [snapshot kind](src/world/snapshot.rs) now survives
  independent of artwork and local parameter files. Only surface
  skirmish fire between grounded units uses the new collision check.
- [Tests](src/world/screen_test.rs) check ally and team cover, reversed
  spawn order, the off-center wing of a building, ammunition and
  reload. The [native matrix](../.github/workflows/rust.yml) exchanges
  `screen.rec`, both saves and all ticks. Save at tick 5 behind a
  teammate. At tick 12 an enemy intercepts. At tick 23 the original
  target takes the next volley. Reproduce with a fresh
  `MOON_TEST_OUTPUT` and `cargo test --locked --lib traced_fire_interchange`.
- Local Apple silicon passed strict Clippy, 1,083 headless tests,
  536 client tests, 19 Metal checks, nine exports and 32 installed
  deployments. The mission smoke test resumed 131 skirmishes. Network
  join, abort and recovery checks passed. Native CI for rules 120 is
  still required.

### Blocking dry cliffs at rules 119

- [Imported terrain](src/land/cliffs.rs) now blocks dry cliffs for
  skirmishes. A two-tick crossing on Every Army from (30,19) to (32,19)
  became a four-tick detour via (31,18). The [renderer](src/display/scene/ground.rs)
  draws rocks only after the viewer knows the four corners. Metal
  captured the area at tick 10 and matched the 30-tick replay and save.
- A trial applying the same rule to campaign maps broke four scripted
  openings. The [campaign deployment path](src/deployment.rs) keeps its
  prior placement rules. Snapshots recheck skirmish terrain once the
  scenario is known. Session loading rejects an unbound campaign roster.
  See [DRIFT.md](DRIFT.md#dry-cliffs-on-imported-skirmish-maps-at-rules-119).
- [Native comparisons](src/interchange/cliffs.rs) now include a cliff
  route and a mid-detour checkpoint in the existing
  `timed_movement_interchange` job. Tests also cover a factory wing, a
  bridge over blocked terrain, a rejected replacement order and a
  diagonal shortcut through a blocked corner.
- Local checks passed strict Clippy, 1,073 headless tests, 536 client
  tests, 19 Metal readbacks, nine exports, all 32 installed deployment
  tests and five installed network checks. Resumed 131 skirmishes.
  The 103 deployments still contained 4,152 units and factories.

### Terrain-dependent movement at rules 118

- The [movement code](src/world/travel.rs) charges the departure tile.
  The [snapshot](src/world/snapshot.rs) binds both timings before the
  first order. Half-finished steps use the same terrain after recovery.
  The [drift log](DRIFT.md#rough-ground-travel-at-rules-118) records
  remaining terrain differences.
- The native matrix now compares `rough.rec`, both saves and a tick
  trace in addition to `travel`. The new case saves at tick 15 during
  a 19-tick diagonal. The normal diagonal takes only 13 ticks, so the
  test catches restore code that assumes the base speed. Reproduce
  with `MOON_TEST_OUTPUT` set to a fresh directory and
  `cargo test --locked --lib timed_movement_interchange`.
- Local installed smoke checks read 149 map pairs and 5,858 bridge
  tiles, resumed 131 skirmishes and checked 4,152 units and factories in
  103 deployments. Twelve units began on tiles with altered timings.
  Host recovery, map selection, factory handoff and the eight focused
  graphical checks passed. macOS passed strict Clippy, 1,068 headless
  tests, 534 graphical client tests, 19 Metal checks and nine exports.
  Run export tests separately from headless CLI builds sharing a Cargo
  target directory. A simultaneous headless build overwrote the binary
  during the first export run. The [rules 118 run](https://github.com/Doridian/Moon2510/actions/runs/52834291031)
  produced 368 identical Windows and Linux files. All 20 corresponding
  local Mac artifacts matched byte for byte, including the rough-ground
  recording, 40 tick hashes and both saves. Hosted Mac was queued.

### Comparing factory vehicles in setup

- The [comparison table](src/display/browser/setup/products_view.rs),
  command line and factory HUD share the same weapon and hull values.
  The installed opening pair has whole-tile ranges. Synthetic coverage
  also checks half tiles, equal keys, reversed sorts and focused rows.
- [Model previews](src/display/browser/setup/showroom.rs) follow the
  displayed order. Verify with **L** on an installed construction map,
  then **S**, **R** and a click on a vehicle. Check the assigned player
  slots and press **D** to cycle in catalog order. Missing models leave
  the text choice usable. No changes to rules, saves or the wire format.
- macOS passed strict Clippy, 1,062 headless tests, 534 graphics client
  tests, 19 Metal readbacks, nine export tests and eight focused tests
  with local fixtures including host handoff. Rechecked all 60 active
  setup tests after narrowing the column hit areas.

### Same-turn replacement and visible ground losses

- [Window construction](src/display/scene/sites.rs) now previews a
  released site when the builder has a pending cancellation. The
  fogged team test spends all spare credits first, exercises refund,
  rebuild and undo, then checks construction progress after submission.
- [Combat history](src/display/facing.rs) tracks visible ground losses
  for [local scorch marks](src/display/scene/damage.rs). The replay
  viewer test also checks that a hidden player sees neither the damaged
  mesh nor the HP bar at the same camera position.
- Reproduce the three-player recording below with
  `--camera 52 10 5 --no-hud --frames 849 938` at 30 fps to keep the
  attacker in frame. Watch the area beneath the destroyed base.
- A Metal readback verifies the scorch at tick 940 against an otherwise
  identical redraw without history. The 270-frame clip and the tick 912
  screenshot gave the same save as the headless 950-tick replay. All
  trace lines matched. Use separate Cargo target directories for parallel
  checkouts to avoid accidentally reusing a binary from a different tree.
- Mac passed strict Clippy, 1,061 headless tests, 530 graphical client
  tests, 18 offscreen checks, nine exports and both built-in and installed abort and
  rebuild tests. The native presented-tick check and four installed
  construction and visibility checks also passed.

### Installed damage sheets

- Mac passed strict Clippy, 526 default graphics tests, nine exports
  and 103 additional display checks with Metal, MOON_WD and the native
  interchange fixtures. Only the documented campaign journal case was
  excluded from that display run.

- [The TEX reader](src/display/models/sheet.rs) validates all images
  and mips, including animation frames it skips. [The catalog](src/display/models/damage.rs)
  resolves optional surfaces only after choosing the intact meshes.
  It shares matching damage images across owners and keeps team-specific
  sheets separate.
- The installed catalog test covers the LC turret building with a
  two-state mount and a four-state shell. The Metal test checks both
  mappings, rejects an invalid stage and reuses the same buffers.
  The Basin screenshot at tick 912 was byte-identical before and after
  this extension. The 950-tick trace and final save still match.

### Basin damage, installed tests and recovery

- The [Basin loader](src/display/models/replacements/basin.rs) shares
  three damaged textures per building across players. The [model pass](src/display/gpu/model.rs)
  splits only the affected surface draws. A test places two copies of
  one model side by side in both framebuffer formats. Another follows
  the third tick of turns 243, 246 and 249 in a three-player match.
- To watch the first base fall, record
  `demo --builders --players 3 --seed 12 --turns 190 --record base.rec`.
  Replay with `--builders --camera 53 9 5 --no-hud --frames 849 938`.
  On Apple silicon all 950 trace lines matched the tick 912 screenshot
  run. The movie, screenshot and original run produced identical saves.
- Native Metal passed 18 offscreen checks. The Mac also passed strict
  Clippy, nine exports, 521 client tests and 1,061 headless tests. The installed
  display run initially passed 95 of 101. Five failed checks now pass
  on rerun with the installed files. They cover product casing, the ED7
  courier model, partial contacts and the clean viewport. The remaining
  [journal failure](DRIFT.md#campaign-journal-regression) is deferred.
- [Recovery rotation](src/recovery_file.rs) checks the previous bundle
  in bounded reads. A loopback guest verifies that an F7 export matches
  its confirmed turn after a replaced autosave stops the host. The CLI
  tests now reserve a fresh directory even after process ID reuse.
  No changes to rules 117, saves, recordings or protocol 9.

### Animated built-in factories

- [The procedural mesh](src/display/models/builders/rig/factory.rs)
  groups slats and lamps separately inside one draw batch. The model
  and shadow passes lift the same vertices. The owner sees eight
  shutter steps and the same production signals as the tactical view.
- Linux passed strict Clippy, 518 graphical client tests, 16 model
  and Vulkan checks and nine export tests. The factory test renders
  two framebuffer formats and checks shutter travel, lamp colors
  and an exact reset. The two-player Arena run matched all 80 trace
  lines and the original save after capturing tick 19.
- To compare the two sides, record `demo --arena --players 2 --seed 12 --turns 16 --record door.rec`.
  Replay with `--arena --no-hud --camera 0 8 5 --frames 8 23` and
  `--perspective 0` or `--perspective 1` using the frame export command
  in the guide. Both views produced identical final saves.

### Fog boundaries, replay controls and archive names

- Terminal and graphical clients share one rule for drawing partial
  buildings. [The same plant](src/terminal/fog_tests.rs) exercises map
  labels, coordinates, graphical picking and shot markers. For moving
  targets, interpolation across a diagonal needs both corner cells in
  sight before and after the step. A hidden corner accepts a move order.
- Enter pauses during the final turn of a bounded replay. The regression
  holds tick 6, resumes to tick 10 and verifies the rest of the recording
  with both HUD settings.
- [Archive ordering](src/archive/library.rs) normalizes WD basenames
  before ASCII folding. The equal-stamp test selects identical terrain
  with composed and decomposed names. Only the ordering keys change.
- Linux passed 1,060 headless tests, 517 graphical client tests, 15
  Vulkan/model checks, nine exports and strict Clippy. The 150-tick
  comparison passed again. [CI on 62e04cb5](https://github.com/Doridian/Moon2510/actions/runs/52806317960)
  passed that check on Linux. Its separate graphics worker timed out
  downloading Mesa. The installer now bounds and retries transfers.

### Comparing the graphical client with the release simulation

- The [native workflow](../.github/workflows/rust.yml) generates
  `verified/presented.txt` alongside `ticks.txt`. To repeat it with
  the three-player release Arena files in `verified/`, enable models
  and run `MOON_TEST_OUTPUT=verified cargo test --locked --features graphics --bin moon2510 native_presented_ticks -- --ignored`.
- At [41c35c8e](https://github.com/Doridian/Moon2510/actions/runs/52808524872)
  Windows MSVC, Apple silicon and Linux x86-64 each passed the test.
  The release and graphical clients agreed on all 150 ticks and the
  final save with different viewports, sides and HUD and model settings.
  All three traces also matched a separate Linux run on Foxcompute.
  The native test builds CPU draw lists. It compares the simulation
  behind each frame. GPU images can vary by adapter and local artwork.
- Xvfb on Linux verified the same paused frame after switching from
  models to symbols and back with F10. The symbol image differed.
  Replay still matched the live host and graphical guest for 160 ticks.

### Direct fire and destruction

- [Kinetic tracers](src/display/art/tracer.rs) have a short barrel
  flash and a tapered hot core near the impact. Electric and thermal
  rays keep their distinct shapes. The ten-tick destruction effect
  adds falling debris and smoke inside the existing symbol bounds.
- Gunfire lights the firing tile once per salvo. The hit shares the
  visibility history used by replay afterglows. Linux passed strict
  Clippy, 514 graphical client tests, 15 Vulkan and model checks and
  nine exports. Two 80-tick Arena exports at different zooms matched
  the headless save and the recording's original save. The closer shot
  used `--arena --camera 26 3 2.7 --no-hud --frames 1 80`.

### Window input and combat identity

- A shot retains the firing unit ID until the end of the frame. Deaths
  identify the occupied slot. [The regression](src/display/facing.rs)
  destroys a tank on a factory exit as its replacement launches. Both
  combatants see a full-size replacement. A distant viewer sees neither.
- After resize, DPI change, lost focus or cursor exit, the game and map
  picker wait for fresh coordinates. A regression verifies the order
  lands on (16,8) after doubling the viewport. F1 in a skirmish replay
  now pauses on the displayed tick and shows the replay controls.
- On Linux, strict Clippy, 1,056 headless tests, 509 graphics tests,
  15 Vulkan/model checks and nine exports passed. Live replay help
  opened and closed at tick 9 before resuming to tick 160. The
  firing and destruction events are temporary. No rules bump.

### Replay window and full-canvas capture

- Start with `replay arena.rec --arena --window --no-hud` or press H while
  watching. The HUD and its click targets disappear together. Wheel zoom
  and middle drag anchor to the full board. Live H still picks the base.
- Linux passed strict Clippy, 506 graphical client tests, 15 Vulkan/model
  checks and nine export tests. [The window test](tests/window.sh) rewound
  to tick 9 and saved three F12 images. The middle image showed the HUD
  and the two battlefield images matched byte for byte. The host,
  graphical guest and replay agreed on all 160 ticks and the final save.

### Native files at rules 117

Downloaded [the three artifacts from 41c35c8e](https://github.com/Doridian/Moon2510/actions/runs/52808524872).
All 364 files per target matched byte for byte, including the new
`presented.txt`. Check each directory with
`cut -d ' ' -f1,2 ticks.txt | cmp - presented.txt`, then run
`diff -rq` on each pair. The [graphics job](https://github.com/Doridian/Moon2510/actions/runs/52808524872/job/163463965656)
also passed the Vulkan, capture, replay export and live Xvfb checks.
The [comparison job](https://github.com/Doridian/Moon2510/actions/runs/52808524872/job/163476486174)
passed with all three builds, including loopback exchanges using the
native TCP streams, recordings and mixed recovery files.
Live cross-OS play with a native Windows machine remains open.

Previously downloaded [the three artifacts from 256c3f2d](https://github.com/Doridian/Moon2510/actions/runs/52798924555).
All 363 files per target matched byte for byte, including `footprint.txt`,
`footprint.rec`, `footprint-mid.save` and `footprint.save`. This comparison
predates the latest display work and the duplicated mesh names in the
fixture. It does not exercise a live Windows host.

### Built-in vehicles, mine and factory

- The [vehicle and building meshes](src/display/models/builders/rig.rs)
  use the same wgpu projection, lighting, shadow and construction code
  as installed models. Each model has a single palette texture. Basin
  now draws every unit and building type in 3D with the repository
  pack. Arena uses the tank and factory. F10 keeps the symbol path.
- The tank muzzle follows the rotating part. Empty and loaded haulers
  have the same bounds. Fog hides loads even from allies. Tests check
  the model indices and the symbols against the same visibility rule.
  The 16-player Arena test checks all 32 initial models.
- To watch the construction sequence, run a graphics build with
  `demo --builders --players 4 --fog --seed 12 --turns 40 --record yard.rec`
  then `replay yard.rec --builders --window --camera 9 9 5`. The four-player
  export test checks every tick and the final save against symbol mode.
- The model and symbol paths agree on cargo visibility. The tank also
  has a loaded model for Arena. The slot tint on the three bundled
  structures comes from the same palette as the vehicles and HUD.
- Linux passed 504 graphics tests, 15 model and Vulkan checks, nine
  export tests and strict Clippy. The 16-player Arena and four-player
  Basin captures matched their original saves. The [live window test](tests/window.sh)
  on Xvfb and Lavapipe matched all 160 ticks between a headless host,
  a graphical guest and replay. Reviewing tick 9 then resuming kept
  the final save identical.
- [The earlier 4d42688c comparison](https://github.com/Doridian/Moon2510/actions/runs/52796548722/job/163436363850)
  passed the Linux and Windows byte and stream checks. The pending
  Apple job was cancelled, so the required three-way check failed.

### Basin without game data

- [Building catalog](src/display/models/replacements/basin.rs) uses the
  repository base, power plant and refinery models for each player. It
  supplies two small generated materials for the parts that normally
  need installed textures. Missing models still use symbols.
- Linux passed 501 graphics tests, 15 filtered checks including the
  Vulkan construction tests, nine export tests and strict Clippy. The
  [Basin CLI test](tests/screenshot.rs) compares the actual four-player
  match with and without art. Tick 125 looks different. All 200 ticks
  of trace output and the final save match.

### Review a fight across the edge of replay history

- [Replay review](src/display/review.rs) keeps a visual state for
  each perspective just before the eight retained turns. One hit
  on tick 1 remains visible after stepping from 50 to 49 to 50 or
  going back to tick 6. The three-player test checks F3, a viewer
  behind fog and expiry at tick 61. Restoring from disk still starts
  a new visual history.
- [Magazine indicators](src/display/art/ammo.rs) distinguish the
  primary gun and separate air defense. Select or hover over your own
  unit at close zoom to see them.
- [Native comparison at 916f9d50](https://github.com/Doridian/Moon2510/actions/runs/52795141867/job/163429148066)
  passed. Downloaded all three directories and independently compared
  359 files per platform. This run predates the footprint fixture.
  At `d5869b97` Linux passed 1,056 headless tests, 496 graphics tests,
  13 Vulkan checks, eight capture tests and strict Clippy.

### Archive directory for gameplay meshes

- [Archive::mesh](src/archive.rs) resolves bare names under `Meshes/`.
  Optional preview art can no longer displace a collision header.
  Linux passed 18 archive tests and the footprint interchange check
  with and without duplicate names, including two invalid plant meshes.
  The fixture still exports the same four files for native comparison.

### Visibility and lighting

- [Health and shields](src/display/art.rs) appear on selection, hover
  and for 60 ticks following a visible decrease. The idle team chip
  remains on models. Hover uses the same hit as the pointer corners.
- [Dry terrain](src/display/scene/relief.rs) shares two rows of corner
  lighting between neighboring tiles. Tests cover a hidden ridge, low
  sun, changing direction, skipped rows and flat shores.
- Linux passed 496 graphics tests, strict Clippy, 13 Vulkan readbacks
  and all eight screenshot and frame export tests. The installed-data
  tests still need the local game.

### Queue order and construction details

- [Queue planning](src/display/scene/builders.rs) preserves the
  confirmed timer and previews work retained or lost by unsent orders.
  The paused production test compares both orders with execution.
- [Welding](src/display/scene/sites/weld.rs) follows the front of the
  amber cross section of an active model at close zoom. The existing
  visibility and owner checks run before any mesh work.
- [Host bot tests](tests/host_bots.rs) now run a real CLI guest
  joining slot 2 while the host removes a bot in slot 15. Linux
  verified the guest rejects the stale settings and leaves no files.

### Factory vehicle inspection

- Hover over **B Add Vehicle** in an installed builder skirmish. The
  [card](src/display/scene/builders/product.rs) gets the weapon and
  hull from [the saved production plan](src/world/construction.rs).
  Only the owner gets a profile. No changes to orders or rules 117.
- `skirmish_factory_design_interchange` checks the restored queue
  against the spawned vehicle, including exact half-tile range, armor
  and rounds per volley. Linux passed this check. The installed
  Every Army test requires local WDFiles.

### Joining the previewed roster

- [Lobby](src/peer/lobby.rs) and [guest](src/peer.rs) now check the
  host bot mask with the turn limit on M25K preview joins. Both **F**
  and `join --from-host` keep that mask separate from the guest's
  controllers. See [behavior and compatibility](DRIFT.md).
- The Linux peer and host-bot tests passed, covering fragmented requests,
  changed slots, retry, timeout and rejection of old preview greetings.

### Overlapping projectile launches

- [Snapshot loading](src/world/projectile.rs) tracks the minimum refill
  time per launcher and mount, oldest shot first. Elapsed time can pay
  down a previous launch before another adds its own cost. For two
  plasma pairs aged 12 and 1 ticks at 40 ticks per round, at least 148
  refill ticks must remain. The old independent check allowed 79.
  A fast magazine that finished refilling between shots still restores.
  Linux passed all eight plasma cases, the 1,052-test headless suite
  and strict Clippy.
- The [native comparison at 40ff003c](https://github.com/Doridian/Moon2510/actions/runs/52792248612/job/163419075392)
  passed, including mixed recovery streams. That run predates the four
  new footprint files and the extra snapshot validation.

### Building headers and combat snapshot validation

- [Archive loading](src/archive.rs) caches the footprint or lookup error
  for each building. A construction recipe reports only the relevant
  failures. The [native fixture](src/skirmish/builders/installed.rs)
  loads different optional meshes, builds a three-cell power plant and
  checks every turn and restore through tick 400. CI now exchanges
  `footprint.rec`, the tick 375 save, the trace and the final save.
- [Beam checks](src/world/firing.rs) validate the earliest possible
  sustained shot and base reload after Stop. [Projectile checks](src/world/projectile.rs)
  account for magazine refill while a projectile remains in flight.
  No rules bump or change to a valid recording is intended.
- Linux passed 1,051 headless tests, strict Clippy, 486 graphics tests,
  thirteen Vulkan checks and eight CLI export tests. The new footprint
  recording passed local replay and restore. Check native CI for the
  first cross-platform comparison containing these four files.

### Three-dimensional construction progress

- For a fully visible owned site, the [shader](src/display/gpu.rs)
  reveals the texture from the bottom of the model upward. A narrow
  amber band traces the cut. The [site overlay](src/display/scene/sites.rs)
  keeps the outside rim and hides the bar in HUD-free exports. An active
  preview leaves the center of a single-tile model clear.
- Strict Clippy, 486 graphics tests, thirteen Vulkan checks and eight
  export checks passed on Linux. The fin readback checks 25%, 50% and
  75% completion in linear and sRGB formats. Basin HQ readbacks matched
  the same transform at preview, halfway and completion. The factory test
  covers tick 29 while the confirmed world has finished tick 30.

### Repository model check on Vulkan

- [HQ placement test](src/display/models/preview_test.rs) pairs the
  repository ED headquarters mesh and PNGs with the synthetic Basin
  skirmish. It checks the preview pixels, confirms the save stayed
  unchanged while hovering, then issues a real construction order and
  checks the finished base at the same transform. No installed archives
  are required. Run the ignored `offscreen_triangle` suite from a checkout
  with `art/models` present. This fixture bypasses the installed header
  comparison only in the test.
- Linux passed strict Clippy, 484 graphics tests, twelve Vulkan checks
  and eight CLI checks. A separate render of both stages was inspected.

### Building placement preview

- [Site drawing](src/display/scene/sites.rs) looks up the owner's
  building mesh for a valid site. It projects the finished model on
  the same foundation and keeps the power forecast and placement marks.
  No preview for a partially hidden pad, an overlapping aircraft or
  vehicle, or a symbol-only view. The [shader](src/display/gpu.rs)
  leaves alternate pixels transparent without drawing a shadow.
- Linux passed strict Clippy, 484 graphics tests, eleven Vulkan checks
  and eight CLI export checks. A synthetic factory tested invalid sites,
  F10 and cancellation without changes to the save. The GPU test checked
  the mesh color and coverage on linear and sRGB targets. The installed
  Every Army test requires local data.

### Model selection by screen size

- [Scene drawing](src/display/scene.rs) resolves each eligible mesh once
  after viewport culling. The shadow, underlay, tactical symbol and muzzle
  all use the same choice. Partial building contacts never draw a mesh.
- A synthetic 2×2 factory and its tank both use models at 16 pixels per
  tile. Only the factory keeps its model at 13. F10 restores the mixed
  view after forcing symbols. Installed checks cover half-tile stacks.
- Linux passed strict Clippy, 483 graphics tests, ten Vulkan checks and
  eight export tests. Installed data checks remain separate.

### Local combat lighting

- [Terrain flashes](src/display/scene/flash.rs) follow the visible
  beam hit, projectile impact and destruction history. Draw at most 64
  on-screen lights before models and orders. The [shader](src/display/gpu.rs)
  keeps the same radial falloff across clipped cells and viewport edges.
- Strict Clippy, 482 graphics tests, ten Vulkan readbacks and eight
  export checks passed on Linux. The new readback checks all pixels
  of a 65×65 light at 1× and 4×. A 4× frame at tick 17 from the native
  beam recording showed blue light on the ground. The final save matched.

### Grounded aircraft shadows

- [Model instances](src/display/models.rs) carry independent hull and
  ground rectangles. The shadow shader projects onto the full tile below
  a flying model and keeps the shadow when the hull leaves the top edge.
  A stacked aircraft or lone survivor sharing a tile with a burst casts
  no second shadow. The detached black HUD bar is gone.
- The combined aircraft and first-sight fixes passed strict Clippy, 477
  graphics tests, nine Vulkan checks and eight CLI tests on Linux.
  The shadow readback covers linear and sRGB, 1× and 4×, a 16-pixel
  ascent and suppressed shadows. Installed aircraft still need a local run.

### First sight of a moving projectile

- [Headings](src/display/facing.rs) samples each visible projectile tile
  and its neighbors before the next step. A direction, a fractional trail
  or a launcher turn now needs uninterrupted sight of that path. Changes
  of viewer or layer clear the samples. A moving-spotter regression covers
  a ship rocket, first contact and the next step under fog.

### Optional replay combat sound export

- [Frame export](src/display/export.rs) accepts `--effects WDFILES OUTPUT.wav`.
  A bounded [local reader](src/display/effects/bank.rs) decodes the first
  mono 22,050 Hz sample of each of five combat packs. Each tick contributes
  2,205 stereo frames at 44,100 Hz alongside three video frames at 60 fps.
  The mixer only sees events from the selected camera, layer and viewer.
- [CLI tests](tests/screenshot.rs) use synthetic clicks and a recorded duel.
  The installed-data test `installed_first_shot_and_explosion_effects_decode`
  needs local `MOON_WD`. Window playback and wider sound coverage remain open.
- Linux passed strict Clippy, 1,044 headless tests, 476 graphics tests,
  nine Vulkan readbacks and eight CLI export tests. Audio preserved the
  pixels and save. Hidden shots stayed silent and a broken pipe removed
  the unfinished WAV.

### Ship silhouettes and visible combat pulses

- [Ship symbols](src/display/art/naval.rs) distinguish armed and empty
  decks at 36 logical pixels and above. The tracer follows the turret
  tip while the hull turns. [Beam colors](src/display/art/beams.rs)
  use per-layer shot metadata captured before casualty removal.
  This keeps the last shot of a destroyed unit recognizable.
- Linux passed strict Clippy, 26 beam checks, 461 graphics tests, nine
  Vulkan readbacks and six CLI export checks. The four native beam files
  matched byte for byte. Rendering tick 17 of that recording with 4× MSAA
  also produced the expected final save.

### Interrupted beams at rules 117

- [Order changes](src/world/firing.rs) now preserve the elapsed base
  reload when a live beam stops. The correction applies to primary,
  shared and independent anti-air weapons. No ammunition is refunded.
  The [interchange recording](src/world/firing/beam_interchange.rs)
  restores a firing gun at tick 5, changes targets and checks the
  new volley at ticks 17, 22 and 24.
- Linux passed 24 beam checks, 1,037 headless tests, 454 graphics
  tests and strict Clippy.
  The four new beam files total 2,682 bytes. The [native comparison](https://github.com/Doridian/Moon2510/actions/runs/52761895625/job/163316158914)
  passed. A second comparison of all 359 downloaded files per platform
  also found identical contents.
- The CI comparison job selects a two-platform test when Linux and
  one other artifact are available. The last step still fails the job
  without the complete trio. Both pair selections, missing Linux,
  Linux alone and all three were exercised with the earlier native files.

### Native recovery checks at rules 116

- [Recovery handshakes](src/peer/recovery.rs) export each slot's offer
  and acknowledgement or ready messages, with fixed test challenges.
  The comparison job rotates native inputs through the three slots.
  The live protocol still generates fresh challenges.
- [Bot rollback](tests/host_bots.rs) gives the new host in slot 2
  tick 25 and the former host in slot 0 tick 20. Both roll back to
  tick 20 with bots in slots 1 and 3. All four slots issue commands
  on the replayed turn. The remaining turn bytes, hashes and final save
  match uninterrupted play.
- Strict Clippy and both cases passed on Linux. Two runs produced
  identical sets of seven files (4,417 bytes). Native CI still needs
  to compare these new files on all three platforms. The [b1623042
  graphics job](https://github.com/Doridian/Moon2510/actions/runs/52760257752/job/163298916859)
  also passed the graphical replay and network checks on hosted Ubuntu.

### Optional 4× anti-aliasing at rules 116

- `MOON_MSAA=4` checks adapter support for both attachments. Terrain,
  shadows, models and HUD share a color buffer. Only the last pass
  resolves to the presentation or capture texture. The atlas lookup
  takes its tile ID from one vertex so partial pixels stay in the
  right tile while procedural details stay fixed during a pan.
- Strict Clippy and 454 graphics tests passed on Linux. All nine Vulkan
  checks and six CLI exports passed with both settings. At 4× the
  resized Xvfb guest and its rewound graphical replay reproduced the
  host's 160 ticks and save. Native Metal and Direct3D 12 remain to test.

### Tracks and wakes at rules 116

- [Motion history](src/display/facing.rs) records at most 1,024 steps.
  [Ground tracks](src/display/scene/treads.rs) and [wakes](src/display/scene/wake.rs)
  use consecutive visible observations, including diagonal corners.
  Rewinding a fight rebuilds these effects from the same observations.
- Linux passed strict Clippy, 451 graphics tests, six export tests
  and eight Vulkan checks. The wake test holds the camera, shader time
  and simulation fixed and checks for foam on the tile the boat left.

### Reviewing a fight at rules 116

- A graphical skirmish replay opts into eight previous [verified turns](src/replay.rs).
  [Review](src/display/review.rs) uses their frames, including the opening
  checkpoint until it ages out. It reconstructs motion and impacts from the
  selected player's visible observations through the displayed tick. The
  confirmed session, trace, save position and file cursor stay put.
- Linux passed 1,028 headless tests, 444 graphics tests, seven Vulkan
  checks, six CLI exports and strict Clippy. The [window check](tests/window.sh)
  played a 160-tick network match and rewound its graphical replay from
  tick 20 to tick 9. All traces and saves matched. A separate 150-tick
  run switched viewers on tick 9, returned to 20, stepped back and
  resumed. It also reproduced every tick and the final save.
- The existing automatic exit at the end of a recording still applies.
  The replay range options can reopen an earlier checkpoint.

### Inspecting power at rules 116

- [Construction](src/world/construction.rs) reports actual allocations
  to the [Alt overlay](src/display/scene/grid.rs). The builder sees the
  whole personal grid. A plant or consumer filters the links. The
  placement tool draws a proposed connection using spare capacity on
  the displayed tick. It leaves legality and the command stream alone.
- Linux passed strict Clippy, 439 graphics tests, seven Vulkan checks,
  six CLI export tests and 1,026 headless tests. Checks include
  teammate privacy, manual cuts, save restoration, supply ties, capacity,
  overlapping contours and construction forecasts. The two-plant case
  uses a fixture because normal skirmishes allow one plant.

### Water shading at rules 116

- [The shader](src/display/gpu.rs) uses both negative UV coordinates
  to identify surface water. The fourth color channel is the fraction
  of the visible 4096-tick cycle. The shader returns opaque color.
  Remembered tiles have a fixed phase. Dry land, lava, shore foam,
  models and ordinary alpha-blended triangles retain their own paths.
- Linux passed 436 graphics tests, seven Vulkan tests, six CLI export
  tests and strict Clippy. A GPU check compares the same water before
  and after a 13×7 pixel pan. A 540-frame Arena export reproduced the
  previous tick 185 save byte for byte.
- The [b9440414 graphics job](https://github.com/Doridian/Moon2510/actions/runs/52756011726/job/163284539895)
  passed on hosted Ubuntu, including the updated Xvfb network test.

### Battlefield exports and X11 at rules 116

- `--no-hud` fills the offline PNG or frame target without the HUD
  or minimap. The [export tests](tests/screenshot.rs) check that
  the two players see different terrain through fog and that the
  last sample still matches the corresponding PNG and final save.
- Strict Clippy, 436 graphics tests, 104 headless binary tests, six
  Vulkan checks and six export tests passed on Linux. Arena ticks
  1 through 180 produced 540 frames with no HUD. The completed save
  matched the headless victory at tick 185.
- The [56121cef run](https://github.com/Doridian/Moon2510/actions/runs/52755298933)
  loaded the keyboard library but the window test failed to connect
  to X11. The script now uses one synchronous window search and
  prevents Xvfb from resetting between clients. A nested virtual
  display passed the 160-tick comparison on Linux with that change.

### Factory comparisons at rules 116

- L or List opens the [vehicle comparison](src/display/browser/setup/products_view.rs)
  for a fresh builder skirmish on installed terrain. It shares paging,
  hit testing and footer controls with the map picker. Enter or a row
  click applies the preview. Choosing a different alternate keeps the
  existing player assignment. The default clears it. D still cycles.
- Strict Clippy and 432 Linux graphics tests passed. Synthetic fixtures
  cover a 4097-entry list, the final partial page, narrow windows,
  cancellation and stale preview handling. A Vulkan readback checked
  the comparison with six sample designs. Run the ignored
  `installed_builder_products_confirm_or_discard_a_slot_assignment`
  and `installed_products_match_factory_listing_and_archive_order`
  with MOON_WD when the archives are available.

### Fullscreen at rules 116

F11 toggles borderless fullscreen in the picker, play, replay and
recovery screens. The picker hands its window to the game. Linux
Xvfb checks exercised the direct launch and the picker with a small
test client responding to X11 fullscreen requests. Both saved a
1600×1000 screenshot, returned to 1253×787 and matched all five
ticks and final saves on replay. Desktop window managers and the
native macOS and Windows shortcuts still need manual verification.

### Exporting a replay at rules 116

- [Frame export](src/display/export.rs) verifies the entire tape on
  a fork and rewinds the same open file before streaming RGBA. Use
  the [FFmpeg example](README.md#export-a-replay-clip) for 60 fps.
  Captures include both endpoints, three samples per tick. A closed
  pipe must stop the export before publishing a final save.
- On Linux, 428 graphics tests, 102 headless binary tests, eight
  replay unit tests, six Vulkan checks, five export tests and strict
  Clippy passed. Samples three and six of a two-tick capture matched
  separate PNGs at ticks 15 and 16. Exporting Arena ticks 9–128
  yielded 360 frames and the same tick 185 victory save as the demo.
- The [970d5494 run](https://github.com/Doridian/Moon2510/actions/runs/52752639144)
  lacked the X11 keyboard library in the Ubuntu graphics job. CI now
  installs it explicitly. The updated [window test](tests/window.sh)
  passed on Linux Xvfb, including the PNG end marker and tick 160
  trace and save comparisons.

### Native evidence at rules 116

The [ca207440 run](https://github.com/Doridian/Moon2510/actions/runs/52750110962)
passed on Linux and Windows MSVC. All 348 files per platform compared
byte for byte. All 81 mixed Linux and Windows interchange checks passed
on Linux, including replay, recovery and TCP stream tests. GitHub
cancelled the queued Apple silicon job after it
could not allocate a runner. The next run at `970d5494` passed all
three native jobs. Downloading each platform's artifact and running
`diff -rq` confirmed all 348 files were identical. The [mixed-platform playback
job](https://github.com/Doridian/Moon2510/actions/runs/52752639144/job/163279325327)
also passed TCP, replay and recovery checks. That run's
independent X11 graphics job failed before opening the window as
described above.

### Direct hits at rules 116

- [Hit effects](src/display/scene/damage.rs) retain a brief glow after
  visible direct fire. A hit on a stack identifies only the tile.
  Tests cover both fog boundaries, switching players, skipped ticks,
  repeated sight loss, fractional fading and the tile bounds.
- Linux passed 426 graphics tests, five offscreen Vulkan checks, both
  screenshot tests and strict Clippy. A 12-player Arena replay rendered
  360 samples and matched the headless tick 120 save.

### Smoother turning at rules 116

- [Presentation history](src/display/facing.rs) samples the short arc
  between consecutive headings at normal speed, including when a
  vehicle turns in place. Visible gunfire and launches snap the gun
  to its firing direction. Recheck after a seek, sight loss, changing
  player, changing speed or switching between models and symbols.
- [Aircraft shadows](src/display/scene/air_shadow.rs) now use the
  projected ground position for culling. The shadow can still be
  visible after the raised symbol leaves the top of the viewport.
- Linux passed 425 graphics tests, five Vulkan readbacks, two CLI
  screenshot tests and strict Clippy. A separate four-player Arena
  replay rendered 480 frames at three samples per tick and matched
  the headless tick 160 save byte for byte.

### Window capture and two-platform checks at rules 116

- F12 submits the current [match frame](src/display/capture.rs) to a
  dedicated texture. One background task reads, encodes and writes the
  image. Files use the presented tick and the active player's slot.
  A failed capture must never discard a confirmed turn on exit.
  Linux passed 421 graphics tests, five offscreen Vulkan checks,
  both CLI screenshot tests and strict Clippy. In a Linux X11 window
  on Xvfb, F12 saved ticks 0 and 5 at 1253×787 and a second tick 5
  image without overwriting the first. The [live check](tests/window.sh)
  resizes a graphical guest, presses F12 during network play and
  compares all 160 ticks and final saves with the host and replay.
  Linux passed on Lavapipe. Desktop shortcuts on macOS and Windows
  still need a manual check.
- [GPU tests](src/display/gpu/capture.rs) cover RGBA, BGRA, sRGB and
  row padding. The 65-pixel readback test draws over the source buffer
  and drops the renderer before decoding the first capture.
- [Native artifact selection](tests/support/native.rs) accepts a Linux
  and Windows pair via `MOON_INTERCHANGE_LINUX_WINDOWS`. Use only one
  root variable. CI still requires all three native directories when
  `MOON_INTERCHANGE` is set.
- At [rules 115 on bed9853b](https://github.com/Doridian/Moon2510/actions/runs/52746931194)
  all 344 Linux and Windows MSVC files matched. With that source plus
  the two-directory selector, all 80 interchange tests passed on Linux
  using both native builds, including the fogged ore rollback. This
  checks recorded native streams on loopback. GitHub cancelled the
  Apple job after multiple attempts to acquire a hosted runner. The
  three-platform comparison was skipped. Live native Windows play
  also remains open.

### Replay coordinates at rules 116

- The [skirmish replay footer](src/display/scene/watch.rs) shows the
  hovered tile and zoom for `--camera`. Board and minimap positions
  use the same scaled pointer. Cover fog, minimap margins and the HUD.
- Linux passed all 1,017 enabled headless tests, 416 graphics tests,
  four Vulkan checks, both screenshot tests on Lavapipe and strict
  Clippy, including the new obstacle replay.

### Sight of unfinished construction at rules 116

- [Reservation visibility](src/world/outpost.rs) checks each construction
  cell separately from the builder. Pathfinding, formation goals, bot
  layout, placement previews and the tactical overlay now agree.
  World magic is `M25\x74`. Earlier rules are incompatible.
- [The path test](src/world/path.rs) checks a shared view of the edge
  of a 3×2 site. Both teammates can see its western cells. Neither can
  see the anchor or builder. Check both before and after restore.
- [The Basin test](src/display/scene/sites.rs) moves the viewer into
  sight in three stages. Check for an empty tile, then a hatched
  reservation, then a scaffold and progress with the builder visible.
- On Linux 857 library tests and 415 graphical tests passed before
  adding the native recording. Four Vulkan checks and Clippy passed.
- [The native replay](src/world/path/obstacle_test.rs) restores the
  partial site at tick 5. The worker's first step changes from east to
  south. Compare the four `obstacle` artifacts and the final tick 30
  across all three systems. Expect 348 files per build. The recording
  and restore passed on Linux before submission to CI.

### Factory labels when changing viewer at rules 115

- The [factory HUD](src/display/scene.rs) resolves all player labels
  from one parameter table. A design missing on this machine leaves
  the corresponding slot blank. [Playback](src/display/watch_test.rs)
  checks the two bracket keys and a slot with no label.
- Linux passed 414 graphics tests, strict Clippy and four Vulkan tests.
  The installed mixed-design regression awaits local data.
- The [earlier perspective run](https://github.com/Doridian/Moon2510/actions/runs/52744562039)
  at `49aa22c5` lost its queued Apple job when the rules 115 push
  arrived. All 340 Windows and Linux artifacts matched.

### Tactical display switch at rules 115

- F10 toggles the [draw list](src/display/scene.rs) between the normal
  model catalogue and procedural symbols. Mesh buffers stay resident.
  Disabling a mesh also disables its muzzle sockets and projected shadow.
- [The synthetic catalogue test](src/display/models/builders.rs) toggles
  twice with a stop queued. Verify instances disappear and return with
  the same placement, the same asset allocation and no change in save,
  selection or order. The installed design test repeats the check with
  real ED vehicles when the local archives are available.
- On Linux, 414 graphics tests, four Vulkan checks, both screenshot
  tests on Lavapipe and strict Clippy passed. The installed test
  remains pending.

### Close-up fallback buildings at rules 115

- [Factory](src/display/art/factory.rs) shutters open in the second half
  of production. Confirm that allies and enemies under fog see the same
  closed door through purchase, pause, resume and a blocked exit. Reload
  with the completed vehicle still waiting and compare the draw list.
- [Radar](src/display/art/radar.rs) follows the visible frame's tick.
  [Storage tanks](src/display/art/tanks.rs) use directional lighting.
  [Mine](src/display/art/mine.rs) and generator details preserve team
  colors. Use the [Basin command](README.md#export-one-replay-frame)
  to inspect all five buildings together without installed assets.
- Linux passed 413 graphics tests, strict Clippy and four Vulkan
  readbacks. The plant preserves the scaffold-to-steel change at ticks
  19 and 20. A separate local capture harness presented all 220 Basin
  ticks at zoom 4.4 and matched the original headless save.
- The [rules 114 matrix](https://github.com/Doridian/Moon2510/actions/runs/52742955677)
  at `9b1df389` passed, including mixed native TCP replay and recovery.

### Hidden ore depletion at rules 115

- [Direct routes](src/world/harvest.rs) keep going when a rival takes
  the last load under fog. [Vision](src/world/vision.rs) also cancels a
  dry route revealed after production. World magic is now `M25\x73`.
  Rules 114 recordings, saves and recovery files are incompatible.
- [The interchange case](tests/ore_fog.rs) hides the deposit at (23, 2).
  Player 1 exhausts it at tick 8. Player 0 saves an active route at 10
  and cancels it on sight at 11. Replay and TCP rollback to 10 with the
  other host must reproduce all five reveal ticks and the tick-15 save.
  Run `cargo test --locked --test ore_fog` and
  `cargo test --locked --lib world::harvest`. Both passed on Linux.
- CI adds `ore-fog.rec`, `ore-fog.txt`, `ore-fog-mid.save` and
  `ore-fog.save`. Expect 344 files per target. The last verified native
  comparison in the table above used rules 114.
- Linux passed 1,015 headless tests, 407 graphics tests and strict
  Clippy for all targets and features. The installed-data cases are
  still pending on a machine with the game files.

### Replay camera, closing the window and bot funding at rules 114

- The [replay camera](README.md#export-one-replay-frame) accepts an
  initial tile and zoom. [CLI tests](tests/screenshot.rs) check a larger
  player 0 base, a hidden player 1 base and both map bounds. Traces
  and saves must be independent of the view.
- [Loopback tests](src/display/rescue_test.rs) close a window after a
  successful exchange, while waiting for a guest and after a disconnect.
  Check the first case against the guest save, autosave and recording.
- [Allied funding](src/skirmish/relief.rs) covers unarmed donors and a
  boxed factory. [Basin](src/skirmish/resume.rs) exercises a dry mine
  under construction with 350 credits left and a productive alternative.
- Linux passed 853 library tests, 407 graphics tests including all
  three shutdown cases, both CLI screenshot tests on Lavapipe and
  strict Clippy. The camera also passed the two headless parser tests
  and four offscreen tests. With the player 1 camera at (54, 54) at
  4×, capturing tick 151 reproduced the original tick-220 save.

### Replay perspectives and fog at rules 114

- `--perspective N` selects the initial skirmish viewer for replay
  windows and PNGs. [Screenshot tests](tests/screenshot.rs) compare
  two players' visible team colors outside the HUD and minimap. Each
  player must see only their own base on this fogged opening. Check
  that both traces and final saves are identical.
- [Fog edges](src/display/scene/fog.rs) and explored cells use the same
  half-opacity blend on surface and tunnel terrain. Adjoining strips of
  equal strength share a diagonal. Reproduce with four-player Basin,
  seed 12, fog on and `--screenshot 151 basin.png`. Across columns 294
  and 296 on rows 90 through 139 the average blue-channel difference
  dropped from 19 to zero on Linux. Pixel values can differ by GPU.
- Linux passed 402 graphics tests, four offscreen checks, both CLI
  screenshot tests, the two headless perspective cases and strict
  Clippy. Player 1's tick-151 capture reproduced the full tick-220 save.

### Replay PNG export at rules 114

- [Screenshot](src/display.rs) uses the normal replay driver and window
  draw list. Advance each visible tick to the requested time, retain
  its triangles, then finish validating the tape before GPU allocation.
  [Output checks](src/recovery_file.rs) reject occupied names and
  conflicts with the final save. No display server or window is needed.
- [CLI tests](tests/screenshot.rs) start from tick 10, capture tick 23
  and compare all 20 ticks and the tick-30 save. A bad terminator or
  tick-30 order checksum must suppress the earlier shot. Run
  `cargo test --locked --features graphics --test screenshot -- --include-ignored`
  on a GPU or Mesa Lavapipe.
- Both CLI tests passed on Lavapipe. Linux also passed 399 graphics
  tests, four offscreen checks, both parser cases without graphics and
  strict Clippy. The four-player Basin capture at tick 151 reproduced
  the original tick-220 save byte for byte.

### Network guardrails at rules 114

- [Guest setup](src/display/browser/setup/fetch_tests.rs) starts with
  two isolated teams. Fetch the four-player host's free-for-all and fog,
  then compare the guest preview and both peers' initial saves. The
  sole human slot must remain open until the guest confirms.
- [Interrupted reports](src/peer/tests/desync.rs) send one complete
  report, a partial one and a queued third report. The host must stop
  reading on the partial report. Test both a complete mismatch and a
  clean prefix. In the latter case the guest gets no confirmation.
- Linux passed 1,003 headless tests, including all 55 peer tests.
  The window suite passed 397 tests including the real loopback guest
  import. Formatting and strict Clippy passed.

### Basin bot takeover and display checks at rules 114

- [Bot budget](src/skirmish/resume.rs) reserves the first tank when
  a completed mine has no visible ore in reach. The two new scenarios
  restore after every turn and compare bot commands and snapshots.
  A misplaced mine at (7,7) leaves 450 credits to launch. A stopped
  carrier supplies the last 80 on top of 300, leaving 30 after launch
  when the plant is already built. No change to simulation rules.
- [Vulkan construction test](src/display/gpu/board_test.rs) orders two
  plants across the map. The camera checks a visible scaffold at tick 19,
  a finished plant at tick 20 and the other player's site under fog.
  It compares the tick reports and final save with a headless control.
- Linux passed 849 library tests, 396 window tests, the two-peer guided
  handoff, both guided replays and strict Clippy. All four offscreen
  checks passed on both hardware Vulkan and Mesa Lavapipe. The earlier native
  comparison at `58815e52` passed, including mixed-platform recovery.
  At [`0d7deee1`](https://github.com/Doridian/Moon2510/actions/runs/52740531578)
  all 340 files match on Windows and Linux. The hosted Apple silicon
  job was cancelled for lack of runner capacity. Check the
  [subsequent run](https://github.com/Doridian/Moon2510/actions/runs/52742955677).

### Skirmish rendering at rules 114

- `08c28318` added the skirmish list and tracked vehicles. `0d7deee1`
  added visible-cell picking, minimap channels and selections, airborne
  destruction effects and worker headings. Linux passed 395 window tests,
  strict Clippy and the three Vulkan checks. Offscreen playback of the
  lethal shot (180 frames) and four-player Basin (220 frames) matched the
  headless final saves. The installed archive tests still need local data.
- [Chassis shadows](src/display/scene/ground_shadow.rs) use the visible
  bearing, light direction and chassis type. They are omitted in tunnels,
  on stacked tiles and for 3D models. Synthetic surface maps use the
  same concrete pads as textured maps.

### Fog, minimap and stacked casualties at rules 114

- The [rules 114 matrix](https://github.com/Doridian/Moon2510/actions/runs/52737218733)
  produced 336 matching files on native Apple silicon, x86-64 Linux
  and Windows MSVC at `58815e52`. Compared all three downloaded bundles
  with `diff -rq`. This covers the original guided replay. Check the
  new lethal replay separately starting with `0d7deee1`.
- [Partial building test](src/display/scene/foundations.rs) places an
  enemy plant across the sight limit. Clicking the hidden tile must
  give no target. Only the visible tip may identify the plant.
- [Minimap](src/display/scene/minimap.rs) keeps narrow channels visible
  inside known cells and marks selected vehicles on the current layer.
  Check differently scaled windows, hidden banks and checkerboard water.
- The guided replay commands below generate both `guided` and
  `guidedkill`. The latter destroys a plane over a tank and leaves a
  distant friendly gun alive to prevent a draw. Check the spark and
  destruction burst against the upper slot even after the aircraft
  leaves the world. The tank stays in the lower slot for ten ticks or
  until it moves away. The additional recording, tick trace and two saves
  join the native comparison. No changes to rules or wire format.

### Map selection and vehicle symbols at rules 114

- [Map List](src/display/browser/setup/maps.rs) opens with M in installed
  skirmish setup. The cursor moves independently of the current preview.
  Selecting a row reloads the archive member and checks the terrain.
  Failure keeps the previous match settings and the list open. The test
  archive uses two missions with the same terrain and different starts.
- [Tracked symbols](src/display/art.rs) turn the hull and weapon separately.
  The gun, twin launcher and unarmed cab use different silhouettes.
  [Motion tests](src/display/motion_tests.rs) check tracer origins at two
  zoom levels. Builders and haulers follow their visible heading too.
  The load in a hauler's bed follows the same privacy rule as the cargo
  bar. These changes leave the simulation and save format alone.

### Guided anti-air rockets at rules 114

- The three dedicated launchers in the original and updated archives
  share one tracking profile. [Guidance](src/world/projectile/guided.rs)
  uses integer map coordinates. A lock survives lost sight and destruction
  of the launcher. A lost target leaves the missile on its last course.
  Aircraft over ground units get the spark on the upper symbol.
- [Flight regressions](src/world/projectile/guided_test.rs) restore live
  and dead launchers and compare all remaining segments. [Malformed
  saves](src/world/projectile/guided_invalid.rs) exercise the target,
  launch position, velocity, first-step rewind and truncated state.
- [Native interchange](src/world/projectile/guided_exchange.rs) fires
  once at tick 11. The aircraft maneuvers, then hovers over a second
  ground unit. At tick 35 the missile is still flying. At tick 60 the
  aircraft has 100 of 200 HP and both ground units are unharmed.
  The graphical recording test compares both saves and the position
  of the spark. The platform comparison rotates the recording, checkpoint
  and expected trace between the three builds.
- The [TCP handoff](tests/guided_peer.rs) starts from tick 35. The host
  persists tick 50 and the guest persists tick 45. The guest becomes host
  and both recover at 45. One upper-slot hit on the replayed turn brings
  both back to the original tick-50 state. The test compares every tick
  through tick 60, first locally and then using native CI files.
- Aircraft without a model show a rotating wing silhouette and a soft
  shadow that follows the ground position through takeoff. A plane
  sharing a tile with a ground unit occupies the upper half. Its impact
  stays at the observed height and size as it fades.
- Linux passed 999 headless tests, 379 graphics tests, the guided
  graphical replay, two-peer TCP recovery, three Vulkan checks and
  strict Clippy. A separate GPU replay of all 180 frames produced the
  same final save. The installed launcher tests remain open. The Vulkan job runs independently so
  driver setup cannot delay native cross-play checks.
- Reproduce from `rust/` with a new, empty output directory.

```sh
export MOON_TEST_OUTPUT="$(mktemp -d)"
cargo test --locked --lib guided_interchange
cargo test --locked --features graphics --bin moon2510 guided_recording -- --ignored
cargo test --locked --test guided_peer -- --ignored
```

### Terrain filtering and HUD at rules 113

- The terrain sheet has seven levels. Each ends on a tile boundary,
  including the final 32×16 image with one pixel per tile. Each lookup
  stays half a texel inside the tile at its own resolution. The shader
  blends the results using the projected footprint on screen.
- [Vulkan readback](src/display/gpu/atlas_test.rs) checks checkerboard
  tiles beside magenta neighbors, subpixel pans, fractional zoom,
  magnification and reduction to one pixel. Linear and sRGB targets
  passed. The Linux workflow selects Mesa Lavapipe to run all three
  synthetic readbacks without an installed game.
- Reload, aim and movement share up to 50 characters before the progress
  bar. The smallest glyph pixel is one logical pixel. A compact readout
  keeps the private ammo and cooldowns, with the straight-step marker on
  the bar if the threshold numbers do not fit.
- Linux passed 375 graphics tests, the three Vulkan readbacks and
  strict Clippy. The earlier [native rules 113 comparison](https://github.com/Doridian/Moon2510/actions/runs/52729867626)
  passed mixed saves, TCP streams and recordings on GitHub.

### Ship combat and projectile rendering at rules 113

- The [fleet fixture](src/terminal/fleet.rs) loads a synthetic map, hulls
  and rocket mounts through the placement reader. Top-row 0 cycles ships
  on either side unless assigned to a group. The terminal lists armament.
  Ship symbols turn hull and turret independently. A visible launcher
  can aim along the first observed segment of a departing rocket.
- [Motion tests](src/display/motion_tests.rs) present two stationary
  ships exchanging rockets. During a single tick the renderer draws
  three distinct positions inside one tile. The saved session stays
  byte-identical. The [collision tests](src/world/projectile/tests.rs)
  cover hits, misses and restoration. Sparks last five visible ticks.
- A destroyed launcher cannot leave shots with conflicting owners or
  contradictory anti-air mounts in a valid save. Live flight, damage,
  the save layout and the rules version are unchanged.
- On clear maps idle bots can close to firing range across a narrow
  shoreline. [Targeting tests](src/skirmish/targeting.rs) check damage
  after restore, offset starts and unchanged scouting under fog.
- The four speed-160 ship rounds have no default launcher in the archived
  weapon tables. Run `installed_ship_artillery_has_no_supported_launcher`
  with local data to check this in Rust. See [drift](DRIFT.md) for scope.
- Linux passed 989 headless tests with collision events enabled. After
  adding visible turret aiming, 372 graphics tests, both Vulkan checks
  and strict all-target, all-feature Clippy passed. A separate Vulkan
  readback captured 150 frames of the synthetic fleet. Formatting passed
  on Mac. The installed-data tests still need a local run.

### Ground, water and recovery controls at rules 113

- Missing terrain tiles and the built-in Arena use a shared corner palette
  and local slope shading. The shader adds detail at fixed map positions
  and fades finer bands as the camera zooms out. The offscreen triangle
  test pans across the same ground samples on linear and sRGB targets
  with and without a terrain atlas.
- Water and sand meet at matching quarter-tile samples, including curved
  inlets. Wavelets can span adjacent visible open water. They taper at
  shorelines and fog boundaries. A remembered lake stays still.
  The center color of a narrow channel is the mean of the corners
  with a small animated highlight.
- Setup, play and recovery ignore synthetic key presses on refocus.
  The disconnect panel can export by mouse or F7. The TCP recovery
  test clicks the actual button at two physical resolutions, retries
  after a failed write and rejoins under a new host using those bytes.
  No changes to the protocol, session or save format.
- Linux passed 361 graphics tests, strict Clippy, two Vulkan readbacks
  and a separate Arena render at 1× and 2.75× zoom. Formatting passed
  on Mac. The readbacks check color encoding and camera alignment.
  Live focus and pointer behavior still need desktop playtesting.

### Skirmish recovery and fog at rules 113

- A builder can sell and replace a remote base or refinery, or move a
  single plant to restore several connections. The draw test checks
  whether the base can launch a carrier before counting its sale.
  [Relocation tests](src/world/construction/relocation_tests.rs) cover
  150 ore, 149 ore and losing both builders. At 150 the recovered
  player buys a tank for 1,200 and has zero credits left.
- The [native relocation exercise](src/world/construction/relocation_interchange.rs)
  starts with both bases built. It records a checksum each tick and
  restores halfway through the plant sale. CI compares the three world
  snapshots and 222 trace lines and rotates the platforms that supply
  the opening, checkpoint and expected result. All 332 files from the
  [Windows, Linux and Apple silicon builds](https://github.com/Doridian/Moon2510/actions/runs/52729867626)
  matched byte for byte at `18f7ac6c`.
- The Basin bot can take over a displaced builder or a tight opening
  budget. It can save for a first tank or stop a repeated carrier order
  to finish the mining route. See [takeover tests](src/skirmish/resume.rs).
- Formation destinations, construction previews, routes and scouting
  share the per-tile view of a visible builder's site. Movement checks
  actual collisions when committing each step. Terminal gate checks
  require knowledge on the departure layer.
- The tactical view clips partial buildings to known cells and uses a
  contact symbol until the full footprint is visible. An unknown corner
  cannot select a mixed terrain texture. Team colors now sit beside
  modeled units' health bars above the mesh.
- Linux passed the headless suite (983 tests), the additional relocation
  interchange, 352 graphics tests, both Vulkan readbacks and strict
  Clippy. Formatting passed on Mac. The installed partial-plant test
  still needs local game data and a run on the Mac.

### Model texture filtering at rules 112

- Each model texture now gets mip levels down to 1×1. The graphics
  client generates each from the previous level during upload. Rectangular
  and odd textures retain the outside pixels. The terrain atlas stays
  at one level. This changes only local GPU textures and sampling.
- `display::gpu::offscreen_triangle` uses a repeating 32×8 striped
  texture at one repeat per pixel. The blue channel must average both
  stripes while the red and green channels still check depth. Test
  linear and sRGB attachments and both day and night lighting.
- Mac passed strict Clippy, formatting, 348 graphics tests, 16 installed
  and GPU checks and the explicit Metal stripe readback. Linux passed
  the same graphics suite and strict Clippy plus two Vulkan readbacks.
  The new Mac release replayed Every Army to tick 290 and matched the
  final pre-filtering save.

### Skirmish camera and visibility at rules 112

- F2 follows one vehicle at the displayed position. F3 targets the
  recent visible shot shown on the minimap. Only the displayed tick
  supplies contact information. The target marker stays on the same
  tile even if a vehicle moves. Camera controls never submit a turn.
- The fog transition now covers diagonal corners and the known side
  of the edge between explored and unseen ground. See
  `display::scene::fog` and `display::facing` for sight regressions.
- Mac passed strict Clippy, formatting, 347 graphics tests and 16
  installed and GPU tests. Metal captures on Every Army, four players,
  seed 12, checked F2 at tick 8, F3 at 14 and combat deaths at 29.
  Both camera actions left the confirmed game unchanged. The same
  four-player release build replayed the match to P2 victory at tick
  290 and the final saves matched byte for byte.
- Linux passed strict Clippy, 347 graphics tests, both Vulkan checks,
  822 library tests, 92 CLI tests and 58 integration tests. Installed
  archives stayed on the Mac.

### Skirmish commands and replay controls at rules 112

- Click the vehicle commands or the turn buttons. Use F1 to open the
  shortcut guide. Local play pauses. Network exchanges keep running.
  `vehicle_buttons_issue_the_same_orders_as_keys` compares pending
  orders, undo, selections and the final verified save.
- In an offline skirmish recording use brackets to change perspectives.
  Comma and period step within one verified turn. The viewer clears
  visual history and control groups on a perspective change. Check
  `display::watch_test` for a three-player replay with separate vision.
  Frame inspection leaves the saved world at the turn boundary.
- Mac passed strict Clippy, formatting, 340 graphical tests and 16
  installed and Metal checks. Keyboard and mouse tests use injected
  coordinates. Check physical devices separately.
- Linux passed 340 graphics tests, strict Clippy and two Vulkan tests.
  On Mac, paused a fogged four-player x_wien recording at tick 18.
  Switched between P0, P1 and P2, checked each Metal frame against
  the same tick 20 save and matched saves through tick 50.

### Camera and faction artwork at rules 112

- The [native matrix at be4bc08a](https://github.com/Doridian/Moon2510/actions/runs/52724172109)
  passed on macOS, Windows and Linux, including the comparison job.
- Wheel and pinch zoom toward the pointer up to 5×. Middle drag pans.
  The minimap reticle and right click share the selection checks in
  `display/scene/map_orders.rs`. Hover brackets respect sight and
  air/ground targeting. A dark disk helps selected meshes stand out.
- Hold Alt or Option on one vehicle to inspect firing reach. The two
  read-only queries on `Unit` use the same half-tile checks as combat.
  Test diagonal boundaries, dual mounts, different layers and fog.
- Standard skirmish models use local faction hints in active start order.
  `installed_stock_models_follow_production_and_resume_without_a_mission_roster`
  checks Every Army and x_wien through production, fog and restore.
  Builder and campaign model selection are unchanged.
- Mac passed 331 graphics tests, 16 installed and GPU tests, strict Clippy
  and formatting. Checked Metal readback for all three starts on x_wien.
  Pointer tests use synthetic events and coordinates at two display scales.
  Test actual trackpad gestures on hardware.
- Linux passed 331 graphics tests, strict Clippy and both Vulkan checks.
  A separate local build with the in-progress model pack loader passed
  the 331 graphics tests, pack loading and the two installed factory
  model tests. The pack and loader are separate work in progress.

### Per-player skirmish factories at rules 112

- [Choose designs](README.md#skirmish-factory-choice) with D and 0–3 or
  `--factory-design HULL GUN --factory-slots 0,3`. Setup, lobby previews,
  models, factory panels, bots, refunds and restored queues now resolve
  vehicles by owner. The two installed choices cost 600 credits and take
  700 or 1,200 powered ticks. Uniform games keep a single product.
- A mixed opening uses snapshot recipe tag 6. The high four bits of
  lobby preview flags carry the chosen player numbers. Test invalid
  subsets using `world::snapshot::split_tests`. The loader now checks an
  in-flight projectile against its owner's gun after a launcher dies.
- In `skirmish_factory_design_interchange`, the three players buy two
  vehicles each at tick 800 and cancel one each at 805. Their queues
  have 16, 16 and 5 ticks left at the 1,105 checkpoint. Check both
  launch times against tick 1,130 after restoring on another platform.
- Mac passed strict Clippy, 822 library, 92 terminal and 319 graphical
  tests. The installed factory test checked both products through refunds,
  production, restore and replay. A two-player lobby rejected an inverted
  assignment before accepting the guest and transferring hosting to P1.
  The four-player Every Army game at seed 2510 matched all 4,200
  ticks after replay and after resuming at tick 3,000. A separate live
  Mac-to-Linux sale handoff at tick 205 matched through tick 250.
- All 328 rules 112 files matched between Apple silicon and x86-64
  Linux and Windows MSVC, including the three-player builder recording.
  [Native Linux and Windows](https://github.com/Doridian/Moon2510/actions/runs/52722234638)
  passed. The queued Mac job was superseded. Compared the downloaded
  Windows files with local Mac and Foxcompute Linux outputs.
  All 75 interchange tests across 19 Rust test binaries passed locally
  using recordings and saves from the three native platforms.

### Fog and shorelines at rules 111

- Fixed two Rust visibility bugs. With fog enabled, a visible enemy
  mine could print an unseen deposit in the terminal. In the graphical
  preview an unseen vein could mask a visible one. Both clients now
  filter by sight before ranking deposits. Cargo, production, ammo,
  recharge and power details stay private under shared sight.
- Visible cells fade toward fog without sampling hidden terrain. Inlets,
  sand and foam are drawn on the wet side of the tile boundary. Lava and
  zoomed-out tiles keep their simpler paths. Movement rules are unchanged.
- Mac passed strict Clippy, 815 library, 90 terminal, 316 graphical,
  16 installed or GPU checks and five installed terminal privacy tests.
  Linux passed Clippy, the graphics suite, both Vulkan checks, the
  hidden-ore regression and the terminal tests. The previous motion
  checkpoint also passed all 814 library and 88 terminal tests on Linux.
  At `d20ecaeb` the mixed-platform replay and restore checks passed.

### Movement and combat in wgpu at rules 111

- The client presents three positions per visible step at 1×. Picking,
  drag selection, shadows, orders, muzzle flashes and camera tracking
  use the same position. The minimap shows the visible building mask
  or a hollow square at small scales. Keep terrain orders on the grid.
- Combat deaths are transient events, like shots. The renderer keeps
  them for ten visible ticks. No effects on sales, hidden casualties
  or rewinds. Snapshots, wire commands and replay files are unchanged.
- Mac checks passed with strict Clippy, 814 library, 88 terminal, 308
  graphics and 15 installed or GPU tests. The four-player Every Army
  demo at seed 12 produced two simultaneous bursts at tick 29. The
  save stayed byte-identical across the three draws of each of the
  first 39 ticks. All 328 output files still match the Linux and Windows
  artifacts from the rules 111 comparison. Linux passed strict Clippy,
  308 graphics tests, both Vulkan checks and the sale and destruction
  regressions.
- Test movement with `display::motion_tests`, sight
  resets with `display::facing` and combat with `world::destruction_tests`.

### Skirmish models and minimap controls at rules 111

- Standard installed skirmishes now load factory and vehicle meshes per
  player, including after resume. The zoomed-out view keeps its symbols.
  Large models remain visible at the viewport and minimap edges.
- [Minimap orders and indicators](README.md#reading-the-tactical-view)
  use the presented tick. A drag ending outside the map preserves the
  selection. Fixed two Rust display bugs. Distant sprites could reveal
  enemy cargo under fog and the minimap could skip isolated ore tiles.
- At `0856b9af`, all 328 files from local Apple silicon matched both
  Linux and Windows CI artifacts byte for byte. Mixed-platform replay
  and restore tests passed locally. GitHub cancelled
  the hosted Mac job before assigning a runner.
  This display update leaves network, save and simulation formats unchanged.
- On Mac, 296 graphical tests and 14 installed or GPU checks passed.
  Every Army at tick 2505 showed all five sites, a disabled power plant
  and a refinery sale with 95 ticks left. The four-player test covers
  fresh and resumed standard skirmishes with installed models.

### Building sales and the tactical renderer at rules 111

- [Building sales](README.md#sell-a-skirmish-building) use wire tags 30
  and 31. Saves validate active countdowns, completed sales by type,
  destruction, payments and production time. A bot cancels pending sales.
  The new draw tests cover blocked exits, replacement sites, a final
  carrier, competing claims to the same ore and a selling side's last site.
- Fixed a Rust restore bug when automatic production started on the
  tick the first power plant finished. A saved queue may have one tick
  of progress there. The test also rejects a forged second tick.
- Visible meshes cast directional shadows. Ground lighting follows
  elevation. Irregular structures use the largest solid area in their
  footprint. Water, lava, ore and foundations use local geometry.
  The Mac GPU rendered Every Army at tick 2500 with eight models and
  verified fog and aircraft stacking. The same Linux offscreen tests
  for mesh depth and shadows passed on Mesa software Vulkan and a
  GeForce RTX 5090. Use a GPU-enabled claim for hardware tests.
- Mac and Linux passed strict Clippy, 812 library, 88 terminal and
  284 graphics tests. All 90 comparison files matched. Four live host
  changes agreed with continuous play. Two sales had five ticks left at
  the tick 205 transfer. The former host cancelled the factory sale,
  bought a vehicle and rebuilt the sold base. Both peers matched through
  tick 250. The power, team fog and renamed-map matches also agreed at
  ticks 140, 225 and 235 respectively. Both installed Every Army starts
  resumed and replayed to the same tick 100 saves.

### Skirmish power switches at rules 110

- [Building power](README.md#skirmish-building-power) uses explicit off
  and on orders (wire tags 28 and 29). Bit 7 of the unit owner tag stores
  a manual cut. Snapshot validation rejects it outside eligible buildings.
- Mac and Linux passed strict Clippy, 793 library, 86 terminal and 268
  graphical tests. All 87 comparison files matched. Installed Every Army
  standard and builder games resumed and replayed to the same tick 100
  saves. The Mac GPU rendered pending and committed switch settings.
- With a plant and a paid factory off, a Mac host handed control to Linux
  at tick 85. All 140 ticks matched continuous play, including restoring
  supply. The four-player fog match through tick 225 and the reverse
  transfer with renamed maps through tick 235 also matched.

### Replay ranges and extracted saves

- [Bounded playback](README.md#replay-a-turn-range) verifies skipped
  orders before showing the chosen interval. A checkpoint at the end
  is only written once the entire recording verifies.
- Mac and Linux passed strict Clippy, 786 library, 84 terminal and
  265 graphical tests. All 84 files matched. The four-player handoff
  recording yielded the expected 55 trace lines from tick 50 to 105.
  Bots continued from that save to tick 225 with the same 120 tick
  hashes and final save as the original network game.
- For rules 109 at [cbe767ed](https://github.com/Doridian/Moon2510/actions/runs/52709238963),
  all 317 native Windows MSVC and Linux artifacts matched the local
  Apple silicon build. The Mac replayed the mixed-platform recordings,
  recovery files and checkpoints successfully. Live native Windows
  networking still needs testing.

### Saving after a disconnect

- The [graphical client](README.md#recover-from-a-disconnect) offers
  F7 on a failed network turn. A [loopback test](src/display/rescue_test.rs)
  drops the guest with a cancellation pending, then uses the exported
  recovery to rejoin under a new host. The failed cancellation never
  spends a sequence number.
- Mac and Linux passed strict Clippy, 784 library, 82 terminal and
  263 graphical tests. All 80 comparison files matched. A live match
  used each platform's graphical recovery at tick 5, changed hosts
  at tick 20 and matched continuous play through tick 65.
- Offscreen wgpu checks on Mac exposed a local Bookmarks overlap
  with the clock and production control. The corrected layout has
  independent hitboxes. The disconnect panel was also rendered offscreen.

### Pausing production at rules 109

- [Production pause](README.md#skirmish-production) belongs to a
  player. Wire tag 27 takes an explicit setting. The world stores
  paused participants in an optional nonzero mask. Commands reject
  scripted worlds. Resuming through a bot produces a recorded order.
- Mac and Linux passed strict Clippy, 784 library, 82 terminal and
  258 graphical tests. All 78 comparison files matched. Native
  interchange resumed a paid queue during a pause.
- A manual two-player match switched from a Mac host to Linux at tick
  15. Two orders stayed paid with 15 ticks left. After cancellation
  and resume, all 60 ticks and final saves matched uninterrupted play.
  The four-peer fog and renamed-map handoffs also passed through
  ticks 225 and 235 respectively. Native Windows is pending.

### Holding position and finding idle vehicles

- **W** orders selected skirmish combatants to hold their own tiles.
  **I** and **Shift+I** cycle idle vehicles, including builders.
  The terminal accepts `hold UNIT`. See [attack-move](README.md#skirmish-attack-move).
- No new order encoding. Mac and Linux passed strict Clippy, 775
  library, 79 terminal and 253 graphics tests. All 75 files matched
  and exchanged recording, recovery and replay checks passed.

### Finding saved skirmish terrain

- All three native platforms passed the [rules 106 comparison](https://github.com/Doridian/Moon2510/actions/runs/52704423368).
  Rules 108 Windows verification remains pending.
- [File-backed skirmishes](README.md#record-inspect-and-resume) can
  use `--browse` for loading, recovery and replay. The graphical setup
  keeps the checked game if the file changes during the preview.
- At rules 108, Mac and Linux passed strict Clippy, 775 library, 77
  terminal and 245 graphics tests. All 75 files matched and exchanged
  replays passed. A live Linux host handed off at tick 35 to a Mac
  with different map names and starts. All 235 ticks matched straight
  play. Four peers also repeated the 225-tick fog and recovery test.
- On the installed Every Army map, four-player standard and builder
  matches both resumed from tick 45 to tick 100. The recordings, tick
  traces and final saves agreed with pinned terrain. Omitting
  `--builders` for the builder save failed before writing output.

### Original and heavy rockets at rules 108

- [Skirmish rockets](README.md#skirmish-rockets) use three flight speeds.
  The two installed data sets each have 69 standard mounts and one heavy
  cannon. Both passed the 74-map Levels.wd check, including 63 skirmish
  resumes, 53 deployments and 2,096 placements per set.
- Mac and Linux passed strict Clippy, 775 library, 75 terminal and
  242 graphical tests. All 71 comparison files matched. Both rocket
  recordings continued from the other build's tick 15 save to tick 40
  with identical traces and final saves.
- Live Mac and Linux clients matched over 225 ticks in a four-player
  fog match with a host change. A separate match with different local
  names for the same map matched through tick 235.

### Read-only verification of game files

- [inspect FILE](README.md#record-inspect-and-resume) reads a bounded
  opening to locate terrain. It then restores the save, verifies the
  whole recording or reproduces the latest recovery turn. The summary
  includes the current tick and final state checksum.
- Mac and Linux passed strict Clippy, 771 library, 75 terminal and
  242 graphical tests. All 67 comparison files matched, including
  three inspection reports. Mac verified Linux recovery to tick 160.
  The cross-platform map test recording and save both reached tick
  235 with state `2e583e77acad20aa` using a differently named map.
- A rules 106 file failed with both version numbers in the diagnostic.
  [File checks](tests/inspect.rs) reject truncation, trailing bytes,
  corrupted turns and inconsistent recovery before printing a report.

### Finding the host's map locally

- [Guest setup and terminal joins](README.md#inspect-or-join-from-the-terminal)
  can search a local skirmish catalogue with `--browse`. The guest
  verifies starting positions and the full opening. A pinned map
  stays pinned. Only the guest sees its local filenames.
- Mac and Linux passed strict Clippy, 765 library, 75 terminal and 242
  graphical tests. All 64 comparison files matched. Mac also exercised
  the installed browser, builder designs, hidden maps, rejection before
  admission and navigation from the verified local entry.
- The [fixture](tests/support/skirmish_maps.rs) gives the guest two
  differently named missions on identical terrain. A Mac guest with
  only the wrong starts was refused locally. With the right map also
  present, it joined Linux and reproduced all 235 ticks, the recording
  and the final save. [CI](tests/find_map.rs) exchanges recordings
  across native builds using the same fixture.

### Construction refunds at rules 107

- [X and abort](README.md#cancel-skirmish-construction) return an
  unfinished site's full cost. The draw check includes that potential
  refund and still charges for each facility the team needs to build.
- Mac and Linux passed strict Clippy, 765 library, 74 terminal and
  241 graphical tests. All 61 comparison files matched. Mac also
  [recovered and rebuilt on an installed map](tests/abort_installed.rs)
  with exactly the refunded amount.
- At tick 15 a Linux host and two Mac guests used the other system's
  save, cancelled the site, exchanged 37 credits and rebuilt. The
  recordings and final saves matched. The 35 remaining world hashes
  matched [the test](tests/abort.rs) that also sends invalid orders
  to the referee. The terminal rejects those before submission.

### Skirmish waypoints at rules 106

- [Ctrl and right click](README.md#skirmish-waypoints) or `waypoint`
  appends a stop to a move. Formation members receive separate stops.
  Tests cover ships, construction, busy units, clearing pending orders,
  partial progress and oncoming traffic in a one-tile lane.
- Mac and Linux passed strict Clippy, 759 library, 72 terminal and
  235 graphical tests. All 58 comparison files matched, including
  [waypoint interchange](tests/waypoint.rs) across a host change.
- In a live match each OS loaded the other's tick 5 save containing
  eight stops. The Mac guest appended a ninth after two arrivals.
  Both recordings, the last 25 ticks and final save matched the
  uninterrupted reference. Four-peer recovery also matched all 225 ticks.

### Joining a previewed skirmish

- [Terminal commands](README.md#inspect-or-join-from-the-terminal)
  and the guest form use [the same checks](src/host_settings.rs).
  Preview-based admission also checks the advertised turn limit.
  Manual connections and recovery keep their existing handshakes.
- A Linux host on Arena and a Mac host on Basin each accepted the
  other platform using `--from-host` with bots, teams and fog. All
  230 and 310 ticks respectively matched independent demos. Peer
  recordings and saves matched byte for byte.
- Both passed strict Clippy and 751 library, 70 terminal and 227
  graphical tests. All 55 comparison files matched the previous
  run. On Mac the [installed builder join](tests/join_installed.rs)
  refused a different local map before taking a seat, then joined
  with the correct terrain and verified a nondefault factory design.

### Host settings previews

- [Guest setup](src/display/browser/setup/fetch.rs) can import and
  verify an advertised opening before taking a seat. The host serves
  [bounded requests](src/peer/settings.rs) alongside normal admissions.
  A preview's turn limit expires with the endpoint or guest role.
- On Mac and Linux strict Clippy, 748 library, 68 terminal and 225
  graphical tests passed. The 55 comparison files matched each other
  and the previous rules 105 run. Mac also checked local installed
  design selection and rejection of differing terrain or opening state.
- A fragmented query from Mac to Linux returned the full seed, two
  bot seats, teams, fog and the free slot. Joining with those settings
  reproduced all 230 ticks, recording and save. A separate four-peer
  game moved from Mac to Linux and matched all 225 ticks.

### Point rockets in skirmishes at rules 105

- [Ground](src/world/projectile/rocket_test.rs) and [anti-air](src/world/projectile/rocket_air_test.rs)
  tests check missed shots, landing, separate and shared launchers,
  shields, armor, posthumous hits and expiry. The installed update
  has 69 eligible mounts. Campaign rocket timing stays unchanged.
- Mac and Linux passed strict Clippy, 739 library, 68 terminal and
  221 graphical tests. The 55 comparison files matched. Each platform's
  [recording](src/world/projectile/rocket_exchange.rs) resumed with
  the other's save at tick 15 with two rockets airborne. The live
  four-player host change matched all 225 ticks.
- On Mac the original and updated parameters each passed 149 map and
  terrain pairs, 131 skirmish resumes and 4,152 objects loaded across
  103 generic deployments. These checks use local archives only.

### Skirmish results

- [F4 and the terminal](README.md#skirmish-results) show the final
  roster and economy. [Report tests](src/world/report.rs) cover
  eliminated winners, draws, lost queues, refunds and save restoration.
  Earlier frames, turn limits and partial recordings hide the report.
- Mac and Linux passed strict Clippy, 729 library, 68 terminal and
  221 graphical tests. All 51 comparison files matched, including
  [team results](tests/teams.rs). The previous 50 files remained
  unchanged. The four-player live host change matched through tick 225.

### Installed skirmish factories at rules 104

- [D and the command line](README.md#skirmish-factory-choice) select
  a shared ED vehicle before launch. The local table offers EDUST1 with
  EDWCA1 or EDUOH1 with EDWCH1. Each costs 600 credits. Build times
  are 1,200 and 700 ticks respectively.
- [Installed production tests](src/skirmish/builders/installed/design_tests.rs)
  cover both players' payments, refunds, launches and replay. The
  [TCP test](src/display/browser/waiting/builders.rs) rejects a mismatched
  guest, retries on the same listener and transfers hosting to slot 1.
  Restoring the graphical setup checks models and the factory label.
- The [native comparison](src/world/design.rs) uses a synthetic table
  with three simultaneous builds, saves at tick 1,105 with 16 ticks left
  on each queue and verifies all three launches.
- Mac and Linux passed strict Clippy, 726 library tests, 66 terminal
  tests and 216 graphical tests. All 50 exchange files matched. The
  builder recording resumed from the other platform's save in both
  directions. A separate live four-player match transferred hosting
  from Mac to Linux at tick 10 and matched all 225 ticks. The Mac
  replayed the installed alternate design and resumed at tick 3,000,
  matching an uninterrupted 3,300 ticks.

### Skirmish patrols at rules 103

- [Patrol](README.md#skirmish-patrols) works in the terminal and window.
  Command tag 24 sends one destination. Snapshots store both endpoints
  in travel order. [Interchange tests](tests/patrol.rs) issue the order
  after moving, reverse at ticks 17 and 29 and restore at tick 20.
- Mac and Linux passed strict Clippy, 723 library tests, 64 terminal
  tests and 211 graphical tests. All 46 exchange files matched.
  In a fogged two-player match Linux took over from Mac at tick 15
  during the return trip. All 45 ticks, recovery checkpoints, recordings
  and final saves matched the uninterrupted run.

### Portable skirmish saves

- [F8 and saved-game setup](README.md#save-a-skirmish-during-play)
  support ordinary skirmish checkpoints. F8 saves the committed state
  while recording or showing intermediate frames. It skips existing
  names and the filename reserved for the final save.
- [Local](src/display/browser/setup/saved.rs) and [network tests](src/display/browser/waiting/load.rs)
  replace the input after opening setup. A guest joins a host with two
  bots from the original file and reproduces the next turn. Loaded setup
  never previews the units.
- Mac and Linux passed strict Clippy, 718 library tests, 63 terminal tests
  and 207 graphical tests. The 43 exchange files matched across systems
  and the previous rules 102 build. All three installed setup tests passed
  on Mac.

### Host-controlled bots

- [Host controls](README.md#host-controlled-bots) support skirmishes
  with two or more connected peers. The host reserves bot slots before
  admitting guests. Rehosting requires an explicit choice of bot slots.
  The [process test](tests/host_bots.rs) compares both legs with a single
  local demo, including every tick in the recordings.
- Mac and Linux passed strict Clippy, 718 library tests, 196 graphical tests and 62 terminal
  tests. All 43 exchange files matched one another and the earlier
  rules 102 build. A live Mac host ran slots 1 and 2 as bots with slot 3
  on Linux. After tick 10 Linux took over both bots and hosting. Traces,
  recordings, saves and recovery files matched through victory at tick
  225. The two-client and four-client matches ended identically.
- Press B in the Host form to edit slots. Use R to clear reservations.
  Address, port, local control and host slot survive draft edits.

### Custom teams in skirmish setup

- [Team editing](src/display/browser/setup/teams.rs) works before local
  or network play. The editor holds changes until confirmation. Cancelling
  or trying to assign everyone to one side leaves the match unchanged.
  The initial map search now prefers a playable opening.
- Mac and Linux passed strict Clippy and 183 graphics tests. Coverage
  includes 16 slots, three window aspect ratios, custom team IDs and
  save comparisons with direct launches. All three installed skirmish
  tests passed on Mac. Rules, protocol and snapshots are unchanged.

### Island draws and shoreline combat at rules 102

- [Island tests](src/world/island_tests.rs) cover the firing distance
  threshold, team changes, casualties, fog, bridges and restoring saves.
  The [interchange test](tests/island.rs) saves at tick 15 and verifies
  the draw on tick 16 after the last reachable opponent falls.
- Of 171 installed map and player count combinations, five free-for-all
  openings drew immediately on this installation. Aegean Sea drew with
  two through four players. Hamburg and Wien drew with two. The setup
  screen lets players adjust those settings before connecting.
- Mac and Linux passed strict Clippy, 712 library tests, 60 terminal
  tests and 177 graphics tests. All 43 exchange files matched byte
  for byte. Mixed replay, save and TCP handoff tests passed including
  the flight and island cases. Live 2v2 fog play matched uninterrupted
  play through tick 225 despite a host change and slot reclamation.

### Construction on installed skirmish maps

- [Skirmish setup](README.md#installed-skirmish-maps) now accepts
  `--builders --browse "$WD"` or `--builders --mission "$WD" NAME`.
  Installed placement and parameters are checked before committing the
  match. Recovery uses the selected terrain and the saved recipe.
- Mac and Linux passed strict Clippy, 704 library tests, 60 terminal
  tests and 176 graphical tests. All 36 interchange files matched the
  previous build. The live 2v2 host switch matched through tick 225.
  On Mac, `cargo test --locked --features graphics --bin moon2510 -- --ignored display::browser::setup:: display::browser::waiting::`
  with `MOON_WD` set also passed all three installed skirmish checks,
  including a real TCP join, checkpoint, reconnect and second turn.
- Deferred campaign regression for the final pass. The optional installed
  test `installed_chooser_orders_survive_handoff_and_victory` failed
  on 69435d32 and this build at the journal victory check. See
  [DRIFT.md](DRIFT.md#campaign-journal-regression).

### Installed skirmish maps

- [Map setup](README.md#installed-skirmish-maps) supports local play, hosting,
  joining and recovery. All 36 eligible installed previews matched direct
  launches. Set `MOON_WD` to the WDFiles directory and run
  `cargo test --locked --features graphics --bin moon2510 installed_skirmish_maps -- --ignored`.
  The [loose terrain test](src/display/browser/waiting/loose.rs) replaces
  the file before joining, restores it and retries through turn one.
- Mac and Linux passed strict Clippy, 704 library tests, 59 terminal tests
  and 174 graphical tests. All 36 interchange files were byte-identical
  across systems and to the original rules 101 run. A live fogged 2v2
  switched from a Mac host to Linux after tick 10. A guest reclaimed its
  slot while a partial connection stayed open. All ticks, recordings,
  saves and recovery files matched across peers to victory at tick 225.

### Recovery from skirmish setup and bot takeover

- [Network setup](README.md#recover-from-a-disconnect) accepts rotating
  autosaves and recovery files. The [reconnection test](src/display/browser/waiting/reconnect.rs)
  replaces a guest's input file after preview, joins a direct host with
  the original bytes and compares both new files after a purchase.
  The client checks output paths before opening the form.
- [Bot tests](src/skirmish/relief.rs) cover a new controller taking over
  a team or solo position with money stranded at a blocked factory.
  Traffic alone does not warrant a refund.
- Mac and Linux passed strict Clippy, 704 library tests, 58 terminal
  tests and 168 graphical tests. All 36 network and economy files matched
  each other and the first rules 101 build. The live 2v2 recovery with
  an interrupted connection at tick 10 again matched through tick 225.

### Skirmish attack-move at rules 101

- [Attack-move and guard](README.md#skirmish-attack-move) work with
  formations, ship movement, fog, shared sight, beams and separate
  anti-air weapons. [Combat tests](src/world/advance_fire_tests.rs)
  restore between ticks while firing and losing contact.
- [Three TCP peers](tests/advance_peer.rs) restored at tick 15 during
  a fight. A rolled-back gift applied once on resubmission. Each save
  and tick report agreed with the uninterrupted run. [Mixed replay](tests/advance.rs)
  covers friendly bypass, the first kill, arrival and a later attack.
- Strict Clippy, 701 library tests and 161 graphical tests passed on both
  Mac and Linux. The two platforms matched all 279 outputs and the
  live four-peer run through tick 225 with interrupted admission and
  host migration. A rules 100 host rejected rules 101 guests before play.
  Native Windows cross-OS live play remains open.

### Concurrent recovery admission at rules 100

- [Recovery](src/peer/recovery.rs) checks each complete offer against
  the host and all admitted guests. A duplicate, stale offer, wrong
  mode or conflicting command history leaves the other players in the
  lobby. A disconnected guest releases its slot and offer. Final
  confirmation still needs everyone. Protocol 9 is unchanged.
- In a live 2v2 fog game, Mac P0 hosted to tick 10. While the new Linux
  host P3 had a partial offer for P0 open, the real P0 joined, dropped
  and rejoined. All four peers matched through tick 225 including saves,
  recordings, recovery files and traces. Offline replay and a separate
  uninterrupted game agreed.
- Mac and Linux passed strict Clippy, 690 library tests, 55 terminal tests
  and 157 graphical tests. All 33 regenerated network and economy files
  matched on both systems and the previous rules 100 build. Linux passed
  [six lobby](tests/lobby.rs) and five recovery CLI tests with a 1 MiB
  stack. CI now runs headless graphical tests on all three systems.

### Network setup at rules 100

- [Network](README.md#host-or-join-from-the-window) opens from the
  skirmish screen with N. The [form](src/display/browser/setup/network.rs)
  retains settings through a failed connection. Its preview stays local
  until the player starts the host or join worker.
- A [three-player TCP test](src/display/browser/waiting.rs) replaces a
  disconnected guest through the form. The replacement types the bound
  port, picks the host and guest slots and receives a gift on turn one.
  All three saves agree. Strict Clippy and 157 graphical client tests
  passed on Mac and Linux. The form supports IPv4 and fresh synthetic maps.
  Recovery and installed maps still use direct launches.

### Production and team draws at rules 100

- In skirmishes, [cancel a paid order or run a site automatically](README.md#skirmish-production).
  Manual commands settle before automatic purchases. Producer ID breaks
  ties. The [refund](tests/cancel.rs) and [repeat](tests/repeat.rs) cases
  exercise refunds, gifts, launch order and restoration between purchases.
- [The draw regression](tests/refund_draw.rs) ties up all 1,000 team
  credits behind four blocked doors. After loading at tick 25 the owner
  cancels a vehicle and sends the refund to an ally who launches at tick 45.
  This also covers reversed input arrival order.
- [Builder teams](src/world/construction.rs) can still play if one side
  can fund an attacker with another member's mining proceeds. The tests
  cover overlapping mine ranges and a one-credit margin. Movable builders
  still get a generous estimate of ore they could reach.
- Strict Clippy passed on Mac and Linux at the intermediate rules 98 and
  99 checkpoints. All 270 and then 273 output files matched, including
  mixed replay. In both live four-player matches a Linux host took over
  from Mac at tick 10. All peers agreed through tick 225.
- At rules 100 the same live handoff matched again. Mac and Linux agreed
  on all 276 files, including the new blocked-order replay. Mixed replay,
  687 library tests and 55 terminal tests passed. Native Windows live
  play remains unverified.

### Graphical waiting room

- Add `--window` to [host and join](README.md#play-between-machines).
  The host shows confirmed slots and the bound address. Guests see
  their local settings. During recovery the host shows confirmed offers
  and outstanding player slots before the final handshake.
- The [worker tests](src/display/browser/waiting.rs) cancel a host,
  reject a duplicate, drop and replace a waiting guest, then confirm
  the same five ticks and a credit transfer across three TCP peers.
  The layout tests run without opening a desktop window.
- On Mac and Linux the 145 graphical client tests, 677 library tests,
  strict Clippy and all 24 network-related files passed. A separate
  live terminal run crossed the same Mac to Linux host change at tick
  10 and matched through tick 225.

- The [setup checkpoint](https://github.com/Doridian/Moon2510/commit/97c0b476)
  passed a local three-platform comparison with native Windows MSVC,
  Linux and Mac outputs. All 267 files, including the rally recording and
  mid-game checkpoint, agreed. Mixed replay passed on Mac.

### Concurrent lobby admission, protocol 9

- A silent socket used to block all subsequent admissions until the
  host's 300-second read timeout. The host now advances pending headers
  independently and notices disconnected guests without another join.
  [CLI tests](tests/lobby.rs) keep silent and partial connections open
  through a three-player finish. Header bytes and protocol are unchanged.
- Strict Clippy and 677 library tests passed on Mac and Linux. All 24
  regenerated network, recovery and production artifacts matched each
  other and the previous rules 97 build. Live 2v2 handoff still matched
  tick for tick through team 1's victory at 225.
- The three native builds at [rules 95](https://github.com/Doridian/Moon2510/commit/9bcd7083)
  matched all 264 files, including the gift recording. Mixed replay and
  recovery passed on Mac.

### Skirmish controls and stalemates at rules 97

- [Windows MSVC and Linux](https://github.com/Doridian/Moon2510/actions/runs/52689778679)
  completed before the queued Mac job was cancelled. A local Apple
  silicon build at `8824b933` matched all 267 files and passed mixed replay.

- [Control groups](src/display/groups.rs) use Ctrl and a digit to assign.
  Recall checks survival, ownership and map layer. Local bookmarks restore
  the bindings. Recording and network formats are unchanged.
- Arena bots can [combine balances](src/skirmish/relief.rs) for a launch.
  Matching totals and slot order pick one factory and avoid double payment.
- A factory with no possible exit cannot keep a battle of unarmed scouts
  alive. Mobile blockers can move. An air defense vehicle can collect the
  last deposit. Tests cover 99 versus 100 credits and cargo in transit.
- Mac and Linux passed 675 library tests, strict Clippy and the 267-file
  comparison. The Mac passed 140 graphical client tests. The live 2v2
  game with a Mac to Linux host change reproduced all 225 ticks.
- [Native lobby CI](https://github.com/Doridian/Moon2510/actions/runs/52686390094)
  passed on all three platforms, including TCP capture playback.

### Local skirmish setup

- Run `cargo run --locked --features graphics -- skirmish` from `rust/`.
  The [setup screen](src/display/browser/setup.rs) uses the same match
  initializer as direct launches. The preview uses actual placements and
  cannot open a recording. File errors leave the user in the menu.
- The window shows synthetic Arena and Basin starts. Network matches
  still use `host` and `join` to specify the address and match settings.
- Tests compare direct and menu opening saves, verify selection at
  different window sizes and check start labels through 16 players.
  The local layout was inspected using an offscreen CPU rendering.

### Assembly points and team draws at rules 96

- [Skirmish rally points](README.md#skirmish-rally-points) work at
  factories and builder bases. The [interchange test](tests/rally.rs)
  resumes before the first of two paid launches, clears the point and
  verifies that only the first vehicle moves.
- Fixed a premature draw introduced with gifts. When only one factory
  has a free exit, its owner can still receive credits from a living
  teammate. Count transferable balances in the builder draw test too.
  A gift must actually execute before the recipient can spend it.
- Strict Clippy and 666 library tests passed on Mac and Linux. All 267
  files matched across both builds. The Mac passed 127 graphical client
  tests. The live Mac to Linux 2v2 handoff matched through tick 225.
- Windows MSVC, Linux and Mac matched all 262 files from
  [rules 94](https://github.com/Doridian/Moon2510/commit/0fff8b02),
  including the four-player team checkpoint. Mixed replay passed on Mac.

### Team credit transfers at rules 95

- [Give credits](README.md#team-skirmishes) in the terminal or tactical
  client. Purchases and gifts draw from one balance in command order.
- [Three-player TCP test](tests/give.rs) puts the host in slot 1. Slot 0
  orders production and gives its remaining 400 credits to the host.
  Both resume after turn one. A second gift funds another vehicle that
  turn. The enemy's invalid order consumes its sequence number.
- The native comparison includes `give.rec` and `give.save`. To rerun
  the transfer portion, use `cargo test --locked --test give`.
- Mac and Linux matched on all 264 files. Both passed strict Clippy
  and 660 library tests. The Mac passed 124 graphics client tests.
  The live 2v2 host change still matched the offline game at tick 225.
- At [the lobby checkpoint](https://github.com/Doridian/Moon2510/commit/b2c8919e)
  all 258 files from Windows MSVC, Linux and Mac agreed byte for byte.
  Mixed TCP capture playback, replays and recovery passed locally.
  A live match with a native Windows participant is still open.

### Skirmish teams at rules 94

- Start a [team match](README.md#team-skirmishes) with
  `--arena --teams 0,1,0,1 --seed 12 --fog`. Host migration, saves
  and replays keep the assignments. Allies share vision, including in
  tunnels. Bots ignore friendly targets. A forged history revealing a
  tile to only one ally fails restore.
- In a live four-process run, Mac slots 0 and 2 played against Linux
  slots 1 and 3. Slot 0 hosted ten ticks, then slot 3 took over by TCP
  recovery. Team 1 won on tick 225. Both legs produced identical
  saves, recovery bundles, recordings and traces at all four peers.
  The offline run and both replays matched.
- Mac and Linux passed strict Clippy and 657 library tests. The Mac
  passed 118 graphics tests. The native workflow now includes 12 TCP
  streams and four team match artifacts in its 262 files.

### Multiplayer checks at rules 93, protocol 9

- [TCP interchange](tests/crossplay.rs) records 12 directional byte
  streams in a single three-host match. All 12 matched across Mac and
  Linux. Local peers then used mixed captures and reproduced the
  uninterrupted simulation, recording and saves. The native workflow
  includes Windows MSVC as a third sender. Live Windows remains open.
- [Sixteen players](tests/max_players.rs) join in reverse slot order,
  then slot 15 hosts from slot 0's checkpoint. One turn carries all
  4,096 orders. Every machine checks the exact committed turn, each
  tick and the full save against offline play.
- Joins for three or more players require an explicit slot. Network
  output paths are checked before connecting. A late autosave conflict
  still preserves the last good checkpoint and recording. If one link
  fails during desync reporting, the host retains the original error
  and still attempts to notify the other guests.
- For new games and ordinary saves the host now verifies each guest
  on arrival. Already admitted guests keep their seats when someone
  else supplies a duplicate slot or the wrong map. Reconnecting before
  the match starts can reclaim a disconnected seat. Recovery still
  requires a common checkpoint across the complete roster.
- Strict Clippy and 649 library tests passed on Mac and Linux. The Mac
  passed 111 graphics tests. Both passed recovery on a 1 MiB main stack.
  The live 200-tick Mac/Linux flight handoff also passed.

### Anti-air and UFO shots at rules 93

- [Plasma travel](DRIFT.md#anti-air-plasma-and-ufo-pairs-at-rules-93)
  now covers all 18 installed mounts. The aviation replay checkpoints
  a twin anti-air volley at tick 25 and checks its impact on tick 27.
  A separate test saves a primary and dedicated anti-air volley fired
  one tick apart and rejects inconsistent ammunition or reload state.
- Mac and Linux passed strict Clippy, 647 library tests and the same
  246 generated files. The Mac passed 107 graphics tests. Mixed playback
  passed 52 replay checks and two recoveries. The live 200-tick Mac to
  Linux to Mac handoff passed.

### Ground plasma at rules 92

- [Ground plasma](DRIFT.md#ground-plasma-at-rules-92) uses the same
  projectile queue as ion shots. The movement replay saves a twin
  volley at tick 10. It hits at 15. The view filters both trail
  endpoints through fog on the selected layer.
- All six installed campaign tests, 59 script checks and 50 installed
  recovery tests passed. The LC4 script comparison now covers capture with and without
  fog and HQ loss with and without a paid replacement. Fogged victories
  on seed 12 came at LC4 tick 3,799, UCS2 tick 60,077, UCS9 tick 40,506
  and UCS10 tick 56,459.
- Strict Clippy and 642 library tests passed on Mac and Linux. The Mac
  passed 107 graphics tests. All 246 generated files matched. Mixed
  playback passed 52 replay cases and two recoveries. Live tests passed
  the 200-tick flight handoff and three-player ED6.

### Original and updated ion ammunition at rules 91

- [Both profiles](DRIFT.md#ion-speed-by-archive-at-rules-91) survive a
  save on every tick of a three-tile shot. The original hits on tick 11
  and Update21 hits on tick 9. Mismatched shot and launcher speeds fail
  restore. The ED2 training yard cannot contain live projectiles.
- Using `Levels.wd` with each of `Parameters.wd`, `update002.wd` and
  the complete WDFiles directory passed 74 map pairs, 63 skirmish
  resumes and 53 deployments each. The script comparison matched
  12,828 invocations across 190 images.
- Validate anti-air guns when reading factory designs and reinforcement
  profiles, before units arrive. All 17 installed checks covering mounts,
  factories and future waves passed.
- Mac and Linux passed strict Clippy and 636 library tests each. The Mac
  passed 107 graphics tests. Both platforms produced 246 identical files.
  Mixed playback passed 52 replay cases and both recoveries. Live checks
  covered the 200-tick flight handoff and three-player ED6.
- At rules 89 and [rules 90](https://github.com/Doridian/Moon2510/actions/runs/52683178685)
  the local Mac matched all 246 Windows and Linux files, with 52 replay
  and two recovery checks across the three sets at each version.

### Ion projectile travel at rules 90

- [Ion shots](DRIFT.md#ion-projectile-travel-at-rules-90) now store
  launch geometry and age. The tactical display draws a violet diamond
  and a trail only through visible cells on the selected layer.
- The LC3 artillery replay saves a live projectile at tick 295. It
  strikes at 297. The second shot launched at 308 keeps flying after a
  stop order at 310 and saturates its target at 319. Tests cover a
  missed aircraft, a second hull in the line of fire, a launcher lost
  to simultaneous fire and invalid launch records.
- All 246 generated files matched on Mac and Linux. Both passed strict
  Clippy and 630 library tests. The Mac passed 107 graphics tests.
  Mixed playback passed 52 replay cases and both recoveries. The live
  200-tick flight and three-player ED6 handoff also passed.
- At rules 88 the Windows and Linux builds produced 246 files identical
  to the local Mac. Replaying all three sets on Mac passed the 52
  interchange and two recovery checks.

- All six installed campaign checks passed. The wider run covered 57
  installed script checks and 52 recovery tests, including the ED1
  reruns below. All passed after those fixes. An extra save guard rejects ion damage on the launch
  tick of the very first possible shot. The Linux library rerun with
  that regression passed 631 tests.
- Under fog ED1 grants the builder at 21,680. The old ore test stopped
  at 18,400. Both ED1 tests now require all five economic events before
  the first raid, with handoffs between 23,335 and 23,965. ED2 and ED10
  keep their previous deadlines.
- The delayed-harvest verifier calls defenders back to the base when
  it withholds the first harvest order. That run reached combat at
  26,931, evacuated at 61,495 and won at 61,746. Standard ED1 won at
  61,645. Neither the mission nor its regular pilot gained extra time.

### Ion guns at rules 89

- [Ion shots](DRIFT.md#ion-weapons-at-rules-89) drain shields and
  disable armed ground vehicles without reducing hull HP. The HUD and
  terminal label the gun for its owner. Tests exercise all eight mounts,
  forged loads, cancellation, return fire and permanent saturation.
- The artillery replay saves at 295 with 591 electronics damage on the
  ion target. It recovers at 306, returns fire at 307 and reaches 1,024
  at 308. The electrical and thermal duels share that checkpoint.
- All six full campaign checks passed. UCS6 won at 81,313 with fog and
  69,252 without. Salvage, LC9, UCS6 and its scouting check agreed with
  the scripts. The three corresponding host recovery tests passed.
- Apple silicon and x86-64 Linux passed strict Clippy and 625 library
  tests. All 246 files matched, including 52 mixed replay checks and
  two recoveries. The live flight and ED6 handoffs passed. Mac passed
  106 graphics client tests and both installed ion display tests.

- The wider installed library run passed 186 of 189 on the first try.
  The other three passed separately. The ED6 open-map victory moved
  to 30,450 while the fogged script still matched at 30,854. LC7 now
  avoids wasting 80 credits on power it cannot use. The script confirmed
  victory at 91,136 with 460 credits. The ED6 TCP handoff needs native
  artifacts or live peer settings, now explicit in the commands below.

### Climate and cooling at rules 88

- [Climate](DRIFT.md#climate-and-cooling-at-rules-88) now contributes
  to the terrain fingerprint. The owner sees the ambient floor beside
  the heat limit. A weather tick updates temperatures after combat.
- The [daylight replay](src/world/lc3/tests.rs) carries a cooling hull
  across two restores at 6,335 and 6,340. The next point falls at
  6,342. The hull reaches the night floor at 9,632 and warms at dawn.
  [Weather tests](src/world/thermal/weather_test.rs) cover construction
  and shots on the refresh tick, forged timers and terminal padding.
- ED7 lost all defensive buildings by 100,466 before its pilot accounted
  for ambient heat. The script now confirms victory at 77,034. ED8
  missed its deadline by six buildings. Limiting diversions under fog
  cleared the district at 49,203 and won at 52,570. ED10 won at 40,211
  and LC3 at 28,486. All four runs used the installed scripts.
- Three recovery checkpoints now cross ED7 deliveries from 2,994 and
  the subsequent top-ups, the first ED8 capture at 52,267 and consecutive
  ED10 deliveries on 5,832 and 5,833.

- The UCS9 pilot advances the allied laser tanks together for one wave.
  The script matched victory at 40,304. All six campaign checks passed.
  ED7, ED8 and ED10 also won without fog at 72,186, 67,518 and 34,252.
- Apple silicon and x86-64 Linux passed strict Clippy and 615 library
  tests. All 246 files matched. Mixed playback passed 52 replay cases
  and both recoveries. Live ED6 handoff and the 200-tick flight passed
  Mac to Linux to Mac. Mac passed 106 graphics client tests.
- Windows and Linux output from [the thermal build](https://github.com/Doridian/Moon2510/actions/runs/52680060638)
  also matched the local Mac on all 246 files at rules 87. The Mac
  consumed all three platforms’ recordings in 52 replays and two
  recovery tests.

### Thermal beams at rules 87

- [Thermal beams](DRIFT.md#thermal-beams-at-rules-87) split each
  projectile into five pulses. Heat through shields can destroy a hull
  with full HP. The client shows the owner its temperature and limit.
- The [artillery replay](src/world/lc3/tests.rs) saves at tick 295 with
  both a thermal and an electrical attack in progress. At 296 one hull
  cools before taking the next pulse. It survives at the exact limit at
  305 and dies at 318. Tests reject forged hull limits in LC3 and ED10.
- With electrical shutdown enabled, the full UCS campaign and its
  optional shipment passed after the first rules 86 push.
- The ED pilots finish a paid burst before retargeting. They use hull
  limits and visible shields to plan shots. Current enemy heat stays
  private. On seed 12 the following missions won in both modes.

  | Mission | With fog | Open map | Change |
  | --- | ---: | ---: | --- |
  | ED7 | 72,287 | 72,186 | Limit pursuit on an open map so the army can intercept the next wave. All 19 waves matched the script with fog. |
  | ED8 | 73,780 | 66,710 | Maintain production and group the open-map advance around the fourth marker. The script confirmed four captures from 73,477 to 73,780. |
  | ED10 | 39,706 | 36,575 | Expand to eight factories and reposition before timed raids. The script confirmed waves at 15,824 and 30,324. |

- [Recovery checks](tests/recovery_cli.rs) now inspect two ED7 refills
  from tick 3,021 and a follow-up at 3,028, the first ED8 center changing
  owner at 73,477 and two ED10 refills on ticks 5,523 and 5,524.

- In UCS9, walkers back off between shots, guard the commander and
  sweep explored territory. Allied lasers cover the northern approach.
  The script matched UCS9 victory at 41,112 and UCS10 at 52,924.
  All six installed campaign checks and all seven ED7, ED8 and ED10
  host recovery cases passed.
- Strict Clippy and 602 library tests passed on Apple silicon and
  x86-64 Linux. All 246 generated files matched byte for byte. Mixed
  playback passed 52 cases and both recovery tests. Live Mac to Linux
  to Mac flight matched for 200 ticks. All three peers also passed
  the ED6 handoff run. Mac passed 104 graphics client tests.

### Electrical shutdown at rules 86

- [Vehicle electronics](DRIFT.md#electrical-shutdown-at-rules-86) can
  pause movement, shields, ammunition and both mounts. The owner sees
  the recovery time or a permanent outage. A skirmish can end in a draw
  when neither side can ever fire again.
- The [LC3 exchange](src/world/lc3/tests.rs) saves with both a live beam
  and a disabled enemy. The gun comes online at 372 and fires at 373.
  Save checks reject electrical damage beyond hull loss, an active
  firing check during shutdown or a charged shield on a disabled unit.
- With fog, ED10 lost all its guns after the first raid. Keeping attacks
  on unarmed buildings local and scouting earlier led to victory at
  16,880 with fog and 13,446 without it on seed 12.
- The full ED and LC campaigns passed. In UCS7 the last walker fell
  with twelve LC buildings left. Starting the retreat three tiles
  before firing range kept the walkers alive. The installed mission
  won at 141,774 with fog and 92,634 without it.
- Mac and Linux passed strict Clippy and 583 library tests. The Mac
  passed 103 graphics tests. All 246 files, 52 mixed replays, two
  recovery checks, the 200-tick flight and three-peer ED6 match agreed.

### Electric beams at rules 85

- [LC electric beams](DRIFT.md#electric-beams-at-rules-85) split damage
  over three ticks. The LC3 interchange saves between pulses. Restore
  checks the mount, remaining reload and ammunition spent. ED7 and ED10
  reject guns that would use both a courier and an internal refill.
- The ED10 bot stalled under fog after combat timing changed. Spare
  helicopters now start scouting at tick 10,000 using known contacts.
  The installed mission finished at 17,587 with fog and 13,143 without.
  All six campaign CLI tests and ten installed recovery tests passed.
- Strict Clippy and 568 library tests passed on Mac and Linux, plus
  102 graphics tests on Mac. The 246 generated files matched, as did
  52 mixed replays, two recovery checks and all 200 ticks of a live
  flight match with two changes of host.

### Carrier reservations at rules 84

- [ED carrier handoffs](DRIFT.md#ed-carrier-reservations-at-rules-84)
  now have a cancellable reach and stationary retraction. Tests cover
  carrier and site death, competing orders, blackouts and malformed
  saves. The client shows the owner each phase.
- The full ED campaign, twelve script comparisons, 45 installed
  library checks, seven client checks and 21 recovery cases passed.
  ED7 won with fog at tick 75,721 and without fog at 75,014. ED8
  finished at 35,400 and 21,866. Recovery at 35,095 precedes the
  first capture by two ticks.
- [Three ED6 peers](src/interchange/dam.rs) took turns hosting on
  Mac, Linux, a second Mac process and the original Mac process.
  Each recovery rolled back one turn to tick 215, 265 or 300. All
  ticks through 355 matched the recording, including pickup at 218,
  delivery at 268 and the first installments at 301.
- Strict Clippy and 556 library tests passed on Mac and Linux.
  The Mac passed 102 graphics tests. All 246 files, 52 mixed replay
  checks and two recovery checks matched. The separate live flight
  session reproduced 200 ticks through both host changes.

### ED refinery unloading at rules 83

- [Dock timing](DRIFT.md#ed-refinery-unloading-at-rules-83) applies to all
  nine ED missions with mining. The client shows unloading and payment
  separately. Saves reject impossible overlaps between dock work and
  payments. ED setup rejects leftover skirmish deposit orders and the
  other seats cannot command ED harvesting.
- The ED6 replay saves both docks seven ticks into unloading. The ED10
  recovery test changes hosts before the first load enters the queue
  and again during simultaneous payments. ED8 changes hosts at 32,065,
  two ticks before the first command center changes hands.
- Twelve installed script checks, the ED campaign, 21 TCP recoveries,
  45 installed library checks and six client tests passed. ED7 won
  with fog at 72,287 and without it at 72,186. ED8 won at 32,370 and
  21,361 respectively. The pad test now waits through ED10’s briefing.
- Strict Clippy and 545 library tests passed on Mac and Linux. The Mac
  passed 101 graphics tests. All 246 files matched, along with 51
  mixed replay checks and two TCP recovery checks. The live flight
  session matched for 200 ticks across both host changes.

### Multiple mines and refineries at rules 82

- [Independent production](DRIFT.md#ed6-ed7-ed8-and-ed10-mining-at-rules-82)
  covers the four missions with supplied mining sites. The HUD and
  terminal show progress at the selected building. Restore checks
  reject impossible vein choices, loads switched between disjoint
  mining areas and sales closed by combining work from two sites.
- The ED6 interchange case saves two simultaneous sales. ED7 saves
  two mines competing for the last ore in one vein. The installed ED10
  recovery case changes hosts while four refineries are selling.
- ED6, ED7, ED8 and ED10 won with and without fog. With fog, ED7
  finished at tick 72,186 after 19 waves. ED8 finished at 47,621.
  The installed script checks, all ten ED missions in sequence,
  eight host recovery cases and five client tests passed.
- Linux and Apple silicon passed strict Clippy and 538 library tests.
  All 246 replay files matched, as did 51 mixed replay tests and two
  recovery tests. The live Mac to Linux to Mac handoff reproduced
  all 200 ticks after a retry on a free port.
- [Native CI at rules 81](https://github.com/Doridian/Moon2510/actions/runs/52654730152)
  passed on Windows, Linux and macOS. Both x86-64 artifact sets matched
  all 246 locally generated Apple silicon files.

### ED5 and ED9 mining at rules 81

- [Builder grants and carrier orders](DRIFT.md#ed5-and-ed9-mining-at-rules-81)
  cover both missions. Tests restore a load during the ED5 cutscene and
  a sale after the ED9 radar objective. Both reject a forged later grant.
- ED5 won at tick 33,420 after five waves. ED9 reached all four goals
  at 4,794. The installed ED campaign, three recovery tests, four UI
  tests and the custom factory check passed.
- Linux and Apple silicon passed strict Clippy and 531 library tests.
  All 246 generated files, 51 mixed replay tests and two recovery tests
  matched. The live Mac to Linux to Mac handoff matched for 200 ticks.
  A separate run combining native Windows and Linux files at rules 78
  with local Mac files passed the same 53 tests.

### ED2 and ED4 mining at rules 80

- [Shared mine and refinery timing](DRIFT.md#ed2-and-ed4-mining-at-rules-80)
  covers ED1, ED2 and ED4. The ED2 synthetic replay saves during a
  sale just before the first wave. The ED4 test uses an imported carrier
  and a free plant through extraction, payment and closure.
- The installed ED2 script won at tick 50,786 after six waves and sent
  350 credits home. ED4 won at 90,016 and sent 700. The separate ED4
  loss case still matched. Both home carriers retained their identities
  across the ED2 TCP handoff. The complete installed ED campaign and
  all seven ED2 and ED4 recovery tests passed.
- Strict Clippy and 528 library tests passed on Linux and Apple silicon.
  All 246 generated files matched. All 51 mixed replay and two recovery
  tests passed. The live flight check matched across two host changes.
- Native Windows and Linux CI files from [rules 78](https://github.com/Doridian/Moon2510/actions/runs/52652620284)
  matched all 246 local Apple silicon files.

### ED1 mine timing at rules 79

- [Mine progress](DRIFT.md#ed1-mining-at-rules-79) persists through
  blackouts, host changes and saves. Tests check the last partial load,
  competition for pickup, power release, destruction and rebuilding.
  A forged grant date must leave time for all mining as well as sales.
- Both installed script checks faced waves at 18,400 and 36,800. Normal
  harvest won at tick 46,192 and the delayed run won at 49,121.
  The synthetic raid resumes during sale 65, with the next load already
  in progress. Its second wave arrives during evacuation.
- The installed ED campaign passed, as did the TCP host changes at
  extraction, pickup and sale. Both the graphical and terminal progress
  checks passed.
- Apple silicon and Linux passed strict Clippy and 528 library tests.
  All 246 synthetic files matched. The mixed run passed 51 replay and
  two recovery tests. A live 200-tick flight game matched on both peers
  and on replay through two host changes.

### ED1 ore sales at rules 78

- The [previous three-platform comparison](https://github.com/Doridian/Moon2510/actions/runs/52637645185)
  passed at `19ffe7a0`. Windows still needs a live multiplayer run.
- ED1 now [pays for ore over time](DRIFT.md#ed1-refinery-at-rules-78).
  The queue survives saves, blackouts and host changes. The world checks
  ore, credits and the time needed to build and deliver. The session also
  checks elapsed time since the constructor grant.
- The installed script checks won at 24,174 ticks with immediate harvesting
  and 27,002 with a delayed start. Both faced ten LC arrivals at 18,400 and forwarded 10,000
  credits. The synthetic raid resumes mid-sale at 5,170 and plays through
  two waves. The installed TCP regression switches hosts during a sale.
- Strict Clippy and 518 library tests passed on Apple silicon and Linux.
  All 246 generated files matched. The mixed run passed 51 replay and
  two recovery tests. A live flight game changed hosts from Mac to Linux
  at tick 30 and back at 50, matching an uninterrupted run for 200 ticks.
  The full installed ED campaign passed, including cancellation and refund
  of partially funded SDI after artillery finished.

### ED automatic orders at rules 77

- The [ED7 and ED10 bot](src/skirmish/ed6.rs) reserves this turn's
  construction spending, replaces a lost supply fleet if a tank needs
  ammunition, then orders combat vehicles. The ED7 regression checks
  base 3, fallback to base 4 when occupied, and no duplicate purchase
  after restoring a pending order. ED10 covers a competing factory,
  exact funds, blackout and both kinds of busy base.
- The bot uses the existing commands. The rules, snapshot and TCP
  versions are unchanged. Both replacement regressions passed, along
  with strict Clippy, 512 library tests and 98 graphics client tests.
  The installed ED7 and ED10 assaults both won with and without fog
  using seed 12, including periodic save and restore checks.

### Powered ED depots at rules 77

- The installed opening checks confirm ED7 has 2,800 spare power and
  ED10 has 850 after activating all three depots. Each draws 50.
  The terminal and tactical view show power and countdowns to the owner.
- [Direct service](src/world/supply/depot.rs) fills both magazines after
  21 ticks beside a powered depot. The [tests](src/world/supply/depot_test.rs)
  cover departure, outages, depot loss, helicopter deliveries during a
  blackout and invalid saved assignments. See [differences from C++](DRIFT.md#ed-depot-service-at-rules-77).
- The synthetic [ED10 replay](src/world/ed10.rs) restores at tick 15,820
  with 12 ticks left for tank 46. The raid arrives at 15,824. A courier
  supplies tank 35 at 15,825 and the depot fills tank 46 at 15,832.
- The full installed ED campaign and all five ED7 and ED10 host recovery
  scenarios passed on Apple silicon. Five client checks and five depot
  service tests passed. Linux passed 511 library tests. Strict Clippy
  passed on both platforms.
- All 246 Mac and Linux files matched. The Mac replayed the mixed
  checkpoints and passed 51 replay and two recovery tests. A live
  synthetic flight match moved from Mac to Linux at tick 30 and back
  at tick 50. Both peers' traces, saves, recordings and recovery files
  matched. The full 200 ticks matched the uninterrupted run.
- ED1 needs
  a supply route before finite magazines can apply to its opening army.

### ED7 and ED10 helicopter orders at rules 76

- At [fb5a27bf](https://github.com/Doridian/Moon2510/actions/runs/52636027547)
  all six installed campaign CLI tests passed locally. Apple silicon,
  Linux and Windows MSVC produced 246 byte-identical files. All 51
  mixed replay checks and both recovery checks passed on the Mac
  using the three sets of files.
- The [native comparison at fae6bfb7](https://github.com/Doridian/Moon2510/actions/runs/52468088838)
  and all six installed campaign CLI tests passed before this change.
- Select a powered base with **3**, then **C** for a courier. Terminal
  commands include `courier 3` on ED7 and `courier 9` on ED10.
  [Production](src/world/production.rs) shares the base queue with ore
  haulers. [Supply](src/world/supply/couriers.rs) keeps the blueprint
  after losses and records each launch tick, payload and ongoing order.
  Wire tag 16 is new. The handshake already requires matching rules.
- The ED7 replay saves at tick 1,000 with 180 production ticks left and
  launches helicopter 163 at tick 1,180. The ED10 blocked-exit test holds
  through tick 15,820 and launches before the first raid. Installed ED10
  TCP recovery rolls back to 1,620. Both replacement hosts reproduce a
  single launch at 1,625 with all 500 weight units and no second debit.
- The [order tests](src/world/supply/order_test.rs) exercise queue
  conflicts, power loss, cancellation and rebuilding after both original
  couriers die. Five graphics and terminal checks passed on Apple silicon.
  See [behavior differences](DRIFT.md#ed-helicopter-production-at-rules-76)
  for the mixed queue and payment limits.

### Restore checks after d85b9c63

- Added installed deployment checks for ED3, ED6, LC4–6 and UCS8–10.
  [Shared validation](src/world/air_roster.rs) checks surviving placements
  against the starting mission. The objective still permits LC4 capture
  and LC6 radar handover. ED3 checks the future convoy, relief crew and
  raid entries separately because its objective owns the route.
- All 13 targeted library checks and both installed route checks passed
  on the Mac. Linux generated 246 comparison files. The ED6 test changes
  armor so the synthetic snapshot still passes internal validation.
  No changes to rules, network or save format.
- ED7 starts with four powered EDBBA bases and ED10 with one.
  The EDBAB depot refills helicopters. ED1 has no early supply route for its opening tanks.

### ED7 and ED10 restore checks after c984bd7c

- The full ED and UCS campaigns passed with finite ED10 ammunition.
  The first ED10 raid in the [native replay](src/world/ed10.rs) now
  lands while a courier is in flight. At the tick 15,820 checkpoint
  tank 35 lacks four rounds. All 21 enemies arrive at 15,824. The
  courier unloads at 15,825 and carries 496 weight units afterward.
- A save can describe a valid battle while changing locations or
  weapons for enemies that have yet to arrive. [Installed map
  validation](src/surface.rs) checks immutable ED7 and ED10 wave
  profiles, markers and sites. The tests accept legitimate losses and
  progress across different seeds. Rules and file versions are unchanged.

- All 246 files matched between local Apple silicon, Linux and
  Windows MSVC from Actions at [e63503f2](https://github.com/Doridian/Moon2510/actions/runs/52464768401)
  and [c984bd7c](https://github.com/Doridian/Moon2510/actions/runs/52466069069).
  The Mac ran all 51 replay checks and both recovery tests with the three
  sets of files. The hosted Mac job at e63503f2 was cancelled.
- The new raid checkpoint passed all 51 replay checks and both recovery
  tests with matching Mac and Linux files. All seven installed host
  changes passed locally.

### ED10 supply at rules 75

- The [shared simulation](src/world/supply.rs) covers ED7 and ED10.
  Ten ED10 tanks use paired cannons and launchers. The other ten
  use lasers. The [depletion test](src/world/ed10.rs) fires 50
  volleys, saves with dry cannons, checks laser fire, unloads 200
  rounds, loses one depot and reloads at the surviving depot.
- Scouting with every courier at the start of [ED10](README.md#ed-mission-10)
  left the army without support. With fog the demonstration lost its
  last factory and stalled. The bot now assigns deliveries first and
  sends idle, fully loaded couriers to briefing markers at tick 12,000.
  Seed 12 wins at 17,284 with fog and 13,446 without. The installed
  script also agrees when the opening army holds for a wave at 15,824.
- [Host recovery](tests/recovery_cli.rs) rolls back to 3,275 and checks
  that courier 52 delivers 84 rounds to tank 45 and 76 to tank 44 on
  consecutive ticks. Both ED7 and both ED10 recovery scenarios passed.
- Apple silicon and x86-64 Linux matched on all 246 comparison files.
  A live flight skirmish switched from Mac to Linux at tick 30 and
  back to Mac at 50. All 200 ticks, recordings, saves and recovery files
  matched. Native Windows live play remains open.
- No other numbered ED mission starts with both a human depot and
  couriers. Construction or transfers are needed before expanding
  player supply. Check the ED1 opening before enabling finite magazines.

### Native replays and UCS7 restore checks

- [ED7 supply](https://github.com/Doridian/Moon2510/actions/runs/52461742564)
  and [UCS7 harbor](https://github.com/Doridian/Moon2510/actions/runs/52460808119)
  passed the complete native Windows MSVC, Linux and Mac comparison.
- The [blockade replay](src/world/ucs7.rs) hands off a paid ship with two
  production ticks left and keeps it alive through the strikes. Restore
  checks the earliest takeoff against airfield production time. Installed
  sessions also check the fleet profiles, blast points and surviving
  opening placements. Neither change alters valid commands or file formats.
- To compare Mac and Linux locally, place `rust-aarch64-apple-darwin`
  and `rust-x86_64-unknown-linux-gnu` under the same directory.
  From `rust/` run the following with `MOON_INTERCHANGE` unset.

  ```sh
  MOON_INTERCHANGE_MAC_LINUX=/path/to/artifacts cargo test --locked --release --lib --test recovery_cli interchange -- --include-ignored
  ```

  The TCP tests run on one machine using files produced by both targets.
  CI uses `MOON_INTERCHANGE` and requires three distinct directories.
  Missing Windows files still fail that run.

### ED7 supply at rules 74

- [ED mission 7](README.md#ed-mission-7) uses finite cannon and rocket
  magazines, two couriers and one depot. Supply orders are ordinary
  moves. The [owner display](src/display/scene/ed7.rs) shows missing
  rounds and dry guns. The bot assigns separate destinations and checks
  the actual payload weight for each mount.
- The [three-peer test](tests/recovery_cli.rs) rolls back to tick
  2,750. Each replacement host reproduces a 94-round transfer at
  2,751 and another two at 2,752. The installed verifier matches 19
  waves, 690 losses and victory at tick 72,186 with fog and seed 12.
- The [cross-platform scenario](src/world/ed7.rs) now saves after
  a shot and resumes before delivery. Restore checks magazine use
  against available firing ticks and the installed opening against
  surviving courier, defender and depot profiles.
- Apple silicon and x86-64 Linux produced 246 byte-identical files,
  including the fortification recording and checkpoint. Strict Clippy
  passed on both. The ED and UCS campaign tests passed with the pilot.
  The final validation pass covers 18 simulation and parameter tests,
  four client and script checks, and both ED7 host changes.

### UCS7 harbor at rules 73

- [Harbor controls](README.md#ucs-mission-7) and construction order 15
  work in the window, terminal and TCP. The queue survives a blocked
  exit and restore. The three-player [recovery test](tests/recovery_cli.rs)
  rolls back to tick 5,995 and launches the paid ship at tick 6,000.
- The [demo](src/skirmish/ucs7.rs) builds a powered harbor and uses
  walkers and a missile ship. With seed 12 and fog the fleet arrives at
  tick 131,619. The installed script agrees on all 246 arrivals, both
  blasts and victory at tick 141,774. The demo also wins with fog off.
  All three UCS7 recovery tests and 137 client checks passed.
  All 246 generated files matched on Apple silicon and x86-64 Linux.

### Installed air roster checks after 19b8562f

- A two-unit test route on the real UCS1 terrain passed the old CLI
  check with no air roster. [The regression](tests/campaign_cli.rs)
  now checks saves, replays, recovery bundles and campaign imports.
  Synthetic engine tests can still use their own deployments.
- [Deployment validation](src/surface.rs) compares original air
  assignments after casualties and checks the UCS1 commander and
  objectives. The seed comparison visits all 36 registered surfaces.
  Twelve client and journal tests, six roster tests and five host
  changes passed. All six campaign CLI tests passed, including full
  ED, UCS and LC runs. A separate Linux worker passed strict Clippy
  and the source-only tests. Rules, snapshot and TCP versions are unchanged.

- [Rules 70](https://github.com/Doridian/Moon2510/actions/runs/52456660774)
  matched all 246 synthetic files on native Windows, Mac and Linux.

### UCS1, the UCS tutorial and aircraft controls at rules 72

- The [opening roster](src/world/air_roster.rs) now has 65 surface
  units, including seven aircraft. The tunnel route has 82 units.
  All 65 surface models resolved. The four route tests matched the
  installed script through the late wave and tick 69,575. The full
  UCS campaign and both host changes passed.
- Press 9 to cycle aircraft. Shift and right click orders movement over
  an occupied tile. [The client guide](README.md) explains the separate
  reload and aiming timers. Strict Clippy, 22 library and 170 client
  checks passed, including the graphical input and roster tests.
- Mac and Linux matched all 246 synthetic files. Local interchange passed
  50 tests and both recovery checks. See [the drift log](DRIFT.md#opening-missions-and-air-controls-at-rules-72)
  for the difference between starting aircraft and the late requests.

### ED8 helicopters and ED9 wave size at rules 71

- Fog victories at 28,330 and 4,794 on seed 12 matched the installed
  scripts. [The ED9 count correction](DRIFT.md#ed8-and-ed9-at-rules-71)
  affects later play. Holding the radar vehicles back produced 22
  arrivals at 17,700. A three-peer recovery at 17,695 repeated that
  wave on a new host and matched uninterrupted play.
- Strict Clippy, 16 targeted library and 133 client checks passed,
  along with the ED8 capture, ED9 escort and ED10 bomber handoffs.
  The full ED campaign passed.
  All 246 synthetic files matched on Apple silicon and Linux x86-64.
  Local interchange passed 50 checks and both recovery tests.
- All 246 files at [rules 68](https://github.com/Doridian/Moon2510/actions/runs/52455484403)
  and [rules 69](https://github.com/Doridian/Moon2510/actions/runs/52456188653)
  also matched native Windows MSVC.

### UCS9 and UCS10 aircraft at rules 70

- Seed 12 with fog matched the installed scripts at 9,903 for UCS9 and
  52,924 for UCS10. The first victory precedes the first rebel wave.
  A passive UCS9 test checks 16 arrivals. UCS10 finished after 56
  arrivals with the final campaign callback. The full UCS campaign
  also passed with both changes in place.
- Strict Clippy, 18 focused library tests, 131 client checks and both
  host changes passed. The [UCS factory checks](src/world/design.rs)
  reject a changed reinforcement launcher on UCS8–10. UCS5 and UCS6
  keep their [ground-only behavior](DRIFT.md#ucs9-and-ucs10-flight-at-rules-70).
- The [four-player recording](src/world/ucs10.rs) exercises an aircraft
  under fire during a wave. All 246 synthetic files matched on Mac
  and Linux. The Mac passed 50 interchange and two recovery tests.
  [The full native matrix](https://github.com/Doridian/Moon2510/actions/runs/52454743063)
  passed at rules 67.

### UCS7 and UCS8 aircraft at rules 69

- The fog demos on seed 12 matched the installed scripts. UCS7 won
  at 41,835 with 111 arrivals and both strikes. UCS8 won at 16,036
  with 43 arrivals and Fang's transfer. Three TCP recovery cases passed
  at the fleet, shipment and reinforcement boundaries. The full UCS
  campaign also passed.
- The [manual firing tests](src/world/air_roster.rs) reject targets
  hidden by fog, then place the airborne target over each gun to check
  damage, reload and restoration. See the [UCS7 demo limitation](DRIFT.md#ucs7-and-ucs8-flight-at-rules-69).
  Strict Clippy, 22 focused library tests and 131 client tests passed.
- Apple silicon and Linux x86-64 matched all 246 synthetic files. Local
  interchange passed 50 tests and both recovery checks. A live synthetic
  flight moved from Mac to Linux at tick 30 and back at 50. The full
  200 ticks, recordings, recovery files and saves matched.
  At [rules 67](https://github.com/Doridian/Moon2510/actions/runs/52454743063)
  all 246 files also matched native Windows MSVC.

### UCS3 and UCS4 aircraft at rules 68

- Seed 12 with fog matched the installed scripts. UCS3 won at 16,125
  after the six attackers arrived at 7,433. UCS4 sent 16 escorts at
  57,455 and won at 58,235. The full UCS campaign passed. Its journal
  test derives the balance from the two victory saves, which returned
  50 and 510 credits in this run.
- Replayed the [factory example](README.md#choose-a-factory-vehicle)
  from the first two wins and confirmed the paid missile walker. See
  [the default change](DRIFT.md#ucs3-and-ucs4-flight-at-rules-68).
- Both TCP handoffs passed during the waves. Strict Clippy, 31 targeted
  library tests and 131 client tests passed. All 246 synthetic files
  matched between Apple silicon and Linux x86-64. Local interchange
  passed 50 tests and both recovery checks.

### ED2, ED4 and ED6 aircraft at rules 67

- The installed scripts confirmed fog victories on seed 12 at 50,685
  (ED2), 89,713 (ED4) and 30,854 (ED6). The TCP tests reconnect during
  the first ED2 and ED4 takeoffs and across ED6's two simultaneous timers.
  The client passed strict Clippy and 136 checks.
- [The shipment regression](tests/campaign_cli.rs) exposed an ED2 patrol
  stall when no friendly buildings survived. The fix won at 72,505
  from the saved shipment and at 106,035 from the stalled state. Both
  the campaign and the consecutive-shipment journal passed on rerun.
- The Mac and Linux builds matched all 246 synthetic files. The Mac
  replayed the mixed recordings and passed both recovery tests.
  At [rules 66](https://github.com/Doridian/Moon2510/actions/runs/52453108266)
  all 246 also matched native Windows MSVC.

### ED3 and LC4–6 aircraft at rules 66

- The [air roster](src/world/air_roster.rs) keeps the opening roles
  through combat losses and checks the remaining units on reload.
  ED3 won at 40,451 after six waves. The synthetic `cover` recording
  resumes an airborne target and a cooling launcher at tick 15.
- With fog and seed 12 the LC4 hacker won at 3,799. LC5 reached first
  contact at 18,392 and won at 27,643. LC6 rescued the radar at 4,238.
  Script tests include a lost HQ, a lost observer and two delayed waves.
- Four TCP host changes passed across the relief, capture, first contact
  and radar events. All 246 Mac and Linux outputs matched. The Mac passed
  50 interchange and two recovery tests, 138 client checks and strict
  Clippy. Linux passed 481 library tests.

### Dual-purpose factories and LC2–3 at rules 65

- [Factory selection](README.md#choose-a-factory-vehicle) preserves the
  primary gun's air capability on eleven maps. Tested 1,232 installed
  ammunition variants and 17 missions. Paid queues on ED6, ED7, LC1
  and UCS2 cover both allowed and restricted mounts. A synthetic UCS2
  defense without a factory on installed terrain is now rejected.
- The LC2 demo keeps its observer in reserve. With fog and seed 12 it
  won at 37,782 after six attacks. LC3 cleared the artillery at 5,521
  and won at 28,129. The installed scripts confirmed both outcomes.
- All 647 library tests and 131 client checks passed on the Mac. Strict
  Clippy and separate TCP recoveries on LC1–3 also passed. The 242 synthetic
  files matched Linux. A live flight match changed hosts from the Mac
  to Linux and back at ticks 30 and 50. The 200 ticks and final state
  matched the uninterrupted run. The peers agreed on every recording,
  recovery file and save. Live Windows play remains untested.
- All 238 files at [rules 64](https://github.com/Doridian/Moon2510/actions/runs/52451114567)
  also matched Windows MSVC.

### ED5 and ED10 air defense at rules 64

- ED5 matched the installed script through defeat at tick 4,069 and
  victory at 33,420 after five waves with fog and seed 12. A three-peer
  host change at 1,295 covered rotor spin-up just after the ambush.
- ED10 prioritizes reachable buildings. With fog and seed 12 it won at
  15,668 before the first wave. Waiting until 15,810 instead exercised
  a host change at 15,825 and a reload with seven bombers at 15,835.
- Key 8 cycles air defenses. Ammunition and reload details are restricted
  to the owner. Strict Clippy, all five installed campaign tests and 133 client checks passed.
- All 238 synthetic outputs matched between the Mac and Linux. The Mac
  passed 49 interchange and two recovery tests. For rules 63, the same
  238 files also matched [Windows MSVC](https://github.com/Doridian/Moon2510/actions/runs/52449820282).
  Live native Windows multiplayer remains untested.

### LC1 and UCS2 air defense at rules 63

- [LC1](README.md#lc-mission-1) checks powered towers, the standard
  defender and the last rotorcraft in each six-unit arrival group. In
  fog with seed 12 the two bots reached defeat at tick 13,311. With
  ED following only script orders the same defense won at 46,425 after
  288 arrivals. Both outcomes matched the installed script. The TCP
  handoff at 10,630 interrupted rotor spin-up. The synthetic recording
  resumes six aircraft in flight at 7,230.
- [UCS2](README.md#ucs-mission-2) won at 60,077 with 102 vehicle losses.
  The ten initial escorts have independent missile launchers. A TCP
  handoff at 24,005 and the synthetic `bombers` recording both resume
  during takeoff. Controllers ignore targets their weapons cannot hit.
- A group order on two aircraft sharing a tile crashed the Rust client
  when the first aircraft reserved the second's start. The regression
  orders them in both selection orders and resumes the result for 50
  ticks. Stacked units over secondary building cells now appear on the
  minimap and are selectable in the tactical view.
- All 238 Mac and Linux files matched. The Mac passed 49 interchange
  tests, two recovery tests, three installed host changes, three script
  comparisons, strict Clippy and 127 client checks. The formation fix
  also passed all eight formation tests.
- On rules 62 the live Mac and Linux peers started from their own
  synthetic flight saves. Hosting changed at ticks 30 and 50. The three
  recordings, checkpoints and final saves matched between peers. The
  combined 200 ticks matched uninterrupted play.

### ED carrier inventory at rules 62

- The [chooser and campaign options](README.md#deliver-to-a-new-pad)
  allow carriers alone or with money. ED2, ED4, ED5, ED6, ED8, ED9 and
  ED10 draw from the same two placements. The journal reconstructs
  individual availability after partial unloads, even after a casualty.
- The seed 12 fog run sent one carrier to ED2 and one to ED4. The
  campaign rejected two at ED4 and a third at ED5. A separate ED2
  branch delivered two without cash. All three ED2 TCP checks passed,
  including a handoff at tick 560 between unloads.
- The ED6 `freight_interchange` case saves at tick 625 and unloads
  the last carrier on tick 626. The Mac and Linux builds produced 234
  identical files. Strict Clippy and 91 client checks passed. The ED8
  regression rejects a carrier using an ID issued to a scripted wave.
- For [rules 61](https://github.com/Doridian/Moon2510/actions/runs/52447274162),
  all 230 native Windows files matched the Mac and Linux files. The Mac
  ran locally while the hosted Mac job was pending. All 631 library tests
  and five installed campaign CLI checks passed on the Mac.

### Deliveries to new landing pads at rules 61

- [Nine new routes](README.md#deliver-to-a-new-pad) passed the installed
  construction and delivery tests. ED5 and ED9 used direct builder grants
  in those checks. The ED5 campaign below waited for the script.
- The seed 12 fog campaign reserved 3,000 credits in ED2. The save at
  tick 555 resumed to victory at 79,170 and replayed byte for byte.
  ED4 and ED5 received another 1,500 and 2,500. ED6 opened with 126,950
  home credits. The regression checks each payout against the surface
  wallet. The ED2 TCP test changes hosts five ticks before delivery.
- Strict Clippy and 88 client tests passed. All 230 files matched on Mac
  and Linux. The Mac read the two builds' files in 47 interchange tests
  and both recovery tests. Check Actions separately for native Windows.

### ED pad construction and campaign accounting at rules 60

- [The ED pad](README.md#ed-landing-pads) is available on six missions.
  The original sites in ED4 and the tutorial are unchanged.
  `landing_interchange` checks a custom tank and a paid site in the same
  ED2 save. The installed two-player test rolls back completion at tick
  495 and compares the resumed peers against the offline save.
- The history rebuilds [flights](src/journal/funding.rs) from victories.
  It rejects duplicate slots and overlapping flights. The tests cover a
  refund and a second reservation on the same tick.
- Both full ED and UCS runs passed, along with 20 library checks, strict
  Clippy and 78 client tests. All 226 files matched on Mac and Linux.
  The Mac passed 46 interchange checks and both recovery tests.

### UCS landing pad construction at rules 59

- The [builder controls](README.md#build-a-ucs-landing-pad) work in
  UCS3, UCS4 and UCS6. The landing zone uses construction command tag
  14. The original five recipe slots are unchanged. Only authorized
  maps serialize the extra plan and order count.
- The installed tests cover script permissions, paid construction,
  restore and a replacement after destruction. The synthetic
  `pad_interchange` checkpoint at tick 555 has 15 construction ticks
  left. It checks the new pad and final balance.
- All 222 files matched on Mac and Linux. The Mac passed 45 interchange
  tests and both mixed-file host changes. Strict Clippy, 63 client and
  graphics tests, 19 library checks and two installed host changes passed.
- Keep UCS7's deployed pad separate. [The drift log](DRIFT.md#ucs-landing-pads-at-rules-59)
  lists remaining transport work.

### Late ED factories and UCS7 shipments at rules 58

[Factory selection](README.md#choose-a-factory-vehicle) covers 24 of the
30 numbered missions. The other six are ED3, UCS1 and LC3–6. See
[the limits](DRIFT.md#late-ed-factories-and-ucs7-transport-at-rules-58).

- ED7–10 keep their default tanks unless the player chooses a different
  design. The chooser warns when the change drops shields and rockets.
  Tests cover all four missions, paid orders, scripted anti-air weapons
  and altered saves.
- [UCS7](README.md#ucs-mission-7) accepts one optional cash shipment.
  The installed route uses the level 1 pad at (22, 33) and the existing
  surface pad at (32, 125). The launch and journal code check home funds.
  The local host-change tests for ED4 and UCS7 passed across tick 60.
- The ten-mission ED and UCS runs passed, including a second UCS7
  branch with 5,000 credits in flight at tick 55. The launch balance
  was 23,585. UCS8 opened with 18,585. Strict Clippy passed along with
  48 client and graphics checks. The Mac and Linux builds agreed on
  218 files, 44 interchange checks and both local host changes.
- Each supported campaign has one eligible flight. Before adding another,
  account for reservations and refunds at each mission boundary.

### LC and UCS2 production at rules 57

[Factory selection](README.md#choose-a-factory-vehicle) now covers
20 numbered missions. See [the limits](DRIFT.md#lc-and-ucs2-production-at-rules-57).

- LC1, LC2 and LC7–10 use the selected vehicle in ground factories.
  `lc_factory_interchange` saves a paid hovercraft order at tick 15
  and checks the delivered vehicle, income and ending balance.
- The installed LC1 host handoff passed with LCUMO2 + LCWSR2. In a
  separate fog run with seed 12, both direct and campaign playback
  reproduced the loss of the research center at tick 19,140.
- UCS2 can buy a shaft and queue defenders in the same turn. Its
  restore tests cover altered payments and altered vehicle profiles.
- UCS5 now restores power to both paid queues after a raid. The
  regression test checks that both orders resume.
- The UCS2 fog run with UCSUML3 + UCSWSCH2 won at tick 60,080.
  Both replays matched the save byte for byte. Windowed launches
  now preserve the campaign when a mission opens automatically.
- The ten-mission LC campaign, 40 graphics and client tests and strict
  Clippy passed. The local arm64 Mac and Foxcompute x86-64 Linux builds
  produced 214 identical files. The Mac passed 43 interchange checks
  and two host changes using files from those two platforms.

### UCS production at rules 56

The [factory chooser](README.md#choose-a-factory-vehicle) and the CLI
support UCS3–10. See [the limits](DRIFT.md#ucs-production-at-rules-56).
The save keeps the selected hull and gun IDs with the ground product.
`ucs_factory_interchange` restores four paid queues at tick 130 and
checks the resulting walkers and balance.

- The installed ten-mission UCS run passed. On the separate selection
  branch, UCSUHL3 + UCSWBHP3 won UCS3 at 16,735 and UCS4 at 33,865
  with fog and seed 12. Both UCS3 replay paths matched the victory save.
  The launcher rejected writing a victory journal after losses in UCS5.
- The installed graphics checks cover the chooser, changed ground
  products and unchanged scripted units and bombers. The factory
  recipe checks exercise the supported maps and reject altered prices.
- Strict Clippy passed. All 210 comparison files matched on Apple
  silicon and Foxcompute Linux. The reader passed 42 interchange
  checks and two host changes with those two builds.

### ED4 home carriers at bf1351fe

The [chooser](src/display/browser/cargo.rs) and CLI accept up to two
[home carriers](src/eco/base/transport.rs) with or without credits.
Each has 450 HP in the tested installation. They unload in reverse
order at ticks 60 and 61 if the original pad has room. Check
[the shipment rules](DRIFT.md#ed4-transport-at-rules-55) before
adding more routes.

- The installed seed 12 fog run delivered both carriers and 5,000
  credits. Resuming at tick 50 matched uninterrupted play at 70.
  ED4 won at 57,495 and the next journal offered ED5. Home held
  106,150 after mobile artillery or 128,150 without the order.
- `installed_ed4_shipment_recovery` forces a rollback after the first
  unload. The `cargo` comparison buys another carrier after unloading
  both. Imported IDs remain distinct from paid launches and count as
  casualties on destruction.
- Strict Clippy, the full ED campaign and 17 targeted UI tests passed.
  Apple silicon matched 206 Foxcompute Linux files. All 41 interchange
  checks and both recovery tests passed with these two builds. Use a
  separate Cargo target directory per checkout for comparisons. Reusing
  one across concurrent versions produced a mix of rules 54 and 55
  saves locally. We discarded those results and reran in isolation.
- The next logistics work is a shared vehicle inventory and an explicit
  return trip. A later route must account for vehicles lost or left
  on the surface before offering them again.

### ED4 home transport at e494fdfa

[Run a shipment](README.md#send-credits-and-carriers-from-home) and check
[transport limits](DRIFT.md#ed4-transport-at-rules-55). The installed
route is [resolved from both maps](src/eco/base/transport.rs). ED4
[checks the receiving pad](src/world/ed4.rs) and stores the original
reservation and delivery flag. The home debit is reconstructed from
the ED4 victory at its original launch time.

- The installed ED campaign completed all ten missions. In the alternate
  ED4 branch with seed 12, fog, default vehicle and a 5,000 shipment,
  save at tick 50 and resume at tick 70 matched uninterrupted play.
  Victory at tick 61,130 returned 9,650. The balance moved from 100,500
  to 105,150 with the mobile artillery project. Reusing the victory
  without the order left 127,150.
- `installed_ed4_shipment_recovery` rolled back a peer across receipt
  at tick 60. Both host change and replay matched the uninterrupted
  recording. All 206 synthetic files matched between Apple silicon
  and Foxcompute Linux. All 41 interchange and both recovery checks
  passed with these two builds. The `cargo` fixture checkpoints in transit,
  then buys a carrier after delivery.
- The artillery bot revisits the four briefing sites after exhausting
  unexplored terrain. Previously four UCS buildings remained in fog at
  tick 400,500. With the fix, the seed 12 goal fired at tick 88,804 and
  the recorded turn ended at 88,805. The CLI replay matched byte for byte
  and opened ED5. Both default ED4 results kept their previous timings.
- The [native workflow](https://github.com/Doridian/Moon2510/actions/runs/52431458613)
  finished on Windows MSVC and Linux but cancelled macOS. A local
  Apple silicon build matched all 206 files from both platforms and
  passed 41 interchange checks and both host changes with all three
  sets of artifacts.

### ED production at 4c4b5a1a

[Try the ED4 example](README.md#choose-a-factory-vehicle). See
[research and production drift](DRIFT.md#campaign-research).
All 30 numbered scripts have installed opening permission checks. The
queue replays first activations, including direct loads. The optional
[local factory chooser](src/display/browser/factory.rs) and research
panel use installed language strings with a key fallback. Labels never
enter simulation state.

- A factory selection freezes both component IDs and the complete
  product. Replay validates the recipe, other facility costs and power
  terms. The campaign also reconstructs the unlocks at launch. Keep
  synthetic `factorychoice` in the native comparison when changing the
  production queue. Its midpoint is a paid unfinished vehicle.
- At seed 12 with fog, EDUMT3 + EDWCH2 won ED1 at tick 16,400.
  Direct and campaign playback matched the save. Resuming ED2 from
  tick 500 won at 70,080. With a mobile artillery order, ED3 opened
  the heavy hull and ED4 accepted EDUHT3 + EDWART. Removing the
  research order from the same history rejected the ED4 checkpoint.
- The 202 comparison files matched byte for byte on Apple silicon and
  Foxcompute Linux. The Apple reader passed 40 interchange tests and
  both host change exercises with those two builds. The Linux recovery
  tests passed with a 1 MiB stack. Strict Clippy passed on both platforms.
  The [three native platforms](https://github.com/Doridian/Moon2510/actions/runs/52419981319)
  passed the comparison. The full installed suite included 118 client
  tests, 152 library tests, four campaigns and 24 recovery tests. The [preceding workflow](https://github.com/Doridian/Moon2510/actions/runs/52417372169)
  passed Linux and Windows, but its Mac job was cancelled.
- The ED4 artillery recording matched the tick 500 checkpoint through
  both direct and funded replay. A full artillery win is unconfirmed.

### Research between missions at c80c5e5d

[Run the ED example](README.md#research-between-missions) or use **R**
in the local mission chooser. Orders apply after the preceding mission.
The second journal format accepts zero wins and up to 256 orders.
Ordinary journals continue to use version 1. Standalone tactical files
are unchanged. Use the same research journal when resuming a battle.

- [Lab counts](src/eco/base/labs.rs) and [timed grants](src/eco/base/research.rs)
  feed a [replay of the home account](src/journal/funding.rs). The
  journal saves commands and a verification digest. The digest covers
  the queue and all four balances. No stored credit amount authorizes
  spending. The check detects drift and accidental damage.
- [Queue checkpoints](src/research/snapshot.rs) reconstruct costs and
  dependencies from the installed catalog. Restore rejects unknown
  definitions, reordered projects with invalid prerequisites, bad
  payment state and incompatible catalog revisions.
- [The browser](src/display/browser/research.rs) branches the journal
  in memory. [The CLI](src/planning.rs) can also save one action at a
  time, inspect prerequisites and list the highest available versions
  of [designs](src/parameters/research/designs.rs).

The installed ED run tested both a full refund after mission one and
completion of `RES_ED_MOBART` during mission two. The latter made
`EDWART` available to the design report. All 198 generated files
matched between Apple silicon and Foxcompute Linux. Both readers
produce the same 300-tick funding trace. The local comparison loaded
both builds' paused queue files at tick 65, replayed the remaining
payments, and passed 39 interchange tests and two recovery exercises.
The graphics run passed 19 browser, journal and planner tests. The original research window showed internal names only.

### Training missions at 8dcc5188

See the [controls](README.md#training-missions) and
[limits](DRIFT.md#training-missions-at-rules-52). The installed scripts
matched the new lessons at seed 12.

| Lesson | Last goal | Checkpoint used in the installed host change |
| --- | --- | --- |
| ED1 bridge, tunnels and airlift | 2,895 | 1,250 |
| ED2 salvage and capture | 1,110 | 250, three players |
| ED3 base and cargo | 1,064 | 520, immediately before dispatch |
| LC orbital production | 11,000 with fog and 9,000 open | 715 |
| UCS harvesting | 14,600 with fog and 14,500 open | 620 |

The graphics browser opened all 36 scenarios. All six training missions
matched direct and campaign starts, a resumed game and recorded orders.
ED3 uses command tag 13 with a little-endian unit ID. Cross-platform
recordings include construction and dispatch. All 197 files matched on
Apple silicon and Foxcompute Linux x86-64. The local comparison used
these two builds to replay each other's recordings and reconnect peers.
Linux passed all five tests under a 1 MiB stack limit.

### Campaign endings at 45ec2054

The campaign script ends on status 4 with no payout. Check the ten
victory saves with `journal "$WD" campaignED_LS final.journal` or the
corresponding UCS or LC campaign name. The CLI rejects another launch
after completion, even though the campaign keeps the final map active.
See [the controls](README.md) and [script differences](DRIFT.md).

| Mission | Installed script result at seed 12 with fog | Recovery exercise |
| --- | --- | --- |
| ED10 | Eliminated LC at tick 15,971. Open map won by turn end 14,355. | Two peers before tick 15,824. |
| UCS10 | Won at 52,924 with 56 arrivals and 43 LC and 49 ED buildings left. | Four peers before tick 12,000. |
| LC10 | One missile tank reached the marker. Victory at 92,299 after 320 UCS, 50 LC and 53 ED reinforcements. | Two peers before relief at tick 90,000. |

Run `verify-ed10 "$WD"`, `verify-ucs10 "$WD"` and `verify-lc10 "$WD"`.
The synthetic fixtures cross the first ED raid, the first UCS wave
and the LC briefing. Completing the objectives still leaves work on
production, support aircraft, base research and manual control.

The three full campaign tests saved and validated ten victories each
and rejected another launch after the ending. LC finished in 435,316
campaign ticks. The three installed network tests matched offline play
after host changes. All 177 generated files matched byte for byte on
Apple silicon and Foxcompute Linux x86-64. Both passed strict Clippy.
All 177 files also matched Windows MSVC and Linux CI downloads in
the mixed recovery test. The local run passed 105 installed client and
graphics checks, 138 installed library checks and 18 host changes.
Linux passed all five 1 MiB stack checks.

### Research permissions and queue at 971a47e2

See [the planner](README.md#preview-campaign-research) for examples.
The original parameters contain 270 items and Update21 contains 276.
Resolve names again for each version. The updated catalog includes
31 forward references and seven self-gated items.

- [Parameter reader](src/parameters/research.rs) validates dependencies,
  names, factions, prices and durations.
- [Base replay](src/eco/base/research.rs) applies grants and permissions.
- [Queue](src/research.rs) tracks laboratory contributions and refunds,
  pause, cancellation, grants and recurring payments. The synthetic
  `research_interchange` trace matched byte for byte over 300 ticks on
  Apple silicon and Foxcompute Linux x86-64.

At this checkpoint the planner was read-only. The journal integration
above supersedes that limitation.

### Windows recovery stack at 78323839

The [rules 50 Windows job](https://github.com/Doridian/Moon2510/actions/runs/52409946929)
hit a stack overflow in two debug recovery tests. Linux reproduced both
with a 1 MiB stack. A session now owns the world through a box. The five
recovery tests passed with the same limit, which the Linux job repeats.
The change preserves snapshot bytes and rules. A compile-time check
limits the inline session size to 1 KiB.

### Mission 9 in all three campaigns at edef4434

| Mission | Installed script and fog demo | Replay or recovery boundary |
| --- | --- | --- |
| ED9 | Both radars reached the marker. Captured HQ at tick 4,794 with 307 enemy buildings left. | First radar poll and a host change at 2,465. |
| LC9 | Technician and ion team won at 1,661. The delayed attack won at 18,023. | First objective check and a host change at 1,655. |
| UCS9 | Golan fell at 9,903. An idle run received 16 reinforcements at 12,000. | First reinforcement wave and a host change at 9,900. |

The three installed recovery tests matched offline play across two
host changes. All four campaign tests passed through the ninth maps and
checked that each tenth map opens. Run `verify-ed9 "$WD"`, `verify-lc9 "$WD"`
and `verify-ucs9 "$WD"` to compare the objectives with the installed scripts.
Apple silicon and Foxcompute Linux x86-64 matched all 164 replay, trace,
save and recovery files. Both passed strict Clippy and headless tests.
All 101 installed client and graphics checks and 124 installed library
checks passed on macOS. All 15 installed network recovery tests passed.

### Mission 8 in all three campaigns at 1a61e198

Run `verify-ed8 "$WD"`, `verify-lc8 "$WD"` and `verify-ucs8 "$WD"`
to check the installed scripts. The [controls](README.md) and
[drift log](DRIFT.md) cover adaptations and known limitations.

| Mission | Fog demo at seed 12 | Recovery exercise |
| --- | --- | --- |
| ED8 | Cleared 604 buildings and captured four centers at 28,330. | Roll back during capture. The synthetic centers recording crosses the briefing. |
| LC8 | Survived 14 waves, won at 100,404 and returned 41,350 credits. | Reconnect before the first underground attack. The invasion recording crosses tick 8,000. |
| UCS8 | Took control of Fang and won at 23,207 after 59 arrivals. | Reconnect before a random reinforcement. The vanguard recording crosses the transfer. |

On Apple silicon and Foxcompute Linux x86-64, all 152 generated files
matched byte for byte. Strict Clippy passed on Rust 1.101 and 1.100.1.
The installed Mac runs passed 97 client and graphics checks and 113 library
checks. All four campaign tests and the three new recovery tests passed.
Run `MOON_WD="$WD" cargo test --release --test campaign_cli -- --ignored`
and use `--test recovery_cli` for peer handoffs.

### ED7 defend the dam at 3cc43d30

Use `demo --ed7 "$WD" --fog --seed 12` or `verify-ed7 "$WD"`.
Slot 1 starts with 75 buildings, 11 support vehicles and 45 defenders.
The demo powers the northwest mine and refinery, then covers both
approaches with tanks carrying separate anti-air weapons. The installed
script confirmed all 19 waves including the opening assault, 679
casualties and victory at 72,085. Nine attackers and 73 friendly
structures survived. The script forwards 200 credits. For the timer
race see [the drift log](DRIFT.md). The synthetic
`fortification_interchange` fixture crosses the first mixed wave.

The open-map run won at 75,721. Three local TCP peers switched hosts at
6,875 just before the first mixed wave and 71,995 just before the final
UCS wave. Each peer recorded the same orders, traces and saves in each
leg. The full 72,085 ticks and final save matched uninterrupted play and
replay with fog.

### LC7 orbital construction and artifact retrieval at bf59af00

[All three native jobs and the comparison](https://github.com/Doridian/Moon2510/actions/runs/52395527810)
passed. An independent Foxcompute Linux build also matched all 136
files from the local Apple silicon build.

Use `demo --lc7 "$WD" --fog --seed 12` and `verify-lc7 "$WD"`.
Player 1 has 30,000 credits and no units. Start with
`orbit controller 25 115`. Losing the foothold check at 6,000
results in defeat at 6,075. Orbital orders use six delivery slots.

With fog the bot waits for the scout, takes the artifact at 7,827,
destroys 218 ED buildings and leaves all six research structures
intact. Victory comes at 91,136 after seven waves with 460 credits
left. Open play takes the artifact before the flyover, skips the waves
and wins at 22,557. The [drift log](DRIFT.md) covers the input lock
during a flyover. Run `orbital_interchange` for synthetic recovery
during the flyover at 6,100.

Two local TCP peers switched hosts at 330 before the first delivery
and again at 7,825 before pickup. Both peers produced identical
recordings, traces and saves in each leg. All 91,140 ticks and the
final save matched uninterrupted play and replay. The Apple silicon
workflow generated 136 files for comparison with Windows and Linux.

### UCS7 destroy the fleet at 73d3f182

The [Windows and Linux jobs](https://github.com/Doridian/Moon2510/actions/runs/52392789125)
matched all 132 local Apple silicon files. Mixed replay and TCP recovery
passed locally while the hosted Mac was queued.

Use `demo --ucs7 "$WD" --fog --seed 12` or `verify-ucs7 "$WD"`. The
demo builds a power plant north of home, collects 6,310 credits at
the nearby deposits and uses two bombers to clear 470 buildings and
30 ships. The installed script confirmed all 111 arrivals, the two
strikes at 41,666 and 41,668, and victory at 41,709. One building
remained. The open game won at 40,722. The campaign opens slot 8.

Three TCP peers and replay agreed on all 41,710 ticks and the final
save. The host changed at 38,270 just before fleet deployment and at
41,665 before both strikes. `blockade_interchange` resumes a synthetic
air and sea battle with the fleet afloat. Separate tests cover defeat
without the backup building, blast radius rounding and the
[simultaneous clear exception](DRIFT.md#campaign-behavior).

Rules 46 passed formatting, strict Clippy, headless and graphics tests,
86 installed graphics cases, 89 installed library cases, archive and
script checks, all four campaign tests and seven TCP recovery tests.
The Apple silicon build generated 132 comparison files.

### ED6 destroy the dam at 0acd64d1

Use `demo --ed6 "$WD" --fog --seed 12` or `verify-ed6 "$WD"`. The
417 units include three trucks, eight carriers and five factories.
The demo hides the trucks west of the base, fields a tank force and
clears all 214 ground installations. It waits for the dam sequence
before moving trucks onto the two markers. Victory came at tick 34,894
with fog and 34,086 in the open. The installed script confirmed the
fog victory including four attacks, 331 losses and the campaign result.
Leaving the trucks at the base instead led to defeat at 18,852.

Three TCP peers and replay agreed through all 34,895 ticks including
padding and matched the final save. The host moved from 1 to 2 to 0
at ticks 13,060 and 30,970. The synthetic `dam_interchange` test resumes
at tick 200, then wins at 554. See [the mission differences](DRIFT.md#campaign-behavior).

The isolated rules 45 build passed formatting, strict Clippy, headless
and graphics tests, 84 installed graphics cases, 84 installed library
cases, script and archive checks, four campaign tests and six TCP
recovery tests. ED6 recovery forces replay across both timers at 13,064.
The [native matrix](https://github.com/Doridian/Moon2510/actions/runs/52390678465)
passed on Windows MSVC, Linux and Apple silicon including all 128
comparison files, mixed replay and recovery.

### LC6 recover the radar truck at d6f45c98

Use `demo --lc6 "$WD" --fog --seed 12` or `verify-lc6 "$WD"`.
With the opening eastward escort order the radar truck reached the
rendezvous at 1,861. The guard stopped at the only exit by the poll at
2,026. LC received control at 2,127 and returned the truck at 4,238.
The installed script confirmed all goals and a 10,000-credit payout.
Open-map victory came at 4,166. A hostile ambush instead caused defeat
at 2,279. An idle force left the exit blocked and exercised waves at
19,860 and 31,860. The LC journal through six wins offers slot 6.

Two TCP peers and replay matched all 4,240 fog ticks, including padding,
and the final save. Host changes at 1,860 and 2,125 straddle the arrival
and handoff. The recovery test rolls back the handoff, and the synthetic
`radar_interchange` fixture tests a later victory during a wave. See
[the handoff decision](DRIFT.md#campaign-behavior).

The local suite passed formatting, strict Clippy, headless and graphics
tests, 81 installed graphics cases, 79 installed library cases, script
and archive comparisons, campaign journals and five TCP recovery cases.
All 124 files from the [Windows and Linux jobs](https://github.com/Doridian/Moon2510/actions/runs/52385285100)
matched the local Apple silicon build byte for byte. The hosted Mac
job was cancelled for lack of runner capacity. Mixed recordings,
save recovery and both host handoffs passed locally.

### LC5 defend the colony at 5f34e743

Use `demo --lc5 "$WD" --fog --seed 12` and `verify-lc5 "$WD"`.
The 169 initial placements include 37 neutral buildings that must be
protected and 81 hostile buildings. Five cruisers arrive at tick 4.
The demo approaches from the west and sends the observer north after
15 minutes of game time. Contact at 18,392 triggers the ambush. The
normal fog and open runs won at 27,643, with all 37 friendly buildings
intact. The installed script confirmed the fog victory and 5,000-credit
payout. Leaving the observer undefended exercised an eleven-unit wave
at 11,434 and defeat at 12,978. The campaign journal through five victories
offers slot 5. See [differences](DRIFT.md#campaign-behavior).

Replay and two local TCP peers matched 27,645 fog ticks including padding
and the final save. The host changed at 18,390 and 19,100. The synthetic
`pact_interchange` case saves an airborne wave at 10,820.

The local matrix passed formatting and strict Clippy, both client suites,
77 installed graphics tests, 74 installed library tests, the ECO reference
check, archive and builder tests, four journal cases and all four installed
TCP recoveries. The LC5 rollback starts at 18,390 before first contact.

[LC5 CI](https://github.com/Doridian/Moon2510/actions/runs/52383260115)
passed native Windows MSVC and Linux. A clean Apple silicon build matched
all 120 files from each platform. Mixed replay and recovery passed locally.

### LC4 headquarters capture at 2ce4b289

Use `demo --lc4 "$WD" --fog --seed 12` or `verify-lc4 "$WD"`. The roster
starts with 216 units and structures across three factions. Two command
streams control UCS and LC. ED is scripted. On normal difficulty, the
installed script and the Rust fog run agreed on the two nine-aircraft
strikes at ticks 204 and 540, LC relief at 953, discovery at 2,115, capture
recognition and six more aircraft at 3,529, victory at 3,799 and a 2,000
credit payout. The last turn ends at 3,800. The open-map demo ended at
2,790. A deliberate attack on the headquarters after the ground and air
waves at 7,953 and 11,953 matched defeat at 13,478.

Replay and two local TCP peers matched all 3,800 fog ticks, recordings
between peers and final save bytes with host changes at 200 and 3,350.
The two-peer recovery case switches hosts and rolls back the final strike
to tick 3,525. The synthetic `capture_interchange` recording stops and
restarts the hacker, reissues the same order, and saves at 95 of 200
ticks. CI compares its recording, trace and saves on all targets.
Read [LC4 differences](DRIFT.md#campaign-behavior) before extending
production or the home base.

Local verification passed formatting, strict Clippy, headless and graphics
suites, installed Metal rendering, 190 ECO images and 12,828 reference
invocations, 149 map pairs, 103 deployments, 224 builder openings, four
campaign tests and three installed TCP recovery scenarios. Retested the
LC4 cases separately after tightening the wave and replacement checks.

[LC4 CI](https://github.com/Doridian/Moon2510/actions/runs/52381580532)
passed native Windows MSVC and Linux. While the hosted Mac runner was
queued, a clean Apple silicon build matched all 116 files from each
platform. Eighteen interchange tests and both mixed recovery tests passed.

### Main through 26706288 and Rust building models

Merge `a2f6d0af` brings in the C++ fixes in #267 and replacement buildings
in #268. Merge `f7983816` adds the LC Solar Cell from #269. Merge
`bdef15cf` includes the C++ Windows startup fix from #270. Merge
`7f6f99e6` adds the LC Solar Power Plant from #271.
The [renderer](src/display/models/replacements.rs) uses optional
PNG decoding under `graphics`. Only installed meshes provide footprints.
All 80 replacements passed the header and node checks against the local
game and built draw batches using 49 distinct replacement texture keys.
The pack checker accepted all 157 pictures. The installed LC test compares
two art catalogs with different vertices and identical unit assignments,
250 tick results and final save bytes. Offscreen Metal and fallback tests
passed. See [behavior differences](DRIFT.md#replacement-buildings).

At [14fd9eca](https://github.com/Doridian/Moon2510/actions/runs/52377252282),
Windows MSVC and Linux CI passed. The hosted Mac job was cancelled and
the hosted comparison was skipped. A clean
local Apple silicon build matched all 112 files from each platform byte for
byte. Recovery with a mix of all three platforms' files passed locally.

### UCS6 convoy rescue

Use `demo --ucs6 "$WD" --fog --seed 12` and `verify-ucs6 "$WD"`.
The opening roster has 452 objects. Scouting the perimeter early caused
defeat at 1,843. The last scouting check runs before the convoy arrives
at 24,244. Truck 3 reached the rendezvous by the poll at 25,305. The
five surviving trucks changed ownership at 59,767. Six LC cruisers
arrived at 59,788. LC contact at 60,082 started the second deadline.

On normal difficulty the installed script matched the fog run through
victory at 81,313 with 27 scripted arrivals, 432 losses and 1,275 credits.
Goal 4 stays enabled at zero. A campaign journal through six wins opened
slot 7 with 23,585 home credits. The open-map demo won at 67,190.
See [UCS6 differences](DRIFT.md#campaign-behavior) for simplified
production, convoy routing and end-button handling.

The installed fog match reproduced all 81,315 ticks including turn padding
and the final save in replay and with three local TCP peers. The host moved
from UCS to LC at 24,240 and then to ED at 59,765. A separate interrupted
run rolled two peers back over the transfer to the third peer's checkpoint
at 59,765. The synthetic `rescue_interchange` case saves one tick before
transfer and compares recordings, traces and both saves across platforms.

The local matrix passed strict Clippy, both clients, installed graphics
and library tests, script comparison, archive checks and campaign journals.
The new synthetic case and the duplicate-name test were also run separately.
[The latest C++ review](DRIFT.md) covers #267, including the different
handling of duplicate names.

### Unarmed ground vehicles and ships at ee90c398

The [native comparison](https://github.com/Doridian/Moon2510/actions/runs/52369829051)
passed on Windows MSVC, Linux and Apple silicon.

The old client could hand a random gun to an imported truck or ship when
no supported weapon was installed. Rules 40 distinguish synthetic vehicles,
vehicles with an explicit profile and carriers in the world and snapshot.
An empty profile stays unarmed even if its other values match the synthetic
vehicle exactly. Both clients show the distinction. Mixed groups skip
incompatible shooters.

The installed sweep counted 1,693 unarmed vehicles across 103 deployments,
including repeated maps. The delivery test restores a loaded truck, rejects
an attack and checks the cargo, income and RNG. A generic LC2 match with
seed 12 and fog reproduced 2,000 ticks and the final save under replay and
two local TCP peers, including a host change at tick 1,180.
Generic placement probes with fog still ended with the same winners on
LC2, LC3 and LC6 as in rules 38. They ended at ticks 8,980, 23,525 and
5,735 respectively. These are skirmishes with no campaign objectives.

### Armor and shield damage per round at a8b0e9f6

The [native matrix](https://github.com/Doridian/Moon2510/actions/runs/52358488799)
passed on all three platforms. All 108 Windows MSVC and Linux files also
matched local Apple silicon. Playback, the mixed-file recovery
test and the two flight handoffs passed locally. The installed ED5 run
matched replay and 48 restarts through 27,565 ticks. UCS5 matched replay
and 47 restarts through 26,460 ticks. Three local TCP peers changed hosts
twice in each mission and reproduced both traces and final saves.

Of 200 installed direct weapons, 122 fire one round, 65 fire two, four
fire three and nine fire four. Rust keeps a total damage value and an
explicit projectile count for each weapon. Saves reject zero rounds and
totals that cannot split into equal hits. Each mount still spends one
volley's ammunition and starts one reload. Beam timing and projectile
travel remain simplified.

EDWAA1 now deals 72 hull damage against 25% armor. The old combined hit
dealt 75. A shield can absorb whole rounds and part of the next round.
The shield tests compare grouped damage against repeated individual hits
for all eight harm flags. A zero-damage quake at the edge of the blast
no longer starts a recharge timer on a full shield.

Installed script comparisons still agree on outcomes. ED2 wins at 65,330
after eight waves, ED3 at 40,451 and LC2 at 37,782. ED5 wins at 27,562
with 74 vehicle losses and 306 building losses. On the generic LC2 map
with seed 12 and fog, a restart at tick 1,180 just before anti-air combat
and a replay both matched the uninterrupted trace and save at tick 1,600.

### CLI output errors at 890b9c1a

Closing a pipe during `campaigns`, `scripts`, `audit` or mission verification
now returns an I/O error. The original `campaigns "$WD" | head -46` run
panicked. The installed reproduction and synthetic listing regression pass,
along with strict Clippy, both client suites and the installed-data checks.

### Fog patrols and recovery during takeoff at aaf9babe

The [full native workflow](https://github.com/Doridian/Moon2510/actions/runs/52354052600)
passed on Windows MSVC, Linux and Apple silicon. The comparison job passed
with all 108 files per build and both mixed-platform recovery tests.

Generic skirmish bots revisit explored ground when the entire playable
surface has been seen. Every 100 ticks, groups select reachable patrol
destinations using visible obstacles. Aircraft prefer dry landing sites.
Campaign bots retain their scripted orders.

On installed generic deployments with seed 12 and fog, the LC3 and LC6
maps stalled after the last enemy left sight. Both now finish. LC3 took
56,720 ticks with 568 restore checks, LC6 took 5,735 and LC2 took 10,180.
Mare Nectaris still had unexplored terrain at the 16,000-tick cutoff.

The new `interchange_flight_handoff` test connects two local TCP peers
using the Linux and Windows mid-flight saves. They switch hosts at ticks
30 and 50. Both recordings and all 200 ticks matched uninterrupted play
from the Mac save. Run with the same `MOON_INTERCHANGE` as the CI comparison.

### Aircraft and anti-air combat at 981ebf77

The [Linux and Windows MSVC artifacts](https://github.com/Doridian/Moon2510/actions/runs/52349806429)
matched all 108 local Apple silicon files byte for byte. Cross-platform
playback and mixed recovery passed locally while the Mac runner was queued.

At this checkpoint the ED tutorial and 13 of the 30 numbered campaign
missions had playable routes. These covered ED 1–5, UCS 1–5 and LC 1–3.
Use generic `--placements` for flight. Scripted missions retain surface
movement until their objectives and weapons support flight.

The installed sweep loaded 4,152 units and factories in 103 deployments
across four archives, counting repeated maps. It included 705 aircraft,
452 units with anti-air guns and 51 ships. On the LC2 map with fog and
seed 12 the five aircraft flew and anti-air guns fired 37 volleys by tick
1,600. The replay matched all ticks and the final save. The installed
offscreen Metal check covers models and stacked selection.

The flight test in `src/world/air/tests.rs` saves on tick 25 during ascent
with both guns reloading. CI compares the recording, two saves and trace.
On a live two-player run from this save, Apple silicon hosted to tick 30,
x86-64 Linux to tick 50 and Windows GNU under Wine to tick 225. The two
peers independently recovered after both swaps. Recordings, recovery files,
traces and saves matched each leg. All 200 ticks matched uninterrupted play.
Three peers also repeated the 1,600-tick builder match with the forced
autosave failure at tick 280. Native Windows live play remains open.

Regression tests cover simultaneous ground and air occupation, interrupted
landing, loss of a legal target on liftoff, AA vehicles entering tunnels,
malformed weapon timers and draws between unarmed scouts. Planar range,
instant hits and one selected weapon per target type remain simplifications.
The display places shot effects at the tile center when units share a tile.

### Naval targeting and closed output pipes at 6bec89fe

All 104 Linux and Windows MSVC files from [the native build](https://github.com/Doridian/Moon2510/actions/runs/52347567960)
matched the Apple silicon fixtures at 0bcbf279. Local mixed-file recovery
and playback passed on the updated build.

The generic skirmish bot checks reachable firing positions before selecting
a target. Visible buildings can divide a region. A hidden building cannot
change an order. On the LC10 map at tick 1,000 the probe found zero ships
attacking unreachable targets, down from 24. Seed 12 still won at 7,895
in the open and 10,065 under fog.

If the trace consumer exits, the client finishes the match, recording and
saves before reporting a failed write. The standard recovery CLI suite
passed on macOS and with Windows GNU under Wine. It covers closed output
during play, at a prompt and in help, and a blocked autosave during takeover.

### ED5 relief force and change of allegiance at 0bcbf279

All 104 Linux and Windows MSVC files from [the native build](https://github.com/Doridian/Moon2510/actions/runs/52346258731)
matched local Apple silicon. Mixed-file recovery passed.

Run `demo --ed5 "$WD" --seed 12 --fog` or `verify-ed5 "$WD"`. All 376
opening entities load. Player 1 scouts until tick 1,288, changes sides at
1,309 and receives a builder at 2,735. The installed script matched four
counterattacks, 78 vehicle and 306 building losses including two mixed
volleys, and a 300-credit payout at 27,562. With no relief the mission
failed at 4,574. The open run won at 28,471. The script compares allied
buildings to the earlier enemy vehicle count. See [#266](https://github.com/Doridian/Moon2510/issues/266).

Replay, 48 restarts and three local TCP peers matched through 27,565 ticks.
Host changes at 1,305 and 2,730 precede the alliance change and builder
arrival. The journal test plays five ED victories, checks the home balance
and starts a builder skirmish on map 6. Aircraft still use surface paths.
Bots handle targets after the scripted approaches. The synthetic alliance
test restores at tick 395 and switches allegiance at tick 400.

A separate live three-player builder match ran on Apple silicon, x86-64
Linux and Windows GNU under Wine. Each peer hosted one segment. Recovery at
ticks 275 and 750 used each machine's own file. All recordings, traces and
saves agreed, including all 1,600 ticks against an uninterrupted run.
Native Windows live play remains untested.

Repeating this run with a blocked Mac autosave at tick 280 left all three
recordings identical. Linux and Wine rolled back from 280 to the Mac's
last recovery at 275. The reissued turn and every subsequent tick through
1,600 still matched the uninterrupted game.

### Replay recovery when an autosave fails at 2d213a64

A failed autosave update after confirmation now closes the recording with
the committed turn intact. The three-peer regression reconnects on a new
host with a blocked temporary path. The host exits with a file error,
preserves the prior recovery and temporary files, and produces a recording
identical to both guests. Playback matches the guest trace and final save.

### Naval placements at 6fdb75df

Use `--placements` with `!TutorialLC` or `!ds_lcmission10`. Ships need four
submerged corners and a nonzero speed at that depth. They cannot use a
bridge, mixed shore, lava or a tunnel. Ships can fire at targets on land.
The factory and scripted arrival lists still use ground-capable designs.

The 83 unique mission files contain 27 ships. The sweep over all 149
mission/terrain pairs also includes archive overrides. It resumed 99 deployed
games with 3,443 units and factories including 51 ships. The new fleet
interchange exercise restores a ship eight ticks into an eleven-tick move
and verifies its attack on shore. All 100 Windows MSVC and Linux files
from [the native build](https://github.com/Doridian/Moon2510/actions/runs/52343653880)
matched local Apple silicon. Mixed-file recovery passed.

### Amphibious movement at acd47d98

All 96 Windows MSVC and Linux files from [this run](https://github.com/Doridian/Moon2510/actions/runs/52322715268)
matched the local Apple silicon build. Mixed-file recovery passed.

Hovercraft can cross water. The current tile selects the straight and
diagonal step time. A zero speed blocks that depth. Mixed shores with wet
anchors count as shallow. A bridge uses dry timing and lava blocks travel.
Movement, group destinations, fog, the HUD and save checks share the same
terrain rules. The shoreline interchange test reloads every turn and saves
at tick 65, fifteen ticks into a seventeen-tick diagonal step.

LC cruisers can now reach the UCS5 ore field. The demo defends it until
both factories are up. Seed 12 won at tick 26,460 with fog after 27
scripted arrivals and 182 losses, and at 21,309 in the open. Replay, 47
restarts and three local TCP hosts agreed through tick 26,460 with handoffs
at 2,215 and 6,720. All campaign tests and the installed script comparisons
passed. Native Windows and Linux files from the [previous build](https://github.com/Doridian/Moon2510/actions/runs/52321468548)
matched all 92 local Apple silicon files and passed mixed-file recovery.

### UCS5 three-sided breakout at 43768522

Run `demo --ucs5 "$WD" --seed 12 --fog` and `verify-ucs5 "$WD"`.
Eight escorts surface, twelve rebels arrive at 404 and contact LC at
2,217. The constructor arrives at 2,984. The fog demo cleared the rebels
at 5,208 and won at 21,511. It matched both goals, timers, 27 scripted
units and 175 losses. The open demo won at 20,501. The exposed constructor
test lost at 5,713. With idle controls LC sends 20 extra units at 21,065,
clears the rebels at 22,346 and sends the final six.

All 21,515 ticks matched across replay, 47 restarts and three local TCP
peers. Hosting rotated from slot 1 to 2 at 2,215 and to 0 at 5,205.
A separate test rolled two peers back over first contact. Run
`MOON_WD="$WD" cargo test --locked --release --test recovery_cli installed_ucs5 -- --ignored`.
Another test rejects order disagreement even with identical candidate
worlds, preserving all three peers' last committed recovery state.
The isolated build and local test of 92 interchange files passed.

Five wins unlock slot 6 with 22,310 home credits. The factory uses
UCSU4L1 with UCSWDHG1 for 1,400 credits and 2,000 ticks. No research
selection, weather effects or enemy construction. Movement uses dry
routes so the island group cannot reach the mainland.

### Campaign journals at 0d538948

`--save-journal PATH` creates a new file after campaign victory.
`--journal PATH` selects its history. Reads are bounded and replay
checks each embedded victory through the campaign runtime, including
slot availability and map identity. M25J version 1 holds at most 16
results with a 4 MiB cap each and a final checksum. Campaign grants
are derived on load. ED and UCS tests imported two loose saves, branched
twice and opened slot 5 with the same balance after removing the earlier
files. The isolated headless, graphics and installed tests passed.
Mid-mission saves and recovery histories stay separate.

### ED4 expansion and counterattack at 41890638

Local Apple silicon matched all 88 files from
[Windows MSVC and Linux](https://github.com/Doridian/Moon2510/actions/runs/52317862792).
Cross-build replay and mixed recovery passed.


Use `verify-ed4 "$WD"` or `demo --ed4 "$WD" --seed 12 --fog`.
The constructor starts with a landing zone, plant and two independent
carrier bases. Preserve rotated masks, initial IDs, total paid orders
and concurrent work on restore. Additional plants and factories are
permitted. Consumers in ID order draw from the nearest plant with room.
Break equal distances by plant ID. The landing zone counts for the
objective and takes no power.

At seed 12 the fog demo completed eight structures at 79,209, carried
ore by 80,420 and survived 26 reinforcements at 89,209. It won at
89,713 with 2,450 credits. The two peers exchanged hosts at 89,205.
All 89,715 ticks and final saves matched uninterrupted play, replay
and 37 restarts. The open map won at 85,875. The early expansion
test lost at 14,872 after four arrivals, forwarding 13,000 credits.
The installed script checks cover both outcomes and all 30 arrivals.
Four saved wins open slot 5 for a builder match. The native expansion
test covers both queues and restores immediately before an attack.

Aircraft use ground movement, the UCS structures have no active guns,
and the enemy has no autonomous resupply or construction. Comparable
aircraft and weapon gaps apply to earlier missions.

### UCS4 siege and evacuation at ddcc811c

The local Apple silicon build matched all 84 files from
[Windows MSVC and Linux](https://github.com/Doridian/Moon2510/actions/runs/52315942064).
Replaying across builds and recovering from mixed saves both passed.


Run `verify-ucs4 "$WD"` and `demo --ucs4 "$WD" --fog --seed 12`.
The installed script agrees through victory at 58,235 with fog and
58,204 in the open. Fog reached five structures at 2,591 and cleared
the active ED force at 57,434 after 13 attacks. All 16 escorts took
orders at 57,455. Nine had crossed when exploration ended the mission.
The script forwarded 510 credits. Four consecutive wins opened slot 5
and its builder map with 22,310 home credits at campaign tick 140,905.

The fog recording, 35 save restarts and a TCP host swap at 57,455
matched all 58,235 ticks. The isolated build passed strict Clippy,
headless and graphics tests, installed scripts and campaigns, and a
local exercise of 84 interchange files. Synthetic tests include a
blocked gate and a convoy casualty. Aircraft still use ground movement,
static ED defenses are unarmed and supply calls lack logistics AI.

### UCS2 underground attack at 76ec12dc

The local Apple silicon build matched all 80 files from
[Windows MSVC and Linux](https://github.com/Doridian/Moon2510/actions/runs/52313662220).
Recovery using saves from all three builds also passed.


The installed defense deploys its UCSUBU1 and all six lower attackers.
Use `demo --ucs2 "$WD" --fog --seed 12` and `verify-ucs2 "$WD"`. Four
escorts use a 500-credit paired entrance at (81,60). They clear the tunnel
by 26,430 and return by 29,000. All nine surface waves, the six requests at
25,000, 97 vehicle losses and victory at 60,077 agreed with the script.
Both fog settings won. Replay, 31 restarts and a host change at 25,005
matched all 60,080 committed ticks under fog. Three victory saves still
open the fourth campaign map.

Wave guns check the target every 21 ticks. Earthquakes start at the
gun, expand for 20 ticks and hit hostile buildings through the ground.
The simulation uses tile centers for the muzzle and footprint samples.
The new native test saves an active blast, destroys its gun and checks
that the last damage still lands. Missing gun identities and premature
fire requests are rejected for the installed profiles.

Rust keeps checking the survivor threshold after a loss. If the constructor
dies before opening a shaft and only the six underground attackers or
fewer remain, a clear surface can win at the cleanup poll. These rules
avoid stalled missions. See [#266](https://github.com/Doridian/Moon2510/issues/266)
for original script behavior and C++ reproduction cases.

### UCS1 late reinforcements at d7dafb07

The installed mission trace to 69,575 includes 40 vehicle requests at
tick 54,000. Twenty LCUCR3s head for points 10 and 12. The other design
requests a nested mount the equipment cannot accept (see `aibuild.cpp`).
Timer 0 runs first, then switches to a 64,000-tick period. This is an
absolute schedule. No additional 6,000-tick draws after that switch.
The ECO check continues through tick 128,000. Forming attack groups for
the other LC vehicles remains open.

### UCS1 paired tunnel entrances at 4078574e

All 76 Windows MSVC and Linux files from the
[tunnel run](https://github.com/Doridian/Moon2510/actions/runs/52310654021)
matched local Apple silicon, including replay, save interchange and mixed recovery.


The [native comparison at c7655c17](https://github.com/Doridian/Moon2510/actions/runs/52304969498)
passed. Local Apple silicon also matched the Windows MSVC and Linux
artifacts at [57d4d9c2](https://github.com/Doridian/Moon2510/actions/runs/52306543089)
and [2f9e0f69](https://github.com/Doridian/Moon2510/actions/runs/52308547047)
on all 68 and 72 files respectively, including recovery across the three builds.

Run `verify-ucs-tunnels "$WD"` or `demo --ucs "$WD" --detour --window --fog`.
The installed scout crosses at 1,823, discovers point 2 at 2,510 and comes
back up at 3,163. The exits are in disconnected underground regions. Victory
matched the script at 5,540 with the detour and 4,140 on the direct route.
The detour replay, 22 save restarts and a TCP host change at tick 2,500
agreed on all 5,540 ticks. The delayed route runs through two timer draws.
Native CI adds a synthetic blocked gate save, two-way crossing and replay.

Surface IDs stay stable. The 17 underground vehicles can share horizontal
coordinates with other units. Each layer has its own path reservations,
target checks, shots, visible cells and exploration. Entrances are static.
Excavation, destruction, door animation and occlusion by tunnel walls are open.

### ED3 convoy and mission bridges at 2f9e0f69

The ED3 force has 261 initial objects and 29 disabled structures.
Restoring electronics is distinct from repairing the hull. Idle adjacent
repairers work on structures with a simplified tick cadence. Damaged
allied buildings can satisfy the repair goal. The constructor can move.
Production, repair of vehicles and autonomous tower fire are still open.

Fog demo, seed 12, cleared at 773 and repaired at 1,299. Six waves
arrived. The trucks appeared at 37,299 and won at 40,350. A missed
repair deadline lost at 5,663. Open map bots lost the convoy at 38,455.
Replay, 33 restarts and TCP host change at 16,920 matched all 40,350
ticks under fog. Three ED victories opened slot 4 for a separate
skirmish with 119,950 script credits at the home base. Campaign replay
now permits up to 1,048,576 ticks.

All 149 installed mission pairs passed, including 5,858 unique bridge
tiles on 69 maps. Four repeated deck records with matching geometry
were coalesced. ED3 has 72 deck tiles. Without them the trucks stop
49 distance units from an exit requiring less than 15. The overlay
keeps water heights intact and fingerprints traversable deck locations.
Supports fixed spans. Building or destroying a bridge remains open.

The [previous run](https://github.com/Doridian/Moon2510/actions/runs/52306543089)
matched 68 Windows and Linux files against the local Apple silicon build
including mixed recovery. Local interchange now tests 72 files and
includes a convoy win at 36,209 after a casualty.

### Reconnect and replay state binding at `57d4d9c2`

An equal-height reconnect keeps the previous confirmed input history.
This catches a second reconnect with conflicting commands that happened
to produce the same positions. Rolling back still discards the newer turn.
Replay now checks the canonical last verified save before advancing or
accepting the end marker. Coverage includes two distinct starts that
converge after the first step. Neither change alters the protocol.

### Day and night, battery storage and auxiliary scripts at `b1ffbe85`

The clock starts at 0x1800. Every 64 ticks advances a phase of the
16,384-tick day. Night reduces sight radii above one by one cell.
At a transition refresh sight before movement, even if only padding
the turn. Synthetic CI records through dusk and dawn, saving at 6,335.
The result occurs at 15,421 and dawn during turn padding at 15,424.
Stale attack orders are cancelled. The renderer brightens the darkest
palette for readability. Only integer values affect play.

LC generation uses the clear-sky integer percentage, rounded down for
each panel. Placed batteries start full. A discharging battery can
continue below two percent. The LC1 synthetic save at 7,195 exercises
discharge and the installed opening has 32,768,000 power-ticks. The
remaining simplifications include one grid and no weather.

All nine local fog script comparisons passed. With seed 12 and both
bots active LC1 lost at 6,879. The controlled rally test still wins.
LC2 won at 39,189 and LC3 at 31,258. ED1 won at 16,195, ED2 at
65,330, UCS2 at 60,077 and UCS3 at 18,751. New rules change old
outcomes. Compare recordings only within the same rules version.

`CampaignRuntime::bases` replays all three auxiliary levels, including
inactive ones, from campaign history and the installed scripts. The
home base handles event 14. LC3 changes a goal on a later wake. The
foreign bases ignore these events. The installed CLI test verifies
the balance, number of grants and handled messages through three LC
victories. Only script cash and requested permissions are recorded.
Research, spending and transfers still need simulation.

The local Apple silicon build matched all 64 Windows MSVC and Linux
files at [c7655c17](https://github.com/Doridian/Moon2510/actions/runs/52304969498)
and passed mixed recovery. The new local interchange checks cover 68 files.

### LC3 artillery mission at `c7655c17`

`--lc3` and LC slot 2 support 180 units including four script arrivals.
The first timer requires every artillery point to be empty. It checks
LC elimination first. The second timer gives ED building elimination
priority on simultaneous losses. Neither force gains units after setup,
so zero counts imply the relevant destruction events. The installed
script comparison independently delivers each event and checks every
tick. Scripted map reveals expose fixed buildings and hide moving enemies
outside current sight. No ED production, supply routes or film playback.

The seed 12 fog run cleared all 16 sites at 5,521, won at 31,237 and
forwarded 3,000 credits. Replay, 33 restarts and a TCP host change at
5,525 matched all 31,240 committed ticks. The installed campaign test
carries three wins into the fourth map as a builder skirmish. Synthetic
CI covers a save at the first goal change and victory on tick 496.

The local Apple silicon build matched all 60 Windows MSVC and Linux
files for [44e97d92](https://github.com/Doridian/Moon2510/actions/runs/52303940900)
and passed recovery with all three platforms' files. The LC3 local
artifact test contains 64 files.

### Vehicle headings and turret aim at `f912013e`

Rendering uses visible motion and the local player's destination. Hull
and turret turn independently along the shorter arc. Confirmed shots
use the firing bearing immediately. Fog removes the hidden pose. Window
bookmarks preserve it. A new process starts with neutral poses until
it has observations. These angles are cosmetic and never enter lockstep.
The installed Metal test renders three views of one mesh and checks
that the muzzle follows the barrel. All 32 installed binary tests passed.

### Construction sites and mounted weapons at `44e97d92`

The installed ED and UCS recipes carry fixed-facing collision masks.
Hover for a preview. The builder can work from any edge. Reservation,
movement, targeting, spawning and docking use the occupied tiles.
Resource checks still use the anchor. Standalone parameter files without
geometry and generated maps use single tiles. The skirmish layout search
tries up to 30,000 nodes on a 9×9 area and prefers a shared reachable
dock. Rechecked all 224 installed builder openings.

Restore preserves each owner's factory mask and distinguishes an ED
outpost from a working base. A synthetic construction recording pauses
mid-build at tick 10 and ends at 25. A local byte substitution sweep over
five snapshots reloaded every accepted variant after another step.
The local interchange run now produces 60 files.

ED2 defenders return to their relief point when scouting runs out of
targets. The fog demo won at tick 70,582. Replay, 35 restarts and a host
change matched all 70,585 committed ticks. ED1 and UCS3 also won with the
new footprints. The ED tutorial completed all ten goals.

Use BC hull attachment positions for equipment. MI points on the weapon
are muzzle locations. The old lookup could silently omit every gun.
Installed checks include ED and UCS vehicles, a banner using team color
and a twin-gun LC building.

### Campaign picker and lockstep guardrails at `a4b5f31a`

Local `play` or `demo` with `--window --campaign` now shows the campaign's
own choices if a slot is needed. It checks earlier victories supplied via
`--after`. Enter launches a supported mission. B starts a separate
builder game. Automatic transitions such as UCS1 to UCS2 still open
directly. Verified all three available campaign paths with local saves.

Peers check the session against their last confirmed state before
exchanging orders or saving a recovery bundle. `Peer::recovery` now
returns a result. Turn sealing rejects a sequence gap if accepting it
would strand queued orders at the counter limit. The recording writer
now stops on a partial write, so a retry cannot silently corrupt replay.
Tests inject a single write failure at every byte boundary and on flush.

The local artifact run included 56 files. The new capacity case exercises
all ten opcodes, 16 machines, 4,096 commands in one 57,350-byte frame
and 20 ticks with replay and restore. Check native CI after the push.

### Friendly traffic at `eeee972e`

An exact move that cannot find a path can now ask an idle friendly
vehicle to step aside. Oncoming vehicles can pass in a straight lane
with a free bay. Existing orders, vision and normal step times apply.
This does not move busy builders or push a chain of units. Narrow lanes
without a bay can still deadlock. Tests include repeated orders, loading
mid-step, a hidden blocker and two opposing vehicles. The installed
script comparisons and campaign CLI tests passed for all eight surfaces.

### LC assault at `c5df650f`

`--lc2` deploys 55 ED vehicles, 116 ED buildings, 11 LC vehicles and
69 LC buildings. All 251 starting models resolved. LC uses its existing
power, mining and production rules. ED buildings are static targets.
Support vehicles can move. ED industry, its eight scripted haul routes
and external ammunition supply remain open. The installed interpreter
checks all three difficulties. Gameplay uses normal difficulty.

`verify-lc2` matched all eight ED attacks and LC victory at 49,038 with
fog at seed 12, with 133,900 credits forwarded. All 49,040 committed
ticks and final saves matched replay, 31 restarts and a host change at
12,195. Without fog the bots finished at 59,290. The installed campaign
CLI test uses the controlled LC1 victory to start LC2 and a second win
to start builders on map 3. Reusing the LC1 save for LC2 is rejected.
The synthetic interchange test saves during a counterattack at 6,095
and wins at 6,225. A simultaneous loss of both bases favors ED and
waits 51 ticks before ending the campaign.

### Sustained fire and mission browser at `d9befd31`

Installed weapons recheck their target every 11 ticks. A failed reload
or ammunition check also starts the wait. Kinds 1 and 3 hold through
the burst before reloading. Each save includes the target and remaining
wait. Changing targets resets aim but keeps reload and ammunition timers.
Turrets still align instantly, shots arrive instantly and a burst deals
its damage together. The synthetic travel case now restores a weapon's
aim too and ends at tick 125.

The installed ED2 siege with fog and seed 12 ended in victory at 56,240.
Replay, 34 restarts and a TCP host swap at 13,375 matched every tick and
final save. The installed script checks passed for all seven scenarios.
Use `play --browse "$WD" --window` with graphics for standalone launches.
The browser shares the normal match preparation path. It hides terrain
previews under fog. Network, replay and campaign launches still use the CLI.

### Vehicle timing, fog and local bookmarks at `37a8f96e`

The vehicle table supplies normal travel time. A diagonal step takes
`floor(11 * straight / 8)` ticks. The arena still uses one tick. A unit
keeps progress across redirects and loses it on a stop. No separate
acceleration, slope, turn or weather costs yet. Under fog, route planning
uses visible obstacles. Each step still checks all real collision cells.
Previously six LC units in UCS2 could stay at spawn because their rally
markers contained hidden enemy factories. The new synthetic travel case
saves at tick 10 during a 12-tick diagonal and replays through tick 115.

Seed 12 with fog reached UCS2 victory at 60,077. All 60,080 committed
ticks matched replay, 12 restarts and a TCP handoff just before the last
wave. UCS3 won at 18,145 and the victory chain opened map 4 for builders.
ED1 and ED2 won at 16,195 and 45,130, opening map 3 for builders. LC
lost at 7,080 and matched replay, 29 restarts and a host change. With
scripted ED orders only, LC held all six waves to 46,425. LC restores
now check factory time already spent, wave size, random target, rally
orders, surviving attackers and required research centers.

In local window play, F6 opens three in-memory bookmarks. F5 saves a
confirmed turn and F9 restores it paused. Network games, recording,
playback and pending orders block bookmark changes.

### LC research base defense at `3955f275`

`--lc "$WD"` and `--campaign "$WD" campaignlc_ds --select 0` start the
same mission. ED has slot 0 and LC has slot 1. LC must keep three research
centers alive. The base has 20 towers with 29 guns, four mines, three
factories, two power controllers and 20 solar panels. Power uses fixed
daylight and no batteries. Towers have unlimited external ammunition.
Only the 700-credit LC rocket vehicle can be built.

Run `verify-lc "$WD"` to compare the two bots with the installed script.
With fog at seed 12, ED destroyed both power controllers by tick 465 and
won at 3,060. Replay, 22 restarts and a TCP host change at 1,205 matched
every tick and the final save. The ignored test
`installed_verify_lc_with_scripted_rallies` gives ED only the script's
movement orders. It checked all 288 reinforcements, restored after each
wave and won at 47,229 with 31,250 credits. The original script clears
ED on the first goal check after wave six. A victory unlocks map 1 in
builder mode. The campaign CLI test checks entry, replay, resume and
rejection of unfinished or wrong-map saves. CI adds a synthetic LC wave.

### Static building occupancy at `e42bd21c`

Placed structures on ED1, ED2 and UCS3 now use a rotated collision
mask. The save stores occupied cells and the anchor separately from
local artwork. A shot hits the closest occupied tile in the firing
metric, breaking ties by row then column. A sighting of any occupied
tile reveals the building. Only the anchor has to be on dry land.
Construction sites and player-built structures still use one tile.

With fog, UCS3 won at 13,398. Replay, 25 restarts and the TCP host swap
matched through 13,400. ED2 without fog won at 25,435 and matched replay
and 22 restarts. The installed click test targets an ED2 platform across
water. Synthetic coverage includes an L-shaped outpost, blocked construction,
negative tile offsets and two masks with overlapping cells. The [native
comparison at b7fcbf3b](https://github.com/Doridian/Moon2510/actions/runs/52294873007)
passed on all three targets with the ED2 siege.

### Firing range and blocked rally points at `15f4d794`

The range calculation now uses integer half tiles, including the
three-quarter range modifier for firing kinds 8 and 17. Pursuit
and firing use the same planar metric as `src/weapon.cpp`. Vertical
separation, barrel positions and individual rounds in a burst remain
open. When a UCS wave's destination is occupied, the attackers can
approach within four tiles. Reissuing a player move still requests an
exact tile. The save tests cover an obstruction added mid-route.

Range changes affect battles. At seed 12, the ED tutorial and UCS1
completed at 10,400 and 400 as before. The installed comparison saw
UCS2 lose with fog at 42,200 and ED2 at 33,334. UCS3 won at 12,287
and ED1 at 12,559. All six script checks passed. These winners and
timings describe one rules build. Avoid treating a demonstration
victory as the acceptance criterion for a balance change.

The [native job at d6bdf3e2](https://github.com/Doridian/Moon2510/actions/runs/52293838132)
passed with Linux, native Windows and Apple silicon including replay
and recovery from mixed artifacts.

### ED Lost Souls mission 2 at `b7fcbf3b`

The ED2 surface starts with a constructor, six heavy tanks, 132 UCS
structures and four unarmed supply craft. All 143 objects have artwork.
The missing ship hull UCSUSS3 makes those script requests fail as in
the C++ lookup. The other requests search outwards from the offshore
map marker for free land. Aircraft share the ground layer.
Use `verify-ed2 "$WD"` for per-tick comparison with the installed ECO.

Seed 12 with fog reached victory at 24,324. Waves at 6,688, 13,376
and 20,064 deployed eight, eight and six vehicles. Three ship requests
failed each time. All 24,325 ticks matched replay, 22 restarts and a
host swap at 13,375. The campaign accepted both ED saves, broadcast
69,500 credits and offered slot 3. Its map opened for a skirmish.
Tests also cover a goal check coinciding with a wave at 86,944.
CI now generates 40 files including the synthetic siege and raid.

### ED Lost Souls mission 1 at `d6bdf3e2`

The ED1 surface starts with 12 tanks plus eight scripted reinforcements
and faces 24 vehicles and 86 LC buildings. The installed model test
covers all 130 starting objects and both LC reinforcement designs.
`src/surface.rs` centralizes the terrain, script, objective, launcher
and result checks shared by the command line and campaign selection.
`--after` consumes an ED victory, forwards the fixed 10,000 credits
to campaign event 12, records four level broadcasts and opens slot 2
for a builder skirmish. No auxiliary economy runs yet.

Seed 12 with fog granted the builder at 10,166. The 50,000-credit
poll passed at 12,590 with 62,750. ED evacuated at 12,611 and won at
12,862. All 12,865 ticks including turn padding matched replay, 25
restarts and a two-peer host swap at the last credit poll. Waiting
to harvest produced 12 attackers at 14,966, combat at 15,016 and a
win at 16,296. Both outcomes matched the installed mission script.
The ED1 wave approaches within weapon range of a blocked target.
Ordinary move orders still request an exact tile.

The installed script kept waiting through tick 65,536 after all ED
vehicles were lost before the builder grant. Rust deliberately takes
the loss branch at the next casualty poll if LC buildings remain.
If both sides fall together, the constructor still arrives. The
synthetic raid covers loading cargo, a wave, evacuation and replay.
The native comparison now includes 36 files per platform.

### Ammunition, tactics and platform interchange at `9a5660df`

Autonomous magazines spend rounds per volley. Each missing round takes
`shot_ticks + 1` ticks to recover, independently of the reload delay.
The HUD and terminal show current ammo and time to the next round.
Supply vehicles and externally replenished magazines remain open.

The seed 12 demo now scouts east for ore and buys additional defenders.
UCS2 survived 60,080 ticks with only the command vehicle left on an open
map. With fog it lost at 55,330, matching the installed script. UCS3 now
engages enemy vehicles while the constructor works. With fog the script
and the game agreed on 140 losses, victory at 12,287 and 1,800 credits
forwarded to the campaign. All 144 initial UCS3 objects now resolve to
local artwork. Reinforcements can still use tactical markers.

The open UCS2 victory and fog UCS3 victory matched replay and 12 and 25
restarts respectively. Both fog games matched uninterrupted execution
after host swaps at 53,995 and 3,295. The three victories in sequence
opened slot 4 as a builder skirmish. Use the same rules build for each
save. The synthetic four-factory sweep now uses fixed construction orders
so AI changes cannot end the battle before the last checkpoint.

For `3dbaf5c1` all 32 files from [Linux and native Windows](https://github.com/Doridian/Moon2510/actions/runs/52291315147)
matched local Apple silicon output. The Mac replayed eight recordings
per build, loading another build's checkpoints and verifying against
the third build's results. Three local TCP peers also resumed mixed
recovery files, rolling two back one turn. Reproduce with the three
extracted `rust-<target>` directories under `MOON_INTERCHANGE` and run
`cargo test --locked --lib --test recovery_cli interchange -- --include-ignored`.
The comparison job now runs this check on Linux.

### UCS3 capture and construction at `3dbaf5c1`

Use `demo --ucs3 "$WD" --fog --seed 12` and `verify-ucs3 "$WD"`.
This surface branch begins with 10 UCS vehicles, 21 enemy vehicles,
110 stationary buildings and three outposts. It skips the neutral ED
army and the base levels. The third mission uses separate production
ledgers from the ED scenarios and supports more than one factory.

At seed 12, the installed script and the game agreed on the builder at
167, five structures at 2,692, the six attackers at 3,292, contact at
3,399, 137 casualties and victory at 5,116. The script issued a credit
transfer of 1,800 on teardown. Campaign event 12 and mission event 14
are recorded before unloading the surface. Slot 4 is the next offer.
The auxiliary economies have no live consumers yet.

All 5,120 fog ticks matched replay, 21 restarts and a two-peer host swap
at 3,295. The installed window controls passed from initial selection
through scouting, five construction orders and a vehicle order. The
native synthetic game `replay_concurrent_ucs_factories_and_reinforcements`
restores every turn. The release-only `conquest_save_sweep` changes
one byte at a time, recalculates the checksum and tries a further turn.
Across ticks 65, 115, 135 and 765, all 70,730 accepted mutations of
732,615 reloaded. This covers an active site and four simultaneous
factory launches. Run the sweep again when changing state layout.

The local renderer can rebuild the roster of all 96 initial ED and UCS1–2
units, ED building completions and both ED production designs. Missing
models, unrecognized reinforcements and synthetic units use symbols.

### First 3D model at `0283e5b7`

The tactical viewer draws the marked UCS command hull at its original
model-space proportions using local texture data. Its hull has no MI
attachment anchors, so no gun is attached. The renderer uses the final
pose and an independent depth buffer. The geometry decoder lives in
the graphics binary. Floating-point transforms never enter a game save.
The installed sweep read 957 models with 3,093 nodes, 155,437 vertices,
86,230 triangles and 367 mount positions. Offscreen Metal tests passed
at two zoom settings. The six tunnel requests and auxiliary bases remain
outside the surface simulation.

`src/eco/ucs3.rs` now runs a third mission script comparison with
synthetic observations for both outcomes. It checks building counts,
exploration, ownership changes, attack requests and the cash broadcast.
The first check used synthetic inputs.

### Shields and startup lookups at `07f2405b`

[The previous native run](https://github.com/Doridian/Moon2510/actions/runs/52287670908)
passed on macOS, Linux and Windows MSVC, including the UCS2 reinforcement
comparison. Shields now resolve in attacker ID order. Recharge runs before
shots, recovers a point each period, and further hits preserve the current
timer. Installed UCS command hulls start with 1,800 shield points. The
initial LC attackers have 1,500 each. Electronic disable, rank bonuses
and continuous beam timing are open.

With shields, seed 12 and fog, the defense demo lost at tick 54,118.
The ECO comparison matched all nine waves and 65 vehicle losses. Replay,
12 restarts and a loopback host switch at 53,995 matched through 54,120.
Passing the defeat save to `--after` terminated the campaign. A scripted
victory queues event 14 on levels 1 to 3 and offers slot 3. The base
message queue round-trips, but auxiliary bases do not run yet.

The installed startup audit now returns from all 48 first states. There
are 234 non-null unit lookups. ED3 counts 11 vehicles after scripted
spawns. `src/mesh.rs` verifies rotated footprints, with 957 geometry and
194 tree headers checked in the merged WD index. This audit assumes
successful spawns, ignores scenery and stops if occupancy is ambiguous.
It checks placement lookups only, without changing move collision.

### UCS campaign at `01ded485`

Run the commands in [the defense guide](README.md#ucs-mission-2). At
seed 12 with fog, UCS1 ended at tick 400. Campaign message (1,1) and
surface teardown opened slot 2 at campaign tick 402. Defeat (1,2)
ends the campaign. Only this transition is wired to the client.

`verify-ucs2` checks the installed script against the demo, including
initial funding, surface requests, vehicle loss events and the campaign
result. It matched 93 losses and victory on tick 60,077. The turn ends
at 60,080. The same game matched replay, 12 save restarts and two
loopback peers switching hosts at tick 53,995. The open map also won.
Without relocating the command vehicle an earlier demo lost during
wave eight. Both the goal and the campaign message matched on defeat.

That checkpoint skips six tunnel requests, treats bombers as
ground units and predates shields. The cleanup path keeps
checking the remaining enemy count after a late casualty. The installed
script can stop checking when more than ten remain. Preserve this
intentional difference. The synthetic CI case saves at 5,995 and
checks replay and resume across the first wave through 6,005. Use
`cargo test --locked --lib objective::ucs2` to run the focused tests.

### Campaign setup at `f4bd8eb3`

The campaign runtime in `src/eco/campaign/selection.rs` handles initial
offers and event 0. ED offered slot 1 and LC slot 0 at tick 101. Both
loaded their first surface at tick 102. The other 46 slots were unavailable
for selection during the check. A 41-byte selection checkpoint reproduces
the startup and event. Matches have their own checkpoints.

The mission startup audit returned from 41 of 48 first states. The remaining
seven stopped on native 542 (unit count) or 1093/1094 (tile lookup). These
need live unit data. Use `audit "$WD" NAME` to inspect setup requests.
Builder starts on installed terrain passed 77 two-player, 74 three-player
and 73 four-player setups. All 668 players across these 224 matches had
income and five powered buildings by tick 2,500. All saves reloaded.
On ED and LC first mission terrain the builder demos ran for 11,965 and
10,590 ticks. Both matched replay and a restart at tick 2,055.

### Multiplayer at `4749475f`

All 24 files from the [Windows and Linux jobs](https://github.com/Doridian/Moon2510/actions/runs/52284069731)
matched. The four-player recording, trace and midgame and final saves also
matched local Apple silicon. The hosted Mac job was still queued at that
check. The workflow now gives each platform its own concurrency group.

The built-in `--builders` skirmish supports 2–4 players. All slots have
their own power, construction, production and delivery accounts. The map
and recipe are synthetic. See [the guide](README.md#multiplayer-base-building).

A live three-player run with fog and seed 12 started on Linux x86-64
(rustc 1.100.1). At tick 145 a guest disconnected. Peers exchanged
recovery files and resumed with Apple silicon (rustc 1.101.0) hosting.
Every tick through victory at 830, the final saves and the recovery files
matched. `tests/builders.rs` runs a three-process host switch at tick 15.
`tests/builder_saves.rs` restores the four-player game every turn. At
ticks 85, 145 and 400, 1,560 of 16,027 changed world snapshots were
accepted. All accepted states survived further stepping and reloading.
This is a sample of mutations. It does not establish reachability.

At `4d29ec33` the ED demo gained the delivery and production lessons.
The installed ED exercise completed all ten goals at seed 12. The ECO
script and Rust agreed on all 10,400 ticks. The factory and base have
independent queues. The base produces ground carriers from a hull and
working mount. Powered mines supply nearby ore directly to carriers and
refineries credit deliveries. There is no intermediate stockpile.

| Goal | First successful poll |
| --- | --- |
| 0–3, plant through refinery | 804, 1,027, 1,532, 2,037 |
| 4 and 5, two carriers and a higher balance | 2,441, 2,542 |
| 6 and 7, factory and five armed units | 3,047, 9,098 |
| 8 and 9, discovery and combat | 9,200, 10,400 |

The installed replay, 16 restarts and two local TCP peers swapping hosts
at 2,450 with fog enabled matched their uninterrupted runs. The synthetic
tutorial now includes fog, both queues, all ten goals and a restore at
each turn boundary. The stopped-carrier test restores the final partial
load from an exhausted mine and checks that it pays out exactly once.

### Earlier checks

At `5ae84081` the builder menu and keyboard gained support for the base, mine and refinery.
One power plant can supply all four nearby consumers in the installed ED
tutorial. Supply is assigned by unit ID. With seed 12 and fog, goals 0–3
completed at ticks 804, 1,027, 1,532 and 2,037. Goals 8 and 9 passed at
3,800 and 7,000. The installed script and Rust agreed every tick. A
two-peer TCP run changed hosts at tick 1,530. A separate run restarted
at ticks 450, 805, 1,025, 1,530, 2,035, 2,200, 3,000, 3,750 and 6,995.
Both runs and a replay matched their offline traces and final saves.
The synthetic tutorial now restores one peer every turn through all five
construction jobs. The local window test places all five with both mouse
and keyboard controls.

The ECO interpreter and WD library at `1c0a3794` power `scripts`, `campaigns`,
`verify-ed` and `verify-ucs`. The local install has 17 archives, 83 effective
mission pairs and 119 active scripts. All 48 registrations across nine
campaigns resolved. Startup requested 18 levels. Six campaigns activated
a surface level and three wait for selection. The updated parameters from
Update21.wd change both starting saves. Replay, six restarts per mission
and two-peer host swaps still matched each offline run.

The C reference and Rust interpreter agreed on 12,828 invocations of
190 script versions using four seeds and stub native responses. This
compares returns, variables and ordered calls. Actual mission queries
are tested separately. At `1c0a3794`, ED goal 0 opened at tick
703 and passed at 804. Goals 8 and 9 passed at 2,300 and 5,500. The UCS
route and outcome matched across all 400 ticks. The script checks observe
the world without controlling it. C++ registration arities are checked
with `python3 tools/check_rust_eco.py` from the repository root.

Recovery bundle 1 stores a checkpoint and up to one turn. In a live
three-player fog match a guest left at tick 35. Linux x86-64 and macOS
arm64 exchanged bundles, moved hosting from Linux to Mac, then matched the
entire offline 170-tick trace, final save and recovery file. The CLI test
in `tests/recovery_cli.rs` also exercises a one-turn rollback. The peer
test interrupts a confirmation after only one guest receives it.

Drag and Shift-click now select groups. Formation orders use the ordinary
wire commands. Hidden obstacles and moving units can still obstruct paths.
Selection and undo history stay local to the window.

Start with `--fog` to activate sight checks and terrain memory. Installed
daylight radii match the raw tables for all 3,392 deployed units. The earlier ED
demo with fog discovered the base (goal 8) and finished goal 9 at tick
5,500. A two-peer loopback run changed hosts at tick 4,900 and matched
the offline trace and final save exactly. The three-player synthetic fog
run with seed 12 ended at tick 170, including after resume at tick 40.

The UCS mission 1 surface route now supports a scripted vehicle, two
waypoints, timed victory, loss on vehicle destruction and camera guidance.
The installed seed 12 demo completed at tick 400 with 58 units. Replay and
a run restarted at ticks 85, 185, 190, 385, 390 and 395 matched all ticks
and the final save. Two loopback peers swapped hosts at 395 and matched too.
The synthetic route in `tests/waypoints.rs` eliminates the enemy, continues
to the exit and checks the final turn after victory on tick 198. Run
`cargo test --locked --test waypoints` without installed data.

The first unarmed ED builder could build a plant and a factory. The factory
uses power and produces armed vehicles. That seed 12 exercise finished
at tick 5,500. The full recording, a run restarted at ticks 250, 750, 1,400,
2,200, 3,000 and 5,495, and two local TCP peers handing off the host at
tick 1,400 matched the offline run byte for byte.
The synthetic test in `src/deployment/tutorial_test.rs` restores one peer
at every turn boundary and checks the final recording. Native CI compares
that synthetic tape and save across the three targets.

In a separate live run, an Apple silicon Mac and an x86-64 Linux peer
exchanged saves and switched hosts at tick 900 during vehicle production.
All 1,200 synthetic exercise ticks and the final save matched offline play.

The factory validation regression is in `src/world/tests.rs`. Run
`cargo test --locked --lib accepted_single_byte_changes` to try every
single-byte replacement in a world saved one tick before vehicle deployment.
The original sweep found 523 cases where the next save could not be read.
After the fix all 8,408 accepted edits round-tripped through the next tick.
Track related C++ findings and potential regressions in
[issue #266](https://github.com/Doridian/Moon2510/issues/266). Reproduce
failures independently in C++ before marking them confirmed there.

The graphics suite, Metal, tutorial controls, script comparisons and
installed levels passed locally. An isolated
negative test confirmed Clippy rejects hash collections, clock reads,
floating-point arithmetic and unchecked unwraps in the library.
The only approved clock read is for window presentation deadlines.

Next, check the latest [native workflow](https://github.com/Doridian/Moon2510/actions/workflows/rust.yml?query=branch%3Arust-port).
Run a live match on native Windows alongside Linux and macOS. Useful next
steps include base production and transport, scripted rewards and a replacement
builder if the original is destroyed. See [the script notes](../docs/SCRIPTS.md)
for event ordering. General gameplay callbacks, tunnel travel and campaign
progression are open.
Networking uses trusted TCP peers. Recovery needs all slots on fresh
connections. The renderer uses a tactical view with local 3D models and fallback symbols.

## Where changes belong

| Area | Files | Invariant |
| --- | --- | --- |
| Simulation | `src/world.rs`, `src/world/`, `src/skirmish.rs` | Stable IDs and tie breaks, integer state, no wall clock or graphics input. Bots issue ordinary orders. |
| Installed levels | `src/archive.rs`, `land.rs`, `mission.rs`, `parameters.rs`, `deployment.rs` | Validate the data before placing units. Select owners in original slot order. |
| Script checks | `src/eco/`, `src/scriptcheck.rs`, `tests/eco_reference.rs` | Keep native calls explicit and bounded. Compare against installed images locally. |
| Goals and persistence | `src/objective.rs`, `session.rs`, `world/snapshot.rs`, `replay.rs` | Run mission events before units act. Save every value that can affect future ticks, including the objective. |
| Multiplayer | `src/turns.rs`, `wire.rs`, `peer.rs` | Preserve machine slots and sequences across resume. Check commands and world state on every tick before accepting a turn. |
| Clients | `src/main.rs`, `terminal.rs`, `display.rs`, `display/` | Both clients submit the same commands. Frame histories, artwork and GUI timing stay out of checksums. |

## Before pushing a checkpoint

For behavior changes, update [DRIFT.md](DRIFT.md#reviewing-the-next-c-changes)
with the reference revision and a way to exercise the difference.
Keep intentional departures separate from C++ defects and pending features.

Run from `rust/` on stable Rust. Loopback sockets are needed for peer tests.
Set `WD` to the local WDFiles directory for the installed-data checks.

```sh
cargo fmt --all --check
cargo clippy --locked --all-targets --all-features -- -D warnings
cargo test --locked
cargo test --locked --features graphics
MOON_WD="$WD" cargo test --locked --release --test builder_saves -- --ignored --nocapture
MOON_WD="$WD" cargo test --locked --release --features graphics --bin moon2510 -- --ignored
MOON_WD="$WD" cargo test --locked --release --test campaign_cli -- --ignored
MOON_WD="$WD" cargo test --locked --release --test recovery_cli installed_ucs -- --ignored
MOON_WD="$WD" cargo test --locked --release --lib -- --ignored --skip interchange_dam_handoff
# Run the handoff with native artifacts or the three live peers described in README.
MOON_INTERCHANGE_MAC_LINUX="$ARTIFACTS" cargo test --locked --release --lib interchange_dam_handoff -- --ignored
MOON_ECO="$WD" cargo test --locked --release --test eco_reference -- --ignored --nocapture
MOON_PARAMETERS="$WD/Parameters.wd" MOON_ARCHIVES="$WD/Levels.wd" cargo test --locked --release --test installed -- --ignored --nocapture
```

Review the rules, save, world, recording and wire versions when changing
their respective contracts. A rule change can alter outcomes across builds.
Identical inputs on the same build must produce identical tick traces,
recordings and saves on all supported platforms. Compare the first divergent
tick and keep a synthetic regression case for every fix.

Use synthetic data in CI. Keep the player's files, recordings of installed
missions and derived data local. Run `python3 tools/guard.py` at the repository
root after staging. Push tested commits to `rust-port` and record what passed,
what was skipped and the next actionable work here.
