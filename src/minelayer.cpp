// The vehicles that lay mines (MineLayer, src/vehicle.h): where they stand,
// if they're told to (ACTION_LAY_MINES), or by a script over an area, along a
// line or at a list of tiles. One that flies comes down first; the mesh's
// third row of frames then runs down to the ground, a mine is left there, and
// the frames run back up (MineLayerState).
#include <windows.h>
#include "vehicle.h"
#include "effects.h"
#include "globals.h"
#include "lists.h"
#include "mesh.h"
#include "mission.h"
#include "objects.h"
#include "player.h"
#include "serial.h"
#include "unitbase.h"
#include "objectkind.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "vehiclebits.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_mine_layer = 0;

// By tile: from bit 3, whether something is laid there, in each layer
extern "C" BYTE g_tiles_with_mines[256][256];

// The rows of a circle: the first and the last tile of
// each, 32 the middle
extern "C" int g_circle_rows[32][65][2];

// Sines and cosines, by 256ths of a turn
extern "C" const float g_cosines[256];
extern "C" const float g_sines[256];

// What's laid at a tile, not held: one of the players' with the bits given
// (src/ doesn't have it); the slot given takes it, held
extern "C" int __stdcall mine_of_players_at(int x, int y, int layer, WORD players,
                                            CountedObject **found);
// The tiles of a line between two points, added to a list or in its place
#ifdef PORT                             // as src/points.cpp has it: one with a copying of its own
extern "C" void __stdcall line_tiles(PositionArgument from, PositionArgument to, int a,
                                     PositionArray *points);
#else
extern "C" void __stdcall line_tiles(Position from, Position to, int a,
                                     PositionArray *points);
#endif

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    g_random_state = g_random_state * 0x343fd + 0x269ec3;
    return (g_random_state >> 16) & 0x7fff;
}

// A player's friends and those of its other word, by bit
static __forceinline WORD friends_of(PlayerPart *part)
{
    return part->lent_view | part->friends;
}

// The positions made one by one, cleared
static __forceinline void construct_elements(Position *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) Position(0, 0, 0);
}

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(MineLayer *unit, int frame)
{
    if (frame < unit->mesh->frames(2))
        unit->animation_frames[2] = (BYTE)frame;
}

// --- made, let go of, saved ---------------------------------------------------

MineLayer *MineLayer::construct()
{
    Vehicle::construct();
    area_least.copy(Position(0, 0, 0));
    area_most.copy(Position(0, 0, 0));
    next_tile.copy(Position(0, 0, 0));
    tile_list.elements = 0;
    tile_list.count = tile_list.room = tile_list.grow_by = 0;
    set_vftable(&tile_list, &PositionArray::vftable);
    set_vftable(this, &vftable);
    weapon_flags |= 0x40;
    ticks_to_look_around = 0;
    laying_order = 0;
    return this;
}

