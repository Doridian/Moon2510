# United Civilized States unit remaster guide

## First study

The installed Lost Souls parameter records reference 40 hulls, 59 weapons,
14 equipment meshes and 14 wrecks for UCS, including shared assets and
the capture flag. The local survey shows six views of all 127. Match each
mesh to its owners with `tools/unit_models.py` before reading the display
name. Several roles have the same name and different geometry.

The first study covers six hulls, eight guns and a Tiger wreck. A uses
broad, weathered plates. B has deeper seams, brighter bare edges, darker
corners and more stamped recesses. They share geometry, UVs, sockets,
animation and team markings. Record each choice against its mesh and
version. Keep omitted items open.

## First review

| Decision | Meshes |
| --- | --- |
| A · Broad panels | Spider `UCSUML1` |
| B · Deeper seams | Tiger `UCSUSL1`, Panther `UCSUHL1`, Tiger wreck `NEXUCSUSL1` |
| B · Deeper seams | Chainguns `UCSWTCH1` and `UCSWACH1`, double 120 mm `UCSWBHC1`, heavy plasma `UCSWBHP1` |
| B · Approved after revision | Grizzly, Gargoyle, Minelayer, light plasma, grenade launcher and both rocket launchers |

All seven revisions were approved. For the expansion, start Spider II
and III with A and the remaining families with B. Each new model
still needs an individual verdict.
Use the pinned views for shape and colour, then check from above and
below. A single oblique view concealed the gap at Gargoyle's nose.

## What to keep at game distance

Start with the exposed mechanism. A UCS walker often has a small flat
deck and a large, off-centre weapon. Leave daylight around the knee,
beneath the deck and between paired tubes. The body and the weapon
should each read clearly when assembled. Look at the stance in the
first frame and mid-stride before increasing joint thickness.

The common materials are warm grey cast metal, tarnished brass, brown
armour, pale steel cuffs and nearly black vents. Keep large planes quiet
enough for the small repeated details to read. A few bright worn edges,
oily seams and dents break up the surface. Preserve the strong difference
between the dark aircraft, the light Tiger and the ochre utility vehicles.

These RGB anchors average the lower, middle and upper brightness bands
of the installed intact sheets, excluding transparent, nearly black and
highly saturated texels. The figures describe paint before lighting.
Match coverage using the rendered views, since several sheets contain
unused regions or supply many different parts.

| Installed family | Shadow | Midtone | Light | Main feature |
| --- | --- | --- | --- | --- |
| Tiger | `#312D28` | `#776D60` | `#AAA8A5` | Light brushed deck, dark front sensors and thin silver legs |
| Panther and Jaguar | `#554B3E` | `#71685B` | `#999286` | Taupe slabs, circular seats, heavy lower legs |
| Spider and Grizzly | `#422E1E` | `#71634B` | `#8E8982` | Brass structure, bright borders, deep gaps |
| Minelayer and harvesters | `#37322D` | `#7D6E5D` | `#A99B8C` | Sand-coloured service panels and dark running gear |
| Gargoyle, Bat and Dragon | `#342C21` | `#5C5040` | `#83725C` | Coffee-brown folded skins and long insets |
| Hydra and Shark | `#3C2F25` | `#645745` | `#7E6D57` | Muted bronze decks above the team-colour waterline |
| Orca | `#5D5647` | `#726957` | `#8D826D` | Continuous tiled casing around a low, rounded bow |
| Heavy plasma | `#3E362E` | `#706553` | `#A69E91` | Brass receiver, steel cones and dark spindle |
| Walker wrecks | `#534A3C` | `#695F4A` | `#817A63` | Grey brown plates with scorched fractures |

Red in the reference renderer generally marks player colour. Check the
node material each time. Tiger, Panther and Jaguar have no team swatch on
the bare walker. Spider has two short deck strips, Grizzly has outer
shoulder panels and Gargoyle has two swept tail planes. Keep the engine
light on its own sheet. The blue shield, exhaust and sensor colours
stay fixed when the player changes.

## Shape and motion checks

* **Tiger and Panther.** Each has two three-part legs. Their node orders
  are opposite. Keep the knee behind the hip and the ankle forward.
  Tiger has narrow triangular toes. Panther has broad, unevenly flared
  feet. Preserve the original below-ground travel. Check the first
  64 frames and the turn around frame 112.
* **Spider.** The six needles move in two groups of three. Keep the two
  triangular plates distinct, with the gun on the central deck. Inspect
  it edge-on and pay particular attention to the shorter rear joint.
* **Grizzly.** Count three feet from below. Two swept outer runners share
  one node. Leave a clear channel for the diamond-shaped centre foot to
  travel the other way. Compare frames 16 and 40 from the side, then
  look through the gap from the front. The paired launcher view checks
  clearance on both sockets.
* **Minelayer.** Use the ED Minelayer as a reference for the stepped
  cutter and individual mudguards. At frame 20 the spindle's local +X
  points down. By frame 40 its tip should enter the ground. Keep the
  guide on the fixed arm and the front vane on its own pivot. Separate
  the belt from the wheels and retain the sloping team skirts.
