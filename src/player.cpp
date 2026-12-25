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
#include "playercontrol.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_player = 0;


// Ticks a second (20)
extern "C" int g_ticks_a_second;

// Whether a level is one of those in g_levels_taking_part's bits
extern "C" unsigned __stdcall is_level_taking_part(int level);

// A cell drawn and its objects told, after its bits changed
extern "C" void __stdcall redraw_map_cell(int x, int y, int layer);
extern "C" int __stdcall redraw_map_tile(unsigned a, unsigned x, unsigned y, unsigned layer);

// The level whose part is in turn

// The ground's height, by tile
extern "C" WORD g_ground_height[256][256];

// The name of a computer's player that's given none
extern "C" WideText g_player_name;

// A player's bits of the 128 by 64 cells of both layers, read and written as
// one bit a cell (Player::read_unseen_cells, Player::write_unseen_cells)
extern "C" unsigned g_cell_bits[256];

// The orders from the orbit, inline (src/orbit.cpp has the same)
static __forceinline void copy_order(OrderedVehicle *to, const OrderedVehicle *from)
{
    hold(to->command, from->command);
    to->paying_part = from->paying_part;
    hold(to->ordered_by, from->ordered_by);
    to->room_taken = from->room_taken;
    to->cost = from->cost;
    to->is_paid = from->is_paid;
    to->payment_reason = from->payment_reason;
    to->wait_ticks = from->wait_ticks;
    to->joined_wall_x = from->joined_wall_x;
    to->joined_wall_y = from->joined_wall_y;
    to->other_wall_x = from->other_wall_x;
    to->other_wall_y = from->other_wall_y;
    to->travel_ticks = from->travel_ticks;
    to->vehicle_count = from->vehicle_count;
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &OrbitOrderVtable::vftable);
    let_go(order->ordered_by);
    let_go(order->command);
}

// One added at the end, inline
static __forceinline void add(OrderedVehicleArray *orders, const OrderedVehicle *order)
{
    int index = orders->count;
    orders->set_size(index + 1, -1, 1);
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
static __forceinline void add_order(OrderedVehicleArray *orders, const OrderedVehicle *from)
{
    int index = orders->count;
    orders->set_size(index + 1, -1, 1);
    OrderedVehicle *to = &orders->elements[index];
    hold(to->command, from->command);
    to->paying_part = from->paying_part;
    hold(to->ordered_by, from->ordered_by);
    to->room_taken = from->room_taken;
    to->cost = from->cost;
    to->is_paid = from->is_paid;
    to->payment_reason = from->payment_reason;
    to->wait_ticks = from->wait_ticks;
    to->joined_wall_x = from->joined_wall_x;
    to->joined_wall_y = from->joined_wall_y;
    to->other_wall_x = from->other_wall_x;
    to->other_wall_y = from->other_wall_y;
    to->travel_ticks = from->travel_ticks;
    to->vehicle_count = from->vehicle_count;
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

// Set as alliances change (make_all_due_next_tick is all it does)

ObjectArray *ObjectArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

int CountedRoot::release_reference()
{
    if (--references == 0) {
        CountedRoot *self = this;
        if (self)
            self->deleting_destructor(1);
        return 0;
    }
    return references;
}

void Player::set_name(const WCHAR *name)
{
    name_text.assign(name);
}

const WCHAR *Player::name_characters()
{
    return name_text.buffer->text;
}

void Player::copy_name(WideText *out)
{
    out->release();
    out->buffer = name_text.buffer;
    out->buffer->references++;
}

void Player::set_picture(const PlayerPictureId *from)
{
    picture = *from;
}

PlayerPictureId Player::get_picture()
{
    return picture;
}

PlayerResearch *Player::get_research()
{
    return research;
}

ResearchAi *Player::get_research_ai()
{
    return research_ai;
}

void Player::empty_part(int level)
{
    if (parts[level])
        parts[level]->release_all();
}

void Player::add_design(ProductionRecord *record)
{
    int id = research->add_or_find_record(record);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->record_added(id);
}

void Player::change_design(ProductionRecord *record)
{
    int change = research->change_record(record);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->change_designs(record->record_id, -1, change);
}

void Player::remove_design(int id)
{
    research->remove_record(id);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->change_designs(id, -1, 0);
    research_ai->forget_record(id);
}

void Player::move_design(int id, int other)
{
    research->move_record(id, other);
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->change_designs(id, other, 3);
}

void Player::take_over_research(Player *other)
{
    if (other && other->race == race)
        research->take_over_research(other);
}

void Player::hide_level(Level *level)
{
    int left = (unsigned)level->edges.left / 4;
    int right = (unsigned)level->edges.right / 4;
    int top = (unsigned)level->edges.top / 4;
    int bottom = (unsigned)level->edges.bottom / 4;
    for (int layer = 0; layer < 2; layer++)
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++)
                g_unseen_cells[layer][y][x] |= player_bit;
}

void Player::uncover_level(Level *level, int layer)
{
    RECT &edges_of = level->edges;
    RECT *edges = &edges_of;
    int left = edges->left >> 2;
    int top = edges->top >> 2;
    int right = (edges->right - 1) >> 2;
    int bottom = (edges->bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            WORD bits = g_unseen_cells[layer][y][x];
            WORD friends = (this->friends | lent_views) & bits;
            if (friends) {
                g_unseen_cells[layer][y][x] = not_friends & views_not_lent & bits;
                WORD shown = (this->friends | lent_views) & g_sight_shown_bit & bits;
                if (shown)
                    redraw_map_cell(x, y, layer);
            }
        }
}

void Player::ally_with(WORD bits)
{
    if (!(player_bit & bits)) {
        for (int k = 0; k < 16; k++)
            if ((bits & (1 << k)) && g_players[k])
                g_players[k]->make_allies(player_bit);
        make_allies(bits);
        make_all_due_next_tick();
    }
}

int Player::first_alliance_offer()
{
    if (alliance_offer_numbers.count == 0)
        return -1;
    return alliance_offer_numbers.elements[0];
}

void Player::set_orbit_building(Building *building)
{
    hold(orbit_building, building);
}

void Player::forget_orbit_building(Building *building)
{
    if (orbit_building == building) {
        clear(orbit_building, g_null_object_player);
    }
}

int Player::has_part_at(int level)
{
    return parts[level] && is_level_taking_part(level);
}

PlayerPart *Player::get_mission_part()
{
    for (int level = 0; level < 4; level++)
        if (parts[level] && parts[level]->is_base == 0)
            return parts[level];
    return 0;
}

PlayerPart *Player::get_base_part()
{
    for (int level = 0; level < 4; level++)
        if (parts[level] && parts[level]->is_base == 1)
            return parts[level];
    return 0;
}

void Player::set_transport(Transport *transport)
{
    hold(this->transport, transport);
}

int Player::can_call_transport_to(MapObject *object)
{
    if (transport) {
        Transport *transport = this->transport;
        PlayerPart *part = object->player_part();
        if (transport->player_part() != part) {
            if (this->transport->waiting() || this->transport->leaving())
                return 1;
            if (this->transport->transport_state == 2) {
                PlayerPart *its_own = this->transport->destination_part;
                if (its_own != object->player_part())
                    return 1;
            }
        }
    }
    return 0;
}

void Player::call_transport_to(MapObject *object)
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
            type = object->player_part()->player->get_base_part()->get_level_index() == 1
                ? 0x14d : 0x14e;
        }
        UnitCommand *command = make_command(type);
        command->parameters[0] = level_index(object->player_part()->get_level());
        transport->give_command(command);
        command->give_up();
    }
}

