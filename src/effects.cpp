// What isn't a unit's own code among the classes on the map's object base
// (src/effects.h): the puffs behind an object, what goes off as something
// comes near, the change of a weapon.
#include <windows.h>
#include "address.h"
#include "effects.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "objectflags.h"

// The null references, in .rdata: each class has its own
static CountedObject *const g_null_object_effects = 0;
static CountedObject *const g_null_object_watching = 0;

// The pools (src/pool.cpp)
extern "C" void __stdcall free_effect(void *object);
extern "C" void *__stdcall allocate_puff(unsigned size);
extern "C" void __stdcall free_puff(void *object);

// An entry for a mark at a point (src/objects.cpp)
extern "C" int __stdcall mark_entry_at(unsigned entry, const Position *position,
                                       unsigned *chosen);

// The sines and cosines, by 256ths of a turn, and 256 of the renderer's
// random numbers, a byte each
extern "C" float g_cosines[256];
extern "C" float g_sines[256];
extern "C" BYTE g_random_bytes[256];

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int g_arc_tangents[257];

// The current level
extern "C" Level *g_current_level;

// By tile, y first: bits 0 to 3 the ground's kind, three bits a layer from
// 12 on what stands there
extern "C" DWORD g_tiles[256][256];

// Whether two sets of kinds have one in common (src/production.cpp)
extern "C" int __stdcall masks_match(unsigned a, unsigned b);

static __forceinline void clear(Position &position)
{
    position.x = 0;
    position.y = 0;
    position.z = 0;
}

static __forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    if (slot)
        slot->release_reference();
    slot = mesh;
}

static __forceinline float cosine(BYTE angle) { return g_cosines[angle]; }
static __forceinline float sine(BYTE angle) { return g_sines[angle]; }

// The nearest whole number, by the FPU (the original's code has it inline)
static __forceinline void nearest(float value, int *at)
{
#ifdef PORT
    *at = moon_fistp(value);
#else
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
#endif
}

// The angle from a point to another: 0 up, 0x40 right
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

static __forceinline int size(int value)
{
    return value < 0 ? -value : value;
}

// How far apart two points are: the larger difference and half the smaller,
static __forceinline int distance(int x, int y)
{
    return x < y ? y + x / 2 : x + y / 2;
}

// and of three the largest, half the next and a quarter of the last
static __forceinline int distance(int x, int y, int z)
{
    if (x > z) {
        if (x > y)
            return y > z ? x + y / 2 + z / 4 : x + y / 4 + z / 2;
        return y + x / 2 + z / 4;
    }
    if (z > y)
        return y > x ? z + x / 4 + y / 2 : z + x / 2 + y / 4;
    return y + x / 4 + z / 2;
}

// --- the puffs -------------------------------------------------------------

static __forceinline Puff *new_puff()
{
    Puff *puff = (Puff *)allocate_puff(sizeof(Puff));
    if (puff) {
        puff->mesh = 0;
        puff->place.z = 0;
        puff->place.y = 0;
        puff->place.x = 0;
        puff->direction = 0;
        puff->mesh_index = 0;
        puff->ticks_left = 0;
        puff->ticks = 0;
        return puff;
    }
    return 0;
}

static __forceinline void delete_puff(Puff *puff)
{
    if (puff) {
        if (puff->mesh)
            puff->mesh->release_reference();
        free_puff(puff);
    }
}

static __forceinline PuffSource *new_trail()
{
    PuffSource *trail = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
    return trail ? trail->construct() : 0;
}

PuffSource *PuffSource::construct()
{
    TimedEffect::construct();
    clear(last_puff_place);
    followed = 0;
    clear(followed_place);
    for (int i = 0; i < 3; i++)
        puff_meshes[i] = 0;
    last_puff = 0;
    last_mesh_index = 0;
    set_vftable(this, &vftable);
    return this;
}

PuffSource *PuffSource::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    while (last_puff) {
        Puff *next = last_puff->previous;
        delete_puff(last_puff);
        last_puff = next;
    }
    Mesh **mesh = &puff_meshes[3];
    int count = 3;
    do {
        --mesh;
        if (*mesh)
            (*mesh)->release_reference();
    } while (--count);
    let_go(followed);
    destruct();
    if (flags & 1)
        free_effect(this);
    return this;
}

