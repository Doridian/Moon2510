// The game's dialogs (src/window.h's Dialog deriving), by their
// kind: 10 what a building makes, 12 the research, 14 its tree, 15 to 18
// and 23 the players' (src/allies.cpp), 19 a picture behind others, 20 the
// statistics, 22 a game saved or loaded.
//
// Each has a constructor, a function that opens it and a procedure like a
// Win32 dialog's, which gets messages by the numbers Windows has for them,
// less 0x110 for the first two: 0 a command (a the control), 1 the dialog
// made, 0x101 a key, 0x115 a list scrolled.
#ifndef E2150_DIALOG_H
#define E2150_DIALOG_H

#include <windows.h>
#include "array.h"
#include "arrays.h"
#include "pages.h"
#include "part.h"
#include "player.h"
#include "production.h"
#include "mission.h"
#include "daystats.h"
#include "research.h"
#include "script.h"
#include "views.h"

// The vtables the destructors of arrays of scripts and of queues store
class HeldArrayBase {
public:
    static const Vftable vftable;
};

// Whether the player's commands aren't taken (nobody's to give)
extern "C" int commands_are_blocked();

// Where a dialog of a size goes: the middle of the part of the screen the
// panels leave (__stdcall)
extern "C" void __stdcall middle_of_free_screen(int width, int height, POINT *out);

// What a dialog's procedure leaves to the library (__stdcall)
extern "C" int __stdcall default_dialog_procedure(Dialog *dialog, unsigned message, int id, int param);

typedef int (__stdcall *DialogProcedure)(Dialog *dialog, unsigned message, int a, int b);

// A dialog made from its resource, put in its place and shown
static __forceinline void open_dialog(Dialog *dialog, int resource,
                                      DialogProcedure procedure)
{
    dialog->make_from_resource((const char *)(size_t)resource, 0);
    dialog->set_procedure(procedure, 0, 1, 0);
    POINT place;
    middle_of_free_screen(dialog->screen_place.right - dialog->screen_place.left,
                          dialog->screen_place.bottom - dialog->screen_place.top, &place);
    dialog->move_to(place.x, place.y, -1);
    dialog->set_shown(5);
}

// An array as its constructor makes it: empty
template <class A>
static __forceinline void start_array(A &array)
{
    array.elements = 0;
    array.grow_by = 0;
    array.room = 0;
    array.count = 0;
    set_vftable(&array, &A::vftable);
}

template <class A>
static __forceinline void start_array(A &array, const Vftable *vftable)
{
    array.elements = 0;
    array.grow_by = 0;
    array.room = 0;
    array.count = 0;
    set_vftable(&array, vftable);
}

// The same with the vtable stored first, as a class's constructor has it
// for an array of its own
template <class A>
static __forceinline void start_empty(A &array, const Vftable *vftable)
{
    set_vftable(&array, vftable);
    array.elements = 0;
    array.grow_by = 0;
    array.room = 0;
    array.count = 0;
}

// And its destructor, for elements that need none
template <class A>
static __forceinline void destroy_array(A &array, const Vftable *vftable)
{
    set_vftable(&array, vftable);
    if (array.elements) {
        deallocate(array.elements);
        array.elements = 0;
    }
    set_vftable(&array, &ArrayRoot::vftable);
}

// --- the construction, the research (src/gamedialogs.cpp) --------------------

class Building;
class MapObject;

// Controls, by line and player or by place, and buttons, by column and row
typedef PageArray<Control *, WordArray> Controls;
typedef PageArray<Button *, WordArray> Buttons;
typedef PageArray<ProgressBar *, WordArray> Bars;

// A word's place in an array, or -1
static __forceinline int place_of(const NumberArray &array, int value)
{
    for (int i = 0; i < array.count; i++) {
        if (array.elements[i] == value)
            return i;
    }
    return -1;
}

// An object's place in an array, or -1
static __forceinline int place_of(const ObjectArray &array, CountedObject *object)
{
    int count = array.count;
    for (int i = 0; i < count; i++) {
        if (object == array.elements[i])
            return i;
    }
    return -1;
}

// How a picture is looked at when g_animbutton_useconsole is set
extern "C" float g_animbutton_z;
extern "C" float g_animbutton_x;
extern "C" float g_animbutton_y;
extern "C" float g_animbutton_alpha;
extern "C" float g_animbutton_beta;

// The construction and the production (0x438 bytes; kind 10)
class ConstructionDialog : public Dialog {
public:
    // Opened: what's built and changed (1) or what's made (0), and the
    // building it's for
    int open_construction(int made, MapObject *building);
    int own_class_bits();               // its kind
    static const Vftable vftable;

