# The renderer's interface

What the game asks of whatever draws it: the seam where the port's renderer
goes in. `src/renderer.h` declares it, `src/opengl.cpp` is the OpenGL
backend's side of it (docs/HOOK.md, "The renderer's interface and the
OpenGL backend").

It isn't a class. It's a table of global function pointers, 0x9dcfac to
0x9dd190, all `__stdcall`, with no object and no context argument. The start
of each backend fills it with its own functions: Direct3D's 0x5b67e0,
Glide's 0x5da010, OpenGL's 0x5f0530. 0x5fdcf0 starts the one the chosen
device names (`GraphicsDevice` +0xc: 1 OpenGL through 0x5f4d50, 2 Glide
through 0x5e4a20, 3 Direct3D through 0x5b6790). The devices come from each
backend's enumeration (OpenGL's 0x5f4bf0 and 0x5f3e20, Glide's 0x5e4490)
into the array at 0x9dcfd0.

Everything a backend is given is on the screen already. The transforms of a
mesh's vertices, the terrain, and the textures laid on it are behind the
interface too, so each backend has its own copy of them; a port needs them
once.

## What the start sets

| Global | |
| --- | --- |
| `g_half_screen_width`, `DAT_009dd040` | half the width |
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
| 0x9dd120 | 0x5f0a20 | colour, clear | begins it; with clear, colour and depth are cleared. 0 if it can't draw |
| 0x9dd124 | 0x5f0ad0 | show | ends it, and shows it |
| 0x9dd084 | 0x5f6e30 | left, top, right, bottom, pixels | the screen read back, the top line first |

### A mesh's nodes

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9dd178 | | node | the transform in use, one of the next three (0x5fee20 chooses): its vertices to pixels, lit. Non-zero if the mouse is within its bounds |
| 0x9dd180 | 0x5f24d0 | node | the sun, the map's lights and brightness; under the water the light changes with the depth |
| 0x9dd184 | 0x621cd0 | node | the same with SSE, for every backend |
| 0x9dd188 | 0x5f3510 | node | the sun alone |
| 0x9dd17c | 0x5f30e0 | node, colour, fog | all in one colour, with the map's brightness |
| 0x9dd18c | 0x5f4e90 | node, u, u's scale, v, v's scale | texture coordinates from its x and y |
| 0x9dd128 | 0x5f0b00 | texture, faces, mask | its faces of the mask's kinds; back faces and clipped ones left out |
| 0x9dd070 | 0x5f3b20 | an unused one | the kept faces |
| 0x9dd12c | 0x5f3940 | faces | whether the mouse is on one |

### Triangles

Each corner is a point, a colour, u and v, and in some a fog. A triangle
with a corner 2000 pixels outside the screen, or out of the depth, isn't
drawn.

| Slot | OpenGL | |
| --- | --- | --- |
| 0x9dd15c | 0x5f12e0 | opaque |
| 0x9dd160 | 0x5f1540 | opaque, fog |
| 0x9dd164 | 0x5f17a0 | opaque colours, fog, and one alpha for all (nothing calls it) |
| 0x9dd168 | 0x5f1a40 | opaque, fog, none if it faces away |
| 0x9dd16c | 0x5f1cc0 | with alpha |
| 0x9dd170 | 0x5f1f00 | with alpha, fog |
| 0x9dd174 | 0x5f2140 | with alpha, fog, none if it faces away |
| 0x9dd064 | 0x5f3cd0 | a rectangle: left, right, top, bottom, the same of u and v, a colour (red in the low byte), z |

### Textures

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9dd130 | 0x5f0e70 | on | textures at all |
| 0x9dd134 | 0x5f0ea0 | texture | the one drawn with. It also sets the filter and the blending (none without alpha, else by alpha), so a blending slot comes after it |
| 0x9dd138 | 0x5f0fa0 | texture | uploaded; 0 if there's no room, and the game lets go of the oldest and tries again (0x61a670) |
| 0x9dd13c | 0x5f0f70 | texture | let go of |
| 0x9dd140, 0x9dd144, 0x9dd148 | | texture | the last three for a kind of texture only Glide 3 has |
| 0x9dd068 | 0x5f4fe0 | texture, pixels | a film's frame, 256 by 192, blue in the low byte, into the texture in use |
| 0x9dd150 | 0x5f4f30 | linear, levels | the filter |
| 0x9dd118 | 0x5f2460 | repeat | repeats, or its edge goes on |
| 0x9dd06c | 0x49bd90 | | whether a vertex's fog can be drawn (Direct3D's answers by D3DPRASTERCAPS_FOGVERTEX): OpenGL's says no, which leaves the fog of war black |

### States

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9dd100 | 0x5f23c0 | | blending: added |
| 0x9dd104 | 0x5f23b0 | | none |
| 0x9dd108 | 0x5f23e0 | | by alpha |
| 0x9dd110 | 0x5f2420 | on | the depth is written |
| 0x9dd114 | 0x5f2440 | test | the depth is tested |
| 0x9dd154 | 0x5f4fb0 | on | dithering (nothing calls it; Lost Souls does) |
| 0x9dd158 | 0x5f5080 | colour | the fog's |
| 0x9dd11c | 0x5f50c0 | on | fog; OpenGL's turns it off either way |
| 0x9dcfb8 | 0x5f6fa0 | near, far | the part of the depth's range z covers (nothing calls it) |
| 0x9dd074 | 0x5f6fd0 | red, green, blue | the gamma; not used under OpenGL |