int PuffSource::own_make_from_entry(unsigned entry)
{
    if (!TimedEffect::own_make_from_entry(entry))
        return 0;
    source_flags = 0;
    source_state = 0;
    ticks_in_state = entry_values[0x70 / 4];
    ticks_to_next = 0;
    all_ticks = 2;
    for (int i = 0; i < 3; i++)
        set_mesh(puff_meshes[i], load_mesh(WORD_ADDRESS(const char *, entry_values[0x54 / 4 + i])));
    return 1;
}

void PuffSource::own_release_all()
{
    clear(followed, g_null_object_effects);
    MapObject::after_set_up();
}

// A puff read: its mesh the one of its owner's it had, its link the address
// of the one before it as it was, which only says whether there's one
static __forceinline void read_puff(Stream *stream, PuffSource *owner, Puff *puff)
{
    read_value(stream, puff->place.x);
    read_value(stream, puff->place.y);
    read_value(stream, puff->place.z);
    read_value(stream, puff->direction);
    read_value(stream, puff->mesh_index);
    puff->set_mesh(owner->puff_meshes[puff->mesh_index]);
    read_value(stream, puff->ticks_left);
    read_value(stream, puff->ticks);
    int more;
    read_value(stream, more);
    puff->previous = (Puff *)(size_t)more;
}

int PuffSource::own_read(Stream *stream)
{
    if (!TimedEffect::own_read(stream))
        return 0;
    for (int i = 0; i < 3; i++)
        set_mesh(puff_meshes[i], load_mesh(WORD_ADDRESS(const char *, entry_values[0x54 / 4 + i])));
    int more;
    read_value(stream, more);
    last_puff = (Puff *)(size_t)more;
    if (more) {
        Puff *first = new_puff();
        last_puff = first;
        read_puff(stream, this, first);
        Puff *last = last_puff;
        while (last->previous) {
            Puff *puff = new_puff();
            read_puff(stream, this, puff);
            last->previous = puff;
            last = puff;
        }
    }
    read_value(stream, source_flags);
    read_value(stream, source_state);
    read_value(stream, ticks_in_state);
    read_value(stream, ticks_to_next);
    if (!last_puff_place.read(stream))
        stream->status = STATUS_MISUSE;
    let_go(followed);
    followed = 0;
    stream->read_object((CountedObject **)&followed);
    read_value(stream, last_mesh_index);
    if (!followed_place.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, angle_from_followed);
    read_value(stream, distance_from_followed);
    read_value(stream, height_above_followed);
    return 1;
}

