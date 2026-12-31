# ED unit remaster style guide

Keep the unit recognisable at the normal game camera. At close range, the
player should be able to tell how its parts fit and what the worn patches
on the original were depicting. An upgrade should still look like a member
of its own family.

## Before modelling

1. Render the installed hull, attachments and an assembled example. Study
   the side, front, rear, top and both obliques at matching scale. Turn it
   over in 3D and check the opposite side for asymmetric parts. For moving
   equipment, check both ends of the animation and the travel between them.
2. Read the original texture sheet alongside the renders. Locate the glass,
   seams, armour, shadows, team patches, bare metal, exhausts and working
   parts on the model. Small bands of light and dark may describe pipes,
   layered plates or the edge of an opening. Follow them around corners.
3. List the landmarks that distinguish this unit and its upgrades. Check
   widths, overhangs, negative space, offset cabins, attachment points and
   the relative heights of the roof and running gear. Compare the outline
   before spending time on paint. A high overlap can still hide missing
   hatches, an incorrect cockpit or a blocked gun.
4. Build new geometry around those landmarks. Aim for roughly four times
   the source vertex count. Spend it on softened corners, stepped plates,
   recessed wells, joints and readable profiles. Preserve the original
   wedges, tapers and odd asymmetries. Leave open space where the original
   had it. Check face winding and end caps from both sides.

## Paint and wear

- Match the distribution of light, dark and colour across the unit. Keep
  the broad shapes visible when zoomed out. Use a distinct sheet for each
  visually different family. Reuse hardware when its construction matches.
  The installed sheet names are useful clues about which units belong together.
- Start with a 256 × 256 sheet for these ED vehicles. A 4 × 4 layout gives
  64 × 64 per tile. Allocate UV space according to the size of the surface
  and its role. Carry long markings across faces and check their orientation.
  Avoid stretching a square motif down the entire flank or stamping the
  same defect on every panel.
- Keep the worn, high-contrast look. Use chipped leading edges, dark seams,
  dull metal, rubbed contact areas and grime around actual mechanisms.
  Avoid pastel highlights, plastic gloss, uniform speckling and fresh paint.
  At game scale, subtle mottling should blend into the base colour. A bold
  camouflage pattern needs evidence on the rendered original.
- Preserve the original location and visible area of team colour, especially
  from above. Use the team material. Keep windows, moving equipment and
  separate attachments clear. Some units have no stripe.
- A ribbed plate can be solid armour. Check the reference before adding
  intakes, vents, lamps, warning stripes or roof hatches. Give access covers
  the right count, size and proportions. Keep them clear of moving mounts.
- Keep damage UVs aligned with intact paint. Add localised soot and exposed
  metal near impacts. Give wrecks a little more scorching around breaks
  while retaining their original colours and recognisable parts.

## Family checks

| Family | Look for |
| --- | --- |
| Tracked hulls | Recess wheels behind the outer track edge. Follow the upper and lower runs with continuous tread shoes. Keep wheel faces off the belt. Check link spacing on bends and underneath. A bare socket should sit low and blend into the deck. |
| Weapons | Count barrels, keep the original base profile, close axle ends and preserve recoil and muzzle locations. Keep turret roofs clear of invented air intakes. Check the full assembly at rest and in motion. |
| Transports | Cut real wheel wells. The six-wheeler has two rear doors across the fold in the ramp. The amphibious carrier has tapered returns and exposed metal panels. Keep the forward hatch clear of the weapon. |
| Helicopters | Match canopy length, engine height, wing position, tail markings, runner length and blade count. Keep the scout’s dark aft details and the cargo craft’s wide nose. Use the transparent rotor material and check the swept disc against the fin. Leave weapon pods to the appropriate attachment. |
| Ships | Check the stern bulk, aft radar, short bridge and stepped deck from behind. Separate steel plate seams, small ports, weathering and the painted waterline. Avoid repeated floorboard patterns. Preserve each submarine’s specific silhouette. |
| Salvage and special vehicles | Keep the recovered machines’ brown oxide, dirty pale plates and inset running gear. Check asymmetrical antennae and sensor blocks, the stealth projector, digging arms and stowed shovels against the original. |

## Review anchors

An approval applies to one mesh, one revision and one paint choice. In
particular, an approved carrier says nothing about the gun shown on it.
Keep skipped models, comments without a verdict and requests for changes
in the work queue. Preserve the reviewed copies and compare mesh and
texture bytes before and after editing shared parts. Use the previous
round's pins to check the exact location and camera angle again.

