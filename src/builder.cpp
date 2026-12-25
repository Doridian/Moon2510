// The vehicles that build (BuilderVehicle, src/builder.h): what a script
// asks of them, their list of points and the frames they're drawn in. The
// tick of their work is in src/builderwork.cpp, what a tick does to the map in
// src/bridgework.cpp, the corners of the ground in src/builderground.cpp, and
// how bridges and tunnels are laid out in src/ways.cpp.
#include <windows.h>
#include "builder.h"
#include "points.h"
#include "building.h"
#include "buildingkind.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "transport.h"
#include "objectkind.h"
#include "unitactions.h"
#include "unitvalues.h"
#include "builderwork.h"

// The null object the builders store in a slot they clear: 0, in .rdata
static CountedObject *const g_null_object_builder = 0;

// By tile: its ground and what stands on it (src/vehicle.cpp), and a byte
// that's 'A' where a tunnel can't be dug
extern "C" DWORD g_tiles[256][256];
extern "C" BYTE g_tunnel_tile_looks[256][256];

// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall is_access_tile_of_any(int x, int y, int layer, const RECT *edges);
// Room for an effect, from its pool
extern "C" void *__stdcall allocate_puff_source(unsigned size);

// Whether a point is one a work can be done at, and the points of a list
extern "C" int __stdcall can_do_work_at(int work, int x, int y, int layer,
                                        const Position *position, const RECT *edges, int own,
                                        int any);
extern "C" int __stdcall drop_bad_points(int work, PositionArray *list, const Position *last,
                                         const Position *position, const RECT *edges, int own,
                                         int any);
extern "C" void __stdcall plan_work_line(int work, PositionArray *list, PositionArgument from,
                                         PositionArgument to, const Position *position,
                                         const RECT *edges, int own);

// --- the parts of its functions they have inline ----------------------------

// The works by the points they take: along a list on the surface; the two
// that change a tile at a time, by its corners; and those in the tunnels.
// Inline functions compile to other code.
#define ON_SURFACE (work == BUILDS_WALL || work == BUILDS_DITCH || work == BUILDS_FLAT_GROUND || work == BUILDS_GROUND_4)
#define ON_TILES (work == BUILDS_WIDE_BRIDGE || work == BUILDS_NARROW_BRIDGE)
#define IN_TUNNELS (work == BUILDS_WIDE_TUNNEL || work == BUILDS_NARROW_TUNNEL)

static __forceinline ParameterValue *values_of(int entry)
{
    return g_parameters.groups.elements[entry >> 16].entry((WORD)entry)->values;
}

static __forceinline void end_effect(PuffSource *&slot)
{
    if (slot)
        slot->end_with_last_puff();
    clear(slot, g_null_object_builder);
}

static __forceinline void end_effects(BuilderVehicle *builder)
{
    end_effect(builder->work_effects[0]);
    end_effect(builder->work_effects[1]);
}

// A frame of one of its mesh's four animations
static inline void set_frame(MapObject *object, int animation, int frame)
{
    if (frame < object->mesh->frames(animation))
        object->animation_frames[animation] = (BYTE)frame;
}

// MFC's RemoveAt for the first of the points
static __forceinline void remove_first(PositionArray *list)
{
    int move = list->count - 1;
    if (move)
        memcpy(list->elements, list->elements + 1, move * sizeof *list->elements);
    list->count--;
}

// MFC's Add
static __forceinline void add(PositionArray *list, const Position &point)
{
    int index = list->count;
    list->set_size_called(index + 1, -1, 1);
    list->elements[index].copy(point);
}

// Whether it's in the state of the actions 0x19 and 0x1a
static __forceinline int is_working(const BuilderVehicle *builder)
{
    return builder->action_state == BUILDER_BEGINS || builder->action_state == BUILDER_WAITS
        || builder->action_state == BUILDER_WORKS
        || builder->action_state == BUILDER_ENDS || builder->action_state == BUILDER_ENDS_TO_GO_ON;
}

// --- its second array -------------------------------------------------------

int GroundPointArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        CornerHeight element;
        read_value(stream, element.x);
        read_value(stream, element.y);
        read_value(stream, element.corner_kind);
        read_value(stream, element.step);
        read_value(stream, element.to_rise);
        read_value(stream, element.risen);
        read_value(stream, element.wanted_height);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index] = element;
    }
    return 1;
}

int GroundPointArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        CornerHeight &element = elements[i];
        write_value(stream, element.x);
        write_value(stream, element.y);
        write_value(stream, element.corner_kind);
        write_value(stream, element.step);
        write_value(stream, element.to_rise);
        write_value(stream, element.risen);
        write_value(stream, element.wanted_height);
    }
    return 1;
}

void GroundPointArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        if (elements) {
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    } else if (!elements) {
        elements = (CornerHeight *)allocate_cleared(size * sizeof *elements);
        construct_elements(elements, size);
        count = room = size;
    } else if (size <= room) {
        if (size > count)
            construct_elements(&elements[count], size - count);
        count = size;
    } else {
        int step = grow_by;
        if (step == 0) {
            step = count / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < this->room + step ? this->room + step : size;
        CornerHeight *data = (CornerHeight *)allocate_cleared(room * sizeof *data);
        memcpy(data, elements, count * sizeof *data);
        construct_elements(&data[count], size - count);
        deallocate(elements);
        elements = data;
        count = size;
        this->room = room;
    }
}

// --- made, let go of --------------------------------------------------------

int BuilderVehicle::own_make_from_entry(int entry)
{
    if (!Vehicle::own_make_from_entry(entry))
        return 0;
    if (values()->wall_entry != -1
        && (values_of(values()->wall_entry)[0].word & OBJECT_BUILDING) == OBJECT_BUILDING)
        walls_are_buildings = 1;
    else
        walls_are_buildings = 0;
    return 1;
}

void BuilderVehicle::own_release_all()
{
    clear(building_made, g_null_object_builder);
    clear(building_or_site, g_null_object_builder);
    clear(last_wall, g_null_object_builder);
    clear(new_wall, g_null_object_builder);
    end_effects(this);
    Vehicle::own_release_all();
}

static __forceinline void leave(BuilderVehicle *builder, MapObject *&slot,
                                Level *level)
{
    if (slot && slot->player_part() && slot->player_part()->get_level() == level) {
        clear(slot, g_null_object_builder);
        builder->work = BUILDS_NOTHING;
    }
}

void BuilderVehicle::own_leave_level(Level *level)
{
    Vehicle::own_leave_level(level);
    leave(this, building_made, level);
    leave(this, building_or_site, level);
    leave(this, last_wall, level);
    leave(this, new_wall, level);
}

void BuilderVehicle::own_leave_map(int how)
{
    redraw_changed_ground();
    Vehicle::own_leave_map(how);
}

// Its state read. The facing is read twice, as it's written twice.
int BuilderVehicle::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    read_value(stream, work);
    read_object(stream, building_made);
    read_object(stream, building_or_site);
    read_value(stream, building_x);
    read_value(stream, building_y);
    read_value(stream, building_layer);
    read_value(stream, building_direction);
    read_value(stream, work_x);
    read_value(stream, work_y);
    read_value(stream, work_layer);
    read_value(stream, work_heading);
    read_value(stream, animation_frames_left);
    read_value(stream, animation_step);
    read_value(stream, work_ticks);
    read_value(stream, building_direction);
    read_value(stream, walls_are_buildings);
    if (!points.read(stream))
        stream->status = STATUS_MISUSE;
    read_position(stream, last_point);
    read_position(stream, point_before_last);
    if (!corners_to_change.read(stream))
        stream->status = STATUS_MISUSE;
    read_object(stream, last_wall);
    read_object(stream, new_wall);
    read_value(stream, corners_left);
    read_value(stream, level_height);
    read_value(stream, height_step);
    read_value(stream, levels_bridge_start);
    read_value(stream, levels_bridge_end);
    read_value(stream, corner_count);
    read_value(stream, bridge_end_built);
    if (!changed_area.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, point_index);
    read_value(stream, bridge_height);
    read_value(stream, bridge_start_way);
    read_value(stream, bridge_end_way);
    for (int i = 0; i < 2; i++)
        read_object(stream, work_effects[i]);
    return 1;
}

int BuilderVehicle::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    write_value(stream, work);
    stream->write_object(building_made);
    stream->write_object(building_or_site);
    write_value(stream, building_x);
    write_value(stream, building_y);
    write_value(stream, building_layer);
    write_value(stream, building_direction);
    write_value(stream, work_x);
    write_value(stream, work_y);
    write_value(stream, work_layer);
    write_value(stream, work_heading);
    write_value(stream, animation_frames_left);
    write_value(stream, animation_step);
    write_value(stream, work_ticks);
    write_value(stream, building_direction);
    write_value(stream, walls_are_buildings);
    if (!points.write(stream))
        stream->status = STATUS_MISUSE;
    write_position(stream, last_point);
    write_position(stream, point_before_last);
    if (!corners_to_change.write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(last_wall);
    stream->write_object(new_wall);
    write_value(stream, corners_left);
    write_value(stream, level_height);
    write_value(stream, height_step);
    write_value(stream, levels_bridge_start);
    write_value(stream, levels_bridge_end);
    write_value(stream, corner_count);
    write_value(stream, bridge_end_built);
    if (!changed_area.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, point_index);
    write_value(stream, bridge_height);
    write_value(stream, bridge_start_way);
    write_value(stream, bridge_end_way);
    for (int i = 0; i < 2; i++)
        stream->write_object(work_effects[i]);
    return 1;
}

void BuilderVehicle::own_set_cursors(CursorTable *cursors)
{
    Vehicle::own_set_cursors(cursors);
}

// Given to a player whose number isn't among its last one's friends, it
// forgets its work
void BuilderVehicle::own_change_player(PlayerPart *part, int given)
{
    PlayerPart *own = player_part();
    if (!own->is_friend(part))
        stop_work(1);
    Vehicle::own_change_player(part, given);
}