void Player::enable_research(const char *name, int enabled)
{
    research->enable_research(name, enabled);
    int item = g_parameters.find_item(name);
    if (item != -1)
        for (int level = 0; level < 4; level++)
            if (parts[level])
                parts[level]->tell_interface_research_enabled(item, enabled);
}

void Player::enable_building(int level, const char *name, int enabled)
{
    research->enable_building(level, name, enabled);
    int entry = g_parameters.find_entry(name);
    if (entry != -1 && parts[level])
        parts[level]->building_enabled(entry, enabled);
}

void Player::keep_event_position(const Position *position)
{
    const Position *last = &event_positions[next_event_position > 0 ? next_event_position - 1 : 2];
    if (position->x != last->x || position->y != last->y
        || position->z != last->z) {
        Position *kept = &event_positions[next_event_position];
        kept->x = position->x;
        kept->y = position->y;
        kept->z = position->z;
        event_position_ticks[next_event_position] = g_ticks_a_second * 30;
        next_event_position = (next_event_position + 1) % 3;
    }
}

int Player::units_limit_left()
{
    return units_limit_used < units_limit ? units_limit - units_limit_used : 0;
}

void Player::use_units_limit(int amount)
{
    units_limit_used += amount;
}

void Player::give_back_units_limit(int amount)
{
    units_limit_used -= amount;
}

// Kept only if it's a live vehicle (the bits 0xc00101 of its kind)
void Player::set_script_unit(int number, CountedObject *object, int may_be_off_map)
{
    if (number >= 0 && number < 20) {
        if (object && IS_A(object, OBJECT_VEHICLE)
            && (object->flags & 2 || may_be_off_map)) {
            hold(script_units[number], object);
            script_unit_may_be_off_map[number] = may_be_off_map;
        } else {
            let_go(script_units[number]);
            script_units[number] = 0;
            script_unit_may_be_off_map[number] = 0;
        }
    }
}

// The scripts' unit, let go of first if it's no longer on the map and wasn't
// to be kept off it
CountedObject *Player::get_script_unit(int number)
{
    if (number < 0 || number >= 20)
        return 0;
    if (script_units[number] && ((BYTE)~(script_units[number]->flags >> 1) & 1)
        && !script_unit_may_be_off_map[number]) {
        clear(script_units[number], g_null_object_player);
        return script_units[number];
    }
    return script_units[number];
}

