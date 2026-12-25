// A player's own small functions (Player): its name, its production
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
#include "race.h"
#include "objectkind.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_00730a14 = 0;


// Ticks a second (20)
extern "C" int g_ticks_a_second;

// Whether a level is one of those in 0x9d0908's bits
extern "C" unsigned __stdcall FUN_005729e0(int level);

// A cell drawn and its objects told, after its bits changed
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);

// The level whose part is in turn

// The ground's height, by tile
extern "C" WORD g_ground_height[256][256];

// The name of a computer's player that's given none
extern "C" WideText DAT_00789db4;

// A player's bits of the 128 by 64 cells of both layers, read and written as
// one bit a cell (0x46c660, 0x46cda0)
extern "C" unsigned DAT_00767b70[256];

// The orders from the orbit, inline (src/orbit.cpp has the same)
static __forceinline void copy_order(OrderedVehicle *to, const OrderedVehicle *from)
{
    hold(to->command, from->command);
    to->field_8 = from->field_8;
    hold(to->field_c, from->field_c);
    to->field_10 = from->field_10;
    to->field_14 = from->field_14;
    to->field_18 = from->field_18;
    to->field_1c = from->field_1c;
    to->field_20 = from->field_20;
    to->field_24 = from->field_24;
    to->field_28 = from->field_28;
    to->field_2c = from->field_2c;
    to->field_30 = from->field_30;
    to->field_34 = from->field_34;
    to->field_38 = from->field_38;
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &Class_00730a18::vftable);
    let_go(order->field_c);
    let_go(order->command);
}

// One added at the end, inline
static __forceinline void add(Class_00730a68 *orders, const OrderedVehicle *order)
{
    int index = orders->count;
    orders->FUN_00474350(index + 1, -1, 1);
    copy_order(&orders->elements[index], order);
}

// A part of the player's by its level's place among them, or -1
static __forceinline int part_index(Player *player, PlayerPart *part)
{
    for (int i = 0; i < 4; i++)
        if (part == player->parts[i])
            return i;
    return -1;
}

// The ground's height under a position
extern "C" WORD g_ground_height[256][256];
#define GROUND(position) g_ground_height[((const BYTE *)&(position).field_2)[1]][((const BYTE *)&(position).field_0)[1]]

// One added at the end, inline
static __forceinline void add_order(Class_00730a68 *orders, const OrderedVehicle *from)
{
    int index = orders->count;
    orders->FUN_00474350(index + 1, -1, 1);
    OrderedVehicle *to = &orders->elements[index];
    hold(to->command, from->command);
    to->field_8 = from->field_8;
    hold(to->field_c, from->field_c);
    to->field_10 = from->field_10;
    to->field_14 = from->field_14;
    to->field_18 = from->field_18;
    to->field_1c = from->field_1c;
    to->field_20 = from->field_20;
    to->field_24 = from->field_24;
    to->field_28 = from->field_28;
    to->field_2c = from->field_2c;
    to->field_30 = from->field_30;
    to->field_34 = from->field_34;
    to->field_38 = from->field_38;
}

// The player's part in the base, or 0
static __forceinline PlayerPart *base_part(Player *player)
{
    for (int i = 0; i < 4; i++)
        if (player->parts[i] && player->parts[i]->is_base == 1)
            return player->parts[i];
    return 0;
}

// A string set to share another's buffer, through a copy of it
static __forceinline void share_copy(WideText &string, const WideText &other)
{
    WideText copy;
    copy.buffer = other.buffer;
    copy.buffer->references++;
    string.release();
    string.buffer = copy.buffer;
    string.buffer->references++;
    copy.release();
}

static __forceinline PlayerPart *new_part()
{
    PlayerPart *part = (PlayerPart *)allocate_cleared(sizeof(PlayerPart));
    return part ? part->construct() : 0;
}

// Set as alliances change (0x469920 is all it does)

ObjectArray *ObjectArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

int Class_0073d16c::release_reference()
{
    if (--references == 0) {
        Class_0073d16c *self = this;
        if (self)
            self->deleting_destructor(1);
        return 0;
    }
    return references;
}

void Player::FUN_0046ddc0(const WCHAR *name)
{
    field_18.assign(name);
}

const WCHAR *Player::FUN_0046de30()
{
    return field_18.buffer->text;
}

void Player::FUN_0046de40(WideText *out)
{
    out->release();
    out->buffer = field_18.buffer;
    out->buffer->references++;
}

void Player::FUN_0046de70(const Type_0046de70 *from)
{
    field_1c = *from;
}

Type_0046de70 Player::FUN_0046dea0()
{
    return field_1c;
}

PlayerResearch *Player::get_research()
{
    return research;
}

Class_0073aa64 *Player::FUN_0046def0()
{
    return field_5c;
}

void Player::FUN_0046df00(int level)
{
    if (parts[level])
        parts[level]->FUN_004ca940();
}

void Player::FUN_0046f830(ProductionRecord *record)
{
    int id = research->FUN_0052c2f0(record);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->FUN_004cdb90(id);
}

