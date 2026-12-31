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
- [ ] **Check individual page details.** Match [page selection](../src/panels.cpp#L263)
  during transitions between local, network and waiting-room views, then
  verify the native window round trip on all three operating systems.

## 2. Make skirmish setup self-contained

- [x] **Combine map selection and details.** The [list](src/display/browser/setup/maps.rs)
  previews the highlighted terrain and shows dimensions, tileset, starts,
  eligible players and total ore. Cancel preserves the original preview.
  Keep actual placements and ore markers out of the list.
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
- [x] **Check launch and return.** The [menu tests](src/display/browser/home/tests.rs)
  compare Mare Nectaris with 16 builders, fog and seed 2510 against the
  direct Rust opening. The Aegean Sea path tests leaving and keeping the
  previous setup for a rematch.

## 3. Follow through in related screens

- [ ] **Multiplayer.** The [C++ port](../port/net/pages.cpp) has copyable
  invites. Rust's [network form](src/display/browser/setup/network.rs)
  takes an address and can fetch host settings. Support a shareable Rust
  connection string. Show open and occupied seats, retry a stale claim,
  and verify a cross-platform join produces matching tick hashes.
- [ ] **In-game HUD.** Compare [bar controls](../src/panels.cpp#L506),
  [map, selection and production panels](../src/gameinterface.cpp#L754)
  and [command buttons](../src/selectedtext.cpp#L660) against the Rust
  command grid and in-game menu. Single-selection portraits, tooltips and
  four cursor families are wired. Check disabled commands, icon coverage
  and fog. At 1024×768 and 1920×1080, clicks
  on controls must never issue board orders.
- [ ] **Secondary pages.** Compare [save and replay browsing](../src/savedialog.cpp),
  [display options](../port/runtime/optionpages.cpp) and
  [results](../src/statistics.cpp) against the existing Rust screens. Keep saved
  settings locked and positions hidden until a seat is chosen. Preserve
  existing tutorial and campaign pickers. Defer remaining campaign, editor,
  video and mod-management screens until after skirmish play is covered.
