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

// The null references, in .rdata: each class has its own
static CountedObject *const DAT_007367cc = 0;
static CountedObject *const DAT_00737df4 = 0;

// The pools (src/pool.cpp)
extern "C" void __stdcall FUN_004607b0(void *object);
extern "C" void *__stdcall FUN_004608d0(unsigned size);
extern "C" void __stdcall FUN_00460a10(void *object);

// An entry for a mark at a point (src/objects.cpp)
extern "C" int __stdcall FUN_0045f480(unsigned entry, const Position *position,
                                      unsigned *chosen);

// The sines and cosines, by 256ths of a turn, and 256 of the renderer's
// random numbers, a byte each
extern "C" float g_cosines[256];
extern "C" float g_sines[256];
extern "C" BYTE DAT_00a672fc[256];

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
    *at = (int)lrintf(value);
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

// --- 0x7367d0: the puffs ----------------------------------------------------

static __forceinline Puff *new_puff()
{
    Puff *puff = (Puff *)FUN_004608d0(sizeof(Puff));
    if (puff) {
        puff->mesh = 0;
        puff->place.z = 0;
        puff->place.y = 0;
        puff->place.x = 0;
        puff->direction = 0;
        puff->field_7 = 0;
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
        FUN_00460a10(puff);
    }
}

static __forceinline PuffSource *new_trail()
{
    PuffSource *trail = (PuffSource *)allocate_effect(sizeof(PuffSource));
    return trail ? trail->construct() : 0;
}

PuffSource *PuffSource::construct()
{
    TimedEffect::construct();
    clear(field_84);
    field_8c = 0;
    clear(field_94);
    for (int i = 0; i < 3; i++)
        field_a0[i] = 0;
    field_70 = 0;
    field_90 = 0;
    set_vftable(this, &vftable);
    return this;
}

PuffSource *PuffSource::FUN_00544fc0(unsigned flags)
{
    set_vftable(this, &vftable);
    while (field_70) {
        Puff *next = field_70->previous;
        delete_puff(field_70);
        field_70 = next;
    }
    Mesh **mesh = &field_a0[3];
    int count = 3;
    do {
        --mesh;
        if (*mesh)
            (*mesh)->release_reference();
    } while (--count);
    let_go(field_8c);
    destruct();
    if (flags & 1)
        FUN_004607b0(this);
    return this;
}

int PuffSource::FUN_00545070(unsigned entry)
{
    if (!FUN_0045c330(entry))
        return 0;
    field_74 = 0;
    field_78 = 0;
    field_7c = entry_values[0x70 / 4];
    field_80 = 0;
    field_6c = 2;
    for (int i = 0; i < 3; i++)
        set_mesh(field_a0[i], load_mesh(WORD_ADDRESS(const char *, entry_values[0x54 / 4 + i])));
    return 1;
}

void PuffSource::FUN_00545110()
{
    clear(field_8c, DAT_007367cc);
    MapObject::FUN_004a7da0();
}

// A puff read: its mesh the one of its owner's it had, its link the address
// of the one before it as it was, which only says whether there's one
static __forceinline void read_puff(Stream *stream, PuffSource *owner, Puff *puff)
{
    read_value(stream, puff->place.x);
    read_value(stream, puff->place.y);
    read_value(stream, puff->place.z);
    read_value(stream, puff->direction);
    read_value(stream, puff->field_7);
    puff->set_mesh(owner->field_a0[puff->field_7]);
    read_value(stream, puff->ticks_left);
    read_value(stream, puff->ticks);
    int more;
    read_value(stream, more);
    puff->previous = (Puff *)(size_t)more;
}

int PuffSource::FUN_00545160(Stream *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    for (int i = 0; i < 3; i++)
        set_mesh(field_a0[i], load_mesh(WORD_ADDRESS(const char *, entry_values[0x54 / 4 + i])));
    int more;
    read_value(stream, more);
    field_70 = (Puff *)(size_t)more;
    if (more) {
        Puff *first = new_puff();
        field_70 = first;
        read_puff(stream, this, first);
        Puff *last = field_70;
        while (last->previous) {
            Puff *puff = new_puff();
            read_puff(stream, this, puff);
            last->previous = puff;
            last = puff;
        }
    }
    read_value(stream, field_74);
    read_value(stream, field_78);
    read_value(stream, field_7c);
    read_value(stream, field_80);
    if (!field_84.read(stream))
        stream->status = STATUS_MISUSE;
    let_go(field_8c);
    field_8c = 0;
    stream->read_object((CountedObject **)&field_8c);
    read_value(stream, field_90);
    if (!field_94.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_9a);
    read_value(stream, field_9c);
    read_value(stream, field_9e);
    return 1;
}

