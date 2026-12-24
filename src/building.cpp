// The buildings (Building, src/building.h): the small functions the
// rest of the game asks them through, their mines' loads and money, their
// production's queue, switching them on and off, the sources they find, and
// adding and removing themselves in their player's part; and the arrays
// they use.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "transport.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "gamestate.h"
#include "objectkind.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_0072c740 = 0;

// Ticks a second (20)
extern "C" int g_ticks_a_second;
// The resources in a load, and what a load is worth
extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
// What a unit costs by its distance (0x433130)
extern "C" Type_00741130 DAT_00741130[8];
extern "C" Type_00741130 DAT_00741190;
// A direction's tangents, by 1/256 (0 to 256: 0 to 0x20)
// By cell, how dark it is (0 to 255: 0x423020 gives more the lower it is)
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];

// --- its points -------------------------------------------------------------

// A direction rounded to an eighth of a turn, as the game has it inline
static __forceinline void round_direction(int *direction)
{
    if ((*direction & 0x1f) < 0xf)
        *direction = (BYTE)*direction & 0xe0;
    else
        *direction = (BYTE)(((BYTE)*direction & 0xe0) + 0x20);
}

int Building::FUN_0041d0b0()
{
    return building_kind == BUILDING_WALL;
}

void Building::FUN_0041d0c0(int a, Position *point)
{
    if (building_kind == BUILDING_WALL) {
        point->copy(position);
        return;
    }
    Position offset(0, 0, 0);
    mesh->point_of_slot(a + 0x18, heading, &offset);
    point->copy(position);
    point->add(offset);
}

void Building::FUN_0041d150(Position *point)
{
    if (building_kind == BUILDING_WALL) {
        point->x = position.x;
        point->y = position.y;
        point->z = mesh->footprint_heights[0] + position.z;
        return;
    }
    point->copy(field_104);
}

int Building::FUN_0041d1b0()
{
    if (building_kind == BUILDING_WALL)
        return (WORD)mesh->footprint_heights[0] + position.z;
    return (WORD)mesh->footprint_heights[0] + field_104.z;
}

void Building::FUN_0041d2f0(int a, Position *point)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(a + 0x1c, heading, &offset);
    point->copy(position);
    point->add(offset);
}

void Building::FUN_0042d630(Position *point, int slot)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(slot + 4, heading, &offset);
    point->copy(position);
    point->add(offset);
}

void Building::FUN_00423b40(Position *point, int *direction)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(0x30, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[0x30].field_6;
    *direction += heading;
}

void Building::FUN_00423d90(Position *point, int *direction)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(0x14, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[0x14].field_6;
    *direction += heading;
}

void Building::FUN_0042e7a0(Position *point, int *direction, int slot)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(slot + 0x14, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[slot + 0x14].field_6;
    *direction += heading;
    round_direction(direction);
}

__forceinline void Building::exit_at(const Position *position, int direction,
                                     Position *point, int *out)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(0x30, direction, &offset);
    point->copy(*position);
    point->add(offset);
    *out = (BYTE)(mesh->mesh_slots[0x30].field_6 + direction);
}

void Building::FUN_00434580(const Position *position, int direction,
                            Position *point, int *out)
{
    exit_at(position, direction, point, out);
}

void Building::FUN_00434600(Position *point, int *direction)
{
    exit_at(&position, heading, point, direction);
}

int Building::FUN_0041a3f0()
{
    if (building_kind == BUILDING_WALL)
        return 8;
    return values()->field_8;
}

void Building::FUN_004346e0(Position *position)
{
    position->copy(field_1d8);
}

void Building::FUN_0041b270(const Position *position, const BYTE *directions)
{
    place_at(position, directions, 3);
    FUN_0041aef0(1, 0);
}

// --- who sees it ------------------------------------------------------------

void Building::FUN_0041b440(int a)
{
    FUN_00410520(a);
    show();
}

void Building::FUN_0041b4b0(int a)
{
    FUN_00410560(a);
    show();
}

void Building::FUN_0041b370(int now)
{
    field_c3 <<= 4;
    if (field_132 && !now) {
        field_132--;
        return;
    }
    field_132 = 30;
    if ((field_bc & DAT_0078b094) && !(seen_by & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_bc = seen_by;
    PlayerPart *part = player_part();
    seen_by = part->field_22 | part->friends;
    show();
}

// The side whose entry it is: its group's
static __forceinline int entry_side(unsigned id)
{
    return g_parameters.groups.elements[id >> 16].field_4;
}

// --- in its player's part ---------------------------------------------------

void Building::FUN_0041b990(int a)
{
    PlayerPart *part = player_part();
    if (part->player->race != entry_side(entry_id))
        return;
    if (building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON
        || building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY) {
        Building *carrier = this->carrier;
        player_part()->FUN_004cbf60(carrier, this, !a);
    } else if (building_kind != BUILDING_COPULA && building_kind != BUILDING_WALL
        && building_kind != BUILDING_UNDER_COPULA && building_kind != BUILDING_LASER_WALL
        && (building_kind != BUILDING_TUNNEL_ENTRANCE || (position.z & 0xe000) != 0x2000)) {
        if (number == -1)
            number = player_part()->FUN_004cdc20(this);
        player_part()->FUN_004cbae0(this);
    } else if (building_kind == BUILDING_LASER_WALL) {
        player_part()->FUN_004cc640(this);
    }
}

void Building::FUN_0041baa0(int a)
{
    PlayerPart *part = player_part();
    if (part->player->race != entry_side(entry_id))
        return;
    if (building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON
        || building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || (building_kind == BUILDING_WALL && (building_flags & 0x10)
        && (values()->kind == 0x14 || values()->kind == 0x15 || values()->kind == 0x16
        || values()->kind == 0x17))) {
        Building *carrier = this->carrier;
        player_part()->FUN_004cc020(carrier, this);
    } else if (building_kind != BUILDING_COPULA
        && (building_kind != BUILDING_WALL || ((building_flags & 0x10) && values()->kind != 0x1b))
        && building_kind != BUILDING_UNDER_COPULA && building_kind != BUILDING_LASER_WALL
        && (building_kind != BUILDING_TUNNEL_ENTRANCE || (position.z & 0xe000) != 0x2000)) {
        if (number != -1) {
            player_part()->FUN_004ce070(this, number);
            number = -1;
        }
        player_part()->FUN_004cbca0(this);
    } else if (building_kind == BUILDING_LASER_WALL
        || (building_kind == BUILDING_WALL && (building_flags & 0x10) && values()->kind == 0x1b)) {
        player_part()->FUN_004cc6f0(this);
    }
}

int Building::FUN_00417cb0(int id)
{
    if (!FUN_0040c020(id))
        return 0;
    building_kind = values()->kind;
    state = 0;
    FUN_004180b0();
    FUN_00417d00();
    return 1;
}

void Building::FUN_0041a7a0(int a)
{
    state = 0x23;
    field_260 = a;
    state_ticks = 0;
    is_on = 1;
}

// --- the buildings it carries -----------------------------------------------

int Building::FUN_0041ea40()
{
    if (carried.count >= values()->field_e0)
        return 0;
    if (field_134) {
        if (field_134->building_kind == BUILDING_COPULA) {
            if (field_134->flags & 2)
                return 0;
            clear(field_134, DAT_0072c740);
            return 1;
        }
        return 1;
    }
    return field_138 + carried.count < values()->field_e0;
}

int Building::FUN_0041ef80()
{
    return carried.count >= values()->field_e0;
}

int Building::FUN_0042efe0()
{
    return carried.count;
}

Held<Building> Building::FUN_0041f150(int *index)
{
    return FUN_0041efa0(index, &position);
}

int Building::FUN_004203c0()
{
    if (electronics == 0x400 && !(flags & 0x40))
        return 0;
    if (building_kind != BUILDING_SOLAR_POWER_PLANT && building_kind != BUILDING_SOLAR_BATTERY)
        return supply_given;
    int amount = values()->field_e4;
    if (carried.count > 0)
        amount += static_cast<Building *>(carried.elements[0])->values()->field_e4
                  * carried.count;
    return amount;
}

void Building::FUN_00420420(int percent)
{
    state = 0;
    field_198 = 10;
    field_19c = (unsigned)(field_190 * percent) / 100;
    state_ticks = 0;
    set_frame(2, (int)((mesh->frames(2) - 1) * percent) / 100);
}

int Building::FUN_00422d30()
{
    Building *source = this;
    while (!source->is_source) {
        if (!source->supplier || source->supplier == source)
            return 0;
        source = source->supplier;
    }
    return source->field_188 + source->field_180;
}

int Building::FUN_00422d70()
{
    Building *source = this;
    while (!source->is_source) {
        if (!source->supplier || source->supplier == source)
            return 0;
        source = source->supplier;
    }
    return source->field_18c + source->field_184;
}

void Building::FUN_00425590()
{
    if (find_power_source(1)) {
        field_118 = 0;
        return;
    }
    if (building_kind == BUILDING_ENERGY_TRANSMITTER) {
        field_11c = 30;
        return;
    }
    FUN_00410840();
    field_11c = 80;
}

MapObject *Building::FUN_004225f0(int a, int b)
{
    if (building_kind == BUILDING_WALL)
        return 0;
    return FUN_0040d780(a, b);
}

int Building::FUN_0042aff0()
{
    return building_kind == BUILDING_COPULA;
}

// What loads of resources are worth
static __forceinline int worth(int loads)
{
    return DAT_007411a0 * loads;
}

// --- the mines and their loads ----------------------------------------------

int Building::FUN_00423470(Position *point)
{
    RECT edges = player_part()->get_level()->edges;
    int x0 = position.tile_x();
    int y0 = position.tile_y();
    int left = x0 - 3;
    if (left < edges.left)
        left = edges.left;
    int top = y0 - 3;
    if (top < edges.top)
        top = edges.top;
    int right = x0 + 3;
    if (right >= edges.right)
        right = edges.right - 1;
    int bottom = y0 + 3;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++)
            if (g_resources[y][x] > 0) {
                point->x = x;
                point->y = y;
                return 1;
            }
    return 0;
}

int Building::FUN_00423530(int x, int y)
{
    int resources = 0;
    if (state == 2)
        return 0;
    RECT edges = player_part()->get_level()->edges;
    int left = x - 3;
    if (left < edges.left)
        left = edges.left;
    int top = y - 3;
    if (top < edges.top)
        top = edges.top;
    int right = x + 3;
    if (right >= edges.right)
        right = edges.right - 1;
    int bottom = y + 3;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int i = left; i <= right; i++)
        for (int j = top; j <= bottom; j++)
            resources += g_resources[j][i];
    return resources;
}

int Building::FUN_00423600()
{
    return FUN_00423530(position.tile_x(), position.tile_y());
}

int Building::FUN_00423620()
{
    int resources = FUN_00423530(position.tile_x(), position.tile_y());
    int loads;
    if (resources % DAT_0074119c)
        loads = resources / DAT_0074119c + 1;
    else
        loads = resources / DAT_0074119c;
    return DAT_007411a0 * loads;
}

int Building::FUN_004236e0()
{
    if (field_1f8) {
        if (g_world_tick <= field_1fc + 400)
            return 0;
        field_1f8 = 0;
    }
    return state == 0 && FUN_005463a0_s33(0);
}

void Building::FUN_004237b0(MapObject *object)
{
    object->heading = mesh->mesh_slots[8].field_6;
    FUN_00630160_s34(object, 0);
    FUN_00423850(1);
}

int Building::FUN_004237e0()
{
    if (field_1f8) {
        if (g_world_tick > field_1fc + 400)
            field_1f8 = 0;
        else
            return 0;
    }
    return state == 0;
}

void Building::FUN_00423820()
{
    field_1f8 = 1;
    field_1fc = g_world_tick;
}

void Building::FUN_00423840()
{
    field_1f8 = 0;
}

int Building::FUN_004239b0(int a)
{
    return !field_214;
}

void Building::FUN_004239c0(BYTE a)
{
    field_214 = a;
    if (values()->field_f4 & 0x20)
        state = 4;
}

void Building::FUN_004239f0(int a)
{
    field_214 = 0;
}

int Building::FUN_00423a00(int a)
{
    if (!is_on)
        return 0;
    if ((building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building_kind == BUILDING_MINE_TRANSPORT_LC) && !player_part()->field_124)
        return 0;
    if (!(values()->field_f4 & 0x20))
        return 1;
    if (a == 1)
        return animation_frames[1] >= (int)(mesh->frames(1) - 1);
    return animation_frames[1] <= 0;
}

