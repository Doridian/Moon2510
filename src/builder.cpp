// The vehicles that build (Class_0072d2e4, src/builder.h): what a script
// asks of them, their list of points and the frames they're drawn in. The
// step of their work (0x43afb0), what it does to the ground (0x43c4c0 to
// 0x43ea50) and the ways the points are laid (0x440820 to 0x44a200) aren't
// here.
#include <windows.h>
#include <stdlib.h>
#include "builder.h"
#include "building.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "transport.h"

// The null object the builders store in a slot they clear: 0, in .rdata
extern "C" Class_0073d150 *const DAT_0072d2e0;

// By tile: its ground and what stands on it (src/vehicle.cpp), and a byte
// that's 'A' where a tunnel can't be dug
extern "C" DWORD DAT_008dc8a0[256][256];
extern "C" BYTE DAT_007b00a0[256][256];

// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);
// The points from one to another, added to a list
extern "C" void __stdcall FUN_00411ea0(Type_0042cb30 from, Type_0042cb30 to, int width,
                                       Class_0072cd10 *list);
// Room for an effect, from its pool
extern "C" void *__stdcall FUN_00460670(unsigned size);

// Whether a point is one a work can be done at, and the points of a list
extern "C" int __stdcall FUN_0043fc90(int work, int x, int y, int layer,
                                      const Type_004127b0 *position, const RECT *edges, int own,
                                      int any);
extern "C" int __stdcall FUN_0043fae0(int work, Class_0072cd10 *list, const Type_004127b0 *last,
                                      const Type_004127b0 *position, const RECT *edges, int own,
                                      int any);
extern "C" void __stdcall FUN_0043fbe0(int work, Class_0072cd10 *list, Type_0042cb30 from,
                                       Type_0042cb30 to, const Type_004127b0 *position,
                                       const RECT *edges, int own);

// --- the parts of its functions they have inline ----------------------------

// The works by the points they take: along a list on the surface; the two
// that change a tile at a time, by its corners; and those in the tunnels.
// Inline functions compile to other code.
#define ON_SURFACE (field_198 == 2 || field_198 == 3 || field_198 == 4 || field_198 == 9)
#define ON_TILES (field_198 == 5 || field_198 == 6)
#define IN_TUNNELS (field_198 == 7 || field_198 == 8)

static inline int absolute(int x)
{
    return x < 0 ? -x : x;
}

static __forceinline Type_00550230 *values_of(int entry)
{
    return DAT_00767ac0.field_4.field_4[entry >> 16].entry((WORD)entry)->field_18;
}

static __forceinline void end_effect(Class_007367d0 *&slot)
{
    if (slot)
        slot->FUN_005461a0();
    clear(slot, DAT_0072d2e0);
}

static __forceinline void end_effects(Class_0072d2e4 *builder)
{
    end_effect(builder->field_230[0]);
    end_effect(builder->field_230[1]);
}

// A frame of one of its mesh's four animations
static inline void set_frame(Class_00730aec *object, int animation, int frame)
{
    if (frame < object->field_14->frames(animation))
        object->field_3c[animation] = (BYTE)frame;
}

// MFC's RemoveAt for the first of the points
static __forceinline void remove_first(Class_0072cd10 *list)
{
    int move = list->field_8 - 1;
    if (move)
        memcpy(list->field_4, list->field_4 + 1, move * sizeof *list->field_4);
    list->field_8--;
}

// MFC's Add
static __forceinline void add(Class_0072cd10 *list, const Type_004127b0 &point)
{
    int index = list->field_8;
    list->FUN_00416040(index + 1, -1, 1);
    list->field_4[index].copy(point);
}

// Whether it's in the state of the actions 0x19 and 0x1a
static __forceinline int is_working(const Class_0072d2e4 *builder)
{
    return builder->field_f8 == 0x42 || builder->field_f8 == 0x43 || builder->field_f8 == 0x44
        || builder->field_f8 == 0x45 || builder->field_f8 == 0x46;
}

// --- its second array -------------------------------------------------------

int Class_0072d8b0::FUN_0044c290(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        Type_0044c530 element;
        read_value(stream, element.field_0);
        read_value(stream, element.field_1);
        read_value(stream, element.field_2);
        read_value(stream, element.field_3);
        read_value(stream, element.field_4);
        read_value(stream, element.field_8);
        read_value(stream, element.field_c);
        int index = field_8;
        FUN_0044c530(index + 1, -1, 1);
        field_4[index] = element;
    }
    return 1;
}

int Class_0072d8b0::FUN_0044c400(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Type_0044c530 &element = field_4[i];
        write_value(stream, element.field_0);
        write_value(stream, element.field_1);
        write_value(stream, element.field_2);
        write_value(stream, element.field_3);
        write_value(stream, element.field_4);
        write_value(stream, element.field_8);
        write_value(stream, element.field_c);
    }
    return 1;
}