Round one approvals include the light tanks (EDUST1–3), decoys (EDUFAKE1–3)
and EDSSC2/3. Round two approved EDUMT3, EDUMW3, EDWCA2 and EDWHC2.
The six-wheeler still has a rear-door count note. Treat those approvals as
specific to the reviewed versions. The scout cockpit and cruiser proportions
improved in round two, with paint still open. The heavy tank socket still
looked too prominent.

The first family paint review approved EDUHT3, EDUHW2 and EDWHC2. The
heavy twin gun is at the cleanest acceptable end of the range. For EDUMT3,
EDUMW3 and EDWCA2, keep the wear of the approved shared paint as the
reference. The trial lost too much grime and variation on large surfaces.

### Ground armour

Use the approved EDUMT1 and EDUMT2 with `EDWORN` for worn khaki armour.
The medium tanks needed larger chips and visible wear at game scale.
Keep `EDHEAVY` on EDUHT1–3. EDWCA1 and EDWHC1 use shared `EDTRACK`
paint, while EDWHC2 uses `EDTWIN`. Compare the single guns with their
own review copies before borrowing the cleaner finish of the twin gun.

- Inspect turret mounts with the weapon removed and from a low angle.
  Carry the deck texture through the mounting area. Spread the rise into
  the deck and leave only a thin circular lip at the original pivot.
  A straight-sided ring still looks like a separate block in side light.
- EDUMT1 has one front vision slit and EDUMT2 has two. Compare the visible
  glass with the shared sheet. A texture with its own painted frame can
  shrink the glazing even if the window geometry stays the same. Check the
  inboard barrel of EDWCA2 alongside the raised cab of EDUMT2.
- EDWCA1 has a narrow nose with unequal cheek angles. On EDWHC1 the
  barrel sits in the middle of the sloping front armour. Keep the gun
  axis and muzzle location fixed when adjusting the opening.
- EDUMW1 and EDUMW2 were approved with shared paint. Compare their four
  and six wheels, respectively. The first has a broad team patch and the
  second has a narrow band. Keep the side intake short. Each rear door
  crosses the fold in the ramp, with its hinges outside and handle near
  the centre. Check both doors head-on to catch repeated handles.

### Construction and support vehicles

- **EDUBU1** has a prominent trapezoidal roof marking, a narrow side
  stripe, one high front viewport and a port on each side. Compare the
  side panels with the light olive hull under the same lighting. Keep the
  centre of the shovel open. The two side straps turn with the blades
  while the outer booms lift independently. Scrub all 121 frames. Check
  stowage at 0, lift at 20, the low position at 60, rotation at 65 and 85,
  then slide travel at 105 and 120. The original starts another action at
  101. Check clearance between the trailing blade and wedge at 104–106.
- **EDUBT1 and EDUBT2** need narrow framed vision slots, separate
  shoulders, a stepped service deck around the weapon seat and paired rear
  exhausts. Check the body from directly behind. On **EDUHW1** keep the
  angled track returns and move the hatch clear of the first weapon.
- **EDUMI1 and EDUMI2** have a metallic nose below the team panel.
  Inspect each cutting tooth from the rear. Join the small end of one
  taper to the wide end of the next around the full circumference.
- On the salvage hulls, use EDUMM31 as a wear reference. Preserve
  EDUMM11's dark nose and orange rust at the back, EDUMM21's broad
  front with two viewports and EDUMM41's wide central wedge. The side
  runners end in armour. Check that no added tubes read as weapons.

### Ships and guns

- Check EDUBS1's anchor against the rake of the bow, just below the deck.
  Retain the aft radar and the raised structure beside the rear battery.
  On both submarines the two supports spread apart towards the top.
  Check their V shape end-on, the flattened stern in profile and the
  rounded shoulders from above. The two versions have different fins.
- Check lasers on their carriers and separately. Match each optical
  tip to its muzzle slot. The third heavy laser has four emitters.
  Inspect both outside faces of a chaingun axle. Check the four flak
  barrels on the anti-air mount and keep the roof armour solid.

### Recurring review issues

Check the other mounts and upgrades when a pin identifies a shared
problem. Look at the mobile and fixed versions, aircraft fittings and
wrecks. Keep explicitly approved versions unchanged. A second pass on a
related gun still needs its own verdict.

- **Ion guns** need a recessed bore with a lip, an inner wall and a
  back surface. Sight down the axis, then turn the gun until the near
  edge hides the far wall. Keep the heavy gun's two banks angled away
  from its spine. Match the blue side cells and the blue rear of the
  light gun to the original. Check the broken emitters the same way.
  On the heavy variants, look for pale ribbed castings above darker
  side panels. Preserve the paired roof contacts, cyan cells and tiny
  aft indicators. Keep wear around the ribs and fasteners. The upper
  surfaces should stand out against the deck at game scale. Check the
  mobile gun on its carrier for an extra socket or a gap. NEXEDWHI
  has one bent shaft even when the intact upgrade carries two.
