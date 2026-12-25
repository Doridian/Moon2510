// What the buildings (Building, src/building.h) do in a tick, by their
// kind: mines, those that make units, those that let vehicles through under
// ground, those that shoot rockets, and one being put up. The functions are
// in the building's +0xf4, which 0x4180b0 sets.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "params.h"
#include "effects.h"
#include "objects.h"
#include "production.h"
#include "levels.h"
#include "editor.h"
#include "shot.h"
#include "transport.h"
#include "mapfind.h"
#include "state.h"
#include "buildingkind.h"
#include "objectkind.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_0072c740 = 0;

extern "C" void *__stdcall FUN_0045fcf0(unsigned size);
extern "C" CountedObject *__stdcall make_from_record(const ProductionRecord *record,
                                                     PlayerPart *part);

// --- by its kind -------------------------------------------------------------

void Building::FUN_004180b0()
{
    if (building_kind == BUILDING_DEFENCE)
        tick_function = &Building::FUN_00546c50_s0;
    else if (building_kind == BUILDING_POWER_PLANT)
        tick_function = &Building::FUN_00546c50_s0;
    else if (building_kind == BUILDING_SOLAR_POWER_PLANT)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_ENERGY_TRANSMITTER)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_ENERGY_BATTERY)
        tick_function = &Building::FUN_004255d0;
    else if (building_kind == BUILDING_BASE || building_kind == BUILDING_FACTORY_LC)
        tick_function = &Building::FUN_00425da0;
    else if (building_kind == BUILDING_FACTORY)
        tick_function = &Building::FUN_00425da0;
    else if (building_kind == BUILDING_WATER_BASE)
        tick_function = &Building::FUN_00425da0;
    else if (building_kind == BUILDING_SUPPLY_CENTER)
        tick_function = &Building::FUN_00425db0;
    else if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        tick_function = &Building::FUN_004260a0;
        if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC)
            tick_function = &Building::FUN_004262c0;
        else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building_kind == BUILDING_MINE_TRANSPORT_LC)
            tick_function = &Building::FUN_004268c0;
    } else if (building_kind == BUILDING_REFINERY)
        tick_function = &Building::FUN_00426580;
    else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE)
        tick_function = &Building::FUN_00426750;
    else if (building_kind == BUILDING_RESEARCH_CENTER)
        tick_function = &Building::FUN_00546c50_s0;
    else if (building_kind == BUILDING_HEADQUARTERS)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_BALLISTIC_CONTROL)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_PLASMA_CONTROL)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_TELEPORT)
        tick_function = &Building::FUN_004274d0;
    else if (building_kind == BUILDING_SDI_DEFENCE)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_SHADOW_TOWER)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_RADAR)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_SILO)
        tick_function = &Building::FUN_00426ac0;
    else if (building_kind == BUILDING_PLASMA_CANNON)
        tick_function = &Building::FUN_00426f50;
    else if (building_kind == BUILDING_GENERATOR)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_SOLAR_BATTERY)
        tick_function = &Building::FUN_004272a0;
    else if (building_kind == BUILDING_WEATHER_CONTROL)
        tick_function = &Building::FUN_004273f0;
    else if (building_kind == BUILDING_TUNNEL_ENTRANCE)
        tick_function = &Building::FUN_004274d0;
    else if (building_kind == BUILDING_COPULA)
        tick_function = &Building::FUN_00427d80;
    else if (building_kind == BUILDING_LASER_WALL)
        tick_function = &Building::FUN_004280d0;
    else if (building_kind == BUILDING_SPACE_STATION)
        tick_function = &Building::FUN_00428190;
    else if (building_kind == BUILDING_TRANSPORT_CENTER)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_RECYCLE_CENTER)
        tick_function = &Building::LS_00428830;
    else if (building_kind == 0x22)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_UNDER_COPULA)
        tick_function = &Building::LS_00557310;
    else if (building_kind == BUILDING_WALL)
        tick_function = &Building::FUN_00428430;
    else
        tick_function = &Building::FUN_00546c50_s0;
}