    ConstructionDialog *construct();    // the constructor
    ConstructionDialog *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    void destruct();                    // the destructor
    // Its places, by the scale and the looks (src/constructionmade.cpp)
    void find_places(RECT *picture, RECT *beside, RECT *parts, RECT *corner, RECT *models, int *row);
    // A picture's square in the middle of a room, and what's left and right of it
    void split_picture_room(const RECT *room, RECT *left, RECT *middle, RECT *right);
    int makes_records();                // whether it designs units
    int changes_buildings();            // whether it changes buildings
    void say_paused();                  // whether the game is paused, said or not
    void refresh();
    int own_mouse_moved(int x, int y, unsigned keys);  // its slot 20: the parts or the models
                                        // dragged with the right button
    int drag_scroll(int x, int y, unsigned keys, int parts);    // one of them
    void building_changed(Building *building, int added);
    void object_added(CountedObject *object);   // one of the part's carried_buildings or its player's
                                        // special_tab_units added
    void object_removed(CountedObject *object);  // and removed
    void building_added(Building *building);        // a building added
    __forceinline void added(Building *building)            // and inline
    {
        if (is_for_buildings == 1)
            building_changed(building, 1);
    }
    void object_changed(MapObject *object, int what);       // a building changed
    void record_added(int id);          // a production record added
    void record_changed(int id, int other, BYTE change);  // and changed
    void research_done(int item);       // a research item done
    void make_controls();               // its controls made
    void scroll_models_back(int page);  // the models scrolled back
    void scroll_models_forward(int page);  // and on
    void scroll_models_to(int model);   // or to one
    void press_change();                // the button that changes a record, or shows it
    void press_add();                   // the record chosen added to the level's
    void scroll_parts_back(int page);   // the parts scrolled back by one column, or by a page
    void scroll_parts_forward(int page);  // and on
    void scroll_parts_to(int part);     // or to one
    void press_part(int button, int next);      // a part's button pressed; next: and the
                                        // next kind of parts shown
    void check_design_changed();        // whether the design can be added or changed, its
                                        // name or its script edited
    void press_model(int button, int same, int keep);  // a model's
    // A part shown: its column and row, its name, its cost, its meshes
    void show_part(int column, unsigned row, WideText *name, WideText *cost,
                   Mesh **meshes, const MeshPose *look);
    void refresh_model(MapObject *object);
    void make_kind_button(int index, WideText *name, int kind);       // a kind of parts' button
    void choose_part(int part);         // a part chosen
    void take_part_out();               // and taken out
    void design_changed(int kind, int places, int dropped);  // the design changed at a kind of parts
    void show_design(int picture);      // the design shown
    void show_unit_design(MapObject *object);
    int is_same_make(MapObject *first, MapObject *second);      // whether two units are of the
                                        // same make: their chassis and what they carry
    void mark_same_make(MapObject *object);     // the units of the same make as one marked
    void show_record(int id);           // a record shown
    void choose_record_in_pages(int id);  // and chosen in its page
    void start_empty_design();          // a design from nothing
    __forceinline void start_design();  // and inline
    void add_design_to_records();       // the design added to the records
    void show_page_of_record(ProductionRecord *record);  // the page a record is on shown
    void change_record_to_design();     // the record chosen changed to the design
    void change_unit_to_design();       // the unit changed to it
    void show_models_from(int model);   // the models shown from one
    void list_models_again(int keep);   // the models listed again, and the marked ones kept
    void close_model_controls();         // their controls closed
    void list_part_kinds(const VehicleDesign *design);  // the kinds of parts a design has
    void show_parts();                  // the parts of the kind chosen shown
    // A model shown: its name, its number, the part it is of, whether it lacks two
    // things, what field_4 keeps, whether it is being changed, its bars and its meshes
    void show_model(int index, WideText *name, int number, int base, int no_power, int disabled,
                    unsigned kept, int changed, int hp, int shield, Mesh **meshes,
                    const MeshPose *look);
    void show_parts_from(int column);   // from a column
    int button_of_part(int part);       // the button a part is on, or -1
    void list_scripts(GUID script);     // the scripts it can be given listed, one chosen
    void clear_design_shown();          // emptied
    void close_part_controls();         // its parts' controls closed
    void show_design_picture(const VehicleDesign *design); // a design's picture
    // Its bars and texts: hit points and shields, and what its equipment adds up to
    void show_protection_text(int shown, int hit_points, int shield, int armour, int speed);
    void show_weapon_text(int shown, int damage, int range, int to_air, int ammunition, int mines);
    void show_cost(int shown, int cost);        // the cost shown, or not
    void show_time(int shown, int time);        // and the time
    void refresh_change_buttons();      // the buttons that add and change
    void enable_parts_back(int on);     // the buttons that scroll: the parts back,
    void enable_parts_forward(int on);  // and on,
    void refresh_parts_scrolling();     // both as what's shown has them;
    void enable_models_back(int on);    // the models back,
    void enable_models_forward(int on);  // and on,
    void refresh_models_scrolling();    // both
    int change_cost();                  // the cost
    // A record's cost and time and its unit's first values; what a unit repairs
    void get_record_values(ProductionRecord *record, int *cost, int *time, int *a, int *b, int *c, int *d);
    int repair_rate(const ParameterValue *values);
    void list_parts_of_kind(int kind);  // the parts of a kind listed
    int chosen_part_of_kind(int kind);  // the one chosen, by its place in the list

    // A button by its id, enabled or not, or hidden instead
    __forceinline void set_button(int id, int on)
    {
        Control *button = (Control *)control(id);
        if (button) {
            if (hides_scroll_buttons)
                button->set_shown(on ? 5 : 0);
            else
                button->enable(on);
        }
    }

    // The page of the record chosen shown
    __forceinline void show_chosen_page()
    {
        if (kind_tabs->page_index != -1 && kind_tabs->page_index != record_page) {
            ((ItemPage *)kind_tabs->current())->keep_tips_shown(1, 0);
            if (kind_tabs->page(record_page))
                ((ItemPage *)kind_tabs->page(record_page))->keep_tips_shown(0, 1);
        }
        kind_tabs->show_page(record_page);
    }

    // Whether a model is one of those shown
    __forceinline int model_shown(int model)
    {
        return model >= first_model && model < models_across + first_model;
    }

    // The ones of the same make as the model chosen shown pressed, or not
    __forceinline void press_same(int pressed);

    // The model chosen and those shown pressed
    __forceinline void press_models()
    {
        if (chosen_model != -1 && model_shown(chosen_model))
            model_button_list.elements[chosen_model - first_model]->set_checked(1);
        press_same(1);
    }

    // The buttons that scroll the models, as what's shown has them (refresh_models_scrolling
    // inline)
    __forceinline void model_buttons();

    // A tab's page shown: the one before it told, and it
    __forceinline void show_page(int index)
    {
        if (kind_tabs->page_index != -1 && kind_tabs->page_index != index) {
            ((ItemPage *)kind_tabs->current())->keep_tips_shown(1, 0);
            if (kind_tabs->page(index))
                ((ItemPage *)kind_tabs->page(index))->keep_tips_shown(0, 1);
        }
        kind_tabs->show_page(index);
    }

