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
#include "lists.h"
#include "stream.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
extern "C" Class_0073d150 *const DAT_00730a14;


// Ticks a second (20)
extern "C" int DAT_00740f20;

// Whether a level is one of those in 0x9d0908's bits
extern "C" unsigned __stdcall FUN_005729e0(BYTE level);

// A cell drawn and its objects told, after its bits changed
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);

// The level whose part is in turn
extern "C" Class_0073a940 *DAT_00767abc;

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

int Class_00730a1c::FUN_0046c660(Class_0073d08c *stream)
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

int Class_00730a1c::FUN_0046cda0(Class_0073d08c *stream)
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
    while (List<Inline>::next_live(cell, i))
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
        Class_0073933c *vehicle =
            (Class_0073933c *)(Class_0072b6fc *)FUN_00475550(entry, building->FUN_00477690(), 1);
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
        Class_0073933c *vehicle =
            (Class_0073933c *)(Class_0072b6fc *)FUN_00475550(entry, field_94->FUN_00477690(), 1);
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
            if (((field_158->field_28.field_0 ^ position.field_0) & ~0xff) == 0
                && ((field_158->field_28.field_2 ^ position.field_2) & ~0xff) == 0)
                return 1;
        }
    }
    return 0;
}