void Building::FUN_00417d00()
{
    state = 0;
    if (building_kind == BUILDING_DEFENCE) {
    } else if (building_kind == BUILDING_POWER_PLANT) {
        supply_given = values()->field_e4;
    } else if (building_kind == BUILDING_SOLAR_POWER_PLANT) {
        field_170 = PlayerPart::FUN_004c95d0(g_world_tick >> 6 & 0xff);
        supply_given = (unsigned)(field_170 * values()->field_e4) / 100;
    } else if (building_kind == BUILDING_ENERGY_TRANSMITTER) {
    } else if (building_kind == BUILDING_ENERGY_BATTERY) {
        state = 0;
        field_190 = values()->field_f0 << 14;
        field_19c = (unsigned)(field_190 * 25) / 100;
        field_198 = 10;
        state_ticks = 0;
        set_frame(2, (mesh->frames(2) - 1) * 25 / 100);
    } else if (building_kind == BUILDING_BASE) {
    } else if (building_kind == BUILDING_FACTORY_LC) {
    } else if (building_kind == BUILDING_FACTORY) {
    } else if (building_kind == BUILDING_WATER_BASE) {
    } else if (building_kind == BUILDING_SUPPLY_CENTER) {
        state_ticks = 0x28;
    } else if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC) {
            field_208 = 0;
            field_20c = 0;
            field_210 = 0;
            field_214 = 0;
        } else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building_kind == BUILDING_MINE_TRANSPORT_LC) {
            money_to_go = 0;
            money = 0;
            field_214 = 0;
        }
        field_1f4 = 1;
        field_1f8 = 0;
        state = 0;
    } else if (building_kind == BUILDING_REFINERY) {
        field_208 = 0;
        field_20c = 0;
        field_210 = 0;
        field_1f4 = 0;
        field_1f8 = 0;
        field_214 = 0;
        state = 0;
    } else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE) {
        field_1f4 = 0;
        field_1f8 = 0;
        money_to_go = 0;
        money = 0;
        field_214 = 0;
        state = 0;
    } else if (building_kind == BUILDING_RESEARCH_CENTER) {
    } else if (building_kind == BUILDING_HEADQUARTERS) {
        field_2ef = -1;
    } else if (building_kind == BUILDING_BALLISTIC_CONTROL) {
    } else if (building_kind == BUILDING_PLASMA_CONTROL) {
    } else if (building_kind == BUILDING_TELEPORT) {
        field_298 = 0;
        state = 0;
    } else if (building_kind == BUILDING_SDI_DEFENCE) {
        state = 10;
    } else if (building_kind == BUILDING_SHADOW_TOWER) {
    } else if (building_kind == BUILDING_RADAR) {
    } else if (building_kind == BUILDING_SILO) {
        field_224 = values()->field_118;
        state = 0xd;
    } else if (building_kind == BUILDING_PLASMA_CANNON) {
        field_224 = values()->field_118;
        state = 0xc;
        state_ticks = values()->field_128;
    } else if (building_kind == BUILDING_GENERATOR) {
        supply_given = values()->field_e4;
    } else if (building_kind == BUILDING_SOLAR_BATTERY) {
        field_170 = PlayerPart::FUN_004c95d0(g_world_tick >> 6 & 0xff);
        supply_given = (unsigned)(field_170 * values()->field_e4) / 100;
        state = 0x22;
    } else if (building_kind == BUILDING_WEATHER_CONTROL) {
        state = 0x25;
        state_ticks = 0;
    } else if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        field_298 = 0;
        state = 0;
    } else if (building_kind == BUILDING_COPULA) {
    } else if (building_kind == BUILDING_LASER_WALL) {
        field_280 = 0;
        state = 0;
    } else if (building_kind == BUILDING_SPACE_STATION) {
        money_to_go = 0;
        money = 0;
        field_28c = 0;
        field_290 = ((int *)g_parameters.values(values()->field_110))[0x24];
    } else if (building_kind == BUILDING_TRANSPORT_CENTER) {
    } else if (building_kind == BUILDING_RECYCLE_CENTER) {
        state_ticks = 0;
        state = 0;
    }
}

// The weapons its entry names, or what its player's research has made of
// them, put in their places
__forceinline void Building::mount(Held<CActive> &weapon, int entry, int place)
{
    if (entry == -1)
        return;
    PlayerResearch *research = player_part()->player->research;
    int better = research->FUN_0052c0d0(entry);
    if (better != -1)
        entry = better;
    MapObject *made = make_map_object(entry, 0, 0);
    let_go(weapon.object);
    weapon.object = (CActive *)made;
    FUN_00667c90(made, place, 0);
    made->FUN_00547ac0(-1);
}

void Building::FUN_00417ad0(int a)
{
    Held<CActive> weapon(0, 0);
    CActive::FUN_0040c260(a);
    mount(weapon, ((int *)values())[0x23], 0);
    mount(weapon, ((int *)values())[0x25], 1);
    mount(weapon, ((int *)values())[0x27], 2);
    mount(weapon, ((int *)values())[0x29], 3);
    if (LS_00415740())
        LS_004353d0(player_part()->player->field_4c == 2);
}

// --- the way in or out of one under ground -----------------------------------

void Building::FUN_0041a220()
{
    if (building_kind == BUILDING_COPULA && (state == 0x16 || state == 0x17))
        return;
    CActive::FUN_00547570();
    if (values()->kind == 0x10 || values()->kind == 0x19 || values()->kind == 0x1e) {
        Position from(0, 0, 0);
        Position to(0, 0, 0);
        int direction;
        int other;
        FUN_00410c40(&from, &direction);
        FUN_005e4480_s331(&to, &other);
        int side;
        if (direction > 0xe0 || direction <= 0x20)
            side = 0;
        else if (direction <= 0x60)
            side = 1;
        else if (direction <= 0xa0)
            side = 2;
        else
            side = 3;
        int count = 0;
        int x = from.tile_x();
        int y = from.tile_y();
        do {
            count++;
            int column = side == 1 || side == 6 ? x + 1 : x;
            if (side == 7)
                column--;
            int row = side == 7 || side == 2 || side == 6 ? y + 1 : y;
            g_tiles[row][column] |= 1 << ((side / 4 + (from.z >> 13) * 2 + 2) * 2 + side % 2);
            switch (side) {
            case 0:
                y--;
                break;
            case 1:
                x++;
                break;
            case 2:
                y++;
                break;
            case 3:
                x--;
                break;
            default:
                count = 4;
                break;
            }
        } while ((x != to.tile_x() || y != to.tile_y()) && count < 4);
    } else if (building_kind == BUILDING_LASER_WALL) {
        FUN_0042cba0();
    }
}

// --- mines, and what is made of what they mine -------------------------------

// A load taken off its tile and out of the level's
static __forceinline void take_load(const Position *tile)
{
    unsigned x = tile->x;
    unsigned y = tile->y;
    unsigned amount = DAT_0074119c;
    if (g_resources[y][x] < DAT_0074119c)
        amount = g_resources[y][x];
    g_resources[y][x] -= amount;
    tell_map(4, x, y, 0);
    g_current_level->header.field_18 -= amount;
    tell_map(4, x, y, 0);
}

// The next of a load's money
__forceinline void Building::start_money()
{
    field_210 = values()->field_104;
    field_1ec = 0;
    field_1e8 = (unsigned)DAT_007411a0 / (unsigned)values()->field_104;
}