int PuffSource::FUN_005454d0(Stream *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_value(stream, SAVED_LINK(field_70));
    for (Puff *puff = field_70; puff; puff = puff->previous) {
        write_value(stream, puff->place.x);
        write_value(stream, puff->place.y);
        write_value(stream, puff->place.z);
        write_value(stream, puff->direction);
        write_value(stream, puff->field_7);
        write_value(stream, puff->ticks_left);
        write_value(stream, puff->ticks);
        write_value(stream, SAVED_LINK(puff->previous));
    }
    write_value(stream, field_74);
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_80);
    if (!field_84.write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(field_8c);
    write_value(stream, field_90);
    if (!field_94.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, field_9a);
    write_value(stream, field_9c);
    write_value(stream, field_9e);
    return 1;
}

void PuffSource::FUN_005456e0(int a)
{
    if ((field_74 & 0x20) && field_8c)
        seen_by = field_8c->FUN_00477df0();
}

// A tick: moved with what it follows, its state, and its puffs, which the
// wind takes
int PuffSource::FUN_00545710(int a)
{
    if (field_8c) {
        if ((field_8c->flags & 2) && (field_8c->flags & 4)) {
            BYTE bits = field_74;
            if (bits & 8) {
                Position now(field_8c->position.x, field_8c->position.y,
                             field_8c->position.z);
                if (now.x != field_94.x || now.y != field_94.y
                    || now.z != field_94.z
                    || ((bits & 0x10) && field_8c->heading != heading)) {
                    if (bits & 0x10) {
                        Position position(0, 0, 0);
                        Angles angles;
                        angles.heading = 0;
                        angles.field_1 = 0;
                        angles.field_2 = 0;
                        BYTE angle = field_9a + field_8c->heading;
                        int x;
                        int y;
                        nearest(sine(angle) * field_9c, &x);
                        nearest(cosine(angle) * field_9c, &y);
                        position.x = x + now.x;
                        position.y = now.y - y;
                        position.z = field_9e + now.z;
                        angles.heading = field_8c->heading;
                        angles.field_1 = field_2b;
                        place_at(&position, &angles.heading, 3);
                        field_94.copy(now);
                    } else {
                        Angles angles;
                        angles.heading = heading;
                        angles.field_1 = field_2b;
                        angles.field_2 = field_2c;
                        Position position(this->position.x - field_94.x + now.x,
                                          this->position.y - field_94.y + now.y,
                                          this->position.z - field_94.z + now.z);
                        place_at(&position, &angles.heading, 3);
                        field_94.copy(now);
                    }
                }
            }
        } else {
            clear(field_8c, DAT_007367cc);
            finish();
        }
    }
    if (field_78 != 4) {
        if (--field_7c <= 0) {
            switch (field_78) {
            case 0:
                field_78 = 1;
                field_7c = entry_values[0x74 / 4];
                FUN_005461d0();
                break;
            case 1:
                field_78 = 2;
                field_7c = entry_values[0x78 / 4];
                break;
            case 2:
                if (field_74 & 2) {
                    field_78 = 4;
                    if (field_80 <= 1)
                        field_80 = 2;
                } else if (field_74 & 1) {
                    field_78 = 0;
                    field_7c = entry_values[0x70 / 4];
                } else {
                    if (entry_values[0x24 / 4] != -1) {
                        PuffSource *next = new_trail();
                        next->make_from_entry(entry_values[0x24 / 4]);
                        next->set_seen_by(FUN_00477df0());
                        next->place_at(&position, &heading, 1);
                        release(next);
                    }
                    field_78 = 3;
                    field_7c = 100000;
                    field_80 = 100000;
                }
                break;
            }
        }
        if (--field_80 <= 0) {
            FUN_00545c30();
            FUN_00545d10();
        }
    }
    if (field_74 & 4) {
        Puff *before = 0;
        Puff *puff = field_70;
        while (puff) {
            if (--puff->ticks_left <= 0) {
                Puff *next = puff->previous;
                delete_puff(puff);
                puff = next;
                if (before)
                    before->previous = next;
                else
                    field_70 = next;
            } else {
                before = puff;
                puff = puff->previous;
            }
        }
    } else {
        Puff *before = 0;
        int wind_x = g_current_level->field_fc;
        int wind_y = g_current_level->field_100;
        int rise = entry_values[0x7c / 4];
        Puff *puff = field_70;
        while (puff) {
            if (--puff->ticks_left <= 0) {
                Puff *next = puff->previous;
                delete_puff(puff);
                puff = next;
                if (before)
                    before->previous = next;
                else
                    field_70 = next;
            } else {
                if (!(field_74 & 4)) {
                    WORD y = puff->place.y;
                    WORD x = puff->place.x;
                    BYTE across = DAT_00a672fc[y & 0xff] & 4;
                    BYTE down = DAT_00a672fc[x & 0xff] & 4;
                    puff->place.x = across + x + wind_x - 2;
                    puff->place.y = down + y + wind_y - 2;
                    puff->place.z += rise;
                }
                before = puff;
                puff = puff->previous;
            }
        }
    }
    if (!field_70 && field_78 == 3) {
        FUN_00476a20(0);
        return 0;
    }
    return 1;
}