void Player::FUN_0046f870(ProductionRecord *record)
{
    int change = research->FUN_0052c320(record);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->FUN_004cda70(record->record_id, -1, change);
}

void Player::FUN_0046f8c0(int id)
{
    research->FUN_0052c9e0(id);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->FUN_004cda70(id, -1, 0);
    field_5c->FUN_005759c0(id);
}

void Player::FUN_0046f910(int id, int other)
{
    research->FUN_0052cd30(id, other);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->FUN_004cda70(id, other, 3);
}

void Player::FUN_0046f960(Player *other)
{
    if (other && other->race == race)
        research->FUN_005296d0(other);
}

void Player::FUN_0046f990(Level *level)
{
    int left = (unsigned)level->edges.left / 4;
    int right = (unsigned)level->edges.right / 4;
    int top = (unsigned)level->edges.top / 4;
    int bottom = (unsigned)level->edges.bottom / 4;
    for (int layer = 0; layer < 2; layer++)
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++)
                DAT_00767f70[layer][y][x] |= player_bit;
}

void Player::FUN_0046fbc0(Level *level, int layer)
{
    RECT &edges_of = level->edges;
    RECT *edges = &edges_of;
    int left = edges->left >> 2;
    int top = edges->top >> 2;
    int right = (edges->right - 1) >> 2;
    int bottom = (edges->bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            WORD bits = DAT_00767f70[layer][y][x];
            WORD friends = (field_42 | field_3e) & bits;
            if (friends) {
                DAT_00767f70[layer][y][x] = field_44 & field_40 & bits;
                WORD shown = (field_42 | field_3e) & DAT_0078b094 & bits;
                if (shown)
                    FUN_0046fa20(x, y, layer);
            }
        }
}

void Player::FUN_0046fc70(WORD bits)
{
    if (!(player_bit & bits)) {
        for (int k = 0; k < 16; k++)
            if ((bits & (1 << k)) && g_players[k])
                g_players[k]->FUN_0046fce0(player_bit);
        FUN_0046fce0(bits);
        FUN_00469920();
    }
}

int Player::FUN_00470340()
{
    if (field_74.count == 0)
        return -1;
    return field_74.elements[0];
}

void Player::FUN_00470360(Building *building)
{
    hold(field_98, building);
}

void Player::FUN_004703b0(Building *building)
{
    if (field_98 == building) {
        clear(field_98, DAT_00730a14);
    }
}

int Player::FUN_004729c0(int level)
{
    return parts[level] && FUN_005729e0(level);
}

PlayerPart *Player::FUN_004729f0()
{
    for (int level = 0; level < 4; level++)
        if (parts[level] && parts[level]->is_base == 0)
            return parts[level];
    return 0;
}

PlayerPart *Player::FUN_00472a20()
{
    for (int level = 0; level < 4; level++)
        if (parts[level] && parts[level]->is_base == 1)
            return parts[level];
    return 0;
}

void Player::FUN_00472e40(Transport *transport)
{
    hold(this->transport, transport);
}

int Player::FUN_00472f60(MapObject *object)
{
    if (transport) {
        Transport *transport = this->transport;
        PlayerPart *part = object->player_part();
        if (transport->player_part() != part) {
            if (this->transport->waiting() || this->transport->leaving())
                return 1;
            if (this->transport->transport_state == 2) {
                PlayerPart *its_own = this->transport->field_128;
                if (its_own != object->player_part())
                    return 1;
            }
        }
    }
    return 0;
}

void Player::FUN_00472ff0(MapObject *object)
{
    if (transport) {
        int type;
        if (object->player_part()->is_base == 0) {
            type = 0x14b;
        } else if (object->player_part()->is_base == 1) {
            type = 0x14c;
        } else if (object->player_part()->get_level_index() == 1) {
            type = 0x14d;
        } else if (object->player_part()->get_level_index() == 3) {
            type = 0x14e;
        } else {
            type = object->player_part()->player->FUN_00472a20()->get_level_index() == 1
                ? 0x14d : 0x14e;
        }
        UnitCommand *command = make_command(type);
        command->parameters[0] = level_index(object->player_part()->get_level());
        transport->give_command(command);
        command->give_up();
    }
}

void Player::FUN_00473380(const char *name, int enabled)
{
    research->FUN_0052db90(name, enabled);
    int item = g_parameters.FUN_004ba6b0(name);
    if (item != -1)
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->FUN_004cdc00(item, enabled);
}

void Player::FUN_004733d0(int level, const char *name, int enabled)
{
    research->FUN_0052d750(level, name, enabled);
    int entry = g_parameters.find_entry(name);
    if (entry != -1 && parts[level])
        parts[level]->FUN_004cdbe0(entry, enabled);
}

