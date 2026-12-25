// The panels' pages (src/pages.cpp): what the tabs of the game's panel show
// (what's selected, and the lists of what can be built, the buildings, the
// units with lists and the vehicles), and the panel of what the labs and the
// factories do. The lists derive from ItemPage, which has their code.
#ifndef E2150_PAGES_H
#define E2150_PAGES_H

#include <windows.h>
#include "array.h"
#include "command.h"
#include "string.h"
#include "collection.h"
#include "mesh.h"
#include "widgets.h"
#include "interface.h"
#include "index.h"
#include "mission.h"
#include "script.h"
#include "building.h"
#include "region.h"

class PlayerPart;
class MapObject;
class CActive;
class Building;

class ControlTip;
class Mesh;
struct MeshPose;

// The pages' arrays' vtables with what goes with them, and of the root their destructors end
// with (src/array.h): NumberArrayBase is NumberArray's base
class TipArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual TipArray *deleting_destructor(unsigned flags);        // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    ControlTip * *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
class MeshArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual MeshArray *deleting_destructor(unsigned flags);       // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize

    Mesh * *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
class MeshPoseArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual MeshPoseArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    void destruct();                    // the destructor

    const MeshPose * *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
struct PagePlace;
class PagePlaceArrayBase {
public:
    static const Vftable vftable;
};
class PagePlaceArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual PagePlaceArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    PagePlace *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A page's array (0x14 bytes; the shape of MFC's CArray): the vtable tells
// the element type, but the linker kept one of those that are alike, so the
// table is a parameter of its own
template <class T, class Table>
class PageArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual PageArray *deleting_destructor(unsigned flags);  // the deleting destructor

    void set_size_called(int size, int grow, int release);  // SetSize, for words
    void set_window_count(int size, int grow, int release);  // for counted windows
    void set_mesh_count(int size, int grow, int release);   // for meshes
    // The destructors, out of line
    void destruct_words();              // of words
    void destruct_byte_texts();         // of strings of bytes
    void destruct_strings();            // and of UTF-16
    void destruct_meshes();             // of meshes
    void destruct_poses();              // of how they're looked at
    void destruct_controls();           // of controls
    void destruct_tips();               // of tips

    __forceinline void construct()
    {
        set_vftable(this, &Table::vftable);
        elements = 0;
        count = room = grow_by = 0;
    }
    // Plain elements' destructors: nothing, but the count is still taken
    static __forceinline void destruct(T *elements, int count)
    {
        for (; count--; elements++)
            ;
    }
    // Its destructor, for plain elements
    __forceinline void destroy()
    {
        set_vftable(this, &Table::vftable);
        if (elements) {
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }
    // MFC's ElementAt
    __forceinline T &at(int index) { return elements[index]; }
    // An element, or 0 past the end
    __forceinline T get(int index) { return index < count ? elements[index] : 0; }
    // One put in its place, if there's one
    __forceinline void set(int index, T element)
    {
        if (index < count)
            elements[index] = element;
    }
    // SetSize(0) for plain elements, keeping the room
    __forceinline void clear()
    {
        if (count > 0) {
            destruct(elements, count);
            count = 0;
        }
    }
    __forceinline void set_at_grow(int index, T element)
    {
        if (index >= count)
            set_size_called(index + 1, -1, 1);
        elements[index] = element;
    }
    // MFC's Add, and its RemoveAt with a count of one, inline
    __forceinline int index_of(T element) const
    {
        for (int i = 0; i < count; i++)
            if (element == elements[i])
                return i;
        return -1;
    }
    __forceinline void add(T element)
    {
        set_at_grow(count, element);
    }
    // MFC's Add for a counted window, which it holds
    __forceinline void add_window(T window)
    {
        int index = count;
        set_window_count(index + 1, -1, 1);
        T &slot = elements[index];
        assign_window(slot, window);
    }
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        destruct(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    // MFC's SetSize, inline
    typedef T Element;
    __forceinline void set_size(int size) { array_set_size(this, size); }
    // MFC's Copy, of another's words
    __forceinline void copy(const NumberArray *other)
    {
        set_size_called(other->count, -1, 1);
        copy_elements(elements, other->elements, other->count);
    }
    static __forceinline void copy_elements(T *to, const T *from, int count)
    {
        for (; count; count--)
            *to++ = *from++;
    }
    // The same for strings
    __forceinline void empty()
    {
        if (count > 0) {
            ::destruct_strings(elements, count);
            count = 0;
        }
    }

    // Every control closed
    __forceinline void close_all()
    {
        for (int i = 0, count = this->count; i < count; i++)
            elements[i]->close();
        clear();
    }

    T *elements;                        // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

typedef PageArray<WideText, WideTextArrayBase> Strings;           // counted strings, UTF-16
typedef PageArray<int, NumberArrayBase> Words;
typedef PageArray<Mesh *, MeshArray> Meshes;                    // counted
typedef PageArray<ControlTip *, TipArray> Tips;                 // counted

// How an item's mesh is looked at: an entry of the parameters'
struct MeshPose {
    float numbers[5];
};

// How fast the pictures turn
extern "C" const float g_vehicle_turning_speed;
extern "C" const float g_building_turning_speed;
extern "C" const float g_production_turning_speed;
extern "C" const float g_platoon_turning_speed;
extern "C" const float g_building_list_turning_speed;
extern "C" const float g_buildable_turning_speed;

// The meshes of an object (src/pages.cpp), and those a parameter entry gives
extern "C" const MeshPose *__stdcall object_meshes(MapObject *object,
                                                   Mesh **meshes, int page);
extern "C" const MeshPose *__stdcall entry_meshes(int id, Mesh **meshes, int page);
extern "C" const MeshPose *__stdcall icon_meshes(int id, Mesh **meshes, int page);

// An object's name, as the pages show it
extern "C" void __stdcall name_of_object(CountedObject *object, WideText *name);

// Options of the interface's look, and what the pages keep of them
extern "C" int g_hide_unusable_arrows;  // an arrow that can't be used is hidden, not greyed
extern "C" int g_items_have_tips;       // the items have tips
extern "C" int g_statistics_open;
extern "C" int g_animbutton_useconsole;
extern "C" int g_picture_replaces_texts;
extern "C" int g_orders_shown;          // the list of an object's orders is shown
extern "C" int g_tab_tips_shown;
extern "C" int g_hit_point_bars_shown;  // the bars of hit points are shown
extern "C" int g_shield_bars_shown;     // and of shields
extern "C" int g_right_button_switches_tab;  // the right button turns the page (set_right_button_switches_tab
                                             // sets it)
extern "C" int g_research_tips_shown;
extern "C" int g_research_numbers_shown;
extern "C" int g_page_poses;            // the groups of parameters the pictures' looks are in:
extern "C" int g_dialog_poses;          // for the pages, and for elsewhere (construct)

// --- the panel's pages ------------------------------------------------------

// The first page, of what's selected (0x274 bytes; kind 1)
class SelectionPage : public InnerDialog {
public:
    virtual int page_told(unsigned message, unsigned id, unsigned position);        // a
                                        // message of its controls

    void refresh_selection(int force);  // shown again, what's selected having changed
    void refresh_command_texts(int a);  // and its commands
    void refresh();                     // brought up to date (GameInterface::update_interface)
    void object_changed(MapObject *object, BYTE what);      // an object changed
    void check_record_button(int set);  // its buttons for the orders 0xf2 and 0xf3, pressed
    void check_quick_record_button(int set);  // and 0xf5 and 0xf6
    void tab_changed(int leaving, int entering);    // its tab left or chosen (GameInterface::show_tab)
    void press_command(int command);    // a command's button
    void show_next_tab();               // the next tab chosen (ItemPage's)
    void scroll_commands_forward();

    static const Vftable vftable;

    SelectionPage *construct();         // the constructor
    void destruct();                    // the destructor
    int make_selection_page(TabControl *tabs, int index);  // made
    void make_controls();               // its controls made
    void show_group_texts(int count, int hp, int most, int damage);  // its texts for several
    void show_nothing();                // emptied: its controls hidden, its tips closed
    SelectionPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    void show_one();                    // shows one object selected
    void show_several();                // several
    void show_object_texts(CountedObject *object);  // the texts and bars of an object
    void fill_order_list();             // the orders' list filled
    void format_order(MapObject *object, UnitCommand *order, WideText *text);
                                        // an order's text
    void show_object_values(MapObject *object);
    void show_values(int state, int hp, int shield, int most_shield, int armour, int damage, int range,
                     int ammo, int mines, int resources);
    void get_object_values(MapObject *object, int *state, int *hp, int *shield, int *b, int *armour,
                           int *c, int *d, int *ammo, int *mines, int *resources);  // what they show
    void place_for_several(int own);    // its controls as they are for several,
    void place_for_unit(int own, MapObject *object);        // for a unit,
    void place_for_building(int own);   // a building
    void place_for_transporter(int own);  // and a transporter
    void show_building();               // shows a building
    void show_transporter();            // and a transporter
    void refresh_building_text();       // their texts
    void refresh_transporter_text();
    void switch_picture_and_texts();    // the picture in place of the texts, or not
    void refresh_tips();                // its tips made again, or closed
    void make_tips();
    void make_tab_tips();
    void set_bars(int hit_points, int most_hit_points, int shield, int most_shield);  // its two bars
    void show_picture(CountedObject *object);       // its picture
    void show_commands();               // the commands' buttons, from the first
    void show_commands_from(int first);  // and from one
    void forget_selection();            // shows nothing
    void turn_command_tips(int on);     // the commands' tips, on or off
    void close_command_buttons();       // the commands' buttons closed
    void make_order_tips();             // the four tips of its orders' buttons made
    void turn_picture_tip_called(int on);  // the picture's tip, on or off
    void turn_bar_tips_called(int on);  // the bars' tips, on or off
    void scroll_commands_back();        // the commands moved back
    void enable_back_called(int on);    // the arrow back enabled, or not
    void enable_forward_called(int on);  // and the one forward
    void refresh_arrows();              // both, by where it is

    // The arrows, as they are enabled: with g_hide_unusable_arrows set, hidden instead
    __forceinline void enable_back(int on)
    {
        if (g_hide_unusable_arrows)
            back_button->set_shown(on ? 5 : 0);
        else
            back_button->enable(on);
    }
    __forceinline void enable_forward(int on)
    {
        if (g_hide_unusable_arrows)
            forward_button->set_shown(on ? 5 : 0);
        else
            forward_button->enable(on);
    }
    __forceinline void enable_arrows()
    {
        if (first_command == 0)
            enable_back(0);
        else
            enable_back(1);
        if (last_command >= command_count - 1)
            enable_forward(0);
        else
            enable_forward(1);
    }
    // Its tips, on or off
    __forceinline void turn_tips(int on)
    {
        for (int i = 0, count = command_tips.count; i < count; i++)
            if (command_tips.elements[i])
                command_tips.elements[i]->set_on(on);
    }
    __forceinline void turn_picture_tip(int on)
    {
        if (picture_tip)
            picture_tip->set_on(on);
    }
    __forceinline void turn_bars_tips(int on)
    {
        for (int i = 0; i < 4; i++)
            if (other_tips[i])
                other_tips[i]->set_on(on);
    }

    __forceinline void turn_all_tips(int on)
    {
        turn_tips(on);
        turn_picture_tip_called(on);
        turn_bar_tips_called(on);
    }

    MeshButton *picture;                // the picture
    TextControl *picture_text;          // the picture's text
    int had_tips;                       // g_items_have_tips as its controls were made
    WideText picture_tip_text;
    Control *name_text;                 // its name's
    Control *value_texts[6];            // its other texts
    int picture_text_width;             // the picture's text's width
    ProgressBar *hit_point_bar;         // the first bar
    ProgressBar *short_hit_point_bar;
    ProgressBar *shield_bar;            // the second
    int had_hit_point_bars;             // the options as its controls were made:
    int had_shield_bars;                // g_hit_point_bars_shown and g_shield_bars_shown,
    ControlTip *field_d8;               // a tip, counted
    ControlTip *picture_tip;            // the picture's tip, counted
    ControlTip *other_tips[4];          // four more
    Tips tab_tips;
    int had_tab_tips;                   // g_tab_tips_shown,
    int half_tip_width;                 // the commands' tips' width, half of it
    ListControl *selected_list;         // the list of what's selected
    ListControl *order_list;            // the list of its orders
    Button *record_button;              // the buttons of the orders 0xf2 and 0xf3,
    Button *quick_record_button;        // and of 0xf5 and 0xf6
    Button *repeat_button;              // two more
    Button *carry_out_button;
    Button *back_button;                // the arrow back
    Button *forward_button;             // and forward
    Control *commands_frame;
    Control *building_commands_frame;
    PageArray<Button *, WordArray> command_buttons;         // the commands' buttons
    int had_command_tips;               // g_command_tips_shown,
    Tips command_tips;                  // their tips
    Words commands_with_tip;
    PageArray<WideText, WideTextList> command_tip_texts;
    PageArray<int, NumberWordArray> command_indices;
    int is_wide;                        // whether it's wider than it's tall
    RECT commands_room;                 // the room for the commands: with the orders' list
    RECT building_commands_room;        // shown, and without
    int commands_left;                  // the first's left and top, from the page's
    int commands_top;
    BYTE arrows_moved;                  // the arrows are moved by the two below
    BYTE unknown_1c9[3];
    int arrows_move_x;
    int arrows_move_y;
    int had_hidden_arrows;              // g_hide_unusable_arrows
    BYTE shown_kind;                    // what it shows: 0 nothing
    BYTE is_unit_list;                  // the object is one with a list (kind 0x20101)
    BYTE unknown_1da[2];
    int is_own;                         // the object is the player's own
    int order_count;                    // how many orders it shows
    int current_order;                  // the one it carries out
    DWORD orders_repeat;                // bit 3 of the object's +0x104: the orders repeat
    int had_orders_shown;               // and g_orders_shown
    SelectionCommandArray *commands;    // the commands it can be given (GameInterface::get_commands)
    int command_count;                  // how many have a button
    int first_command;                  // the first shown
    int last_command;                   // the last shown
    int commands_at_once;               // how many it shows at once
    RECT texts_room;                    // the room for the texts of several
    int texts_left;                     // its left and top, from the page's
    int texts_top;
    int shown_state;                    // what its texts and bars show, by get_object_values
    int field_220;
    int field_224;
    int shown_hit_points;
    int shown_shield;
    int shown_most_shield;
    int shown_armour;
    int shown_damage;
    int shown_range;
    int shown_ammunition;
    int shown_mines;
    int shown_resources;
    int shown_values[10];               // the same of a building or a transporter: show_building
};

static __forceinline void destruct_meshes(Mesh **meshes, int count)
{
    for (; count; count--, meshes++)
        if (*meshes)
            (*meshes)->release_reference();
}

// A string made and let go of by the compiler: an argument of a call (empty,
// for an item without that text), or a function's
struct Text : public WideText {
    __forceinline Text() { init(); }
    __forceinline Text(const WCHAR *text) { make(text); }
    __forceinline Text(const WideText &text) { copy(&text); }
    __forceinline ~Text()
    {
        release();
        buffer = 0;
    }
};

// The base of the pages of items (0x25c bytes). Its
// last 25 slots are pure: what each page answers for its items,
// by index
class ItemPage : public InnerDialog {
public:
    virtual int page_message(unsigned message, unsigned id, unsigned position);     // a
                                        // message of one of its controls: 0 pressed, 0x203
                                        // and 0x205 the mouse's (Windows')
    virtual void keep_tips_shown(int leaving, int entering);  // SelectionPage's SelectionPage::tab_changed:
                                                              // its
                                        // tab left or chosen (GameInterface::show_tab)
    virtual void take_item_room(RECT *rect);    // the room for its items, taken from
    virtual int has_item_names();               // the items have names
    virtual int has_second_text();              // a second text (second_texts)
    virtual int has_tip_line();                 // and a line of their tips for it
    virtual void get_tip_line(WideText *text, WideText *line);                     // that line
    virtual int has_third_text();               // a third text (third_texts)
    virtual int has_third_tip_line();
    virtual void get_third_tip_line(WideText *text, WideText *line);
    virtual int has_progress_bar();
    virtual int has_kept_buttons();             // their buttons stay pressed
    virtual int has_toggle_buttons();           // and turn on and off
    virtual int right_button_switches_tab();    // the right button turns the page
    virtual int item_pressed(int index, int twice);         // an item pressed
    virtual int item_right_pressed(int index);  // with the right button: 1 if it's done
    virtual float turning_speed(int item);           // how fast their meshes turn
    virtual const MeshPose *get_item_meshes(int index, Mesh **meshes);                  // an
                                        // item's meshes, nine, and how they're looked at
    virtual int item_colour(int index);         // its colour
    virtual int has_tips_over_statistics();
    virtual int has_first_bar_now();            // the first bar is shown now
    virtual int has_second_bar_now();           // the second
    virtual int has_first_bar();                // the items have a first bar
    virtual int has_second_bar();               // and a second
    virtual Look *first_bar_look();                         // the first's look
    virtual Look *second_bar_look();                        // the second's
    virtual int has_marked_item_texts();
    virtual int has_own_tips();                 // a text of their tips' own (own_tip_texts)

    static const Vftable vftable;

    ItemPage *construct();              // the constructor
    ItemPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    void destruct();                    // the destructor
    int make_item_page(TabControl *tabs, int index, WideText *name,
                       WideText *name_short);          // made
    int make_arrows(const RECT *rect); // its arrows made, and the room counted
    int own_mouse_moved(int x, int y, unsigned keys);  // slot 16: dragged with the right button
    void refresh_tips();                // its tips made again, or closed
    void show_next_tab();               // the next tab chosen
    void enable_back_called(int on);    // the arrow back enabled, or not
    void enable_forward_called(int on);  // and the one forward
    void refresh_arrows();              // both, by where it is
    void refresh_arrow_hiding();        // both, g_hide_unusable_arrows having changed
    void scroll_back(int page);         // moved back by an item, or by all it shows
    void scroll_forward(int page);      // and forward
    void show_from_first();             // its items shown from the first again
    void finish_filling();              // its items filled again: shown from where it was
    void scroll_to_item(int first);     // moved to an item
    void begin_filling();               // emptied, to be filled again
    void make_item_controls();          // its controls made again
    int add_item(WideText *name, WideText *second, WideText *third,
                 WideText *tip, int value, int value_2);              // an item added: its index
    void set_third_text(int index, WideText *text);       // its third text changed
    void set_own_tip_text(int index, WideText *text);     // the line of its tip
    void show_progress_bar(int index, int whole, int left);  // an item being made: its bar
    void hide_progress_bar();           // none being made: the bar gone
    void close_tips();                  // its tips closed
    void set_item_name(int index, WideText *text);          // an item's name
    void forget_meshes_called();        // forget_meshes(), out of line
    void make_tips();                   // and made again
    void set_first_bar(int index, int value);   // an item's first bar, or hidden below 0
    void set_second_bar(int index, int value);  // and its second

    // The arrows, as SelectionPage's
    __forceinline void enable_back(int on)
    {
        if (g_hide_unusable_arrows)
            back_button->set_shown(on ? 5 : 0);
        else
            back_button->enable(on);
    }
    __forceinline void enable_forward(int on)
    {
        if (g_hide_unusable_arrows)
            forward_button->set_shown(on ? 5 : 0);
        else
            forward_button->enable(on);
    }
    __forceinline void enable_arrows()
    {
        if (item_count <= items_shown) {
            enable_back(0);
            enable_forward(0);
        } else {
            if (first_item > 0)
                enable_back(1);
            else
                enable_back(0);
            if (item_count - first_item <= items_shown)
                enable_forward(0);
            else
                enable_forward(1);
        }
    }
    // Moved back by an item, or by all it shows
    __forceinline void back(int page)
    {
        if (first_item) {
            if (page) {
                if (first_item > items_shown)
                    first_item -= items_shown;
                else
                    first_item = 0;
            } else
                first_item--;
            show_from_first();
        }
        enable_arrows();
    }
    // The tips, on or off
    __forceinline void turn_tips(int on)
    {
        for (int i = 0, count = item_tips.count; i < count; i++)
            if (item_tips.elements[i])
                item_tips.elements[i]->set_on(on);
    }
    // Whether an item is one of those it shows
    __forceinline int shown(int index)
    {
        return index >= first_item && index < items_shown + first_item;
    }
    // The arrows shown or enabled again, g_hide_unusable_arrows having changed
    __forceinline void redraw_arrows()
    {
        back_button->enable(1);
        forward_button->enable(1);
        if (!g_hide_unusable_arrows) {
            back_button->set_shown(5);
            forward_button->set_shown(5);
        }
        if (item_count <= items_shown) {
            enable_back(0);
            enable_forward_called(0);
        } else {
            if (first_item > 0)
                enable_back_called(1);
            else
                enable_back_called(0);
            if (item_count - first_item <= items_shown)
                enable_forward_called(0);
            else
                enable_forward_called(1);
        }
    }
    // Shown from an item on, as far as there are items to show
    __forceinline void show_from(int first)
    {
        if (item_count - first <= items_shown) {
            first_item = item_count - items_shown;
            if (first_item < 0)
                first_item = 0;
        } else
            first_item = first;
        if (item_count > items_shown)
            show_from_first();
        refresh_arrows();
    }
    // The meshes let go of, and their array
    __forceinline void forget_meshes()
    {
        if (item_meshes.elements) {
            destruct_meshes(item_meshes.elements, item_meshes.count);
            deallocate(item_meshes.elements);
            item_meshes.elements = 0;
        }
        item_meshes.count = item_meshes.room = 0;
    }
    // An item's button pressed, or not
    __forceinline void press(int index, int pressed)
    {
        int count = pressed_marks.count;
        if (pressed != (index < count ? pressed_marks.elements[index] : 0) && index < count) {
            pressed_marks.elements[index] = pressed;
            if (shown(index))
                item_buttons.elements[index - first_item]->set_checked(pressed);
        }
    }

    // An item just added shown pressed
    __forceinline void press_item(int index)
    {
        if (index < pressed_marks.count) {
            pressed_marks.elements[index] = 1;
            if (shown(index))
                item_buttons.elements[index - first_item]->set_checked(1);
        }
    }

    int is_across;                      // whether it's wider than it's tall
    int is_in_game_panel;               // it's in the panel of the game's pages (g_selection_panel)
    int is_in_production_panel;         // or in the labs' and factories' (g_production_panel)
    Button *back_button;                // the arrow back
    Button *forward_button;             // and forward
    RECT items_place;                   // the room for its items
    int items_left;                     // its left and top, from the page's
    int items_top;
    Strings names;                      // the items' names
    Strings own_tip_texts;              // their tips' own texts
    Strings second_texts;               // their second texts
    Strings third_texts;                // their third
    Words pressed_marks;                // whether each is pressed
    Words first_bar_values;             // their first bars' values
    Words second_bar_values;            // their second's
    int progress_item;                  // -1 at first
    int progress_whole;                 // the bar of an item being made: its most
    int progress_left;                  // and its value
    Meshes item_meshes;                 // their meshes, nine each
    PageArray<const MeshPose *, MeshPoseArray> item_poses;          // how each is looked at
    Words meshes_loaded;                // whether each one's meshes are here
    PageArray<MeshButton *, WordArray> item_buttons;        // the buttons shown
    PageArray<TextControl *, WordArray> item_names;         // their names
    PageArray<TextControl *, WordArray> second_text_controls;  // their second texts
    PageArray<TextControl *, WordArray> third_text_controls;  // their third
    Tips item_tips;                     // their tips
    PageArray<ProgressBar *, WordArray> first_bars;         // their first bars
    PageArray<ProgressBar *, WordArray> second_bars;        // their second
    ProgressBar *progress_bar;          // the bar of the item being made
    int progress_place;                 // that item, or -1
    int items_shown;                    // how many items it shows
    int item_width;                     // an item's width
    int item_height;                    // and height
    int item_count;                     // how many items
    int first_item;                     // the first one shown
    int first_after_filling;            // the one to show first once it's filled again
    int item_text_width;                // the width of an item's texts
    int had_hidden_arrows;              // g_hide_unusable_arrows, as it was drawn
    int had_tips;                       // g_items_have_tips, likewise
    int right_button_down;              // the right button is down
    int is_dragging;                    // and the mouse moved: it's dragged
    int press_x;                        // from where
    int press_y;
};

// The page of what can be built (0x284 bytes)
class BuildPage : public ItemPage {
public:
    static const Vftable vftable;

    BuildPage *construct();             // the constructor
    BuildPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_build_page(TabControl *tabs, int index);   // made
    void refill();                      // filled again
    void refresh();                     // brought up to date (GameInterface::update_interface)
    void refresh_counts();              // and the counts of what's being built

    // Its slots
    static void __stdcall own_get_tip_line(WideText *text, WideText *line);             // 44
    int own_item_pressed(int index, int twice);  // 52: that building chosen, to be placed
    int own_item_right_pressed(int index);  // 53: one being built given up
    float own_turning_speed(int item);       // 54
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // 55

    PageArray<int, NumberArray> building_ids;   // the buildings' ids
    PageArray<int, NumberArray> ordered_counts;  // how many of each are being built
};

// The page of the buildings (0x28c bytes)
class BuildingsPage : public ItemPage {
public:
    static const Vftable vftable;

    BuildingsPage *construct();         // the constructor
    BuildingsPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_buildings_page(TabControl *tabs, int index);  // made
    int own_page_message(unsigned message, unsigned id, unsigned position);  // slot 38
    void refill();                      // filled again
    void refresh();                     // brought up to date (GameInterface::update_interface)
    void press_selected();              // the ones selected shown pressed
    void empty_page();                  // emptied for good (GameInterface::forget_level)

    // Its slots
    int own_class_bits();               // 34: its kind
    int own_item_pressed(int index, int twice);  // 52: that building selected
    int own_item_right_pressed(int index);  // 53
    float own_turning_speed(int item);       // 54
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // 55
    int own_item_colour(int index);     // 56
    int own_has_first_bar_now();        // 58

    PageArray<int, NumberArray> shown_hit_points;  // the buildings' hit points
    PageArray<int, NumberArray> shown_shields;  // and shields
    int had_hit_point_bars;             // g_hit_point_bars_shown, as it was drawn
    int had_shield_bars;                // g_shield_bars_shown, likewise
};

// The page of the units with lists (0x234 bytes)
class PlatoonsPage : public ItemPage {
public:
    static const Vftable vftable;

    PlatoonsPage *construct();          // the constructor
    PlatoonsPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_platoons_page(TabControl *tabs, int index);  // made
    void refill();                      // filled again
    void refresh();                     // brought up to date (GameInterface::update_interface)
    void press_selected();              // the ones selected shown pressed
    void forget_platoons();             // emptied for good (GameInterface::forget_level)

    // Its slots
    int own_class_bits();               // 34: its kind
    int own_item_pressed(int index, int twice);  // 52: that unit selected
    int own_item_right_pressed(int index);  // 53
    float own_turning_speed(int item);       // 54
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // 55
    int own_item_colour(int index);     // 56
};

// The page of the vehicles (0x4d4 bytes): those of one
// of twelve sorts, chosen from a list
class VehiclesPage : public ItemPage {
public:
    static const Vftable vftable;

    VehiclesPage *construct();          // the constructor
    VehiclesPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_vehicles_page(TabControl *tabs, int index);  // made
    int own_page_message(unsigned message, unsigned id, unsigned position);  // slot 38
    void own_keep_tips_shown(int leaving, int entering);  // slot 39
    int own_mouse_moved(int x, int y, unsigned keys);  // slot 16
    void refresh();                     // brought up to date (GameInterface::update_interface)
    void refill_sorts();                // the sorts' lists filled again
    void press_selected();              // the ones selected shown pressed
    void make_sort_list();              // the list of sorts made
    void fill_sort_list(int choose);    // and filled: with choose, its first chosen if the
                                        // one it had is gone
    unsigned sorts_of(MapObject *vehicle);             // the sorts a
                                        // vehicle is of, a bit each
    void vehicle_added(CActive *vehicle);           // a vehicle added
    void vehicle_removed(CActive *vehicle);         // and removed
    void empty_page();                  // emptied for good (GameInterface::forget_level)
    void refill();                      // filled again with the sort chosen

    // Its slots
    int own_class_bits();               // 34: its kind
    void own_take_item_room(RECT *rect);  // 40: the list of sorts takes its room
    int own_item_pressed(int index, int twice);  // 52: that vehicle selected
    int own_item_right_pressed(int index);  // 53
    float own_turning_speed(int item);       // 54
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // 55
    int own_item_colour(int index);     // 56
    int own_has_second_bar_now();       // 59
    Look *own_first_bar_look();         // 62
    Look *own_second_bar_look();        // 63

    RECT vehicles_room;                 // the room for its items and the list
    int room_left;                      // its left and top, from the tabs'
    int room_top;
    ListControl *sort_list;             // the list of sorts
    int needs_filling;                  // to be filled again when its tab is chosen
    void show_vehicle(CActive *vehicle);
    void choose_first();                // the first of the sorts there are shown

    unsigned possible_sorts;            // the sorts it can show, a bit each
    unsigned present_sorts;             // those with a vehicle
    int chosen_sort;                    // the sort chosen, or -1 (the game's +0x240)
    PageArray<int, NumberArray> listed_sorts;       // the sorts in the list, by line
    PageArray<int, NumberArray> shown_hit_points[14];  // the vehicles' hit points, by sort
    PageArray<int, NumberArray> shown_shields[14];  // and shields
    int had_hit_point_bars;             // g_hit_point_bars_shown, as it was drawn
    int had_shield_bars;                // g_shield_bars_shown, likewise
};

// The page of what a lab can research or a factory make (kind 8), for the
// building the panel shows (g_production_building)
class ProductionPage : public ItemPage {
public:
    static const Vftable vftable;

    ProductionPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_production_page(TabControl *tabs, int index, int sort);  // made
    void refresh();                     // brought up to date
    void refill();                      // filled again
    int record_under_mouse(int *id, int *index);  // the item the mouse is over: its id
    void set_group_number(int id, int index, int group);

    // Its slots
    int own_class_bits();               // 34: its kind
    int own_item_pressed(int index, int twice);  // 52: one more made
    int own_item_right_pressed(int index);  // 53: one fewer
    float own_turning_speed(int item);       // 54
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // 55

    void count_text(WideText &text, int next, int all);           // inline (src/pages.cpp)

    // The constructor, inline
    static __forceinline void construct_words(PageArray<int, NumberArray> &words)
    {
        set_vftable(&words, &NumberArrayBase::vftable);
        words.elements = 0;
        words.count = words.room = words.grow_by = 0;
    }
    __forceinline ProductionPage *construct()
    {
        ItemPage::construct();
        construct_words(record_ids);
        construct_words(next_counts);
        construct_words(queued_counts);
        set_vftable(this, &vftable);
        record_being_made = -1;
        is_held_by_limit = 0;
        return this;
    }

    int record_kinds;                   // what it makes: 1 on land, 2 on water, 4 in the air,
                                        // 0x10 the military's, 0x20 the civilians'
    PageArray<int, NumberArray> record_ids;     // the records' ids
    PageArray<int, NumberArray> next_counts;    // how many of each are next in its queue
    PageArray<int, NumberArray> queued_counts;  // and in all of it
    int is_repeating;                   // whether the queue is made over and over: both are shown
    int record_being_made;              // the record being made, or -1
    int ticks_whole;                    // how long that takes
    int ticks_done;                     // and how much of it is done
    int is_held_by_limit;               // whether the units limit holds it
};

// The page of what an object can build (0x27c bytes; kind 9), for the one
// the panel shows (g_page_builder)
class BuilderPage : public ItemPage {
public:
    static const Vftable vftable;

    BuilderPage *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int make_builder_page(TabControl *tabs, int index, int sort, int counted); // made
    void count_commands();
    void refill();                      // filled again
    void command_meshes(int index, Mesh **meshes, const MeshPose **look);
                                        // a command's meshes
    void command_texts(int index, WideText *name, WideText *cost); // and its texts

    // Its slots
    int own_class_bits();               // 34: its kind
    int own_item_pressed(int index, int twice);  // 52
    float own_turning_speed(int item);       // 54
    const MeshPose *own_get_item_meshes(int index, Mesh **meshes);          // 55

    // The constructor, inline
    __forceinline BuilderPage *construct()
    {
        ItemPage::construct();
        building_ids.elements = 0;
        building_ids.count = building_ids.room = building_ids.grow_by = 0;
        set_vftable(&building_ids, &NumberArray::vftable);
        set_vftable(this, &vftable);
        building_group = 0;
        extra_command_count = 0;
        extra_commands = 0;
        return this;
    }

    int building_group;                 // which of the four: production, economy, defence, other
    PageArray<int, NumberArray> building_ids;   // the buildings' ids
    int extra_command_count;            // how many commands come after them
    unsigned extra_commands;            // which of the eight, a bit each
};

// --- the panels -------------------------------------------------------------

// The panel whose child 0x210d is the tabs of the game's pages (0x94 bytes;
// kind 6): g_selection_panel
class SelectionPanel : public Dialog {
public:
    static const Vftable vftable;

    SelectionPanel *construct(unsigned style, const RECT *where, Look *look);                // the constructor
    SelectionPanel *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    int own_class_bits();               // slot 34: its kind
    int own_mouse_moved(int x, int y, unsigned keys);  // slot 16: the mouse moved, told to the
                                        // page shown

    TabControl *tabs;                   // the tabs, once it has asked for them
};

// Where the panel was for an object that builds, for the next time
struct PagePlace {
    CountedObject *object;              // the object, held
    int page;                           // the page shown
    PageArray<int, NumberArray> first_items;    // the first item each page showed

    PagePlace *deleting_destructor(unsigned flags);      // the deleting destructor
    void destruct();                    // and the destructor

    __forceinline void destroy()
    {
        first_items.destruct_words();
        if (object)
            object->give_up();
    }
};

// The panel of what the labs and the factories do (0xb0 bytes;
// kind 7)
class ProductionPanel : public Dialog {
public:
    int show_selected();                // 1 or 2: show_production_panel is told 1 or 0
    void record_changed(int id, int other, BYTE change);  // a production record changed
    void record_added(int id);          // and added
    void research_done(int item);       // a research item done: it does nothing
    void building_enabled(int entry, int enabled);  // a building enabled or not: the same
    void object_gone();                 // an object it shows is gone
    void refresh();                     // brought up to date (GameInterface::update_interface)

    static const Vftable vftable;

    ProductionPanel *construct();       // the constructor
    ProductionPanel *own_deleting_destructor(unsigned flags);  // slot 0, the deleting destructor
    void empty_panel();                 // emptied for good (GameInterface::forget_level)
    int show_selected_building();       // shows what's selected, if it's the player's lab or
                                        // factory
    void refill_pages();                // its pages filled again
    void keep_place(CountedObject *object);         // the page and the place kept for it
    void show_building(CountedObject *object);      // made to show what a building makes
    void show_kept_place(CountedObject *object);    // the page and the place it had for an
                                        // object, shown again
    void show_builder(CountedObject *object);       // made to show what an object can build
    void make_page_tips();
    void close_page_tips();             // the pages' tips closed
    InnerDialog *record_under_mouse(int *id, int *index);  // the item the mouse is over, and its
                                        // page
    int own_mouse_moved(int x, int y, unsigned keys);  // slot 16, as SelectionPanel's
    int own_class_bits();               // slot 34: its kind

    int shown_kind;                     // what it shows: 1 what an object can build, 2 what a
                                        // building makes; 0 nothing
    TabControl *page_tabs;              // its pages, once made
    Tips tab_tips;                      // their tips
    int had_tab_tips;                   // g_tab_tips_shown, as it was drawn
};

#endif