int Building::FUN_00423aa0()
{
    return is_on;
}

int Building::FUN_00423ab0()
{
    if (values()->field_144 == 2)
        return animation_frames[1] == mesh->frames(1) - 1;
    return is_on;
}

void Building::FUN_00423af0()
{
    if (money + money_to_go >= values()->field_108 && player_part()->field_124)
        player_part()->FUN_004ce220(this);
}

void Building::FUN_00423730()
{
    if (g_resources[mined_tile.y][mined_tile.x] <= 0 && !FUN_00423470(&mined_tile)) {
        state = 2;
        FUN_004107d0(0x16, &position, 0);
        switch_off();
        set_changed();
        return;
    }
    state = 1;
    state_ticks = values()->field_f8;
}

void Building::FUN_00423d00(int enabled)
{
    if (building_kind != BUILDING_RESOURCE_TRANSPORT_BASE
        && building_kind != BUILDING_MINE_TRANSPORT_LC)
        return;
    if (!enabled) {
        if (building_kind == BUILDING_MINE_TRANSPORT_LC)
            state = 2;
        if (is_to_be_on) {
            switch_off();
            set_changed();
        }
    } else {
        if (building_kind == BUILDING_MINE_TRANSPORT_LC && state == 2 && FUN_00423470(&mined_tile))
            state = 1;
        if (!is_to_be_on) {
            FUN_0041d550();
            set_changed();
        }
    }
}

int Building::FUN_00423ed0()
{
    if (money_to_go >= values()->field_108) {
        money_to_go -= values()->field_108;
        field_28c = 0;
        return values()->field_108;
    }
    int amount = money_to_go;
    money_to_go = 0;
    field_28c = 0;
    return amount;
}

void Building::FUN_00423f10(int amount)
{
    int all = money_to_go += amount;
    PlayerPart *part = player_part();
    part->statistics.money_by_reason[0] += all;
    FUN_00423f50();
}

int Building::FUN_004240e0()
{
    int amount = field_290 - player_part()->player->field_88;
    if (amount < 0)
        amount = 0;
    return amount;
}

// --- its production ---------------------------------------------------------

int Building::FUN_0042ea00()
{
    return building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE;
}

ProductionRecord *Building::FUN_0042ec60(int id)
{
    ProductionRecord *record = 0;
    if (building_kind == BUILDING_BASE || building_kind == BUILDING_FACTORY_LC) {
        record = player_part()->player->research->FUN_0052d300(id);
        if (!record) {
            if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC)
                record = player_part()->player->research->FUN_0052d2b0(id);
        }
    } else if (building_kind == BUILDING_FACTORY)
        record = player_part()->player->research->FUN_0052d2b0(id);
    else
        record = player_part()->player->research->FUN_0052d350(id);
    return record;
}

int Building::FUN_0042ed10()
{
    return field_1cc == 1;
}

void Building::FUN_0042ed20()
{
    if (state == 1 && field_1bc != -1 && field_1c0 && field_1c4 > 0) {
        player_part()->FUN_004c91c0(field_1c4);
        field_1c4 = 0;
    }
}

CountedObject *Building::FUN_0042ed70()
{
    if ((state == 5 || state == 6 || state == 7) && leaving_vehicle
        && (leaving_vehicle->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE)
        return leaving_vehicle;
    return 0;
}

int Building::FUN_0042edb0(int id)
{
    if (field_1c8 == -1)
        return 0;
    int count = 0;
    for (int i = production_queue.count - 1; i >= field_1c8; i--)
        if (production_queue.elements[i] == id)
            count++;
    return count;
}

int Building::FUN_0042ee00(int id)
{
    int count = 0;
    for (int i = 0; i < production_queue.count; i++)
        if (production_queue.elements[i] == id)
            count++;
    return count;
}

int Building::FUN_0042ee30()
{
    return field_1bc;
}

int Building::FUN_0042ee40()
{
    if (field_1bc == -1)
        return -1;
    return FUN_0042ec60(field_1bc)->field_10;
}

int Building::FUN_0042ee60()
{
    return field_1bc != -1 ? state_ticks : -1;
}

int Building::FUN_0042ee80()
{
    if (player_part()->player->LS_0054c0a0() && field_1c0 && !field_1c4
        && field_1f0 > player_part()->player->FUN_004734c0())
        return 1;
    return 0;
}

// --- what it shoots ---------------------------------------------------------

int Building::FUN_0042f840(int a)
{
    if (a & 0x10)
        return values()->field_b8;
    return values()->field_c0;
}

void Building::FUN_0042f5b0(int a)
{
    state_ticks = 90;
    field_224 = a;
    state = 0x2a;
}

// --- the rest ---------------------------------------------------------------

void Building::FUN_0042ff80(Building *building)
{
    hold(field_294, building);
}

Building *Building::FUN_00430d00()
{
    return field_294;
}

void Building::FUN_004303b0(CActive *vehicle)
{
    if (mesh->frames(1) > 1) {
        state = 8;
        set_frame(1, mesh->frames(1) - 1);
    } else {
        state = 0x1d;
    }
}

int Building::FUN_00434680()
{
    Player *player = player_part()->player;
    return player->FUN_00473090(this);
}

int Building::FUN_004346a0()
{
    Player *player = player_part()->player;
    return player->FUN_00473190(this) / g_ticks_a_second;
}

void Building::FUN_004346c0(int a)
{
    field_2e8 = a;
}

int Building::FUN_004346d0()
{
    return field_2e8;
}

__forceinline int Building::has_parts()
{
    if (building_kind != BUILDING_COPULA && building_kind != BUILDING_WALL) {
        for (int i = 0; i < 4; i++)
            if (values()->field_6c[i] && !(values()->field_6c[i] & 0x40000000))
                return 1;
        if (FUN_00410c90() || field_a4)
            return 1;
    }
    return 0;
}

int Building::FUN_00434710()
{
    return has_parts();
}

void Building::FUN_0042f5e0(int a)
{
    if (building_kind == BUILDING_SUPPLY_CENTER)
        FUN_00431a80();
    if (has_parts() || FUN_00411280())
        set_changed();
}

int Building::FUN_00434a10()
{
    return state == 0x26;
}

int Building::FUN_00434a20()
{
    return state;
}

int Building::FUN_00434a30()
{
    return state_ticks * 100 / 18000;
}

int Building::FUN_00434b00()
{
    return field_2ef;
}

int Building::FUN_00434b10(CountedObject *weapon)
{
    player_part()->FUN_004ce360(this, 0);
    return 1;
}

int Class_0072ccf0::FUN_00438150(CountedObject *object, CountedObject *other)
{
    if (other) {
        for (int i = 0; i < count; i++)
            if (elements[i].field_0 == object && elements[i].field_4 == other)
                return i;
    } else {
        for (int i = 0; i < count; i++)
            if (elements[i].field_0 == object)
                return i;
    }
    return -1;
}

int Building::FUN_004315d0(CountedObject *object)
{
    if (waiting_orders.find(object) != -1 || field_2c0.find(object) != -1
        || field_2d4.FUN_00438150(object, 0) != -1)
        return 1;
    return 0;
}

int __stdcall FUN_004389c0(const int *element, int value)
{
    return *element < value;
}

SortedNumberArray *SortedNumberArray::FUN_004381b0()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    field_14 = FUN_004389c0;
    set_vftable(this, &vftable);
    return this;
}

Position *Position::FUN_0042cb30(const Position *other)
{
    x = other->x;
    y = other->y;
    z = other->z;
    return this;
}

void Position::FUN_00418d30(const Position *other)
{
    x += other->x;
    y += other->y;
    z += other->z;
}

// --- the arrays ------------------------------------------------------------

Class_0072cd50 *Class_0072cd50::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072cd60 *Class_0072cd60::construct()
{
    return empty();
}

ObjectWithOrders *ObjectWithOrders::FUN_00437b30()
{
    object = 0;
    field_10.elements = 0;
    field_10.grow_by = 0;
    field_10.room = 0;
    field_10.count = 0;
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &SortedNumberArray::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    return this;
}

// --- distances --------------------------------------------------------------

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// The game's distance: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// --- more of its points -----------------------------------------------------

// A point of its mesh's slots: the middle of its tile
__forceinline void Building::tile_at(int slot, Position *point, int *direction)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(slot, heading, &offset);
    point->copy(position);
    point->add(offset);
    point->x = (point->x & 0xff00) + 0x80;
    point->y = (point->y & 0xff00) + 0x80;
    *direction = (BYTE)(mesh->mesh_slots[slot].field_6 + heading);
    round_direction(direction);
}

void Building::FUN_0042ffd0(Position *point, int *direction)
{
    tile_at(0x2e, point, direction);
}

void Building::FUN_00430090(Position *point, int *direction)
{
    tile_at(0x2f, point, direction);
}

void Building::FUN_004310b0(Position *point, int *direction)
{
    tile_at(0x30, point, direction);
}

__forceinline int Building::nearest(int first, const Position *from,
                                    Position *point)
{
    Position offset(0, 0, 0);
    int found = 0;
    int shortest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        mesh->point_of_slot(first + i, heading, &offset);
        Position at(position.x + offset.x, position.y + offset.y,
                    position.z + offset.z);
        int length = distance(magnitude(from->x - at.x),
                              magnitude(from->y - at.y));
        if (length < shortest) {
            shortest = length;
            found = i;
            point->copy(at);
        }
    }
    return found;
}

int Building::FUN_0041d1f0(const Position *from, Position *point)
{
    return nearest(0x18, from, point);
}

int Building::FUN_0041d360(const Position *from, Position *point)
{
    return nearest(0x1c, from, point);
}

// --- the entries of others --------------------------------------------------

int Building::FUN_0042f060()
{
    if (building_kind != BUILDING_SILO && building_kind != BUILDING_PLASMA_CANNON)
        return CActive::FUN_004151b0();
    ParameterValue *shot = ::entry_values(field_224);
    return FUN_00410b80(5) + values()->field_11c + shot[0x74 / 4].word;
}

int Building::FUN_0042eff0()
{
    if (building_kind != BUILDING_SILO && building_kind != BUILDING_PLASMA_CANNON)
        return CActive::FUN_00415120();
    unsigned base = ::entry_values(field_224)[0x84 / 4].word;
    return FUN_00410b80(2) * base / 100 + base;
}

int Building::FUN_0042f3b0(int x, int y, int a)
{
    int length = distance(magnitude(x - position.tile_x()), magnitude(y - position.tile_y()));
    ParameterValue *shot = ::entry_values(field_224);
    if (length <= FUN_00410b80(5) + values()->field_11c + (int)shot[0x74 / 4].word) {
        field_22c = 1;
        field_230.x = (x << 8) + 0x80;
        field_230.y = (y << 8) + 0x80;
        field_230.z = g_ground_height[y][x];
        return 1;
    }
    return 0;
}

void Building::FUN_004318f0(int id, int count)
{
    player_part()->FUN_004c90d0(::entry_values(id)[0x10 / 4].word * count, 0xc);
}

// --- its walls --------------------------------------------------------------

void Building::FUN_0042b000()
{
    Type_0042b000 sides = values()->field_134;
    if (sides.sides == 0xf) {
        FUN_0041a7d0(position.tile_x(), position.tile_y(), position.layer(), heading);
        return;
    }
    int side = sides.sides & 1 ? 2 : sides.sides & 2 ? 3 : !(sides.sides & 4);
    FUN_0042b0e0(1, ((heading >> 6) + side) % 4);
}

void Building::FUN_0042b080()
{
    Type_0042b000 sides = values()->field_134;
    if (sides.sides == 0xf)
        return;
    int side = sides.sides & 1 ? 0 : sides.sides & 2 ? 1 : sides.sides & 4 ? 2 : 3;
    FUN_0042b0e0(0, ((heading >> 6) + side) % 4);
}

// --- its lists of buildings -----------------------------------------------

void Building::FUN_0041eae0(int x, int y)
{
    field_138--;
    int count = field_13c.count;
    for (int i = 0; i < count; i++) {
        if (x == field_13c.elements[i].x && y == field_13c.elements[i].y) {
            int move = field_13c.count - (i + 1);
            Position *gone = &field_13c.elements[i];
            for (int n = 1; n--; gone++)
                ;
            if (move)
                memcpy(&field_13c.elements[i], &field_13c.elements[i + 1],
                       move * sizeof(Position));
            field_13c.count--;
            set_changed();
            return;
        }
    }
}

