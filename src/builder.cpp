// The vehicles that build (BuilderVehicle, src/builder.h): what a script
// asks of them, their list of points and the frames they're drawn in. The
// step of their work (0x43afb0), what it does to the ground (0x43c4c0 to
// 0x43ea50) and the way of a bridge two wide (0x440820, 0x447450) aren't here;
// the other ways are in src/ways.cpp, the corners in src/builderground.cpp.
#include <windows.h>
#include "builder.h"
#include "points.h"
#include "building.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "transport.h"
#include "objectkind.h"

// The null object the builders store in a slot they clear: 0, in .rdata
static CountedObject *const DAT_0072d2e0 = 0;

// By tile: its ground and what stands on it (src/vehicle.cpp), and a byte
// that's 'A' where a tunnel can't be dug
extern "C" DWORD g_tiles[256][256];
extern "C" BYTE DAT_007b00a0[256][256];

// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);
// Room for an effect, from its pool
extern "C" void *__stdcall allocate_effect(unsigned size);

// Whether a point is one a work can be done at, and the points of a list
extern "C" int __stdcall FUN_0043fc90(int work, int x, int y, int layer,
                                      const Position *position, const RECT *edges, int own,
                                      int any);
extern "C" int __stdcall FUN_0043fae0(int work, PositionArray *list, const Position *last,
                                      const Position *position, const RECT *edges, int own,
                                      int any);
extern "C" void __stdcall FUN_0043fbe0(int work, PositionArray *list, Type_0042cb30 from,
                                       Type_0042cb30 to, const Position *position,
                                       const RECT *edges, int own);

// --- the parts of its functions they have inline ----------------------------

// The works by the points they take: along a list on the surface; the two
// that change a tile at a time, by its corners; and those in the tunnels.
// Inline functions compile to other code.
#define ON_SURFACE (work == 2 || work == 3 || work == 4 || work == 9)
#define ON_TILES (work == 5 || work == 6)
#define IN_TUNNELS (work == 7 || work == 8)

static __forceinline ParameterValue *values_of(int entry)
{
    return g_parameters.groups.elements[entry >> 16].entry((WORD)entry)->values;
}

static __forceinline void end_effect(PuffSource *&slot)
{
    if (slot)
        slot->FUN_005461a0();
    clear(slot, DAT_0072d2e0);
}

static __forceinline void end_effects(BuilderVehicle *builder)
{
    end_effect(builder->field_230[0]);
    end_effect(builder->field_230[1]);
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
    list->FUN_00416040(index + 1, -1, 1);
    list->elements[index].copy(point);
}

// Whether it's in the state of the actions 0x19 and 0x1a
static __forceinline int is_working(const BuilderVehicle *builder)
{
    return builder->action_state == 0x42 || builder->action_state == 0x43 || builder->action_state == 0x44
        || builder->action_state == 0x45 || builder->action_state == 0x46;
}

// --- its second array -------------------------------------------------------

int GroundPointArray::FUN_0044c290(Stream *stream)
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
        Type_0044c530 element;
        read_value(stream, element.field_0);
        read_value(stream, element.field_1);
        read_value(stream, element.field_2);
        read_value(stream, element.field_3);
        read_value(stream, element.field_4);
        read_value(stream, element.field_8);
        read_value(stream, element.field_c);
        int index = this->count;
        FUN_0044c530(index + 1, -1, 1);
        elements[index] = element;
    }
    return 1;
}

int GroundPointArray::FUN_0044c400(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Type_0044c530 &element = elements[i];
        write_value(stream, element.field_0);
        write_value(stream, element.field_1);
        write_value(stream, element.field_2);
        write_value(stream, element.field_3);
        write_value(stream, element.field_4);
        write_value(stream, element.field_8);
        write_value(stream, element.field_c);
    }
    return 1;
}

void GroundPointArray::FUN_0044c530(int size, int grow, int release)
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
        elements = (Type_0044c530 *)allocate_cleared(size * sizeof *elements);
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
        Type_0044c530 *data = (Type_0044c530 *)allocate_cleared(room * sizeof *data);
        memcpy(data, elements, count * sizeof *data);
        construct_elements(&data[count], size - count);
        deallocate(elements);
        elements = data;
        count = size;
        this->room = room;
    }
}