void Class_0072d8b0::FUN_0044c530(int size, int grow, int release)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && release) {
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
    } else if (!field_4) {
        field_4 = (Type_0044c530 *)FUN_006f32e0(size * sizeof *field_4);
        construct_elements(field_4, size);
        field_8 = field_c = size;
    } else if (size <= field_c) {
        if (size > field_8)
            construct_elements(&field_4[field_8], size - field_8);
        field_8 = size;
    } else {
        int step = field_10;
        if (step == 0) {
            step = field_8 / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < field_c + step ? field_c + step : size;
        Type_0044c530 *data = (Type_0044c530 *)FUN_006f32e0(room * sizeof *data);
        memcpy(data, field_4, field_8 * sizeof *data);
        construct_elements(&data[field_8], size - field_8);
        FUN_0071e2bc(field_4);
        field_4 = data;
        field_8 = size;
        field_c = room;
    }
}

// --- made, let go of --------------------------------------------------------

int Class_0072d2e4::FUN_0043a340(int entry)
{
    if (!FUN_004a5ca0(entry))
        return 0;
    if ((values_of(values()->field_c8)[0].word & 0x10101) == 0x10101)
        field_1b8 = 1;
    else
        field_1b8 = 0;
    return 1;
}

void Class_0072d2e4::FUN_0043a3b0()
{
    clear(field_19c, DAT_0072d2e0);
    clear(field_1a0, DAT_0072d2e0);
    clear(field_1f0, DAT_0072d2e0);
    clear(field_1f4, DAT_0072d2e0);
    end_effects(this);
    FUN_004a6ef0();
}

static __forceinline void leave(Class_0072d2e4 *builder, Class_00730aec *&slot,
                                Class_0073a940 *level)
{
    if (slot && slot->FUN_00477690() && slot->FUN_00477690()->FUN_004c82b0() == level) {
        clear(slot, DAT_0072d2e0);
        builder->field_198 = 0;
    }
}

void Class_0072d2e4::FUN_0043a540(Class_0073a940 *level)
{
    FUN_004a6f70(level);
    leave(this, field_19c, level);
    leave(this, field_1a0, level);
    leave(this, field_1f0, level);
    leave(this, field_1f4, level);
}

void Class_0072d2e4::FUN_0043a730(int a)
{
    FUN_0043f8a0();
    FUN_004a6000(a);
}