void Building::FUN_0041ee30(Building *building)
{
    for (int i = 0; i < carried.count; i++) {
        if (carried.elements[i] == building) {
            building->switch_power(0);
            List<Inline>::remove_at(&carried, i);
            if (building->building_kind == BUILDING_GENERATOR
                || building->building_kind == BUILDING_SOLAR_BATTERY) {
                supply_given -= building->supply_given;
                Building *source = is_source ? this : supplier;
                if (source && (source->building_kind == BUILDING_POWER_PLANT
                    || source->building_kind == BUILDING_SOLAR_POWER_PLANT)) {
                    source->field_180 -= building->supply_given;
                    source->FUN_0041f170();
                }
            }
            set_changed();
            return;
        }
    }
}

// --- on and off -------------------------------------------------------------

void Building::FUN_0041b8b0()
{
    if (is_on)
        switch_power(0);
    FUN_0041b990(0);
    if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (FUN_00423470(&mined_tile)) {
            state = 1;
            state_ticks = values()->field_f8;
        } else {
            state = 2;
            switch_off();
            set_changed();
            return;
        }
    }
    if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY) {
        if (building_kind != 0x22) {
            if (find_power_source(1))
                field_118 = 0;
        } else if (values()->field_d4 == 0) {
            switch_power(1);
            field_118 = 0;
        } else {
            switch_power(0);
            field_118 = 0;
        }
    }
}

void Building::switch_off()
{
    is_to_be_on = 0;
    if (building_kind == BUILDING_COPULA) {
        switch_power(0);
        return;
    }
    if (is_source) {
        FUN_004229e0(1, 1);
    } else {
        if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
            || building_kind == BUILDING_ENERGY_TRANSMITTER
            || building_kind == BUILDING_ENERGY_BATTERY) {
            if (supplier)
                supplier->FUN_004229e0(0, 1);
        } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY) {
            if (carrier)
                carrier->FUN_0041ee30(this);
        } else if (supplier) {
            supplier->FUN_00422620(this);
        }
        hold(supplier, (Building *)0);
    }
    if (building_kind != BUILDING_WALL && building_kind != BUILDING_UNDER_COPULA)
        switch_power(0);
}

void Building::FUN_0041d550()
{
    is_to_be_on = 1;
    if (building_kind == BUILDING_COPULA) {
        if (!(flags & 8))
            switch_power(1);
    } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY) {
        if (carrier) {
            PlayerPart *part = carrier->player_part();
            if (player_part() == part && !(flags & 8)
                && carrier->carried.count < carrier->values()->field_e0)
                carrier->FUN_0041ec10(this);
        }
    } else if (building_kind == 0x22) {
        if (!(flags & 8)) {
            BuildingValues *own = values();
            if (own->kind != 0x1a && own->kind != 1 && own->kind != 2
                && own->kind != 3 && own->kind != 4 && own->kind != 0x16
                && own->kind != 0x17 && !own->field_d4) {
                switch_power(1);
                field_118 = 0;
            }
        }
    } else if (!(flags & 8) && building_kind != BUILDING_WALL
        && building_kind != BUILDING_UNDER_COPULA && find_power_source(1)) {
        field_118 = 0;
    }
}

void Building::FUN_00421990()
{
    if (!is_source) {
        if (supplier && building_kind != BUILDING_GENERATOR
            && building_kind != BUILDING_SOLAR_BATTERY)
            supplier->FUN_00422620(this);
        if ((building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
            || building_kind == BUILDING_ENERGY_TRANSMITTER
            || building_kind == BUILDING_ENERGY_BATTERY) && supplier)
            supplier->FUN_004229e0(0, 1);
        hold(supplier, (Building *)0);
        field_118 = 0;
        switch_power(0);
    } else {
        FUN_004229e0(1, 1);
        is_source = 0;
        switch_power(0);
    }
}

void Building::FUN_00434a60(int number)
{
    if (player_part()->FUN_004cfa60(number) && number != field_2ef)
        return;
    if (field_2ef != -1) {
        player_part()->FUN_004cfa80(field_2ef, 0);
        field_2ef = -1;
    }
    if (player_part()->FUN_004cfa80(number, 1)) {
        field_2ef = number;
        if (is_on && is_to_be_on && !(flags & 8))
            player_part()->FUN_004cfb30(number, 1);
    }
}

// --- its sources ------------------------------------------------------------

int Building::FUN_0041f9e0(int amount)
{
    if (!amount)
        return 1;
    if (field_188 + field_180 >= field_184 + field_18c + amount)
        return 1;
    if (field_18c >= amount)
        return 1;
    int i = -1;
    while (List<ByDestructor>::next_live(supplied, i)) {
        Held<Building> building((Building *)supplied->elements[i]);
        if (building.object->building_kind == BUILDING_ENERGY_BATTERY
            && building.object->is_to_be_on && building.object->has_stock())
            return 1;
    }
    return 0;
}

Held<Building> Building::FUN_0041efa0(int *index, const Position *position)
{
    if (field_68) {
        ObjectArray **sources = player_part()->FUN_004c82d0();
        int kind = values()->kind;
        int source = kind == 1 || kind == 2 || kind == 3;
        while (List<ByDestructor>::next_live(*sources, *index)) {
            Held<Building> building((Building *)(*sources)->elements[*index]);
            if ((source && building.object->FUN_004204b0(position))
                || (!source && building.object->FUN_00420680(position)))
                return building;
        }
    }
    return Held<Building>(DAT_0072c740, 0);
}

int Building::FUN_004204b0(const Position *position)
{
    int x = magnitude(position->x - this->position.x);
    int y = magnitude(position->y - this->position.y);
    if ((unsigned)(distance(x, y) >> 8) <= values()->field_ec)
        return 1;
    if (is_source) {
        int i = -1;
        while (List<ByDestructor>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object != this && (building.object->building_kind == BUILDING_POWER_PLANT
                || building.object->building_kind == BUILDING_SOLAR_POWER_PLANT
                || building.object->building_kind == BUILDING_ENERGY_TRANSMITTER)
                && building.object->FUN_004204b0(position))
                return 1;
        }
    }
    return 0;
}

int Building::FUN_00420680(const Position *position)
{
    int x = magnitude(position->x - this->position.x);
    int y = magnitude(position->y - this->position.y);
    if ((unsigned)(distance(x, y) >> 8) <= values()->field_e8)
        return 1;
    if (is_source) {
        int i = -1;
        while (List<ByDestructor>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object != this && (building_kind == BUILDING_POWER_PLANT
                || building_kind == BUILDING_SOLAR_POWER_PLANT
                || building_kind == BUILDING_ENERGY_TRANSMITTER)
                && building.object->FUN_00420680(position))
                return 1;
        }
    }
    return 0;
}

// --- a direction for those of kind 0x17 -------------------------------------

void Building::FUN_00423250(int angle, int a)
{
    if (is_source && !a) {
        int i = -1;
        while (List<Inline>::next_live_at(supplied, i))
            ((Building *)supplied->elements[i])->FUN_00423250(angle, 1);
    }
    if (building_kind == BUILDING_SOLAR_POWER_PLANT) {
        int count = carried.count;
        for (int i = 0; i < count; i++)
            ((Building *)carried.elements[i])->FUN_00423250(angle, 1);
    } else if (building_kind == BUILDING_SOLAR_BATTERY) {
        FUN_004233c0(angle);
    }
}

void Building::FUN_004233c0(int angle)
{
    if (angle > 0x46 && angle <= 0xd2) {
        if (state == 0x22 || state == 0x21) {
            state = 0x1e;
            field_1f4 = angle - heading;
        } else if (state != 0x1e && child(0)) {
            BYTE turn = angle - heading;
            if (turn != child(0)->heading && field_60 > 0)
                field_60 >>= 1;
            child(0)->FUN_0045ea60(turn);
        }
    } else if (state != 0x22 && state != 0x21) {
        state = 0x21;
    }
}

// --- its loads --------------------------------------------------------------

Held<MapObject> Building::FUN_00423670()
{
    Held<MapObject> object(FUN_005463a0_s33(0));
    if (object.object) {
        FUN_005463a0_s35(0);
        FUN_00423730();
        object.object->heading = 0;
    }
    return object;
}

Held<MapObject> Building::FUN_00423e10(int *amount)
{
    if (money_to_go >= values()->field_108) {
        money_to_go -= values()->field_108;
        *amount = values()->field_108;
    } else {
        *amount = money_to_go;
        money_to_go = 0;
    }
    field_28c = 0;
    Held<MapObject> object(FUN_005463a0_s33(0));
    if (object.object) {
        FUN_005463a0_s35(0);
        object.object->heading = 0;
    }
    state = 0x19;
    return object;
}

void Building::FUN_00423850(int loads)
{
    if (values()->field_f4 & 0x11) {
        state_ticks = mesh->frames(1);
        set_frame(1, 0);
        state = 3;
    } else if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC) {
        field_20c += loads;
        if (!field_208) {
            field_208 = 1;
            field_210 = values()->field_104;
            field_1e8 = DAT_007411a0 / (unsigned)values()->field_104;
            field_1ec = 0;
        }
        state = 0;
    } else {
        if (!money_to_go)
            set_changed();
        money_to_go += DAT_007411a0 * loads;
        int amount = DAT_007411a0 * loads;
        player_part()->statistics.money_by_reason[0] += amount;
        state = 0;
        if (money_to_go + money >= values()->field_108 && player_part()->field_124)
            player_part()->FUN_004ce220(this);
    }
}

__forceinline void Building::count_sent(int amount)
{
    PlayerPart *part = player_part();
    part->statistics.money_by_reason[14] += amount;
    part->statistics.money_by_reason[4] += amount;
}

int Building::FUN_00423bc0()
{
    int sent = 0;
    if (money > 0) {
        if (money >= values()->field_108) {
            money -= values()->field_108;
            count_sent(values()->field_108);
            sent = values()->field_108;
        } else {
            sent = money;
            count_sent(money);
            money = 0;
        }
    }
    if (sent < values()->field_108) {
        if (money_to_go >= values()->field_108 - sent) {
            money_to_go -= values()->field_108 - sent;
            count_sent(values()->field_108 - sent);
            sent = values()->field_108;
        } else {
            sent += money_to_go;
            count_sent(money_to_go);
            money_to_go = 0;
        }
    }
    set_changed();
    return sent;
}

// --- its units --------------------------------------------------------------

void Building::FUN_00433000(int *all, int *idle)
{
    *all = 0;
    *idle = 0;
    int i = -1;
    while (List<Inline>::next_live(field_2a4, i)) {
        ++*all;
        if (!field_2a4->elements[i]->FUN_0049bd90_s251())
            ++*idle;
    }
}

void Building::FUN_00431170(CActive *object)
{
    if (!field_2a4) {
        Class_0072cd60 *made = (Class_0072cd60 *)allocate_cleared(sizeof(Class_0072cd60));
        field_2a4 = made ? made->empty() : 0;
    }
    Class_0072cd60 *units = field_2a4;
    int index = units->count;
    units->FUN_0056cee0(index + 1, -1, 1);
    hold(units->elements[index], object);
    field_2a8 = object->entry_values[0xc4 / 4];
}

// --- the rest ---------------------------------------------------------------

unsigned __stdcall FUN_0042ff60(unsigned a, int b)
{
    if (!b)
        return a & 0xffff0000;
    return (a & 0xffff0000) + 1;
}

// The middle of a tile
void Building::FUN_0041a4c0(int x, int y, int a, Position *point)
{
    point->x = (x << 8) + 0x80;
    point->y = (y << 8) + 0x80;
    point->z = 0;
}

NumberArray *NumberArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

int Building::FUN_004273f0()
{
    int frame;
    switch (state) {
    case 0x25:
        state_ticks++;
        if (state_ticks >= 18000) {
            state_ticks = 18000;
            state = 0x26;
            set_changed();
        } else if (state_ticks >= 9000) {
            set_changed();
        }
        break;
    case 0x27:
        frame = animation_frames[2];
        if (frame < mesh->frames(2) - 1) {
            set_frame(2, frame + 1);
        } else {
            set_frame(2, 0);
            FUN_00434770(field_2ec[0], field_2ec[1], field_2ec[2]);
            state_ticks = 0;
            state = 0x25;
        }
        break;
    }
    return 0;
}