MineLayer *MineLayer::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    set_vftable(&tile_list, &PositionArrayBase::vftable);
    if (tile_list.elements) {
        deallocate(tile_list.elements);
        tile_list.elements = 0;
    }
    set_vftable(&tile_list, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int MineLayer::own_make_from_entry(int entry)
{
    if (!Vehicle::own_make_from_entry(entry))
        return 0;
    ammunition = entry_values[VALUE_MOST_MINES];
    show_frame(this, entry_values[VALUE_FRAME_AT_REST]);
    return 1;
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

int MineLayer::own_read(Stream *stream)
{
    if (!Vehicle::own_read(stream))
        return 0;
    read_value(stream, ammunition);
    read_value(stream, laying_order);
    read_value(stream, ticks_to_look_around);
    read_value(stream, animation_frames_left);
    read_value(stream, animation_step);
    STREAM_PART(area_least, read);
    STREAM_PART(area_most, read);
    STREAM_PART(next_tile, read);
    read_value(stream, laying_way);
    STREAM_PART(tile_list, read);
    return 1;
}

int MineLayer::own_write(Stream *stream)
{
    if (!Vehicle::own_write(stream))
        return 0;
    write_value(stream, ammunition);
    write_value(stream, laying_order);
    write_value(stream, ticks_to_look_around);
    write_value(stream, animation_frames_left);
    write_value(stream, animation_step);
    STREAM_PART(area_least, write);
    STREAM_PART(area_most, write);
    STREAM_PART(next_tile, write);
    write_value(stream, laying_way);
    STREAM_PART(tile_list, write);
    return 1;
}

// --- its action ---------------------------------------------------------------

void MineLayer::own_change_player(PlayerPart *part, int given)
{
    if (!player_part()->is_friend(part)) {
        switch (action_state) {
        case MINELAYER_COMES_DOWN:
        case MINELAYER_ENDS_ITS_MOVE:
            set_state(MINELAYER_ENDS_ITS_MOVE);
            break;
        case MINELAYER_LOWERS:
        case MINELAYER_LAYS:
            raise();
            set_state(MINELAYER_RAISES);
            break;
        }
        array_remove_all(&tile_list);
        laying_order = 0;
    }
    Vehicle::own_change_player(part, given);
}

int MineLayer::own_carry_out_action()
{
    if (Vehicle::own_carry_out_action())
        return 1;
    switch (action_state) {
    case MINELAYER_COMES_DOWN:
    case MINELAYER_ENDS_ITS_MOVE:
        if (!tick_move()) {
            if (action_state == MINELAYER_COMES_DOWN) {
                animation_frames_left = entry_values[VALUE_FRAME_LOWERED] - animation_frames[2];
                MapObject::begin_sounds(SOUND_WORKS);
                set_action_state(MINELAYER_LOWERS);
            } else {
                set_gives_way(1);
                if (sounds_made & SOUND_WORKS)
                    end_sounds(SOUND_WORKS);
                set_action_state(VEHICLE_IDLE);
            }
        }
        return 1;
    case MINELAYER_LOWERS:
        if (animation_frames_left > 0) {
            --animation_frames_left;
            show_frame(this, animation_frames[2] + 1);
        } else {
            show_frame(this, entry_values[VALUE_FRAME_RAISING]);
            set_action_state(MINELAYER_LAYS);
        }
        return 1;
    case MINELAYER_LAYS:
        if (ammunition > 0) {
            show_laying_effects();
            --ammunition;
            Mine *object = (Mine *)allocate_mine(sizeof(Mine));
            object = object ? object->construct() : 0;
            object->make_from_entry(entry_values[VALUE_MINE_ENTRY]);
            object->set_seen_by(friends_of(player_part()));
            object->put_at_tile(tile_x(), tile_y(), layer(), 0, 1);
            object->own_set_player_part(player_part());
            if (ammunition == 0) {
                call_script_event_with(2, -1);
                if (!flies())
                    player_part()->send_to_supply_building(this, 0);
            }
            raise();
            set_action_state(MINELAYER_RAISES);
            if (object)
                object->give_up();
        } else {
            set_action_state(MINELAYER_RAISES);
        }
        return 1;
    case MINELAYER_RAISES:
        if (animation_frames_left > 0) {
            --animation_frames_left;
            show_frame(this, animation_step + animation_frames[2]);
        } else {
            show_frame(this, entry_values[VALUE_FRAME_AT_REST]);
            end_sounds(SOUND_WORKS);
            set_gives_way(1);
            set_action_state(VEHICLE_IDLE);
        }
        return 1;
    }
    return 0;
}

void MineLayer::own_take_up_action()
{
    if (asked_action.action != ACTION_LAY_MINES) {
        if (action_state >= MINELAYER_COMES_DOWN && action_state <= MINELAYER_RAISES) {
            switch (action_state) {
            case MINELAYER_COMES_DOWN:
            case MINELAYER_ENDS_ITS_MOVE:
                set_state(MINELAYER_ENDS_ITS_MOVE);
                break;
            case MINELAYER_LOWERS:
            case MINELAYER_LAYS:
                raise();
                set_state(MINELAYER_RAISES);
                break;
            }
        } else {
            Vehicle::own_take_up_action();
        }
    } else if (action_state == VEHICLE_IDLE || (action_state > VEHICLE_ENDS_WAITING
        && action_state <= MINELAYER_RAISES)) {
        take_up_laying();
    } else {
        Vehicle::own_take_up_action();
    }
}

void MineLayer::take_up_laying()
{
    UnitAction action;
    start(action.action_object.object, asked_action.action_object.object);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_mine_layer);
    if (ammunition > 0 && !(g_tiles_with_mines[tile_y()][tile_x()] & 8 << layer())) {
        if (flies()) {
            set_gives_way(0);
            set_destination(-1, -1, 1, 0xff, 0xff, -1);
            set_state(MINELAYER_COMES_DOWN);
        } else {
            animation_frames_left = entry_values[VALUE_FRAME_LOWERED] - animation_frames[2];
            MapObject::begin_sounds(SOUND_WORKS);
            set_gives_way(0);
            set_state(MINELAYER_LOWERS);
        }
    }
    release(action.action_object.object);
}

void MineLayer::own_stop_action()
{
    Vehicle::own_stop_action();
    switch (action_state) {
    case MINELAYER_COMES_DOWN:
    case MINELAYER_ENDS_ITS_MOVE:
        set_state(MINELAYER_ENDS_ITS_MOVE);
        break;
    case MINELAYER_LOWERS:
    case MINELAYER_LAYS:
        raise();
        set_state(MINELAYER_RAISES);
        break;
    }
    array_remove_all(&tile_list);
    laying_order = 0;
}

int MineLayer::own_tick_fall()
{
    if (!Vehicle::own_tick_fall())
        return 0;
    if (ticks_to_look_around-- <= 0) {
        hit_mines_ahead();
        ticks_to_look_around = 11;
    }
    return 1;
}

// What's laid by its player's enemies at a point in front of it, or a little
// to a side, hit
static __forceinline int rounded(float value)
{
    int result;
    int *place = &result;
#ifdef PORT
    *place = moon_fistp(value);
#else
    __asm {
        fld value
        mov eax, place
        fistp dword ptr [eax]
    }
#endif
    return result;
}

static __forceinline void hit_at(MineLayer *unit, int turn, float distance, int layer)
{
    int across = rounded(g_sines[(BYTE)(unit->heading + turn)] * distance);
    int up = rounded(g_cosines[(BYTE)(unit->heading + turn)] * distance);
    int y = (unit->position.y - up) >> 8;
    int x = (unit->position.x + across) >> 8;
    MapObject *object = 0;
    if (mine_of_players_at(x, y, layer, ~unit->player_part()->friends, (CountedObject **)&object))
        ((PlacedObject *)object)->take_hit(&object->position, 0, 0x7fff, 2);
    if (object)
        object->give_up();
}

void MineLayer::hit_mines_ahead()
{
    int z = layer();
    hit_at(this, 0x20, 362.0f, z);
    hit_at(this, 0, 256.0f, z);
    hit_at(this, -0x20, 362.0f, z);
}

void MineLayer::own_find_mines_around()
{
    WORD players = player_part()->friends;
    int range = entry_values[VALUE_MINE_SEARCH_RANGE];
    int z = layer();
    int x0 = position.x >> 10;
    int y0 = position.y >> 10;
    RECT edges = player_part()->get_level()->edges;
    int left = x0 - range < edges.left >> 2 ? edges.left >> 2 : x0 - range;
    int right = x0 + range < edges.right >> 2 ? x0 + range : (edges.right - 1) >> 2;
    int top = y0 - range < edges.top >> 2 ? edges.top >> 2 : y0 - range;
    int bottom = y0 + range < edges.bottom >> 2 ? y0 + range : (edges.bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++) {
        int first = g_circle_rows[range][y0 - y + 32][0] + x0 - 32;
        if (first < left)
            first = left;
        int last = g_circle_rows[range][y0 - y + 32][1] + x0 - 32;
        if (last > right)
            last = right;
        for (int x = first; x <= last; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                MapObject *found =
                    static_cast<MapObject *>((*cell)->elements[i])->vehicle();
                if (IS_A(found, OBJECT_MINE)
                    && ((Mine *)found)->own_player_part()->player->player_bit & (WORD)~players
                    && found->position.layer() == z)
                    ((Mine *)found)->seen_by_more(players);
            }
        }
    }
}