    // The button of a kind of parts pressed, the one before it not, and its
    // parts shown
    __forceinline void choose_kind(int kind)
    {
        if (chosen_part_kind != -1) {
            kind_buttons.elements[chosen_part_kind]->set_checked(0);
            chosen_part_kind = -1;
        }
        chosen_part_kind = place_of(part_kinds, kind);
        if (chosen_part_kind != -1) {
            kind_buttons.elements[chosen_part_kind]->set_checked(1);
            show_parts();
        } else
            close_part_controls();
    }

    // A unit's state shown, or none
    __forceinline void show_state(int shown, const WideText &text)
    {
        Control *control = (Control *)this->control(0x6028);
        if (control) {
            if (shown) {
                control->set_shown(5);
                control->set_text(&text);
            } else
                control->set_shown(0);
        }
    }

    // How many columns the parts take, two to each
    __forceinline int columns()
    {
        int count = parts.count / 2;
        if (parts.count % 2)
            count++;
        return count;
    }

    // The button of the part chosen shown pressed
    __forceinline void press_chosen()
    {
        if (chosen_part != -1) {
            int button = button_of_part(chosen_part);
            if (button != -1)
                part_buttons.elements[button]->set_checked(1);
        }
    }

    int is_for_buildings;               // 1: it changes the weapons of buildings, 0: it designs units
    int shown_source;                   // what it shows; 1: a unit there is
    int paused_game;                    // whether it paused the game
    int changes_record;                 // 1: a record there is, +0xa0's, is changed
    int changed_record_id;              // its id, or -1
    VehicleDesign original_design;      // its design as it was
    ProductionRecord changed_object_record;  // the record of the unit or building it changes, as it is
    int shown_money;                    // the money shown
    int chosen_record_id;               // the record chosen, by its id, or -1
    IdArray scripts;                    // the scripts it can be given, by the list's lines
    int script_unit_kind;               // the kind of unit they're for, and its weapon's
    int script_has_weapon;
    int script_flies;
    int chosen_part_kind;               // the kind of parts chosen, by its place in +0x19c
    int chosen_model;                   // the model chosen, or the record by its line, or -1
    int record_page;                    // the page the record is on, or -1
    int chosen_part;                    // the part chosen, by its place in +0x220
    NumberArray part_kinds;             // the kinds of parts: -2 the chassis, -1 and 0 to 3 more
    VehicleDesign shown_design;         // the design shown
    NumberArray parts;                  // the parts of the kind chosen
    NumberArray part_costs;
    int can_add;                        // it can be added to the records,
    int can_change;                     // or take the place of the one chosen
    int hides_scroll_buttons;           // 1: a button that can't scroll is hidden, not
                                        // disabled
    int parts_have_tips;                // 1: the parts have tips, not texts under them
    int shows_hit_points;               // the models have a bar of hit points,
    int shows_shields;                  // and one of shields
    int first_model;                    // the first model shown
    int first_part_column;              // the first column of parts shown
    int part_height;                    // how high a row of parts is
    int model_width;                    // how wide a model is
    int part_width;                     // how wide a part is
    int models_across;                  // how many models are shown
    int part_columns;                   // how many columns of parts
    RECT kinds_place;                   // where the kinds of parts are
    RECT parts_place;                   // where the parts are
    RECT models_place;                  // and the models
    Control *money_text;                // the money's text
    TabControl *kind_tabs;              // the tabs of what can be made
    MeshButton *design_picture;         // the picture of the design
    Control *add_button;                // the buttons that add it to the records
    Control *change_button;             // and that change one, or the only one shown
    Control *protection_text;           // the hit points' and the like's text (show_protection_text)
    Control *weapon_text;               // and the weapons' (show_weapon_text)
    Control *cost_text;                 // the cost's text
    Control *time_text;                 // the time's
    Tips kind_tips;                     // the kinds of parts' tips
    Buttons kind_buttons;               // the buttons of the kinds of parts
    Buttons part_buttons;               // of the parts
    Tips part_tips;           // the parts' tips
    Controls part_name_texts;
    Controls part_cost_texts;
    Buttons model_button_list;          // the models' buttons
    Tips model_tips;                    // their tips
    Controls model_name_texts;          // and the controls with them
    Controls model_number_texts;
    Controls model_condition_texts;
    Controls model_state_texts;         // their states' texts
    Bars model_hit_point_bars;          // their bars of hit points
    Bars model_lone_hit_point_bars;
    Bars model_shield_bars;             // and of shields
    int right_button_down;              // 1 while the right button is down,
    int is_dragging;                    // and once it has moved far enough
    int press_x;                        // where the mouse was
    int press_y;
    PageArray<int, NumberArray> shown_hit_points;  // the models' hit points, as shown
    PageArray<int, NumberArray> shown_shields;  // and their shields
    int production_waits;               // whether the player's production waits, as shown
};

// The dialog's own, kept while it's open: the ones of the same make as the one
// it changes, and the building's units
extern "C" ObjectArray g_dialog_objects;
extern "C" ObjectArray g_models_shown;

__forceinline void ConstructionDialog::press_same(int pressed)
{
    for (int i = 0; i < g_dialog_objects.count; i++) {
        CountedObject *object = g_dialog_objects.elements[i];
        int model = place_of(g_models_shown, object);
        if (model != -1 && model_shown(model) && model - first_model < model_button_list.count)
            model_button_list.elements[model - first_model]->set_checked(pressed);
    }
}

__forceinline void ConstructionDialog::model_buttons()
{
    if (g_models_shown.count <= models_across) {
        enable_models_back(0);
        enable_models_forward(0);
        return;
    }
    if (first_model > 0)
        set_button(0x6039, 1);
    else
        set_button(0x6039, 0);
    if (g_models_shown.count - first_model <= models_across)
        set_button(0x603a, 0);
    else
        set_button(0x603a, 1);
}

