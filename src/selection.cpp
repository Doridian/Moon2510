// What's selected (GameInterface, src/game.h): an object added to it or
// taken out, the ones no longer live dropped, and what the interface shows
// of it; and the mouse's buttons, which select or give an order.
#include <windows.h>
#include <string.h>
#include "found.h"
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "keys.h"
#include "lists.h"
#include "params.h"
#include "script.h"
#include "mission.h"
#include "view.h"
#include "dialog.h"
#include "spans.h"
#include "transport.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "turnflags.h"
#include "race.h"
#include "objectkind.h"

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_frame_count;           // the tick
extern "C" unsigned g_panels_shown;     // bits: the panels shown
extern "C" int DAT_00745710;            // whether the panel goes back to its first tab as
                                        // something's clicked
extern "C" MapObject *DAT_009dcd10;         // the object the mouse is over
extern "C" int DAT_007456f8;            // whether a drag selects by the camera
extern "C" int g_camera_direction;      // the current camera's record
extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall FUN_00652a70(int a);

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// Whether a camera shows the surface
static __forceinline int surface(const Camera *camera)
{
    return g_camera_records.elements[camera->record_index].field_84 == 0;
}

// Whether the current view's camera does; 0 if there's none
static __forceinline int surface_shown()
{
    View *view = current_view();
    return view ? surface(view->cameras[view->camera_index]) : 0;
}

// A slot set to share an object, the old one let go of after
template <class T>
static __forceinline void share_object(T *&slot, CountedObject *object)
{
    T *old = slot;
    slot = (T *)object;
    if (object)
        ++object->references;
    release(old);
}

// An element of a list
static __forceinline CountedObject *at(const ListSlot *slot, int i)
{
    return slot->array->elements[i];
}

// Whether a list has a live element, the ones before it that aren't let go of
static __forceinline int live(ListSlot *slot)
{
    slot->FUN_00495e80();
    return slot->array != 0;
}

// Whether it has any, live or not
static __forceinline int some(const ListSlot *slot)
{
    return slot->array && slot->array->count > 0;
}

// Whether an object is a part's
static __forceinline int is_of(MapObject *object, PlayerPart *part)
{
    return object->player_part() == part;
}