void BuilderVehicle::own_disable()
{
    Vehicle::own_disable();
    end_effects(this);
}

void BuilderVehicle::own_end_disabling()
{
    CActive::end_disabling();
    if (action_state == BUILDER_WORKS
        && (work == BUILDS_DITCH || work == BUILDS_FLAT_GROUND || work == BUILDS_WIDE_TUNNEL
            || work == BUILDS_NARROW_TUNNEL || work == BUILDS_GROUND_4))
        make_work_effects();
}

// Whether it has ground to put right when its work ends: not with a building,
// a wall, or a bridge but for the ground at its ends
#define CHANGES_GROUND                                                                            \
    (!(work == BUILDS_BUILDING || work == BUILDS_WALL                                             \
       || (work == BUILDS_WIDE_BRIDGE || work == BUILDS_NARROW_BRIDGE) && !levels_bridge_start && !levels_bridge_end))

// --- its action -------------------------------------------------------------

void BuilderVehicle::own_take_up_action()
{
    int action = asked_action.action;
    if (action >= ACTION_BUILD && action <= ACTION_WORK_GROUND) {
        if (action_state == VEHICLE_IDLE || action_state > BUILDER_LOOKS - 1
            && action_state <= BUILDER_STOPS)
            take_up_building();
        else
            Vehicle::own_take_up_action();
    } else {
        if (action_state >= BUILDER_LOOKS && action_state <= BUILDER_STOPS)
            stop_work(0);
        else
            Vehicle::own_take_up_action();
    }
}

// The two actions, taken up while it's at rest or at work already: over to
// the next step if it's where it can work from, on its way if not
void BuilderVehicle::take_up_building()
{
    UnitAction action;
    action.action_object.object = 0;
    action.copy(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_builder);
    switch (action.action) {
    case ACTION_WORK_GROUND:
        if (work >= BUILDS_WALL && work <= BUILDS_GROUND_4 && has_work_points()
            && is_next_to_work_point(tile_x(), tile_y(), layer())) {
            set_gives_way(0);
            if (!is_working(this)) {
                set_state(BUILDER_LOOKS);
            } else {
                redraw_changed_ground();
                if (CHANGES_GROUND)
                    make_sounds_once(1);
                end_work();
                if (sounds_made & SOUND_WORKS)
                    end_sounds(SOUND_WORKS);
                set_state(BUILDER_ENDS_TO_GO_ON);
            }
        } else if (!is_working(this)) {
            set_gives_way(1);
            set_state(VEHICLE_IDLE);
        } else {
            redraw_changed_ground();
            if (CHANGES_GROUND)
                make_sounds_once(1);
            end_work();
            set_gives_way(0);
            if (sounds_made & SOUND_WORKS)
                end_sounds(SOUND_WORKS);
            set_state(BUILDER_ENDS);
        }
        break;
    case ACTION_BUILD:
        if (work == BUILDS_BUILDING) {
            int z = layer();
            int y = tile_y();
            int x = tile_x();
            if (building_or_site
                && ((PlacedObject *)building_or_site)->is_beside_at(building_x, building_y, building_layer,
                                                                    building_direction, x, y, z)) {
                set_gives_way(0);
                if (!is_working(this)) {
                    set_state(BUILDER_LOOKS);
                } else {
                    redraw_changed_ground();
                    end_work();
                    if (sounds_made & SOUND_WORKS)
                        end_sounds(SOUND_WORKS);
                    set_state(BUILDER_ENDS_TO_GO_ON);
                }
            } else if (!is_working(this)) {
                set_gives_way(1);
                set_state(VEHICLE_IDLE);
            } else {
                redraw_changed_ground();
                end_work();
                if (sounds_made & SOUND_WORKS)
                    end_sounds(SOUND_WORKS);
                set_gives_way(0);
                set_state(BUILDER_ENDS);
            }
        } else if (!is_working(this)) {
            set_gives_way(1);
            set_state(VEHICLE_IDLE);
        } else {
            redraw_changed_ground();
            end_work();
            if (sounds_made & SOUND_WORKS)
                end_sounds(SOUND_WORKS);
            set_gives_way(0);
            set_state(BUILDER_ENDS);
        }
        break;
    }
    let_go(action.action_object.object);
}

void BuilderVehicle::stop_work(int all)
{
    switch (action_state) {
    case BUILDER_LOOKS:
        set_state(BUILDER_STOPS);
        break;
    case BUILDER_TURNS:
        set_state(BUILDER_TURNS_AND_STOPS);
        break;
    case BUILDER_BEGINS:
    case BUILDER_WAITS:
    case BUILDER_WORKS:
        redraw_changed_ground();
        if (CHANGES_GROUND)
            make_sounds_once(1);
        end_work();
        if (sounds_made & SOUND_WORKS)
            end_sounds(SOUND_WORKS);
        set_state(BUILDER_ENDS);
        break;
    case BUILDER_ENDS_TO_GO_ON:
        if (sounds_made & SOUND_WORKS)
            end_sounds(SOUND_WORKS);
        set_state(BUILDER_ENDS);
        break;
    }
    end_effects(this);
    if (all) {
        work = BUILDS_NOTHING;
        clear(building_made, g_null_object_builder);
        clear(building_or_site, g_null_object_builder);
        points.set_size_called(0, -1, 1);
        last_point.z = 0;
        point_before_last.z = 0;
        clear(last_wall, g_null_object_builder);
        clear(new_wall, g_null_object_builder);
        point_index = -1;
        work_ticks = -1;
        levels_bridge_start = 0;
        levels_bridge_end = 0;
    }
}