void Building::FUN_0042fab0()
{
    BYTE kept = timed_flags;
    CActive::FUN_00411e70();
    timed_flags = kept;
    if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
        || building_kind == BUILDING_ENERGY_TRANSMITTER
        || building_kind == BUILDING_ENERGY_BATTERY) {
        if (is_to_be_on && find_power_source(1))
            field_118 = 0;
    } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) {
        if (is_to_be_on && carrier) {
            PlayerPart *part = carrier->player_part();
            if (player_part() == part
                && carrier->carried.count < carrier->values()->field_e0)
                carrier->FUN_0041ec10(this);
        }
        if ((building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON)
            && is_to_be_on && find_power_source(1))
            field_118 = 0;
    } else if (building_kind == BUILDING_COPULA) {
        if (is_to_be_on)
            switch_power(1);
    } else if (is_to_be_on && find_power_source(1)) {
        field_118 = 0;
    }
}

void Building::FUN_00430400(CActive *vehicle)
{
    clear(leaving_vehicle, DAT_0072c740);
    FUN_00430770();
    if (building_kind == BUILDING_BASE || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_FACTORY || building_kind == BUILDING_WATER_BASE) {
        int count = mesh->field_14 >> 16 & 0xff;
        if (count && count > 1) {
            state = 8;
            set_frame(1, mesh->frames(1) - 1);
            set_timed_flags(4);
        } else {
            state = 9;
        }
    } else {
        if ((state == 5 || state == 0x1a || state == 8 || state == 0x1d)
            && field_294 && field_298) {
            field_294->state = 0;
            field_298 = 0;
        }
        int count = mesh->field_14 >> 16 & 0xff;
        if (count && count > 1 && state != 8
            && (building_kind != BUILDING_RECYCLE_CENTER || state != 0x1d)) {
            state = 8;
            set_frame(1, mesh->frames(1) - 1);
        } else {
            state = 0;
        }
    }
}

// --- the buildings joined to another ----------------------------------------

void Building::FUN_00430ba0(Building *building)
{
    Position point(0, 0, 0);
    int direction;
    Building *old = field_294;
    if (building == old)
        return;
    hold(field_294, building);
    FUN_00410c40(&point, &direction);
    int x = point.tile_x();
    int y = point.tile_y();
    int layer = point.layer();
    if (!is_on)
        return;
    if (old) {
        if (building) {
            if (old->is_on) {
                if (building->is_on)
                    return;
                g_tiles[y][x] &= ~0x40000;
            } else {
                if (!building->is_on)
                    return;
                g_tiles[y][x] |= 0x40000;
            }
        } else {
            if (!old->is_on)
                return;
            g_tiles[y][x] &= ~0x40000;
        }
    } else {
        if (!building)
            return;
        if (!building->is_on)
            return;
        g_tiles[y][x] |= 0x40000;
    }
    RECT tiles = {x, y, x + 1, y + 1};
    player_part()->get_level()->ground_changed(&tiles, layer);
}

// --- the turrets it carries, in turn ----------------------------------------

void Building::FUN_0042f0c0(int x, int y, int a)
{
    if (building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL) {
        if (!carried.count)
            return;
        Building *turret = (Building *)carried.elements[0];
        if (turret->FUN_0042f3b0(x, y, a)) {
            Held<CountedObject> first(carried.elements[0]);
            List<Inline>::remove_at(&carried, 0);
            add(&carried, first.object);
        }
    } else if (carrier && FUN_0042f3b0(x, y, a)) {
        carrier->FUN_0042f250(this);
    }
}

void Building::FUN_0042f250(Building *building)
{
    int count = carried.count;
    for (int i = 0; i < count; i++) {
        if (building == carried.elements[i]) {
            if (i != count - 1) {
                Held<CountedObject> moved(carried.elements[i]);
                List<Inline>::remove_at(&carried, i);
                add(&carried, moved.object);
            }
            return;
        }
    }
}

// --- more of its units ------------------------------------------------------

void Building::FUN_00431220(CActive *object)
{
    int i = -1;
    while (List<Inline>::next_live(field_2a4, i)) {
        if (field_2a4->elements[i] == object) {
            List<Inline>::remove(field_2a4, i);
            return;
        }
    }
}

CActive *Building::FUN_00432d30()
{
    CActive *found = 0;
    int shortest = 0x7fffffff;
    int i = -1;
    while (List<ByDestructor>::next_live_at(field_2a4, i)) {
        if (field_2a4->elements[i]->FUN_0049bd90_s251())
            continue;
        CActive *unit = field_2a4->elements[i];
        Position at(unit->position.x, unit->position.y, unit->position.z);
        int y = magnitude(position.y - at.y);
        int x = magnitude(position.x - at.x);
        int length = distance(x, y);
        if (length < shortest) {
            shortest = length;
            found = unit;
        }
    }
    return found;
}

int Building::FUN_00433130(const Type_00433130 *unit)
{
    const Position *position = &unit->field_0->position;
    Position at(position->x, position->y, position->z);
    int y = magnitude(this->position.y - at.y);
    int x = magnitude(this->position.x - at.x);
    int length = distance(x, y);
    if (unit->field_4) {
        if (length < 0xa00)
            return DAT_00741190.field_0;
        return DAT_00741190.field_4 * (length - 0xa00) / 0xf600 + DAT_00741190.field_8
               + DAT_00741190.field_0;
    }
    if (length < 0xa00)
        return DAT_00741130[field_2a0 * 3 + unit->field_8].field_0;
    int i = field_2a0 * 3 + unit->field_8;
    return DAT_00741130[i].field_4 * (length - 0xa00) / 0xf600 + DAT_00741130[i].field_8
           + DAT_00741130[i].field_0;
}

void Building::FUN_00431650(CountedObject *other, CountedObject *object)
{
    int index = field_2d4.FUN_00438150(object, other);
    if (index != -1)
        field_2d4.remove_at(index);
}

__forceinline void ObjectWithOrders::construct()
{
    object = 0;
    field_10.NumberArray::construct();
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &SortedNumberArray::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
}

__forceinline void ObjectWithOrders::construct(CountedObject *object)
{
    field_10.elements = 0;
    field_10.grow_by = 0;
    field_10.room = 0;
    field_10.count = 0;
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &SortedNumberArray::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    this->object = object;
    if (this->object)
        ++this->object->references;
}

__forceinline void ObjectWithOrders::destroy()
{
    set_vftable(&field_10, &Class_0072b6b0::vftable);
    if (field_10.elements) {
        deallocate(field_10.elements);
        field_10.elements = 0;
    }
    set_vftable(&field_10, &ArrayRoot::vftable);
    if (object)
        object->give_up();
}

__forceinline void ObjectWithOrders::let_go()
{
    set_vftable(&field_10, &Class_0072b6b0::vftable);
    if (field_10.elements) {
        FUN_005f0340(field_10.elements, field_10.count);
        deallocate(field_10.elements);
        field_10.elements = 0;
    }
    ((Class_0072b6b0 *)&field_10)->FUN_00431d00();
    if (object)
        object->give_up();
}

void Building::FUN_004313d0(CountedObject *object, unsigned tick, int a)
{
    if (waiting_orders.find(object) != -1 || field_2c0.find(object) != -1
        || field_2d4.FUN_00438150(object, 0) != -1)
        return;
    Room<ObjectWithOrders> waiting;
    waiting->construct();
    hold(waiting->object, (CountedObject *)object);
    waiting->field_4 = a;
    waiting->field_8 = 0;
    if (tick == -1)
        waiting->field_c = g_world_tick;
    else
        waiting->field_c = tick;
    if (FUN_00431940(object))
        waiting_orders.FUN_00437d20(waiting.operator->());
    else
        field_2c0.FUN_00437d20(waiting.operator->());
    waiting->destroy();
}

// --- its production records changed -----------------------------------------

void Building::FUN_0042f650(int id, int other, BYTE change)
{
    if (building_kind != BUILDING_FACTORY && building_kind != BUILDING_FACTORY_LC
        && building_kind != BUILDING_BASE && building_kind != BUILDING_WATER_BASE)
        return;
    if (change) {
        if (change == 2 && building_kind != BUILDING_FACTORY_LC) {
            FUN_0042f650(id, other, 0);
        } else if (change == 2 || change == 1) {
            if (state == 1 && id == field_1bc) {
                ProductionRecord *record = FUN_0042ec60(field_1bc);
                field_1f0 = record->field_14;
                if (field_1ec > field_1f0) {
                    int back = field_1ec - field_1f0;
                    player_part()->FUN_004c90d0(back, 6);
                    field_1ec = field_1f0;
                }
                if (field_1c0 && field_1c4 > 0) {
                    player_part()->FUN_004c91c0(field_1c4);
                    field_1c4 = 0;
                }
                if (field_1a4) {
                    state_ticks += record->field_10 - field_1a4;
                    if (state_ticks > record->field_10)
                        state_ticks = record->field_10;
                    else if (state_ticks < 0)
                        state_ticks = 0;
                    field_1a4 = record->field_10;
                }
                if ((field_1c0 != 0) != (record->field_c >> 4 & 1))
                    field_1c0 = record->field_c & 0x10;
            }
        }
    } else {
        if (state == 1 && id == field_1bc) {
            player_part()->FUN_004c90d0(field_1ec, 6);
            if (field_1c0 && field_1c4 > 0) {
                player_part()->FUN_004c91c0(field_1c4);
                field_1c4 = 0;
            }
            state = 9;
            if (field_1cc == 1)
                field_1c8++;
            else
                production_queue.remove_at(field_1c8);
        }
        int i = 0;
        while (i < production_queue.count) {
            if (production_queue.elements[i] == id) {
                production_queue.remove_at(i);
                if (i < field_1c8)
                    field_1c8--;
            } else {
                i++;
            }
        }
    }
}

// --- the sources and what they supply ---------------------------------------

int Building::find_power_source(int unless_on)
{
    if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY) {
        if (!field_68)
            return 0;
        if (!unless_on || !is_on) {
            if (building_kind != BUILDING_POWER_PLANT
                && building_kind != BUILDING_SOLAR_POWER_PLANT
                && building_kind != BUILDING_ENERGY_TRANSMITTER
                && building_kind != BUILDING_ENERGY_BATTERY && !values()->field_d4) {
                switch_power(1);
                return 1;
            }
            int index = -1;
            Held<Building> source(DAT_0072c740, 0);
        next:
            {
                Held<Building> found(FUN_0041efa0(&index, &position));
                source = found;
            }
            if (source.object) {
                if (building_kind != BUILDING_ENERGY_BATTERY
                    && !source.object->FUN_0041f9e0(values()->field_d4))
                    goto next;
                source.object->FUN_0041fef0(this);
                if (building_kind == BUILDING_POWER_PLANT
                    || building_kind == BUILDING_SOLAR_POWER_PLANT
                    || building_kind == BUILDING_ENERGY_TRANSMITTER) {
                    for (;;) {
                        Held<Building> other(FUN_0041efa0(&index, &position));
                        if (!other.object)
                            goto done;
                        other.object->FUN_004200e0(source.object);
                        ObjectArray **sources = field_68->FUN_004c82d0();
                        List<ByDeleting>::remove_at(*sources, index);
                        if ((*sources)->count == 0)
                            FUN_0056d130(sources);
                        index--;
                    }
                }
            } else {
                if (building_kind != BUILDING_POWER_PLANT
                    && building_kind != BUILDING_SOLAR_POWER_PLANT) {
                    field_118 = 1;
                    if (building_kind == BUILDING_ENERGY_TRANSMITTER)
                        field_11c = 30;
                    else
                        field_11c = 80;
                    switch_power(0);
                    return 0;
                }
                switch_power(1);
                is_source = 1;
                field_180 = supply_given;
                field_184 = 0;
                field_18c = 0;
                field_188 = 0;
                hold(supplier, (Building *)0);
                field_68->FUN_004c82e0(this);
            }
        done:;
        }
    }
    return 1;
}

void Building::FUN_0041fef0(Building *building)
{
    hold(building->supplier, this);
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT
        || building->building_kind == BUILDING_ENERGY_TRANSMITTER
        || building->building_kind == BUILDING_ENERGY_BATTERY) {
        if (!supplied)
            supplied = new_array(supplied);
        add(supplied, building);
        building->switch_power(1);
        if (building->building_kind == BUILDING_POWER_PLANT
            || building->building_kind == BUILDING_SOLAR_POWER_PLANT)
            field_180 += building->supply_given;
    } else {
        if (!field_17c)
            field_17c = new_array(field_17c);
        add(field_17c, building);
        building->switch_power(1);
        field_184 += building->values()->field_d4;
    }
    FUN_0041f170();
}