// Whether two positions are the same
static __forceinline int same(const Position &a, const Position &b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Whether nothing can be ordered: the game's paused, in a game of several
// machines
static __forceinline int stopped()
{
    return is_paused() && g_turn_flags & TURNS_NETWORK;
}

// The keys that change what a click does: control 1, alt 2
#define CONTROL() (g_keyboard[0x1d] & 0x80 || g_keyboard[0x9d] & 0x80)
#define ALT() (g_keyboard[0x38] & 0x80 || g_keyboard[0xb8] & 0x80)
static __forceinline BYTE held_keys()
{
    if (CONTROL())
        return 1;
    if (ALT())
        return 2;
    return 0;
}

// A text put in a string, if there is one
static __forceinline void put(WideText &string, const WCHAR *text)
{
    if (text)
        string.assign(text);
}

// --- the list ---------------------------------------------------------------

void ListSlot::FUN_00495e80()
{
    if (!array)
        return;
    int i = -1;
    if (!List<Inline>::next_live(array, i) && array) {
        array->deleting_destructor(1);
        array = 0;
    }
}

// A list given back if it has no live element
static __forceinline void tidy(ListSlot *slot)
{
    int i = -1;
    if (slot->array && !slot->next(&i))
        FUN_0056d130(&slot->array);
}

// Whether it has one, after that
static __forceinline int any(ListSlot *slot)
{
    tidy(slot);
    return slot->array != 0;
}

static __forceinline void add(ListSlot *slot, CountedObject *object)
{
    if (!slot->array)
        slot->array = (ObjectArray *)new_array((OrderArray *)0);
    ::add(slot->array, object);
}

int GameInterface::FUN_0047fed0(CActive *unit, int told, int level)
{
    if (!(unit->flags & 4) && !is_kind(unit, OBJECT_UNIT_LIST))
        return 1;
    if (unit->player_part()->get_level_index() != level_index)
        return 1;
    if (unit->entry_values[0x13] & 0x10)
        return 1;
    int i = -1;
    while (List<ByDestructor>::next_live(selected[level].array, i)) {
        if (selected[level].array->elements[i] == unit)
            return 1;
        if (unit->FUN_0040def0() && at(&selected[level], i) == unit->FUN_0040def0())
            return 1;
    }
    if (any(&selected[level]) && bit_of(unit->player_part()) != bit_of(part))
        return 1;
    if (any(&selected[level]) && (is_kind(unit, OBJECT_BUILDING)
        || is_kind(unit, OBJECT_TRANSPORT)))
        return 1;
    if (is_kind(unit, 0x40101) && !is_kind(unit, OBJECT_TRANSPORT))
        return 1;
    tidy(&selected[level]);
    if (selected[level].array) {
        int first = -1;
        List<ByDestructor>::next_live(selected[level].array, first);
        MapObject *selected = (MapObject *)this->selected[level].array->elements[first];
        if ((!is_kind(unit, OBJECT_BUILDING) && !is_kind(unit, OBJECT_TRANSPORT)
             && (is_kind(selected, OBJECT_BUILDING) || is_kind(selected, OBJECT_TRANSPORT)))
            || (selected->player_part()
                && bit_of(selected->player_part()) != bit_of(part)))
            FUN_00480330(0);
    }
    UnitList *list = unit->FUN_0040def0();
    if (list && bit_of(part) == bit_of(list->player_part())) {
        ::add(&selected[level], list);
        list->FUN_00410640(1, told);
        return 1;
    }
    ::add(&selected[level], unit);
    unit->FUN_00410640(1, told);
    return 1;
}

int GameInterface::FUN_00480330(CActive *unit)
{
    if (unit) {
        UnitList *list = unit->FUN_0040def0();
        if (list && unit->player_part()
            && bit_of(unit->player_part()) == bit_of(part))
            unit = list;
    }
    int i = -1;
    while (List<Inline>::next_live(selected[level_index].array, i)) {
        CActive *selected;
        start(selected, this->selected[level_index].array->elements[i]);
        if (!unit || unit == selected) {
            List<ByDestructor>::remove(this->selected[level_index].array, i);
            i--;
            selected->FUN_00410640(0, 1);
        }
        let_go(selected);
    }
    return 1;
}

void GameInterface::FUN_004895e0(UnitList *unit, CountedObject *left)
{
    CActive *object = (CActive *)left;
    if (object->FUN_0049bd90_s295()) {
        int i = -1;
        while (List<Inline>::next_live(selected[level_index].array, i))
            if (selected[level_index].array->elements[i] == object) {
                List<Inline>::remove(selected[level_index].array, i);
                FUN_00489f80(1, 0, 0);
                return;
            }
    } else
        object->FUN_00410640(1, 0);
}

int GameInterface::FUN_0048d520()
{
    int i = -1;
    while (List<Inline>::next_live(selected[level_index].array, i)) {
        MapObject *object = (MapObject *)selected[level_index].array->elements[i];
        if (object && object->player_part()
            && bit_of(object->player_part()) == bit_of(part)
            && is_kind(object, OBJECT_REPAIR_VEHICLE) && object->FUN_0049bd90_s232())
            return 1;
    }
    return 0;
}

// Whether what's selected is the player's vehicles, with one of another kind
// after the first
int GameInterface::FUN_0047f7c0()
{
    if (any(&selected[level_index])) {
        int i = -1;
        List<ByDestructor>::next_live(selected[level_index].array, i);
        MapObject *first = (MapObject *)selected[level_index].array->elements[i];
        if (first->player_part() && bit_of(first->player_part()) == bit_of(part)
            && is_kind(first, OBJECT_VEHICLE)) {
            while (List<Inline>::next_live(selected[level_index].array, i))
                if (is_kind(selected[level_index].array->elements[i], OBJECT_UNIT_LIST))
                    return 0;
            return 1;
        }
    }
    return 0;
}

STATIC_TEXT(DAT_0076c10c, FUN_0048dc30)
STATIC_TEXT(DAT_0076c108, FUN_0048dc00)
extern "C" BYTE DAT_0076c118;
// and a platoon's and those for special units (src/gamels.cpp)
extern "C" WideText LSDAT_0078d2bc;
extern "C" WideText LSDAT_0078d2b8;
extern "C" void LS_0048fb00();
extern "C" void LS_0048fad0();
extern "C" WideText LSDAT_0078d2a8;
extern "C" WideText LSDAT_0078d2ac;
extern "C" WideText LSDAT_0078d2b0;
extern "C" WideText LSDAT_0078d2b4;
extern "C" void LS_0048fa10();
extern "C" void LS_0048fa40();
extern "C" void LS_0048fa70();
extern "C" void LS_0048faa0();

// A command added to those what's selected can be given
static __forceinline void add_command(SelectionCommandArray *commands, int number, const WCHAR *text,
                                      int value, const WCHAR *description, int c = 0)
{
    MenuCommand command;
    command.command_type = number;
    command.field_4 = 0;
    command.field_8 = 0;
    command.field_c = c;
    command.field_10 = 1;
    put(command.command_name, text);
    command.field_18 = 0;
    command.field_20 = value;
    put(command.field_24, description);
    commands->add(command);
}

// A command taken out of them
static __forceinline void take_out(SelectionCommandArray *commands, int index)
{
    int rest = commands->count - index - 1;
    MenuCommand *command = &commands->elements[index];
    command->field_24.destroy();
    command->field_1c.destroy();
    command->command_name.destroy();
    if (rest)
        memcpy(command, command + 1, rest * sizeof *command);
    commands->count--;
}

// What's selected can be given: its objects' commands, a platoon's, a special
// unit's if the first is the player's, the units given away; without those
// that are disabled
void GameInterface::FUN_0048d690()
{
    SelectionCommandArray *commands = &field_240;
    int i = -1;
    int count = 0;
    commands->FUN_00478340();
    while (List<ByDeleting>::next_live_at(selected[level_index].array, i)) {
        CActive *object = (CActive *)selected[level_index].array->elements[i];
        object->FUN_00547ac0_s361(commands);
        object->flags &= ~0x100;
        count++;
    }
    if (count > 1) {
        START_STATIC(LSDAT_0078d2bc, DAT_0076c118, 1, LS_0048fb00)
        START_STATIC(LSDAT_0078d2b8, DAT_0076c118, 2, LS_0048fad0)
        if (LSDAT_0078d2bc.buffer->length == 0) {
            look_up_text(&LSDAT_0078d2bc, "translateCommandFormPlatoon");
            look_up_text(&LSDAT_0078d2b8, "translateCommandFormPlatoonDescription");
        }
        add_command(commands, 0x151, LSDAT_0078d2bc.buffer->text, 0,
                    LSDAT_0078d2b8.buffer->text);
    }
    if (live(&selected[level_index])) {
        int first = -1;
        selected[level_index].next(&first);
        MapObject *object = (MapObject *)at(&selected[level_index], first);
        if (object->player_part() && bit_of(object->player_part()) == bit_of(part)) {
            START_STATIC(LSDAT_0078d2b4, DAT_0076c118, 4, LS_0048faa0)
            START_STATIC(LSDAT_0078d2b0, DAT_0076c118, 8, LS_0048fa70)
            START_STATIC(LSDAT_0078d2ac, DAT_0076c118, 0x10, LS_0048fa40)
            START_STATIC(LSDAT_0078d2a8, DAT_0076c118, 0x20, LS_0048fa10)
            if (LSDAT_0078d2b4.buffer->length == 0) {
                look_up_text(&LSDAT_0078d2b4, "translateCommandAddUnitToSpecialTab");
                look_up_text(&LSDAT_0078d2b0, "translateCommandAddUnitToSpecialTabDescription");
                look_up_text(&LSDAT_0078d2ac, "translateCommandRemoveUnitFromSpecialTab");
                look_up_text(&LSDAT_0078d2a8, "translateCommandRemoveUnitFromSpecialTabDescription");
            }
            add_command(commands, 0x166, LSDAT_0078d2b4.buffer->text, 0,
                        LSDAT_0078d2b0.buffer->text, 1);
            add_command(commands, 0x167, LSDAT_0078d2ac.buffer->text, 0,
                        LSDAT_0078d2a8.buffer->text, 1);
        }
    }
    if (part->FUN_004c9000() && FUN_0047f7c0()) {
        int levels = 0;
        for (int j = 0; j < 4; j++)
            if (g_levels[j])
                levels++;
        if (levels <= 1 && part->player->field_28c) {
            START_STATIC(DAT_0076c10c, DAT_0076c118, 0x40, FUN_0048dc30)
            START_STATIC(DAT_0076c108, DAT_0076c118, 0x80, FUN_0048dc00)
            if (DAT_0076c10c.buffer->length == 0) {
                look_up_text(&DAT_0076c10c, "translateCommandGiveUnits");
                look_up_text(&DAT_0076c108, "translateCommandGiveUnitsDescription");
            }
            add_command(commands, 0x9c, DAT_0076c10c.buffer->text, 0x100,
                        DAT_0076c108.buffer->text);
        }
    }
    commands->FUN_004783d0();
    SortedNumberArray *disabled = &part->disabled_commands;
    if (disabled->count > 0) {
        int left = commands->count;
        for (int j = 0; j < left;)
            if (disabled->index_of(commands->elements[j].command_type) != -1) {
                take_out(commands, j);
                left--;
            } else
                j++;
    }
}

// What's selected can be given other commands: found again, once one of the
// player's has its bit 8 set
void GameInterface::FUN_0048dcc0()
{
    if (!live(&selected[level_index]))
        return;
    int i = -1;
    while (List<ByDestructor>::next_live(selected[level_index].array, i)) {
        MapObject *object = (MapObject *)selected[level_index].array->elements[i];
        if (!object->player_part() || bit_of(object->player_part()) != bit_of(part))
            return;
        if (object->flags & 0x100) {
            is_kind(object, OBJECT_BUILDING) || is_kind(object, OBJECT_TRANSPORT);     // not used
            int count = field_240.count;
            FUN_0048d690();
            if (field_240.count != count) {
                if (selection_page)
                    selection_page->FUN_004d5490(1);
            } else if (selection_page)
                selection_page->FUN_004d5780(1);
            field_288 = 0;
            break;
        }
    }
    if (g_production_panel) {
        int shown = g_production_panel->FUN_004f3350();
        if (shown == 1)
            FUN_00652a70(1);
        else if (shown == 2)
            FUN_00652a70(0);
    }
}

// The groups rid of the objects that are gone or no longer the player's,
// and a transport's group told of its level. After a transport that's gone
// the next object is passed over until the next time.
void GameInterface::FUN_0047f3e0()
{
    int groups = this->groups.count;
    for (int group = 0; group < groups; group++) {
        int count = this->groups.elements[group].objects.count;
        for (int i = 0; i < count;) {
            MapObject *object =
                (MapObject *)this->groups.elements[group].objects.elements[i];
            if (is_kind(object, OBJECT_TRANSPORT)) {
                if (!(object->flags & 2)) {
                    List<Inline>::remove_at(&this->groups.elements[group].objects, i);
                    count--;
                    i++;
                } else {
                    int level = object->player_part()->get_level_index();
                    if (level != this->groups.elements[group].field_0)
                        this->groups.elements[group].field_0 = level;
                    i++;
                }
            } else if (!(object->flags & 2)
                       || object->player_part()->get_level_index()
                              != this->groups.elements[group].field_0
                       || bit_of(object->player_part()) != bit_of(part)) {
                List<Inline>::remove_at(&this->groups.elements[group].objects, i);
                count--;
                if (count == 0 && (field_38 & 0xffff) == group)
                    field_38 = -1;
            } else
                i++;
        }
    }
}

// --- what a rectangle holds -------------------------------------------------

extern "C" int __stdcall FUN_00495f50(CountedObject *const *element, CountedObject *object)
{
    return *element < object;
}

Class_00731178 *Class_00731178::construct(Order order)
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    field_14 = order;
    return this;
}

