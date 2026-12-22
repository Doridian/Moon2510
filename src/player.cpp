// A player's own small functions (Class_00730a1c): its name, its production
// records, the map's cells it sees, its transport, the military units limit
// and the scripts' units. Its research queue is in src/research.cpp, its
// diplomacy in src/diplomacy.cpp.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "levels.h"
#include "unit.h"
#include "building.h"
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "stream.h"
#include "arrays.h"
#include "game.h"
#include "mission.h"
#include "index.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_00730a14 = 0;


// Ticks a second (20)
extern "C" int DAT_00740f20;

// Whether a level is one of those in 0x9d0908's bits
extern "C" unsigned __stdcall FUN_005729e0(BYTE level);

// A cell drawn and its objects told, after its bits changed
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);

// The level whose part is in turn

// The name of a computer's player that's given none
extern "C" Type_006fe590 DAT_00789db4;

// A player's bits of the 128 by 64 cells of both layers, read and written as
// one bit a cell (0x46c660, 0x46cda0)
extern "C" unsigned DAT_00767b70[256];

// A part of the player's by its level's place among them, or -1
static __forceinline int part_index(Class_00730a1c *player, Class_00733b90 *part)
{
    for (int i = 0; i < 4; i++)
        if (part == player->field_8[i])
            return i;
    return -1;
}

// A string set to share another's buffer, through a copy of it
static __forceinline void share_copy(Type_006fe590 &string, const Type_006fe590 &other)
{
    Type_006fe590 copy;
    copy.field_0 = other.field_0;
    copy.field_0->field_0++;
    string.release();
    string.field_0 = copy.field_0;
    string.field_0->field_0++;
    copy.release();
}

static __forceinline Class_00733b90 *new_part()
{
    Class_00733b90 *part = (Class_00733b90 *)FUN_006f32e0(sizeof(Class_00733b90));
    return part ? part->FUN_004c73b0() : 0;
}

// Set as alliances change (0x469920 is all it does)

Class_0072bcd4 *Class_0072bcd4::FUN_0046c640()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

int Class_0073d16c::FUN_0046c620()
{
    if (--field_4 == 0) {
        Class_0073d16c *self = this;
        if (self)
            self->FUN_006ef080(1);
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

void Class_00730a1c::FUN_0046f830(Class_00732cc0 *record)
{
    int id = field_54->FUN_0052c2f0(record);
    for (int level = 0; level < 4; level++)
        if (field_8[level])
            field_8[level]->FUN_004cdb90(id);
}

void Class_00730a1c::FUN_0046f870(Class_00732cc0 *record)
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
        clear(field_94, DAT_00730a14);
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
        clear(field_1d4[number], DAT_00730a14);
        return field_1d4[number];
    }
    return field_1d4[number];
}

int Class_00730a1c::FUN_0046c660(Class_0073d078 *stream)
{
    stream->FUN_006f4590(DAT_00767b70, sizeof DAT_00767b70);
    int bit = 0;
    for (int layer = 0; layer < 2; layer++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                WORD &cell = DAT_00767f70[layer][y][x];
                if (DAT_00767b70[bit >> 5] & (1 << (bit & 31)))
                    cell |= field_30;
                else
                    cell &= ~field_30;
                bit++;
            }
    return 1;
}

int Class_00730a1c::FUN_0046cda0(Class_0073d078 *stream)
{
    int bit = 0;
    memset(DAT_00767b70, 0, sizeof DAT_00767b70);
    for (int layer = 0; layer < 2; layer++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                if (DAT_00767f70[layer][y][x] & field_30)
                    DAT_00767b70[bit >> 5] |= 1 << (bit & 31);
                bit++;
            }
    stream->FUN_006f4990(DAT_00767b70, sizeof DAT_00767b70);
    return 1;
}

void Class_00730a1c::FUN_0046ce30()
{
    for (int level = 0; level < 4; level++)
        if (field_8[level])
            field_8[level]->FUN_004c8000();
}