void PuffSource::FUN_00545c30()
{
    Puff *puff = new_puff();
    int which = (field_90 + 1) % 3;
    field_90 = which;
    puff->set_mesh(field_a0[which]);
    int ticks = entry_values[0x60 / 4 + which];
    puff->ticks_left = puff->ticks = ticks;
    int heading = field_74 & 0x10 ? this->heading : 0;
    WORD x = position.x;
    int z = position.z;
    int y = position.y;
    puff->place.x = x;
    puff->place.y = y;
    puff->place.z = z;
    puff->direction = heading;
    puff->previous = field_70;
    field_70 = puff;
    field_84.copy(position);
}

void PuffSource::FUN_00545d10()
{
    if (field_78 == 1)
        field_80 = entry_values[0x6c / 4];
    else if (field_78 == 0)
        field_80 = field_7c / 2 + entry_values[0x6c / 4];
    else if (field_78 == 2)
        field_80 = (entry_values[0x78 / 4] - field_7c) / 2 + entry_values[0x6c / 4];
    else
        field_80 = 0x7fffffff;
}

void PuffSource::FUN_00545d80(MapObject *object)
{
    hold(field_8c, object);
    if (field_74 & 8) {
        field_94.copy(field_8c->position);
        if (field_74 & 0x10) {
            field_9a = angle_to(field_94.x, field_94.y, position.x,
                                position.y) - field_8c->heading;
            int y = size(field_94.y - position.y);
            int x = size(field_94.x - position.x);
            field_9c = distance(x, y);
            field_9e = position.z - field_94.z;
        }
    }
}

void PuffSource::FUN_00545fb0(const Position *position, int a)
{
    place_at(position, &heading, 3);
    if (a)
        return;
    int z = size(this->position.z - field_84.z);
    int y = size(this->position.y - field_84.y);
    int x = size(this->position.x - field_84.x);
    if (distance(x, y, z) > (int)entry_values[0x80 / 4]) {
        FUN_00545c30();
        FUN_00545d10();
    }
}

void PuffSource::FUN_005460e0()
{
    field_74 |= 1;
}

void PuffSource::FUN_005460f0()
{
    field_74 |= 4;
}

void PuffSource::FUN_00546100()
{
    field_74 |= 0x20;
}

void PuffSource::FUN_00546110()
{
    field_74 |= 0x28;
}

void PuffSource::FUN_00546120()
{
    field_74 |= 0x38;
}

void PuffSource::FUN_00546130()
{
    if (field_78 == 0) {
        field_78 = 4;
        field_74 |= 2;
        return;
    }
    field_78 = 2;
    field_7c = entry_values[0x78 / 4];
    field_74 |= 2;
}

void PuffSource::FUN_00546170()
{
    field_78 = 0;
    field_74 &= ~2;
    field_7c = entry_values[0x70 / 4];
    FUN_00545d10();
}

void PuffSource::FUN_005461a0()
{
    finish();
}

void PuffSource::FUN_005461d0()
{
    unsigned entry = entry_values[0x2c / 4];
    if (entry != -1 && FUN_0045f480(entry, &position, &entry)) {
        GroundMark *mark = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry);
        mark->set_seen_by(FUN_00477df0());
        mark->place_at(&position, &heading, 1);
        mark->FUN_0045ebd0();
        release(mark);
    }
}

// --- 0x736cf8 ---------------------------------------------------------------

Class_00736cf8 *Class_00736cf8::construct()
{
    CActive::construct();
    set_vftable(this, &vftable);
    return this;
}