// Its tabs' pages (0x274 bytes; kind 11), of the production's records
class ProductionItemPage : public ItemPage {
public:
    static const Vftable vftable;

    ProductionItemPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_production_page(TabControl *tabs, int index, unsigned kinds);  // made
    int own_class_bits();               // its kind
    void refill();                      // filled again
    int own_has_third_text();           // slot 57: whether there's a line in their tips
    int own_item_pressed(int index, int twice);  // slot 64: a record chosen
    float own_turning_speed(int index);          // slot 66
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // slot 67
    int record_at(int index);           // a record's id, or -1

    // An item's button pressed, or not
    __forceinline void press_item(int item, int pressed)
    {
        if (item < pressed_marks.count) {
            pressed_marks.elements[item] = pressed;
            if (shown(item))
                item_buttons.elements[item - first_item]->set_checked(pressed);
        }
    }

    // Shown from an item on, but for the arrows
    __forceinline void start_from(int first)
    {
        if (item_count - first <= items_shown) {
            first_item = item_count - items_shown;
            if (first_item < 0)
                first_item = 0;
        } else
            first_item = first;
        if (item_count > items_shown)
            show_from_first();
    }
    // The arrows (ItemPage::refresh_arrows inline), each by a call
    __forceinline void arrow_forward()
    {
        if (item_count - first_item <= items_shown)
            enable_forward_called(0);
        else
            enable_forward_called(1);
    }
    __forceinline void arrows()
    {
        if (item_count <= items_shown) {
            enable_back_called(0);
            enable_forward_called(0);
        } else {
            if (first_item > 0)
                enable_back_called(1);
            else
                enable_back_called(0);
            arrow_forward();
        }
    }

    unsigned record_kinds;              // the records it has, by their +0xc's bits
    PageArray<int, NumberArrayBase> record_ids;  // their ids
};

// A line of a lab's page (0x38 bytes): an item and what's done with it. One
// on the stack gets the original's vtable, not a table of ours.
class __declspec(novtable) LabLine {
public:
    LabLine()
    {
        place.left = 0;
        place.top = 0;
        place.right = 0;
        place.bottom = 0;
        set_vftable(this, &vftable);
    }
    ~LabLine() { set_vftable(this, &vftable); }

    virtual LabLine *deleting_destructor(unsigned flags);         // the deleting destructor

    static const Vftable vftable;

    // Its controls made; its tip, or 0
    ControlTip *make_line(Dialog *window, const RECT *where, int tips, int numbers,
                          int number, int item, const ResearchQueueEntry *entry);
    void close_line(Dialog *window);            // and closed
    // Brought up to date: its new tip, or 0
    ControlTip *refresh_line(Dialog *window, int tips, int numbers, int item,
                             const ResearchQueueEntry *entry);

    RECT place;                         // where it is
    int item;                           // the item
    int line_number;                    // its number: its controls' ids are from it
    int is_queued;                      // whether it's in the queue; if so, as last shown:
    int money_left;                     // what's left to pay,
    int ticks_left;                     // the time left,
    int ticks_whole;                    // and all of it,
    int shown_time;                     // the time as its text has it
    int queue_state;                    // the byte of the queue's entry's +4
    int queue_place;                    // its number in the queue, or -1
};

// Such lines, an array (0x14 bytes)
class LabLineArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual LabLineArray *deleting_destructor(unsigned flags);    // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    // MFC's Add, inline
    __forceinline void add(const LabLine &line)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = line;
    }

    LabLine *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// An item's entry in a queue, or -1 (__stdcall)
extern "C" int __stdcall find_in_queue(int item, const ResearchQueue *queue);

// A lab's page (0x128 bytes; kind 13)
class LabPage : public InnerDialog {
public:
    static const Vftable vftable;

    LabPage *construct();               // the constructor
    LabPage *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int make_lab_page(TabControl *tabs, int index, int kind);       // made, for a kind of items
    void make_scroll_buttons();         // its buttons that scroll made
    int own_class_bits();               // its kind
    int page_told(unsigned message, int id, int where);     // what the dialog's procedure
                                        // gives it
    int own_mouse_moved(int x, int y, unsigned keys);  // its slot 20: dragged with the right
                                        // button
    void close_tips();                  // its tips closed and let go of
    void set_tips_on(int on);           // and shown when the mouse is over, or not
    void scroll_down(int page);         // scrolled down by a row, or by a page
    void enable_up(int on);             // the button up, enabled or not
    void enable_down(int on);           // and down
    void refresh_scroll_buttons();      // both, as the lines shown have it
    void start_item(int line);          // the item of a line started,
    void give_up_item(int line);        // given up,
    void hold_item(int line);           // or held, or let go on
    void refresh(int all);              // brought up to date
    void show_lines_from(int first);    // its lines shown from one
    void list_items(NumberArray *items, ResearchQueue *queue, int changed);
                                        // where they aren't the same
    void items_of_kind(NumberArray *out, int kind);      // the items of a kind that can be
                                        // researched
    void queue_of_kind(ResearchQueue *out, int kind);    // and the queue's
    // An item's entry, or -1: find_in_queue, inline
    __forceinline int find(int item, const ResearchQueue *queue)
    {
        for (int i = 0; i < queue->count; i++) {
            if (item == queue->elements[i].item_index)
                return i;
        }
        return -1;
    }
    __forceinline const ResearchQueueEntry *entry(int item, const ResearchQueue *queue)
    {
        int at = find(item, queue);
        return at == -1 ? 0 : &queue->elements[at];
    }

    // set_tips_on, inline: its tips shown when the mouse is over them, or not
    __forceinline void show_tips(int on)
    {
        tips_are_on = on;
        if (has_tips) {
            int count = tips.count;
            for (int i = 0; i < count; i++) {
                ControlTip *tip = tips.elements[i];
                if (tip)
                    tip->set_on(on);
            }
        }
    }