// Slot 6: the player set up, with a part in each level there is
int Class_00730a1c::FUN_0046ce50(int bits, int race, int a, int shown, const char *name)
{
    field_30 = (WORD)bits;
    field_34 = FUN_004c8120((WORD)bits);
    field_38 = field_34;
    field_50 = shown;
    field_48 = a;
    if (name)
        field_18.assign(name);
    else if (a == 1)
        share_copy(field_18, DAT_00789db4);
    else
        share_copy(field_18, DAT_0075a028);
    field_3e = field_30;
    field_3c = 0;
    field_40 = ~field_30;
    field_44 = ~field_30;
    field_42 = 0;
    field_2c = race;
    field_54->FUN_00528a90(this, race);
    for (int level = 0; level < 4; level++)
        if (DAT_00767aac[level]) {
            Class_00733b90 *part = new_part();
            part->FUN_004c8100();
            field_8[level] = part;
            part->FUN_004c8150(this);
            part->FUN_004c8270(DAT_00767aac[level], 0);
        }
    return 1;
}

void Class_00730a1c::FUN_0046d000(Type_006ce670 *script)
{
    if (field_8[0] && field_8[0]->FUN_004c8ff0())
        field_8[0]->FUN_004c8ff0()->FUN_00579c80(script);
}

// Slot 9: a part made for a level that's been added
void Class_00730a1c::FUN_0046d030(Class_0073a940 *level, int base)
{
    field_54->FUN_005289b0(level_index(level));
    Class_00733b90 *part = new_part();
    part->FUN_004c8100();
    field_8[level_index(level)] = part;
    part->FUN_004c8150(this);
    part->FUN_004c8270(level, (BYTE)base);
    FUN_0046f990(level);
}

// Slot 7, its tick: its parts', the scripts' units no longer on the map let
// go of, the vehicles that wait for its transport, its orders, its research,
// the positions kept, and its +0x58's
int Class_00730a1c::FUN_0046df20(int a)
{
    if (field_5c) {
        field_5c = 0;
        field_54->FUN_005294e0();
    }
    for (int level = 0; level < 4; level++)
        if (field_8[level]) {
            DAT_00767abc = DAT_00767aac[level];
            field_8[level]->FUN_004c86b0(a);
        }
    for (int number = 0; number < 20; number++)
        if (field_1d4[number] && ((BYTE)~(field_1d4[number]->field_4 >> 1) & 1)) {
            clear(field_1d4[number], DAT_00730a14);
        }
    FUN_00471660();
    int i = -1;
    while (List<ByDeleting>::next_live(field_15c, i)) {
        Class_007398f0 *transport = static_cast<Class_007398f0 *>(field_15c->field_4[i]);
        if (transport)
            ++transport->field_8;
        if (transport->FUN_004776d0(0)) {
            Class_0073a940 *level = DAT_00767abc;
            if (transport->field_128)
                DAT_00767abc = transport->field_128->FUN_004c82b0();
            ((Type_00455890 *)&field_15c)->FUN_0056cbf0(i);
            i--;
            transport->FUN_00558b70();
            DAT_00767abc = level;
        }
        release(transport);
    }
    FUN_00472760();
    FUN_0046f200();
    for (int k = 0; k < 3; k++)
        if (field_174[k] > 0 && --field_174[k] == 0) {
            field_160[k].field_0 = 0;
            field_160[k].field_2 = 0;
            field_160[k].field_4 = 0xffff;
        }
    FUN_004738c0();
    field_58->FUN_00573a20(a);
    return 1;
}

void Class_00730a1c::FUN_0046e2f0(Class_0072c744 *lab)
{
    int i = -1;
    while (List<Inline>::next_live(field_12c, i))
        if (field_12c->field_4[i] == lab)
            return;
    if (!field_12c)
        field_12c = new_array(field_12c);
    add_inline(field_12c, lab);
    field_130++;
    for (i = 0; i < 4; i++)
        if (field_8[i] == lab->FUN_00477690())
            break;
    if (i < 4)
        field_134[i]++;
    FUN_0046ef20();
    for (i = 0; i < 4; i++)
        if (field_8[i])
            field_8[i]->FUN_004cdbd0();
}