void Player::FUN_00473420(const Position *position)
{
    const Position *last = &field_178[field_198 > 0 ? field_198 - 1 : 2];
    if (position->x != last->x || position->y != last->y
        || position->z != last->z) {
        Position *kept = &field_178[field_198];
        kept->x = position->x;
        kept->y = position->y;
        kept->z = position->z;
        field_18c[field_198] = g_ticks_a_second * 30;
        field_198 = (field_198 + 1) % 3;
    }
}

int Player::FUN_004734c0()
{
    return field_6c < field_68 ? field_68 - field_6c : 0;
}

void Player::FUN_004734d0(int amount)
{
    field_6c += amount;
}

void Player::FUN_004734f0(int amount)
{
    field_6c -= amount;
}

// Kept only if it's a live vehicle (the bits 0xc00101 of its kind)
void Player::LS_00475090(int number, CountedObject *object, int a)
{
    if (number >= 0 && number < 20) {
        if (object && IS_A(object, OBJECT_VEHICLE)
            && (object->flags & 2 || a)) {
            hold(script_units[number], object);
            field_23c[number] = a;
        } else {
            let_go(script_units[number]);
            script_units[number] = 0;
            field_23c[number] = 0;
        }
    }
}

// The scripts' unit, let go of first if it's no longer on the map and wasn't
// to be kept off it
CountedObject *Player::FUN_004735b0(int number)
{
    if (number < 0 || number >= 20)
        return 0;
    if (script_units[number] && ((BYTE)~(script_units[number]->flags >> 1) & 1)
        && !field_23c[number]) {
        clear(script_units[number], DAT_00730a14);
        return script_units[number];
    }
    return script_units[number];
}

int Player::FUN_0046c660(Stream *stream)
{
    stream->read(DAT_00767b70, sizeof DAT_00767b70);
    int bit = 0;
    for (int layer = 0; layer < 2; layer++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                WORD &cell = DAT_00767f70[layer][y][x];
                if (DAT_00767b70[bit >> 5] & (1 << (bit & 31)))
                    cell |= player_bit;
                else
                    cell &= ~player_bit;
                bit++;
            }
    return 1;
}

int Player::FUN_0046cda0(Stream *stream)
{
    int bit = 0;
    memset(DAT_00767b70, 0, sizeof DAT_00767b70);
    for (int layer = 0; layer < 2; layer++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                if (DAT_00767f70[layer][y][x] & player_bit)
                    DAT_00767b70[bit >> 5] |= 1 << (bit & 31);
                bit++;
            }
    stream->write(DAT_00767b70, sizeof DAT_00767b70);
    return 1;
}

void Player::FUN_0046ce30()
{
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->FUN_004c8000();
}

// Slot 6: the player set up, with a part in each level there is
int Player::FUN_0046ce50(int bits, int colour, int race, int a, int shown,
                         const WCHAR *name)
{
    player_bit = (WORD)bits;
    field_34 = FUN_004c8120((WORD)bits);
    this->colour = colour;
    field_54 = shown;
    field_4c = a;
    if (name)
        field_18.assign(name);
    else if (a == 1)
        share_copy(field_18, DAT_00789db4);
    else
        share_copy(field_18, LSDAT_0077ade0);
    field_42 = player_bit;
    field_3c = 0;
    field_3e = 0;
    field_44 = ~player_bit;
    field_48 = ~player_bit;
    field_46 = 0;
    this->race = race;
    research->start_research(this, race);
    for (int level = 0; level < 4; level++)
        if (g_levels[level]) {
            PlayerPart *part = new_part();
            part->FUN_004c8100();
            parts[level] = part;
            part->FUN_004c8150(this);
            part->FUN_004c8270(g_levels[level], 0);
        }
    return 1;
}

void Player::FUN_0046d000(RunningScript *script)
{
    if (parts[0] && parts[0]->get_ai())
        parts[0]->get_ai()->FUN_00579c80(script);
}

// Slot 9: a part made for a level that's been added
void Player::FUN_0046d030(Level *level, int base)
{
    research->FUN_005289b0(level_index(level));
    PlayerPart *part = new_part();
    part->FUN_004c8100();
    parts[level_index(level)] = part;
    part->FUN_004c8150(this);
    part->FUN_004c8270(level, (BYTE)base);
    FUN_0046f990(level);
}