    // A button that can't scroll is hidden or disabled
    __forceinline void up(int on)
    {
        if (hides_scroll_buttons)
            up_button->set_shown(on ? 5 : 0);
        else
            up_button->enable(on);
    }
    __forceinline void down(int on)
    {
        if (hides_scroll_buttons)
            down_button->set_shown(on ? 5 : 0);
        else
            down_button->enable(on);
    }
    // refresh_scroll_buttons, inline
    __forceinline void set_buttons()
    {
        if (items.count <= rows_shown * 2) {
            up(0);
            down(0);
        } else {
            if (first_line > 0)
                up(1);
            else
                up(0);
            if (last_line < items.count - 1)
                down(1);
            else
                down(0);
        }
    }

    int tips_are_on;
    Control *up_button;                 // the buttons that scroll it: up
    Control *down_button;               // and down
    int line_width;                     // how wide a line is
    int line_height;                    // and how high
    int rows_shown;                     // how many rows are shown, of two lines each
    int first_line;                     // the first line shown
    int last_line;                      // and the last
    LabLineArray lines;                 // the lines
    int has_tips;                       // whether it has tips (g_research_tips_shown at first)
    Tips tips;                          // the tips
    int hides_scroll_buttons;           // 1: a button that can't scroll is hidden (g_hide_unusable_arrows)
    int shows_research_numbers;         // whether the research numbers are shown (g_research_numbers_shown at
                                        // first)
    int right_button_down;              // 1 while the right button is down,
    int is_dragging;                    // and once it has moved far enough
    int press_x;                        // where the mouse was
    int press_y;
    int item_kind;                      // which of the four kinds of items it has
    NumberArray items;                  // the items
    ResearchQueue queue;                // and the queue's entries of the kind
    int margin;                         // 4 of the screen's 640ths
};

// The researches (0xa4 bytes; kind 12)
class ResearchesDialog : public Dialog {
public:
    static const Vftable vftable;

    ResearchesDialog *construct();      // the constructor
    ResearchesDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int open_researches(int paused, int page, int item);  // opened; paused: the game was already
    int own_class_bits();               // its kind
    void say_paused();                  // whether the game is paused, said or not
    int take_paused();                  // paused_game, which is then 0
    int take_first_item();              // first_item, which is then 0
    int own_mouse_moved(int x, int y, unsigned keys);  // its slot 20: the page's first
    void labs_changed();                // the player's labs changed: its pages told
    void refresh();                     // its money and its pages brought up to date

    TabControl *tabs;                   // the tabs
    int shown_money;                    // the money shown
    Control *money_text;                // the text it's in
    int paused_game;
    int first_item;
    int research_stopped;               // whether the researches are stopped, as shown
};

// A research item's place in the tree (0x44 bytes)
class ResearchNode;

// Such places, an array (0x14 bytes)
class ResearchNodeArray {
public:
    typedef ResearchNode *Element;

    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual ResearchNodeArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    ResearchNode **elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

class ResearchNode {
public:
    void destruct();                    // the destructor, the ones under it let go of too

    // As it's made
    __forceinline void start()
    {
        start_empty(children, &ResearchNodeArray::vftable);
        is_done = 0;
        money_left = 0;
        time_left = 0;
        parent_node = 0;
        needs_drawing = 0;
        item = -1;
        queue_state = -1;
        queue_place = -1;
        row = -1;
        column = -1;
        shown_row = -1;
        shown_column = -1;
    }

    int item;                           // the research item, by its index
    int is_done;                        // 1 once it's done
    int money_left;                     // what's left to pay for it: its own and the one's
                                        // above it that isn't done
    int time_left;                      // and the time it takes, likewise
    int queue_state;                    // the queue's entry's +4, or -1 out of the queue
    int queue_place;                    // and its number there, or -1
    ResearchNode *parent_node;          // the one above it
    ResearchNodeArray children;         // the ones under it
    int column;                         // its column
    int row;                            // and its row
    int shown_column;                   // the same from the first shown, or -1
    int shown_row;
    int needs_drawing;                  // 1: to be drawn again
};

// What the two maps below have inline, MFC's CMap's: their keys are words,
// whose hash is the word / 16
template <class M>
static __forceinline typename M::Entry *map_find(M &map, unsigned key)
{
    if (map.buckets) {
        for (typename M::Entry *entry = map.buckets[(key >> 4) % map.bucket_count]; entry;
             entry = entry->next) {
            if (entry->key == key)
                return entry;
        }
    }
    return 0;
}

// NewAssoc, which the executable has at new_entry too
template <class M>
static __forceinline typename M::Entry *map_new(M &map)
{
    if (!map.free_entries) {
        BlockLink *block = add_pool_block(&map.blocks, map.block_size, sizeof(typename M::Entry));
        typename M::Entry *entry = (typename M::Entry *)(block + 1) + map.block_size - 1;
        for (int i = map.block_size - 1; i >= 0; i--, entry--) {
            entry->next = map.free_entries;
            map.free_entries = entry;
        }
    }
    typename M::Entry *entry = map.free_entries;
    map.free_entries = entry->next;
    map.count++;
    entry->key = 0;
    entry->value = 0;
    return entry;
}

// operator []: an entry made if there's none; the new one from new_entry, or
// made inline
template <class M>
static __forceinline typename M::Entry *map_at(M &map, unsigned key, int called)
{
    unsigned size = map.bucket_count;
    unsigned hash = (key >> 4) % size;
    typename M::Entry *entry = 0;
    if (map.buckets) {
        for (entry = map.buckets[hash]; entry; entry = entry->next) {
            if (entry->key == key)
                break;
        }
    }
    if (!entry) {
        if (!map.buckets) {
            map.buckets = (typename M::Entry **)allocate_cleared(size * sizeof(typename M::Entry *));
            memset(map.buckets, 0, size * sizeof(typename M::Entry *));
            map.bucket_count = size;
        }
        entry = called ? map.new_entry() : map_new(map);
        entry->hash = hash;
        entry->key = key;
        entry->next = map.buckets[hash];
        map.buckets[hash] = entry;
    }
    return entry;
}

// RemoveAll
template <class M>
static __forceinline void map_empty(M &map)
{
    if (map.buckets) {
        for (unsigned i = 0; i < map.bucket_count; i++) {
            for (typename M::Entry *entry = map.buckets[i]; entry; entry = entry->next)
                ;
        }
        deallocate(map.buckets);
    }
    map.buckets = 0;
    map.count = 0;
    map.free_entries = 0;
    map.blocks->free_chain();
    map.blocks = 0;
}

// RemoveKey
template <class M>
static __forceinline void map_remove(M &map, unsigned key)
{
    if (!map.buckets)
        return;
    typename M::Entry **previous = &map.buckets[(key >> 4) % map.bucket_count];
    for (typename M::Entry *entry = *previous; entry; entry = entry->next) {
        if (entry->key == key) {
            *previous = entry->next;
            entry->next = map.free_entries;
            map.free_entries = entry;
            if (--map.count == 0)
                map_empty(map);
            return;
        }
        previous = &entry->next;
    }
}

// The constructor
template <class M>
static __forceinline void start_map(M &map)
{
    set_vftable(&map, &M::vftable);
    map.buckets = 0;
    map.bucket_count = 17;
    map.count = 0;
    map.free_entries = 0;
    map.blocks = 0;
    map.block_size = 10;
}

// Where places are while the tree is laid out, by row << 16 and column (0x1c
// bytes; an MFC CMap)
class PlaceTable {
public:
    static const Vftable vftable;