int PuffSource::own_write(Stream *stream)
{
    if (!TimedEffect::own_write(stream))
        return 0;
    write_value(stream, SAVED_LINK(last_puff));
    for (Puff *puff = last_puff; puff; puff = puff->previous) {
        write_value(stream, puff->place.x);
        write_value(stream, puff->place.y);
        write_value(stream, puff->place.z);
        write_value(stream, puff->direction);
        write_value(stream, puff->mesh_index);
        write_value(stream, puff->ticks_left);
        write_value(stream, puff->ticks);
        write_value(stream, SAVED_LINK(puff->previous));
    }
    write_value(stream, source_flags);
    write_value(stream, source_state);
    write_value(stream, ticks_in_state);
    write_value(stream, ticks_to_next);
    if (!last_puff_place.write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(followed);
    write_value(stream, last_mesh_index);
    if (!followed_place.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, angle_from_followed);
    write_value(stream, distance_from_followed);
    write_value(stream, height_above_followed);
    return 1;
}

void PuffSource::own_set_seen_by_player(int slow)
{
    if ((source_flags & 0x20) && followed)
        seen_by = followed->players_seeing();
}

// A tick: moved with what it follows, its state, and its puffs, which the
// wind takes
int PuffSource::own_tick(int a)
{
    if (followed) {
        if ((followed->flags & FLAG_EXISTS) && (followed->flags & FLAG_ON_MAP)) {
            BYTE bits = source_flags;
            if (bits & 8) {
                Position now(followed->position.x, followed->position.y,
                             followed->position.z);
                if (now.x != followed_place.x || now.y != followed_place.y
                    || now.z != followed_place.z
                    || ((bits & 0x10) && followed->heading != heading)) {
                    if (bits & 0x10) {
                        Position position(0, 0, 0);
                        Angles angles;
                        angles.heading = 0;
                        angles.tilt = 0;
                        angles.roll = 0;
                        BYTE angle = angle_from_followed + followed->heading;
                        int x;
                        int y;
                        nearest(sine(angle) * distance_from_followed, &x);
                        nearest(cosine(angle) * distance_from_followed, &y);
                        position.x = x + now.x;
                        position.y = now.y - y;
                        position.z = height_above_followed + now.z;
                        angles.heading = followed->heading;
                        angles.tilt = tilt;
                        place_at(&position, &angles.heading, 3);
                        followed_place.copy(now);
                    } else {
                        Angles angles;
                        angles.heading = heading;
                        angles.tilt = tilt;
                        angles.roll = roll;
                        Position position(this->position.x - followed_place.x + now.x,
                                          this->position.y - followed_place.y + now.y,
                                          this->position.z - followed_place.z + now.z);
                        place_at(&position, &angles.heading, 3);
                        followed_place.copy(now);
                    }
                }
            }
        } else {
            clear(followed, g_null_object_effects);
            finish();
        }
    }
    if (source_state != 4) {
        if (--ticks_in_state <= 0) {
            switch (source_state) {
            case 0:
                source_state = 1;
                ticks_in_state = entry_values[0x74 / 4];
                leave_ground_mark();
                break;
            case 1:
                source_state = 2;
                ticks_in_state = entry_values[0x78 / 4];
                break;
            case 2:
                if (source_flags & 2) {
                    source_state = 4;
                    if (ticks_to_next <= 1)
                        ticks_to_next = 2;
                } else if (source_flags & 1) {
                    source_state = 0;
                    ticks_in_state = entry_values[0x70 / 4];
                } else {
                    if (entry_values[0x24 / 4] != -1) {
                        PuffSource *next = new_trail();
                        next->make_from_entry(entry_values[0x24 / 4]);
                        next->set_seen_by(players_seeing());
                        next->place_at(&position, &heading, 1);
                        release(next);
                    }
                    source_state = 3;
                    ticks_in_state = 100000;
                    ticks_to_next = 100000;
                }
                break;
            }
        }
        if (--ticks_to_next <= 0) {
            leave_puff();
            set_ticks_to_next();
        }
    }
    if (source_flags & 4) {
        Puff *before = 0;
        Puff *puff = last_puff;
        while (puff) {
            if (--puff->ticks_left <= 0) {
                Puff *next = puff->previous;
                delete_puff(puff);
                puff = next;
                if (before)
                    before->previous = next;
                else
                    last_puff = next;
            } else {
                before = puff;
                puff = puff->previous;
            }
        }
    } else {
        Puff *before = 0;
        int wind_x = g_current_level->weather_move_x;
        int wind_y = g_current_level->weather_move_y;
        int rise = entry_values[0x7c / 4];
        Puff *puff = last_puff;
        while (puff) {
            if (--puff->ticks_left <= 0) {
                Puff *next = puff->previous;
                delete_puff(puff);
                puff = next;
                if (before)
                    before->previous = next;
                else
                    last_puff = next;
            } else {
                if (!(source_flags & 4)) {
                    WORD y = puff->place.y;
                    WORD x = puff->place.x;
                    BYTE across = g_random_bytes[y & 0xff] & 4;
                    BYTE down = g_random_bytes[x & 0xff] & 4;
                    puff->place.x = across + x + wind_x - 2;
                    puff->place.y = down + y + wind_y - 2;
                    puff->place.z += rise;
                }
                before = puff;
                puff = puff->previous;
            }
        }
    }
    if (!last_puff && source_state == 3) {
        leave_map(0);
        return 0;
    }
    return 1;
}

void PuffSource::leave_puff()
{
    Puff *puff = new_puff();
    int which = (last_mesh_index + 1) % 3;
    last_mesh_index = which;
    puff->set_mesh(puff_meshes[which]);
    int ticks = entry_values[0x60 / 4 + which];
    puff->ticks_left = puff->ticks = ticks;
    int heading = source_flags & 0x10 ? this->heading : 0;
    WORD x = position.x;
    int z = position.z;
    int y = position.y;
    puff->place.x = x;
    puff->place.y = y;
    puff->place.z = z;
    puff->direction = heading;
    puff->previous = last_puff;
    last_puff = puff;
    last_puff_place.copy(position);
}

void PuffSource::set_ticks_to_next()
{
    if (source_state == 1)
        ticks_to_next = entry_values[0x6c / 4];
    else if (source_state == 0)
        ticks_to_next = ticks_in_state / 2 + entry_values[0x6c / 4];
    else if (source_state == 2)
        ticks_to_next = (entry_values[0x78 / 4] - ticks_in_state) / 2 + entry_values[0x6c / 4];
    else
        ticks_to_next = 0x7fffffff;
}

void PuffSource::follow(MapObject *object)
{
    hold(followed, object);
    if (source_flags & 8) {
        followed_place.copy(followed->position);
        if (source_flags & 0x10) {
            angle_from_followed = angle_to(followed_place.x, followed_place.y, position.x,
                                           position.y) - followed->heading;
            int y = size(followed_place.y - position.y);
            int x = size(followed_place.x - position.x);
            distance_from_followed = distance(x, y);
            height_above_followed = position.z - followed_place.z;
        }
    }
}

void PuffSource::move_to(const Position *position, int leaves_none)
{
    place_at(position, &heading, 3);
    if (leaves_none)
        return;
    int z = size(this->position.z - last_puff_place.z);
    int y = size(this->position.y - last_puff_place.y);
    int x = size(this->position.x - last_puff_place.x);
    if (distance(x, y, z) > (int)entry_values[0x80 / 4]) {
        leave_puff();
        set_ticks_to_next();
    }
}

void PuffSource::use_second_state()
{
    source_flags |= 1;
}

void PuffSource::keep_puffs_in_place()
{
    source_flags |= 4;
}

void PuffSource::show_to_seers_of_followed()
{
    source_flags |= 0x20;
}

void PuffSource::go_with_followed()
{
    source_flags |= 0x28;
}

void PuffSource::turn_with_followed()
{
    source_flags |= 0x38;
}

void PuffSource::go_on()
{
    if (source_state == 0) {
        source_state = 4;
        source_flags |= 2;
        return;
    }
    source_state = 2;
    ticks_in_state = entry_values[0x78 / 4];
    source_flags |= 2;
}

void PuffSource::begin_again()
{
    source_state = 0;
    source_flags &= ~2;
    ticks_in_state = entry_values[0x70 / 4];
    set_ticks_to_next();
}

void PuffSource::end_with_last_puff()
{
    finish();
}

void PuffSource::leave_ground_mark()
{
    unsigned entry = entry_values[0x2c / 4];
    if (entry != -1 && mark_entry_at(entry, &position, &entry)) {
        GroundMark *mark = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry);
        mark->set_seen_by(players_seeing());
        mark->place_at(&position, &heading, 1);
        mark->mark_cell();
        release(mark);
    }
}