// An object in the rectangle: selected or not, once, if the player sees it
#define PICK()                                                                  \
    if (found.array()->index_of(object) == -1 && object->FUN_0054b6c0(bit)) {   \
        if (!any_yet) {                                                         \
            any_yet = 1;                                                        \
            if (how == 0)                                                       \
                FUN_00480330(0);                                                \
        }                                                                       \
        found.array()->insert(object);                                          \
        if (how == 0 || how == 1)                                               \
            FUN_0047fed0(object, 1, level_index);                               \
        else                                                                    \
            FUN_00480330(object);                                               \
    }

int GameInterface::FUN_00480550(int x1, int y1, int x2, int y2, int layer, BYTE how)
{
    Found found;
    int any_yet = 0;
    WORD bit = bit_of(part);
    int left, right, top, bottom;
    if (x2 >= x1) {
        left = x1;
        right = x2;
    } else {
        left = x2;
        right = x1;
    }
    if (y2 >= y1) {
        top = y1;
        bottom = y2;
    } else {
        top = y2;
        bottom = y1;
    }
    int first = left >> 2;
    int last = right >> 2;
    int first_row = top >> 2;
    int last_row = bottom >> 2;
    for (int row = first_row; row <= last_row; row++)
        for (int column = first; column <= last; column++) {
            CellArray *&cell = g_cells[row * GRID_WIDTH + column];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                CActive *object =
                    static_cast<MapObject *>(cell->elements[i])->vehicle();
                if (is_kind(object, OBJECT_ACTIVE) && !(object->entry_values[0x4c / 4] & 0x10)) {
                    CActive *held;
                    start(held, object);
                    Position at(&object->position);
                    if (at.x >> 8 >= left && at.x >> 8 <= right
                        && at.y >> 8 >= top && at.y >> 8 <= bottom
                        && at.z >> 13 == layer) {
                        PICK()
                    }
                    let_go(held);
                }
            }
        }
    return 1;
}

extern "C" Type_004812f0 DAT_0076c380[256];     // by tile's row,
extern "C" Type_004812f0 DAT_0076c180[64];      // and by cell's

int GameInterface::FUN_00480930(int x1, int y1, int x2, int y2, int layer, int camera, BYTE how)
{
    Found found;
    int any_yet = 0;
    WORD bit = bit_of(part);
    FUN_00480ce0(&part->get_level()->edges, x1, y1, x2, y2, camera, DAT_0076c380);
    FUN_004812f0(DAT_0076c380, DAT_0076c180);
    for (int row = 0; row < 64; row++)
        if (DAT_0076c180[row].field_0 != -1) {
            int first = DAT_0076c180[row].field_0;
            int last = DAT_0076c180[row].field_4;
            for (int column = first; column <= last; column++) {
                CellArray *&cell = g_cells[row * GRID_WIDTH + column];
                int i = -1;
                while (List<ByDestructor>::next_live(cell, i)) {
                    CActive *object =
                        static_cast<MapObject *>(cell->elements[i])->vehicle();
                    if (is_kind(object, OBJECT_ACTIVE)
                        && !(object->entry_values[0x4c / 4] & 0x10)) {
                        CActive *held;
                        start(held, object);
                        Position at(&object->position);
                        int x = at.x >> 8, y = at.y >> 8;
                        if (x >= DAT_0076c380[y].field_0 && x <= DAT_0076c380[y].field_4
                            && at.z >> 13 == layer) {
                            PICK()
                        }
                        let_go(held);
                    }
                }
            }}
    return 1;
}

// --- the cursors ------------------------------------------------------------

extern "C" int __stdcall FUN_00404130(int view);    // whether a view shows the surface

// The number of the cursor for each of what the mouse can be over
__forceinline int GameInterface::cursor(int index)
{
    return field_fc.field_4.field_0[index];
}

// The cursor over a tile: 1 outside the level's edges

// Whether an object can be repaired: its bit 3, or hit points lost
static __forceinline int damaged(const CActive *object)
{
    return object->flags & 8
           || object->hit_points < ((CActive *)object)->max_hp();
}

// The one selected, or 0 if there are others
__forceinline CountedObject *GameInterface::only()
{
    if (!live(&selected[level_index]))
        return 0;
    int i = -1;
    selected[level_index].next(&i);
    CountedObject *first = at(&selected[level_index], i);
    return selected[level_index].next(&i) ? 0 : first;
}

// Whether an object is a friend's of a part's player, an enemy's or a
// neutral player's
static __forceinline int its_friend(PlayerPart *part, MapObject *object)
{
    return part->is_friend(object->player_part());
}
static __forceinline int its_enemy(PlayerPart *part, MapObject *object)
{
    return part->is_enemy(object->player_part());
}
static __forceinline int its_neutral(PlayerPart *part, MapObject *object)
{
    return part->is_neutral(object->player_part());
}

// Whether a kind is one of two
static __forceinline int either(int kind, int one, int other)
{
    return kind == one || kind == other;
}

// The cursor over an object, by its kind and whose it is; many have another
// for an object that's damaged
#define EITHER(damaged_one, whole)                                              \
    {                                                                           \
        if (damaged(object))                                                    \
            index = damaged_one;                                                \
        else                                                                    \
            index = whole;                                                      \
    }
// The number that says of a unit's kind bit 8 of its values, in the lowest bit
static __forceinline int plain(MapObject *object)
{
    return !(object->entry_values[0x98 / 4] & 0x100);
}

// How far an object is from a point, near enough
static __forceinline int far_from(MapObject *from, int x, int y)
{
    int down = from->position.y - y;
    if (down < 0)
        down = -down;
    int across = from->position.x - x;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

// A command only as far as the guns reach
extern "C" int LSDAT_00764050;

// The building of its own that's the only thing selected, or 0
__forceinline CActive *GameInterface::own_building()
{
    CActive *building = (CActive *)only();
    if (building && is_kind(building, OBJECT_BUILDING)) {
        PlayerPart *own = part;
        if (building->player_part() == own)
            return building;
    }
    return 0;
}

int GameInterface::FUN_00481c60(int x, int y)
{
    int layer = !FUN_00404130(-1);
    RECT edges = part->get_level()->edges;
    int border = part->get_level()->border;
    if (x <= edges.left + border || x >= edges.right - border - 1
        || y <= edges.top + border || y >= edges.bottom - border - 1)
        return 1;
    // Out of its guns' range
    CActive *chosen = own_building();
    if (chosen && (click_command == COMMAND_ATTACK
        || click_command == COMMAND_BUILDING_SUPER_ATTACK)
        && (chosen->position.z >> 13 != layer
        || far_from(chosen, x * 0x100, y * 0x100) > chosen->FUN_004151b0() * 0x100)
        && LSDAT_00764050)
        return 1;
    if (part->player->player_bit & DAT_00767f70[layer][y >> 2][x >> 2]
        && (cursor(0) == 8 || cursor(3) == 8))
        return 8;
    DWORD tile = g_tiles[y][x];
    int kind;
    if (layer)
        kind = tile >> (layer + 0x12) & 1 ? 0 : 0xf;
    else
        kind = tile & 0xf;
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 7:
        if (!layer && g_resources[y][x] > 0)
            return cursor(5);           // something to dig
        return cursor(0);
    case 6:
        return cursor(2);
    case 8:
    case 10:
        return cursor(3);
    case 9:
        return cursor(4);
    case 5:
    case 11:
    case 12:
    case 14:
    case 15:
        return cursor(1);
    }
    return 1;
}