int Player::read_unseen_cells(Stream *stream)
{
    stream->read(g_cell_bits, sizeof g_cell_bits);
    int bit = 0;
    for (int layer = 0; layer < 2; layer++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                WORD &cell = g_unseen_cells[layer][y][x];
                if (g_cell_bits[bit >> 5] & (1 << (bit & 31)))
                    cell |= player_bit;
                else
                    cell &= ~player_bit;
                bit++;
            }
    return 1;
}

int Player::write_unseen_cells(Stream *stream)
{
    int bit = 0;
    memset(g_cell_bits, 0, sizeof g_cell_bits);
    for (int layer = 0; layer < 2; layer++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                if (g_unseen_cells[layer][y][x] & player_bit)
                    g_cell_bits[bit >> 5] |= 1 << (bit & 31);
                bit++;
            }
    stream->write(g_cell_bits, sizeof g_cell_bits);
    return 1;
}

void Player::put_lists_from_save()
{
    for (int level = 0; level < 4; level++)
        if (parts[level])
            parts[level]->put_groups_from_save();
}

// Slot 6: the player set up, with a part in each level there is
int Player::set_up(int bits, int colour, int race, int how_controlled, int shown,
                   const WCHAR *name)
{
    player_bit = (WORD)bits;
    number_in_game = lowest_bit((WORD)bits);
    this->colour = colour;
    is_shown = shown;
    control = how_controlled;
    if (name)
        name_text.assign(name);
    else if (how_controlled == PLAYER_PERSON)
        share_copy(name_text, g_player_name);
    else
        share_copy(name_text, g_empty_wide_text_kept);
    friends = player_bit;
    allies = 0;
    lent_views = 0;
    not_friends = ~player_bit;
    enemies = ~player_bit;
    neutrals = 0;
    this->race = race;
    research->start_research(this, race);
    for (int level = 0; level < 4; level++)
        if (g_levels[level]) {
            PlayerPart *part = new_part();
            part->set_message_time();
            parts[level] = part;
            part->set_player(this);
            part->set_level(g_levels[level], 0);
        }
    return 1;
}

void Player::set_ai_script(RunningScript *script)
{
    if (parts[0] && parts[0]->get_ai())
        parts[0]->get_ai()->set_script(script);
}

// Slot 9: a part made for a level that's been added
void Player::level_added(Level *level, int base)
{
    research->begin_level(level_index(level));
    PlayerPart *part = new_part();
    part->set_message_time();
    parts[level_index(level)] = part;
    part->set_player(this);
    part->set_level(level, (BYTE)base);
    hide_level(level);
}

// Slot 7, its tick: its parts', the scripts' units no longer on the map let
// go of, the vehicles that wait for its transport, its orders, its research,
// the positions kept, and the money on its way
int Player::tick(int a)
{
    if (is_before_first_tick) {
        is_before_first_tick = 0;
        research->FUN_005294e0();
    }
    for (int level = 0; level < 4; level++)
        if (parts[level]) {
            g_current_level = g_levels[level];
            parts[level]->carry_out_waiting_orders(a);
        }
    for (int number = 0; number < 20; number++)
        if (script_units[number] && ((BYTE)~(script_units[number]->flags >> 1) & 1)
            && !script_unit_may_be_off_map[number]) {
            clear(script_units[number], g_null_object_player);
        }
    tick_money_transports();
    int i = -1;
    while (List<ByDeleting>::next_live(transports_from_orbit, i)) {
        Transport *transport = static_cast<Transport *>(transports_from_orbit->elements[i]);
        if (transport)
            ++transport->references;
        if (transport->tick(0)) {
            Level *level = g_current_level;
            if (transport->destination_part)
                g_current_level = transport->destination_part->get_level();
            ((ListSlot *)&transports_from_orbit)->let_go_at(i);
            i--;
            transport->come_to_destination();
            g_current_level = level;
        }
        release(transport);
    }
    tick_orders();
    tick_research();
    for (int k = 0; k < 3; k++)
        if (event_position_ticks[k] > 0 && --event_position_ticks[k] == 0) {
            event_positions[k].x = 0;
            event_positions[k].y = 0;
            event_positions[k].z = 0xffff;
        }
    tick_money_on_its_way();
    int count = special_tab_units.count;
    for (int n = 0; n < count;) {
        MapObject *object = static_cast<MapObject *>(special_tab_units.elements[n]);
        if (!(object->flags & 2)
            || object->player_part()->player->player_bit != player_bit) {
            remove_object(special_tab_units, n);
            count--;
        } else {
            n++;
        }
    }
    tick_lent_views();
    research_ai->tick(a);
    return 1;
}

void Player::add_lab(Building *lab)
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
        labs_by_level[i]++;
    labs_changed();
    for (i = 0; i < 4; i++)
        if (parts[i])
            parts[i]->labs_changed();
}