// --- a unit shown as marked --------------------------------------------------------

MarkedUnit *MarkedUnit::construct()
{
    CActive::construct();
    set_vftable(this, &vftable);
    return this;
}

MarkedUnit *MarkedUnit::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int MarkedUnit::own_put_at_tile(int x, int y, int z, int facing, int how)
{
    PlacedObject::own_put_at_tile(x, y, z, facing, how);
    show_on_tile(0x50, x, y, z, 1);
    settle_on_ground(&position, &heading, 1, 0);
    return 1;
}

void MarkedUnit::own_leave_map(int how)
{
    show_on_tile(0x50, high_byte(position.x), high_byte(position.y), position.z >> 13, 0);
    CActive::own_leave_map(how);
}

void MarkedUnit::own_show_on_tiles(int shown)
{
    show_on_tile(0x50, high_byte(position.x), high_byte(position.y), position.z >> 13, shown);
}

// --- what goes off as one comes near-----------------------------------------------

WatchingScenery *WatchingScenery::construct()
{
    Scenery::construct();
    set_vftable(this, &vftable);
    ticks_to_look = 10;
    return this;
}

WatchingScenery *WatchingScenery::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    Scenery::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void WatchingScenery::destruct()
{
    set_vftable(this, &vftable);
    Scenery::destruct();
}

int WatchingScenery::own_read(Stream *stream)
{
    if (!Scenery::own_read(stream))
        return 0;
    read_value(stream, ticks_to_look);
    return 1;
}

int WatchingScenery::own_write(Stream *stream)
{
    if (!Scenery::own_write(stream))
        return 0;
    write_value(stream, ticks_to_look);
    return 1;
}