void Building::FUN_004200e0(Building *source)
{
    int i = -1;
    is_source = 0;
    hold(supplier, (Building *)0);
    source->FUN_0041fef0(this);
    while (List<ByDestructor>::next_live(supplied, i)) {
        hold(((Building *)supplied->elements[i])->supplier, (Building *)0);
        source->FUN_0041fef0((Building *)supplied->elements[i]);
    }
    empty(supplied);
    i = -1;
    while (List<ByDestructor>::next_live(field_17c, i)) {
        hold(((Building *)field_17c->elements[i])->supplier, (Building *)0);
        source->FUN_0041fef0((Building *)field_17c->elements[i]);
    }
    if (field_17c) {
        set_size(field_17c, 0, (ByDestructor *)0);
        if (field_17c)
            delete_array(field_17c);
        field_17c = 0;
    }
}

void Building::FUN_0041ec10(Building *building)
{
    if (field_134
        && (field_134 == building
            || (field_134->building_kind == BUILDING_COPULA
                && field_134->position.tile_x() == building->position.tile_x()
                && field_134->position.tile_y() == building->position.tile_y())))
        clear(field_134, DAT_0072c740);
    for (int i = 0; i < carried.count; i++)
        if (carried.elements[i] == building)
            return;
    insert_at(&carried, 0, building);
    if (building->building_kind == BUILDING_GENERATOR
        || building->building_kind == BUILDING_SOLAR_BATTERY) {
        building->switch_power(1);
        supply_given += building->supply_given;
        Building *source = is_source ? this : supplier;
        if (source && (source->building_kind == BUILDING_POWER_PLANT
            || source->building_kind == BUILDING_SOLAR_POWER_PLANT)) {
            source->field_180 += building->supply_given;
            source->FUN_0041f170();
        }
    }
    set_changed();
}

void Building::FUN_00422620(Building *building)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT
        || building->building_kind == BUILDING_ENERGY_TRANSMITTER
        || building->building_kind == BUILDING_ENERGY_BATTERY) {
        int i = -1;
        while (List<Inline>::next_live_at(supplied, i)) {
            if (supplied->elements[i] == building) {
                List<ByDestructor>::remove(supplied, i);
                if (building->is_on && building->building_kind == BUILDING_ENERGY_BATTERY) {
                    if (building->state == 0x28)
                        field_18c -= building->field_198;
                    else if (building->state == 0x29)
                        field_188 -= building->field_198;
                }
                break;
            }
        }
    } else {
        int i = -1;
        while (List<Inline>::next_live_at(field_17c, i)) {
            if (field_17c->elements[i] == building) {
                List<ByDeleting>::remove(field_17c, i);
                if (building->is_on)
                    field_184 -= building->values()->field_d4;
                break;
            }
        }
    }
    FUN_0041f170();
}

// Another source asked for: not when it's stopped or gone
__forceinline int Building::find_source()
{
    return !(flags & 8) && is_to_be_on && !(building_flags & 0x10) && find_power_source(0);
}

// Off, until it looks for a source again
__forceinline void Building::lose_source()
{
    switch_power(0);
    field_118 = 1;
    if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT)
        field_11c = 0;
    else
        field_11c = 1;
    hold(supplier, (Building *)0);
}

void Building::FUN_004229e0(int a, int b)
{
    if (!field_68)
        return;
    ObjectArray *sources = 0;
    ObjectArray *users = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(supplied, i)) {
        CountedObject *building = supplied->elements[i];
        if (!sources)
            sources = new_array(sources);
        add(sources, building);
    }
    i = -1;
    while (List<ByDeleting>::next_live(field_17c, i)) {
        CountedObject *building = field_17c->elements[i];
        if (!users)
            users = new_array(users);
        add(users, building);
    }
    empty(supplied);
    empty(field_17c);
    if (b)
        field_68->FUN_004c8520(this);
    is_source = 0;
    if (!a && !find_source()) {
        switch_power(0);
        field_118 = 1;
        field_11c = 1;
    }
    i = -1;
    while (List<ByDeleting>::next_live(sources, i)) {
        Held<Building> building((Building *)sources->elements[i]);
        if (building.object->building_kind == BUILDING_POWER_PLANT
            || building.object->building_kind == BUILDING_SOLAR_POWER_PLANT) {
            hold(building.object->supplier, (Building *)0);
            if (!building.object->find_source())
                building.object->lose_source();
            List<ByDeleting>::remove(sources, i);
            i--;
        }
    }
    i = -1;
    while (List<ByDeleting>::next_live(sources, i)) {
        Held<Building> building((Building *)sources->elements[i]);
        hold(building.object->supplier, (Building *)0);
        if (!building.object->find_source())
            building.object->lose_source();
    }
    empty(sources);
    int lost = 0;
    i = -1;
    while (List<ByDeleting>::next_live(users, i)) {
        Held<Building> building((Building *)users->elements[i]);
        hold(building.object->supplier, (Building *)0);
        if (!building.object->find_source()) {
            building.object->switch_power(0);
            building.object->field_118 = 1;
            building.object->field_11c = lost % 10 + 2;
            hold(building.object->supplier, (Building *)0);
            lost++;
        }
    }
    empty(users);
}

void Building::FUN_00423020(int percent, int inner)
{
    if (building_kind == BUILDING_SOLAR_POWER_PLANT || building_kind == BUILDING_SOLAR_BATTERY) {
        field_170 = percent;
        supply_given = (unsigned)(((0xff - DAT_0078b09c[position.y >> 10][position.x >> 10])
                                   * 60 / 0xff + 40) * values()->field_e4 * percent) / 10000;
    }
    if (building_kind == BUILDING_SOLAR_POWER_PLANT) {
        int count = carried.count;
        int i;
        for (i = 0; i < count; i++) {
            ((Building *)carried.elements[i])->FUN_00423020(percent, 1);
            supply_given += ((Building *)carried.elements[i])->supply_given;
        }
        if (is_source && !inner) {
            int before = field_180;
            field_180 = supply_given;
            i = -1;
            while (List<ByDestructor>::next_live(supplied, i)) {
                Held<Building> building((Building *)supplied->elements[i]);
                building.object->FUN_00423020(percent, 1);
                if (building.object->building_kind == BUILDING_POWER_PLANT
                    || building.object->building_kind == BUILDING_SOLAR_POWER_PLANT)
                    field_180 += building.object->supply_given;
            }
            if (field_180 != before)
                FUN_0041f170();
        }
    }
}

void Building::FUN_0041f170()
{
    int i;
    int count;
    if (field_180 >= field_184) {
    over:
        count = 0;
        i = -1;
        while (List<ByDeleting>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                && building.object->is_to_be_on && !(building.object->flags & 8)
                && building.object->field_19c < building.object->field_190)
                count++;
        }
        field_188 = 0;
        field_18c = 0;
        if (count > 0) {
            int more = field_180 - field_184;
            field_18c = more;
            int share = more / count;
            int rest = more - share * count;
            i = -1;
            while (List<ByDeleting>::next_live(supplied, i)) {
                Held<Building> building((Building *)supplied->elements[i]);
                if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                    && building.object->is_to_be_on && !(building.object->flags & 8)) {
                    if (building.object->field_19c < building.object->field_190) {
                        building.object->switch_power(1);
                        building.object->state = 0x28;
                        building.object->field_198 = share + rest;
                        rest = 0;
                    } else {
                        building.object->switch_power(1);
                        building.object->state = 0;
                        building.object->field_198 = 0;
                    }
                }
            }
        }
    } else {
        count = 0;
        i = -1;
        while (List<ByDeleting>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                && building.object->is_to_be_on && !(building.object->flags & 8)
                && building.object->field_19c > 0
                && (building.object->has_charge() || building.object->state == 0x29))
                count++;
        }
        field_188 = 0;
        field_18c = 0;
        if (count <= 0) {
            int off = 0;
            i = -1;
            while (List<Inline>::next_live(field_17c, i)) {
                if (field_180 - field_184 >= 0)
                    break;
                Held<Building> building((Building *)field_17c->elements[i]);
                if (building.object->is_on) {
                    List<ByDeleting>::remove(field_17c, i);
                    i--;
                    field_184 -= building.object->values()->field_d4;
                    hold(building.object->supplier, (Building *)0);
                    building.object->switch_power(0);
                    building.object->field_118 = 1;
                    building.object->field_11c = off++ % 20 + 40;
                }
            }
            if (field_180 >= field_184)
                goto over;
        } else {
            int lacking = field_184 - field_180;
            field_188 = lacking;
            int share = lacking / count;
            int rest = lacking - share * count;
            i = -1;
            while (List<ByDeleting>::next_live(supplied, i)) {
                Held<Building> building((Building *)supplied->elements[i]);
                if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                    && building.object->is_to_be_on && !(building.object->flags & 8)) {
                    if (building.object->field_19c > 0
                        && (building.object->has_charge()
                            || building.object->state == 0x29)) {
                        building.object->switch_power(1);
                        building.object->state = 0x29;
                        building.object->field_198 = share + rest;
                        rest = 0;
                    } else {
                        building.object->switch_power(1);
                        building.object->state = 0;
                        building.object->field_198 = 0;
                    }
                }
            }
        }
    }
}

// --- its states -------------------------------------------------------------

void Building::FUN_00422480(int a, int b)
{
    if (building_kind == BUILDING_WALL && position.z > field_260 + 0x1e) {
        state = 0x23;
        state_ticks = 0;
        is_on = 1;
        flags &= ~2;
        return;
    }
    int id = values()->field_2c;
    if (id != -1) {
        ParameterValue *blast = ::entry_values(id);
        if ((blast[0].word & 0x10004) == 0x10004 && blast[0x38 / 4].word != 0) {
            if (!(building_flags & 4)) {
                flags &= ~2;
                FUN_00477960();
                building_flags |= 4;
                if (building_flags & 8) {
                    building_flags &= ~8;
                    set_changed();
                }
                field_122 = blast[0x3c / 4].word + blast[0x40 / 4].word;
                field_25c = blast[0x40 / 4].word;
                field_264 = b << 16 | (WORD)a;
                if (building_kind == BUILDING_WALL) {
                    WORD x = position.x;
                    WORD y = position.y;
                    field_104.x = x;
                    field_104.y = y;
                    field_104.z = g_ground_height[y >> 8][x >> 8] + mesh->footprint_heights[0];
                }
            }
            return;
        }
    }
    CActive::FUN_00477900(a, b);
}

// How full it is, as its third animation's frame
__forceinline void Building::show_stock()
{
    if (state_ticks-- > 0)
        return;
    state_ticks = 0x28;
    int frame = (unsigned)(field_19c * mesh->frames(2)) / (unsigned)field_190;
    if (frame >= mesh->frames(2))
        frame = mesh->frames(2) - 1;
    set_frame(2, frame);
}

int Building::FUN_004255d0()
{
    switch (state) {
    case 0x28:
        if ((unsigned)field_19c < (unsigned)field_190) {
            field_19c += field_198;
            show_stock();
        } else {
            field_19c = field_190;
            if (supplier) {
                state = 0;
                supplier->FUN_0041f170();
            }
        }
        break;
    case 0x29:
        if (field_19c > 0) {
            field_19c -= field_198;
            if (field_19c <= 0) {
                field_19c = 0;
                if (supplier) {
                    state = 0;
                    supplier->FUN_0041f170();
                }
            }
            show_stock();
        }
        break;
    }
    return 0;
}

int Building::FUN_00428430()
{
    if (state == 0x23 || state == 0x24) {
        int down = state_ticks * 7;
        if (position.z - down <= field_260) {
            if (state != 0x24) {
                FUN_0041a7d0(position.tile_x(), position.tile_y(), 0, heading);
                state = 0x24;
            }
            Position point(position.x, position.y, field_260);
            place_at(&point, &heading, 3);
            FUN_0041aef0(0, down);
            is_on = 0;
            FUN_004778d0(0, 0);
        } else {
            state_ticks++;
            Position point(position.x, position.y, position.z - down);
            place_at(&point, &heading, 3);
            FUN_0041aef0(0, state_ticks * 7);
            if (position.z - field_260 <= 0x1e && state != 0x24) {
                FUN_0041a7d0(position.tile_x(), position.tile_y(), 0, heading);
                state = 0x24;
            }
        }
    }
    return 0;
}

int Building::FUN_004280d0()
{
    int i;
    if (field_284) {
        field_284 = 0;
        for (i = 0; i < 2; i++)
            if (field_270[i] && field_278[i] && FUN_0042dcf0(field_270[i]))
                FUN_0042d6a0(field_270[i]);
    }
    if (state == 0xe) {
        for (i = 0; i < 2; i++) {
            if (field_280 & (1 << i)) {
                if (field_270[i] && field_278[i]) {
                    if (!FUN_0042d020(i)) {
                        field_280 &= ~(1 << i);
                        if (!field_280)
                            state = 0;
                    }
                } else
                    state = 0;
            }
        }
    }
    return 0;
}