// --- made, let go of --------------------------------------------------------

int BuilderVehicle::FUN_0043a340(int entry)
{
    if (!FUN_004a5ca0(entry))
        return 0;
    if (values()->field_c8 != -1
        && (values_of(values()->field_c8)[0].word & OBJECT_BUILDING) == OBJECT_BUILDING)
        field_1b8 = 1;
    else
        field_1b8 = 0;
    return 1;
}

void BuilderVehicle::FUN_0043a3b0()
{
    clear(field_19c, DAT_0072d2e0);
    clear(field_1a0, DAT_0072d2e0);
    clear(field_1f0, DAT_0072d2e0);
    clear(field_1f4, DAT_0072d2e0);
    end_effects(this);
    FUN_004a6ef0();
}

static __forceinline void leave(BuilderVehicle *builder, MapObject *&slot,
                                Level *level)
{
    if (slot && slot->player_part() && slot->player_part()->get_level() == level) {
        clear(slot, DAT_0072d2e0);
        builder->work = 0;
    }
}

void BuilderVehicle::FUN_0043a540(Level *level)
{
    FUN_004a6f70(level);
    leave(this, field_19c, level);
    leave(this, field_1a0, level);
    leave(this, field_1f0, level);
    leave(this, field_1f4, level);
}

void BuilderVehicle::FUN_0043a730(int a)
{
    FUN_0043f8a0();
    FUN_004a6000(a);
}

// Its state read. The facing is read twice, as it's written twice.
int BuilderVehicle::FUN_0043a750(Stream *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_value(stream, work);
    read_object(stream, field_19c);
    read_object(stream, field_1a0);
    read_value(stream, field_1a4);
    read_value(stream, field_1a5);
    read_value(stream, field_1a6);
    read_value(stream, field_1a7);
    read_value(stream, field_1a8);
    read_value(stream, field_1a9);
    read_value(stream, field_1aa);
    read_value(stream, field_1ab);
    read_value(stream, animation_frames_left);
    read_value(stream, field_1b0);
    read_value(stream, field_1b4);
    read_value(stream, field_1a7);
    read_value(stream, field_1b8);
    if (!points.FUN_00438790(stream))
        stream->status = STATUS_MISUSE;
    read_position(stream, field_1d0);
    read_position(stream, field_1d6);
    if (!field_1dc.FUN_0044c290(stream))
        stream->status = STATUS_MISUSE;
    read_object(stream, field_1f0);
    read_object(stream, field_1f4);
    read_value(stream, field_1f8);
    read_value(stream, field_1fc);
    read_value(stream, field_200);
    read_value(stream, field_204);
    read_value(stream, field_208);
    read_value(stream, field_20c);
    read_value(stream, field_210);
    if (!field_214.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, point_index);
    read_value(stream, field_228);
    read_value(stream, field_22c);
    read_value(stream, field_22d);
    for (int i = 0; i < 2; i++)
        read_object(stream, field_230[i]);
    return 1;
}