// Shown on its tile, or on its footprint's (GeometryMesh::turn_footprint's: the cells from bit
// 15, its own tile's row and column in it at bits 28 and 30); gone (0) only
// where nothing stands and, on the surface, the ground isn't of kind 5
void WatchingScenery::own_set_footprint_tiles(int what, unsigned x, unsigned y, unsigned layer,
                                              unsigned facing)
{
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(position.x);
        y = high_byte(position.y);
        layer = position.z >> 13;
    }
    BYTE shown = shown_kind();
    if (is_one_tile) {
        if (what == 0)
            show_on_tile(shown, x, y, layer, 0);
        else
            show_on_tile(shown, x, y, layer, 1);
        return;
    }
    if (facing == -1)
        facing = heading;
    int cell = 0x8000;
    DWORD footprint = footprint_at(facing);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    if (what == 0) {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell) {
                    int tile_y = row - top + y;
                    int tile_x = column - left + x;
                    DWORD tile = g_tiles[tile_y][tile_x];
                    if (!(tile >> (layer * 3 + 12) & 7)) {
                        int ground = tile & 0xf;
                        if (layer || ground != 5)
                            show_on_tile(shown, tile_x, tile_y, layer, 0);
                    }
                }
                cell >>= 1;
            }
    } else {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell)
                    show_on_tile(shown, column - left + x, row - top + y, layer, 1);
                cell >>= 1;
            }
    }
}

int WatchingScenery::own_tick(int bits)
{
    if (ticks_to_look-- == 0) {
        int x = high_byte(position.x);
        int y = high_byte(position.y);
        int layer = position.z >> 13;
        ticks_to_look = 10;
        if (g_tiles[y][x] >> (layer * 3 + 12) & 7) {
            CActive *found = 0;
            if (find_near(x, y, layer, &found)) {
                int result = destroy_object(found);
                let_go(found);
                return result;
            }
            ticks_to_look >>= 1;
            let_go(found);
        }
    }
    return 1;
}

int WatchingScenery::destroy_object(CActive *object)
{
    tell_and_destroy(0, 0);
    return 0;
}

int WatchingScenery::find_near(int x, int y, unsigned layer, CActive **found)
{
    CActive *object = 0;
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int index = -1;
    while (List<ByDeleting>::next_live(cell, index)) {
        CActive *old = object;
        object = ((MapObject *)cell->elements[index])->vehicle();
        if (object)
            ++object->references;
        release(old);
        if (object != (CActive *)(MapObject *)this && object->can_be_hit()
            && (!object->is_wall() || object->is_flier_down())
            && object->position.layer() == layer) {
            if (object->is_one_tile) {
                Position position(object->position.x, object->position.y,
                                  object->position.z);
                int far_y = size(position.y - this->position.y);
                int far_x = size(position.x - this->position.x);
                if (distance(far_x, far_y) <= 0xc0) {
                    hold(*found, object);
                    release(object);
                    return 1;
                }
            } else if (object->footprint_bits_at(x, y, layer)) {
                hold(*found, object);
                release(object);
                return 1;
            }
        }
    }
    clear(*found, g_null_object_watching);
    release(object);
    return 0;
}

// --- the change of a weapon ------------------------------------------------

WeaponChange *WeaponChange::construct()
{
    Mount::construct();
    set_vftable(this, &vftable);
    change_state = -1;
    unit_place = 0;
    changed_parts = 0;
    weapon_entry = -1;
    second_weapon_entry = -1;
    ticks_in_first_state = 0;
    return this;
}

WeaponChange *WeaponChange::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int WeaponChange::own_read(Stream *stream)
{
    if (!Mount::own_read(stream))
        return 0;
    read_value(stream, change_state);
    read_value(stream, unit_place);
    read_value(stream, changed_parts);
    read_entry_id(stream, &weapon_entry);
    read_entry_id(stream, &second_weapon_entry);
    read_value(stream, ticks_in_first_state);
    return 1;
}

int WeaponChange::own_write(Stream *stream)
{
    if (!Mount::own_write(stream))
        return 0;
    write_value(stream, change_state);
    write_value(stream, unit_place);
    write_value(stream, changed_parts);
    write_entry_id(stream, weapon_entry);
    write_entry_id(stream, second_weapon_entry);
    write_value(stream, ticks_in_first_state);
    return 1;
}

// A frame of its mesh's third animation shown, unless it hasn't that many
static __forceinline void show_frame(MapObject *object, int frame)
{
    if (frame < object->mesh->frames(2))
        object->animation_frames[2] = (BYTE)frame;
}

// An entry's value 0x14 by its id
static __forceinline int time_of(int id)
{
    return g_parameters.groups.elements[id >> 16].entries[id & 0xffff].values[5].word;
}

