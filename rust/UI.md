# Main menu and skirmish UI checklist

This is a proposed work order based on the C++ and Rust sources at rules 153.
Each box describes a player-visible check. The first milestone is a round trip
from the main menu through a local skirmish and back in one window.

## 1. Make the front end navigable

- [ ] **Add a home page.** C++ routes pages through
  [menu_page_procedure](../src/panels.cpp#L1017). Rust currently prints
  [help without arguments](src/main.rs#L872) and opens a specific
  [picker](src/display/browser.rs#L1074) from launch options. Provide a
  graphical entry to Skirmish, Multiplayer, Missions, Resume and Settings.
  Reach each available page by keyboard and mouse. Back restores focus,
  Quit asks for confirmation and direct CLI launches still work.
- [ ] **Connect player selection.** Follow the [C++ input sequence](../tools/replay.py#L436)
  from S through a player name to setup. Persist the local name and preferred
  interface scheme across restarts. [C++ profiles](../src/profiles.cpp#L577)
  default to EDsolid for skirmish. Changing the skin must leave the chosen
  faction, team and simulation seed untouched.
- [ ] **Use installed page artwork.** Compare [page images](../src/panels.cpp#L263)
  with Rust's centered [picker](src/display/browser.rs#L613). Resolve
  `Interface\Bkg00.tex` and the page-specific backgrounds from local archives,
  including updates. Use the dialog skins in `Interface.wd` for controls.
  Test a missing background and an absent installation. The menu must stay
  legible and built-in maps must remain playable.

## 2. Make skirmish setup self-contained

- [ ] **Combine map selection and details.** C++ [lists public maps](../src/setuplists.cpp#L205)
  and [updates tileset, size and resources](../src/setuppage.cpp#L108).
  Rust separates the [paged list](src/display/browser/setup/maps.rs) and
  [start preview](src/display/browser/setup/preview.rs). Show details for
  the highlighted row before applying it, including dimensions, available
  starts and a clearly labelled ore total. Keep mission identity separate
  from localized names. Escape restores the previous map and team settings.
- [ ] **Expose starting conditions.** C++ [game types](../src/setuppage.cpp#L157)
  supply script-defined choices. Rust's [setup](src/display/browser/setup.rs)
  starts with stock, builder or placement rules selected at launch. Allow
  switching supported rules in the window. Recompute eligible maps, actual
  starts and factory choices. Explain unavailable combinations and block
  immediate draws. Never substitute a different ruleset silently.
- [ ] **Show each seat.** [C++](../src/gamesetup.cpp#L321) assigns the local
  player and a computer, with race controls subject to map rules. Its
  [setup limit](../src/gamesetup.h#L324) is 15. Keep Rust's 16 seats.
  Show controller, team, start marker and supported faction or fixed map
  assignment together. Verify P0 and P15 retain their independent factory
  choices after changing focus and returning from the design list.
- [ ] **Check launch and return.** Extend [map tests](src/display/browser/setup/map_tests.rs)
  with Mare Nectaris, 16 builders, fog and seed 2510. Compare the opening
  save with a direct Rust launch. Cancel produces no recording. Finishing
  or leaving a local match returns to the selected setup.

## 3. Follow through in related screens

- [ ] **Multiplayer.** The [C++ port](../port/net/pages.cpp) has copyable
  invites. Rust's [network form](src/display/browser/setup/network.rs)
  takes an address and can fetch host settings. Support a shareable Rust
  connection string. Show open and occupied seats, retry a stale claim,
  and verify a cross-platform join produces matching tick hashes.
- [ ] **In-game HUD.** Compare [bar controls](../src/panels.cpp#L506),
  [map, selection and production panels](../src/gameinterface.cpp#L754)
  and [command buttons](../src/selectedtext.cpp#L660) against the Rust
  command grid and in-game menu. Check selection changes, queued orders,
  disabled commands, tooltips and fog. At 1024×768 and 1920×1080, clicks
  on controls must never issue board orders.
- [ ] **Secondary pages.** Connect [save and replay browsing](../src/savedialog.cpp),
  [display options](../port/runtime/optionpages.cpp) and
  [results](../src/statistics.cpp) to the same navigation. Keep saved
  settings locked and positions hidden until a seat is chosen. Preserve
  existing tutorial and campaign pickers. Defer remaining campaign, editor,
  video and mod-management screens until after skirmish play is covered.