// --- the two of its kind (0x1b) it's joined to ------------------------------

// Another no longer joined to it, or with none given both of them
__forceinline void Building::unjoin(Building *other)
{
    int i;
    if (!other) {
        for (i = 0; i < 2; i++)
            clear(field_270[i], DAT_0072c740);
        return;
    }
    for (i = 0; i < 2; i++) {
        if (field_270[i] == other) {
            clear(field_270[i], DAT_0072c740);
            return;
        }
    }
}

// The first of the two places that's free, or 2
__forceinline int Building::free_place()
{
    int i;
    for (i = 0; i < 2; i++)
        if (!field_270[i])
            break;
    return i;
}

__forceinline int Building::is_joined(Building *other)
{
    for (int i = 0; i < 2; i++)
        if (field_270[i] == other)
            return 1;
    return 0;
}

__forceinline int Building::distance_to(Building *other)
{
    Position at(other->position.x, other->position.y, other->position.z);
    int y = magnitude(position.y - at.y);
    int x = magnitude(position.x - at.x);
    return distance(x, y);
}

void Building::FUN_0042bc20(Building *other, int close)
{
    if (!(flags & 2) || !other || !(other->flags & 2))
        return;
    Position at(other->position.x, other->position.y, other->position.z);
    if (!close) {
        int y = magnitude(position.y - at.y);
        int x = magnitude(position.x - at.x);
        if (distance(x, y) > 0x500)
            return;
    }
    if (FUN_0042dcf0(other))
        return;
    int place = other->free_place();
    if (place == 2)
        return;
    hold(other->field_270[place], this);
    place = free_place();
    if (place != 2) {
        hold(field_270[place], other);
        if (is_on && other->is_on)
            FUN_0042c0d0(other, 1, 0);
    } else
        other->unjoin(this);
}

void Building::FUN_0042d6a0(Building *other)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (field_270[i] == other) {
            if (field_278[i])
                FUN_0042c0d0(field_270[i], 0, 0);
            field_270[i]->unjoin(this);
            unjoin(field_270[i]);
            return;
        }
    }
    for (i = 0; i < 2; i++) {
        if (!field_270[i]) {
            for (int j = 0; j < 2; j++) {
                if (!other->field_270[j]) {
                    if (distance_to(other) <= 0x500 && !FUN_0042dab0(other))
                        FUN_0042bc20(other, 1);
                    return;
                }
            }
            return;
        }
    }
}

void Building::FUN_0042d920(int x, int y, int other_x, int other_y)
{
    if (x != -1) {
        Held<Building> found(0, 0);
        FUN_00549010(x, y, 0, (CountedObject **)&found.object);
        if (found.object) {
            if ((found.object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
                && found.object->building_kind == BUILDING_LASER_WALL
                && shares_with(found.object)) {
                if (!is_joined(found.object))
                    FUN_0042d6a0(found.object);
            }
        }
    }
    if (other_x != -1) {
        Held<Building> found(0, 0);
        FUN_00549010(other_x, other_y, 0, (CountedObject **)&found.object);
        if (found.object) {
            if ((found.object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
                && found.object->building_kind == BUILDING_LASER_WALL && shares_with(found.object))
                FUN_0042d6a0(found.object);
        }
    }
}

// --- the building beside a tile that can carry one ---------------------------

extern "C" Building *__stdcall find_carrier_beside(Building *building, int x, int y,
                                                   int layer)
{
    Held<Building> found(0, 0);
    int i = 0;
    for (;;) {
        PlayerPart *party;
        Building *carrier;
        int at_x;
        int at_y;
        switch (i) {
        case 0:
            at_x = x;
            at_y = y - 1;
            break;
        case 1:
            at_x = x;
            at_y = y + 1;
            break;
        case 2:
            at_x = x - 1;
            at_y = y;
            break;
        case 3:
            at_x = x + 1;
            at_y = y;
            break;
        default:
            at_x = x;
            at_y = y;
            break;
        }
        FUN_00549010(at_x, at_y, layer, (CountedObject **)&found.object);
        if (!found.object)
            goto next;
        if ((found.object->class_bits() & OBJECT_BUILDING) != OBJECT_BUILDING)
            goto next;
        party = building->player_part();
        if (found.object->player_part() != party)
            goto next;
        if (found.object->entry_id == building->entry_id)
            carrier = found.object->carrier;
        else if (found.object->values()->field_dc == building->entry_id)
            carrier = found.object;
        else
            goto next;
        if (carrier && carrier->carried.count < carrier->values()->field_e0)
            return carrier;
    next:
        if (++i >= 4)
            return 0;
    }
}

BYTE Building::FUN_00429c40(const Position *position)
{
    Building *carrier = find_carrier_beside(this, position->x, position->y,
                                            position->z);
    if (carrier)
        return carrier->FUN_0041e4c0(this, position->x, position->y,
                                     position->z, 0, 0);
    return 0;
}

// --- the weather it makes ---------------------------------------------------

void Building::FUN_00434770(int x, int y, int kind)
{
    switch (kind) {
    case 0:
        player_part()->get_level()->FUN_00567ee0(x, y, 30, 300, 2000, 300, 10);
        break;
    case 1:
        player_part()->get_level()->FUN_00567f10(x, y, 30, 300, 2000, 300, 10);
        break;
    case 2:
        player_part()->get_level()->FUN_00567f80(x, y, 30, 300, 1200, 300, 10, 2, 5);
        break;
    case 3:
        player_part()->get_level()->FUN_00567fc0(x, y, 30, 300, 1200, 300, 2, 5, -1, -1);
        break;
    case 4: {
        x -= position.tile_x();
        y -= position.tile_y();
        int direction = direction_of(x, y);
        player_part()->get_level()->FUN_00568000(300, 1200, 300, 10, direction);
        break;
    }
    case 5:
        player_part()->get_level()->FUN_00568030(x, y);
        break;
    }
}

// --- the tile before its door cleared ---------------------------------------

void Building::FUN_00433ad0(const Position *position)
{
    Position point(0, 0, 0);
    int length;
    int direction;
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        Position offset(0, 0, 0);
        mesh->point_of_slot(0x30, heading, &offset);
        point.copy(this->position);
        if (offset.x != 0x8000)
            point.add(offset);
        length = 4;
        direction = heading;
    } else {
        if (makes_units())
            length = 4;
        else
            length = 3;
        if (building_kind == BUILDING_TRANSPORT_CENTER) {
            int turned = heading;
            Position offset;
            mesh->point_of_slot(0x30, turned, &offset);
            point.assign(&this->position);
            point.FUN_00418d30(&offset);
            direction = heading;
        } else
            FUN_005e4480_s331(&point, &direction);
        if (building_kind == BUILDING_TUNNEL_ENTRANCE && (this->position.z & 0xe000) == 0x2000) {
            int x = point.tile_x();
            int y = point.tile_y();
            const RECT *edges = &player_part()->get_level()->edges;
            find_exit(x, y, this->position.layer(), direction, edges, position);
            return;
        }
    }
    int x = point.tile_x();
    int y = point.tile_y();
    const RECT *edges = &player_part()->get_level()->edges;
    FUN_00433cb0(x, y, this->position.layer(), direction, length,
        building_kind == BUILDING_WATER_BASE, edges, position);
}

// --- the vehicle it lets out ------------------------------------------------

// A command to move to the position its +0x1d4 holds, for the vehicle
__forceinline UnitCommand *Building::send_away(CActive *vehicle)
{
    UnitCommand *command = make_command(COMMAND_MOVE);
    command->parameters[0] = (BYTE)field_1d8.x;
    command->parameters[1] = (BYTE)field_1d8.y;
    command->parameters[2] = (BYTE)field_1d8.z;
    vehicle->give_command(command);
    return command;
}

void Building::FUN_00430150(CActive *vehicle)
{
    FUN_00430770();
    if (makes_units()) {
        UnitCommand *command = send_away(vehicle);
        leaving_vehicle->FUN_005e4480_s329(this, 1);
        release(command);
    } else if (building_kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_TELEPORT) {
        if (field_1d4) {
            field_1d4 = 0;
            BYTE holds = g_tiles[field_1d8.y][field_1d8.x]
                             >> (field_1d8.z + 4) * 3 & 7;
            if (holds == 4)
                FUN_00433ad0(&field_1d8);
            release(send_away(vehicle));
        }
        leaving_vehicle->FUN_005e4480_s329(this, 0);
    }
    clear(leaving_vehicle, DAT_0072c740);
    if (mesh->frames(1) > 1) {
        state = 8;
        set_frame(1, mesh->frames(1) - 1);
        if (building_kind != BUILDING_TELEPORT && building_kind != BUILDING_TUNNEL_ENTRANCE)
            set_timed_flags(4);
    } else if (building_kind != BUILDING_BASE && building_kind != BUILDING_FACTORY_LC
        && building_kind != BUILDING_FACTORY && building_kind != BUILDING_WATER_BASE) {
        field_298 = 0;
        state = 0;
    } else
        state = 9;
}

// --- the transport for its money --------------------------------------------

void Building::FUN_00423f50()
{
    if (money_to_go < values()->field_108)
        return;
    field_28c = values()->field_108;
    if (values()->field_144 == 1) {
        if (money_transport)
            return;
        Class_0073933c *transport = (Class_0073933c *)
            make_map_object(values()->field_110, player_part(), 1);
        if (money_transport)
            money_transport->give_up();
        money_transport = transport;
        transport->set_seen_by(FUN_00477df0());
        money_transport->FUN_00556d20(this);
        set_frame(1, 0);
        state = 0x10;
    } else if (values()->field_144 == 2) {
        if (!FUN_005463a0_s33(0)) {
            CActive *load = (CActive *)make_map_object(values()->field_100, 0, 1);
            load->heading = mesh->mesh_slots[8].field_6;
            FUN_00630160_s34(load, 0);
            set_frame(1, 0);
            state = 0x18;
            release(load);
        }
        player_part()->FUN_004ce2c0(this);
    } else
        player_part()->FUN_004ce2c0(this);
}

// --- a unit's place among those waiting -------------------------------------

void Building::FUN_00431740(CountedObject *other, CActive *object, int a)
{
    int i = field_2d4.FUN_00438150(object, other);
    if (i != -1)
        field_2d4.let_go_at(i);
    if (!(object->flags & 2) || !(object->flags & 4))
        return;
    if (object->player_part() != player_part())
        return;
    Room<ObjectWithOrders> waiting;
    waiting->construct(object);
    waiting->field_c = a;
    waiting->field_8 = 0;
    waiting_orders.FUN_00437d20(waiting.operator->());
    waiting->destroy();
}

void Building::FUN_00432ea0()
{
    int count = waiting_orders.count;
    int i = 0;
    while (i < count) {
        CActive *object = (CActive *)waiting_orders.elements[i].object;
        if ((object->flags & 2) && (object->flags & 4)) {
            PlayerPart *part = player_part();
            if (object->player_part() == part) {
                i++;
                continue;
            }
        }
        waiting_orders.remove_at(i);
        count--;
    }
}

// --- switched on and off ----------------------------------------------------

// Bit 18 of the tile at its door (slot 330) set or cleared, and the tile shown
__forceinline void Building::mark_door(int on)
{
    Position point(0, 0, 0);
    int direction;
    FUN_00410c40(&point, &direction);
    int x = point.tile_x();
    int y = point.tile_y();
    int layer = point.layer();
    if (on)
        g_tiles[y][x] |= 0x40000;
    else
        g_tiles[y][x] &= ~0x40000;
    RECT tiles = {x, y, x + 1, y + 1};
    player_part()->get_level()->ground_changed(&tiles, layer);
}

void Building::switch_power(int on)
{
    if (on) {
        if (!is_on) {
            set_flags(0x10);
            if (building_kind == BUILDING_COPULA && state == 0x14)
                set_flags(0x20);
            if (field_c6 == 1)
                FUN_00477de0(0xff);
            {
                for (int i = 0; i < 2; i++)
                    if (field_124[i])
                        field_124[i]->FUN_00546170();
            }
            if (building_kind == BUILDING_LASER_WALL) {
                for (int i = 0; i < 2; i++)
                    if (field_270[i] && field_270[i]->is_on)
                        FUN_0042c0d0(field_270[i], 1, 0);
            }
            if (building_kind == BUILDING_TELEPORT) {
                if (field_294 && field_294->is_on)
                    mark_door(1);
                ObjectArray **list = player_part()->buildings_slot();
                int i = -1;
                while (List<ByDestructor>::next_live(*list, i)) {
                    Building *building = (Building *)(*list)->elements[i];
                    if (building != this && building->building_kind == BUILDING_TELEPORT
                        && building->field_294 == this && building->is_on) {
                        Position point(0, 0, 0);
                        int direction;
                        building->FUN_00410c40(&point, &direction);
                        int x = point.tile_x();
                        int y = point.tile_y();
                        int layer = point.layer();
                        g_tiles[y][x] |= 0x40000;
                        Type_0041dee0 tiles;
                        building->player_part()->get_level()->ground_changed(
                            tiles.FUN_0041dee0(x, y, x + 1, y + 1), layer);
                    }
                }
            }
            if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
                Position point(0, 0, 0);
                int direction;
                FUN_00410c40(&point, &direction);
                int x = point.tile_x();
                int y = point.tile_y();
                int layer = point.layer();
                BYTE apart = ~(g_tiles[y][x] >> 18) & 1;
                if (apart && field_294 && field_294->is_on) {
                    g_tiles[y][x] |= 0x40000;
                    RECT tiles = {x, y, x + 1, y + 1};
                    player_part()->get_level()->ground_changed(&tiles, layer);
                }
            }
            if (building_kind == BUILDING_RESEARCH_CENTER)
                player_part()->FUN_004c9660(this);
            if (building_kind == BUILDING_HEADQUARTERS && (BYTE)field_2ef != 0xff)
                player_part()->FUN_004cfb30(field_2ef, 1);
            if (building_kind == BUILDING_POWER_PLANT
                || building_kind == BUILDING_SOLAR_POWER_PLANT
                || building_kind == BUILDING_ENERGY_BATTERY
                || building_kind == BUILDING_ENERGY_TRANSMITTER)
                player_part()->FUN_004cc910(this, 1);
        }
    } else if (is_on) {
        clear_flags(0x10);
        if (building_kind == BUILDING_COPULA && state == 0x14)
            clear_flags(0x20);
        {
            for (int i = 0; i < 2; i++)
                if (field_124[i])
                    field_124[i]->FUN_00546130();
        }
        if (building_kind == BUILDING_LASER_WALL) {
            for (int i = 0; i < 2; i++)
                if (field_270[i] && field_270[i]->is_on)
                    FUN_0042c0d0(field_270[i], 0, 0);
        }
        if (building_kind == BUILDING_TELEPORT) {
            if (field_294 && field_294->is_on)
                mark_door(0);
            ObjectArray **list = player_part()->buildings_slot();
            int i = -1;
            while (List<Inline>::next_live(*list, i)) {
                Building *building = (Building *)(*list)->elements[i];
                if (building != this && building->building_kind == BUILDING_TELEPORT
                    && building->field_294 == this && building->is_on)
                    building->mark_door(0);
            }
        }
        if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
            Position point(0, 0, 0);
            int direction;
            FUN_00410c40(&point, &direction);
            int x = point.tile_x();
            int y = point.tile_y();
            int layer = point.layer();
            if (g_tiles[y][x] & 0x40000) {
                g_tiles[y][x] &= ~0x40000;
                RECT tiles = {x, y, x + 1, y + 1};
                player_part()->get_level()->ground_changed(&tiles, layer);
            }
        }
        if (building_kind == BUILDING_RESEARCH_CENTER)
            player_part()->FUN_004c9680(this);
        if (building_kind == BUILDING_HEADQUARTERS && (BYTE)field_2ef != 0xff)
            player_part()->FUN_004cfb30(field_2ef, 0);
        if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
            || building_kind == BUILDING_ENERGY_BATTERY
            || building_kind == BUILDING_ENERGY_TRANSMITTER)
            player_part()->FUN_004cc910(this, 0);
    }
    is_on = on;
}

