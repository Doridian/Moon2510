# The renderer's interface

What the game asks of whatever draws it: the seam where the port's renderer
goes in. `src/renderer.h` declares it, `port/render/renderer.cpp` fills it. The
original's OpenGL backend, whose functions are named below, was the port's first
(docs/GAME.md, "The renderer's interface and the original's OpenGL backend").

It isn't a class. It's a table of global function pointers, 0x9fe170 to
0x9fe33c, all `__stdcall`, with no object and no context argument. The start
of each backend fills it with its own functions: Direct3D's 0x5c1fa0,
Glide's 0x5e5990, OpenGL's 0x5fb620. 0x608d10 starts the one the chosen
device names (`GraphicsDevice` +0xc: 1 OpenGL through 0x5ffdb0, 2 Glide
through 0x5efe90, 3 Direct3D through 0x5c1f50). The devices come from each
backend's enumeration (OpenGL's 0x5ffc90 and 0x5fef40, Glide's 0x5ef9f0)
into the array at 0x9fe190.

Everything a backend is given is on the screen already. The transforms of a
mesh's vertices, the terrain, and the textures laid on it are behind the
interface too, so each backend has its own copy of them; a port needs them
once.

## What the start sets

| Global | |
| --- | --- |
| `g_half_screen_width`, `DAT_009fe1f0` | half the width |
| `g_projection_scale_y` | the same; negated by Direct3D and Glide |
| `g_half_screen_height` | half the height |
| `g_colour_scale` | a colour's largest value: 1, or 255 under Glide |
| `g_texture_scale` | what texture coordinates are multiplied by: 1, or 256 under Glide |
| `g_is_glide` | 1 under Glide |
| `g_can_set_gamma` | the gamma slot works; 0 under OpenGL |

## Coordinates

A point is x and y in pixels and z the depth, 0 near to 1 far. There is no
w: OpenGL's textures aren't corrected for perspective. A vertex's y goes up
from the bottom under OpenGL and down from the top under the others, which
the sign of `g_projection_scale_y` tells the camera's matrix. The rectangle's slot
always takes y down from the top.

## Formats