    PlaceTable *deleting_destructor(unsigned flags);      // the deleting destructor, slot 3

    struct Entry {
        Entry *next;                    // the next in its chain
        unsigned hash;                  // its hash
        unsigned key;                   // the row and the column
        int value;                      // 1
    };

    Entry *new_entry();                 // NewAssoc

    const Vftable *field_0;             // the vtable
    Entry **buckets;                    // the chains
    unsigned bucket_count;              // how many
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // entries to a block
};

// The places by their items (0x1c bytes; an MFC CMap)
class ItemPlaceTable {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual ItemPlaceTable *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    struct Entry {
        Entry *next;                    // the next in its chain
        unsigned hash;                  // its hash
        unsigned key;                   // the item
        ResearchNode *value;
    };

    Entry *new_entry();                 // NewAssoc

    Entry **buckets;                    // the chains
    unsigned bucket_count;              // how many
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // entries to a block
};

// A place's tip (0x84 bytes): its text is made again when it's about to be
// seen
class PlaceTip : public ControlTip {
public:
    static const Vftable vftable;

    PlaceTip *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int show_tip(DWORD ticks);          // slot 38: its text made again when the place's changed

    ResearchNode *node;                 // the place
};

// The research tree (kind 14)
class ResearchTree : public Dialog {
public:
    static const Vftable vftable;

    ResearchTree *construct();          // the constructor
    ResearchTree *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int open_tree(int paused, int page, int item);      // opened, the same
    void destruct();                    // the destructor
    int own_class_bits();               // its kind
    void refresh_scroll_buttons();      // its scrolling buttons, enabled or not
    int own_mouse_moved(int x, int y, unsigned keys);  // its slot 20: dragged with the right
                                        // button
    void scroll_right(int page);        // scrolled to the right by one, or by a page
    void scroll_down(int page);         // and down
    void refresh();                     // the money brought up to date, and the queue
    void say_paused();                  // whether the game is paused, said or not
    int take_paused();                  // paused_game, which is then 0
    int take_first_item();              // first_item, which is then 0
    void set_first_shown(int column, int row);  // the first shown set
    void place_node(ResearchNode *place, int hidden);       // a place put where it goes, and
                                        // the ones under it
    void draw_node(ResearchNode *place, int column, int row);       // drawn
    void make_node_tip(ResearchNode *place, int column, int row);   // its tip made
    void draw_node_lines(ResearchNode *place, const RECT *where, int column, int row);  // its lines
    // A line, upright or level, between two points. Where a thick one meets it: 1 at its left,
    // 2 at its top, 4 at its bottom
    void draw_line(int left, int top, int right, int bottom, unsigned ends);
    void clear_tree();                  // emptied
    __forceinline int last_row(ResearchNode *place);
    int last_row_under(ResearchNode *place);    // the last row it or one under it is in
    void research_done(unsigned item);  // a research item done
    void lay_out_tree();                // laid out: every item's place made
    // An item's place made, and those of the ones that need it under it
    ResearchNode *make_node(ResearchNode *above, int item, PlayerPart *part, int race,
                            SortedNumberArray *hidden, SortedNumberArray *items,
                            ResearchQueue *queue, int column, int row, int *columns,
                            int *rows);
    void mark_places(ResearchNode *place, PlaceTable *taken); // where it and the ones
                                        // under it are, marked
    void move_up_to(ResearchNode *place, int first, PlaceTable *taken);         // moved up as
                                        // far as there's room, down to a row
    int move_up(ResearchNode *place, int by, PlaceTable *taken);            // moved up by some
                                        // rows, or 0 if there's no room
    void move_down(ResearchNode *place, int by, PlaceTable *taken); // and down again
    void refresh_queue_called();        // refresh_queue
    void refresh_queue();               // the queue brought up to date
    void mark_queue_changes(ResearchQueue *queue);  // where its entries aren't the same
    // A place and the ones under it: done or not, the cost, the time and the queue
    void refresh_node(ResearchNode *place, PlayerPart *part, SortedNumberArray *items,
                      ResearchQueue *queue);

    // Emptied and filled again from a column and a row
    __forceinline void scroll(int column, int row)
    {
        clear_tree();
        first_column = column;
        first_row = row;
        put();
        refresh_scroll_buttons();
    }
    __forceinline void put()
    {
        for (int i = 0; i < root_nodes.count; i++)
            place_node(root_nodes.elements[i], 0);
    }

