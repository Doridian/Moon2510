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
static Class_0073d150 *const DAT_007367cc = 0;
static Class_0073d150 *const DAT_00737df4 = 0;

// The pools (src/pool.cpp)
extern "C" void __stdcall FUN_004607b0(void *object);
extern "C" void *__stdcall FUN_004608d0(unsigned size);
extern "C" void __stdcall FUN_00460a10(void *object);

// An entry for a mark at a point (src/objects.cpp)
extern "C" int __stdcall FUN_0045f480(unsigned entry, const Type_004127b0 *position,
                                      unsigned *chosen);

// The sines and cosines, by 256ths of a turn, and 256 of the renderer's
// random numbers, a byte each
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];
extern "C" BYTE DAT_00a672fc[256];

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int DAT_00757140[];

// The current level
extern "C" Class_0073a940 *DAT_00767abc;

// By tile, y first: bits 0 to 3 the ground's kind, three bits a layer from
// 12 on what stands there
extern "C" DWORD DAT_008dc8a0[256][256];

// Whether two sets of kinds have one in common (src/production.cpp)
extern "C" int __stdcall FUN_0052c2c0(unsigned a, unsigned b);

static __forceinline void clear(Type_004127b0 &position)
{
    position.field_0 = 0;
    position.field_2 = 0;
    position.field_4 = 0;
}

static __forceinline void set_mesh(Class_0073ae94 *&slot, Class_0073ae94 *mesh)
{
    if (slot)
        slot->FUN_005efa20();
    slot = mesh;
}

