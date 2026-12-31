# The redrawn pictures and models

`pictures/` has the interface's pictures in a higher resolution. The game shows
them in place of its own; `--own-pictures off` brings the original's back. A
player's own, in the directory `Pictures`, come before them. How they're
named and put in place: docs/PORT.md, "Pictures of the player's own".

They were redrawn from the original's by an image model (gpt-6.3-astra, by
OpenAI's codex) and finished by hand and by scripts. As they follow the game's own artwork, its
rights holder has rights in them: they aren't under this repository's licence, and
nobody here can give one for them (NOTICES.md). The game's own files are not in
the repository.

| Directory | Of |
| --- | --- |
| `Menu` | what the menus and all looks share; `bkgNN` are the pictures behind the menus, six images each |
| `UCS`, `ED`, `LC` | the looks of the three sides, flat and solid |

`Menu/GameTitle.png` is the game's name by itself: the first menu's background has it
painted in, where a very wide screen doesn't show it.

A picture that's changed is a new file in the history for good, so they
come in when they're finished, not in between.

## Checking a pack

    make pictures-check                     # pictures/ here
    python3 tools/pictures.py check DIR     # yours: a directory Pictures, or one pack in it

It takes seconds, a C++ compiler and zlib's headers. Each line is one fault: the file, what
it is, what's expected, and the kind in brackets. With any, the exit code is 1.