    // A button, 0 past the end
    __forceinline Button *button(int column, int row)
    {
        int index = row * columns_shown + column;
        return index < node_buttons.count ? node_buttons.elements[index] : 0;
    }

    ResearchNodeArray root_nodes;       // the places that have none above them
    ItemPlaceTable nodes_by_item;       // all of them, by their items
    ResearchQueue shown_queue;          // the queue shown
    int columns;                        // how many columns there are
    int rows;                           // and rows
    int first_item;
    int paused_game;
    int shown_money;                    // the money shown
    int tree_left;                      // where the places go
    int tree_top;
    int tree_right;
    int tree_bottom;
    int columns_shown;                  // how many columns are shown
    int rows_shown;                     // and rows
    int node_size;                      // how large one is
    int first_column;                   // the first column shown
    int first_row;                      // and row
    int hides_scroll_buttons;           // 1: a button that can't scroll is hidden, not
                                        // disabled (g_hide_unusable_arrows)
    Control *money_text;                // the money's text
    Control *right_button;              // the buttons that scroll it: right,
    Control *left_button;               // left,
    Control *down_button;               // down
    Control *up_button;                 // and up
    Buttons node_buttons;               // the buttons
    ResearchNodeArray shown_nodes;      // the places they show,
    Controls queue_numbers;             // their numbers in the queue
    Tips node_tips;           // and their tips
    Controls node_lines;                // the lines between them
    int right_button_down;              // 1 while the right button is down,
    int is_dragging;                    // and once it has moved far enough
    int press_x;                        // where the mouse was
    int press_y;
    int research_stopped;               // whether the researches are stopped, as shown
};

// --- the players' dialogs (src/allies.cpp) -----------------------------------

// A player chosen for what's selected (0xa4 bytes; kind 15; resource 0x92)
class PlayerChoiceDialog : public Dialog {
public:
    static const Vftable vftable;

    PlayerChoiceDialog *construct();    // the constructor
    PlayerChoiceDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int open_player_choice();           // opened
    int own_class_bits();               // its kind
    void fill_player_list();            // the list filled

    NumberArray player_numbers;         // the players' numbers, by the list's entries
};

// The alliances (0xf8 bytes; kind 16; resource 0x96)
class AlliancesDialog : public Dialog {
public:
    static const Vftable vftable;

    AlliancesDialog *construct();       // the constructor
    AlliancesDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int open_alliances();               // opened
    int own_class_bits();               // its kind
    void refresh();                     // brought up to date
    void fill_lists();                  // filled
    void scroll_with_names();           // the first list scrolled, the others with it
    void scroll_with_races();           // the second
    void scroll_with_states();          // and the third
    void add_button(const WideText *text, int what); // a button given
    void give(const WideText *text, int what);                // the same, inline
    void set_buttons_for(int state);    // the buttons for a player
    void offer_alliance();              // an alliance offered to the player selected,
    void make_neutral();                // made neutral
    void make_enemy();                  // or an enemy

    ListControl *name_list;             // the lists: names,
    ListControl *race_list;             // races
    ListControl *state_list;            // and what each is to the player
    Control *action_buttons[4];         // the buttons
    int button_actions[4];              // what each does: 1 an alliance offered, 2 neutral,
                                        // 3 an enemy, 4 the dialog closed; 0 nothing
    NumberArray listed_players;         // the players, by entry: their numbers,
    NumberArray listed_colours;         // the names' colours less 1
    NumberArray listed_states;          // and what they were to the player: 0 offered an
                                        // alliance, 1 an ally, 2 an enemy, 3 neutral
};

// An alliance another player offers (0x94 bytes; kind 17; resource 0x97)
class AllianceOfferDialog : public Dialog {
public:
    static const Vftable vftable;

    AllianceOfferDialog *construct();   // the constructor
    AllianceOfferDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int open_offer(int player);         // opened
    int own_class_bits();               // its kind
    void show_question();               // the question's text
    int get_offering_player();          // offering_player

    int offering_player;                // the player who offers it
};

// Units or money given to an ally (0xb8 bytes; kind 18; resource 0x98)
class GiftDialog : public Dialog {
public:
    static const Vftable vftable;

    GiftDialog *construct();            // the constructor
    GiftDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int get_is_money();                 // is_money
    int open_gift(int money);           // opened
    int own_class_bits();               // its kind
    void refresh();                     // the lists filled again if the allies have changed
    void set_controls();                // its controls set
    void fill_lists();                  // the lists filled

    int is_money;                       // 1 for money
    NumberArray ally_numbers;           // the allies' numbers, by entry
    WORD listed_allies;                 // the allies when the lists were filled, by bit
    BYTE unknown_aa[2];
    ListControl *name_list;             // the lists: names
    ListControl *race_list;             // and races
    Control *amount_button;             // the button of the amount
};

// A script chosen for what's selected (0xa8 bytes; kind 23; resource 0x9f)
class ScriptChoiceDialog : public Dialog {
public:
    static const Vftable vftable;

    ScriptChoiceDialog *construct();    // the constructor
    ScriptChoiceDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int open_script_choice();           // opened
    int own_class_bits();               // its kind
    void fill_script_list();            // the list filled

    IdArray scripts;                    // the scripts, by entry
    int present_entry;                  // the entry the units have now: -1 none, -2 they
                                        // differ
};

// --- the statistics (src/statistics.cpp) --------------------------------------

// PartStatisticsArrayBase (src/daystats.h) that sorts itself (0x18 bytes), and the base
// whose vtable it has while it is made
class PartStatisticsArrayRoot { public: static const Vftable vftable; };
class SortedStatistics : public PartStatisticsArrayBase {
public:
    static const Vftable vftable;

    typedef int (__stdcall *Compare)(const PartStatistics *a, const PartStatistics *b);

    SortedStatistics *construct(Compare compare);       // the constructor
    void sort_range(int first, int last);       // sorted, the last element with -1

