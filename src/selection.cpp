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
#include "selectedtext.h"
#ifdef PORT
#include "../port/runtime/smooth.h"
#endif

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_frame_count;           // the tick
extern "C" unsigned g_panels_shown;     // bits: the panels shown
extern "C" int g_interface_switch_to_selection_tab_on_dbl_click;  // whether the panel goes back to its first
                                                                  // tab as
                                        // something's clicked
extern "C" MapObject *g_object_under_mouse;  // the object the mouse is over
extern "C" int g_drag_follows_camera;   // whether a drag selects by the camera
extern "C" int g_camera_direction;      // the current camera's record
extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall show_production_panel(int show);

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// Whether a camera shows the surface
static __forceinline int surface(const Camera *camera)
{
    return g_camera_records.elements[camera->record_index].layer == 0;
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
    slot->drop_dead();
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

void ListSlot::drop_dead()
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
        delete_object_array(&slot->array);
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

int GameInterface::select(CActive *unit, int told, int level)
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
        if (unit->get_leader() && at(&selected[level], i) == unit->get_leader())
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
            unselect(0);
    }
    UnitList *list = unit->get_leader();
    if (list && bit_of(part) == bit_of(list->player_part())) {
        ::add(&selected[level], list);
        list->set_told(1, told);
        return 1;
    }
    ::add(&selected[level], unit);
    unit->set_told(1, told);
    return 1;
}

int GameInterface::unselect(CActive *unit)
{
    if (unit) {
        UnitList *list = unit->get_leader();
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
            selected->set_told(0, 1);
        }
        let_go(selected);
    }
    return 1;
}

void GameInterface::unit_list_changed(UnitList *unit, CountedObject *left)
{
    CActive *object = (CActive *)left;
    if (object->is_selected()) {
        int i = -1;
        while (List<Inline>::next_live(selected[level_index].array, i))
            if (selected[level_index].array->elements[i] == object) {
                List<Inline>::remove(selected[level_index].array, i);
                show_selection_again(1, 0, 0);
                return;
            }
    } else
        object->set_told(1, 0);
}

int GameInterface::has_painting_vehicle()
{
    int i = -1;
    while (List<Inline>::next_live(selected[level_index].array, i)) {
        MapObject *object = (MapObject *)selected[level_index].array->elements[i];
        if (object && object->player_part()
            && bit_of(object->player_part()) == bit_of(part)
            && is_kind(object, OBJECT_REPAIR_VEHICLE) && object->can_paint())
            return 1;
    }
    return 0;
}

// Whether what's selected is the player's vehicles, with one of another kind
// after the first
int GameInterface::has_mixed_vehicles()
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

STATIC_TEXT(g_command_give_units_text, destruct_command_give_units_text)
STATIC_TEXT(g_command_give_units_description_text, destruct_command_give_units_description_text)
extern "C" BYTE g_find_commands_statics;
// and a platoon's and those for special units (src/gamels.cpp)
extern "C" WideText g_command_form_platoon_text;
extern "C" WideText g_command_form_platoon_description_text;
extern "C" void destruct_command_form_platoon_text();
extern "C" void destruct_command_form_platoon_description_text();
extern "C" WideText g_command_remove_unit_from_special_tab_description_text;
extern "C" WideText g_command_remove_unit_from_special_tab_text;
extern "C" WideText g_command_add_unit_to_special_tab_description_text;
extern "C" WideText g_command_add_unit_to_special_tab_text;
extern "C" void destruct_command_remove_unit_from_special_tab_description_text();
extern "C" void destruct_command_remove_unit_from_special_tab_text();
extern "C" void destruct_command_add_unit_to_special_tab_description_text();
extern "C" void destruct_command_add_unit_to_special_tab_text();

// A command added to those what's selected can be given
static __forceinline void add_command(SelectionCommandArray *commands, int number, const WCHAR *text,
                                      int value, const WCHAR *description, int is_special = 0)
{
    MenuCommand command;
    command.command_type = number;
    command.has_second_name = 0;
    command.units_differ = 0;
    command.is_hidden = is_special;
    command.works_by_key = 1;
    put(command.command_name, text);
    command.parameter = 0;
    command.key = value;
    put(command.description, description);
    commands->add(command);
}

// A command taken out of them
static __forceinline void take_out(SelectionCommandArray *commands, int index)
{
    int rest = commands->count - index - 1;
    MenuCommand *command = &commands->elements[index];
    command->description.destroy();
    command->second_name.destroy();
    command->command_name.destroy();
    if (rest)
        memcpy(command, command + 1, rest * sizeof *command);
    commands->count--;
}