Class_00736cf8 *Class_00736cf8::FUN_005462a0(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_00736cf8::FUN_005462d0(int x, int y, int z, int facing, int a)
{
    FUN_005466c0(x, y, z, facing, a);
    FUN_00547ad0(0x50, x, y, z, 1);
    settle_on_ground(&position, &heading, 1, 0);
    return 1;
}

void Class_00736cf8::FUN_00546330(int a)
{
    FUN_00547ad0(0x50, high_byte(position.x), high_byte(position.y), position.z >> 13, 0);
    FUN_0040d610(a);
}

void Class_00736cf8::FUN_00546370(int a)
{
    FUN_00547ad0(0x50, high_byte(position.x), high_byte(position.y), position.z >> 13, a);
}

// --- 0x737df8 ---------------------------------------------------------------

Class_00737df8 *Class_00737df8::construct()
{
    Scenery::construct();
    set_vftable(this, &vftable);
    field_6c = 10;
    return this;
}

Class_00737df8 *Class_00737df8::FUN_0054fb10(unsigned flags)
{
    set_vftable(this, &vftable);
    Scenery::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void Class_00737df8::destruct()
{
    set_vftable(this, &vftable);
    Scenery::destruct();
}

int Class_00737df8::FUN_0054fb50(Stream *stream)
{
    if (!FUN_004bdb40(stream))
        return 0;
    read_value(stream, field_6c);
    return 1;
}

int Class_00737df8::FUN_0054fb90(Stream *stream)
{
    if (!FUN_004bdb80(stream))
        return 0;
    write_value(stream, field_6c);
    return 1;
}

// Shown on its tile, or on its footprint's (0x607220's: the cells from bit
// 15, its own tile's row and column in it at bits 28 and 30); gone (0) only
// where nothing stands and, on the surface, the ground isn't of kind 5
void Class_00737df8::FUN_0054fbd0(int what, unsigned x, unsigned y, unsigned layer,
                                  unsigned facing)
{
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(position.x);
        y = high_byte(position.y);
        layer = position.z >> 13;
    }
    BYTE shown = FUN_004be030();
    if (field_54) {
        if (what == 0)
            FUN_00547ad0(shown, x, y, layer, 0);
        else
            FUN_00547ad0(shown, x, y, layer, 1);
        return;
    }
    if (facing == -1)
        facing = heading;
    int cell = 0x8000;
    DWORD footprint = FUN_00546c20(facing);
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
                            FUN_00547ad0(shown, tile_x, tile_y, layer, 0);
                    }
                }
                cell >>= 1;
            }
    } else {
        for (int row = 0; row < 4; row++)
            for (int column = 0; column < 4; column++) {
                if (footprint & cell)
                    FUN_00547ad0(shown, column - left + x, row - top + y, layer, 1);
                cell >>= 1;
            }
    }
}

int Class_00737df8::FUN_0054fdb0(int a)
{
    if (field_6c-- == 0) {
        int x = high_byte(position.x);
        int y = high_byte(position.y);
        int layer = position.z >> 13;
        field_6c = 10;
        if (g_tiles[y][x] >> (layer * 3 + 12) & 7) {
            CActive *found = 0;
            if (FUN_0054fec0(x, y, layer, &found)) {
                int result = FUN_0054feb0(found);
                let_go(found);
                return result;
            }
            field_6c >>= 1;
            let_go(found);
        }
    }
    return 1;
}

int Class_00737df8::FUN_0054feb0(CActive *object)
{
    FUN_004778d0(0, 0);
    return 0;
}

int Class_00737df8::FUN_0054fec0(int x, int y, unsigned layer, CActive **found)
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
        if (object != (CActive *)(MapObject *)this && object->FUN_00546c50_s302()
            && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
            && object->position.layer() == layer) {
            if (object->field_54) {
                Position position(object->position.x, object->position.y,
                                  object->position.z);
                int far_y = size(position.y - this->position.y);
                int far_x = size(position.x - this->position.x);
                if (distance(far_x, far_y) <= 0xc0) {
                    hold(*found, object);
                    release(object);
                    return 1;
                }
            } else if (object->FUN_005487b0(x, y, layer)) {
                hold(*found, object);
                release(object);
                return 1;
            }
        }
    }
    clear(*found, DAT_00737df4);
    release(object);
    return 0;
}

// --- 0x73832c: the change of a weapon ---------------------------------------

Class_0073832c *Class_0073832c::construct()
{
    Class_0072f50c::construct();
    set_vftable(this, &vftable);
    field_68 = -1;
    field_6c = 0;
    field_70 = 0;
    field_74 = -1;
    field_78 = -1;
    field_7c = 0;
    return this;
}