int BuilderVehicle::FUN_0043ab20(Stream *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    write_value(stream, work);
    stream->write_object(field_19c);
    stream->write_object(field_1a0);
    write_value(stream, field_1a4);
    write_value(stream, field_1a5);
    write_value(stream, field_1a6);
    write_value(stream, field_1a7);
    write_value(stream, field_1a8);
    write_value(stream, field_1a9);
    write_value(stream, field_1aa);
    write_value(stream, field_1ab);
    write_value(stream, animation_frames_left);
    write_value(stream, field_1b0);
    write_value(stream, field_1b4);
    write_value(stream, field_1a7);
    write_value(stream, field_1b8);
    if (!points.FUN_00438870(stream))
        stream->status = STATUS_MISUSE;
    write_position(stream, field_1d0);
    write_position(stream, field_1d6);
    if (!field_1dc.FUN_0044c400(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(field_1f0);
    stream->write_object(field_1f4);
    write_value(stream, field_1f8);
    write_value(stream, field_1fc);
    write_value(stream, field_200);
    write_value(stream, field_204);
    write_value(stream, field_208);
    write_value(stream, field_20c);
    write_value(stream, field_210);
    if (!field_214.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, point_index);
    write_value(stream, field_228);
    write_value(stream, field_22c);
    write_value(stream, field_22d);
    for (int i = 0; i < 2; i++)
        stream->write_object(field_230[i]);
    return 1;
}

void BuilderVehicle::FUN_0043ae70(Class_0072eaac *cursors)
{
    FUN_004a9160(cursors);
}

// Given to a player whose number isn't among its last one's friends, it
// forgets its work
void BuilderVehicle::FUN_0043ae80(PlayerPart *part, int b)
{
    PlayerPart *own = player_part();
    if (!own->is_friend(part))
        FUN_0043bce0(1);
    FUN_004a7e20(part, b);
}

void BuilderVehicle::FUN_0043aed0()
{
    FUN_004a7db0();
    end_effects(this);
}

void BuilderVehicle::FUN_0043af70()
{
    CActive::FUN_00411e70();
    if (action_state == 0x44
        && (work == 3 || work == 4 || work == 7 || work == 8 || work == 9))
        FUN_0044a350();
}

// Whether it has ground to put right when its work ends: not with a building,
// the work 2, or 5 and 6 without the two at +0x204
#define CHANGES_GROUND                                                                            \
    (!(work == 1 || work == 2                                                                     \
       || (work == 5 || work == 6) && !field_204 && !field_208))

// --- its action -------------------------------------------------------------

void BuilderVehicle::FUN_0043b860()
{
    int action = asked_action.action;
    if (action >= 0x19 && action <= 0x1a) {
        if (action_state == 0 || action_state > 0x3e && action_state <= 0x47)
            FUN_0043b8b0();
        else
            FUN_004a8980();
    } else {
        if (action_state >= 0x3f && action_state <= 0x47)
            FUN_0043bce0(0);
        else
            FUN_004a8980();
    }
}

// The two actions, taken up while it's at rest or at work already: over to
// the next step if it's where it can work from, on its way if not
void BuilderVehicle::FUN_0043b8b0()
{
    UnitAction action;
    action.action_object.object = 0;
    action.FUN_0043bc50(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, DAT_0072d2e0);
    switch (action.action) {
    case 0x1a:
        if (work >= 2 && work <= 9 && FUN_0049bd90_s288()
            && FUN_0043f570(tile_x(), tile_y(), layer())) {
            set_done(0);
            if (!is_working(this)) {
                set_state(0x3f);
            } else {
                FUN_0043f8a0();
                if (CHANGES_GROUND)
                    set_timed_flags(1);
                FUN_0043c240();
                if (timed_flags & 0x20)
                    clear_flags(0x20);
                set_state(0x46);
            }
        } else if (!is_working(this)) {
            set_done(1);
            set_state(0);
        } else {
            FUN_0043f8a0();
            if (CHANGES_GROUND)
                set_timed_flags(1);
            FUN_0043c240();
            set_done(0);
            if (timed_flags & 0x20)
                clear_flags(0x20);
            set_state(0x45);
        }
        break;
    case 0x19:
        if (work == 1) {
            int z = layer();
            int y = tile_y();
            int x = tile_x();
            if (field_1a0
                && ((PlacedObject *)field_1a0)->FUN_0054a420(field_1a4, field_1a5, field_1a6,
                                                             field_1a7, x, y, z)) {
                set_done(0);
                if (!is_working(this)) {
                    set_state(0x3f);
                } else {
                    FUN_0043f8a0();
                    FUN_0043c240();
                    if (timed_flags & 0x20)
                        clear_flags(0x20);
                    set_state(0x46);
                }
            } else if (!is_working(this)) {
                set_done(1);
                set_state(0);
            } else {
                FUN_0043f8a0();
                FUN_0043c240();
                if (timed_flags & 0x20)
                    clear_flags(0x20);
                set_done(0);
                set_state(0x45);
            }
        } else if (!is_working(this)) {
            set_done(1);
            set_state(0);
        } else {
            FUN_0043f8a0();
            FUN_0043c240();
            if (timed_flags & 0x20)
                clear_flags(0x20);
            set_done(0);
            set_state(0x45);
        }
        break;
    }
    let_go(action.action_object.object);
}

void BuilderVehicle::FUN_0043bce0(int all)
{
    switch (action_state) {
    case 0x3f:
        set_state(0x47);
        break;
    case 0x40:
        set_state(0x41);
        break;
    case 0x42:
    case 0x43:
    case 0x44:
        FUN_0043f8a0();
        if (CHANGES_GROUND)
            set_timed_flags(1);
        FUN_0043c240();
        if (timed_flags & 0x20)
            clear_flags(0x20);
        set_state(0x45);
        break;
    case 0x46:
        if (timed_flags & 0x20)
            clear_flags(0x20);
        set_state(0x45);
        break;
    }
    end_effects(this);
    if (all) {
        work = 0;
        clear(field_19c, DAT_0072d2e0);
        clear(field_1a0, DAT_0072d2e0);
        points.FUN_00416040(0, -1, 1);
        field_1d0.z = 0;
        field_1d6.z = 0;
        clear(field_1f0, DAT_0072d2e0);
        clear(field_1f4, DAT_0072d2e0);
        point_index = -1;
        field_1b4 = -1;
        field_204 = 0;
        field_208 = 0;
    }
}

void BuilderVehicle::FUN_0043bf60()
{
    FUN_004a8f40();
    FUN_0043bce0(1);
}

// The first frame of a pair, and how many there are to the last
#define PLAY(first, last)                                                                         \
    set_frame(this, 2, values()->first);                                                             \
    animation_frames_left = values()->last - values()->first;                                     \
    field_1b0 = 1

void BuilderVehicle::FUN_0043bf80()
{
    switch (work) {
    case 1:
    case 2:
        PLAY(field_f4, field_f8);
        break;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            PLAY(field_f4, field_f8);
        } else {
            PLAY(field_124, field_128);
        }
        break;
    case 3:
    case 4:
        PLAY(field_124, field_128);
        break;
    case 7:
    case 8:
    case 9:
        PLAY(field_10c, field_110);
        break;
    }
}

void BuilderVehicle::FUN_0043c0d0()
{
    switch (work) {
    case 1:
    case 2:
        PLAY(field_fc, field_100);
        break;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            PLAY(field_fc, field_100);
        } else {
            FUN_0044a350();
            PLAY(field_12c, field_130);
        }
        break;
    case 3:
    case 4:
        FUN_0044a350();
        PLAY(field_12c, field_130);
        break;
    case 7:
    case 8:
    case 9:
        FUN_0044a350();
        PLAY(field_114, field_118);
        break;
    }
}