void BuilderVehicle::own_stop_action()
{
    Vehicle::own_stop_action();
    stop_work(1);
}

// The first frame of a pair, and how many there are to the last
#define PLAY(first, last)                                                                         \
    set_frame(this, 2, values()->first);                                                          \
    animation_frames_left = values()->last - values()->first;                                     \
    animation_step = 1

void BuilderVehicle::show_work_beginning()
{
    switch (work) {
    case BUILDS_BUILDING:
    case BUILDS_WALL:
        PLAY(build_begin_first, build_begin_last);
        break;
    case BUILDS_WIDE_BRIDGE:
    case BUILDS_NARROW_BRIDGE:
        if (!levels_bridge_start && !levels_bridge_end) {
            PLAY(build_begin_first, build_begin_last);
        } else {
            PLAY(ground_begin_first, ground_begin_last);
        }
        break;
    case BUILDS_DITCH:
    case BUILDS_FLAT_GROUND:
        PLAY(ground_begin_first, ground_begin_last);
        break;
    case BUILDS_WIDE_TUNNEL:
    case BUILDS_NARROW_TUNNEL:
    case BUILDS_GROUND_4:
        PLAY(tunnel_begin_first, tunnel_begin_last);
        break;
    }
}

void BuilderVehicle::show_working()
{
    switch (work) {
    case BUILDS_BUILDING:
    case BUILDS_WALL:
        PLAY(build_go_on_first, build_go_on_last);
        break;
    case BUILDS_WIDE_BRIDGE:
    case BUILDS_NARROW_BRIDGE:
        if (!levels_bridge_start && !levels_bridge_end) {
            PLAY(build_go_on_first, build_go_on_last);
        } else {
            make_work_effects();
            PLAY(ground_go_on_first, ground_go_on_last);
        }
        break;
    case BUILDS_DITCH:
    case BUILDS_FLAT_GROUND:
        make_work_effects();
        PLAY(ground_go_on_first, ground_go_on_last);
        break;
    case BUILDS_WIDE_TUNNEL:
    case BUILDS_NARROW_TUNNEL:
    case BUILDS_GROUND_4:
        make_work_effects();
        PLAY(tunnel_go_on_first, tunnel_go_on_last);
        break;
    }
}

void BuilderVehicle::end_work()
{
    int first = 0;
    int last = 0;
    switch (work) {
    case BUILDS_BUILDING:
    case BUILDS_WALL:
        first = values()->build_end_first;
        last = values()->build_end_last;
        break;
    case BUILDS_WIDE_BRIDGE:
    case BUILDS_NARROW_BRIDGE:
        if (!levels_bridge_start && !levels_bridge_end) {
            first = values()->build_end_first;
            last = values()->build_end_last;
        } else {
            end_effects(this);
            first = values()->ground_end_first;
            last = values()->ground_end_last;
        }
        break;
    case BUILDS_DITCH:
    case BUILDS_FLAT_GROUND:
        end_effects(this);
        first = values()->ground_end_first;
        last = values()->ground_end_last;
        break;
    case BUILDS_WIDE_TUNNEL:
    case BUILDS_NARROW_TUNNEL:
    case BUILDS_GROUND_4:
        end_effects(this);
        first = values()->tunnel_end_first;
        last = values()->tunnel_end_last;
        break;
    }
    set_frame(this, 2, first);
    if (first < last) {
        animation_step = 1;
        animation_frames_left = last - first;
    } else {
        animation_step = -1;
        animation_frames_left = first - last;
    }
}

// Whether a tile is right beside a point, and not across a corner
static __forceinline int is_beside(int x, int y, const Position *point)
{
    return absolute(x - point->x) == 0 && absolute(y - point->y) == 1
        || absolute(x - point->x) == 1 && absolute(y - point->y) == 0;
}