void Class_00730a1c::FUN_0046e680(Class_0072c744 *lab)
{
    int i = -1;
    while (List<Inline>::next_live(field_12c, i))
        if (field_12c->field_4[i] == lab) {
            List<Inline>::remove(field_12c, i);
            field_130--;
            for (i = 0; i < 4; i++)
                if (field_8[i] == lab->FUN_00477690())
                    break;
            if (i < 4)
                field_134[i]--;
            FUN_0046ef20();
            for (i = 0; i < 4; i++)
                if (field_8[i])
                    field_8[i]->FUN_004cdbd0();
            return;
        }
}

// The 16 tiles of a cell drawn again, and slot 318 of the vehicles its
// objects are
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer)
{
    if (layer == 0) {
        for (int tile_x = x * 4; tile_x < x * 4 + 4; tile_x++)
            for (int tile_y = y * 4; tile_y < y * 4 + 4; tile_y++)
                FUN_0056a730(0xf, tile_x, tile_y, 0);
    } else {
        for (int tile_x = x * 4; tile_x < x * 4 + 4; tile_x++)
            for (int tile_y = y * 4; tile_y < y * 4 + 4; tile_y++)
                FUN_0056a730(3, tile_x, tile_y, layer);
    }
    Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
    int i = -1;
    while (List<Inline>::next_live_at(cell, i))
        static_cast<Class_00730aec *>(cell->field_4[i])->FUN_004775a0()->FUN_00547ac0_s318(1);
}

// --- the vehicles of the orbit ----------------------------------------------

// A vehicle for a building, unless it's waiting or has one already
void Class_00730a1c::FUN_00470410(Class_0072c744 *building)
{
    Class_0073d150 *held = 0;
    int i = -1;
    while (List<ByDestructor>::next_live(field_98, i)) {
        hold(held, field_98->field_4[i]);
        if (held == building) {
            release(held);
            return;
        }
    }
    i = -1;
    while (List<Inline>::next_live(field_9c, i)) {
        hold(held, field_9c->field_4[i]);
        if (held == building) {
            release(held);
            return;
        }
    }
    FUN_00470d00(building);
    release(held);
}

void Class_00730a1c::FUN_00470d00(Class_0072c744 *building)
{
    if (!field_94)
        return;
    if (field_a0 < 5) {
        Class_0073a940 *level = DAT_00767abc;
        DAT_00767abc = building->FUN_00477690()->FUN_004c82b0();
        field_a0++;
        field_a4[part_index(this, building->FUN_00477690())]++;
        if (!field_9c)
            field_9c = new_array(field_9c);
        add(field_9c, building);
        int entry = building->field_10[0x110 / 4];
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(
                FUN_00475550(entry, building->FUN_00477690(), 1));
        vehicle->FUN_0054b6f0(building->FUN_00477df0());
        vehicle->FUN_00556bb0(building);
        DAT_00767abc = level;
        release(vehicle);
        return;
    }
    if (!field_98)
        field_98 = new_array(field_98);
    add_inline(field_98, building);
}

void Class_00730a1c::FUN_004710c0()
{
    if (!field_bc && field_94) {
        Class_0073a940 *level = DAT_00767abc;
        DAT_00767abc = field_94->FUN_00477690()->FUN_004c82b0();
        field_bc = 1;
        int entry = field_94->field_10[0x110 / 4];
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(
                FUN_00475550(entry, field_94->FUN_00477690(), 1));
        vehicle->FUN_0054b6f0(field_94->FUN_00477df0());
        vehicle->FUN_00556bb0(field_94);
        DAT_00767abc = level;
        release(vehicle);
    }
}

void Class_00730a1c::FUN_00471430(Class_0072b6fc *vehicle)
{
    field_a0--;
    field_a4[part_index(this, vehicle->FUN_00477690())]--;
    field_b4 = 0;
    FUN_00471190();
}

void Class_00730a1c::FUN_00471650(Class_0072c744 *)
{
    FUN_004710c0();
}