// Slot 7, its tick: its parts', the scripts' units no longer on the map let
// go of, the vehicles that wait for its transport, its orders, its research,
// the positions kept, and its +0x58's
int Player::FUN_0046df20(int a)
{
    if (field_60) {
        field_60 = 0;
        research->FUN_005294e0();
    }
    for (int level = 0; level < 4; level++)
        if (parts[level]) {
            g_current_level = g_levels[level];
            parts[level]->FUN_004c86b0(a);
        }
    for (int number = 0; number < 20; number++)
        if (script_units[number] && ((BYTE)~(script_units[number]->flags >> 1) & 1)
            && !field_23c[number]) {
            clear(script_units[number], DAT_00730a14);
        }
    FUN_00471660();
    int i = -1;
    while (List<ByDeleting>::next_live(field_174, i)) {
        Transport *transport = static_cast<Transport *>(field_174->elements[i]);
        if (transport)
            ++transport->references;
        if (transport->FUN_004776d0(0)) {
            Level *level = g_current_level;
            if (transport->field_128)
                g_current_level = transport->field_128->get_level();
            ((ListSlot *)&field_174)->FUN_0056cbf0(i);
            i--;
            transport->FUN_00558b70();
            g_current_level = level;
        }
        release(transport);
    }
    FUN_00472760();
    FUN_0046f200();
    for (int k = 0; k < 3; k++)
        if (field_18c[k] > 0 && --field_18c[k] == 0) {
            field_178[k].x = 0;
            field_178[k].y = 0;
            field_178[k].z = 0xffff;
        }
    FUN_004738c0();
    int count = field_29c.count;
    for (int n = 0; n < count;) {
        MapObject *object = static_cast<MapObject *>(field_29c.elements[n]);
        if (!(object->flags & 2)
            || object->player_part()->player->player_bit != player_bit) {
            remove_object(field_29c, n);
            count--;
        } else {
            n++;
        }
    }
    LS_00475810();
    field_5c->FUN_00573a20(a);
    return 1;
}

void Player::FUN_0046e2f0(Building *lab)
{
    int i = -1;
    while (List<Inline>::next_live(labs, i))
        if (labs->elements[i] == lab)
            return;
    if (!labs)
        labs = new_array(labs);
    add_inline(labs, lab);
    lab_count++;
    for (i = 0; i < 4; i++)
        if (parts[i] == lab->player_part())
            break;
    if (i < 4)
        field_14c[i]++;
    FUN_0046ef20();
    for (i = 0; i < 4; i++)
        if (parts[i])
            parts[i]->FUN_004cdbd0();
}

void Player::FUN_0046e680(Building *lab)
{
    int i = -1;
    while (List<Inline>::next_live(labs, i))
        if (labs->elements[i] == lab) {
            List<Inline>::remove(labs, i);
            lab_count--;
            for (i = 0; i < 4; i++)
                if (parts[i] == lab->player_part())
                    break;
            if (i < 4)
                field_14c[i]--;
            FUN_0046ef20();
            for (i = 0; i < 4; i++)
                if (parts[i])
                    parts[i]->FUN_004cdbd0();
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
    CellArray *&cell = g_cells[y * GRID_WIDTH + x];
    int i = -1;
    while (List<Inline>::next_live_at(cell, i))
        static_cast<MapObject *>(cell->elements[i])->vehicle()->FUN_00547ac0_s318(1);
}

// --- the vehicles of the orbit ----------------------------------------------

// A vehicle for a building, unless it's waiting or has one already
void Player::FUN_00470410(Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<ByDestructor>::next_live(field_9c, i)) {
        hold(held, field_9c->elements[i]);
        if (held == building) {
            release(held);
            return;
        }
    }
    i = -1;
    while (List<Inline>::next_live(field_a0, i)) {
        hold(held, field_a0->elements[i]);
        if (held == building) {
            release(held);
            return;
        }
    }
    FUN_00470d00(building);
    release(held);
}

void Player::FUN_00470d00(Building *building)
{
    if (!field_98)
        return;
    if (field_a4 < 5) {
        Level *level = g_current_level;
        g_current_level = building->player_part()->get_level();
        field_a4++;
        field_a8[part_index(this, building->player_part())]++;
        if (!field_a0)
            field_a0 = new_array(field_a0);
        add(field_a0, building);
        int entry = building->entry_values[0x110 / 4];
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(
                make_map_object(entry, building->player_part(), 1));
        vehicle->set_seen_by(building->FUN_00477df0());
        vehicle->FUN_00556bb0(building);
        g_current_level = level;
        release(vehicle);
        return;
    }
    if (!field_9c)
        field_9c = new_array(field_9c);
    add_inline(field_9c, building);
}

void Player::FUN_004710c0()
{
    if (!field_c0 && field_98) {
        Level *level = g_current_level;
        g_current_level = field_98->player_part()->get_level();
        field_c0 = 1;
        int entry = field_98->entry_values[0x110 / 4];
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(
                make_map_object(entry, field_98->player_part(), 1));
        vehicle->set_seen_by(field_98->FUN_00477df0());
        vehicle->FUN_00556bb0(field_98);
        g_current_level = level;
        release(vehicle);
    }
}

void Player::FUN_00471430(CActive *vehicle)
{
    field_a4--;
    field_a8[part_index(this, vehicle->player_part())]--;
    field_b8 = 0;
    FUN_00471190();
}

void Player::FUN_00471650(Building *)
{
    FUN_004710c0();
}