    Compare compare;                    // the higher score first (has_higher_score)
};

// A line of a page (0x58 bytes): a number of each player's
struct GraphLine {
    WideText text;                        // its text
    int is_shown;                       // 1 if it's shown
    unsigned line_bits;                 // bits; 0 and 1: a bar shows it, 2: a number,
                                        // 4: the bar's whole is another line's
    int number_kind;                    // -1 at first
    int group_columns;
    int whole_line;                     // that line
    int statistics_index;               // the player whose picture it has, by its index in the
                                        // statistics' elements, or -1
    NumberArray numbers;                // by the player: the numbers,
    NumberArray grown_numbers;          // how much of them is shown yet,
    NumberArray grown_shares;           // and how much of the bar, in hundredths

    __forceinline void destruct();      // the destructor, inline
    void release_called();              // and out of line
};

// A page's lines, an array (0x14 bytes)
class GraphLineArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual GraphLineArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    GraphLine *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A page of the statistics (0x110 bytes; kind 21)
class StatisticsPage : public InnerDialog {
public:
    static const Vftable vftable;

    StatisticsPage *construct(SortedStatistics *parts);     // the constructor
    StatisticsPage *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int make_statistics_page(TabControl *tabs, int index, int kind);  // made, a page of the tabs
    void find_line_places(int *top, int *height);  // where its first line is, and how high each
    void make_lines();                  // its names, its texts and its bars made
    int own_class_bits();               // its kind
    int page_told(unsigned message, int id, int param);  // a message: whether it's done with
    void grow_numbers();                // the time passed, the numbers grown
    int number_of(int part, int what);          // a number of a part's
    void grow_to(int percent);          // the numbers grown to so much of the greatest
    void clear_numbers();               // and back to 0

    // The numbers from 0 again, growing or not
    __forceinline void restart(int growing)
    {
        is_growing = growing;
        growing_start = 0;
    }

    int page_kind;                      // which page: 0 the summary, 1 the money, 2 the units,
                                        // 3 and 4 who destroyed whose units and buildings
    SortedStatistics *statistics;       // the parts
    GraphLineArray graph_lines;         // the lines
    NumberArray sums;
    NumberArray greatest_numbers;       // the greatest number of each line that's shown
    int narrow_columns;                 // 1 if its columns are no wider than they need
    Controls texts;      // the texts
    Controls bars;       // and the bars
    int is_growing;                     // 1 while the numbers grow
    __int64 growing_start;              // the clock when they began to, 0 at first
};

// A player's picture shown in a window (__stdcall; src/statisticspages.cpp)
extern "C" void __stdcall show_player_picture(const PartStatistics *part, Dialog *window,
                                              const RECT *where);

// The statistics (0xb0 bytes; kind 20)
class StatisticsDialog : public Dialog {
public:
    static const Vftable vftable;

    __forceinline StatisticsDialog *construct();    // the constructor
    StatisticsDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_class_bits();               // its kind
    void make_controls();               // its button, its tabs and its pages made
    void show_player_names();           // and the players' names

    BackgroundWindow *background;       // the picture behind, held
    TabControl *tabs;                   // the tabs
    SortedStatistics statistics;        // the parts
};

// --- a campaign chosen (src/campaignpage.cpp) --------------------------------

// The campaigns of a kind to choose from (0xd8 bytes; kind 24; resources 0xa5 and 0x3cae
// with descriptions)
class CampaignsDialog : public Dialog {
public:
    static const Vftable vftable;

    CampaignsDialog *construct();       // the constructor
    CampaignsDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_class_bits();               // its kind
    void fill_campaigns();              // its title and its list filled

    BackgroundWindow *background;       // the picture behind, held
    int shows_campaigns;                // 1 the campaigns, 0 the tutorials
    ByteTextArrayBase file_names;       // their files,
    WideTextList titles;                // their titles
    WideTextList descriptions;          // and their descriptions
    ByteText chosen_file;               // the one chosen, started once it's closed
};

// --- a game saved or loaded (src/savedialog.cpp) ----------------------------

// The files' dialog (0xe0 bytes; kind 22; resources 0x9d and 0x3caa)
class FilesDialog : public Dialog {
public:
    static const Vftable vftable;

    FilesDialog *construct();           // the constructor
    FilesDialog *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_class_bits();               // its kind
    // The files and their titles: a mission's saves (list_saves), the others'
    // (sort_saves), and a third kind to load (list_replays)
    void list_saves(FileNameArray *files, WideTextArray *titles, NumberArray *numbers,
                    int *seen);
    void sort_saves(FileNameArray *files, WideTextArray *titles, NumberArray *numbers,
                    int *seen);
    void list_replays(FileNameArray *files, WideTextArray *titles, NumberArray *numbers);
    void file_name_for(ByteText *out, int number);      // a file's name, for a number
    int do_answered();                  // what a question's answer leads to, once there's one
    void fill_list();                   // its list filled
    void save_chosen();                 // saved
    void load_chosen();                 // loaded
    void ask(int question, const WideText *text);                     // a question asked

    Dialog *over;                       // the window it was opened over, held
    int paused_game;                    // 1 if it paused the game
    int is_loading;                     // 1 to load, 0 to save
    int menu_result;                    // what the menu's show_menu_page gets once it's closed
    int question;                       // the question asked: 1 a file replaced, 2 deleted,
                                        // 3 loaded though the land has changed; 0 none
    int is_new_file;                    // 1 unless a file has been chosen
    FileNameArray file_names;           // the files,
    WideTextArray file_titles;            // and their titles, by the list's entries
    ListControl *file_list;             // the list
    WideText first_title;                 // the title to save with, at first
    ByteText file_to_load;              // the file to load
    int asked_entry;                    // the entry the question is about
};

// Opened over a window, if there's one, its place the middle if number is -1
extern "C" FilesDialog *__stdcall open_files_dialog(int load, int number, Dialog *over);

#endif
