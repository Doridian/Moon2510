# Lunar Corporation unit remaster guide

Start with the job of the unit. A bare chassis carries equipment, a detector
sits on a separate mount, and a recoil node carries only the parts that move.
Use the installed English names and the loaded parameter records together.
The letters in an ID can mislead. LCWSL1 is an Electro-Cannon.

This guide uses the installed Lost Souls models and the LC review rounds.
A review decision applies only to that mesh and version.

## First review

| Approved finish | Meshes |
| --- | --- |
| A · Broad panels | Moon m2 and m3, Phobos, Rocket Launcher |
| B · Deeper seams | Lunar m1, Moon m1, Regenerator m2, Moon wreck, revised Chaingun and Electro-Cannon |

The initial eight choices split evenly. Both weapon revisions received
approval with finish B. Keep the choice per unit, even
within a family. Compare the two Moon finishes with a weapon mounted.
For the Chaingun, round the barrel and give the four transverse ribs real
height. Keep the triangular flare at the muzzle. For the Electro-Cannon,
use a shallow bevel around the cyan faces. The approved geometry for both
weapons lives in `tools/unit_lc.py`.

## Full roster feedback

The first 25 approvals in the larger batch all chose B. Use it as the
starting point for revisions. Leave designs without a verdict open.
The most frequent corrections concerned shape, placement and missing
mechanical parts. Compare those before changing the level of surface wear.

* The light sonic emitter has a narrow rear pair and broad outer paddles.
  On the fixed heavy gun and Thunderer m2, build each three-way emitter
  in its own tilted plane. Space equal tapered paddles 120° apart around
  a triangular centre. Wrap broad yellow edges around both faces. Check
  the outline along the emitter axis and from underneath. Keep the long
  support rails separate. On the heavy electro guns, carry some yellow
  onto the forward faces of both pairs of prongs.
  The upgraded fixed sonic gun has a third three-way emitter on the roof.
  Keep the paired long strips on the base version.
* Inspect the centre of each muzzle straight on, then obliquely. Carry
  the dark recess behind the lip. Give rocket pods their aft thrust
  ports. The first heavy aircraft launcher has closed inboard doors.
* Locate fixed lights by tracing the original UVs to the hull. On Fat
  Girl the top lamps sit near the outer edges and the side lamps sit
  farther aft. Check that the sloped armour clears the entire orange
  lens. The endplate bases yaw outwards. The c4 has no centre seat.
  Keep the raised cooling grille between the rear fins. On Fang the red
  lights sit low near the inner rear wing roots. Keep its centre dark
  and carry the wing wall down to the underside.
* Preserve the open space around hydraulic rods and moving couplings.
  Check both scrapers on the Gouger, the gap in the Grabber cradle and
  the two pin joints on each solid triangular solar hinge. Inspect the Shield
  Recharger from below. Each skirt folds inward and flares sideways.
* Trace the Thunderer from above to check the neck width and the
  coverage at the wing roots. Inspect the exhausts from directly aft.
  On Mercury, keep the undercut between the engines and forward fins.
  On Meteor, check the underside of the long wing for panel detail.
  On the Transporter, use a single ribbed wing panel. Check that the
  round Thunderer cap clears the high edge of the sloping roof.
* Scrub the SDI tower with the ground visible. The two outer beams appear
  at frame 21 and the middle one at 71. Check both ends of each beam
  against its sockets. The original rig stows the sheets below ground.
* In the 3D viewer, press **H** to hide the ground under a weapon.
  Check `LCWAS2` beneath Thunderer m2. The alien craft's weapon entry
  `LCWUFO` uses `LCWUFO1`, a single triangle in the installed model
  sharing the hull texture. Judge it mounted on `LCUUFO`.

## Sonic family review

All nine follow-up sonic designs received approval with the LCCHS2
finish. Keep that material across the family. The three Fat Girl hulls
remain open. The latest pins call for shortening the lower rear pods,
raising their bottoms to clear the forward pods and restoring the
orange light at the centre of the nose.

## How to read an LC unit