// The money for its loads, a part in each tick; whether the last is paid
__forceinline int Building::sell()
{
    if (field_208) {
        if (field_210-- > 0) {
            player_part()->FUN_004c9090(field_1e8, 1);
            field_1ec += field_1e8;
        } else {
            if (field_1ec < DAT_007411a0) {
                player_part()->FUN_004c9090(DAT_007411a0 - field_1ec, 1);
                field_1ec = DAT_007411a0;
            }
            if (--field_20c == 0) {
                field_208 = 0;
                return 1;
            }
            start_money();
        }
    }
    return 0;
}

__forceinline void Building::add_load()
{
    field_20c++;
    if (!field_208) {
        field_208 = 1;
        start_money();
    }
}

// A load's money kept, and sent once there's enough
__forceinline void Building::keep()
{
    if (!money_to_go)
        set_changed();
    money_to_go += DAT_007411a0;
    int amount = DAT_007411a0;
    player_part()->statistics.money_by_reason[0] += amount;
}

__forceinline void Building::send_kept()
{
    if (money_to_go + money >= values()->field_108 && player_part()->field_124)
        player_part()->FUN_004ce220(this);
}

int Building::FUN_004260a0()
{
    switch (state) {
    case 1:
        if (--state_ticks <= 0) {
            if (g_resources[mined_tile.y][mined_tile.x] == 0) {
                if (FUN_00423470(&mined_tile)) {
                    state = 1;
                    state_ticks = values()->field_f8;
                } else {
                    state = 2;
                    FUN_004107d0(0x16, &position, 0);
                    switch_off();
                    set_changed();
                }
            } else {
                take_load(&mined_tile);
                if (!(values()->field_f4 & 0x11)) {
                    state = 0;
                    return 0;
                }
                state_ticks = mesh->frames(1);
                set_frame(1, 0);
                state = 3;
                MapObject *load = make_map_object(values()->field_100, 0, 1);
                load->heading = mesh->slot(9).field_6;
                FUN_00630160_s34(load, 0);
                load->give_up();
            }
        }
        break;
    case 3: {
        int frame = animation_frames[1] + 1;
        if (frame >= state_ticks)
            state = 0;
        else
            set_frame(1, frame);
        break;
    }
    }
    return 0;
}

int Building::FUN_004262c0()
{
    if (sell() && state == 2) {
        switch_off();
        set_changed();
    }
    if (state == 1 && --state_ticks <= 0) {
        if (g_resources[mined_tile.y][mined_tile.x] == 0) {
            if (FUN_00423470(&mined_tile)) {
                state_ticks = values()->field_f8;
            } else {
                state = 2;
                FUN_004107d0(0x16, &position, 0);
                switch_off();
                set_changed();
            }
        } else {
            take_load(&mined_tile);
            if (g_resources[mined_tile.y][mined_tile.x] == 0
                && !FUN_00423470(&mined_tile)) {
                state = 2;
                FUN_004107d0(0x16, &position, 0);
            } else {
                state_ticks = values()->field_f8;
            }
            add_load();
        }
    }
    return 0;
}

// The door goes up, or down, a frame; it's idle at the end
__forceinline void Building::move_door()
{
    int frame = animation_frames[1];
    if (field_214 == 1) {
        if (frame >= mesh->frames(1) - 1) {
            state = 0;
            return;
        }
        frame++;
    } else {
        if (frame == 0) {
            state = 0;
            return;
        }
        frame--;
    }
    set_frame(1, frame);
}

int Building::FUN_00426580()
{
    sell();
    switch (state) {
    case 3: {
        int frame = animation_frames[1] + 1;
        if (frame < state_ticks) {
            set_frame(1, frame);
        } else {
            add_load();
            state = 0;
            FUN_005463a0_s35(0);
        }
        break;
    }
    case 4:
        move_door();
        break;
    }
    return 0;
}

int Building::FUN_00426750()
{
    switch (state) {
    case 3: {
        int frame = animation_frames[1] + 1;
        if (!player_part()->field_124)
            return 0;
        if (frame < state_ticks) {
            set_frame(1, frame);
        } else {
            keep();
            state = 0;
            FUN_005463a0_s35(0);
            send_kept();
        }
        break;
    }
    case 4:
        move_door();
        break;
    }
    return 0;
}

int Building::FUN_004268c0()
{
    if (state == 1 && --state_ticks <= 0) {
        if (g_resources[mined_tile.y][mined_tile.x] == 0) {
            if (FUN_00423470(&mined_tile)) {
                state_ticks = values()->field_f8;
            } else {
                state = 2;
                FUN_004107d0(0x16, &position, 0);
            }
        } else {
            take_load(&mined_tile);
            if (g_resources[mined_tile.y][mined_tile.x] == 0
                && !FUN_00423470(&mined_tile)) {
                state = 2;
                FUN_004107d0(0x16, &position, 0);
            } else {
                state_ticks = values()->field_f8;
            }
            keep();
            send_kept();
        }
    }
    return 0;
}

// --- units made --------------------------------------------------------------

// What something costs, to go in pieces every 20 ticks of its time
__forceinline void Building::set_money(int money)
{
    field_1e0 = 0;
    field_1f0 = money;
    field_1ec = 0;
    if (state_ticks > 20)
        field_1e8 = money / (state_ticks / 20) + 1;
    else
        field_1e8 = money;
}

// A piece of it paid: whether its player had it all
__forceinline int Building::pay(int amount, int reason)
{
    if (player_part()->money < amount) {
        int money = player_part()->money;
        player_part()->pay(money, reason);
        field_1e4 = 1;
        field_1ec += money;
        FUN_00410800();
        return 0;
    }
    field_1e4 = 0;
    player_part()->pay(amount, reason);
    field_1ec += amount;
    return 1;
}