// The first of those waiting whose slot 40 returns 1 sent to the building of
// kind 0x1c, one at a time
void Class_00730a1c::FUN_00471660()
{
    int i = -1;
    while (List<ByDeleting>::next_live(field_b8, i)) {
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(field_b8->field_4[i]);
        if (vehicle)
            ++vehicle->field_8;
        if (vehicle->FUN_004776d0(0) && !field_b4) {
            field_b4 = 1;
            ((Type_00455890 *)&field_b8)->FUN_0056cbf0(i);
            i--;
            if (field_94) {
                Class_0073a940 *level = DAT_00767abc;
                DAT_00767abc = field_94->FUN_00477690()->FUN_004c82b0();
                field_a4[part_index(this, field_94->FUN_00477690())]++;
                vehicle->FUN_004776b0(field_94->FUN_00477690());
                vehicle->FUN_0054b6f0(field_94->FUN_00477df0());
                vehicle->FUN_00556bb0(field_94);
                DAT_00767abc = level;
            }
        }
        release(vehicle);
    }
}

// The last order of a number for a level's part taken back, and paid back
void Class_00730a1c::FUN_00472070(int level, int number)
{
    Class_00733b90 *part = field_8[level];
    if (part)
        for (int i = field_d4.field_8 - 1; i >= 0; i--)
            if (field_d4.field_4[i].field_4->field_1c == number
                && field_d4.field_4[i].field_8 == part) {
                if (field_d4.field_4[i].field_18)
                    field_d4.field_4[i].field_8->FUN_004c90d0(field_d4.field_4[i].field_14,
                                                              field_d4.field_4[i].field_1c);
                field_d4.remove_at(i);
                return;
            }
}

void Class_00730a1c::FUN_004725e0(Class_0072b6fc *vehicle, int count)
{
    field_fc -= count;
    field_100[part_index(this, vehicle->FUN_00477690())] -= count;
}

void Class_00730a1c::FUN_00472650(int a, int x, int y, int z, int angle, int number,
                                  Class_0073d150 *orderer)
{
    for (int i = 0; i < field_e8.field_8; i++) {
        Type_0046b560 *order = &field_e8.field_4[i];
        if (x == order->field_4->field_10[0] && y == order->field_4->field_10[1]
            && z == order->field_4->field_10[2] && angle == order->field_4->field_10[3] << 6
            && number == order->field_4->field_1c && orderer == order->field_c) {
            field_e8.remove_at(i);
            return;
        }
    }
}

// The orders of a tick: the ticks left of those paid for; then once a second
// each paid for if its part can, and sent once its ticks are over and there's
// room (7 in all). One whose orderer has gone is dropped, and paid back.
void Class_00730a1c::FUN_00472760()
{
    int count = field_d4.field_8;
    int i;
    for (i = 0; i < count; i++) {
        Type_0046b560 *order = &field_d4.field_4[i];
        if (order->field_18 && order->field_20 > 0)
            order->field_20--;
    }
    if (field_110 > 0) {
        field_110--;
        return;
    }
    field_110 = 20;
    for (i = 0; i < count;) {
        Type_0046b560 *order = &field_d4.field_4[i];
        if (order->field_c && ((BYTE)~(order->field_c->field_4 >> 1) & 1)) {
            if (order->field_18)
                order->field_8->FUN_004c90d0(order->field_14, order->field_1c);
            field_d4.remove_at(i);
            count--;
            continue;
        }
        if (!order->field_18 && order->field_8->field_48 >= order->field_14) {
            order->field_8->FUN_004c9110(order->field_14, order->field_1c);
            order->field_18 = 1;
        }
        if (order->field_18 && order->field_20 <= 0 && field_fc + order->field_10 <= 6) {
            if (!FUN_00472340(order->field_4, order->field_8, order->field_c, order->field_24,
                              order->field_28, order->field_2c, order->field_30))
                order->field_8->FUN_004c90d0(order->field_14, order->field_1c);
            field_d4.remove_at(i);
            count--;
            continue;
        }
        i++;
    }
}

