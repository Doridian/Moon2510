// The parts of a mesh between the frames of its animations at the last two
// ticks (smooth.h), for GeometryMesh::draw. frames_of() tells whose frames the
// mesh to be drawn next is at; a Motion takes that over at the start, as
// drawing a mesh draws others on it.
#ifndef MOON_SMOOTH_MESHES_H
#define MOON_SMOOTH_MESHES_H

#include "../../src/mesh.h"

struct MoonFrames {
    const Mesh *mesh;                   // whose, or 0
    DWORD before;                       // the frames in the tick before
    float share;                        // how far it is from those to now's
};
extern MoonFrames moon_next_frames;
extern float moon_texture_part;         // how far the textures' clock is behind, -1 to 0

void moon_frames_of(const MapObject *object);

class MoonMotion {
public:
    explicit MoonMotion(const Mesh *mesh);
    // An animation's vector or matrix as it's shown; now's own if it isn't on a way
    const MeshVector &between(const MeshVectorArray &all, int animation, unsigned now);
    const Matrix &between(const MatrixArray &all, int animation, unsigned now);
    void clock(int animation, unsigned now) const;      // moon_texture_part for a node

private:
    unsigned before(int animation) const { return frames.before >> (24 - animation * 8) & 0xff; }

    MoonFrames frames;
    MeshVector vector;
    Matrix matrix;
};

#endif