// The first of those waiting whose slot 40 returns 1 sent to the building of
// kind 0x1c, one at a time
void Player::FUN_00471660()
{
    int i = -1;
    while (List<ByDeleting>::next_live(field_bc, i)) {
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(field_bc->elements[i]);
        if (vehicle)
            ++vehicle->references;
        if (vehicle->FUN_004776d0(0) && !field_b8) {
            field_b8 = 1;
            ((ListSlot *)&field_bc)->FUN_0056cbf0(i);
            i--;
            if (field_98) {
                Level *level = g_current_level;
                g_current_level = field_98->player_part()->get_level();
                field_a8[part_index(this, field_98->player_part())]++;
                vehicle->set_player_part(field_98->player_part());
                vehicle->set_seen_by(field_98->FUN_00477df0());
                vehicle->FUN_00556bb0(field_98);
                g_current_level = level;
            }
        }
        release(vehicle);
    }
}

// The room an order's vehicle was given back, by its part's level too
static __forceinline void free_room(Player *player, OrderedVehicle *order)
{
    player->field_114 -= order->field_38;
    player->field_118[part_index(player, order->field_8)] -= order->field_38;
    order->field_38 = 0;
}

// The last order of a number for a level's part taken back, and paid back
void Player::FUN_00472070(int level, int number)
{
    PlayerPart *part = parts[level];
    if (part)
        for (int i = ordered_vehicles.count - 1; i >= 0; i--)
            if (ordered_vehicles.elements[i].command && ordered_vehicles.elements[i].command->field_1c == number
                && ordered_vehicles.elements[i].field_8 == part) {
                if (ordered_vehicles.elements[i].field_18)
                    ordered_vehicles.elements[i].field_8->FUN_004c90d0(ordered_vehicles.elements[i].field_14,
                                                                       ordered_vehicles.elements[i].field_1c);
                if (ordered_vehicles.elements[i].field_38 > 0)
                    free_room(this, &ordered_vehicles.elements[i]);
                ordered_vehicles.remove_at(i);
                return;
            }
}

// How far a vehicle is from 0x1300 above its tile's ground, where the room
// it takes is free again
static __forceinline int way_up(MapObject *vehicle)
{
    return g_ground_height[vehicle->position.y >> 8][vehicle->position.x >> 8]
        - vehicle->position.z + 0x1300;
}

static __forceinline int is_below(MapObject *vehicle)
{
    return vehicle->position.z
        < g_ground_height[vehicle->position.y >> 8][vehicle->position.x >> 8] + 0x1300;
}

// The room of some vehicles free again: at once, or after the ticks one
// still low needs to get up at its speed
void Player::FUN_004725e0(CActive *vehicle, int count, int speed)
{
    if (is_below(vehicle) && speed > 0) {
        OrderedVehicle order;
        order.FUN_0046b430();
        order.field_8 = vehicle->player_part();
        order.field_34 = way_up(vehicle) / speed;
        order.field_38 = count;
        add(&field_100, &order);
        ::destruct(&order);
    } else {
        field_114 -= count;
        field_118[part_index(this, vehicle->player_part())] -= count;
    }
}

void Player::FUN_00472650(int a, int x, int y, int z, int angle, int number,
                          CountedObject *orderer)
{
    for (int i = 0; i < field_ec.count; i++) {
        OrderedVehicle *order = &field_ec.elements[i];
        if (order->command) {
            if (x == order->command->parameters[0] && y == order->command->parameters[1]
                && z == order->command->parameters[2] && angle == order->command->parameters[3] << 6
                && number == order->command->field_1c && orderer == order->field_c) {
                field_ec.remove_at(i);
                return;
            }
        } else if (orderer == order->field_c) {
            field_ec.remove_at(i);
            return;
        }
    }
}

// The orders of a tick. First the vehicles on their way up (+0x100): one
// whose ticks are over frees its room. Then each order is paid for if its
// part can, its ticks counted, then those it has with its room taken; it's
// sent once both are over and there's room (7 in all). One whose orderer has
// gone is dropped, and paid back.
void Player::FUN_00472760()
{
    int count = field_100.count;
    int i;
    for (i = 0; i < count;) {
        OrderedVehicle *order = &field_100.elements[i];
        if (order->field_34 <= 0) {
            free_room(this, order);
            field_100.remove_at(i);
            count--;
        } else {
            order->field_34--;
            i++;
        }
    }
    count = ordered_vehicles.count;
    for (i = 0; i < count;) {
        OrderedVehicle *order = &ordered_vehicles.elements[i];
        if (order->field_c && ((BYTE)~(order->field_c->flags >> 1) & 1)) {
            if (order->field_18 && order->command)
                order->field_8->FUN_004c90d0(order->field_14, order->field_1c);
            if (order->field_38 > 0)
                free_room(this, order);
            ordered_vehicles.remove_at(i);
            count--;
            continue;
        }
        if (!order->field_18 && order->field_8->money >= order->field_14) {
            order->field_8->pay(order->field_14, order->field_1c);
            order->field_18 = 1;
        }
        if (order->field_18) {
            if (order->field_20 > 0)
                order->field_20--;
            if (order->field_18 && order->field_20 <= 0 && order->field_34 > 0) {
                if (order->field_38 == 0) {
                    if (field_114 + order->field_10 <= 6) {
                        order->field_38 = order->field_10;
                        field_114 += order->field_10;
                        field_118[part_index(this, order->field_8)] += order->field_10;
                    }
                } else if (--order->field_34 <= 0) {
                    free_room(this, order);
                }
            }
        }
        if (order->field_18 && order->field_20 <= 0 && order->field_34 <= 0
            && field_114 + order->field_10 <= 6) {
            if (!FUN_00472340(order->command, order->field_8, order->field_c, order->field_24,
                              order->field_28, order->field_2c, order->field_30)
                && order->command)
                order->field_8->FUN_004c90d0(order->field_14, order->field_1c);
            ordered_vehicles.remove_at(i);
            count--;
            continue;
        }
        i++;
    }
}