// --- an area, or a list of tiles ----------------------------------------------

int MineLayer::set_area(WORD x, WORD y, WORD z, WORD to_x, WORD to_y, WORD to_z,
                        int way)
{
    area_least.x = x;
    area_least.y = y;
    area_least.z = z;
    area_most.x = to_x;
    area_most.y = to_y;
    area_most.z = to_z;
    if (x > to_x) {
        area_most.x = x;
        area_least.x = to_x;
    }
    if (y > to_y) {
        area_most.y = y;
        area_least.y = to_y;
    }
    // It starts at the corner nearest to it, along the longer side
    int own_x = tile_x();
    int own_y = tile_y();
    if (size_of(own_x - area_least.x) < size_of(own_x - area_most.x)) {
        if (size_of(own_y - area_least.y) <= size_of(own_y - area_most.y)) {
            next_tile.x = area_least.x;
            next_tile.y = area_least.y;
            if (size_of(area_least.x - area_most.x)
                >= size_of(area_least.y - area_most.y))
                laying_way = 0;
            else
                laying_way = 4;
        } else {
            next_tile.x = area_least.x;
            next_tile.y = area_most.y;
            if (size_of(area_least.x - area_most.x)
                >= size_of(area_least.y - area_most.y))
                laying_way = 1;
            else
                laying_way = 6;
        }
    } else {
        if (size_of(own_y - area_least.y) <= size_of(own_y - area_most.y)) {
            next_tile.x = area_most.x;
            next_tile.y = area_least.y;
            if (size_of(area_least.x - area_most.x)
                >= size_of(area_least.y - area_most.y))
                laying_way = 2;
            else
                laying_way = 5;
        } else {
            next_tile.x = area_most.x;
            next_tile.y = area_most.y;
            if (size_of(area_least.x - area_most.x)
                >= size_of(area_least.y - area_most.y))
                laying_way = 3;
            else
                laying_way = 7;
        }
    }
    next_tile.z = z;
    if (can_lay_at(next_tile.x, next_tile.y, z))
        return 1;
    switch (way) {
    case 1:
        if (next_tile_row_by_row())
            return 1;
        break;
    case 2:
        if (next_tile_every_other())
            return 1;
        break;
    case 3:
        if (next_tile_by_chance())
            return 1;
        break;
    case 4:
        if (next_tile_in_list())
            return 1;
        break;
    }
    return 0;
}