void Player::remove_lab(Building *lab)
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
                labs_by_level[i]--;
            labs_changed();
            for (i = 0; i < 4; i++)
                if (parts[i])
                    parts[i]->labs_changed();
            return;
        }
}

// The 16 tiles of a cell drawn again, and slot 318 of the vehicles its
// objects are
extern "C" void __stdcall redraw_map_cell(int x, int y, int layer)
{
    if (layer == 0) {
        for (int tile_x = x * 4; tile_x < x * 4 + 4; tile_x++)
            for (int tile_y = y * 4; tile_y < y * 4 + 4; tile_y++)
                redraw_map_tile(0xf, tile_x, tile_y, 0);
    } else {
        for (int tile_x = x * 4; tile_x < x * 4 + 4; tile_x++)
            for (int tile_y = y * 4; tile_y < y * 4 + 4; tile_y++)
                redraw_map_tile(3, tile_x, tile_y, layer);
    }
    CellArray *&cell = g_cells[y * GRID_WIDTH + x];
    int i = -1;
    while (List<Inline>::next_live_at(cell, i))
        static_cast<MapObject *>(cell->elements[i])->vehicle()->show_on_tiles(1);
}

// --- the vehicles of the orbit ----------------------------------------------

// A vehicle for a building, unless it's waiting or has one already
void Player::ask_for_money_transport(Building *building)
{
    CountedObject *held = 0;
    int i = -1;
    while (List<ByDestructor>::next_live(buildings_waiting_for_transport, i)) {
        hold(held, buildings_waiting_for_transport->elements[i]);
        if (held == building) {
            release(held);
            return;
        }
    }
    i = -1;
    while (List<Inline>::next_live(buildings_being_served, i)) {
        hold(held, buildings_being_served->elements[i]);
        if (held == building) {
            release(held);
            return;
        }
    }
    send_transport(building);
    release(held);
}

void Player::send_transport(Building *building)
{
    if (!orbit_building)
        return;
    if (building_transports_out < 5) {
        Level *level = g_current_level;
        g_current_level = building->player_part()->get_level();
        building_transports_out++;
        building_transports_by_level[part_index(this, building->player_part())]++;
        if (!buildings_being_served)
            buildings_being_served = new_array(buildings_being_served);
        add(buildings_being_served, building);
        int entry = building->entry_values[0x110 / 4];
        MoneyTransport *vehicle = static_cast<MoneyTransport *>(
                make_map_object(entry, building->player_part(), 1));
        vehicle->set_seen_by(building->players_seeing());
        vehicle->send_to_building(building);
        g_current_level = level;
        release(vehicle);
        return;
    }
    if (!buildings_waiting_for_transport)
        buildings_waiting_for_transport = new_array(buildings_waiting_for_transport);
    add_inline(buildings_waiting_for_transport, building);
}

void Player::send_orbit_transport()
{
    if (!orbit_transport_out && orbit_building) {
        Level *level = g_current_level;
        g_current_level = orbit_building->player_part()->get_level();
        orbit_transport_out = 1;
        int entry = orbit_building->entry_values[0x110 / 4];
        MoneyTransport *vehicle = static_cast<MoneyTransport *>(
                make_map_object(entry, orbit_building->player_part(), 1));
        vehicle->set_seen_by(orbit_building->players_seeing());
        vehicle->send_to_building(orbit_building);
        g_current_level = level;
        release(vehicle);
    }
}

void Player::money_transport_ended(CActive *vehicle)
{
    building_transports_out--;
    building_transports_by_level[part_index(this, vehicle->player_part())]--;
    money_transport_out = 0;
    send_next_transport();
}

void Player::send_orbit_transport_for(Building *)
{
    send_orbit_transport();
}

// The first of those waiting whose slot 40 returns 1 sent to the building of
// kind 0x1c, one at a time
void Player::tick_money_transports()
{
    int i = -1;
    while (List<ByDeleting>::next_live(waiting_money_transports, i)) {
        MoneyTransport *vehicle = static_cast<MoneyTransport *>(waiting_money_transports->elements[i]);
        if (vehicle)
            ++vehicle->references;
        if (vehicle->tick(0) && !money_transport_out) {
            money_transport_out = 1;
            ((ListSlot *)&waiting_money_transports)->let_go_at(i);
            i--;
            if (orbit_building) {
                Level *level = g_current_level;
                g_current_level = orbit_building->player_part()->get_level();
                building_transports_by_level[part_index(this, orbit_building->player_part())]++;
                vehicle->set_player_part(orbit_building->player_part());
                vehicle->set_seen_by(orbit_building->players_seeing());
                vehicle->send_to_building(orbit_building);
                g_current_level = level;
            }
        }
        release(vehicle);
    }
}

// The room an order's vehicle was given back, by its part's level too
static __forceinline void free_room(Player *player, OrderedVehicle *order)
{
    player->vehicles_awaited -= order->vehicle_count;
    player->vehicles_awaited_by_level[part_index(player, order->paying_part)] -= order->vehicle_count;
    order->vehicle_count = 0;
}