static __forceinline float sine(BYTE angle) { return DAT_00a69900[angle]; }
static __forceinline float cosine(BYTE angle) { return DAT_00a69d00[angle]; }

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
                return DAT_00757140[y * 256 / x] + 0x40;
            return 0x80 - DAT_00757140[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - DAT_00757140[-(y * 256 / x)] & 0xff;
        return DAT_00757140[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - DAT_00757140[-(y * 256 / x)];
        return DAT_00757140[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return DAT_00757140[y * 256 / x] + 0xc0;
    return 0x100 - DAT_00757140[x * 256 / y];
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

static __forceinline Type_00545c30 *new_puff()
{
    Type_00545c30 *puff = (Type_00545c30 *)FUN_004608d0(sizeof(Type_00545c30));
    if (puff) {
        puff->field_8 = 0;
        puff->field_0.field_4 = 0;
        puff->field_0.field_2 = 0;
        puff->field_0.field_0 = 0;
        puff->field_6 = 0;
        puff->field_7 = 0;
        puff->field_c = 0;
        puff->field_e = 0;
        return puff;
    }
    return 0;
}

static __forceinline void delete_puff(Type_00545c30 *puff)
{
    if (puff) {
        if (puff->field_8)
            puff->field_8->FUN_005efa20();
        FUN_00460a10(puff);
    }
}

static __forceinline Class_007367d0 *new_trail()
{
    Class_007367d0 *trail = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
    return trail ? trail->FUN_00544f50() : 0;
}

Class_007367d0 *Class_007367d0::FUN_00544f50()
{
    FUN_0045c2d0();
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

Class_007367d0 *Class_007367d0::FUN_00544fc0(unsigned flags)
{
    set_vftable(this, &vftable);
    while (field_70) {
        Type_00545c30 *next = field_70->field_10;
        delete_puff(field_70);
        field_70 = next;
    }
    Class_0073ae94 **mesh = &field_a0[3];
    int count = 3;
    do {
        --mesh;
        if (*mesh)
            (*mesh)->FUN_005efa20();
    } while (--count);
    let_go(field_8c);
    FUN_0045c320();
    if (flags & 1)
        FUN_004607b0(this);
    return this;
}

int Class_007367d0::FUN_00545070(unsigned entry)
{
    if (!FUN_0045c330(entry))
        return 0;
    field_74 = 0;
    field_78 = 0;
    field_7c = field_10[0x70 / 4];
    field_80 = 0;
    field_6c = 2;
    for (int i = 0; i < 3; i++)
        set_mesh(field_a0[i], FUN_005ef7a0(WORD_ADDRESS(const char *, field_10[0x54 / 4 + i])));
    return 1;
}

void Class_007367d0::FUN_00545110()
{
    clear(field_8c, DAT_007367cc);
    Class_00730aec::FUN_004a7da0();
}

// A puff read: its mesh the one of its owner's it had, its link the address
// of the one before it as it was, which only says whether there's one
static __forceinline void read_puff(Class_0073d078 *stream, Class_007367d0 *owner, Type_00545c30 *puff)
{
    read_value(stream, puff->field_0.field_0);
    read_value(stream, puff->field_0.field_2);
    read_value(stream, puff->field_0.field_4);
    read_value(stream, puff->field_6);
    read_value(stream, puff->field_7);
    puff->set_mesh(owner->field_a0[puff->field_7]);
    read_value(stream, puff->field_c);
    read_value(stream, puff->field_e);
    int more;
    read_value(stream, more);
    puff->field_10 = (Type_00545c30 *)(size_t)more;
}

int Class_007367d0::FUN_00545160(Class_0073d078 *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    for (int i = 0; i < 3; i++)
        set_mesh(field_a0[i], FUN_005ef7a0(WORD_ADDRESS(const char *, field_10[0x54 / 4 + i])));
    int more;
    read_value(stream, more);
    field_70 = (Type_00545c30 *)(size_t)more;
    if (more) {
        Type_00545c30 *first = new_puff();
        field_70 = first;
        read_puff(stream, this, first);
        Type_00545c30 *last = field_70;
        while (last->field_10) {
            Type_00545c30 *puff = new_puff();
            read_puff(stream, this, puff);
            last->field_10 = puff;
            last = puff;
        }
    }
    read_value(stream, field_74);
    read_value(stream, field_78);
    read_value(stream, field_7c);
    read_value(stream, field_80);
    if (!field_84.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    let_go(field_8c);
    field_8c = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_8c);
    read_value(stream, field_90);
    if (!field_94.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_9a);
    read_value(stream, field_9c);
    read_value(stream, field_9e);
    return 1;
}

int Class_007367d0::FUN_005454d0(Class_0073d078 *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_value(stream, SAVED_LINK(field_70));
    for (Type_00545c30 *puff = field_70; puff; puff = puff->field_10) {
        write_value(stream, puff->field_0.field_0);
        write_value(stream, puff->field_0.field_2);
        write_value(stream, puff->field_0.field_4);
        write_value(stream, puff->field_6);
        write_value(stream, puff->field_7);
        write_value(stream, puff->field_c);
        write_value(stream, puff->field_e);
        write_value(stream, SAVED_LINK(puff->field_10));
    }
    write_value(stream, field_74);
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_80);
    if (!field_84.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef0b0(field_8c);
    write_value(stream, field_90);
    if (!field_94.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_9a);
    write_value(stream, field_9c);
    write_value(stream, field_9e);
    return 1;
}

void Class_007367d0::FUN_005456e0(int a)
{
    if ((field_74 & 0x20) && field_8c)
        field_58 = field_8c->FUN_00477df0();
}

// A tick: moved with what it follows, its state, and its puffs, which the
// wind takes
int Class_007367d0::FUN_00545710(int a)
{
    if (field_8c) {
        if ((field_8c->field_4 & 2) && (field_8c->field_4 & 4)) {
            BYTE bits = field_74;
            if (bits & 8) {
                Type_004127b0 now(field_8c->field_24.field_0, field_8c->field_24.field_2,
                                  field_8c->field_24.field_4);
                if (now.field_0 != field_94.field_0 || now.field_2 != field_94.field_2
                    || now.field_4 != field_94.field_4
                    || ((bits & 0x10) && field_8c->field_2a != field_2a)) {
                    if (bits & 0x10) {
                        Type_004127b0 position(0, 0, 0);
                        Type_006ff9e0 angles;
                        angles.field_0 = 0;
                        angles.field_1 = 0;
                        angles.field_2 = 0;
                        BYTE angle = field_9a + field_8c->field_2a;
                        int x;
                        int y;
                        nearest(cosine(angle) * field_9c, &x);
                        nearest(sine(angle) * field_9c, &y);
                        position.field_0 = x + now.field_0;
                        position.field_2 = now.field_2 - y;
                        position.field_4 = field_9e + now.field_4;
                        angles.field_0 = field_8c->field_2a;
                        angles.field_1 = field_2b;
                        FUN_00477700(&position, &angles.field_0, 3);
                        field_94.copy(now);
                    } else {
                        Type_006ff9e0 angles;
                        angles.field_0 = field_2a;
                        angles.field_1 = field_2b;
                        angles.field_2 = field_2c;
                        Type_004127b0 position(field_24.field_0 - field_94.field_0 + now.field_0,
                                               field_24.field_2 - field_94.field_2 + now.field_2,
                                               field_24.field_4 - field_94.field_4 + now.field_4);
                        FUN_00477700(&position, &angles.field_0, 3);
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
                field_7c = field_10[0x74 / 4];
                FUN_005461d0();
                break;
            case 1:
                field_78 = 2;
                field_7c = field_10[0x78 / 4];
                break;
            case 2:
                if (field_74 & 2) {
                    field_78 = 4;
                    if (field_80 <= 1)
                        field_80 = 2;
                } else if (field_74 & 1) {
                    field_78 = 0;
                    field_7c = field_10[0x70 / 4];
                } else {
                    if (field_10[0x24 / 4] != -1) {
                        Class_007367d0 *next = new_trail();
                        next->FUN_004768f0(field_10[0x24 / 4]);
                        next->FUN_0054b6f0(FUN_00477df0());
                        next->FUN_00477700(&field_24, &field_2a, 1);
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
        Type_00545c30 *before = 0;
        Type_00545c30 *puff = field_70;
        while (puff) {
            if (--puff->field_c <= 0) {
                Type_00545c30 *next = puff->field_10;
                delete_puff(puff);
                puff = next;
                if (before)
                    before->field_10 = next;
                else
                    field_70 = next;
            } else {
                before = puff;
                puff = puff->field_10;
            }
        }
    } else {
        Type_00545c30 *before = 0;
        int wind_x = DAT_00767abc->field_fc;
        int wind_y = DAT_00767abc->field_100;
        int rise = field_10[0x7c / 4];
        Type_00545c30 *puff = field_70;
        while (puff) {
            if (--puff->field_c <= 0) {
                Type_00545c30 *next = puff->field_10;
                delete_puff(puff);
                puff = next;
                if (before)
                    before->field_10 = next;
                else
                    field_70 = next;
            } else {
                if (!(field_74 & 4)) {
                    WORD y = puff->field_0.field_2;
                    WORD x = puff->field_0.field_0;
                    BYTE across = DAT_00a672fc[y & 0xff] & 4;
                    BYTE down = DAT_00a672fc[x & 0xff] & 4;
                    puff->field_0.field_0 = across + x + wind_x - 2;
                    puff->field_0.field_2 = down + y + wind_y - 2;
                    puff->field_0.field_4 += rise;
                }
                before = puff;
                puff = puff->field_10;
            }
        }
    }
    if (!field_70 && field_78 == 3) {
        FUN_00476a20(0);
        return 0;
    }
    return 1;
}

void Class_007367d0::FUN_00545c30()
{
    Type_00545c30 *puff = new_puff();
    int which = (field_90 + 1) % 3;
    field_90 = which;
    puff->set_mesh(field_a0[which]);
    int ticks = field_10[0x60 / 4 + which];
    puff->field_c = puff->field_e = ticks;
    int heading = field_74 & 0x10 ? field_2a : 0;
    WORD x = field_24.field_0;
    int z = field_24.field_4;
    int y = field_24.field_2;
    puff->field_0.field_0 = x;
    puff->field_0.field_2 = y;
    puff->field_0.field_4 = z;
    puff->field_6 = heading;
    puff->field_10 = field_70;
    field_70 = puff;
    field_84.copy(field_24);
}

void Class_007367d0::FUN_00545d10()
{
    if (field_78 == 1)
        field_80 = field_10[0x6c / 4];
    else if (field_78 == 0)
        field_80 = field_7c / 2 + field_10[0x6c / 4];
    else if (field_78 == 2)
        field_80 = (field_10[0x78 / 4] - field_7c) / 2 + field_10[0x6c / 4];
    else
        field_80 = 0x7fffffff;
}

void Class_007367d0::FUN_00545d80(Class_00730aec *object)
{
    hold(field_8c, object);
    if (field_74 & 8) {
        field_94.copy(field_8c->field_24);
        if (field_74 & 0x10) {
            field_9a = angle_to(field_94.field_0, field_94.field_2, field_24.field_0,
                                field_24.field_2) - field_8c->field_2a;
            int y = size(field_94.field_2 - field_24.field_2);
            int x = size(field_94.field_0 - field_24.field_0);
            field_9c = distance(x, y);
            field_9e = field_24.field_4 - field_94.field_4;
        }
    }
}

void Class_007367d0::FUN_00545fb0(const Type_004127b0 *position, int a)
{
    FUN_00477700(position, &field_2a, 3);
    if (a)
        return;
    int z = size(field_24.field_4 - field_84.field_4);
    int y = size(field_24.field_2 - field_84.field_2);
    int x = size(field_24.field_0 - field_84.field_0);
    if (distance(x, y, z) > (int)field_10[0x80 / 4]) {
        FUN_00545c30();
        FUN_00545d10();
    }
}

void Class_007367d0::FUN_005460e0()
{
    field_74 |= 1;
}

void Class_007367d0::FUN_005460f0()
{
    field_74 |= 4;
}

void Class_007367d0::FUN_00546100()
{
    field_74 |= 0x20;
}

void Class_007367d0::FUN_00546110()
{
    field_74 |= 0x28;
}

void Class_007367d0::FUN_00546120()
{
    field_74 |= 0x38;
}

void Class_007367d0::FUN_00546130()
{
    if (field_78 == 0) {
        field_78 = 4;
        field_74 |= 2;
        return;
    }
    field_78 = 2;
    field_7c = field_10[0x78 / 4];
    field_74 |= 2;
}

void Class_007367d0::FUN_00546170()
{
    field_78 = 0;
    field_74 &= ~2;
    field_7c = field_10[0x70 / 4];
    FUN_00545d10();
}

void Class_007367d0::FUN_005461a0()
{
    finish();
}

void Class_007367d0::FUN_005461d0()
{
    unsigned entry = field_10[0x2c / 4];
    if (entry != -1 && FUN_0045f480(entry, &field_24, &entry)) {
        Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
        mark = mark ? mark->FUN_0045eaf0() : 0;
        mark->FUN_004768f0(entry);
        mark->FUN_0054b6f0(FUN_00477df0());
        mark->FUN_00477700(&field_24, &field_2a, 1);
        mark->FUN_0045ebd0();
        release(mark);
    }
}

// --- 0x736cf8 ---------------------------------------------------------------

Class_00736cf8 *Class_00736cf8::FUN_00546280()
{
    FUN_0040bb80();
    set_vftable(this, &vftable);
    return this;
}

Class_00736cf8 *Class_00736cf8::FUN_005462a0(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0040beb0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00736cf8::FUN_005462d0(int x, int y, int z, int facing, int a)
{
    FUN_005466c0(x, y, z, facing, a);
    FUN_00547ad0(0x50, x, y, z, 1);
    FUN_00547e30(&field_24, &field_2a, 1, 0);
    return 1;
}

void Class_00736cf8::FUN_00546330(int a)
{
    FUN_00547ad0(0x50, high_byte(field_24.field_0), high_byte(field_24.field_2), field_24.field_4 >> 13, 0);
    FUN_0040d610(a);
}

void Class_00736cf8::FUN_00546370(int a)
{
    FUN_00547ad0(0x50, high_byte(field_24.field_0), high_byte(field_24.field_2), field_24.field_4 >> 13, a);
}

// --- 0x737df8 ---------------------------------------------------------------

Class_00737df8 *Class_00737df8::FUN_0054faf0()
{
    FUN_004bdae0();
    set_vftable(this, &vftable);
    field_6c = 10;
    return this;
}

Class_00737df8 *Class_00737df8::FUN_0054fb10(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_004bdb30();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00737df8::FUN_0054fb40()
{
    set_vftable(this, &vftable);
    FUN_004bdb30();
}

int Class_00737df8::FUN_0054fb50(Class_0073d078 *stream)
{
    if (!FUN_004bdb40(stream))
        return 0;
    read_value(stream, field_6c);
    return 1;
}

int Class_00737df8::FUN_0054fb90(Class_0073d078 *stream)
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
        x = high_byte(field_24.field_0);
        y = high_byte(field_24.field_2);
        layer = field_24.field_4 >> 13;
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
        facing = field_2a;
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
                    DWORD tile = DAT_008dc8a0[tile_y][tile_x];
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
        int x = high_byte(field_24.field_0);
        int y = high_byte(field_24.field_2);
        int layer = field_24.field_4 >> 13;
        field_6c = 10;
        if (DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7) {
            Class_0072b6fc *found = 0;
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

int Class_00737df8::FUN_0054feb0(Class_0072b6fc *object)
{
    FUN_004778d0(0, 0);
    return 0;
}

int Class_00737df8::FUN_0054fec0(int x, int y, unsigned layer, Class_0072b6fc **found)
{
    Class_0072b6fc *object = 0;
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int index = -1;
    while (List<ByDeleting>::next_live(cell, index)) {
        Class_0072b6fc *old = object;
        object = ((Class_00730aec *)cell->field_4[index])->FUN_004775a0();
        if (object)
            ++object->field_8;
        release(old);
        if (object != (Class_0072b6fc *)(Class_00730aec *)this && object->FUN_00546c50_s302()
            && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
            && object->field_24.layer() == layer) {
            if (object->field_54) {
                Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                                       object->field_24.field_4);
                int far_y = size(position.field_2 - field_24.field_2);
                int far_x = size(position.field_0 - field_24.field_0);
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

Class_0073832c *Class_0073832c::FUN_005507a0()
{
    FUN_0045dac0();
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
    FUN_0045dba0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073832c::FUN_00550800(Class_0073d078 *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_70);
    FUN_00476ea0(stream, &field_74);
    FUN_00476ea0(stream, &field_78);
    read_value(stream, field_7c);
    return 1;
}

int Class_0073832c::FUN_00550880(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_70);
    FUN_00476f40(stream, field_74);
    FUN_00476f40(stream, field_78);
    write_value(stream, field_7c);
    return 1;
}

// A frame of its mesh's third animation shown, unless it hasn't that many
static __forceinline void show_frame(Class_00730aec *object, int frame)
{
    if (frame < object->field_14->frames(2))
        object->field_34[2] = (BYTE)frame;
}

// An entry's value 0x14 by its id
static __forceinline int time_of(int id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].field_10[id & 0xffff].field_18[5].word;
}

void Class_0073832c::FUN_00550db0(Class_0072b6fc *unit, int which, int place, int entry, int other)
{
    Class_00730aec *on = 0;
    field_6c = place;
    field_70 = which;
    field_74 = entry;
    field_78 = other;
    show_frame(this, 0);
    FUN_004778a0(2);
    field_68 = 0;
    field_7c = 0;
    if (field_74 != -1)
        field_7c = time_of(field_74);
    if (field_78 != -1)
        field_7c += time_of(field_78);
    if (unit->FUN_005463a0(place)) {
        hold(on, unit->FUN_005463a0(place));
        unit->FUN_00630160(on, place);
    }
    unit->FUN_00667c90(this, place, 0);
    FUN_00547ac0(-1);
    if (on)
        FUN_00667c90(on, -1, 0);
    Class_00730aec *owner = field_50;
    FUN_0045e630()->FUN_004cdbb0(static_cast<Class_0072b6fc *>(owner), 1);
    release(on);
}

void Class_0073832c::FUN_00551060(Class_00730aec *part, BYTE *a, BYTE *b)
{
    field_30->FUN_004c62b0(this, a, b);
}

void Class_0073832c::FUN_00551080(Class_00730aec *part, Type_004127b0 *position)
{
    field_30->FUN_005e4480_s31(this, position);
}

int Class_0073832c::FUN_00550920(int a)
{
    switch (field_68) {
    case 0: {
        int frame = field_34[2] + 1;
        if (frame > field_14->frames(2) / 2) {
            field_68 = 1;
            break;
        }
        show_frame(this, frame);
        break;
    }
    case 1:
        if (field_7c-- > 0)
            break;
        FUN_004778a0(4);
        field_68 = 2;
        if ((field_70 & 1) && (field_70 & 2)) {
            BYTE number = (BYTE)static_cast<Class_0072b6fc *>(field_50)->FUN_0040d390(this);
            Class_00730aec *old = FUN_005463a0(0);
            if (old)
                FUN_00630160(old, -1);
            Class_00730aec *weapon = (Class_00730aec *)FUN_00475550(field_74, 0, 0);
            FUN_00667c90(weapon, -1, 0);
            weapon->FUN_00547ac0(number);
            Class_00730aec *second = (Class_00730aec *)FUN_00475550(field_78, 0, 0);
            weapon->FUN_00667c90(second, -1, 0);
            second->FUN_00547ac0(number + 1);
            release(second);
            release(weapon);
        } else if (field_70 & 1) {
            Class_00730aec *second = 0;
            Class_00730aec *old = FUN_005463a0(0);
            if (old) {
                if (old->FUN_005463a0(0)) {
                    second = old->FUN_005463a0(0);
                    if (second)
                        ++second->field_8;
                }
                FUN_00630160(old, -1);
            }
            Class_00730aec *weapon = (Class_00730aec *)FUN_00475550(field_74, 0, 0);
            FUN_00667c90(weapon, -1, 0);
            weapon->FUN_00547ac0(static_cast<Class_0072b6fc *>(field_50)->FUN_0040d390(this));
            if (second) {
                const DWORD *fits = second->field_10;
                const DWORD *takes = weapon->field_10;
                if (FUN_0052c2c0(takes[0x40 / 4], fits[0x3c / 4]))
                    weapon->FUN_00667c90(second, -1, 0);
            }
            release(weapon);
            release(second);
        } else if (field_70 & 2) {
            Class_00730aec *on = FUN_005463a0(0);
            if (on) {
                if (on->FUN_005463a0(0))
                    on->FUN_00630160(on->FUN_005463a0(0), -1);
                Class_00730aec *second = (Class_00730aec *)FUN_00475550(field_74, 0, 0);
                on->FUN_00667c90(second, -1, 0);
                second->FUN_00547ac0(static_cast<Class_0072b6fc *>(field_50)->FUN_0040d390(this) + 1);
                release(second);
            }
        } else {
            Class_00730aec *old = FUN_005463a0(0);
            if (old)
                FUN_00630160(old, -1);
        }
        break;
    case 2: {
        int frame = field_34[2] + 1;
        if (frame < field_14->frames(2)) {
            show_frame(this, frame);
            break;
        }
        Class_00730aec *self = this;
        if (self)
            ++self->field_8;
        if (field_50)
            static_cast<Class_0072b6fc *>(field_50)->FUN_004157b0();
        Class_00730aec *weapon = FUN_005463a0(0);
        if (weapon) {
            ++weapon->field_8;
            FUN_00630160(weapon, -1);
            Class_00730aec *on = field_30;
            if (on)
                ++on->field_8;
            on->FUN_00630160(this, field_6c);
            on->FUN_00667c90(weapon, field_6c, 0);
            release(on);
        } else {
            Class_00730aec *on = field_30;
            if (on)
                ++on->field_8;
            on->FUN_00630160(this, field_6c);
            release(on);
        }
        Class_00730aec *owner = field_50;
        FUN_0045e630()->FUN_004cdbb0(static_cast<Class_0072b6fc *>(owner), 2);
        release(weapon);
        release(self);
        return 0;
    }
    }
    return 1;
}