int MineLayer::next_tile_row_by_row()
{
    int done = 0;
    while (1) {
        if (done)
            break;
        switch (laying_way) {
        case 0:
            if (next_tile.x < area_most.x) {
                ++next_tile.x;
            } else if (next_tile.y < area_most.y) {
                ++next_tile.y;
                laying_way = 2;
            } else {
                done = 1;
                continue;
            }
            break;
        case 1:
            if (next_tile.x < area_most.x) {
                ++next_tile.x;
            } else if (next_tile.y > area_least.y) {
                --next_tile.y;
                laying_way = 3;
            } else {
                done = 1;
                continue;
            }
            break;
        case 2:
            if (next_tile.x > area_least.x) {
                --next_tile.x;
            } else if (next_tile.y < area_most.y) {
                ++next_tile.y;
                laying_way = 0;
            } else {
                done = 1;
                continue;
            }
            break;
        case 3:
            if (next_tile.x > area_least.x) {
                --next_tile.x;
            } else if (next_tile.y > area_least.y) {
                --next_tile.y;
                laying_way = 1;
            } else {
                done = 1;
                continue;
            }
            break;
        case 4:
            if (next_tile.y < area_most.y) {
                ++next_tile.y;
            } else if (next_tile.x < area_most.x) {
                ++next_tile.x;
                laying_way = 6;
            } else {
                done = 1;
                continue;
            }
            break;
        case 5:
            if (next_tile.y < area_most.y) {
                ++next_tile.y;
            } else if (next_tile.x > area_least.x) {
                --next_tile.x;
                laying_way = 7;
            } else {
                done = 1;
                continue;
            }
            break;
        case 6:
            if (next_tile.y > area_least.y) {
                --next_tile.y;
            } else if (next_tile.x < area_most.x) {
                ++next_tile.x;
                laying_way = 4;
            } else {
                done = 1;
                continue;
            }
            break;
        case 7:
            if (next_tile.y <= area_least.y) {
                if (next_tile.x <= area_least.x) {
                    done = 1;
                    continue;
                }
                --next_tile.x;
                laying_way = 5;
            } else {
                --next_tile.y;
            }
            break;
        default:
            done = 1;
            continue;
        }
        if (can_lay_at(next_tile.x, next_tile.y, next_tile.z))
            return 1;
    }
    return 0;
}

