# Rust client

See [port progress and handoff notes](PROGRESS.md) for tested checkpoints
and [behavior differences](DRIFT.md) for the comparison with C++.

The Rust client runs skirmishes and selected ED, UCS and LC missions.
It reads installed maps, vehicle parameters and artwork from the player's
installation. The included test arena needs no installation.

## Watch or play

From `rust/` with stable Rust and the native linker for your platform, run

```sh
cargo run --locked --features graphics -- skirmish
cargo run --locked --features graphics -- demo --window --arena --seed 12
cargo run --locked --features graphics -- play --window --arena
cargo run --locked --release --features graphics -- play --window --browse "$WD" --fog
```

The **skirmish** screen needs no installation. Choose Arena for 2 to 16
players or Basin for 2 to 4 builders. Click the arrows, or use Up and
Down to select a setting and Left and Right to change it. You can pick
two alternating teams, enable fog, change the seed and watch the bots
or command player 0. Press Enter for local play, N for a
[network match](#play-between-machines) or Escape to exit.

The setup preview shows terrain and player starts even with fog enabled.
Fog takes effect in the match. Press **T** or click a player under the
map to edit teams. Choose a player with Up or Down and a team with Left
or Right. You can also click the team number. R resets the draft to two
alternating sides. Enter applies it and Escape discards it. Keep at least
two opposing teams. To return to free-for-all, change the Teams row.

Pass `skirmish --teams 0,0,1,1 --fog` to start with a custom team layout.
Changing the player count resets
custom teams to alternating sides. Basin caps the count at four. Direct
`play` and `demo` launches skip this menu.

### Game menu

For the installed interface, set WD to the game's WDFiles directory and run

```sh
cargo run --locked --release --features sound -- menu "$WD"
```

To check native window support without opening a visible game, use
`menu --check "$WD"` on a desktop with a GPU or software Vulkan.
This presents the menu, setup and a local 3D match on one hidden
window. Simulated clicks change and restore the minimap, cancel Save As
and confirm leaving the match. Every step checks the opening state. It needs window system
access and installed game data. It leaves profiles and saves untouched.
On Linux the hidden checks require X11, Xwayland or `xvfb-run`.
The regular client still supports Wayland.

For multiplayer use `menu --check-network "$WD"`. Two hidden windows
open the multiplayer form. The host listens on a temporary loopback
port. The guest fetches settings and joins separately. Both render
the opening. Player 0 enables idle guard while player 1 pauses production.
The check verifies both orders and their effects on each seat, compares
the serialized games at tick 5 and returns to setup. This check uses the local TCP stack and leaves
the clipboard alone. It does not exercise a LAN connection.

Run `cargo test --locked --features graphics --bin moon2510 arena_network_first_turn`
from the Rust directory for a headless TCP check without installed assets.
It compares the two client saves with an independent turn on the Arena map.

Use **S** for local play, **M** for multiplayer, **R** to resume,
**I** for missions, **O** for settings and **Q** for the quit prompt.
F11 toggles fullscreen. Settings choose initial rules, interface style,
camera heading and view, models or symbols, map and panel visibility,
compass, order markers, health bars, command hints, pointer style,
edge scrolling and, with sound support, effects. Use Left or Right to
change the focused row. F5 saves to the named profile. Until saved,
changes apply to this window only. Profile versions 1–3 load with the
compass visible, selection and pending order markers, and automatic
health bars. Saving writes version 4, which older clients cannot read.

In the local player dialog, type a name or choose one with Up and Down.
Enter continues without writing a profile. **Save & play** or **F5**
stores the selected preferences in `moon2510.profile` in the working
directory. The last saved profile loads first. Up to eight names of 1–24
ASCII letters, digits, spaces, underscores or hyphens are supported.
Local names have no effect on peer identity or the simulation.

Use the mouse wheel or trackpad to browse maps, factory designs,
missions and files in Resume. Scrolling stops at the ends and leaves
the highlighted item unconfirmed.

In setup, **M** opens the map list. Hover or move the highlight to inspect
dimensions, climate, start count, usable slots and total ore. Enter or
click chooses the map. Escape leaves the setup unchanged. In a local
match opened through the game menu, press Escape and confirm to return
to setup. Press Escape again to return to the main menu.

New profiles start with builders, which every public map supports. For a
fresh installed skirmish, **B** cycles placements, builders and stock rules. Check the map after switching. Browsing can move to an
eligible map and reports skipped rules. A pinned mission stays pinned.
Reset custom factory choices first. **P** shows the local roster with
starts, factions, teams and factory choices. Select a seat or press **W**
to watch bots. Enter applies, Escape discards. Network seats are separate.

In network setup **Copy** shares the configured host IPv4 or IPv6 address and
port. A host waiting in setup can also use **Copy invite** while a guest
slot is open. This uses the address of the running listener.
**Paste** fills the guest form and clears the previous host preview.
Ctrl+C/V or Command+C/V also work. Fetch with **F** or connect with
**Enter**. Use an address the guest can reach. A wildcard bind address
cannot be copied, and loopback only works on the same machine.
After a fetch, choose a seat marked **Open**. This list reflects the
last reply. If another guest gets there first, press **F** or click
**Refresh seats** on the error screen. Review the updated seat and
press Enter to request it. Escape returns to the form. After a failed
join the old list expires even if the refresh is cancelled.

In a network game launched from the main menu, Escape requests a return
to setup. During a pending turn, Escape again cancels the request. After
the turn confirms, Enter disconnects and Escape keeps playing. A fetched
guest must refresh before a rematch. If a turn fails, export recovery
with F7. Press **R** or click **Recovery setup** to review the same map,
address, controller and seat assignments. Enter starts the connection.
Escape on the failure screen keeps the previous opening. You can also
reopen the exported file through Resume.

**Resume** lists Rust skirmish saves (`.save`), recovery files (`.resume`)
and recordings (`.rec`) in the working directory. Tab cycles filters and
S sorts by time, name or size. Each row shows age and size. Select a
long name or hover over it to see up to 72 characters below the list.
Hovering leaves the selection for Open unchanged.
F5 or **Refresh** rescans the folder,
keeping the selected path when possible. Enter or a double-click opens
the selection. If its size or modification time changed, review the
updated list and open again. Filtering and sorting read only metadata. F8 quicksaves and named saves
can suggest the player slot. For Save As, use up to 32 ASCII letters,
digits, spaces, hyphens or underscores. Repeated saves keep separate
files such as `Ridge--p2-t48.save` and `Ridge--p2-t48-1.save`. Check the controller before launching.
Resume uses the checked checkpoint or replay data from the selected file.
Network recovery opens the connection form. For an F7 export such as
`moon-p3-t45.resume`, the form suggests P3 when the filename matches
the local tick and roster. The name never assigns a seat. Check your
slot and the host before joining. Direct command lines still work
independently of the menu.

### Perspective camera

With installed terrain and models the surface opens in perspective.
Press **Backquote** (the key above Tab on a US keyboard) to switch
between perspective and overhead. **F10** independently switches between
models and symbols. Tunnels stay overhead. The wheel zooms at the
pointer and middle drag pans. A 40-point trackpad scroll zooms by one
wheel step at any display scale. In perspective, hold **Shift** when
starting a middle drag to rotate the map about the camera focus.
Dragging right by half a window turns 90 degrees clockwise. A two-finger
rotation gesture also works on supported macOS trackpads. Neither
gesture cancels vehicle tracking. Press **Semicolon** and **Apostrophe**
to rotate by 15 degrees at a time and **Backslash** to reset north.
The minimap stays north up. Its gold arrow points toward the top
of the rotated view. The arrow keys pan in screen directions. Enable edge
scrolling in Settings to pan near the outer four logical pixels of the
playable area, including while paused. Menu and drag gestures suspend it.

Set `--yaw 330` for a clockwise starting angle, including on Arena
and Basin. Windows, screenshots and frame exports accept whole
degrees from 0 to 359. Camera settings stay local to each player.
They do not change orders, saved positions or replay data.

For an island base with power, defenses and airfields, use

```sh
cargo run --locked --release --features sound -- play --window --mission "$WD" aegeansea --placements "$WD" --players 4 --seed 12 --yaw 330 --sound "$WD"
```

For a smaller opening force on land, replace `aegeansea` with
`marenectaris`. Press **Enter** to run or pause, **Space** to step
a turn and **F1** for orders. Pick a vehicle with left click, then
right-click open terrain or an enemy.

### Installed skirmish interface

Manual skirmishes with an installed interface open with a bottom bar.
The map and panel icons toggle those panels independently. The layer
icon appears beside the map toggle on maps with tunnels. The views
icon opens the saved camera positions for this layer. Click the map to pan or right-click
a destination with a vehicle selected. The selection panel shows health,
orders and production. Click a group member to select it or Shift-click to
remove it. For more than 24 members, use **Next** or **Prev** above
the group. Orders apply to the whole selection across pages.
The buttons on the right change with the selection. **Menu**
opens the available save, help and camera actions. Tab cycles Vehicles,
Buildings, Production and Views. Shift+Tab cycles back. Use Page Up or
Page Down to change pages or scroll over the list. Opening Menu pauses a
running offline match. Escape closes the menu and restores play.

Choose **Options** or press **O** while the menu is open. Use the arrow
keys or mouse to change the camera, models, map, selection panel,
compass, order markers, health bars, hints, pointer or edge scrolling. With sound support, adjust effects in 10%
steps. Escape returns to the match menu. Use Settings on Home for
changes you want to keep in a player profile.

Under **Order markers**, choose **Selection + pending**, **All owned
units** or **Off**. During play press Ctrl+O (Command+O on macOS) to
cycle forward. Hold Shift as well to reverse direction. The tactical
map and minimap use the same setting. Both mark the ordered source of
an empty harvester. With cargo they show its delivery site if known,
otherwise the source stays marked without a return line. Order details remain available
with markers hidden. O by itself still switches power on a selected site.

Hover over the credits on the bottom bar to compare the displayed
balance with the amount available after pending purchases, refunds
and gifts. Power totals reflect the displayed tick. The selected site's
**PLAN** line previews the effects of unsent switches on its power supply.

Hover a command or bottom bar control for its shortcut or effect. Disabled purchases show
the reason and ignore left clicks. Right-click a production button to
cancel the last queued item of that type when its refund is shown. This
works even when low power or funds prevent another purchase. A factory
shows progress on the current
job, the queue and pending changes. A builder shows the site, price or
refund. Hiding the compass also frees the terrain beneath it for orders. A single owned unit with a loaded model has a 3D portrait. Its
view stays fixed as you rotate the map. Click the portrait for statistics
and click again for the model. Damage is per mount before armor. Symbol
mode and units without a model show statistics directly. The pointer uses local artwork
to indicate movement, attack and unavailable targets. It does not
guarantee a route through unexplored terrain.

Press **/** to switch between these controls and the diagnostic HUD.
Through the main menu, **Watch bots** and **Replay** use a read-only
panel. A replay offers viewer, tick and turn controls. H hides its HUD.
A finished local game stays in the window until you leave. Only verified
final outcomes show results. Direct recordings, direct bot launches,
campaigns and games without a compatible interface keep the diagnostic
HUD. See [the UI checklist](UI.md) for remaining work.

### Veteran vehicles

In skirmishes, vehicles with a fixed weapon profile earn a rank on
their first hostile kill, then at 4, 12, 28, 60, 124, 252 and 508.
Each rank adds 10% of the original hull maximum. Units keep their
remaining health fraction, rounded down to a whole point. Your own
selected vehicle and terminal roster show the rank and kill count
after the first promotion. For example, `R2 KILLS 5` is rank two
with five kills. This includes Basin tanks and installed placements.
The synthetic random guns on Arena do not earn ranks.

Only the first lethal hit counts. A shooter must survive the tick and
a projectile can earn a kill after you have changed orders. Selling a
building gives no kill. Earned ranks survive saves and host changes.

Each rank adds 10% of base damage per round and cuts 10% of base
loading time. Each bonus rounds down separately. A two-round volley
of 20 damage per round becomes two hits of 22 at rank one. A beam
with 12 ticks of loading and nine ticks of sustained fire now takes
11 ticks to load and still fires for nine. A promotion leaves existing
reloads, active bursts and rockets already in flight unchanged.

At four kills, a vehicle gains one tile of weapon range. At 60 it
has two extra tiles. Weapons with reduced range apply their normal
scaling to the bonus too. At 28 kills, daylight sight increases by
one cell of four tiles. Allies receive the same extra visibility.
Night still reduces sight and underground vision stays at one cell.

### Combat sounds in the window

For shots, beams, impacts and explosions, enable the optional `sound`
feature and pass the directory containing your installed `Sounds.wd`.
The feature includes graphics. On Linux, install ALSA development
headers and pkg-config first, for example `libasound2-dev` and
`pkg-config` on Debian or Ubuntu.

```sh
cargo run --locked --features sound -- skirmish --sound "$WD"
cargo run --locked --features sound -- demo --window --arena --sound "$WD"
cargo run --locked --features sound -- replay match.rec --window --arena --sound "$WD"
```

Use the same option on windowed hosts and guests. Each player chooses
independently. No sound data travels over the network. If the packs
or output device fail to open, play continues silently. If the device
disappears during play, the client opens the current default device once.
Without one, raise the volume in Options after reconnecting it. Omit `--sound`
to leave the device closed.

Only newly displayed combat in your view can trigger effects. A shot
requires sight of both endpoints. Reviewing earlier ticks stays silent
until you pass the furthest tick already viewed. During fast playback
a skipped frame can also skip a sound. To export every tick to WAV,
use [replay clip export](#export-a-replay-clip) with `--effects`.

### Installed skirmish maps

Set `WD` to your local WDFiles directory. Use the Map arrows to cycle
through the installed multiplayer maps. The browser opens on the first
map that avoids an immediate draw if one exists. The list skips maps with too
few starts for the chosen roster. Changing the map keeps your teams.
When several maps fit, press **M** or click **Map List**. Use the arrows
to move, **Page Up** and **Page Down** for ten at a time, or **Home** and
**End** to jump to either end. **Current** marks the map in setup. Click
a row or press **Enter** to preview that map. **Escape** returns without
changing it. Start the match separately from setup.

You can also pin a map by name or load loose terrain with generated starts.

```sh
cargo run --locked --release --features graphics -- skirmish --browse "$WD" --fog
cargo run --locked --release --features graphics -- skirmish --mission "$WD" Duel
cargo run --locked --release --features graphics -- skirmish --land my-map.lnd
```

By default you start with a factory and a vehicle. They use
standard skirmish rules without scripted placements or objectives.
On installed maps the starting slot selects local UCS, ED or LC artwork.
The choice changes neither unit stats nor the price of new vehicles.
The preview shows the actual starting positions, including any
adjustments to reach dry land. The setup screen verifies the map again
before starting. Reopen setup if you replace the files.

For the vehicles, ships and factories already placed on a map, add
`--placements "$WD"` to `--browse "$WD"` or `--mission "$WD" NAME`.
The setup list counts owners with usable units. A side without a
factory gets a start pin on a vehicle. This mode uses skirmish
victory conditions and excludes scripted objectives.

With two players on Aegean Sea, the ED and UCS factories are on
separate islands. Their current tanks cannot cross the water or fire
across the gap. The setup screen and terminal warn about the risk
of a stalemate. You can continue, add a third player for LC hovercraft
or use a connected map.

In the map browser setup, **R** or **Find another map** appears for a
draw at the start or a land-route warning when alternatives exist.
It previews the next map without either warning, preserving your roster,
teams, fog and seed. The check cannot guarantee the armies will meet.
A pinned mission stays pinned. Press Play separately to launch.

With `--placements` on Aegean Sea, each player starts with 600
credits. The first factory for each owner sets the vehicle design
for all of that player's factories. Select a factory to see the cost
and build time. Payment happens when you queue the order. Cancelling
refunds it in full. Production continues across a save or host change.

A powered ED or UCS factory draws 50 power, an LC factory 100.
This includes idle factories and paused queues. Press **O** to switch
a factory off and free that power. A blackout or manual shutdown stops
work without cancelling the order. Once power returns, work resumes at
the same cost and with the same number of ticks left. Placed factories
cannot be sold.

On Aegean Sea, an ED factory occupies four tiles, a UCS factory five
and an LC factory nine.
Click any occupied tile to select it. A new vehicle leaves from a free
tile on the perimeter. Blocking every exit holds the completed order.

| Side | Vehicle and gun | Update 21 credits | Ticks | Targets |
| --- | --- | ---: | ---: | --- |
| UCS | UCSUSL1 with UCSWTCH1 | 400 | 700 | Ground and air |
| ED | EDUST1 with EDWCA1 | 600 | 1,200 | Ground |
| LC | LCULU1 with LCWCH1 | 400 | 500 | Ground and air |

The LC hovercraft repairs one HP every 16 stationary ticks. The
original archive prices it at 300 credits and takes 400 ticks,
so peers should use matching installations.

On public maps, `--placements` also loads the ED and UCS small towers
that belong to participating players. These fixed guns automatically
defend against ground and air targets. They have no switch or sale
command. Four-player Aegean Sea has 241 of them and Mare Vaporum has
six.

On Aegean Sea, 101 ED and 121 UCS defenses also depend on power.
All 121 UCS sites and the 33 ED heavy towers have guns that can
engage aircraft. A relay can carry
power to distant positions, and destroying it can cut off several
towers at once. A reactor stays with its original plant. Select your
own sites to inspect power, barrel count and reload. Four ED heavy towers, one other ED gun and two UCS towers start
without power. All four triple guns on Mare Vaporum lack a power
source. Artillery remains absent.

LC defenses use their own solar grid. On four-player Aegean Sea the
LC player has 80 defensive towers, 39 panels, four controllers and
three batteries. Panels charge the batteries in daylight. Guns draw
on stored power after sunset. The HUD shows your own solar output,
spare power and charge. Allies share sight but keep independent grids.

On Mare Vaporum the ten LC towers have no grid. In Update 21 they
remain offline. In the base archives the same guns need no power.
All peers must use the same archive versions.

Aegean Sea has eight supply centers and Mare Nectaris has four. Each
draws 50 power while switched on. Press **O** to free that power.
Supply centers cannot be sold. They do not refill nearby towers automatically.

On Aegean Sea, select an ED or UCS airfield or an LC factory and press
**C** (terminal `courier ID`) to order one unarmed aircraft. A courier
takes 300 powered ticks and costs 400 credits in the base game. Update 21
charges 800. Gather ore or have an ally transfer the difference if the
opening 600 credits fall short. **X** cancels and refunds the purchase.
LC shares one queue between vehicles and couriers. Empty the vehicle
queue and disable repeat before ordering a courier.

Select one courier and right-click your supply center, depleted defense
or vehicle. In the terminal use `supply COURIER_ID TARGET_ID`. This
sends a single move to a visible clear landing tile. It does not follow
a moving target. Shift keeps the normal waypoint controls.

You can also land manually on a clear tile within two tiles of your powered
supply center. Keep it idle for 40 ticks to load 500 rounds. Then land
within two tiles of a depleted defense or vehicle. Keep
both stationary for 30 ticks to transfer ammunition. A vehicle can
hold or fire while waiting. Each gun takes only complete volleys. A quad
tower needs two trips from empty. The nearest eligible recipient takes
priority over a depot. Moving away interrupts service. A power cut
restarts loading, but a loaded courier can still deliver. Select the
courier to see your cargo, nearby sites and service progress.

A takeover bot routes inherited couriers to your own units. It keeps
existing flights and active transfers, sends idle couriers to empty
guns first and can turn a supply center back on to load. It does
not buy new couriers.

New ED factory vehicles carry 60 rounds. UCS and LC carry 100 and
draw from the same magazine against ground and air targets. Empty
vehicles can still move. Select your vehicle to check its ammunition.

On Mare Nectaris and Mare Vaporum, check the cost per shot on your
starting vehicles. A twin-shot gun with 50 rounds can fire 25 times.
An LC vehicle with four linked launchers fires two rockets per gun
and spends eight rounds in all. Its stock is shown per gun. These maps
lack a way to launch couriers, so budget those shots for the match.
Weapons with automatic reloads still replenish their own ammunition.

On public maps with the original artwork, **F10** also toggles trees.
Zoom in to see them on dry, visible surface tiles. A tree disappears
while a unit or construction site occupies its tile. Trees never block
orders or paths. Missing tree images have no effect on a match.

Select one of your fixed defenses to see the rounds left per gun.
Each firing barrel spends one round. The ED heavy tower has a
ground-only cannon with 100 rounds and twin guns with 200 rounds
each. The twins engage ground and air targets. Either group can keep
firing when the other runs dry. An empty tower stays silent. Towers placed by a
builder still have unlimited ammunition.

For a construction game with 2 to 16 players, add `--builders` to
`--browse` or `--mission`. Each player starts with a builder and 20,000
credits. In setup **C** cycles through 5,000 to 100,000 credits, the amounts
of the installed game types. `--credits N` sets one of them directly. All
players get the same, and guests take it from the host's settings. The browser skips maps where it cannot place the selected
number of builders on connected dry ground near ore. Start markers
are preferences. Mare Nectaris has five markers but fits 16 builders.
Check the preview to see where you will begin.

```sh
cargo run --locked --release --features graphics -- skirmish --builders --browse "$WD" --teams 0,1,0,1
cargo run --locked --release --features graphics -- skirmish --builders --browse "$WD" --players 16 --fog
```

For installed construction maps, point the browser at the full
WDFiles directory. The power plant, base, mine, refinery and factory
need their original mesh headers to define occupied tiles. The F10
symbol setting and optional replacement art do not change those tiles.

### ED small towers

In an installed builder match, select your constructor, press **K**
and click an open tile. The terminal command is `tower BUILDER_ID X Y`.
A tower costs 200 credits and uses one tile. Build as many as you have
room and credits for. Update 21 gives it 500 HP and a build time of
300 ticks. The base archives give it 350 HP and a build time of 500 ticks.

The gun opens fire on visible enemies within reach. It needs no power
plant. **O** disables or restarts it. The same gun covers ground and
air targets, so firing at either starts a shared reload. It stops aiming
when switched off or up for sale. The mechanical reload continues.
A sale takes 100 ticks and returns 100 credits if the tower survives.
Use **F10** to switch between the installed model and a tactical symbol.

### Skirmish factory choice

In fresh construction games on installed maps, press **L** or click
**List** beside **Factory** to compare the opening vehicles. The table
shows cost, build time in ticks, HP, armor, range in tiles and damage
per volley before defenses. The highlighted design also shows the
weapon effect, shots per volley and nominal delay. Range preserves
half tiles when present.

Click a numeric heading to sort and click it again to reverse. **S**
cycles the six statistics, **R** reverses the current statistic and
**0** or **No.** restores catalog order. The highlight follows the
same vehicle. Sorting stays local and leaves player assignments intact.

Use the arrows or Page Up and Page Down to browse. Home and End jump
to the first and last designs. For up to six designs, the panel can
also show assembled models from the installed files. Click a model
or row, or press Enter, to apply a choice to the setup preview. The
table works even when models are missing. Escape leaves the preview
unchanged. The match starts separately.

Press **D** or click **Factory** to cycle through the same choices.
By default the choice applies to everyone. Click a player button to
toggle that player's design. Use **0–9** for P0–P9 and **F1–F6** for
P10–P15. Gold buttons mark players using the custom vehicle.
Other players keep the default. The preview shows
both prices and build times. Clearing the last gold button restores
the default for everyone. The built-in Basin keeps its fixed vehicle.

Use `builder-designs` to list eligible hulls and weapons. For example,
give players 0 and 3 the alternate vehicle in a four-player game,
or players 0 and 15 on Mare Nectaris.

```sh
cargo run --locked --release -- builder-designs "$WD"
cargo run --locked --release -- demo --builders --mission "$WD" 'Every Army' \
  --players 4 --teams 0,1,0,1 --factory-design EDUOH1 EDWCH1 --factory-slots 0,3 --fog
cargo run --locked --release -- demo --builders --mission "$WD" marenectaris \
  --players 16 --factory-design EDUOH1 EDWCH1 --factory-slots 0,15 --fog
```

List each selected slot once, from 0 through the last player in the
match. Assignments follow player numbers, including bots, regardless
of team or host. Omit `--factory-slots` to apply the choice to everyone.
Use matching settings on every peer or fetch them from the host. On load,
recovery or replay, use the original map with `--builders` and omit
both factory options. The checkpoint carries the assignments.

When some players start with the alternate design and others with the
default, either side can switch during play. Select your factory, empty
the queue, turn off automatic production and cancel any sale. Press
**D** or click the alternate offer to change the line. Confirm the turn
before using **B** to buy. In the terminal, use `design UNIT default` or
`design UNIT alternate`. The choice survives a factory rebuild. Tanks
already on the map keep their equipment. Uniform starts keep one design.

### Mission browser

Set `WD` to your local WDFiles directory for the mission browser. Click a
mission or use arrows or number keys to select it. Press Enter to launch
or Escape to cancel. Use `demo` in place of `play` to watch the bots.
These are standalone missions. Use `--campaign` for campaign progression.

The window uses wgpu with Metal, Vulkan or DirectX 12. In local arena play you
command player 0. Bots control the other players. The simulation starts paused
for a human and advances five ticks per turn, at four turns per second when running.
The window plays back the five ticks of each committed turn at 20 Hz. It shows
the selected unit's orders, health and cargo. Shots and order markers are local
display effects and stay out of saves and tick checksums.

| Control | Action |
| --- | --- |
| Left click | Select one of your vehicles or buildings |
| Menu → Production | See paid jobs, tick progress, power and repeat status across your production sites. An asterisk marks a planned queue change. Click a row to select and center. |
| Menu → Vehicles or Buildings | Browse your units on this layer, including those outside the viewport. Click a row to select and center. |
| N or Shift+N | Select and center on the next or previous vehicle on the current layer, including busy vehicles |
| Double click your vehicle | Select your matching vehicles in view on this layer in a manual skirmish. Hold Shift to add them. |
| Drag with the left button | Select your vehicles in a rectangle |
| Shift and left click or drag | Toggle a vehicle or add vehicles to the selection |
| Left click or drag on the minimap | Pan without changing selection or issuing an order |
| Right click on the skirmish minimap | Move the selection or set a rally point. Ctrl or Command adds a waypoint. A and Q also work. This always targets terrain, even on an enemy or deposit. |
| Right click | Move a formation, attack an enemy or harvest an orange deposit with one vehicle |
| Ctrl and right click | Append a skirmish movement waypoint. Command also works on macOS. |
| Shift and right click | Move over a tile without issuing an attack, even when an enemy is there |
| Right click with a skirmish factory or base selected | Set a rally point. Right click the building itself to clear it. |
| R / Shift+R with one skirmish harvester selected | Center on its ordered source or its delivery building. Shift+R needs a known destination. |
| R with a skirmish factory or base selected | Center on its current or queued rally point. |
| D | Switch an idle factory between the two starting designs in a mixed builder match. Hover Default or Alt to compare saved stats and click the other design to switch |
| B | Queue a carrier at an ED base or a combat vehicle at a factory |
| X | Cancel an unfinished skirmish building or the last paid item at a factory or base for a full refund |
| Y | Start or cancel the sale of a completed skirmish building |
| O | Switch power on or off at the selected skirmish building |
| V | Toggle automatic production at that skirmish site |
| P, H, M, R or F, then right click | With the ED builder selected, place a power plant, base, mine, refinery or factory on a highlighted tile |
| 8 | Cycle through your surface anti-air units and towers |
| 9 | Cycle through aircraft you can control |
| 0 | Cycle through your ships on a placement map |
| Ctrl + A, G or F | Select all visible vehicles, ground vehicles or aircraft in a manual skirmish |
| Ctrl + M or C | Select visible armed or unarmed vehicles. Hold Shift with any filter to add instead of replacing. |
| Ctrl + any other letter | Nothing. A modified letter never gives the plain order. |
| Ctrl + Home | Center once on the first selected unit on this layer. Menu offers the same centering and selection actions. |
| Ctrl + 0–9 | Assign the skirmish selection to a group. Use an empty selection to clear it. Command also works on macOS. |
| 0–9 or Shift + 0–9 | Recall a group and center the camera, or add its vehicles to the selection with Shift. Unassigned digits keep their usual shortcuts. |
| A, then right click | Attack-move selected skirmish combat vehicles and guard their destinations |
| Q, then right click | Patrol between the starting position and the selected tile |
| W | Hold position with the selected skirmish combat vehicles |
| J | Toggle idle guard for your ground vehicles and ships in a skirmish |
| S | Stop selected vehicles |
| Backspace | Cancel placement or undo the last unsent gesture, including a whole group order |
| Space | Commit one turn and pause |
| Enter | Run or pause |
| Tab or Shift+Tab | Toggle 8× or 64× playback in a local game or replay. Actual speed depends on simulation load. |
| F2 in skirmishes | Follow one selected vehicle. Press again to release it or pan to take control. |
| F3 in skirmishes | Center on the most recent visible shot marked by a coral pulse on the minimap. |
| Shift+F3 | Step back through the last three distinct combat alerts still in sight. |
| F1 in manual skirmishes | Open the shortcut guide. Use Tab or click More Controls to change pages. Close with F1, Escape or a click outside the page button. Local games pause and stay paused. Network turns continue. The network guide shows F8 for a quicksave and F7 to export after disconnecting. |
| F6 or Bookmarks | Pause a local game and open or close the three-slot panel. Select a slot with 1, 2 or 3. |
| F7 or Save As | Pause a local skirmish and name the confirmed turn. Enter saves, Escape cancels. |
| F7 or click Export | Export a recovery file after a network skirmish stops unexpectedly |
| R after a successful export from Home | Open network setup with the exported checkpoint. Review the slots before pressing Enter. |
| F8 | Write the confirmed skirmish turn to a new save file |
| F10 | Switch between 3D models and tactical symbols during play or replay |
| F12 | Save a PNG of the current match window |
| F5 or F9 | Save or restore the selected local bookmark. Restoring leaves the game paused. |
| Home | Recenter on your side or follow the mission vehicle in a demo |
| Menu → Views | Save, replace or visit ten camera positions per layer in a manual skirmish. These stay local to this window. |
| Ctrl + Alt + 1–9 or 0 | Save position, zoom and orientation. Command + Option also works on macOS. |
| Alt + 1–9 or 0 | Recall a view on the current layer. Save and recall also work in Menu → Views. Control groups are unchanged. |
| `[` or `]` | Recall view 1 or 2. Hold Ctrl or Command to save. In replays, switch players. |
| Arrow keys or middle drag | Pan the board |
| Shift + middle drag | Rotate the surface in perspective view |
| Wheel or pinch | Zoom toward the pointer up to 5×. While following a unit, keep it centered. |
| +/- | Zoom around the camera focus |
| Hold Alt or Option | Show weapon range and inspect explored skirmish terrain |
| Escape | Cancel placement, attack-move or patrol first. Otherwise close the active menu, request a return to setup or exit a direct launch. |

Hold Ctrl or Command with the selection panel visible to show all ten
group buttons. Click to assign the selection, or clear a group with no
selection. The strip stays visible while a group has a surviving member.
Click to recall, or Shift-click to add vehicles.

A group holds either mobile units or one building. If members split
between the surface and tunnels, recall selects the layer of the first
survivor. Group assignments are local and saved with bookmarks.

Bookmarks last until the window closes. They restore the committed turn,
camera, selection and remaining turn budget. Submit or undo outstanding
orders first. Bookmarks are disabled for network play, recordings and
replays. Use `--save` and `--load` for files that survive a restart.

### Capture a window

Press **F12** during a local match, replay or network game. The PNG
includes the current camera, visible tick, fog and HUD. For example,
`moon-p0-t151.png` shows player 0 at tick 151. The file goes in the
working directory. Further shots of the same tick get numbered suffixes.
Wait for a turn in progress to be confirmed before taking a network shot.

The window submits a separate draw at the current render resolution.
A worker reads and encodes it while play continues. Only one shot
can be pending. The limit is 16,777,216 pixels and may be lower on
some adapters. Use [replay export](#export-one-replay-frame) for a
fixed 1280×768 view without opening a window.

### Save a skirmish during play

Press **F8** for a new file in the working directory. A name such as
`moon-p1-t25.save` records the local player and the confirmed tick.
If that name is taken the client tries a numbered suffix. Submit or
undo unsent orders first. During a network exchange the save waits for
confirmation. Recording can continue. F8 is unavailable during replay,
after the match ends or in a scripted mission.

Reopen the file from the same Rust build with the original terrain.

```sh
cargo run --locked --features graphics -- skirmish --load moon-p1-t25.save
```

Use Left or Right to pick the local player or watch the bots, then
press Enter. For a network game, give each participant the same file
and press **N** to choose slots. Add `--builders` for construction games.
Use `--mission "$WD" NAME` or `--land FILE` for external maps. The
saved roster, teams and fog setting are fixed. Positions stay hidden
in setup. Restart setup to read a replacement file.

This creates a shared starting point. For an unexpected disconnect
with different checkpoints on each computer, use
[network recovery](#recover-from-a-disconnect).

Travel time depends on the tile the unit **leaves**. The installed
EDUST1, for example, uses these times for a straight step in a skirmish.

| Terrain | Ticks |
| --- | ---: |
| Bridge deck | 10 |
| Ordinary ground | 12 |
| Rough ground or dry slope | 14 |
| Traversable shoreline | 16 |

A diagonal takes 11/8 of the straight time, rounded down. A bridge
takes precedence over the water or shore beneath it. Hovercraft use
their own shallow and deep water speeds. Progress survives repeated
move commands and mid-step saves. Combat and traffic can delay arrival.
Turning and weather do not affect travel time yet.

On imported skirmish maps, a dry cell is a slope if its corners differ
by 94 through 179 height units. Steeper cells and cells with all four
corners painted as blocked stop ground movement and construction.
Slate ledges appear once all four corners have been explored. Scripted
missions keep their original Rust placement rules and use the hull's
ordinary land speed on painted rough ground. Water depth still matters.

When a skirmish vehicle has different travel times on the terrain
it can cross, it looks for the quickest route in ticks. Ties favor
fewer steps, then a fixed direction order. The vehicle can change
course as traffic moves. It plans around known units and checks
actual occupancy before each step.

Use rules 156 and TCP protocol 12 on every peer. Finish older saves
and view older recordings with the matching build.

After shooting at a target, installed weapons check again every 11 ticks
while aiming at it. Reloading and magazine replenishment run independently.
Turret animation never delays firing. In skirmishes an explicit
attack keeps its remaining target check when a visible opponent briefly
moves out of range. Changing targets or switching to a separate anti-air
weapon starts a new check. A beam still stops when its target escapes.

In skirmishes, both starting factory guns and ground-based thermal
and electric beams check the line of fire against surface units.
A friendly unit or building in the way blocks the launch without
spending ammunition. The first enemy in the way takes the hit.
After a beam starts, a unit can intercept an individual pulse.
The gunner keeps the original target and checks again automatically.
Move a friendly blocker aside to open a firing lane. When the whole
line and target are visible, a gold X marks the friendly blocker and
the reticle stays on the intended target. The terminal lists the
blocker's coordinates. Only the gunner's owner sees the warning.
On imported maps a high ridge or bridge can also block these shots.
A red triangle shows where terrain first breaks the line. The display
counts affected gunners when you select a group. The terminal reports
the cause and tile. Move your gunner to open the line, or wait for the
target to leave cover. Arena and Basin keep their decorative relief.
A skirmish bot can switch to a clear target, step aside for an ally
or take a longer route around a ridge. It finishes an active beam
before changing targets.
Air combat and scripted missions keep their existing targeting behavior.

Ion and plasma shots travel across
the map. Most other weapons still resolve their first hit when they fire.

An orange arrow shows a visible rocket in flight. In skirmishes, SR1 and
MR1 rounds fly straight. The dedicated LCWAA1, LCCAA1 and EDWSPECIAL
launchers track a flying target through turns, even after the shooter
loses sight or is destroyed. Landing breaks the lock. The missile keeps
going and can hit another enemy aircraft. Ground units beneath the
aircraft are safe from these rounds. A flash marks the actual collision.

A pink square marks a visible **plasma shot**. Twin rounds share one
trail and hit the same target. Move out of the firing line to dodge.
Another enemy in the line of fire can still get hit. Anti-air plasma only
hits airborne targets. A landing on the impact tick can dodge it, even
if a ground unit is under the aircraft. The UFO's slower twin rounds
pass through shields. Destroying the launcher leaves
shots in flight, so a skirmish can end in a draw after the last exchange.
LC electric beams hit at launch and five ticks later. Any remaining damage
lands seven ticks after launch. Changing targets or losing sight cuts
the beam short. Only the first hit spends ammunition. Stopping or
retargeting an active electric or thermal beam keeps the reload time
already spent. A completed burst restarts the full reload. A ready gun
may still have to wait for its next target check.

Electric hits through shields can disable armed ground vehicles and
ships. The owner sees **FROZEN** and a countdown. Movement, weapon
reload and shield recharge resume when the damage falls to the limit.
Orders stay queued. The cyan chip over your vehicle shows a shrinking
recovery bar. A red X means the electronics cannot recover.

**ION GUN** identifies a ground weapon that drains shields and damages
electronics. One point through the shield adds ten points of electrical
damage, up to 1,024. The hull keeps its HP. Ion guns alone cannot
destroy the last enemy vehicle. A violet diamond tracks each visible
shot. The original rounds travel a tile in four ticks. The installed
Update21 rounds are faster. Each shot travels toward the original aim point. A vehicle can dodge,
but another vehicle behind it can still take the hit. A shot already
in flight continues if you change orders or the gun is destroyed.

In LC9 aim the borrowed ion tanks at
Golan to let the technician approach.

ED thermal beams deliver five pulses over 20 ticks. Damage that gets
through a shield heats the target. **HEAT** shows your current
temperature and the highest safe value. Crossing that limit destroys
the unit even at full HP. In the final quarter of the temperature
range, your completed 3D models glow progressively redder. Other
players cannot see this warning. **FLOOR** shows how far it can cool in the
current light. Hotter maps leave less room for another hit. At dusk
a warm unit cools one point every ten ticks. At dawn a cold hull warms
to the rising floor. The terrain and time determine this value even in
a headless match.

**DUAL** means a single gun shares its reload across ground and air
targets. **SEPARATE AA** has its own reload and magazine. **AIM HOLD**
shows how many ticks remain before the next target check. The gun can
still be reloading then. Use `move ID X Y` in the terminal to send a
scout over an enemy without attacking.

For a terminal match run `cargo run --locked -- play --arena`. The roster gives
positions and IDs. Try `build 1, attack 2 4` or `harvest 2 4 5` on the first turn.
Enter passes and `quit` ends the session. For command-line help run
`cargo run --locked -- --help`.

The default setup gives each player one factory, one vehicle and 500 credits.
A vehicle costs 100 credits when queued and takes 20 ticks. A blocked factory
retains the completed vehicle until an exit opens. Arena vehicles route around water
and other units, chase assigned targets and fire simultaneous volleys. Destroy
all enemy assets to win. If only factories remain and none can deploy a vehicle,
the game ends in a draw.

An opposing team stranded across open water can also trigger a draw.
Stock ground vehicles can fight across narrow channels. The check allows
for bridges, future movement on both banks and diagonal factory exits.
If the match would draw immediately, setup asks you to change the map,
teams or player count. On a clear map bots can move to opposing banks
to bring each other into range. With fog enabled they still scout.

A game in a window goes on until it is decided or you leave. Without a
window it stops after 200 turns, or 4,000 with builders. `--turns` sets
another limit in either case. A limit or an unresolved blockade can
leave a match in progress.

Vehicles carry up to 100 ore. To start harvesting, choose a deposit in
sight. The route repeats until the vehicle is empty and the team can
see that the deposit is exhausted. If the last ore is taken under fog,
a worker can head back to check the site after delivering a load.
Each unit of ore earns one credit on delivery to a friendly factory.
Changing orders keeps the cargo. To resume delivery, order the vehicle to
harvest again, even if it carried off the last load. Destroyed vehicles lose
their cargo. Arena bots can order production, scout, attack and fund
a teammate's launch. With public factory profiles, bots preserve active
harvest orders and can send one unarmed ground vehicle to collect ore.
The worker needs a deposit in sight and a known path back to a ground
factory. Unarmed couriers and ships cannot serve as workers.

## Use installed levels

```sh
cargo run --locked -- maps /path/to/WDFiles/Levels.wd
cargo run --locked --features graphics -- play --window --mission /path/to/WDFiles/Levels.wd NAME
```

Choose a listed name with enough starts. The first N active starts in slot order
become players 0 through N−1. A blocked or duplicate start moves to the nearest
free dry tile. Use `--land FILE.lnd` for a loose level with generated starts.
Omitting the map uses a flat 32 × 16 test grid.

To use the vehicles and factories from a mission, list the available sides
and choose a name with at least as many sides as players.

```sh
cargo run --locked -- maps /path/to/WDFiles/Levels.wd --placements /path/to/WDFiles/Parameters.wd
cargo run --locked --features graphics -- play --window --mission /path/to/WDFiles/Levels.wd NAME --placements /path/to/WDFiles/Parameters.wd
```

This mode takes the first N active owners with usable units in slot order.
It keeps surface vehicles on terrain their hull supports and vehicle
factories on dry land, using each unit's position and health percentage.
The first usable ground object on a tile wins. Landed aircraft fill any
remaining dry tiles in placement order.
Placed units get hull strength, armor and self-repair from the parameter
table. Every 16 ticks, damaged vehicles and buildings with that ability
recover hull points up to full health. Repair pauses while moving,
taking off or landing and while electronically disabled. LC sites
recover one HP per pulse even without power or with their switch off. A stationary guard can repair
before firing. On your own units, `REPAIR +3/16T` means the hull
can restore three HP on each 16-tick pulse. Vehicles
use their first supported ground weapon, with range, damage and reload time
resolved from the mount and ammunition. When two to four identical
beam guns or point rocket launchers fill separate slots, they fire
together. Your unit details show the count, for example `4 LINKED GUNS`.
A tracked rocket volley splits into individual streaks when you zoom
in. The first sighting or a fog boundary can show a single marker.
Damage and ammunition are per gun. Shields absorb damage first when
the ammunition allows it, then armor reduces each penetrating round
separately. An imported vehicle with no supported weapon can move
and scout. Eligible ground units can also haul ore. In a mixed group,
only units with a compatible weapon receive the attack order. The random
gun belongs to synthetic skirmish units and generic products on maps
without factory profiles. This deployment skips underground units
and buildings outside the supported factory, defense and power types.

To see those 3D models when loading or replaying, pass the original
`--mission "$WD" NAME` again and omit `--placements`. The client uses
the saved unit data for play and checks the local mission for matching
artwork. Vehicles built during play use the side of their owner's
first supported opening factory for their model. Incompatible rosters fall back to tactical symbols.

Try `demo --mission "$WD" '!ds_lcmission2' --placements "$WD" --fog --seed 12`
for aircraft and anti-air combat. Move an aircraft to take off. Rotors
spin up for 22 ticks. Climbing and landing each take eight ticks. Zoom
in to see dust beneath the aircraft and a direction arrow on the altitude
strip. Blue points up during ascent and amber points down on descent. An idle
aircraft lands on clear ground and hovers over water or an occupied tile.
An airborne unit can fly over a ground unit. Click the upper half for the
aircraft or the lower half for the ground unit. In the terminal, `a1^b2`
shows unit 2 above unit 1. Target either by ID.

Airborne targets require an anti-air weapon. A dual-purpose gun shares
its ammunition and reload between both target types. A separate anti-air
gun reloads independently. Press **8** to find the next anti-air unit.
The tactical panel shows how many selected units can engage aircraft.
Your unit's reload and ammunition appear in the panel and terminal when
applicable. Towers marked **AUTO AA** fire automatically.
Unarmed aircraft can scout. Firing range is
horizontal. Campaign flight is enabled per mission. In [LC1](#lc-mission-1)
and [UCS2](#ucs-mission-2), aircraft attack in scripted waves.
Hover over a stacked tile for a selection hint. When an aircraft
crosses a building, you can target it over any occupied building cell.

Try `!TutorialLC` or `!ds_lcmission10` for ships. Ships need
four submerged corners, can attack shore targets and cannot mine or use
gates. Mission bridges are walkable. The terminal shows decks as
`=`. A bridge cannot support a new building. Amphibious vehicles use
the current tile's land, shallow or deep travel time. A zero speed blocks
that depth. Lava blocks water travel.
Skirmishes read script points and ignore scripted events. The loader
rejects terrain deltas. Audio remains open.

## Installed archives and scripts

Pass the whole WDFiles directory to `maps`, `--mission` and `--placements`
to resolve updates and cross-archive links. A single WD file still works
for inspecting an individual release. Use the same data on all peers.
The ED and UCS modes use the directory, including updated unit parameters.

For custom packs, newer member timestamps win. Equal timestamps use
the archive filename in Unicode NFC, ordered by ASCII uppercase and
then by exact spelling. Keep the original filenames on all peers.
The loader rejects non-Unicode filenames and duplicate names after
normalization.

```sh
cargo run --locked --release -- scripts /path/to/WDFiles
cargo run --locked --release -- campaigns /path/to/WDFiles
cargo run --locked --release -- verify-ed /path/to/WDFiles
cargo run --locked --release -- verify-lc /path/to/WDFiles
cargo run --locked --release -- verify-lc2 /path/to/WDFiles
cargo run --locked --release -- verify-lc3 /path/to/WDFiles
cargo run --locked --release -- verify-lc4 /path/to/WDFiles
cargo run --locked --release -- verify-lc5 /path/to/WDFiles
cargo run --locked --release -- verify-lc6 /path/to/WDFiles
cargo run --locked --release -- verify-lc7 /path/to/WDFiles
cargo run --locked --release -- verify-lc8 /path/to/WDFiles
cargo run --locked --release -- verify-lc9 /path/to/WDFiles
cargo run --locked --release -- verify-lc10 /path/to/WDFiles
cargo run --locked --release -- verify-ed1 /path/to/WDFiles
cargo run --locked --release -- verify-ed2 /path/to/WDFiles
cargo run --locked --release -- verify-ed3 /path/to/WDFiles
cargo run --locked --release -- verify-ed4 /path/to/WDFiles
cargo run --locked --release -- verify-ed5 /path/to/WDFiles
cargo run --locked --release -- verify-ed6 /path/to/WDFiles
cargo run --locked --release -- verify-ed7 /path/to/WDFiles
cargo run --locked --release -- verify-ed8 /path/to/WDFiles
cargo run --locked --release -- verify-ed9 /path/to/WDFiles
cargo run --locked --release -- verify-ed10 /path/to/WDFiles
cargo run --locked --release -- verify-ucs /path/to/WDFiles
cargo run --locked --release -- verify-ucs2 /path/to/WDFiles
cargo run --locked --release -- verify-ucs3 /path/to/WDFiles
cargo run --locked --release -- verify-ucs4 /path/to/WDFiles
cargo run --locked --release -- verify-ucs5 /path/to/WDFiles
cargo run --locked --release -- verify-ucs6 /path/to/WDFiles
cargo run --locked --release -- verify-ucs7 /path/to/WDFiles
cargo run --locked --release -- verify-ucs8 /path/to/WDFiles
cargo run --locked --release -- verify-ucs9 /path/to/WDFiles
cargo run --locked --release -- verify-ucs10 /path/to/WDFiles
```

The first command validates the installed ECO images. The second runs each
campaign's startup script and resolves its mission registrations. The
verification commands run installed mission scripts alongside a demonstration, comparing the
supported goals each tick. The interpreter uses a bounded stack and
instruction budget. The demos still use Rust objectives for gameplay.
The comparison covers specific observations. It does not apply mission
grants, unlocks, cutscenes or campaign transitions to the world.

Set `MOON_MSAA=4` to smooth edges in windows, screenshots and exported
frames. This costs extra graphics memory. The default is one sample per
pixel, which you can also select with `MOON_MSAA=1`. If the adapter
cannot use four samples for the selected color and depth formats, the
client prints a warning and uses one. Each player can choose independently.

The window reads tile sets and textures from `Terrains.wd` and `TerrainsEx.wd`
beside the level archive. Missing artwork falls back to procedural terrain.
Terrain lighting follows the slopes and time of day. Water and lava show
depth, and ripples stop when a tile leaves sight. In shallow water the
installed seabed texture fades with depth. Unexplored neighbors do not
affect the pattern. Lava remains opaque. Ore clusters shrink as
deposits run out. Visible 3D models cast shadows within their footprints.
Concrete pads leave walkable corners open on both built-in and installed
maps. At close zoom a tracked vehicle or hauler without a 3D model casts
a short shadow in the direction opposite the sun. Aircraft shadows
shrink at altitude and disappear over occupied or hidden ground.
Tunnel models use steady ambient light throughout the day.
The renderer filters between smaller copies of model textures at a
distance to reduce shimmer. Terrain tiles use seven levels, down to one
pixel per tile. Filtering stays within the selected tile even at a seam.

Installed vehicles and buildings can change appearance as they take hits.
A two-image surface changes below half health. Four-image surfaces show
three increasingly damaged states. A hull and its weapons can have
different numbers of states. The renderer keeps the intact surface
when an optional set is incomplete or too large.

The ED tutorial and all ten numbered missions of each campaign rebuild model assignments for placed
units using local hull and equipment names. ED construction and production
also use the corresponding designs. Units without available models and
textures retain their tactical markers. Hulls turn with visible movement.
Turrets follow their targets. The firing effect starts at the rotated
muzzle. Bookmarks keep those angles inside the window. Loading from disk
starts a new visual history.

The graphics client looks for [replacement buildings](../art/README.md#the-models)
in `../share/moon2510/models` relative to the executable, then in the
checkout's `art/models`. Set `MOON_MODELS=off` for the installed art or set
`MOON_MODELS` to a directory containing `meshes` and `Textures` to select a pack.
The renderer keeps installed buildings when the mesh layout differs, an
image fails to load or the replacement would exceed the catalog budget.
Players in the same match can use different art.

Textures and rendered geometry never affect the match checksum. For
stationary outposts the rotated collision mask is gameplay data. Click
any visible occupied tile to attack the building, including tiles over water.
Installed construction uses each design's fixed-facing footprint. Select a
builder, choose a design and move the cursor to preview the occupied tiles.
Every tile must be dry and clear. Put the builder next to any edge of the
site. Construction reserves the whole site immediately. Generated maps
and standalone parameter files without mesh data use one tile per building.

Under fog, team-colored outlines and gold hatching mark the parts of an
enemy construction site in sight. Paths and placement previews avoid
those cells even if the builder is hidden. To see the scaffold and
progress bar you must also see the builder and the site's anchor tile.

## Multiplayer base building

Basin is a built-in 64×64 map. No game files are needed. Try the
four-player demonstration, then take over one side in a new match.

```sh
cargo run --locked --release --features graphics -- demo --builders --players 4 --fog --window
cargo run --locked --release --features graphics -- play --builders --players 3 --fog --window
```

Basin has 3D constructors, haulers, tanks, mines and factories. The
repository model pack adds the base, power plant and refinery. Arena
uses the same tanks and factories. Zoom in to see turrets aim or
carriers fill with ore. With fog enabled, only the owner sees the load.

On Basin, the base, power plant and refinery show four stages of damage.
The team stripes keep their color. The model stays intact during placement
and construction, or if the pack lacks a full set of damage images.

Press **F10** to switch between models and tactical symbols. Set
`MOON_MODELS=off` to start these built-in maps with symbols. Each
player can choose independently.

Use `--builders` on every peer, including when resuming or replaying.
Start with two to four players. Each starts with a builder and 1,500
credits. The construction and carrier orders are the same as in the ED
exercise below, with shorter build times and a shared design for every
side. The number keys select the builder (1), base (2), factory (3) or
cycle through carriers (4). The panel shows planned spending and earned
income. Click the production button or use B to add to a queue.

Try a power plant, base, mine near the orange deposits, refinery and
factory. Send carriers to the mine. Keep a path open to the refinery
and a free exit at each producer. Each side can maintain one of each
building. The last remaining side wins. If no armed units survive and
no player could afford to field one, the game declares a draw. The draw
check estimates possible income. Impassable routes can still stall play.

A bot taking over a mine with no visible ore in reach will reserve
enough credits for a plant, factory and tank when it can. It counts ore
already loaded on its haulers toward a shortfall. Keep the route clear
so the final shipment can get through.

## Starting from a campaign

Use the printed campaign script name or its stem. The launcher runs the
campaign setup and checks up to 200 further ticks for a playable surface
or a mission offer. Use `--select` with an offered slot. In a new local
window game, omit `--select` to see the available choices. Already active
missions open directly. A registered mission can still be locked.

```sh
cargo run --release --locked -- campaigns "$WD"
cargo run --release --locked --features graphics -- play --window --campaign "$WD" campaignED_LS --fog
cargo run --release --locked -- demo --campaign "$WD" TutorialED --fog
cargo run --release --locked -- demo --campaign "$WD" campaignUCS_LS --fog
cargo run --release --locked -- demo --campaign "$WD" campaignED_LS --select 1 --fog
cargo run --release --locked -- demo --campaign "$WD" campaignlc_ds --select 0 --fog
cargo run --release --locked -- demo --mission "$WD" '!TutorialED' --builders --players 3
cargo run --release --locked -- audit "$WD" '!dS_EDmission1'
```

In the campaign picker, Enter launches a supported mission. B starts
a separate builder skirmish. This option also works for later maps
with unsupported objectives. Skirmishes cannot unlock further missions.
Use `--after` with prior victory saves to update the available choices.
For the ED and UCS Lost Souls campaigns and LC campaign the launcher also
runs the three auxiliary base scripts to the current campaign tick. The
picker shows the home base's script balance. The command line also reports
grants and messages handled. The research screen shows the spendable
balance after home lab payments. Eleven missions can receive a
[shipment from home](#send-credits-and-carriers-from-home). The bases do not yet field their own armies.

The first four demos play the ED, UCS and LC objectives. The
`--builders` option starts a separate economic skirmish on the selected
terrain. All sides use the installed ED design and 20,000 starting credits.
Starts can move to keep the builders on connected ground near ore.
An unsuitable map is rejected. Use the same map options on resume and
replay. A save contains one match. The first UCS mission can unlock the
second with `--after` as shown below. Repeat `--after` with both victory
saves in order and use `--select 3` to start the third mission. A defeat ends the campaign.

### Keep a campaign journal

A journal carries the prior wins and the new result in one file. Each
victory creates a new branch. Keep the previous file to try another path.

```sh
cargo run --locked --release -- demo --campaign "$WD" campaignUCS_LS --seed 12 --fog --save-journal scout.m25j
cargo run --locked --release -- demo --campaign "$WD" campaignUCS_LS --seed 12 --fog --journal scout.m25j --save-journal defense.m25j
cargo run --locked --release --features graphics -- play --campaign "$WD" campaignUCS_LS --window --journal defense.m25j --save-journal conquest.m25j
```

You can import existing results with `--after` in place of `--journal`.
Use a fresh output path. The game checks `--record`, `--save` and
`--save-journal` before play and refuses a name that is taken or a missing
directory. The journal is written only after a campaign win.
Use `--save` and `--load` for a mission in progress. A journal requires
matching game rules, campaign script and maps. It holds up to 16 wins.

The audit command observes a mission's initial state. Omit the name to
scan all registrations. It assumes default difficulty, available player
slots and successful unit creation. Initial unit counts and position queries
use mission placements, including rotated building footprints. A request
for an unsupported live world query stops that script. The audit does
not simulate placement conflicts or movement.

### Check a saved campaign

```sh
cargo run --release --locked -- journal "$WD" campaignED_LS final.journal
```

Use the campaign name that created the journal. The command validates
each mission result, lists won slots and reports available choices,
an active surface or `Campaign complete`. For ED, select slot 10 after
the ninth victory. LC uses slot 9. UCS loads the last map automatically.
Use `--save-journal final.journal` on the last run to preserve all ten
victories. Opening that journal for play rejects further launches.

## Preview campaign research

```sh
cargo run --release --locked -- research "$WD" campaignED_LS
cargo run --release --locked -- research "$WD" campaignED_LS --select 1 --plan RES_ED_MOBART
cargo run --release --locked -- research "$WD" campaignlc_ds --journal through2.journal
```

Use a journal from the same campaign and version. The report lists
completed grants, ready projects and missing script keys. Use `--plan`
to list unfinished prerequisites in queue order and estimate the total
cost and duration. The ED example costs 22,000 credits over 26,400 base
ticks before laboratory modifiers.

Planning leaves the journal unchanged. Use `--plan` before adding orders.
Its totals use base durations. An active queue uses an estimate of the
number of powered laboratories at the starting base.

## Research between missions

In a local campaign window with a choice of missions, press **R** to
open research. Use the arrows or Page Up and Page Down to select a
project. Press **Q** to queue it, **H** to hold or release it, **C** to
cancel, or **P** to pause or resume research. Escape returns to mission
selection. Use `--save-journal NEW` on launch to keep the orders and the
victory together. The chooser keeps orders in memory until you win.
Some campaigns load a mission directly. In that case use the command
line to save orders before starting.

Build the release binary and run this example from `rust/` with `WD`
set to your WDFiles directory. Use fresh filenames.

```sh
cargo build --release --locked --features graphics
moon=target/release/moon2510
"$moon" research "$WD" campaignED_LS --queue RES_ED_MOBART --save-journal orders.journal
"$moon" demo --campaign "$WD" campaignED_LS --journal orders.journal --select 1 --seed 12 --fog --save-journal first.journal
"$moon" research "$WD" campaignED_LS --journal first.journal --design EDWART
"$moon" demo --campaign "$WD" campaignED_LS --journal first.journal --select 2 --seed 12 --fog --save-journal second.journal
"$moon" research "$WD" campaignED_LS --journal second.journal --design EDWART
```

With the tested installation, the three home labs reduce the project
to 18,480 ticks. The seed 12 run now takes long enough to finish the
22,000-credit project during ED1. The home base has 18,000 credits left
and EDWART is ready. To cancel before launch on a separate branch, run

```sh
"$moon" research "$WD" campaignED_LS --journal orders.journal --cancel RES_ED_MOBART --save-journal refund.journal
```

This drops the queued project. Other actions are
`--hold KEY`, `--release KEY`, `--pause` and `--resume`. Choose one
action per invocation. `--queue` includes unfinished prerequisites.
A locked prerequisite rejects the whole order. Cancelling a project
cancels dependent work and refunds payments to contributing levels.

`--designs` lists the highest researched version of each design in
the home faction's catalog. `--design NAME` shows the outstanding
research, including pending grants. A ready design may still require a
compatible mount, a particular factory or script permission.

Each funded journal records the order history. Reopening it reconstructs
the base payments from campaign time and checks the result. Keep using
the same input journal when resuming a mission. A standalone tactical
save or a sequence of `--after` files omits base orders. Research advances
when a victory is applied to the campaign. Spending is separate from
the tactical map. The selection preview includes the opening grants
for that mission. Returning to the chooser leaves your journal unchanged.

## Choose a factory vehicle

Ground factories support vehicle selection on ED1, ED2, ED4–10, UCS2–10,
LC1, LC2 and LC7–10. Press **F** in the local campaign chooser.
For missions that open automatically, pass
`--factory-design HULL WEAPON` on the command line. Click a vehicle or use the arrows. **Enter** confirms,
**Home** highlights the mission default and **Escape** cancels.
Check the price, production time and weapon in the preview. The names
come from your local installation when available. The small keys under
the names work on the command line.

Look for **Dual-purpose** to engage aircraft and ground targets with the
same gun. The two share ammunition and reload time. The primary can aim
up on ED2, ED4–8, ED10, UCS2–4, UCS7–10, LC1, LC2 and LC7–10.
Elsewhere the preview marks the weapon as ground only for that mission. Use
`research --vehicles` with `--select SLOT` to see the same restrictions.
A dedicated anti-air gun alone cannot satisfy a ground factory order.

Continue the [research example](#research-between-missions) to use
heavy artillery. The gun finishes during ED2. ED3 grants the hull
but is an escort with no factory. ED4 lets you build the pair.

```sh
"$moon" demo --campaign "$WD" campaignED_LS --journal second.journal --select 3 --seed 12 --fog --save-journal third.journal
"$moon" research "$WD" campaignED_LS --journal third.journal --select 4 --vehicles
"$moon" play --campaign "$WD" campaignED_LS --journal third.journal --select 4 --factory-design EDUHT3 EDWART --fog --window
```

This UCS example uses the default vehicles for the first two missions.
UCS2 opens automatically, so add the design flag to the second command
to change the defenders. Try `--factory-design UCSUML3 UCSWSCH2`.
On UCS3 try the heavy missile walker.

```sh
"$moon" demo --campaign "$WD" campaignUCS_LS --seed 12 --fog --save-journal ucs1.journal
"$moon" demo --campaign "$WD" campaignUCS_LS --journal ucs1.journal --seed 12 --fog --save-journal ucs2.journal
"$moon" research "$WD" campaignUCS_LS --journal ucs2.journal --select 3 --vehicles
"$moon" demo --campaign "$WD" campaignUCS_LS --journal ucs2.journal --select 3 --factory-design UCSUHL3 UCSWBMR3 --seed 12 --fog --save-journal ucs3.journal
```

LC1 offers a choice right away. To try a 700-credit vehicle, run

```sh
"$moon" play --campaign "$WD" campaignlc_ds --select 0 --factory-design LCUMO2 LCWSR2 --fog --window
```

In ED7–10 the default tank has shields and a second mount. Custom
vehicles give up both. In ED7, ED8 and ED10 keep the default for
independent anti-air rockets, or choose a dual-purpose primary.

The choice applies to ground factories. The UCS7 airfield still produces
bombers, and scripted reinforcements keep their original equipment.

Select a factory and press **B** to order one vehicle. The factory
panel shows the cost and progress. With the tested data this artillery
costs 2,000 credits and takes 2,400 production ticks. Changing a design
only affects new factory output. Starting vehicles and existing orders
keep their equipment. Without an explicit choice each mission uses its
original Rust loadout.

Choose once at mission launch. Each peer needs the same choice and
campaign history. For a resume or replay, omit `--factory-design` and
use the same input journal. The save carries the vehicle. Campaign
loads also verify that you had the research when the mission opened.
`--vehicles` lists compatible pairs even on maps without a factory.

## Fog of war

Add `--fog` when starting a match, including on each network peer.
For example, try `cargo run --locked --release --features graphics -- demo --arena --players 3 --fog --window`.
The checkpoint or recording remembers the setting when you resume.

Friendly units reveal 4×4 squares of tiles. Explored ground remains dim
when units leave. Hidden enemies disappear from the board, roster and
minimap. If you see only part of an enemy building, both clients show
the visible cells. The terminal roster gives a visible coordinate when
the center is hidden. A moving unit only crosses a diagonal on screen
if both corner cells stayed in sight. Losing sight cancels target tracking. New attack and harvest
orders require current sight. The bot explores when no enemies are visible.
In LC3, discovered fixed structures remain targetable. Night shortens
a sight radius above one cell by one cell. The first night lasts from
tick 6,336 through 15,423. Each day lasts 16,384 ticks. The simulation
assumes clear skies and omits promotion and obstruction modifiers.
Every trusted lockstep peer holds the whole world in memory.

## Training missions

Run a lesson with the same seed on every machine. For example,

```sh
cargo run --release --locked --features graphics -- play --tutorial-ed1 "$WD" --window --fog
cargo run --release --locked -- demo --campaign "$WD" TutorialUCS --fog --seed 12
cargo run --release --locked -- verify-tutorial-ed2 "$WD"
```

Use `demo` for automatic orders or `play` for manual control. For a
recording, pass the same map option to `replay`. The campaign names in
the table also work with `--campaign "$WD" NAME`. Training is separate
from the three ten-mission journals.

| Option | Campaign | How to play |
| --- | --- | --- |
| `--tutorial` | TutorialED | See the full [construction walkthrough](#ed-tutorial-construction-scouting-and-combat). |
| `--tutorial-ed1` | TutorialED1 | Select the Gruz with **1**. Move to each marker and use **G** to build. Cross the bridge, build a shaft, then use **E** to enter and **L** to change view. Bore to the far exit, finish it and surface. Select the transporter, right-click the Gruz and fly to the flag. |
| `--tutorial-ed2` | TutorialED2 | Send all three jammers to the recycler. Sell the two buildings with **X** when prompted. Disable each southern target with the ion tank, then capture it with the repairer. Take the northern HQ and plant with the Taiga. |
| `--tutorial-ed3` | TutorialED3 | Select the builder and press **H** to place a landing zone beside it. After inspection, dispatch the adjacent builder with **B**. The mission sends 5,000 credits and returns automatically. |
| `--tutorial-lc` | TutorialLC | Deploy a controller (**P**), four nearby panels (**V**), a battery (**A**), a factory and a mine. Train four more tanks, scout and destroy the UCS vehicles. |
| `--tutorial-ucs` | TutorialUCS | Place power (**P**), base (**H**) and refinery (**R**). Use **B** at the base for two harvesters. Right-click ore to earn credits. Place a factory (**F**), produce five armed walkers, scout northeast and destroy the ED vehicles. |

ED2 needs three peers for network play. Its reserve teams share slot
2. In the terminal, use `attack ID 2` for jammers 3 through 5, then
`sell 1` and `sell 2`. Alternate `attack 10 TARGET` and `attack 9 TARGET`
on targets 11 through 15. Finish with `attack 8 6` and `attack 8 7`.

For ED3, use `base BUILDER_ID X Y` and `dispatch BUILDER_ID` in the
terminal. Player 1 controls the builder. Player 0 observes. The receiving
pad and cargo are tracked while play stays on the home map.

## ED tutorial construction, scouting and combat

```sh
cargo run --locked --release --features graphics -- demo --tutorial /path/to/WDFiles --window
cargo run --locked --release --features graphics -- play --tutorial /path/to/WDFiles --window
```

This runs all ten ED tutorial goals using installed terrain and placements.
You control player 1. Player 0 starts with stationary targets.
Select the unarmed builder and click a building in the construction menu
or use its hotkey. Right click to place the site beside the builder and press Enter to run.
Build in this order for the construction lessons.

| Building | Key | Terminal order |
| --- | --- | --- |
| Power plant | P | `plant ID X Y` |
| Base | H | `base ID X Y` |
| Mine | M | `mine ID X Y` |
| Refinery | R | `refinery ID X Y` |
| Vehicle factory | F | `factory ID X Y` |

There is room for one of each type. Placement charges once, reserves
the tile and keeps the builder busy. The power lesson starts at tick 703.
The first check comes 101 ticks after each lesson opens. A missed check
repeats every 61 ticks for power and base, every 101 for mine and refinery.
You can build ahead. Place the mine within four tiles of the ore to the
south of your builder. Green markers show visible deposits in range.

For goal 4, select the powered base and press B twice. Wait for the credit
target in goal 5, select a carrier and right click the mine. The carrier
moves between the mine and refinery while ore remains. The mine draws
from the nearest deposit in range, preferring the lowest row and then
column on ties. Each trip carries up to 100 ore. The receiving refinery
credits it immediately. There are no building stockpiles. Loss of power
pauses transfer. S stops a carrier and preserves its cargo. In the terminal
use `build BASE_ID` and `harvest CARRIER_ID MINE_X MINE_Y`.

The script compares your balance with the amount when goal 4 completed.
Wait for goal 5 to finish before spending more. Build the factory for
goal 6 and queue five armed vehicles for goal 7.

The plant powers nearby buildings in unit ID order. Select the factory
and press B once per vehicle. Losing power pauses production.
The game selects a compatible hull and gun from the ED parameter table.
Select the new vehicle and right click an enemy.

Scout the marked enemy start to complete goal 8. Eliminate all enemy
vehicles for goal 9. Exploration is remembered
even with fog disabled. Every 100 ticks before units act, each goal checks
independently for discovery of the base or elimination of all enemy vehicles.
Goal 9 ends the exercise even if earlier goals are unfinished. The
campaign does not advance. This mode
allows construction without completing the earlier lessons. It defaults to
4,000 turns. The default host is player 1 and the default guest is player 0.
The minimap appears when the terrain extends beyond the window. Its outline
shows the current view. Clicking the minimap or using the arrow keys stops
camera tracking in the demo. Home resumes tracking.
Use the same `--tutorial` option to resume or replay. Older prototype saves
and recordings are incompatible with the new combat and objective state.

## ED mission 1

```sh
cargo run --locked --release --features graphics -- play --ed1 "$WD" --fog --window
cargo run --locked --release -- demo --ed1 "$WD" --fog --seed 12 --save assault.save
cargo run --locked --release -- demo --campaign "$WD" campaignED_LS --after assault.save --select 2 --fog --seed 12 --save siege.save
```

Press 2 to select the army and 5 to center on the LC stronghold. Destroy
the LC buildings. The script grants a constructor near the ore field at
the next goal check. Press 1 to select it and build a power plant, base,
mine and refinery with P, H, M and R on separate sites beside the builder. Select
the base with 3, then B to order a carrier. Press 4 to cycle carriers
and right click the mine. The fifth shortcut now centers on the mine.

Place the mine within three tiles of ore in both directions. The mine
takes 160 powered ticks to dig and 32 more to lift the load. It holds
one load until pickup. During a blackout you can collect a ready load,
but both digging and lifting pause. The guide shows progress and the
current balance toward the goal.

A carrier beside a ready load reserves the dock. Pickup takes 26 ticks,
delivery takes 25. The carrier can move again after tick 50 of each
action. Select it to see the timer. Redirecting it before the handoff
cancels the reservation. After the handoff it finishes pulling its arm
back before following a new order. When several carriers arrive on the
same tick, the lowest ID goes first.

Reach 50,000 credits to evacuate. Each trip delivers up to eight ore
for 250 credits, including the final partial load. A refinery takes
one load at a time at its dock. **UNLOAD** takes 32 powered ticks
before that load joins the sale queue. Another carrier can use
the dock on the last tick. **SELL** pays five credits per powered
tick for 50 ticks, then takes one tick to close the sale. A refinery
can sell one load while unloading the next. An empty dock can take
a load during a blackout, but both timers wait for power.
Losing the refinery costs you the unpaid balance of
every load already unloaded there. Reinforcements attack
if you take too long. Losing the whole army while LC buildings remain
ends in defeat. The installed script can stall in this case. The campaign
requests a 10,000-credit transfer on victory and offers the second map.
Use `--after assault.save --select 2` with the ED campaign to play it.

## ED mission 2

```sh
cargo run --locked --release --features graphics -- play --ed2 "$WD" --window --fog
cargo run --locked --release -- demo --campaign "$WD" campaignED_LS --after assault.save --after siege.save --select 3 --fog
```

Reduce the UCS force to fewer than ten vehicles and fewer than five
buildings. Press 2 to select your tanks and 5 to center on the UCS
base. Use 1 for the builder, 3 for the base, 4 for carriers and 6 for
the factory. The enemy receives reinforcements every 6,688 ticks until
the base is sufficiently damaged. The UCS attack aircraft can hit
ground units. A dual-purpose factory design such as `EDUOH1 EDWCH1`
can intercept them. Remaining ED credits transfer to
the campaign on victory.

ED2 and ED4 use the [same mining and payment times as ED1](#ed-mission-1).
Carriers delivered from home can collect a ready load as soon as they
reach the mine. You can use them without producing a local carrier.

## ED mission 3

```sh
cargo run --locked --release --features graphics -- play --ed3 "$WD" --window --fog
cargo run --locked --release -- demo --ed3 "$WD" --seed 12 --fog --save escort.save
cargo run --locked --release -- verify-ed3 "$WD"
```

Press 2 for the army and break the opening attack. Select the repair
crew with 1 and right click a damaged allied building. Idle repairers
work on adjacent structures. Restore the three allied buildings before
the deadline, then protect them for 36,000 ticks. Press 4 to cycle the
buildings and 5 to locate the objective. When the trucks arrive, press 3.
Get at least four trucks across the bridges to the exit near (25, 227).

Press 8 to cycle the five escorts with anti-air rockets. Their ground
cannons have a separate reload. LC can fly its six supply aircraft.
The builder only moves. There is no production or spending on this map.
Player 0 controls LC and player 1 controls ED. Use the three victory saves
in order with `--select 4` for the fourth mission.

## ED mission 4

```sh
cargo run --locked --release --features graphics -- play --ed4 "$WD" --window --fog
cargo run --locked --release -- demo --campaign "$WD" campaignED_LS --after assault.save --after siege.save --after escort.save --select 4 --seed 12 --fog --save expansion.save
cargo run --locked --release -- verify-ed4 "$WD"
```

You have four buildings, including two bases. Press 3 to cycle bases
and B to order a carrier. Select the constructor with 1. Build factories
with F and add power with P. Press 6 to select a factory and B to order
a tank. Press 2 to select your army and 5 to locate the objective.
Build a mine and refinery and right-click the mine with a carrier selected.

The eighth building starts the timer for recurring attacks. Scout first
and protect the rear of your base. Use a dual-purpose primary to
intercept the incoming jets. Destroy all UCS structures. Surviving
enemy vehicles do not prevent victory. Append `--after expansion.save`
to the previous results and use `--select 5` to begin the next mission.

### Send credits and carriers from home

On any eligible mission use **+** and **−** in the mission chooser to
adjust the shipment by 500 credits. **End** selects the maximum and
**Home** clears the credit amount. You can also click the amount controls.
The limit is 5,000 or the balance after the mission selection tick,
whichever is smaller. UCS7 ships [credits only](#ucs-mission-7).

In ED4 and [six more ED missions](#ed-landing-pads) click an
available count or press **C**
to cycle the number of carriers. Both amounts default to zero.
The carriers come from the starting home inventory. They cost no
production credits and can travel without a cash shipment. All seven
missions share the same two carriers. Each carrier that lands stays
on that map, even if lost. Only carriers still aboard return to the
home inventory on victory. Starting a new branch from a previous
journal restores that branch's inventory.

Continue from `third.journal` in the [factory example](#choose-a-factory-vehicle).
The following run uses the default vehicle and saves in flight.

```sh
"$moon" demo --campaign "$WD" campaignED_LS --journal third.journal --select 4 --ed4-cargo 5000 --ed4-carriers 2 --seed 12 --fog --turns 10 --save flying.save
"$moon" demo --campaign "$WD" campaignED_LS --journal third.journal --select 4 --load flying.save --save-journal fourth.journal
"$moon" journal "$WD" campaignED_LS fourth.journal
```

Select the shipment only on a fresh launch. The game reserves it
from the home account and attempts delivery from tick 60 onward.
Keep the original landing zone alive with a clear exit. One carrier
unloads per tick, starting with the last one loaded. Cash arrives
with the first unload. Press **4** to select an available carrier.
The ED player sees the shipment status on the map. A blocked shipment
waits. Any undelivered amount returns on victory. The mission script
already sends leftover surface credits home. A journal records
the settlement once even if you resume from an earlier checkpoint.

## ED landing pads

In ED2, ED5, ED6, ED8, ED9 and ED10, select an available constructor
and press **Z** or use `pad ID X Y` in the terminal. As in UCS, the pad
costs 500 credits and takes 500 ticks. The constructor arrives later
in ED5 and ED9.

### Deliver to a new pad

On the six ED missions above and [UCS3, UCS4 and UCS6](#build-a-ucs-landing-pad)
reserve up to 5,000 home credits with the [chooser](#send-credits-and-carriers-from-home)
or add `--pad-cargo N` to a fresh campaign launch. You need enough
home funds for the shipment and 500 surface credits for the pad.
ED4 and UCS7 use their own flags for their existing pads. On the six
ED missions you can also add `--pad-carriers 1` or `--pad-carriers 2`
up to the remaining home stock. UCS deliveries carry credits only.

```sh
"$moon" demo --campaign "$WD" campaignED_LS --select 1 --seed 12 --fog --save-journal one
"$moon" demo --campaign "$WD" campaignED_LS --journal one --select 2 --pad-cargo 3000 --pad-carriers 1 --seed 12 --fog --turns 111 --save flying
"$moon" demo --campaign "$WD" campaignED_LS --journal one --select 2 --load flying --save-journal two
```

The demo orders construction when a shipment needs a pad. In manual
play, build it yourself. The 60-tick trip starts on completion. Leave
a clear exit or the shipment waits. If the pad is destroyed before
delivery, build a replacement to restart the trip with the remaining
load. Only one shipment is possible. Cash arrives with the first unload.
On victory, undelivered funds return home. The save above
resumes five ticks before the first delivery attempt.

## ED mission 5

```sh
cargo run --locked --release --features graphics -- play --ed5 "$WD" --window --fog
cargo run --locked --release -- demo --ed5 "$WD" --seed 12 --fog --save relief.save
cargo run --locked --release -- verify-ed5 "$WD"
```

Press 2 to select your twenty tanks when the briefing ends. Scout south
toward (70, 159). When the alliance changes, intercept the attackers and
defend the allied buildings. Destroy thirteen enemy vehicles to receive a
constructor. Orders pause during briefings. Press 1 to select the builder
and 5 to locate the objective. Destroy the rebel base while at least one
allied building survives. The campaign receives your remaining credits.
If you build a mine and refinery, spare carriers on automatic orders
start hauling. [Mining and payment timing](#ed-mission-1) also applies here.

For TCP play use three peers. Slot 1 commands the relief force, slot 0 the
rebels and slot 2 the allies. Each slot has its own sight and command timing.
Ten of your twenty tanks can engage the rotorcraft in the ambush.
Press **8** to cycle through them. Keep these defenders near allied
buildings when the next aircraft arrive. The opposition follows scripted
arrival points and uses bot targeting in local play.

## ED mission 6

```sh
cargo run --locked --release --features graphics -- play --ed6 "$WD" --window --fog
cargo run --locked --release -- demo --ed6 "$WD" --seed 12 --fog --save dam.save
cargo run --locked --release -- verify-ed6 "$WD"
```

Keep at least two of the three demolition trucks alive. Use 7 to cycle
through them. Move them west of the base before the counterattack. Press
4 to select a carrier and right-click a mine to start hauling. Use 6 to
select a factory, B to produce a tank and 2 to select the army.
On ED6, ED7, ED8 and ED10, the starting mines and refineries already
follow the [ED1 timing](#ed-mission-1). Select a building to check its
progress. Each refinery can sell one load at a time, so two powered
refineries can earn ten credits per tick together. Each carrier uses
the powered refinery nearest its mine. Spread carriers among mines
to keep more than one refinery busy. If two mines both try to extract
the last ore on the same tick, the lower building ID gets it and
the other mine starts over.

The first counterattack at tick 13,064 can include armed rotorcraft.
Use 8 to cycle defenders if you selected a dual-purpose primary.

Destroy every building belonging to the ground force in slot 0. After
the dam sequence, use 5 to find the two markers. Park one truck at
(80, 178) and another at (113, 178). Leave them there through the next
objective check. For TCP play use three peers. Slot 1 controls the
trucks and slots 0 and 2 are allies.

## ED mission 7

```sh
cargo run --locked --release --features graphics -- play --ed7 "$WD" --window --fog
cargo run --locked --release -- demo --ed7 "$WD" --seed 12 --fog --save defense.save
cargo run --locked --release -- verify-ed7 "$WD"
```

Keep at least one structure standing through the assault. After the
last wave at tick 72,000, reduce the combined enemy force to fewer
than ten vehicles. The script counts all your buildings. You can
lose the five factories targeted in the briefing and still win.

Controls unlock at tick 878. Press 2 to select the army, 4 for a carrier,
6 for a factory, B to queue a heavy tank. Right-click a mine with a
carrier selected. The additional deposit near (58, 40) needs a power
plant, mine and refinery. The demo builds all three, then splits the
army between the west and southeast approaches. TCP uses three peers.
Slot 1 defends against slots 0 and 2. After victory select slot 8.

**Keep ammunition moving.** The 45 starting tanks have separate cannon
and anti-air magazines. Each holds 100 rounds, enough for 50 volleys.
Press **9** to cycle your couriers. You start with two. With one selected, use
**Shift + right-click** to move within two tiles of a tank marked
**+** for missing ammunition or **!** for an empty gun. The courier
fills one magazine per tick if the whole deficit fits in its payload.
Send it back to the blue **D** to load up to 500 weight units. Only
the owner sees the supply markers and stock counts. In the terminal
use ordinary move orders to put a courier in range.

**Order a replacement helicopter.** Press **3** to select an idle
powered base, then **C**. In the terminal enter `courier 3` for base 3.
An order costs 800 credits up front and takes 300 powered ticks.
The base can build either one courier or a queue of ore carriers.
A helicopter waits for a clear exit and launches with a full load.
Losing a base cancels its orders without a refund.
In both ED7 and ED10 the demo bot buys one replacement when it loses
its last courier and a tank needs ammunition. Manual play leaves the
purchase to you.

**Reload without a helicopter.** Select a tank with missing ammunition.
Park it on a tile beside a blue **D**, including diagonally, and leave it
idle. The depot checks power after 21 ticks and fills both magazines
together. A gray **D** has no power. The crew checks again every 21 ticks
until power returns. New movement or attack orders interrupt the wait.
A helicopter can still deliver its remaining cargo during a blackout.

## ED mission 8

```sh
cargo run --locked --release --features graphics -- play --ed8 "$WD" --window --fog
cargo run --locked --release -- demo --ed8 "$WD" --fog --seed 12 --save ed8.save
cargo run --locked --release -- verify-ed8 "$WD"
```

Destroy the enemy ED buildings before tick 72,000. Keep all four RCCs
intact. After the camera sequence, select a carrier with 4 or choose
your builder. Right-click a free tile alongside a center, then wait for
the capture check. Take all four before tick 82,000. The terminal lists
their coordinates during capture. Use 6 for a factory and B to produce
laser tanks. TCP uses three slots. Slot 1 attacks and slot 0 defends.
Slot 2 owns the neutral sites and accepts no orders. Slot 0 also has
14 unarmed supply helicopters. They can fly over ground obstacles.
Gunships arrive in the first raid at tick 16,620.

## ED mission 9

```sh
cargo run --locked --release --features graphics -- play --ed9 "$WD" --window --fog
cargo run --locked --release -- demo --ed9 "$WD" --fog --seed 12 --save ed9.save
cargo run --locked --release -- verify-ed9 "$WD"
```

Use 7 to cycle the two radar vehicles. Bring both to the marker and
keep them alive until the script confirms their arrival. Press 1 for
the builder once it arrives. Move beside the headquarters and let the
builder stop to capture it. An idle carrier can also capture it. Stop the
carrier's mining order and leave it beside the headquarters until the
mission recognizes the capture. Destroying the headquarters loses the mission.
TCP uses three peers. Slot 1 escorts, slot 0 attacks and slot 2 is neutral.
If you delay the capture, the first enemy wave arrives at tick 17,700.
Its size depends on your surviving armed vehicles. All ten anti-air
escorts count even though this map has no aircraft.

## ED mission 10

```sh
cargo run --locked --release --features graphics -- play --ed10 "$WD" --window --fog
cargo run --locked --release -- demo --ed10 "$WD" --fog --seed 12 --save ed10.save
cargo run --locked --release -- verify-ed10 "$WD"
```

Use 1 to select the builder, 2 to gather your army and 5 to cycle
targets. Build factories and press 6 to select one. Eliminate every
LC vehicle and building. A surviving scout can block victory. Reduce
LC to fewer than ten buildings before tick 15,824 to stop the first
bomber wave. Ten starting heavy tanks and your standard factory tanks
carry anti-air rockets. Custom designs lose that launcher and their
shield. TCP uses two peers. ED is slot 1 and LC is slot 0.

**Press 9 to select a courier.** ED starts with eight helicopters and
two depots marked with a blue D. Use Shift + right-click to fly within
two tiles of a tank or a depot. A **+** marks missing rounds. A **!**
means a gun cannot fire until it gets ammunition. Only the owner sees
these marks, the remaining rounds and the courier loads.
Press **3** then **C** at the idle powered base to order another
helicopter for 800 credits and 300 powered ticks. The opening base
is number 9, so the terminal command is `courier 9`. As in
[ED7](#ed-mission-7), an idle tank parked beside a powered depot
reloads directly after 21 ticks. A gray D marks an offline depot.

The ten cannon tanks carry 200 rounds for paired cannons and 100 for
paired rockets. Each group can fire 50 volleys on a full load. A
courier can carry 500 weight units. It fills one group per tick if
it has enough for the entire deficit. The other ten starting tanks
have self-refilling lasers.

## LC mission 1

```sh
cargo run --locked --release --features graphics -- play --lc "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignlc_ds --select 0 --fog
cargo run --locked --release -- verify-lc "$WD"
```

Keep all three research centers intact. Press Space for the first turn
and starting credits. Use 1 to cycle centers, 2 to select your army,
3 to cycle factories, B to order a rocket vehicle and 4 to center on a
threat. Towers fire automatically. Protect the two controllers that supply
power to the towers, mines and factories. Each controller connects up to
ten solar panels. Sunlight falls at dusk and returns gradually at dawn.
Watch the solar and battery readouts. The four installed batteries start
full. Power is shared on one grid, with consumers served in unit ID order.

Clear the opening ED attack to start six reinforcement waves, spaced
7,000 ticks apart. The original mission automatically clears ED forces
at the first goal check after the sixth wave if the labs survive.
The waves include rotorcraft. Powered towers and the default rocket
vehicles can shoot both ground and air targets. They share ammunition
and reload time between targets. The default vehicle costs 700 credits
and takes 1,200 powered ticks. [Custom designs](#choose-a-factory-vehicle)
with a dual-purpose primary can also cover the labs against aircraft.
In a network match, player 0 commands ED and player
1 defends the labs. A victory opens the next mission with
`--campaign "$WD" campaignlc_ds --after lc.save --select 1`.

## LC mission 2

```sh
cargo run --locked --release --features graphics -- play --lc2 "$WD" --fog --window
cargo run --locked --release -- demo --lc2 "$WD" --seed 12 --fog
cargo run --locked --release -- verify-lc2 "$WD"
```

Destroy every ED building while keeping at least one LC building.
The mission checks LC first, so simultaneous destruction favors ED.
Every 6,094 ticks the script sends the ED combat group toward one
of two locations. ED buildings are static. Support units can move,
but the ED supply and production routes are still inactive. Six ED
vehicles carry dedicated anti-air guns. Keep the lone LC observer out
of their range. Both standard LC defenders and dual-purpose designs
can engage the ED rotorcraft.

Press 1 for a solar controller, 2 for combat units, 3 for a factory,
4 for a visible enemy building and 5 for support vehicles. B queues
a defender. Player 0 controls ED in multiplayer. On that side 1 finds
an outpost, 3 also selects support units and 4 can show the ED rally
point. Save the second win with `--save lc2.save` to continue.

## LC mission 3

```sh
cargo run --locked --release --features graphics -- play --lc3 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignlc_ds --after lc.save --after lc2.save --select 2 --fog --save lc3.save
cargo run --locked --release -- verify-lc3 "$WD"
```

Lead 17 vehicles against four artillery batteries. Press 1 to cycle the
gun positions, 2 for combat units, 3 for support and 4 to focus on a
target. Destroy the guns and move off all 16 marked tiles. Any vehicle
standing on one of them delays the next goal. Finish by destroying every
ED building. Keep at least one LC vehicle alive. The two observers
can fly ahead of your ground vehicles. The enemy has dual-purpose guns.

Under fog, a scripted reveal exposes buildings and terrain. Moving enemies
still need live sight. Both forces use their starting roster. There is no
resupply or production. After winning, add `--after lc3.save` to the two
previous results and use `--select 3` for LC mission 4.

## LC mission 4

```sh
cargo run --locked --release --features graphics -- play --lc4 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignlc_ds --after lc.save --after lc2.save --after lc3.save --select 3 --fog --save lc4.save
cargo run --locked --release -- verify-lc4 "$WD"
```

Wait for the opening raids on the ED and LC bases. Six escorts and a
hacker arrive at the surviving landing zone. Scout southwest for UCS
headquarters. Leave the building intact. Press 1 to select the hacker
and right-click the visible headquarters. In the terminal, use the
hacker's attack order on the headquarters. Hold an adjacent tile for 200
ticks. A new destination cancels progress. Repeating the capture order
keeps it. When capture succeeds, move clear of the final strike.
The six relief vehicles can fire at airborne targets. UCS controls
four supply planes in addition to the scripted bombing runs.

If the hacker dies, press 3 to select the landing zone and B to order
another, or use `build LANDING_ZONE_ID` in the terminal. Delivery takes
600 ticks and costs 800 credits. Clear an exit if the landing zone is
blocked. Its destruction cancels a pending delivery.

For network play, slot 1 commands LC and slot 0 commands UCS. The opening
ED units and the scripted bombers need no additional player. The campaign
journal opens slot 4 after a win.

## LC mission 5

```sh
cargo run --locked --release --features graphics -- play --lc5 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignlc_ds --after lc.save --after lc2.save --after lc3.save --after lc4.save --select 4 --fog --save lc5.save
cargo run --locked --release -- verify-lc5 "$WD"
```

Find the UCS colony, keep at least ten of its buildings standing and
destroy all buildings in the hostile UCS base. Press 1 for the scout,
2 for combat units, 3 to focus on the colony and 4 for a mission target.
Your scout can cross obstacles in flight. Both UCS forces have guns
that can shoot aircraft. First contact starts an ambush.
The demo sends five cruisers around
the west side to attack the garrison before moving the scout north.
The installed mission gives credit for the base goal on victory.
Rust uses the starting force and leaves construction unavailable here.

Slot 1 commands LC and slot 0 commands the hostile UCS. The colony guards
defend their base automatically after contact. The mission script checks
losses after a building falls. If all LC units die before first contact,
there may be no result. Resume an earlier save or restart.

## LC mission 6

```sh
cargo run --locked --release --features graphics -- play --lc6 "$WD" --fog --window
cargo run --locked --release -- demo --lc6 "$WD" --seed 12 --fog --save lc6.save
cargo run --locked --release -- verify-lc6 "$WD"
```

Bring the radar truck back to the LC headquarters. Both must survive.
Before the camera takes over, send your escorts around the east side of
the base. The demo aims for tile (111, 130). The radar truck drives
south on its own. A guard then parks across its only exit.

The LC observer can fly ahead of the escorts. UCS has seventeen
dedicated anti-air weapons protecting its airspace.
When orders resume, attack the guard with the escorts. Press 1 to select
the radar truck and 4 to find the drop-off. Order the truck to a clear
tile inside the marked area, for example (76, 29). Press 3 to check
headquarters. Slot 1 commands LC and slot 0 commands UCS. The campaign
uses slot 5 for this mission.

## LC mission 7

```sh
cargo run --locked --release --features graphics -- play --lc7 "$WD" --fog --window
cargo run --locked --release -- demo --lc7 "$WD" --fog --seed 12 --save artifact.save
cargo run --locked --release -- verify-lc7 "$WD"
```

You start with 30,000 credits and no units. **Land a building before tick
6,000.** When controls return, place a controller (P), a factory (F)
and solar panels (V) around the landing zone at (28, 115). Add a battery
(A) for night production. M orders a mine and T orders a tower. The
terminal accepts commands such as `orbit controller 25 115`.

Only six transport slots are available. A panel uses one and a larger
building uses three. Orders reserve credits and the landing area. If a
unit blocks touchdown, you get the credits back. Select a powered
factory and press B to produce vehicles.

Send one vehicle onto the exact artifact tile at (161, 35). Protect
the three research labs until pickup. Destroy all main ED buildings.
Collecting the artifact before the flyover skips enemy activation in the
installed script. The fog demo waits until after the flyover.

Use two peers for TCP. Slot 1 commands LC and slot 0 commands ED.
The script controls the research team. This mission occupies campaign
slot 6 and sends the remaining credits home.

## LC mission 8

```sh
cargo run --locked --release --features graphics -- play --lc8 "$WD" --window --fog
cargo run --locked --release -- demo --lc8 "$WD" --fog --seed 12 --save lc8.save
cargo run --locked --release -- verify-lc8 "$WD"
```

Keep the LC base alive through tick 90,000. Use E at a known gate and L
to switch layers. Intercept the quake tanks underground before their
automatic attacks reach the base. Use `build FACTORY_ID` in the terminal
to produce a heavy tank. Destroy all UCS structures and leave fewer than
five UCS vehicles. TCP uses two peers. Slot 1 defends the base.

## LC mission 9

```sh
cargo run --locked --release --features graphics -- play --lc9 "$WD" --window --fog
cargo run --locked --release -- demo --lc9 "$WD" --fog --seed 12 --save lc9.save
cargo run --locked --release -- verify-lc9 "$WD"
```

Use 1 for the technician, 3 for the ion tanks and 4 to find Golan.
Move the technician to the marked rectangle. Disable the headquarters
with ion fire and keep conventional weapons away from it. The game
remembers each goal independently. TCP uses two peers, LC in slot 1
and UCS in slot 0.

## LC mission 10

```sh
cargo run --locked --release --features graphics -- play --lc10 "$WD" --window --fog
cargo run --locked --release -- demo --lc10 "$WD" --fog --seed 12 --save lc10.save
cargo run --locked --release -- verify-lc10 "$WD"
```

Defend the northern outpost. If it falls, hold the remaining base
until ED arrives at tick 90,000. Use B for production, E for gates and
L to switch layers. Cover the route to the marker. The allied missile
tanks follow their own orders and at least one must get through. TCP
uses two peers. Slot 1 defends LC and slot 0 attacks as UCS.

## UCS mission 1

Point these commands at your local WDFiles directory.

```sh
cargo run --locked --release --features graphics -- demo --ucs /path/to/WDFiles --window --fog --detour
cargo run --locked --release -- verify-ucs-tunnels /path/to/WDFiles
cargo run --locked --release --features graphics -- play --ucs /path/to/WDFiles --window
```

The command vehicle starts selected. Right click the gold waypoint, press
Enter to run and wait for the destination to change. Move the same vehicle
to the exit and keep it there until the mission confirms victory. Losing
that vehicle ends the mission in defeat even when other allies survive.
You can use `--ucs` with host, join, replay and checkpoint loading too.
Player 1 controls UCS and player 0 controls the opposing side.
Four UCS support planes and three LC planes can scout from the air.
The command vehicle still has to visit the waypoints. Aircraft stay
on the surface. Press 8 for air defenses or 9 for aircraft.

For the optional detour, press E near the waypoint to enter the closest
known shaft. Move south to explore the tunnel near (147, 154), return via
the same shaft, then drive to the exit above ground. The two entrances
are in separate tunnel systems. A vehicle waits if the other side is occupied.
L switches views. Home locates your command vehicle. In the terminal use
`layer` and `enter ID X Y`. Right-click movement stays on the current level.

Omit `--detour` for the direct surface demo. The demo uses ordinary commands
and records the route in the replay. The 17 underground opponents start
stationary. Keeping the mission open until tick 54,000 brings in twenty
LC cruisers. Films, excavation and AI group formation remain open.

## UCS mission 2

Save a completed first mission and pass it to the campaign. The campaign
script processes the outcome and chooses the next surface. An unfinished
game or a defeat cannot unlock the defense.

```sh
cargo run --locked --release -- demo --ucs "$WD" --seed 12 --fog --save first.save
cargo run --locked --release --features graphics -- demo --campaign "$WD" campaignUCS_LS --after first.save --seed 12 --fog --window
cargo run --locked --release --features graphics -- play --ucs2 "$WD" --fog --window
```

Use `--ucs2 "$WD"` to start directly or to host, join, replay or reload a
defense save. Protect the marked command vehicle through tick 60,000
and clear the remaining attackers. UCS gets 4,000 credits. Select a
factory and press B to deploy a heavy plasma vehicle for 1,900 credits
after 2,400 ticks. The cost is charged upfront. The demo sends scouts east for ore, screens the southern road and
withdraws the command vehicle when threatened. Shift+Tab
speeds up the waits between attacks in a local game.

Keep the ten starting missile escorts alive. They carry a second
launcher that can fire at bombers independently of the main gun. The
first bomber wave arrives at tick 24,000. Three more follow at 6,000-tick
intervals. New factory vehicles lack these launchers.

Press 1 to select the builder. Point at an adjacent cyan tile and press G
to open a permanent shaft. Try (81, 60) near the starting position.
It costs 500 credits and takes 500 ticks. The terminal command is
`shaft ID X Y`. Keep the builder alive until work finishes. Send vehicles
with empty cargo through the gate using E and move them off the landing.

In addition to nine surface waves, six underground attackers arrive at
tick 25,000. Three carry earthquake weapons that hit buildings above them.
The demo sends four defenders down before the attack. L switches views.
Use `verify-ucs2 "$WD"` to compare both layers with the mission script.

Bombers move on the ground. Shields absorb eligible hits before armor and
recover a point per recharge period. Select a unit to inspect its charge.
Self-replenishing weapons consume ammunition in addition to reload time.
The selection panel shows rounds and time to replenishment. External
resupply is still open.
For a custom defender, [select a researched design](#choose-a-factory-vehicle)
when launching UCS2 through the campaign. This defense has no home shipments. The demo can lose before the deadline.
Use `--save second.save` on a successful defense to continue the campaign.
Fog changes what the scouts can see and can alter the outcome.

## UCS mission 3

```sh
cargo run --locked --release --features graphics -- play --ucs3 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignUCS_LS --after first.save --after second.save --select 3 --fog
```

Press 2 to select your army and 4 to center on the current objective.
Scout the base at (96, 159). When the builder arrives, press 1 to select
it. Build a power plant with P and four factories with F. Move the builder between sites as needed.
Leave room around the factories for new vehicles. Press 3 to cycle factories and B
to queue a vehicle. The default heavy missile walker costs 1,850 credits
and takes 2,400 ticks. Train air defenders before the fifth building
triggers the raid. Intercept the reinforcements and destroy
the remaining active enemy vehicles and structures. Dormant outposts
join the enemy if the transfer timer fires before victory.

The demo accepts the mission end button immediately. The script broadcasts
leftover credits on victory. The auxiliary bases do not spend those funds.
After three wins, use all three `--after` saves in order with
`--select 4` to play the fourth mission.

Only the two opposing armies fight. The neutral ED army and base levels are
omitted. Six attackers fly in during the raid.
The script checks the loss of all human units and buildings. Scouting,
construction, reinforcements and transfers survive a checkpoint.

### Build a UCS landing pad

On UCS3, UCS4 or UCS6, select the builder, press **Z** and click a
free adjacent tile. In the terminal use `pad ID X Y` with the builder's
unit ID and the tile coordinates. The pad costs 500 credits, takes 500
ticks and needs no power. Only one pad can stand at a time. Replacing a
destroyed pad costs another 500 credits.

On UCS3 the completed pad counts toward the five-building goal. It can
replace one of the four factories in the example above. These three
missions accept [a shipment from home](#deliver-to-a-new-pad).
[UCS7](#ucs-mission-7) uses an existing pad for campaign deliveries.

## UCS mission 4

```sh
cargo run --locked --release --features graphics -- play --ucs4 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignUCS_LS --after first.save --after second.save --after third.save --select 4 --seed 12 --fog
cargo run --locked --release -- verify-ucs4 "$WD"
```

Select the constructor with 1. Build a plant with P and four factories
with F. Cycle factories with 3 and queue tanks with B. Right-click ore
with a single tank selected to gather credits. Press 2 for your army and
4 to center on the objective. Repel the attacks and destroy the ED base.
The default tank fires only at ground targets. Each group of four escorts
includes two with separate anti-air launchers.
Leave the tunnel gate clear for the convoy. The escorts receive entry
orders automatically. Press L to switch layers and explore beyond the gate.
After victory, append `--after fourth.save` and omit `--select 4`. Slot 5 starts automatically.

## UCS mission 5

```sh
cargo run --locked --release --features graphics -- play --ucs5 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignUCS_LS --journal four.m25j --save-journal five.m25j --fog --seed 12
cargo run --locked --release -- verify-ucs5 "$WD"
```

The eight vehicles leave the tunnel automatically. Press Space to advance
the opening, L to change layers and Home to follow the action. Orders
unlock when the constructor arrives. Build power and a factory with P and
F. Cycle factories with 3 and queue a long-range walker with B. Right-click
ore with one walker selected. Press 2 for your army. Destroy the rebel base
first, then the LC buildings. A fifth win unlocks `--select 6`.

Network play here needs three peers. By default the host plays UCS in
slot 1. Have one guest join with `--slot 0` for the rebels and the other
with `--slot 2` for LC. Pass `--ucs5 "$WD" --fog --seed 12` to all three.

## UCS mission 6

```sh
cargo run --locked --release --features graphics -- play --ucs6 "$WD" --fog --window
cargo run --locked --release -- demo --campaign "$WD" campaignUCS_LS --journal five.m25j --select 6 --save-journal six.m25j --fog --seed 12
cargo run --locked --release -- verify-ucs6 "$WD"
```

Build an army near the starting camp. Keep your scouts home until the
convoy appears, even with fog disabled. The script checks whether you
have explored the perimeter. The existing buildings are static. Use the
builder to add a power plant and a working factory.

Orders pause as five neutral trucks approach the ED base. Once the
third truck arrives, destroy the ED buildings within 38,000 ticks.
The trucks then join UCS. Press 5 to select the survivors. Keep at
least three alive and destroy the LC buildings before the second
38,000-tick deadline. The protection goal stays active through victory.
A campaign win transfers the remaining cash and unlocks slot 7.

For a network game use `--ucs6 "$WD" --fog --seed 12` with three peers.
UCS occupies slot 1, ED slot 0 and LC slot 2. The simulation controls
the convoy until ownership changes.

## UCS mission 7

```sh
cargo run --locked --release --features graphics -- play --ucs7 "$WD" --window --fog
cargo run --locked --release -- demo --ucs7 "$WD" --seed 12 --fog --save blockade.save
cargo run --locked --release -- verify-ucs7 "$WD"
```

**Establish a second base before you sink the fleet.** Both final
strikes hit the starting base. Keep a building beyond radius 20 of
(43, 136). The demo uses the eastern coast for power and shipbuilding.

1. Select the builder with **1** and move to (125, 163). Press **P**
   to place a power plant at (123, 163). Use **H** at (126, 163)
   for a harbor. Its five land tiles need an adjacent water exit.
   The harbor costs 1,500 credits, takes 500 ticks and draws 50 power.
2. Press **7** to select the harbor and **B** to order a missile ship
   for 1,050 credits. Production takes 1,600 ticks. Leave the exit clear.
   In the terminal use `harbor BUILDER_ID 126 163` and `build HARBOR_ID`.
3. Haul ore and use walkers to destroy the ED and LC buildings.
   When the fleet arrives in the southeast, press **0** to cycle ships
   and right-click enemy ships. Your missiles reach 12 tiles. The ED
   guns reach eight. Survive both strikes to open slot 8. This mission
   pays no credits to the campaign.

In the campaign you can send up to 5,000 credits from home once.
Use the [shipment controls](#send-credits-and-carriers-from-home) or
add `--ucs7-cargo` on launch. Keep an exit free at the pad at (32, 125).
Delivery starts at tick 60. Only undelivered credits return home on
victory. This example saves at tick 55, then resumes with the
same starting journal and no additional shipment.

```sh
"$moon" demo --campaign "$WD" campaignUCS_LS --journal six.journal --select 7 --ucs7-cargo 5000 --seed 12 --fog --turns 11 --save inbound.save
"$moon" demo --campaign "$WD" campaignUCS_LS --journal six.journal --select 7 --load inbound.save --save-journal seven.journal
```

For TCP play use three peers with `--ucs7 "$WD" --seed 12 --fog`.
Slot 1 commands UCS, slot 0 ED and slot 2 LC. The ED ships and some
reinforcements can shoot at aircraft. Select a visible plane to order
the attack. The demo opponents can also attack aircraft.
Use **5** to select the airfield, **B** to order a bomber and **6** to
cycle bombers. They have to fly through enemy fire to drop their bombs.

## UCS mission 8

```sh
cargo run --locked --release --features graphics -- play --ucs8 "$WD" --window --fog
cargo run --locked --release -- demo --ucs8 "$WD" --fog --seed 12 --save ucs8.save
cargo run --locked --release -- verify-ucs8 "$WD"
```

Press 5 to find the commander and 6 for Fang. Keep the commander alive
and protect Fang while the LC base stands. The vanguard joins your
army at tick 2,096. Press 2 for your army and 4 to cycle visible targets.
Leave Golan with fewer than ten buildings and vehicles combined.
The 15 flak vehicles can fire only at aircraft. They still count as armed
units. Some reinforcements carry a second launcher for air targets.
TCP uses three peers. Slot 1 leads UCS, slot 2 is the LC ally, and
slot 0 controls Golan. The campaign starts mission 9 automatically.

## UCS mission 9

```sh
cargo run --locked --release --features graphics -- play --ucs9 "$WD" --window --fog
cargo run --locked --release -- demo --ucs9 "$WD" --fog --seed 12 --save ucs9.save
cargo run --locked --release -- verify-ucs9 "$WD"
```

Press 5 for the commander, 2 for your army and 4 for a visible target.
Protect the commander and keep at least one allied ED building standing.
Eliminate all of Golan’s vehicles and buildings. TCP uses three peers.
Slot 1 leads UCS, slot 2 supports ED and slot 0 commands Golan.
ED has four helicopters and nine ground vehicles that can target planes.
Three share a main gun between ground and air targets, and six have
separate anti-air launchers.
The campaign starts mission 10 automatically.

## UCS mission 10

```sh
cargo run --locked --release --features graphics -- play --ucs10 "$WD" --window --fog
cargo run --locked --release -- demo --ucs10 "$WD" --fog --seed 12 --save ucs10.save
cargo run --locked --release -- verify-ucs10 "$WD"
```

Keep your commander alive and protect both allied bases. Eliminate
Golan before tick 90,000. Use 5 to find the commander, 2 for your army,
3 for a factory and 4 to cycle visible targets. TCP uses four peers.
Slot 0 controls Golan, 1 leads UCS, 2 is ED and 3 is LC.
Your six planes can fly over ground obstacles. They are unarmed.
Choose a dual-purpose factory design to target enemy planes.
Some enemy reinforcements can shoot down your planes.

## Record, inspect and resume

Use fresh output names. Saves and recordings are local files. Keep them out of git.

For missions with a saved air roster, use the same installed mission
and parameters on every peer. The client checks the opening aircraft
and gun assignments even if some units have since been destroyed.
A mismatched roster stops loading before the network connection.

```sh
mkdir -p ../scratch
cargo build --locked --release
target/release/moon2510 demo --arena --seed 12 --turns 8 --record ../scratch/opening.rec --save ../scratch/t40.save --trace
target/release/moon2510 replay ../scratch/opening.rec --arena --trace
target/release/moon2510 demo --arena --load ../scratch/t40.save --trace
```

Use `inspect FILE` to check a save, recording or rotating recovery file.
It recognizes the file contents regardless of extension. For example,
these two commands should print the same final tick and state checksum.

```sh
target/release/moon2510 inspect ../scratch/t40.save
target/release/moon2510 inspect ../scratch/opening.rec
```

For other terrain use `inspect FILE --browse "$WD"`, `--mission "$WD" NAME`
or `--land FILE`. The saved world already contains the starting units,
so a different local map name can supply the same terrain. Use
`--mission` for a map outside the normal browser. A builder game also
checks the production recipe against local parameters.

To continue a skirmish on an installed map, use the same lookup with
`--load`, `--recover` or `replay`. The client keeps the saved deployment
even if the matching local mission has different starts. Add `--builders`
when resuming or replaying a construction game. For example,

```sh
target/release/moon2510 play --load match.save --browse "$WD"
target/release/moon2510 replay match.rec --builders --browse "$WD" --trace
```

To resume locally as a particular skirmish player, pass `--slot N` to
`play --load`. For example, `play --arena --load match.save --slot 3`
gives you P3's units and vision. Bots take the other sides. Without
`--slot`, local skirmish play defaults to P0. Scripted games keep their
assigned side.

Inspection verifies each recorded turn or the latest recoverable
checkpoint before printing anything to standard output. To compare
two players' files, compare **Rules**, **Terrain**, **Tick** and
**State**. A recovery file can be one turn behind. Keep both files
for normal recovery. The checksums help diagnose differences between
trusted peers. They do not authenticate a file.

To watch the recording while verifying it, run

```sh
cargo run --locked --features graphics -- replay ../scratch/opening.rec --arena --window
```

In the window, use **[** and **]** or the Previous and Next buttons to
switch between players in a recorded skirmish. The camera goes home
for that player. Their fog of war and shared team vision apply. Changing
perspective clears the selection and control groups. The viewer
reconstructs the new player's visible movements and recent hits up to
the displayed tick. It keeps each player's view separate.
Live and bot-controlled games keep their original perspective.

Skirmish replays keep the current verified turn and up to eight earlier
turns. At normal speed this gives you about two seconds of history.
The opening position or the start of a requested range is the earliest
possible frame. Use a [replay range](#replay-a-turn-range) for an older fight.

| Control | Effect in a skirmish replay |
| --- | --- |
| **Comma** or **period** | Pause and move by one tick, crossing turn boundaries. |
| **Page Up** or **Page Down** | Pause at the end of the previous or next verified turn. |
| **Enter** | Pause or play from the displayed tick. Playback continues into new turns after catching up. |
| **Space** | When reviewing an older turn, return to the latest verified tick and pause. Otherwise read one new turn. |
| **H** | Toggle the HUD. F12 captures the current view. |
| **F1** | Pause at the displayed tick and show replay shortcuts. F1, Escape or a click closes help. Enter resumes. |

The buttons below the map offer playback controls. The status strip
shows how far back you are. Switching perspective uses the displayed
positions and sight. A save uses the latest verified turn even if you
are looking back. A trace prints each verified tick once.

### Export one replay frame

Use a graphics build to capture a 1280×768 PNG without opening a window.
The tick is absolute, including for recordings started from a checkpoint.
Any recorded tick works, including the opening position and individual
ticks inside a turn. For example, to inspect tick 23, run

```sh
cargo run --locked --features graphics -- replay ../scratch/opening.rec --arena --screenshot 23 ../scratch/t23.png
```

For a skirmish add `--perspective 1` to start at player 1's home and
use that player's fog and team vision. This also works with `--window`.
The ID must be present in the recording. Scripted missions use their
designated player.

Add `--camera 9 9 4` to inspect tile (9, 9) at 4× in a window or PNG.
Use zero-based map coordinates and a zoom between 0.4 and 5 inclusive.
In a skirmish replay, point at the board or minimap to read the tile
and current zoom in the lower right. For instance, if the footer reads
`TILE 9 9   ZOOM 4.00`, use `--camera 9 9 4`.
The camera starts on the viewer's home layer, with no selection or
automatic tracking. It stays within the map near an edge. Panning to
an unseen base leaves it hidden. For example, to inspect a Basin start, run

```sh
cargo run --locked --features graphics -- demo --builders --players 4 --fog --seed 12 --turns 44 --record basin.rec
cargo run --locked --features graphics -- replay basin.rec --builders --perspective 1 --camera 54 54 4 --screenshot 151 yard.png
```

The client presents the preceding ticks to recover movement, firing and impact history, then
verifies the entire recording before creating the file. Use a fresh
filename. A graphics adapter or software Vulkan is required. Local art
and GPU filtering can change the appearance between machines.

With this option, `--trace` covers the whole recording and `--save`
writes its final state. Use `--window` and turn ranges separately.

### Export a replay clip

Use `--frames FIRST LAST` with a graphics build to stream a range
of absolute ticks, including both endpoints. For example, this Bash
pipeline produces six seconds of a 12-player Arena match. FFmpeg
encodes the video separately. Pick fresh output names.

```sh
set -o pipefail
cargo build --locked --features graphics
target/debug/moon2510 demo --arena --players 12 --seed 12 --turns 24 --record arena.rec
target/debug/moon2510 replay arena.rec --arena --camera 5 7 1.5 --frames 1 120 |
  ffmpeg -n -f rawvideo -pixel_format rgba -video_size 1280x768 -framerate 60 -i - \
    -c:v libx264 -pix_fmt yuv420p -movflags +faststart arena.mp4
```

The stream contains tightly packed RGBA8 pixels from top to bottom.
There are three frames per tick. The third matches a still at that
tick with the same camera, perspective and renderer. The opening
checkpoint has no incoming movement. Select it explicitly to include
it. Pipe the output directly to an encoder to avoid storing about
225 MiB of raw data per second.

The client verifies the whole recording before emitting pixels, then
replays it while rendering. A failed write stops the export.
`--save` writes the final replay state on success even if the clip
ends earlier. Use `--trace`, `--screenshot`, `--window` and turn
ranges in a separate run. Use `--perspective` for skirmish fog.

To add combat sounds, append `--effects "$WD" arena.wav` to the
`replay` command before the pipe. Set `WD` to your installed WDFiles
directory. After both outputs finish, combine them with

```sh
ffmpeg -n -i arena.mp4 -i arena.wav -c:v copy -c:a aac arena-sound.mp4
```

The separate 44.1 kHz stereo track covers exactly the selected ticks.
It starts with no earlier sounds playing and cuts off at the end of
the clip. Gunfire needs both endpoints in sight and the shooter on
screen. Visible projectile impacts and deaths sound once on screen.
The camera and perspective determine stereo position and visibility.
The client reads five combat effects from the local archives. Missing
or unsupported samples fail the export before the first frame.
Use a new path for the WAV. A closed encoder can leave a partial video.

Add `--no-hud` to `--frames`, `--screenshot` or a skirmish replay
`--window` to use the full canvas for the battlefield. This removes the minimap, menus,
orders, selection and unit bars. It keeps the selected player's fog,
team paint, construction and combat effects. Zoom is relative to the
available space, so the same zoom can show a different area with the
HUD hidden. Use `--camera` to hold the shot on a particular tile.
In a window, use middle drag and wheel zoom while the HUD is hidden.
Hidden buttons and selection ignore clicks. Press **H** to restore them.
In live builder games **H** still chooses the base.

```sh
target/debug/moon2510 replay arena.rec --arena --no-hud --camera 5 7 2 --screenshot 35 field.png
```

### Replay a turn range

Use absolute ticks at five-tick boundaries. For example, in the opening
above, this prints ticks 11 through 25 and writes the state at tick 25.

```sh
target/release/moon2510 replay ../scratch/opening.rec --arena --from-tick 10 --to-tick 25 --trace --save ../scratch/t25.save
```

For a checkpoint alone, set both bounds to the same tick. Omit a bound
to use the start or end of the recording. A recording started after a
host change can begin later than tick zero. A graphical replay with
`--window` starts at the selected tick. The client verifies skipped turns
and checks the rest of the recording before saving at the requested end.
A damaged tail or an early close before that tick prevents the save.

A checkpoint includes the world, RNG, active orders, factory queues, credits,
cargo, remaining ore, player membership, turn and next order sequences.
Provide the same terrain
when loading or replaying. Omit `--placements` because the starting units are
already in the file. Rules and formats are versioned independently of C++.
The Rust client cannot join C++ peers or read their saves and recordings.

## Idle guard

Press **J** or click **IDLE GUARD** in a skirmish to let your idle armed
ground vehicles and ships fire at visible enemies in range. They stay
where they are. The setting starts off and applies to future vehicles
as well. They remain eligible for idle-unit cycling. A new order takes
priority. Turning guard off leaves explicit attacks, holds and patrols
intact. In the terminal use `guard on` and `guard off`.

## Skirmish attack-move

Select an armed ground vehicle or ship, press **A** and right click
a tile. It stops to fire at visible enemies in range, resumes the route
when clear and guards the destination until you give another order.
Press **W** to have each selected combatant defend its own tile.
Guards, patrols and advancing units use gun distance to pick the
nearest visible enemy in range. They skip a target behind a friendly
blocker when they can see the entire line and target. Count one tile for a straight step
and one and a half for a diagonal. Lower unit ID breaks an exact tie.
An active firing cycle keeps its target while it remains valid.
This uses the last confirmed position, which can be a few ticks
ahead of the animation. The hold marker stays with the vehicle as
it moves on screen. Backspace undoes the whole unsent order.
In the terminal use `advance UNIT X Y`, `hold UNIT` and `stop UNIT`.

For one selected vehicle, **A** and **Q** show a red X on the board
when explored terrain blocks the destination. Patrol also marks its
starting tile once the display reaches the confirmed position, because
the two endpoints must differ. The command bar explains the warning. The preview ignores traffic, unseen terrain and
group formations. A normal marker does not guarantee a clear route.

Hold **Alt** or **Option** while aiming **A** or **Q** to preview a
route through explored terrain. Arrows point toward the next tile.
The command bar estimates steps and ticks from rest. For patrols the
estimate covers the outbound leg only. Combat, movement in progress,
unseen traffic and newly explored shortcuts can change the trip.
If the vehicle has no known route, you can still try the order.

In a fogged skirmish you can aim into unexplored terrain. The client
lets you queue ground moves, attack-moves, patrols, waypoints and
factory rally points without revealing an unseen cliff. Groups also
spread across unknown terrain. When the turn starts, the simulation
checks each order separately. If the destination is impossible, the
unit keeps its previous order. Once explored, unsuitable destinations
are flagged immediately.

In fogged skirmishes a building site needs sight of each occupied tile
and prior exploration of the terrain corners. For an irregular building
the empty parts of the footprint do not count. The mine preview waits
until it can see ore and knows the terrain around it. An attack aimed
at a visible target may still fail when the turn starts if the target
has moved out of sight or been destroyed.

On placement maps, press the top-row **0** to cycle through your ships.
An assigned control group takes priority. The terminal distinguishes armed
and unarmed ships. The tactical view shows a pointed bow and a square stern
when a local model is unavailable. On a busy movement bar, **R** shows
the anti-air reload, **G** the ground reload and **AIM** the wait until
the next fire check. **S** and **D** show straight and diagonal step times
when space permits. Timers are in simulation ticks.

At a distance, a tracked vehicle with a gun can engage ground targets.
Twin gold-tipped launch tubes mark an anti-air-only vehicle. A cab
without a turret marks an unarmed hull. Check the selection panel for
dual-purpose guns and independent anti-air weapons.

Press **I** to find your next idle vehicle or builder. **Shift+I**
cycles backward. Arrivals become eligible on the tick you see them
stop. Units with a pending order stay off the list until
you undo it or the turn is confirmed. Guards and patrols remain on duty.

Groups use formation positions. Aircraft, builders and unarmed units
keep their orders. Orange chevrons mark your destinations. Press A,
Escape or Backspace to leave targeting mode. Backspace after a click
undoes the whole unsent formation order.

## Skirmish rockets

Orange trails mark rockets aimed at a fixed tile. SR1 and MR1 rounds
travel at 40 units per tick with the original data and 60 with the
updated data. The heavy LCWHC1 fires a ground-only shot at 55 units
per tick. It ignores armor and shields. A tile is 256 units across.
The launcher aims at the target's current tile.
Moving clear or landing before impact can avoid the shot. Another enemy
on the same path and at the same altitude can still take the hit. A
launcher assigned to both ground and air targets shares its ammunition
and cooldown. An independent anti-air launcher reloads separately.

## Skirmish results

After a win or draw, the window shows each player's surviving vehicles,
buildings, queued vehicles and credits. Select **Forces** or **Economy**
to compare bars and exact counts. Tab, Shift+Tab and the left and right
arrows cycle pages. Click outside the tabs to view the battlefield.
**F4** toggles the report. A replay launched from Home waits for the
verified end before showing results. Dismiss the report to see the final dock.
With history available, choose **Review** or press **comma** to go
back one tick. **Page Up** goes back one turn. **Latest** or **Space**
returns to the end without reading the file again. Choose **Report**
to reopen standings or **Leave** to return to Home after confirmation.
A direct replay still closes automatically at the end. Completed matches also print results to
standard error so `--trace` stays machine-readable.

Ore is the income you earned. Net gifts are credits received minus
credits sent. Spending includes paid work lost when a factory was
destroyed and excludes refunds. Winning teammates share victory even
if they lost their last unit. An incomplete game keeps balances private.

## Skirmish waypoints

Select a surface vehicle, ship or builder and hold **Ctrl** while
right-clicking stops in sequence. Start from idle or extend an ordinary
move. A formation gets separate destinations around each click.
Cyan numbers show confirmed stops and gold shows pending ones.
Backspace undoes one unsent gesture for the whole group.

In the terminal, separate commands with commas. For example, on clear
ground you can enter `waypoint 1 8 3, waypoint 1 8 7, waypoint 1 12 7`.
A unit can have up to eight stops including its current destination.
As it reaches each stop, you can add another. Use **S** or `stop UNIT`
to clear the route. Replacing it with an ordinary move also clears
the remaining stops. End a patrol, attack or harvest before appending.
Aircraft and ore carriers have separate movement rules.

## Skirmish patrols

Press **Q** and right click a different tile, or enter `patrol UNIT X Y`
in the terminal. Armed ground vehicles and ships travel back and forth
from their positions when the order takes effect. They pause to fire
like attack-move units, then continue on the same leg. Violet arrows
show your units’ current destinations. A group patrol uses formation
positions at the far end.

Press Q again, Escape or Backspace to cancel targeting. A switches
to attack-move. Backspace after a click undoes the unsent group order.
Use **S** or `stop UNIT` to end an active patrol.

## Cancel skirmish construction

Select a builder that is still working and press **X** or click
**Cancel Build**. The button shows the refund. Once the command takes
effect, the site is free, the builder is idle and the full price is
available again. Rebuilding starts from scratch. Use Backspace to undo
a cancellation or placement before submitting the turn.

You can order the replacement before submitting the cancellation.
For example, press **X**, then **P**, then right-click the same site
to start a fresh power plant using the refund. Backspace removes the
replacement first. Press it again to keep the original job.

In the terminal, use `abort UNIT` with the builder's ID. You can spend
the refund in the same turn. For example, `abort 1, give 2 37` sends
37 credits to teammate 2. Completed buildings and sites lost when a
builder dies give no construction refund.

## Reading the tactical view

Press **F11** to toggle borderless fullscreen on the current display.
This works in the picker, during play and in replays, including while
Save As, Options or the leave prompt is open. The window keeps its
fullscreen setting when a match starts.

Press **F10** to compare the installed models with tactical symbols
without changing the camera or selection. Press it again to use models
where available. Terrain stays the same. Anything smaller than 16
logical pixels uses a symbol. A large factory can keep its model
as nearby vehicles switch to symbols. Two units sharing a tile
switch sooner because each gets half the space.

In **Match options → Health and shields**, choose **Automatic**,
**Also damaged units**, **All owned units** or **Off**. Extra bars only
appear on your units. Missing hull points or shield charge count as
damage. The Off setting keeps team markers and inspected ammunition.
Clean captures still hide all bars.

With Automatic, select a unit or point at it to see its hull and shield bars. They
also appear for three seconds of game time after a visible loss of
health or shield charge. At close zoom a shield hit lights a cyan rim for six ticks. The rim
breaks into arcs when the last charge is lost. The effect also appears
in clean replays. An idle model keeps a small team-colored tag.
At close zoom, select or point at one of your own units to see the
magazine levels along its right edge. Gold shows primary ammunition,
lavender a separate anti-air magazine. Shared ammunition appears once.
An empty track means the weapon is out of rounds.

Ridges cast short shadows on known dry ground as the light changes.

When placing a building in a builder skirmish, hover over a valid site
to preview the model in cyan. The whole footprint must be in sight
and clear of visible vehicles. F10 hides the model and keeps the
placement marks and power forecast.

During construction, your model rises from the foundation. An amber
line marks the current height. Zoom in to see sparks move along that
edge. F10 shows the scaffold symbol instead.
You can still see the building take shape in a replay with `--no-hud`.

In an installed builder skirmish, select your factory and hover over
**B Add Vehicle** to inspect its design, even during a power outage.
Range is in tiles. Volley is total damage before armor, across all shots.
Delay is the weapon's base firing interval in ticks. A second is 20 ticks
at normal speed. The figures also work with symbols and restored saves.

At close zoom, the Arena and Basin factory models and the tactical
symbol raise their shutters during the second half of production.
Only the owner sees the door move. Green lamps indicate work in
progress, amber a pause or outage and red a blocked launch.
Allies and opponents see a closed bay with inactive lamps.
The radar sweep on a base is decorative. It does not indicate sight range.

Select an armed vehicle in a skirmish to open its command bar.
Click Attack Move or Patrol and right click the destination. Hold and
Stop need no destination. Use Cancel to leave targeting mode or Undo
to remove the last planned action. Hover for details. Run and Pause
toggle continuous play. Space Step submits one turn and pauses.

At normal speed the view draws up to three positions per confirmed
step. Hulls, turrets and shadows turn together between those positions.
A firing gun points along the shot immediately, even mid-turn.
Click or drag over the vehicle where you see it. Shift and right
click still targets the terrain beneath it. Fast playback skips the
intermediate positions. At close zoom, smoke indicates a unit below
33% hull. A direct hit lights the struck tile for three more ticks if
both ends of the shot were visible. Losing sight extinguishes it.
Visible combat deaths give a brief flash and sparks. If a
rocket destroys an aircraft above a tank, both effects stay in the
upper half of the tile. Both centers stay on the same tile in perspective.
Tracks, wakes, ground marks and projectile motion follow the map as you
rotate the camera.

A visible loss on dry ground leaves a scorch mark for up to 60 ticks.
It fades sooner if you lose sight. Bridges, water, tunnels and aircraft
lost in flight leave no mark.

At close zoom, shells draw a short tapered streak and sparks at the
impact. Gunfire lights the ground under the barrel for one tick. A
hit from a shell, beam or projectile lights nearby visible terrain.
The flash is stronger at night and fades with the impact.

A flying model casts a shadow on the ground as it rises. The shadow
disappears while another unit occupies the same tile.

When a rocket crosses into sight, its first marker gives no direction.
The trail starts once you have seen an uninterrupted step.

An electric hit draws a blue arc. A thermal hit draws a straight
orange ray. The color lingers briefly at the point of impact.
At close zoom, ships without a model show an armed turret or an
open deck. The barrel can turn independently of the hull.

At close zoom, moving vehicles leave paired tracks and ships leave a
short wake. These fade over eight ticks. A step must stay visible,
including both side tiles on a diagonal. A trail disappears when it
leaves sight. Changing perspective in a skirmish replay rebuilds the
history using the new player's vision.

Hover brackets mark visible units. For a stack, point at the upper half
for the aircraft or the lower half for the ground unit. With a selection,
the brackets follow the right-click target, including a weapon that can
only engage one of the two. On the minimap, a gold reticle means the
selection can take terrain orders. The game checks the destination when
you issue the order.

Hold Alt or Option to see the tiles in range from your vehicle's current
simulation position. A solid gold line marks ground reach. Short cyan
dashes mark anti-air reach. The outline includes the same diagonal
tolerance used for shooting. It does not check ammo, cooldown, vision or
whether a target is present.

With one armed surface vehicle selected in a skirmish, keep holding Alt
and point at an explored tile. The command bar shows the terrain and
how many ticks it takes that vehicle to **leave** the tile, straight or
diagonally. **Blocked** means the vehicle cannot stand there. The readout
ignores traffic and appears only after you explore all four corners.

F2 follows a selected vehicle through movement and zoom. If it is lost,
the camera stays at its last known position. F3 centers on the impact
tile of a recent visible shot. The minimap alert lasts up to 60 ticks
(three seconds at normal speed). For direct fire you must see both
ends of the shot. A projectile impact only requires sight of the hit
tile. The alert disappears if the impact tile leaves sight.
Shift+F3 steps back from the centered alert through up to three distinct
locations. It wraps to the latest alert. The history remembers one
minimap pulse per tick and clears across a change of viewer or layer.

The minimap draws the visible parts of buildings or a hollow square
when the footprint is too small. With fog enabled, aim at a visible
part of a building to attack it. Ore deposits appear in gold and lava
in orange. Tan stone marks a cliff that blocks ground vehicles. In fog,
you need to scout all four corners of the tile to see this marker.
A bridge stays visible over a cliff. White outlines mark selected
vehicles on the displayed tick. Orders appear as destination markers.
Nearby markers share space
and the map shows up to 24, prioritizing pending orders. Use the main
view to target a unit, harvest ore or place buildings.

With fog enabled, shared vision lets you see allied units. Their
cargo, queues, power settings and mine targets stay private. The mine
preview highlights ore in sight. The mine can also extract ore outside
your current view.

A crossed lightning bolt marks a power shortage. A red power switch
means you turned the site off. An amber bar with five segments counts
down a sale. Only the owner sees the switch and sale status.

## Sell a skirmish building

In a builder match select a completed building and press **Y** or click
**Sell**. The button shows the refund. Empty any paid queue with **X**
and turn off automatic purchases with **V** first. The building stays in
play for 100 ticks (five seconds at normal speed). Press **Y** again to
cancel before the timer runs out. In the terminal use `sell 4` and
`unsell 4` for building 4.

You get half the construction price, rounded down, when the building
comes down. Losing it to enemy fire first forfeits the refund. You
can sell without power. Selling a plant can leave your other buildings
without supply. A bot taking over cancels pending sales on its first turn.

## Skirmish building power

In a builder match select your completed power plant, base, mine,
refinery, factory or small tower and press **O** or click its power switch. The
terminal accepts `power 4 off` and `power 4 on` for building 4. Backspace
undoes a pending switch in the window.

**Manual Off** releases a building's share of the grid. Turning a plant
off can cut power to several buildings at once. **On / No Supply** means
the building will start again when enough power is available in range.
A blackout preserves paid work and the repeat setting. Use **U** to
pause production across your factories and bases while keeping power
available to the rest of your economy.

Hold **Alt** with your builder selected to see the power grid. Green
outlines show geometric coverage, including plants that have no spare
power. Gold lines connect each powered building to its actual supplier.
Select a plant to isolate its customers, or a consumer to see just
its supply. Teammates sharing vision still have separate grids.

Hover over a valid construction anchor to check supply before placing
a building. A dashed cyan link and plant ID show which plant could
supply it **now**. An amber warning distinguishes insufficient capacity
from being out of range. A new plant shows its output and reach.
The preview uses the currently displayed tick. It reserves no power.
Other buildings may take capacity before construction finishes.

## Skirmish production

Press **U** or click the production indicator to pause or resume all
your factories and bases. In the terminal use `production pause` or
`production resume`. Orders take effect at the next turn. A pause
holds finished vehicles at the exit, stops countdowns and suspends
automatic purchases. You can still pay for new orders and request
refunds. Construction, ore deliveries and other players keep going.

Your pause survives a save or host change. A bot taking over your slot
issues a resume order on its first turn.

Select a factory or base. **Cancel Last** (X) removes one paid order,
even during a blackout or while a finished vehicle is waiting for an
exit. You get the full purchase price back. Other orders keep their
progress. Backspace only undoes a gesture you have yet to submit.

The second line previews the work your planned orders will keep. With
one job five ticks into a 20-tick build, **B** then **X** adds and
cancels a second job. **Keep 5/20** means the original job survives.
**X** then **B** refunds the first job and buys a new one. **Restart
0/20** warns that you lose all five ticks. The first line shows the
displayed state until you submit the turn.

If a vehicle launches during the turn animation, an accepted purchase
or refund counts the paid jobs remaining at the turn boundary. The
next vehicle starts with a fresh progress bar. Undo all edits to return
to the displayed queue. A courier uses the whole line, so its tooltip
shows one slot or the ground orders you need to clear.

**Auto** (V) buys one vehicle whenever the queue is empty and power,
credits and unit capacity allow. Manual orders go first. If two idle
sites compete for the last credits, the lower unit ID buys first. A
blocked vehicle stays paid and takes up its place in the queue. Turning
Auto off keeps paid jobs. Cancelling the last paid job turns Auto off.

In the terminal, try `repeat 1 on`, `repeat 1 off` or `cancel 1` with
your own producer's ID. In team games you can refund a job and give the
credits to an ally in the same turn with `cancel 1, give 2 100`.

## Skirmish rally points

In an Arena match, try `rally 1 10 5, build 1`. In builder games use
the ID of your factory or base. All future launches use the destination
set when they leave the building. This includes paid vehicles waiting
for a free exit. Use `rally 1 off` to cancel future moves. Vehicles
already in transit keep their orders.

In the tactical view, select your producer and right click a land tile
to place the gold flag. Right click its footprint to clear the point.
Backspace undoes an unsent change. The flag appears only for the owner.
Press R or click Show Rally to center on it without sending an order.
A queued clear disables the button until you undo it or set a new point.
With a builder selected, R still chooses a refinery.

## Team skirmishes

Use `--teams` on a new skirmish to assign a team to each player in
slot order. The following match puts slots 0 and 2 on team 0 against
slots 1 and 3 on team 1. Replace `demo` with `play` to command slot 0.

```sh
target/release/moon2510 demo --arena --teams 0,1,0,1 --seed 12 --fog --trace
```

Use team IDs from 0 to 15 and at least two different IDs. The list sets
the player count. If you also specify `--players`, the count must match.
Installed builder maps can fit up to 16 players. Basin allows four.
Leave out `--teams` for a free-for-all. Every peer needs the same list
on a fresh launch. Omit it when loading, recovering or replaying.
Those files already contain the team assignments.

In builder games, a team with more than three possible mining routes
may see a delayed draw. The game estimates how much the team could
raise even if it cannot afford every step in that order.

Teammates share sight and exploration on both layers. Each player
controls their own units, production and credits. The terminal marks
allies with `&`. The tactical view uses green ally markers. Team victory
waits for incoming lethal enemy shots, even after the last launcher dies.

Send credits to a living teammate with `give SLOT AMOUNT`. For example,
`build 1, give 2 500` spends on production first, then sends up to 500
of the credits left. Orders execute by player slot, then in queue order.
A lower slot can fund a higher slot's purchase on the same turn. An
earlier failed purchase will not retry after a later gift.

In the tactical view, click the recipient or press **T** to cycle allies.
Click **GIVE** or press **G** to queue a gift. The default is 100 credits.
Use **Shift+G** or Shift-click the button to cycle through affordable
amounts of 100, 500, 1,000, 2,000 and 5,000 credits. Cycling spends
nothing. Release Shift to send with G. The gift is capped at the
credits left after your earlier orders.
**Backspace** undoes the last pending order. The header shows the total
queued for that ally and how much of your current balance is still free.

## Play between machines

Use direct TCP only with trusted peers. It has no authentication or
encryption. Use the same Rust build on all machines.

### Host or join from the window

1. Run `cargo run --locked --features graphics -- skirmish`. For a
   local map, use the same construction mode on each machine. With
   `--browse "$WD"`, each guest can find the host's installed map.
   With `--mission` or `--land`, select the matching map yourself.
2. Press **N** or click **Network**. Choose **Host** on one machine and
   **Join** on the others. Use `127.0.0.1` on one machine. For LAN play
   enter the host's reachable IPv4 or IPv6 address and port on all machines.
3. Set up the match and press Enter on the host. On each guest press
   **F** or click **Use host settings**. Check the map, teams, fog, seed,
   turn limit and available slots. You can also set up each copy manually.
4. Choose a free guest slot and human or bot control. Press Enter to join.
   Escape cancels the request or returns from waiting to the form.

If the preview warns of a draw at the start, you can still open
**Network**, choose **Join** and press **F**. The host may have a
playable team layout on that map. You can join once the imported preview
passes the same opening checks as a local game.

Previewing a fresh skirmish can switch between the built-in maps. It
keeps local file paths and checks the terrain and starting state before
changing the form. It leaves slots open until guests join, so two guests
can see the same free slot. Refresh with **F** if another player takes it.
If the host changes the turn limit or moves a host-controlled bot, the
join also fails. Refresh and review the new settings before joining.
Other guests can fill different seats without invalidating your preview.
For a shared save, open `skirmish --load FILE` on each computer with
the matching terrain. Press **F** on the guest form. The game checks
the checkpoint already open in the window before suggesting any seats.
For recovery bundles and scripted games, agree on settings and slots
manually.

Click a field or use Tab. Type a numeric address without brackets,
then enter the port separately. In the address field, the semicolon
key inserts a colon and A through F are hexadecimal digits. Tab to
Port before using F to fetch or B to edit bots. Left and Right move
the caret. Backspace removes one character and Delete clears the field.

Paste a complete invite such as `192.0.2.1:2510` or `[2001:db8::1]:2510`.
IPv6 invites need brackets. Scope identifiers such as `%en0` are local
to one machine and cannot be shared through the form. The host waits
for all slots, and so does every guest already accepted. If a waiting
machine loses power or its network, its slot opens again after a while.
During play a paused player holds up the turn for as long as they like.
If you choose to leave meanwhile, the client waits ten seconds for the
turn and then closes the connection. F7 still exports the last turn.
For rotating checkpoints, start the setup screen with
`skirmish --autosave p0.resume`. Enter then opens Network. Pick a
fresh filename on each machine. For [installed skirmish maps](#installed-skirmish-maps)
compare the terrain ID as well as the settings. Each peer needs a local
copy of the map. Paths may differ.

### Inspect or join from the terminal

Use `inspect-host` to check an opening without joining. For example,
start this host on one terminal and leave it waiting.

```sh
target/release/moon2510 host 127.0.0.1:2510 --arena --teams 0,1,0,1 --bots 1,3 --fog --seed 12
```

On another terminal, inspect the roster and join the free seat.

```sh
target/release/moon2510 inspect-host 127.0.0.1:2510
target/release/moon2510 join 127.0.0.1:2510 --from-host
```

`--from-host` fetches the current settings again, checks the opening
locally and asks for the lowest free slot. If another guest gets there
first, it tries the other advertised openings in ascending order.
Check stderr for the assigned slot. Add `--slot N` to require a specific
seat. A change to the previewed settings, a network failure or running
out of advertised slots requires a fresh join.
You can still use `--window`, `--auto`, `--record`, `--autosave` and
`--save`. Built-in maps need no flags.

For an installed map, point the guest at its own archive. Include
`--builders` for a construction game. For example, to join an installed
construction game on the same computer, run

```sh
target/release/moon2510 join 127.0.0.1:2510 --from-host --browse "$WD" --builders
```

The guest looks through the normal skirmish list. It checks the terrain,
roster and exact opening, including starting positions. Local names can
differ. The host sends no file names. Use `--mission "$WD" NAME` to pin a
map or choose one outside the list, and `--land FILE` for a loose map.
Use manual joins for existing saves and recovery.

For a fresh placement game, supply local parameters on each machine.
For example, these commands start five sides with one open guest slot.
Replace the loopback address with the host's LAN address for another
machine.

```sh
target/release/moon2510 host 127.0.0.1:2510 --mission "$WD" marenectaris --placements "$WD" --teams 0,1,0,1,1 --bots 2,3,4 --fog
target/release/moon2510 join 127.0.0.1:2510 --from-host --browse "$WD" --placements "$WD"
```

The browser compares the entire opening after resolving placements
and weapons. A mismatch leaves the slot free. Use the same local flags
with graphical `skirmish` setup to fetch a placement host. For an
existing recording, save or recovery file, omit `--placements`.

### Join from a shared save

Each computer needs a local copy of the same skirmish save. For example,
start an Arena host and a guest with their own filenames.

```sh
target/release/moon2510 host 127.0.0.1:2510 --arena --load host.save
target/release/moon2510 join 127.0.0.1:2510 --from-host --load guest.save
```

The host preview includes the tick, teams, bot slots and turn limit.
It sends no file or path. For installed builder games the preview
shows the opening factory assignments. The save keeps any later
design changes.

The guest infers Arena, Flat or Basin.
For installed maps include `--mission` or `--browse`, plus `--builders`
for a construction game. For a loose map include `--land`. When
resuming a standard skirmish, one computer can use a mission archive
and another the matching loose terrain. The saved state and terrain
must both agree. This does not change fresh-game requirements. Omit
`--placements` because the save already contains the roster. Use
`--slot N` to keep your previous side. A different checkpoint at the
same tick fails before admission. Use `--recover` separately when the
players lack a common save.

### Host-controlled bots

Two computers can run a larger skirmish. Set the total number of players
including bots on both computers. On the **Host** form press **B** or
click **Edit bots**. Click slots to switch them between guest and bot.
You can also select slots with Up and Down and toggle them with Space.
Press R to clear all bots, Escape to cancel or Enter to apply. Keep the
host and at least one network guest. Tell guests which slots are open.

For example, these commands put two people on team 0 against two bots on
team 1. Run the first on the host, then the second in another terminal.
Replace the loopback address with the host's LAN address for separate
computers.

```sh
target/release/moon2510 host 127.0.0.1:2510 --arena --teams 0,1,0,1 --fog --bots 1,3
target/release/moon2510 join 127.0.0.1:2510 --arena --teams 0,1,0,1 --fog --slot 2
```

Only the host supplies `--bots`. The same option works with `skirmish`,
`--load` and `--recover`. The separate `--auto` option puts your own
slot under computer control. Every remote player still needs a connection.
When changing hosts, the new host must choose the bot slots again. To
replace a departed player with a bot, agree on that change before recovery.
A timeout never converts a guest to a bot.

### Direct launches

The following example uses three terminals on the same host.
On a trusted network replace the loopback address with the host's address.
Each participant can independently add `--window` with a graphics build.
Remove `--auto` on any machine for human control.

The window opens a waiting room before the first turn. The host sees
the bound address, open slots and the number of human guests still
needed. Bot slots appear separately. Guests see their own slot and
teams. After Fetch they can also distinguish bots from guest slots.
Manual joins mark unconfirmed assignments as Unknown. During recovery the host
shows how many connections have arrived. The match starts automatically
once the peers agree. Press Escape or click Cancel to leave while waiting.

```sh
target/release/moon2510 host 127.0.0.1:2510 --players 3 --arena --seed 12 --auto --trace
target/release/moon2510 join 127.0.0.1:2510 --players 3 --arena --seed 12 --auto --slot 1 --trace
target/release/moon2510 join 127.0.0.1:2510 --players 3 --arena --seed 12 --auto --slot 2 --trace
```

For manual joins with three or more players, choose a distinct `--slot` for each guest.
A two-player game assigns the other slot automatically. This also applies
to loaded games and recovery. The host defaults to slot 0 in a skirmish.
Each machine needs fresh, distinct paths for recording, final save,
autosave and its temporary `.part` file. The client checks for common
path conflicts before connecting. On Mac and Windows it checks case
and Unicode spellings, including names like `Équipe.resume.part` and
`équipe.resume.part`. This can reject distinct names on a case-sensitive
volume. The client still refuses to overwrite a file
that appears during the match.

The host lists the open slots. A duplicate slot or a different starting
state is refused without removing guests already waiting. Retry with a
listed slot and matching map, seed and rules. If a waiting guest leaves,
the host lists its slot as open again. A partial connection reserves no
slot. The host can process up to 32 unfinished handshakes concurrently
and drops each after 30 seconds. This deadline covers the greeting and,
for `--recover`, the entire checkpoint offer. A partial offer reserves
no player slot.

Every non-bot slot must connect before play begins. The host generates bot
orders locally and sorts all inputs by slot and sequence. Every slot has a
batch for every turn, even if empty.
A slow peer stalls everyone. A timeout never substitutes a pass. Each participant
compares world and command checksums for every tick before continuing.
These checks detect disagreement and provide no protection against cheating.

For a planned host handoff, set `--turns 8` on the host and use `--save`
with a different local file per participant. Manual guests can omit
`--turns`. Protocol 10 sends the host limit after everyone joins, including
after recovery. The count starts at the agreed checkpoint. A larger guest
limit stops with the host. A smaller guest limit leaves early and can
interrupt play for everyone else. Use matching builds throughout. Restart with
`--load FILE --arena --host-slot 1` on all peers. Omit `--players` and `--seed`.
Player 1 now runs `host`. The others run `join` with their unchanged `--slot`,
including slot 0. A disconnect ends the connection. A lost confirmation can
reach only some players. Use recovery files when a common save is unavailable.

### Recover from a disconnect

If the graphical skirmish shows **Network turn stopped**, click **Export**
or press **F7** before closing the window. This writes a new file such as
`moon-p0-t35.resume` in the working directory. You can retry a failed
write. After success, the button disappears and F7 leaves the file alone. Each player
can export their own file, even without a previous `--autosave` option.
If you close the window while another peer still owes a turn, a local
`--record` file ends at the last recorded confirmation. A late network
reply cannot extend that file. Closing with an unconfirmed turn still
returns an error and skips the final save.
Use `--autosave` for protection if the entire process closes.

From a Home match, press **R** after export. Recovery setup uses the
exact bytes exported on this machine, even if the file later changes.
Check the address, host, bots and local slot on each computer. Press
Enter on the host first.

To change hosts when both recovery forms show **H**, press H on both
computers. The two players keep their original sides. The new host
takes over the same bots. Enter the new host's address and port on
each computer and verify the assignments before pressing Enter. This
shortcut requires exactly two known network seats. With more peers,
or after editing slots or bots, configure the host and slots manually.

For direct launches, press Escape and restart with `--recover`.
A failed order batch is discarded. If your local checkpoint is one turn
ahead, the HUD shows the old and agreed ticks when play resumes. Reissue
orders from that turn. A peer already on the agreed tick gets no warning.

A recovery guest keeps its original machine number. If the host reports
a bot reservation or duplicate seat, check the slot and the host’s bot
list. A checkpoint conflict means the saved states or intervening
commands disagree. If there is no common checkpoint within one turn,
choose matching recovery files or restart together from a shared save.
Earlier builds and a socket that closes before the reply can still give
a generic disconnect error.

For an Arena or Flat recovery, each player can reopen the network form with
`skirmish --recover p0.resume --autosave p0-next.resume`, substituting
their own filenames. Both `skirmish --recover` and `skirmish --load` recognize
Flat saves from a headless host. Omit `--arena` for Flat. For Basin add
`--builders`. For installed maps
use `--browse "$WD"` or pin a name with `--mission "$WD" NAME`. For a
loose map use `--land FILE`. Add `--builders` for construction games.
Select your old slot and the agreed new host slot. The form reads the roster and fog setting
from the checkpoint. A retry uses the same checkpoint even if the file
has changed. Exit and reopen to select newer data.

For direct launches, give each peer a fresh local filename with `--autosave FILE` when starting
the match. The client writes the initial state and replaces its file after
each confirmed turn. Keep the adjacent `.part` name free for updates.
The client stops updating a checkpoint if the path disappears, becomes
a link or contains different bytes from its last write. Keep one writer
per file. The check and rename are separate filesystem operations.

If a player disconnects, agree on a new host and have every network peer reconnect
with its own `--recover FILE` and the same map. For example, for a three-player
arena with slot 2 taking over, start these in separate terminals.

```sh
target/release/moon2510 host 127.0.0.1:2511 --arena --host-slot 2 --recover p2.resume --autosave new2.resume
target/release/moon2510 join 127.0.0.1:2511 --arena --host-slot 2 --slot 0 --recover p0.resume --autosave new0.resume
target/release/moon2510 join 127.0.0.1:2511 --arena --host-slot 2 --slot 1 --recover p1.resume --autosave new1.resume
```

The recovery host lists the slots still needed. A guest with the wrong
checkpoint can retry without restarting the lobby. A duplicate cannot
replace a connected player. After the host accepts all slots, everyone
must confirm the latest common turn before play resumes. A player
one turn ahead rolls back if their previous checkpoint matches. Reissue
any inputs after the reported tick. A wider gap or conflicting histories
requires everyone to load a shared save. Recovery files and regular saves
have distinct formats. Use a fresh `--record` path for the resumed segment.
The previous recording can overlap by one turn on a peer that rolled back.
Recovery requires all slots and a manual restart. There is no automatic
host election.

## Checks for changes

Clippy runs on all targets and features with warnings denied. The package
rejects unfinished code, debug macros and production `unwrap()` calls.
The simulation library also rejects floating-point arithmetic, hash maps,
hash sets and reads of the system or monotonic clock. Window redraw timing
has a single explicit exception in `display.rs`.

```sh
cargo fmt --all --check
cargo clippy --locked --all-targets --all-features -- -D warnings
cargo test --locked
cargo test --locked --features graphics
cargo test --locked --features graphics --bin moon2510 offscreen_triangle -- --ignored --test-threads=1
MOON_WD=/path/to/WDFiles cargo test --locked --features graphics installed_builder -- --ignored
MOON_WD=/path/to/WDFiles cargo test --locked --release --test campaign_cli -- --ignored
MOON_ARCHIVES=/path/to/WDFiles/Levels.wd MOON_PARAMETERS=/path/to/WDFiles/Parameters.wd cargo test --release --locked --test installed -- --ignored --nocapture
```

### Live play across operating systems

With Python 3, Cargo and a local Docker Desktop running Linux containers,
run this optional check from `rust/`.

```sh
python3 -I tests/live_docker.py
python3 -I tests/live_docker.py --repair
python3 -I tests/live_docker.py --auto-join
```

The [test](tests/live_docker.py) builds this checkout twice. It copies
`Cargo.toml`, `Cargo.lock` and `src` to a temporary container. The second
command also generates and copies a four-player checkpoint from the
native repair test. It resumes at tick 15, with four damaged factories
due to repair on the next tick and a salvo from four linked launchers
already in flight. The third command launches three simultaneous
`--from-host` guests without specifying seats, checks that each gets
a different slot and then assigns seats explicitly on recovery.
The default image is `rust:1-slim-trixie`. Use `--image` to select a
different Linux Rust image with the same Cargo layout. Docker may
download the image and dependencies. No installed game data is needed.

Two local clients and two Linux clients play a fogged 2v2 on Arena.
The host moves from slot 0 to Linux slot 3 after 40 ticks of play
and back to slot 2 after another 40 ticks. Each client recovers from its own last file.
Traces, recordings, saves and recovery files must match across peers.
Both systems replay every leg. The combined trace and final save must
match one uninterrupted local run. The test needs Docker Desktop's
`host.docker.internal` connection back to a loopback listener.
It removes the container and scratch files on exit.

Run `python3 -I tests/live_docker.py --roster` for 16 simultaneous
Arena clients. For an installed match with four clients and 12 bots,
run `python3 -I tests/live_docker.py --wide "$WD"`. It copies
`Levels.wd`, `Parameters.wd` and `Meshes.wd` to the temporary container.
Slots 0 and 15 start with the alternate vehicle on Mare Nectaris.
The host moves from slot 0 to 15 at tick 400 and to slot 2 at tick 800.
The comparison runs through tick 1,100.

On native x64 Windows, the same harness can pair the MSVC client with
a static Linux build on WSL 1. Use an existing WSL 1 distribution with
`mktemp`, `tee`, `chmod`, `cat` and `rm`. For example, in PowerShell
with a distribution named `Alpine` run

```powershell
rustup target add x86_64-unknown-linux-musl
$env:CARGO_TARGET_X86_64_UNKNOWN_LINUX_MUSL_LINKER = "rust-lld"
python -I tests/live_docker.py --wsl Alpine --repair
python -I tests/live_docker.py --wsl Alpine --auto-join
```

This uses shared loopback and separate filesystems. WSL 1 shares
the Windows kernel. The test covers live cross-build play on one
machine. Use Docker Desktop for the installed map checks below.
The Windows CI job imports a temporary Alpine filesystem for this
test and unregisters it afterwards.

To exercise an installed map, run
`python3 -I tests/live_docker.py --mare "$WD"` with the local Docker
socket. It copies only `Levels.wd` and `Parameters.wd` from the named
installation into temporary test directories on the desktop and in
the container. Four peers and a fifth, host-controlled side play Mare
Nectaris for 310 ticks. The guests search their own copies of the map
archive and the host changes twice. This check uses the base archives
without the update packs.

Run `python3 -I tests/live_docker.py --belt` for a four-player match
with no installed assets. The ED tower has three rounds at tick 2,120.
Host two spends the last one. Host three must keep the target alive
at one HP through tick 2,430.

Run `python3 -I tests/live_docker.py --linked` to pass four linked
launchers between three hosts. At tick 1,180 each gun has two rockets
left. At 1,195 all eight rockets are in flight. The third host resolves
the impact and verifies the survivor has one HP at tick 1,220.

Run `python3 -I tests/live_docker.py --guard` for a four-player test
on a generated arena. Switch guard on, off and back on through two host
changes. The test compares target HP, guard positions and saves to a
separate run of the same orders.

To check a fortified map with all four players, run
`python3 -I tests/live_docker.py --towers "$WD"`. The peers load their
own 700 placements on Aegean Sea, including all three power networks.
The opening credits pay for two LC hovercraft. Change hosts at ticks
390 and 690 and check all three factions' products at tick 1,210.
The test checks all four incomes against their orders and remaining
balances. LC delivers 2,040 ore, launches seven hovercraft and pays
for another.
The test uses the same two local archives as Mare Nectaris.

Run `python3 -I tests/live_docker.py --courier "$WD"` to verify ED
and LC launches at tick 300 and UCS at tick 320 after a power cut.
The four peers change hosts four times. UCS lands beside its supply
center using `supply 703 691` and hands off at 25 of 40 loading ticks.
The last host checks the full 500 rounds at tick 435.

Run `python3 -I tests/live_docker.py --solar "$WD"` to use the three
local update archives too. This match starts at tick 7,300 after dark.
The test checks the final battery charge against the power drawn by
all 80 guns, four LC factories and two supply centers through two host
changes.

For an installed builder match, run
`python3 -I tests/live_docker.py --factory "$WD"`. It also copies
`Meshes.wd` for building footprints. Three simultaneous guests verify their local saves
and take the open seats. The four peers start with both designs in play. The first host switches the line, buys a tank and places a tower
in the same turn. The test checks both purchases against independent
orders, changes hosts twice and checks the completed tower at tick 3,415.

### Window and graphics checks

On Linux, run `cargo build --locked --features graphics` and
`bash tests/window.sh` to check the window shortcut during a live
match. It starts its own virtual display and needs Xvfb, xauth and
xdotool. Install the X11 keyboard runtime as well (on Ubuntu,
`libxkbcommon-x11-0`). The host listens only on the loopback interface.

The offscreen checks need a GPU or software Vulkan. Linux CI uses Mesa
Lavapipe with generated test textures. It also renders a Basin match
with two construction sites, checks the scaffold and completed plant
against the fogged enemy site, and compares the save with headless play.
The final three checks use the player's installation. For multiple archives use the platform path separator.
Set `MOON_PARAMETERS` to the WDFiles directory to include installed updates.
The example above loads the original rules alone. A single update archive
can lack meshes that deployments need. Omit `MOON_PARAMETERS` to test
only terrain and player starts.

The [Rust workflow](../.github/workflows/rust.yml) runs native builds and
compares every line of the trace as well as the binary recording and saves.
It checks a three-player battle, a delivery interrupted while the vehicle
holds cargo, a four-player base game, flight during reloading, fog,
disconnect recovery and synthetic
versions of the ED, LC and UCS missions. The Linux comparison job then
replays each platform's recordings from another platform's checkpoints.
The [three-host test](tests/crossplay.rs) also captures the TCP byte
streams in both directions on each native build. During comparison
each slot uses the bytes from its assigned platform. Every message
must match the live sender before forwarding, regardless of TCP packet
boundaries. The test checks the final save and recording against offline
play. This runs on loopback. A live cross-OS match is a separate check.

The native jobs also play the three-player release recording through
the graphical client. Each runner uses a different initial perspective
and viewport, switches the HUD and model modes and builds a draw list
for every tick without opening a window. `presented.txt` records the
tick and world checksum behind each frame. Compare it to the first two
columns of `ticks.txt`. The replay separately checks accepted orders.
The Linux window test checks pixel changes within one renderer.

Use `MOON_INTERCHANGE` to select an artifact directory containing
all three CI downloads. For a two-platform check set only
`MOON_INTERCHANGE_MAC_LINUX` or `MOON_INTERCHANGE_LINUX_WINDOWS`.
Keep the original directory names. Use a matching build for the
recording format and rules. For example, run

```sh
MOON_INTERCHANGE_LINUX_WINDOWS=../artifacts cargo test --locked --lib --test crossplay --test ore_fog --test recovery_cli --test host_bots interchange -- --include-ignored
```

The full CI run requires all three platforms. If one build is missing,
the comparison job can still exercise a Linux and Windows or Linux and
Mac pair. Passing a pair check leaves the three-platform check incomplete
and the job fails. Duplicate directories also fail the check.

Three peers reconnect over loopback with recovery files from all three
builds, testing a host swap with a one-turn discrepancy. Two peers also
load a save made during takeoff and switch hosts twice while comparing
their traces with uninterrupted play.

The recovery handshake check mixes offers, acknowledgements and ready
messages from different native builds. A separate four-slot match
transfers hosting to a player one turn ahead. The replacement host
repeats that turn with two bots. The test checks for missing or
duplicate orders and compares the recording and final save.

[Three ED6 peers](src/interchange/dam.rs) switch hosts during pickup,
delivery and the first payment. The next host has missed one turn.
Each peer checks every tick against an uninterrupted recording.
To run on three machines, generate each native set as in CI. Forward
three consecutive loopback TCP ports so each peer listens on its
own port and connects to the two others through the forwarded ports.
Set `MOON_DAM_PORT` to the first port, `MOON_TEST_OUTPUT` to the
local artifact directory and `MOON_DAM_SLOT` to 0, 1 or 2. Leave
all interchange root variables unset. Start the slots in order
with `cargo test --locked --lib interchange_dam_handoff -- --ignored --nocapture`.

Columns are tick, dynamic world checksum and committed order checksum.
The latter includes terrain identity, rules, sequence counters and the exact
turn bytes. Checksums use FNV-1a over explicit little-endian encodings.
Rendering, host timing and arrival order never feed back into the world.

When a rule changes intentionally, review the simulation version in
`src/session.rs` and extend the regression tests. Verify live cross-play
separately from the offline comparison.