void Class_00730a1c::FUN_00472bf0(Class_0072b6fc *transport)
{
    if (!field_15c)
        field_15c = new_array(field_15c);
    add_inline(field_15c, transport);
}

// Whether the transport waits at the building or is on its way to it: the
// building it's by, or one of its level whose place is the transport's
int Class_00730a1c::FUN_00473090(Class_0072c744 *building)
{
    if (field_158) {
        if ((field_158->field_110 == 0 || field_158->field_110 == 2)
            && field_158->field_128 == building->FUN_00477690() && building->FUN_004346d0())
            return 1;
        Class_007398f0 *transport = field_158;
        if (transport->field_110 == 1) {
            Class_00733b90 *part = building->FUN_00477690();
            if (transport->FUN_00477690() != part)
                return 0;
            Type_004127b0 position;
            int a;
            building->FUN_00434600(&position, &a);
            if (((field_158->field_24.field_0 ^ position.field_0) & ~0xff) == 0
                && ((field_158->field_24.field_2 ^ position.field_2) & ~0xff) == 0)
                return 1;
        }
    }
    return 0;
}

// --- its constructor and destructor -------------------------------------------

// The step the rate research takes time at, by how many labs (0x46ef20)
extern "C" const float DAT_007455a4;

static __forceinline void clear_position(Type_004127b0 *position)
{
    position->field_0 = 0;
    position->field_2 = 0;
    position->field_4 = 0;
}

Class_00730a1c *Class_00730a1c::FUN_0046b990()
{
    int i;
    ((Class_0073d138 *)this)->FUN_006ffb60();
    field_18.field_0 = 0;
    field_18.init();
    field_58 = 0;
    construct_array(&field_70);
    field_94 = 0;
    field_98 = 0;
    field_9c = 0;
    field_b8 = 0;
    construct_array(&field_c0);
    construct_array(&field_d4);
    construct_array(&field_e8);
    construct_array(&field_114);
    field_12c = 0;
    field_158 = 0;
    field_15c = 0;
    Type_004127b0 *position = field_160;
    for (i = 3; i--; position++)
        clear_position(position);
    for (i = 0; i < 20; i++)
        field_1d4[i] = 0;
    set_vftable(this, &vftable);
    Class_00735134 *research = (Class_00735134 *)FUN_006f32e0(sizeof(Class_00735134));
    field_54 = research ? research->FUN_005281c0() : 0;
    field_1c = *(const Type_0046de70 *)&DAT_0073ded8;
    field_30 = 1;
    field_38 = field_34 = FUN_004c8120(1);
    field_3c = 0;
    WORD bits = field_30;
    field_3e = bits;
    field_44 = field_40 = ~bits;
    field_42 = 0;
    field_6c = 0;
    field_6e = 0;
    for (i = 0; i < 4; i++)
        field_8[i] = 0;
    field_a0 = 0;
    for (i = 0; i < 4; i++)
        field_a4[i] = 0;
    field_b4 = 0;
    field_bc = 0;
    field_84 = 0;
    field_88 = 0;
    field_8c = 0;
    field_90 = 0;
    field_fc = 0;
    for (i = 0; i < 4; i++)
        field_100[i] = 0;
    field_110 = 0;
    field_128 = -1;
    field_130 = 0;
    for (i = 0; i < 4; i++)
        field_134[i] = 0;
    field_144 = DAT_007455a4;
    field_148 = 0;
    field_14c = 0;
    field_154 = 0;
    field_48 = 2;
    field_4c = 0;
    field_50 = 0;
    field_5c = 1;
    field_60 = 1;
    field_64 = 150000;
    field_68 = 0;
    for (i = 0; i < 3; i++)
        field_160[i].field_4 = 0xffff;
    for (i = 0; i < 3; i++)
        field_174[i] = 0;
    field_180 = 0;
    for (i = 0; i < 20; i++)
        field_184[i] = 0;
    Class_0073aa64 *made = (Class_0073aa64 *)FUN_006f32e0(sizeof(Class_0073aa64));
    made = made ? made->FUN_00573920(this) : 0;
    if (field_58)
        field_58->give_up();
    field_58 = made;
    field_224 = 1;
    field_228 = 1;
    return this;
}