int MineLayer::next_tile_every_other()
{
    int done = 0;
    while (1) {
        if (done)
            break;
        switch (laying_way) {
        case 0:
            if (next_tile.x + 2 <= area_most.x) {
                next_tile.x += 2;
            } else if (next_tile.y < area_most.y) {
                ++next_tile.y;
                next_tile.x = next_tile.x == area_most.x ? (BYTE)(area_most.x - 1) : area_most.x;
                laying_way = 2;
            } else {
                done = 1;
                continue;
            }
            break;
        case 1:
            if (next_tile.x + 2 <= area_most.x) {
                next_tile.x += 2;
            } else if (next_tile.y > area_least.y) {
                --next_tile.y;
                next_tile.x = next_tile.x == area_most.x ? (BYTE)(area_most.x - 1) : area_most.x;
                laying_way = 3;
            } else {
                done = 1;
                continue;
            }
            break;
        case 2:
            if (next_tile.x - 2 >= area_least.x) {
                next_tile.x -= 2;
            } else if (next_tile.y < area_most.y) {
                ++next_tile.y;
                next_tile.x = next_tile.x == area_least.x ? (BYTE)(area_least.x + 1) : area_least.x;
                laying_way = 0;
            } else {
                done = 1;
                continue;
            }
            break;
        case 3:
            if (next_tile.x - 2 >= area_least.x) {
                next_tile.x -= 2;
            } else if (next_tile.y > area_least.y) {
                --next_tile.y;
                next_tile.x = next_tile.x == area_least.x ? (BYTE)(area_least.x + 1) : area_least.x;
                laying_way = 1;
            } else {
                done = 1;
                continue;
            }
            break;
        case 4:
            if (next_tile.y + 2 <= area_most.y) {
                next_tile.y += 2;
            } else if (next_tile.x < area_most.x) {
                ++next_tile.x;
                next_tile.y = next_tile.y == area_most.y ? (BYTE)(area_most.y - 1) : area_most.y;
                laying_way = 6;
            } else {
                done = 1;
                continue;
            }
            break;
        case 5:
            if (next_tile.y + 2 <= area_most.y) {
                next_tile.y += 2;
            } else if (next_tile.x > area_least.x) {
                --next_tile.x;
                next_tile.y = next_tile.y == area_most.y ? (BYTE)(area_most.y - 1) : area_most.y;
                laying_way = 7;
            } else {
                done = 1;
                continue;
            }
            break;
        case 6:
            if (next_tile.y - 2 >= area_least.y) {
                next_tile.y -= 2;
            } else if (next_tile.x < area_most.x) {
                ++next_tile.x;
                next_tile.y = next_tile.y == area_least.y ? (BYTE)(area_least.y + 1) : area_least.y;
                laying_way = 4;
            } else {
                done = 1;
                continue;
            }
            break;
        case 7:
            if (next_tile.y - 2 < area_least.y) {
                if (next_tile.x <= area_least.x) {
                    done = 1;
                    continue;
                }
                --next_tile.x;
                next_tile.y = next_tile.y == area_least.y ? (BYTE)(area_least.y + 1) : area_least.y;
                laying_way = 5;
            } else {
                next_tile.y -= 2;
            }
            break;
        default:
            done = 1;
            continue;
        }
        if (can_lay_at(next_tile.x, next_tile.y, next_tile.z))
            return 1;
    }
    return 0;
}