extern "C" int FUN_00468ec0();
// By tile, bit 15 where a wall stands (0x41ce60)
extern "C" WORD DAT_007e80a0[256][256];
extern "C" int g_game_state;
extern "C" void *__stdcall allocate_effect(unsigned size);

// --- its footprint on the map -----------------------------------------------

void Building::FUN_0041a410(int on, int x, int y, int direction)
{
    unsigned cells = FUN_00546c20(direction);
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    cells &= 0xffff;
    int what = on ? 4 : 0;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++) {
        for (int along = 0; along < 4; along++) {
            if (cells & cell) {
                POINT tile;
                tile.y = down - up + y;
                tile.x = along - left + x;
                DWORD *flags = &g_tiles[tile.y][tile.x];
                *flags = *flags & ~0x7000 | what << 12;
            }
            cell >>= 1;
        }
    }
}

void Building::FUN_0041b2a0(int a)
{
    if (building_kind == BUILDING_WALL)
        return;
    int x = position.tile_x();
    int y = position.tile_y();
    int layer = position.layer();
    unsigned print = FUN_00546c20(heading);
    unsigned left = print >> 30;
    unsigned up = print >> 28 & 3;
    unsigned cells = print & 0xffff;
    unsigned cell = 0x8000;
    FUN_0049bd90_s81();
    for (int down = 0; down < 4; down++) {
        for (int along = 0; along < 4; along++) {
            if (cells & cell)
                FUN_00547ad0(0x40, along - (int)left + x, down - (int)up + y, layer, a);
            cell >>= 1;
        }
    }
}

// The players that see the cells around its own, with slot 44's
WORD Building::FUN_0042f4c0(Position position)
{
    WORD players = FUN_00477df0();
    int x = position.x >> 10;
    int y = position.y >> 10;
    RECT edges = player_part()->get_level()->edges;
    int left = x - 1 < edges.left >> 2 ? edges.left >> 2 : x - 1;
    int right = x + 1 < edges.right >> 2 ? x + 1 : (edges.right - 1) >> 2;
    int top = y - 1 < edges.top >> 2 ? edges.top >> 2 : y - 1;
    int bottom = y + 1 >= edges.bottom >> 2 ? (edges.bottom - 1) >> 2 : y + 1;
    for (int row = top; row <= bottom; row++) {
        WORD *cell = &DAT_008880a0[row * GRID_WIDTH + left];
        for (int column = left; column <= right; column++)
            players |= *cell++;
    }
    return players;
}

void Building::FUN_0041ce60()
{
    FUN_0040cf00();
    if (FUN_00468ec0())
        FUN_0041b8b0();
    int i;
    if (building_kind == BUILDING_WALL) {
        int x = position.tile_x();
        int y = position.tile_y();
        FUN_0041a410(1, x, y, heading);
        if (flags & 4) {
            int cell = 0x8000;
            unsigned cells = FUN_00546c20(heading);
            int up = cells >> 28 & 3;
            int left = cells >> 30;
            cells &= 0xffff;
            for (int down = 0; down < 4; down++)
                for (int along = 0; along < 4; along++) {
                    if (cell & cells) {
                        DAT_007e80a0[down - up + y][along - left + x] |= 0x8000;
                    }
                    cell >>= 1;
                }
        }
    } else if ((flags & 4) && building_kind != BUILDING_UNDER_COPULA)
        FUN_00547380(4, -1, -1, -1, -1);
    if (building_kind == BUILDING_LASER_WALL && (flags & 4)) {
        for (i = 0; i < 2; i++)
            if (field_270[i] && field_278[i])
                FUN_0042c0d0(field_270[i], 1, 1);
    }
    if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        Position point(0, 0, 0);
        int direction;
        FUN_00410c40(&point, &direction);
        DWORD *tile = &g_tiles[point.tile_y()][point.tile_x()];
        if (!(*tile & 0x40000) && is_on && field_294 && field_294->is_on)
            *tile |= 0x40000;
    }
    if (building_kind == BUILDING_TELEPORT && is_on && field_294 && field_294->is_on) {
        Position point(0, 0, 0);
        int direction;
        FUN_00410c40(&point, &direction);
        g_tiles[point.tile_y()][point.tile_x()] |= 0x40000;
    }
}

// --- removed, and given to another player -----------------------------------

// A wall (kind 0x24) destroyed as slot 300 does, counted for a part that did
// it, and gone
__forceinline void Building::destroy_wall(PlayerPart *part)
{
    if ((class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        int player = player_part()->player_number;
        part->statistics.field_ac[player]++;
    } else if ((class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        int kind = values()->kind;
        if (kind != 0x1b && (building_kind != BUILDING_TUNNEL_ENTRANCE
            || (position.z & 0xe000) != 0x2000) && kind != 0x16 && kind != 0x17 && kind != 0x14
            && kind != 0x15) {
            int player = player_part()->player_number;
            part->statistics.field_6c[player]++;
        }
    }
    if (flags & 2)
        FUN_00476a20(0);
}

__forceinline void Building::drop_source()
{
    Building *source = supplier;
    supplier = 0;
    if (source)
        source->give_up();
}

void Building::FUN_0042f870()
{
    BYTE bits = timed_flags;
    CActive::FUN_00411e50();
    timed_flags = bits;
    if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
        || building_kind == BUILDING_ENERGY_TRANSMITTER
        || building_kind == BUILDING_ENERGY_BATTERY) {
        if (is_source) {
            FUN_004229e0(1, 1);
            switch_power(0);
            return;
        }
        if (supplier)
            supplier->FUN_004229e0(0, 1);
        drop_source();
    } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) {
        if (carrier)
            carrier->FUN_0041ee30(this);
        if (building_kind != BUILDING_SILO && building_kind != BUILDING_PLASMA_CANNON)
            return;
        if (supplier)
            supplier->FUN_00422620(this);
        drop_source();
    } else if (building_kind == BUILDING_WALL) {
        ++references;
        FUN_0054a1c0(&position, 0, 0x7fff, 3);
        destroy_wall(player_part());
        give_up();
        return;
    } else if (building_kind != BUILDING_COPULA) {
        if (supplier)
            supplier->FUN_00422620(this);
        drop_source();
    }
    switch_power(0);
}

// The game's random number below n
static __forceinline int random(int n)
{
    g_random_state = g_random_state * 214013 + 2531011;
    return ((g_random_state >> 16) & 0x7fff) % n;
}

// To be destroyed in so many ticks (0x422480 does it)
__forceinline void Building::doom(int ticks)
{
    building_flags |= 2;
    field_122 = ticks;
}