| Kind | What's looked at |
| --- | --- |
| `name` | the directory is one of the game's textures' (`Interface`, `Textures`, `Terrains`, `Banners`), at most one further down; the image's number has three digits; * the game has that texture and image |
| `unused` | another file is taken for the same image |
| `read` | the port's own reader reads it |
| `size` | the sides of an image are powers of two; * it has the original's shape, and is 1, 2, 4 or 8 times as large: only those halve down to the original's pixels |
| `pieces` | the pieces of one picture (a background's tiles, an animation's images, a control's states) have one size; * none is left to the game |
| `fringe` | no black or white is mixed into the edges |
| `clear`, `opaque` * | it's as clear, or as opaque, as the original is there |
| `colours` * | in textures with an image for each player's colour (`SideColor`): the same places have it, each image its own, and no other place does |

\* needs the game's files (`make import`). Without them the rest is checked, as in CI.

**How far an outline may be off.** Measured on the pictures here: smooth shapes in place of the original's
steps differ up to two of its pixels from the edge. So a place counts only if it's more than
half the opacity away from everything within two pixels in the original. Of an image, 0.27%
at most counts that way where only the edge was redrawn, and 1.8% or more where a place really is
another: the limit is 0.5%.

**Fringes.** A pixel between a clear and an opaque one should have the opaque one's colour. Saved by a
program that has multiplied by the opacity, or cut out of a black or white ground, it's mixed with that. An
edge may have a dark line of its own, so it's the mixture that counts, not the shade: at most half of an edge's pixels look mixed
in the pictures here, and mostly over seven tenths once black or white is mixed in on purpose.
The limit is six tenths. Colours under quite clear pixels don't matter: the port puts their
neighbours' there.

What's meant to be otherwise is in `intended.tsv`, by name, with the reason. A pack of
your own takes such a file by `--intended FILE`.

## The models

`models/` has buildings made anew, in the original's shape and with far more detail: `meshes/NAME.msh` by the name of the game's mesh, and
`Textures/NAME_NNN.png`, the images of their textures, mostly one for each state of damage. They were modelled and painted
by scripts and an image model after the game's own, whose rights holder has rights in them: what's said of the pictures above goes
for them, too. Parts that stayed as they were have the original's shape: `python3 tools/models.py check -v` says how many
of a mesh's corners lie where the original has one. The game's own files aren't here.

There are all of the UCS' buildings with their wrecks and building sites, of the LC the Headquarters, Main Base, Research Center, NEST, Defender, Guardian,
Solar Battery, Solar Cell and Solar Power Plant, and of the ED the Headquarters, Power Plant, Refinery and Vehicle Production Center. `SideColorB`, `LCLS`, `UCSLS` and `EDLS`
are the game's textures for the players' colours and the lamps, redrawn.

**To add one**, copy its files there. What the simulation reads of a mesh has to stay the original's, or the port doesn't take it (docs/PORT.md, "The port's own
models"): the header, the nodes in their order with their kinds and barrels, and how many keys each has. A texture that the game has is noted in `textures.tsv`. Then:

    python3 tools/models.py sums    # game.sha1: the game's own meshes of these names, which tools/guard.py refuses
    make models-check       # whole, used, sizes right; and compared with the game's, where it is

The pictures are kept in full size, up to 4096; the build makes those that ship, with no side over 1024. Each that's changed is a new file in the history for good, so they
come in when they're finished.

### Local unit pack

The [ED guide](ED-STYLE.md), [Lunar Corporation guide](LC-STYLE.md)
and [UCS guide](UCS-STYLE.md)
cover the faction palettes, unit roles, geometry and review checks.

For the UCS study, build two finishes for six hulls, eight weapons and
one wreck. Both commands accept `--root DIR` for the game directory.

    python3 -I tools/unit_pack.py --ucs --review
    python3 -I tools/review.py scratch/art/rebuild/ucs/review --port 2539

The A and B packs live in `scratch/art/rebuild/ucs/broad/models` and
`scratch/art/rebuild/ucs/models`. Use a mounted view to check the fit.

    python3 -I tools/unit_views.py --compare --pack scratch/art/rebuild/ucs/models UCSUML1+UCSWTSG1

The UCS expansion includes the 15 approved models in their selected
finishes and queues 19 new hulls and 21 weapons for individual review.
The two Jaguar examples use original secondary rocket launchers.

    python3 -I tools/unit_pack.py --ucs-expansion --review
    python3 -I tools/review.py scratch/art/rebuild/ucs-expansion/review --port 2543
    python3 -I tools/unit_views.py --compare --pack scratch/art/rebuild/ucs-expansion/models UCSU4L3+UCSWDSR3+UCSWDSR3

The fleet pack adds five ships and nine small weapons. It also includes
six revisions and an optional Grizzly II runner treatment. If the last
refit is present, the reviewer offers both versions of those seven models.

    python3 -I tools/unit_pack.py --ucs-fleet --review
    python3 -I tools/review.py scratch/art/rebuild/ucs-fleet/review --port 2547
    python3 -I tools/unit_views.py --compare --pack scratch/art/rebuild/ucs-fleet/models UCSUBS3+UCSWSMR2+UCSWSCH2+UCSWSSP1

For the full LC pack, run these commands from the checkout root
with the game installed under `orig-lostsouls/`. Both accept `--root DIR`
for another installation.

    python3 -I tools/unit_pack.py --lc-all --review
    python3 -I tools/review.py scratch/art/rebuild/lc-all/review --port 2525

The two packs in `scratch/art/rebuild/lc-all/` cover the 100 distinct
meshes referenced by LC. Both keep the ten chosen study finishes and the
two shared ED wrecks. The review queues the remaining 88 meshes with broad
panels in `broad/models` and deeper seams in `models`. The builders and
the mapping of mesh IDs to display names start in `tools/unit_lc_roster.py`.

The **Done** button saves the review and stops its local server. To resume,
reopen the same round's `Review.command` if available, or run
`tools/review.py` against that round's existing `review/` directory with
the same port and game root. A rendered gallery with relative image paths
also works offline by opening `gallery/index.html`. The 3D feedback links
require the server.

To inspect a mounted comparison, pass the pack and list the weapons in
mount order. The renderer uses the hull's first four attachment points.
Choose equipment that suits the unit. The renderer accepts combinations
independently of the game's loadout rules.

    python3 -I tools/unit_views.py --compare --pack scratch/art/rebuild/lc-all/models LCUCU3+LCWHS2+LCWSS2

The ten-model LC study has its own commands.

    python3 -I tools/unit_pack.py --lc --review
    python3 -I tools/review.py scratch/art/rebuild/lc/review --port 2521

The LC study keeps its models, review history and damage previews separate
from ED. In `scratch/art/rebuild/lc/`, `broad/models` holds version A and
`models` holds version B. Both use the same geometry from `tools/unit_lc.py`.
The second paint set adds a B to the sheet name, e.g. `LCMOONB_000.png`.
The review lets you select a finish and place a pin on each mesh.

Start each family with pictures of the installed models. Look for the parts
that carry the silhouette, the changes between upgrades, the areas with
team colour and the points where the model moves. Build new geometry and
lay out new UVs. Aim for roughly four times the vertices. Choose texture
resolution by how the unit reads in play. Keep the original values and
colour balance.
Paint worn edges, scuffs, dirt and dark recesses. Compare both close up
and at game scale.

The draft covers all 144 distinct meshes used by ED in the stock unit
parameters. These comprise 48 hulls (including the flag `NEACTFED`),
67 weapons, 14 pieces of equipment and 15 wrecks. Count shared meshes
once. Compare assembled units as well as the parts in isolation, especially
where a barrel recoils, a radar turns or a crane folds against the hull.

The paint in `art/unit-materials` includes generated ED sheets and
procedurally painted ion and LC materials. The pack uses 256 × 256 sheets, with 64 × 64
pixels per tile. The builder reduces the larger tracked vehicle and
wreck sheets with the game's mipmap filter. `EDTRACK`, `EDAIR`, `EDNAVY`,
`EDRUST`, `EDFIELD` and `EDARMS` each have intact (`_000`) and damaged (`_001`)
paint. Wrecks use `EDSCRAP`, with extra scorch marks around hits and
hatches. Team colours, the mining beam and the `EDURotor` blade sheet
come from the game. The build doubles the installed 32 × 32 ED insignia
on each axis. The LC flag uses the 512 × 512 interface artwork in
`art/pictures/LC/Interface/logolc_000.png` baked onto dark cloth at
256 × 256. Each emblem spans five moving panels. The previews use team
colour for the generated player banner.

Check the track from the side and below. `unit_ed.belt` wraps five shoes
per tile and turns the outer edge in towards the recessed road wheels.
Keep the tread spacing consistent along the ground and around the ends.
Check wrecks separately so the upper run clears the collapsed deck.

From the checkout root, with Python 3.12+, a C++17 compiler, zlib headers
and the player's install in `orig-lostsouls/`, run

    python3 -I tools/unit_views.py EDUST1 EDUST2 EDUST3 EDWCA2 EDUST3+EDWCA2
    python3 -I tools/unit_pack.py --review
    python3 -I tools/unit_views.py --compare EDUST3+EDWCA2 EDUHT3+EDWHC2
    python3 -I tools/unit_views.py --silhouette EDUUT EDUBS2 EDUMT3+EDWCA2
    python3 -I tools/unit_views.py --compare --frame 0 EDUBU1
    python3 -I tools/unit_views.py --new --damage EDUST3+EDWCA2
    python3 -I tools/unit_gallery.py
    python3 -I tools/review.py scratch/art/rebuild/review --port 2513

All these commands take `--root DIR` for another install. Give the directory
containing `WDFiles`. Keep the pictures, local meshes and review copies in
ignored storage. The builder includes the existing files in `art/models`
unchanged and replaces `scratch/art/rebuild/models` after validation.
Keep manual edits outside that generated directory.

To compare the family paint trials, build the standard pack above first, then run

    python3 -I tools/unit_pack.py --family-paint --review
    python3 -I tools/review.py scratch/art/rebuild/paint/review --port 2515

This writes a separate pack under `scratch/art/rebuild/paint/models`.
The page shows the installed original, the standard pack and the proposed
paint. Choose **1** for shared paint or **2** for family paint before
pressing **G**. Press **X** to check damage. The study has its own notes
and decisions. The main review and its approvals stay in place.

Use `http://127.0.0.1:2515/?items=EDUA11,EDUA12,EDUUT` to review the scouts
and transport. For the ground armour batch use
`http://127.0.0.1:2515/?items=EDUMT1,EDUMT2,EDUHT1,EDUHT2,EDWCA1,EDWHC1,EDUMW1,EDUMW2`.
An optional `&round=4` limits a selection to the fourth
round. Omit the round to keep the link useful after revisions. Decisions
and notes save to disk as you work. The server does not start a build
when a decision is saved. Check the paint feedback with

    python3 -I tools/review.py again scratch/art/rebuild/paint/review

The study uses paired 256 × 256 sheets for the scouts, gunships, sling
carrier and observer (`EDSCOUT`), side-by-side rotors (`EDDUAL`),
tandem gunships (`EDTANDEM`), cargo helicopter (`EDLIFT`),
cruiser (`EDCRUIS`), salvage chassis (`EDRELIC`),
medium vehicles (`EDMEDIUM`), weathered medium tanks (`EDWORN`),
heavy vehicles (`EDHEAVY`) and single and twin cannons
(`EDTWIN`). `unit_pack.FAMILY_PAINT` lists the meshes. Changing the
surface mapping leaves positions, normals, faces and rig data intact.

To try the selected mix of paint in the graphics client, run

    python3 -I tools/unit_pack.py --selected-paint
    python3 -I tools/unit_gallery.py --selected-paint
    export MOON_MODELS="$PWD/scratch/art/rebuild/selected/models"

Launch the client from that shell. `unit_pack.SELECTED_PAINT` records
the models using family sheets. EDUMT3, EDUMW1–3, EDWCA1–2 and EDWHC1 keep
the shared paint. The remaining ED models are still drafts. This selection
is part of the source so a build works without the local review history.
Update it after approving a different sheet. The standard pack and paint
study remain in their own directories. The optional gallery command writes
`scratch/art/rebuild/ed/selected/index.html` with the same mix on the
individual models and the mounted examples.

To queue a selected batch without touching the other two review histories,
put the mesh IDs in a whitespace-separated file, then run

    python3 -I tools/unit_pack.py --selected-paint --review-only scratch/art/rebuild/redesign/pending.txt
    python3 -I tools/review.py scratch/art/rebuild/selected/review --port 2516

The example file is local to the redesign session. List each hull, gun,
attachment and wreck separately. Only an explicit **Good** for the version
shown counts as approval. The command builds the full pack and updates
only the listed comparisons. It preserves previous notes and pins. A
shorter list leaves the other comparisons in the queue. Use `?items=EDUBU1`
or `?round=2` on the review URL to narrow the view. Saving feedback
does not trigger a rebuild. Rerun the gallery command after queueing.
The selected gallery links to port 2516 for these revisions, 2515 for
the remaining paint studies and 2513 for the remaining main review.

Open `scratch/art/rebuild/ed/index.html` in a browser to browse by role
or search by mesh name. Select a thumbnail, then use the arrow keys to
move through the current selection. The 18 assemblies illustrate the
first weapon mount only. They are excluded from the mesh count. Rerun
`unit_gallery.py` after rebuilding the pack to refresh the stills. The
3D link uses the separate review server on port 2513.

* `unit_views.py` writes PNGs under `scratch/art/rebuild/`. Its six views
  are side, overhead, front, rear and two obliques. A plus sign puts the
  second mesh on the first mount. With `--compare`, the original is on
  the left and the rebuild on the right at the same scale. These are
  stills at the end of the animation with a fixed light. Check motion
  and wireframes in the viewer. Press **X** there to step through damage.
  Use `--frame 0` to check the starting pose. This selects mesh animation
  frames only. The rotor sheet has its own texture animation.
* `--silhouette` aligns both meshes in six views. Orange marks areas
  covered only by the original, cyan only by the rebuild and grey by
  both. Each percentage is the shared pixel count divided by the total
  covered by either mesh. Use the overlays to spot changes in proportions.
  Check the paint, team markings and hatch placement in the colour views.
  Fit the weapon to check barrel clearance before signing off a hull.
* `unit_ed.py` lays out tracked armour in thousandths of a tile, with +x
  forward and +z up. The other families live in `unit_ed_ground.py`,
  `unit_ed_air.py`, `unit_ed_fleet.py` (including the rust-painted
  chassis), `unit_ed_weapons.py` and `unit_ed_equipment.py`.
  `unit_ed_field.py` contains the scouts, gunships, side-by-side rotors,
  transport, cruiser and salvage vehicle. `unit_ed_air.py` dispatches the
  aircraft and builds the heavy tandem pair, sling carrier and observer.
  Use `unit_geometry.py` for clockwise faces, normals,
  UVs and vertex blocks. Make one part per rig node. Register the name in
  `unit_pack.BUILT` and its constructor in `unit_pack.parts`. The builder
  keeps the header, attachment points, node order, pivots and animations.
  The cannons use the rig's muzzle slots in recoil-local coordinates.
* `python3 -I tools/unit_pack_test.py` checks each design with an empty
  rig and synthetic muzzle positions. Read current change requests and
  pins with `python3 -I tools/review.py again scratch/art/rebuild/review`.
  Rebuild with `--review` to queue changed meshes while retaining earlier
  feedback.
* `unit_models.py` follows the installed parameters and wreck references.
  The stock game's 125 unit records share 119 hulls. There are also 176
  weapons, 36 equipment meshes and 31 wrecks. Its report counts every
  compatible replacement in the selected pack, including six mounts
  already used by buildings.

To check coverage and validate the combined draft, use the following
commands. The build includes work still in review. It keeps the draft
separate from the shipping models and each faction's review queue.

    python3 -I tools/unit_pack.py --combined
    pack=scratch/art/rebuild/combined/models
    python3 -I tools/unit_models.py --pack "$pack" -v > scratch/art/rebuild/roster.tsv
    python3 -I tools/models.py check --pack "$pack"

All three commands accept `--root DIR` for another game installation.
