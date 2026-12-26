// The vehicles that repair, capture and paint (RepairVehicle, src/repair.h)
// and the part they do it with: the actions taken up, and the tick that does
// them, by state.
#include <windows.h>
#include "repair.h"
#include "building.h"
#include "mesh.h"
#include "player.h"
#include "production.h"
#include "serial.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitactions.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_repair = 0;

// action_state. It turns to the object, turns its part there, reaches out,
// works on the object and draws the part in again; if the object has moved to
// another tile meanwhile, all that begins again there
enum RepairerState {
    REPAIRER_IDLE = 0,
    REPAIRER_BEGIN = 42,
    REPAIRER_TURN = 43,
    REPAIRER_END_TURN = 44,             // given up: only the turn is ended
    REPAIRER_TURN_PART = 45,
    REPAIRER_REACH_OUT = 46,
    REPAIRER_REPAIR = 47,
    REPAIRER_CAPTURE = 48,
    REPAIRER_PAINT = 49,
    REPAIRER_BETTER = 50,
    REPAIRER_DRAW_IN = 51,
    REPAIRER_DRAW_IN_THEN_BEGIN = 52,
    REPAIRER_END = 53
};

// field_1a4: which of the four it does
enum RepairerWork {
    WORK_NONE = 0,
    WORK_REPAIR = 1,
    WORK_CAPTURE = 2,
    WORK_PAINT = 3,
    WORK_BETTER = 4
};

// The part's values: what a repair gives each time, how many ticks each work
// takes, and the frames of its animation, each with the one it ends at after it
enum RepairPartValue {
    REPAIR_AMOUNT = 0x50 / 4,           // how many hit points it gives back at a time, and
    REPAIR_AMOUNT_2 = 0x54 / 4,
    REPAIR_TIME = 0x58 / 4,
    CAPTURE_TIME = 0x5c / 4,            // a vehicle; the next one is for a building
    CAPTURE_BUILDING_TIME = 0x60 / 4,
    CAPTURE_WORKING_TIME = 0x64 / 4,    // and of those that aren't disabled
    CAPTURE_WORKING_BUILDING_TIME = 0x68 / 4,
    PAINT_TIME = 0x6c / 4,
    PAINT_BUILDING_TIME = 0x70 / 4,
    BETTER_TIME = 0x74 / 4,
    FRAMES_OUT = 0x78 / 4,
    FRAMES_WORK = 0x80 / 4,
    FRAMES_IN = 0x88 / 4,
    PAINT_FRAMES_OUT = 0xa8 / 4,
    PAINT_FRAMES_IN = 0xb8 / 4
};

// The tile own_repair_place_x found: the two after it give the rest
extern "C" Position g_repair_tile;

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(RepairPart *part, int frame)
{
    if (frame < part->mesh->frames(2))
        part->animation_frames[2] = (BYTE)frame;
}

// A unit or a building that's there: bits 1 and 2 of +4
static __forceinline int is_there(CActive *object)
{
    return IS_A(object, OBJECT_ACTIVE) && object->flags & FLAG_EXISTS
        && object->flags & FLAG_ON_MAP;
}

static __forceinline int is_building(CountedObject *object)
{
    return IS_A(object, OBJECT_BUILDING);
}

static __forceinline int is_vehicle(CountedObject *object)
{
    return IS_A(object, OBJECT_VEHICLE);
}

static __forceinline void hold(RepairPart *&slot, MapObject *object)
{
    CountedObject *old = slot;
    slot = (RepairPart *)object;
    if (object)
        ++object->references;
    if (old)
        old->give_up();
}

// --- the part ---------------------------------------------------------------

RepairPart *RepairPart::construct()
{
    Mount::construct();
    set_vftable(this, &vftable);
    animation_step = 1;
    part_flags = 0;
    return this;
}

int RepairPart::own_can_repair_units()
{
    return entry_values[0x4c / 4] & 0x1;
}

int RepairPart::own_can_repair_buildings()
{
    return entry_values[0x4c / 4] & 0x2;
}

int RepairPart::own_can_capture_disabled_vehicles()
{
    return entry_values[0x4c / 4] & 0x4;
}

int RepairPart::own_can_capture_disabled_buildings()
{
    return entry_values[0x4c / 4] & 0x8;
}

int RepairPart::own_can_capture_vehicles()
{
    return entry_values[0x4c / 4] & 0x40;
}

int RepairPart::own_can_capture_buildings()
{
    return entry_values[0x4c / 4] & 0x80;
}

int RepairPart::own_can_paint()
{
    return entry_values[0x4c / 4] & 0x10;
}

RepairPart *RepairPart::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int RepairPart::own_read(Stream *stream)
{
    if (!Mount::own_read(stream))
        return 0;
    read_value(stream, animation_frames_left);
    read_value(stream, animation_step);
    read_value(stream, part_flags);
    return 1;
}