// The last order of a number for a level's part taken back, and paid back
void Player::take_back_order(int level, int number)
{
    PlayerPart *part = parts[level];
    if (part)
        for (int i = ordered_vehicles.count - 1; i >= 0; i--)
            if (ordered_vehicles.elements[i].command && ordered_vehicles.elements[i].command->entry == number
                && ordered_vehicles.elements[i].paying_part == part) {
                if (ordered_vehicles.elements[i].is_paid)
                    ordered_vehicles.elements[i].paying_part->refund(ordered_vehicles.elements[i].cost,
                                                                     ordered_vehicles.elements[i].payment_reason);
                if (ordered_vehicles.elements[i].vehicle_count > 0)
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
void Player::free_room_when_up(CActive *vehicle, int count, int speed)
{
    if (is_below(vehicle) && speed > 0) {
        OrderedVehicle order;
        order.construct_empty();
        order.paying_part = vehicle->player_part();
        order.travel_ticks = way_up(vehicle) / speed;
        order.vehicle_count = count;
        add(&orders_on_their_way_up, &order);
        ::destruct(&order);
    } else {
        vehicles_awaited -= count;
        vehicles_awaited_by_level[part_index(this, vehicle->player_part())] -= count;
    }
}

void Player::order_arrived(int a, int x, int y, int z, int angle, int number,
                           CountedObject *orderer)
{
    for (int i = 0; i < orders_on_their_way.count; i++) {
        OrderedVehicle *order = &orders_on_their_way.elements[i];
        if (order->command) {
            if (x == order->command->parameters[0] && y == order->command->parameters[1]
                && z == order->command->parameters[2] && angle == order->command->parameters[3] << 6
                && number == order->command->entry && orderer == order->ordered_by) {
                orders_on_their_way.remove_at(i);
                return;
            }
        } else if (orderer == order->ordered_by) {
            orders_on_their_way.remove_at(i);
            return;
        }
    }
}

// The orders of a tick. First the vehicles on their way up: one
// whose ticks are over frees its room. Then each order is paid for if its
// part can, its ticks counted, then those it has with its room taken; it's
// sent once both are over and there's room (7 in all). One whose orderer has
// gone is dropped, and paid back.
void Player::tick_orders()
{
    int count = orders_on_their_way_up.count;
    int i;
    for (i = 0; i < count;) {
        OrderedVehicle *order = &orders_on_their_way_up.elements[i];
        if (order->travel_ticks <= 0) {
            free_room(this, order);
            orders_on_their_way_up.remove_at(i);
            count--;
        } else {
            order->travel_ticks--;
            i++;
        }
    }
    count = ordered_vehicles.count;
    for (i = 0; i < count;) {
        OrderedVehicle *order = &ordered_vehicles.elements[i];
        if (order->ordered_by && ((BYTE)~(order->ordered_by->flags >> 1) & 1)) {
            if (order->is_paid && order->command)
                order->paying_part->refund(order->cost, order->payment_reason);
            if (order->vehicle_count > 0)
                free_room(this, order);
            ordered_vehicles.remove_at(i);
            count--;
            continue;
        }
        if (!order->is_paid && order->paying_part->money >= order->cost) {
            order->paying_part->pay(order->cost, order->payment_reason);
            order->is_paid = 1;
        }
        if (order->is_paid) {
            if (order->wait_ticks > 0)
                order->wait_ticks--;
            if (order->is_paid && order->wait_ticks <= 0 && order->travel_ticks > 0) {
                if (order->vehicle_count == 0) {
                    if (vehicles_awaited + order->room_taken <= 6) {
                        order->vehicle_count = order->room_taken;
                        vehicles_awaited += order->room_taken;
                        vehicles_awaited_by_level[part_index(this, order->paying_part)] += order->room_taken;
                    }
                } else if (--order->travel_ticks <= 0) {
                    free_room(this, order);
                }
            }
        }
        if (order->is_paid && order->wait_ticks <= 0 && order->travel_ticks <= 0
            && vehicles_awaited + order->room_taken <= 6) {
            if (!send_ordered_vehicle(order->command, order->paying_part, order->ordered_by,
                                      order->joined_wall_x,
                                      order->joined_wall_y, order->other_wall_x, order->other_wall_y)
                && order->command)
                order->paying_part->refund(order->cost, order->payment_reason);
            ordered_vehicles.remove_at(i);
            count--;
            continue;
        }
        i++;
    }
}

void Player::add_transport_from_orbit(CActive *transport)
{
    if (!transports_from_orbit)
        transports_from_orbit = new_array(transports_from_orbit);
    add_inline(transports_from_orbit, transport);
}

// Whether the transport waits at the building or is on its way to it: the
// building it's by, or one of its level whose place is the transport's
int Player::is_transport_at(Building *building)
{
    if (transport) {
        if (transport->transport_state == 0 || transport->transport_state == 2) {
            PlayerPart *its_own = transport->destination_part;
            if (its_own == building->player_part() && building->get_is_transport_centre_active())
                return 1;
        }
        Transport *transport = this->transport;
        if (transport->transport_state == 1) {
            PlayerPart *part = building->player_part();
            if (transport->player_part() != part)
                return 0;
            Position position;
            int a;
            building->transport_waiting_place(&position, &a);
            if (this->transport->position.x >> 8 == position.x >> 8
                && this->transport->position.y >> 8 == position.y >> 8)
                return 1;
        }
    }
    return 0;
}

// --- its constructor and destructor -------------------------------------------

// The step the rate research takes time at, by how many labs (Player::labs_changed)
extern "C" const float g_research_rates;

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
    name_text.buffer = 0;
    name_text.init();
    research_ai = 0;
    construct_array(&alliance_offer_numbers);
    orbit_building = 0;
    buildings_waiting_for_transport = 0;
    buildings_being_served = 0;
    waiting_money_transports = 0;
    construct_array(&money_on_its_way);
    construct_array(&ordered_vehicles);
    construct_array(&orders_on_their_way);
    construct_array(&orders_on_their_way_up);
    construct_array(&research_queue);
    labs = 0;
    transport = 0;
    transports_from_orbit = 0;
    Position *position = event_positions;
    for (i = 3; i; i--, position++)
        clear_position(position);
    for (i = 0; i < 20; i++)
        script_units[i] = 0;
    construct_array(&special_tab_units);
    set_vftable(this, &vftable);
    PlayerResearch *research = (PlayerResearch *)allocate_cleared(sizeof(PlayerResearch));
    this->research = research ? research->construct() : 0;
    picture = *(const PlayerPictureId *)&g_no_guid;
    player_bit = 1;
    colour = number_in_game = lowest_bit(1);
    allies = 0;
    WORD bits = player_bit;
    friends = bits;
    lent_views = 0;
    views_not_lent = 0xffff;
    enemies = not_friends = ~bits;
    neutrals = 0;
    alliances_offered = 0;
    alliances_received = 0;
    for (i = 0; i < 4; i++)
        parts[i] = 0;
    building_transports_out = 0;
    for (i = 0; i < 4; i++)
        building_transports_by_level[i] = 0;
    money_transport_out = 0;
    orbit_transport_out = 0;
    money_sent_to_orbit = 0;
    orbit_send_count = 0;
    orbit_send_count_told = 0;
    orbit_messages_told = 0;
    vehicles_awaited = 0;
    for (i = 0; i < 4; i++)
        vehicles_awaited_by_level[i] = 0;
    field_128 = 0;
    research_index = -1;
    lab_count = 0;
    for (i = 0; i < 4; i++)
        labs_by_level[i] = 0;
    research_rate = g_research_rates;
    ticks_to_research_payment = 0;
    research_payment_short = 0;
    pays_from_first_level = 0;
    control = 2;
    outlives_level = 0;
    is_shown = 0;
    is_before_first_tick = 1;
    has_units_limit_set = 1;
    units_limit = 150000;
    units_limit_used = 0;
    for (i = 0; i < 3; i++)
        event_positions[i].z = 0xffff;
    for (i = 0; i < 3; i++)
        event_position_ticks[i] = 0;
    next_event_position = 0;
    for (i = 0; i < 20; i++)
        script_data[i] = 0;
    ResearchAi *made = (ResearchAi *)allocate_cleared(sizeof(ResearchAi));
    made = made ? made->construct(this) : 0;
    if (research_ai)
        research_ai->give_up();
    research_ai = made;
    can_give_units = 1;
    can_give_money = 1;
    is_research_paused = 0;
    is_production_paused = 0;
    for (i = 0; i < 20; i++)
        script_unit_may_be_off_map[i] = 0;
    for (i = 0; i < 16; i++)
        lent_view_ticks[i] = 0;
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
    special_tab_units.destruct();
    unit = &script_units[20];
    for (i = 20; i--; )
        let_go(*--unit);
    if (transports_from_orbit)
        delete_object_array((ObjectArray **)&transports_from_orbit);
    let_go(transport);
    drop_list(labs);
    research_queue.destruct();
    orders_on_their_way_up.destruct();
    orders_on_their_way.destruct();
    ordered_vehicles.destruct();
    money_on_its_way.destruct();
    drop_list(waiting_money_transports);
    drop_list(buildings_being_served);
    drop_list(buildings_waiting_for_transport);
    let_go(orbit_building);
    destruct_array(&alliance_offer_numbers, &NumberArrayBase::vftable, alliance_offer_numbers.elements);
    if (research_ai)
        research_ai->give_up();
    name_text.release();
    name_text.buffer = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

// Parts, which aren't held: nothing to let go of
static __forceinline void destruct_elements(PlayerPart **elements, int count)
{
    for (; count--; elements++)
        ;
}

// --- its parts and the times between levels --------------------------------------

void Player::list_parts_in_others_bases(PlayerPartArray *parts)
{
    if (parts->count > 0)
        parts->count = 0;
    for (int i = 0; i < 4; i++)
        if (this->parts[i] && this->parts[i]->is_base == 2 && is_level_taking_part(i)) {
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
static __forceinline int time_between(int from, int to)
{
    if (from == to)
        return 0;
    if (from == 0)
        return g_mission_entries[g_mission_of_level[0]].travel_times[to];
    if (to == 0)
        return g_mission_entries[g_mission_of_level[0]].travel_times[from];
    return g_mission_entries[g_mission_of_level[from]].travel_times[to - 1];
}

int Player::time_between_parts(PlayerPart *from, PlayerPart *to)
{
    int a = level_of(from);
    int b = level_of(to);
    return time_between(a, b);
}

// The ground's height by tile
extern "C" WORD g_ground_height[256][256];

// The ticks until the transport is at the building's height over it, or out
// of its level: the way up or down at its speed (its entry's), then
// the time between the levels
int Player::ticks_until_transport(Building *building)
{
    if (transport) {
        int time;
        Transport *transport = this->transport;
        if (transport->transport_state == 1)
            return (transport->position.z - transport->target_position.z)
                   / transport->entry_values[0x7c / 4];
        int ground = g_ground_height[high_byte(building->position.y)][high_byte(building->position.x)];
        if (ground + 0x1000 >= 0x1f00)
            time = (0x1f00 - transport->entry_values[0x88 / 4] - ground)
                   / transport->entry_values[0x7c / 4];
        else
            time = (0x1000 - transport->entry_values[0x88 / 4]) / transport->entry_values[0x7c / 4];
        if (transport->transport_state == 0)
            time += transport->state_ticks;
        else {
            time += (transport->target_position.z - transport->position.z)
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
void Player::start_sending_money_to_base()
{
    MoneyTransfer money;
    int amount;
    int count;
    int a, b, c;
    PlayerPart *part;
    if (control != PLAYER_PERSON)
        return;
    part = parts[0];
    if (!part || !part->has_money_to_send(&amount) || !part->has_no_enemy_left())
        return;
    money.money_left = amount;
    money.money_each_time = 2000;
    switch (race) {
    case RACE_UCS:
        a = part->count_harvesters();
        b = part->count_working_transport_bases();
        count = b < a ? b : a;
        money.ticks_between = count > 0 ? 600 / count : 600;
        break;
    case RACE_ED:
        a = part->count_carriers();
        b = part->count_working_mines();
        c = part->count_working_transport_bases();
        b = smaller(b, c);
        count = b < a ? b : a;
        money.ticks_between = count > 0 ? 600 / count : 600;
        break;
    case RACE_LC:
        count = part->count_working_transport_bases();
        money.ticks_between = count > 0 ? 600 / count : 600;
        break;
    default:
        return;
    }
    money.ticks_to_next = money.ticks_between;
    money_on_its_way.add(money);
}

void Player::tick_money_on_its_way()
{
    int count = money_on_its_way.count;
    int i = 0;
    while (i < count) {
        if (money_on_its_way.elements[i].ticks_to_next-- <= 0) {
            money_on_its_way.elements[i].ticks_to_next = money_on_its_way.elements[i].ticks_between;
            if (orbit_building && orbit_building->is_on) {
                if (money_on_its_way.elements[i].money_left > money_on_its_way.elements[i].money_each_time) {
                    orbit_building->receive_money(money_on_its_way.elements[i].money_each_time);
                    money_on_its_way.elements[i].money_left -= money_on_its_way.elements[i].money_each_time;
                } else {
                    orbit_building->receive_money(money_on_its_way.elements[i].money_left);
                    money_on_its_way.remove_at(i);
                    count--;
                    continue;
                }
            }
        }
        i++;
    }
}

int Player::sum_money_on_its_way()
{
    int sum = 0;
    for (int i = 0; i < money_on_its_way.count; i++)
        sum += money_on_its_way.elements[i].money_left;
    return sum;
}

ResearchQueueEntry *ResearchQueueEntry::construct()
{
    item_index = -1;
    queue_state = 0;
    paid = 0;
    for (int i = 0; i < 4; i++)
        paid_by_part[i] = 0;
    cost = 0;
    time_left = 0;
    whole_time = 0;
    queue_number = -1;
    return this;
}

// --- the vehicles between its buildings ----------------------------------------

// The first of the buildings kept waiting that's to be served (bit 1)
// taken out, and a vehicle sent for it; the ones before it that aren't any
// more are dropped
void Player::send_next_transport()
{
    int i = -1;
    int first = -1;
    if (!buildings_waiting_for_transport)
        return;
    if (!((ListSlot *)&buildings_waiting_for_transport)->next(&first))
        delete_object_array(&buildings_waiting_for_transport);
    if (!buildings_waiting_for_transport)
        return;
    Building *building = 0;
    while (List<ByDestructor>::next_live(buildings_waiting_for_transport, i)) {
        hold(building, static_cast<Building *>(buildings_waiting_for_transport->elements[i]));
        if (building->flags & 2) {
            List<ByDeleting>::remove(buildings_waiting_for_transport, i);
            break;
        }
        CountedObject *none = g_null_object_player;
        release(building);
        building = (Building *)none;
        List<ByDeleting>::remove(buildings_waiting_for_transport, i);
        i--;
    }
    if (building) {
        send_transport(building);
        release(building);
    }
}

// A vehicle back from a building, which is taken from those being served
// (buildings_being_served): if it's with money it goes on to the space station, once
// the way there is over, else another can be sent
void Player::money_transport_back(CActive *vehicle, Building *building, int money)
{
    int i = -1;
    while (List<ByDestructor>::next_live(buildings_being_served, i)) {
        if (buildings_being_served->elements[i] == building) {
            ObjectArray *list = buildings_being_served;
            List<ByDeleting>::remove_at(list, i);
            if (buildings_being_served->count == 0)
                delete_object_array(&buildings_being_served);
            break;
        }
    }
    building_transports_by_level[part_index(this, vehicle->player_part())]--;
    if (money && orbit_building) {
        vehicle->set_player_part(orbit_building->player_part());
        if (!waiting_money_transports)
            waiting_money_transports = (ObjectArray *)new_array((WaitingVehicleArray *)0);
        add(waiting_money_transports, vehicle);
        int ticks;
        if (orbit_building) {
            int from = level_index(orbit_building->player_part()->get_level());
            int to = level_index(building->player_part()->get_level());
            ticks = time_between(from, to);
        } else {
            ticks = 0;
        }
        static_cast<MoneyTransport *>(vehicle)->wait_ticks(ticks);
        if (building && building->flags & 2)
            building->send_money_if_enough();
        return;
    }
    building_transports_out--;
    send_next_transport();
}

// One of its vehicles destroyed, by its kind
void Player::vehicle_destroyed(CActive *destroyed)
{
    MapObject *object = destroyed;
    if (IS_A(object, OBJECT_BUILDING_TRANSPORT)) {
        // with a vehicle that was ordered: its room free once it would be up
        if (is_below(destroyed) && destroyed->entry_values[0x7c / 4]) {
            OrderedVehicle order;
            order.construct_empty();
            order.paying_part = object->player_part();
            order.travel_ticks = way_up(destroyed) / (destroyed->entry_values[0x7c / 4] * 2);
            order.vehicle_count = 1;
            add(&orders_on_their_way_up, &order);
            order.deleting_destructor(0);
            return;
        }
        vehicles_awaited--;
        vehicles_awaited_by_level[part_index(this, object->player_part())]--;
        return;
    }
    if ((object->class_bits() & 0x2040101) == 0x2040101) {
        MoneyTransport *vehicle = static_cast<MoneyTransport *>(destroyed);
        switch (vehicle->entry_values[0x84 / 4]) {
        case 1:
            building_transports_out--;
            building_transports_by_level[part_index(this, vehicle->player_part())]--;
            if (vehicle->state == 1 || vehicle->state == 6 || vehicle->state == 2) {
                int i = -1;
                while (List<ByDeleting>::next_live(buildings_being_served, i))
                    if (buildings_being_served->elements[i] == vehicle->destination_building) {
                        ((ListSlot *)&buildings_being_served)->let_go_at(i);
                        break;
                    }
            }
            if (vehicle->state == 1 || vehicle->state == 6) {
                send_transport(vehicle->destination_building);
                return;
            }
            if (vehicle->state == 2) {
                send_next_transport();
                return;
            }
            if (vehicle->state == 4 || vehicle->state == 7 || vehicle->state == 5) {
                money_transport_out = 0;
                return;
            }
            send_next_transport();
            return;
        case 3:
        case 4:
            orbit_transport_out = 0;
            if (vehicle->state == 4 || vehicle->state == 9 || vehicle->state == 7) {
                send_orbit_transport();
                return;
            }
        case 2:
            if (orbit_building)
                orbit_building->send_money();
            break;
        }
        return;
    }
    if (IS_A(object, OBJECT_TRANSPORT) && object == transport) {
        // the transport between the base and the mission: another made
        clear(transport, g_null_object_player);
        for (int i = 0; i < 4; i++)
            if (parts[i] && parts[i]->is_base == 1 && parts[i]->get_transport_centre()) {
                PlayerPart *part = parts[i];
                part->make_transport(part->get_transport_centre());
                return;
            }
    }
}

// An order made for a vehicle that has none, its command 0
void Player::add_order_without_command(CActive *vehicle)
{
    OrderedVehicle order;
    add_order(&ordered_vehicles, order.construct(0, vehicle->player_part(), vehicle,
                                                 -1, -1, -1, -1, 0));
    ::destruct(&order);
}