// The next record begun
__forceinline void Building::make_next(int index)
{
    state = 1;
    int id = production_queue.elements[index];
    field_1bc = id;
    ProductionRecord *record = FUN_0042ec60(id);
    if (!record) {
        state = 0;
        return;
    }
    field_1c0 = record->field_c & 0x10;
    field_1c4 = 0;
    state_ticks = record->field_10;
    field_1a4 = record->field_10;
    set_money(record->field_14);
    FUN_004107b0(9, 1);
}

int Building::FUN_00425750()
{
    switch (state) {
    case 1:
        if (player_part()->player->field_298)
            break;
        if (field_1c0 && !field_1c4) {
            field_1c4 = player_part()->FUN_004c9170(field_1f0);
            if (!field_1c4)
                return 1;
        }
        if (field_1e0-- <= 0) {
            field_1e0 = 20;
            if (field_1ec < field_1f0) {
                int amount = field_1e8;
                if (field_1ec + amount > field_1f0)
                    amount = field_1f0 - field_1ec;
                if (!pay(amount, 6))
                    return 1;
                if (state_ticks < field_1e0 - 1 && !pay(field_1f0 - field_1ec, 6))
                    return 1;
            } else {
                field_1e4 = 0;
            }
        } else if (field_1e4) {
            return 1;
        }
        if (--state_ticks <= 0) {
            if (field_1ec < field_1f0) {
                state_ticks = 0;
                return 1;
            }
            Position from(0, 0, 0);
            Position to(0, 0, 0);
            BYTE directions[3] = { 0, 0, 0 };
            ProductionRecord *record = FUN_0042ec60(field_1bc);
            if (!record) {
                state = 0;
                return 1;
            }
            field_1c4 = 0;
            CountedObject *made = make_from_record(record, player_part());
            let_go(leaving_vehicle);
            leaving_vehicle = (CActive *)made;
            leaving_vehicle->set_seen_by(FUN_00477df0());
            int direction;
            int other;
            FUN_00410c40(&from, &direction);
            FUN_005e4480_s331(&to, &other);
            directions[0] = direction;
            leaving_vehicle->FUN_004c62b0_s327(&from, directions, 1);
            if (field_1cc == 1)
                field_1c8++;
            else
                production_queue.remove_at(field_1c8);
            if (mesh->frames(1) > 1) {
                state = 5;
                state_ticks = mesh->frames(1);
                set_frame(1, 0);
                set_timed_flags(2);
            } else {
                state = 6;
            }
        }
        break;
    case 5: {
        int frame = animation_frames[1] + 1;
        if (frame >= state_ticks)
            state = 6;
        else
            set_frame(1, frame);
        break;
    }
    case 6: {
        Position to(0, 0, 0);
        int other;
        FUN_005e4480_s331(&to, &other);
        state = 7;
        leaving_vehicle->FUN_005e4480_s328(this, &to);
        FUN_004107d0(10, &position, 0);
        break;
    }
    case 8: {
        int frame = animation_frames[1] - 1;
        if (frame <= 0)
            state = 9;
        else
            set_frame(1, frame);
        break;
    }
    case 9:
        if (field_1c8 < production_queue.count) {
            make_next(field_1c8);
        } else if (field_1cc == 1 && production_queue.count > 0) {
            field_1c8 = 0;
            make_next(0);
        } else {
            state = 0;
            field_1c8 = -1;
            field_1bc = -1;
            field_1c0 = 0;
            field_1c4 = 0;
            if (production_queue.count > 0)
                production_queue.count = 0;
        }
        break;
    }
    return 1;
}

int Building::FUN_00425da0()
{
    return FUN_00425750();
}

// --- effects as it shoots or lets something out ------------------------------

static __forceinline GroundMark *new_effect()
{
    GroundMark *made = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
    return made ? made->construct() : 0;
}

static __forceinline GroundMark *make_effect(int entry)
{
    GroundMark *made = new_effect();
    made->make_from_entry(entry);
    return made;
}

// A point of its mesh's slots, on the map
__forceinline void Building::point_at(int slot, Position *position)
{
    Position point(0, 0, 0);
    mesh->point_of_slot(slot, heading, &point);
    position->x = this->position.x + point.x;
    position->y = this->position.y + point.y;
    position->z = this->position.z + point.z;
}

// A shot of its kind, to go to its point
__forceinline Shot *Building::make_rocket()
{
    Shot *made = (Shot *)FUN_0045fcf0(sizeof(Shot));
    return made ? made->construct() : 0;
}

__forceinline void Building::aim(Shot *shot)
{
    int harm = shot->values()->field_84;
    int distance = FUN_00410b80(5) + values()->field_11c;
    shot->FUN_0049bea0(FUN_00410b80(2) * harm / 100, distance, this, -1, 0);
}

int Building::FUN_00426ac0()
{
    switch (state) {
    case 10:
        if (field_22c) {
            set_frame(1, 0);
            state = 0x10;
            Shot *made = make_rocket();
            let_go(field_228);
            field_228 = made;
            made->make_from_entry(field_224);
            WORD seen = FUN_0042f4c0(field_230);
            shot()->set_seen_by(seen);
            aim(shot());
            Position position(0, 0, 0);
            BYTE directions[3] = { 0, 0x40, 0 };
            point_at(4, &position);
            shot()->place_at(&position, directions, 1);
            shot()->FUN_0049ca20(&field_230);
            shot()->FUN_0049cfc0();
        }
        break;
    case 0x10: {
        unsigned frame = animation_frames[1] + 1;
        set_frame(1, frame);
        if ((int)frame >= mesh->frames(1) / 2) {
            shot()->FUN_0049cfd0();
            clear(field_228, DAT_0072c740);
            set_timed_flags(1);
            if (values()->field_124 != -1) {
                GroundMark *effect = new_effect();
                effect->make_from_entry(values()->field_124);
                effect->set_seen_by(FUN_00477df0());
                Position position(0, 0, 0);
                BYTE directions[3] = { 0, 0x40, 0 };
                point_at(4, &position);
                effect->place_at(&position, directions, 1);
                effect->FUN_0045ebd0();
                effect->give_up();
            }
            field_22c = 0;
            state = 0x11;
            state_ticks = 0x28;
        }
        break;
    }
    case 0x11:
        if (--state_ticks <= 0)
            state = 0x12;
        break;
    case 0x12:
        if (animation_frames[1] >= mesh->frames(1) - 1) {
            animation_frames[1] = 0;
            state = 0xd;
            player_part()->FUN_004ce360(this, 0);
        } else {
            set_frame(1, animation_frames[1] + 1);
        }
        break;
    case 0x2a:
        if (--state_ticks <= 0)
            state = 10;
        break;
    }
    return 1;
}