int GameInterface::FUN_00481e10(MapObject *over)
{
    CActive *object = (CActive *)over;
    int reaches = 1;
    CActive *chosen = own_building();
    if (chosen) {
        if (click_command == COMMAND_ATTACK || click_command == COMMAND_BUILDING_SUPER_ATTACK) {
            if (!((chosen->position.z ^ object->position.z) & 0xe000)
                && far_from(chosen, object->position.x, object->position.y)
                       <= chosen->FUN_004151b0() * 0x100)
                ;
            else if (LSDAT_00764050)
                return 1;
        } else {
            int range = chosen->FUN_004151b0();
            if (range > 0
                && ((chosen->position.z ^ object->position.z) & 0xe000
                    || far_from(chosen, object->position.x, object->position.y)
                           > range * 0x100)
                && LSDAT_00764050)
                reaches = 0;
        }
    }
    int index;
    if (is_kind(object, OBJECT_BUILDING)) {
        Building *building = (Building *)object;
        if (building->building_kind == BUILDING_TELEPORT
            && (building->FUN_00430d00() || its_friend(part, object))) {
            if (building->FUN_00430d00()) {
                if (!its_friend(part, object))
                    index = 0x20;
                else if (only() == object)
                    EITHER(0x17, 0x16)
                else
                    EITHER(0x1e, 0x1c)
            } else {
                if (only() == object)
                    EITHER(0x17, 0x16)
                else
                    EITHER(0x1f, 0x1d)
            }
        } else if (building->building_kind == BUILDING_TUNNEL_ENTRANCE) {
            if (!its_friend(part, object))
                index = 0x21;
            else
                EITHER(0x22, 0x21)
        } else if (its_enemy(part, object)) {
            if (!(object->entry_values[0x4c / 4] & 8) && reaches)
                index = object->flags & 8 ? 0x1b : 0x1a;
            else
                index = object->flags & 8 ? 0x19 : 0x18;
        } else if (its_neutral(part, object)) {
            index = object->flags & 8 ? 0x19 : 0x18;
        } else if (building->building_kind == 0x22) {
            EITHER(0x17, 0x16)
        } else if (building->building_kind == BUILDING_SUPPLY_CENTER) {
            if (bit_of(part) == bit_of(object->player_part()))
                EITHER(0x34, 0x33)
            else
                EITHER(0x17, 0x16)
        } else if (either(building->building_kind, 0xa, 0x1f)) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x2a, 0x29)
            else if (building->values()->field_f4 & 0x20)
                EITHER(0x2c, 0x2b)
            else
                EITHER(0x17, 0x16)
        } else if (either(building->building_kind, 0xb, 0x20)) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x30, 0x2f)
            else if (building->values()->field_f4 & 0x20)
                EITHER(0x32, 0x31)
            else
                EITHER(0x2e, 0x2d)
        } else if (building->building_kind == BUILDING_MINE) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x26, 0x25)
            else
                EITHER(0x28, 0x27)
        } else if (building->building_kind == BUILDING_LASER_WALL) {
            if (only() == object)
                EITHER(0x17, 0x16)
            else
                EITHER(0x36, 0x35)
        } else if (building->building_kind == BUILDING_RECYCLE_CENTER) {
            EITHER(0x24, 0x23)
        } else {
            EITHER(0x17, 0x16)
        }
    } else if (is_kind(object, OBJECT_VEHICLE) && object->FUN_0049bd90_s45()
               && !object->FUN_0049bd90_s46()) {
        if (its_enemy(part, object))
            index = (object->entry_values[0x4c / 4] & 8 || !reaches ? 0xc : 0x10) | plain(object);
        else if (its_neutral(part, object))
            index = 0xc | plain(object);
        else
            index = 6 | plain(object);
    } else if (is_kind(object, OBJECT_VEHICLE)) {
        if (its_enemy(part, object)) {
            if (object->entry_values[0x4c / 4] & 8 || !reaches)
                index = (object->flags & 8 ? 0xe : 0xc) | plain(object);
            else if (object->flags & 8)
                index = ((object->entry_values[0x98 / 4] & 0x38) == 0x10 ? 0x14 : 0x12) | plain(object);
            else
                index = 0x10 | plain(object);
        } else if (its_neutral(part, object)) {
            index = (object->flags & 8 ? 0xe : 0xc) | plain(object);
        } else {
            if (damaged(object))
                index = ((object->entry_values[0x98 / 4] & 0x38) == 0x10 ? 0xa : 8) | plain(object);
            else
                index = 6 | plain(object);
        }
    } else if (is_kind(object, OBJECT_SCENERY)) {
        if (object->entry_values[0x54 / 4] & 0x20)
            index = 0x3c;
        else
            index = object->entry_values[0x54 / 4] & 0x100 ? 0x3e : 0x3d;
    } else if (is_kind(object, OBJECT_TRANSPORT)) {
        if (its_enemy(part, object))
            index = !(object->entry_values[0x4c / 4] & 8) && reaches ? 0x3b : 0x3a;
        else if (bit_of(object->player_part()) != bit_of(part))
            index = 0x3a;
        else
            index = ((Transport *)object)->FUN_005589d0() ? 0x37 : 0x38;
    } else if (is_kind(object, 0x40101)) {
        if (its_enemy(part, object))
            index = !(object->entry_values[0x4c / 4] & 8) && reaches ? 0x3b : 0x3a;
        else if (its_neutral(part, object))
            index = 0x3a;
        else
            index = 0x39;
    } else {
        object->class_bits();           // the last kinds get the same cursor
        index = 0x3d;
    }
    if (cursor(index) != 2)
        return cursor(index);
    // Nothing to choose it for
    return object->entry_values[0x4c / 4] & 0x10 ? 1 : 2;
}

// --- the cursor's number and the buildings' tips ----------------------------

extern "C" int DAT_00745378[48];          // by cursor, its number to draw
extern "C" int DAT_00745708;            // whether buildings have tips
extern "C" int DAT_0076cbb8;            // how far the mouse can move and still be on one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" float g_screen_scale;        // the interface's scale
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int a,
                                   int b);      // a text broken into lines

STATIC_TEXT(DAT_0076c15c, FUN_004833d0)
extern "C" BYTE DAT_0076c160;

// The tip closed and what it was for let go of, inline (as in
// src/interface.cpp), and where the game calls the release
#define CLOSE_TIP(clear)                                                        \
    if (field_394 > 0) {                                                        \
        field_394 = 0;                                                          \
        clear_window(field_320);                                                \
        if (field_388 && field_388->FUN_00546c50_s3())                          \
            field_388->FUN_0063aa60();                                          \
        clear(field_388);                                                       \
    }
static __forceinline void clear_called(Class_007310a8 *&slot)
{
    Class_007310a8 *none = 0;
    if (slot)
        slot->release_reference();
    slot = none;
}

// What's selected, added to the cursor's number
#define ADD_SELECTED(live, one, number, shift)                                  \
    {                                                                           \
        CountedObject *selected = one;                                          \
        if (!selected) {                                                        \
            if (live(&this->selected[level_index]))                             \
                number = number + (0x1e << shift);                              \
        } else if (is_kind(selected, OBJECT_UNIT_LIST))                                  \
            number = number + (0x1f << shift);                                  \
        else if (is_kind(selected, OBJECT_BUILDING))                                    \
            number = number + (0x1d << shift);                                  \
    }
static __forceinline int has(PlayerPart *part, MapObject *object)
{
    return part == object->player_part();
}

// The same as only(), with branches, and with its first look inline
static __forceinline CountedObject *only_one(GameInterface *game)
{
    if (live(&game->selected[game->level_index])) {
        int i = -1;
        game->selected[game->level_index].next(&i);
        CountedObject *first = at(&game->selected[game->level_index], i);
        if (!game->selected[game->level_index].next(&i))
            return first;
    }
    return 0;
}
static __forceinline CountedObject *only_inline(GameInterface *game)
{
    if (any(&game->selected[game->level_index])) {
        int i = -1;
        List<ByDeleting>::next_live_at(game->selected[game->level_index].array, i);
        CountedObject *first = at(&game->selected[game->level_index], i);
        if (!game->selected[game->level_index].next(&i))
            return first;
    }
    return 0;
}
static __forceinline int live_inline(ListSlot *slot)
{
    if (slot->array) {
        int i = -1;
        if (!List<Inline>::next_live(slot->array, i) && slot->array) {
            slot->array->deleting_destructor(1);
            slot->array = 0;
        }
    }
    return slot->array != 0;
}

// Over a tile
int GameInterface::FUN_004827c0(int x, int y)
{
    CLOSE_TIP(clear_window)
    int number = DAT_00745378[FUN_00481c60(x, y)];
    int shift = 8;
    if (field_28c) {
        shift = 0x10;
        number += 0x1c00;
    }
    ADD_SELECTED(live_inline, only_inline(this), number, shift)
    return (field_200 << 24) + number;
}

static __forceinline Class_007310a8 *construct(Class_007310a8 *tip)
{
    tip->construct();
    tip->field_80.buffer = 0;
    tip->field_80.init();
    set_vftable(tip, &Class_007310a8::vftable);
    return tip;
}
static __forceinline Class_007310a8 *make_tip()
{
    Class_007310a8 *tip = (Class_007310a8 *)allocate_cleared(sizeof(Class_007310a8));
    return tip ? construct(tip) : 0;
}