Class_00730a1c *Class_00730a1c::FUN_0046bc90(unsigned flags)
{
    FUN_0046bdb0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A list's array given back, if it has one
template <class A>
static __forceinline void drop_list(A *&list)
{
    if (list) {
        delete_array(list);
        list = 0;
    }
}

void Class_00730a1c::FUN_0046bdb0()
{
    int i;
    Class_0073d150 **unit;
    set_vftable(this, &vftable);
    if (field_54)
        field_54->FUN_005283f0(1);
    for (i = 0; i < 4; i++)
        if (field_8[i])
            field_8[i]->FUN_004c7500(1);
    unit = &field_1d4[20];
    for (i = 20; i--; )
        let_go(*--unit);
    drop_list(field_15c);
    let_go(field_158);
    drop_list(field_12c);
    field_114.FUN_00474a60();
    field_e8.FUN_004747b0();
    field_d4.FUN_004747b0();
    field_c0.FUN_00474320();
    drop_list(field_b8);
    drop_list(field_9c);
    drop_list(field_98);
    let_go(field_94);
    destruct_array(&field_70, &Class_0072b6b0::vftable, field_70.field_4);
    if (field_58)
        field_58->give_up();
    field_18.release();
    field_18.field_0 = 0;
    set_vftable(this, &Class_0072b394::vftable);
}

// Parts, which aren't held: nothing to let go of
static __forceinline void destruct_elements(Class_00733b90 **elements, int count)
{
    for (; count--; elements++)
        ;
}

// --- its parts and the times between levels --------------------------------------

void Class_00730a1c::FUN_00472a50(Class_00739eac *parts)
{
    if (parts->field_8 > 0)
        parts->field_8 = 0;
    for (int i = 0; i < 4; i++)
        if (field_8[i] && field_8[i]->field_26 == 2 && FUN_005729e0(i)) {
            Class_00733b90 *part = field_8[i];
            int index = parts->field_8;
            array_set_size(parts, index + 1);
            parts->field_4[index] = part;
        }
}

// A part's level's index
static __forceinline int level_of(Class_00733b90 *part)
{
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == part->FUN_004c82b0())
            return i;
    return -1;
}

// A level's place among them, or -1
static __forceinline int level_index(Class_0073a940 *level)
{
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == level)
            return i;
    return -1;
}

// The time between two levels, by the missions' table: the base's level is 0
static __forceinline int time_between(int a, int b)
{
    if (a == b)
        return 0;
    if (a == 0)
        return DAT_009d091c[DAT_009d0930[0]].field_20[b];
    if (b == 0)
        return DAT_009d091c[DAT_009d0930[0]].field_20[a];
    return DAT_009d091c[DAT_009d0930[a - 1]].field_20[b - 1];
}

int Class_00730a1c::FUN_00472e90(Class_00733b90 *from, Class_00733b90 *to)
{
    int a = level_of(from);
    int b = level_of(to);
    return time_between(a, b);
}

// The ground's height by tile
extern "C" WORD DAT_0099c8b8[256][256];

// The ticks until the transport is at the building's height over it, or out
// of its level: the way up or down at its speed (its entry's +0x7c), then
// the time between the levels
int Class_00730a1c::FUN_00473190(Class_0072c744 *building)
{
    if (field_158) {
        int time;
        Class_007398f0 *transport = field_158;
        if (transport->field_110 == 1)
            return (transport->field_24.field_4 - transport->field_f4.field_4)
                   / transport->field_10[0x7c / 4];
        int ground = DAT_0099c8b8[high_byte(building->field_24.field_2)][high_byte(building->field_24.field_0)];
        if (ground + 0x1000 >= 0x1f00)
            time = (0x1f00 - transport->field_10[0x88 / 4] - ground)
                   / transport->field_10[0x7c / 4];
        else
            time = (0x1000 - transport->field_10[0x88 / 4]) / transport->field_10[0x7c / 4];
        if (transport->field_110 == 0)
            time += transport->field_114;
        else {
            time += (transport->field_f4.field_4 - transport->field_24.field_4)
                    / transport->field_10[0x7c / 4];
            Class_00733b90 *to = building->FUN_00477690();
            Class_00733b90 *from = transport->FUN_00477690();
            int a = level_of(from);
            int b = level_of(to);
            time += time_between(a, b);
        }
        return time;
    }
    return 0;
}

