// The panels' pages (docs/HOOK.md, "The panels' pages"; src/pages.h)
#include <windows.h>
#include <stdlib.h>
#include "lists.h"
#include "pages.h"
#include "building.h"
#include "effects.h"
#include "game.h"
#include "params.h"
#include "part.h"
#include "player.h"
#include "research.h"
#include "unit.h"
#include "weapon.h"
#include "port.h"
#include "buildingkind.h"
#include "gamestate.h"
#include "objectkind.h"
#include "windowmessages.h"
#include "constructionids.h"

// The null object this file's slots are set to: 0, in .rdata
static CountedObject *const g_null_object_pages = 0;
// The object the first page shows, held
extern "C" CountedObject *g_selected_object;
// Which panels are shown: bit 4 the game's pages, 5 the labs' and factories'
extern "C" unsigned g_panels_shown;
extern "C" int g_game_state;            // the game's state (src/natives_player.cpp)
class CommandType;
extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0

// A tip, or a mesh, let go of and its slot set to nothing
#define NO_TIP ((ControlTip *)0)
static __forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    if (slot)
        slot->release_reference();
    slot = mesh;
}
static __forceinline void clear_mesh(Mesh *&slot)
{
    Mesh *none = 0;
    set_mesh(slot, none);
}

// MFC's DestructElements for tips, and for meshes
static __forceinline void destruct_tips(ControlTip **tips, int count)
{
    for (; count; count--, tips++)
        if (*tips)
            (*tips)->give_up();
}

// Every tip let go of; closed first
static __forceinline void empty_tips(Tips &tips)
{
    if (tips.count > 0) {
        destruct_tips(tips.elements, tips.count);
        tips.count = 0;
    }
}
static __forceinline void close_tips(Tips &tips)
{
    int count = tips.count;
    for (int i = 0; i < count; i++) {
        if (tips.elements[i] && tips.elements[i]->is_window_open())
            tips.elements[i]->close_tip();
        set_window(tips.elements[i], NO_TIP);
    }
    empty_tips(tips);
}

// The same where the game calls the release
static __forceinline void set_window_called(ControlTip *&slot, ControlTip *window)
{
    if (slot)
        slot->release_reference();
    slot = window;
}
static __forceinline void destruct_tips_called(ControlTip **tips, int count)
{
    for (; count; count--, tips++)
        ((HeldReference *)tips)->deleting_destructor(0);
}
static __forceinline void empty_tips_called(Tips &tips)
{
    if (tips.count > 0) {
        destruct_tips_called(tips.elements, tips.count);
        tips.count = 0;
    }
}
// The array's destructor
static __forceinline void destroy_tips(Tips &tips)
{
    set_vftable(&tips, &TipArray::vftable);
    if (tips.elements) {
        destruct_tips_called(tips.elements, tips.count);
        deallocate(tips.elements);
        tips.elements = 0;
    }
    set_vftable(&tips, &ArrayRoot::vftable);
}

static __forceinline void set_vehicle2(CountedObject *&slot, CountedObject *vehicle)
{
    CountedObject *old = slot;
    slot = vehicle;
    if (vehicle)
        vehicle->references++;
    if (old)
        old->give_up();
}
// An object held by a function, set to one after another
template <class T>
struct Reference {
    __forceinline Reference() : object(0) {}
    __forceinline ~Reference()
    {
        if (object)
            object->give_up();
    }
    __forceinline void operator=(T *const &object)
    {
        T *old = this->object;
        this->object = object;
        if (this->object)
            this->object->references++;
        if (old)
            old->give_up();
    }

    T *object;
};

// --- the pages' texts -------------------------------------------------------

// A string let go of, its count read again after it's written
static __forceinline void drop_text(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer) {
        buffer->references--;
        if (!*(volatile unsigned *)&buffer->references)
            deallocate(buffer);
    }
}

// A string shared with another
static __forceinline void share_text(WideText &to, const WideText &from)
{
    drop_text(to);
    to.buffer = from.buffer;
    to.buffer->references++;
}

// And with a new empty one
static __forceinline void empty_text(WideText &text)
{
    WideText empty;
    empty.init();
    share_text(text, empty);
    empty.release();
}

// An entry's name in the language table, by its id, or an empty text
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

// --- the options ------------------------------------------------------------

extern "C" void __stdcall set_right_button_switches_tab(int value)
{
    g_right_button_switches_tab = value;
}

extern "C" void __stdcall set_research_tips_shown(int value)
{
    g_research_tips_shown = value;
}

extern "C" void __stdcall set_research_numbers_shown(int value)
{
    g_research_numbers_shown = value;
}

// --- the page of what's selected --------------------------------------------

SelectionPage *SelectionPage::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void SelectionPage::set_bars(int hit_points, int most_hit_points, int shield, int most_shield)
{
    if (hit_point_bar && most_hit_points > 0)
        hit_point_bar->set_value(hit_points * 100 / most_hit_points);
    if (short_hit_point_bar && most_hit_points > 0)
        short_hit_point_bar->set_value(hit_points * 100 / most_hit_points);
    // The first bar alone, or its other one beside the second
    if (shield_bar) {
        if (most_shield > 0) {
            if (!shield_bar->visible()) {
                shield_bar->set_shown(5);
                if (hit_point_bar)
                    hit_point_bar->set_shown(0);
                if (short_hit_point_bar)
                    short_hit_point_bar->set_shown(5);
            }
            shield_bar->set_value(shield * 100 / most_shield);
        } else if (shield_bar->visible()) {
            shield_bar->set_shown(0);
            if (hit_point_bar)
                hit_point_bar->set_shown(5);
            if (short_hit_point_bar)
                short_hit_point_bar->set_shown(0);
        }
    }
}

// How the pictures are looked at when g_animbutton_useconsole is set, and how they turn
extern "C" float g_animbutton_z;
extern "C" float g_animbutton_x;
extern "C" float g_animbutton_y;
extern "C" float g_animbutton_alpha;
extern "C" float g_animbutton_beta;
extern "C" float g_animbutton_speed_alpha;
extern "C" float g_animbutton_speed_beta;
extern "C" float g_animbutton_speed_phi;

