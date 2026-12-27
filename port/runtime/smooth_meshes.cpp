// The parts of the meshes between two frames of their animations
// (smooth_meshes.h).
#include <math.h>
#include <stdlib.h>
#include <windows.h>
#include "../../src/objects.h"
#include "smooth.h"
#include "smooth_meshes.h"

MoonFrames moon_next_frames;
float moon_texture_part;

void moon_frames_of(const MapObject *object)
{
    MoonFrames &next = moon_next_frames;
    next.mesh = moon_frames_before(object, &next.before, &next.share) ? object->mesh : 0;
}

MoonMotion::MoonMotion(const Mesh *mesh) : frames(moon_next_frames)
{
    if (frames.mesh != mesh)
        frames.mesh = 0;
    moon_next_frames.mesh = 0;
    moon_texture_part = 0;
}

namespace {

float apart(const float *a, const float *b, int count)
{
    float most = 0;
    for (int i = 0; i < count; i++)
        most = fmaxf(most, (float)fabs(a[i] - b[i]));
    return most;
}

// Whether a part goes from one frame to the other, or is put there: an animation
// that starts anew jumps to its first frame, unless it goes round. That's told by
// how far its frames are apart otherwise
template <class All, class Numbers>
bool goes(const All &all, unsigned before, unsigned now, int count, Numbers numbers)
{
    if (before >= (unsigned)all.count || now >= (unsigned)all.count)
        return false;
    const int far = abs((int)now - (int)before);
    if (far <= 3)
        return true;
    if (all.count < 3 || far < all.count - 3)
        return false;
    float usual = 0;
    for (int i = 0; i + 1 < all.count; i++)
        usual = fmaxf(usual, apart(numbers(all.elements[i]), numbers(all.elements[i + 1]), count));
    return apart(numbers(all.elements[before]), numbers(all.elements[now]), count) <= usual * 3;
}

}

// A frame that a node has: a mod's mesh may have fewer than what it's of goes through
template <class All>
static unsigned there_is(const All &all, unsigned frame)
{
    return frame < (unsigned)all.count ? frame : (unsigned)all.count - 1;
}

const MeshVector &MoonMotion::between(const MeshVectorArray &all, int animation, unsigned now)
{
    const MeshVector &there = all.elements[there_is(all, now)];
    if (!frames.mesh || before(animation) == now
        || !goes(all, before(animation), now, 3, [](const MeshVector &one) { return one.numbers; }))
        return there;
    const MeshVector &from = all.elements[before(animation)];
    for (int i = 0; i < 3; i++)
        vector.numbers[i] = from.numbers[i] + (there.numbers[i] - from.numbers[i]) * frames.share;
    return vector;
}

const Matrix &MoonMotion::between(const MatrixArray &all, int animation, unsigned now)
{
    const Matrix &there = all.elements[there_is(all, now)];
    if (!frames.mesh || before(animation) == now
        || !goes(all, before(animation), now, 16, [](const Matrix &one) { return &one.rows[0][0]; }))
        return there;
    const Matrix &from = all.elements[before(animation)];
    matrix = there;
    for (int row = 0; row < 3; row++) {
        // A row half way is shorter than the two are: as long as they are again
        float length = 0, wanted = 0, dot = 0;
        for (int i = 0; i < 3; i++) {
            const float a = from.rows[row][i], b = there.rows[row][i];
            matrix.rows[row][i] = a + (b - a) * frames.share;
            length += matrix.rows[row][i] * matrix.rows[row][i];
            wanted += b * b;
            dot += a * b;
        }
        if (dot <= 0)
            return there;               // a quarter of a turn or more isn't a way
        const float by = length > 0 ? sqrtf(wanted / length) : 1;
        for (int i = 0; i < 3; i++)
            matrix.rows[row][i] *= by;
    }
    return matrix;
}

void MoonMotion::clock(int animation, unsigned now) const
{
    const int step = frames.mesh ? (int)now - (int)before(animation) : 0;
    moon_texture_part = abs(step) == 1 ? step * (frames.share - 1) : 0;
}