- **Vertex** (`ScreenVertex`, 0x40 bytes): x, y, z; red, green, blue,
  alpha (0 to `g_colour_scale`); 4 bytes not known; u, v; whether it's clipped
  (its faces aren't drawn); the map's lights' red, green, blue; the map's
  brightness; the sun's light on it. The transforms fill `g_drawn_vertices`, up
  to 50000. The kept faces' are 150000 in `g_kept_vertices`.
- **Texture** (`TextureImage`): 32 bits a pixel, red in the low byte,
  alpha in the high, the levels one after another from the largest.
  Without the flags 0x70 it has no alpha. It repeats.
- **Detail** (+0x54): 0x1000 is all of it, and each less leaves out a level,
  while it's wider than 32 and has another.
- **The .tex's flags** (`Texture` +0x44): 8 u moves by a quarter
  every 8 ticks; 0x20 by 1/64 every tick; 0x40 not lit by the sun, and
  left out unless `g_draw_flag_40_faces` is set; 0x80 its faces are kept, and drawn
  at the frame's end.
- **Fog** a vertex: 0 all fog, 255 none. Direct3D has it in the specular
  colour's alpha. OpenGL ignores it everywhere.

OpenGL uploads the smaller levels but its filter never uses them. At its
start it sets the depth test to less or equal, smooth shading, colour
material and dithering; it asks for 16 bits of colour and 16 of depth if the
device's format isn't given.

## The slots

Each with OpenGL's function.

### The frame

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9fe2cc | 0x5fbb10 | colour, clear | begins it; with clear, colour and depth are cleared. 0 if it can't draw |
| 0x9fe2d0 | 0x5fbbc0 | show | ends it, and shows it |
| 0x9fe230 | 0x601ed0 | left, top, right, bottom, pixels | the screen read back, the top line first |

### A mesh's nodes

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9fe324 | | node | the transform in use, one of the next three (0x609db0 chooses): its vertices to pixels, lit. Non-zero if the mouse is within its bounds |
| 0x9fe32c | 0x5fd650 | node | the sun, the map's lights and brightness; under the water the light changes with the depth |
| 0x9fe330 | 0x62c690 | node | the same with SSE, for every backend |
| 0x9fe334 | 0x5fe610 | node | the sun alone |
| 0x9fe328 | 0x5fe1e0 | node, colour, fog | all in one colour, with the map's brightness |
| 0x9fe338 | 0x5ffef0 | node, u, u's scale, v, v's scale | texture coordinates from its x and y |
| 0x9fe2d4 | 0x5fbbf0 | texture, faces, mask | its faces of the mask's kinds; back faces and clipped ones left out |
| 0x9fe21c | 0x5fec30 | an unused one | the kept faces |
| 0x9fe2d8 | 0x5fea50 | faces | whether the mouse is on one |

### Triangles

Each corner is a point, a colour, u and v, and in some a fog. A triangle
with a corner 2000 pixels outside the screen, or out of the depth, isn't
drawn.

| Slot | OpenGL | |
| --- | --- | --- |
| 0x9fe308 | 0x5fc3b0 | opaque |
| 0x9fe30c | 0x5fc620 | opaque, fog |
| 0x9fe310 | 0x5fc890 | opaque colours, fog, and one alpha for all (nothing calls it) |
| 0x9fe314 | 0x5fcb50 | opaque, fog, none if it faces away |
| 0x9fe318 | 0x5fcdf0 | with alpha |
| 0x9fe31c | 0x5fd050 | with alpha, fog |
| 0x9fe320 | 0x5fd2b0 | with alpha, fog, none if it faces away |
| 0x9fe210 | 0x5fedf0 | a rectangle: left, right, top, bottom, the same of u and v, a colour (red in the low byte), z |

### Textures

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9fe2dc | 0x5fbf70 | on | textures at all |
| 0x9fe2e0 | 0x5fbfa0 | texture | the one drawn with. It also sets the filter and the blending (none without alpha, else by alpha), so a blending slot comes after it |
| 0x9fe2e4 | 0x5fc0a0 | texture | uploaded; 0 if there's no room, and the game lets go of the oldest and tries again (0x625070) |
| 0x9fe2e8 | 0x5fc070 | texture | let go of |
| 0x9fe2ec, 0x9fe2f0, 0x9fe2f4 | | texture | the last three for a kind of texture only Glide 3 has |
| 0x9fe214 | 0x600040 | texture, pixels | a film's frame, 256 by 192, blue in the low byte, into the texture in use |
| 0x9fe2fc | 0x5fff90 | linear, levels | the filter |
| 0x9fe2c4 | 0x5fd5e0 | repeat | repeats, or its edge goes on |
| 0x9fe218 | 0x557310 | | whether a vertex's fog can be drawn (Direct3D's answers by D3DPRASTERCAPS_FOGVERTEX): OpenGL's says no, which leaves the fog of war black |

### States

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9fe2ac | 0x5fd540 | | blending: added |
| 0x9fe2b0 | 0x5fd530 | | none |
| 0x9fe2b4 | 0x5fd560 | | by alpha |
| 0x9fe2bc | 0x5fd5a0 | on | the depth is written |
| 0x9fe2c0 | 0x5fd5c0 | test | the depth is tested |
| 0x9fe300 | 0x600010 | on | dithering. 0x63bc80, which draws a window made of lists of textured rectangles, turns it on for the first two lists, off for the third and on again at the end. A port that draws 32 bits a pixel can leave the slot empty |
| 0x9fe304 | 0x6000e0 | colour | the fog's |
| 0x9fe2c8 | 0x600120 | on | fog; OpenGL's turns it off either way |
| 0x9fe17c | 0x602020 | near, far | the part of the depth's range z covers (nothing calls it) |
| 0x9fe220 | 0x602050 | red, green, blue | the gamma; not used under OpenGL |

