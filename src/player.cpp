// A player's own small functions (Class_00730a1c): its name, its production
// records, the map's cells it sees, its transport, the military units limit
// and the scripts' units. Its research queue is in src/research.cpp, its
// diplomacy in src/diplomacy.cpp.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "transport.h"
#include "command.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
extern "C" Class_0073d150 *const DAT_00730a14;

// Players' bits: 0x46fbc0 calls 0x46fa20 for the cells they had
extern "C" WORD DAT_0078b094;

// Ticks a second (20)
extern "C" int DAT_00740f20;

// A slot let go of and set to the null object, as the game has it inline
// where the slot is a holder of its own
template <class T>
static __forceinline void let_go(T *&slot, Class_0073d150 *none)
{
    T *object = slot;
    release_deleting(object);
    slot = (T *)none;
}

// Whether a level is one of those in 0x9d0908's bits
extern "C" unsigned __stdcall FUN_005729e0(BYTE level);

// A cell drawn and its objects told, after its bits changed
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);

// Set as alliances change (0x469920 is all it does)
extern "C" void FUN_00469920();

Class_0072bcd4 *Class_0072bcd4::FUN_0046c640()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

int Class_0073aa64::FUN_0046c620()
{
    if (--field_4 == 0) {
        Class_0073aa64 *self = this;
        if (self)
            self->FUN_005736e0(1);
        return 0;
    }
    return field_4;
}

void Class_00730a1c::FUN_0046ddc0(const char *name)
{
    field_18.assign(name);
}

const char *Class_00730a1c::FUN_0046de30()
{
    return field_18.field_0->field_c;
}

void Class_00730a1c::FUN_0046de40(Type_006fe590 *out)
{
    out->release();
    out->field_0 = field_18.field_0;
    out->field_0->field_0++;
}

void Class_00730a1c::FUN_0046de70(const Type_0046de70 *from)
{
    field_1c = *from;
}

Type_0046de70 Class_00730a1c::FUN_0046dea0()
{
    return field_1c;
}

Class_00735134 *Class_00730a1c::FUN_0046dee0()
{
    return field_54;
}

Class_0073aa64 *Class_00730a1c::FUN_0046def0()
{
    return field_58;
}

void Class_00730a1c::FUN_0046df00(int level)
{
    if (field_8[level])
        field_8[level]->FUN_004ca940();
}

void Class_00730a1c::FUN_0046f830(Type_0052d3a0 *record)
{
    int id = field_54->FUN_0052c2f0(record);
    for (int level = 0; level < 4; level++)
        if (field_8[level])
            field_8[level]->FUN_004cdb90(id);
}

void Class_00730a1c::FUN_0046f870(Type_0052d3a0 *record)
{
    int change = field_54->FUN_0052c320(record);
    for (int level = 0; level < 4; level++)
        if (field_8[level])
            field_8[level]->FUN_004cda70(record->field_4, -1, change);
}

void Class_00730a1c::FUN_0046f8c0(int id)
{
    field_54->FUN_0052c9e0(id);
    for (int level = 0; level < 4; level++)
        if (field_8[level])
            field_8[level]->FUN_004cda70(id, -1, 0);
    field_58->FUN_005759c0(id);
}

void Class_00730a1c::FUN_0046f910(int id, int other)
{
    field_54->FUN_0052cd30(id, other);
    for (int level = 0; level < 4; level++)
        if (field_8[level])
            field_8[level]->FUN_004cda70(id, other, 3);
}

void Class_00730a1c::FUN_0046f960(Class_00730a1c *other)
{
    if (other && other->field_2c == field_2c)
        field_54->FUN_005296d0(other);
}

void Class_00730a1c::FUN_0046f990(Class_0073a940 *level)
{
    int left = (unsigned)level->field_8.left / 4;
    int right = (unsigned)level->field_8.right / 4;
    int top = (unsigned)level->field_8.top / 4;
    int bottom = (unsigned)level->field_8.bottom / 4;
    for (int layer = 0; layer < 2; layer++)
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++)
                DAT_00767f70[layer][y][x] |= field_30;
}

void Class_00730a1c::FUN_0046fbc0(Class_0073a940 *level, int layer)
{
    RECT &edges_of = level->field_8;
    RECT *edges = &edges_of;
    int left = edges->left >> 2;
    int top = edges->top >> 2;
    int right = (edges->right - 1) >> 2;
    int bottom = (edges->bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            WORD bits = DAT_00767f70[layer][y][x];
            WORD friends = field_3e & bits;
            if (friends) {
                DAT_00767f70[layer][y][x] = field_40 & bits;
                WORD shown = field_3e & DAT_0078b094 & bits;
                if (shown)
                    FUN_0046fa20(x, y, layer);
            }
        }
}