// Its state read. The facing is read twice, as it's written twice.
int Class_0072d2e4::FUN_0043a750(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_value(stream, field_198);
    read_object(stream, field_19c);
    read_object(stream, field_1a0);
    read_value(stream, field_1a4);
    read_value(stream, field_1a5);
    read_value(stream, field_1a6);
    read_value(stream, field_1a7);
    read_value(stream, field_1a8);
    read_value(stream, field_1a9);
    read_value(stream, field_1aa);
    read_value(stream, field_1ab);
    read_value(stream, field_1ac);
    read_value(stream, field_1b0);
    read_value(stream, field_1b4);
    read_value(stream, field_1a7);
    read_value(stream, field_1b8);
    if (!field_1bc.FUN_00438790(stream))
        stream->field_8 = STATUS_MISUSE;
    read_position(stream, field_1d0);
    read_position(stream, field_1d6);
    if (!field_1dc.FUN_0044c290(stream))
        stream->field_8 = STATUS_MISUSE;
    read_object(stream, field_1f0);
    read_object(stream, field_1f4);
    read_value(stream, field_1f8);
    read_value(stream, field_1fc);
    read_value(stream, field_200);
    read_value(stream, field_204);
    read_value(stream, field_208);
    read_value(stream, field_20c);
    read_value(stream, field_210);
    if (!field_214.FUN_006ffa90(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_224);
    read_value(stream, field_228);
    read_value(stream, field_22c);
    read_value(stream, field_22d);
    for (int i = 0; i < 2; i++)
        read_object(stream, field_230[i]);
    return 1;
}

int Class_0072d2e4::FUN_0043ab20(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    write_value(stream, field_198);
    stream->FUN_006ef0b0(field_19c);
    stream->FUN_006ef0b0(field_1a0);
    write_value(stream, field_1a4);
    write_value(stream, field_1a5);
    write_value(stream, field_1a6);
    write_value(stream, field_1a7);
    write_value(stream, field_1a8);
    write_value(stream, field_1a9);
    write_value(stream, field_1aa);
    write_value(stream, field_1ab);
    write_value(stream, field_1ac);
    write_value(stream, field_1b0);
    write_value(stream, field_1b4);
    write_value(stream, field_1a7);
    write_value(stream, field_1b8);
    if (!field_1bc.FUN_00438870(stream))
        stream->field_8 = STATUS_MISUSE;
    write_position(stream, field_1d0);
    write_position(stream, field_1d6);
    if (!field_1dc.FUN_0044c400(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef0b0(field_1f0);
    stream->FUN_006ef0b0(field_1f4);
    write_value(stream, field_1f8);
    write_value(stream, field_1fc);
    write_value(stream, field_200);
    write_value(stream, field_204);
    write_value(stream, field_208);
    write_value(stream, field_20c);
    write_value(stream, field_210);
    if (!field_214.FUN_006ffaf0(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_224);
    write_value(stream, field_228);
    write_value(stream, field_22c);
    write_value(stream, field_22d);
    for (int i = 0; i < 2; i++)
        stream->FUN_006ef0b0(field_230[i]);
    return 1;
}

void Class_0072d2e4::FUN_0043ae70(int *cursors)
{
    FUN_004a9160(cursors);
}

// Given to a player whose number isn't among its last one's friends, it
// forgets its work
void Class_0072d2e4::FUN_0043ae80(Class_00733b90 *part, int b)
{
    Class_00733b90 *own = FUN_00477690();
    if (!own->is_friend(part))
        FUN_0043bce0(1);
    FUN_004a7e20(part, b);
}

void Class_0072d2e4::FUN_0043aed0()
{
    FUN_004a7db0();
    end_effects(this);
}

void Class_0072d2e4::FUN_0043af70()
{
    Class_0072b6fc::FUN_00411e70();
    if (field_f8 == 0x44
        && (field_198 == 3 || field_198 == 4 || field_198 == 7 || field_198 == 8 || field_198 == 9))
        FUN_0044a350();
}

// Whether it has ground to put right when its work ends: not with a building,
// the work 2, or 5 and 6 without the two at +0x204
#define CHANGES_GROUND                                                                            \
    (!(field_198 == 1 || field_198 == 2                                                           \
       || (field_198 == 5 || field_198 == 6) && !field_204 && !field_208))

// --- its action -------------------------------------------------------------

void Class_0072d2e4::FUN_0043b860()
{
    int action = field_100.field_0;
    if (action >= 0x19 && action <= 0x1a) {
        if (field_f8 == 0 || field_f8 > 0x3e && field_f8 <= 0x47)
            FUN_0043b8b0();
        else
            FUN_004a8980();
    } else {
        if (field_f8 >= 0x3f && field_f8 <= 0x47)
            FUN_0043bce0(0);
        else
            FUN_004a8980();
    }
}

// The two actions, taken up while it's at rest or at work already: over to
// the next step if it's where it can work from, on its way if not
void Class_0072d2e4::FUN_0043b8b0()
{
    Type_00535210 action;
    action.field_10.field_0 = 0;
    action.FUN_0043bc50(field_100);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_0072d2e0);
    switch (action.field_0) {
    case 0x1a:
        if (field_198 >= 2 && field_198 <= 9 && FUN_0049bd90_s288()
            && FUN_0043f570(tile_x(), tile_y(), layer())) {
            FUN_00536610(0);
            if (!is_working(this)) {
                FUN_00535bf0(0x3f);
            } else {
                FUN_0043f8a0();
                if (CHANGES_GROUND)
                    FUN_004778a0(1);
                FUN_0043c240();
                if (field_1c & 0x20)
                    FUN_00477880(0x20);
                FUN_00535bf0(0x46);
            }
        } else if (!is_working(this)) {
            FUN_00536610(1);
            FUN_00535bf0(0);
        } else {
            FUN_0043f8a0();
            if (CHANGES_GROUND)
                FUN_004778a0(1);
            FUN_0043c240();
            FUN_00536610(0);
            if (field_1c & 0x20)
                FUN_00477880(0x20);
            FUN_00535bf0(0x45);
        }
        break;
    case 0x19:
        if (field_198 == 1) {
            int z = layer();
            int y = tile_y();
            int x = tile_x();
            if (field_1a0
                && ((Class_007372b8 *)field_1a0)->FUN_0054a420(field_1a4, field_1a5, field_1a6,
                                                               field_1a7, x, y, z)) {
                FUN_00536610(0);
                if (!is_working(this)) {
                    FUN_00535bf0(0x3f);
                } else {
                    FUN_0043f8a0();
                    FUN_0043c240();
                    if (field_1c & 0x20)
                        FUN_00477880(0x20);
                    FUN_00535bf0(0x46);
                }
            } else if (!is_working(this)) {
                FUN_00536610(1);
                FUN_00535bf0(0);
            } else {
                FUN_0043f8a0();
                FUN_0043c240();
                if (field_1c & 0x20)
                    FUN_00477880(0x20);
                FUN_00536610(0);
                FUN_00535bf0(0x45);
            }
        } else if (!is_working(this)) {
            FUN_00536610(1);
            FUN_00535bf0(0);
        } else {
            FUN_0043f8a0();
            FUN_0043c240();
            if (field_1c & 0x20)
                FUN_00477880(0x20);
            FUN_00536610(0);
            FUN_00535bf0(0x45);
        }
        break;
    }
    let_go(action.field_10.field_0);
}

void Class_0072d2e4::FUN_0043bce0(int all)
{
    switch (field_f8) {
    case 0x3f:
        FUN_00535bf0(0x47);
        break;
    case 0x40:
        FUN_00535bf0(0x41);
        break;
    case 0x42:
    case 0x43:
    case 0x44:
        FUN_0043f8a0();
        if (CHANGES_GROUND)
            FUN_004778a0(1);
        FUN_0043c240();
        if (field_1c & 0x20)
            FUN_00477880(0x20);
        FUN_00535bf0(0x45);
        break;
    case 0x46:
        if (field_1c & 0x20)
            FUN_00477880(0x20);
        FUN_00535bf0(0x45);
        break;
    }
    end_effects(this);
    if (all) {
        field_198 = 0;
        clear(field_19c, DAT_0072d2e0);
        clear(field_1a0, DAT_0072d2e0);
        field_1bc.FUN_00416040(0, -1, 1);
        field_1d0.field_4 = 0;
        field_1d6.field_4 = 0;
        clear(field_1f0, DAT_0072d2e0);
        clear(field_1f4, DAT_0072d2e0);
        field_224 = -1;
        field_1b4 = -1;
        field_204 = 0;
        field_208 = 0;
    }
}

void Class_0072d2e4::FUN_0043bf60()
{
    FUN_004a8f40();
    FUN_0043bce0(1);
}

// The first frame of a pair, and how many there are to the last
#define PLAY(first, last)                                                                         \
    set_frame(this, 2, values()->first);                                                             \
    field_1ac = values()->last - values()->first;                                                 \
    field_1b0 = 1

void Class_0072d2e4::FUN_0043bf80()
{
    switch (field_198) {
    case 1:
    case 2:
        PLAY(field_f4, field_f8);
        break;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            PLAY(field_f4, field_f8);
        } else {
            PLAY(field_124, field_128);
        }
        break;
    case 3:
    case 4:
        PLAY(field_124, field_128);
        break;
    case 7:
    case 8:
    case 9:
        PLAY(field_10c, field_110);
        break;
    }
}

void Class_0072d2e4::FUN_0043c0d0()
{
    switch (field_198) {
    case 1:
    case 2:
        PLAY(field_fc, field_100);
        break;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            PLAY(field_fc, field_100);
        } else {
            FUN_0044a350();
            PLAY(field_12c, field_130);
        }
        break;
    case 3:
    case 4:
        FUN_0044a350();
        PLAY(field_12c, field_130);
        break;
    case 7:
    case 8:
    case 9:
        FUN_0044a350();
        PLAY(field_114, field_118);
        break;
    }
}

void Class_0072d2e4::FUN_0043c240()
{
    int first = 0;
    int last = 0;
    switch (field_198) {
    case 1:
    case 2:
        first = values()->field_104;
        last = values()->field_108;
        break;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            first = values()->field_104;
            last = values()->field_108;
        } else {
            end_effects(this);
            first = values()->field_134;
            last = values()->field_138;
        }
        break;
    case 3:
    case 4:
        end_effects(this);
        first = values()->field_134;
        last = values()->field_138;
        break;
    case 7:
    case 8:
    case 9:
        end_effects(this);
        first = values()->field_11c;
        last = values()->field_120;
        break;
    }
    set_frame(this, 2, first);
    if (first < last) {
        field_1b0 = 1;
        field_1ac = last - first;
    } else {
        field_1b0 = -1;
        field_1ac = first - last;
    }
}