void Player::FUN_00472bf0(CActive *transport)
{
    if (!field_174)
        field_174 = new_array(field_174);
    add_inline(field_174, transport);
}

// Whether the transport waits at the building or is on its way to it: the
// building it's by, or one of its level whose place is the transport's
int Player::FUN_00473090(Building *building)
{
    if (transport) {
        if (transport->transport_state == 0 || transport->transport_state == 2) {
            PlayerPart *its_own = transport->field_128;
            if (its_own == building->player_part() && building->FUN_004346d0())
                return 1;
        }
        Transport *transport = this->transport;
        if (transport->transport_state == 1) {
            PlayerPart *part = building->player_part();
            if (transport->player_part() != part)
                return 0;
            Position position;
            int a;
            building->FUN_00434600(&position, &a);
            if (this->transport->position.x >> 8 == position.x >> 8
                && this->transport->position.y >> 8 == position.y >> 8)
                return 1;
        }
    }
    return 0;
}

// --- its constructor and destructor -------------------------------------------

// The step the rate research takes time at, by how many labs (0x46ef20)
extern "C" const float DAT_007455a4;

static __forceinline void clear_position(Position *position)
{
    position->x = 0;
    position->y = 0;
    position->z = 0;
}

Player *Player::construct()
{
    int i;
    ((SavedObject *)this)->construct();
    field_18.buffer = 0;
    field_18.init();
    field_5c = 0;
    construct_array(&field_74);
    field_98 = 0;
    field_9c = 0;
    field_a0 = 0;
    field_bc = 0;
    construct_array(&money_on_its_way);
    construct_array(&ordered_vehicles);
    construct_array(&field_ec);
    construct_array(&field_100);
    construct_array(&research_queue);
    labs = 0;
    transport = 0;
    field_174 = 0;
    Position *position = field_178;
    for (i = 3; i; i--, position++)
        clear_position(position);
    for (i = 0; i < 20; i++)
        script_units[i] = 0;
    construct_array(&field_29c);
    set_vftable(this, &vftable);
    PlayerResearch *research = (PlayerResearch *)allocate_cleared(sizeof(PlayerResearch));
    this->research = research ? research->construct() : 0;
    field_1c = *(const Type_0046de70 *)&g_no_guid;
    player_bit = 1;
    colour = field_34 = FUN_004c8120(1);
    field_3c = 0;
    WORD bits = player_bit;
    field_42 = bits;
    field_3e = 0;
    field_40 = 0xffff;
    field_48 = field_44 = ~bits;
    field_46 = 0;
    field_70 = 0;
    field_72 = 0;
    for (i = 0; i < 4; i++)
        parts[i] = 0;
    field_a4 = 0;
    for (i = 0; i < 4; i++)
        field_a8[i] = 0;
    field_b8 = 0;
    field_c0 = 0;
    field_88 = 0;
    field_8c = 0;
    field_90 = 0;
    field_94 = 0;
    field_114 = 0;
    for (i = 0; i < 4; i++)
        field_118[i] = 0;
    field_128 = 0;
    research_index = -1;
    lab_count = 0;
    for (i = 0; i < 4; i++)
        field_14c[i] = 0;
    field_15c = DAT_007455a4;
    field_160 = 0;
    field_164 = 0;
    field_16c = 0;
    field_4c = 2;
    field_50 = 0;
    field_54 = 0;
    field_60 = 1;
    field_64 = 1;
    field_68 = 150000;
    field_6c = 0;
    for (i = 0; i < 3; i++)
        field_178[i].z = 0xffff;
    for (i = 0; i < 3; i++)
        field_18c[i] = 0;
    field_198 = 0;
    for (i = 0; i < 20; i++)
        field_19c[i] = 0;
    Class_0073aa64 *made = (Class_0073aa64 *)allocate_cleared(sizeof(Class_0073aa64));
    made = made ? made->construct(this) : 0;
    if (field_5c)
        field_5c->give_up();
    field_5c = made;
    field_28c = 1;
    field_290 = 1;
    field_294 = 0;
    field_298 = 0;
    for (i = 0; i < 20; i++)
        field_23c[i] = 0;
    for (i = 0; i < 16; i++)
        field_2b0[i] = 0;
    return this;
}

Player *Player::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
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