int Building::FUN_00426f50()
{
    switch (state) {
    case 10:
        if (field_22c) {
            animation_frames[2] = 0;
            state = 0x10;
        }
        break;
    case 0xc:
        if (--state_ticks <= 0)
            state = 10;
        break;
    case 0x10: {
        Shot *made = make_rocket();
        made->make_from_entry(field_224);
        WORD seen = FUN_0042f4c0(field_230);
        made->set_seen_by(seen);
        aim(made);
        Position position(0, 0, 0);
        BYTE directions[3] = { 0, 0x40, 0 };
        point_at(4, &position);
        made->place_at(&position, directions, 1);
        made->FUN_0049ca20(&field_230);
        set_timed_flags(1);
        if (values()->field_124 != -1) {
            GroundMark *effect = new_effect();
            effect->make_from_entry(values()->field_124);
            effect->set_seen_by(FUN_00477df0());
            effect->place_at(&position, directions, 1);
            effect->FUN_0045ebd0();
            effect->give_up();
        }
        field_22c = 0;
        state = 0x12;
        animation_frames[2] = 0;
        made->give_up();
        break;
    }
    case 0x12:
        if (animation_frames[2] >= mesh->frames(2) - 1) {
            animation_frames[2] = 0;
            state = 0xc;
            state_ticks = values()->field_128;
        } else {
            set_frame(2, animation_frames[2] + 1);
        }
        break;
    }
    return 1;
}

// An animation's frame of another, unless it's past the last
static __forceinline void show_frame(MapObject *object, int animation, int frame)
{
    if (frame < object->mesh->frames(animation))
        object->animation_frames[animation] = frame;
}

int Building::FUN_004272a0()
{
    switch (state) {
    case 0x1e: {
        if (!child(0))
            break;
        Class_0072f50c *panel = (Class_0072f50c *)child(0);
        BYTE from[3] = { 0, 0, 0 };
        BYTE to[3] = { 0, 0, 0 };
        from[0] = panel->heading;
        from[1] = panel->field_2b;
        from[2] = panel->field_2c;
        to[0] = field_1f4;
        if (panel->FUN_0045e810((Angles *)from, (Angles *)to))
            state = 0x20;
        return 0;
    }
    case 0x20: {
        if (!child(0))
            break;
        MapObject *panel = child(0);
        if (panel->animation_frames[2] < panel->mesh->frames(2) - 1)
            show_frame(panel, 2, panel->animation_frames[2] + 1);
        else
            state = 0x1f;
        return 0;
    }
    case 0x21: {
        if (!child(0))
            break;
        MapObject *panel = child(0);
        if (panel->animation_frames[2] <= 0)
            break;
        show_frame(panel, 2, panel->animation_frames[2] - 1);
        return 0;
    }
    default:
        return 0;
    }
    state = 0x22;
    return 0;
}

// --- vehicles let through ----------------------------------------------------

int Building::FUN_004274d0()
{
    return FUN_004274e0();
}

// An effect at its door as a vehicle goes through, unless it has a door that
// moves. An entry's that isn't there: the one it's a variant of
__forceinline void Building::flash_door(int index)
{
    int entry = (values()->field_124 & 0xffff0000) + index;
    if (!g_parameters.values(entry))
        entry = values()->field_124;
    GroundMark *effect = make_effect(entry);
    effect->set_seen_by(leaving_vehicle->FUN_00477df0() | FUN_00477df0());
    Position position(0, 0, 0);
    BYTE directions[3] = { 0, 0, 0 };
    int direction;
    FUN_00410c40(&position, &direction);
    directions[0] = direction;
    effect->place_at(&position, directions, 1);
    effect->FUN_0045ebd0();
    effect->give_up();
}

