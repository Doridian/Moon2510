// The models that come with the port in place of the game's (art/models/, docs/PORT.md, "The
// port's own models"): meshes of which only what's drawn is another, and their textures.
#ifndef MOON_MODELS_H
#define MOON_MODELS_H

class Mesh;

// The file of the port's own for a mesh or a texture, by the game's name for it
// ("Meshes\UCSBHQ.msh"), or 0: there's none, they're switched off (--own-pictures), or a mod
// or another file of the player's has one of that name, which comes first
const char *moon_model_file(const char *name);

// (src/meshes.cpp) Why a mesh can't take the place of the game's, or 0. What the simulation reads has
// to be the same: all of the header, and each node's barrel. So has what moves, and how long
const char *moon_model_fault(const Mesh *games, const Mesh *ours);

#endif