Class_0073832c *Class_0073832c::FUN_005507d0(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0073832c::FUN_00550800(Stream *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_70);
    read_entry_id(stream, &field_74);
    read_entry_id(stream, &field_78);
    read_value(stream, field_7c);
    return 1;
}

int Class_0073832c::FUN_00550880(Stream *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_70);
    write_entry_id(stream, field_74);
    write_entry_id(stream, field_78);
    write_value(stream, field_7c);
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

void Class_0073832c::FUN_00550db0(CActive *unit, int which, int place, int entry, int other)
{
    MapObject *on = 0;
    field_6c = place;
    field_70 = which;
    field_74 = entry;
    field_78 = other;
    show_frame(this, 0);
    set_timed_flags(2);
    field_68 = 0;
    field_7c = 0;
    if (field_74 != -1)
        field_7c = time_of(field_74);
    if (field_78 != -1)
        field_7c += time_of(field_78);
    if (unit->child(place)) {
        hold(on, unit->child(place));
        unit->FUN_00630160(on, place);
    }
    unit->FUN_00667c90(this, place, 0);
    FUN_00547ac0(-1);
    if (on)
        FUN_00667c90(on, -1, 0);
    MapObject *owner = mounted_on;
    FUN_0045e630()->FUN_004cdbb0(static_cast<CActive *>(owner), 1);
    release(on);
}

void Class_0073832c::FUN_00551060(MapObject *part, BYTE *a, BYTE *b)
{
    parent->FUN_004c62b0(this, a, b);
}

void Class_0073832c::FUN_00551080(MapObject *part, Position *position)
{
    parent->FUN_005e4480_s31(this, position);
}

int Class_0073832c::FUN_00550920(int a)
{
    switch (field_68) {
    case 0: {
        int frame = animation_frames[2] + 1;
        if (frame > mesh->frames(2) / 2) {
            field_68 = 1;
            break;
        }
        show_frame(this, frame);
        break;
    }
    case 1:
        if (field_7c-- > 0)
            break;
        set_timed_flags(4);
        field_68 = 2;
        if ((field_70 & 1) && (field_70 & 2)) {
            BYTE number = (BYTE)static_cast<CActive *>(mounted_on)->FUN_0040d390(this);
            MapObject *old = child(0);
            if (old)
                FUN_00630160(old, -1);
            MapObject *weapon = (MapObject *)make_map_object(field_74, 0, 0);
            FUN_00667c90(weapon, -1, 0);
            weapon->FUN_00547ac0(number);
            MapObject *second = (MapObject *)make_map_object(field_78, 0, 0);
            weapon->FUN_00667c90(second, -1, 0);
            second->FUN_00547ac0(number + 1);
            release(second);
            release(weapon);
        } else if (field_70 & 1) {
            MapObject *second = 0;
            MapObject *old = child(0);
            if (old) {
                if (old->child(0)) {
                    second = old->child(0);
                    if (second)
                        ++second->references;
                }
                FUN_00630160(old, -1);
            }
            MapObject *weapon = (MapObject *)make_map_object(field_74, 0, 0);
            FUN_00667c90(weapon, -1, 0);
            weapon->FUN_00547ac0(static_cast<CActive *>(mounted_on)->FUN_0040d390(this));
            if (second) {
                const DWORD *fits = second->entry_values;
                const DWORD *takes = weapon->entry_values;
                if (masks_match(takes[0x40 / 4], fits[0x3c / 4]))
                    weapon->FUN_00667c90(second, -1, 0);
            }
            release(weapon);
            release(second);
        } else if (field_70 & 2) {
            MapObject *on = child(0);
            if (on) {
                if (on->child(0))
                    on->FUN_00630160(on->child(0), -1);
                MapObject *second = (MapObject *)make_map_object(field_74, 0, 0);
                on->FUN_00667c90(second, -1, 0);
                second->FUN_00547ac0(static_cast<CActive *>(mounted_on)->FUN_0040d390(this) + 1);
                release(second);
            }
        } else {
            MapObject *old = child(0);
            if (old)
                FUN_00630160(old, -1);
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
            FUN_00630160(weapon, -1);
            MapObject *on = parent;
            if (on)
                ++on->references;
            on->FUN_00630160(this, field_6c);
            on->FUN_00667c90(weapon, field_6c, 0);
            release(on);
        } else {
            MapObject *on = parent;
            if (on)
                ++on->references;
            on->FUN_00630160(this, field_6c);
            release(on);
        }
        MapObject *owner = mounted_on;
        FUN_0045e630()->FUN_004cdbb0(static_cast<CActive *>(owner), 2);
        release(weapon);
        release(self);
        return 0;
    }
    }
    return 1;
}