int Building::FUN_004274e0()
{
    switch (state) {
    case 5: {
        if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
            if (position.layer() == 0) {
                if (mesh->frames(2) > 1 && animation_frames[2] > 0) {
                    set_frame(2, animation_frames[2] - 1);
                    return 0;
                }
            } else if (field_294 && field_294->mesh->frames(2) > 1
                       && field_294->animation_frames[2] < field_294->mesh->frames(2) - 1) {
                field_294->set_frame(2, field_294->animation_frames[2] + 1);
                return 0;
            }
        }
        int frame = animation_frames[1];
        if (frame == 0)
            set_timed_flags(2);
        if (frame < mesh->frames(1) - 1)
            set_frame(1, frame + 1);
        else if (leaving_vehicle)
            state = 6;
        break;
    }
    case 6:
        if (leaving_vehicle) {
            Position to(0, 0, 0);
            int other;
            FUN_005e4480_s331(&to, &other);
            state = 7;
            leaving_vehicle->FUN_005e4480_s328(this, &to);
        } else {
            state = 0;
        }
        break;
    case 8: {
        int frame = animation_frames[1];
        if (frame == mesh->frames(1) - 1)
            set_timed_flags(4);
        if (frame == 0)
            state = leaving_vehicle ? 0x1d : 0;
        else
            set_frame(1, frame - 1);
        break;
    }
    case 0x1b: {
        if (!leaving_vehicle) {
            state = 0;
            break;
        }
        Position from(0, 0, 0);
        BYTE directions[3] = { 0, 0, 0 };
        int direction;
        FUN_00410c40(&from, &direction);
        directions[0] = direction;
        leaving_vehicle->FUN_004c62b0_s327(&from, directions, 0);
        leaving_vehicle->set_seen_by(leaving_vehicle->FUN_00477df0() | FUN_00477df0());
        leaving_vehicle->FUN_00414ec0();
        if (mesh->frames(1) > 1) {
            animation_frames[1] = 0;
            state = 5;
        } else {
            if (values()->field_124 != -1)
                flash_door(1);
            state = 6;
        }
        break;
    }
    case 0x1d:
        if (field_294 && field_294->flags & 2) {
            if (!leaving_vehicle) {
                state = 0;
                break;
            }
            if (!field_294->is_on)
                break;
            if (mesh->frames(1) <= 1 && values()->field_124 != -1)
                flash_door(0);
            leaving_vehicle->FUN_00476a20(1);
            int sent = field_1d4;
            Building *other = field_294;
            hold(other->leaving_vehicle, leaving_vehicle);
            other->field_1d4 = sent;
            other->state = 0x1b;
            clear(leaving_vehicle, DAT_0072c740);
            field_1d4 = 0;
            field_298 = 0;
            state = 0;
            FUN_00430770();
        } else {
            field_298 = 0;
            clear(field_294, DAT_0072c740);
            state = 6;
        }
        break;
    }
    return 0;
}

// --- one being put up or taken down ------------------------------------------

// What it's worth now, by its hit points
static __forceinline unsigned by_hit_points(CActive *const &held, unsigned money)
{
    if (held->max_hp() > 0) {
        CActive *unit = held;
        money = unit->GetHP() * money / unit->max_hp();
    }
    return money / 100;
}

static __forceinline unsigned worth_now(CActive *const &held, const DWORD *cost)
{
    unsigned money = held->LS_00415d20() * *cost;
    return by_hit_points(held, money);
}

// A vehicle's, whose cost is added up from its parts after the share is asked
static __forceinline unsigned worth_now(CActive *const &held)
{
    CActive *vehicle = held;
    unsigned share = vehicle->LS_00415d20();
    return by_hit_points(held, share * FUN_004cba20(vehicle));
}

__forceinline void Building::take_off_map()
{
    if (field_238 && field_238->flags & 4) {
        field_238->FUN_004a7da0_s61();
        field_238->FUN_00476a20(0);
    }
}

__forceinline void Building::turn_work()
{
    if (++animation_frames[3] >= mesh->frames(3))
        animation_frames[3] = 0;
}

void Building::FUN_0042ad00(CountedObject *object, const Position *position,
                            int direction, int d, int second)
{
    Building *building = (Building *)object;
    hold(field_238, (MapObject *)object);
    state_ticks = field_25c = building->values()->build_ticks;
    field_23c.copy(*position);
    field_244 = direction;
    field_248 = d;
    if (values()->field_134.bits_0) {
        state = 0x13;
        animation_frames[2] = 0;
        if (values()->field_134.bits_0 & 2)
            set_frame(1, 0);
        set_timed_flags(2);
    } else {
        set_flags(0x20);
        state = 0x14;
    }
    set_money(building->values()->cost);
    if (!second && IS_A(building, OBJECT_BUILDING)
        && building->building_kind == BUILDING_TUNNEL_ENTRANCE) {
        // the other end of a way under ground, on the other layer
        field_29c = 1;
        building->field_29c = 1;
        Position place(position->x, position->y, position->z == 0);
        int entry = building->entry_id & 0xffff0000;
        if (place.z)
            entry++;
        Building *other = (Building *)make_map_object(entry, player_part(), 1);
        let_go(building->field_294);
        building->field_294 = other;
        hold(other->field_294, building);
        other = (Building *)make_map_object(building->field_294->values()->field_ac,
                                            player_part(), 1);
        let_go(field_294);
        field_294 = other;
        hold(other->field_294, this);
        field_294->FUN_0054b720_s322(building->field_294, &place, direction, d, 1);
    }
}

// The ground under it a step nearer its height
static __forceinline int ground(int layer, int x, int y)
{
    return layer == 0 ? g_ground_height[y][x] : 0x800;
}

static __forceinline void set_ground(int layer, int x, int y, int height)
{
    g_ground_height[y][x] = height;
    tell_map(2, x, y, 0);
    if (!(g_tiles[y][x] >> (layer * 3 + 12) & 7)
        && (layer || (g_tiles[y][x] & 15) != 5))
        DAT_0095c8b8[layer][y][x] = height;
}

static __forceinline int ground_kind(DWORD cell, int layer)
{
    return layer == 0 ? cell & 15 : cell >> (layer + 18) & 1 ? 0 : 15;
}

__forceinline void Building::level_ground()
{
    player_part()->get_level();
    int layer = position.layer();
    for (int y = field_24c.top; y <= field_24c.bottom; y++)
        for (int x = field_24c.left; x <= field_24c.right; x++) {
            if (field_238 && IS_A(field_238, OBJECT_BUILDING)
                && ((Building *)field_238)->building_kind == BUILDING_WATER_BASE
                && DAT_0073a894 & 1 << ground_kind(g_tiles[y][x], layer))
                continue;
            int now = ground(layer, x, y);
            int height = field_260;
            if (now != height) {
                if (size_of(now - height) >= (int)field_264)
                    height = height < now ? now - (int)field_264 : now + (int)field_264;
                set_ground(layer, x, y, height);
            }
        }
}