* **Aircraft.** Keep the Gargoyle's slender nose, blade-like outer wings,
  dark centre and raked twin fins. Check the chaingun underneath and the
  exhaust from astern. Use continuous sections through the cheek and
  keel. The intentional slot lies outboard between cheek and wingtip.
  The Bat has a broad wedge and the Dragon adds a
  protruding forward module. Keep the family differences visible.
* **Weapons.** Preserve the side on which the breech sits. Check the
  20 mm gun alongside its magazine. On plasma cannons, leave space
  between the two flared cones. The light plasma housing tapers from
  a triangular crown into a single point between the two prongs.
  The grenade launcher has a trapezoidal bronze deck sloping down
  towards the front and two inclined open tubes. Keep the whole team
  stripe visible. The double 120 mm uses one recoil node for both barrels.
* **Rockets.** Look head-on into the cells and inspect the rear vents.
  On `UCSWDSR1`, the radiator slopes away from the pod and narrows at
  the front. On `UCSWTSR3`, put team colour on the two bevels flanking
  the steel strip. End the nose with a broad flat grille.
* **Support and debris.** Check the reach of repair arms, the hook and the
  grabber before enclosing them in armour. Preserve the shield material.
  Wrecks should show which chassis broke, which leg folded and where heat
  darkened torn edges. Remove team markings from the fallen Tiger.

## Expansion review

The first pass approved 17 models and requested changes on 23. Preserve
the approved meshes. The 29 pins are in the local expansion review.

* Reserve grilles for an identifiable intake or exhaust. Leave broad
  slopes on the Jaguar, Panther and heavy plasma guns armoured. The
  Minelayer has a dark viewing slit beneath a steel brow. Tiger's red
  and green indicators face out from the two sides.
* On Grizzly II and III the black triangle marks clearance for the moving
  foot. Leave a passage under the cabin and check frames 16, 40 and 118
  from the front. A painted triangle hides the middle foot as it moves.
* Follow the long dark panel and short nose panel on the Gargoyle
  with a pale outline and connecting line. Leave its wing roots plain.
  Centre the Bat and Dragon exhaust lights in the mouths of the nozzles
  and embed the roots of Bat II's swept fins into the hull.
* Extend the Shark bridge to the stern through a sloping shoulder.
  Bridge each 105 mm breech with a fixed cover above the recoil travel.
  Seal the inner column of the single aircraft rocket pods. The approved
  twin racks have four open cells per pod.

## Fleet and small mounts

The second pass approved 17 of the 23 revisions. Grizzly II was approved
but the Grizzly III note also mentioned its runners. Keep the approved
version available alongside the alternative until the choice is settled.

* Build each Grizzly runner flank from three plates. A hidden grille can
  show through the changing slope. Keep the pale steel on Grizzly III.
* Run the Shark bridge cheeks down to the outer edge of the deck.
  The side stripe forms their lower boundary. Check from aft at 40°.
* Taper each 105 mm cover from a broad, high inboard edge to a shorter,
  lower outboard edge. Keep the fixed cover clear of the moving breech.
  The stacked heavy plasma axle ends inside the centre housing.
* Hydra carries one, two or three mounts. Keep the radar on its separate
  rotating node and move the tower aft on III. The fleet draft uses the
  player colour for the lower hull as well as the short aft deck ramp.
* Orca's hull hangs below the origin. Preserve the gap between the two
  raised fins and the lower tail planes unique to II. The small heavy
  launchers use triangular banks of three tubes with independent supports.

## Expansion checks

* Preserve Tiger and Spider proportions through all three levels.
  Differentiate upgrades with small bands on the lower legs. Jaguar II
  reverses the hip order. Check the shorter forward deck and high rear
  mount together through a full stride.
* Grizzly II and III have shorter cabins and broad sloping runners.
  Keep the rectangular middle foot inside the channel. On Minelayer II
  the vane comes before the twin cutters in the rig.
* Follow the Bat's red darts from the spine to the nose. Carry those
  markings behind the Dragon's wider forward module. Check both exhausts
  from the rear and the weapon bracket from underneath. On Shark the
  player stripe follows the waterline and the bridge roof.
* Count the open bores and rocket cells head-on. Check the offset
  upper and lower emitters of the last heavy plasma upgrade from the
  side. Both Grizzly III pods move together on one recoil node.

## Working files

`tools/unit_ucs.py` contains the study shapes and shared parts.
`tools/unit_ucs_expansion.py` lists the 40 new designs and 22 assemblies.
`tools/unit_ucs_fleet.py` adds 14 designs and 14 mounted comparisons.
The study sheets in `art/unit-materials/` use a 4 × 4 layout at 256 × 256.
The armour families are USLATE, UBISON, UAERO, UDUNE and UBORE.
UEMBER is the scorched wreck. The B suffix selects the second finish.
Compare intact and damaged surfaces at the same scale. Inspect the
assembled views before selecting a finish for a family.