// A string let go of, its count read again after it's written, and one set
// to a new empty one (as in src/pages.cpp)
static __forceinline void drop_text(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer) {
        buffer->references--;
        if (!*(volatile unsigned *)&buffer->references)
            deallocate(buffer);
    }
}
static __forceinline void empty_text(WideText &text)
{
    WideText empty;
    empty.init();
    drop_text(text);
    text.buffer = empty.buffer;
    text.buffer->references++;
    empty.release();
}

// An entry's name in the player's language, by its id, or an empty text
static __forceinline void name_of(int id, WideText &name)
{
    if ((id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
        ByteText key;
        key.make("translate");
        key.append(g_parameters.groups.elements[id >> 16].entries[id & 0xffff].field_4);
        const char *text = key.buffer->text;
        if (!look_up_text(&name, text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

// Whether the mouse has stayed near where it was
static __forceinline int apart(int a, int b)
{
    int apart = a - b;
    if (apart < 0)
        apart = -apart;
    return apart;
}
#define NEAR()                                                                  \
    (apart(field_38c, g_mouse_position / 8) <= DAT_0076cbb8                     \
     && apart(field_390, DAT_00a3d534 / 8) <= DAT_0076cbb8)

// Over an object; once it has stayed on one of the player's buildings for 20
// calls, the building's name is shown
int GameInterface::FUN_00482ac0(MapObject *object)
{
    int number = DAT_00745378[FUN_00481e10(object)];
    int shift = 8;
    if (field_28c) {
        shift = 0x10;
        number += 0x1c00;
    }
    ADD_SELECTED(live, only_one(this), number, shift)
    if (DAT_00745708) {
        if (object && is_kind(object, OBJECT_BUILDING) && has(part, object)) {
            if (!DAT_0076cbb8)
                DAT_0076cbb8 = (int)(g_screen_scale * 10.0f);
            if (object != field_320) {
                if (field_320) {
                    CLOSE_TIP(clear_called)
                } else if (field_394 >= 20) {
                    share_object(field_320, object);
                    if (field_388 && field_388->FUN_00546c50_s3())
                        field_388->FUN_0063aa60();
                    START_STATIC(DAT_0076c15c, DAT_0076c160, 1, FUN_004833d0)
                    Class_007310a8 *tip = make_tip();
                    Building *building = (Building *)object;
                    if (building->building_kind == BUILDING_COPULA && building->field_238
                        && building->field_238->entry_id != -1)
                        name_of(building->field_238->entry_id, DAT_0076c15c);
                    else
                        name_of(building->entry_id, DAT_0076c15c);
                    wrap_text(&DAT_0076c15c, (int)(g_screen_scale * 80.0f), g_looks[19], -1,
                              0);
                    tip->FUN_00494ab0(DAT_0076c15c.buffer->text,
                        building->building_kind == BUILDING_COPULA && building->field_25c != -1);
                    Class_007310a8 *old = field_388;
                    field_388 = tip;
                    if (tip)
                        tip->references++;
                    if (old)
                        old->give_up();
                    field_38c = g_mouse_position / 8;
                    field_390 = DAT_00a3d534 / 8;
                } else if (field_394 == 0) {
                    field_38c = g_mouse_position / 8;
                    field_390 = DAT_00a3d534 / 8;
                    field_394 = 1;
                } else if (NEAR())
                    field_394++;
                else
                    field_394 = 0;
            } else if (!NEAR()) {
                CLOSE_TIP(clear_window)
            }
        } else {
            CLOSE_TIP(clear_called)
        }
    }
    return (field_200 << 24) + number;
}
#undef EITHER

// --- the mouse --------------------------------------------------------------

// A command of the type given, without parameters
static __forceinline void give(GameInterface *game, WORD type)
{
    UnitCommand *command = make_command(type);
    game->give_command(command, 0);
    release(command);
}

// What the mouse is doing given up, and the orders kept or the vehicles
// held; orders: also while it shows the place of the orders 0x124 and 0x125
void GameInterface::FUN_00489e10(int orders)
{
    if (field_28c) {
        if (field_28c == 1) {
            give(this, 0x11b);
            if (selection_page)
                selection_page->FUN_004e2ae0(0);
        } else {
            give(this, 0x11e);
            if (selection_page)
                selection_page->FUN_004e2b20(0);
        }
        field_28c = 0;
    }
    switch (mouse_state) {
    case 1:
        field_224 = -1;
        field_228 = -1;
        order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        mouse_state = 0;
        click_command = 2;
        break;
    case 4:
        if (orders || (click_command != 0x161 && click_command != COMMAND_BUILD_FROM_ORBIT)) {
            order_marks.FUN_0053b500();
            mouse_state = 0;
            click_command = 2;
        }
        break;
    case 2:
    case 3:
        mouse_state = 0;
        click_command = 2;
        break;
    }
    field_38 = -1;
}

// Whether any tile of a cell is shown: 0x4819a0's test, by 0x481960
static __forceinline int shown(int x, int y)
{
    int left = x * 4;
    for (int j = y * 4; j <= y * 4 + 3; j++)
        for (int i = left; i <= left + 3; i++)
            if (FUN_00481960(i, j))
                return 1;
    return 0;
}

// Whether an object is among those 0x4814f0 is asked for
static __forceinline int fits(CActive *object, BYTE by, unsigned chassis, unsigned first)
{
    switch (by) {
    case 0:
        return 1;
    case 1:
        return !object->flies();
    case 2:
        return object->flies();
    case 3:
        return object->FUN_00546c40_s294() & 1;
    case 4:
        return ~object->FUN_00546c40_s294() & 1;
    case 5:
        return chassis == (object->entry_id & 0xffff0000)
            && (first == -1 && !object->child(0)
                || object->child(0)
                    && (object->child(0)->entry_id & 0xffff0000) == first);
    }
    return 0;
}

// The player's units in what's shown selected or not (how as 0x480550's): all
// of them, those that don't fly, those that do, those with or without the bit
// 0 of their slot 294, or those like the one given
int GameInterface::FUN_004814f0(BYTE by, BYTE how, MapObject *like)
{
    int any_yet = 0;
    RECT area = {0, 0, 0, 0};
    unsigned chassis, first;
    if (by == 5 && like) {
        chassis = like->entry_id & 0xffff0000;
        if (like->child(0))
            first = like->child(0)->entry_id & 0xffff0000;
        else
            first = -1;
    } else {
        chassis = -1;
        first = -1;
    }
    int layer = !(get_view(-1) ? surface(get_view(-1)->FUN_004030c0(-1)) : 0);
    FUN_00481360(&area);
    area.top >>= 2;
    area.bottom >>= 2;
    area.left >>= 2;
    area.right >>= 2;
    for (int row = area.top; row <= area.bottom; row++)
        for (int column = area.left; column <= area.right; column++) {
            if (shown(column, row)) {
                CellArray *&cell = g_cells[row * GRID_WIDTH + column];
                int i = -1;
                while (List<ByDestructor>::next_live(cell, i)) {
                    CActive *object =
                        static_cast<MapObject *>(cell->elements[i])->vehicle();
                    if (is_kind(object, OBJECT_VEHICLE) && is_of(object, part)
                        && !(object->entry_values[0x4c / 4] & 0x10)
                        && fits(object, by, chassis, first)) {
                        CActive *held;
                        start(held, object);
                        Position at(&object->position);
                        if (corners(at.x >> 8, at.y >> 8)
                            && at.z >> 13 == layer) {
                            if (!any_yet) {
                                any_yet = 1;
                                if (how == 0)
                                    FUN_00480330(0);
                            }
                            if (how == 0 || how == 1)
                                FUN_0047fed0(object, 1, level_index);
                            else
                                FUN_00480330(object);
                        }
                        let_go(held);
                    }
                }
            }
        }
    return any_yet;
}

// Whether a dialog stays as what's selected changes
#define STAYS()                                                                 \
    (DIALOG(16) || DIALOG(17) || DIALOG(20) || DIALOG(22) || DIALOG(10) || DIALOG(12)   \
     || DIALOG(14)                                                              \
     || DIALOG(18) && (((Class_00734c84 *)dialog)->FUN_0062f4c0() == 1          \
                       || some(&selected[level_index])))

// What the interface shows of what's selected, again; mouse: what the mouse
// is doing, and the orders kept, aren't given up
void GameInterface::FUN_00489f80(int orders, int all, int mouse)
{
    switch (mouse_state) {
    case 1:
        if (!mouse) {
            field_224 = -1;
            field_228 = -1;
            order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            mouse_state = 0;
            click_command = 2;
        }
        break;
    case 4:
        if (all || (click_command != 0x161 && click_command != COMMAND_BUILD_FROM_ORBIT)) {
            order_marks.FUN_0053b500();
            mouse_state = 0;
            click_command = 2;
        }
        break;
    case 2:
    case 3:
        mouse_state = 0;
        click_command = 2;
        break;
    }
    if (!mouse)
        field_38 = -1;
    if (!orders && field_28c && (!mouse || !live(&selected[level_index]))) {
        if (field_28c == 1) {
            give(this, 0x11b);
            if (selection_page)
                selection_page->FUN_004e2ae0(0);
        } else {
            give(this, 0x11e);
            if (selection_page)
                selection_page->FUN_004e2b20(0);
        }
        field_28c = 0;
    }
    if (live(&selected[level_index])) {
        int i = -1;
        selected[level_index].next(&i);
        MapObject *first = (MapObject *)selected[level_index].array->elements[i];
        if (first->player_part() && bit_of(first->player_part()) == bit_of(part))
            FUN_0048d690();
        else
            field_240.FUN_00478340();
    } else
        field_240.FUN_00478340();
    if (selection_page)
        selection_page->FUN_004d5490(0);
    if (dialog) {
        if (dialog->FUN_00546c50_s3()) {
            if (!STAYS()) {
                dialog->close(-1);
                clear_window(dialog);
            }
        } else
            clear_window(dialog);
    }
    if (g_production_panel) {
        int shown = g_production_panel->FUN_004f3040();
        if (shown == 1)
            FUN_00652a70(1);
        else if (shown == 2)
            FUN_00652a70(0);
    }
    if (!all) {
        if (field_34c)
            field_34c->FUN_004eee10();
        if (field_350)
            field_350->FUN_004efe60();
        if (field_354)
            field_354->FUN_004f13b0();
    }
    order_marks.FUN_0053ea40();
    FUN_004834c0();
}

// The left button dragged: a rectangle drawn from where it was pressed
int GameInterface::FUN_00487c80(const Position *from, const Position *position, BYTE keys)
{
    if (stopped())
        return 1;
    if (mouse_state != 1) {
        if (g_mouse_buttons & 2)
            return 1;
        if (mouse_state == 4)
            order_marks.FUN_0053b500();
        mouse_state = 1;
        if (CONTROL())
            field_205 = 1;
        else if (ALT())
            field_205 = 2;
        else
            field_205 = 0;
        FUN_004834c0();
    }
    int x = DAT_009dcd8c;
    int y = DAT_009dcd90;
    if (field_224 == -1) {
        if (x != -1) {
            field_224 = x;
            field_228 = y;
            field_22c.x = field_224;
            field_22c.y = field_228;
            field_22c.z = position->z;
            field_232.copy(field_22c);
            field_238 = g_camera_direction;
            order_marks.FUN_0053d860(1, &field_22c, &field_232, field_238, field_205);
        }
    } else if (x != -1) {
        Position to(x, y, position->z);
        if (!same(to, field_232)) {
            order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            field_232.copy(to);
            field_238 = g_camera_direction;
            order_marks.FUN_0053d860(1, &field_22c, &field_232, field_238, field_205);
        }
    }
    return 1;
}

// The left button pressed: where a drag would begin
int GameInterface::FUN_00487e70(const Position *position, int a)
{
    if (!stopped() && mouse_state != 1 && !(g_mouse_buttons & 2)) {
        part->get_level();
        field_224 = DAT_009dcd8c;
        field_228 = DAT_009dcd90;
        if (field_224 != -1) {
            field_232.x = field_22c.x = field_224;
            field_232.y = field_22c.y = field_228;
            field_232.z = field_22c.z = position->z;
            field_238 = g_camera_direction;
        }
    }
    return 1;
}

// The left button let go of after a drag: what the rectangle holds selected,
// by the tiles or by the camera (a switch)
int GameInterface::FUN_00487f10(const Position *position, int b)
{
    if (stopped())
        return 1;
    if (mouse_state == 1) {
        FUN_00489e10(0);
        field_224 = -1;
        field_228 = -1;
        if (!DAT_007456f8) {
            FUN_00480550(field_22c.x, field_22c.y, field_232.x,
                         field_232.y, !surface_shown(), field_205);
            order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            FUN_00489f80(1, 0, 0);
        } else {
            FUN_00480930(field_22c.x, field_22c.y, field_232.x,
                         field_232.y, !surface_shown(), field_238, field_205);
            order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            FUN_00489f80(1, 0, 0);
        }
    } else
        FUN_00488460();
    return 1;
}

// The orders the mouse gives, by the cursor shown: over a tile and over an
// object. 2 is none, 0x34 the one chosen (+0x1e4).
struct Type_0072e86c {
    WORD field_0;                       // over a tile
    WORD field_2;                       // over an object
};
extern "C" const Type_0072e86c DAT_0072e86c[48];
extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's entry
extern "C" int DAT_0075e650;            // the place of the command 0xa2, held down to go on
                                        // putting the same building

// How long the cursor shows an order was given, by the order
static __forceinline int shown_for(int type)
{
    switch (type) {
    case 7:
    case 0x1d:
        return 0x21;
    case 8:
    case 9:
    case 0x120:
        return 0x22;
    default:
        return 0x23;
    }
}

// Whether what's selected begins with an object that isn't the player's
#define ANOTHERS(first)                                                         \
    (first->player_part() && bit_of(first->player_part()) != bit_of(part))

// The tile a position is on, and its layer
static __forceinline void tile_of(Position &tile, const Position &position)
{
    Position at(&position);
    at.x >>= 8;
    at.y >>= 8;
    at.z >>= 13;
    tile.FUN_0042cb30(&at);
}

// Whether an order can be given in a layer, by its entry's field_5: 3 in
// both, 1 above ground, 2 underground
static __forceinline int fits_layer(int where, int layer)
{
    return where == 3 || where == 1 && layer == 0 || where == 2 && layer == 1;
}

void GameInterface::FUN_00488d60(Held<MapObject> object)
{
    int cursor;
    switch (cursor = FUN_00481e10(object.object)) {
    case 0:
        break;
    case 1:
        break;
    default: {
        int i = -1;
        if (List<ByDestructor>::next_live(selected[level_index].array, i)) {
            MapObject *first = (MapObject *)selected[level_index].array->elements[i];
            if (ANOTHERS(first))
                break;
        }
        Position found(Position::unset);
        tile_of(found, object.object->position);
        Position tile(&found);
        WORD type = DAT_0072e86c[cursor].field_2;
        if (type == 0x40)
            type = click_command;
        if (type == 2)
            break;
        int number = type;
        const CommandType *entry = FUN_00458a60(number);
        if (!fits_layer(entry->field_5, tile.z))
            break;
        int ticks = shown_for(number);
        field_1fc = g_frame_count;
        field_200 = ticks;
        UnitCommand *command = make_command(number);
        command->parameters[0] = tile.x;
        command->parameters[1] = tile.y;
        command->parameters[2] = tile.z;
        share_object(command->target_object, object.object);
        give_command(command, 0);
        release(command);
        break;
    }
    case 2:
        if (is_kind(object.object, OBJECT_ACTIVE)) {
            CActive *unit = (CActive *)object.object;
            FUN_00489e10(0);
            if (CONTROL()) {
                if (!unit->FUN_0049bd90_s295()) {
                    field_1fc = g_frame_count;
                    field_200 = 0x20;
                    FUN_0047fed0(unit, 1, level_index);
                }
            } else if (ALT()) {
                if (unit->FUN_0049bd90_s295()) {
                    field_1fc = g_frame_count;
                    field_200 = 0x20;
                    FUN_00480330(unit);
                }
            } else {
                field_1fc = g_frame_count;
                field_200 = 0x20;
                FUN_00480330(0);
                if (unit)
                    FUN_0047fed0(unit, 1, level_index);
            }
            FUN_00489f80(1, 0, 0);
        }
    }
}

void GameInterface::FUN_004889f0(int x, int y)
{
    int cursor;
    switch (cursor = FUN_00481c60(x, y)) {
    case 0:
        return;
    case 1:
        return;
    case 2:
        return;
    }
    int i = -1;
    if (List<ByDeleting>::next_live(selected[level_index].array, i)) {
        MapObject *first = (MapObject *)selected[level_index].array->elements[i];
        if (ANOTHERS(first))
            return;
    }
    WORD type = DAT_0072e86c[cursor].field_0;
    if (type == 0x40)
        type = click_command;
    if (type == 2)
        return;
    int number = type;
    CommandType *entry = FUN_00458a60(number);
    int layer = !(get_view(-1) ? surface(get_view(-1)->FUN_004030c0(-1)) : 0);
    if (!fits_layer(entry->field_5, layer))
        return;
    int ticks = shown_for(number);
    field_1fc = g_frame_count;
    field_200 = ticks;
    UnitCommand *command = make_command(number);
    command->parameters[0] = x;
    command->parameters[1] = y;
    command->parameters[2] = layer;
    clear(command->target_object, DAT_00730f8c);
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048d2d0()
{
    field_218 = 0;
    field_21c = 0;
    switch (mouse_state) {
    case 1:
        field_224 = -1;
        field_228 = -1;
        order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        break;
    case 4:
        order_marks.FUN_0053b500();
        break;
    }
}

// The same, inline
static __forceinline void leave(GameInterface *game)
{
    game->field_218 = 0;
    game->field_21c = 0;
    switch (game->mouse_state) {
    case 1:
        game->field_224 = -1;
        game->field_228 = -1;
        game->order_marks.FUN_0053d860(0, &game->field_22c, &game->field_232, game->field_238, game->field_205);
        break;
    case 4:
        game->order_marks.FUN_0053b500();
        break;
    }
}

// Whether a command can be given in a layer, by its entry
static __forceinline int allowed(int number, int layer)
{
    CommandType *entry = FUN_00458a60(number);
    return fits_layer(entry->field_5, layer);
}

// What the mouse shows the place of ordered there: by +0x1e0, a tile, a line
// or two tiles, a building
void GameInterface::FUN_0048d000()
{
    switch (field_210) {
    case 0: {
        Position tile(0, 0, 0);
        order_marks.FUN_0053b9a0(&tile);
        CommandType *entry = FUN_00458a60(click_command);
        if (!fits_layer(entry->field_5, tile.z))
            return;
        UnitCommand *command = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
        command = command ? command->construct(click_command) : 0;
        command->parameters[0] = tile.x;
        command->parameters[1] = tile.y;
        command->parameters[2] = tile.z;
        give_command(command, 0);
        release(command);
        break;
    }
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6: {
        Position from(0, 0, 0);
        Position to(0, 0, 0);
        order_marks.FUN_0053ba90(&from, &to);
        CommandType *entry = FUN_00458a60(click_command);
        if (!fits_layer(entry->field_5, from.z))
            return;
        UnitCommand *command = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
        command = command ? command->construct(click_command) : 0;
        command->parameters[0] = from.x;
        command->parameters[1] = from.y;
        command->parameters[2] = from.z;
        command->parameters[3] = to.x;
        command->parameters[4] = to.y;
        command->parameters[5] = to.z;
        if (field_21c) {
            command->field_1c = field_220;
            field_21c = 0;
        }
        give_command(command, 0);
        release(command);
        break;
    }
    case 7:
    case 8: {
        int index;
        Position tile(0, 0, 0);
        int direction;
        order_marks.FUN_0053b9d0(&index, &tile, &direction);
        CommandType *entry = FUN_00458a60(click_command);
        if (!fits_layer(entry->field_5, tile.z))
            return;
        UnitCommand *command = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
        command = command ? command->construct(click_command) : 0;
        command->parameters[0] = tile.x;
        command->parameters[1] = tile.y;
        command->parameters[2] = tile.z;
        command->parameters[3] = direction;
        command->field_1c = index;
        give_command(command, 0);
        release(command);
        break;
    }
    }
}

// The mouse's button on a tile, while a building's held: put there if it can
// be, and maybe another of it held
#define PUT(x, y, is_surface, leave_it)                                         \
    {                                                                           \
        int border = part->get_level()->border;                                 \
        if (x > edges.left + border && x < edges.right - border - 1             \
            && y > edges.top + border && y < edges.bottom - border - 1          \
            && FUN_00481c60(x, y) != 1) {                                       \
            field_1fc = g_frame_count;                                          \
            field_200 = 0x23;                                                   \
            int again = -1;                                                     \
            if (field_210 == 7)                                                 \
                again = order_marks.field_4c;                                   \
            if (order_marks.FUN_0053ae20(x, y, !is_surface)) {                  \
                order_marks.FUN_0053d590();                                     \
                FUN_0048d000();                                                 \
                mouse_state = 0;                                                \
                click_command = 2;                                              \
                FUN_004834c0();                                                 \
            }                                                                   \
            if (again != -1 && more()) {                                        \
                if (part->player->race != RACE_LC) {                                  \
                    leave_it;                                                   \
                    const CommandType *entry = FUN_00458a60(COMMAND_BUILD);              \
                    if (entry)                                                  \
                        order_marks.FUN_00539510(again, entry->field_5);        \
                    else                                                        \
                        order_marks.FUN_00539510(again, 3);                     \
                    mouse_state = 4;                                            \
                    field_210 = 7;                                              \
                    click_command = COMMAND_BUILD;                                       \
                    field_208 = 0x15;                                           \
                    field_20c = 0;                                              \
                    FUN_004891f0(0);                                            \
                    FUN_004834c0();                                             \
                } else                                                          \
                    FUN_0048c410(again);                                        \
            }                                                                   \
        }                                                                       \
    }

// Whether another of the building just put is held: while the key for it's
// down for the race 3, and for the others while +0x238 is set
__forceinline int GameInterface::more()
{
    if (part->player->race != RACE_LC)
        return field_28c != 0;
    return DAT_0075e650 != -1 && g_keyboard[DAT_0075eb70[DAT_0075e650].field_4] & 0x80;
}

void GameInterface::FUN_00488460()
{
    if (g_mouse_buttons & 2)
        return;
    MapObject *over = DAT_009dcd10;
    if (over) {
        switch (mouse_state) {
        case 0:
            FUN_00488d60(over);
            break;
        case 2:
            FUN_00488d60(over);
            mouse_state = 0;
            click_command = 2;
            FUN_004834c0();
            break;
        case 3:
            FUN_00488d60(over);
            break;
        case 4: {
            RECT edges = part->get_level()->edges;
            int x = DAT_009dcd8c;
            int y = DAT_009dcd90;
            PUT(x, y, (get_view(-1) ? surface(get_view(-1)->FUN_004030c0(-1)) : 0),
                FUN_0048d2d0())
            break;
        }
        }
        return;
    }
    RECT edges = part->get_level()->edges;
    int x = DAT_009dcd8c;
    int y = DAT_009dcd90;
    if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
        switch (mouse_state) {
        case 0:
            FUN_004889f0(x, y);
            break;
        case 2:
            FUN_004889f0(x, y);
            mouse_state = 0;
            click_command = 2;
            FUN_004834c0();
            break;
        case 3:
            FUN_004889f0(x, y);
            break;
        case 4:
            PUT(x, y, (current_view() ? surface(current_view()->FUN_004030c0(-1)) : 0), leave(this))
            break;
        }
    }
}

// The right button, let go of: a move there, if what's selected can be given
// one
int GameInterface::FUN_004880f0(const Position *position, int a)
{
    if (stopped())
        return 1;
    if (field_240.FUN_00477e00(7) != -1) {
        UnitCommand *command = make_command(COMMAND_MOVE);
        command->parameters[0] = high_byte(position->x);
        command->parameters[1] = high_byte(position->y);
        command->parameters[2] = !(current_view() ? surface(get_view(-1)->FUN_004030c0(-1)) : 0);
        clear(command->target_object, DAT_00730f8c);
        give_command(command, 0);
        release(command);
        return 1;
    }
    if (click_command == COMMAND_BUILDING_SUPER_ATTACK) {
        FUN_004889f0(high_byte(position->x), high_byte(position->y));
        if (mouse_state == 2) {
            mouse_state = 0;
            click_command = 2;
            FUN_004834c0();
        }
    } else if (click_command >= 0x12f && click_command <= 0x134) {
        FUN_004889f0(high_byte(position->x), high_byte(position->y));
        if (mouse_state == 2) {
            mouse_state = 0;
            click_command = 2;
            FUN_004834c0();
        }
    }
    return 0;
}

// The panel's first tab chosen again
static __forceinline void first_tab(GameInterface *game)
{
    if (DAT_00745710 && game->selection_page && g_panels_shown & 0x10)
        game->FUN_0048ba70(game->field_358[0]);
}

// A double click: every vehicle of the kind of the one under the mouse
int GameInterface::FUN_004882c0(const Position *position, int b)
{
    if (stopped())
        return 1;
    MapObject *object = DAT_009dcd10;
    if (object && is_kind(object, OBJECT_VEHICLE) && is_of(object, part)
        && FUN_00481e10(object) == 2) {
        BYTE keys = held_keys();
        FUN_00489e10(0);
        if (FUN_004814f0(5, keys, object)) {
            field_1fc = g_frame_count;
            field_200 = 0x20;
        }
        FUN_00489f80(1, 0, 0);
        first_tab(this);
        return 1;
    }
    first_tab(this);
    return 0;
}

// --- the groups buildings' vehicles go to -----------------------------------

// A building's place among those with groups, and a kind's among one's
static __forceinline int place_of(const GameInterface *game, CountedObject *building)
{
    for (int i = 0; i < game->field_e8.count; i++)
        if (building == *&game->field_e8.elements[i].field_0)
            return i;
    return -1;
}
static __forceinline int entry_of(const Type_00490760 *building, int kind)
{
    for (int i = 0; i < building->field_4.count; i++) {
        Type_00490d20 entry = building->field_4.elements[i];
        if (kind == entry.field_0)
            return i;
    }
    return -1;
}

// A building's entry before it's in the array, made by a call
struct MadeEntry {
    CountedObject *field_0;
    Class_00731138 field_4;
};

// The building selected alone has the vehicles of the kind the mouse is over
// put in a group as they're made, or no longer if that's the group they went
// to. The kind's button is told of the group.
int GameInterface::FUN_00490300(int group)
{
    CountedObject *building = only_one(this);
    if (!building || !is_kind(building, OBJECT_BUILDING) || !has(part, (MapObject *)building)
        || !((Building *)building)->FUN_0042ea00())
        return 0;
    int kind = -1;
    int button = -1;
    if (!g_production_panel)
        return 0;
    Class_0073c5d0 *page = g_production_panel->FUN_004f4bb0(&kind, &button);
    if (kind == -1)
        return 0;
    int place = place_of(this, building);
    if (place == -1) {
        MadeEntry made;
        made.field_0 = 0;
        made.field_4.construct();
        hold(made.field_0, building);
        Class_00731034 *buildings = &field_e8;
        int last = buildings->count;
        buildings->FUN_00496850(last + 1, -1, 1);
        Type_00490760 *to = &buildings->elements[last];
        hold(to->field_0, made.field_0);
        to->field_4.FUN_00496290(made.field_4.count, -1, 1);
        Type_00490d20 *out = to->field_4.elements;
        const Type_00490d20 *from = made.field_4.elements;
        for (int count = made.field_4.count; count; count--)
            *out++ = *from++;
        place = last;
        made.field_4.destruct();
        let_go(made.field_0);
    }
    int entry = entry_of(&field_e8.elements[place], kind);
    if (entry == -1) {
        Class_00731138 *entries = &field_e8.elements[place].field_4;
        Type_00490d20 made;
        made.field_0 = kind;
        entry = entries->count;
        entries->FUN_00496290(entry + 1, -1, 1);
        entries->elements[entry] = made;
    }
    Type_00490760 *kept = &field_e8.elements[place];
    int &goes = kept->field_4.elements[entry].field_4;
    if (goes != group) {
        goes = group;
        if (page)
            ((Class_00734448 *)page)->FUN_004f6300(kind, button, group);
        return 1;
    }
    int move = kept->field_4.count - (entry + 1);
    if (move)
        memcpy(&kept->field_4.elements[entry], &kept->field_4.elements[entry + 1],
               move * sizeof *kept->field_4.elements);
    kept->field_4.count--;
    if (page)
        ((Class_00734448 *)page)->FUN_004f6300(kind, button, -1);
    if (field_e8.elements[place].field_4.count == 0)
        field_e8.remove_at(place);
    return 1;
}

extern "C" int __stdcall FUN_00484b70(int level, int view, int again);  // a level shown in a view

// Whether an object is the one selected, by itself
static __forceinline int selected_alone(GameInterface *game, CountedObject *object)
{
    int i = -1;
    if (!List<ByDestructor>::next_live(game->selected[game->level_index].array, i))
        return 0;
    if (at(&game->selected[game->level_index], 0) != object)
        return 0;
    return !List<ByDestructor>::next_live(game->selected[game->level_index].array, i);
}

// An item of a page pressed: its object selected, with control beside the
// others, with alt or without in their place. Another player's only for the
// page of those, and where its level can be shown.
void GameInterface::FUN_0048bc80(CountedObject *pressed, int a, int ctrl, int shift, int anothers)
{
    CActive *object = (CActive *)pressed;
    if (!(object->flags & 4) && !is_kind(object, OBJECT_UNIT_LIST))
        return;
    if (object->entry_values[0x13] & 0x10)
        return;
    PlayerPart *own = part;
    if (object->player_part() == own) {
        if (!selected_alone(this, object) || shift) {
            FUN_00489e10(0);
            if (ctrl)
                FUN_0047fed0(object, 1, level_index);
            else if (shift)
                FUN_00480330(object);
            else {
                FUN_00480330(0);
                FUN_0047fed0(object, 1, level_index);
            }
            FUN_00489f80(1, 0, 0);
        }
    } else {
        if (!anothers || shift)
            return;
        Level *level = g_levels[object->player_part()->get_level_index()];
        if (!level || !get_view(-1) || !bring_view_to(level, get_view(-1), 0))
            return;
        if (!selected_alone(this, object)) {
            FUN_00489e10(0);
            FUN_00480330(0);
            FUN_0047fed0(object, 1, level_index);
            FUN_00489f80(1, 0, 0);
        }
    }
    if (a && selection_page && g_panels_shown & 0x10)
        FUN_0048ba70(field_358[0]);
}

// The view moved to an object, or to the unit of a list; its other side
// shown first if it's there
#define TO_ITS_PLACE(object, camera)                                            \
    if (is_kind(object, OBJECT_UNIT_LIST))                                               \
        object = ((UnitList *)object)->FUN_004c2f70();                          \
    if (!object)                                                                \
        return;                                                                 \
    Position place = object->position;                                          \
    int x = high_byte(place.x);                                                 \
    int y = high_byte(place.y);                                                 \
    if (place.z >> 13 != !FUN_00404130(-1))                                     \
        FUN_00484b70(!FUN_00404130(-1), -1, 0);                                 \
    if (!current_view())                                                        \
        return;                                                                 \
    Camera *shown = camera;                                                     \
    if (shown)                                                                  \
        shown->FUN_0065b060(x, y, 1);

// An item pressed twice: its object looked at
void GameInterface::FUN_0048bea0(CountedObject *pressed, int anothers)
{
    MapObject *object = (MapObject *)pressed;
    PlayerPart *own;
    if (object && (own = part, object->player_part() == own)) {
        TO_ITS_PLACE(object, current_view()->cameras[current_view()->camera_index])
    } else {
        // the original asks no object at all here too
        if (!anothers)
            return;
        Level *level = g_levels[object->player_part()->get_level_index()];
        if (!level || !current_view() || !bring_view_to(level, current_view(), 0))
            return;
        TO_ITS_PLACE(object, current_view()->FUN_004030c0(-1))
    }
}