// Whether a tile is right beside a point, and not across a corner
static __forceinline int is_beside(int x, int y, const Type_004127b0 *point)
{
    return absolute(x - point->field_0) == 0 && absolute(y - point->field_2) == 1
        || absolute(x - point->field_0) == 1 && absolute(y - point->field_2) == 0;
}

int Class_0072d2e4::FUN_0043f570(int x, int y, int z)
{
    if (field_198 == 2) {
        if (field_1bc.field_8 <= 0 || z)
            return 0;
        if (!is_beside(x, y, field_1bc.field_4))
            return 0;
        if (field_1b8 == 1 && field_1f0
            && !((Class_0072c744 *)field_1f0)->FUN_0042d460(field_1bc.field_4, x, y))
            return 0;
        return 1;
    }
    if (field_198 == 3 || field_198 == 4 || field_198 == 9) {
        if (field_198 == 3) {
            if (field_1d6.field_4 && x == field_1d6.field_0 && y == field_1d6.field_2)
                return 1;
            if (!field_1bc.field_8)
                return 0;
            if (x == field_1bc.field_4->field_0 && y == field_1bc.field_4->field_2)
                return 0;
            if (absolute(x - field_1bc.field_4->field_0) <= 2
                && absolute(y - field_1bc.field_4->field_2) <= 2)
                return 1;
            return 0;
        }
        if (field_1bc.field_8 <= 0 || z)
            return 0;
        if (x == field_1bc.field_4->field_0 && y == field_1bc.field_4->field_2)
            return 0;
        if (absolute(x - field_1bc.field_4->field_0) <= 1
            && absolute(y - field_1bc.field_4->field_2) <= 1)
            return 1;
        return 0;
    }
    if (ON_TILES) {
        if (z)
            return 0;
        if (field_204 || field_208) {
            if (absolute(x - field_1a8) <= 1 && absolute(y - field_1a9) <= 1)
                return 1;
            return 0;
        }
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return is_beside(x, y, &field_1bc.field_4[field_224]);
        return 0;
    }
    if (IN_TUNNELS) {
        if (z != 1)
            return 0;
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return is_beside(x, y, &field_1bc.field_4[field_224]);
    }
    return 0;
}

