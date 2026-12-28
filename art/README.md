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