// --- money on its way ------------------------------------------------------------

static __forceinline const int &smaller(const int &a, const int &b)
{
    return b < a ? b : a;
}

// Money sent to the base as a mission ends: a time it takes the shorter, the
// more there is to carry it, by the race
void Class_00730a1c::FUN_00473630()
{
    Type_00473630 money;
    int amount;
    int count;
    int a, b, c;
    Class_00733b90 *part;
    if (field_48 != 1)
        return;
    part = field_8[0];
    if (!part || !part->FUN_004d0640(&amount) || !part->FUN_004cffe0())
        return;
    money.field_0 = amount;
    money.field_4 = 2000;
    switch (field_2c) {
    case 1:
        a = part->FUN_004d0190();
        b = part->FUN_004d0520();
        count = b < a ? b : a;
        money.field_8 = count > 0 ? 600 / count : 600;
        break;
    case 2:
        a = part->FUN_004d02c0();
        b = part->FUN_004d03f0();
        c = part->FUN_004d0520();
        b = smaller(b, c);
        count = b < a ? b : a;
        money.field_8 = count > 0 ? 600 / count : 600;
        break;
    case 3:
        count = part->FUN_004d0520();
        money.field_8 = count > 0 ? 600 / count : 600;
        break;
    default:
        return;
    }
    money.field_c = money.field_8;
    field_c0.add(money);
}

void Class_00730a1c::FUN_004738c0()
{
    int count = field_c0.field_8;
    int i = 0;
    while (i < count) {
        if (field_c0.field_4[i].field_c-- <= 0) {
            field_c0.field_4[i].field_c = field_c0.field_4[i].field_8;
            if (field_94 && field_94->field_114) {
                if (field_c0.field_4[i].field_0 > field_c0.field_4[i].field_4) {
                    field_94->FUN_00423f10(field_c0.field_4[i].field_4);
                    field_c0.field_4[i].field_0 -= field_c0.field_4[i].field_4;
                } else {
                    field_94->FUN_00423f10(field_c0.field_4[i].field_0);
                    field_c0.remove_at(i);
                    count--;
                    continue;
                }
            }
        }
        i++;
    }
}

int Class_00730a1c::FUN_004739b0()
{
    int sum = 0;
    for (int i = 0; i < field_c0.field_8; i++)
        sum += field_c0.field_4[i].field_0;
    return sum;
}

Type_0046e880 *Type_0046e880::FUN_0046b960()
{
    field_0 = -1;
    field_4 = 0;
    field_8 = 0;
    for (int i = 0; i < 4; i++)
        field_c[i] = 0;
    field_1c = 0;
    field_20 = 0;
    field_24 = 0;
    field_28 = -1;
    return this;
}

// --- the vehicles between its buildings ----------------------------------------

// The first of the buildings kept waiting (+0x98) that's to be served (bit 1)
// taken out, and a vehicle sent for it; the ones before it that aren't any
// more are dropped
void Class_00730a1c::FUN_00471190()
{
    int i = -1;
    int first = -1;
    if (!field_98)
        return;
    if (!((Type_00455890 *)&field_98)->FUN_00455890(&first))
        FUN_0056d130(&field_98);
    if (!field_98)
        return;
    Class_0072c744 *building = 0;
    while (List<ByDestructor>::next_live(field_98, i)) {
        hold(building, static_cast<Class_0072c744 *>(field_98->field_4[i]));
        if (building->field_4 & 2) {
            List<ByDeleting>::remove(field_98, i);
            break;
        }
        Class_0073d150 *none = DAT_00730a14;
        release(building);
        building = (Class_0072c744 *)none;
        List<ByDeleting>::remove(field_98, i);
        i--;
    }
    if (building) {
        FUN_00470d00(building);
        release(building);
    }
}

