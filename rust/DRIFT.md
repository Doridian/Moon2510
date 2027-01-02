# Where Rust and C++ behave differently

Reviewed 31 December 2026 against [C++ main at 22fd7c3b](https://github.com/Doridian/Moon2510/tree/22fd7c3b)
and [Rust on rust-port](https://github.com/Doridian/Moon2510/tree/rust-port/rust),
simulation rules 155. The Rust branch includes this revision via merge `6407f9e3`.

The target is deterministic play among Rust machines across operating
systems. C++ is a reference for behavior. Cross-client connections,
identical C++ tick counts and loading C++ saves are outside that target.
Keep [C++ bug reports in #266](https://github.com/Doridian/Moon2510/issues/266).
A difference alone does not establish a defect in either client.

## Haze over unseen ground at rules 155

On installed maps Rust fades into a pale haze as C++ does. Its shape comes
from the four-tile sight cells the player has seen, never from the terrain
or units behind it. The colour follows the hour. Built-in maps and tunnels
keep the dark edge.

## Bots selling spent buildings at rules 155

A Rust builder bot that can neither fight nor earn sells buildings it no
longer needs to pay for a last vehicle. It keeps the factory and its power.

## Ion targets at rules 155

[C++ guns on buildings](../src/weapon.cpp#L1028) with ion ammunition skip
disabled units when they look for a target. Rust applies this to every
automatic ion shot and also skips targets without electronics, whose
shields are all an ion gun could drain. Ordered attacks are unchanged.

## Empty vehicles and interrupted guards at rules 154

An attack-move or patrol holds for a target in range only while the
vehicle has something to fire. Without rounds it travels on. A guard that
makes room for an ally is treated like one given an order, so the unused
firing time of its beam leaves the reload. Earlier Rust rules did neither.
C++ was not compared for these two cases.

## Bot patrols at rules 154

A Rust bot patrols with any fighting vehicle that has nothing left to
explore within reach, in builder games too. Each patrol row is visited at
both ends. Bots still never read hidden positions.

## Input during a network turn at rules 154

Rust holds clicks and keys that arrive while a turn is being exchanged and
applies them to the confirmed state in their original order. Enter, Space,
F8, F11, open dialogs and leaving act at once. A failed turn drops what
was held.

## Network reference at rules 153

Rust F1 lists local speeds and bookmarks only for local skirmishes.
During network play it lists recovery controls. Opening the guide
leaves the match running. The [C++ normal speed command](../src/orders.cpp#L586)
can request a multiplayer speed change. Rust still fixes network speed.

## Recovery host change at rules 153

The Rust recovery form can switch the host between two known network
peers and transfer bot assignments. This requires both players to
choose H after exporting from Home. The action is unavailable when
other seats could belong to either bots or connected players. The
original manual host and slot controls remain available. After connecting,
the Rust HUD reports a lost turn on the peer that rolled back. Failed
orders remain discarded until explicitly reissued. A Rust recovery
filename can suggest a player. Neither the simulation nor the connection
uses that suggestion to assign a seat.

## HUD preferences at rules 153

Like the [C++ compass preference](../src/options.cpp#L1171), Rust can
hide the compass. The same switch releases its hit area. In Rust,
Home settings persist in version 4 of the local profile file. Older
files remain readable. Health bar and order marker modes stay local
to each machine, including when playing back a recording.

## Layer and view icons at rules 153

The [C++ bar](../src/panels.cpp#L575) uses looks 26 and 29 for tunnels
and other views. Rust uses the same installed icons. The layer control
shares the L shortcut on maps with tunnels. Views opens the current
layer's camera slots in manual skirmishes. C++ can show multiple views
at once. Rust keeps a single active camera.

## Guest admission at rules 153

After a failed join from a fetched preview, Rust discards the old seat
list. F on the failure screen requests fresh settings. The player still
confirms the new slot before joining. A cancellation during an active
join returns to the original form. Manual recovery has no Fetch button.

## Shortcut guide at rules 153

Rust lists its own bindings in the F1 overlay. Tab changes the page
while the guide is open. A local match stays paused after closing it.
Network turns can still arrive. Saving a camera slot in Menu → Views
leaves the menu open. Recalling an occupied slot closes it.

## Transport camera at rules 153

[C++ transport controls](../src/gamekeys.cpp#L549) look through the
selection for a transporter. Rust requires a single selected harvester
and also previews queued orders. The delivery shortcut follows the
mine's chosen refinery, preferring one with power. If none have power
the marker still identifies the building selected by the simulation.
A regular collector with several eligible factories has no fixed
destination to show. Both maps keep the ordered source visible then.

## Fog height in perspective at rules 153

Rust projects missing terrain using a local height estimate. The
previous constant plane could obscure visible units on low ground.
The new estimate starts from explored corners, including known bridge
decks. Unseen land and water heights do not influence the camera,
drawing or picking. This changes no line of sight or simulation rules.

## Roster navigation at rules 153

[C++ panel commands](../src/gamekeys.cpp#L1105) cycle pages and scroll
the panel. Rust uses Tab, Shift+Tab and Page Up or Down inside the
match menu. Wheel input over the roster changes at most one page per
event. The speed keys keep their usual meaning outside the menu.

## Hull and shield bars at rules 153

C++ tracks [separate hull and shield switches](../src/pages.h#L273).
Rust uses one match-local setting for both. The default shows them
during selection, inspection and recent damage. The options for
permanent or damaged bars only add information for your own side.
The team tag and ammunition remain independent.

## Ten camera positions at rules 153

[C++ kept views](../src/gamekeys.cpp#L496) store the layer with the
view. Rust provides ten independent slots on each layer. Recall keeps
the active layer and the selection. The bracket shortcuts refer to
the first two slots and still switch viewers during replay.

## Choosing a team gift at rules 153

The [C++ gift dialog](../src/allies.cpp#L737) offers four amounts.
Rust keeps its 100-credit default and adds the larger choices on
Shift+G. G sends up to the current preset, accounting for purchases
and refunds already planned. Presets are local interface state.

## Shared-save terrain sources at rules 153

Rust's command-line guest now follows the multiplayer form when the
same saved standard skirmish uses a mission on one computer and a
loose landscape on the other. The host shares no path. Terrain and
the complete starting state still have to agree. Fresh settings,
construction and placed-unit checks are unchanged.

## Production overview at rules 153

Rust groups production sites on a third tab in the match menu. It
uses the local player's displayed layer and a shared queue preview
with the dock. The row opens the site for individual commands. There
is no automatic spending or shared queue across sites.

## Showing orders at rules 153

[C++](../src/marks.cpp#L1269) has distinct switches for order visibility
and showing all orders. Rust combines these into a single match setting.
The default includes pending gestures after deselection. All shows the
viewer's units on this layer and filters enemy targets through fog. Off
hides markers on the board and minimap, leaving unit details available.

## Reviewing combat at rules 153

[C++](../src/gamekeys.cpp#L419) cycles the player's three recent event
positions. Rust keeps three distinct minimap combat alerts on the
displayed layer. F3 returns to the latest and Shift+F3 cycles older
locations. Each expires after 60 ticks or as soon as it leaves sight.

## Picking a factory in perspective at rules 153

Rust uses an upright symbol when F10 is active or a model is unavailable.
You can target the visible factory symbol over empty ground. Shift still
forces a terrain move. This correction is specific to Rust's fallback art.
Mesh selection continues to use the projected footprint.

## Viewing a production destination at rules 153

The [C++ camera command](../src/gamekeys.cpp#L399) also handles supply,
transport, teleport and tunnel exits. Rust offers R and Show Rally for
a single owned skirmish producer with an explicit point. The local
preview follows pending changes, even before the next shared turn.

## Camera gestures at rules 153

Rust allows free rotation on the perspective surface with Shift and
a middle drag or a native trackpad twist. This is a local control
choice alongside the existing 15-degree turns. Tunnels stay overhead.
The angle and gesture are absent from the command stream and save.

## Money and power in the skirmish dock at rules 153

Rust combines the [C++ money and energy tips](../src/panels.cpp#L606)
in one readout. Its power totals and earned ore follow the displayed
tick. A pending reservation or refund updates the spendable balance.
A factory previews its local power supply after the player's planned
switches. Opponent commands and future turn outcomes remain unknown.

## Finding another skirmish map at rules 153

Rust lets a player explicitly search the local archive after a draw
at setup or a land-route warning. The search uses the actual opening
and the existing advisory. It changes no default map, start position
or launch rule. The C++ map picker remains independent. An opening
without a warning can still lead to a stalemate.

## Perspective effects and the Resume list at rules 153

Rust keeps a split aircraft and ground contact selectable on one tile.
Projectile motion, tracks and wakes follow projected map coordinates.
These are client-side effects and do not affect hit tests in the simulation.
The [C++ save list](../src/savedialog.cpp#L414) shows title and time.
Rust displays local file metadata and checks size and timestamp again
when opening the selection. A change returns the user to the list.

## Waiting rooms and combat lighting at rules 153

The [C++ lobby](../src/setupnetwork.cpp#L991) distinguishes computer
assignments and human readiness. Rust still starts automatically after
admission. Only the host displays current arrivals. A fetched guest
can identify bot slots. A manual join leaves unknown roles unclaimed.

Rust projects short-lived lights onto visible terrain, including
at rotated fog boundaries. The sprite barrel follows the same rotation
as its flash. The [C++ weapon](../src/weapon.cpp#L2034) uses its own
muzzle position. These changes affect presentation only.

## Browsing owned units at rules 153

The [C++ panel tabs](../src/gamekeys.cpp#L1103) have Rust counterparts
in the installed skirmish menu. Rust lists ten owned units at a time
on the current layer, ordered by ID. Selecting one centers at the
displayed tick. N and Shift+N cycle forward and back from the current
selection. [C++](../src/gamekeys.cpp#L535) keeps a separate index per
level. Rust I and Shift+I remain the shortcuts for idle vehicles.

## Comparing factory designs at rules 153

The Rust factory dock offers the two saved products in a mixed builder
match. Hover either button to compare its combat profile with the other.
Changing the product affects future production for that owner. Existing
vehicles retain their design. This covers a smaller set of choices than
the [C++ parts editor](../src/designparts.cpp#L959). The comparison
works from a save without loading external parameters.

## Review after playback at rules 153

Rust Home keeps the [replay window](src/display/review.rs) open after
checking the terminator and rejecting trailing bytes. The viewer can
revisit retained turns while the confirmed session stays fixed. This
is a Rust replay feature. A turn limit, a separate file scan or an
unverified final frame cannot unlock a Home report. Direct playback
still exits when finished. No recording format or simulation change.

## Skirmish vehicle filters and cancellation at rules 153

Rust maps the [visible selection commands](../src/gamekeys.cpp#L1081)
to projected vehicle centers on the current layer. Armed and unarmed
use the same distinction as the terminal. Aircraft retain their class
while landed. Centering uses the first owned selection at its displayed
position. The camera does not follow subsequent movement.

The [C++ queue controls](../src/pages.cpp#L2828) let the player right-click
to cancel. In Rust a right-click uses the existing X action only when
the displayed queue and pending orders match that product. The confirmed
turn still decides whether the order has already launched.
Rust used to apply an accepted refund to the earlier displayed queue.
A launch between that frame and the confirmed tick could leave a second
refund lit and reverse the next Auto command. The plan now starts at
the confirmed queue for a site with an accepted edit. Pending display
progress never carries over to a new head.

## Large group selection at rules 153

Rust used to show only the first 24 vehicles in the selection panel.
It now shows 24 per page, in stable unit order. Paging changes which
members can be clicked. Orders still target the whole selection and
no page number is written to saves or sent to peers.

## List navigation and dock hints at rules 153

Double-clicking a Resume row opens the file as in [the C++ dialog](../src/savedialog.cpp#L237).
Rust requires the same row within 400 ms and less than five logical pixels
of motion. Wheel input moves the highlight without wrapping or confirming.
Keyboard arrows still wrap in the map list. Rust uses its own text for
[bar controls](../src/panels.cpp#L506), including Step and Latest.

## Host invites and input corrections at rules 153

The [C++ lobby](../port/net/pages.cpp) offers a session invite. Rust
copies an IPv4 or IPv6 endpoint for manual TCP admission. In the waiting room
the address comes from the bound socket and copying never refreshes
the roster or starts a guest. Clipboard failures leave admission running.

Fixed three Rust input differences. Escape cancels pending placement
before leaving. A queued power change affects diagnostic production
clicks and labels together. Latest works with a mouse when reviewing
the last verified turn of a limited replay.

## Post-match report at rules 153

Rust draws final standings and comparisons for the counters already
in the confirmed state. Forces counts survivors and paid orders.
Economy shows income, net gifts, net spending and remaining credits.
The C++ [statistics pages](../src/statisticspages.cpp) have different
categories. Rust does not infer destroyed units from survivors or
reconstruct history from the last frame.

## Match options at rules 153

Rust has a subset of the C++ [options](../port/runtime/optionpages.cpp).
In-game changes leave the saved player profile alone. Volume affects
the local effects mix, including pending sounds. Muting keeps consuming
cues. Exported audio and network turns are unaffected. No music or
speech controls are exposed.

## Local saves and control groups at rules 153

Rust creates new saves in the working directory. The C++ [save dialog](../src/savedialog.cpp)
has a different file browser. Rust labels are short ASCII names and the
player and tick remain in the filename. Repeated labels never replace
an earlier file. Recovery export retains F7 on a disconnected peer.
Group buttons are contextual and the assignments stay local to the client.

## Portrait interaction and scrolling at rules 153

The [C++ portrait](../src/selectedpage.cpp#L445) switches between a
rotating model and stats. Rust toggles a fixed pose and a stats card.
Weapon damage is rated per mount before armor. C++ can sum expected
damage over 20 ticks. Missing models show the stats directly.

[Edge movement](../src/gameinterface.cpp#L2008) in C++ activates at the
outer pixel of the screen. Rust uses a four-pixel logical zone at the
board boundary and excludes the dock. It is opt-in and runs entirely
on the client, including while play is paused.

## Returning to multiplayer setup at rules 153

Rust allows a home-menu network game to return to the same form.
An active exchange must finish before a disconnect is confirmed. Rust
preserves the previous setup and expires the last guest seat offer.
Recovery needs an explicit export. After a Home match, R on the
confirmation screen keeps the exported bytes and opens setup with
the previous endpoint and slots. This drops the old seat preview and
any unconfirmed orders. Direct launches retain their previous exit
behavior. There is no change to the network protocol.

## Display preferences and recordings at rules 153

Rust reads its own bounded profile format. The display choices control
the initial local camera, models, map, panel, command tips and pointer.
Fullscreen is a live F11 toggle. The C++ video mode, filtering, texture
detail and audio mixers do not have matching settings pages yet.

Resume lists the three Rust file types together, with filters, file
sizes, relative ages and sorting. Age comes from the filesystem. The
[C++ dialog](../src/savedialog.cpp#L653) reads time from the save.
Rust reads no match or replay data until
Open. The observer panel steps through verified Rust frames only.
Switching viewers resets selection and recomputes fogged poses. Bot
viewing keeps the original player. The menu can keep a completed game
open and reports final standings only on a verified result.

## Order controls, roster and artwork at rules 153

C++ uses [text commands](../src/selectedtext.cpp#L716) and dedicated
[bar looks](../src/panels.cpp#L540). The Rust dock uses looks 26 through 29
for tunnels, map, panel and views, plus text with keyboard shortcuts in a fixed
grid. Purchase and construction hints account for planned costs and
power changes. Final validation stays with the order handler. A short
drag from the board cannot activate a bar control on release. The
compass reserves a fixed square while visible, even on inclined terrain.

A guest can pick from the last fetched list of open seats. Admission
still checks the host's current roster. Rust uses explicit refresh.
[Main #272](https://github.com/Doridian/Moon2510/pull/272) added unit art,
materials and review tools without changing C++ simulation or UI.
Generated draft packs are separate from the default installation.

## Setup choices and invites at rules 153

Rust supports three initial conditions on installed terrain. The page
does not load C++ game type scripts. The roster reports the faction
assigned by the map or recipe. It cannot change faction or move spawn
points. The spectator choice runs bots locally. Selecting a controller
leaves map state, teams, designs and peer protocol unchanged.

The network form shares a numeric IPv4 or IPv6 endpoint. It does not import
C++ invites or determine an external address. Pasting clears fetched
settings and never initiates a connection. A wildcard can be used to
listen but cannot identify the host to a guest.

## Selection portrait and cursor at rules 153

The Rust selection panel now renders the owned model in a fixed view
using the displayed damage, construction and factory state. It reuses
the local battlefield mesh. It lacks C++ portrait interaction and some
animated presentation. The text grid shows a tooltip immediately on hover.
It uses only the normal, move, blocked and attack cursor families.
Hardware cursor animation follows local window redraws. Platform scaling
and animation at idle can differ. No pointer hints test hidden units.

## Front end at rules 153

The new `menu WDFILES` command opens the [game menu](README.md#game-menu).
The Rust profile file stores local names and preferences only. It has
eight slots, limited characters, and its own format. It does not import
C++ profiles or send names across the network. The current directory
supplies Rust saves, recordings and recovery files. Changing the name of
an F8 save can lose the controller hint. The saved world is unaffected.

Main menu and setup frames use the installed interface textures. Text
uses fontdue and local Arial Bold or Liberation Sans Bold where available.
Differences from the C++ windows include font hinting, keyboard assignments,
panel sizes, mission selection, network invites and settings. The campaign
picker retains the previous presentation. Local matches opened from the
menu return to setup on confirmation. Network clients and direct launches
keep their earlier exit path.

## Installed interface at rules 153

The [C++ panel code](../src/panels.cpp) and [game interface](../src/gameinterface.cpp)
place the minimap and selection controls above the bottom strip. Rust now
uses this layout for manual installed skirmishes. Local faction dialog
frames and the compass come from the installation. The command grid still
uses text, fixed logical sizes and Rust shortcuts. Group details page through
24 members at a time. The Production tab lists owned queues.
More command icons remain open. The offline
menu restores the prior running state on dismissal. Online it leaves the
turn clock alone. See [UI.md](UI.md) for checks and scope.

## Perspective surface at rules 153

The installed surface uses a fixed pitch with 15-degree rotation
steps. Terrain, bridges, shadows and hulls share depth. The overhead
camera is still available. The model projection fits each hull to its
tactical footprint. Terrain depth includes a small allowance to keep
vehicles on slopes from sinking below the surface. Status markers
and attack effects can still appear over a ridge. These are local
presentation choices. The simulation decides line of sight.

Scales, shadows, lighting, water and the HUD still differ from the
C++ renderer. Tunnels use the overhead view. On a map with factories
and no opening combat vehicles, the camera can open on a ground
factory so a player can train a vehicle immediately.

## Factory assignments through slot 15 at rules 153

Setup can now assign any of the 16 installed builder slots the default
ED vehicle or one alternate. Only mixed starts allow players to
[switch designs](src/world/design.rs) during play.
The [host preview](src/peer/settings.rs) carries the
opening assignment in the last two bytes of its 68-byte reply. Zero
means everyone starts with the same design. A loaded match can have
different active designs after players switch products. Both the
opening assignment and subsequent switches survive a host change.
All matches require TCP protocol 11.

## Sixteen builders at rules 152

[Installed construction games](src/skirmish/builders/installed.rs) can
start up to 16 ED builders on one connected region near ore. They use
mission markers as preferences and perimeter positions for extra slots.
Mare Nectaris has five markers and fits all 16. This replaces the
mission roster and scripts. Basin retains its four-player limit.
At this revision, games above four players share a factory design.

The [draw check](src/world/construction/funding.rs) tries every funding
order for up to three potential mining routes on a team. For more routes
it checks that a first route is affordable and counts each deposit once,
but estimates later costs optimistically. A team that cannot actually
afford the whole sequence can keep the game running after combat stops.

## Separated placement bases at rules 151

The first two Aegean Sea seats have only land vehicles for combat.
Unarmed couriers can still fly into enemy defenses. Rust warns in
setup and the terminal and leaves the decision to the players. This
is a limitation of the available factory designs. No change to the
archived movement values, owner ordering or victory conditions.

[The check](src/world/islands.rs) expands every team to the full dry
regions of its units and possible factory exits. It uses bounding
rectangles and the longest promoted weapon reach. Overlap leaves the
result inconclusive. An armed aircraft or hovercraft, including a
possible factory product, suppresses the warning.

## Public bot harvesting at rules 151

A host bot on a public map with factory profiles can now assign one
unarmed ground worker to a visible deposit. The planner checks both
legs through explored terrain and preserves existing harvest orders.
It uses the ordinary player command. It does not build mines or run
a faction-specific refinery network. This is the existing skirmish
rule of one credit per unit delivered to a ground factory. The host
records the order, so replay clients do not repeat the planning step.

## Starting vehicle ammunition at rules 151

The [C++ weapon](../src/weapon.cpp#L1658-L1676) spends the configured
round count when it fires. Rust now charges that cost per mount on
27 more public placements. The 15 on Mare Nectaris and 12 on Mare
Vaporum cover five supported combinations of hull and weapon across
both parameter versions. The other 13 armed vehicles in the public archive survey
use self-replenishing magazines. A depot alone cannot dispatch an
aircraft. Neither map has a working courier production chain.

Rust synchronizes identical launchers on a single path and resolves
armor separately per round. A linked group can destroy at most one
unit per volley. Deliveries require enough cargo for all barrels to
fire together. The archive roster binds the presence and capacity of
these magazines. A standalone generic profile can also represent a
custom unit without one. Campaign and builder rules are unchanged.

## Takeover routing at rules 150

A Rust bot routes idle public couriers using the same visible landing
search as the two clients. Only the host submits those moves. Empty
guns take priority over partial magazines for dispatch. Once landed,
every courier still follows the local service rules below. A bot can
restore power to a center for an inherited aircraft. It makes no new
courier purchases and maintains no persistent request queue.

## Vehicle ammunition at rules 150

The [C++ weapon](../src/weapon.cpp#L1668-L1677) signals low ammunition
at half capacity and asks for a refill when it cannot pay for the
next shot. Rust accepts a delivery after any expenditure. The owner
positions a courier manually. Only supported public factory launches
carry the new 60 or 100 round magazines. Preplaced vehicles retain
their previous behavior. A single UCS or LC gun spends the same rounds
against either target class. Movement interrupts service, including
the arrival tick. Firing does not. Refills preserve rank and cooldown.

A [C++ queue finding in #266](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8241189169)
describes how returning a partial shipment can enqueue a second request
for the same recipient. This is a source trace awaiting runtime confirmation.
Rust rechecks the remaining deficit at delivery time.

## Public deliveries at rules 149

[C++ supply centers](../src/building.cpp#L3090) dispatch an idle
courier against a list of requests. The Rust player chooses where to
land. Each grounded courier checks its own side's sites within two
tiles, nearest first with ID ties. A defense with room takes priority
over a depot. The [C++ service sequence](../src/supply.cpp#L467)
includes turns and animations. Rust counts 40 uninterrupted powered
ticks to load and 30 stationary ticks to deliver.

The supported rounds are free and weigh one. Rust treats cargo as a
shared stock and replenishes synchronized guns in complete volleys.
The ED heavy cannon gets first claim, then its paired guns. The
[C++ loader](../src/buildingloads.cpp#L154) reserves ammunition for
individual mounts. Rust keeps accumulated refills per barrel to
validate cooldowns and projectiles even after an aircraft is lost.
Campaign couriers still use their mission-specific rules.

## Public courier production at rules 148

The [C++ factory filter](../src/building.cpp#L604) routes unarmed
couriers to bases or LC factories. Rust now reads the ED and UCS bases
on Aegean Sea as airfields. They draw 50 power each and accept courier
orders only. They do not receive ore. The four LC factories accept
either a vehicle queue or one courier. Mixed queues, other aircraft
and the [dispatch loop](../src/building.cpp#L3090) remain open.

The [courier catalog](src/parameters/airfield.rs) checks 500 cargo
space and the installed price and build time. Update 21 raised the price
from 400 to 800. Opening funds stay at 600. Unlike the C++ progressive
charge, Rust requires the full amount when ordering. The [flight checks](src/world/public_supply.rs)
bind each surviving courier to its producer and launch tick. ED helicopters
spin up before taking off. UCS and LC aircraft rise immediately.

## Production checks at rules 147

Older Rust saves inferred factory launches from the owner's total
spending. Two factories could appear to share work time. Each opening
factory now retains its own counts. A refund clears one payment.
Destruction forfeits outstanding payments, and a destroyed factory
cannot launch on its final tick. This changes the save and replay
checks without changing prices or production timing.

## LC repairs and scenery at rules 146

Public LC sites now use their installed repair rate. As in the
[C++ building tick](../src/buildinggone.cpp#L284), an outage or an
operator turning the site off does not stop hull repair. The existing
16-tick clock still pauses during electronic disablement. Rust omits
the influence modifiers to the [C++ repair rate](../src/unitbase.cpp#L884).

The tactical view draws [trees](src/display/models/foliage.rs) from
public maps as local decoration. Unlike [C++ scenery](../src/scenery.cpp),
these trees have no occupancy or damage state. They yield to sight,
terrain, ore, bridges, construction and moving units. The renderer
uses a hard alpha cutoff and skips shadows for trees. It limits them
to 4,096 sites and 2 MiB within the model budget. Base unit meshes
load first, then trees, optional replacements and damage images.

## Public supply centers at rules 145

Aegean Sea includes all eight supply centers and Mare Nectaris all
four. They reserve land, take damage and draw 50 power. Switching a
center off releases its allocation. Rules 148 added courier production on Aegean Sea.
The [C++ dispatch loop](../src/building.cpp#L3090) looks for an
available courier. A supply center alone does not refill ground
weapons. Direct docking by aircraft also remains open.

The [deployment rules](src/deployment.rs) reserve existing placements
before adding a center and its otherwise unused power sources. On
Mare Nectaris three UCS plants and an LC solar grid now have consumers.
The second LC network still has no supported consumer.

## Idle vehicle fire at rules 144

[C++ target seeking](../src/weapon.cpp#L906) can be set per weapon.
Buildings normally seek targets and vehicle behavior can depend on
scripts. Rust adds one opt-in setting per skirmish player. It applies
to idle ground and naval combatants including later launches, with
no pursuit or flight orders. Idle guards use the same visible targets
and firing checks as a stationary hold. The separate C++ scan timer
and per-mount script switches remain outside this mode.

[Switching off](src/world/firing/beam_test.rs) interrupts automatic
beam pulses while preserving the base reload. Explicit attacks and
patrols continue. An idle unit can still receive movement orders.
Campaigns and tutorials reject this player setting.

## Placed factory footprints at rules 143

The 13 factories on Aegean Sea used to block just one tile. A vehicle
could launch inside the visible building. The [factory masks](src/parameters/production.rs)
now follow the occupied cells of each rotated mesh, including the
asymmetric extension on the UCS model. The simulation needs no graphics
archive. Saves keep one mask per surviving factory, validated against
the owner's faction and checked against the map on rejoining.

Rust still searches the perimeter in a fixed order instead of animating
a designated door. This changes launch positions and can affect survival.
Synthetic factories, tutorial deployments and a later factory of another
faction sharing an owner's first design retain the single-tile fallback.
No mixed-faction factory owner appeared in either Aegean revision.

## Placed factory power at rules 142

The [C++ supplier](../src/building.cpp#L1819) reserves power even for
an idle or paused factory. Rust now validates the installed demand and
allocates it in unit ID order on each owner's grid. This gives the 13
factories priority over the fixed guns on Aegean Sea. All 13 fit
without displacing a powered defense in the opening. A destroyed relay
can strand an otherwise healthy factory. Rust recalculates supply each
tick, so recovery can be faster than the C++ retry timer.

Switching a factory off releases its demand. The saved switch setting,
player production pause and actual blackout are separate. The
[queue](src/world/production.rs) keeps prepaid orders through all three.
Unlike a completed builder site, a deployed factory cannot be sold.
[Draw checks](src/world/placed.rs) consider whether other factories could
be switched off or the sun could return before ruling out a launch.

## ED heavy towers at rules 141

The [three installed mounts](src/parameters/grid.rs) share reach and
reload timing. Rust aims them together. The cannon does 30 damage
against ground targets. Each chain gun does 15 against ground or air.
The [two ammunition counts](src/world/belt.rs) persist separately.
[Replay tests](src/world/grid/heavy_test.rs) exercise liftoff mid-reload,
both depletion orders and switching back to a ground target.
Independent aim, turret rotation and deliveries are still missing.

Aegean Sea now includes 33 EDBHT in mission order among the grid
sites. Four lack power and one previously powered EDBPB at (149, 32)
loses its allocation. The earlier count of 18 omitted artillery sites
missed one player. There are 24, six per player.

## Aircraft and disabled vehicles at rules 140

[Aircraft shadows](src/display/scene/air_shadow.rs) follow altitude and
sun direction on models and fallback symbols. To avoid drawing over
hidden ground or other units, they stay within one tile and disappear
over occupied cells. The [tunnel lighting](src/display/light.rs) is
constant ambient light. Local lamps and full terrain projection remain
open. Neither setting contributes to the match state.

A disabled vehicle used to display the building power warning. Its
[chip](src/display/art/electronics.rs) now distinguishes a temporary
shutdown from permanent damage. The recovery strip uses the longest
possible shutdown for that hull. Only the owner sees this information.

## Public factory products at rules 140

Aegean Sea is the installed public map with deployed factories.
Its four players previously launched synthetic vehicles with random
guns even when the artwork showed real faction designs. The
[deployment](src/deployment.rs) now uses each owner's first surviving
placement at setup to choose one unlocked design by name. There is no
research or design switch on this path. [Snapshots](src/world/snapshot/placed.rs)
keep catalog IDs, resolved combat, production terms, dual targeting
and repair rates after factory loss. The art lookup checks the local
roster before assigning models to later launches.

The [C++ cost calculation](../src/production.cpp#L1025) combines hull
and weapon terms. Rust uses those values but pays at queue time and
refunds cancellations in full. The [C++ factory tick](../src/buildingticks.cpp#L569)
charges progressively and animates doors. Rust waits for an available
dry exit. After leaving the factory, LC hovercraft can cross water.
At rules 140 production was independent of the fixed gun networks. New vehicle
weapons retain the vehicle ammunition rules.

The 600 starting credits are a Rust balance choice for all players on
maps with these production profiles. At 500 the ED player could
not buy either opening design. In the base archives LC can start two
vehicles. In Update 21 its first purchase leaves 200 credits.

## Rank bonuses to range and sight at rules 139

The four installed parameter versions agree on the rank thresholds.
[C++ weapon reach](../src/weapon.cpp#L2376) adds range before applying
the three-quarter multiplier for firing kinds 8 and 17. The
[Rust profile](src/world/range.rs) preserves that scale bit even
when two rank-zero guns have the same reach. Both shared and dedicated
anti-air guns use the bonus. [Active shots](src/world/projectile.rs)
retain base reach and launch rank so that a promotion cannot extend
a projectile already in flight.

[Vision](src/world/vision.rs) applies the sight bonus to the larger
of hull and gun sight before the night penalty. Allies share new
cells on the kill tick. Underground visibility is still fixed. Rust
does not yet apply temporary banner boosts or scripted starting ranks.
No public skirmish placement was found to require either.

## Fixed defense ammunition at rules 138

[Placed defenses](src/world/belt.rs) start with full magazines.
Rust resolves one round per barrel on a successful launch. Identical
barrels share aim, reload and supply. Their counts stay equal.
The [installed profiles](src/parameters/supply.rs) give chain guns 200,
ED cannons 100 and LC short rockets 90 in Update 21 or 100 in earlier
archives. Empty guns drop aim and cannot prevent a draw. Their last
rocket can still decide a match.

[C++ weapons](../src/weapon.cpp#L479) start with a mechanical countdown.
Rust allows immediate opening fire. C++ requests deliveries at half
capacity and on depletion. Its [dispatch logic](../src/building.cpp#L3090)
requires an available courier. Neither supported defense map starts
with one. Rules 145 added the eight Aegean Sea centers and their 50 power
demand each. Rules 149 added manual courier deliveries.
Builder towers retain unlimited ammunition. ED campaign deliveries
and timed self-replenishing weapons have their own rules.

## ED and UCS power networks at rules 137

The [placed grid](src/world/grid/energy.rs) groups surviving generators
and relays by owner and faction. It measures anchor distances using
the longer axis plus half the shorter axis rounded down, as in
[C++ building power](../src/building.cpp#L1213). Plants pool supply
through links of ten tiles for ED or sixteen for UCS. A UCS reactor
needs its original parent anchor and cannot extend coverage itself.
The ED and UCS consumer radii are ten and eight tiles respectively.
A tower in overlapping pools draws from the first connected pool
with room. Rust gives priority by placement ID and rebuilds networks
after casualties. C++ can retain a different order after reconnection.

[Stock defenses](src/parameters/grid.rs) use one ED cannon or one,
three or four identical UCS guns per site. Barrels share aim and
cooldown. Each hit passes through armor separately. Real mesh masks
are checked against the built-in rotations without making art files a
simulation dependency. The owner sees grid status. Fixed placements
have no construction, sale or power controls.

Rules 137 omitted the mixed ED towers and all artillery.
There are eight supply centers on the map but no placed couriers.
At rules 137 Rust omitted the centers and their load and gave towers
unlimited ammunition. These differences can change combat outcomes,
particularly after a power plant is destroyed.

## Preplaced LC defenses at rules 136

[LC placements](src/parameters/lc.rs) support the single rocket tower,
twin rocket tower, twin gun, solar controller, panel and battery.
Use the rotated mask even with no mesh archive. The installed test
compares all orientations with the original mesh headers. Controllers
and batteries occupy two tiles, as do the two twin defenses. Projectiles
start at the firing footprint cell nearest the target anchor. A paired
rocket volley shares one path and resolves two separate hits. A blackout
cannot recall a projectile.

[C++ placement](../src/objectfiles.cpp#L1067) starts batteries full.
The [Rust solar grid](src/world/lc/energy.rs) pools controller slots
per owner, connects panels by ascending unit ID and assumes clear skies.
The C++ map stores individual panel links. Pooling can change which
panels stay active after losing a controller. All supported Aegean Sea
consumers are within range of every original controller. No generation
or stored energy crosses a team boundary. An unpowered tower keeps
its mechanical reload and loses aim.

Update 21 assigns demands of 10, 25 and 15 to LCBNE, LCBGA and LCBDE.
The original archive has zero demand for LCBNE and LCBDE. That changes
all ten guns on Mare Vaporum, which has no controllers. Skip standalone
grid groups whose owners have no supported gun. ED and UCS networks arrived
in rules 137. Artillery and courier deliveries remain open.

## Public skirmish defenses at rules 135

[Deployment](src/deployment.rs) appends small ED and UCS towers to the
previous roster. Keep the same player slots and the same vehicle and
factory IDs. Skip occupied tiles, custom attachments, inactive owners
and hidden missions. The [installed regression](src/deployment/tower_test.rs)
finds 117 EDBST and 124 UCSBST on Aegean Sea, plus six UCSBST on Mare
Vaporum. These records have empty parts lists. Use the integral gun
reference from the matching parameter table and preserve the tower base
angle when reacquiring sight. No mesh files are needed by the simulation.

At rules 135 the LC player on Aegean Sea was missing
solar-powered defenses and the other factions lacked their heavier guns.
External ammunition was unlimited until rules 138.

## Installed ED small towers at rules 134

The [small tower plan](src/parameters/tower.rs) reads EDBST and its
integral EDCCH1 from the installed edition. Its zero power demand follows
[C++ building activation](../src/building.cpp#L1828). Rust allows several
independent construction sites over time, one per constructor at a time.
Removing the plant does not interrupt the gun.

[C++ target acquisition](../src/weapon.cpp#L1004-L1048) has a separate
search timer. Rust reuses attack-move targeting, scans each tick while
idle and breaks distance ties by unit ID. Targets must be hostile and
visible. Towers do not earn vehicle ranks. A moving enemy could later
come into range, so a standoff can still require player action.

These towers are player-built in installed construction skirmishes.
The bots can take over existing towers but do not order new ones. The
shared AA mount is covered with a synthetic aircraft because installed
builders currently produce ground vehicles. Preplaced defenses, other
factions and powered weapon platforms remain separate work.

## Rust peer limits and shallow water

Protocol 10 fixes a Rust-only disconnect. Previously a manual guest
could run past the host's last turn and lose the chance to save.
The cap now travels with the confirmed opening. A shorter guest
run still disconnects the remaining players if the match continues.
This changes the TCP handshake only. Existing rules 133 saves still load.

[C++ terrain](../src/terrain.cpp#L1234) fades the bed as depth increases.
Rust blends the installed terrain under the crests using known wet
corners, with zero contribution at 256 height units. The water colors
and wave animation remain approximations. No simulation data changed.

## Veteran weapons at rules 133

[C++ loading](../src/weapon.cpp#L315-L320) and [damage](../src/weapon.cpp#L1146-L1151)
use separate rank columns. Rust applies the installed ten percent steps
per round and per reload. Fixed burst time stays intact. A sustained hit
or rocket uses the rank when it fired, even if the shooter earns another
rank before impact. A [saved volley](src/world/promotion_tests.rs) crosses
that boundary with two rockets in flight. A target at 100 HP takes 25,
then 27, leaving 48 HP after replay and resume.

The Rust profile includes any fixed mount bonus in the damage it scales.
C++ adds that bonus after scaling the ammunition. The update 21 UCSCAA2
mount adds ten, so at rank one Rust could give one extra point per round.
It did not occur in the checked public placements. Sight, travel speed,
shot distance and banner effects remain open.

## Vehicle kills and promotions at rules 132

[C++ promotion](../src/unitbase.cpp#L1291-L1312) uses enemy kills to
recalculate maximum HP and preserve the current fraction. Rust credits
the first hit that drops HP to zero, including lethal heat and delayed
projectiles. Credit waits until all casualties are resolved. Selling
a building gives no credit. A dead launcher still deals damage.

[Rank thresholds](src/world/veterancy.rs) and the ten percent hull
bonus per rank match the installed values. The counter saturates at
65,535 and rank stops at eight. The [C++ boundary at 1,020 kills](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8238270780)
can otherwise index past the table. The installed profiles stay
immutable. Skirmish vehicles with stock random guns, unarmed vehicles
and campaign units have no earned rank. Initial kills, banner effects,
mobility, sight and weapon bonuses were outside the rules 132 pass.

Health changes can alter battle outcomes. In the three-way Basin
match the first eastern base falls at tick 828. A new one occupies
the tile by tick 850. The Metal check now waits for the real loss and
holds back the rebuilding bot while measuring the burn.

## Translucent factory lights

The [C++ mesh renderer](../src/meshproject.cpp#L29-L61) keeps
translucent faces for later drawing. Rust previously lit and shadowed
factory light cards like solid hulls. Installed unlit textures with
full alpha now blend over completed models with depth testing and
without writing depth or casting shadows. Player paint, construction
masks and replacement PNGs keep their existing paths. Overlapping
transparent faces use submission order. This pass adds neither texture
animation nor light cast onto adjacent buildings.

## Recovery replies for invalid seats and conflicting histories

Previously a recovering guest could see different socket errors across
systems when the host refused a bot slot, duplicate or incompatible
checkpoint. The [Rust lobby](src/peer/lobby.rs) now waits for the whole
bounded recovery offer before replying. An incomplete request still
expires on the original deadline and holds no seat.

A refusal can carry a single 37-byte block. Its invalid prior flag
prevents confusion with any successful recovery. The guest verifies
both challenges, its slot, the reason and the padding. Older peers
reject it as an incomplete offer list. Success bytes and the network
version stay unchanged. A closed or stalled socket can still lose
the explanation. No peer changes seats automatically on recovery.

## Live effects at rules 131

The interactive window can use the same five installed effects as
[replay export](#combat-sound-export-at-rules-117). The [presentation
gate](src/display/effects/presentation.rs) considers the displayed tick,
viewer and layer. Hidden views, retained replay history and failed GPU
presentations cannot replay old cues. A local bookmark load starts a
new timeline. A skipped tick can lose its cue.

[Device output](src/display/effects/live.rs) offers one pending batch.
A busy device can drop a batch or discard it after 150 milliseconds.
[Mixing](src/display/effects/mix.rs) uses integer sample positions at
the output rate. Replay exports keep their 44.1 kHz stereo PCM and
all selected ticks. The local device, camera and sound archive stay
outside turn processing. Music, speech, distance falloff and weapon
variants from [C++](../src/sound.cpp) remain outside this pass.

## Brief retreats at rules 131

[C++ checks the timer before range](../src/weapon.cpp#L1692-L1726).
Rust used to clear the timer on the first tick out of range. A gun
with a five-tick reload could fire on ticks 1 and 7 if its target
retreated and came back, bypassing the normal ten skipped ticks.

[Explicit skirmish attacks](src/world/firing.rs) now finish that
countdown when the same visible target retreats. The same gun can
fire again on tick 12. Rust starts no new checks while out of range.
C++ can reset the timer before retesting range and facing. Guards,
patrols, changes to a separate anti-air mount, interrupted beam
pulses and scripted battles keep the previous rules.

## Direct hits on airborne units

The Rust tactical view used to flash the ground as soon as a moving
aircraft stopped. It now follows the visible shooter and the unit
actually hit, including hovering aircraft and the correct half of
a ground and air stack. Both endpoints must be in sight. Same-tile
shots and hits on destroyed units use tile centers. Persistent glow
remains on the hit tile. These are drawing changes only.

## Shared saves in the skirmish lobby

A guest can now inspect a shared `--load` game and join with a local
copy. The optional 66-byte preview uses flag bit 3 and puts the saved
tick in the seed field. This distinguishes an opening save at tick zero
from a fresh start. Older guests reject the flag. The guest verifies
the local session including order sequences before requesting a seat.
A restored factory slot mask describes the initial assignment. Current
designs and the surviving vehicles are in the save.

The host sends no paths or saves. Players who lack a common checkpoint
still use explicit slots and `--recover`. That negotiation can roll back
a turn. Shared-save previews accept only the same state.

A save built through the library can have an idle machine with no
corresponding player. Advertising all machine slots would let guests
join an empty side, so those saves retain manual admission only.

On macOS and Windows the output check now accounts for accented letter
case and equivalent Unicode spellings. Previously the recorder could
occupy the temporary path for the first autosave update after admission.
This was a Rust file-handling issue. The check is conservative on
case-sensitive volumes and does not reserve files.

## Terrain in the line of fire at rules 130

[C++ tracing](../src/weapon.cpp#L2216-L2286) samples a three-dimensional
path from the muzzle. [Collision checks](../src/shot.cpp#L152-L191)
can find an intervening unit or the ground. Rust uses a deterministic
[height check](src/world/screen/terrain.rs) for surface kind 4 shots
and beam pulses on imported skirmish maps. It projects each crossed
cell center onto the segment between shooter and target, comparing
integer heights before division. An occupied cell intercepts first.
Otherwise the higher of ground and water, or the deck elevation on
a bridge, blocks the shot only if strictly above the line.

Rust uses 80 height units of clearance at both ends, borrowing the
C++ offset for kinds 3–5. It also applies that clearance to beams.
Sampling one point per tile leaves differences from the C++ muzzle,
target mesh and partial cover. The simulation uses no local artwork.
The terrain ID now includes deck height. Changing a deck model name
still leaves the ID unchanged.

A player keeps the ordered target and can relocate the shooter.
The owner sees a red triangle for blocking terrain and a gold X for
a friendly unit, only with live sight of the line and target. Bots
seek a clear alternative or a visible firing position around a ridge.
Ordinary scouting still uses real terrain for connectivity. Scripted
combat, airborne weapons, tunnels and rockets keep their prior rules.

## Switching a factory during play at rules 129

The [C++ production system](../src/production.cpp#L653) can assemble
designs from compatible parts. In an installed Rust builder skirmish,
a mixed opening now gives every player the same two choices. A uniform
opening still has one product. Research, editing individual components
during play and ordering different products in one queue remain open.

The lobby mask describes the opening. Each player can change the active
design while the factory has no orders, repeat or sale. This works
without power and carries over to the next factory. A bot that can afford
only the cheaper product can switch before spending its last credits.
The draw check considers both prices. Saves track purchases and launches
by product, so changing the selection cannot reprice paid work or change
the weapons of existing tanks. The renderer follows each tank's launch
design. A destroyed launcher retains its design until its last shot lands.

## Placement skirmishes in the lobby

The Rust host can now advertise fresh placement starts. The optional
preview adds map type 6 in the existing 66-byte reply. Older guests
reject an unknown map type. Use matching builds for automatic joins.
Matches use TCP 9 and require equal rules versions. Each machine must
supply its own map and parameters. A guest can have a different path
or map name as long as the terrain and full starting state agree.

The placement browser counts active owners after deployment filtering.
Karthago, for example, has six markers but five deployable sides. The
placement tag describes fresh starts. Shared saves use the mission tag.

## Team stripes on local models

The installed player colors differ from the Rust minimap and health
markers. Player 2, for instance, had green stripes and gold markers.
Rust now uses the HUD color on the SideColor and SideColorB masks
from installed player arrays and replacement packs. Other textures
keep their authored colors. This is local to the renderer.

## Guests competing for the same slot

The Rust `--from-host` query and admission use separate TCP connections.
Two guests could both see the lowest opening and one would fail while
another seat was still free. Automatic guests now try each originally
open slot once, in ascending order, only after the host reports an
occupied slot. They retain the same verified opening, host, bots and
turn limit. Explicit slots, graphical seat selections and recovery
still require the chosen seat. No wire change was needed.

## Choosing a firing lane and displaying factories at rules 128

- The Rust skirmish bot previously kept issuing an attack through a
  friendly screen. It now tries another visible in-range contact or a
  single visible step in the movement planner's usual direction order.
  If neither is available it holds its aim. This is a local decision,
  without squad coordination or a search for distant firing positions.
  Player-issued attacks keep their original target.
- Factory models now use the placement angle even after a reload.
  Quarter turns get individual bounds. Other angles use a conservative
  rotation envelope. A custom factory's fixed profile or repair ability
  distinguishes a placement match after all original vehicles die. If
  no such evidence survives, the renderer still assumes stock artwork.

## Beam obstruction and automatic targeting at rules 128

[C++ straight fire](../src/weapon.cpp#L1314-L1351) checks the first object
on the line before spending ammunition. Rust could fire electric and
thermal beams through friendly ground units. Also, a patrol could stop
indefinitely to shoot at a screened target. Both problems affected
general skirmishes, including installed maps played with placements.

- A friendly ground unit or occupied building tile blocks a beam
  launch. An explicit attack keeps the target and retries after ten
  skipped ticks. C++ can instead clear the target. Rust uses the same
  integer grid trace as ordinary kind 4 shots. Each pulse checks the
  current line again. This simplifies C++ tracking of the struck object.
- A guard, patrol or advancing unit skips a screened target only when
  it sees all crossed tiles and the entire target. A hidden unit
  cannot change that decision. The actual shot can still be intercepted.
- The [screen tests](src/world/screen_test.rs) cover friendly and
  hostile units entering mid-burst, retargeting, patrol movement and
  gaps in sight. Air, tunnel and scripted combat are unchanged.

## Opening angles for mobile placements

[C++](../src/objectfiles.cpp#L1009-L1069) puts units at their saved
angle. The Rust window previously used the same resting angle for
every idle hull. It now uses each visible mobile unit's angle from
the verified placement roster at tick zero. A full turn is 256 steps
clockwise from north. Orders and observed movement take precedence.
Buildings retain their previous orientation. Rust does not save
headings, so a later resume or first sighting uses the resting angle
until there is evidence of motion.

## Repeated beam and rocket mounts at rules 127

[C++ iterates over the vehicle's weapons](../src/vehicle.cpp#L1020-L1037).
Rust used a single ground gun even for Mare Nectaris vehicles with
four identical rocket launchers. The resulting raw volley was 40
instead of 160. In generic placements, two to four identical beam or
point rocket mounts now share a target, firing cycle and per-gun
ammunition count. Each gun's damage goes through defenses separately.
One projectile path represents the simultaneous rockets, retaining
their count across saves and launcher destruction. A shared air
attack uses the same count. A separate air weapon fires on its own.

The [placement tests](src/deployment/mount_test.rs) cover the installed
map and exclusions. Mixed weapons, compound slots, unknown parts,
other ammunition types and scripted rosters keep their previous
behavior. Individual aiming, staggered fire and independent magazines
for repeated mounts remain open.

## Factory launches on placement maps

Generic factories produce a stock Rust tank. It used to appear as a
symbol even when the opening units had models. The window now uses
the factory side in Parameters.wd for a local model. A player with
several factory types gets one design from the first supported
factory in the opening roster. Changing the model has no effect on
combat, production choices or the network state.

## Placement artwork after loading at rules 126

Previously a fresh Rust placement game could use local 3D models,
while its replay or checkpoint showed tactical symbols. The renderer
now [rebuilds the roster](src/deployment.rs) from the local mission and
checks surviving IDs against owners, equipment, flight type, repair
rate and stationary building positions. It accepts casualties and later
stock products. Two designs with identical resolved stats can share a
profile, so this check cannot prove their original appearance.
Missing or incompatible art has no effect on simulation or networking.

## Stationary self-repair at rules 126

[C++](../src/unitbase.cpp#L884-L916) uses a positive hull repair rate
every 16 ticks and [suspends it during movement](../src/vehiclenext.cpp#L793).
Rust ignored parameter word 15 and left damaged units at the lower HP.
[Generic placements](src/deployment.rs) now preserve the rate for
vehicles and factories. [Repairs](src/world/self_repair.rs) run before
the volley, after electronics recovery. Travel progress, displacement,
layer changes and takeoff or landing transitions suppress the pulse.
A stationary guard can repair. Excess points are discarded.

Rust uses the base rate without influence multipliers. Scripted maps
keep their existing damage and repair logic. This change does not add
repair trucks or transfer the ability to generic factory products.
Electrical damage recovers independently. On a full-strength 72-point
hit just before a three-point repair, the next tick leaves 71 electrical
damage and only 69 HP missing. An early implementation rejected that
valid save. [Snapshot validation](src/world/electronics.rs) now counts
the two excess points alongside ion damage. It keeps the previous
bound on unaccounted damage without assuming a repair occurred.

The world snapshot records the rate and rejects an empty rate table,
an ineligible vehicle or a rate above maximum HP. Use the matching
build for older recordings and saves.

## Closing a network recording during an exchange at rules 125

The Rust window could leave a recording without its end marker if
closed before all proposals arrived. The [recording handle](src/recording.rs)
now lets the window finish the file independently of network waits.
Closing seals the last fully recorded turn. A late confirmation may
advance a peer beyond that point. Recovery still uses the agreed
checkpoint. A failed write or flush remains an error.

## Selecting matching vehicles at rules 125

[C++ selection](../src/selection.cpp#L1194-L1239) groups visible vehicles
by chassis and first attachment IDs. Rust saves store the resolved
profiles. A double click in a manual skirmish compares the role,
combat stats, anti-air equipment and flight type. Two different designs
with the same profile may therefore match. Damage, reload and orders
never affect the comparison. Both clicks must hit the same vehicle
within 400 ms. The second click adds or replaces the group locally.

## Local heat warning at rules 125

[C++ model lighting](../src/scenemeshes.cpp#L275-L296) adds red ambient
light in the last integer quarter of the safe temperature range.
The [Rust renderer](src/display/light.rs) applies the same threshold
to the owner's finished models on the displayed tick. Rust deliberately
keeps temperature private even with shared sight or fog disabled.
Previews, worksites and tactical symbols receive no heat tint.

## Skirmish guard targets at rules 125

The [C++ nearest search](../src/unitsearch.cpp#L303-L310) measures
distance in three dimensions. On level ground the longest axis counts
in full and the shorter one at half length. Rust used the longest axis
alone when choosing among targets already inside gun range. A diagonal
enemy four tiles east and four south could win over an enemy five east
and one south, even though the second is half a gun tile closer.

[Automatic fire](src/world/firing.rs) now uses the same integer half
tiles as weapon reach and considers the closest occupied tile. Height
still does not affect this ranking. Lower unit ID breaks a tie.
Existing firing cycles, explicit attack orders and strategic bot choices
keep their previous priorities. The [guard replay](tests/advance.rs)
tests a shorter shot followed by an equal-distance choice after reload.
Earlier snapshots, saves, peers and recordings need their matching build.

## Ridge textures at rules 124

[C++](../src/groundtiles.cpp#L685-L720) turns a uniform kind 1 tile
toward the high edge. Rust previously faced every such tile the same
way. [Terrain selection](src/display/terrain.rs) now uses the first
highest corner clockwise from northwest, stepping back one corner
when that neighbor is higher than the next. The same rule applies
when falling back to an unflagged tile. A partly explored cell keeps
its neutral orientation so hidden heights cannot affect the picture.
Variant selection still uses tile coordinates in Rust.

## Fogged placement and targeting at rules 124

Previously a client could tell a target would die or leave sight
before the display caught up. The [attack tests](src/world/planning/attack_test.rs)
now require the same response as the displayed target warrants.
Direct harvest checks wait for the actual turn to reject a cliff if
one of its corners is unknown. The [terminal test](src/terminal/fog_tests.rs)
covers a probe at (11,4) beside an unseen rise at (12,4).

A [construction preview](src/world/planning.rs) in fog requires
sight of the occupied tiles and knowledge of each tile's corners.
Otherwise the client prompts for scouting. Previously a placement
could expose a cliff at the far end of a multi-tile footprint.
Mine hints filter unscouted corners before ranking visible deposits.
The simulation, bots and on-disk state keep the same behavior.

## Reflected terrain textures at rules 124

Rust used to flip the texture horizontally before rotation. That put
sand and gravel on different corners of adjoining tiles in Every Army.
Rust now follows the [C++ tile transforms](../src/tiles.cpp) and
[texture coordinates](../src/grounddraw.cpp) by reversing corner order
after rotation. The client still chooses decorative variants locally
and uses a uniform known material along unscouted edges. This affects
pixels only. No random state, path cost or terrain identity changed.

## Painted rough timing on scripted maps at rules 124

Rules 118 applied the painted rough speed to scripted vehicles even
though slope, deck and shore speeds remained skirmish-only. Replaying
the four affected installed assaults with only this speed disabled
for scripts restored the ED8 open-map win and LC10 completion. Rust
now uses the same [land timing policy](src/world/travel.rs) for all
four terrain overrides. Skirmishes keep them. Scripted vehicles use
ordinary land timing and keep water depth timing. This deliberate
difference from C++ stays in place until the campaign terrain review.

| Scenario | Rules 123 | Rules 124 |
| --- | --- | --- |
| ED6 with fog | Won at 30,652 | Won at 30,854 with both trucks parked |
| ED8 with fog | Won at 46,914 | First transfer at 56,105 and victory at 56,408 |
| ED8 without fog | Lost at 58,112 | Won at 54,792 |
| LC8 with fog | Won at 90,114 | Won at 98,808 with all 14 waves |
| LC10 with fog | Unfinished at 96,000 | Won at 92,299 |

The [ED8](src/scriptcheck/ed8.rs) and [LC8](src/scriptcheck/lc8.rs)
script comparisons confirm the new fogged results. Their old timing
fixtures predate other simulation changes. Disabling rough speed alone
does not reproduce those older ticks. The recovery test now checks four
neutral frames before the first transfer on the fifth tick. Use matching
rules and snapshot 124 on all peers. Save format 3 and TCP 9 are unchanged.

## Scouted cliffs on the minimap at rules 123

A dry rise of 180 can block a vehicle while both elevations still fall
in one minimap color band. The Rust map now marks these barriers in tan
once all corners are known. It dims remembered cliffs, excludes bridge
decks and keeps the previous scripted placement policy. The map picker
still previews the terrain without a match. The installed water check
now compares water height and deck coverage independently of whether
a ground vehicle can stand there.

The C++ [ground classification](../src/groundtiles.cpp) blocks mixed
lava shores. Rust still allows a dry anchor there. The surveyed lobby
map with the lava flag, `x_teufel`, has no wet interior anchors.
The difference matters for custom levels and explicit loads of hidden
missions with actual lava. Revisit it with campaign terrain.

## Live HUD timing at rules 123

Rust confirms a whole turn before presenting its ticks. The HUD used
to drop commands and show planning mode on tick one if a later tick
ended the match. The [live HUD tests](src/display/review_tests.rs)
cover a kill on tick three and a turn limit on tick five. The controls
remain drawn until the displayed outcome. A finished session still
rejects further orders. Idle selection and hold markers follow the
displayed unit. A zero-length patrol warning waits until the confirmed
position is visible. This changes local feedback only.

## Script deployment snapshots at rules 123

During setup, the Rust port lets scripted vehicles use their own
terrain policy before the mission takes ownership. On a flat map
the unbound roster previously lost this distinction on restore.
A seven-tick scripted shore step could become nine ticks and a
six-tick deck step could become four, invalidating saved progress.
The [world snapshot](src/world/snapshot.rs) now preserves the
script marker regardless of slope. Regenerate any standalone raw
rosters saved without this marker. Ordinary skirmishes and already
bound campaign sessions keep their established format and timings.

## Deck and shore travel at rules 123

The [C++ movement code](../src/vehiclenext.cpp) selects a speed by
ground kind. The installed table maps built decks to slot 1 and
mixed shore to slot 3. Rust now reads PAR words 32 and 34 and uses
them when leaving those surfaces in a skirmish. A bridge deck takes
priority. On a mixed shore, a hovercraft uses the shore time whether
the anchor is wet or dry. Fully wet cells keep their depth-specific
timing. An unset speed retains the previous anchor-based timing.

Changing the time does not change which tiles a hull can cross.
Ground vehicles still need a dry anchor or deck. Ships still need
four wet corners and cannot stand on a deck. General paved roads,
directional edge restrictions and C++ terrain smoothing remain open.
The scripted movement policy is unchanged. Snapshots now store both
speeds so older saves and recordings need their original build.

## Destination checks in fog at rules 122

Rust previously checked unseen terrain while assembling local orders.
A click could disclose a hidden cliff through an error message or a
change to a formation's destinations. Both clients now defer the
surface destination check for unexplored skirmish cells. The window
uses the displayed frame's knowledge even if the confirmed turn has
advanced further. Public map bounds, ownership, eligibility, queue
limits and duplicate stops remain checked. Bots and the simulation
still use the real map. At confirmation an invalid individual order
has no effect. This protects planning feedback. Terrain can still be
inferred from local map files or the outcome of a confirmed command.

## Terminal terrain at rules 122

The terminal exposed a hidden corner by marking a cliff as soon as
the anchor was visible. It now waits for all four corners to be
explored. A previously explored cliff remains on the map in fog.
The map boundary is public. This was a Rust display bug.

## Slopes at rules 122

[C++ set_passable](../src/groundtiles.cpp) tests the rise between
the four corners. The installed limits are 93 for flat ground and
179 for traversable slopes. The movement table maps slope kind 7 to
speed slot 2, the same slot as rough ground. Rust now uses this speed
on complete dry skirmish slopes, excluding bridge decks. The synthetic
arenas retain their authored movement rules. Scripted placements still
ignore relief. The world snapshot and terrain identity preserve that
distinction even for a map with slopes and no cliffs.

Across 72 installed maps with at least two starts, the survey found
319,753 dry interior cells on which the slope rule selects rough
timing despite ordinary paint. This excludes decks, cliffs and the
outer ring inside the map border. Actual time changes depend on the
hull. These are initial cell classifications. C++ bend corrections,
paved tiles, deck and mixed-shore speeds remain open.

## Previewing a route at rules 121

Holding Alt while aiming a single attack-move or patrol runs the
[skirmish searches](src/world/path/preview.rs) with an extra constraint.
Every tile, including the two sides of a diagonal step, must have four
explored corners. Enemy occupancy counts only where the player has
current sight. The [preview](src/display/scene/route_preview.rs)
can therefore take a longer route than the next simulation step.
It assumes a stationary start, static traffic and uninterrupted travel.
The server receives just the normal destination. Route estimates and
intermediate arrows never enter the recording or the checkpoint.

## Skirmish order previews at rules 121

The Rust command bar and board share a terrain check. Holding Alt
reports the time to leave an explored tile. Attack-move and patrol
mark incompatible terrain with a red X. Only single vehicles receive
the exact target tile. Groups can spread around it. The check uses
the four corners explored in the displayed frame and ignores traffic.
Patrol compares the endpoint with the confirmed start of the next
turn, as the command validator does. These are local hints. The
minimap still marks coordinates only.

## Route choice at rules 121

[C++ route searches](../src/vehicleway.cpp) receive ground-dependent
speeds and can use the slowest speeds in a group. Rust now uses
[Dijkstra’s algorithm](src/world/path/timing.rs) for skirmish movement
when a surface vehicle's supported travel times vary. It charges the
cell being left, including the integer diagonal factor. Equal times
prefer fewer moves and then discovery order. Future occupancy, turning
and the speed of other units in a formation are outside this estimate.

The planner searches through known traffic and rechecks the actual
next step. Replanning still happens when the unit has banked enough
ticks for a straight move. The nearest unexplored scouting goal, the
formation layout, fixed-speed hulls and scripted missions retain the
existing tile-count search. The rule change requires matching builds.

## Friendly obstruction warnings at rules 120

The window marks a friendly in the line of an explicit attack with a
gold X. The terminal reports the blocked tile on an active order. Both
require the gunner's owner to see the entire line and target footprint.
A hidden contact cannot change the warning. The shot still resolves
against actual obstacles. A visible warning describes the current
position and can change before a pending order executes.

## Construction openings on cliff maps

The builder setup on `!522` no longer admits two, three or four
players. On `!ds_edmission1`, it supports two or three players.
After the cliff check, these maps have 16 and 86 candidate sites
respectively at the minimum clearance of two rings. An exhaustive
comparison found at most one and three sites with seven-tile spacing
and nearby ore. Scripted missions have their own opening logic.

## Dry cliffs on imported skirmish maps at rules 119

[World::standable](src/world.rs) now rejects dry cells with a rise above
179 or four corners of kind 1, following the initial pass in
[groundtiles.cpp](../src/groundtiles.cpp) and the vote in
[editorland.cpp](../src/editorland.cpp). These limits affect routes,
factory exits and every occupied cell of a building footprint. A deck
can still span a cliff. Built-in test arenas keep their authored routes.

At rules 118, a unit on Every Army could walk east from (30,19) through
(31,19) to (32,19). The middle cell rises 182. At rules 119 the same
order detours north via row 18. In the installed overlay, 365,606 of
1,790,259 dry, interior, non-deck cells on 72 maps with at least two
starts met one or both blocking tests. No start was in this set. These
are cell counts before other C++ terrain adjustments, not route counts.

The campaign still permits legacy placements. Applying skirmish cliffs
to scripts broke the openings of UCS3, ED4, ED6 and LC7. Revisit those
with script-specific tests in the campaign pass. Mixed shore, terrain
bend, directional edge restrictions, small islands and the outer ring
still differ. C++ also checks buildable ground separately from movement.
Rules 121 added travel times to route choice for skirmish units with variable speeds.

## Skirmish lines of fire at rules 120

The two installed opening guns, EDWCA1 and EDWCH1, use firing kind 4.
[Weapon::trace_shot and fire_beam](../src/weapon.cpp) can cancel a
blocked shot before it consumes ammunition or redirect it to an enemy.
Rust now checks intervening surface units and occupied building cells
for ordinary kind 4 shots in skirmishes. A friendly blocks the volley
without spending ammunition or restarting the reload timer. The first
hostile takes the hit. The original aim and retry schedule survive.

The [grid trace](src/world/screen.rs) uses integer tile centers. At an
exact corner it advances along both axes. The C++ muzzle-height trace
samples in three dimensions and can clear low obstacles. Rules 130 add
terrain height and bot detours. Explicit orders still hold position. Airborne units, tunnels, dedicated
projectiles and scripted missions retain their prior behavior. A
[team replay](src/world/screen_test.rs) covers both kinds of obstruction.

## Rough-ground travel at rules 118

Rust now uses the ground under the moving unit to choose its step time.
The [corner vote](src/land/rough.rs) follows `src/editorland.cpp` for
painted kinds 5 and 6, including ties. Ground and hover hulls use PAR
words 31 and 33 for ordinary and rough land. The installed stock catalog
has positive rough times for all 73 mobile ground and hover profiles
checked. Of these, 42 differ from the ordinary time.

Rust changes time only on complete dry cells away from bridge decks.
Air, tunnels, ships, water depths and the mixed shore keep their earlier
timing. Slopes, cliffs, road overrides, formation speed, rank and weather
were separate gaps. Rules 119 added dry cliff checks for skirmishes. For
custom data with a zero rough time, Rust falls back to the ordinary
time. C++ can exclude ground when its speed entry is zero.

World snapshots and session rules advance to 118. A peer, save or
recording at 117 cannot join or resume at 118. The save container and
TCP framing are unchanged.

## Choosing an opening vehicle

Rust compares eligible opening designs before an installed construction
skirmish. This is a local setup view. Sorting by range uses half tiles,
and volley damage excludes the target's defenses. The firing delay is a
weapon parameter, so the table makes no prediction of sustained damage.
The preview assembles available hulls and weapons for catalogs of up to
six entries. Larger catalogs keep the paged table. The catalog order
used by the factory cycle and the choices sent to peers stay unchanged.

## Reusing a construction site and showing combat damage

The Rust window now accepts the same cancel-and-replace batch as the
terminal. It releases the selected builder's paid site in a preview of
the displayed tick. The host still validates both orders in sequence.
The new job starts from zero, even on the same anchor.

Ground scorch marks are a local Rust effect. The last 256 distinct
visible ground losses can leave marks for up to 60 ticks. A gap in sight
clears a mark. Loading a save starts fresh and replay review uses the
selected viewer's history. These marks have no effect on construction,
movement, sight or checksums.

## Installed damage textures at rules 117

Rust reads the three TEX counts in [file order](../src/textureread.cpp#L98)
and selects [damage images](../src/mesh.h#L83) independently for each
mesh surface. Two-state surfaces change halfway through the four stages.
Animation stays on the first frame. Player colors remain independent.
Numbered PNGs unique to a replacement pack follow the damage ordering in
[the pack builder](../tools/models.py#L93). A partial or oversized set
falls back to its intact image without dropping the underlying model.
The original and replacement looks stay local, including after a save
load. No hit points or timing changed.

## Visible damage on Basin

For the built-in base, power plant and refinery, Rust uses the high two
bits of the harm value from [C++ set_looks](../src/scenemeshes.cpp#L275).
It reads HP from the displayed tick. Only complete, fully visible meshes
can change. Construction, partial contacts and team stripes keep their
existing presentation. The optional images share a 256-pixel limit on
the longer side and count against the model budget after intact meshes.
An incomplete set keeps the intact appearance. Installed textures are covered above.

## Multiplayer checkpoint replacement

Rust checks the previous local checkpoint before replacing it with a
confirmed turn. A changed or missing file stops the autosave. The
recording and the window's recovery export still include that turn.
This guards against accidental replacement between turns. Identical
bytes are indistinguishable and another writer could still race the
rename. No peer message or saved field changed.

## Cross-platform archive ordering

Two custom WD archives can contain different terrain under the same name
and timestamp. Sorting by raw filename used to select different terrain
if an accented letter appeared in composed form on one filesystem and
decomposed form on another. Rust now orders basenames after NFC
normalization, before ASCII folding. Non-Unicode and indistinguishable
NFC names fail at discovery. Archive member names and stamps keep
their original semantics. Matching data remains necessary to join.

## Sight at tile boundaries and replay limits

Rust previously let an interpolated contact crossing a diagonal take
a click from a hidden side tile. Motion now uses the same sight history
as tracks and falls back to the confirmed position at the edge of fog.
The terminal map and roster use the same building cells as the graphical
client. LC3 still remembers scouted emplacements. Targeting by known
unit ID and the simulation's footprint checks are unchanged.

A bounded window replay used to show pause as soon as the last turn
was read. The play control now follows the displayed tick, so Enter
pauses anywhere in that turn. Playback still stops at the requested
boundary and verifies the unread tail.

## Factory animation at rules 117

The Arena and Basin rolling shutter and launch signals are a Rust
presentation choice. The tactical symbol and 3D model read production
from the displayed tick for the owner only. Allies and enemies receive
the idle pose even without fog. Construction, previews and installed
models retain their own geometry. The door does not determine the
actual launch tile. Exit selection still follows the simulation rules.

## Procedural skirmish models

Rust draws original tracked vehicles and industrial buildings on its
built-in maps. The tank has a rotating weapon and muzzle. Arena tanks
carry visible ore on their rear deck. The carrier
has empty and loaded variants. With fog enabled, allies and opponents
see the empty version even when the tile is visible. The mine and
factory use the same construction shader as bundled structures. Their
geometry and colors have no effect on placement or simulation. Installed
games retain their own model catalogs.

## Built-in Basin artwork

Basin recolors the SideColorB stripes with the same slot palette as the
HUD and vehicles, keeping the mask shading and alpha. Installed maps
keep their own color images. Basin uses the repository's EDBBA base, EDBPP power plant and EDBRE
refinery models without a WD installation. The EDSLOT and EDBT detail
surfaces have generated local materials when their textures are absent.
Other missing textures disable just that model. Basin keeps single-tile
footprints regardless of art. Installed construction still gets its
masks from gameplay data and checks replacement compatibility.

## Ammunition indicators

C++ can show ammo to friendly players. Rust restricts magazine levels
to the owner, as in the unit readout. At 32 logical pixels and above
the selected or hovered unit shows separate primary and anti-air
tracks relative to actual capacity. A recent hit alone reveals neither.

## Collision mesh names

For gameplay headers, a bare name such as `EDBMI` resolves under
`Meshes/` like C++ resource 0x1201. Previously a same-named file
elsewhere could block a join or supply the wrong footprint if the
canonical header was missing. Explicit paths still work. The API
for browsing optional model bytes retains its basename search.

## Tactical bars and ridge lighting

C++ `src/bars.cpp` uses selection, mouse focus and a last-hit timer.
Rust observes hull or shield decreases on consecutive visible ticks.
Bars last 60 ticks. A fully absorbed shot with no change to either
value does not start the timer. Reacquiring an already damaged unit
does not disclose when it was hit. At rules 130 an observed shield
decrease also triggers a six-tick cyan flare on the displayed hull.
It records whether the shield broke at impact. A subsequent recharge
or hull hit does not restart the effect. The local renderer infers this
from visible charge levels, so a hit exactly offset by recharge can go
unmarked. The flare carries no data about the attacker.

Rust uses the same terrain lighting with and without an installed
atlas. It traces up to six grid steps toward the light, softening
shadows with distance. Unlike a full-map terrain shadow pass, it stops
at the first unexplored point, shore, bridge or map border.

## Planning production and watching construction

The Rust order preview distinguishes a restarted queue from one that
retains its partially built vehicle. This follows existing order
execution, including turning off repeat when the queue empties.
The moving weld on an active model is local decoration. It follows
the mesh at the current cut height, lasts only during construction
and adds no simulation events. Detailed work remains owner-only.

## Inspecting an installed skirmish factory

The Rust factory card shows the owner's saved ground product. It uses
the same per-slot plan as production, including matches with allied
players using different guns. Local data supplies a name if available.
The card reports nominal stats. Range excludes the firing tolerance,
and reloads or burst checks can lengthen the time between volleys.
There is still no mid-match designer in this mode.

## Confirming bot assignments at rules 117

A Rust guest could import a four-player arena with a bot in slot 1
and still join slot 2 after the host restarted with bots in 1 and 3.
The opening checksum omits controller assignments so a different host
can resume the save. Preview joins now include the advertised turn
limit (u32) and bot mask (u16) in little-endian order after the M25K
header. A stale preview fails before admission. Another guest joining
a different free seat remains valid.

Use matching builds for preview joins. Older M25J preview greetings
lack a mask and fail closed. Manual joins, recovery, save and replay
bytes are unchanged. Independent terminal inspection reserves no seats.

## Required building footprints at rules 117

With no mesh archive, the Rust loader previously assumed single-tile
buildings. With any mesh at all, it required headers for unrelated
factions too. This could change map eligibility or block a join.
Each installed construction plan now requires its own gameplay header.
A corrupt unused model no longer blocks the other faction's recipes.
Synthetic parameter tables keep their explicit single-tile defaults.
Replacement art never supplies a simulation footprint.

## Snapshot checks at rules 117

Restoring a skirmish now rejects a failed sustained firing check
before the first possible launch. Stopping a beam cannot erase the
base reload when its magazine proves a shot was spent. Projectiles
in flight also require enough missing rounds or elapsed refill time
to account for all outstanding launches from the same mount. The
primary gun and independent air weapon keep separate counts. These
guards reject impossible states without changing combat timing or
the serialized layout.

## Active construction at rules 117

In a builder skirmish Rust cuts the owner's model at a height derived
from the displayed tick's remaining construction time. The height
includes an amber strip near the cut. The full shadow starts when the
building exists. This visual effect uses no extra simulation state.
Another player's visible site retains the earlier scaffold markings.

## Building placement at rules 117

A cyan, stippled model previews a buildable skirmish site when the
entire pad is in sight. This preview uses the same owner and foundation
as the finished building. The footprint and grid forecast remain the
placement guides with or without model art. A legal site can lack a
preview when a moving vehicle still overlaps it.

## Same-tick replacement and input handling at rules 117

Two Rust client bugs surfaced in skirmish review. A newly launched tank
could inherit the shot and half-size pose of a unit killed on its exit
tile that tick. Direct shots now retain the firing ID, and a death records
whether the unit was airborne. Only a visible survivor in the opposite
slot shares the blast tile. Snapshots omit both event lists.

A stale physical pointer could send an otherwise valid order to the
wrong tile after a window resize or DPI change. The map picker and game
now wait for a new cursor position when the old coordinates expire.
The replay shortcut panel pauses on the presented tick, including
when opened from the hidden HUD. These changes leave rules and wire
formats unchanged.

## Model detail at rules 117

The 16-pixel threshold now uses each object's projected size. This
includes the solid part of a building footprint, an aircraft's change
in scale with altitude, and the two halves of a shared tile. The
choice remains local and has no effect on hit tests or simulation.

## Terrain flashes at rules 117

A direct shot lights its firing tile for one tick when both endpoints
are visible. Salvos share one flash at the origin. At 32 logical pixels
per tile, a kinetic hit switches from a simple line to a tapered tracer
and sparks. This does not change the instant resolution of direct fire.
A visible explosion, projectile impact or direct hit briefly tints nearby
terrain. Rust scales the tint with daylight, clips it to current sight
and limits it to 1.5 tiles around the event. This is an approximation
for the tactical view. Neither visibility nor game time depends on it.

## Airborne shadows at rules 117

The Rust model shader used to lift the shadow along with the aircraft.
The new shadow follows the ground footprint during flight. Suppressing
the shadow over a second occupant keeps the lower symbol readable.
This corrects local rendering only. Altitude, targeting and saves are
unchanged.

## First contact with a projectile at rules 117

Rust previously tested a moving rocket's previous and current positions
against the latest sight mask. Moving into range could expose its earlier
direction through fog. A newly spotted projectile now starts as a marker
at tile center. The next step needs both tiles and both diagonal corners
in sight on consecutive ticks. This is a Rust presentation fix.

## Combat sound export at rules 117

Rust can write a WAV alongside replay frames. Window playback arrived later at rules 131. Each shot uses the first sample in SHT_SC, SHT_HE or
SHT_HL for conventional, electric or thermal fire respectively.
Visible projectile hits and deaths use EXP_FS_G and EXP_FM_G.
These choices do not model C++ per-weapon variation, distances or WPK
weights. The mixer groups sounds by class and screen quarter, allows
12 new sounds per tick and mixes up to 32 voices. It starts fresh at
the first selected tick. No voices, music or audio data enter a replay.

## Tactical ships and beams at rules 117

Rust draws a deck and an independently aimed gun for close views of
ships without a model. Electric hits use a blue arc and thermal hits
a straight orange ray. Each pulse follows a simulation hit. There is
no continuous beam between hits. Visibility of both endpoints gates
the shot. The tint fades on the visible target tile. These are local
presentation choices. No extra state goes into snapshots or orders.

## Interrupted beams at rules 117

C++ starts the [reload at launch](../src/weapon.cpp#L1655-L1663)
and [restarts it at normal completion](../src/weapon.cpp#L1764-L1774).
[Changing targets](../src/weapon.cpp#L775-L811) ends the active shot
without that restart. Earlier Rust builds kept the combined firing
and reload countdown after a stop or new target.

On a changed order during a beam, [Rust](src/world/firing.rs) now
removes the prepaid firing time from the active mount's remaining
delay, stopping at zero. Spent rounds stay spent. The other mount
keeps its own countdown. Repeating an order, rejecting it or ending
an already completed burst grants no extra reload time.

An automatic interruption due to lost sight or range still follows
the existing Rust countdown. C++ has a [separate range and aiming
calculation](../src/weapon.cpp#L1836-L1846). Rust keeps its discrete
target checks and immediate turret alignment.

## Anti-aliasing at rules 116

Rust supports one or four samples per pixel. The local graphics
setting applies to the map, 3D models, tactical symbols and text.
A different setting can change capture pixels. It is absent from
saves, recordings and the network protocol.

## Tracks and wakes at rules 116

Surface tracks and wakes fade over eight observed ticks. The renderer
draws at most the newest 1,024 visible steps in observation order.
It discards a segment as soon as any tile it crosses leaves sight.
Ground vehicles use tread marks, with narrower ruts for carriers.
The renderer skips aircraft, stacked units and tunnel traffic.
Movement effects leave no terrain changes in saves or tick hashes.

## Reviewing skirmish replays at rules 116

The graphical viewer keeps eight previous verified turns in memory.
This history starts at the selected opening checkpoint. It moves
independently of verification, trace output and the position used for
saving. At rules 117, the viewer keeps the last visual state before
the oldest retained frame separately for each player and layer. It
then rebuilds effects up to the displayed tick. Previously the eight
turns could lose a 60-tick alert or an idle vehicle's heading. Starting
from a checkpoint still has no history before that checkpoint.
Recordings keep their existing format. Live matches and offline exports
retain no extra turns.

## Builder power inspection at rules 116

The Alt overlay uses the same allocation pass that powers buildings.
The preview of a new consumer uses its proposed anchor and the power
left after supplying existing consumers. It takes the nearest active
plant with enough room, breaking distance ties by lower unit ID.
Pending switches and unfinished sites can change that forecast.
Neither inspecting the grid nor hovering over an anchor issues a
command. A teammate's power network remains private.

## Surface water at rules 116

The Rust water shader shades ripples in map coordinates. The
4096-tick cycle follows the displayed world. A player who loses
sight sees still water until the tile becomes visible again.
Daylight tints the highlights. The existing wavelets, foam, sandy
banks and lava keep their separate draw paths. Water depth and
terrain passability stay in the simulation.

## Battlefield-only replays at rules 117

`--no-hud` supports PNG and raw frame export, plus skirmish replay
windows. **H** toggles the same view during playback. The camera fits
the terrain to the full image without leaving room for the minimap.
Culling uses the same bounds for terrain, units and effects. This is
a display choice. Hidden units, explored ground and unknown terrain
use the ordinary viewer and team visibility rules.

## Comparing opening skirmish designs at rules 116

The Rust setup window lists the same eligible hull and weapon pairs
as `builder-designs`. The numbers come from the installed parameters
and the initial skirmish research state. The list omits the default row
if no complete recipe matches the default product in a modified archive.
Switching the alternate design preserves the selected player slots.
Picking the default resets all slots. The selection still applies at
match creation. Rules 129 add switching between the two opening products.

## Fullscreen at rules 116

F11 requests a borderless window on the current monitor. It does
not request an exclusive resolution or refresh rate. The same
window persists from the picker through the match. Fullscreen,
camera position and graphics choices stay local to the player.

## Offline video frames at rules 116

`--frames` uses a fixed cadence of three samples for each verified
tick, including idle periods. The window may skip intermediate
samples on a slow display or at high playback speeds. Frames reflect
the local renderer, installed art and chosen viewpoint. They are
excluded from simulation hashes and network traffic.

## Direct hits at rules 116

After the initial tracer, a warm glow fades over three ticks on the
struck tile. Both endpoints must be in sight on the firing tick.
The glow carries no direction or target identity. It disappears on
sight loss, a layer or viewer change, or a jump in the timeline.
This local effect leaves damage, reload and visibility unchanged.

## Hull and turret motion at rules 116

The tactical view turns hulls and turrets along the shorter arc between
observed headings. The angle comes from movement, the player's own
orders and visible shots. A shot overrides the animated aim, including
a visible rocket leaving its launcher. This timing is local to the Rust
renderer. It does not constrain when the simulation can fire. Aircraft
symbols and their shadows are culled independently so an offscreen
aircraft can still cast a visible shadow near the edge of the view.

## Window PNGs at rules 116

F12 captures the presented match, including a partial turn while
inspecting a recording. A live replay window can take a screenshot
before checking the rest of a tape. The offline `--screenshot`
command still validates the entire recording before writing. The
image worker has no access to the simulation or peer connections.

## Replay coordinates at rules 116

Hovering over the map or minimap in a skirmish replay shows tile
coordinates and the current zoom. The readout works over fog and
reports no details of occupants or deposits.

## Visible reservations behind a hidden builder at rules 116

The rules 113 correction covered a visible builder working on hidden
cells. The reverse case still dropped the entire reservation. The
renderer, route planner, formation commands and placement previews
now include the cells your team sees even if the builder is outside
sight. Only hatching appears until the anchor and builder are visible.
The hidden constructor's own position remains unknown. This is a Rust
correction and can change movement. The original C++ handling of this
case remains unverified.

## Per-player replay labels at rules 115

Switching viewer could show the original player's hull and weapon
next to the new player's cost and production time. The Rust HUD now
uses the selected player's saved design for both. No orders or prices
changed.

## Close-up buildings at rules 115

At 48 pixels or larger, visible buildings without a local mesh can use
more detailed silhouettes. The factory shutter and signal lamps use
the owner's confirmed queue, power and pause state. Other players see
a closed shutter even with team vision. The radar dish sweeps on a
fixed eight-second cycle, and refinery highlights follow the sun.
Neither effect consults orders, ore reserves or the random generator.
These are Rust presentation choices. Installed meshes take priority
unless F10 selects symbols. The switch affects meshes, shadows and
muzzle positions together. It is local to the window and is absent
from saves, orders and recordings.

## Direct harvesting under fog at rules 115

Rust used to cancel every empty worker's route the instant any player
exhausted the deposit. That exposed hidden mining in the HUD and on
the map. Now the worker's team must see the empty deposit. A new
vehicle revealing it after production also cancels the route before
saving. The final load can always be delivered. A worker which lost
sight while unloading may travel back to find the site empty.

New orders require sight as before. A restored route may target an
explored deposit under fog, even if the ore is gone. Unscouted tiles
and tiles that never held ore remain invalid. Routes between a mine
and refinery keep their dock rules. This fixes a Rust information leak.
The C++ harvesting behavior has not been compared for this case.

## Network exit and skirmish bots at rules 114

The Rust window collects a finished network exchange on shutdown. A
confirmed turn can now reach the final recording and save even if no
frame was drawn after confirmation. A pending exchange still fails
immediately on close. Recovery starts at the last confirmed checkpoint.

Unarmed scouts no longer prevent the skirmish bot from helping a
teammate pay for one launch. Any ground or anti-air gun on a mobile
unit still blocks that fallback. On Basin the bot also checks a mine
under construction for visible ore before it spends its launch budget
on a carrier. These choices affect future commands from a host bot.
Recordings keep the original commands.

## Replay images at rules 114

The Rust command `replay --screenshot` captures one absolute tick of
a verified Rust recording. It uses the opening camera and the selected
player's view. For skirmishes `--perspective` picks a recorded player
before building the camera and visual history. `--camera` changes initial
framing and clears selection and tracking. Explored tiles now
blend toward the same fog color as the edge of a visible tile. Sight,
movement and ore discovery are unchanged. A replay starting from a
checkpoint cannot recover pre-checkpoint
effect history. GPU pixels are local presentation data. The cross-play
comparison still uses tick reports, recordings and synchronized state.

## Network setup and interrupted turns at rules 114

A fresh map can start in a draw with one set of teams and be playable
with another. Network setup now lets a guest inspect a host's settings
even if the guest's local preview starts in a draw. Starting that preview
directly remains blocked. Fetching settings leaves the slot open.

If a guest disconnects during turn confirmation, Rust stops reading
reports. The host still compares the complete reports received so far.
It reports the earliest mismatch among those reports, breaking ties by
slot, and tries to notify the guests. A clean prefix retains the original
connection error. Neither path sends a successful confirmation. This
changes the diagnostic without changing the rules or the wire format.

## Taking over a dry mine at rules 114

The Basin bot once counted a completed mine as a usable source of
credits, even if there was no visible deposit in reach. With 450 credits
it could spend 385 on a plant, base, refinery and hauler and strand the
remaining 65. It now reserves the plant, factory and tank first. If a
final shipment makes up a shortfall it also counts cargo on its own
haulers, including a stopped one. It can prioritize an affordable
refinery to unload the cargo. The estimate assumes the route is open.
The bot uses visible deposits only. As with other host choices, the
resulting orders go into the recording. Existing turns replay unchanged.

## Visibility and tactical effects at rules 114

A building can be identified by one sighted tile. The client now uses
the same known cells for hover, targeting, shot markers and turret aim.
An unseen extension previously accepted clicks even though it was blank.
The rule for remembered LC3 emplacements is unchanged. A projectile
spark and destruction flash keep the struck half of a visible stack if
the other unit survives. A stationary survivor stays in its half until
the flash fades. Moving away immediately frees the tile. These fixes
concern the Rust view and controls.

The minimap draws channels inside each sampled vision cell. Thin strips
may expand to a screen pixel, bounded by that cell. After 4,096 wet
runs the remaining mixed samples blend land and water by area. Selection
outlines use confirmed positions. The world still decides occupancy,
movement and collision independently of minimap detail.

## Local map selection at rules 114

The skirmish list filters by active starts. Two maps can have identical
labels in the bitmap font. Each row still resolves its own archive entry.
An explicit choice can preview a map that starts in a draw, even when
automatic selection skips it. Browsing does not create a recording or
open a connection. The list position and label stay local.

## Tactical symbols at rules 114

Fallback tracks, aircraft, builders and haulers use the same observed
hull direction as the local meshes. A tracked vehicle can show an unarmed cab, one gun
or a pair of launch tubes. These symbols indicate targeting capability.
The number of drawn tubes does not specify the volley count. A dual
weapon shows the ground gun. The selection panel gives its air range.
The sprite muzzle anchors visible direct-fire tracers. Flight collision
still uses the simulation grid. The aircraft's ground shadow is a small
procedural silhouette, omitted over a second occupant. Ground symbols
use a soft shadow sized to a tracked chassis or truck. It uses the
observed heading and daylight, independently of cargo. Synthetic surface
maps now use the same concrete pads as installed maps. These effects
stay local to the renderer.

## Dedicated anti-air tracking at rules 114

LCWAA1 uses MIS_AASR1. LCCAA1 and EDWSPECIAL use MIS_AAR1. These are
the three stock air-only launchers with a single speed-40 subkind-4
round. Each mount uses its own reload and magazine. A dual-purpose
upgrade using a similar round keeps the previous direct effect.

The [C++ tracking loop](../src/shot.cpp#L1513-L1558) refreshes the
target every tick for subkind 4. Rust skirmishes use an integer vector
toward the airborne target's tile center at 40 map units per tick,
rounded per axis. Turns are instantaneous. The simulation checks the
airborne slot after movement and ignores allies and the ground slot.
It omits barrel alignment, vertical travel, target-part offsets, terrain
collisions and countermeasures. Landing or losing the target breaks the
lock permanently. The missile coasts and can hit another hostile plane.
Loss of sight alone does not break the lock. An observer can see only
the flight in visible cells. The renderer receives no future aim point.

The snapshot adds a target ID (zero after loss), two position components
and two signed velocity components per guided missile. Restore checks
the launch, speed, reachable positions and live target geometry. It
cannot reconstruct the entire earlier flight. Scripted missions keep
their existing rocket timing.

## Shore combat and projectile display at rules 113

On clear skirmish maps an idle ship and an armed ground vehicle can
approach opposite sides of the same bank. Both bots minimize the longer
approach and break ties in ship-first order. The search covers gaps of
one or two tiles in a cardinal direction and uses the first eligible
enemy in each connected region. Fogged bots keep their scouting orders.
The host records the resulting commands. This is a Rust bot decision.

The renderer interpolates two points on an existing integer flight path.
The marker loses its bearing at the edge of sight. Diagonal segments
require both intervening tiles in sight. A hit gives a brief flash at
the actual collision tile, including when a shield absorbs the attack.
A miss produces no flash. The hit never reveals a hidden launcher.
The collision event, flash and local heading history stay out of saves,
recordings and network checksums.

## Terrain and recovery controls at rules 113

Arena and dry cells without installed art use a local palette and
procedural shading. Unknown terrain heights and materials cannot
affect a visible edge. The shoreline fades onto dry ground. Waves
stop at the boundary of current sight. Neither the visible edge of
the water nor its animation changes the passability of any cell.
Model UVs, the installed terrain atlas and map coordinates for generated
ground use distinct sampling paths. Pixel colors may vary across GPUs.

The Rust client ignores synthetic key presses when a window regains
focus. A network player can click Export after a disconnect to save the
same confirmed state as F7. Host changes still require an explicit rejoin.

## Builder recovery and sight at rules 113

Rust could declare a draw with enough cash and ore to relocate a
misplaced building, harvest and produce a tank. The estimate now
allows a builder to reconnect multiple buildings by moving one plant.
It assumes a suitable location exists. A blocked island or sites too
far apart for one grid may still delay a draw. The Basin bot protects
a viable first purchase on takeover. It cannot plan arbitrary sales
and rebuilding sequences.

Spotting one tile still identifies a completed structure in simulation.
The tactical view now shows a contact on a known tile instead of projecting
the entire model and shadow across the fog boundary. An unfinished site
has separate visibility from its builder. Only sighted reservations affect
an opponent's formation, path and placement previews. Actual occupancy
still blocks movement and construction. The terminal checks for remembered
or current sight before probing a tunnel gate. These are Rust fixes.
They do not establish a C++ defect.

## Skirmish display at rules 112

Standard skirmishes use the faction hints of the local map's active starts
in player order. Missing and unknown hints use ED models. Two peers with
different art can see different vehicles and factories. All use the same
stock rules for collision, vision, weapon range and cost. The ED builder
mode still selects vehicles from the saved production designs.

Pointer zoom, middle drag, hover brackets and the Alt range overlay are
local controls. The range outline measures geometric reach from the last
confirmed tile, even while movement is being drawn. It does not reveal
targets or predict shots. Building guns have no overlay.
At distant zoom the client uses tactical symbols. Right clicks on the
minimap deliberately target terrain. Attack and harvest orders that
require an explicit target use the main view. The amber sale bar and red
manual power switch are local indicators visible only to the owner.

The window shows movement between consecutive visible steps at 1×.
It snaps on a change of viewer, layer or owner, after a visibility gap,
on an altitude change or when ground and air units share a tile. The
minimap stays on confirmed tile positions. Timing never drives movement
in the world. Critical hull smoke and the half-second destruction burst
are local effects. A burst requires a previously visible casualty and
current sight of its anchor tile. Loading a game starts without them.
Selling a building never generates a combat death effect.

The map highlights deposits in sight. A nearer deposit beyond sight
cannot mask a visible one. Extraction still follows the full simulation
order. The terminal and graphical view conceal other players' loads,
power, queues and mine targets under fog, including on allied units.
These are Rust presentation fixes. The shoreline and fog boundary use
local shading and leave pathfinding and sight unchanged.

Fog fades over known terrain only. The outer edge includes diagonal
corners and explored ground next to unseen cells. Map borders do not
cast a fog shadow. The renderer checks visibility cells on the current
layer and ignores hidden terrain heights.

F2 follows a friendly vehicle in a skirmish. F3 jumps to a recent shot
with both ends in sight. For simultaneous shots, the first visible one
in simulation order supplies the marker. It stays on the original tile
for up to 60 ticks. Loss of sight, changing viewer or layer and skipping
frames clear the old marker. No alert is saved in the world.

The manual skirmish command bar dispatches the keyboard orders.
F1 stops continuous local play. A network match continues while
the guide is open. The offline replay viewer can switch perspectives
and inspect five verified ticks. It never changes the recording cursor
or saves a partial turn. The live client has no perspective switch.

## Training missions at rules 52

The [tutorial controls](README.md#training-missions) lead through the
installed objective scripts. The Rust verifiers compare goal changes
against the ECO interpreter. Markers and instructions stand in for
scripted camera moves and dialogs. Training stops on the last goal.

- `verify-tutorial-ed1` uses four fixed 500-credit jobs, each lasting
  500 ticks. Bridge tiles, the east tunnel and both shafts follow
  lesson points. The first shaft cannot be used to return early.
  The final script checks position and an unloaded Gruz, so walking
  to the last flag also works.
- `verify-tutorial-ed2` uses nonlethal attacks in the yard. One
  uninterrupted firing delay disables the target. The repairer and
  Taiga take 40 and 80 adjacent ticks respectively. The lesson omits
  passive recovery, sale proceeds and AI logistics. Reserves from
  script players 3 and 4 share one seat.
- `verify-tutorial-ed3` starts on level 1. Dispatch selects the earned
  slot, loads one adjacent builder with 5,000 credits, unloads and
  accepts the end button automatically. The destination has a validated
  receiving pad and dry drop tile. Rust records the cargo without
  opening a second controllable board. Compare [shared variables](../src/natives_player.cpp#L171)
  and [transport timing](../src/transport.cpp#L1431).
- `verify-tutorial-lc` shares the orbital queue and power model with LC7.
  The controller and four panels arrive separately. Production uses
  LCUMO1. The rescue test checks the script's grants and free replacement
  after losing the army. Later research permissions are absent.
- `verify-tutorial-ucs` checks assistance grants and replacements.
  Nine goals are active. The UCS harvests ore directly and skips the
  ED mine lesson at index 2. Production uses fixed harvester and walker
  designs. Research and post-training free play are absent. ED holds
  position unless a peer issues orders.

## Campaign research

The [base planner](src/eco/base/research.rs) applies script grants even
across factions. Like [AddResearch](../src/natives_player.cpp#L727-L738)
and [EnableResearch](../src/production.cpp#L726-L746), it skips unknown
names. LC's startup script references five absent names in Update21,
including `RES_LC_ULU1`. The preview reports those names.

[Player::queue_with_needed_items](../src/research.cpp#L70-L99) can enqueue
part of a dependency chain before reaching a locked item. Rust rejects
the whole request. The queue uses integer time scaling and caps spending
at the contributor's balance. C++ rounds rate changes through single
precision. Test cancellation and refunds with `cargo test --lib research`.
The [campaign journal](src/journal.rs) stores ordered inputs at victory
boundaries. Rust replays the elapsed campaign ticks when a victory is
reported. This includes mission selection and excludes padding after the
result. UCS starts on a surface at tick zero. Research uses a private
first tick to initialize the base and accepts orders after that tick.
Only scripted home income funds projects. Tactical harvesting and
base construction do not affect this queue yet.

At rules 53 the [startup interpreter](src/eco/startup.rs) captures
the home player's AddResearch and EnableResearch calls on all 30
numbered surfaces. The chooser previews the opening grants as soon as
a map activates so they can qualify a launch design. In the journal
a tick pays research first, then applies surface effects in call order
and auxiliary levels in level order. A direct setup load starts at
tick one. Replay derives activation times from campaign execution.
No new permission is inferred from a later unsupported script call.
The tested LC surface scripts also name `RES_LC_SOB1`, `RES_LC_SOB2`
and `RES_LCWAA1`, which have no installed definition.

[Starting labs](src/eco/base/labs.rs) estimate power using opening
daylight, links and nearby demand. The model excludes battery discharge,
load shedding and changes during play. All three home maps have three
powered labs with the tested installation, including a damaged UCS lab.
Compare [building power](../src/building.cpp#L2798) and
[player lab registration](../src/player.cpp#L601).

[Design readiness](src/parameters/research/designs.rs) uses the highest
consecutive level supported by current grants. C++ can depend on the order
of earlier script grants when replacing a level in
[production.cpp](../src/production.cpp#L765-L855). The report excludes
mount compatibility, local permissions and available factories.

[Factory choices](README.md#choose-a-factory-vehicle) add mount,
faction and ammo checks in [production.rs](src/parameters/production.rs).
ED1, ED2 and ED4–10 allow one unshielded ground or amphibious hull with
one primary weapon. The choice is fixed for the mission. Vehicles use
Rust's direct combat model, including artillery. Splash, trajectories,
rank, resupply, shields, a second mount and refits remain
open. Later ED missions default to special loadouts. UCS2–10 accept a ground
walker. The UCS7 airfield keeps its bomber. LC1, LC2 and LC7–10 allow
ground vehicle selection. The design list omits some per-level build
restrictions. Standalone recordings can validate an installed ammo
variant but cannot demonstrate that a campaign earned it.

Tactical saves and replays carry no home queue. Orders from the local
chooser become persistent with a victory journal. To keep an order
across an interrupted battle, write a research journal before launch
and pass that same journal on resume. See the [ED example](README.md#research-between-missions).

## Skirmish results

The [C++ statistics](../src/buildinggone.cpp#L372-L380) include
destruction counts by attacker. Rust derives final balances and
surviving forces from the committed [world](src/world/report.rs).
It does not infer kills from casualties or assign a score. An eliminated
player on the winning team still wins. Only a completed skirmish reveals
other players' balances, including in replay output.

## Installed skirmish factories at rules 112

C++ [filters fitting parts](../src/production.cpp#L653) and
[adds component costs](../src/production.cpp#L1025). Rust offers one
alternate vehicle from the opening ED skirmish catalogue. Each player
started with that pair or the default. At rules 112 the choice was fixed. This models
owner-specific costs, production time and weapons. There is no mid-match
research, per-order selection, secondary gun or change to carriers. The [design checks](src/world/design.rs)
require the same opening equipment, price, build time, ammunition and
construction recipe on load. The default and its explicit equivalent
share one starting state. A campaign research grant cannot unlock a
skirmish vehicle. A rocket already in flight after its launcher dies
must still match the vehicle that fired it. The earlier loader
could accept a different weapon after a casualty. This was a Rust bug.

[Artwork](src/display/models/builders.rs) comes from the builder
recipe and each player's slot. Constructors use EDUBU1 for display
and retain their existing skirmish stats. Missing models fall back
to symbols. Neither the original mission placements nor the installed
textures participate in the match checksum.

## Queued skirmish movement at rules 106

[C++ CommandMove](../src/natives_command.cpp#L134-L144) issues a
point command. Rust adds a separate [waypoint order](src/world/route.rs)
for surface skirmish movers, excluding aircraft and ore carriers. The
eight-stop limit includes the active destination. Each stop must be
legal terrain. Adjacent duplicates are rejected. Returning to an
earlier tile is allowed. A blocked leg waits for normal movement to
become possible. Opposing movers can [use a passing bay](src/world/path/room/tests.rs)
without losing the rest of either route.

Appending preserves accumulated travel time. Arrival consumes the
destination on that tick. A single remaining leg becomes a plain
move. Snapshots record destinations in order with no path cache.
[Interchange](tests/waypoint.rs) checks a full queue across host
change, then appends another stop after two arrivals.

## Skirmish patrols at rules 103

[C++ CommandPatrol](../src/natives_command.cpp#L191-L201) forwards
three coordinates to the [patrol command](../src/commandtypes.cpp#L49).
Rust uses two endpoints on the unit’s current layer. The starting tile
is fixed when the order takes effect. [Patrol tests](src/world/patrol_tests.rs)
check that reaching either endpoint swaps the destination before firing
on that tick. The unit keeps its route through combat and loss of sight.
Both tiles must be legal and distinct. A blocked route can wait
indefinitely. Temporary traffic does not trigger an island draw.

## Hold position and idle selection

Rust translates Hold into an attack-move to each eligible vehicle's
own tile at the last confirmed turn. It does not assign formation
offsets. Local [idle selection](src/display/idle.rs) checks the same
turn and ignores pending issuers until confirmation or undo. It
centers on the displayed position. Selection never enters the replay.

## Skirmish attack-move at rules 101

The [C++ order table](../src/commandtypes.cpp#L46-L49) distinguishes
point attack, movement, hold and patrol. Rust adds a single skirmish
order for advancing and guarding. It never fires at empty terrain or
chases a retreating contact. Ships and armed ground units keep the
destination while [choosing targets](src/world/firing.rs) on their own
layer. A valid firing cycle keeps its target. Otherwise the nearest
visible hostile in range wins, with unit ID breaking ties. Distance
uses the nearest occupied tile on the target.

Movement considers contacts before stepping. Firing checks again after
movement and sight updates. Losing sight breaks a beam and preserves
the route. A stopped guard returns to idle. Aircraft still require
explicit movement and targeting orders.

## Building sales at rules 111

[C++ sale orders](../src/buildingorder.cpp#L309-L325) start or stop a
five-second timer. The [default recycle rate](../src/part.cpp#L1583)
is 50 percent. Rust applies that rate to the five completed building types
in builder skirmishes. The terminal and window issue explicit start and
cancel orders. A repeated start preserves the countdown. A producer
requires an empty queue with automatic buying off. If a lethal shot
lands on the payment tick, the building is destroyed without credit.
The C++ [dismantling path](../src/buildinglater.cpp#L169-L216) also
handles connected structures, ruins and faction-specific recovery.
Those steps and scripted changes to the recycle rate are absent here.

The draw check can fund a vehicle by selling spare buildings, including
after a final ore delivery. It keeps a donor alive through a gift and
waits for pending sales that can eliminate a whole side. It estimates
future construction and mine placement conservatively. Impassable terrain
or prolonged blockades can leave an unwinnable game open.

## Ground lighting and model shadows

Rust uses the [C++ terrain normal](../src/terrain.cpp#L503-L506) to shade
flat, textured tiles. It limits contrast and ignores unknown heights at
fog boundaries. Water, lava, ore clusters and foundations use procedural
geometry. The shadow pass projects visible meshes onto a local plane and
fades the silhouette near the tile edge. It does not cast between units
or deform the terrain. None of these choices feed movement, sight, power
generation or the multiplayer checksum.

## Switching building power at rules 110

The [C++ building order](../src/buildingorder.cpp#L105-L121) accepts on,
off and toggle. Rust sends an explicit setting in every order. This keeps
a repeated command from undoing the first one. The manual setting is
independent of available supply and survives saves and host changes.

Only the five completed building types in builder skirmishes participate.
Consumers in unit ID order take power from the nearest plant in range
with enough capacity. A manual cut releases capacity, suspending paid
production, launches, automatic purchases and power-dependent mining
and refining. Queued jobs remain refundable. A bot taking over first
restores a plant, then uses spare capacity for paid sites ahead of idle
sites. It cannot fix every overloaded grid or move a plant into range.
The draw check treats manual cuts and production pauses as reversible.

## Skirmish production pause at rules 109

The [C++ player command](../src/part.cpp#L402-L404) sets a flag for
the entire player. [Working factories](../src/buildingticks.cpp#L587-L607)
check it before the next installment. Rust charges the full price at
order time, including for manual purchases made during a pause. It also
holds completed vehicles awaiting an exit and prevents new automatic
purchases. A paused queue remains a possible source of reinforcements
and refunds for draw detection. The Rust bot resumes production on
takeover. [Interchange test](tests/pause.rs) covers movement and an
allied factory continuing while another player pauses.

## Skirmish production and draws at rules 100

- [C++ queue removal](../src/buildingjoin.cpp#L668-L705) finds the last
  matching design and can refund the installments already paid on active
  work. Each [Rust skirmish queue](src/world/production.rs) has one
  product, paid in full when ordered. Removing its last entry refunds
  one full price and releases the reserved unit capacity. A blocked
  finished order is still refundable. Earlier jobs keep their timer.
- [C++ repeat](../src/buildingticks.cpp#L678-L689) cycles the existing
  list. Rust buys one item at an empty, powered site, including one
  that was idle when enabled. Auto waits for funds or unit capacity.
  Switching it off preserves paid jobs. Cancelling the final job also
  disables repeat. Neither action changes rally orders.
- A draw check must allow for a future cancellation, transfer and
  purchase. This estimate never credits an actual wallet. Surviving
  allied builders may finance another player's factory from their own
  mines. The estimate accounts for transport and construction costs and
  counts shared ore once. A route blocked by terrain or traffic can
  still keep a game alive. See the [refund replay](tests/refund_draw.rs)
  and [builder tests](src/world/construction.rs).

## Skirmish terrain lookup on restore

The [Rust loader](src/checkpoint.rs) can search local WD archives using
the terrain checksum in a Rust save, recovery file or recording. Fresh
guests also compare starting states because two missions can share
terrain while placing units differently. Restored matches instead keep
the deployment in the file. The displayed name identifies the local
terrain source. Hidden maps still need an explicit mission name.
Builder matches also check the factory recipe against local parameters.
This lookup does not read C++ saves or exchange map files over TCP.

## Skirmish construction refunds at rules 107

An explicit abort cancels a paid site held by a living builder.
Rust refunds the entire price through the last unfinished tick.
It decrements paid construction orders and releases both the occupied
tiles and the reserved unit ID. A destroyed builder still forfeits
the payment. Completed buildings cannot be sold with this command.
Campaign construction is unchanged.

The draw check treats unfinished sites as refundable. It charges
again for every facility needed to fund a combat vehicle. A site
cannot supply both the missing factory and the cash to buy its
product. A game can end when the last refundable site completes.
See [ledger tests](src/world/abort_tests.rs), [team financing](src/world/construction.rs)
and [the three-player handoff](tests/abort.rs).

## Network setup

The Rust skirmish form accepts numeric IPv4 or IPv6 endpoints.
It treats A through F as address input while the address has focus.
Copy and paste require a port and brackets around IPv6. Scope IDs
cannot travel between machines. There is no server discovery.

A guest can [preview settings](src/peer/settings.rs) over a separate
connection. The M25I v2 request uses 21 bytes. Its 68-byte reply
includes numerical settings, open and bot masks, terrain ID, checksum
and design assignments. It sends no paths or assets. The guest
reconstructs the session locally or checks a shared save already
loaded in the window. Admission verifies the opening and claims the
slot. A preview never reserves it. Recovery and scripted games still
require manual setup.

With `--browse`, the guest checks the normal local skirmish list.
It prefers an exact match on the currently selected map, then uses
stable catalogue order. Matching terrain alone is insufficient.
Missions can share a level and place players at different starts.
A map pinned with `--mission` stays pinned. Maps whose names start
with `!` require explicit selection. Both players must select the
same construction mode.

Both the graphical guest form and `join --from-host` copy the host's
turn limit and host-controlled bot slots. See the M25K update above.
Manual joins retain the M25P
greeting and can choose different local limits. The default
uses the actual world type, including a restored builder skirmish.

The player chooses the rotating checkpoint path at launch. The setup
screen holds a copy of the recovery file it read. Cancelling a failed
connection and retrying uses that same copy. Reopen setup to load a
different one.

## Recovery after a stopped graphical match

The Rust [disconnect panel](src/display/rescue.rs) keeps the last
confirmed recovery data in memory when a network turn fails during a
skirmish. It releases the sockets immediately. Export is explicit and
the process still reports the original error on exit. A pending F8
request never writes an unconfirmed state. F7 exports a recovery file
for normal rollback negotiation. There is no automatic reconnection.

## Partial replay and checkpoint extraction

The Rust recording stores an initial save and confirmed orders.
[Range playback](src/replay.rs) skips presentation while replaying
the prefix. It verifies the suffix on a private copy before saving
the requested end tick. No unverified jump or interpolation enters
the extracted snapshot. These tools operate on Rust recordings only.

## Manual saves

The Rust F8 save belongs to the computer that requested it. It contains
the last confirmed session and excludes the camera, selection and pending
input. It does not distribute the file to other players. Use the same
file on each computer for a coordinated restart. Separate recovery files
still support negotiation one turn apart. Loaded setup verifies the
external terrain again at launch and uses the inspected save even if
the file has since changed.

## Host-controlled skirmish slots

A trusted Rust host can assign bot slots before admission. Guests still
check the opening state and every committed tick. The roster is a
snapshot. Refresh it before joining or agree on slots manually. The host
submits ordinary commands for the bots in the same order as local play.
No simulation or wire-format change was needed.

Controller assignments are local to the current connection. A bot has
no independent checkpoint and uses the host's recovery offer. Every
network guest still contributes its own offer and acknowledgement.
On reconnect the new host can explicitly change which slots run locally.
The client never makes that decision on a timeout.

## Waiting for players

The Rust TCP host can wait on 32 partial greetings alongside verified
guests. For recovery, the same 30-second limit covers both the greeting
and the checkpoint offer. The host checks each offer against everyone
already admitted. A rejected guest can retry before final confirmation.
A waiting guest does not have to start a turn to retain its slot.
Recovery still negotiates the last common checkpoint with all peers.
Transport deadlines never advance the simulation. The Rust window
displays the admission state. Guests can request a snapshot of vacancies in a fresh skirmish.
The game does not broadcast a directory or exchange invitations.

## Skirmish bots and stalemates at rules 97

The Rust arena bot now offers a gift only when its team has no mobile
units, no viable launch already queued and no player who can afford one
at a usable factory. Bots fund the smallest shortfall first, breaking
ties by slot. Their plan assumes all prospective donors contribute.
A human ally may choose to spend differently.

At rules 101 a replacement bot also looks for stranded prepaid orders
when no team member has mobile units and pooled cash cannot buy a launch.
It refunds one item from the first visibly blocked factory by unit ID.
A solo bot can use its own refund in the same turn. Empty blocked sites
switch automatic production off. Temporary traffic and unseen buildings
do not count as permanent obstructions.

Ground production can keep a game of unarmed scouts or anti-air units
alive if a producer can still launch. A building or water can block the
last door permanently. Available income includes transferable balances,
cargo and potential deposits. The estimate counts ore even when the
route is obstructed. Some unreachable deposits may still delay a draw.

## Island draws at rules 102

The Rust [island check](src/world/islands.rs) applies to stock surface
vehicles and single-tile factories. It treats every factory as capable of
deploying at any dry exit. It ignores traffic and building obstructions,
allows for fire between any pair of reachable tiles and checks for lethal
shots in flight first. Only the terrain index is cached. A change to the
surviving sides can turn an active match into a draw.

This rule can leave some genuine blockades unresolved. It does not infer
a draw from regions alone for builders, profiled vehicles, ships, aircraft
or tunnels. Clear-map bots can guard a bank opposite another stock vehicle
when neither can currently target the other. Fog scouting stays unchanged.
No corresponding C++ rule is assumed.

## Starting skirmishes

Rust's [skirmish screen](src/display/browser/setup.rs) previews both
built-in maps, installed multiplayer maps and loose terrain. The local
[catalog](src/display/browser/setup/catalog.rs) follows this installation's
naming convention. It excludes files beginning with `!` and requires
at least two player starts. A short display name can lose accents or be
truncated. The original name selects the file. Archive order and display
names are local to each client.

The setup menu supports alternating teams and a local editor for 2 to
16 slots. Every peer still chooses the same teams independently. The
browser prefers a playable map on first open, then allows manual selection
of isolated starts so players can change teams. There is no faction selection. By default installed
skirmishes use standard factories and vehicles without mission scripts.
The builder option shares ED construction plans. Each player has a fixed
opening vehicle. Start
markers guide placement. The browser can skip maps that lack a connected
set of construction sites near ore. This can change with the roster. Terrain ID
covers the shared terrain. It does not check starting positions. Fresh
launches compare the whole initial save to the preview before opening a
connection, then pass the checked session to the match. Peers still
validate the initial state, including the per-player vehicle choices.

## Campaign journal regression

The optional installed test in [research.rs](src/display/browser/research.rs)
named `installed_chooser_orders_survive_handoff_and_victory` reached
`--save-journal requires a campaign victory` on Mac with seed 12. It also
failed in isolation on 69435d32, before installed builders were added to
setup. The cause remains open. Keep the victory requirement intact when
investigating in the final campaign pass.

## Assembly points and team draws at rules 96

C++ [set_assembly_point](../src/buildingorder.cpp#L67-L82) accepts
three coordinates for several building types. Rust limits this control
to surface factories and bases in skirmishes. A destination must be
walkable land outside the producer footprint. Occupancy is deliberately
ignored during validation so a hidden unit cannot affect the result.
Like [Building::send_away](../src/building.cpp#L2611-L2630), a successful
launch takes the current point as a normal move order. No point leaves
the unit at its exit. Tunnel and teleport destinations remain open.

Rust draw checks now count teammates' transferable credits. They cannot
spend those credits automatically. Bots still manage their own wallets.
Draw detection remains conservative around blocked routes and resource
availability.

## Voluntary credit transfers at rules 95

Like [PlayerPart::send_money](../src/part.cpp#L427-L441), Rust clips each
gift to the balance available at execution. Only distinct, surviving
members of the same fixed skirmish team can transfer credits. A zero
request or empty wallet fails without changing balances. Each peer
still consumes the order number. No gift counts toward mined income.

Restores check each player's budget and a zero sum per team. A save
stores net transfers. Use the recording for individual transactions.

## Skirmish teams at rules 94

C++ [diplomacy](../src/diplomacy.cpp) can change allies, enemies and
neutral players during play. It also supports [lent views](../src/player.cpp#L254-L283).
Rust [skirmish teams](src/world/teams.rs) stay fixed from launch to
the final tick. Each player belongs to exactly one side. Members share
both current and historical sight, including after elimination. Unit
ownership, commands and accounts remain per slot. There are no
negotiated alliances or transfers at this checkpoint.

A team can win with multiple surviving players. The legacy `winner()`
accessor returns its lowest surviving slot. Use `winning_team()` for
the result shown to the player. Scripted alliances retain their own
rules and cannot be overridden by a team list.

## Point rockets in skirmishes at rules 105 and 108

The [C++ shot selector](../src/groundobjects.cpp#L434-L440) and
[lifetime calculation](../src/groundobjects.cpp#L473-L504) distinguish
point rockets from tracking missiles. Rust uses the fixed aim point for
the SR1 and MR1 rounds. The [flight model](src/world/projectile.rs)
uses integer tile centers and a straight path with no initial turn,
terrain collision or countermeasures. An entire burst travels together.
Armor rounds each rocket separately and harm 2 bypasses shields.
A shot can pass an ally and hit another enemy beyond the aim point.

The save distinguishes a shared launcher firing at an aircraft from a
separate anti-air launcher. The target slot is fixed at launch, even if
the aircraft lands or the shooter dies. Orange markers conceal direction
when a rocket first enters sight.

Rules 108 distinguish the original 40-unit rounds from the updated
60-unit rounds and the ground-only LCWHC1. This heavy weapon fires
one MIS_LCHC round at speed 55 with harm 3, bypassing armor and shields.
The projectile carries its own profile across a save or a launcher loss.
[Mixed flight](src/world/projectile/rocket_exchange.rs) swaps the
ground target and stops both launchers before the two impacts.
Dual-purpose guided upgrades and scripted missions still resolve these attacks
immediately. The four speed-160 MIS_SHIPART rounds have no stock launcher
in the inspected Parameters, Update001, Update002 and Update21 archives.
They occupy their own research group, so the [C++ ammunition upgrade
path](../src/weapon.cpp#L65-L67) cannot reach them from an equipped round.
EDWMRSHIP1–3 use MIS_MR1. EDWHCSHIP1–2 use the direct MIS_HC1.
The [installed parameter test](src/parameters.rs) checks both original
and updated tables. Custom mounts remain outside this check.

## Anti-air plasma and UFO pairs at rules 93

All 18 installed kind 13 mounts now use travel time. The two UCSCAA
weapons use a separate magazine and reload, firing one or two rounds
at 170 units per tick. They check the air slot after movement. A rising
or descending aircraft counts while its altitude is positive. Ground
units never absorb those shots. LCWUFO fires a pair at 64 units per
tick with harm 3. It bypasses both armor and shields on the ground.

[These paths](src/world/projectile.rs) use horizontal distance and
separate ground and air slots. C++ uses 3D geometry. In Rust a shot
fired straight up first checks its tile on the next tick. A missed
shot can continue after the original target lands or moves away.
The [tests](src/world/projectile/sky_test.rs) cover stacked units,
landing on impact and a vehicle firing independent guns a tick apart.

## Ground plasma at rules 92

Fifteen installed primary weapons use straight plasma rounds at 120
units per tick. Rust checks selected ammunition kind 13, ground targets,
harm 5, single or paired fire and no splash. The two dedicated air
mounts and the slower UFO pair still hit immediately at this checkpoint.

[Ground plasma](src/world/projectile.rs) uses the ion path below.
The two rounds of a paired shot share one trajectory and hit the same
unit. Each round spends shields independently and ignores armor.
The C++ simulation can resolve separate muzzle origins and 3D impacts.
Rust uses the launch tile center for both. A last hostile volley can
kill the surviving side. A skirmish waits for that volley to resolve.
Campaign objectives still use the mission script's terminal tick.

The change exposed assumptions in four demonstration pilots. LC4 now
escorts the hacker and checks replacement purchases against the script
balance. UCS2 screens the commander and withdraws it from visible
aircraft. With fog, idle UCS9 and UCS10 walkers sweep the west and
south approaches respectively. All four use existing commands and
visibility. The victory and defeat conditions are unchanged.

## Ion speed by archive at rules 91

Both ion ammunition types use 64 units per tick in `Parameters.wd`,
`Update001.wd` and `update002.wd`. The `Update21.wd` overlay sets both
to 80. Rules 90 rejected the slower profiles. Rust now keeps the selected
speed on each launcher and each shot, including shots whose launcher died.
A different speed on a surviving launcher invalidates the save. No file
lookup is needed during playback. The rounding and collision limits below
apply to both speeds.

## Ion projectile travel at rules 90

The [flight calculation](src/world/projectile.rs) uses 256 position units per
tile. Rules 90 used speed 80 for both installed ion rounds. As in
[Shot::begin_straight](../src/shot.cpp#L875-L893), divide the distance
to the original aim point by speed, round down and clamp to one step.
That gives the divisor for signed fixed-point velocity. The shot can
continue beyond its aim point until the range allowance expires.
The launch tick spends ammunition. Each following tick moves the shot
once, after vehicle movement. Earlier launches resolve first, with
shooter ID breaking ties. Incoming fire cannot cancel a simultaneous
launch.

C++ checks the path against 3D geometry, and processing order within
a map cell can change when a shot first moves. Rust starts at tile
centers and checks grounded enemies occupying the sampled tile on
the launch layer. Friendly units, terrain relief and airborne units
do not intercept it. A moving target may expose another hull. A
skirmish can still end in a draw with harmless ion shots in flight.
LC9's three borrowed tanks retain the dedicated Golan strike path.
Salvage continues to use the training channel.

[Save tests](src/world/projectile/tests.rs) reject unpaid launches, bad ages,
unknown source IDs and noncanonical order. A surviving source must
match the weapon and reload. A destroyed source leaves its launched
shot in flight. Fog hides projectile samples and suppresses trail
segments that would reveal the previous hidden cell.

The delayed-harvest ED1 verifier now issues a formation order back to
the granted base when it parks the carriers. The raid previously wiped
out the power grid, leaving the run at 7,750 credits beyond tick 100,000.
The test must withhold at least one harvest order and still reach combat
and evacuation. Normal play and the mission script remain unchanged.

## Ion weapons at rules 89

Eight ED guns select ammunition kind 12. Rust validates the selected
ammunition, fire mode, projectile count and harm flags in
[the parameter reader](src/parameters.rs). Each launch spends one
round. After shields the penetrating amount contributes ten times that
much electronics damage, capped at 1,024, with zero HP loss. See
[CActive::own_take_shot](../src/unitbase.cpp#L628-L666) and the
[ion tests](src/world/electronics/ion_test.rs). The save records how
much of the remaining damage came from ion hits. This preserves the
missing-HP check for the electrical beam contribution. Recovery
subtracts from the ion contribution first.

At rules 89 these projectiles hit on the launch tick. C++ moves them
in a straight line. Rust supports shutdown on armed ground vehicles
and ships. Other targets only lose shields. Airborne targets cannot
be hit. The Salvage training channel and LC9’s Golan objective retain
their separate mission timers. Saves must give the tracked tanks real
ion guns. A skirmish can draw when only ion guns remain.

The automatic LC7 player skips a replacement panel if the only factory
is idle and buying the panel would leave too little to build another
vehicle. This saved 80 credits without changing the objective tick.

## Climate and cooling at rules 88

The [level tile reference](src/land.rs) selects one of eight climate
classes. The same stock tile set has one identity whether the level
uses a binary ID or the corresponding teren1 through teren8 name.
Peers compare that class with the other terrain inputs. Installing
different textures leaves the simulation unchanged. Unknown tile sets
and synthetic maps without a climate use a zero floor.

The [integer daylight calculation](src/world/vision.rs) takes its
phase from the simulation tick. It refreshes every 256 ticks, using
the clear-sky table and the hull limit. Units spawn at ambient.
As in [the C++ tick loop](../src/level.cpp#L325-L357), a shot or
factory launch on a weather tick sees the previous floor. The new
floor applies at the end of the tick, including in the padded portion
of a finished turn. Padding leaves cooling countdowns paused.

A rising floor immediately warms cold hulls. Hotter units cool toward
a falling floor, keeping an existing countdown. Residual warmth can
therefore coexist with intact shields. Save checks use the daytime
maximum to distinguish definite heat damage from passive warmth.
This model omits storms and local weather effects. The ED7 pilot uses
the visible climate and hull limit to estimate damage without reading
current enemy temperatures.

## Thermal beams at rules 87

Fifteen installed ED mounts select kind 1 shots with firing kind 1,
a twenty-tick burst and harm 5. For each projectile Rust delivers a
fifth rounded down at launch, then again at offsets 5, 10 and 15.
The balance lands at 19. Each pulse drains shields first. Remaining
energy raises temperature. Exceeding hull field 17 destroys the target.
Heat falls one point every ten ticks, including during electrical
shutdown. Further hits keep the current cooling deadline.
See [the shot setup](../src/groundobjects.cpp#L473-L493),
[CActive damage](../src/unitbase.cpp#L633-L656) and the
[thermal tests](src/world/thermal/tests.rs).

Rules 87 used a zero floor. Rules 88 add terrain and daylight.
The supported installed profiles have positive limits. Zero identifies
a synthetic or unprofiled target, where unshielded heat still costs HP.
The Rust sum uses a wider intermediate, so a hit cannot wrap a hot hull
past its destruction threshold. Cover and laser walls remain open.

The demonstration pilots use Rust tactics. ED7 limits pursuit when
fog is off. ED8 groups tanks around a marked district on an open map.
ED10 uses the mission timer to organize a defense starting 3,000 ticks
before a raid and lasting 1,800 ticks after it. In UCS9, allied lasers hold
the north early under fog and walkers back away during reloads. The
mission scripts still decide outcomes.

## Electrical shutdown at rules 86

[LC pulses](src/world/electronics.rs) that penetrate a shield cost
the same amount of HP and electronics. The last working value is
vehicle field 18. Damage falls by one before actions, even when
disabled, except at 1,024 on hulls without recovery bit 0 in field 19.
See [CActive::recover](../src/unitbase.cpp#L829-L844) and the
[shutdown tests](src/world/electronics/tests.rs).

Rust keeps orders, occupancy and sight. An outage cancels a sustained
shot, pauses movement, both gun clocks, magazine refill and shield
recharge. Shots launched on the hit tick still count for both sides.
This covers profiled armed vehicles and ships, including a dedicated
anti-air mount. Aircraft, buildings, unarmed units and scripted tunnel
guns are outside this model. LC9 ion strikes, ED3 repairs and tutorial
salvage keep their mission-specific handling.

Under fog ED10 now limits pursuit of unarmed buildings to 16 tiles
and sends available couriers at tick 9,000. With a 28-tile radius the
assault split up and LC wiped out every ED gun after the first raid.
The demo still uses visible targets and briefing markers.

The UCS7 bot backs exposed walkers away from visible northern guns
three tiles before they enter firing range. Waiting until one tile
left only a ship, 905 credits and no way to reach the last buildings.
The fleet still waits for both onshore goals.

## Electric beams at rules 85

The eleven installed LC electric mounts use weapon, firing and ammunition
kind 3, an eight-tick burst and damage type 5. The
[shot timer](../src/shot.cpp#L536-L559) and
[beam update](../src/groundobjects.cpp#L473-L493) inform the Rust
[pulse calculation](src/world/firing.rs). Rust fixes first contact to
the firing tick across all cell orders. Each projectile deals half its
damage rounded down at launch and again five ticks later. Tick seven
delivers any remainder. A paired 73-point mount deals 72, 72 and 2.
Shields absorb each pulse separately and residual damage bypasses armor.

Only launch spends ammunition and starts the reload. Losing the target,
changing orders or losing the shooter cancels outstanding damage.
[Tests](src/world/firing/beam_test.rs) cover cancellation, recharging
shields and restoring a live beam. In LC3 the shot at tick 291 must
survive the tick 295 checkpoint to hit again at 296 and 298. This
mechanic excludes ED ion weapons (kind 12) and thermal beams.
ED10 starts scouting 2,000 ticks earlier to keep the bot from waiting
indefinitely for contacts under fog.

## ED carrier reservations at rules 84

[The carrier clock](src/world/economy/transfer.rs) follows the installed
EDSCA1 mount and [C++ transfer states](../src/carrier.cpp#L293-L433).
The selected mount must have frame limits 0, 24, 25 and 48. A waiting
carrier reserves a ready mine on tick 192 at the earliest. The handoff
takes 26 more ticks. Delivery takes 25 ticks from reservation. Both
actions end after 50 ticks. A carrier can move or reserve again on
the following tick. A refinery first pays 58 powered ticks after a
reservation when its queue was empty and power stays on.

Carrier motion needs no grid power. A second carrier keeps its cargo
until the previous load clears the incoming slot. Rust accepts any
adjacent tile and omits the turn toward [the loading points](../src/carrier.cpp#L510-L558).
Redirecting before transfer releases the reservation immediately and
skips the C++ cancellation animation. Redirecting after transfer lets
the arm finish retracting. Destruction of the site frees the carrier.
Power changes do not redirect a reservation in progress.

## ED refinery unloading at rules 83

A refinery has one incoming slot. The first eligible carrier by ID
uses it. The next waits with its cargo. As in [receive_loads](../src/building.cpp#L1337)
and [tick_refinery](../src/buildingticks.cpp#L472-L490), the dock
moves its load inward while earlier sales continue. The installed
EDBRE mesh has 32 frames in animation 1. Rust fixes that duration
regardless of replacement art and checks the carrier bits in field 61.
After 32 powered ticks the load enters the queue and the dock reopens.
The first payment is possible on the following tick.

The nearest powered refinery still wins. When none has power the
carrier can leave a load at an idle dock. Both clocks then wait.
Losing a site destroys the incoming load as well as the sale queue.
These rules replace the simultaneous unloads described below. At
rules 83 the transfer from an adjacent carrier is still immediate.

## ED6, ED7, ED8 and ED10 mining at rules 82

Every numbered ED mission with ore production now uses the
[ED1 timing](#ed1-mining-at-rules-79). ED3 has no mining. Each mine
chooses its vein on its first powered tick. It keeps that target
through a blackout. When two mines finish together the lower ID
extracts first. A mine that finds an empty vein at extraction loses
that cycle and searches again on its next powered tick.

The [simulation](src/world/economy/mine.rs) checks power once for all
sales and extraction work before carrier transfers. Refinery queues
advance independently. An arriving carrier uses the nearest powered
refinery to its mine, breaking ties by building ID. Rust still omits
the C++ [dock sequence](../src/building.cpp#L1307). Several carriers
can unload alongside the same refinery on one tick. The simulation
keeps credits paid before the refinery was destroyed and discards
its remaining queue.

The ED7 pilot prioritizes nearby factories, checks anti-air readiness
separately and splits the defenders at tick 32,000. Each group can
intercept raids within 48 tiles until the final wave. With fog enabled,
ED8 patrols mission markers when no unexplored tile is reachable.
These are Rust pilot choices. They do not change the mission goals.

## ED5 and ED9 mining at rules 81

The constructor arrives during the mission. Save validation counts the
earliest possible mining time from that grant. In ED5, construction
and mining already underway continue during the scripted pause in
player orders. In ED9, the pilot reserves a worker for headquarters
capture even when it is already parked beside its target. Spare carriers
can use existing mines and refineries on either map. These orders do
not change construction priorities.

## ED2 and ED4 mining at rules 80

[Timed harvesting](src/world/economy.rs) now applies on ED1, ED2 and
ED4, including carriers sent from home. The first delivery can come
from an imported vehicle without any local vehicle production. ED4
already has a plant and two bases. ED2 must build a landing zone for
imports. Save checks allow for these different starting conditions.
The mission grants and factory choices do not change EDBMI or EDBRE
timing. At rules 80 the other ED maps still use immediate transfers.

## ED1 mining at rules 79

The [mine](src/world/economy/mine.rs) searches a seven-by-seven square,
column first, including underwater ore. It debits one vein after
160 powered ticks and stages one load for 32 more ticks. The lift
duration comes from animation 1 in the installed EDBMI mesh and stays
fixed with replacement models. The parameter reader checks the dock
flags and extraction duration. See the [C++ mine](../src/buildingticks.cpp#L371-L410)
and [pickup](../src/building.cpp#L1307).

A ready load survives blackouts. The lowest eligible carrier ID on an
adjacent tile can take it on tick 192. Rust skips the dock reservation
and pickup animation. The next cycle starts on the following tick.
The mine releases its power allocation after the last pickup.
Destruction discards the staged load without returning it to the vein.

## ED1 refinery at rules 78

The [Rust refinery](src/world/economy/refinery.rs) follows the C++
[payment loop](../src/buildingticks.cpp#L317-L353) and
[sale before unloading](../src/buildingticks.cpp#L472-L490). ED1 checks
EDBRE field 65 for 50 ticks. Power loss freezes the queue, including
the closing tick. Destruction and evacuation keep the credits already
paid and discard unsettled ore. The queue stores a count because every
load earns 250 credits regardless of its size.

At rules 78, carriers collected instantly. Unloading still takes place
from adjacent tiles without a dock reservation or building animation.
Several carriers can unload on one tick. The payment rules initially applied only to ED1.
The longer ED1 gives the home labs time to finish RES_ED_MOBART during
the first mission in the seed 12 campaign test.

## Automatic courier replacements at rules 77

The [ED pilot](src/skirmish/ed6.rs) replaces a lost fleet in ED7 and
ED10 when a tank needs ammunition. It reserves construction costs, then
orders one helicopter at the first powered idle base in unit ID order
before spending the balance on combat vehicles. A queued order counts
even if the base loses power or the exit stays blocked. A surviving
helicopter with an empty hold can reload and prevents another order.

The [C++ AI](../src/ai.cpp#L2094-L2105) aims for two supply aircraft.
The Rust pilot buys one after the last loss. Players can order more.
The pilot submits ordinary commands, so old rules 77 recordings still
play their original orders.

## ED depot service at rules 77

In ED7 and ED10, EDBABs now draw 50 power each. Only powered depots
refill couriers. The bot chooses among powered depots when sending
an aircraft back for supplies. A helicopter retains its load through
an outage and can still deliver it.

The [C++ vehicle](../src/vehicletick.cpp#L164-L201) enters the building,
waits 20 ticks and checks its power on the next tick. In Rust the
[service timer](src/world/supply/depot.rs) starts on the first idle
tick next to the depot footprint, including a diagonal tile. This
keeps the tank on the map and allows several tanks to reload together.
At the check, a powered depot fills both magazines before the volley.
An offline depot starts another 21-tick wait. The lowest depot ID wins
an overlap. A move or attack order, depot loss or a complete helicopter
delivery ends the wait. The timer and assigned depot survive a host
change.

## ED helicopter production at rules 76

ED7 and ED10 can replace lost EDUAS1s even after the entire fleet is
gone. As in [C++](../src/building.cpp), an EDBBA base manufactures the
helicopter and an EDBAB depot refills it. Each commissioned aircraft
uses its own launch tick and cargo. Active helicopters deliver in ID
order, including when two bases finish together.

The [Rust queue](src/world/production.rs) charges 800 credits on
acceptance and reserves an idle base for one helicopter until launch.
The [C++ queue](../src/buildingjoin.cpp) can mix orders and spreads
payments over production. Rust pauses during outages and retries a
blocked exit without charging again. Automatic replacements came later at rules 77.

## Installed raid checks at rules 75

ED3, ED6, LC4–6 and UCS8–10 also compare saved mission profiles with
the installed map. A different seed, movement, losses, production and
scripted changes of control remain valid. For ED3 the [route check](src/surface.rs)
also rejects swapped raid and repair crew entries. This protects future
script behavior without changing combat or requiring identical C++ saves.


[ED7](src/world/ed7.rs) and [ED10](src/world/ed10.rs) now compare
saved reinforcement markers and weapons with the installed mission
before resuming a save, replay, host recovery or campaign import.
Changing a future enemy gun used to pass the roster check when none
of those enemies had deployed. A raw synthetic replay can still carry
its own scenario data. The installed checks require the local assets.

## ED10 ammunition at rules 75

[ED mission 10](README.md#ed-mission-10) shares [external supply](src/world/supply.rs)
with ED7. Two EDBABs and eight EDUAS1s serve the player. Enemy logistics
are unchanged. The ten EDUBT2s carrying two EDWHC2 guns and two EDWSR1
launchers spend four cannon or two rocket rounds on a successful
volley. The other ten tanks use self-refilling lasers. Factory tanks
keep their individual loadouts.

- C++ [loads each mount](../src/buildingloads.cpp) and can service
  multiple guns. Rust fires each matching pair together and delivers
  to that pair as a unit. A helicopter handles one group per tick.
- [C++ resets loading on delivery](../src/weapon.cpp). Rust preserves
  the firing cooldown, so a ready gun can fire on the delivery tick.
  This also applies to ED7, where the opening cannon profile is still
  a single simulated mount.
- At rules 75 both pilots refilled couriers at any surviving friendly
  depot within two tiles. Rules 77 adds a power check. Cargo stays
  pooled with no loading delay. The owner sees both missing and remaining ammunition.

## ED7 ammunition at rules 74

The [supply simulation](src/world/supply.rs) covers the 45 ED
defenders and their reinforcements from the factory. The two starting
EDUAS1 helicopters carry up to 500 weight units each. Both begin full.
After movement and before combat they refill near the original EDBAB
and deliver automatically within two tiles. Each courier services one
mount per tick, preferring dry guns, then the largest missing round
count, then the lowest unit ID and primary mount. A gun short of rounds
still observes its firing check delay.

Unlike the [C++ supply planner](../src/aiplan.cpp), this pilot uses
one pool of cargo per helicopter. No separate inventory by ammunition
type, helicopter loading delay or paid rounds are modeled. The [parameter checks](src/parameters/supply.rs)
distinguish external ammunition from self-refilling weapons. The default
factory laser refills on its own. Its rockets need delivery. Enemy waves
retain their previous ammunition behavior. Applying this model to ED1
will need a way to resupply before the builder arrives.

## UCS7 naval production at rules 73

[UCS mission 7](README.md#ucs-mission-7) supports one coastal UCSBWB
at a time with a fixed UCSUSS1 hull and UCSWSMR2 weapon. A replacement
yard can be built after a loss. The harbor occupies dry land beside a
water exit. Other designs, general naval yards and full dock geometry
remain open. The demo uses fixed coastal anchors and patrol routes.
ED and LC now fire on aircraft as well as surface units, superseding
the targeting restriction recorded at rules 69.

The [script](src/eco/ucs7.rs) counts armed ED ships. The old Rust
objective counted every ship, which prevented victory with a surviving
UCS cruiser. The [objective](src/objective/ucs7.rs) and snapshot checks
now restrict the count to ED. The [verifier](src/scriptcheck/ucs7.rs)
checks player launches separately from scripted arrivals.

## Restoring air assignments at rules 72

The engine permits synthetic scenarios for tests. The installed client
checks the opening air roster on ED3, ED6, LC2–6, UCS1, UCS3–4, UCS7–10
and the UCS tutorial. The fixed reference seed only rebuilds the starting
assignments. It never replaces the match RNG. UCS1 also checks the
command vehicle, both surface waypoints and the optional tunnel point.
The checks can reject inconsistent starting data. They cannot establish
that every casualty, position or credit in a save came from legal play.

## Opening missions and air controls at rules 72

The first UCS mission includes seven support aircraft and 18 UCS air
defenses. One defense has a separate launcher. The rest share a primary.
The UCS tutorial's ED helicopter can fly. Dual guns with no hostile
aircraft remain ground-only on the relevant ED1, LC1 and tutorial units.
The tutorial scripts still decide which units can accept orders.

The client keeps ammunition, aim and refill timers private to the owner.
Shift and right click orders movement over a stack. It does not reserve
a landing tile. The [input test](src/display/scene/air_test.rs) checks
selection, a forced move and undo.

## ED8 and ED9 at rules 71

ED8 starts with 14 unarmed EDUAS1 helicopters on the defending side.
They can fly but do not yet deliver supplies. [Flight validation](src/world/ed8.rs)
checks the original helicopter IDs and bounds the gunships' time in
flight by their wave dates.

ED9 previously counted only vehicles with ground weapons when sizing
LC waves. Native 541 with mask 0x200f also counts ten EDUMW3 escorts
carrying EDCAA1. Rust now counts each surviving armed escort once.
No aircraft can appear on this map, so the anti-air escorts have no
attack orders. The [delayed test](src/scriptcheck/ed9.rs) compares the
first wave with the installed script independently of the normal demo.
This was a Rust discrepancy.

## UCS9 and UCS10 flight at rules 70

UCS9 has ten rebel planes and four ED helicopters. The nine ED ground
vehicles that can target aircraft include three with shared guns and
three each with two different secondary launchers. UCS10 opens with
35 rebel, six player and nine LC planes plus six ED helicopters.
The bots retain their previous objectives. Support aircraft can move
and scout but do not replenish ammunition. Two rebel reinforcement
designs carry independent anti-air launchers in both missions.

UCS5 and UCS6 have no airborne targets among 616 opening placements
or in later waves. Rust omits anti-air targeting there, including on
custom factory products. The scripts check surviving vehicles without
an armed-only filter. The [factory tests](src/world/design/dual.rs)
reject an air permission added to a saved design on these maps.

## UCS7 and UCS8 flight at rules 69

UCS7 includes nine ED helicopters, four UCS support planes, shared guns
on two wave types and all 30 ED ships. Manual targeting works in local
and peer play. The ED and LC [demo bots](src/skirmish/ucs7.rs) keep
their previous surface-only targeting. The fixed UCSUA32 bomber has
range one and costs 4,100 credits. The fleet lies beyond ground range.
When the ships concentrated their range-eight fire in testing, the
bombers could not clear the fleet. The longer-range missile requires
research unavailable here. Balancing this fight for human opponents
is still open.

UCS8 models 18 rebel and seven allied aircraft, 15 dedicated flak
vehicles and secondary launchers in two wave designs. Unarmed support
planes can fly. They do not deliver ammunition. The installed army
check includes flak units even when they cannot engage a ground target.

## UCS3 and UCS4 flight at rules 68

UCS3 starts with the same player army. Rust now defaults to a paid
UCSUHL3 walker with the UCSWBMR3 missile launcher. The old plasma
design could not hit the six flying attackers and the seed 12 demo
lost at tick 14,307. The first two campaign victories unlock the missile
design. A player can still select a different product. Six enemy supply
craft fly and two dedicated flak vehicles engage aircraft. Neutral ED
forces remain outside the battle.

UCS4 keeps its ground-only factory default. Four supply helicopters fly.
Eight escorts have independent launchers. Mission placements also use
separate and shared guns. Orders for shared guns consume the same
ammunition and reload time on both target types.

## ED2, ED4 and ED6 flight at rules 67

[ED2](src/world/ed2.rs) still uses the scripted shore placement for
the whole wave. Jets take off on rally orders. The [demo](src/skirmish.rs)
prioritizes enemies within firing reach. After losing production, the
survivors defend home until the waves stop, then patrol the revealed
landmarks. Without the patrol, a run with 3,000 credits and one carrier
ended at the turn limit with five tanks idle and five UCS buildings left.
The campaign requires fewer than five buildings.

[ED4](src/world/ed4.rs) distinguishes nine supply planes from the
armed jets in the attack waves. [ED6](src/world/ed6.rs) equips the
second tank of each pair with an independent launcher. The air group
uses a shared primary. Twelve original supply helicopters have no
weapons. The three missions retain their original default ED factory
guns. Only eligible custom designs gain air targeting. Rust still
uses one primary and at most one independent anti-air weapon.

## ED3 and LC4–6 aircraft at rules 66

The [air roster](src/world/air_roster.rs) identifies deployed flight
and weapon roles even when some aircraft have already been lost. ED3
uses independent rockets on five escorts. LC4 has four UCS supply planes
and six reinforcements with shared mounts. LC5's observer and seven UCS
planes can fly. The two UCS sides have seven and six dual-purpose guns.
LC6 tracks twelve UCS transports, one LC observer, twelve dual-purpose
guns and seventeen dedicated anti-air weapons. The radar truck and
ground reinforcements remain separate from this opening list.

Transport flight does not implement automatic cargo routes. The
scripted bombing runs still follow their own timers and aim points.
The original may fire more compatible weapons on the same hull.

## Dual-purpose factories and LC2–3 at rules 65

[Vehicle selection](src/parameters/production.rs) reads the primary
weapon's air mask after the ground check. [Eligible missions](README.md#choose-a-factory-vehicle)
allow it to attack aircraft. Each paid vehicle uses its existing gun,
magazine and cooldown. The flag travels in the snapshot so a recording
can play without the installed catalog. Installed play and journal replay
also check the loadout against the local parameters. A synthetic UCS2
defense on the installed terrain used to skip that check by omitting
its factory. The client now matches the mission's expected factory
faction before accepting a result or checkpoint.

[LC2 and LC3](src/world/lc_wing.rs) track deployed aircraft and gun
assignments across losses. LC2's six dedicated flak vehicles exposed
a Rust order check that rejected vehicles without ground damage. They
can now attack airborne targets. Sending the lone observer into their
range stalled the fog demo, so the bot keeps it in reserve. LC3 uses
two observers to scout. Vehicles with multiple compatible primary
weapons still fire one, including the LC3 reinforcements. Cargo routes
and artillery trajectories remain simplified.

## ED air combat at rules 64

[ED5](src/world/ed5.rs) records the original twelve support aircraft
and twelve dual-purpose tanks across the three sides. The ambush and
later reinforcements include armed rotorcraft. A separate rocket
launcher on a later tank reloads independently. The human constructor,
factory output and carriers remain outside the scripted formations.

[ED10](src/world/ed10.rs) tracks original support craft, ten starting
rocket tanks and LC bombers by their issued IDs. A wave can arrive
while factories and home transfers are active. The bot previously
passed nearby buildings to chase distant weapons. With flying bombers
it stalled against 18 survivors on seed 12. ED now prioritizes firing
distance and uses weapon status to break ties. The campaign still
requires destruction of every LC unit. The TCP test holds ED back to
exercise the wave even when the demo can prevent it.

## Group orders at rules 63

The Rust formation planner could panic when the first group reserved
a tile occupied by a selected aircraft overhead. It now collects the
movers before excluding reserved destinations. See the [stacked aircraft
regression](src/skirmish/formation.rs). No C++ reproduction is known.

## LC1 and UCS2 air combat at rules 63

- [LC1](src/world/lc.rs) starts the last unit in each full six-vehicle
  group as a rotorcraft. The tower and standard defender share the same
  mount for both target types. The controller must supply power for the
  tower to fire. Custom guns gained air targeting at rules 65.
- [UCS2](src/world/defense_air.rs) checks ten original missile escorts
  against the installed loadouts. The LC bomber takes off without a
  rotor delay. A separate launcher on each escort has its own cooldown.
  Paid replacements do not acquire the original escorts' second mount.
  On seed 12 with fog the demo lost 102 vehicles in total and won at
  60,077. The verifier checks the script against this run's casualties.
  Combat losses can differ from C++.
- Bots respect the visible target's current flight state. Both maps
  use the existing single airborne slot and planar firing range.
  Flight on other maps still depends on the scenario and loadout.

## Shared ED carrier inventory at rules 62

The [campaign journal](src/journal/funding.rs) reconstructs both home
placements from victories. Loading takes the first available placements.
Unloading takes the last one aboard. If only the second lands, only the
first can fly again. A dead carrier retains its issued ID. Manufacturing
a new one on the surface never adds it to home stock. The original game
allows broader loading and return trips. Rust has one outbound shipment
per eligible mission and no manual return. Scripted ED6 trucks and ED8
waves remain separate from these arrivals. The installed ED5 and ED9
carrier tests trigger the builder grants directly.

## Deliveries to constructed pads at rules 61

A [single reservation](README.md#deliver-to-a-new-pad) at launch replaces
manual inter-level loading on six ED and three UCS maps. The campaign
checks the registered home, transport, route and budget. The surface
uses the same exit test as a preplaced pad. A replacement restarts
the 60-tick trip with the original reservation. No second debit occurs.
There is no visible flight or manual return trip. A demo with a pending shipment spends a turn issuing a normal
construction order when possible. The bot receives no free building.

## ED landing pads at rules 60

ED2, ED5, ED6, ED8, ED9 and ED10 now use the same permission checks as
UCS. Only the constructor can build the pad. The scripted reinforcement
counts exclude completed paid orders even after those buildings are lost.
The installed ED5 and ED9 construction checks trigger their builder
grants directly. Full campaign runs use the normal mission scripts.

## UCS landing pads at rules 59

UCS3, UCS4 and UCS6 check the opening script's last matching
`EnableBuilding` call for the UCS player and verify the UCSBLZ plan
against installed parameters. The [construction order](README.md#build-a-ucs-landing-pad)
reserves the site and charges the full price immediately. A completed
pad has 300 HP, occupies one tile and draws no power. UCS7 still
uses its existing outpost.

## Late ED factories and UCS7 transport at rules 58

ED7–10 default to shielded heavy tanks. [Production](src/world/production.rs)
attached anti-air rockets to default ED7 and ED8 tanks at this point.
ED10 gained the same behavior at rules 64. ED9 still displays the mount
without airborne targeting. Custom vehicles use one primary weapon.
Starting units and scripted arrivals retain their equipment.

[UCS7 shipments](README.md#ucs-mission-7) share ED4's flight time,
credit limit and clear exit check. The client checks both pads and
the UCSUTA1 link. A destroyed pad cannot receive the shipment.
The journal refunds undelivered money on victory. The mission pays
no remaining surface credits back to home. Carrier transfers, vertical
flight and return trips remain open.

Extra aircraft can finish exploration while enemy buildings remain
hidden. In one fog run, three bombers idled at tick 50,055 with seven
buildings left. The [UCS7 demo](src/skirmish/ucs7.rs) now uses the
shared patrol after exploration. It won from that save at tick 54,250
without reading hidden enemy positions.

## LC and UCS2 production at rules 57

The [factory selection](src/world/design.rs) changes one product per
mission. LC3–6 use static outposts. The LC tutorial retains its teaching
vehicle. Starting units, air defense and scripted arrivals keep their
equipment. Rules 65 added dual-purpose primary targeting on selected maps.
The installed-data check verifies the selected product. LC orbital
construction plans still rely on the snapshot checks during restore.

UCS2 uses three existing factories. Its demo reserves the shaft payment
before ordering walkers. The [restore check](src/world/defense.rs) uses
the builder's ID to distinguish starting units from new UCS defenders
and allows for queues lost when a factory is destroyed.

The Rust UCS5 demo now replaces its destroyed power plant even when
both factories survive. Some weapons leave the demo with no armed
units and too few credits to buy another. A surviving builder cannot
mine. The mission stays open under its existing defeat rules.

## UCS production at rules 56

The [ground kit](src/world/conquest.rs) keeps the UCS construction
vehicle, power plant, factory and power budget unchanged. The constructor
can originate from a map placement and differ from the generic kit.
The [load check](src/world/design.rs) validates the facility plans,
vehicle and bomber against installed parameters. It accepts the saved
builder profile on maps with a placed builder. Starting units and scripted
transfers keep their profiles. Changing production can change the outcome
of a demo. In particular, several selected walkers either lost UCS5 or
failed to finish in the tested interval. The fixed default remains usable.

## ED4 transport at rules 55

The [shipment](README.md#send-credits-and-carriers-from-home) checks both
installed landing pads, the transport type and the 60-tick inter-level
leg from the campaign registration. C++ also includes takeoff, descent,
loading commands and pad animations. See [transport.cpp](../src/transport.cpp#L1430)
and [player.cpp](../src/player.cpp#L1124). Rust models one optional
outbound shipment at launch, uses a free ground exit in place of a
landing socket and automatically unloads the money. There is no targetable
transport or manual return trip. Destruction of the receiving pad leaves
the shipment pending until teardown.

At rules 55 ED4 can also take the first one or both starting carriers
in home placement order. In the installed map, placements 259 and 260
are full-health EDUOH1 + EDSCA1. The repair vehicle uses the same hull
with EDREPAIR2 and stays home. Rust unloads at most one per tick in
reverse order. A carrier on the surface remains separate from paid
production even after destruction. Its home index and tactical unit ID
are different. There is no repeat dispatch or reloading survivors.
The same inventory serves constructed ED pads from rules 62 onward.

The [home account](src/journal/funding.rs) reserves the amount after
the selection tick, before further research payments. ED4's scripted
payout includes unspent delivered credits. The reservation returns
separately only when the load never arrived. A victory checkpoint is
the journal's source of both amounts, including when using `--after`.
A failed or abandoned mission leaves the input journal unchanged.

The [ED4 demo](src/skirmish/ed4.rs) scouts terrain and revisits
the four briefing sites if no new scouting target remains. The bot
uses the script markers and its current vision. This avoids a stall
with long-range artillery after the defenders disappear back into fog.

## Reviewing the next C++ changes

From the repository root, list everything merged since the reviewed
revision. These commands leave the current checkout in place.

```sh
git fetch origin main
git log --first-parent --oneline 26706288..FETCH_HEAD
git diff --stat 26706288 FETCH_HEAD
```

For each player-visible change, record the C++ commit or PR, the observed
Rust result, whether the difference is intentional or still open, and a
test or scenario that would detect a regression. Distinguish a source
reading, a controlled script run and a full match. Update the baseline
after reviewing the range. Keep the check when a difference closes.

For a simulation change, record the rules version and the first affected
turn if known. Compare the same orders on all Rust platforms, including
replay and a save spanning that turn. For display changes, check that
the simulation trace stays identical. See [verification commands](PROGRESS.md#before-pushing-a-checkpoint).

## Network play and saves

The [C++ networking guide](../docs/NETPLAY.md#saved-and-gone-on-with)
and [Rust connection guide](README.md#play-between-machines) describe
different ways to resume a game. A live handoff and replaying another
platform's file exercise different paths.

| Behavior | C++ at the reviewed revision | Rust behavior and how to check |
| --- | --- | --- |
| Starting a match | A lobby, invite and hub connect players. | Direct TCP with explicit or automatic guest slots on a trusted network. Start three peers using the README example. A waiting room shows admission progress. Invites and discovery remain open. |
| Host leaves | With an external hub still running, the remaining players can continue under a new host. | The connection ends. Reconnect all slots using `--recover` and `--host-slot`. At most one confirmed turn rolls back. Check `reconnect_after_disconnect_with_a_different_host`. |
| Network saves [#260](https://github.com/Doridian/Moon2510/pull/260) | [Clarified in #267](https://github.com/Doridian/Moon2510/blob/cfa57cf8/docs/NETPLAY.md#L467-L471). The host can save for everyone during play. Once a connection ends there are no turns to carry a new save order. A saved session can restore names and assign computers to missing players. | Each player can save at exit or keep a rotating checkpoint per confirmed turn. Players reconnect by slot. A host can assign absent players to bots with `--bots`. In skirmishes, F8 writes a shareable file on one computer. Test a different host and one stale file in `interchange_recovery`. |
| Detecting drift | C++ compares world sums every eighth turn and warns while play continues. Saved games retain their chosen C++ fixes. | Rust compares command and world results for each tick of a five-tick turn before proceeding. A mismatch stops progress. A different rules version or terrain is refused. Keep these checks even as lobby features change. Run `cargo test --locked --lib peer::`. |
| Damaged routes [#263](https://github.com/Doridian/Moon2510/pull/263) | The loader rejects invalid references in a saved region graph. | Rust stores movement state and reconstructs routes against current occupancy. There is no saved region graph to import. Test a blocked exit and a saved chase across liftoff. |

Relevant code includes [the C++ save reader](../port/runtime/wholesave.cpp),
[Rust turn confirmation](src/peer.rs), [recovery](src/peer/recovery.rs)
and [cross-platform fixtures](tests/recovery_cli.rs).

## Combat, movement and data

These are source comparisons. The examples in the right column are
checks to run when the corresponding feature changes. The simulation
currently supports one selected gun per target type, with a separate
exception for duplicate integral LC mounts.

| Area and C++ reference | Rust behavior | Check |
| --- | --- | --- |
| Mounted weapons in [vehicle.cpp](../src/vehicle.cpp#L1020-L1037) | C++ can fire several compatible guns. Rust selects the first supported ground gun and shares it for air if possible, otherwise the first supported AA gun. Matching beams and point rockets can fire together in generic placements. Mixed mounts remain open. | Equip two cannons and a child launcher. Save after one fires and inspect each reload and magazine. |
| Unarmed hulls in [deployment.rs](src/deployment.rs) | **Corrected in rules 40.** C++ needs an installed weapon. Imported Rust trucks and ships with empty loadouts now stay unarmed after a save. Only synthetic arena vehicles and generic factory products keep the random gun. | Run `empty_placement_moves_and_delivers_ore_without_gaining_a_gun` and `only_arena_units_roll_damage_even_with_otherwise_identical_stats`. Check the cargo order survives and only the arena shooter advances the RNG. |
| First shot and supply in [weapon.cpp](../src/weapon.cpp#L1658-L1676) | C++ initializes loading and requests external ammunition. Rust starts ready and tracks self-refilling magazines. External supplies are finite on supported public placements and factory launches and on the ED7 and ED10 defenders described above. | Compare first-hit ticks for a new reinforcement and an initial unit. Fire a 100-round EDWAA1 without resupply and check the 26th four-round volley. |
| Impact in [weapon.cpp](../src/weapon.cpp#L1314-L1351) and [unitbase.cpp](../src/unitbase.cpp#L647-L676) | C++ can check intervening units, heat and electronics. Rust splits electric and thermal beams into pulses. Other direct hits resolve immediately. Armed ground vehicles can lose electronics. Surface beams and ordinary kind 4 shots check units and terrain. Mesh heights and other shutdown targets remain open. | Place a friendly unit in a straight shot's path. Separately try an electronics-only hit on an unshielded vehicle. |
| Armor per projectile | **Corrected in rules 39.** The earlier Rust combined hit gave EDWAA1 75 damage against 25% armor. Four hits now deal 72. Each gun still starts one reload. | Run `installed_anti_air_damage_uses_per_projectile_rounding` and `aviation_interchange`. The latter saves between takeoff and the next burst. |
| Dry terrain in [vehicleway.cpp](../src/vehicleway.cpp) | Rust uses one dry speed and separate shallow and deep water timings. C++ can vary speed or block passage by terrain class. | Cross adjacent dry classes with different costs, including one with zero speed. Compare the route and arrival tick. |
| Aircraft in [vehicleflight.cpp](../src/vehicleflight.cpp) and [weapon.cpp](../src/weapon.cpp#L1533-L1549) | C++ has multiple height bands and most weapons use height in range checks. Rust permits one airborne slot above one surface slot, uses planar range and supports flight in generic deployments and selected scripted missions. See the [mission checks](src/world/flight.rs). Early campaign aircraft can still follow surface routes. | Fly over a moving vehicle, abort a landing, save on ascent and approach the AA range boundary at two heights. Check [flight tests](src/world/flight/tests.rs). |
| Duplicate names in [paramfile.cpp](https://github.com/Doridian/Moon2510/blob/cfa57cf8/src/paramfile.cpp#L969-L996) | [C++ #267](https://github.com/Doridian/Moon2510/pull/267) logs a warning, keeps the first definition and indexes later unique names. Rust intentionally rejects the whole table so a match never depends on which duplicate comes first. | Run `entry_names_fold_ascii_only_and_reject_collisions` with names a, A and after. C++ fixed the truncated index reported in [#266](https://github.com/Doridian/Moon2510/issues/266). |

## Campaign behavior

Rust uses mission-specific objectives and bots. The installed ECO script
runs separately in the verifier. A result that agrees on that path does
not prove every C++ callback or AI decision agrees. The following script
observations still need independent C++ playthroughs where indicated.

- **ED1, intentional.** If the entire human force dies before the builder
  arrives while LC buildings survive, Rust schedules defeat at the next
  objective poll. The script kept waiting through tick 65,536 in a controlled
  run. If the final LC building also falls, keep the builder grant.
  See [the early wipe test](src/objective/ed1/tests.rs).
- **UCS2, intentional.** Rust remembers the casualty trigger while more
  than ten enemies remain. The installed script can consume it and stop
  checking. Rust retries every 101 ticks from 60,098. If only one to six
  underground enemies survive and no builder or gate remains, Rust can
  also award victory. Losing the command vehicle takes precedence. See the
  [cleanup regressions](src/objective/ucs2/tests.rs).
- **UCS3, simplified.** Rust accepts the enabled End button immediately.
  The script's wait for player input is skipped. Check the campaign payout
  when the enemy falls before first contact in [the objective tests](src/objective/ucs3.rs).
- **Final victories, rules 51.** Each campaign ends on
  `TellCampaign(slot, 4)` without the normal payout. The result bits
  stay zero and the surface remains active. The [journal](src/journal.rs)
  validates the objective and the callback, then blocks further launches.
- **ED10.** [Final assault](src/scriptcheck/ed10.rs) includes paired
  identical gun mounts on heavy tanks. Paired guns fire together. One
  ED constructor can build. The supply aircraft can fly. Defenses
  are simplified and LC production is absent.
- **LC10.** [Mission script comparison](src/scriptcheck/lc10.rs).
  ED reinforcements share LC's slot and move under script control.
  The UCS bot targets LC combatants and ignores the ED convoy. A human
  opponent can intercept it. Shaft entrances and group routing are
  simplified. Cinematic strike damage and the return trip are absent.
  Losing all three missile tanks before arrival can leave the installed
  script polling indefinitely. Rust declares defeat 51 ticks after the
  first check with no survivors. See [the controlled reproduction](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8168036108).
- **UCS10.** The [four-player verifier](src/scriptcheck/ucs10.rs)
  checks both allies, commander loss, the clock and Golan waves. Support
  structures stay put, allies lack weapons and the artillery unlock at
  tick 60,000 has no effect on production.
- **ED9, rules 50.** The [escort check](src/scriptcheck/ed9.rs)
  follows both radar IDs, the builder arrival, headquarters capture
  and the transfer of remaining credits. Static outposts stand in for
  parts of the base defenses. Check late attacks separately since a fast
  capture bypasses the first reinforcement at tick 17,700.
- **LC9, rules 50.** The [ion check](src/scriptcheck/lc9.rs) follows
  technician arrival and disabled electronics independently. Ion damage
  and recovery apply to the marked headquarters. Other UCS buildings
  remain static. General electronic warfare is still open.
- **UCS9, rules 50.** The [alliance check](src/scriptcheck/ucs9.rs)
  tracks commander death, ED building losses and Golan reinforcements.
  ED support structures are static. The early script supply orders
  and artillery research at tick 60,000 lack a working economy.
- **ED8, rules 49.** Match the [installed capture checks](src/scriptcheck/ed8.rs)
  using an idle adjacent builder or carrier on the 101-tick poll. This
  substitutes for full building takeover. The four RCCs must survive.
  Losing one or missing a deadline fails the mission. In the installed
  script those callbacks return 9 without updating the mission state.
  The C++ callers ignore the return. See [the traces and caller locations in #266](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8166846939).
  Event 13 returns the balance to the base. The factories use the ED7 design.
- **LC8, rules 49.** The [script comparison](src/scriptcheck/lc8.rs)
  covers both layers, air attacks and 14 waves. Two permanent gates near
  points 12 and 13 connect the layers. The factories offer one heavy
  design, LCUHT1 with LCWHC1. Regular checks after tick 90,000 prevent
  a stall if the last enemy fell before the defense timer ended.
- **UCS8, rules 49.** The [verifier](src/scriptcheck/ucs8.rs) checks the
  transfer of Fang's group, hero losses, random draws and reinforcement
  counts. Five tunnel vehicles deploy at the surface entrance. The two
  halves of the entrance count as a single structure. The LC strike
  rallies to the first scripted tower before normal targeting. There is
  no artillery production or player-controlled tunnel route here.
- **ED7, rules 48.** The [installed verifier](src/scriptcheck/ed7.rs)
  checks the briefing, alliances, target points, wave requests, timers,
  goals and payout. Rust keeps a defeat scheduled at 71,984 when the
  cleanup timer fires at 72,000. The installed script can overwrite that
  defeat and stall. See [the controlled trace in #266](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8165761626).
  The original 45 defenders keep their cannon loadouts. Production uses
  one fixed EDUHT3 with EDWHL3, EDWSR3 and a level-three shield. It costs
  2,600 credits and takes 2,800 ticks. One builder can construct, the
  other two can move. Bunkers and the air base count as structures with
  no production or active guns. The bot estimates incoming damage when
  it assigns targets. The simulation resolves actual hits independently.
- **LC7, rules 47.** The [installed verifier](src/scriptcheck/lc7.rs)
  checks the normal flyover, pickup before the flyover and defeat
  without a landing. Picking up the artifact early skips the scout,
  ED activation and later attacks in both implementations. If pickup
  happens during the flyover, the installed script can skip the input
  unlock. Rust restores input in that case. See the
  [script trace in #266](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8165611292).
  The script uses the original slot numbers. Rust maps ED to player 0,
  LC to player 1 and the scripted labs to player 2.
  [Orbital construction](src/world/lc7.rs) charges on order, uses the
  installed build times and six transport slots, and refunds blocked
  deliveries. There is no physical transport flight. The available
  buildings and factory product are fixed. The research tree, returning
  home for additional units and ED carrier logistics remain open.
- **UCS7, rules 46.** The [installed script](src/eco/ucs7.rs) checks
  building counts after a loss. When the last ED and LC buildings fall
  before the same poll, it clears LC and waits for another building
  loss. Rust retains the second check to avoid a stall. See the
  [controlled reproduction in #266](https://github.com/Doridian/Moon2510/issues/266#issuecomment-8165140175).
  The installed parameters lack EDWHC3. Following
  [the C++ loader](../src/aibuild.cpp#L170), 15 battleship requests
  fail, leaving 30 armed EDUSS3 ships. Rust waits for space for the
  entire fleet before placing it. The fixed UCS airfield produces one
  bomber design and uses the factory's power demand. Haulers deliver
  ore directly to factories. ED logistics, broader production and
  equipment choices remain open. The [installed verifier](src/scriptcheck/ucs7.rs)
  checks both strikes against the script. Rust processes building loss
  after each strike. Timing of a C++ defeat inside the native call
  still needs a live check.
- **ED6, rules 45.** The [installed comparison](src/scriptcheck/ed6.rs)
  checks the two enemy timers in execution order. The air wave counts
  ground reinforcements spawned on the same tick. Only slot 0 buildings
  gate the dam sequence. Both sites require a surviving truck within
  script range at the same poll. Fewer than two trucks triggers failure
  immediately, with defeat reported on the next script wake.
  Rust keeps the supplied factories, mines and refineries. It uses the
  shared ED production recipe and one simplified ore route per carrier.
  The air wave gained rotorcraft at rules 67. The order selects a mine and
  the nearest powered refinery wins, with ties broken by ID. The
  [route test](src/world/tests.rs) covers power loss and destruction of
  the selected mine. Camera timing pauses controls, with map reveals
  and objective markers replacing the cinematic.
- **LC6, rules 44.** The [installed comparison](src/scriptcheck/lc6.rs)
  checks the radar route, guard stop, command windows, waves, outcome
  and payout. The script keeps the neutral truck handle and uses
  directional alliances. Rust hands that same vehicle to LC when the
  guard has stopped and the briefing ends. This lets LC drive it with
  normal move orders. The guard occupies its only exit. The UCS bot
  engages armed threats first. A human UCS commander can target the
  truck after handoff. The script tests the headquarters and radar at
  each poll, even while the rescue force fights. The idle test keeps
  the guard in place through two reinforcement waves.
- **LC5, rules 43.** The [installed verifier](src/scriptcheck/lc5.rs)
  checks first contact, camera pauses, friendly and hostile AI,
  building-loss events, timers, arrivals and campaign messages. The five
  cruisers are scripted. Rust treats buildings as static outposts.
  The observer gained flight at rules 66. The script unlocks construction but
  does not require a completed base to win. Rust uses the first ground
  weapon and limits allied guards to visible targets in range. For the
  UCS group attack only new arrivals receive a rally order. With at most
  five armed LC units the normal wave is always eleven units. Revisit
  the wave formula if production is added. Losing only vehicles cannot
  wake the script's result check. A player wiped out before discovery
  can remain stuck. This behavior matches the script.
- **LC4, rules 42.** The [installed mission comparison](src/scriptcheck/lc4.rs)
  checks normal difficulty, scripted strikes, controls, goals, timers and
  campaign messages. Slot 3 reports `(3, 1)` on victory and surprisingly
  `(2, 2)` on defeat. The journal preserves the latter only for this mission.
  Rust delivers the six home-base fighters and a capture vehicle to the
  landing zone after the opening strikes. This substitutes for operating
  the home base, researching LCSBC1 and arranging transfers. The mission
  script does not grant these seven units. After a hacker loss Rust permits
  a replacement through the landing zone for 800 credits and 600 ticks.
  That combines the hull and attachment costs and build times into one
  order. A destroyed landing zone cancels the order without a refund.
  The opening ED hauler routes,
  orbital construction and full UCS economy remain open.
  Scripted bombers approach from free cells near the entry marker and use
  the air layer with a four-tile blast. The hacker uses the normal attack
  order on the actual headquarters and needs 200 continuous ticks beside
  its footprint. Rust omits the attachment animation. The final alliance
  stops LC fire against UCS while the hostile airstrike continues.
- **UCS6, rules 41.** The installed script polls the third truck by identity.
  Rust stops the convoy within three tiles on both axes, so even a corner
  satisfies the script distance test. Occupied entry tiles use a deterministic
  search. Hostile fire cannot target neutral trucks. After transfer the third
  truck loss triggers defeat. Victory leaves the protection goal active.
  Rust accepts the [end button](../src/natives_mission.cpp#L182) immediately
  and credits the journal once on progression. C++ lets the player continue
  before ending. See [the verifier](src/scriptcheck/ucs6.rs) and
  [the transfer test](tests/recovery_cli.rs).
- **Orders and AI, intentional.** A scripted wave can approach an occupied
  marker while a human move still targets an exact tile. Generic fog bots
  revisit explored terrain every 100 ticks once the whole surface has been
  seen. These are Rust choices. Test a blocked wave destination and compare
  patrol commands with an enemy moved between two unseen tiles.
- **UCS1 at tick 54,000.** Both requested hulls travel on the ground.
  The script requests 20 LCUCR3 cruisers and 20 LCUFG3 vehicles.
  [The C++ loader](../src/aibuild.cpp#L174-L181) rejects the nested
  LCWCH2 guns on the latter because the first gun has no attachment
  slot. A timer probe using two scripts and four parameter sets confirmed
  this in all eight combinations. It stubbed placement and creation,
  so it verifies loadout acceptance only. The [Rust script check](src/eco/ucs.rs)
  expects 20 cruisers.
  The Rust mission advances the timer RNG without the C++ AI's attack
  groups. The 17 underground opponents start stationary.
- **Logistics, partial.** The ED3 builder can move but cannot start
  production. UCS4 through UCS6 allow direct harvesting by combat vehicles.
  UCS6 imports existing facilities as static structures. The builder can add
  working plants and factories. The bot uses a fixed patrol around LC. LC2 omits
  the eight scripted hauling routes. Recheck deliveries, armor losses and
  time to victory when adding [C++ supply planning](../src/aiplan.cpp).
- **ED5, preserved pending confirmation.** The ambush records an enemy
  vehicle count. The subsequent loss test compares the allied building
  count to that value. At a baseline of 48, 38 buildings survive the
  check and 37 fail it. Recheck event ordering before changing the rule.
  See [the controlled script test](src/eco/ed5.rs) and [#266](https://github.com/Doridian/Moon2510/issues/266).

## Replacement buildings

[Main #268](https://github.com/Doridian/Moon2510/pull/268) adds the port's
[own models](../art/README.md#the-models). [Main #269](https://github.com/Doridian/Moon2510/pull/269) adds the LC Solar Cell.
[Main #271](https://github.com/Doridian/Moon2510/pull/271) adds the Solar Power Plant.
Both clients check the installed
mesh header, node flags, barrel and animation layout before using new
triangles. The Rust graphics client reads PNGs directly, uses the intact
frame and player side color, and caps each side at 1024. Missing PNGs can
use installed TEX data. An unusable replacement leaves the original model
in place. The 64 MiB catalog reserves all resolved installed designs first.

Rust uses `MOON_MODELS` for an explicit directory or opt-out. The
renderer generates a full mip chain per model texture from the chosen
base image. It averages display-encoded channels, including odd outer
rows and columns, then filters between levels on the GPU. These extra
GPU levels are separate from the 64 MiB source catalog. The terrain
atlas stops at one texel per 64×64 tile. Rust builds seven levels from
the decoded sheet, ignoring any supplied smaller levels. The shader
clamps the sampling position separately at each level to keep adjacent
tiles out of the blend. The generated ground and model UVs have separate
sampling paths.
C++ mod and CustomWDFiles precedence rules and damage variants are open. Test `installed_buildings`, `installed_catalog_keeps_original_when_texture_fails`
and `installed_artwork_is_local_to_each_peer` with the installed archives.

[Windows startup #270](https://github.com/Doridian/Moon2510/pull/270)
keeps the C++ test harness declaration in one translation unit and
prevents a linker stub from sending the game down the test path. The
Rust executable has its own entry point. Its renderer does not link
the C++ harness. Keep native MSVC startup and replay in the build matrix.

## Other recent C++ work to revisit

| Change on main | Rust status and next check |
| --- | --- |
| [Research tree #248](https://github.com/Doridian/Moon2510/pull/248) | Open. The journal advances wins and credits. Auxiliary base scripts receive messages, but research and units do not transfer. Test research persistence at the next mission boundary before porting the UI. |
| [Hero retrieval and UCS camouflage #255](https://github.com/Doridian/Moon2510/pull/255) | Open. Rust skirmish bots have no corresponding hero transport or hidden group planning. Preserve the C++ home-position and research prerequisites if these modes are added. |
| [Damaged file checks #250](https://github.com/Doridian/Moon2510/pull/250) | Partial. The Rust loaders validate the supported formats independently. Recheck malformed data for each newly supported format before placing objects or advancing a tick. |
| [Surface view of tunnels #244](https://github.com/Doridian/Moon2510/pull/244), [water #254](https://github.com/Doridian/Moon2510/pull/254) | Rust switches layers explicitly and uses tactical water rendering. Check fog and selection separately on each layer. Visual water changes must leave path costs unchanged. |
| [Building clipping #264](https://github.com/Doridian/Moon2510/pull/264), [texture unpacking #265](https://github.com/Doridian/Moon2510/pull/265) | Different renderer. Test a tall model with its anchor below the viewport and first use of a large texture. The C++ fixes alone do not establish Rust behavior. |
| [Crash notice #261](https://github.com/Doridian/Moon2510/pull/261) | Open. Rust reports CLI errors and recovers from a file selected by the player. It lacks the C++ next-launch crash notice and log location. |
| [Asset review tools #257](https://github.com/Doridian/Moon2510/pull/257) and [#258](https://github.com/Doridian/Moon2510/pull/258) | Shared repository tooling. These do not add an in-game Rust feature. Keep asset inspection separate from simulation inputs. |