At normal game distance, look for an open outline, a dark structural core,
a few large pale insets and a small amount of team colour. The shape of the
empty space often tells you which chassis you are looking at. Look straight
down before adding fittings. At the side, check the thin, descending edges
and how much clear air remains under the centre. Give the original
single-sided fins a narrow return so they stay visible from below.

Keep the strongest contrast for the parts that identify the unit. The
Moon has pale plates on paired blades, the Lunar has two long bright rails
and Phobos has three swept limbs. Preserve asymmetry, including the actual
mount position. Check a gun on its carrier before adding height to the deck.

## Colour and finish

These approximate RGB anchors come from grouping similar colours in each
installed 64 × 64 intact sheet before lighting. They describe the materials.
Unused black texels make atlas area a poor guide to coverage. Judge area
and contrast on the model under the same light as the reference.

| Family | Shadow | Body | Highlight | How to use it |
| --- | --- | --- | --- | --- |
| Lunar m1 | `#40483E` | `#70716A` | `#EDEBE9` | Cool silver rails with dark separators. Follow the bend into the stern. |
| Moon m1–2 | `#414338` | `#6D6E5E` | `#E3E0D0` | Warm ivory inset into olive graphite. Keep three diagonal copper details per shoulder. |
| Moon m3 | `#343C30` | `#717765` | `#DEE2CE` | Cooler green, longer rear, three orange bars down the centre and pale shoulder vanes. |
| Phobos and Regenerator | `#323826` | `#5C6349` | `#8F966F` | Muted yellow green. Leave dark gaps around the six equipment bays. |
| Light mobile weapons | `#484F3A` | `#6D745C` | `#BBC0A8` | Olive housings, pale bevels, dark recesses. Reserve cyan for the Electro-Cannon optics. |
| Moon wreck | `#453334` | `#725F5C` | `#978382` | Smoke-stained violet brown. Keep the pale plate pattern legible through soot. |

Use the team material only where the original uses it. Red in these
previews is a player selection. Fixed orange bars, blue optics and yellow
sonic vanes must keep their colour when the player changes. The fixed
LCC weapons often use cool steel in place of mobile olive. Compare both.
New Hope has blue steel and yellow panels. Fang has a similar silhouette
with dark green plates and small coloured lights. Check the alien craft
against its own dark, streaked surface.

Use long, directional highlights and a thin dark line beneath a raised
plate. Break a few edges with chips and rub the projecting corners.
Keep the middle of a large panel quiet enough to see its shape. Put grime
under overlaps and around moving hardware. Inspect the UV direction on
each mirrored wing. A repeated chip, a row of bolts on every edge or a
uniform brown wash obscures the broad pattern. Start with 256 × 256 per
sheet and spend the pixels on the areas visible from above.

## Roles and landmarks

| Model | Job and visual checks |
| --- | --- |
| LCULU1–3 · Lunar | Light mobile carrier. The tutorial scout carries a chaingun. The same chassis can take a Building Grabber. Keep the short sponson, long offset prow and angled rear bar distinct. Check which side the weapon occupies. |
| LCUMO1–3 · Moon | Modular combat hovercraft. Test the m1 with each tutorial armament. Leave the fork open. The m2 adds forward team fins. The m3 extends the stern and changes its cooling panels. Check the low roof under the gun. |
| LCUCR and LCUCU · Crater and Crusher | Larger weapon carriers. Check both attachment points on multi-weapon designs. Crater has a long central spear and outboard planes. Crusher has two thick separated arms and broad shoulder plates. Keep the two negative spaces distinct. |
| LCUOB1 · Phobos | Airborne observer shared by two parameter entries. Its three descending arms end in team-coloured tips. Keep the upper triangular pad clear for the detector. Check a mounted LCSOB1. |
| LCUME, LCUBO and LCUSF | Meteor, Thunderer and Super Fighter aircraft. Follow the swept Meteor spine, Thunderer's arched centre and the Super Fighter's broad wings. Keep weapon fittings on their own nodes. Inspect moving light sheets at both ends of travel. |
| LCUTD, LCUUT and LCUAS | Tunnel Gouger, Unit Transporter and Mercury. Check the cutting edge, lifting gear and moving equipment against the animation. A still at rest can hide disconnected supports. |
| LCWCH1 | 20 mm Chaingun. Keep the offset moving barrel, triangular flared muzzle and ribbed fixed housing distinct. Check all 16 frames with the breech inside its support. |
| LCWSR1 | Rocket Launcher. A single tapered pod swings from a side bearing. Keep the steel band at the pivot and a dark recessed firing aperture at the wide end. |
| LCWSL1 and LCWSS1 | Electro-Cannon and Sonic Cannon. The former has three cyan-faced prisms. The latter has thin yellow-edged vanes. Keep the gaps between emitters. Check heavy variants separately. |
| LCSREG2 | Regenerator m2 support equipment. Keep its hexagonal taper, dark belt and six recessed sides. The mesh extends below its attachment point. The Shield Recharger and Detector have their own separate shapes. |
| NEXLCUMO | Shared wreck for all three Moon upgrades. Retain the split bow and diagonal shoulder pattern. Buckle the blades differently, drop the team material and darken exposed breaks. |