void Class_00730a1c::FUN_0046fc70(WORD bits)
{
    if (!(field_30 & bits)) {
        for (int k = 0; k < 16; k++)
            if ((bits & (1 << k)) && DAT_00767a6c[k])
                DAT_00767a6c[k]->FUN_0046fce0(field_30);
        FUN_0046fce0(bits);
        FUN_00469920();
    }
}

int Class_00730a1c::FUN_00470340()
{
    if (field_70.field_8 == 0)
        return -1;
    return field_70.field_4[0];
}

void Class_00730a1c::FUN_00470360(Class_0072c744 *building)
{
    hold(field_94, building);
}

void Class_00730a1c::FUN_004703b0(Class_0072c744 *building)
{
    if (field_94 == building) {
        let_go(field_94, DAT_00730a14);
    }
}

int Class_00730a1c::FUN_004729c0(int level)
{
    return field_8[level] && FUN_005729e0(level);
}

Class_00733b90 *Class_00730a1c::FUN_004729f0()
{
    for (int level = 0; level < 4; level++)
        if (field_8[level] && field_8[level]->field_26 == 0)
            return field_8[level];
    return 0;
}

Class_00733b90 *Class_00730a1c::FUN_00472a20()
{
    for (int level = 0; level < 4; level++)
        if (field_8[level] && field_8[level]->field_26 == 1)
            return field_8[level];
    return 0;
}

void Class_00730a1c::FUN_00472e40(Class_007398f0 *transport)
{
    hold(field_158, transport);
}

int Class_00730a1c::FUN_00472f60(Class_00730aec *object)
{
    if (field_158) {
        Class_007398f0 *transport = field_158;
        Class_00733b90 *part = object->FUN_00477690();
        if (transport->FUN_00477690() != part
            && (field_158->waiting() || field_158->leaving()
                || (field_158->field_110 == 2
                    && field_158->field_128 != object->FUN_00477690())))
            return 1;
    }
    return 0;
}

void Class_00730a1c::FUN_00472ff0(Class_00730aec *object)
{
    if (field_158) {
        Class_0072dd94 *command = make_command(0x112);
        command->field_10[0] = level_index(object->FUN_00477690()->FUN_004c82b0());
        field_158->FUN_005463a0_s346(command);
        release(command);
    }
}

void Class_00730a1c::FUN_00473380(const char *name, int enabled)
{
    field_54->FUN_0052db90(name, enabled);
    int item = DAT_00767ac0.FUN_004ba6b0(name);
    if (item != -1)
        for (int level = 0; level < 4; level++)
            if (field_8[level])
                field_8[level]->FUN_004cdc00(item, enabled);
}

void Class_00730a1c::FUN_004733d0(int level, const char *name, int enabled)
{
    field_54->FUN_0052d750(level, name, enabled);
    int entry = DAT_00767ac0.FUN_004ba660(name);
    if (entry != -1 && field_8[level])
        field_8[level]->FUN_004cdbe0(entry, enabled);
}

void Class_00730a1c::FUN_00473420(const Type_004127b0 *position)
{
    const Type_004127b0 *last = &field_160[field_180 > 0 ? field_180 - 1 : 2];
    if (position->field_0 != last->field_0 || position->field_2 != last->field_2
        || position->field_4 != last->field_4) {
        Type_004127b0 *kept = &field_160[field_180];
        kept->field_0 = position->field_0;
        kept->field_2 = position->field_2;
        kept->field_4 = position->field_4;
        field_174[field_180] = DAT_00740f20 * 30;
        field_180 = (field_180 + 1) % 3;
    }
}

int Class_00730a1c::FUN_004734c0()
{
    return field_68 < field_64 ? field_64 - field_68 : 0;
}

void Class_00730a1c::FUN_004734d0(int amount)
{
    field_68 += amount;
}

void Class_00730a1c::FUN_004734f0(int amount)
{
    field_68 -= amount;
}

// Kept only if it's a live vehicle (the bits 0xc00101 of its kind)
void Class_00730a1c::FUN_00473530(int number, Class_0073d150 *object)
{
    if (number < 20 && object && (object->FUN_00404110() & 0xc00101) == 0xc00101
        && (object->field_4 & 2))
        hold(field_1d4[number], object);
}

// The scripts' unit, let go of first if it's no longer on the map
Class_0073d150 *Class_00730a1c::FUN_004735b0(int number)
{
    if (field_1d4[number] && ((BYTE)~(field_1d4[number]->field_4 >> 1) & 1)) {
        let_go(field_1d4[number], DAT_00730a14);
        return field_1d4[number];
    }
    return field_1d4[number];
}