int RepairPart::own_write(Stream *stream)
{
    if (!Mount::own_write(stream))
        return 0;
    write_value(stream, animation_frames_left);
    write_value(stream, animation_step);
    write_value(stream, part_flags);
    return 1;
}

int RepairPart::own_tick(int bits)
{
    if (!Mount::own_tick(bits))
        return 0;
    if (part_flags & 1 && is_at_rest())
        part_flags &= ~1;
    return 1;
}

void RepairPart::show_reaching_out()
{
    animation_frames_left = entry_values[0x7c / 4] - entry_values[0x78 / 4];
    show_frame(this, entry_values[0x78 / 4]);
    animation_step = 1;
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_repairing()
{
    animation_frames_left = entry_values[0x84 / 4] - entry_values[0x80 / 4];
    show_frame(this, entry_values[0x80 / 4]);
    animation_step = 1;
    begin_sounds(SOUND_RUNS);
}

void RepairPart::start_animation()
{
    int from = entry_values[0x88 / 4];
    int to = entry_values[0x8c / 4];
    show_frame(this, from);
    if (from < to) {
        animation_step = 1;
        animation_frames_left = to - from;
    } else {
        animation_step = -1;
        animation_frames_left = from - to;
    }
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_reaching_to_capture()
{
    animation_frames_left = entry_values[0x94 / 4] - entry_values[0x90 / 4];
    show_frame(this, entry_values[0x90 / 4]);
    animation_step = 1;
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_capturing()
{
    animation_frames_left = entry_values[0x9c / 4] - entry_values[0x98 / 4];
    show_frame(this, entry_values[0x98 / 4]);
    animation_step = 1;
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_drawing_in_from_capture()
{
    int from = entry_values[0xa0 / 4];
    int to = entry_values[0xa4 / 4];
    show_frame(this, from);
    if (from < to) {
        animation_step = 1;
        animation_frames_left = to - from;
    } else {
        animation_step = -1;
        animation_frames_left = from - to;
    }
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_reaching_to_paint()
{
    animation_frames_left = entry_values[0xac / 4] - entry_values[0xa8 / 4];
    show_frame(this, entry_values[0xa8 / 4]);
    animation_step = 1;
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_painting()
{
    animation_frames_left = entry_values[0xb4 / 4] - entry_values[0xb0 / 4];
    show_frame(this, entry_values[0xb0 / 4]);
    animation_step = 1;
    begin_sounds(SOUND_RUNS);
}

void RepairPart::show_drawing_in_from_paint()
{
    int from = entry_values[0xb8 / 4];
    int to = entry_values[0xbc / 4];
    show_frame(this, from);
    if (from < to) {
        animation_step = 1;
        animation_frames_left = to - from;
    } else {
        animation_step = -1;
        animation_frames_left = from - to;
    }
    begin_sounds(SOUND_RUNS);
}

int RepairPart::show_next_frame()
{
    if (animation_frames_left > 0) {
        animation_frames_left--;
        show_frame(this, animation_frames[2] + animation_step);
        return 1;
    }
    end_sounds(SOUND_RUNS);
    return 0;
}

int RepairPart::can_turn_to(int heading)
{
    if (!turns_all_round) {
        int turn = (BYTE)(heading - heading_of_mounted_on());
        signed char off = turn - middle_heading;
        return (BYTE)(off < 0 ? -off : off) <= turn_range - 3;
    }
    return 1;
}

int RepairPart::turn_to(int heading)
{
    Angles to;
    Angles from;
    to.heading = 0;
    to.tilt = 0;
    to.roll = 0;
    from.heading = 0;
    from.tilt = 0;
    from.roll = 0;
    part_flags &= ~1;
    to.heading = heading;
    from.heading = heading_on_map();
    return Mount::turn_towards(&from, &to);
}

void RepairPart::turn_back()
{
    part_flags |= 1;
}

// --- the vehicle ------------------------------------------------------------

extern "C" void __cdecl clear_repair_tile()
{
    g_repair_tile.copy(Position(0, 0, 0));
}

RepairVehicle *RepairVehicle::construct()
{
    Vehicle::construct();
    repair_part = 0;
    work_object = 0;
    work_tile.copy(Position(0, 0, 0));
    set_vftable(this, &vftable);
    weapon_flags |= 2;
    current_work = WORK_NONE;
    is_in_reach = 0;
    every_other_repair = 0;
    work_ticks = 0;
    work_paint_number = 0;
    abilities = 7;
    return this;
}

RepairVehicle *RepairVehicle::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(work_object);
    let_go(repair_part);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int RepairVehicle::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    let_go(repair_part);
    repair_part = 0;
    stream->read_object((CountedObject **)&repair_part);
    read_value(stream, abilities);
    let_go(work_object);
    work_object = 0;
    stream->read_object(&work_object);
    read_value(stream, current_work);
    int number;
    read_value(stream, number);
    work_ticks = (short)number;
    read_value(stream, repaint_number);
    if (!work_tile.read(stream))
        stream->status = 2;
    read_value(stream, work_angle);
    read_value(stream, work_paint_number);
    read_value(stream, is_in_reach);
    read_value(stream, every_other_repair);
    return 1;
}

int RepairVehicle::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    stream->write_object(repair_part);
    write_value(stream, abilities);
    stream->write_object(work_object);
    write_value(stream, current_work);
    write_value(stream, (int)work_ticks);
    write_value(stream, repaint_number);
    if (!work_tile.write(stream))
        stream->status = 2;
    write_value(stream, work_angle);
    write_value(stream, work_paint_number);
    write_value(stream, is_in_reach);
    write_value(stream, every_other_repair);
    return 1;
}

void RepairVehicle::own_release_all()
{
    clear(work_object, g_null_object_repair);
    Vehicle::own_release_all();
}

void RepairVehicle::own_leave_level(Level *level)
{
    Vehicle::own_leave_level(level);
    if (work_object
        && ((MapObject *)work_object)->player_part()->get_level() == level)
        clear(work_object, g_null_object_repair);
}

void RepairVehicle::own_after_set_up()
{
    find_repair_part();
    repaint_number = (BYTE)get_player_number();
    ScriptedUnit::own_after_set_up();
}

void RepairVehicle::find_repair_part()
{
    for (int i = 0; i < 4; i++) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if ((mount->class_bits() & 0x202) == 0x202) {
            hold(repair_part, mount);
            return;
        }
        mount = mount->child(i);
        if (mount && (mount->class_bits() & 0x202) == 0x202) {
            hold(repair_part, mount);
            return;
        }
    }
}

void RepairVehicle::own_set_cursors(CursorTable *cursors)
{
    Vehicle::own_set_cursors(cursors);
    if (repair_part->can_repair_units()) {
        cursors->cursors.cursor_by_target[8] = 11;
        cursors->cursors.cursor_by_target[9] = 11;
        cursors->cursors.cursor_by_target[10] = 11;
        cursors->cursors.cursor_by_target[11] = 11;
    }
    if (repair_part->can_capture_disabled_vehicles()) {
        cursors->cursors.cursor_by_target[18] = 12;
        cursors->cursors.cursor_by_target[19] = 12;
        cursors->cursors.cursor_by_target[20] = 12;
        cursors->cursors.cursor_by_target[21] = 12;
        cursors->cursors.cursor_by_target[14] = 12;
        cursors->cursors.cursor_by_target[15] = 12;
    }
    if (repair_part->can_capture_disabled_buildings()) {
        cursors->cursors.cursor_by_target[27] = 12;
        cursors->cursors.cursor_by_target[25] = 12;
    }
    if (repair_part->can_repair_buildings()) {
        cursors->cursors.cursor_by_target[23] = 11;
        cursors->cursors.cursor_by_target[30] = 11;
        cursors->cursors.cursor_by_target[31] = 11;
        cursors->cursors.cursor_by_target[34] = 11;
        cursors->cursors.cursor_by_target[36] = 11;
        cursors->cursors.cursor_by_target[38] = 11;
        cursors->cursors.cursor_by_target[40] = 11;
        cursors->cursors.cursor_by_target[42] = 11;
        cursors->cursors.cursor_by_target[44] = 11;
        cursors->cursors.cursor_by_target[46] = 11;
        cursors->cursors.cursor_by_target[48] = 11;
        cursors->cursors.cursor_by_target[50] = 11;
        cursors->cursors.cursor_by_target[52] = 11;
    }
    if (repair_part->can_capture_vehicles()) {
        cursors->cursors.cursor_by_target[16] = 12;
        cursors->cursors.cursor_by_target[17] = 12;
        cursors->cursors.cursor_by_target[12] = 12;
        cursors->cursors.cursor_by_target[13] = 12;
    }
    if (repair_part->can_capture_buildings()) {
        cursors->cursors.cursor_by_target[26] = 12;
        cursors->cursors.cursor_by_target[24] = 12;
    }
}

void RepairVehicle::own_change_player(PlayerPart *part, int given)
{
    PlayerPart *own = player_part();
    if (!own->is_friend(part))
        end_work(1);
    Vehicle::own_change_player(part, given);
}

// A record's name put together: UTF-16, whatever src/production.h says of it yet
static __forceinline WideText *name_of(WideText *out, const ProductionRecord *record)
{
    return name_of_record(out, record);
}

// The object made what its player could build now; if its name was the one put
// together of what it was, it's put together again
__forceinline void RepairVehicle::better(CActive *object)
{
    ProductionRecord before;
    before.construct_from_unit(object);
    if (abilities & 2)
        ((CActive *)work_object)->become_better_kind();
    if (abilities & 4)
        ((CActive *)work_object)->buy_better_shield();
    if (abilities & 1)
        ((CActive *)work_object)->improve_weapons();
    if (abilities & 3 && (work_object->class_bits() & 0x400101) == 0x400101) {
        const WCHAR *text = ((ScriptedUnit *)work_object)->unit_name.buffer->text;
        WideText name;
        const WideText *made = name_of(&name, &before);
        int same = made->is(text);
        name.release();
        if (same) {
            ScriptedUnit *unit = (ScriptedUnit *)work_object;
            ProductionRecord now;
            WideText now_name;
            share(unit->unit_name, *name_of(&now_name, now.construct_from_unit(unit)));
            now_name.release();
            now.destruct_called();
        }
    }
    clear(work_object, g_null_object_repair);
    before.destruct_called();
}

// Whether the object it works on is still there, with a player and in its level
static __forceinline int has_object(RepairVehicle *vehicle)
{
    CActive *object = (CActive *)vehicle->work_object;
    if (!object || !(object->flags & FLAG_EXISTS) || !(object->flags & FLAG_ON_MAP) || !object->player_part())
        return 0;
    CActive *same = (CActive *)vehicle->work_object;
    Level *level = vehicle->player_part()->get_level();
    return same->player_part()->get_level() == level;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// Whether it's disabled or damaged
static __forceinline int needs_repair(CActive *object)
{
    return object->flags & FLAG_DISABLED || object->hit_points < object->max_hp();
}

// Whether a position is still in the tile it works on
static __forceinline int in_tile(const Position &position, const Position &tile)
{
    return tile.x == position.x >> 8 && tile.y == position.y >> 8
        && tile.z == position.z >> 13;
}

// Whether it can work on an object from where it is
__forceinline int RepairVehicle::reaches(CActive *object)
{
    return (!object->is_wall() || object->is_flier_down())
        && object->distance_to_footprint(tile_x(), tile_y(), layer());
}

// Whether its part can capture an object: a disabled one, or with two others of
// the part's values one that isn't
__forceinline int RepairVehicle::captures(CActive *object)
{
    if (object->flags & FLAG_DISABLED)
        return is_vehicle(object) && repair_part->can_capture_disabled_vehicles()
            || is_building(object) && repair_part->can_capture_disabled_buildings();
    return is_vehicle(object) && repair_part->can_capture_vehicles()
        || is_building(object) && repair_part->can_capture_buildings();
}

// The object moved: followed (is_in_reach) if it can be worked on from here,
// or let go of
static __forceinline void follow(RepairVehicle *vehicle, CActive *object)
{
    if (vehicle->reaches(object)) {
        vehicle->is_in_reach = 1;
    } else {
        clear(vehicle->work_object, g_null_object_repair);
        vehicle->is_in_reach = 0;
    }
}

// The part's animation, by what it does, run back
__forceinline void RepairVehicle::draw_in()
{
    if (current_work == WORK_REPAIR || current_work == WORK_BETTER)
        repair_part->start_animation();
    else if (current_work == WORK_CAPTURE)
        repair_part->show_drawing_in_from_capture();
    else
        repair_part->show_drawing_in_from_paint();
}

static __forceinline void end_action(RepairVehicle *vehicle)
{
    vehicle->set_gives_way(1);
    vehicle->set_action_state(REPAIRER_IDLE);
}

// How many frames one of the part's animations has
static __forceinline int frames_of(RepairVehicle *vehicle, int first)
{
    return vehicle->repair_part->entry_values[first + 1] - vehicle->repair_part->entry_values[first];
}

// The object's script is told (its event 5), with a number of ticks: by what
// it's made of, about how long this step of the work takes
static __forceinline void tell_object(RepairVehicle *vehicle, int ticks)
{
    ((CActive *)vehicle->work_object)->tell_served(ticks);
}

// Where the object is, and the turn there: its own, unless its part can turn
// that far
static __forceinline void begin_work(RepairVehicle *vehicle)
{
    if (!has_object(vehicle)) {
        clear(vehicle->work_object, g_null_object_repair);
        vehicle->current_work = WORK_NONE;
        vehicle->repair_part->turn_back();
        end_action(vehicle);
        return;
    }
    if (vehicle->current_work == WORK_REPAIR || vehicle->current_work == WORK_BETTER)
        tell_object(vehicle, frames_of(vehicle, FRAMES_OUT) * 2 + 40);
    else if (vehicle->current_work == WORK_PAINT)
        tell_object(vehicle, frames_of(vehicle, PAINT_FRAMES_OUT) * 2 + 40);
    Position position(0, 0, 0);
    position.assign(&((CActive *)vehicle->work_object)->position);
    vehicle->work_tile.x = position.x >> 8;
    vehicle->work_tile.y = position.y >> 8;
    vehicle->work_tile.z = position.z >> 13;
    vehicle->work_angle = ((CActive *)vehicle->work_object)
        ->direction_from(vehicle->tile_x(), vehicle->tile_y(), vehicle->layer());
    if (vehicle->repair_part->can_turn_to(vehicle->work_angle)) {
        vehicle->set_action_state(REPAIRER_TURN_PART);
        return;
    }
    vehicle->start_turn_to(vehicle->work_angle - vehicle->repair_part->wanted_heading & 0xe0);
    vehicle->set_action_state(REPAIRER_TURN);
}

static __forceinline void turn_part(RepairVehicle *vehicle)
{
    if (!vehicle->repair_part->turn_to(vehicle->work_angle)) {
        vehicle->set_action_state(REPAIRER_TURN_PART);
        return;
    }
    if (vehicle->current_work == WORK_REPAIR || vehicle->current_work == WORK_BETTER)
        vehicle->repair_part->show_reaching_out();
    else if (vehicle->current_work == WORK_CAPTURE)
        vehicle->repair_part->show_reaching_to_capture();
    else
        vehicle->repair_part->show_reaching_to_paint();
    vehicle->set_action_state(REPAIRER_REACH_OUT);
}

static __forceinline void begin_repair(RepairVehicle *vehicle)
{
    if (vehicle->work_object)
        tell_object(vehicle, frames_of(vehicle, FRAMES_WORK) + 10);
    vehicle->repair_part->show_repairing();
    vehicle->work_ticks = (short)vehicle->repair_part->entry_values[REPAIR_TIME];
    vehicle->is_in_reach = 0;
    vehicle->set_action_state(REPAIRER_REPAIR);
}

// A part that can capture what isn't disabled takes another time for it
static __forceinline void begin_capture(RepairVehicle *vehicle)
{
    vehicle->repair_part->show_capturing();
    if (vehicle->work_object && !(vehicle->work_object->flags >> 3 & 1)
        && (vehicle->repair_part->can_capture_buildings() || vehicle->repair_part->can_capture_vehicles()))
        vehicle->work_ticks = (short)(is_building(vehicle->work_object)
            ? vehicle->repair_part->entry_values[CAPTURE_WORKING_BUILDING_TIME]
            : vehicle->repair_part->entry_values[CAPTURE_WORKING_TIME]);
    else
        vehicle->work_ticks = (short)(is_building(vehicle->work_object)
            ? vehicle->repair_part->entry_values[CAPTURE_BUILDING_TIME]
            : vehicle->repair_part->entry_values[CAPTURE_TIME]);
    vehicle->set_action_state(REPAIRER_CAPTURE);
}

static __forceinline void begin_painting(RepairVehicle *vehicle)
{
    int time = vehicle->work_object && is_building(vehicle->work_object)
        ? vehicle->repair_part->entry_values[PAINT_BUILDING_TIME]
        : vehicle->repair_part->entry_values[PAINT_TIME];
    if (vehicle->work_object)
        tell_object(vehicle, time + magnitude(frames_of(vehicle, PAINT_FRAMES_IN)));
    vehicle->repair_part->show_painting();
    vehicle->work_ticks = (short)time;
    vehicle->is_in_reach = 0;
    vehicle->set_action_state(REPAIRER_PAINT);
}

static __forceinline void begin_bettering(RepairVehicle *vehicle)
{
    if (vehicle->work_object)
        tell_object(vehicle, vehicle->repair_part->entry_values[BETTER_TIME]
                                 + magnitude(frames_of(vehicle, FRAMES_IN)));
    vehicle->repair_part->show_repairing();
    vehicle->work_ticks = (short)vehicle->repair_part->entry_values[BETTER_TIME];
    vehicle->is_in_reach = 0;
    vehicle->set_action_state(REPAIRER_BETTER);
}

// Every so many ticks some of its hit points, until it needs no more
static __forceinline void repair_object(RepairVehicle *vehicle)
{
    if (vehicle->is_in_reach || --vehicle->work_ticks > 0)
        return;
    vehicle->work_ticks = (short)vehicle->repair_part->entry_values[REPAIR_TIME];
    if (!has_object(vehicle) || !needs_repair((CActive *)vehicle->work_object)) {
        clear(vehicle->work_object, g_null_object_repair);
        return;
    }
    CActive *object = (CActive *)vehicle->work_object;
    if (!in_tile(object->position, vehicle->work_tile)) {
        follow(vehicle, object);
        return;
    }
    vehicle->every_other_repair = !vehicle->every_other_repair;
    if (object->repair_by((WORD)vehicle->repair_part->entry_values[REPAIR_AMOUNT],
                          vehicle->repair_part->entry_values[REPAIR_AMOUNT_2], vehicle->every_other_repair))
        clear(vehicle->work_object, g_null_object_repair);
}

static __forceinline void capture_object(RepairVehicle *vehicle)
{
    if (!has_object(vehicle)) {
        clear(vehicle->work_object, g_null_object_repair);
        return;
    }
    CActive *object = (CActive *)vehicle->work_object;
    if (!(object->flags & FLAG_DISABLED) && !vehicle->repair_part->can_capture_vehicles()
        && !vehicle->repair_part->can_capture_buildings()) {
        clear(vehicle->work_object, g_null_object_repair);
    } else if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
    } else {
        object->ChangePlayer(vehicle->player_part(), 0);
        if (vehicle->work_object->flags & FLAG_DISABLED)
            ((CActive *)vehicle->work_object)->restore_electronics();
        clear(vehicle->work_object, g_null_object_repair);
    }
}

// A tick of a work that's done all at once at its end: whether that's now
static __forceinline int is_due(RepairVehicle *vehicle)
{
    if (vehicle->is_in_reach)
        return 0;
    if (!has_object(vehicle)) {
        clear(vehicle->work_object, g_null_object_repair);
        return 0;
    }
    CActive *object = (CActive *)vehicle->work_object;
    if (!in_tile(object->position, vehicle->work_tile)) {
        follow(vehicle, object);
        return 0;
    }
    if (vehicle->work_ticks > 0) {
        vehicle->work_ticks--;
        return 0;
    }
    return 1;
}

static __forceinline void paint_object(RepairVehicle *vehicle)
{
    ((CActive *)vehicle->work_object)->paint_as(vehicle->work_paint_number);
    clear(vehicle->work_object, g_null_object_repair);
}

// The end of the part's animation: once more while there's work, else in
// again, and if the object has moved, after it. STATE is REPAIRER_REPAIR,
// _PAINT or _BETTER
static __forceinline void work_on(RepairVehicle *vehicle, int state)
{
    if (vehicle->repair_part->show_next_frame())
        return;
    if (vehicle->work_object && !vehicle->is_in_reach) {
        if (state == REPAIRER_PAINT)
            vehicle->repair_part->show_painting();
        else
            vehicle->repair_part->show_repairing();
        if (state == REPAIRER_REPAIR)
            tell_object(vehicle, frames_of(vehicle, FRAMES_WORK) + 10);
        vehicle->set_action_state(state);
        return;
    }
    if (state == REPAIRER_PAINT)
        vehicle->repair_part->show_drawing_in_from_paint();
    else
        vehicle->repair_part->start_animation();
    if (!vehicle->work_object) {
        vehicle->set_action_state(REPAIRER_DRAW_IN);
        return;
    }
    tell_object(vehicle, magnitude(frames_of(vehicle, state == REPAIRER_PAINT ? PAINT_FRAMES_IN : FRAMES_IN)) * 2);
    vehicle->set_action_state(REPAIRER_DRAW_IN_THEN_BEGIN);
}

static __forceinline void work_on_capture(RepairVehicle *vehicle)
{
    if (vehicle->repair_part->show_next_frame())
        return;
    if (vehicle->work_object) {
        vehicle->repair_part->show_capturing();
        vehicle->set_action_state(REPAIRER_CAPTURE);
    } else {
        vehicle->repair_part->show_drawing_in_from_capture();
        vehicle->set_action_state(REPAIRER_DRAW_IN);
    }
}

int RepairVehicle::advance_repairer()
{
    if (own_carry_out_action())
        return 1;
    switch (action_state) {
    case REPAIRER_BEGIN:
        begin_work(this);
        return 1;
    case REPAIRER_TURN:
    case REPAIRER_END_TURN:
        if (tick_move())
            return 1;
        // Looked up again: the end of the turn may have changed it
        if (action_state == REPAIRER_TURN)
            set_action_state(REPAIRER_TURN_PART);
        else
            end_action(this);
        return 1;
    case REPAIRER_TURN_PART:
        turn_part(this);
        return 1;
    case REPAIRER_REACH_OUT:
        if (repair_part->show_next_frame())
            return 1;
        if (current_work == WORK_REPAIR)
            begin_repair(this);
        else if (current_work == WORK_CAPTURE)
            begin_capture(this);
        else if (current_work == WORK_PAINT)
            begin_painting(this);
        else
            begin_bettering(this);
        return 1;

    case REPAIRER_REPAIR:
        ::repair_object(this);
        work_on(this, REPAIRER_REPAIR);
        return 1;
    case REPAIRER_CAPTURE:
        ::capture_object(this);
        work_on_capture(this);
        return 1;
    case REPAIRER_PAINT:
        if (is_due(this))
            ::paint_object(this);
        work_on(this, REPAIRER_PAINT);
        return 1;
    case REPAIRER_BETTER:
        if (is_due(this))
            better((CActive *)work_object);
        work_on(this, REPAIRER_BETTER);
        return 1;

    case REPAIRER_DRAW_IN:
    case REPAIRER_DRAW_IN_THEN_BEGIN:
        if (repair_part->show_next_frame())
            return 1;
        repair_part->turn_back();
        // Looked up again, as above
        if (action_state == REPAIRER_DRAW_IN)
            end_action(this);
        else
            set_action_state(REPAIRER_BEGIN);
        return 1;

    case REPAIRER_END:
        end_action(this);
        return 1;
    }
    return 0;
}

void RepairVehicle::own_take_up_action()
{
    int action = asked_action.action;
    if (action >= 19 && action <= 22) {
        if (action_state == REPAIRER_IDLE || action_state > REPAIRER_BEGIN - 1 && action_state <= REPAIRER_END)
            take_up_work();
        else
            Vehicle::own_take_up_action();
    } else {
        if (action_state >= REPAIRER_BEGIN && action_state <= REPAIRER_END)
            end_work(0);
        else
            Vehicle::own_take_up_action();
    }
}

// Taken up on an object: its part drawn in first if it's out
__forceinline void RepairVehicle::take_up(CountedObject *object, BYTE what)
{
    set_gives_way(0);
    if (is_out()) {
        draw_in();
        set_state(REPAIRER_DRAW_IN_THEN_BEGIN);
    } else {
        set_state(REPAIRER_BEGIN);
    }
    hold(work_object, object);
    current_work = what;
}

// Or not: what it did ends
__forceinline void RepairVehicle::refuse()
{
    repair_part->turn_back();
    if (is_out()) {
        draw_in();
        set_gives_way(0);
        set_state(REPAIRER_DRAW_IN);
    } else {
        set_gives_way(1);
        set_state(REPAIRER_IDLE);
    }
    current_work = WORK_NONE;
}

void RepairVehicle::take_up_work()
{
    UnitAction action;
    start(action.action_object.object, 0);
    action.copy(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_repair);
    CActive *&object = (CActive *&)action.action_object.object;
    BYTE what = 0;
    switch (action.action) {
    case 19:
        if (object && IS_A(object, OBJECT_ACTIVE) && object != this
            && player_part()->is_friend(object->player_part())
            && needs_repair(object)
            && (is_building(object) && repair_part->can_repair_buildings()
                || repair_part->can_repair_units())
            && reaches(object))
            what = WORK_REPAIR;
        break;
    case 20:
        if (object && IS_A(object, OBJECT_ACTIVE) && object != this
            && (player_part()->is_enemy(object->player_part())
                || player_part()->is_neutral(object->player_part()))
            && captures(object)
            && reaches(object))
            what = WORK_CAPTURE;
        break;
    case 21:
        if (object && IS_A(object, OBJECT_ACTIVE) && object != this
            && player_part()->is_friend(object->player_part())
            && repair_part->can_paint() && action.value < player_count()
            && reaches(object))
            what = WORK_PAINT;
        break;
    case 22:
        if (object && can_improve_object(object) && reaches(object))
            what = WORK_BETTER;
        break;
    default:
        release(action.action_object.object);
        return;
    }
    if (what) {
        take_up(object, what);
        if (what == WORK_PAINT)
            work_paint_number = (BYTE)action.value;
    } else {
        refuse();
    }
    release(action.action_object.object);
}

void RepairVehicle::end_work(int done)
{
    repair_part->turn_back();
    switch (action_state) {
    case REPAIRER_BEGIN:
    case REPAIRER_TURN_PART:
        set_state(REPAIRER_END);
        break;
    case REPAIRER_TURN:
        set_state(REPAIRER_END_TURN);
        break;
    case REPAIRER_REACH_OUT:
    case REPAIRER_REPAIR:
    case REPAIRER_CAPTURE:
    case REPAIRER_PAINT:
    case REPAIRER_BETTER:
        if (current_work == WORK_REPAIR || current_work == WORK_BETTER)
            repair_part->start_animation();
        else if (current_work == WORK_CAPTURE)
            repair_part->show_drawing_in_from_capture();
        else
            repair_part->show_drawing_in_from_paint();
    case REPAIRER_DRAW_IN_THEN_BEGIN:
        set_state(REPAIRER_DRAW_IN);
        break;
    }
    if (done)
        current_work = WORK_NONE;
}

void RepairVehicle::own_stop_action()
{
    Vehicle::own_stop_action();
    end_work(1);
    clear(work_object, g_null_object_repair);
}

// --- what the scripts ask ---------------------------------------------------

void RepairVehicle::own_repair_object(CountedObject *object)
{
    ask_for_action_on(19, object);
}

void RepairVehicle::own_capture_object(CountedObject *object)
{
    ask_for_action_on(20, object);
}

void RepairVehicle::own_paint_object(CountedObject *object, WORD color)
{
    ask_for_action_on_with(21, object, color);
}

void RepairVehicle::own_improve_object(CountedObject *object)
{
    ask_for_action_on(22, object);
}

int RepairVehicle::own_is_repairing()
{
    return current_work == WORK_REPAIR && (is_working() || action_state == REPAIRER_REPAIR || is_ending());
}

int RepairVehicle::own_is_capturing()
{
    return current_work == WORK_CAPTURE && (is_working() || action_state == REPAIRER_CAPTURE || is_ending());
}

int RepairVehicle::own_is_painting()
{
    return current_work == WORK_PAINT && (is_working() || action_state == REPAIRER_PAINT || is_ending());
}

int RepairVehicle::own_is_improving()
{
    return current_work == WORK_BETTER && (is_working() || action_state == REPAIRER_BETTER || is_ending());
}

int RepairVehicle::own_can_repair_units()
{
    return repair_part->can_repair_units();
}

int RepairVehicle::own_can_repair_buildings()
{
    return repair_part->can_repair_buildings();
}

int RepairVehicle::own_can_capture_disabled_vehicles()
{
    return repair_part->can_capture_disabled_vehicles();
}

int RepairVehicle::own_can_capture_disabled_buildings()
{
    return repair_part->can_capture_disabled_buildings();
}

int RepairVehicle::own_can_paint()
{
    return repair_part->can_paint();
}

int RepairVehicle::own_can_improve()
{
    return repair_part->entry_values[0x4c / 4] & 0x20;
}

int RepairVehicle::own_can_repair_object(CActive *object)
{
    if (!object || !is_there(object))
        return 0;
    PlayerPart *part = object->player_part();
    if (!player_part()->is_friend(part))
        return 0;
    if (object == this)
        return 0;
    if (!(object->flags & FLAG_DISABLED) && object->hit_points >= object->max_hp())
        return 0;
    if (is_building(object) && repair_part->can_repair_buildings()
        || repair_part->can_repair_units())
        return 1;
    return 0;
}

int RepairVehicle::own_can_capture_object(CActive *object)
{
    if (!object || !is_there(object))
        return 0;
    PlayerPart *part = object->player_part();
    if (!player_part()->is_enemy(part)) {
        part = object->player_part();
        if (!player_part()->is_neutral(part))
            return 0;
    }
    if (object == this)
        return 0;
    if (captures(object))
        return 1;
    return 0;
}

int RepairVehicle::own_can_paint_object(CActive *object)
{
    if (!object || !is_there(object))
        return 0;
    PlayerPart *part = object->player_part();
    if (!player_part()->is_friend(part))
        return 0;
    if (object != this && repair_part->can_paint())
        return 1;
    return 0;
}

int RepairVehicle::own_can_improve_object(CActive *object)
{
    if (!(repair_part->entry_values[0x4c / 4] & 0x20) || !object || !is_there(object))
        return 0;
    WORD player = player_part()->player->player_bit;
    if (player != object->player_part()->player->player_bit)
        return 0;
    if (object == this)
        return 0;
    if (abilities & 1 && object->has_better_weapon()
        || abilities & 2 && object->has_better_kind()
        || abilities & 4 && object->find_better_shield())
        return 1;
    return 0;
}

int RepairVehicle::own_reaches_object(CActive *object)
{
    if (object && (!object->is_wall() || object->is_flier_down()))
        return object->distance_to_footprint(tile_x(), tile_y(), layer());
    return 0;
}

int RepairVehicle::own_reaches_object_from(CActive *object, int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (!object || object->is_wall() && !object->is_flier_down())
        return 0;
    return object->distance_to_footprint(x, y, z);
}

int RepairVehicle::own_repair_place_x(CActive *object)
{
    if (object) {
        int a, b, c, d;
        if (is_building(object))
            ((Building *)object)->door_points(high_byte(object->position.x),
                high_byte(object->position.y), object->heading, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (!object->find_tile_beside_but(&position, entry_values[0x98 / 4] >> 3 & 7, a, b, c, d,
                                          &g_repair_tile)) {
            g_repair_tile.copy(object->position);
            g_repair_tile.x = g_repair_tile.x >> 8;
            g_repair_tile.y = g_repair_tile.y >> 8;
            g_repair_tile.z = g_repair_tile.z >> 13;
        }
    } else {
        g_repair_tile.x = tile_x();
        g_repair_tile.y = tile_y();
        g_repair_tile.z = layer();
    }
    return g_repair_tile.x;
}

int RepairVehicle::own_repair_place_y(CActive *object)
{
    return g_repair_tile.y;
}

int RepairVehicle::own_repair_place_layer(CActive *object)
{
    return (WORD)g_repair_tile.z;
}

int RepairVehicle::own_set_paint_number(int color)
{
    if (!repair_part->can_paint() || color >= player_count())
        return 0;
    repaint_number = (BYTE)color;
    return 1;
}

void RepairVehicle::own_set_improves_weapons(int off)
{
    if (!off)
        abilities |= 1;
    else
        abilities &= ~1;
}

void RepairVehicle::own_set_improves_chassis(int off)
{
    if (!off)
        abilities |= 2;
    else
        abilities &= ~2;
}

void RepairVehicle::own_set_improves_shield(int off)
{
    if (!off)
        abilities |= 4;
    else
        abilities &= ~4;
}