## Checks for the full roster

* Fat Girl c2 has two forward seats. The c3 adds a centre seat at the
  stern and c4 uses the two tall endplates for its rear pair. Inspect them
  fully loaded. Small orange running lights stay fixed on the hull.
  Keep the pod ridges narrow over the flared skirts. From above, the
  low deck should be visible on both sides of the centre grille.
  At x = 188.7, the original surface rises from z = 229 at |y| = 112.6
  to 259 at 140 and 323 at 180, in thousandths of a tile. Check this
  cross section on each hull before adjusting the pod width.
* Keep the Meteor's short port wing clear of its opposite swept blade.
  The Thunderer carries paired heavy sonic assemblies below its arch.
  Their highest vane points back towards the plane. On the mobile Sonic
  Cannon the vanes radiate from a single housing.
* Inspect Mercury at mid travel with both sleeves extended. Cycle the
  Tunnel Gouger blade and the Building Grabber jaws through their full
  range. The transport hook has two sliding sections beneath its anchor.
* Preserve the game light sheets, insignia and team swatches on separate
  nodes. A weapon or tool may have a different local origin from its
  carrier. Check each node in motion before moving a socket.
* Check the red exhausts straight from behind and again from above the
  tail. Mercury and the transporter show three flashes each. Both
  Thunderers have one continuous slit. Leave the centre of each light
  clear of the housing, including after applying the node translation.
* Use the approved heavy sonic emplacement `LCCHS2` as the material
  reference for all ten sonic guns. Share both intact and damaged
  `LCCHIMEB` sheets across fixed, mobile and aircraft versions. Each
  paddle carries one nickel T and two dark grooves on both faces
  (tile 12), with a rolled gold lip (tile 14). Follow one continuous
  rib across each light gun hinge. Keep the steel hub and cyan housing
  panels visible. Check for supports breaking through the gold from
  above and below.
* Inspect the SDI array at frames 20, 21, 70 and 71 with the ground
  visible. The outer pair lights first. Centre both collars of each
  beam on its deployed axis and check the housing from below.
* The same ED wrecks `NEXEDW1` and `NEXEDW2` serve LC as well.
  Four additional wrecks join the approved Moon wreck. Check them against
  the disabled originals, especially the outline of the surviving arms
  and the darkened breaks.

## Review sequence

1. Resolve owners and wrecks with `tools/unit_models.py` and names with
   `tools/lan.py`. The installed LC roster references 31 hulls, 50 weapons,
   12 equipment meshes and 7 wrecks. These include shared assets. Check
   `config/replay/battle.ours.con` for assembled examples.
2. Render six views of the installed mesh, then compare original and
   candidate at equal scale. Check the mounting plane, muzzle, clearance,
   fin undersides and the screen area of coloured patches. Aim for about
   four times the original vertices. Spend them on thickness, bevels,
   sockets and working joints.
3. Compare the lit model with the original in miniature and close up.
   Inspect damage separately. The first study compares broad, worn plates
   with a second pass using deeper seams and more edge erosion. Both keep
   the same rig and geometry. Record the preferred treatment per mesh.