void Building::FUN_00422170()
{
    int count = carried.count;
    int i;
    for (i = 0; i < count; i++)
        ((Building *)carried.elements[i])->doom(random(0xf0));
    ObjectArray **list = player_part()->FUN_004cb620();
    int k = -1;
    while (List<ByDeleting>::next_live(*list, k)) {
        Building *building = (Building *)(*list)->elements[k];
        if (building->carrier == this)
            building->doom(random(0xf0));
    }
    list = player_part()->FUN_004cb630();
    k = -1;
    while (List<ByDestructor>::next_live(*list, k)) {
        Building *made = (Building *)((Building *)(*list)->elements[k])->field_238;
        if (made && (made->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
            && made->carrier == this) {
            if (made->flags & 4)
                made->doom(random(0xf0));
            else
                ((Building *)(*list)->elements[k])->doom(random(0xf0));
        }
    }
}

// --- the ammunition's units ordered (kind 8) ---------------------------------

int Building::FUN_00425db0()
{
    if (state_ticks-- > 0)
        return 0;
    state_ticks = 0x28;
    FUN_00432ea0();
    if (waiting_orders.count <= 0)
        return 0;
    CActive *unit = FUN_00432d30();
    int i;
    if (unit) {
        if (FUN_00432bd0(unit)) {
            unsigned now = g_world_tick;
            if (FUN_00433130((Type_00433130 *)waiting_orders.elements) + waiting_orders.elements[0].field_c < now
                || FUN_00433270()) {
                UnitCommand *command = make_command(COMMAND_MOVE_TO_SUPPLY_CENTER_FOR_LOADING);
                unit->give_command(command);
                state_ticks = 100;
                release(command);
            }
        } else
            state_ticks = 0x50;
        return 0;
    }
    state_ticks = 0x50;
    i = -1;
    ListSlot *units = (ListSlot *)&field_2a4;
    if (units->array && !units->next(&i))
        FUN_0056d130(&units->array);
    if (units->array)
        return 0;
    ObjectArray **list = player_part()->buildings_slot();
    int k = -1;
    for (;;) {
        if (!List<ByDestructor>::next_live(*list, k))
            return 0;
        Building *building = (Building *)(*list)->elements[k];
        if (building->building_kind != BUILDING_SUPPLY_CENTER)
            continue;
        units = (ListSlot *)&building->field_2a4;
        i = -1;
        if (units->array && !units->next(&i))
            FUN_0056d130(&units->array);
        if (units->array)
            break;
    }
    int count = waiting_orders.count;
    for (int n = 0; n < count; n++) {
        ObjectWithOrders *waiting = &waiting_orders.elements[n];
        if (waiting->object && (waiting->object->flags & 2))
            ((Building *)(*list)->elements[k])->FUN_004313d0(waiting->object,
                                                             waiting->field_c,
                                                             waiting->field_4);
    }
    waiting_orders.remove_all();
    return 0;
}

// --- put on the map ---------------------------------------------------------

void Building::FUN_0041b520()
{
    PlayerPart *part = player_part();
    int own = part->player->race == entry_side(entry_id);
    int can_run = 1;
    field_12c = 0;
    if (values()->field_d0 != -1) {
        Position offset(0, 0, 0);
        for (int i = 0; i < 2; i++) {
            mesh->point_of_slot(i + 0x24, heading, &offset);
            if ((short)offset.x != -0x8000 && !field_124[i] && g_game_state != GAME_EDITOR) {
                field_12c = 1;
                Position point(position.x + offset.x,
                               position.y + offset.y,
                               position.z + offset.z);
                PuffSource *made = (PuffSource *)allocate_effect(sizeof(PuffSource));
                made = made ? made->construct() : 0;
                if (field_124[i])
                    field_124[i]->give_up();
                field_124[i] = made;
                made->make_from_entry(values()->field_d0);
                field_130 = FUN_00477df0();
                field_124[i]->set_seen_by(field_130);
                field_124[i]->FUN_005460e0();
                field_124[i]->FUN_00546130();
                field_124[i]->place_at(&point, &heading, 1);
            }
        }
    }
    if ((position.z & 0xe000) == 0x2000 && building_kind == BUILDING_TUNNEL_ENTRANCE)
        FUN_00410bf0(1);
    if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (FUN_00423470(&mined_tile)) {
            state = 1;
            state_ticks = values()->field_f8;
        } else {
            state = 2;
            switch_off();
            set_changed();
            can_run = 0;
        }
    }
    if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY && can_run) {
        if (own) {
            if (!find_power_source(1))
                goto on;
        } else {
            if (building_kind == BUILDING_POWER_PLANT
                || building_kind == BUILDING_SOLAR_POWER_PLANT
                || building_kind == BUILDING_ENERGY_TRANSMITTER
                || building_kind == BUILDING_ENERGY_BATTERY || values()->field_d4 != 0)
                switch_power(0);
            else
                switch_power(1);
        }
        field_118 = 0;
    }
on:
    if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) && carrier) {
        Building *carrier = this->carrier;
        part = player_part();
        if (part == carrier->player_part()
            && this->carrier->carried.count < this->carrier->values()->field_e0)
            this->carrier->FUN_0041ec10(this);
    }
    if (building_kind == BUILDING_SILO && state == 0xd)
        player_part()->FUN_004ce360(this, 0);
    if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE
        || building_kind == BUILDING_SUPPLY_CENTER || building_kind == BUILDING_TUNNEL_ENTRANCE
        || building_kind == BUILDING_TELEPORT || building_kind == BUILDING_TRANSPORT_CENTER)
        FUN_00433ad0(&field_1d8);
    FUN_0041b990(0);
    if (building_kind == BUILDING_TRANSPORT_CENTER && player_part()->player->transport)
        player_part()->player->transport->set_changed();
    if (!own) {
        field_100 = building_kind;
        building_kind = 0x22;
        FUN_004180b0();
        set_changed();
    }
}

void Building::FUN_0042e010(PlayerPart *player, int b)
{
    int i;
    if (building_kind == BUILDING_WALL) {
        ++references;
        FUN_0054a1c0(&position, 0, 0x7fff, 3);
        destroy_wall(player);
        give_up();
        return;
    }
    FUN_00421990();
    if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) && carrier)
        carrier->FUN_0041ee30(this);
    int count = carried.count;
    for (i = 0; i < count; i++)
        ((Building *)carried.elements[i])->FUN_00410030(player, b);
    if (makes_units()) {
        if (state == 1 && field_1bc != -1 && field_1c0 && field_1c4 > 0) {
            player_part()->FUN_004c91c0(field_1c4);
            field_1c4 = 0;
        }
        state = 0;
        production_queue.FUN_006c5cd0(0, -1, 1);
        set_frame(1, 0);
    }
    if (building_kind == BUILDING_LASER_WALL) {
        for (i = 0; i < 2; i++) {
            if (field_270[i]) {
                if (field_278[i])
                    FUN_0042c0d0(field_270[i], 0, 0);
                field_270[i]->unjoin(this);
                unjoin(field_270[i]);
            }
        }
    }
    if (building_kind == BUILDING_HEADQUARTERS && field_2ef != -1) {
        player_part()->FUN_004cfa80(field_2ef, 0);
        field_2ef = -1;
    }
    FUN_0041baa0(1);
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        int k = -1;
        while (List<ByDeleting>::next_live(field_2a4, k))
            ((SupplyVehicle *)field_2a4->elements[k])->FUN_0054dd60(this);
        empty(field_2a4);
        player_part()->FUN_004cec10(this, &waiting_orders);
        player_part()->FUN_004cec10(this, &field_2c0);
        waiting_orders.FUN_00438ab0(0, -1, 1);
        field_2c0.FUN_00438ab0(0, -1, 1);
    }
    if (building_kind == BUILDING_COPULA)
        player_part()->FUN_004cc440(this);
    FUN_00410030(player, b);
    ai_number = 0;
    int side = player_part()->player->race;
    int own = entry_side(entry_id);
    if (values()->kind == 0x1a && field_238
        && (field_238->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        MapObject *held = field_238;
        if (!(held->flags & 4))
            held->set_player_part(player_part());
    }
    if (side == own || values()->kind == 0x1a || building_kind == BUILDING_WALL) {
        if (building_kind == 0x22) {
            FUN_004180b0();
            building_kind = field_100;
            FUN_004180b0();
            set_changed();
        }
        if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
            || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON)
            && carrier) {
            PlayerPart *carrier = this->carrier->player_part();
            if (player_part() == carrier && is_to_be_on && !(flags & 8)
                && this->carrier->carried.count < this->carrier->values()->field_e0)
                this->carrier->FUN_0041ec10(this);
        }
        if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY) {
            if (building_kind == BUILDING_COPULA) {
                switch_power(1);
                field_118 = 0;
            } else if (is_to_be_on && building_kind != BUILDING_UNDER_COPULA
                && building_kind != BUILDING_WALL && find_power_source(1))
                field_118 = 0;
        }
        count = carried.count;
        for (i = 0; i < count; i++) {
            Building *building = (Building *)carried.elements[i];
            if (building->building_kind != BUILDING_GENERATOR
                && building->building_kind != BUILDING_SOLAR_BATTERY && building->is_to_be_on
                && building->find_power_source(1))
                ((Building *)carried.elements[i])->field_118 = 0;
        }
    } else {
        if (building_kind != 0x22) {
            field_100 = building_kind;
            building_kind = 0x22;
            FUN_004180b0();
            set_changed();
        }
        if (values()->kind == 0x1a || values()->kind == 1 || values()->kind == 2
            || values()->kind == 3 || values()->kind == 4 || values()->kind == 0x16
            || values()->kind == 0x17 || values()->field_d4 != 0)
            switch_power(0);
        else
            switch_power(1);
        field_118 = 0;
    }
    FUN_0041b990(1);
}


// --- ammunition for its weapons, and the units' ------------------------------

// Whether an object is a weapon that isn't full
static __forceinline int lacks(MapObject *object)
{
    return (object->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON
        && (((Weapon *)object)->weapon_flags & 1)
        && object->entry_values[0x88 / 4] - ((Weapon *)object)->ammunition;
}

// The best its player has of the ammunition the weapon takes, or -1
__forceinline int Building::ammunition(int id)
{
    PlayerResearch *research = player_part()->player->research;
    return research->FUN_0052bff0(id);
}

// Whether the building has any for an object: always, but for one of kind
// 0x14 its player knows no ammunition for
int Building::FUN_00431940(CountedObject *object)
{
    if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
        && ((Building *)object)->building_kind == BUILDING_SILO)
        return ammunition(((Building *)object)->field_224) != -1;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = ((Building *)object)->child(i);
        if (!weapon)
            continue;
        if (lacks(weapon) && ammunition(((Weapon *)weapon)->field_7c) != -1)
            return 1;
        weapon = weapon->child(0);
        if (weapon && lacks(weapon) && ammunition(((Weapon *)weapon)->field_7c) != -1)
            return 1;
    }
    return 1;
}

// 0x42fe60's for one that isn't full
__forceinline void Building::fill(Weapon *weapon)
{
    int id = ammunition(((Weapon *)weapon)->field_7c);
    if (id == -1)
        return;
    int count = weapon->entry_values[0x88 / 4] - weapon->ammunition;
    ParameterValue *values = ::entry_values(id);
    int cost = values[0x10 / 4].word * count;
    if (values[0x10 / 4].word > 0 && player_part()->money < cost) {
        unsigned money = player_part()->money;
        count = money / values[0x10 / 4].word;
        cost = values[0x10 / 4].word * count;
        if (!count) {
            CActive::FUN_00414ea0(weapon);
            return;
        }
    }
    if (count > 0) {
        player_part()->pay(cost, 12);
        weapon->FUN_0044ccf0(id, count);
    }
}

// A weapon filled up, or as far as the player's money goes; where it buys
// none the base's 0x414ea0 is told
void Building::FUN_0042fe60(Weapon *weapon)
{
    if (building_kind != BUILDING_SUPPLY_CENTER) {
        CActive::FUN_00414ea0(weapon);
        return;
    }
    fill(weapon);
}

// What a weapon lacks of its ammunition, paid for and put in it: all of it, or
// as much as the money buys
__forceinline void Building::refill(Weapon *weapon)
{
    if (!lacks(weapon))
        return;
    int id = ammunition(weapon->field_7c);
    if (id == -1)
        return;
    int count = weapon->entry_values[0x88 / 4] - weapon->ammunition;
    ParameterValue *values = ::entry_values(id);
    int cost = values[0x10 / 4].word * count;
    if (player_part()->money >= cost) {
        player_part()->pay(cost, 12);
        weapon->FUN_0044ccf0(id, count);
    } else if (values[0x10 / 4].word > 0) {
        unsigned money = player_part()->money;
        count = money / values[0x10 / 4].word;
        if (count > 0) {
            cost = values[0x10 / 4].word * count;
            if (player_part()->money >= cost) {
                player_part()->pay(cost, 12);
                weapon->FUN_0044ccf0(id, count);
            }
        }
    }
}

// The same for each it has
void Building::FUN_0042fbc0()
{
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        for (int i = 0; i < 4; i++) {
            MapObject *weapon = child(i);
            if (!weapon)
                continue;
            if (lacks(weapon))
                fill((Weapon *)weapon);
            weapon = weapon->child(0);
            if (weapon && lacks(weapon))
                fill((Weapon *)weapon);
        }
    } else if (FUN_00414fe0())
        player_part()->FUN_004ce360(this, 1);
}

// And a unit's, by a building that supplies it (0x4a7ef0)
void Building::FUN_00433760(CActive *unit)
{
    if ((unit->class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER) {
        MineLayer *flyer = (MineLayer *)unit;
        int count = flyer->entry_values[0xd0 / 4] - flyer->field_198;
        if (count) {
            int id = flyer->entry_values[0xcc / 4];
            ParameterValue *values = ::entry_values(id);
            int cost = values[0x10 / 4].word * count;
            if (player_part()->money >= cost) {
                player_part()->pay(cost, 12);
                flyer->FUN_00533de0(id, count);
            } else if (values[0x10 / 4].word > 0) {
                unsigned money = player_part()->money;
                count = money / values[0x10 / 4].word;
                if (count > 0) {
                    cost = values[0x10 / 4].word * count;
                    if (player_part()->money >= cost) {
                        player_part()->pay(cost, 12);
                        flyer->FUN_00533de0(id, count);
                    }
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = unit->child(i);
        if (weapon) {
            refill((Weapon *)weapon);
            weapon = weapon->child(0);
            if (weapon)
                refill((Weapon *)weapon);
        }
    }
}