### The terrain

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9fe200 | 0x600130 | lit, arrows, terrains, resources | the ground of the cells in sight, two triangles each, and what's asked for on top: the ways out of a cell, the kinds of terrain for its tiles, the resources. Unlit, the triangles are blue and green. It also finds the cell under the mouse, and works out the lights and the likeness of the cells that the nodes' transform reads |
| 0x9fe178 | 0x6021b0 | x1, y1, x2, y2, x, y, angle, left, top, right, bottom | the texture in use laid on those cells: its middle, how it's turned (256 a turn) and its edges in cells from the middle; white |
| 0x9fe174 | 0x602820 | the same, colour, fogged | one colour; u the other way round |
| 0x9fe170 | 0x602ea0 | the same, alpha, fogged | the terrain's own light; u the other way round |

The last three don't repeat the texture while they draw, and leave it
repeating. Their callers stop the depth's writing and choose the blending.

### Glide's alone

0x9fe204 (nothing in it), 0x9fe2b8 (a blending) and 0x9fe33c (a state) are
filled by Glide only, and nothing calls them.

## For the port

- **The SSE functions.** The object from 0x625d80 to 0x62d6e0, built by
  another compiler, is only what the backends put into 0x9fe330, with what it
  calls and its copies of the array classes' destructors. Each start puts the
  same work in plain C++ into 0x9fe32c beside it: 0x5fd650 for 0x62c690
  (OpenGL), 0x5c56a0 for 0x62d6e0 (Direct3D), 0x5ebd50 and 0x5ea690 for
  0x62ac60 and 0x629390 (Glide). 0x609db0 takes it when `Graph.Katmai` is on
  and there's SSE, which the game looks for on Intel's processors only: on
  AMD's they never run. OpenGL's two are in `src/meshproject.cpp`, and were
  equal to the last bit when the original's code still ran beside ours: 0x62c690
  does nodes of under 16 vertices in the FPU, and 0x627ca0 puts the others on
  the screen in SSE's single precision, then lights them in the FPU. SSE's
  additions, multiplications and divisions are IEEE's, the same on any
  processor; there are no `rcpps` and `rsqrtps`, which aren't. Their last bits
  aren't the plain one's: compare pictures with `Graph.Katmai` the same on
  both sides. The port says there's no SSE (`port/runtime/replaced.cpp`), so
  it draws with the plain ones for now.
- Fog comes from Direct3D's side, not from OpenGL's.
- 0x5fb620 calls `scanf` where it means `sscanf`: OpenGL's version is never
  read, and the code for 1.0 (0x5fc270) never runs.
- The baseline was OpenGL's frames (docs/REPLAY.md, "Pictures").
- The port's own renderer fills the table in Glide's place
  (`port/render/renderer.cpp`; docs/PORT.md, "Vulkan"). It does what OpenGL's
  functions did, with these of OpenGL's habits, which the game relies on: a
  texture keeps whether it repeats, but gets its filter each time it's taken;
  an upload leaves no texture taken; and the frame's start clears the depth only
  while the depth is written.
- The original's OpenGL reads the screen back with the two middle lines of an
  even number exchanged (0x601ed0). The port's renderer puts that right.
- The original leaves out triangles with a corner further right or down than
  pixel 2000 (`inside` in `port/render/renderer.cpp`). On a wide picture that's the
  compass and the smoke there, so the port's limit grows with the picture
  above 1024 (`farthest_drawn`, `src/renderer.h`).

## The models on the card

The graphics card puts the models' corners on the screen and lights them, instead of
`project_node_near_lights` on the processor. The nodes of the objects in sight go this way
(`port/render/models.cpp`, `shaders/model.vert`). `MOON_MODELS_ON_CARD=0` leaves them to the
processor, to compare the two: every tool that starts the program passes it on.