static inline void set_rect(RECT &rect, int left, int top, int right, int bottom)
{
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
}

// The ground it was changing, shown as it is: 3 around a point, 4 more, in
// the level's edges
void Class_0072d2e4::FUN_0043f8a0()
{
    RECT edges;
    RECT near_edges;
    RECT tiles;
    switch (field_198) {
    case 3:
        if (field_1bc.field_8 > 0 && field_1b4 >= 0) {
            Type_004127b0 *point = field_1bc.field_4;
            set_rect(tiles, point->field_0 - 3, point->field_2 - 3, point->field_0 + 4,
                     point->field_2 + 4);
            FUN_00477690()->FUN_004c82b0()->FUN_00561180(&tiles, 0);
            FUN_00445750();
        }
        break;
    case 4:
        if (field_1bc.field_8 > 0 && field_1b4 >= 0) {
            edges = FUN_00477690()->FUN_004c82b0()->field_8;
            int x = field_1bc.field_4->field_0;
            int y = field_1bc.field_4->field_2;
            int left = x - 2;
            if (left < edges.left)
                left = edges.left;
            int right = x + 2;
            if (right >= edges.right)
                right = edges.right - 1;
            int top = y - 2;
            if (top < edges.top)
                top = edges.top;
            int bottom = y + 2;
            if (bottom >= edges.bottom)
                bottom = edges.bottom - 1;
            set_rect(near_edges, left - 3, top - 3, right + 4, bottom + 4);
            FUN_00477690()->FUN_004c82b0()->FUN_00561180(&near_edges, 0);
            FUN_00445750();
        }
        break;
    case 5:
    case 6:
        if ((field_204 || field_208) && field_1b4 >= 0)
            FUN_00477690()->FUN_004c82b0()->FUN_00561180(&field_214, 0);
        break;
    }
}

// --- its points -------------------------------------------------------------

void Class_0072d2e4::FUN_0043fa50(Class_0072cd10 *list, int x, int y, int z, int to_x, int to_y,
                                  int to_z)
{
    Type_004127b0 from((WORD)x, (WORD)y, 0);
    Type_004127b0 to((WORD)to_x, (WORD)to_y, 0);
    if (list->field_8 > 0)
        list->field_8 = 0;
    FUN_0043fbe0(field_198, list, by_value(from), by_value(to), &field_28,
                 &FUN_00477690()->FUN_004c82b0()->field_8, 1);
}

static inline int distance(const Type_004127b0 *a, const Type_004127b0 *b)
{
    int y = absolute(a->field_2 - b->field_2);
    int x = absolute(a->field_0 - b->field_0);
    return x < y ? x / 2 + y : y / 2 + x;
}

// The points at a list's start that are no good any more taken off it; the
// first good one is, unless it's the only one, 4 tiles or more from the last
int __stdcall FUN_0043fae0(int work, Class_0072cd10 *list, const Type_004127b0 *last,
                           const Type_004127b0 *position, const RECT *edges, int own, int any)
{
    int layer = own ? position->field_4 >> 13 : 0;
    while (list->field_8) {
        Type_004127b0 *point = list->field_4;
        point->field_4 = (WORD)FUN_0043fc90(work, point->field_0, point->field_2, layer, position,
                                            edges, own, any);
        if (list->field_4->field_4
            && (list->field_8 == 1 || distance(last, list->field_4) >= 4))
            return 1;
        remove_first(list);
    }
    return 0;
}

void __stdcall FUN_0043fbe0(int work, Class_0072cd10 *list, Type_0042cb30 from, Type_0042cb30 to,
                            const Type_004127b0 *position, const RECT *edges, int own)
{
    int layer = own ? position->field_4 >> 13 : 0;
    FUN_00411ea0(from, to, work == 9 ? 2 : 1, list);
    int count = list->field_8;
    for (int i = 0; i < count; i++) {
        Type_004127b0 *point = &list->field_4[i];
        point->field_4 = (WORD)FUN_0043fc90(work, point->field_0, point->field_2, layer, position,
                                            edges, own, 0);
    }
}

static inline int kind(DWORD cell)
{
    return cell & 15;
}

int __stdcall FUN_0043fc90(int work, int x, int y, int layer, const Type_004127b0 *position,
                           const RECT *edges, int own, int any)
{
    DWORD cell;
    if (!(any && work == 3
          || (cell = DAT_008dc8a0[y][x], (WORD)DAT_0073a890 & 1 << ground(cell, layer))
              && (layer || kind(cell) != 6))) {
        if (work != 4 || layer || kind(cell) != 11 && kind(cell) != 12)
            return 0;
    } else {
        if (work == 2 && FUN_0042a240(x, y, layer, edges))
            return 0;
    }
    if ((DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7) == 0
        && (layer || kind(DAT_008dc8a0[y][x]) != 5))
        return 1;
    if (own && x == position->field_0 >> 8 && y == position->field_2 >> 8)
        return 1;
    return 0;
}

int Class_0072d2e4::FUN_0044a2c0(Type_004127b0 *out)
{
    int index = current();
    if (index == -1 || index >= field_1bc.field_8)
        return 0;
    out->copy(field_1bc.field_4[index]);
    return 1;
}