// What's selected can be given: its objects' commands, a platoon's, a special
// unit's if the first is the player's, the units given away; without those
// that are disabled
void GameInterface::find_commands()
{
    SelectionCommandArray *commands = &selection_commands;
    int i = -1;
    int count = 0;
    commands->remove_all();
    while (List<ByDeleting>::next_live_at(selected[level_index].array, i)) {
        CActive *object = (CActive *)selected[level_index].array->elements[i];
        object->add_script_commands(commands);
        object->flags &= ~0x100;
        count++;
    }
    if (count > 1) {
        START_STATIC(g_command_form_platoon_text, g_find_commands_statics, 1,
                     destruct_command_form_platoon_text)
        START_STATIC(g_command_form_platoon_description_text, g_find_commands_statics, 2,
                     destruct_command_form_platoon_description_text)
        if (g_command_form_platoon_text.buffer->length == 0) {
            look_up_text(&g_command_form_platoon_text, "translateCommandFormPlatoon");
            look_up_text(&g_command_form_platoon_description_text, "translateCommandFormPlatoonDescription");
        }
        add_command(commands, 0x151, g_command_form_platoon_text.buffer->text, 0,
                    g_command_form_platoon_description_text.buffer->text);
    }
    if (live(&selected[level_index])) {
        int first = -1;
        selected[level_index].next(&first);
        MapObject *object = (MapObject *)at(&selected[level_index], first);
        if (object->player_part() && bit_of(object->player_part()) == bit_of(part)) {
            START_STATIC(g_command_add_unit_to_special_tab_text, g_find_commands_statics, 4,
                         destruct_command_add_unit_to_special_tab_text)
            START_STATIC(g_command_add_unit_to_special_tab_description_text, g_find_commands_statics, 8,
                         destruct_command_add_unit_to_special_tab_description_text)
            START_STATIC(g_command_remove_unit_from_special_tab_text, g_find_commands_statics, 0x10,
                         destruct_command_remove_unit_from_special_tab_text)
            START_STATIC(g_command_remove_unit_from_special_tab_description_text, g_find_commands_statics,
                         0x20, destruct_command_remove_unit_from_special_tab_description_text)
            if (g_command_add_unit_to_special_tab_text.buffer->length == 0) {
                look_up_text(&g_command_add_unit_to_special_tab_text, "translateCommandAddUnitToSpecialTab");
                look_up_text(&g_command_add_unit_to_special_tab_description_text,
                             "translateCommandAddUnitToSpecialTabDescription");
                look_up_text(&g_command_remove_unit_from_special_tab_text,
                             "translateCommandRemoveUnitFromSpecialTab");
                look_up_text(&g_command_remove_unit_from_special_tab_description_text,
                             "translateCommandRemoveUnitFromSpecialTabDescription");
            }
            add_command(commands, 0x166, g_command_add_unit_to_special_tab_text.buffer->text, 0,
                        g_command_add_unit_to_special_tab_description_text.buffer->text, 1);
            add_command(commands, 0x167, g_command_remove_unit_from_special_tab_text.buffer->text, 0,
                        g_command_remove_unit_from_special_tab_description_text.buffer->text, 1);
        }
    }
    if (part->has_ally_with_ai() && has_mixed_vehicles()) {
        int levels = 0;
        for (int j = 0; j < 4; j++)
            if (g_levels[j])
                levels++;
        if (levels <= 1 && part->player->can_give_units) {
            START_STATIC(g_command_give_units_text, g_find_commands_statics, 0x40,
                         destruct_command_give_units_text)
            START_STATIC(g_command_give_units_description_text, g_find_commands_statics, 0x80,
                         destruct_command_give_units_description_text)
            if (g_command_give_units_text.buffer->length == 0) {
                look_up_text(&g_command_give_units_text, "translateCommandGiveUnits");
                look_up_text(&g_command_give_units_description_text, "translateCommandGiveUnitsDescription");
            }
            add_command(commands, 0x9c, g_command_give_units_text.buffer->text, 0x100,
                        g_command_give_units_description_text.buffer->text);
        }
    }
    commands->sort();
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
void GameInterface::commands_changed()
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
            int count = selection_commands.count;
            find_commands();
            if (selection_commands.count != count) {
                if (selection_page)
                    selection_page->refresh_selection(1);
            } else if (selection_page)
                selection_page->refresh_command_texts(1);
            field_288 = 0;
            break;
        }
    }
    if (g_production_panel) {
        int shown = g_production_panel->show_selected_building();
        if (shown == 1)
            show_production_panel(1);
        else if (shown == 2)
            show_production_panel(0);
    }
}

// The groups rid of the objects that are gone or no longer the player's,
// and a transport's group told of its level. After a transport that's gone
// the next object is passed over until the next time.
void GameInterface::drop_gone_from_groups()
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
                    if (level != this->groups.elements[group].level_index)
                        this->groups.elements[group].level_index = level;
                    i++;
                }
            } else if (!(object->flags & 2)
                       || object->player_part()->get_level_index()
                              != this->groups.elements[group].level_index
                       || bit_of(object->player_part()) != bit_of(part)) {
                List<Inline>::remove_at(&this->groups.elements[group].objects, i);
                count--;
                if (count == 0 && (chosen_group & 0xffff) == group)
                    chosen_group = -1;
            } else
                i++;
        }
    }
}

// --- what a rectangle holds -------------------------------------------------

extern "C" int __stdcall is_object_before(CountedObject *const *element, CountedObject *object)
{
    return *element < object;
}

SortedObjectArray *SortedObjectArray::construct(Order order)
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    comes_before = order;
    return this;
}

// An object in the rectangle: selected or not, once, if the player sees it
#define PICK()                                                                  \
    if (found.array()->index_of(object) == -1 && object->is_seen_by(bit)) {     \
        if (!any_yet) {                                                         \
            any_yet = 1;                                                        \
            if (how == 0)                                                       \
                unselect(0);                                                    \
        }                                                                       \
        found.array()->insert(object);                                          \
        if (how == 0 || how == 1)                                               \
            select(object, 1, level_index);                                     \
        else                                                                    \
            unselect(object);                                                   \
    }