void BuilderVehicle::FUN_0043c240()
{
    int first = 0;
    int last = 0;
    switch (work) {
    case 1:
    case 2:
        first = values()->field_104;
        last = values()->field_108;
        break;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            first = values()->field_104;
            last = values()->field_108;
        } else {
            end_effects(this);
            first = values()->field_134;
            last = values()->field_138;
        }
        break;
    case 3:
    case 4:
        end_effects(this);
        first = values()->field_134;
        last = values()->field_138;
        break;
    case 7:
    case 8:
    case 9:
        end_effects(this);
        first = values()->field_11c;
        last = values()->field_120;
        break;
    }
    set_frame(this, 2, first);
    if (first < last) {
        field_1b0 = 1;
        animation_frames_left = last - first;
    } else {
        field_1b0 = -1;
        animation_frames_left = first - last;
    }
}

// Whether a tile is right beside a point, and not across a corner
static __forceinline int is_beside(int x, int y, const Position *point)
{
    return absolute(x - point->x) == 0 && absolute(y - point->y) == 1
        || absolute(x - point->x) == 1 && absolute(y - point->y) == 0;
}

int BuilderVehicle::FUN_0043f570(int x, int y, int z)
{
    if (work == 2) {
        if (points.count <= 0 || z)
            return 0;
        if (!is_beside(x, y, points.elements))
            return 0;
        if (field_1b8 == 1 && field_1f0
            && !((Building *)field_1f0)->FUN_0042d460(points.elements, x, y))
            return 0;
        return 1;
    }
    if (work == 3 || work == 4 || work == 9) {
        if (work == 3) {
            if (field_1d6.z && x == field_1d6.x && y == field_1d6.y)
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
        if (field_204 || field_208) {
            if (absolute(x - field_1a8) <= 1 && absolute(y - field_1a9) <= 1)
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
void BuilderVehicle::FUN_0043f8a0()
{
    RECT edges;
    RECT near_edges;
    RECT tiles;
    switch (work) {
    case 3:
        if (points.count > 0 && field_1b4 >= 0) {
            Position *point = points.elements;
            set_rect(tiles, point->x - 3, point->y - 3, point->x + 4,
                     point->y + 4);
            player_part()->get_level()->ground_changed(&tiles, 0);
            FUN_00445750();
        }
        break;
    case 4:
        if (points.count > 0 && field_1b4 >= 0) {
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
            FUN_00445750();
        }
        break;
    case 5:
    case 6:
        if ((field_204 || field_208) && field_1b4 >= 0)
            player_part()->get_level()->ground_changed(&field_214, 0);
        break;
    }
}

// --- its points -------------------------------------------------------------

void BuilderVehicle::FUN_0043fa50(PositionArray *list, int x, int y, int z, int to_x, int to_y,
                                  int to_z)
{
    Position from((WORD)x, (WORD)y, 0);
    Position to((WORD)to_x, (WORD)to_y, 0);
    if (list->count > 0)
        list->count = 0;
    FUN_0043fbe0(work, list, by_value(from), by_value(to), &position,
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
int __stdcall FUN_0043fae0(int work, PositionArray *list, const Position *last,
                           const Position *position, const RECT *edges, int own, int any)
{
    int layer = own ? position->z >> 13 : 0;
    while (list->count) {
        Position *point = list->elements;
        point->z = (WORD)FUN_0043fc90(work, point->x, point->y, layer, position,
                                      edges, own, any);
        if (list->elements->z
            && (list->count == 1 || distance(last, list->elements) >= 4))
            return 1;
        remove_first(list);
    }
    return 0;
}

void __stdcall FUN_0043fbe0(int work, PositionArray *list, Type_0042cb30 from, Type_0042cb30 to,
                            const Position *position, const RECT *edges, int own)
{
    int layer = own ? position->z >> 13 : 0;
    line_tiles(from, to, work == 9 ? 2 : 1, list);
    int count = list->count;
    for (int i = 0; i < count; i++) {
        Position *point = &list->elements[i];
        point->z = (WORD)FUN_0043fc90(work, point->x, point->y, layer, position,
                                      edges, own, 0);
    }
}

static inline int kind(DWORD cell)
{
    return cell & 15;
}

int __stdcall FUN_0043fc90(int work, int x, int y, int layer, const Position *position,
                           const RECT *edges, int own, int any)
{
    DWORD cell;
    if (!(any && work == 3
          || (cell = g_tiles[y][x], (WORD)DAT_0073a890 & 1 << ground(cell, layer))
              && (layer || kind(cell) != 6))) {
        if (work != 4 || layer || kind(cell) != 11 && kind(cell) != 12)
            return 0;
    } else {
        if (work == 2 && FUN_0042a240(x, y, layer, edges))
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

// Its points done, the works 5 and 6 have the tiles of its second array left
// to change: where it stands to do so, and the rectangle around them
int BuilderVehicle::FUN_00440040()
{
    field_204 = 0;
    field_208 = 0;
    if (FUN_0043ff80())
        return 1;
    if (!field_210 || field_1dc.count <= 0)
        return 0;
    field_210 = 0;
    if (work == 5) {
        field_1a8 = (BYTE)tile_x();
        field_1a9 = (BYTE)tile_y();
    } else if (field_1d0.z != 0xffff
               && (absolute((high_byte(position.x)) - field_1d0.x) == 1
                   || absolute((high_byte(position.y)) - field_1d0.y) == 1)
               && kind(g_tiles[field_1d0.y][field_1d0.x]) == 5) {
        field_1a8 = (BYTE)field_1d0.x;
        field_1a9 = (BYTE)field_1d0.y;
    } else {
        field_1a8 = (BYTE)tile_x();
        field_1a9 = (BYTE)tile_y();
    }
    field_1aa = 0;
    switch ((signed char)field_22d) {
    case 0:
        field_1ab = 0;
        break;
    case 1:
        field_1ab = 0x80;
        break;
    case 2:
        field_1ab = 0xc0;
        break;
    case 3:
        field_1ab = 0x40;
        break;
    default:
        field_1ab = 0;
        break;
    }
    field_1ab = (BYTE)(field_1ab - (BYTE)values()->field_f0) & 0xe0;
    field_208 = 1;
    int count = field_20c = field_1dc.count;
    field_1b4 = 100;
    field_214.left = 0xff;
    field_214.right = 0;
    field_214.top = 0xff;
    field_214.bottom = 0;
    for (int i = 0; i < count; i++) {
        lower(field_214.left, field_1dc.elements[i].field_0);
        raise(field_214.right, field_1dc.elements[i].field_0);
        lower(field_214.top, field_1dc.elements[i].field_1);
        raise(field_214.bottom, field_1dc.elements[i].field_1);
    }
    field_214.left -= 3;
    field_214.top -= 3;
    field_214.right += 4;
    field_214.bottom += 4;
    return 1;
}

int BuilderVehicle::FUN_0044a2c0(Position *out)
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
    if (builder->mesh->FUN_005f0030(number, builder->heading, &point)) {
        if (slot)
            slot->FUN_005461a0();
        position.x = builder->position.x + point.x;
        position.y = builder->position.y + point.y;
        position.z = builder->position.z + point.z;
        angles[0] = builder->heading + 0x80;
        PuffSource *room = (PuffSource *)allocate_effect(sizeof(PuffSource));
        PuffSource *effect = room ? room->construct() : 0;
        let_go(slot);
        slot = effect;
        slot->make_from_entry(builder->values()->field_140);
        slot->FUN_00546100();
        effect_of(slot)->set_seen_by(builder->FUN_00477df0());
        slot->place_at(&position, angles, 1);
        slot->FUN_005460e0();
        slot->FUN_00545d80(builder);
    }
}

void BuilderVehicle::FUN_0044a350()
{
    if (values()->field_140 != -1) {
        Position point(0, 0, 0);
        Position position(0, 0, 0);
        BYTE angles[3];
        angles[2] = angles[1] = angles[0] = 0;
        make_effect(this, field_230[0], 0x24, position, point, angles);
        make_effect(this, field_230[1], 0x25, position, point, angles);
    }
}

// --- what the scripts ask of it ---------------------------------------------

void BuilderVehicle::FUN_0044a5e0()
{
    FUN_00535e10(0x19);
}

void BuilderVehicle::FUN_0044a610()
{
    FUN_00535e10(0x1a);
}

int BuilderVehicle::FUN_0044a640()
{
    return work && (action_state == 0x3f || action_state == 0x40 || is_working(this));
}

// A building to put at a tile: one of the kind 0x19 is made the one that
// goes with its place (0x42ff60)
void BuilderVehicle::FUN_0044a6b0(int x, int y, int z, int facing, int entry)
{
    if (!is_in_level(x, y, z) || !FUN_00414e20(facing) || !FUN_00414e40(entry))
        return;
    FUN_0043bce0(1);
    field_1a4 = (BYTE)x;
    field_1a5 = (BYTE)y;
    field_1a7 = (BYTE)(facing << 6);
    work = 1;
    field_1a6 = (BYTE)z;
    if (values_of(entry)[0x7c / 4].word == 0x19)
        entry = FUN_0042ff60(entry, field_1a6);
    MapObject *building = make_map_object(entry, player_part(), 1);
    let_go(field_19c);
    field_19c = building;
    int other = building->entry_values[0xac / 4];
    if (other != -1) {
        MapObject *second = make_map_object(other, player_part(), 1);
        hold(field_1a0, second);
        let_go(second);
    } else {
        hold(field_1a0, building);
    }
}

void BuilderVehicle::FUN_0044a880(int work)
{
    FUN_0043bce0(1);
    if (work >= 2 && work <= 9)
        this->work = (WORD)work;
}

int BuilderVehicle::FUN_0044a8d0()
{
    return work;
}

int BuilderVehicle::FUN_0044a900()
{
    return FUN_00667c90_s277(tile_x(), tile_y(), layer());
}

int BuilderVehicle::FUN_0044a960(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (work == 1) {
        if (field_1a0)
            return ((PlacedObject *)field_1a0)->FUN_0054a420(field_1a4, field_1a5, field_1a6,
                                                             field_1a7, x, y, z);
    } else if (work >= 2 && work <= 9) {
        return FUN_0043f570(x, y, z);
    }
    return 0;
}

int BuilderVehicle::FUN_0044aee0()
{
    return field_1a9;
}

int BuilderVehicle::FUN_0044af10()
{
    return field_1aa;
}

// The points from one place to another, before they go to its list: one array
// for each kind of work
extern "C" BYTE DAT_0075e344;           // which have been made

POINTS(DAT_0075e300, FUN_0044b7b0)
POINTS(DAT_0075e318, FUN_0044b7f0)
POINTS(DAT_0075e330, FUN_0044b830)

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
    list->FUN_00416040(count + points.count, -1, 1);
    copy_elements(&list->elements[count], points.elements, points.count);
}

// The way between two places in tiles, set by 0x44b790 and handed over by value
#define WAY(find, x, y, to_x, to_y, list)                                                         \
    {                                                                                             \
        Position from(Position::unset);                                                           \
        Position to(Position::unset);                                                             \
        find(*(Type_0042cb30 *)from.FUN_0044b790((WORD)(x), (WORD)(y), 1),                        \
             *(Type_0042cb30 *)to.FUN_0044b790((WORD)(to_x), (WORD)(to_y), 1), list);             \
    }

int BuilderVehicle::FUN_0044af60(int x, int y, int z, int to_x, int to_y, int to_z)
{
    if (!is_in_level(x, y, z) || !is_in_level(to_x, to_y, to_z))
        return 0;
    if (ON_SURFACE) {
        if (z == 1 || to_z == 1)
            return 0;
        if (!points.count) {
            FUN_0043fa50(&points, x, y, z, to_x, to_y, to_z);
            while (points.count) {
                if (points.elements->z)
                    return 1;
                remove_first(&points);
            }
            return 0;
        }
        NEED(DAT_0075e330, DAT_0075e344, 1, FUN_0044b830)
        FUN_0043fa50(&DAT_0075e330, x, y, z, to_x, to_y, to_z);
        append(&points, DAT_0075e330);
        if (DAT_0075e330.count > 0)
            DAT_0075e330.count = 0;
        return 1;
    }
    if (ON_TILES) {
        if (z == 1 || to_z == 1 || points.count > 0 || field_204 || field_208)
            return 0;
        if (work == 5)
            return FUN_00447450(x, y, z, to_x, to_y, to_z);
        return FUN_00449280(x, y, z, to_x, to_y, to_z);
    }
    if (work == 7) {
        if (z != 1 || to_z != 1)
            return 0;
        if (!points.count) {
            point_index = 0;
            WAY(FUN_00443d40, x, y, to_x, to_y, &points)
            for (; point_index < points.count; point_index++) {
                Position &point = points.elements[point_index];
                if (point.z == 1 && !(g_tiles[point.y][point.x] & 0x80000))
                    return 1;
            }
            points.FUN_00416040(0, -1, 1);
            return 0;
        }
        NEED(DAT_0075e318, DAT_0075e344, 2, FUN_0044b7f0)
        WAY(FUN_00443d40, x, y, to_x, to_y, &DAT_0075e318)
        append(&points, DAT_0075e318);
        if (DAT_0075e318.count > 0)
            DAT_0075e318.count = 0;
        return 1;
    }
    if (work == 8) {
        if (z != 1 || to_z != 1)
            return 0;
        if (!points.count) {
            point_index = 0;
            WAY(FUN_00444080, x, y, to_x, to_y, &points)
            for (; point_index < points.count; point_index++) {
                Position &point = points.elements[point_index];
                if (point.z == 1 && !(g_tiles[point.y][point.x] & 0x80000))
                    return 1;
            }
            points.FUN_00416040(0, -1, 1);
            return 0;
        }
        NEED(DAT_0075e300, DAT_0075e344, 4, FUN_0044b7b0)
        WAY(FUN_00444080, x, y, to_x, to_y, &DAT_0075e300)
        int count = points.count;
        array_set_size_step(&points, count + DAT_0075e300.count, -1, 1);
        copy_elements(&points.elements[count], DAT_0075e300.elements, DAT_0075e300.count);
        if (DAT_0075e300.count > 0)
            DAT_0075e300.count = 0;
        return 1;
    }
    return 0;
}

int BuilderVehicle::FUN_0044b8a0(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    Position point((WORD)x, (WORD)y, 0);
    if (ON_SURFACE) {
        if (z == 1)
            return 0;
        Level *level = player_part()->get_level();
        point.z = (WORD)FUN_0043fc90(work, point.x, point.y, z, &position,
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
            || DAT_007b00a0[point.y][point.x] == 'A')
            return 0;
        point.z = 1;
        add(&points, point);
        if (points.count == 1)
            point_index = 0;
        return 1;
    }
    return 0;
}

int BuilderVehicle::FUN_0044bab0(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    if (ON_SURFACE) {
        if (z == 1)
            return 0;
        Level *level = player_part()->get_level();
        return FUN_0043fc90(work, x, y, z, &position, &level->edges, 1, 0);
    }
    if (ON_TILES)
        return 0;
    if (IN_TUNNELS) {
        if (z != 1 || g_tiles[(WORD)y][(WORD)x] & 0x80000)
            return 0;
        return DAT_007b00a0[(WORD)y][(WORD)x] != 'A';
    }
    return 0;
}

void BuilderVehicle::FUN_0044bbd0()
{
    WORD work = this->work;
    FUN_0043bce0(1);
    this->work = work;
}

int BuilderVehicle::FUN_0044bc10()
{
    if (ON_SURFACE) {
        if (points.count > 0)
            return points.elements->x;
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return field_1a8;
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].x;
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].x;
    }
    return tile_x();
}

int BuilderVehicle::FUN_0044bd10()
{
    if (ON_SURFACE) {
        if (points.count > 0)
            return points.elements->y;
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return field_1a9;
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].y;
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count)
            return points.elements[point_index].y;
    }
    return tile_y();
}

int BuilderVehicle::FUN_0044be10()
{
    if (ON_SURFACE) {
        if (points.count > 0)
            return 0;
    } else if (ON_TILES) {
        if (field_204 || field_208)
            return 0;
        if (points.count > 0 && point_index < points.count)
            return 0;
    } else if (IN_TUNNELS) {
        if (points.count > 0 && point_index < points.count)
            return 1;
    }
    return layer();
}

int BuilderVehicle::FUN_0044bec0()
{
    if (ON_SURFACE)
        return points.count > 0;
    if (ON_TILES) {
        if (field_204 || field_208)
            return 1;
        return points.count > 0 && point_index < points.count;
    }
    if (IN_TUNNELS)
        return points.count > 0 && point_index < points.count;
    return 0;
}

int BuilderVehicle::FUN_0044bf60()
{
    if (ON_SURFACE) {
        int layer = position.z >> 13;
        if (points.count) {
            field_1d6.copy(field_1d0);
            field_1d0.copy(points.elements[0]);
            field_1d0.z = 1;
            remove_first(&points);
            if (points.count) {
                if (work == 2 && field_1b8 == 1) {
                    Level *level = player_part()->get_level();
                    if (FUN_0043fae0(work, &points, &field_1d0, &position, &level->edges,
                                     1, 1))
                        return 1;
                } else {
                    while (points.count) {
                        Level *level = player_part()->get_level();
                        Position *point = &points.elements[0];
                        point->z = (WORD)FUN_0043fc90(work, point->x,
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
        if (!field_204 && !field_208)
            point_index++;
        if (point_index >= points.count)
            points.FUN_00416040(0, -1, 1);
        return FUN_00440040();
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