int MineLayer::next_tile_by_chance()
{
    int done = 0;
    int passed = 0;
    while (1) {
        if (done)
            break;
        switch (laying_way) {
        case 0:
            if (next_tile.x < area_most.x) {
                ++next_tile.x;
            } else if (next_tile.y < area_most.y) {
                ++next_tile.y;
                laying_way = 2;
            } else {
                done = 1;
                continue;
            }
            break;
        case 1:
            if (next_tile.x < area_most.x) {
                ++next_tile.x;
            } else if (next_tile.y > area_least.y) {
                --next_tile.y;
                laying_way = 3;
            } else {
                done = 1;
                continue;
            }
            break;
        case 2:
            if (next_tile.x > area_least.x) {
                --next_tile.x;
            } else if (next_tile.y < area_most.y) {
                ++next_tile.y;
                laying_way = 0;
            } else {
                done = 1;
                continue;
            }
            break;
        case 3:
            if (next_tile.x > area_least.x) {
                --next_tile.x;
            } else if (next_tile.y > area_least.y) {
                --next_tile.y;
                laying_way = 1;
            } else {
                done = 1;
                continue;
            }
            break;
        case 4:
            if (next_tile.y < area_most.y) {
                ++next_tile.y;
            } else if (next_tile.x < area_most.x) {
                ++next_tile.x;
                laying_way = 6;
            } else {
                done = 1;
                continue;
            }
            break;
        case 5:
            if (next_tile.y < area_most.y) {
                ++next_tile.y;
            } else if (next_tile.x > area_least.x) {
                --next_tile.x;
                laying_way = 7;
            } else {
                done = 1;
                continue;
            }
            break;
        case 6:
            if (next_tile.y > area_least.y) {
                --next_tile.y;
            } else if (next_tile.x < area_most.x) {
                ++next_tile.x;
                laying_way = 4;
            } else {
                done = 1;
                continue;
            }
            break;
        case 7:
            if (next_tile.y <= area_least.y) {
                if (next_tile.x <= area_least.x) {
                    done = 1;
                    continue;
                }
                --next_tile.x;
                laying_way = 5;
            } else {
                --next_tile.y;
            }
            break;
        default:
            done = 1;
            continue;
        }
        if (can_lay_at(next_tile.x, next_tile.y, next_tile.z)
            && (next_random() % 3 == 0 || ++passed > 3))
            return 1;
    }
    return 0;
}

int MineLayer::next_tile_in_list()
{
    while (1) {
        tile_list.remove_at(0);
        if (tile_list.size() == 0)
            break;
        if (can_lay_at(tile_list.elements[0].x, tile_list.elements[0].y,
                       tile_list.elements[0].z))
            return 1;
    }
    array_remove_all(&tile_list);
    return 0;
}

