// What's on the map between its places at the last two ticks (smooth.h). The
// game has an object only as the last tick left it, so what a frame draws is
// remembered here, with how it was at the tick before. For the views' drawing
// the object is put between the two, and back as soon as they're drawn: nothing
// but the drawing sees it there.
//
// So the world is seen up to a tick late. What's under the mouse is found by
// drawing, and is what's seen there.
#include <atomic>
#include <math.h>
#include <mutex>
#include <stdlib.h>
#include <string.h>
#include <unordered_map>
#include <vector>
#include <windows.h>
#include "../../src/effects.h"
#include "../../src/objectkind.h"
#include "../../src/objects.h"
#include "../../src/shot.h"
#include "../../src/view.h"
#include "smooth.h"

extern "C" DWORD g_world_tick;

namespace {

// Farther than that in a tick is a jump and isn't shown as a way, in 1/256 of a
// tile: the fastest units go less than half of a tile
const int JUMP = 256, SHOT_JUMP = 2048;
const unsigned FORGOTTEN = 3;           // so many ticks not seen: it starts anew

// What of an object is drawn and that ticks change
struct Pose {
    Position place, end;                // and a beam's other end
    BYTE heading, tilt, roll, rotor;
    DWORD frames;
};

bool same(const Position &a, const Position &b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
bool same(const Pose &a, const Pose &b)
{
    return same(a.place, b.place) && same(a.end, b.end) && a.heading == b.heading && a.tilt == b.tilt
        && a.roll == b.roll && a.rotor == b.rotor && a.frames == b.frames;
}

// The two last states, and the ticks they were seen at
template <class State>
struct Ways {
    State before, now;
    unsigned tick_before, tick_now;

    void start(const State &state)
    {
        before = now = state;
        tick_before = g_world_tick - 1;
        tick_now = g_world_tick;
    }
    // jumped: it didn't go from the one to the other
    template <class Jumped>
    void go_on(const State &state, Jumped jumped)
    {
        if (tick_now != g_world_tick) {
            before = now;
            tick_before = tick_now;
            tick_now = g_world_tick;
        }
        now = state;
        if (tick_now - tick_before > FORGOTTEN || jumped(before, now, (int)(tick_now - tick_before)))
            start(state);
    }
    // How far the frame is on the way: that's from the last tick but one, even if
    // none was seen then
    float share() const
    {
        float ticks = (float)(tick_now - tick_before);
        return (ticks + moon_tick_part()) / ticks;
    }
};

struct Seen : Ways<Pose> {
    const void *mesh;
    int kind;
    unsigned frame;                     // the last it was put there in
};

struct SeenPuff : Ways<Position> {
    int ticks_left;
};

std::unordered_map<const MapObject *, Seen> seen;
std::unordered_map<const Puff *, SeenPuff> seen_puffs;
std::vector<std::pair<MapObject *, Pose>> moved;        // to be put back
std::vector<std::pair<Puff *, Position>> moved_puffs;
std::vector<std::pair<int, CameraRecord *>> moved_cameras;      // which, and a copy
unsigned frame = 1;
unsigned last_swept;

// Objects made since the last frame, by the ticks' thread or this one. The
// memory of one that's gone is often the next one's, of the same kind
std::mutex made_lock;
std::vector<const MapObject *> made;
std::atomic<bool> remembers;

struct CameraPose {
    float x, y, distance, angle, slope, ground;
};
Ways<CameraPose> camera_ways[8];

// --- between two values --------------------------------------------------------------

int part_of(int way, float share) { return (int)lroundf(way * share); }

BYTE angle_between(BYTE before, BYTE now, float share)
{
    return (BYTE)(before + part_of((signed char)(now - before), share));
}

Position place_between(const Position &before, const Position &now, float share)
{
    Position place;
    place.x = (WORD)(before.x + part_of((WORD)now.x - (WORD)before.x, share));
    place.y = (WORD)(before.y + part_of((WORD)now.y - (WORD)before.y, share));
    place.z = (WORD)(before.z + part_of((WORD)now.z - (WORD)before.z, share));
    return place;
}

bool jumps(const Position &before, const Position &now, int most)
{
    return ((WORD)before.z ^ (WORD)now.z) >> 13     // from the surface to a tunnel, or up
        || abs((WORD)now.x - (WORD)before.x) > most || abs((WORD)now.y - (WORD)before.y) > most
        || abs((WORD)now.z - (WORD)before.z) > most;
}

// --- an object -------------------------------------------------------------------------

// Where the second place of a beam or a shot is, or 0
Position *far_end(MapObject *object, int kind)
{
    if ((kind & 0x100401) == 0x100401)
        return &((PlacedEffect *)object)->other_end;
    if ((kind & OBJECT_SHOT) == OBJECT_SHOT)
        return &((Shot *)object)->target_position;
    return 0;
}

Pose pose_of(MapObject *object, int kind)
{
    Pose pose;
    pose.place = object->position;
    const Position *end = far_end(object, kind);
    if (end)
        pose.end = *end;
    else
        pose.end.clear();
    pose.heading = object->heading;
    pose.tilt = object->tilt;
    pose.roll = object->roll;
    pose.rotor = object->rotor_angle_drawn();
    pose.frames = object->field_34_all;
    return pose;
}

void put(MapObject *object, int kind, const Pose &pose)
{
    object->position = pose.place;
    if (Position *end = far_end(object, kind))
        *end = pose.end;
    object->heading = pose.heading;
    object->tilt = pose.tilt;
    object->roll = pose.roll;
}

void place(MapObject *object);

// One of a smoke's. It has no place of its own before it's left: held there for
// its first tick
void place_puff(Puff *puff)
{
    auto found = seen_puffs.find(puff);
    if (found == seen_puffs.end()) {
        SeenPuff &one = seen_puffs[puff];
        one.start(puff->place);
        one.ticks_left = puff->ticks_left;
        return;
    }
    SeenPuff &one = found->second;
    if (one.ticks_left - puff->ticks_left != (int)(g_world_tick - one.tick_now))
        one.start(puff->place);         // another at the same address
    one.go_on(puff->place, [](const Position &before, const Position &now, int ticks) {
        return jumps(before, now, JUMP * ticks);
    });
    one.ticks_left = puff->ticks_left;
    if (same(one.before, one.now))
        return;
    moved_puffs.push_back({puff, puff->place});
    puff->place = place_between(one.before, one.now, one.share());
}

void place(MapObject *object)
{
    const int kind = (int)object->class_bits();
    const Pose pose = pose_of(object, kind);
    auto found = seen.find(object);
    if (found == seen.end() || found->second.mesh != object->mesh || found->second.kind != kind) {
        Seen &one = seen[object];
        one.start(pose);
        one.mesh = object->mesh;
        one.kind = kind;
        one.frame = frame;
        return;
    }
    Seen &one = found->second;
    if (one.frame == frame)
        return;                         // it's in two views
    one.frame = frame;
    const int most = (kind & OBJECT_SHOT) == OBJECT_SHOT ? SHOT_JUMP : JUMP;
    one.go_on(pose, [most](const Pose &before, const Pose &now, int ticks) {
        return jumps(before.place, now.place, most * ticks);
    });
    if (same(one.before, one.now))
        return;
    const float share = one.share();
    Pose shown = one.now;
    shown.place = place_between(one.before.place, one.now.place, share);
    if (!jumps(one.before.end, one.now.end, JUMP))
        shown.end = place_between(one.before.end, one.now.end, share);
    shown.heading = angle_between(one.before.heading, one.now.heading, share);
    shown.tilt = angle_between(one.before.tilt, one.now.tilt, share);
    shown.roll = angle_between(one.before.roll, one.now.roll, share);
    moved.push_back({object, pose});
    put(object, kind, shown);
}

// What isn't there any more, by now and then: an address is all that's kept
template <class Map>
void sweep(Map &map)
{
    for (auto one = map.begin(); one != map.end();)
        one = g_world_tick - one->second.tick_now > FORGOTTEN ? map.erase(one) : std::next(one);
}

}

void moon_object_made(const MapObject *object)
{
    if (!remembers)
        return;
    std::lock_guard<std::mutex> held(made_lock);
    made.push_back(object);
}

void moon_place(MapObject *object)
{
    if (!remembers)
        return;
    place(object);
    if (object->mesh->mesh_kind) {
        if ((object->class_bits() & 0x80401) == 0x80401)
            for (Puff *puff = ((PuffSource *)object)->last_puff; puff; puff = puff->previous)
                place_puff(puff);
        return;
    }
    // What's on it, as it's drawn: two deep, and three on a spot
    for (int i = 0; i < 4; i++) {
        if (MapObject *part = object->child(i)) {
            place(part);
            if (MapObject *on_it = part->child(0))
                place(on_it);
        }
        MapObject *mounted = object->mounted_object(i);
        if (!mounted)
            continue;
        place(mounted);
        for (int j = 0; j < 4; j++)
            if (MapObject *part = mounted->child(j)) {
                place(part);
                if (MapObject *on_it = part->child(0))
                    place(on_it);
            }
    }
}

bool moon_frames_before(const MapObject *object, DWORD *frames, float *share)
{
    if (moon_tick_part() == 0)
        return false;
    auto found = seen.find(object);
    if (found == seen.end() || found->second.frame != frame
        || found->second.before.frames == found->second.now.frames)
        return false;
    const BYTE *each = (const BYTE *)&found->second.before.frames;
    *frames = (DWORD)each[0] << 24 | each[1] << 16 | each[2] << 8 | each[3];
    *share = found->second.share();
    return true;
}

int moon_rotor(const MapObject *object, int angle)
{
    if (moon_tick_part() == 0)
        return angle;
    auto found = seen.find(object);
    if (found == seen.end() || found->second.frame != frame)
        return angle;
    return angle_between(found->second.before.rotor, found->second.now.rotor, found->second.share());
}

// What the cameras follow, before they're moved after it
void moon_places_begin()
{
    if (++frame == 0)
        frame = 1;
    remembers = moon_shows_between();
    {
        std::lock_guard<std::mutex> held(made_lock);
        for (const MapObject *object : made)
            seen.erase(object);
        made.clear();
    }
    if (g_world_tick - last_swept > 64) {
        last_swept = g_world_tick;
        sweep(seen);
        sweep(seen_puffs);
    }
    if (!remembers) {
        seen.clear();
        seen_puffs.clear();
        return;
    }
    for (int i = 0; i < g_camera_records.count; i++) {
        CountedObject *followed = g_camera_records.elements[i].followed;
        if (followed && followed->flags & 4 && followed->flags & 2)
            place((MapObject *)followed);
    }
}

// The cameras that a script sends from one place to another go a step a tick. One
// that's put somewhere else is there at once
void moon_places_cameras()
{
    if (!remembers)
        return;
    for (int i = 0; i < g_camera_records.count && i < (int)(sizeof camera_ways / sizeof *camera_ways); i++) {
        CameraRecord &camera = g_camera_records.elements[i];
        Ways<CameraPose> &ways = camera_ways[i];
        const CameraPose pose = {camera.look_at[0], camera.look_at[1], camera.distance,
                                 camera.angle, camera.slope, camera.ground_height};
        if (!camera.is_on_way || camera.followed || camera.level_index < 0) {
            ways.start(pose);
            continue;
        }
        static const float MOST = 4;    // tiles
        ways.go_on(pose, [](const CameraPose &before, const CameraPose &now, int ticks) {
            return fabs(now.x - before.x) > MOST * ticks || fabs(now.y - before.y) > MOST * ticks
                || fabs(now.distance - before.distance) > MOST * ticks;
        });
        const float share = ways.share();
        if (share >= 1)
            continue;
        const CameraPose &before = ways.before, &now = ways.now;
        auto between = [share](float from, float to) { return from + (to - from) * share; };
        float turn = now.angle - before.angle;
        const float WHOLE_TURN = 6.28318f;
        if (turn > WHOLE_TURN / 2)
            turn -= WHOLE_TURN;
        else if (turn < -WHOLE_TURN / 2)
            turn += WHOLE_TURN;
        float angle = before.angle + turn * share;
        if (angle < 0)
            angle += WHOLE_TURN;
        // A copy of its bytes: it's put back before anything can let go of what it holds
        CameraRecord *copy = (CameraRecord *)malloc(sizeof *copy);
        memcpy((void *)copy, &camera, sizeof *copy);
        moved_cameras.push_back({i, copy});
        camera.ground_height = between(before.ground, now.ground);
        camera.distance = between(before.distance, now.distance);
        camera.wanted_slope = between(before.slope, now.slope);
        moon_frame_share = 0;           // the height isn't followed any further
        camera.set_view(between(before.x, now.x), between(before.y, now.y), -1, angle, -1);
        moon_frame_share = 1;
    }
}

void moon_places_back()
{
    for (auto &one : moved)
        put(one.first, (int)one.first->class_bits(), one.second);
    for (auto &one : moved_puffs)
        one.first->place = one.second;
    for (auto &one : moved_cameras) {
        CameraRecord &camera = g_camera_records.elements[one.first];
        float shaking = camera.shaking;
        memcpy((void *)&camera, one.second, sizeof camera);
        camera.shaking = shaking;
        free(one.second);
    }
    moved.clear();
    moved_puffs.clear();
    moved_cameras.clear();
}
