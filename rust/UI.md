# Main menu and skirmish UI checklist

Use the [menu launch guide](README.md#game-menu) and the installed
[round-trip tests](src/display/browser/home/tests.rs). Boxes mark individual
checks. Matching every screen, interaction and layout is still in progress.

## 1. Make the front end navigable

- [x] **Add a home page.** The [home screen](src/display/browser/home.rs)
  opens skirmish, multiplayer, missions, resume and settings. Back restores
  focus. Quit asks for confirmation. Direct CLI launches still work.
- [x] **Connect player selection.** S and M open the local player dialog.
  Save & play stores up to eight local profiles. The most recently saved
  one is selected on restart. C++ [profiles](../src/profiles.cpp#L577)
  remain separate. The interface style does not change owner or team.
- [x] **Read installed artwork.** Main and setup backgrounds use checked
  [tiles](src/display/interface/backdrop.rs) from the local installation.
  Buttons, frames and compass graphics use the installed schemes.
- [ ] **Check fullscreen with a dialog open.** Use F11 in Save As after
  typing a name, on a highlighted Options row and at leave confirmation.
  Verify focus and the pending orders after returning to windowed mode.
- [ ] **Check individual page details.** Match [page selection](../src/panels.cpp#L263)
  during transitions between local, network and waiting-room views, then
  verify the native window round trip on Windows. The hidden-window
  check passed on macOS and Linux. Physical controls remain to test.

## 2. Make skirmish setup self-contained

- [x] **Combine map selection and details.** The [list](src/display/browser/setup/maps.rs)
  previews the highlighted terrain and shows dimensions, tileset, starts,
  eligible players and total ore. Cancel preserves the original preview.
  Keep actual placements and ore markers out of the list.
- [x] **Offer another map.** Check R and scaled button clicks from the
  Aegean Sea warning. Preserve the custom roster, require a separate
  launch and keep a pinned mission unchanged.
- [x] **Expose supported starting conditions.** [B](src/display/browser/setup/rules.rs)
  cycles placements, builders and stock on a fresh installed skirmish.
  Recheck map eligibility, designs and teams before committing a preview.
  The arbitrary [C++ game scripts](../src/setuppage.cpp#L157) remain separate.
- [x] **Show each seat.** [P](src/display/browser/setup/seats.rs) lists the
  controller, team, start, assigned faction and factory product for each
  of up to 16 players. C++ [setup](../src/gamesetup.h#L324) supports 15.
  The local controller can take P15 or choose to watch bots. The split
  P0 and P15 factory choices and relocated builder starts have tests.
- [x] **Check launch and return.** The [menu tests](src/display/browser/home/tests.rs)
  compare Mare Nectaris with 16 builders, fog and seed 2510 against the
  direct Rust opening. The Aegean Sea path tests leaving and keeping the
  previous setup for a rematch.

## Seen beside C++

The opening of Duel as ED in both clients, with fog, a 1280x768 window and
the ED panel. The C++ frames are from `port_replay.py --fast --pictures`
at ticks 6200 and 6600. On a Mac that needs a visible window in front.
The camera distance was not matched, so sizes were not compared.

- [x] **Unseen ground.** Installed maps fade over three tiles into a
  [pale haze](src/display/scene/fog.rs) that follows the daylight, also
  at the edge of the map. Built-in maps keep the sharp dark edge.
  Night has a test for the colour and still needs a look.
- [ ] **Minimap under fog.** C++ paints explored ground bright green and
  the view as a lighter area. In Rust the explored patch is dull and the
  camera outline covers most of it on a large map.
- [ ] **Starting view.** C++ looked down steeply, by the camera the
  harness set. Compare each client's own default before changing it.
- [ ] **Panel tabs.** C++ has Selection, Structures, Platoons and Units
  on the panel. Rust keeps its lists in the match menu.
- [ ] **Time of day.** C++ shows a clock such as 09:30 AM in the corner.
  Rust only says DAY.
- [ ] **Opening credits.** C++ had 10,000 in this scene and Rust 20,000.
  C++ takes it from the script of the chosen game type. Rust has one
  fixed amount, so setup needs a choice of it.

## 3. Follow through in related screens

- [ ] **Multiplayer.** The [C++ port](../port/net/pages.cpp) has copyable
  invites. Rust's [network form](src/display/browser/setup/network.rs)
  takes an address and can fetch host settings. [Copy and paste](src/display/browser/setup/network/invite.rs)
  handle numeric IPv4 and IPv6 endpoints. The [guest list](src/display/browser/setup/network/roster.rs)
  shows open and occupied seats. F refreshes the list after a conflict.
  Returning to setup clears the old connection. A loopback rematch
  covers a changed seat. Two hidden desktop windows completed a fetch,
  join, turn and return on both macOS and Linux using `menu --check-network`.
  Verify join and retry on separate machines, including Windows.
- [x] **Identify an exported seat.** Open a numbered recovery export
  for P3. Check the hint against the local tick and roster, then verify
  that both Host and Join retain the manually selected seats.
- [x] **Warn about a rolled-back turn.** Switch hosts with either player's
  export one turn behind. Check that only the player who lost a turn sees
  the warning. Reissue a gift and verify it is debited exactly once.
- [x] **Change hosts with two network seats.** Check H on each
  recovery form with two bots. Verify the same local sides, new host
  and bot assignments. Compare both saves to an uninterrupted game.
- [x] **Reopen a stopped match.** Use R and the Recovery Setup button
  after exporting. Verify that both peers review the original slots
  and resume the agreed checkpoint only after confirming.
- [x] **Recover from a seat conflict.** Race guests for one seat.
  Check that Escape expires the old list, a cancelled query leaves
  it expired and Refresh offers the new slot without claiming it.
- [x] **Use both IP families.** Check address entry, copied host
  invites and the last guest seat over both loopback families.
  Compare opening and first-turn saves to an independent local game.
- [x] **Join a smaller game.** Start with local P3, fetch a two-seat
  host, check the free seat and join. A still-valid local preference
  must survive fetching a different host.
- [x] **Separate bots from guest arrivals.** Verify host counts and
  fetched roles alongside a manual join with unknown guest roles.
- [x] **Copy a waiting host's invite.** Test the listener address with
  scaled clicks and Ctrl+C or Command+C. Unbound, wildcard, full
  and failed hosts have no Copy action.
- [ ] **In-game HUD.** Compare [bar controls](../src/panels.cpp#L506),
  [map, selection and production panels](../src/gameinterface.cpp#L754)
  and [command buttons](../src/selectedtext.cpp#L660) against the Rust
  command grid and in-game menu. Single-selection portraits, tooltips and
  four cursor families are wired. The dock includes map and panel icons,
  blocked purchases with explanations and production progress. Tests
  cover board boundaries and portrait toggling at five sizes. Check
  fog, secondary controls and usability on native desktops.
- [x] **Cover replay navigation.** The [observer panel](src/display/interface/watch.rs)
  supports the viewer, camera, turn and tick controls through the game menu.
  Profiles remember display choices. Resume can filter and sort files.
- [x] **Name a local save and recall groups by mouse.** [Save As](src/display/interface/save.rs)
  accepts keyboard labels and preserves existing files. The [group strip](src/display/interface/groups.rs)
  exposes all ten slots and keeps vacant slots available as shortcuts.
- [x] **Find units beyond the viewport.** [Menu tabs](src/display/interface/selection/roster.rs)
  show owned vehicles and buildings by layer. Check health, positions,
  paging, centering and cancel with pending orders.
- [x] **Compare saved factory designs.** Hover Default or Alt on an idle
  mixed factory. Only the unlocked alternative accepts the switch.
- [x] **Review a finished replay.** From Home, dismiss the report,
  rewind a tick or turn and choose Latest. Check that a recording
  without a result can still offer Review and Leave.
- [x] **Filter vehicles in view.** [Selection controls](src/display/interface/filters.rs)
  can center once or select by mobility or armament. Shift adds matches.
- [x] **Keep disabled labels inside the frame.** Check Cancel One and
  Show Rally against all three installed schemes at three scales. The
  full button still accepts hover and eligible right-click refunds.
- [x] **Keep active labels inside the frame.** Check the vehicle, guard
  and pause buttons with all three schemes at three scales. Narrow
  buttons keep a smaller margin for their sign.
- [x] **Refund by product.** Right-click a paid product with a refund hint.
  Mixed factories keep courier and vehicle cancellations separate.
- [x] **Inspect every selected vehicle.** For groups over 24, use Prev and
  Next to reach later members. Shift-click removes just that member.
  [The test](src/display/interface/selection.rs) exercises page boundaries
  and verifies that the game state and queued orders are unchanged.
- [x] **Distinguish long save names.** Compare the age and size on each
  row. Hover a similar name and confirm the selected Open target stays
  put. The warning about a changed file takes precedence over previews.
- [x] **Refresh Resume.** F5 keeps the selected path through a reorder.
  A rolling save replaced between clicks requires a fresh Open when
  its metadata changes. The decoder uses the checked file handle.
- [x] **Browse lists by wheel or trackpad.** The [desktop check](src/display/browser/home/desktop.rs)
  scrolls the map list, cancels and compares the launched game to the
  original preview. Resume also supports double-clicking a row.
- [x] **Preview the budget.** Hover credits to see reservations and a net
  refund. Test a remote plant shutdown and restart before advancing.
- [x] **Explain the bottom bar.** [Hover hints](src/display/interface/strip_hints.rs)
  follow the current map, panel, speed and replay controls.
- [x] **Keep HUD settings across launches.** Check old player profiles,
  saved marker and health modes, hidden compass input and the error
  banner at minimum size. In-game changes stay local to the match.
- [x] **Use the layer and views icons.** Switch layers with a crossing
  queued, open Views, then dismiss it. Check the pause state and orders.
- [x] **Show network help.** Verify the F1 basics page replaces
  bookmarks, local speeds and Save As with disconnect recovery.
  Home users get R and H. Direct launches get the restart instructions.
- [x] **Page through F1.** Test Tab and the page button at different
  scales, with orders pending. Check all three installed skins and
  the shorter fallback page. Try the Views shortcuts in the menu.
- [x] **Inspect a harvest route.** Try R and Shift+R with a queued
  order, undo it and check both actions again. Disable the chosen
  refinery and verify that the loaded carrier's line follows power.
- [x] **Browse the match menu.** Tab and Shift+Tab cycle all four
  tabs. Page Up, Page Down and the wheel navigate long lists. Check
  that cancelled trackpad gestures leave the page unchanged.
- [x] **Choose health and shield bars.** Check a damaged vehicle at
  close and distant zoom. The two persistent modes only add bars on
  the viewer's side. Check the Off setting with ammo and clean frames.
- [x] **Keep ten camera views per layer.** Use Save, Replace and Go To
  under Views. Check Alt+0 and both brackets, then return to the same
  control group and undo a pending order.
- [x] **Choose team gifts.** Try Shift+G and Shift-click. Check the
  recipient with T and send with G after ordering a building. Confirm
  the remainder and undo the transfer.
- [x] **Inspect multiple queues.** Choose Production beside Buildings.
  Check tick progress, planned slots and power against the selected site.
  Click a row to recenter, then undo the last order.
- [x] **Change order markers.** Cycle Ctrl+O and use the options row.
  Check a deselected route and a factory flag, both under fog, on the
  tactical map and minimap. Check a long route at maximum zoom.
- [x] **Revisit visible combat.** Check F3, then Shift+F3 through three
  distinct alerts. Verify that a tile lost to fog stays off the list
  when the scout returns.
- [x] **Pick a factory symbol.** Rotate the perspective view 45 degrees,
  switch to symbols and click the right stack. Test an attack and then
  a Shift move over the same ground at the edge of sight.
- [x] **Find a rally point.** Try R and Show Rally after setting a
  factory destination. Clear it, undo, then check the button after
  confirmation. The builder's R still places a refinery.
- [x] **Rotate the camera continuously.** Drag with Shift and the
  middle button in perspective. Check turning while following a unit,
  the trackpad direction and the north reset.
- [x] **Change view and audio in play.** [Options](src/display/interface/options.rs)
  returns to the match menu and keeps the previous pause state. Verify
  the same shortcuts in the game and inside the menu.
- [x] **Compare final standings.** The [report](src/display/scene/results.rs)
  has Standings, Forces and Economy tabs. Verify all three with the
  16-player fixture, signed gifts and finished replay checks.
- [ ] **Secondary pages.** Compare [save and replay browsing](../src/savedialog.cpp),
  [display options](../port/runtime/optionpages.cpp) and
  [results](../src/statistics.cpp) against the existing Rust screens. Keep saved
  settings locked and positions hidden until a seat is chosen. Preserve
  existing tutorial and campaign pickers. Defer remaining campaign, editor,
  video and mod-management screens until after skirmish play is covered.