// A kind 0x1a's picture is what's in it
void SelectionPage::show_picture(CountedObject *object)
{
    Building *shown = (Building *)object;
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    const MeshPose *look = 0;
    if (g_picture_replaces_texts) {
        if (IS_A(shown, OBJECT_UNIT_LIST))
            look = object_meshes(shown, meshes, 1);
        else if (IS_A(shown, OBJECT_BUILDING)
            && shown->building_kind == BUILDING_COPULA) {
            if (shown->raised_building && shown->raised_building->entry_id != -1)
                look = entry_meshes(shown->raised_building->entry_id, meshes, 1);
            else
                look = object_meshes(shown, meshes, 1);
        } else
            look = object_meshes(shown, meshes, 1);
    }
    if (g_animbutton_useconsole)
        picture->set_meshes(meshes, shown->get_player_number(), g_animbutton_z, g_animbutton_x,
                            g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);
    else if (look)
        picture->set_meshes(meshes, shown->get_player_number(), look->numbers[2],
                            look->numbers[0], look->numbers[1], look->numbers[3],
                            look->numbers[4]);
    else
        picture->set_meshes(meshes, shown->get_player_number(), 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    if (g_animbutton_useconsole)
        picture->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
    else
        picture->set_turning(IS_A(shown, OBJECT_UNIT_LIST)
            ? g_building_turning_speed : g_vehicle_turning_speed, 0.0f, 0.0f);
    Mesh **mesh = &meshes[9];
    for (int i = 9; i; i--)
        if (*--mesh)
            (*mesh)->release_reference();
}

void SelectionPage::object_changed(MapObject *object, BYTE what)
{
    if (object && g_selected_object == object && (what == 1 || what == 2) &&
        (shown_kind == 1 || shown_kind == 3 || shown_kind == 4)) {
        show_picture(g_selected_object);
        show_object_texts(g_selected_object);
    }
}

void SelectionPage::forget_selection()
{
    shown_kind = 0;
    clear(g_selected_object, g_null_object_pages);
}

void SelectionPage::check_record_button(int set)
{
    if (g_orders_shown) {
        record_button->set_checked(set);
        if (set)
            quick_record_button->set_checked(0);
    }
}

void SelectionPage::check_quick_record_button(int set)
{
    if (g_orders_shown) {
        quick_record_button->set_checked(set);
        if (set)
            record_button->set_checked(0);
    }
}

void SelectionPage::tab_changed(int leaving, int entering)
{
    if (leaving) {
        if (!entering) {
            turn_tips(0);
            turn_picture_tip(0);
            turn_bars_tips(0);
        }
    } else if (entering) {
        turn_tips(1);
        turn_picture_tip(1);
        turn_bars_tips(1);
    }
}

void SelectionPage::turn_command_tips(int on)
{
    turn_tips(on);
}

void SelectionPage::press_command(int command)
{
    if (commands && command < commands->count) {
        MenuCommand *given = &commands->elements[command];
        if (command_type_of(given->command_type))
            g_interface->press_menu_command(given, command);
    }
}

void SelectionPage::close_command_buttons()
{
    int count = command_buttons.count;
    for (int i = 0; i < count; i++)
        command_buttons.elements[i]->close();
    command_buttons.clear();
    close_tips(command_tips);
    commands_with_tip.clear();
    command_tip_texts.empty();
    command_indices.clear();
}

void SelectionPage::turn_picture_tip_called(int on)
{
    turn_picture_tip(on);
}

void SelectionPage::turn_bar_tips_called(int on)
{
    turn_bars_tips(on);
}

void SelectionPage::scroll_commands_back()
{
    if (first_command) {
        if (is_wide) {
            first_command -= commands_at_once;
            if (first_command < 0)
                first_command = 0;
        } else
            first_command--;
        show_commands_from(first_command);
    }
    enable_arrows();
}

void SelectionPage::scroll_commands_forward()
{
    if (last_command < command_count - 1) {
        if (is_wide)
            first_command += commands_at_once;
        else
            first_command++;
        show_commands_from(first_command);
    }
    enable_arrows();
}

void SelectionPage::enable_back_called(int on)
{
    enable_back(on);
}

void SelectionPage::enable_forward_called(int on)
{
    enable_forward(on);
}

void SelectionPage::refresh_arrows()
{
    enable_arrows();
}

// --- the items' meshes ------------------------------------------------------

// An entry's values, by its id
static __forceinline ParameterValue *values_of(int id)
{
    return g_parameters.groups.elements[id >> 16].entry((WORD)id)->values;
}
// How a picture is looked at: an entry of one of two groups, by its number
#define look_of(number, page)                                                 \
    ((const MeshPose *)values_of(page ? (g_page_poses & 0xffff0000) + (number)         \
                                           : (g_dialog_poses & 0xffff0000) + (number)))

// A mesh a slot shares with an object
static __forceinline void share_mesh(Mesh *&slot, Mesh *mesh)
{
    Mesh *old = slot;
    slot = mesh;
    if (mesh)
        mesh->references++;
    if (old)
        old->release_reference();
}

// An object's meshes: its own, and for each of its four places the mesh of
// what's in it and of what that holds
extern "C" const MeshPose *__stdcall object_meshes(MapObject *object,
                                                        Mesh **meshes, int page)
{
    const MeshPose *look = look_of(object->entry_values[3], page);
    share_mesh(meshes[0], object->mesh);
    if (IS_A(object, OBJECT_ACTIVE)) {
        for (int i = 0; i < 4; i++) {
            MapObject *part = (MapObject *)object->child(i);
            if (part) {
                if ((part->class_bits() & 0x1002) == 0x1002) {
                    WeaponChange *mount = (WeaponChange *)part;
                    int first = mount->first_entry();
                    int second = mount->second_entry();
                    if (first != -1)
                        set_mesh(meshes[1 + i], load_mesh(values_of(first)[1].text));
                    else
                        clear_mesh(meshes[1 + i]);
                    if (second != -1)
                        set_mesh(meshes[5 + i], load_mesh(values_of(second)[1].text));
                    else
                        clear_mesh(meshes[5 + i]);
                } else {
                    share_mesh(meshes[1 + i], part->mesh);
                    if (part->child(0))
                        share_mesh(meshes[5 + i],
                                   ((MapObject *)part->child(0))->mesh);
                    else
                        clear_mesh(meshes[5 + i]);
                }
            } else {
                clear_mesh(meshes[1 + i]);
                clear_mesh(meshes[5 + i]);
            }
        }
    } else
        for (int i = 1; i < 9; i++)
            clear_mesh(meshes[i]);
    return look;
}

// A production record's meshes: what it makes, and the equipment
extern "C" const MeshPose *__stdcall load_record_meshes(const ProductionRecord *record,
                                                        Mesh **meshes, int page)
{
    if (record->product != -1) {
        ParameterValue *values = values_of(record->product);
        const MeshPose *look = look_of(values[3].word, page);
        Mesh *mesh = load_mesh(values[1].text);
        if (!mesh)
            return look;
        set_mesh(meshes[0], mesh);
        for (int i = 0; i < 4; i++) {
            if (record->places[i].equipment != -1) {
                mesh = load_mesh(values_of(record->places[i].equipment)[1].text);
                if (!mesh)
                    return look;
                set_mesh(meshes[1 + i], mesh);
            } else
                clear_mesh(meshes[1 + i]);
            if (record->places[i].entry_in_equipment != -1) {
                mesh = load_mesh(values_of(record->places[i].entry_in_equipment)[1].text);
                if (!mesh)
                    return look;
                set_mesh(meshes[5 + i], mesh);
            } else
                clear_mesh(meshes[5 + i]);
        }
        return look;
    }
    for (int i = 0; i < 9; i++)         // the first's only, nine times: the game's bug
#ifdef PORT
        clear_mesh(meshes[i]);
#else
        clear_mesh(*meshes);
#endif
    return 0;
}

// What the player builds now in an entry's place, or the entry itself
static __forceinline int newest(int id)
{
    int now = g_interface->get_part()->player->research->best_part(id);
    return now != -1 ? now : id;
}

// An entry's: a building's four more by its values 35, 37, 39 and 41
extern "C" const MeshPose *__stdcall entry_meshes(int id, Mesh **meshes, int page)
{
    Mesh *part;
    ParameterValue *values = values_of(id);
    const MeshPose *look = look_of(values[3].word, page);
    Mesh *mesh = load_mesh(values[1].text);
    if (!mesh)
        return look;
    set_mesh(meshes[0], mesh);
    if ((values[0].word & OBJECT_BUILDING) == OBJECT_BUILDING) {
        if (values[35].word != -1) {
            part = load_mesh(values_of(newest(values[35].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[1], part);
        } else
            clear_mesh(meshes[1]);
        if (values[37].word != -1) {
            part = load_mesh(values_of(newest(values[37].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[2], part);
        } else
            clear_mesh(meshes[2]);
        if (values[39].word != -1) {
            part = load_mesh(values_of(newest(values[39].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[3], part);
        } else
            clear_mesh(meshes[3]);
        if (values[41].word != -1) {
            part = load_mesh(values_of(newest(values[41].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[4], part);
        } else
            clear_mesh(meshes[4]);
        for (int i = 5; i < 9; i++)
            clear_mesh(meshes[i]);
    } else {
        for (int i = 1; i < 9; i++)
            clear_mesh(meshes[i]);
    }
    return look;
}

// An entry's whose mesh is its value 3, or none
extern "C" const MeshPose *__stdcall icon_meshes(int id, Mesh **meshes, int page)
{
    ParameterValue *values = values_of(id);
    const MeshPose *look = look_of(values[4].word, page);
    if (values[3].text) {
        Mesh *mesh = load_mesh(values[3].text);
        if (!mesh)
            return look;
        set_mesh(meshes[0], mesh);
    } else
        clear_mesh(meshes[0]);
    for (int i = 1; i < 9; i++)
        clear_mesh(meshes[i]);
    return look;
}

// A picture's by its number
extern "C" const MeshPose *__stdcall picture_meshes(int number, Mesh **meshes,
                                                        int page)
{
    ParameterValue *values = g_parameters.special_mesh_values(number);
    const MeshPose *look = look_of(values[1].word, page);
    Mesh *mesh = load_mesh(values[0].text);
    if (!mesh)
        return look;
    set_mesh(meshes[0], mesh);
    for (int i = 1; i < 9; i++)
        clear_mesh(meshes[i]);
    return look;
}

static __forceinline int length_of(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// An object's
extern "C" const MeshPose *__stdcall object_meshes(MapObject *object,
                                                        Mesh **meshes, int page);

// How fast the pages' meshes turn

// The keyboard, by key (DirectInput's codes): bit 7 while it's down
extern "C" BYTE g_left_control_key;     // control,
extern "C" BYTE g_right_control_key;    // the right one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int g_mouse_position_y;
extern "C" BYTE g_left_alt_key;         // and alt
extern "C" BYTE g_right_alt_key;

static __forceinline int control_down()
{
    return g_left_control_key & 0x80 || g_right_control_key & 0x80;
}

static __forceinline int alt_down()
{
    return g_left_alt_key & 0x80 || g_right_alt_key & 0x80;
}

// A page's own arrays of words, as they are made and destroyed
static __forceinline void construct_words(PageArray<int, NumberArray> &words)
{
    words.elements = 0;
    words.count = words.room = words.grow_by = 0;
    set_vftable(&words, &NumberArray::vftable);
}
static __forceinline void destroy_words(PageArray<int, NumberArray> &words)
{
    set_vftable(&words, &NumberArrayBase::vftable);
    if (words.elements) {
        words.destruct(words.elements, words.count);
        deallocate(words.elements);
        words.elements = 0;
    }
    set_vftable(&words, &ArrayRoot::vftable);
}
// Objects let go of, the array's room kept
static __forceinline void destruct_objects(CountedObject **objects, int count)
{
    for (; count; count--, objects++)
        if (*objects)
            (*objects)->give_up();
}
static __forceinline void empty_objects_called(ObjectArray &objects)
{
    if (objects.count > 0) {
        ArrayElement *gone = (ArrayElement *)objects.elements;
        for (int count = objects.count; count; count--, gone++)
            gone->deleting_destructor(0);
        objects.count = 0;
    }
}
static __forceinline void empty_objects(ObjectArray &objects)
{
    if (objects.count > 0) {
        destruct_objects(objects.elements, objects.count);
        objects.count = 0;
    }
}

// How many of a building the player has ordered in the level: the vehicles'
// orders (OrderedVehicleArray) hold them too
static __forceinline int ordered(int id)
{
    int count = 0;
    PlayerPart *part = g_interface->get_part();
    OrderedVehicleArray *orders = &part->player->ordered_vehicles;
    for (int i = 0; i < orders->count; i++)
        if (orders->elements[i].command && orders->elements[i].command->entry == id
            && orders->elements[i].paying_part == part)
            count++;
    return count;
}

// --- the pages of items -----------------------------------------------------

ItemPage *ItemPage::construct()
{
    construct_called();
    items_place.left = 0;
    items_place.top = 0;
    items_place.right = 0;
    items_place.bottom = 0;
    names.construct();
    own_tip_texts.construct();
    second_texts.construct();
    third_texts.construct();
    pressed_marks.construct();
    first_bar_values.construct();
    second_bar_values.construct();
    item_meshes.construct();
    item_poses.construct();
    meshes_loaded.construct();
    item_buttons.construct();
    item_names.construct();
    second_text_controls.construct();
    third_text_controls.construct();
    item_tips.construct();
    first_bars.construct();
    second_bars.construct();
    set_vftable(this, &vftable);
    progress_item = -1;
    progress_bar = 0;
    progress_place = -1;
    is_in_game_panel = 0;
    is_in_production_panel = 0;
    had_hidden_arrows = g_hide_unusable_arrows;
    had_tips = g_items_have_tips;
    is_dragging = 0;
    right_button_down = 0;
    return this;
}

void ItemPage::destruct()
{
    set_vftable(this, &vftable);
    Tips *tips = &item_tips;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (item_tips.elements[i] && item_tips.elements[i]->is_window_open())
            item_tips.elements[i]->close_tip();
        set_window_called(item_tips.elements[i], NO_TIP);
    }
    empty_tips_called(item_tips);
    second_bars.destroy();
    first_bars.destroy();
    destroy_tips(item_tips);
    third_text_controls.destroy();
    second_text_controls.destroy();
    item_names.destroy();
    item_buttons.destroy();
    meshes_loaded.destroy();
    item_poses.destruct_poses();
    item_meshes.destruct_meshes();
    second_bar_values.destruct_words();
    first_bar_values.destruct_words();
    pressed_marks.destruct_words();
    third_texts.destruct_strings();
    second_texts.destruct_strings();
    own_tip_texts.destruct_strings();
    names.destruct_strings();
    Dialog::destruct();
}

ItemPage *ItemPage::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ItemPage::own_mouse_moved(int x, int y, unsigned keys)
{
    if (keys & MK_RBUTTON) {
        if (!right_button_down) {
            right_button_down = 1;
            press_x = x;
            press_y = y;
        } else if (!is_dragging) {
            int down = size_of(press_y - y);
            int across = size_of(press_x - x);
            if (length_of(across, down) >= (int)(g_screen_scale * 5.0f))
                is_dragging = 1;
        }
        if (is_dragging) {
            int moved;
            if (is_across) {
                moved = x - press_x;
                if (size_of(moved) < item_height / 2)
                    moved = 0;
            } else {
                moved = y - press_y;
                if (size_of(moved) < item_width / 2)
                    moved = 0;
            }
            if (moved) {
                press_x = x;
                press_y = y;
                if (moved < 0)
                    scroll_forward(0);
                else
                    back(0);
            }
        }
        return -1;
    }
    right_button_down = 0;
    is_dragging = 0;
    return -1;
}

void ItemPage::keep_tips_shown(int leaving, int entering)
{
    if (g_items_have_tips) {
        if (leaving) {
            if (!entering)
                turn_tips(0);
        } else if (entering)
            turn_tips(1);
    }
}

void ItemPage::refresh_tips()
{
    if (g_items_have_tips) {
        if (is_in_game_panel) {
            if (g_panels_shown & 0x10)
                make_tips();
            else {
                int count = item_tips.count;
                for (int i = 0; i < count; i++) {
                    if (item_tips.elements[i] && item_tips.elements[i]->is_window_open())
                        item_tips.elements[i]->close_tip();
                    set_window(item_tips.elements[i], NO_TIP);
                }
                empty_tips(item_tips);
            }
        } else if (is_in_production_panel) {
            if (g_panels_shown & 0x20)
                make_tips();
            else {
                int count = item_tips.count;
                for (int i = 0; i < count; i++) {
                    if (item_tips.elements[i] && item_tips.elements[i]->is_window_open())
                        item_tips.elements[i]->close_tip();
                    set_window(item_tips.elements[i], NO_TIP);
                }
                empty_tips(item_tips);
            }
        }
    }
}

void ItemPage::show_next_tab()
{
    int next;
    int index = tabs()->page_index;
    if (index < tabs()->labels.count - 1)
        next = tabs()->page_index + 1;
    else if (tabs()->labels.count > 0)
        next = 0;
    else
        next = -1;
    if (next == -1)
        return;
    if (tabs()->page_index != -1 && tabs()->page_index != next) {
        if (tabs()->current()->class_bits() == 1)
            ((SelectionPage *)tabs()->current())->turn_all_tips(0);
        else
            ((ItemPage *)tabs()->current())->keep_tips_shown(1, 0);
        if (tabs()->page(next)) {
            if (tabs()->page(next)->class_bits() == 1) {
                SelectionPage *page = (SelectionPage *)tabs()->page(next);
                page->turn_command_tips(1);
                page->turn_picture_tip_called(1);
                page->turn_bar_tips_called(1);
            } else
                ((ItemPage *)tabs()->page(next))->keep_tips_shown(0, 1);
        }
    }
    ((TabControl *)parent())->show_page(next);
}

void ItemPage::enable_back_called(int on)
{
    enable_back(on);
}

void ItemPage::enable_forward_called(int on)
{
    enable_forward(on);
}

void ItemPage::refresh_arrows()
{
    enable_arrows();
}

void ItemPage::refresh_arrow_hiding()
{
    back_button->enable(1);
    forward_button->enable(1);
    if (!g_hide_unusable_arrows) {
        back_button->set_shown(5);
        forward_button->set_shown(5);
    }
    enable_arrows();
}

void ItemPage::scroll_back(int page)
{
    back(page);
}

void ItemPage::scroll_forward(int page)
{
    if (item_count - first_item > items_shown) {
        if (page) {
            if (item_count - first_item - items_shown <= items_shown) {
                first_item = item_count - items_shown;
                if (first_item < 0)
                    first_item = 0;
            } else
                first_item += items_shown;
        } else
            first_item++;
        show_from_first();
    }
    enable_arrows();
}

void ItemPage::scroll_to_item(int first)
{
    if (item_count - first <= items_shown) {
        first_item = item_count - items_shown;
        if (first_item < 0)
            first_item = 0;
    } else
        first_item = first;
    if (item_count > items_shown)
        show_from_first();
    enable_arrows();
}

void ItemPage::begin_filling()
{
    pressed_marks.clear();
    names.empty();
    if (has_own_tips())
        own_tip_texts.empty();
    if (has_second_text())
        second_texts.empty();
    if (has_third_text())
        third_texts.empty();
    if (has_first_bar_now() || has_first_bar())
        first_bar_values.clear();
    if (has_second_bar_now() || has_second_bar())
        second_bar_values.clear();
    if (item_meshes.count > 0) {
        destruct_meshes(item_meshes.elements, item_meshes.count);
        item_meshes.count = 0;
    }
    item_poses.clear();
    meshes_loaded.clear();
    item_names.close_all();
    if (has_second_text())
        second_text_controls.close_all();
    if (has_third_text())
        third_text_controls.close_all();
    if (has_first_bar_now() || has_first_bar())
        first_bars.close_all();
    if (has_second_bar_now() || has_second_bar())
        second_bars.close_all();
    ::close_tips(item_tips);
    if (progress_bar) {
        progress_bar->close();
        progress_bar = 0;
        progress_place = -1;
    }
    int count = item_buttons.count;
    for (int i = 0; i < count; i++)
        item_buttons.elements[i]->close();
    item_buttons.clear();
    item_count = 0;
    first_item = 0;
}

// --- what can be built ------------------------------------------------------

STATIC_TEXT(g_tab_build_long_text, destruct_tab_build_long_text)
STATIC_TEXT(g_tab_build_short_text, destruct_tab_build_short_text)
STATIC_TEXT(g_build_cost_text, destruct_build_cost_text)
STATIC_TEXT(g_build_asked_text, destruct_build_asked_text)
STATIC_TEXT(g_build_name_text, destruct_build_name_text)
STATIC_TEXT(g_build_count_text, destruct_build_count_text)
extern "C" BYTE g_refill_statics_2;
extern "C" BYTE g_make_build_page_statics;
extern "C" BYTE g_refresh_counts_statics;

void ItemPage::close_tips()
{
    Tips *tips = &item_tips;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (item_tips.elements[i] && item_tips.elements[i]->is_window_open())
            item_tips.elements[i]->close_tip();
        set_window(item_tips.elements[i], NO_TIP);
    }
    empty_tips(item_tips);
}

void ItemPage::set_first_bar(int index, int value)
{
    if (index < first_bar_values.count) {
        first_bar_values.elements[index] = value;
        if (index >= first_item && index < items_shown + first_item &&
            index - first_item < first_bars.count) {
            if (value < 0)
                first_bars.elements[index - first_item]->set_shown(0);
            else {
                if (!first_bars.elements[index - first_item]->visible())
                    first_bars.elements[index - first_item]->set_shown(5);
                first_bars.elements[index - first_item]->set_value(value);
            }
        }
    }
}

void ItemPage::set_second_bar(int index, int value)
{
    if (index < second_bar_values.count) {
        second_bar_values.elements[index] = value;
        if (index >= first_item && index < items_shown + first_item &&
            index - first_item < second_bars.count) {
            if (value < 0)
                second_bars.elements[index - first_item]->set_shown(0);
            else {
                if (!second_bars.elements[index - first_item]->visible())
                    second_bars.elements[index - first_item]->set_shown(5);
                second_bars.elements[index - first_item]->set_value(value);
            }
        }
    }
}

BuildPage *BuildPage::construct()
{
    ItemPage::construct();
    construct_words(building_ids);
    construct_words(ordered_counts);
    set_vftable(this, &vftable);
    return this;
}

BuildPage *BuildPage::own_deleting_destructor(unsigned flags)
{
    *(const Vftable *volatile *)this = &vftable;
    destroy_words(ordered_counts);
    destroy_words(building_ids);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int BuildPage::make_build_page(TabControl *tabs, int index)
{
    START_STATIC(g_tab_build_long_text, g_make_build_page_statics, 1, destruct_tab_build_long_text)
    START_STATIC(g_tab_build_short_text, g_make_build_page_statics, 2, destruct_tab_build_short_text)
    if (!g_tab_build_long_text.buffer->length) {
        look_up_text(&g_tab_build_long_text, "translateTabBuildLong");
        look_up_text(&g_tab_build_short_text, "translateTabBuildShort");
    }
    int made = make_item_page(tabs, index, &g_tab_build_long_text, &g_tab_build_short_text);
    refill();
    return made;
}

void BuildPage::refresh()
{
    if (had_hidden_arrows != g_hide_unusable_arrows) {
        had_hidden_arrows = g_hide_unusable_arrows;
        redraw_arrows();
    }
    if (had_tips != g_items_have_tips) {
        had_tips = g_items_have_tips;
        make_item_controls();
    }
    refresh_counts();
}

void __stdcall BuildPage::own_get_tip_line(WideText *text, WideText *line)
{
    line->release();
    line->buffer = text->buffer;
    line->buffer->references++;
}

int BuildPage::own_item_pressed(int index, int twice)
{
    g_interface->choose_building(building_ids.elements[index]);
    return 1;
}

int BuildPage::own_item_right_pressed(int index)
{
    if (ordered_counts.elements[index] > 0) {
        g_interface->take_back_order(building_ids.elements[index]);
        return 1;
    }
    return 0;
}

float BuildPage::own_turning_speed(int)
{
    return g_buildable_turning_speed;
}

const MeshPose *BuildPage::own_get_item_meshes(int index, Mesh **meshes)
{
    if (index < building_ids.count)
        return entry_meshes(building_ids.elements[index], meshes, 1);
    return 0;
}

// Each with its cost (value 4; for the kind 0x19, with the other's of the
// group's first two entries) and how many are being built
void BuildPage::refill()
{
    building_ids.clear();
    building_ids.copy(g_interface->get_part()->researched_items());
    ordered_counts.clear();
    START_STATIC(g_build_cost_text, g_refill_statics_2, 1, destruct_build_cost_text)
    START_STATIC(g_build_asked_text, g_refill_statics_2, 2, destruct_build_asked_text)
    START_STATIC(g_build_name_text, g_refill_statics_2, 4, destruct_build_name_text)
    first_after_filling = first_item;
    begin_filling();
    int count = building_ids.count;
    for (int i = 0; i < count; i++) {
        int id = building_ids.elements[i];
        ParameterValue *values = values_of(id);
        int cost = values[4].word;
        if (values[31].word == 0x19)
            cost += values_of((id & 0xffff0000) + ((id & 0xffff) == 0))[4].word;
        format_wide(&g_build_cost_text, L"%d", cost);
        int asked = ordered(building_ids.elements[i]);
        ordered_counts.add(asked);
        if (asked > 0)
            format_wide(&g_build_asked_text, L"%d", asked);
        else
            empty_text(g_build_asked_text);
        name_of(building_ids.elements[i], g_build_name_text);
        add_item(&g_build_name_text, &g_build_cost_text, &g_build_asked_text, TEMPORARY(Text()), -1, -1);
    }
    finish_filling();
}

void BuildPage::refresh_counts()
{
    START_STATIC(g_build_count_text, g_refresh_counts_statics, 1, destruct_build_count_text)
    int count = building_ids.count;
    for (int i = 0; i < count; i++) {
        int asked = ordered(building_ids.elements[i]);
        if (asked != ordered_counts.elements[i]) {
            ordered_counts.elements[i] = asked;
            if (asked > 0)
                format_wide(&g_build_count_text, L"%d", asked);
            else
                empty_text(g_build_count_text);
            set_third_text(i, &g_build_count_text);
        }
    }
}

// --- the buildings ----------------------------------------------------------

// The buildings, held, by item
extern "C" ObjectArray g_page_buildings;
STATIC_TEXT(g_tab_buildings_long_text, destruct_tab_buildings_long_text)
STATIC_TEXT(g_tab_buildings_short_text, destruct_tab_buildings_short_text)
extern "C" BYTE g_make_buildings_page_statics;
STATIC_TEXT(g_interface_our_base_prefix_in_pages_text, destruct_interface_our_base_prefix_in_pages_text)
STATIC_TEXT(g_buildings_page_number_text, destruct_buildings_page_number_text)
STATIC_TEXT(g_buildings_page_name_text, destruct_buildings_page_name_text)
extern "C" BYTE g_refill_statics_3;
extern "C" int g_shows_building_numbers;  // the buildings are numbered
// The player's buildings, by their entries' ids, into an array
extern "C" void __stdcall find_unit_makers(ObjectArray *buildings);

static __forceinline Building *building_of(int index)
{
    return (Building *)g_page_buildings.elements[index];
}

BuildingsPage *BuildingsPage::construct()
{
    ItemPage::construct();
    construct_words(shown_hit_points);
    construct_words(shown_shields);
    set_vftable(this, &vftable);
    empty_objects(g_page_buildings);
    had_hit_point_bars = g_hit_point_bars_shown;
    had_shield_bars = g_shield_bars_shown;
    return this;
}

BuildingsPage *BuildingsPage::own_deleting_destructor(unsigned flags)
{
    *(const Vftable *volatile *)this = &vftable;
    destroy_words(shown_shields);
    destroy_words(shown_hit_points);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int BuildingsPage::make_buildings_page(TabControl *tabs, int index)
{
    START_STATIC(g_tab_buildings_long_text, g_make_buildings_page_statics, 1,
                 destruct_tab_buildings_long_text)
    START_STATIC(g_tab_buildings_short_text, g_make_buildings_page_statics, 2,
                 destruct_tab_buildings_short_text)
    if (!g_tab_buildings_long_text.buffer->length) {
        look_up_text(&g_tab_buildings_long_text, "translateTabBuildingsLong");
        look_up_text(&g_tab_buildings_short_text, "translateTabBuildingsShort");
    }
    int made = make_item_page(tabs, index, &g_tab_buildings_long_text, &g_tab_buildings_short_text);
    refill();
    return made;
}

int BuildingsPage::own_page_message(unsigned message, unsigned id, unsigned position)
{
    switch (message) {
    case TOLD_CLOSED:
        empty_objects(g_page_buildings);
        shown_hit_points.clear();
        shown_shields.clear();
        break;
    }
    return ItemPage::page_message(message, id, position);
}

void BuildingsPage::refresh()
{
    if (had_hit_point_bars != g_hit_point_bars_shown || had_shield_bars != g_shield_bars_shown) {
        had_hit_point_bars = g_hit_point_bars_shown;
        had_shield_bars = g_shield_bars_shown;
        refill();
    }
    if (had_hidden_arrows != g_hide_unusable_arrows) {
        had_hidden_arrows = g_hide_unusable_arrows;
        refresh_arrow_hiding();
    }
    if (had_tips != g_items_have_tips) {
        had_tips = g_items_have_tips;
        make_item_controls();
    }
    if (g_hit_point_bars_shown || g_shield_bars_shown) {
        for (int i = 0, count = g_page_buildings.count; i < count; i++) {
            if (g_hit_point_bars_shown) {
                int points = building_of(i)->GetHP();
                if (points != shown_hit_points.elements[i]) {
                    shown_hit_points.elements[i] = points;
                    set_first_bar(i, points * 100 / building_of(i)->max_hp());
                }
            }
            if (g_shield_bars_shown) {
                int shield = building_of(i)->GetShield();
                if (shield != shown_shields.elements[i]) {
                    shown_shields.elements[i] = shield;
                    set_second_bar(i, building_of(i)->get_max_shield() > 0
                                        ? shield * 100 / building_of(i)->get_max_shield()
                                        : -1);
                }
            }
        }
    }
}

void BuildingsPage::press_selected()
{
    for (int i = 0, count = g_page_buildings.count; i < count; i++)
        press(i, building_of(i)->is_selected());
}

void BuildingsPage::empty_page()
{
    g_page_buildings.set_size(0, -1, 1);
    shown_hit_points.set_size_called(0, -1, 1);
    shown_shields.set_size_called(0, -1, 1);
    forget_meshes();
}

int BuildingsPage::own_class_bits()
{
    return 3;
}

int BuildingsPage::own_item_pressed(int index, int twice)
{
    if (twice) {
        if (index < g_page_buildings.count)
            g_interface->show_first_tab();
    } else if (index < g_page_buildings.count)
        g_interface->press_page_object(g_page_buildings.elements[index], 0, 0, 0, 0);
    return 1;
}

int BuildingsPage::own_item_right_pressed(int index)
{
    if (index < g_page_buildings.count)
        g_interface->look_at_object(g_page_buildings.elements[index], 0);
    return 1;
}

void BuildingsPage::refill()
{
    START_STATIC(g_interface_our_base_prefix_in_pages_text, g_refill_statics_3, 1,
                 destruct_interface_our_base_prefix_in_pages_text)
    START_STATIC(g_buildings_page_number_text, g_refill_statics_3, 2, destruct_buildings_page_number_text)
    START_STATIC(g_buildings_page_name_text, g_refill_statics_3, 4, destruct_buildings_page_name_text)
    empty_objects_called(g_page_buildings);
    shown_hit_points.clear();
    shown_shields.clear();
    find_unit_makers(&g_page_buildings);
    int count = g_page_buildings.count;
    shown_hit_points.set_size(count);
    shown_shields.set_size(count);
    int i;
    for (i = 0; i < count; i++) {
        shown_hit_points.at(i) = building_of(i)->GetHP();
        shown_shields.at(i) = building_of(i)->GetShield();
    }
    if (!g_interface_our_base_prefix_in_pages_text.buffer->length)
        look_up_text(&g_interface_our_base_prefix_in_pages_text, "translateInterfaceOurBasePrefix");
    first_after_filling = first_item;
    begin_filling();
    for (i = 0; i < count; i++) {
        if (building_of(i)->number != -1 && g_shows_building_numbers) {
            if (g_interface->get_part()->is_base == 1)
                format_wide(&g_buildings_page_number_text, L"%s%d",
                            g_interface_our_base_prefix_in_pages_text.buffer->text,
                             building_of(i)->number);
            else
                format_wide(&g_buildings_page_number_text, L"%d", building_of(i)->number);
        } else
            empty_text(g_buildings_page_number_text);
        name_of(building_of(i)->entry_id, g_buildings_page_name_text);
        int item = add_item(&g_buildings_page_name_text, TEMPORARY(Text()), &g_buildings_page_number_text,
                            TEMPORARY(Text()),
                            shown_hit_points.at(i) * 100 / building_of(i)->max_hp(),
                            building_of(i)->get_max_shield() > 0
                                    ? shown_shields.at(i) * 100 / building_of(i)->get_max_shield()
                                    : -1);
        if (building_of(i)->is_selected())
            press_item(item);
    }
    finish_filling();
}

float BuildingsPage::own_turning_speed(int)
{
    return g_building_list_turning_speed;
}

const MeshPose *BuildingsPage::own_get_item_meshes(int index, Mesh **meshes)
{
    if (index < g_page_buildings.count)
        return object_meshes(building_of(index), meshes, 1);
    return 0;
}

int BuildingsPage::own_item_colour(int index)
{
    if (index < g_page_buildings.count)
        return building_of(index)->get_player_number();
    return g_interface->get_part()->player->colour;
}

int BuildingsPage::own_has_first_bar_now()
{
    return g_hit_point_bars_shown;
}

// --- the units with lists ---------------------------------------------------

STATIC_TEXT(g_tab_platoons_long_text, destruct_tab_platoons_long_text)
STATIC_TEXT(g_tab_platoons_short_text, destruct_tab_platoons_short_text)
extern "C" BYTE g_make_platoons_page_statics;
STATIC_TEXT(g_platoons_page_name_text, destruct_platoons_page_name_text)
extern "C" BYTE g_refill_statics_4;

PlatoonsPage *PlatoonsPage::construct()
{
    ItemPage::construct();
    set_vftable(this, &vftable);
    return this;
}

PlatoonsPage *PlatoonsPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int PlatoonsPage::make_platoons_page(TabControl *tabs, int index)
{
    START_STATIC(g_tab_platoons_long_text, g_make_platoons_page_statics, 1, destruct_tab_platoons_long_text)
    START_STATIC(g_tab_platoons_short_text, g_make_platoons_page_statics, 2, destruct_tab_platoons_short_text)
    if (!g_tab_platoons_long_text.buffer->length) {
        look_up_text(&g_tab_platoons_long_text, "translateTabPlatoonsLong");
        look_up_text(&g_tab_platoons_short_text, "translateTabPlatoonsShort");
    }
    int made = make_item_page(tabs, index, &g_tab_platoons_long_text, &g_tab_platoons_short_text);
    refill();
    return made;
}

void PlatoonsPage::refresh()
{
    if (had_hidden_arrows != g_hide_unusable_arrows) {
        had_hidden_arrows = g_hide_unusable_arrows;
        redraw_arrows();
    }
    if (had_tips != g_items_have_tips) {
        had_tips = g_items_have_tips;
        make_item_controls();
    }
}

void PlatoonsPage::forget_platoons()
{
    forget_meshes();
}

void PlatoonsPage::press_selected()
{
    UnitListArray **units = g_interface->get_part()->groups_slot();
    int item = 0;
    int i = -1;
    while (List<Inline>::next_live(*units, i)) {
        press(item, ((*units)->elements[i])->is_selected());
        item++;
    }
}

int PlatoonsPage::own_class_bits()
{
    return 4;
}

int PlatoonsPage::own_item_pressed(int index, int twice)
{
    if (twice)
        g_interface->show_first_tab();
    else
        g_interface->press_unit_list(index, 0, control_down());
    return 1;
}

int PlatoonsPage::own_item_right_pressed(int index)
{
    g_interface->look_at_unit_list(index);
    return 1;
}

void PlatoonsPage::refill()
{
    UnitListArray **units = g_interface->get_part()->groups_slot();
    int i = -1;
    Reference<UnitList> unit;
    START_STATIC(g_platoons_page_name_text, g_refill_statics_4, 1, destruct_platoons_page_name_text)
    first_after_filling = first_item;
    begin_filling();
    while (List<ByDestructor>::next_live(*units, i)) {
        UnitList *held = (*units)->elements[i];
        unit = held;
        name_of_object(held, &g_platoons_page_name_text);
        int item = add_item(&g_platoons_page_name_text, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()), -1, -1);
        if (held->is_selected())
            press_item(item);
    }
    finish_filling();
}

float PlatoonsPage::own_turning_speed(int)
{
    return g_platoon_turning_speed;
}

const MeshPose *PlatoonsPage::own_get_item_meshes(int index, Mesh **meshes)
{
    UnitListArray **units = g_interface->get_part()->groups_slot();
    int i = -1;
    int item = 0;
    while (List<Inline>::next_live(*units, i)) {
        if (item == index) {
            UnitList *unit = (*units)->elements[i];
            if (unit)
                unit->references++;
            const MeshPose *look = object_meshes(unit, meshes, 1);
            release(unit);
            return look;
        }
        item++;
    }
    return 0;
}

int PlatoonsPage::own_item_colour(int index)
{
    return g_interface->get_part()->player->colour;
}

// --- the vehicles -----------------------------------------------------------

// Whether a point is in a rectangle
static __forceinline int is_in(const RECT &rect, int x, int y)
{
    POINT point = {x, y};
    return PtInRect(&rect, point);
}

static __forceinline int width_of(const RECT &rect)
{
    return rect.right - rect.left;
}
static __forceinline int height_of(const RECT &rect)
{
    return rect.bottom - rect.top;
}

// The vehicles, held, by their sort; the sorts' names, and their keys in the
// language table
extern "C" VehicleArray g_vehicles_by_sort[14];
extern "C" WideText g_vehicle_sort_names[14];
extern "C" const char *g_vehicle_sort_name_keys[14];
STATIC_TEXT(g_tab_selection_long_text, destruct_tab_selection_long_text)
STATIC_TEXT(g_tab_selection_short_text, destruct_tab_selection_short_text)
STATIC_TEXT(g_vehicles_page_name_text, destruct_vehicles_page_name_text)
extern "C" BYTE g_refill_statics_5;
STATIC_TEXT(g_shown_vehicle_name_text, destruct_shown_vehicle_name_text)
extern "C" BYTE g_refill_sorts_statics;
// The sorts each race can have, a bit each
extern "C" const unsigned g_possible_vehicle_sorts[4];
extern "C" BYTE g_make_vehicles_page_statics;

// A page's arrays of words, twelve of them, as the compiler constructs and
// destroys an array of them
static __forceinline void construct_twelve(PageArray<int, NumberArray> *words)
{
    for (int i = 14; i; i--, words++) {
        set_vftable(words, &NumberArrayBase::vftable);
        words->elements = 0;
        words->count = words->room = words->grow_by = 0;
        set_vftable(words, &NumberArray::vftable);
    }
}
static __forceinline void destroy_twelve(PageArray<int, NumberArray> *words)
{
    words += 14;
    for (int i = 14; i; i--)
        destroy_words(*--words);
}
static __forceinline void empty_vehicles(VehicleArray &vehicles)
{
    if (vehicles.count > 0) {
        destruct_objects(vehicles.elements, vehicles.count);
        vehicles.count = 0;
    }
}

static __forceinline void set_vehicle(CountedObject *&slot, CountedObject *vehicle)
{
    CountedObject *old = slot;
    slot = vehicle;
    if (vehicle)
        vehicle->references++;
    if (old)
        old->give_up();
}
// MFC's SetAtGrow and Add, inline
static __forceinline void grow_vehicle(VehicleArray &vehicles, int index, CountedObject *vehicle)
{
    if (index >= vehicles.count)
        vehicles.set_size(index + 1, -1, 1);
    set_vehicle(vehicles.elements[index], vehicle);
}
static __forceinline void add_vehicle(VehicleArray &vehicles, CountedObject *vehicle)
{
    grow_vehicle(vehicles, vehicles.count, vehicle);
}
// MFC's RemoveAt with a count of one, inline
static __forceinline void remove_vehicle(VehicleArray &vehicles, int index)
{
    int move = vehicles.count - (index + 1);
    destruct_objects(&vehicles.elements[index], 1);
    if (move)
        memcpy(&vehicles.elements[index], &vehicles.elements[index + 1],
               move * sizeof *vehicles.elements);
    vehicles.count--;
}

// A vehicle of a sort, by item
static __forceinline CActive *vehicle_at(int sort, int index)
{
    return (CActive *)g_vehicles_by_sort[sort].elements[index];
}

// Whether a vehicle is the player's own: the interface is looked up before the
// vehicle is asked for its part
static __forceinline int is_own(CActive *vehicle)
{
    GameInterface *shown = g_interface;
    return vehicle->player_part() == shown->get_part();
}
// Whether it's selected too
static __forceinline int own_selected(CActive *vehicle)
{
    return vehicle->is_selected() && is_own(vehicle);
}

VehiclesPage *VehiclesPage::construct()
{
    ItemPage::construct();
    vehicles_room.left = 0;
    vehicles_room.top = 0;
    vehicles_room.right = 0;
    vehicles_room.bottom = 0;
    construct_words(listed_sorts);
    construct_twelve(shown_hit_points);
    construct_twelve(shown_shields);
    set_vftable(this, &vftable);
    needs_filling = 0;
    possible_sorts = 0;
    present_sorts = 0;
    if (g_interface)
        chosen_sort = g_interface->vehicles_sort;
    else
        chosen_sort = -1;
    for (int i = 0; i < 14; i++)
        empty_vehicles(g_vehicles_by_sort[i]);
    had_hit_point_bars = g_hit_point_bars_shown;
    had_shield_bars = g_shield_bars_shown;
    return this;
}

VehiclesPage *VehiclesPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_twelve(shown_shields);
    destroy_twelve(shown_hit_points);
    destroy_words(listed_sorts);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int VehiclesPage::make_vehicles_page(TabControl *tabs, int index)
{
    START_STATIC(g_tab_selection_long_text, g_make_vehicles_page_statics, 1, destruct_tab_selection_long_text)
    START_STATIC(g_tab_selection_short_text, g_make_vehicles_page_statics, 2,
                 destruct_tab_selection_short_text)
    if (!g_tab_selection_long_text.buffer->length) {
        look_up_text(&g_tab_selection_long_text, "translateTabSelectionLong");
        look_up_text(&g_tab_selection_short_text, "translateTabSelectionShort");
    }
    int made = make_item_page(tabs, index, &g_tab_selection_long_text, &g_tab_selection_short_text);
    make_sort_list();
    first_after_filling = first_item;
    finish_filling();
    return made;
}

int VehiclesPage::own_page_message(unsigned message, unsigned id, unsigned position)
{
    switch (message) {
    case TOLD_LINE_CHOSEN: {
        int line = sort_list->selection();
        int old = chosen_sort;
        if (line != -1 && line < listed_sorts.count) {
            chosen_sort = listed_sorts.elements[line];
            if (g_interface)
                g_interface->vehicles_sort = chosen_sort;
        } else {
            chosen_sort = -1;
            if (g_interface)
                g_interface->vehicles_sort = -1;
        }
        if (chosen_sort != old)
            refill();
        return 1;
    }
    case TOLD_CLOSED:
        if (g_interface)
            g_interface->vehicles_sort = chosen_sort;
        for (int i = 0; i < 14; i++) {
            empty_vehicles(g_vehicles_by_sort[i]);
            shown_hit_points[i].clear();
            shown_shields[i].clear();
        }
        break;
    }
    return ItemPage::page_message(message, id, position);
}

void VehiclesPage::own_keep_tips_shown(int leaving, int entering)
{
    if (!leaving && entering && needs_filling) {
        refill();
        needs_filling = 0;
    }
    if (g_items_have_tips) {
        if (leaving) {
            if (!entering)
                turn_tips(0);
        } else if (entering)
            turn_tips(1);
    }
}

int VehiclesPage::own_mouse_moved(int x, int y, unsigned keys)
{
    if (keys & MK_RBUTTON && sort_list) {
        if (is_in(sort_list->inner_place(), x, y)) {
            Dialog::own_mouse_moved(x, y, keys);
            return -1;
        }
    }
    return ItemPage::own_mouse_moved(x, y, keys);
}

__forceinline void VehiclesPage::choose_first()
{
    chosen_sort = listed_sorts.elements[0];
    sort_list->select_line(0);
    sort_list->scroll_to_line(0);
}

void VehiclesPage::refresh()
{
    if (had_hit_point_bars != g_hit_point_bars_shown || had_shield_bars != g_shield_bars_shown) {
        had_hit_point_bars = g_hit_point_bars_shown;
        had_shield_bars = g_shield_bars_shown;
        refill();
    }
    if (had_hidden_arrows != g_hide_unusable_arrows) {
        had_hidden_arrows = g_hide_unusable_arrows;
        refresh_arrow_hiding();
    }
    if (had_tips != g_items_have_tips) {
        had_tips = g_items_have_tips;
        make_item_controls();
    }
    if ((g_hit_point_bars_shown || g_shield_bars_shown) && chosen_sort != -1 && !needs_filling) {
        for (int i = 0, count = g_vehicles_by_sort[chosen_sort].count; i < count; i++) {
            if (g_hit_point_bars_shown) {
                int points = vehicle_at(chosen_sort, i)->GetHP();
                if (points != shown_hit_points[chosen_sort].elements[i]) {
                    shown_hit_points[chosen_sort].elements[i] = points;
                    set_first_bar(i, vehicle_at(chosen_sort, i)->max_hp()
                                        ? points * 100 / vehicle_at(chosen_sort, i)->max_hp()
                                        : -1);
                }
            }
            if (g_shield_bars_shown) {
                int shield = vehicle_at(chosen_sort, i)->GetShield();
                if (shield != shown_shields[chosen_sort].elements[i]) {
                    shown_shields[chosen_sort].elements[i] = shield;
                    set_second_bar(i, vehicle_at(chosen_sort, i)->get_max_shield() > 0
                                        ? shield * 100 / vehicle_at(chosen_sort, i)->get_max_shield()
                                        : -1);
                }
            }
        }
    }
    // The last sort: its player's own objects, taken anew when they change
    if (possible_sorts & 0x2000) {
        Player *owner = g_interface->get_part()->player;
        int gone = 0;
        int changed = 0;
        for (int i = 0; i < g_vehicles_by_sort[13].count; i++)
            if (!g_vehicles_by_sort[13].elements[i] || !(g_vehicles_by_sort[13].elements[i]->flags & 2)) {
                gone = 1;
                break;
            }
        if (owner->special_tab_units.count != g_vehicles_by_sort[13].count || gone) {
            g_vehicles_by_sort[13].set_size(owner->special_tab_units.count, -1, 1);
            CountedObject **to = g_vehicles_by_sort[13].elements;
            int count = owner->special_tab_units.count;
            if (count)
                for (CountedObject **from = (CountedObject **)owner->special_tab_units.elements; count;
                     count--, from++, to++)
                    set_vehicle(*to, *from);
            shown_hit_points[13].set_size(owner->special_tab_units.count);
            shown_shields[13].set_size(owner->special_tab_units.count);
            for (int k = 0; k < owner->special_tab_units.count; k++) {
                shown_hit_points[13].at(k) = ((CActive *)owner->special_tab_units.elements[k])->GetHP();
                shown_shields[13].at(k) = ((CActive *)owner->special_tab_units.elements[k])->GetShield();
            }
            if (owner->special_tab_units.count > 0 && !(present_sorts & 0x2000)) {
                present_sorts |= 0x2000;
                fill_sort_list(0);
                if (chosen_sort == -1 && listed_sorts.count > 0)
                    choose_first();
            } else if (owner->special_tab_units.count == 0 && present_sorts & 0x2000) {
                present_sorts &= ~0x2000;
                fill_sort_list(0);
                changed = 1;
            }
            if (chosen_sort == 13) {
                if (changed) {
                    if (listed_sorts.count > 0)
                        choose_first();
                    else
                        chosen_sort = -1;
                }
                if (!(tabs()->current() && tabs()->current() == this) && chosen_sort != -1)
                    needs_filling = 1;
                else
                    refill();
            }
        }
    }
}

void VehiclesPage::press_selected()
{
    if (!needs_filling && chosen_sort != -1)
        for (int i = 0, count = g_vehicles_by_sort[chosen_sort].count; i < count; i++) {
            BOOL pressed = FALSE;
            if (vehicle_at(chosen_sort, i)->is_selected()) {
                GameInterface *shown = g_interface;
                pressed = vehicle_at(chosen_sort, i)->player_part() == shown->get_part();
            }
            press(i, pressed);
        }
}

void VehiclesPage::make_sort_list()
{
    RECT inside = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    if (parent())
        parent()->place_inside_frame(&inside);
    else
        place_inside_frame(&inside);
    rect.left = room_left + inside.left;
    rect.top = room_top + inside.top;
    if (width_of(vehicles_room) > height_of(vehicles_room)) {
        rect.right = rect.left + height_of(vehicles_room) * 3 / 2;
        rect.bottom = rect.top + height_of(vehicles_room);
    } else {
        rect.right = rect.left + width_of(vehicles_room);
        rect.bottom = rect.top + width_of(vehicles_room);
    }
    ListControl *list = (ListControl *)allocate_cleared(sizeof *list);
    sort_list = list ? list->construct() : 0;
    sort_list->make_list(0x90000400, &rect, this, ITEMS_SORTS, 0);
    refill_sorts();
}

void VehiclesPage::fill_sort_list(int choose)
{
    int chosen = -1;
    sort_list->clear();
    listed_sorts.clear();
    for (int sort = 0, line = 0; sort < 14; sort++)
        if (present_sorts & 1 << sort) {
            if (!g_vehicle_sort_names[sort].buffer->length)
                look_up_text(&g_vehicle_sort_names[sort], g_vehicle_sort_name_keys[sort]);
            sort_list->append(g_vehicle_sort_names[sort].buffer->text, 0);
            int index = listed_sorts.count;
            listed_sorts.set_size_called(index + 1, -1, 1);
            listed_sorts.elements[index] = sort;
            if (sort == chosen_sort)
                chosen = line;
            line++;
        }
    if (chosen != -1) {
        sort_list->select_line(chosen);
        sort_list->scroll_to_line(chosen);
    } else if (choose) {
        if (listed_sorts.count > 0) {
            chosen_sort = listed_sorts.elements[0];
            sort_list->select_line(0);
            sort_list->scroll_to_line(0);
            if (tabs()->current() && tabs()->current() == this)
                refill();
            else
                needs_filling = 1;
        } else {
            chosen_sort = -1;
            if (g_interface)
                g_interface->vehicles_sort = -1;
        }
    }
}

void VehiclesPage::empty_page()
{
    for (int i = 0; i < 14; i++) {
        g_vehicles_by_sort[i].set_size(0, -1, 1);
        shown_hit_points[i].set_size_called(0, -1, 1);
        shown_shields[i].set_size_called(0, -1, 1);
    }
    forget_meshes();
}

int VehiclesPage::own_class_bits()
{
    return 5;
}

void VehiclesPage::own_take_item_room(RECT *rect)
{
    RECT inside = {0, 0, 0, 0};
    vehicles_room = *rect;
    if (parent())
        parent()->place_inside_frame(&inside);
    else
        place_inside_frame(&inside);
    room_left = vehicles_room.left - inside.left;
    room_top = vehicles_room.top - inside.top;
    if (rect->right - rect->left > rect->bottom - rect->top)
        rect->left += (rect->bottom - rect->top) * 3 / 2 - (int)(g_screen_scale * -5.0f);
    else
        rect->top += rect->right - rect->left - (int)(g_screen_scale * -5.0f);
}

int VehiclesPage::own_item_pressed(int index, int twice)
{
    if (twice) {
        if (chosen_sort >= 0 && index < g_vehicles_by_sort[chosen_sort].count)
            g_interface->show_first_tab();
    } else if (chosen_sort >= 0 && index < g_vehicles_by_sort[chosen_sort].count)
        g_interface->press_page_object(g_vehicles_by_sort[chosen_sort].elements[index], 0, control_down(),
                                       alt_down(), chosen_sort == 13);
    return 1;
}

int VehiclesPage::own_item_right_pressed(int index)
{
    if (chosen_sort >= 0 && index < g_vehicles_by_sort[chosen_sort].count)
        g_interface->look_at_object(g_vehicles_by_sort[chosen_sort].elements[index], chosen_sort == 13);
    return 1;
}

void VehiclesPage::refill()
{
    START_STATIC(g_vehicles_page_name_text, g_refill_statics_5, 1, destruct_vehicles_page_name_text)
    first_after_filling = first_item;
    begin_filling();
    if (chosen_sort != -1)
        for (int i = 0, count = g_vehicles_by_sort[chosen_sort].count; i < count; i++) {
            name_of_object(vehicle_at(chosen_sort, i), &g_vehicles_page_name_text);
            shown_hit_points[chosen_sort].at(i) = vehicle_at(chosen_sort, i)->GetHP();
            shown_shields[chosen_sort].at(i) = vehicle_at(chosen_sort, i)->GetShield();
            int item = add_item(&g_vehicles_page_name_text, TEMPORARY(Text()), TEMPORARY(Text()),
                                TEMPORARY(Text()),
                                vehicle_at(chosen_sort, i)->max_hp()
                                        ? shown_hit_points[chosen_sort].at(i) * 100 /
                                              vehicle_at(chosen_sort, i)->max_hp()
                                        : -1,
                                vehicle_at(chosen_sort, i)->get_max_shield() > 0
                                        ? shown_shields[chosen_sort].at(i) * 100 /
                                              vehicle_at(chosen_sort, i)->get_max_shield()
                                        : -1);
            // own_selected(), with the vehicle looked up again for its part
            if (vehicle_at(chosen_sort, i)->is_selected()
                && is_own(vehicle_at(chosen_sort, i)))
                press_item(item);
        }
    finish_filling();
    needs_filling = 0;
}

float VehiclesPage::own_turning_speed(int item)
{
    // Those of the last sort that are lists, not vehicles
    if (chosen_sort == 13 && item < g_vehicles_by_sort[13].count) {
        CountedObject *object = g_vehicles_by_sort[13].elements[item];
        if (object && IS_A(object, OBJECT_UNIT_LIST))
            return g_building_turning_speed;
    }
    return g_vehicle_turning_speed;
}

const MeshPose *VehiclesPage::own_get_item_meshes(int index, Mesh **meshes)
{
    if (chosen_sort >= 0 && index < g_vehicles_by_sort[chosen_sort].count) {
        CActive *vehicle = vehicle_at(chosen_sort, index);
        return object_meshes(vehicle, meshes, 1);
    }
    return 0;
}

int VehiclesPage::own_item_colour(int index)
{
    if (chosen_sort >= 0 && index < g_vehicles_by_sort[chosen_sort].count)
        return vehicle_at(chosen_sort, index)->get_player_number();
    return g_interface->get_part()->player->colour;
}

int VehiclesPage::own_has_second_bar_now()
{
    return g_shield_bars_shown;
}

Look *VehiclesPage::own_first_bar_look()
{
    return g_looks[0x45];
}

Look *VehiclesPage::own_second_bar_look()
{
    return g_looks[0x44];
}

// A vehicle's item on the page, pressed if it's chosen
__forceinline void VehiclesPage::show_vehicle(CActive *vehicle)
{
    name_of_object(vehicle, &g_shown_vehicle_name_text);
    int item = add_item(&g_shown_vehicle_name_text, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()),
                        vehicle->max_hp()
                                ? vehicle->GetHP() * 100 / vehicle->max_hp()
                                : -1,
                        vehicle->get_max_shield()
                                ? vehicle->GetShield() * 100 / vehicle->get_max_shield()
                                : -1);
    if (own_selected(vehicle))
        press_item(item);
}

void VehiclesPage::refill_sorts()
{
    Reference<CActive> vehicle;
    int i = -1;
    START_STATIC(g_shown_vehicle_name_text, g_refill_sorts_statics, 1, destruct_shown_vehicle_name_text)
    if (chosen_sort == 13)
        first_after_filling = first_item;
    for (int sort = 0; sort < 14; sort++) {
        g_vehicles_by_sort[sort].set_size(0, -1, 1);
        shown_hit_points[sort].set_size_called(0, -1, 1);
        shown_shields[sort].set_size_called(0, -1, 1);
    }
    begin_filling();
    unsigned chosen = chosen_sort >= 0 ? 1 << chosen_sort : 0;
    possible_sorts = g_possible_vehicle_sorts[g_interface->get_part()->player->race];
    present_sorts = 0;
    VehicleArray **vehicles = g_interface->get_part()->vehicles_slot();
    while (List<ByDeleting>::next_live(*vehicles, i)) {
        CActive *next = (CActive *)(*vehicles)->elements[i];
        vehicle = next;
        unsigned sorts = sorts_of(vehicle.object);
        if (sorts & possible_sorts) {
            present_sorts |= sorts & possible_sorts;
            for (int sort = 0; sort < 14; sort++)
                if (sorts & 1 << sort) {
                    add_vehicle(g_vehicles_by_sort[sort], vehicle.object);
                    shown_hit_points[sort].add(vehicle.object->GetHP());
                    shown_shields[sort].add(vehicle.object->GetShield());
                }
            if (chosen & sorts) {
                show_vehicle(vehicle.object);
            }
        }
    }
    // The last sort is of its player's own objects
    if (possible_sorts & 0x2000) {
        OrderArray *own = &g_interface->get_part()->player->special_tab_units;
        for (int k = 0; k < own->count; k++) {
            vehicle = (CActive *)own->elements[k];
            present_sorts |= 0x2000;
            add_vehicle(g_vehicles_by_sort[13], vehicle.object);
            shown_hit_points[13].add(vehicle.object->GetHP());
            shown_shields[13].add(vehicle.object->GetShield());
            if (chosen_sort == 13)
                show_vehicle(vehicle.object);
        }
    }
    if (chosen_sort != 13)
        first_after_filling = first_item;
    finish_filling();
    fill_sort_list(1);
}

// The sorts a vehicle is of: one by its kind, and one for each thing its
// mounts, and what's mounted on those, can do
static __forceinline void look_at(MapObject *mount, unsigned &abilities, unsigned &sorts)
{
    if ((mount->class_bits() & 0x802) == 0x802)
        abilities |= ((EquipmentMount *)mount)->equipment_kinds;
    else if (IS_A(mount, OBJECT_WEAPON) &&
             ((Weapon *)mount)->firing_kind() == 7)
        sorts |= 0x1000;
}
unsigned VehiclesPage::sorts_of(MapObject *vehicle)
{
    unsigned sorts = 0;
    unsigned abilities = 0;
    if (IS_A(vehicle, OBJECT_BUILDER))
        sorts = 1;
    else if ((vehicle->class_bits() & 0x4c00101) == 0x4c00101)
        sorts = 2;
    else if (IS_A(vehicle, OBJECT_CARRIER))
        sorts = 4;
    else if (IS_A(vehicle, OBJECT_REPAIR_VEHICLE))
        sorts = 8;
    else if (IS_A(vehicle, OBJECT_MINELAYER))
        sorts = 0x10;
    else if (IS_A(vehicle, OBJECT_SUPPLY_VEHICLE))
        sorts = 0x20;
    else if (IS_A(vehicle, OBJECT_TRANSPORTER))
        sorts = 0x40;
    for (int i = 0; i < 4; i++) {
        MapObject *mount = vehicle->child(i);
        if (mount) {
            look_at(mount, abilities, sorts);
            mount = mount->child(0);
            if (mount)
                look_at(mount, abilities, sorts);
        }
    }
    if (abilities) {
        if (abilities & 2)
            sorts |= 0x200;
        if (abilities & 4)
            sorts |= 0x100;
        if (abilities & 8)
            sorts |= 0x80;
        if (abilities & 0x10)
            sorts |= 0x400;
        if (abilities & 0x20)
            sorts |= 0x800;
        return sorts;
    }
    return sorts;
}

// A vehicle added to the sorts it's of, among those the page has
void VehiclesPage::vehicle_added(CActive *vehicle)
{
    unsigned sorts = sorts_of(vehicle);
    if (sorts & possible_sorts && !(sorts & present_sorts)) {
        present_sorts |= sorts & possible_sorts;
        fill_sort_list(0);
    }
    if (possible_sorts & sorts) {
        for (int i = 0; i < 14; i++)
            if (sorts & 1 << i) {
                add_vehicle(g_vehicles_by_sort[i], vehicle);
                shown_hit_points[i].add(vehicle->GetHP());
                shown_shields[i].add(vehicle->GetShield());
            }
        if (chosen_sort == -1 && listed_sorts.count > 0) {
            chosen_sort = listed_sorts.elements[0];
            sort_list->select_line(0);
            sort_list->scroll_to_line(0);
        }
    }
    if (chosen_sort >= 0 && sorts & 1 << chosen_sort) {
        if (tabs()->current() && tabs()->current() == this)
            refill();
        else
            needs_filling = 1;
    }
}

// And removed. A sort with none left goes from the list
void VehiclesPage::vehicle_removed(CActive *vehicle)
{
    int gone = 0;
    unsigned sorts = sorts_of(vehicle);
    if (sorts & possible_sorts) {
        for (int i = 0; i < 14; i++)
            if (sorts & 1 << i) {
                for (int j = 0; j < g_vehicles_by_sort[i].count; j++)
                    if (g_vehicles_by_sort[i].elements[j] == vehicle) {
                        remove_vehicle(g_vehicles_by_sort[i], j);
                        shown_hit_points[i].remove_at(j);
                        shown_shields[i].remove_at(j);
                        break;
                    }
                if (!g_vehicles_by_sort[i].count) {
                    present_sorts &= ~(1 << i);
                    gone = 1;
                }
            }
        if (gone)
            fill_sort_list(0);
    }
    if (chosen_sort >= 0 && sorts & 1 << chosen_sort) {
        if (!g_vehicles_by_sort[chosen_sort].count) {
            if (listed_sorts.count > 0) {
                chosen_sort = listed_sorts.elements[0];
                sort_list->select_line(0);
                sort_list->scroll_to_line(0);
            } else
                chosen_sort = -1;
        }
        if (!(tabs()->current() && tabs()->current() == this) && chosen_sort != -1)
            needs_filling = 1;
        else
            refill();
    }
}

// --- the panel of the game's pages ------------------------------------------

SelectionPanel *SelectionPanel::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

SelectionPanel *SelectionPanel::construct(unsigned style, const RECT *where,
                                          Look *look)
{
    construct_made(style, where, look);
    set_vftable(this, &vftable);
    tabs = 0;
    return this;
}

int SelectionPanel::own_class_bits()
{
    return 6;
}

int SelectionPanel::own_mouse_moved(int x, int y, unsigned keys)
{
    if (!tabs)
        tabs = (TabControl *)control(0x210d);
    if (tabs && tabs->current()) {
        if (tabs->current()->class_bits() == 1) {
            Dialog::own_mouse_moved(x, y, keys);
            return -1;
        }
        if (!tabs->current()->mouse_moved(x, y, keys))
            Dialog::own_mouse_moved(x, y, keys);
    }
    return -1;
}

// --- the panel of what's made -----------------------------------------------

// The building whose production it shows, or the object whose buildings it
// does, held; and where it was for the ones before
extern "C" Building *g_production_building;
extern "C" CountedObject *g_page_builder;
extern "C" PageArray<PagePlace, PagePlaceArray> g_page_places;

static __forceinline void destruct_places(PagePlace *places, int count)
{
    for (; count; count--, places++)
        places->destroy();
}

ProductionPanel *ProductionPanel::construct()
{
    Dialog::construct();
    tab_tips.construct();
    set_vftable(this, &vftable);
    page_tabs = 0;
    clear(g_production_building, g_null_object_pages);
    clear(g_page_builder, g_null_object_pages);
    return this;
}

ProductionPanel *ProductionPanel::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    Tips *tips = &tab_tips;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (tab_tips.elements[i] && tab_tips.elements[i]->is_window_open())
            tab_tips.elements[i]->close_tip();
        set_window(tab_tips.elements[i], NO_TIP);
    }
    empty_tips(tab_tips);
    set_vftable(&tab_tips, &TipArray::vftable);
    if (tab_tips.elements) {
        destruct_tips(tab_tips.elements, tab_tips.count);
        deallocate(tab_tips.elements);
        tab_tips.elements = 0;
    }
    set_vftable(&tab_tips, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ProductionPanel::own_mouse_moved(int x, int y, unsigned keys)
{
    if (page_tabs && page_tabs->current()) {
        if (page_tabs->current()->class_bits() == 1) {
            Dialog::own_mouse_moved(x, y, keys);
            return -1;
        }
        if (!page_tabs->current()->mouse_moved(x, y, keys))
            Dialog::own_mouse_moved(x, y, keys);
    }
    return -1;
}

int ProductionPanel::own_class_bits()
{
    return 7;
}

void ProductionPanel::refresh()
{
    ItemPage *page;
    Dialog *&slot = (Dialog *&)page;
    if (had_tab_tips != g_tab_tips_shown) {
        had_tab_tips = g_tab_tips_shown;
        make_page_tips();
    }
    // The places of the objects gone are forgotten
    for (int i = 0, count = g_page_places.count; i < count;) {
        if (!(g_page_places.elements[i].object->flags & 2)) {
            int move = g_page_places.count - (i + 1);
            destruct_places(&g_page_places.elements[i], 1);
            if (move)
                memcpy(&g_page_places.elements[i], &g_page_places.elements[i + 1],
                       move * sizeof *g_page_places.elements);
            g_page_places.count--;
            count--;
        } else
            i++;
    }
    if (page_tabs && shown_kind)
        for (int i = 0; slot = page_tabs->page(i), page; i++) {
            if (page->class_bits() == 8)
                ((ProductionPage *)page)->refresh();
            else if (page->class_bits() == 9) {
                if (page->had_hidden_arrows != g_hide_unusable_arrows) {
                    page->had_hidden_arrows = g_hide_unusable_arrows;
                    page->redraw_arrows();
                }
                if (page->had_tips != g_items_have_tips) {
                    page->had_tips = g_items_have_tips;
                    page->make_item_controls();
                }
            }
        }
}

void ProductionPanel::empty_panel()
{
    ItemPage *page;
    Dialog *&slot = (Dialog *&)page;
    clear(g_production_building, g_null_object_pages);
    clear(g_page_builder, g_null_object_pages);
    if (g_page_places.count > 0) {
        destruct_places(g_page_places.elements, g_page_places.count);
        g_page_places.count = 0;
    }
    if (page_tabs)
        for (int i = 0; slot = page_tabs->page(i), page; i++) {
            if (page->class_bits() == 8)
                page->item_meshes.set_mesh_count(0, -1, 1);
            else if (page->class_bits() == 9)
                page->forget_meshes();
        }
}

// Whether an object is of the player's own part in the level
static __forceinline int own(MapObject *object)
{
    if (!object->player_part())
        return 0;
    WORD bit = g_interface->get_part()->player->player_bit;
    if (bit == object->player_part()->player->player_bit)
        return 1;
    return 0;
}
// What the panel shows for what's selected, and the object: 1 what the
// player's builder can build, 2 what the player's lab or factory makes, or 0
static __forceinline int shown_for(MapObject *&object)
{
    ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
    int i = -1;
    while (List<ByDestructor>::next_live(*selected, i)) {
        object = (MapObject *)(*selected)->elements[i];
        if (IS_A(object, OBJECT_BUILDER) && own(object)) {
            return 1;
        }
        if (IS_A(object, OBJECT_BUILDING) &&
            ((Building *)object)->get_makes_units() && own(object)) {
            return 2;
        }
    }
    return 0;
}
// Shows what's selected. What it returns tells whether the panel is to be
// opened (1) or closed (2)
int ProductionPanel::show_selected()
{
    MapObject *object = 0;
    int change;
    if (g_game_state == GAME_EDITOR)
        return 0;
    if (!g_interface)
        return 0;
    int shows = shown_for(object);
    if (shows)
        change = g_panels_shown & 0x20 ? 0 : 1;
    else
        change = g_panels_shown & 0x20 ? 2 : 0;
    if (shown_kind == 1)
        keep_place(g_page_builder);
    else if (shown_kind == 2)
        keep_place(g_production_building);
    shown_kind = shows;
    if (!shows) {
        clear(g_production_building, g_null_object_pages);
        clear(g_page_builder, g_null_object_pages);
    } else if (shows == 2) {
        clear(g_page_builder, g_null_object_pages);
        show_building(object);
    } else {
        clear(g_production_building, g_null_object_pages);
        show_builder(object);
    }
    return change;
}

int ProductionPanel::show_selected_building()
{
    if (shown_kind != 2) {
        ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
        int i = -1;
        while (List<Inline>::next_live(*selected, i)) {
            Building *building = (Building *)(*selected)->elements[i];
            if (IS_A(building, OBJECT_BUILDING)
                && building->get_makes_units() && building->player_part()) {
                WORD bit = g_interface->get_part()->player->player_bit;
                if (bit == building->player_part()->player->player_bit)
                    return show_selected();
            }
        }
    }
    return 0;
}

// The labs' and the factories' pages filled again. A page is set through a
// reference, as the game's code has it: it tests the inline's 0 again
#define FILL_PRODUCTION()                                                     \
    ProductionPage *page;                                                     \
    Dialog *&slot = (Dialog *&)page;                                          \
    if (shown_kind == 2 && page_tabs)                                         \
        for (int i = 0; slot = page_tabs->page(i), page; i++)                 \
            if (page->class_bits() == 8)                                      \
                page->refill();

void ProductionPanel::record_changed(int id, int other, BYTE change)
{
    FILL_PRODUCTION()
}

void ProductionPanel::record_added(int id)
{
    FILL_PRODUCTION()
}

void ProductionPanel::research_done(int item)
{
    refill_pages();
}

void ProductionPanel::building_enabled(int entry, int enabled)
{
    refill_pages();
}

void ProductionPanel::refill_pages()
{
    ItemPage *page;
    Dialog *&slot = (Dialog *&)page;
    if ((shown_kind == 1 || shown_kind == 2) && page_tabs && shown_kind)
        for (int i = 0; slot = page_tabs->page(i), page; i++) {
            if (page->class_bits() == 8)
                ((ProductionPage *)page)->refill();
            else if (page->class_bits() == 9)
                ((BuilderPage *)page)->refill();
        }
}

static __forceinline int place_of(CountedObject *object)
{
    for (int i = 0, count = g_page_places.count; i < count; i++)
        if (g_page_places.elements[i].object == object)
            return i;
    return -1;
}

void ProductionPanel::show_kept_place(CountedObject *object)
{
    int place = place_of(object);
    if (page_tabs && page_tabs->labels.count) {
        int shown;
        if (place == -1)
            shown = 0;
        else {
            shown = g_page_places.elements[place].page;
            if (shown >= page_tabs->labels.count)
                shown = 0;
            int count = g_page_places.elements[place].first_items.count;
            if (count > page_tabs->labels.count)
                count = page_tabs->labels.count;
            ItemPage *page;
            Dialog *&slot = (Dialog *&)page;
            for (int i = 0; i < count; i++) {
                slot = page_tabs->page(i);
                if (page)
                    page->show_from(g_page_places.elements[place].first_items.elements[i]);
            }
        }
        if (page_tabs->page_index != -1 && page_tabs->page_index != shown) {
            ((ItemPage *)page_tabs->current())->keep_tips_shown(1, 0);
            if (page_tabs->page(shown))
                ((ItemPage *)page_tabs->page(shown))->keep_tips_shown(0, 1);
        }
        page_tabs->show_page(shown);
    }
}

// Whether there's a page of a kind of buildings: the third is there when it
// can be told to build one of some walls and tunnels, and any when its player's race has
// a building of it
extern "C" int __stdcall has_build_page(CActive *object, int kind)
{
    if (kind == 2 && object
        && (object->has_command(0x27) || object->has_command(0x28)
            || object->has_command(0x26) || object->has_command(0x25)
            || object->has_command(0x23) || object->has_command(0x22)
            || object->has_command(0x21)))
        return 1;
    PlayerPart *part = g_interface->get_part();
    int race = part->player->race;
    for (int i = 0; i < g_parameters.groups.count; i++) {
        int id = i << 16;
        if (g_parameters.groups.elements[id >> 16].entry_type == 4
            && g_parameters.groups.elements[id >> 16].side == race
            && (int)values_of(id)[33].word == kind)
            return 1;
    }
    return 0;
}

void ProductionPanel::show_builder(CountedObject *object)
{
    if (page_tabs) {
        page_tabs->close();
        page_tabs = 0;
    }
    close_page_tips();
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    page_tabs = tabs ? tabs->construct() : 0;
    page_tabs->make_tabs(0x90000000, TEMPORARY(inner_place()), this, CONSTRUCTION_KINDS, 0);
    set_vehicle(g_page_builder, object);
    for (int i = 0, tab = 0; i < 4; i++) {
        if (!has_build_page((CActive *)g_page_builder, i))
            continue;
        BuilderPage *memory = (BuilderPage *)allocate_cleared(sizeof *memory);
        BuilderPage *page = memory ? memory->construct() : 0;
        page->make_builder_page(page_tabs, tab++, i, i == 2);
        if (page)
            page->give_up();
    }
    show_kept_place(g_page_builder);
    make_page_tips();
}

void ProductionPanel::object_gone()
{
    if (page_tabs) {
        page_tabs->close();
        page_tabs = 0;
    }
    close_tips(tab_tips);
}

void ProductionPanel::close_page_tips()
{
    Tips *tips = &tab_tips;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (tab_tips.elements[i] && tab_tips.elements[i]->is_window_open())
            tab_tips.elements[i]->close_tip();
        set_window(tab_tips.elements[i], NO_TIP);
    }
    empty_tips(tab_tips);
}

InnerDialog *ProductionPanel::record_under_mouse(int *id, int *index)
{
    if (page_tabs && shown_kind && page_tabs->current() &&
        page_tabs->current()->class_bits() == 8) {
        int y = g_mouse_position_y / 8;
        int x = g_mouse_position / 8;
        if (is_in(inner_place(), x, y)) {
            ((ProductionPage *)page_tabs->current())->record_under_mouse(id, index);
            return (InnerDialog *)page_tabs->current();
        }
    }
    *id = -1;
    *index = -1;
    return 0;
}

// --- the page of what a building makes --------------------------------------

ProductionPage *ProductionPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_words(queued_counts);
    destroy_words(next_counts);
    destroy_words(record_ids);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ProductionPage::own_class_bits()
{
    return 8;
}

STATIC_TEXT(g_production_refreshed_count_text, destruct_production_refreshed_count_text)
extern "C" BYTE g_refresh_statics_5;

// How many of a record are asked for, as text: with the queue made over and
// over, those next in it and those in all of it
__forceinline void ProductionPage::count_text(WideText &text, int next, int all)
{
    if (next <= 0 && (!is_repeating || all <= 0))
        empty_text(text);
    else if (is_repeating)
        format_wide(&text, L"%d/%d", next, all);
    else
        format_wide(&text, L"%d", next);
}

void ProductionPage::refresh()
{
    if (had_hidden_arrows != g_hide_unusable_arrows) {
        had_hidden_arrows = g_hide_unusable_arrows;
        refresh_arrow_hiding();
    }
    if (had_tips != g_items_have_tips) {
        had_tips = g_items_have_tips;
        make_item_controls();
    }
    Text limit;
    if (!limit.buffer->length)
        look_up_text(&limit, "translateUnitLimitReached");
    if (!g_production_building)
        return;
    int made = g_production_building->get_record_being_made();
    int state = g_production_building->state;
    if (state != 1 || record_being_made != made) {
        if (progress_item != -1 && is_held_by_limit) {
            is_held_by_limit = 0;
            set_own_tip_text(progress_item, TEMPORARY(Text()));
        }
        hide_progress_bar();
    }
    record_being_made = made;
    if (state == 1 && made != -1) {
        if (progress_item == -1) {
            int index = record_ids.index_of(made);
            if (index != -1) {
                ticks_whole = g_production_building->build_ticks_in_all();
                ticks_done = g_production_building->build_ticks_left();
                show_progress_bar(index, ticks_whole, ticks_whole - ticks_done);
                is_held_by_limit = g_production_building->is_held_by_units_limit();
                if (is_held_by_limit)
                    set_own_tip_text(index, &limit);
            }
        } else {
            int done = g_production_building->build_ticks_left();
            int all = g_production_building->build_ticks_in_all();
            if (done != ticks_done || all != ticks_whole) {
                ticks_done = done;
                if (all != ticks_whole) {
                    ticks_whole = all;
                    progress_whole = all;
                    progress_left = all - done;
                    if (progress_bar) {
                        progress_bar->set_range(0, all);
                        progress_bar->set_value(progress_left);
                    }
                } else {
                    progress_left = ticks_whole - done;
                    if (progress_bar)
                        progress_bar->set_value(progress_left);
                }
            }
            int held = g_production_building->is_held_by_units_limit();
            if (held != is_held_by_limit) {
                is_held_by_limit = held;
                if (progress_item != -1)
                    set_own_tip_text(progress_item, held ? &limit : TEMPORARY(Text()));
            }
        }
    }
    int was = is_repeating;
    is_repeating = g_production_building->is_repeating_production();
    int changed = 0;
    if (is_repeating != was)
        changed = 1;
    for (int i = 0, count = record_ids.count; i < count; i++) {
        int next = g_production_building->count_still_queued(record_ids.elements[i]);
        int all = g_production_building->count_queued(record_ids.elements[i]);
        if (next != next_counts.elements[i] || is_repeating && all != queued_counts.elements[i] ||
            changed) {
            START_STATIC(g_production_refreshed_count_text, g_refresh_statics_5, 1,
                         destruct_production_refreshed_count_text)
            next_counts.elements[i] = next;
            queued_counts.elements[i] = all;
            count_text(g_production_refreshed_count_text, next, all);
            set_third_text(i, &g_production_refreshed_count_text);
        }
    }
}

STATIC_TEXT(g_production_name_text, destruct_production_name_text)
STATIC_TEXT(g_production_number_text, destruct_production_number_text)
STATIC_TEXT(g_production_count_text, destruct_production_count_text)
STATIC_TEXT(g_production_limit_text, destruct_production_limit_text)
STATIC_TEXT(g_unit_limit_reached_text, destruct_unit_limit_reached_text)
STATIC_TEXT(g_new_unit_group_format_in_pages_text, destruct_new_unit_group_format_in_pages_text)
STATIC_TEXT(g_production_group_text, destruct_production_group_text)
extern "C" BYTE g_refill_statics_6;

// The records the building makes: of the first kind and the second in one
// of kind 0x21, of the third in one of kind 7, the first in one of kind 6
void ProductionPage::refill()
{
    START_STATIC(g_production_name_text, g_refill_statics_6, 1, destruct_production_name_text)
    START_STATIC(g_production_number_text, g_refill_statics_6, 2, destruct_production_number_text)
    START_STATIC(g_production_count_text, g_refill_statics_6, 4, destruct_production_count_text)
    START_STATIC(g_production_limit_text, g_refill_statics_6, 8, destruct_production_limit_text)
    START_STATIC(g_unit_limit_reached_text, g_refill_statics_6, 0x10, destruct_unit_limit_reached_text)
    BuildingGroupsArray *groups = g_interface->get_building_groups();
    if (!g_unit_limit_reached_text.buffer->length)
        look_up_text(&g_unit_limit_reached_text, "translateUnitLimitReached");
    first_after_filling = first_item;
    begin_filling();
    record_ids.clear();
    next_counts.clear();
    queued_counts.clear();
    record_being_made = -1;
    is_held_by_limit = 0;
    if (!g_production_building)
        return;
    int place = g_interface->index_in_building_groups(g_production_building);
    ProductionRecordArray *own;
    ProductionRecordArray *more;
    unsigned kind = g_production_building->entry_values[31];
    if (kind == 0x21) {
        own = &g_interface->get_part()->player->research->records[0];
        more = &g_interface->get_part()->player->research->records[1];
    } else {
        if (kind == 7)
            own = &g_interface->get_part()->player->research->records[2];
        else if (kind == 6)
            own = &g_interface->get_part()->player->research->records[0];
        else
            own = &g_interface->get_part()->player->research->records[1];
        more = 0;
    }
    is_repeating = g_production_building->is_repeating_production();
    int first = 0;
    int last = 0;
    do {
        ProductionRecordArray *records;
        if (!first) {
            first = 1;
            records = own;
        } else {
            if (!more)
                break;
            records = more;
            last = 1;
        }
        for (int i = 0, count = records->count; i < count; i++) {
            if (!(record_kinds & records->elements[i].kind_flags))
                continue;
            int id = records->elements[i].record_id;
            int next = g_production_building->count_still_queued(id);
            int all = g_production_building->count_queued(id);
            record_ids.add(id);
            next_counts.add(next);
            queued_counts.add(all);
            share_text(g_production_name_text, records->elements[i].record_name);
            if (place != -1) {
                int group = g_interface->index_of_group_button(id, &groups->elements[place]);
                if (group != -1) {
                    START_STATIC(g_new_unit_group_format_in_pages_text, g_refill_statics_6, 0x20,
                                 destruct_new_unit_group_format_in_pages_text)
                    START_STATIC(g_production_group_text, g_refill_statics_6, 0x40,
                                 destruct_production_group_text)
                    if (!g_new_unit_group_format_in_pages_text.buffer->length)
                        look_up_text(&g_new_unit_group_format_in_pages_text, "translateNewUnitGroupFormat");
                    format_wide(&g_production_group_text, g_new_unit_group_format_in_pages_text.buffer->text,
                                 groups->elements[place].group_buttons.elements[group].group_number + 1);
                    WideText &name = g_production_name_text;
                    name.append('\n');
                    name.append(g_production_group_text.buffer->text);
                }
            }
            format_wide(&g_production_number_text, L"%d", records->elements[i].cost);
            count_text(g_production_count_text, next, all);
            int making = g_production_building->get_record_being_made() == id && g_production_building->state
                == 1;
            if (making && g_production_building->is_held_by_units_limit()) {
                is_held_by_limit = 1;
                share_text(g_production_limit_text, g_unit_limit_reached_text);
            } else
                empty_text(g_production_limit_text);
            add_item(&g_production_name_text, &g_production_number_text, &g_production_count_text,
                     &g_production_limit_text, -1, -1);
            if (making) {
                record_being_made = id;
                ticks_whole = g_production_building->build_ticks_in_all();
                ticks_done = g_production_building->build_ticks_left();
                show_progress_bar(record_ids.count - 1, ticks_whole, ticks_whole - ticks_done);
            }
        }
    } while (!last);
    finish_filling();
}

int ProductionPage::own_item_pressed(int index, int twice)
{
    if (!twice && index < record_ids.count)
        g_interface->give_produce_command(record_ids.elements[index], 1);
    return 1;
}

int ProductionPage::own_item_right_pressed(int index)
{
    if (index < record_ids.count) {
        g_interface->give_produce_command(record_ids.elements[index], 0);
        if (next_counts.elements[index] > 0 ||
            is_repeating && index < queued_counts.count && queued_counts.elements[index] > 0)
            return 1;
    }
    return 0;
}

float ProductionPage::own_turning_speed(int)
{
    return g_production_turning_speed;
}

const MeshPose *ProductionPage::own_get_item_meshes(int index, Mesh **meshes)
{
    if (g_production_building) {
        ProductionRecord *record = g_production_building->record_in_production(record_ids.elements[index]);
        if (record)
            return load_record_meshes(record, meshes, 1);
    }
    return 0;
}

int ProductionPage::record_under_mouse(int *id, int *index)
{
    int x = g_mouse_position / 8;
    int y = g_mouse_position_y / 8;
    for (int i = 0; i < item_buttons.count; i++) {
        const RECT *where = &item_buttons.elements[i]->screen_place;
        POINT mouse = {x, y};
        if (PtInRect(where, mouse)) {
            if (first_item + i < record_ids.count) {
                *id = record_ids.elements[first_item + i];
                *index = first_item + i;
                return *id;
            }
            *id = -1;
            *index = -1;
            return -1;
        }
    }
    *id = -1;
    *index = -1;
    return -1;
}

// --- the pages of what an object can build ----------------------------------

BuilderPage *BuilderPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_words(building_ids);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The commands a unit can be given that build: the ones after the buildings
extern "C" WORD g_later_commands[8];

// The pages' names, long and short
STATIC_TEXT(g_tab_buildings_production_long_text, destruct_tab_buildings_production_long_text)
STATIC_TEXT(g_tab_buildings_production_short_text, destruct_tab_buildings_production_short_text)
STATIC_TEXT(g_tab_buildings_economy_long_text, destruct_tab_buildings_economy_long_text)
STATIC_TEXT(g_tab_buildings_economy_short_text, destruct_tab_buildings_economy_short_text)
STATIC_TEXT(g_tab_buildings_defense_long_text, destruct_tab_buildings_defense_long_text)
STATIC_TEXT(g_tab_buildings_defense_short_text, destruct_tab_buildings_defense_short_text)
STATIC_TEXT(g_tab_buildings_other_long_text, destruct_tab_buildings_other_long_text)
STATIC_TEXT(g_tab_buildings_other_short_text, destruct_tab_buildings_other_short_text)
extern "C" BYTE g_make_builder_page_statics;

// Which of the eight the commands of what's selected have, and how many
__forceinline void BuilderPage::count_commands()
{
    SelectionCommandArray *commands = g_interface->get_commands();
    extra_commands = 0;
    int found = 0;
    for (int i = 0, count = commands->count; i < count; i++)
        for (int j = 0; j < 8; j++)
            if (commands->elements[i].command_type == g_later_commands[j]) {
                found++;
                extra_commands |= 1 << j;
                break;
            }
    extra_command_count = found;
}

int BuilderPage::make_builder_page(TabControl *tabs, int index, int sort, int counted)
{
    WideText name;
    WideText name_short;
    name.init();
    name_short.init();
    switch (sort) {
    case 0:
        START_STATIC(g_tab_buildings_production_long_text, g_make_builder_page_statics, 1,
                     destruct_tab_buildings_production_long_text)
        START_STATIC(g_tab_buildings_production_short_text, g_make_builder_page_statics, 2,
                     destruct_tab_buildings_production_short_text)
        if (!g_tab_buildings_production_long_text.buffer->length) {
            look_up_text(&g_tab_buildings_production_long_text, "translateTabBuildingsProductionLong");
            look_up_text(&g_tab_buildings_production_short_text, "translateTabBuildingsProductionShort");
        }
        share_text(name, g_tab_buildings_production_long_text);
        share_text(name_short, g_tab_buildings_production_short_text);
        break;
    case 1:
        START_STATIC(g_tab_buildings_economy_long_text, g_make_builder_page_statics, 4,
                     destruct_tab_buildings_economy_long_text)
        START_STATIC(g_tab_buildings_economy_short_text, g_make_builder_page_statics, 8,
                     destruct_tab_buildings_economy_short_text)
        if (!g_tab_buildings_economy_long_text.buffer->length) {
            look_up_text(&g_tab_buildings_economy_long_text, "translateTabBuildingsEconomyLong");
            look_up_text(&g_tab_buildings_economy_short_text, "translateTabBuildingsEconomyShort");
        }
        share_text(name, g_tab_buildings_economy_long_text);
        share_text(name_short, g_tab_buildings_economy_short_text);
        break;
    case 2:
        START_STATIC(g_tab_buildings_defense_long_text, g_make_builder_page_statics, 0x10,
                     destruct_tab_buildings_defense_long_text)
        START_STATIC(g_tab_buildings_defense_short_text, g_make_builder_page_statics, 0x20,
                     destruct_tab_buildings_defense_short_text)
        if (!g_tab_buildings_defense_long_text.buffer->length) {
            look_up_text(&g_tab_buildings_defense_long_text, "translateTabBuildingsDefenseLong");
            look_up_text(&g_tab_buildings_defense_short_text, "translateTabBuildingsDefenseShort");
        }
        share_text(name, g_tab_buildings_defense_long_text);
        share_text(name_short, g_tab_buildings_defense_short_text);
        break;
    case 3:
        START_STATIC(g_tab_buildings_other_long_text, g_make_builder_page_statics, 0x40,
                     destruct_tab_buildings_other_long_text)
        START_STATIC(g_tab_buildings_other_short_text, g_make_builder_page_statics, 0x80,
                     destruct_tab_buildings_other_short_text)
        if (!g_tab_buildings_other_long_text.buffer->length) {
            look_up_text(&g_tab_buildings_other_long_text, "translateTabBuildingsOtherLong");
            look_up_text(&g_tab_buildings_other_short_text, "translateTabBuildingsOtherShort");
        }
        share_text(name, g_tab_buildings_other_long_text);
        share_text(name_short, g_tab_buildings_other_short_text);
        break;
    }
    if (counted)
        count_commands();
    else
        extra_command_count = 0;
    int made = make_item_page(tabs, index, &name, &name_short);
    building_group = sort;
    refill();
    name_short.release();
    name_short.buffer = 0;
    name.release();
    return made;
}

int BuilderPage::own_class_bits()
{
    return 9;
}

STATIC_TEXT(g_builder_building_name_text, destruct_builder_building_name_text)
STATIC_TEXT(g_builder_building_cost_text, destruct_builder_building_cost_text)
extern "C" BYTE g_refill_statics_7;

int BuilderPage::own_item_pressed(int index, int twice)
{
    if (index < building_ids.count)
        g_interface->choose_builder_building(building_ids.elements[index]);
    else if (index < extra_command_count + building_ids.count) {
        int item;
        int n = -1;
        for (item = 0; item < 8; item++) {
            if (extra_commands & 1 << item)
                n++;
            if (n == index - building_ids.count)
                break;
        }
        if (item < 8) {
            SelectionCommandArray *commands = g_interface->get_commands();
            int command = commands->index_of(g_later_commands[item]);
            if (command != -1)
                g_interface->press_menu_command(&commands->elements[command], command);
        }
    }
    return 1;
}

// Whether the level's +0x58 is 1
static __forceinline int level_kind_is_one()
{
    if (g_interface)
        return g_interface->get_part()->get_level()->header.liquid == 1;
    return 0;
}

void BuilderPage::refill()
{
    START_STATIC(g_builder_building_name_text, g_refill_statics_7, 1, destruct_builder_building_name_text)
    START_STATIC(g_builder_building_cost_text, g_refill_statics_7, 2, destruct_builder_building_cost_text)
    first_after_filling = first_item;
    begin_filling();
    building_ids.clear();
    SortedNumberArray *buildings = g_interface->get_part()->researched_items();
    int count = buildings->count;
    for (int i = 0; i < count; i++) {
        ParameterValue *values = values_of(buildings->elements[i]);
        if ((int)values[33].word == building_group &&
            (values[31].word != 7 ||
             level_kind_is_one())) {
            building_ids.add(buildings->elements[i]);
            int cost = values[4].word;
            if (values[31].word == 0x19) {
                int id = buildings->elements[i];
                cost += values_of((id & 0xffff0000) + ((id & 0xffff) == 0))[4].word;
            }
            format_wide(&g_builder_building_cost_text, L"%d", cost);
            name_of(buildings->elements[i], g_builder_building_name_text);
            add_item(&g_builder_building_name_text, &g_builder_building_cost_text, TEMPORARY(Text()),
                     TEMPORARY(Text()), -1, -1);
        }
    }
    for (int j = 0; j < extra_command_count; j++) {
        command_texts(j, &g_builder_building_name_text, &g_builder_building_cost_text);
        add_item(&g_builder_building_name_text, &g_builder_building_cost_text, TEMPORARY(Text()),
                 TEMPORARY(Text()), -1, -1);
    }
    finish_filling();
}

float BuilderPage::own_turning_speed(int)
{
    return g_buildable_turning_speed;
}

const MeshPose *BuilderPage::own_get_item_meshes(int index, Mesh **meshes)
{
    if (index < building_ids.count)
        return entry_meshes(building_ids.elements[index], meshes, 1);
    if (index < extra_command_count + building_ids.count) {
        const MeshPose *look = 0;
        command_meshes(index - building_ids.count, meshes, &look);
        return look;
    }
    return 0;
}

void BuilderPage::command_meshes(int index, Mesh **meshes, const MeshPose **look)
{
    int n = -1;
    int i;
    for (i = 0; i < 8; i++) {
        if (extra_commands & 1 << i)
            n++;
        if (n == index)
            break;
    }
    if (i < 8) {
        ParameterValue *values = values_of(g_parameters.special_entry_id(8));
        if (values[i].text)
            set_mesh(meshes[0], load_mesh(values[i].text));
        for (int j = 0; j < 8; j++)
            clear_mesh(meshes[1 + j]);
        *look = (const MeshPose *)values_of((g_page_poses & 0xffff0000) +
                                            values[8 + i].word);
    } else {
        *look = 0;
        for (int j = 0; j < 9; j++)
            clear_mesh(meshes[j]);
    }
}