int GameInterface::select_in_rectangle(int x1, int y1, int x2, int y2, int layer, BYTE how)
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

extern "C" Span g_shown_tile_rows[256];         // by tile's row,
extern "C" Span g_shown_cell_rows[64];          // and by cell's

// The same for a rectangle on the screen: which tiles that is depends on how the camera looks
int GameInterface::select_in_camera_rectangle(int x1, int y1, int x2, int y2, int layer, int camera, BYTE how)
{
    Found found;
    int any_yet = 0;
    WORD bit = bit_of(part);
    rows_of_rectangle(&part->get_level()->edges, x1, y1, x2, y2, camera, g_shown_tile_rows);
    cell_spans_of(g_shown_tile_rows, g_shown_cell_rows);
    for (int row = 0; row < 64; row++)
        if (g_shown_cell_rows[row].first != -1) {
            int first = g_shown_cell_rows[row].first;
            int last = g_shown_cell_rows[row].last;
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
                        if (x >= g_shown_tile_rows[y].first && x <= g_shown_tile_rows[y].last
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

extern "C" int __stdcall is_camera_on_surface(int view);  // whether a view shows the surface

// The number of the cursor for each of what the mouse can be over
__forceinline int GameInterface::cursor(int index)
{
    return cursors.cursors.cursor_by_target[index];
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
extern "C" int g_orders_within_reach;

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

// The cursor over a tile, by its number in g_cursors_texture: 1 where nothing can be ordered
int GameInterface::cursor_of_tile(int x, int y)
{
    int layer = !is_camera_on_surface(-1);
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
        || far_from(chosen, x * 0x100, y * 0x100) > chosen->longest_weapon_range() * 0x100)
        && g_orders_within_reach)
        return 1;
    if (part->player->player_bit & g_unseen_cells[layer][y >> 2][x >> 2]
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

// And over an object, by what it is, whose, and whether what is selected reaches it
int GameInterface::cursor_of_object(MapObject *over)
{
    CActive *object = (CActive *)over;
    int reaches = 1;
    CActive *chosen = own_building();
    if (chosen) {
        if (click_command == COMMAND_ATTACK || click_command == COMMAND_BUILDING_SUPER_ATTACK) {
            if (!((chosen->position.z ^ object->position.z) & 0xe000)
                && far_from(chosen, object->position.x, object->position.y)
                       <= chosen->longest_weapon_range() * 0x100)
                ;
            else if (g_orders_within_reach)
                return 1;
        } else {
            int range = chosen->longest_weapon_range();
            if (range > 0
                && ((chosen->position.z ^ object->position.z) & 0xe000
                    || far_from(chosen, object->position.x, object->position.y)
                           > range * 0x100)
                && g_orders_within_reach)
                reaches = 0;
        }
    }
    int index;
    if (is_kind(object, OBJECT_BUILDING)) {
        Building *building = (Building *)object;
        if (building->building_kind == BUILDING_TELEPORT
            && (building->get_linked_building() || its_friend(part, object))) {
            if (building->get_linked_building()) {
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
        } else if (either(building->building_kind, BUILDING_REFINERY, BUILDING_MINE_LC)) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x2a, 0x29)
            else if (building->values()->field_f4 & 0x20)
                EITHER(0x2c, 0x2b)
            else
                EITHER(0x17, 0x16)
        } else if (either(building->building_kind, BUILDING_RESOURCE_TRANSPORT_BASE,
                          BUILDING_MINE_TRANSPORT_LC)) {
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
    } else if (is_kind(object, OBJECT_VEHICLE) && object->is_wall()
               && !object->is_flier_down()) {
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
            index = ((Transport *)object)->can_take_vehicle() ? 0x37 : 0x38;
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

extern "C" int g_cursor_images[48];       // by cursor, its number to draw
extern "C" int g_building_tips_shown;   // whether buildings have tips
extern "C" int g_mouse_slack;           // how far the mouse can move and still be on one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int g_mouse_position_y;

STATIC_TEXT(g_cursor_tip_text, destruct_cursor_tip_text)
extern "C" BYTE g_cursor_over_object_statics;

// The tip closed and what it was for let go of, inline (as in
// src/interface.cpp), and where the game calls the release
#define CLOSE_TIP(clear)                                                        \
    if (building_tip_shown > 0) {                                               \
        building_tip_shown = 0;                                                 \
        clear_window(tip_building);                                             \
        if (building_tip && building_tip->is_window_open())                     \
            building_tip->close_tip();                                          \
        clear(building_tip);                                                    \
    }
static __forceinline void clear_called(BuildingTip *&slot)
{
    BuildingTip *none = 0;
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
int GameInterface::cursor_over_tile(int x, int y)
{
    CLOSE_TIP(clear_window)
    int number = g_cursor_images[cursor_of_tile(x, y)];
    int shift = 8;
    if (recording_state) {
        shift = 0x10;
        number += 0x1c00;
    }
    ADD_SELECTED(live_inline, only_inline(this), number, shift)
    return (clicked_cursor << 24) + number;
}

static __forceinline BuildingTip *construct(BuildingTip *tip)
{
    tip->construct();
    tip->building_name.buffer = 0;
    tip->building_name.init();
    set_vftable(tip, &BuildingTip::vftable);
    return tip;
}
static __forceinline BuildingTip *make_tip()
{
    BuildingTip *tip = (BuildingTip *)allocate_cleared(sizeof(BuildingTip));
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
        key.append(g_parameters.groups.elements[id >> 16].entries[id & 0xffff].name);
        const char *text = key.buffer->text;
        if (!look_up_text(&name, text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

// Whether the mouse has stayed near where it was
static __forceinline int apart(int first, int second)
{
    int apart = first - second;
    if (apart < 0)
        apart = -apart;
    return apart;
}
#define NEAR()                                                                  \
    (apart(tip_mouse_x, g_mouse_position / 8) <= g_mouse_slack                  \
     && apart(tip_mouse_y, g_mouse_position_y / 8) <= g_mouse_slack)

// Over an object; once it has stayed on one of the player's buildings for 20
// calls, the building's name is shown
int GameInterface::cursor_over_object(MapObject *object)
{
    int number = g_cursor_images[cursor_of_object(object)];
    int shift = 8;
    if (recording_state) {
        shift = 0x10;
        number += 0x1c00;
    }
    ADD_SELECTED(live, only_one(this), number, shift)
    if (g_building_tips_shown) {
        if (object && is_kind(object, OBJECT_BUILDING) && has(part, object)) {
            if (!g_mouse_slack)
                g_mouse_slack = (int)(g_screen_scale * 10.0f);
            if (object != tip_building) {
                if (tip_building) {
                    CLOSE_TIP(clear_called)
#ifdef PORT
                } else if (moon_is_between) {   // (the 20 calls are the counted frames')
#endif
                } else if (building_tip_shown >= 20) {
                    share_object(tip_building, object);
                    if (building_tip && building_tip->is_window_open())
                        building_tip->close_tip();
                    START_STATIC(g_cursor_tip_text, g_cursor_over_object_statics, 1, destruct_cursor_tip_text)
                    BuildingTip *tip = make_tip();
                    Building *building = (Building *)object;
                    if (building->building_kind == BUILDING_COPULA && building->raised_building
                        && building->raised_building->entry_id != -1)
                        name_of(building->raised_building->entry_id, g_cursor_tip_text);
                    else
                        name_of(building->entry_id, g_cursor_tip_text);
                    wrap_text(&g_cursor_tip_text, (int)(g_screen_scale * 80.0f), g_looks[19], -1,
                              0);
                    tip->make_building_tip(g_cursor_tip_text.buffer->text,
                        building->building_kind == BUILDING_COPULA && building->raising_ticks != -1);
                    BuildingTip *old = building_tip;
                    building_tip = tip;
                    if (tip)
                        tip->references++;
                    if (old)
                        old->give_up();
                    tip_mouse_x = g_mouse_position / 8;
                    tip_mouse_y = g_mouse_position_y / 8;
                } else if (building_tip_shown == 0) {
                    tip_mouse_x = g_mouse_position / 8;
                    tip_mouse_y = g_mouse_position_y / 8;
                    building_tip_shown = 1;
                } else if (NEAR())
                    building_tip_shown++;
                else
                    building_tip_shown = 0;
            } else if (!NEAR()) {
                CLOSE_TIP(clear_window)
            }
        } else {
            CLOSE_TIP(clear_called)
        }
    }
    return (clicked_cursor << 24) + number;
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
void GameInterface::give_up_mouse_action(int orders)
{
    if (recording_state) {
        if (recording_state == 1) {
            give(this, 0x11b);
            if (selection_page)
                selection_page->check_record_button(0);
        } else {
            give(this, 0x11e);
            if (selection_page)
                selection_page->check_quick_record_button(0);
        }
        recording_state = 0;
    }
    switch (mouse_state) {
    case 1:
        pressed_x = -1;
        pressed_y = -1;
        order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
        mouse_state = 0;
        click_command = 2;
        break;
    case 4:
        if (orders || (click_command != 0x161 && click_command != COMMAND_BUILD_FROM_ORBIT)) {
            order_marks.hide_place();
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
    chosen_group = -1;
}

// Whether any tile of a cell is shown, by cell_corner_bits
static __forceinline int shown(int x, int y)
{
    int left = x * 4;
    for (int j = y * 4; j <= y * 4 + 3; j++)
        for (int i = left; i <= left + 3; i++)
            if (cell_corner_bits(i, j))
                return 1;
    return 0;
}

// Whether an object is among those GameInterface::select_like is asked for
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
        return object->weapon_kinds() & 1;
    case 4:
        return ~object->weapon_kinds() & 1;
    case 5:
        return chassis == (object->entry_id & 0xffff0000)
            && (first == -1 && !object->child(0)
                || object->child(0)
                    && (object->child(0)->entry_id & 0xffff0000) == first);
    }
    return 0;
}

// The player's units in what's shown selected or not (how as select_in_rectangle's): all
// of them, those that don't fly, those that do, those with or without the bit
// 0 of their weapon_kinds, or those like the one given
int GameInterface::select_like(BYTE by, BYTE how, MapObject *like)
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
    int layer = !(get_view(-1) ? surface(get_view(-1)->get_camera(-1)) : 0);
    get_shown_tiles(&area);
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
                                    unselect(0);
                            }
                            if (how == 0 || how == 1)
                                select(object, 1, level_index);
                            else
                                unselect(object);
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
     || DIALOG(18) && (((GiftDialog *)dialog)->get_is_money() == 1              \
                       || some(&selected[level_index])))

// What the interface shows of what's selected, again; mouse: what the mouse
// is doing, and the orders kept, aren't given up
void GameInterface::show_selection_again(int orders, int all, int mouse)
{
    switch (mouse_state) {
    case 1:
        if (!mouse) {
            pressed_x = -1;
            pressed_y = -1;
            order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
            mouse_state = 0;
            click_command = 2;
        }
        break;
    case 4:
        if (all || (click_command != 0x161 && click_command != COMMAND_BUILD_FROM_ORBIT)) {
            order_marks.hide_place();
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
        chosen_group = -1;
    if (!orders && recording_state && (!mouse || !live(&selected[level_index]))) {
        if (recording_state == 1) {
            give(this, 0x11b);
            if (selection_page)
                selection_page->check_record_button(0);
        } else {
            give(this, 0x11e);
            if (selection_page)
                selection_page->check_quick_record_button(0);
        }
        recording_state = 0;
    }
    if (live(&selected[level_index])) {
        int i = -1;
        selected[level_index].next(&i);
        MapObject *first = (MapObject *)selected[level_index].array->elements[i];
        if (first->player_part() && bit_of(first->player_part()) == bit_of(part))
            find_commands();
        else
            selection_commands.remove_all();
    } else
        selection_commands.remove_all();
    if (selection_page)
        selection_page->refresh_selection(0);
    if (dialog) {
        if (dialog->is_window_open()) {
            if (!STAYS()) {
                dialog->close(-1);
                clear_window(dialog);
            }
        } else
            clear_window(dialog);
    }
    if (g_production_panel) {
        int shown = g_production_panel->show_selected();
        if (shown == 1)
            show_production_panel(1);
        else if (shown == 2)
            show_production_panel(0);
    }
    if (!all) {
        if (buildings_page)
            buildings_page->press_selected();
        if (platoons_page)
            platoons_page->press_selected();
        if (vehicles_page)
            vehicles_page->press_selected();
    }
    order_marks.selection_changed();
    give_up_level();
}

// The left button dragged: a rectangle drawn from where it was pressed
int GameInterface::left_dragged(const Position *from, const Position *position, BYTE keys)
{
    if (stopped())
        return 1;
    if (mouse_state != 1) {
        if (g_mouse_buttons & 2)
            return 1;
        if (mouse_state == 4)
            order_marks.hide_place();
        mouse_state = 1;
        if (CONTROL())
            drag_keys = 1;
        else if (ALT())
            drag_keys = 2;
        else
            drag_keys = 0;
        give_up_level();
    }
    int x = g_tile_under_mouse_x;
    int y = g_tile_under_mouse_y;
    if (pressed_x == -1) {
        if (x != -1) {
            pressed_x = x;
            pressed_y = y;
            drag_from.x = pressed_x;
            drag_from.y = pressed_y;
            drag_from.z = position->z;
            drag_to.copy(drag_from);
            drag_camera_direction = g_camera_direction;
            order_marks.draw_drag_rectangle(1, &drag_from, &drag_to, drag_camera_direction, drag_keys);
        }
    } else if (x != -1) {
        Position to(x, y, position->z);
        if (!same(to, drag_to)) {
            order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
            drag_to.copy(to);
            drag_camera_direction = g_camera_direction;
            order_marks.draw_drag_rectangle(1, &drag_from, &drag_to, drag_camera_direction, drag_keys);
        }
    }
    return 1;
}

// The left button pressed: where a drag would begin
int GameInterface::left_pressed_on_map(const Position *position, int a)
{
    if (!stopped() && mouse_state != 1 && !(g_mouse_buttons & 2)) {
        part->get_level();
        pressed_x = g_tile_under_mouse_x;
        pressed_y = g_tile_under_mouse_y;
        if (pressed_x != -1) {
            drag_to.x = drag_from.x = pressed_x;
            drag_to.y = drag_from.y = pressed_y;
            drag_to.z = drag_from.z = position->z;
            drag_camera_direction = g_camera_direction;
        }
    }
    return 1;
}

// The left button let go of after a drag: what the rectangle holds selected,
// by the tiles or by the camera (a switch)
int GameInterface::left_released_on_map(const Position *position, int b)
{
    if (stopped())
        return 1;
    if (mouse_state == 1) {
        give_up_mouse_action(0);
        pressed_x = -1;
        pressed_y = -1;
        if (!g_drag_follows_camera) {
            select_in_rectangle(drag_from.x, drag_from.y, drag_to.x,
                                drag_to.y, !surface_shown(), drag_keys);
            order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
            show_selection_again(1, 0, 0);
        } else {
            select_in_camera_rectangle(drag_from.x, drag_from.y, drag_to.x,
                                       drag_to.y, !surface_shown(), drag_camera_direction, drag_keys);
            order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
            show_selection_again(1, 0, 0);
        }
    } else
        left_clicked();
    return 1;
}

// The orders the mouse gives, by the cursor shown: over a tile and over an
// object. 2 is none, 0x34 the one chosen (click_command).
struct CursorOrders {
    WORD over_tile;                     // over a tile
    WORD over_object;                   // over an object
};
extern "C" const CursorOrders g_orders_by_cursor[48];
extern "C" CommandType *__stdcall command_type_of(int type);    // a command's entry
extern "C" int g_extended_selection_key_place;  // the place of the command 0xa2, held down to go on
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
    tile.assign_called(&at);
}

// Whether an order can be given in a layer, by its entry's field_5: 3 in
// both, 1 above ground, 2 underground
static __forceinline int fits_layer(int where, int layer)
{
    return where == 3 || where == 1 && layer == 0 || where == 2 && layer == 1;
}

void GameInterface::left_clicked_object(Held<MapObject> object)
{
    int cursor;
    switch (cursor = cursor_of_object(object.object)) {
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
        WORD type = g_orders_by_cursor[cursor].over_object;
        if (type == 0x40)
            type = click_command;
        if (type == 2)
            break;
        int number = type;
        const CommandType *entry = command_type_of(number);
        if (!fits_layer(entry->layers, tile.z))
            break;
        int ticks = shown_for(number);
        clicked_frame = g_frame_count;
        clicked_cursor = ticks;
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
            give_up_mouse_action(0);
            if (CONTROL()) {
                if (!unit->is_selected()) {
                    clicked_frame = g_frame_count;
                    clicked_cursor = 0x20;
                    select(unit, 1, level_index);
                }
            } else if (ALT()) {
                if (unit->is_selected()) {
                    clicked_frame = g_frame_count;
                    clicked_cursor = 0x20;
                    unselect(unit);
                }
            } else {
                clicked_frame = g_frame_count;
                clicked_cursor = 0x20;
                unselect(0);
                if (unit)
                    select(unit, 1, level_index);
            }
            show_selection_again(1, 0, 0);
        }
    }
}

void GameInterface::tile_right_clicked(int x, int y)
{
    int cursor;
    switch (cursor = cursor_of_tile(x, y)) {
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
    WORD type = g_orders_by_cursor[cursor].over_tile;
    if (type == 0x40)
        type = click_command;
    if (type == 2)
        return;
    int number = type;
    CommandType *entry = command_type_of(number);
    int layer = !(get_view(-1) ? surface(get_view(-1)->get_camera(-1)) : 0);
    if (!fits_layer(entry->layers, layer))
        return;
    int ticks = shown_for(number);
    clicked_frame = g_frame_count;
    clicked_cursor = ticks;
    UnitCommand *command = make_command(number);
    command->parameters[0] = x;
    command->parameters[1] = y;
    command->parameters[2] = layer;
    clear(command->target_object, g_null_object_game);
    give_command(command, 0);
    release(command);
}

void GameInterface::hide_mouse_marks()
{
    is_putting_building = 0;
    has_building_to_order = 0;
    switch (mouse_state) {
    case 1:
        pressed_x = -1;
        pressed_y = -1;
        order_marks.draw_drag_rectangle(0, &drag_from, &drag_to, drag_camera_direction, drag_keys);
        break;
    case 4:
        order_marks.hide_place();
        break;
    }
}

// The same, inline
static __forceinline void leave(GameInterface *game)
{
    game->is_putting_building = 0;
    game->has_building_to_order = 0;
    switch (game->mouse_state) {
    case 1:
        game->pressed_x = -1;
        game->pressed_y = -1;
        game->order_marks.draw_drag_rectangle(0, &game->drag_from, &game->drag_to,
                                              game->drag_camera_direction, game->drag_keys);
        break;
    case 4:
        game->order_marks.hide_place();
        break;
    }
}

// Whether a command can be given in a layer, by its entry
static __forceinline int allowed(int number, int layer)
{
    CommandType *entry = command_type_of(number);
    return fits_layer(entry->layers, layer);
}

// What the mouse shows the place of ordered there: by click_place_kind, a tile, a
// line or two tiles, a building
void GameInterface::order_building_put()
{
    switch (click_place_kind) {
    case 0: {
        Position tile(0, 0, 0);
        order_marks.get_tile(&tile);
        CommandType *entry = command_type_of(click_command);
        if (!fits_layer(entry->layers, tile.z))
            return;
        UnitCommand *command = (UnitCommand *)allocate_command(sizeof(UnitCommand));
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
        order_marks.get_ends(&from, &to);
        CommandType *entry = command_type_of(click_command);
        if (!fits_layer(entry->layers, from.z))
            return;
        UnitCommand *command = (UnitCommand *)allocate_command(sizeof(UnitCommand));
        command = command ? command->construct(click_command) : 0;
        command->parameters[0] = from.x;
        command->parameters[1] = from.y;
        command->parameters[2] = from.z;
        command->parameters[3] = to.x;
        command->parameters[4] = to.y;
        command->parameters[5] = to.z;
        if (has_building_to_order) {
            command->entry = building_to_order;
            has_building_to_order = 0;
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
        order_marks.get_building_place(&index, &tile, &direction);
        CommandType *entry = command_type_of(click_command);
        if (!fits_layer(entry->layers, tile.z))
            return;
        UnitCommand *command = (UnitCommand *)allocate_command(sizeof(UnitCommand));
        command = command ? command->construct(click_command) : 0;
        command->parameters[0] = tile.x;
        command->parameters[1] = tile.y;
        command->parameters[2] = tile.z;
        command->parameters[3] = direction;
        command->entry = index;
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
            && cursor_of_tile(x, y) != 1) {                                     \
            clicked_frame = g_frame_count;                                      \
            clicked_cursor = 0x23;                                              \
            int again = -1;                                                     \
            if (click_place_kind == 7)                                          \
                again = order_marks.building_entry;                             \
            if (order_marks.give_place(x, y, !is_surface)) {                    \
                order_marks.forget_place();                                     \
                order_building_put();                                           \
                mouse_state = 0;                                                \
                click_command = 2;                                              \
                give_up_level();                                                \
            }                                                                   \
            if (again != -1 && more()) {                                        \
                if (part->player->race != RACE_LC) {                                  \
                    leave_it;                                                   \
                    const CommandType *entry = command_type_of(COMMAND_BUILD);           \
                    if (entry)                                                  \
                        order_marks.begin_building(again, entry->layers);       \
                    else                                                        \
                        order_marks.begin_building(again, 3);                   \
                    mouse_state = 4;                                            \
                    click_place_kind = 7;                                       \
                    click_command = COMMAND_BUILD;                                       \
                    usual_cursor = 0x15;                                        \
                    order_cursor_shown = 0;                                     \
                    choose_order_cursor(0);                                     \
                    give_up_level();                                            \
                } else                                                          \
                    choose_building(again);                                     \
            }                                                                   \
        }                                                                       \
    }

// Whether another of the building just put is held: for the Lunar Corporation
// while the key for it's down, and for the others while recording_state is set
__forceinline int GameInterface::more()
{
    if (part->player->race != RACE_LC)
        return recording_state != 0;
    return g_extended_selection_key_place != -1
        && g_keyboard[g_command_keys[g_extended_selection_key_place].key] & 0x80;
}

void GameInterface::left_clicked()
{
    if (g_mouse_buttons & 2)
        return;
    MapObject *over = g_object_under_mouse;
    if (over) {
        switch (mouse_state) {
        case 0:
            left_clicked_object(over);
            break;
        case 2:
            left_clicked_object(over);
            mouse_state = 0;
            click_command = 2;
            give_up_level();
            break;
        case 3:
            left_clicked_object(over);
            break;
        case 4: {
            RECT edges = part->get_level()->edges;
            int x = g_tile_under_mouse_x;
            int y = g_tile_under_mouse_y;
            PUT(x, y, (get_view(-1) ? surface(get_view(-1)->get_camera(-1)) : 0),
                hide_mouse_marks())
            break;
        }
        }
        return;
    }
    RECT edges = part->get_level()->edges;
    int x = g_tile_under_mouse_x;
    int y = g_tile_under_mouse_y;
    if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
        switch (mouse_state) {
        case 0:
            tile_right_clicked(x, y);
            break;
        case 2:
            tile_right_clicked(x, y);
            mouse_state = 0;
            click_command = 2;
            give_up_level();
            break;
        case 3:
            tile_right_clicked(x, y);
            break;
        case 4:
            PUT(x, y, (current_view() ? surface(current_view()->get_camera(-1)) : 0), leave(this))
            break;
        }
    }
}

// The right button, let go of: a move there, if what's selected can be given
// one
int GameInterface::right_clicked_on_map(const Position *position, int a)
{
    if (stopped())
        return 1;
    if (selection_commands.index_of(COMMAND_MOVE) != -1) {
        UnitCommand *command = make_command(COMMAND_MOVE);
        command->parameters[0] = high_byte(position->x);
        command->parameters[1] = high_byte(position->y);
        command->parameters[2] = !(current_view() ? surface(get_view(-1)->get_camera(-1)) : 0);
        clear(command->target_object, g_null_object_game);
        give_command(command, 0);
        release(command);
        return 1;
    }
    if (click_command == COMMAND_BUILDING_SUPER_ATTACK) {
        tile_right_clicked(high_byte(position->x), high_byte(position->y));
        if (mouse_state == 2) {
            mouse_state = 0;
            click_command = 2;
            give_up_level();
        }
    } else if (click_command >= 0x12f && click_command <= 0x134) {
        tile_right_clicked(high_byte(position->x), high_byte(position->y));
        if (mouse_state == 2) {
            mouse_state = 0;
            click_command = 2;
            give_up_level();
        }
    }
    return 0;
}

// The panel's first tab chosen again
static __forceinline void first_tab(GameInterface *game)
{
    if (g_interface_switch_to_selection_tab_on_dbl_click && game->selection_page && g_panels_shown & 0x10)
        game->show_tab(game->page_tabs[0]);
}

// A double click: every vehicle of the kind of the one under the mouse
int GameInterface::double_clicked_on_map(const Position *position, int b)
{
    if (stopped())
        return 1;
    MapObject *object = g_object_under_mouse;
    if (object && is_kind(object, OBJECT_VEHICLE) && is_of(object, part)
        && cursor_of_object(object) == 2) {
        BYTE keys = held_keys();
        give_up_mouse_action(0);
        if (select_like(5, keys, object)) {
            clicked_frame = g_frame_count;
            clicked_cursor = 0x20;
        }
        show_selection_again(1, 0, 0);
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
    for (int i = 0; i < game->building_groups.count; i++)
        if (building == *&game->building_groups.elements[i].building)
            return i;
    return -1;
}
static __forceinline int entry_of(const BuildingGroups *building, int kind)
{
    for (int i = 0; i < building->group_buttons.count; i++) {
        GroupButton entry = building->group_buttons.elements[i];
        if (kind == entry.vehicle_kind)
            return i;
    }
    return -1;
}

// A building's entry before it's in the array, made by a call
struct MadeEntry {
    CountedObject *building;
    GroupButtonArray group_buttons;
};

// The building selected alone has the vehicles of the kind the mouse is over
// put in a group as they're made, or no longer if that's the group they went
// to. The kind's button is told of the group.
int GameInterface::set_group_for_made(int group)
{
    CountedObject *building = only_one(this);
    if (!building || !is_kind(building, OBJECT_BUILDING) || !has(part, (MapObject *)building)
        || !((Building *)building)->get_makes_units())
        return 0;
    int kind = -1;
    int button = -1;
    if (!g_production_panel)
        return 0;
    InnerDialog *page = g_production_panel->record_under_mouse(&kind, &button);
    if (kind == -1)
        return 0;
    int place = place_of(this, building);
    if (place == -1) {
        MadeEntry made;
        made.building = 0;
        made.group_buttons.construct();
        hold(made.building, building);
        BuildingGroupsArray *buildings = &building_groups;
        int last = buildings->count;
        buildings->set_size(last + 1, -1, 1);
        BuildingGroups *to = &buildings->elements[last];
        hold(to->building, made.building);
        to->group_buttons.set_size(made.group_buttons.count, -1, 1);
        GroupButton *out = to->group_buttons.elements;
        const GroupButton *from = made.group_buttons.elements;
        for (int count = made.group_buttons.count; count; count--)
            *out++ = *from++;
        place = last;
        made.group_buttons.destruct();
        let_go(made.building);
    }
    int entry = entry_of(&building_groups.elements[place], kind);
    if (entry == -1) {
        GroupButtonArray *entries = &building_groups.elements[place].group_buttons;
        GroupButton made;
        made.vehicle_kind = kind;
        entry = entries->count;
        entries->set_size(entry + 1, -1, 1);
        entries->elements[entry] = made;
    }
    BuildingGroups *kept = &building_groups.elements[place];
    int &goes = kept->group_buttons.elements[entry].group_number;
    if (goes != group) {
        goes = group;
        if (page)
            ((ProductionPage *)page)->set_group_number(kind, button, group);
        return 1;
    }
    int move = kept->group_buttons.count - (entry + 1);
    if (move)
        memcpy(&kept->group_buttons.elements[entry], &kept->group_buttons.elements[entry + 1],
               move * sizeof *kept->group_buttons.elements);
    kept->group_buttons.count--;
    if (page)
        ((ProductionPage *)page)->set_group_number(kind, button, -1);
    if (building_groups.elements[place].group_buttons.count == 0)
        building_groups.remove_at(place);
    return 1;
}

extern "C" int __stdcall show_surface_in_view(int level, int view, int again);  // a level shown in a view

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
void GameInterface::press_page_object(CountedObject *pressed, int a, int ctrl, int shift, int anothers)
{
    CActive *object = (CActive *)pressed;
    if (!(object->flags & 4) && !is_kind(object, OBJECT_UNIT_LIST))
        return;
    if (object->entry_values[0x13] & 0x10)
        return;
    PlayerPart *own = part;
    if (object->player_part() == own) {
        if (!selected_alone(this, object) || shift) {
            give_up_mouse_action(0);
            if (ctrl)
                select(object, 1, level_index);
            else if (shift)
                unselect(object);
            else {
                unselect(0);
                select(object, 1, level_index);
            }
            show_selection_again(1, 0, 0);
        }
    } else {
        if (!anothers || shift)
            return;
        Level *level = g_levels[object->player_part()->get_level_index()];
        if (!level || !get_view(-1) || !bring_view_to(level, get_view(-1), 0))
            return;
        if (!selected_alone(this, object)) {
            give_up_mouse_action(0);
            unselect(0);
            select(object, 1, level_index);
            show_selection_again(1, 0, 0);
        }
    }
    if (a && selection_page && g_panels_shown & 0x10)
        show_tab(page_tabs[0]);
}

// The view moved to an object, or to the unit of a list; its other side
// shown first if it's there
#define TO_ITS_PLACE(object, camera)                                            \
    if (is_kind(object, OBJECT_UNIT_LIST))                                               \
        object = ((UnitList *)object)->get_given_unit();                        \
    if (!object)                                                                \
        return;                                                                 \
    Position place = object->position;                                          \
    int x = high_byte(place.x);                                                 \
    int y = high_byte(place.y);                                                 \
    if (place.z >> 13 != !is_camera_on_surface(-1))                             \
        show_surface_in_view(!is_camera_on_surface(-1), -1, 0);                 \
    if (!current_view())                                                        \
        return;                                                                 \
    Camera *shown = camera;                                                     \
    if (shown)                                                                  \
        shown->look_at(x, y, 1);

// An item pressed twice: its object looked at
void GameInterface::look_at_object(CountedObject *pressed, int anothers)
{
    MapObject *object = (MapObject *)pressed;
    PlayerPart *own;
    if (object && (own = part, object->player_part() == own)) {
        TO_ITS_PLACE(object, current_view()->cameras[current_view()->camera_index])
    } else {
#ifdef PORT
        if (!anothers || !object)
            return;
#else
        // the original asks no object at all here too
        if (!anothers)
            return;
#endif
        Level *level = g_levels[object->player_part()->get_level_index()];
        if (!level || !current_view() || !bring_view_to(level, current_view(), 0))
            return;
        TO_ITS_PLACE(object, current_view()->get_camera(-1))
    }
}