### The terrain

| Slot | OpenGL | Arguments | |
| --- | --- | --- | --- |
| 0x9dd054 | 0x5f50d0 | lit, arrows, terrains, resources | the ground of the cells in sight, two triangles each, and what's asked for on top: the ways out of a cell, the kinds of terrain for its tiles, the resources. Unlit, the triangles are blue and green. It also finds the cell under the mouse, and works out the lights and the likeness of the cells that the nodes' transform reads |
| 0x9dcfb4 | 0x5f7130 | x1, y1, x2, y2, x, y, angle, left, top, right, bottom | the texture in use laid on those cells: its middle, how it's turned (256 a turn) and its edges in cells from the middle; white |
| 0x9dcfb0 | 0x5f7770 | the same, colour, fogged | one colour; u the other way round |
| 0x9dcfac | 0x5f7de0 | the same, alpha, fogged | the terrain's own light; u the other way round |

The last three don't repeat the texture while they draw, and leave it
repeating. Their callers stop the depth's writing and choose the blending.

### Glide's alone

0x9dd058 (nothing in it), 0x9dd10c (a blending) and 0x9dd190 (a state) are
filled by Glide only, and nothing calls them.

## Lost Souls

The addresses above are the first game's. Lost Souls has the same interface:
the same slots with the same arguments, and OpenGL's start (0x5fb620) puts
the counterparts of the same functions into them. Its functions' addresses
are in `config/lostsouls/pairs.tsv`. The table's are these further on:

| The first game's | Lost Souls' |
| --- | --- |
| 0x9dcfac to 0x9dcfb8 | + 0x211c4 (0x9fe170) |
| 0x9dd038 to 0x9dd040 | + 0x211b0 (0x9fe1e8) |
| 0x9dd054 to 0x9dd190 | + 0x211ac (0x9fe200) |

The starts are 0x5c1fa0 (Direct3D), 0x5e5990 (Glide) and 0x5fb620 (OpenGL),
and 0x608d10 chooses. The vertices, the kept faces and the textures have the
same layouts and the same limits.

What's different:

- **Dithering is called.** 0x63bc80 draws a window made of lists of
  textured rectangles: it turns dithering on for the first two lists, off for
  the third (which can appear a rectangle at a time; its text, it seems), and
  on again at the end. A port that draws 32 bits a pixel can leave the slot
  empty.
- 0x66ee90 and 0x66f130 draw those rectangles: blended by alpha, the filter
  chosen for each, and the depth test off for some. Nothing
  they ask is new.
- Glide's start chooses between two functions for 0x9dd128, 0x9dd12c and
  0x9dd18c in the first game. In Lost Souls each has one.

## For the port

- **The SSE functions.** The object from 0x61b400 to 0x622d20 (Lost
  Souls' 0x625d80 to 0x62d6e0), built by another compiler, is only what the
  backends put into 0x9dd184, with what it calls and its copies of the array
  classes' destructors. Each start puts the same work in plain C++ into
  0x9dd180 beside it: in Lost Souls 0x5fd650 for 0x62c690 (OpenGL),
  0x5c56a0 for 0x62d6e0 (Direct3D), 0x5ebd50 and 0x5ea690 for 0x62ac60 and
  0x629390 (Glide). 0x5fee20 takes it when `Graph.Katmai` is on and there's
  SSE, which the game looks for on Intel's processors only: on AMD's they never
  run (`frames.py --sse` makes them). OpenGL's two are in `src/opengl.cpp`, and equal to the last bit
  (`make hand-check`): 0x62c690 does nodes of under 16 vertices in the FPU, and
  0x627ca0 puts the others on the screen in SSE's single precision, then lights
  them in the FPU. SSE's additions, multiplications and divisions are IEEE's, the
  same on any processor; there are no `rcpps` and `rsqrtps`, which aren't. Their
  last bits aren't the plain one's: compare pictures with `Graph.Katmai` the
  same on both sides. The port says there's no SSE
  (`port/runtime/replaced.cpp`), so it draws with the plain ones for now.
- Fog comes from Direct3D's side, not from OpenGL's.
- 0x5f0530 calls `scanf` where it means `sscanf`: OpenGL's version is never
  read, and the code for 1.0 (0x5f1190) never runs. The port shouldn't read
  its standard input.
- The baseline is OpenGL's frames (docs/HOOK.md, "Frames").
- The port's own renderer fills the table in Glide's place
  (`port/render/renderer.cpp`; docs/PORT.md, "Vulkan"). It does what OpenGL's
  functions do, with these of OpenGL's habits, which the game relies on: a
  texture keeps whether it repeats, but gets its filter each time it's taken;
  an upload leaves no texture taken; and the frame's start clears the depth only
  while the depth is written.
- The original's OpenGL reads the screen back with the two middle lines of an
  even number exchanged (0x5f6e30). The port's two renderers put that right.
- The original leaves out triangles with a corner further right or down than
  pixel 2000 (`INSIDE` in `src/opengl.cpp`). On a wide picture that's the
  compass and the smoke there, so the port's limit grows with the picture
  above that (`farthest_drawn`, `src/renderer.h`).