void Player::destruct()
{
    int i;
    CountedObject **unit;
    set_vftable(this, &vftable);
    if (research)
        research->deleting_destructor(1);
    for (i = 0; i < 4; i++)
        if (parts[i])
            parts[i]->deleting_destructor(1);
    field_29c.destruct();
    unit = &script_units[20];
    for (i = 20; i--; )
        let_go(*--unit);
    if (field_174)
        FUN_0056d130((ObjectArray **)&field_174);
    let_go(transport);
    drop_list(labs);
    research_queue.destruct();
    field_100.destruct();
    field_ec.destruct();
    ordered_vehicles.destruct();
    money_on_its_way.destruct();
    drop_list(field_bc);
    drop_list(field_a0);
    drop_list(field_9c);
    let_go(field_98);
    destruct_array(&field_74, &Class_0072b6b0::vftable, field_74.elements);
    if (field_5c)
        field_5c->give_up();
    field_18.release();
    field_18.buffer = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

// Parts, which aren't held: nothing to let go of
static __forceinline void destruct_elements(PlayerPart **elements, int count)
{
    for (; count--; elements++)
        ;
}

// --- its parts and the times between levels --------------------------------------

void Player::FUN_00472a50(Class_00739eac *parts)
{
    if (parts->count > 0)
        parts->count = 0;
    for (int i = 0; i < 4; i++)
        if (this->parts[i] && this->parts[i]->is_base == 2 && FUN_005729e0(i)) {
            PlayerPart *part = this->parts[i];
            int index = parts->count;
            array_set_size(parts, index + 1);
            parts->elements[index] = part;
        }
}

// A part's level's index
static __forceinline int level_of(PlayerPart *part)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == part->get_level())
            return i;
    return -1;
}

// A level's place among them, or -1
static __forceinline int level_index(Level *level)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return i;
    return -1;
}

// The time between two levels, by the missions' table: the base's level is 0
static __forceinline int time_between(int a, int b)
{
    if (a == b)
        return 0;
    if (a == 0)
        return g_mission_entries[DAT_009d0930[0]].field_20[b];
    if (b == 0)
        return g_mission_entries[DAT_009d0930[0]].field_20[a];
    return g_mission_entries[DAT_009d0930[a]].field_20[b - 1];
}

int Player::FUN_00472e90(PlayerPart *from, PlayerPart *to)
{
    int a = level_of(from);
    int b = level_of(to);
    return time_between(a, b);
}

// The ground's height by tile
extern "C" WORD g_ground_height[256][256];