int BuilderVehicle::is_next_to_work_point(int x, int y, int z)
{
    if (work == BUILDS_WALL) {
        if (points.count <= 0 || z)
            return 0;
        if (!is_beside(x, y, points.elements))
            return 0;
        if (walls_are_buildings == 1 && last_wall
            && !((Building *)last_wall)->is_off_line_to(points.elements, x, y))
            return 0;
        return 1;
    }
    if (work == BUILDS_DITCH || work == BUILDS_FLAT_GROUND || work == BUILDS_GROUND_4) {
        if (work == BUILDS_DITCH) {
            if (point_before_last.z && x == point_before_last.x && y == point_before_last.y)
                return 1;
            if (!points.count)
                return 0;
            if (x == points.elements->x && y == points.elements->y)
                return 0;
            if (absolute(x - points.elements->x) <= 2
                && absolute(y - points.elements->y) <= 2)
                return 1;
            return 0;
        }
        if (points.count <= 0 || z)
            return 0;
        if (x == points.elements->x && y == points.elements->y)
            return 0;
        if (absolute(x - points.elements->x) <= 1
            && absolute(y - points.elements->y) <= 1)
            return 1;
        return 0;
    }
    if (ON_TILES) {
        if (z)
            return 0;
        if (levels_bridge_start || levels_bridge_end) {
            if (absolute(x - work_x) <= 1 && absolute(y - work_y) <= 1)
                return 1;
            return 0;
        }
        if (points.count > 0 && point_index < points.count)
            return is_beside(x, y, &points.elements[point_index]);
        return 0;
    }
    if (IN_TUNNELS) {
        if (z != 1)
            return 0;
        if (points.count > 0 && point_index < points.count)
            return is_beside(x, y, &points.elements[point_index]);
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
void BuilderVehicle::redraw_changed_ground()
{
    RECT edges;
    RECT near_edges;
    RECT tiles;
    switch (work) {
    case BUILDS_DITCH:
        if (points.count > 0 && work_ticks >= 0) {
            Position *point = points.elements;
            set_rect(tiles, point->x - 3, point->y - 3, point->x + 4,
                     point->y + 4);
            player_part()->get_level()->ground_changed(&tiles, 0);
            make_way_off();
        }
        break;
    case BUILDS_FLAT_GROUND:
        if (points.count > 0 && work_ticks >= 0) {
            edges = player_part()->get_level()->edges;
            int x = points.elements->x;
            int y = points.elements->y;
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
            player_part()->get_level()->ground_changed(&near_edges, 0);
            make_way_off();
        }
        break;
    case BUILDS_WIDE_BRIDGE:
    case BUILDS_NARROW_BRIDGE:
        if ((levels_bridge_start || levels_bridge_end) && work_ticks >= 0)
            player_part()->get_level()->ground_changed(&changed_area, 0);
        break;
    }
}

// --- its points -------------------------------------------------------------

void BuilderVehicle::plan_line(PositionArray *list, int x, int y, int z, int to_x, int to_y,
                               int to_z)
{
    Position from((WORD)x, (WORD)y, 0);
    Position to((WORD)to_x, (WORD)to_y, 0);
    if (list->count > 0)
        list->count = 0;
    plan_work_line(work, list, by_value(from), by_value(to), &position,
                   &player_part()->get_level()->edges, 1);
}

static inline int distance(const Position *a, const Position *b)
{
    int y = absolute(a->y - b->y);
    int x = absolute(a->x - b->x);
    return x < y ? x / 2 + y : y / 2 + x;
}

// The points at a list's start that are no good any more taken off it; the
// first good one is, unless it's the only one, 4 tiles or more from the last
int __stdcall drop_bad_points(int work, PositionArray *list, const Position *last,
                              const Position *position, const RECT *edges, int own, int any)
{
    int layer = own ? position->z >> 13 : 0;
    while (list->count) {
        Position *point = list->elements;
        point->z = (WORD)can_do_work_at(work, point->x, point->y, layer, position,
                                        edges, own, any);
        if (list->elements->z
            && (list->count == 1 || distance(last, list->elements) >= 4))
            return 1;
        remove_first(list);
    }
    return 0;
}

void __stdcall plan_work_line(int work, PositionArray *list, PositionArgument from, PositionArgument to,
                              const Position *position, const RECT *edges, int own)
{
    int layer = own ? position->z >> 13 : 0;
    line_tiles(from, to, work == BUILDS_GROUND_4 ? 2 : 1, list);
    int count = list->count;
    for (int i = 0; i < count; i++) {
        Position *point = &list->elements[i];
        point->z = (WORD)can_do_work_at(work, point->x, point->y, layer, position,
                                        edges, own, 0);
    }
}

static inline int kind(DWORD cell)
{
    return cell & 15;
}

int __stdcall can_do_work_at(int work, int x, int y, int layer, const Position *position,
                             const RECT *edges, int own, int any)
{
    DWORD cell;
    if (!(any && work == BUILDS_DITCH
          || (cell = g_tiles[y][x], (WORD)g_ground_kinds_to_stand & 1 << ground(cell, layer))
              && (layer || kind(cell) != 6))) {
        if (work != BUILDS_FLAT_GROUND || layer || kind(cell) != 11 && kind(cell) != 12)
            return 0;
    } else {
        if (work == BUILDS_WALL && is_access_tile_of_any(x, y, layer, edges))
            return 0;
    }
    if ((g_tiles[y][x] >> (layer * 3 + 12) & 7) == 0
        && (layer || kind(g_tiles[y][x]) != 5))
        return 1;
    if (own && x == high_byte(position->x) && y == high_byte(position->y))
        return 1;
    return 0;
}

static __forceinline void lower(LONG &least, int value)
{
    if (value < least)
        least = value;
}

static __forceinline void raise(LONG &most, int value)
{
    if (value > most)
        most = value;
}

// Its points done, a bridge has the ground at its far end left to
// change: where it stands to do so, and the rectangle around them
int BuilderVehicle::find_corners_left()
{
    levels_bridge_start = 0;
    levels_bridge_end = 0;
    if (has_point_left())
        return 1;
    if (!bridge_end_built || corners_to_change.count <= 0)
        return 0;
    bridge_end_built = 0;
    if (work == BUILDS_WIDE_BRIDGE) {
        work_x = (BYTE)tile_x();
        work_y = (BYTE)tile_y();
    } else if (last_point.z != 0xffff
               && (absolute((high_byte(position.x)) - last_point.x) == 1
                   || absolute((high_byte(position.y)) - last_point.y) == 1)
               && kind(g_tiles[last_point.y][last_point.x]) == 5) {
        work_x = (BYTE)last_point.x;
        work_y = (BYTE)last_point.y;
    } else {
        work_x = (BYTE)tile_x();
        work_y = (BYTE)tile_y();
    }
    work_layer = 0;
    switch ((signed char)bridge_end_way) {
    case 0:
        work_heading = 0;
        break;
    case 1:
        work_heading = 0x80;
        break;
    case 2:
        work_heading = 0xc0;
        break;
    case 3:
        work_heading = 0x40;
        break;
    default:
        work_heading = 0;
        break;
    }
    work_heading = (BYTE)(work_heading - (BYTE)values()->ditch_heading) & 0xe0;
    levels_bridge_end = 1;
    int count = corner_count = corners_to_change.count;
    work_ticks = 100;
    changed_area.left = 0xff;
    changed_area.right = 0;
    changed_area.top = 0xff;
    changed_area.bottom = 0;
    for (int i = 0; i < count; i++) {
        lower(changed_area.left, corners_to_change.elements[i].x);
        raise(changed_area.right, corners_to_change.elements[i].x);
        lower(changed_area.top, corners_to_change.elements[i].y);
        raise(changed_area.bottom, corners_to_change.elements[i].y);
    }
    changed_area.left -= 3;
    changed_area.top -= 3;
    changed_area.right += 4;
    changed_area.bottom += 4;
    return 1;
}

int BuilderVehicle::get_work_point(Position *out)
{
    int index = current();
    if (index == -1 || index >= points.count)
        return 0;
    out->copy(points.elements[index]);
    return 1;
}

static __forceinline PuffSource *effect_of(PuffSource *&slot)
{
    return slot;
}

static __forceinline void make_effect(BuilderVehicle *builder, PuffSource *&slot, int number,
                                      Position &position, Position &point, BYTE *angles)
{
    if (builder->mesh->position_of_slot(number, builder->heading, &point)) {
        if (slot)
            slot->end_with_last_puff();
        position.x = builder->position.x + point.x;
        position.y = builder->position.y + point.y;
        position.z = builder->position.z + point.z;
        angles[0] = builder->heading + 0x80;
        PuffSource *room = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
        PuffSource *effect = room ? room->construct() : 0;
        let_go(slot);
        slot = effect;
        slot->make_from_entry(builder->values()->work_effect);
        slot->show_to_seers_of_followed();
        effect_of(slot)->set_seen_by(builder->players_seeing());
        slot->place_at(&position, angles, 1);
        slot->use_second_state();
        slot->follow(builder);
    }
}

void BuilderVehicle::make_work_effects()
{
    if (values()->work_effect != -1) {
        Position point(0, 0, 0);
        Position position(0, 0, 0);
        BYTE angles[3];
        angles[2] = angles[1] = angles[0] = 0;
        make_effect(this, work_effects[0], 0x24, position, point, angles);
        make_effect(this, work_effects[1], 0x25, position, point, angles);
    }
}

// --- what the scripts ask of it ---------------------------------------------

void BuilderVehicle::own_put_building_down()
{
    ScriptedUnit::start_action(ACTION_BUILD);
}

void BuilderVehicle::own_start_ground_work()
{
    ScriptedUnit::start_action(ACTION_WORK_GROUND);
}

int BuilderVehicle::own_is_doing_work()
{
    return work && (action_state == BUILDER_LOOKS || action_state == BUILDER_TURNS
        || is_working(this));
}

// A building to put at a tile: a tunnel's entrance is made the one
// that goes with its layer
void BuilderVehicle::own_set_building_to_put(int x, int y, int z, int facing, int entry)
{
    if (!is_in_level(x, y, z) || !is_weapon_place(facing) || !is_building_of_its_race(entry))
        return;
    stop_work(1);
    building_x = (BYTE)x;
    building_y = (BYTE)y;
    building_direction = (BYTE)(facing << 6);
    work = BUILDS_BUILDING;
    building_layer = (BYTE)z;
    if (values_of(entry)[VALUE_BUILDING_KIND].word == BUILDING_TUNNEL_ENTRANCE)
        entry = entry_for_layer(entry, building_layer);
    MapObject *building = make_map_object(entry, player_part(), 1);
    let_go(building_made);
    building_made = building;
    int other = building->entry_values[0xac / 4];
    if (other != -1) {
        MapObject *second = make_map_object(other, player_part(), 1);
        hold(building_or_site, second);
        let_go(second);
    } else {
        hold(building_or_site, building);
    }
}

void BuilderVehicle::own_set_ground_work(int work)
{
    stop_work(1);
    if (work >= BUILDS_WALL && work <= BUILDS_GROUND_4)
        this->work = (WORD)work;
}

int BuilderVehicle::own_get_work()
{
    return work;
}

int BuilderVehicle::own_can_work_here()
{
    return can_work_from(tile_x(), tile_y(), layer());
}

int BuilderVehicle::own_can_work_from(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (work == BUILDS_BUILDING) {
        if (building_or_site)
            return ((PlacedObject *)building_or_site)->is_beside_at(building_x, building_y, building_layer,
                                                                    building_direction, x, y, z);
    } else if (work >= BUILDS_WALL && work <= BUILDS_GROUND_4) {
        return is_next_to_work_point(x, y, z);
    }
    return 0;
}

int BuilderVehicle::own_work_tile_y()
{
    return work_y;
}

int BuilderVehicle::own_work_tile_layer()
{
    return work_layer;
}

// The points from one place to another, before they go to its list: one array
// for each kind of work
extern "C" BYTE g_points_made;          // which have been made

POINTS(g_narrow_tunnel_points, destruct_builder_narrow_tunnel_points)
POINTS(g_wide_tunnel_points, destruct_builder_wide_tunnel_points)
POINTS(g_line_points, destruct_builder_line_points)

// MFC's CopyElements
static __forceinline void copy_elements(Position *to, const Position *from, int count)
{
    for (; count; count--)
        (to++)->copy(*from++);
}

// MFC's Append
static __forceinline void append(PositionArray *list, PositionArray &points)
{
    int count = list->count;
    list->set_size_called(count + points.count, -1, 1);
    copy_elements(&list->elements[count], points.elements, points.count);
}

// The way between two places in tiles, handed over by value
#define WAY(find, x, y, to_x, to_y, list)                                                         \
    {                                                                                             \
        Position from(Position::unset);                                                           \
        Position to(Position::unset);                                                             \
        find(*(PositionArgument *)from.set((WORD)(x), (WORD)(y), 1),                              \
             *(PositionArgument *)to.set((WORD)(to_x), (WORD)(to_y), 1), list);                   \
    }

int BuilderVehicle::own_add_work_line(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!is_in_level(x, y, z) || !is_in_level(to_x, to_y, to_z))
        return 0;
    if (ON_SURFACE) {
        if (z == 1 || to_z == 1)
            return 0;
        if (!points.count) {
            plan_line(&points, x, y, z, to_x, to_y, to_z);
            while (points.count) {
                if (points.elements->z)
                    return 1;
                remove_first(&points);
            }
            return 0;
        }
        NEED(g_line_points, g_points_made, 1, destruct_builder_line_points)
        plan_line(&g_line_points, x, y, z, to_x, to_y, to_z);
        append(&points, g_line_points);
        if (g_line_points.count > 0)
            g_line_points.count = 0;
        return 1;
    }
    if (ON_TILES) {
        if (z == 1 || to_z == 1 || points.count > 0 || levels_bridge_start || levels_bridge_end)
            return 0;
        if (work == BUILDS_WIDE_BRIDGE)
            return begin_wide_bridge(x, y, z, to_x, to_y, to_z);
        return begin_narrow_bridge(x, y, z, to_x, to_y, to_z);
    }
    if (work == BUILDS_WIDE_TUNNEL) {
        if (z != 1 || to_z != 1)
            return 0;
        if (!points.count) {
            point_index = 0;
            WAY(plan_tunnel, x, y, to_x, to_y, &points)
            for (; point_index < points.count; point_index++) {
                Position &point = points.elements[point_index];
                if (point.z == 1 && !(g_tiles[point.y][point.x] & 0x80000))
                    return 1;
            }
            points.set_size_called(0, -1, 1);
            return 0;
        }
        NEED(g_wide_tunnel_points, g_points_made, 2, destruct_builder_wide_tunnel_points)
        WAY(plan_tunnel, x, y, to_x, to_y, &g_wide_tunnel_points)
        append(&points, g_wide_tunnel_points);
        if (g_wide_tunnel_points.count > 0)
            g_wide_tunnel_points.count = 0;
        return 1;
    }
    if (work == BUILDS_NARROW_TUNNEL) {
        if (z != 1 || to_z != 1)
            return 0;
        if (!points.count) {
            point_index = 0;
            WAY(plan_narrow_tunnel, x, y, to_x, to_y, &points)
            for (; point_index < points.count; point_index++) {
                Position &point = points.elements[point_index];
                if (point.z == 1 && !(g_tiles[point.y][point.x] & 0x80000))
                    return 1;
            }
            points.set_size_called(0, -1, 1);
            return 0;
        }
        NEED(g_narrow_tunnel_points, g_points_made, 4, destruct_builder_narrow_tunnel_points)
        WAY(plan_narrow_tunnel, x, y, to_x, to_y, &g_narrow_tunnel_points)
        int count = points.count;
        array_set_size_step(&points, count + g_narrow_tunnel_points.count, -1, 1);
        copy_elements(&points.elements[count], g_narrow_tunnel_points.elements, g_narrow_tunnel_points.count);
        if (g_narrow_tunnel_points.count > 0)
            g_narrow_tunnel_points.count = 0;
        return 1;
    }
    return 0;
}

int BuilderVehicle::own_add_work_point(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    Position point((WORD)x, (WORD)y, 0);
    if (ON_SURFACE) {
        if (z == 1)
            return 0;
        Level *level = player_part()->get_level();
        point.z = (WORD)can_do_work_at(work, point.x, point.y, z, &position,
                                       &level->edges, 1, 0);
        if (!points.count && !point.z)
            return 0;
        add(&points, point);
        return 1;
    }
    if (ON_TILES)
        return 0;
    if (IN_TUNNELS) {
        if (z != 1)
            return 0;
        if (g_tiles[point.y][point.x] & 0x80000
            || g_tunnel_tile_looks[point.y][point.x] == 'A')
            return 0;
        point.z = 1;
        add(&points, point);
        if (points.count == 1)
            point_index = 0;
        return 1;
    }
    return 0;
}

int BuilderVehicle::own_can_work_at_point(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (ON_SURFACE) {
        if (z == 1)
            return 0;
        Level *level = player_part()->get_level();
        return can_do_work_at(work, x, y, z, &position, &level->edges, 1, 0);
    }
    if (ON_TILES)
        return 0;
    if (IN_TUNNELS) {
        if (z != 1 || g_tiles[(WORD)y][(WORD)x] & 0x80000)
            return 0;
        return g_tunnel_tile_looks[(WORD)y][(WORD)x] != 'A';
    }
    return 0;
}

void BuilderVehicle::own_clear_work_points()
{
    WORD work = this->work;
    stop_work(1);
    this->work = work;
}

int BuilderVehicle::own_work_point_x()
{
    if (ON_SURFACE) {
        if (points.count > 0)
            return points.elements->x;
    } else if (ON_TILES) {
        if (levels_bridge_start || levels_bridge_end)
            return work_x;
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].x;
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].x;
    }
    return tile_x();
}