int MineLayer::can_lay_at(int x, int y, int z)
{
    if ((!(entry_values[VALUE_MOVES] >> GOES_SHIFT & 7)
        && (WORD)g_ground_kinds_to_stand & 1 << ground(g_tiles[y][x], z))
        || ((entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_ON_WATER
            && g_water_kinds & 1 << ground(g_tiles[y][x], z))
        || (((entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_ON_LAND_AND_WATER || flies())
            && ((WORD)g_ground_kinds_to_stand & 1 << ground(g_tiles[y][x], z)
                || g_water_kinds & 1 << ground(g_tiles[y][x], z)))) {
        if (!occupant(x, y, z))
            return 1;
        if (x == tile_x() && y == tile_y() && z == layer())
            return 1;
    }
    return 0;
}

// --- what the scripts ask -----------------------------------------------------

WORD MineLayer::ammo_with_mines()
{
    return own_get_ammo() + ammunition;
}

WORD MineLayer::max_ammo_with_mines()
{
    DWORD *values = entry_values;
    return own_max_ammo() + values[VALUE_MOST_MINES];
}

void MineLayer::add_ammunition(int id, int count)
{
    ammunition += count;
}

int MineLayer::get_tile_list(PositionArray *points)
{
    if (points->count > 0)
        points->count = 0;
    if (laying_order != 4 || tile_list.count <= 0)
        return 0;
    array_set_size(points, tile_list.count);
    Position *to = points->elements;
    Position *from = tile_list.elements;
    for (int count = tile_list.count; count; count--, to++, from++)
        to->copy(*from);
    return 1;
}

int MineLayer::get_next_listed_tile(Position *point)
{
    if (laying_order == 4 && tile_list.count > 0) {
        point->copy(tile_list.elements[0]);
        return 1;
    }
    return 0;
}

int MineLayer::get_next_tile(Position *point, int *direction)
{
    if (laying_order == 1 || laying_order == 2 || laying_order == 3) {
        point->copy(next_tile);
        *direction = laying_way;
        return 1;
    }
    return 0;
}

// An effect at a point of its mesh, as it faces
static __forceinline void show_at(MineLayer *unit, int slot, Position &position,
                                  Position &point, BYTE *facing)
{
    if (unit->mesh->position_of_slot(slot, unit->heading, &point)) {
        position.x = unit->position.x + point.x;
        position.y = unit->position.y + point.y;
        position.z = unit->position.z + point.z;
        facing[0] = unit->heading + 0x80;
        PuffSource *effect = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
        effect = effect ? effect->construct() : 0;
        effect->make_from_entry(unit->entry_values[VALUE_LAYING_EFFECT]);
        effect->set_seen_by(unit->players_seeing());
        effect->place_at(&position, facing, 1);
        if (effect)
            effect->give_up();
    }
}

void MineLayer::show_laying_effects()
{
    if (entry_values[VALUE_LAYING_EFFECT] == -1)
        return;
    Position position(0, 0, 0);
    Position point(0, 0, 0);
    BYTE facing[3];
    facing[0] = facing[1] = facing[2] = 0;
    show_at(this, 36, position, point, facing);
    show_at(this, 37, position, point, facing);
}

void MineLayer::own_start_laying()
{
    start_action(ACTION_LAY_MINES);
}

int MineLayer::own_is_laying()
{
    if (action_state == MINELAYER_COMES_DOWN || action_state == MINELAYER_LOWERS
        || action_state == MINELAYER_LAYS || action_state == MINELAYER_RAISES)
        return 1;
    return 0;
}

int MineLayer::own_has_mines()
{
    return ammunition > 0;
}

int MineLayer::own_mines_left()
{
    return ammunition;
}

int MineLayer::own_can_lay_mine_at(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    return can_lay_at(x, y, z);
}

int MineLayer::own_lay_in_rows(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!is_in_level(x, y, z) || !is_in_level(to_x, to_y, to_z))
        return 0;
    if (!laying_order && set_area(x, y, z, to_x, to_y, to_z, 1)) {
        laying_order = 1;
        return 1;
    }
    return 0;
}

int MineLayer::own_lay_every_other(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!is_in_level(x, y, z) || !is_in_level(to_x, to_y, to_z))
        return 0;
    if (!laying_order && set_area(x, y, z, to_x, to_y, to_z, 2)) {
        laying_order = 2;
        return 1;
    }
    return 0;
}

int MineLayer::own_lay_by_chance(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!is_in_level(x, y, z) || !is_in_level(to_x, to_y, to_z))
        return 0;
    if (!laying_order && set_area(x, y, z, to_x, to_y, to_z, 3)) {
        laying_order = 3;
        return 1;
    }
    return 0;
}

// The line's points are given 0 as their layer, then its own
static __forceinline void line(PositionArray *points, int x, int y, int z, int to_x, int to_y)
{
#ifdef PORT
    Position from(x, y, 0), to(to_x, to_y, 0);
    line_tiles(by_value(from), by_value(to), 1, points);
#else
    line_tiles(Position(x, y, 0), Position(to_x, to_y, 0), 1, points);
#endif
    for (int i = 0; i < points->count; i++)
        points->elements[i].z = z;
}

extern "C" BYTE g_line_tiles_made;      // bit 0: the list below is made
extern "C" PositionArray g_line_tiles;

// It's let go of as the program ends
extern "C" void destruct_line_tiles()
{
    set_vftable(&g_line_tiles, &PositionArrayBase::vftable);
    if (g_line_tiles.elements) {
        deallocate(g_line_tiles.elements);
        g_line_tiles.elements = 0;
    }
    set_vftable(&g_line_tiles, &ArrayRoot::vftable);
}