// The ticks until the transport is at the building's height over it, or out
// of its level: the way up or down at its speed (its entry's +0x7c), then
// the time between the levels
int Player::FUN_00473190(Building *building)
{
    if (transport) {
        int time;
        Transport *transport = this->transport;
        if (transport->transport_state == 1)
            return (transport->position.z - transport->field_f4.z)
                   / transport->entry_values[0x7c / 4];
        int ground = g_ground_height[high_byte(building->position.y)][high_byte(building->position.x)];
        if (ground + 0x1000 >= 0x1f00)
            time = (0x1f00 - transport->entry_values[0x88 / 4] - ground)
                   / transport->entry_values[0x7c / 4];
        else
            time = (0x1000 - transport->entry_values[0x88 / 4]) / transport->entry_values[0x7c / 4];
        if (transport->transport_state == 0)
            time += transport->field_114;
        else {
            time += (transport->field_f4.z - transport->position.z)
                    / transport->entry_values[0x7c / 4];
            PlayerPart *to = building->player_part();
            PlayerPart *from = transport->player_part();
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
void Player::FUN_00473630()
{
    Type_00473630 money;
    int amount;
    int count;
    int a, b, c;
    PlayerPart *part;
    if (field_4c != 1)
        return;
    part = parts[0];
    if (!part || !part->FUN_004d0640(&amount) || !part->FUN_004cffe0())
        return;
    money.field_0 = amount;
    money.field_4 = 2000;
    switch (race) {
    case RACE_UCS:
        a = part->FUN_004d0190();
        b = part->FUN_004d0520();
        count = b < a ? b : a;
        money.field_8 = count > 0 ? 600 / count : 600;
        break;
    case RACE_ED:
        a = part->FUN_004d02c0();
        b = part->FUN_004d03f0();
        c = part->FUN_004d0520();
        b = smaller(b, c);
        count = b < a ? b : a;
        money.field_8 = count > 0 ? 600 / count : 600;
        break;
    case RACE_LC:
        count = part->FUN_004d0520();
        money.field_8 = count > 0 ? 600 / count : 600;
        break;
    default:
        return;
    }
    money.field_c = money.field_8;
    money_on_its_way.add(money);
}

void Player::FUN_004738c0()
{
    int count = money_on_its_way.count;
    int i = 0;
    while (i < count) {
        if (money_on_its_way.elements[i].field_c-- <= 0) {
            money_on_its_way.elements[i].field_c = money_on_its_way.elements[i].field_8;
            if (field_98 && field_98->is_on) {
                if (money_on_its_way.elements[i].field_0 > money_on_its_way.elements[i].field_4) {
                    field_98->FUN_00423f10(money_on_its_way.elements[i].field_4);
                    money_on_its_way.elements[i].field_0 -= money_on_its_way.elements[i].field_4;
                } else {
                    field_98->FUN_00423f10(money_on_its_way.elements[i].field_0);
                    money_on_its_way.remove_at(i);
                    count--;
                    continue;
                }
            }
        }
        i++;
    }
}

int Player::FUN_004739b0()
{
    int sum = 0;
    for (int i = 0; i < money_on_its_way.count; i++)
        sum += money_on_its_way.elements[i].field_0;
    return sum;
}

ResearchQueueEntry *ResearchQueueEntry::construct()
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
void Player::FUN_00471190()
{
    int i = -1;
    int first = -1;
    if (!field_9c)
        return;
    if (!((ListSlot *)&field_9c)->next(&first))
        FUN_0056d130(&field_9c);
    if (!field_9c)
        return;
    Building *building = 0;
    while (List<ByDestructor>::next_live(field_9c, i)) {
        hold(building, static_cast<Building *>(field_9c->elements[i]));
        if (building->flags & 2) {
            List<ByDeleting>::remove(field_9c, i);
            break;
        }
        CountedObject *none = DAT_00730a14;
        release(building);
        building = (Building *)none;
        List<ByDeleting>::remove(field_9c, i);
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
void Player::FUN_004706b0(CActive *a, Building *building, int money)
{
    int i = -1;
    while (List<ByDestructor>::next_live(field_a0, i)) {
        if (field_a0->elements[i] == building) {
            ObjectArray *list = field_a0;
            List<ByDeleting>::remove_at(list, i);
            if (field_a0->count == 0)
                FUN_0056d130(&field_a0);
            break;
        }
    }
    field_a8[part_index(this, a->player_part())]--;
    if (money && field_98) {
        a->set_player_part(field_98->player_part());
        if (!field_bc)
            field_bc = (ObjectArray *)new_array((Class_00730ab8 *)0);
        add(field_bc, a);
        int ticks;
        if (field_98) {
            int from = level_index(field_98->player_part()->get_level());
            int to = level_index(building->player_part()->get_level());
            ticks = time_between(from, to);
        } else {
            ticks = 0;
        }
        static_cast<Class_0073933c *>(a)->FUN_00556d00(ticks);
        if (building && building->flags & 2)
            building->FUN_00423af0();
        return;
    }
    field_a4--;
    FUN_00471190();
}

// One of its vehicles destroyed, by its kind
void Player::FUN_004709e0(CActive *a)
{
    MapObject *object = a;
    if (IS_A(object, OBJECT_BUILDING_TRANSPORT)) {
        // with a vehicle that was ordered: its room free once it would be up
        if (is_below(a) && a->entry_values[0x7c / 4]) {
            OrderedVehicle order;
            order.FUN_0046b430();
            order.field_8 = object->player_part();
            order.field_34 = way_up(a) / (a->entry_values[0x7c / 4] * 2);
            order.field_38 = 1;
            add(&field_100, &order);
            order.deleting_destructor(0);
            return;
        }
        field_114--;
        field_118[part_index(this, object->player_part())]--;
        return;
    }
    if ((object->class_bits() & 0x2040101) == 0x2040101) {
        Class_0073933c *vehicle = static_cast<Class_0073933c *>(a);
        switch (vehicle->entry_values[0x84 / 4]) {
        case 1:
            field_a4--;
            field_a8[part_index(this, vehicle->player_part())]--;
            if (vehicle->field_108 == 1 || vehicle->field_108 == 6 || vehicle->field_108 == 2) {
                int i = -1;
                while (List<ByDeleting>::next_live(field_a0, i))
                    if (field_a0->elements[i] == vehicle->field_110) {
                        ((ListSlot *)&field_a0)->FUN_0056cbf0(i);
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
                field_b8 = 0;
                return;
            }
            FUN_00471190();
            return;
        case 3:
        case 4:
            field_c0 = 0;
            if (vehicle->field_108 == 4 || vehicle->field_108 == 9 || vehicle->field_108 == 7) {
                FUN_004710c0();
                return;
            }
        case 2:
            if (field_98)
                field_98->FUN_00423f50();
            break;
        }
        return;
    }
    if (IS_A(object, OBJECT_TRANSPORT) && object == transport) {
        // the transport between the base and the mission: another made
        clear(transport, DAT_00730a14);
        for (int i = 0; i < 4; i++)
            if (parts[i] && parts[i]->is_base == 1 && parts[i]->FUN_004cf3d0()) {
                PlayerPart *part = parts[i];
                part->FUN_004cf8a0(part->FUN_004cf3d0());
                return;
            }
    }
}

// An order made for a vehicle that has none, its command 0
void Player::LS_00473b60(CActive *vehicle)
{
    OrderedVehicle order;
    add_order(&ordered_vehicles, order.construct(0, vehicle->player_part(), vehicle,
                                                 -1, -1, -1, -1, 0));
    ::destruct(&order);
}