**What it's for.** A saved battle at 1920x1200, some 45 vehicles in sight, 138 meshes of
330 nodes and 16,000 corners; gcc with `port/flags.txt` (`src/` on the x87), Ryzen 9
9950X3D, RTX 5090; `MOON_FRAME_TIMES=5`, 240 frames a second. Milliseconds a frame:

| | processor, as it was | with the models on the card | the card, as it was |
| --- | --- | --- | --- |
| models: their corners | 0.46 | 0.01 | |
| their faces gathered | 0.11 | 0.00 | 0.02 to 0.07 |
| their nodes gone through | 0.03 | 0.02 | |
| what's sent for them instead | | 0.04 | 0.02 to 0.03 |
| the ground | 0.10 | 0.10 | 0.03 to 0.11 |
| textures laid on it | 0.02 | 0.02 | 0.01 |
| the rest of the view: what's in sight, effects | 0.51 | 0.52 | 0.02 to 0.03 |
| the minimap | 0.20 | 0.20 | |
| the interface | 0.19 | 0.21 | 0.01 |
| all draws given to the card, and shown | 0.31 | 0.26 | 0.02 |
| together | 1.90 | 1.33 | 0.08 to 0.25 |

The card's times go up and down by three times with its own clock, which falls when it
has so little to do: only the order of size counts. The models' part of the first column grows with their
corners, and that of the second hardly does. 27 power plants of the UCS in sight at 3456x1440, a frame's
milliseconds on the processor: 1.47 and 0.87 with the original's mesh (some 300 corners), 6.4 and 1.3
with a redrawn one of 4600. The ground stays
as it is: of its 0.1 ms the card could take little, as nearly every cell is a draw with a
texture of its own.