int Building::FUN_0042b470()
{
    if (state_ticks <= 0)
        return 1;
    if (field_1e0-- <= 0) {
        int reason;
        Building *building = (Building *)field_238;
        if (!IS_A(building, OBJECT_BUILDING))
            reason = 7;
        else if (building->building_kind == BUILDING_GENERATOR
            || building->building_kind == BUILDING_SOLAR_BATTERY
            || building->building_kind == BUILDING_SILO
            || building->building_kind == BUILDING_PLASMA_CANNON)
            reason = 9;
        else
            reason = building->building_kind == BUILDING_LASER_WALL ? 7 : 5;
        field_1e0 = 20;
        if (field_1ec < field_1f0) {
            int amount = field_1e8;
            if (field_1ec + amount > field_1f0)
                amount = field_1f0 - field_1ec;
            if (!pay(amount, reason))
                return 0;
            if (state_ticks < field_1e0 - 1 && !pay(field_1f0 - field_1ec, reason))
                return 0;
        } else {
            field_1e4 = 0;
        }
    } else if (field_1e4) {
        return 0;
    }
    if (field_248)
        level_ground();
    state_ticks--;
    if (values()->field_134.bits_0 & 2) {
        int frame = 0;
        if (field_25c > 0)
            frame = (mesh->frames(2) - 1) * (field_25c - state_ticks) / field_25c;
        set_frame(2, frame);
    }
    if (state_ticks > 0)
        return 0;
    if (field_1ec < field_1f0) {
        state_ticks = 0;
        return 0;
    }
    if (values()->field_134.bits_0) {
        state = 0x16;
        FUN_00547380(0, -1, -1, -1, -1);
        if (IS_A(field_238, OBJECT_BUILDING)) {
            Building *building = (Building *)field_238;
            building->building_kind = 0x23;
            building->FUN_004180b0();
            building->set_changed();
            ((Building *)field_238)->field_260 = position.z;
        }
        ((Building *)field_238)->set_seen_by(FUN_00477df0());
        if (values()->field_134.bits_0 & 2 && hit_points < field_3e && field_3e)
            ((Building *)field_238)
                ->FUN_0054b6b0(field_238->max_hp() * hit_points / field_3e);
        field_238->FUN_0049bd80(field_23c.x, field_23c.y, position.layer(), field_244,
                                1);
        if (values()->field_134.bits_0 & 2)
            ((Building *)field_238)->field_60 = field_60;
        state = 0x17;
        set_frame(2, values()->field_138);
        set_frame(3, 0);
        clear_flags(0x20);
        set_timed_flags(4);
        return 1;
    }
    references++;
    {
        Held<Building> built((Building *)field_238);
        FUN_00476a20(0);
        built.object->set_seen_by(FUN_00477df0());
        if (IS_A(built.object, OBJECT_BUILDING))
            built.object->field_260 = position.z;
        built.object->FUN_0049bd80(field_23c.x, field_23c.y, position.layer(),
                                   field_244, 1);
        clear(field_238, DAT_0072c740);
    }
    give_up();
    return 1;
}

int Building::FUN_00427d80()
{
    switch (state) {
    case 0x13:
        if (values()->field_134.bits_0 & 1) {
            int frame = animation_frames[2] + 1;
            if (frame == 6)
                FUN_0042b000();
            if (frame == values()->field_138 - 5)
                FUN_0042b080();
            if (frame >= values()->field_138) {
                if (field_25c == -1) {
                    state_ticks = 0x28;
                    state = 0x15;
                } else {
                    state = 0x14;
                }
                set_flags(0x20);
            }
            set_frame(2, frame);
        } else {
            int frame = animation_frames[1] + 1;
            if (frame == 1 && field_25c != -1)
                FUN_0041a9a0(position.tile_x(), position.tile_y(), 0, heading);
            if (frame < mesh->frames(1)) {
                set_frame(1, frame);
            } else {
                if (field_25c == -1) {
                    take_off_map();
                    state_ticks = 0x28;
                    state = 0x15;
                } else {
                    state = 0x14;
                }
                set_flags(0x20);
                set_frame(3, 0);
            }
        }
        break;
    case 0x14:
        if (values()->field_134.bits_0 & 2)
            turn_work();
        FUN_0042b470();
        break;
    case 0x15:
        if (values()->field_134.bits_0 & 2) {
            turn_work();
            if (animation_frames[2] > 0) {
                set_frame(2, animation_frames[2] - 1);
                break;
            }
            take_off_map();
            set_frame(3, 0);
        } else {
            if (state_ticks-- > 0)
                break;
            take_off_map();
            set_frame(2, values()->field_138);
            set_frame(3, 0);
        }
        clear_flags(0x20);
        set_timed_flags(4);
        state = 0x17;
        break;
    case 0x17:
        if (values()->field_134.bits_0 & 1) {
            int frame = animation_frames[2] + 1;
            if (frame < mesh->frames(2)) {
                set_frame(2, frame);
                break;
            }
        } else {
            int frame = animation_frames[1] - 1;
            if (frame >= 0) {
                set_frame(1, frame);
                break;
            }
        }
        if (field_25c != -1) {
            references++;
            Held<Building> built((Building *)field_238);
            FUN_00476a20(0);
            if (built.object && built.object->flags & 2
                && IS_A(built.object, OBJECT_BUILDING)) {
                built.object->building_kind = built.object->values()->kind;
                built.object->FUN_004180b0();
                built.object->set_changed();
                if (built.object->flags & 2)
                    built.object->FUN_0041b520();
            }
            give_up();
        } else {
            if (field_238) {
                unsigned money = worth_now((CActive *&)field_238, &((CActive *)field_238)->entry_values[4]);
                player_part()->LS_004c9a60(money);
            }
            clear(field_238, DAT_0072c740);
            FUN_00476a20(0);
        }
        break;
    }
    return 0;
}