static __forceinline Class_007367d0 *effect_of(Class_007367d0 *&slot)
{
    return slot;
}

static __forceinline void make_effect(Class_0072d2e4 *builder, Class_007367d0 *&slot, int number,
                                      Type_004127b0 &position, Type_004127b0 &point, BYTE *angles)
{
    if (builder->field_14->FUN_005f0030(number, builder->field_2e, &point)) {
        if (slot)
            slot->FUN_005461a0();
        position.field_0 = builder->field_28.field_0 + point.field_0;
        position.field_2 = builder->field_28.field_2 + point.field_2;
        position.field_4 = builder->field_28.field_4 + point.field_4;
        angles[0] = builder->field_2e + 0x80;
        Class_007367d0 *room = (Class_007367d0 *)FUN_00460670(0xb4);
        Class_007367d0 *effect = room ? room->FUN_00544f50() : 0;
        let_go(slot);
        slot = effect;
        slot->FUN_004768f0(builder->values()->field_140);
        slot->FUN_00546100();
        effect_of(slot)->FUN_0054b6f0(builder->FUN_00477df0());
        slot->FUN_00477700(&position, angles, 1);
        slot->FUN_005460e0();
        slot->FUN_00545d80(builder);
    }
}

void Class_0072d2e4::FUN_0044a350()
{
    if (values()->field_140 != -1) {
        Type_004127b0 point(0, 0, 0);
        Type_004127b0 position(0, 0, 0);
        BYTE angles[3];
        angles[2] = angles[1] = angles[0] = 0;
        make_effect(this, field_230[0], 0x24, position, point, angles);
        make_effect(this, field_230[1], 0x25, position, point, angles);
    }
}

// --- what the scripts ask of it ---------------------------------------------

void Class_0072d2e4::FUN_0044a5e0()
{
    FUN_00535e10(0x19);
}

void Class_0072d2e4::FUN_0044a610()
{
    FUN_00535e10(0x1a);
}

int Class_0072d2e4::FUN_0044a640()
{
    return field_198 && (field_f8 == 0x3f || field_f8 == 0x40 || is_working(this));
}

// A building to put at a tile: one of the kind 0x19 is made the one that
// goes with its place (0x42ff60)
void Class_0072d2e4::FUN_0044a6b0(int x, int y, int z, int facing, int entry)
{
    if (!FUN_00414dc0(x, y, z) || !FUN_00414e20(facing) || !FUN_00414e40(entry))
        return;
    FUN_0043bce0(1);
    field_1a4 = (BYTE)x;
    field_1a5 = (BYTE)y;
    field_1a7 = (BYTE)(facing << 6);
    field_198 = 1;
    field_1a6 = (BYTE)z;
    if (values_of(entry)[0x7c / 4].word == 0x19)
        entry = FUN_0042ff60(entry, field_1a6);
    Class_00730aec *building = FUN_00475550(entry, FUN_00477690(), 1);
    let_go(field_19c);
    field_19c = building;
    int other = building->field_10[0xac / 4];
    if (other != -1) {
        Class_00730aec *second = FUN_00475550(other, FUN_00477690(), 1);
        hold(field_1a0, second);
        let_go(second);
    } else {
        hold(field_1a0, building);
    }
}

void Class_0072d2e4::FUN_0044a880(int work)
{
    FUN_0043bce0(1);
    if (work >= 2 && work <= 9)
        field_198 = (WORD)work;
}

int Class_0072d2e4::FUN_0044a8d0()
{
    return field_198;
}

int Class_0072d2e4::FUN_0044a900()
{
    return FUN_00667c90_s277(tile_x(), tile_y(), layer());
}

int Class_0072d2e4::FUN_0044a960(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    if (field_198 == 1) {
        if (field_1a0)
            return ((Class_007372b8 *)field_1a0)->FUN_0054a420(field_1a4, field_1a5, field_1a6,
                                                               field_1a7, x, y, z);
    } else if (field_198 >= 2 && field_198 <= 9) {
        return FUN_0043f570(x, y, z);
    }
    return 0;
}

int Class_0072d2e4::FUN_0044aee0()
{
    return field_1a9;
}

int Class_0072d2e4::FUN_0044af10()
{
    return field_1aa;
}

// The points from one place to another, before they go to its list: one array
// for each kind of work, made as it's first needed
extern "C" BYTE DAT_0075e344;           // which have been made

#define POINTS(points, destroyed)                                                                 \
    extern "C" Class_0072cd10 points;                                                             \
    extern "C" void destroyed()                                                                   \
    {                                                                                             \
        set_vftable(&points, &Class_0072cd20::vftable);                                           \
        if (points.field_4) {                                                                     \
            FUN_0071e2bc(points.field_4);                                                         \
            points.field_4 = 0;                                                                   \
        }                                                                                         \
        set_vftable(&points, &Class_0072b394::vftable);                                           \
    }