**What the card keeps**: for each node its corners (place, normal, u and v: 32 bytes) and
its triangles, in blocks of 4 MB or of what a larger one needs. They're made as a node is
first drawn and go with it (`forget_node`, called by the nodes' destructors on whichever
thread; the block's room is free again once all in it have gone).

**What a frame sends**: 128 bytes a node (`ModelPlace`: the way to the camera and to the map,
the sun's direction in its own axes, the height of the water, the light everywhere, how far
its texture has moved), and once for the objects in sight the camera's numbers, the light's colours
(`ModelScene`) and the cells' lights, brightness and fog as the game has them
(`CellLook`, 28 bytes each).

How each thing stays as it is:

- **The sun, the lights nearby, the water, the fog**: `model.vert` does what
  `project_node_near_lights` does, at each corner. The lights nearby are in the cells, which
  the game still works out itself (`add_omni_lights`, `add_spot_lights`), as the ground takes them too.
- **An object's own light** (heat) is in its nodes' light everywhere.
- **Player colours and damage** are images of the texture (`g_texture_image_index`): the
  draw takes the same one.
- **The frames between** put their places into `g_node_to_map` before a node is drawn
  (`port/runtime/smooth_meshes.cpp`), and that's what is sent.
- **Depth and textures**: w is 1, as everywhere: the depth is even over the view and textures
  aren't corrected for perspective.
- **The order**: a node's draw stands where its triangles stood. Partly clear nodes are kept
  for the frame's end, unsorted, as the original does, in one row with the faces that its own
  way keeps (`draw_kept_models`).
- **Lamps and the like**, which lie in the plane of the face they're on: which is seen goes by the
  last bits of the depth. So both have to be worked out the same way: while partly clear nodes still
  went the original's way, lamps of a building were missing. And the depth is rounded once (`away_rest`).
- **Snow** lies exactly on the faces it's drawn over: those that look up are kept once more, with the
  same corners and the texture laid on them from above, as the first snow falls on them.

**What stays on the processor**

- **What's under the pointer.** The game reads it (`draw_objects` gives the object, by which the
  cursor and the player's orders go), so it isn't worked out in another way: for a node whose box on the
  screen, a pixel larger, has the pointer in it, the original's transform and its test of the faces
  run as before. The others can't be under it, so the answer is the original's to the last bit.
  Only the finding is the processor's: the card draws such a node like the others, or the lamps on
  what's pointed at would go.
- **Nodes with a hole at the picture's edge.** The original leaves out each face with a corner
  200 pixels outside, also one that reaches into the picture: there's a hole then. A card can't leave out
  a whole triangle for one corner, so such a node is drawn the original's way
  (`misses_a_face`). It takes a face longer than 200 pixels, so only a node's longest faces are looked at,
  and only where its box goes that far. A node out of the depth goes the original's way too.
- Going through the nodes, what's mounted on them, and which image they take.
- The beams, the flares and the effects, and what's drawn outside of `draw_objects`: effects with a
  mesh, smoke, what's put down before it's built (`project_node_one_colour`), pictures of single meshes
  (`project_node_sun_alone`). They're few corners: some 300 in a battle, 0.01 ms a frame.

**Which objects are drawn.** The original draws an object if a corner of a tile that it stands on
is in the picture (`gather_objects`, 0x5de290), however tall it is: a tower at the lower edge went as soon as
its foot was out. The port also draws a building whose box, 3 tiles around it and 4 up, reaches into the
view (`reaches_into_sight`). It's lit as the nearest drawn cell is, and can't be clicked, as in the original.

**The card's memory.** The blocks lie in the card's own memory where the program can write to it, and
else in the computer's. With the second forced on a card that has the first, the pictures were the same to the last
bit and the times too.

**How near it comes.** The ten scenes of `tools/frames.py`, 1024x768, one card, both ways: 0 to
0.15 % of a picture's pixels differ, nearly all by 1 of 255, as the corners are worked out in 32
bits instead of the x87's 53. Up to 0.002 % (some 15 pixels) differ by more, one here and one there on a
model's edges, where a pixel's middle falls to the other side. More than a few of them side by side is a
fault, as the lamps were: that's the limit for a comparison. Deep snow, vehicles in tunnels, the pointer going
over buildings and vehicles, and 300 cameras over a base, by chance, stay in it too (0.24 % at most, never more
than 3 side by side), on cards by NVIDIA and AMD. The pointer finds the same object both ways:
`tools/frames.py pictures` compares that as well.

### Water

With "Better water" (docs/PORT.md) the water's triangles have a pipeline of their own, `scene.vert` with
`water.frag`. Their u and v are the depth and the height of the water there, in tiles, their colour is the light on it and
their alpha the fog of war's brightness. What's the same for a whole view is in a `WaterLook` (`device.h`): the camera's
place, what a pixel looks along, the sun, the sky and the water's colour. The shader works out each pixel's
place on the map from where its ray meets the water. By the corners it would be bent, as they're on the screen already,
with a w of 1.

### Shapes of models

The units underground (docs/PORT.md, "Units underground") are models of which only the outline is drawn.
The game's code goes through their nodes as always, and while a `ShapesTaken` (`models.h`) is there,
`draw_on_card` only takes down the model that the card keeps and its place, for the shape
that the nodes belong to. The card does the rest (`vulkan/shapes.cpp`):

1. Before the frame's picture it draws them in one colour each into a picture of its own
   (`shape.vert`, `flat.frag`): the colour, and the shape's number, by which shapes that overlap are told apart.
2. In the frame's picture, where the ground has just been drawn, a rectangle over the view lays it
   on (`shape.frag`): 0.34 of the colour inside, a line of 0.94 along the edge, and a dark rim outside.

- The picture for them is made as the first shape is drawn. With the setting off, or nobody
  below, the card gets what it got before.
- Nothing is looked for under the pointer, so nothing is found there.
- Models are kept for this with `MOON_MODELS_ON_CARD=0` too.
- What it costs a frame, with over 40 vehicles below at 1920x1200: 0.04 ms on a Ryzen 9 9950X3D and 0.01 on its
  RTX 5090; 0.1 ms on a laptop's processor, with 0.03 on its Radeon RX 7700S or 0.1 on its Radeon 780M.
- A view within a view shares the picture for them: where a shape touches the inner one's border, the outer one may
  have a rim of up to 3 pixels there.