void WeaponChange::put_on_unit(CActive *unit, int which, int place, int entry, int other)
{
    MapObject *on = 0;
    unit_place = place;
    changed_parts = which;
    weapon_entry = entry;
    second_weapon_entry = other;
    show_frame(this, 0);
    make_sounds_once(2);
    change_state = 0;
    ticks_in_first_state = 0;
    if (weapon_entry != -1)
        ticks_in_first_state = time_of(weapon_entry);
    if (second_weapon_entry != -1)
        ticks_in_first_state += time_of(second_weapon_entry);
    if (unit->child(place)) {
        hold(on, unit->child(place));
        unit->remove_child(on, place);
    }
    unit->put_child(this, place, 0);
    set_up(-1);
    if (on)
        put_child(on, -1, 0);
    MapObject *owner = mounted_on;
    owner_part()->object_changed(static_cast<CActive *>(owner), 1);
    release(on);
}

void WeaponChange::own_place_of_part(MapObject *part, BYTE *direction, BYTE *angle)
{
    parent->place_of_part(this, direction, angle);
}

void WeaponChange::own_position_of_part(MapObject *part, Position *position)
{
    parent->position_of_part(this, position);
}

int WeaponChange::own_tick(int bits)
{
    switch (change_state) {
    case 0: {
        int frame = animation_frames[2] + 1;
        if (frame > mesh->frames(2) / 2) {
            change_state = 1;
            break;
        }
        show_frame(this, frame);
        break;
    }
    case 1:
        if (ticks_in_first_state-- > 0)
            break;
        make_sounds_once(4);
        change_state = 2;
        if ((changed_parts & 1) && (changed_parts & 2)) {
            BYTE number = (BYTE)static_cast<CActive *>(mounted_on)->number_of_weapon(this);
            MapObject *old = child(0);
            if (old)
                remove_child(old, -1);
            MapObject *weapon = (MapObject *)make_map_object(weapon_entry, 0, 0);
            put_child(weapon, -1, 0);
            weapon->set_up(number);
            MapObject *second = (MapObject *)make_map_object(second_weapon_entry, 0, 0);
            weapon->put_child(second, -1, 0);
            second->set_up(number + 1);
            release(second);
            release(weapon);
        } else if (changed_parts & 1) {
            MapObject *second = 0;
            MapObject *old = child(0);
            if (old) {
                if (old->child(0)) {
                    second = old->child(0);
                    if (second)
                        ++second->references;
                }
                remove_child(old, -1);
            }
            MapObject *weapon = (MapObject *)make_map_object(weapon_entry, 0, 0);
            put_child(weapon, -1, 0);
            weapon->set_up(static_cast<CActive *>(mounted_on)->number_of_weapon(this));
            if (second) {
                const DWORD *fits = second->entry_values;
                const DWORD *takes = weapon->entry_values;
                if (masks_match(takes[0x40 / 4], fits[0x3c / 4]))
                    weapon->put_child(second, -1, 0);
            }
            release(weapon);
            release(second);
        } else if (changed_parts & 2) {
            MapObject *on = child(0);
            if (on) {
                if (on->child(0))
                    on->remove_child(on->child(0), -1);
#ifdef PORT                                 // only taken off: the original makes an object of entry -1, and crashes
                if (weapon_entry == -1)
                    break;
#endif
                MapObject *second = (MapObject *)make_map_object(weapon_entry, 0, 0);
                on->put_child(second, -1, 0);
                second->set_up(static_cast<CActive *>(mounted_on)->number_of_weapon(this) + 1);
                release(second);
            }
        } else {
            MapObject *old = child(0);
            if (old)
                remove_child(old, -1);
        }
        break;
    case 2: {
        int frame = animation_frames[2] + 1;
        if (frame < mesh->frames(2)) {
            show_frame(this, frame);
            break;
        }
        MapObject *self = this;
        if (self)
            ++self->references;
        if (mounted_on)
            static_cast<CActive *>(mounted_on)->set_changed();
        MapObject *weapon = child(0);
        if (weapon) {
            ++weapon->references;
            remove_child(weapon, -1);
            MapObject *on = parent;
            if (on)
                ++on->references;
            on->remove_child(this, unit_place);
            on->put_child(weapon, unit_place, 0);
            release(on);
        } else {
            MapObject *on = parent;
            if (on)
                ++on->references;
            on->remove_child(this, unit_place);
            release(on);
        }
        MapObject *owner = mounted_on;
        owner_part()->object_changed(static_cast<CActive *>(owner), 2);
        release(weapon);
        release(self);
        return 0;
    }
    }
    return 1;
}