// A vehicle back from a building, which is taken from those being served
// (+0x9c): if it's with money it goes on to the building of kind 0x1c, once
// the way there is over, else another can be sent
void Class_00730a1c::FUN_004706b0(Class_0072b6fc *a, Class_0072c744 *building, int money)
{
    int i = -1;
    while (List<ByDestructor>::next_live(field_9c, i)) {
        if (field_9c->field_4[i] == building) {
            Class_0072bcd4 *list = field_9c;
            List<ByDeleting>::remove_at(list, i);
            if (field_9c->field_8 == 0)
                FUN_0056d130(&field_9c);
            break;
        }
    }
    field_a4[part_index(this, a->FUN_00477690())]--;
    if (money && field_94) {
        a->FUN_004776b0(field_94->FUN_00477690());
        if (!field_b8)
            field_b8 = (Class_0072bcd4 *)new_array((Class_00730ab8 *)0);
        add(field_b8, a);
        int ticks;
        if (field_94) {
            int from = level_index(field_94->FUN_00477690()->FUN_004c82b0());
            int to = level_index(building->FUN_00477690()->FUN_004c82b0());
            ticks = time_between(from, to);
        } else {
            ticks = 0;
        }
        static_cast<Class_0073933c *>(a)->FUN_00556d00(ticks);
        if (building && building->field_4 & 2)
            building->FUN_00423af0();
        return;
    }
    field_a0--;
    FUN_00471190();
}

// One of its vehicles destroyed, by its kind
void Class_00730a1c::FUN_004709e0(Class_0072b6fc *a)
{
    Class_00730aec *object = a;
    if ((object->FUN_00404110() & 0x1040101) == 0x1040101) {
        // with a vehicle that was ordered
        field_fc--;
        field_100[part_index(this, object->FUN_00477690())]--;
        return;
    }
    if ((object->FUN_00404110() & 0x2040101) == 0x2040101) {
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(a);
        switch (vehicle->field_10[0x84 / 4]) {
        case 1:
            field_a0--;
            field_a4[part_index(this, vehicle->FUN_00477690())]--;
            if (vehicle->field_108 == 1 || vehicle->field_108 == 6 || vehicle->field_108 == 2) {
                int i = -1;
                while (List<ByDeleting>::next_live(field_9c, i))
                    if (field_9c->field_4[i] == vehicle->field_110) {
                        ((Type_00455890 *)&field_9c)->FUN_0056cbf0(i);
                        break;
                    }
            }
            if (vehicle->field_108 == 1 || vehicle->field_108 == 6) {
                FUN_00470d00(vehicle->field_110);
                return;
            }
            if (vehicle->field_108 == 2) {
                FUN_00471190();
                return;
            }
            if (vehicle->field_108 == 4 || vehicle->field_108 == 7 || vehicle->field_108 == 5) {
                field_b4 = 0;
                return;
            }
            FUN_00471190();
            return;
        case 3:
        case 4:
            field_bc = 0;
            if (vehicle->field_108 == 4 || vehicle->field_108 == 9 || vehicle->field_108 == 7) {
                FUN_004710c0();
                return;
            }
        case 2:
            if (field_94)
                field_94->FUN_00423f50();
            break;
        }
        return;
    }
    if ((object->FUN_00404110() & 0x4040101) == 0x4040101 && object == field_158) {
        // the transport between the base and the mission: another made
        clear(field_158, DAT_00730a14);
        for (int i = 0; i < 4; i++)
            if (field_8[i] && field_8[i]->field_26 == 1 && field_8[i]->FUN_004cf3d0()) {
                field_8[i]->FUN_004cf8a0(field_8[i]->FUN_004cf3d0());
                return;
            }
    }
}