int Building::FUN_00428190()
{
    switch (state) {
    case 0x10: {
        int frame = animation_frames[1] + 1;
        if (frame >= mesh->frames(1)) {
            money_transport->FUN_00556e60();
            clear(money_transport, DAT_0072c740);
            set_timed_flags(1);
            if (values()->field_124 != -1) {
                GroundMark *effect = new_effect();
                effect->make_from_entry(values()->field_124);
                effect->set_seen_by(FUN_00477df0());
                Position point(0, 0, 0);
                Position position(0, 0, 0);
                BYTE directions[3] = { 0, 0x40, 0 };
                mesh->point_of_slot(0x14, heading, &point);
                point.z = 0;
                position.x = this->position.x + point.x;
                position.y = this->position.y + point.y;
                position.z = this->position.z + point.z;
                effect->place_at(&position, directions, 1);
                effect->FUN_0045ebd0();
                effect->give_up();
            }
            state = 0x11;
            state_ticks = 0x32;
        } else {
            set_frame(1, frame);
        }
        break;
    }
    case 0x11:
        if (--state_ticks <= 0)
            state = 0x12;
        break;
    case 0x12: {
        int frame = animation_frames[1] - 1;
        if (frame < 0)
            state = 0;
        else
            set_frame(1, frame);
        break;
    }
    case 0x18: {
        int frame = animation_frames[1] + 1;
        if (frame >= mesh->frames(1))
            state = 0;
        else
            set_frame(1, frame);
        break;
    }
    case 0x19: {
        int frame = animation_frames[1] - 1;
        if (frame < 0)
            state = 0;
        else
            set_frame(1, frame);
        break;
    }
    }
    return 0;
}

// --- vehicles recycled -------------------------------------------------------

// Whether an object is a vehicle that flies, has come down and is to be
// recycled
static __forceinline int is_to_recycle(CountedObject *object)
{
    if (!object || !IS_A(object, OBJECT_VEHICLE))
        return 0;
    Vehicle *vehicle = (Vehicle *)object;
    return vehicle->FUN_0049bd90_s45() && vehicle->is_down()
        && ((vehicle->entry_values[38] & 7) != 2 || vehicle->field_178 / 6 == 0)
        && vehicle->flags & 0x2000000;
}

int Building::LS_00428830()
{
    switch (state) {
    case 0: {
        Position to(0, 0, 0);
        Held<Vehicle> vehicle(0, 0);
        int other;
        FUN_005e4480_s331(&to, &other);
        FUN_005499b0(to.tile_x(), to.tile_y(), to.layer(), (CountedObject **)&vehicle.object);
        if (is_to_recycle(vehicle.object)) {
            flags |= 0x2000000;
            state_ticks = mesh->frames(1);
            set_frame(1, 0);
            state = 5;
        }
        break;
    }
    case 1:
        if (field_1e0-- <= 0) {
            field_1e0 = 20;
            if (field_1ec < field_1f0) {
                int amount = field_1e8;
                if (field_1ec + amount > field_1f0)
                    amount = field_1f0 - field_1ec;
                player_part()->LS_004c9a60(amount);
                field_1ec += amount;
                if (state_ticks < field_1e0 - 1) {
                    amount = field_1f0 - field_1ec;
                    player_part()->LS_004c9a60(amount);
                    field_1ec += amount;
                }
            }
        }
        if (--state_ticks <= 0 && field_1ec >= field_1f0) {
            state = 0;
            state_ticks = 0;
        }
        break;
    case 5: {
        int frame = animation_frames[1];
        if (frame == 0)
            set_timed_flags(2);
        if (frame < mesh->frames(1) - 1) {
            set_frame(1, frame + 1);
        } else if (flags & 0x2000000) {
            flags &= ~0x2000000;
            Position to(0, 0, 0);
            Held<Vehicle> vehicle(0, 0);
            int other;
            FUN_005e4480_s331(&to, &other);
            FUN_005499b0(to.tile_x(), to.tile_y(), to.layer(),
                         (CountedObject **)&vehicle.object);
            if (is_to_recycle(vehicle.object)) {
                hold(leaving_vehicle, (CActive *)vehicle.object);
                vehicle.object->FUN_00476a20(0);
                vehicle.object->LS_004b4030();
                vehicle.object->heading -= mesh->slot(9).field_6 + heading;
                FUN_00630160_s34(leaving_vehicle, vehicle.object->entry_values[20] == 2);
            }
            state_ticks = mesh->frames(1);
            state = 8;
        }
        break;
    }
    case 8: {
        int frame = animation_frames[1];
        if (frame == mesh->frames(1) - 1)
            set_timed_flags(4);
        if (frame == 0) {
            state = leaving_vehicle ? 0x1d : 0;
            break;
        }
        if (FUN_005463a0_s33(0))
            ((Vehicle *)FUN_005463a0_s33(0))->LS_004b4050();
        else if (FUN_005463a0_s33(1))
            ((Vehicle *)FUN_005463a0_s33(1))->LS_004b4050();
        set_frame(1, frame - 1);
        break;
    }
    case 0x1d:
        if (!leaving_vehicle) {
            state_ticks = mesh->frames(1);
            state = 8;
        }
        if (mesh->frames(1) <= 1 && values()->field_124 != -1)
            flash_door(0);
        state_ticks = values()->field_f8;
        player_part();
        set_money(worth_now(leaving_vehicle));
        if (leaving_vehicle->flags & 4)
            leaving_vehicle->FUN_00476a20(0);
        else if (FUN_005463a0_s33(0))
            FUN_005463a0_s35(0);
        else if (FUN_005463a0_s33(1))
            FUN_005463a0_s35(1);
        clear(leaving_vehicle, DAT_0072c740);
        FUN_00430770();
        state = 1;
        break;
    }
    return 0;
}