POINTS(DAT_0075e300, FUN_0044b7b0)
POINTS(DAT_0075e318, FUN_0044b7f0)
POINTS(DAT_0075e330, FUN_0044b830)

#define NEED(points, bit, destroyed)                                                              \
    if (!(DAT_0075e344 & bit)) {                                                                  \
        DAT_0075e344 |= bit;                                                                      \
        points.field_4 = 0;                                                                       \
        points.field_10 = 0;                                                                      \
        points.field_c = 0;                                                                       \
        points.field_8 = 0;                                                                       \
        set_vftable(&points, &Class_0072cd10::vftable);                                           \
        atexit(destroyed);                                                                        \
    }

// MFC's CopyElements
static __forceinline void copy_elements(Type_004127b0 *to, const Type_004127b0 *from, int count)
{
    for (; count; count--)
        (to++)->copy(*from++);
}

// MFC's Append
static __forceinline void append(Class_0072cd10 *list, Class_0072cd10 &points)
{
    int count = list->field_8;
    list->FUN_00416040(count + points.field_8, -1, 1);
    copy_elements(&list->field_4[count], points.field_4, points.field_8);
}

// The way between two places in tiles, set by 0x44b790 and handed over by value
#define WAY(find, x, y, to_x, to_y, list)                                                         \
    {                                                                                             \
        Type_004127b0 from(Type_004127b0::unset);                                                 \
        Type_004127b0 to(Type_004127b0::unset);                                                   \
        find(*(Type_0042cb30 *)from.FUN_0044b790((WORD)(x), (WORD)(y), 1),                        \
             *(Type_0042cb30 *)to.FUN_0044b790((WORD)(to_x), (WORD)(to_y), 1), list);             \
    }

// The ways between two places in a tunnel, for the works 7 and 8
extern "C" void __stdcall FUN_00443d40(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list);
extern "C" void __stdcall FUN_00444080(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list);

int Class_0072d2e4::FUN_0044af60(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!FUN_00414dc0(x, y, z) || !FUN_00414dc0(to_x, to_y, to_z))
        return 0;
    if (ON_SURFACE) {
        if (z == 1 || to_z == 1)
            return 0;
        if (!field_1bc.field_8) {
            FUN_0043fa50(&field_1bc, x, y, z, to_x, to_y, to_z);
            while (field_1bc.field_8) {
                if (field_1bc.field_4->field_4)
                    return 1;
                remove_first(&field_1bc);
            }
            return 0;
        }
        NEED(DAT_0075e330, 1, FUN_0044b830)
        FUN_0043fa50(&DAT_0075e330, x, y, z, to_x, to_y, to_z);
        append(&field_1bc, DAT_0075e330);
        if (DAT_0075e330.field_8 > 0)
            DAT_0075e330.field_8 = 0;
        return 1;
    }
    if (ON_TILES) {
        if (z == 1 || to_z == 1 || field_1bc.field_8 > 0 || field_204 || field_208)
            return 0;
        if (field_198 == 5)
            return FUN_00447450(x, y, z, to_x, to_y, to_z);
        return FUN_00449280(x, y, z, to_x, to_y, to_z);
    }
    if (field_198 == 7) {
        if (z != 1 || to_z != 1)
            return 0;
        if (!field_1bc.field_8) {
            field_224 = 0;
            WAY(FUN_00443d40, x, y, to_x, to_y, &field_1bc)
            for (; field_224 < field_1bc.field_8; field_224++) {
                Type_004127b0 &point = field_1bc.field_4[field_224];
                if (point.field_4 == 1 && !(DAT_008dc8a0[point.field_2][point.field_0] & 0x80000))
                    return 1;
            }
            field_1bc.FUN_00416040(0, -1, 1);
            return 0;
        }
        NEED(DAT_0075e318, 2, FUN_0044b7f0)
        WAY(FUN_00443d40, x, y, to_x, to_y, &DAT_0075e318)
        append(&field_1bc, DAT_0075e318);
        if (DAT_0075e318.field_8 > 0)
            DAT_0075e318.field_8 = 0;
        return 1;
    }
    if (field_198 == 8) {
        if (z != 1 || to_z != 1)
            return 0;
        if (!field_1bc.field_8) {
            field_224 = 0;
            WAY(FUN_00444080, x, y, to_x, to_y, &field_1bc)
            for (; field_224 < field_1bc.field_8; field_224++) {
                Type_004127b0 &point = field_1bc.field_4[field_224];
                if (point.field_4 == 1 && !(DAT_008dc8a0[point.field_2][point.field_0] & 0x80000))
                    return 1;
            }
            field_1bc.FUN_00416040(0, -1, 1);
            return 0;
        }
        NEED(DAT_0075e300, 4, FUN_0044b7b0)
        WAY(FUN_00444080, x, y, to_x, to_y, &DAT_0075e300)
        int count = field_1bc.field_8;
        array_set_size_step(&field_1bc, count + DAT_0075e300.field_8, -1, 1);
        copy_elements(&field_1bc.field_4[count], DAT_0075e300.field_4, DAT_0075e300.field_8);
        if (DAT_0075e300.field_8 > 0)
            DAT_0075e300.field_8 = 0;
        return 1;
    }
    return 0;
}