int MineLayer::own_lay_along_line(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!is_in_level(x, y, z) || !is_in_level(to_x, to_y, to_z))
        return 0;
    if (laying_order != 0 && laying_order != 4)
        return 0;
    if (laying_order == 0) {
        line(&tile_list, x, y, z, to_x, to_y);
        if (tile_list.count == 0)
            return 0;
        if (can_lay_at(tile_list.elements[0].x, tile_list.elements[0].y,
                       tile_list.elements[0].z)
            || next_tile_in_list())
            laying_order = 4;
        return 1;
    }
    if (!(g_line_tiles_made & 1)) {
        g_line_tiles_made |= 1;
        g_line_tiles.elements = 0;
        g_line_tiles.count = g_line_tiles.room = g_line_tiles.grow_by = 0;
        set_vftable(&g_line_tiles, &PositionArray::vftable);
        atexit(destruct_line_tiles);
    }
    line(&g_line_tiles, x, y, z, to_x, to_y);
    int count = tile_list.count;
    array_set_size(&tile_list, count + g_line_tiles.count);
    Position *to = &tile_list.elements[count];
    Position *from = g_line_tiles.elements;
    for (int n = g_line_tiles.count; n; n--, to++, from++)
        to->assign(from);
    if (g_line_tiles.count > 0)
        g_line_tiles.count = 0;
    return 1;
}

int MineLayer::own_add_tile_to_lay(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (laying_order == 0) {
        int index = tile_list.count;
        tile_list.set_size_called(index + 1, -1, 1);
        tile_list.elements[index].copy(Position(x, y, z));
        if (can_lay_at(tile_list.elements[0].x, tile_list.elements[0].y,
                       tile_list.elements[0].z)
            || next_tile_in_list()) {
            laying_order = 4;
            return 1;
        }
    } else if (laying_order == 4) {
        int index = tile_list.count;
        array_set_size(&tile_list, index + 1);
        tile_list.elements[index].copy(Position(x, y, z));
        return 1;
    }
    return 0;
}

void MineLayer::own_clear_tiles_to_lay()
{
    array_remove_all(&tile_list);
    laying_order = 0;
}

int MineLayer::own_has_tiles_to_lay()
{
    return laying_order != 0;
}

int MineLayer::own_next_laying_x()
{
    switch (laying_order) {
    case 1:
    case 2:
    case 3:
        return next_tile.x;
    case 4:
        if (tile_list.count > 0)
            return tile_list.elements[0].x;
    }
    return tile_x();
}

int MineLayer::own_next_laying_y()
{
    switch (laying_order) {
    case 1:
    case 2:
    case 3:
        return next_tile.y;
    case 4:
        if (tile_list.count > 0)
            return tile_list.elements[0].y;
    }
    return tile_y();
}

int MineLayer::own_next_laying_layer()
{
    switch (laying_order) {
    case 1:
    case 2:
    case 3:
        return next_tile.z;
    case 4:
        if (tile_list.count > 0)
            return tile_list.elements[0].z;
    }
    return layer();
}

int MineLayer::own_find_next_laying_tile()
{
    if (laying_order == 0)
        return 0;
    switch (laying_order) {
    case 1:
        if (next_tile_row_by_row())
            return 1;
        break;
    case 2:
        if (next_tile_every_other())
            return 1;
        break;
    case 3:
        if (next_tile_by_chance())
            return 1;
        break;
    case 4:
        if (next_tile_in_list())
            return 1;
        break;
    }
    laying_order = 0;
    return 0;
}

int MineLayer::own_is_laying_area()
{
    if (laying_order == 1 || laying_order == 2 || laying_order == 3)
        return 1;
    return 0;
}

int MineLayer::own_is_laying_in_rows()
{
    return laying_order == 1;
}

int MineLayer::own_is_laying_every_other()
{
    return laying_order == 2;
}

int MineLayer::own_is_laying_by_chance()
{
    return laying_order == 3;
}

int MineLayer::own_is_laying_tiles()
{
    return laying_order == 4;
}

// --- the array of positions' SetSize ------------------------------------------

void PositionArray::set_size_called(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// --- its part ----------------------------------------------------------------

int Mine::own_set_player_part(PlayerPart *part)
{
    owner_part = part;
    return 1;
}

PlayerPart *Mine::own_player_part()
{
    return owner_part;
}