- **Lasers** need a top view as well as a side view. The single mobile
  heavy laser has a broad asymmetric flare on the barrel side. The
  larger models carry a transverse saddle between a tapered rear and
  a narrow nose. The light guns have a trapezoidal front with cheeks
  that slope in two directions. Preserve these planes under the trim.
- **Rocket pods** need visible exhaust openings behind the launch tubes.
  Count both ends, including the second row. Check the joint from below
  and put the carrier's hinge on the elevation axis. Keep a clear gap
  between adjacent pods and continuous contact through the coupling.
  The free-standing missiles have three swept fins each.
- **Turrets** retain their sloping crowns and rear projections. Inspect
  the recoil node in the assembled frame before moving a barrel. For
  example, the EDCCA1 node translation offsets its local barrel position.
- **Support equipment** needs a motion check. On EDSUT the stems slide
  inside the posts and broad pads wrap around the load. Inspect the
  clamp at frame 20 and through the return stroke. On EDSCA check that
  the inner rails still overlap their sleeves at full extension. EDCRA3
  has a striped hub, a faceted mast and a denser grid than its predecessors.
- **Special hulls** need their own checks. Follow EDUMI1's single drill
  through its 101 frames to check centring. Keep both miners' sights
  high on the metal shield. EDUSPY has one forward probe. EDUSTEALTH
  uses the UCS shadow tower rim on the sloping front armour. Check its
  side returns from underneath. On EDUSS1–3 check the red paint above
  the waterline, the small bridge ports and the stepped stern.

### Aircraft paint

The second family paint review liked the helicopter shapes. Keep the
diagonal tail bands on EDUA11 and the glass wrapping around the front of
EDUUT. Both still looked too clean. Aim for a few chips along painted
edges, faint scuffs and darker grime under hardware. Check at 256 × 256
and keep the glazing clear.

Round three favoured family paint 2 on both helicopters. Fine scratches
alone disappeared at game scale. Use uneven patches of rubbed paint and
grime across the larger panels. EDUA12 adds a short flared housing below
the scout engines, inside the skid width. Keep the weapon mounts empty.
Both scouts were approved with the rougher paint. On the approved EDUUT,
paint covers the upper third of the sloping nose below the roof hatch.
Glass wraps around both sides below this band. Check the top edge from a
front oblique angle with the rotor turning.

### Aircraft details

All 11 ED aircraft were approved with family paint. Compare later
revisions against those versions, including the damage sheets. In a
silhouette overlay, check the rotor angle before interpreting a low
overhead score. EDUOBS has four blades with a different starting angle.

- **EDUA21 and EDUA22** share the scouts’ weathering. Separate the two
  glass bays with a painted pillar. Keep three angled landing struts.
  The 22’s wings start high inside the fuselage, sweep forward and drop
  to the team-coloured tips.
- **EDUA31 and EDUA32** have a raised central housing between the two
  outward-leaning pylons. Check it from above the nose. Show the two
  short horizontal slots on the side panel behind the pylon. The heavy
  variant has a trapezoidal chin in plan. Its legs attach inboard under
  the side cases and splay out towards the ground.
- **EDUA41 and EDUA42** carry the windshield on the lowest front
  trapezoid above the chin. Leave the whole slope below the roof hatch
  painted. The upper wing surfaces carry separate pipe banks, pale ribs
  and outer covers. Check the difference between the low shoulders of
  the 41 and the raised cases of the 42.
- **EDUAS** has projecting intake housings on either side of the nose.
  Check the recessed openings from a front oblique angle. Its lift has
  two telescoping sections. Check travel across all 61 frames,
  particularly the overlap at full extension. **EDUOBS**
  has a shallow wedge body and triangular team-colour stabilisers.
  Keep the underside clear.

Round three approved EDUMM31 with family paint 2. Inspect both runners in profile
and from below. At all four corners, the side armour should follow the
sloping return and meet the belt at the tip. Check the team stripe edge-on
from the rear for any gap between the marking and the plate.

The third family paint review approved EDUBS2 with the sloped roof.
Use this cruiser as a reference for a continuous weathered flank and
clusters of ports and fittings on the deckhouse. The roof rises about 5° from the
aft mast to the bridge. Check that incline in profile and from just above
the side, including where the fittings meet the wall.

Compare the original, the last reviewed version and the candidate under
the same light. Check the game camera first, then close-ups, mounted weapons,
damage and motion. Pin a problem on the relevant surface and include the
view or frame. Keep experimental paint separate from approved versions.
See [local unit pack commands](README.md#local-unit-pack) for the tools.