int Class_0072d2e4::FUN_0044b8a0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    Type_004127b0 point((WORD)x, (WORD)y, 0);
    if (ON_SURFACE) {
        if (z == 1)
            return 0;
        Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
        point.field_4 = (WORD)FUN_0043fc90(field_198, point.field_0, point.field_2, z, &field_28,
                                           &level->field_8, 1, 0);
        if (!field_1bc.field_8 && !point.field_4)
            return 0;
        add(&field_1bc, point);
        return 1;
    }
    if (ON_TILES)
        return 0;
    if (IN_TUNNELS) {
        if (z != 1)
            return 0;
        if (DAT_008dc8a0[point.field_2][point.field_0] & 0x80000
            || DAT_007b00a0[point.field_2][point.field_0] == 'A')
            return 0;
        point.field_4 = 1;
        add(&field_1bc, point);
        if (field_1bc.field_8 == 1)
            field_224 = 0;
        return 1;
    }
    return 0;
}

int Class_0072d2e4::FUN_0044bab0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    if (ON_SURFACE) {
        if (z == 1)
            return 0;
        Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
        return FUN_0043fc90(field_198, x, y, z, &field_28, &level->field_8, 1, 0);
    }
    if (ON_TILES)
        return 0;
    if (IN_TUNNELS) {
        if (z != 1 || DAT_008dc8a0[(WORD)y][(WORD)x] & 0x80000)
            return 0;
        return DAT_007b00a0[(WORD)y][(WORD)x] != 'A';
    }
    return 0;
}

void Class_0072d2e4::FUN_0044bbd0()
{
    WORD work = field_198;
    FUN_0043bce0(1);
    field_198 = work;
}

int Class_0072d2e4::FUN_0044bc10()
{
    if (ON_SURFACE) {
        if (field_1bc.field_8 > 0)
            return field_1bc.field_4->field_0;
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return field_1a8;
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return field_1bc.field_4[field_224].field_0;
    } else if (IN_TUNNELS) {
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return field_1bc.field_4[field_224].field_0;
    }
    return tile_x();
}

int Class_0072d2e4::FUN_0044bd10()
{
    if (ON_SURFACE) {
        if (field_1bc.field_8 > 0)
            return field_1bc.field_4->field_2;
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return field_1a9;
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return field_1bc.field_4[field_224].field_2;
    } else if (IN_TUNNELS) {
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return field_1bc.field_4[field_224].field_2;
    }
    return tile_y();
}

int Class_0072d2e4::FUN_0044be10()
{
    if (ON_SURFACE) {
        if (field_1bc.field_8 > 0)
            return 0;
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return 0;
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return 0;
    } else if (IN_TUNNELS) {
        if (field_1bc.field_8 > 0 && field_224 < field_1bc.field_8)
            return 1;
    }
    return layer();
}

int Class_0072d2e4::FUN_0044bec0()
{
    if (ON_SURFACE)
        return field_1bc.field_8 > 0;
    if (ON_TILES) {
        if (field_204 || field_208)
            return 1;
        return field_1bc.field_8 > 0 && field_224 < field_1bc.field_8;
    }
    if (IN_TUNNELS)
        return field_1bc.field_8 > 0 && field_224 < field_1bc.field_8;
    return 0;
}

int Class_0072d2e4::FUN_0044bf60()
{
    if (ON_SURFACE) {
        int layer = field_28.field_4 >> 13;
        if (field_1bc.field_8) {
            field_1d6.copy(field_1d0);
            field_1d0.copy(field_1bc.field_4[0]);
            field_1d0.field_4 = 1;
            remove_first(&field_1bc);
            if (field_1bc.field_8) {
                if (field_198 == 2 && field_1b8 == 1) {
                    Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
                    if (FUN_0043fae0(field_198, &field_1bc, &field_1d0, &field_28, &level->field_8,
                                     1, 1))
                        return 1;
                } else {
                    while (field_1bc.field_8) {
                        Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
                        Type_004127b0 *point = &field_1bc.field_4[0];
                        point->field_4 = (WORD)FUN_0043fc90(field_198, point->field_0,
                                                            point->field_2, layer, &field_28,
                                                            &level->field_8, 1, 1);
                        if (field_1bc.field_4[0].field_4)
                            return 1;
                        remove_first(&field_1bc);
                    }
                }
            }
        }
    } else if (ON_TILES) {
        if (!field_204 && !field_208)
            field_224++;
        if (field_224 >= field_1bc.field_8)
            field_1bc.FUN_00416040(0, -1, 1);
        return FUN_00440040();
    } else if (IN_TUNNELS) {
        field_224++;
        if (field_224 >= field_1bc.field_8)
            field_1bc.set_size(0);
        for (; field_224 < field_1bc.field_8; field_224++) {
            Type_004127b0 &point = field_1bc.field_4[field_224];
            if (point.field_4 == 1 && !(DAT_008dc8a0[point.field_2][point.field_0] & 0x80000))
                return 1;
        }
        field_1bc.set_size(0);
    }
    return 0;
}