int BuilderVehicle::own_work_point_y()
{
    if (ON_SURFACE) {
        if (points.count > 0)
            return points.elements->y;
    } else if (ON_TILES) {
        if (levels_bridge_start || levels_bridge_end)
            return work_y;
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].y;
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].y;
    }
    return tile_y();
}

int BuilderVehicle::own_work_point_layer()
{
    if (ON_SURFACE) {
        if (points.count > 0)
            return 0;
    } else if (ON_TILES) {
        if (levels_bridge_start || levels_bridge_end)
            return 0;
        if (points.count > 0 && point_index < points.count)
            return 0;
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count)
            return 1;
    }
    return layer();
}

int BuilderVehicle::own_has_work_points()
{
    if (ON_SURFACE)
        return points.count > 0;
    if (ON_TILES) {
        if (levels_bridge_start || levels_bridge_end)
            return 1;
        return points.count > 0 && point_index < points.count;
    }
    if (IN_TUNNELS)
        return points.count > 0 && point_index < points.count;
    return 0;
}

int BuilderVehicle::own_next_work_point()
{
    if (ON_SURFACE) {
        int layer = position.z >> 13;
        if (points.count) {
            point_before_last.copy(last_point);
            last_point.copy(points.elements[0]);
            last_point.z = 1;
            remove_first(&points);
            if (points.count) {
                if (work == BUILDS_WALL && walls_are_buildings == 1) {
                    Level *level = player_part()->get_level();
                    if (drop_bad_points(work, &points, &last_point, &position, &level->edges,
                                        1, 1))
                        return 1;
                } else {
                    while (points.count) {
                        Level *level = player_part()->get_level();
                        Position *point = &points.elements[0];
                        point->z = (WORD)can_do_work_at(work, point->x,
                                                        point->y, layer, &position,
                                                        &level->edges, 1, 1);
                        if (points.elements[0].z)
                            return 1;
                        remove_first(&points);
                    }
                }
            }
        }
    } else if (ON_TILES) {
        if (!levels_bridge_start && !levels_bridge_end)
            point_index++;
        if (point_index >= points.count)
            points.set_size_called(0, -1, 1);
        return find_corners_left();
    } else if (IN_TUNNELS) {
        point_index++;
        if (point_index >= points.count)
            points.set_size(0);
        for (; point_index < points.count; point_index++) {
            Position &point = points.elements[point_index];
            if (point.z == 1 && !(g_tiles[point.y][point.x] & 0x80000))
                return 1;
        }
        points.set_size(0);
    }
    return 0;
}
