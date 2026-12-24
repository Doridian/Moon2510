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
class Class_007309f0 {
public:
    static const Vftable vftable;
};

// Whether the player's commands aren't taken (nobody's to give)
extern "C" int commands_are_blocked();

// Where a dialog of a size goes: the middle of the part of the screen the
// panels leave (__stdcall)
extern "C" void __stdcall FUN_004f7600(int width, int height, POINT *out);

// What a dialog's procedure leaves to the library (__stdcall)
extern "C" int __stdcall default_dialog_procedure(Dialog *dialog, unsigned message, int a, int b);

typedef int (__stdcall *DialogProcedure)(Dialog *dialog, unsigned message, int a, int b);

// A dialog made from its resource, put in its place and shown
static __forceinline void open_dialog(Dialog *dialog, int resource,
                                      DialogProcedure procedure)
{
    dialog->make_from_resource((const char *)(size_t)resource, 0);
    dialog->set_procedure(procedure, 0, 1, 0);
    POINT place;
    FUN_004f7600(dialog->screen_place.right - dialog->screen_place.left,
                 dialog->screen_place.bottom - dialog->screen_place.top, &place);
    dialog->FUN_00629d30(place.x, place.y, -1);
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

// How a picture is looked at when DAT_0078143c is set
extern "C" float DAT_0074655c;
extern "C" float DAT_00746554;
extern "C" float DAT_00746558;
extern "C" float DAT_00781440;
extern "C" float DAT_00746560;

// The construction and the production (0x438 bytes; kind 10)
class ConstructionDialog : public Dialog {
public:
    // Opened: what's built and changed (1) or what's made (0), and the
    // building it's for
    int FUN_004f8210(int made, MapObject *building);
    int FUN_004f83a0();                 // its kind
    static const Vftable vftable;

    ConstructionDialog *construct();    // the constructor
    ConstructionDialog *FUN_004f7e30(unsigned flags);  // slot 0, the deleting destructor
    void destruct();                    // the destructor
    // Its places, by the scale and the looks (src/constructionmade.cpp)
    void FUN_004ff290(RECT *picture, RECT *beside, RECT *parts, RECT *corner, RECT *models, int *row);
    // A picture's square in the middle of a room, and what's left and right of it
    void FUN_004ff730(const RECT *room, RECT *left, RECT *middle, RECT *right);
    int FUN_004f83b0();                 // whether it designs units
    int FUN_004f83c0();                 // whether it changes buildings
    void FUN_004f8f40();                // whether the game is paused, said or not
    void FUN_004f9040();
    int FUN_004f93c0(int x, int y, unsigned keys);  // its slot 16: the parts or the models
                                        // dragged with the right button
    int FUN_004f94c0(int x, int y, unsigned keys, int parts);   // one of them
    void FUN_004f95f0(Building *building, int added);
    void FUN_004f9be0(CountedObject *object);   // one of the part's +0x30's or +0x2ac's added
    void FUN_004f9c20(CountedObject *object);   // and removed
    void FUN_004f9c60(Building *building);          // a building added
    __forceinline void added(Building *building)            // and inline
    {
        if (field_90 == 1)
            FUN_004f95f0(building, 1);
    }
    void FUN_004f9c80(MapObject *object, int what);         // a building changed
    void FUN_004f9d80(int id);          // a production record added
    void FUN_004f9da0(int id, int other, BYTE change);   // and changed
    void FUN_004fa240(int item);        // a research item done
    void FUN_004fb020();                // its controls made
    void FUN_004fe4f0(int page);        // the models scrolled back
    void FUN_004fe720(int page);        // and on
    void FUN_004fe970(int model);       // or to one
    void FUN_004fdf80();                // the button that changes a record, or shows it
    void FUN_004fe260();                // the record chosen added to the level's
    void FUN_004feb90(int page);        // the parts scrolled back by one column, or by a page
    void FUN_004fec10(int page);        // and on
    void FUN_004fecd0(int part);        // or to one
    void FUN_004fed70(int button, int next);    // a part's button pressed; next: and the
                                        // next kind of parts shown
    void FUN_004fee80();                // whether the design can be added or changed, its
                                        // name or its script edited
    void FUN_004ff070(int button, int a, int b);    // a model's
    // A part shown: its column and row, its name, its cost, its meshes
    void FUN_00500ce0(int column, unsigned row, WideText *name, WideText *cost,
                      Mesh **meshes, const Type_004e4970 *look);
    void FUN_00500970(MapObject *object);
    void FUN_00501470(int index, WideText *name, int kind);           // a kind of parts' button
    void FUN_00501800(int part);        // a part chosen
    void FUN_00501a60();                // and taken out
    void FUN_00501c40(int kind, int places, int a); // the design changed at a kind of parts
    void FUN_00502d30(int picture);     // the design shown
    void FUN_00502ef0(MapObject *object);
    int FUN_00503530(MapObject *a, MapObject *b);               // whether two units are of the
                                        // same make: their chassis and what they carry
    void FUN_005036c0(MapObject *object);       // the units of the same make as one marked
    void FUN_00503800(int id);          // a record shown
    void FUN_00503ba0(int id);          // and chosen in its page
    void FUN_00503e30();                // a design from nothing
    __forceinline void start_design();  // and inline
    void FUN_00504010();                // the design added to the records
    void FUN_005044a0(ProductionRecord *record);  // the page a record is on shown
    void FUN_00504590();                // the record chosen changed to the design
    void FUN_005047f0();                // the unit changed to it
    void FUN_005058d0(int model);       // the models shown from one
    void FUN_00505000(int keep);        // the models listed again, and the marked ones kept
    void FUN_005076a0();                 // their controls closed: 0x5076a0 again, for all of them
    void FUN_00506b10(const VehicleDesign *design);     // the kinds of parts a design has
    void FUN_00505cd0();                // the parts of the kind chosen shown
    // A model shown: its name, its number, the part it is of, whether it lacks two
    // things, what field_4 keeps, whether it is being changed, its bars and its meshes
    void FUN_004ff840(int index, WideText *name, int number, int base, int a, int b,
                      unsigned kept, int changed, int hp, int shield, Mesh **meshes,
                      const Type_004e4970 *look);
    void FUN_00505db0(int column);      // from a column
    int FUN_00506630(int part);         // the button a part is on, or -1
    void FUN_00506420(GUID script);     // the scripts it can be given listed, one chosen
    void FUN_005066c0();                // emptied
    void FUN_00507950();                // its parts' controls closed
    void FUN_00507b20(const VehicleDesign *design); // a design's picture
    // Its bars and texts: hit points and shields, and what its equipment adds up to
    void FUN_00507c10(int shown, int a, int b, int c, int d);
    void FUN_00508300(int shown, int a, int b, int c, int d, int e);
    void FUN_00508bb0(int shown, int cost);     // the cost shown, or not
    void FUN_00508d70(int shown, int time);     // and the time
    void FUN_00509090();                // the buttons that add and change
    void FUN_00509360(int on);          // the buttons that scroll: the parts back,
    void FUN_005093b0(int on);          // and on,
    void FUN_00509400();                // both as what's shown has them;
    void FUN_00509570(int on);          // the models back,
    void FUN_005095c0(int on);          // and on,
    void FUN_00509610();                // both
    int FUN_00509890();                 // the cost
    // A record's cost and time and its unit's first values; what a unit repairs
    void FUN_00509770(ProductionRecord *record, int *cost, int *time, int *a, int *b, int *c, int *d);
    int FUN_00509be0(const ParameterValue *values);
    void FUN_00509c50(int kind);        // the parts of a kind listed
    int FUN_0050a340(int kind);         // the one chosen, by its place in the list

    // A button by its id, enabled or not, or hidden instead
    __forceinline void set_button(int id, int on)
    {
        Control *button = (Control *)control(id);
        if (button) {
            if (field_250)
                button->set_shown(on ? 5 : 0);
            else
                button->enable(on);
        }
    }

    // The page of the record chosen shown
    __forceinline void show_chosen_page()
    {
        if (kind_tabs->page_index != -1 && kind_tabs->page_index != field_194) {
            ((ItemPage *)kind_tabs->current())->FUN_004e6260(1, 0);
            if (kind_tabs->page(field_194))
                ((ItemPage *)kind_tabs->page(field_194))->FUN_004e6260(0, 1);
        }
        kind_tabs->FUN_00639e80(field_194);
    }

    // Whether a model is one of those shown
    __forceinline int model_shown(int model)
    {
        return model >= first_model && model < field_274 + first_model;
    }

    // The ones of the same make as the model chosen shown pressed, or not
    __forceinline void press_same(int pressed);

    // The model chosen and those shown pressed
    __forceinline void press_models()
    {
        if (chosen_model != -1 && model_shown(chosen_model))
            field_348.elements[chosen_model - first_model]->set_checked(1);
        press_same(1);
    }

    // The buttons that scroll the models, as what's shown has them (0x509610
    // inline)
    __forceinline void model_buttons();

    // A tab's page shown: the one before it told, and it
    __forceinline void show_page(int index)
    {
        if (kind_tabs->page_index != -1 && kind_tabs->page_index != index) {
            ((ItemPage *)kind_tabs->current())->FUN_004e6260(1, 0);
            if (kind_tabs->page(index))
                ((ItemPage *)kind_tabs->page(index))->FUN_004e6260(0, 1);
        }
        kind_tabs->FUN_00639e80(index);
    }

    // The button of a kind of parts pressed, the one before it not, and its
    // parts shown
    __forceinline void choose_kind(int kind)
    {
        if (chosen_part_kind != -1) {
            field_2e4.elements[chosen_part_kind]->set_checked(0);
            chosen_part_kind = -1;
        }
        chosen_part_kind = place_of(field_19c, kind);
        if (chosen_part_kind != -1) {
            field_2e4.elements[chosen_part_kind]->set_checked(1);
            FUN_00505cd0();
        } else
            FUN_00507950();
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
        int count = field_220.count / 2;
        if (field_220.count % 2)
            count++;
        return count;
    }

    // The button of the part chosen shown pressed
    __forceinline void press_chosen()
    {
        if (field_198 != -1) {
            int button = FUN_00506630(field_198);
            if (button != -1)
                field_2f8.elements[button]->set_checked(1);
        }
    }

    int field_90;                       // 1: it changes the weapons of buildings, 0: it designs units
    int field_94;                       // what it shows; 1: a unit there is
    int field_98;                       // whether it paused the game
    int field_9c;                       // 1: a record there is, +0xa0's, is changed
    int field_a0;                       // its id, or -1
    VehicleDesign field_a4;             // its design as it was
    ProductionRecord field_114;         // the record of the unit or building it changes, as it is
    int field_164;                      // the money shown
    int field_168;                      // the record chosen, by its id, or -1
    IdArray field_16c;                  // the scripts it can be given, by the list's lines
    int field_180;                      // the kind of unit they're for, and its weapon's
    int field_184;
    int field_188;
    int chosen_part_kind;               // the kind of parts chosen, by its place in +0x19c
    int chosen_model;                   // the model chosen, or the record by its line, or -1
    int field_194;                      // the page the record is on, or -1
    int field_198;                      // the part chosen, by its place in +0x220
    NumberArray field_19c;              // the kinds of parts: -2 the chassis, -1 and 0 to 3 more
    VehicleDesign shown_design;         // the design shown
    NumberArray field_220;              // the parts of the kind chosen
    NumberArray field_234;
    int field_248;                      // it can be added to the records,
    int field_24c;                      // or take the place of the one chosen
    int field_250;                      // 1: a button that can't scroll is hidden, not
                                        // disabled
    int field_254;                      // 1: the parts have tips, not texts under them
    int field_258;                      // the models have a bar of hit points,
    int field_25c;                      // and one of shields
    int first_model;                    // the first model shown
    int field_264;                      // the first column of parts shown
    int field_268;                      // how high a row of parts is
    int field_26c;                      // how wide a model is
    int field_270;                      // how wide a part is
    int field_274;                      // how many models are shown
    int field_278;                      // how many columns of parts
    RECT field_27c;                     // where the kinds of parts are
    RECT field_28c;                     // where the parts are
    RECT field_29c;                     // and the models
    Control *field_2ac;                 // the money's text
    TabControl *kind_tabs;              // the tabs of what can be made
    MeshButton *field_2b4;              // the picture of the design
    Control *field_2b8;                 // the buttons that add it to the records
    Control *field_2bc;                 // and that change one, or the only one shown
    Control *field_2c0;                 // the hit points' and the like's text (0x507c10)
    Control *field_2c4;                 // and the weapons' (0x508300)
    Control *field_2c8;                 // the cost's text
    Control *field_2cc;                 // the time's
    Tips field_2d0;                     // the kinds of parts' tips
    Buttons field_2e4;                  // the buttons of the kinds of parts
    Buttons field_2f8;                  // of the parts
    Tips field_30c;           // the parts' tips
    Controls field_320;
    Controls field_334;
    Buttons field_348;                  // the models' buttons
    Tips field_35c;                     // their tips
    Controls field_370;                 // and the controls with them
    Controls field_384;
    Controls field_398;
    Controls field_3ac;                 // their states' texts
    Bars field_3c0;                     // their bars of hit points
    Bars field_3d4;
    Bars field_3e8;                     // and of shields
    int field_3fc;                      // 1 while the right button is down,
    int field_400;                      // and once it has moved far enough
    int field_404;                      // where the mouse was
    int field_408;
    PageArray<int, NumberArray> field_40c;      // the models' hit points, as shown
    PageArray<int, NumberArray> field_420;      // and their shields
    int field_434;                      // whether the player's production waits, as shown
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
        if (model != -1 && model_shown(model) && model - first_model < field_348.count)
            field_348.elements[model - first_model]->set_checked(pressed);
    }
}

__forceinline void ConstructionDialog::model_buttons()
{
    if (g_models_shown.count <= field_274) {
        FUN_00509570(0);
        FUN_005095c0(0);
        return;
    }
    if (first_model > 0)
        set_button(0x6039, 1);
    else
        set_button(0x6039, 0);
    if (g_models_shown.count - first_model <= field_274)
        set_button(0x603a, 0);
    else
        set_button(0x603a, 1);
}

// Its tabs' pages (0x274 bytes; kind 11), of the production's records
class ProductionItemPage : public ItemPage {
public:
    static const Vftable vftable;

    ProductionItemPage *FUN_0050a750(unsigned flags);  // slot 0, the deleting destructor
    int FUN_0050a7b0(TabControl *tabs, int index, unsigned kinds);      // made
    int FUN_0050aec0();                 // its kind
    void FUN_0050aed0();                // filled again
    int FUN_0050b320();                 // slot 43: whether there's a line in their tips
    int FUN_0050b340(int index, int twice);     // slot 52: a record chosen
    float FUN_0050b490(int index);               // slot 54
    const Type_004e4970 *FUN_0050b4a0(int index, Mesh **meshes);            // slot 55
    int FUN_0050b4f0(int index);        // a record's id, or -1

    // An item's button pressed, or not
    __forceinline void press_item(int item, int pressed)
    {
        if (item < field_110.count) {
            field_110.elements[item] = pressed;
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
            FUN_004e6bb0();
    }
    // The arrows (0x4e6720 inline), each by a call
    __forceinline void arrow_forward()
    {
        if (item_count - first_item <= items_shown)
            FUN_004e66e0(0);
        else
            FUN_004e66e0(1);
    }
    __forceinline void arrows()
    {
        if (item_count <= items_shown) {
            FUN_004e66a0(0);
            FUN_004e66e0(0);
        } else {
            if (first_item > 0)
                FUN_004e66a0(1);
            else
                FUN_004e66a0(0);
            arrow_forward();
        }
    }

    unsigned field_25c;                 // the records it has, by their +0xc's bits
    PageArray<int, Class_0072b6b0> field_260;   // their ids
};

// A line of a lab's page (0x38 bytes): an item and what's done with it. One
// on the stack gets the original's vtable, not a table of ours.
class __declspec(novtable) Class_00734964 {
public:
    Class_00734964()
    {
        field_4.left = 0;
        field_4.top = 0;
        field_4.right = 0;
        field_4.bottom = 0;
        set_vftable(this, &vftable);
    }
    ~Class_00734964() { set_vftable(this, &vftable); }

    virtual Class_00734964 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // Its controls made; its tip, or 0
    ControlTip *FUN_0050ec70(Dialog *window, const RECT *where, int tips, int a,
                             int number, int item, const ResearchQueueEntry *entry);
    void FUN_0050f870(Dialog *window);          // and closed
    // Brought up to date: its new tip, or 0
    ControlTip *FUN_0050f9a0(Dialog *window, int tips, int a, int item,
                             const ResearchQueueEntry *entry);

    RECT field_4;                       // where it is
    int field_14;                       // the item
    int field_18;                       // its number: its controls' ids are from it
    int field_1c;                       // whether it's in the queue; if so, as last shown:
    int field_20;                       // what's left to pay,
    int field_24;                       // the time left,
    int field_28;                       // and all of it,
    int field_2c;                       // the time as its text has it
    int field_30;                       // the byte of the queue's entry's +4
    int field_34;                       // its number in the queue, or -1
};

// Such lines, an array (0x14 bytes)
class Class_0073494c {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073494c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00525ce0(int size, int grow, int release);     // MFC's SetSize

    // MFC's Add, inline
    __forceinline void add(const Class_00734964 &line)
    {
        int index = count;
        FUN_00525ce0(index + 1, -1, 1);
        elements[index] = line;
    }

    Class_00734964 *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// An item's entry in a queue, or -1 (__stdcall)
extern "C" int __stdcall FUN_0050ec10(int item, const ResearchQueue *queue);

// A lab's page (0x128 bytes; kind 13)
class LabPage : public Class_0073c5d0 {
public:
    static const Vftable vftable;

    LabPage *construct();               // the constructor
    LabPage *FUN_0050ca60(unsigned flags);          // the deleting destructor
    int FUN_0050cba0(TabControl *tabs, int index, int kind);        // made, for a kind of items
    void FUN_0050d0d0();                // its buttons that scroll made
    int FUN_0050d2f0();                 // its kind
    int FUN_0050d300(unsigned message, int id, int where);  // what the dialog's procedure
                                        // gives it
    int FUN_0050d690(int x, int y, unsigned keys);  // its slot 16: dragged with the right
                                        // button
    void FUN_0050d8b0();                // its tips closed and let go of
    void FUN_0050d990(int on);          // and shown when the mouse is over, or not
    void FUN_0050d9d0(int page);        // scrolled down by a row, or by a page
    void FUN_0050db50(int on);          // the button up, enabled or not
    void FUN_0050db90(int on);          // and down
    void FUN_0050dbd0();                // both, as the lines shown have it
    void FUN_0050dcb0(int line);        // the item of a line started,
    void FUN_0050dce0(int line);        // given up,
    void FUN_0050dd10(int line);        // or held, or let go on
    void FUN_0050dd40(int all);         // brought up to date
    void FUN_0050e080(int first);       // its lines shown from one
    void FUN_0050e360(NumberArray *items, ResearchQueue *queue, int changed);
                                        // where they aren't the same
    void items_of_kind(NumberArray *out, int kind);      // the items of a kind that can be
                                        // researched
    void queue_of_kind(ResearchQueue *out, int kind);    // and the queue's
    // An item's entry, or -1: 0x50ec10, inline
    __forceinline int find(int item, const ResearchQueue *queue)
    {
        for (int i = 0; i < queue->count; i++) {
            if (item == queue->elements[i].field_0)
                return i;
        }
        return -1;
    }
    __forceinline const ResearchQueueEntry *entry(int item, const ResearchQueue *queue)
    {
        int at = find(item, queue);
        return at == -1 ? 0 : &queue->elements[at];
    }

    // 0x50d990, inline: its tips shown when the mouse is over them, or not
    __forceinline void show_tips(int on)
    {
        field_94 = on;
        if (field_c8) {
            int count = field_cc.count;
            for (int i = 0; i < count; i++) {
                ControlTip *tip = field_cc.elements[i];
                if (tip)
                    tip->FUN_0063ac10(on);
            }
        }
    }

    // A button that can't scroll is hidden or disabled
    __forceinline void up(int on)
    {
        if (field_e0)
            field_98->set_shown(on ? 5 : 0);
        else
            field_98->enable(on);
    }
    __forceinline void down(int on)
    {
        if (field_e0)
            field_9c->set_shown(on ? 5 : 0);
        else
            field_9c->enable(on);
    }
    // 0x50dbd0, inline
    __forceinline void set_buttons()
    {
        if (field_fc.count <= field_a8 * 2) {
            up(0);
            down(0);
        } else {
            if (first_line > 0)
                up(1);
            else
                up(0);
            if (field_b0 < field_fc.count - 1)
                down(1);
            else
                down(0);
        }
    }

    int field_94;
    Control *field_98;                  // the buttons that scroll it: up
    Control *field_9c;                  // and down
    int field_a0;                       // how wide a line is
    int field_a4;                       // and how high
    int field_a8;                       // how many rows are shown, of two lines each
    int first_line;                     // the first line shown
    int field_b0;                       // and the last
    Class_0073494c field_b4;            // the lines
    int field_c8;                       // whether it has tips (0x7466b4 at first)
    Tips field_cc;                      // the tips
    int field_e0;                       // 1: a button that can't scroll is hidden (0x78144c)
    int field_e4;                       // whether the research numbers are shown (0x7466b8 at first)
    int field_e8;                       // 1 while the right button is down,
    int field_ec;                       // and once it has moved far enough
    int field_f0;                       // where the mouse was
    int field_f4;
    int field_f8;                       // which of the four kinds of items it has
    NumberArray field_fc;               // the items
    ResearchQueue field_110;            // and the queue's entries of the kind
    int field_124;                      // 4 of the screen's 640ths
};

// The researches (0xa4 bytes; kind 12)
class Class_00734818 : public Dialog {
public:
    static const Vftable vftable;

    Class_00734818 *construct();        // the constructor
    Class_00734818 *FUN_0050b550(unsigned flags);   // the deleting destructor
    int FUN_0050b580(int paused, int page, int item);   // opened; paused: the game was already
    int FUN_0050c1e0();                 // its kind
    void FUN_0050c6b0();                // whether the game is paused, said or not
    int FUN_0050c7b0();                 // field_9c, which is then 0
    int FUN_0050c7c0();                 // field_a0, which is then 0
    int FUN_0050c7d0(int x, int y, unsigned keys);  // its slot 16: the page's first
    void FUN_0050c830();                // the player's labs changed: its pages told
    void FUN_0050c860();                // its money and its pages brought up to date

    TabControl *field_90;               // the tabs
    int field_94;                       // the money shown
    Control *field_98;                  // the text it's in
    int field_9c;
    int field_a0;
    int field_a4;                       // whether the researches are stopped, as shown
};

// A research item's place in the tree (0x44 bytes)
class ResearchNode;

// Such places, an array (0x14 bytes)
class ResearchNodeArray {
public:
    typedef ResearchNode *Element;

    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual ResearchNodeArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_006c5cd0(int size, int grow, int release);     // MFC's SetSize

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
        field_4 = 0;
        field_8 = 0;
        field_c = 0;
        field_18 = 0;
        field_40 = 0;
        field_0 = -1;
        field_10 = -1;
        field_14 = -1;
        field_34 = -1;
        field_30 = -1;
        field_3c = -1;
        field_38 = -1;
    }

    int field_0;                        // the research item, by its index
    int field_4;                        // 1 once it's done
    int field_8;                        // what's left to pay for it: its own and the one's
                                        // above it that isn't done
    int field_c;                        // and the time it takes, likewise
    int field_10;                       // the queue's entry's +4, or -1 out of the queue
    int field_14;                       // and its number there, or -1
    ResearchNode *field_18;             // the one above it
    ResearchNodeArray children;         // the ones under it
    int field_30;                       // its column
    int field_34;                       // and its row
    int field_38;                       // the same from the first shown, or -1
    int field_3c;
    int field_40;                       // 1: to be drawn again
};

// What the two maps below have inline, MFC's CMap's: their keys are words,
// whose hash is the word / 16
template <class M>
static __forceinline typename M::Entry *map_find(M &map, unsigned key)
{
    if (map.field_4) {
        for (typename M::Entry *entry = map.field_4[(key >> 4) % map.field_8]; entry;
             entry = entry->next) {
            if (entry->field_8 == key)
                return entry;
        }
    }
    return 0;
}

// NewAssoc, which the executable has at 0x56d440 too
template <class M>
static __forceinline typename M::Entry *map_new(M &map)
{
    if (!map.field_10) {
        BlockLink *block = add_pool_block(&map.field_14, map.field_18, sizeof(typename M::Entry));
        typename M::Entry *entry = (typename M::Entry *)(block + 1) + map.field_18 - 1;
        for (int i = map.field_18 - 1; i >= 0; i--, entry--) {
            entry->next = map.field_10;
            map.field_10 = entry;
        }
    }
    typename M::Entry *entry = map.field_10;
    map.field_10 = entry->next;
    map.field_c++;
    entry->field_8 = 0;
    entry->field_c = 0;
    return entry;
}

// operator []: an entry made if there's none; the new one from 0x56d440, or
// made inline
template <class M>
static __forceinline typename M::Entry *map_at(M &map, unsigned key, int called)
{
    unsigned size = map.field_8;
    unsigned hash = (key >> 4) % size;
    typename M::Entry *entry = 0;
    if (map.field_4) {
        for (entry = map.field_4[hash]; entry; entry = entry->next) {
            if (entry->field_8 == key)
                break;
        }
    }
    if (!entry) {
        if (!map.field_4) {
            map.field_4 = (typename M::Entry **)allocate_cleared(size * sizeof(typename M::Entry *));
            memset(map.field_4, 0, size * sizeof(typename M::Entry *));
            map.field_8 = size;
        }
        entry = called ? map.FUN_0056d440() : map_new(map);
        entry->field_4 = hash;
        entry->field_8 = key;
        entry->next = map.field_4[hash];
        map.field_4[hash] = entry;
    }
    return entry;
}

// RemoveAll
template <class M>
static __forceinline void map_empty(M &map)
{
    if (map.field_4) {
        for (unsigned i = 0; i < map.field_8; i++) {
            for (typename M::Entry *entry = map.field_4[i]; entry; entry = entry->next)
                ;
        }
        deallocate(map.field_4);
    }
    map.field_4 = 0;
    map.field_c = 0;
    map.field_10 = 0;
    map.field_14->free_chain();
    map.field_14 = 0;
}

// RemoveKey
template <class M>
static __forceinline void map_remove(M &map, unsigned key)
{
    if (!map.field_4)
        return;
    typename M::Entry **previous = &map.field_4[(key >> 4) % map.field_8];
    for (typename M::Entry *entry = *previous; entry; entry = entry->next) {
        if (entry->field_8 == key) {
            *previous = entry->next;
            entry->next = map.field_10;
            map.field_10 = entry;
            if (--map.field_c == 0)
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
    map.field_4 = 0;
    map.field_8 = 17;
    map.field_c = 0;
    map.field_10 = 0;
    map.field_14 = 0;
    map.field_18 = 10;
}

// Where places are while the tree is laid out, by row << 16 and column (0x1c
// bytes; the shape of MFC's CMap, vtable 0x734aac)
class Class_00734aac {
public:
    static const Vftable vftable;

    Class_00734aac *deleting_destructor(unsigned flags);  // the deleting destructor, slot 3

    struct Entry {
        Entry *next;                    // the next in its chain
        unsigned field_4;               // its hash
        unsigned field_8;               // the row and the column
        int field_c;                    // 1
    };

    Entry *FUN_0056d440();              // NewAssoc

    const Vftable *field_0;             // the vtable
    Entry **field_4;                    // the chains
    unsigned field_8;                   // how many
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // entries to a block
};

// The places by their items (0x1c bytes; the shape of MFC's CMap, vtable
// 0x734a9c)
class Class_00734a9c {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00734a9c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    struct Entry {
        Entry *next;                    // the next in its chain
        unsigned field_4;               // its hash
        unsigned field_8;               // the item
        ResearchNode *field_c;
    };

    Entry *FUN_0056d440();              // NewAssoc

    Entry **field_4;                    // the chains
    unsigned field_8;                   // how many
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // entries to a block
};

// A place's tip (0x84 bytes): its text is made again when it's about to be
// seen
class Class_00734978 : public ControlTip {
public:
    static const Vftable vftable;

    Class_00734978 *FUN_005110a0(unsigned flags);   // the deleting destructor
    int show_tip(DWORD ticks);          // slot 27: its text made again when the place's changed

    ResearchNode *field_80;             // the place
};

// The research tree (kind 14)
class ResearchTree : public Dialog {
public:
    static const Vftable vftable;

    ResearchTree *construct();          // the constructor
    ResearchTree *FUN_00511660(unsigned flags);     // the deleting destructor
    int FUN_00511940(int paused, int page, int item);   // opened, the same
    void destruct();                    // the destructor
    int FUN_00512ec0();                 // its kind
    void FUN_005138f0();                // its scrolling buttons, enabled or not
    int FUN_005136c0(int x, int y, unsigned keys);  // its slot 16: dragged with the right
                                        // button
    void FUN_00513a50(int page);        // scrolled to the right by one, or by a page
    void FUN_00513b00(int page);        // and down
    void FUN_00513bb0();                // the money brought up to date, and the queue
    void FUN_00513cb0();                // whether the game is paused, said or not
    int FUN_00513db0();                 // field_e0, which is then 0
    int FUN_00513dd0();                 // field_dc, which is then 0
    void FUN_00513df0(int column, int row);     // the first shown set
    void FUN_00513e40(ResearchNode *place, int hidden);     // a place put where it goes, and
                                        // the ones under it
    void FUN_00513f50(ResearchNode *place, int column, int row);    // drawn
    void FUN_00514390(ResearchNode *place, int column, int row);    // its tip made
    void FUN_005144e0(ResearchNode *place, const RECT *where, int column, int row);   // its lines
    // A line, upright or level, between two points. Where a thick one meets it: 1 at its left,
    // 2 at its top, 4 at its bottom
    void FUN_00514950(int left, int top, int right, int bottom, unsigned ends);
    void FUN_00515380();                // emptied
    __forceinline int last_row(ResearchNode *place);
    int FUN_005167c0(ResearchNode *place);      // the last row it or one under it is in
    void FUN_00516810(unsigned item);   // a research item done
    void FUN_005154e0();                // laid out: every item's place made
    // An item's place made, and those of the ones that need it under it
    ResearchNode *FUN_005158e0(ResearchNode *above, int item, PlayerPart *part, int race,
                               SortedNumberArray *hidden, SortedNumberArray *items,
                               ResearchQueue *queue, int column, int row, int *columns,
                               int *rows);
    void FUN_00515ea0(ResearchNode *place, Class_00734aac *taken); // where it and the ones
                                        // under it are, marked
    void FUN_00515fe0(ResearchNode *place, int first, Class_00734aac *taken);   // moved up as
                                        // far as there's room, down to a row
    int FUN_005160d0(ResearchNode *place, int by, Class_00734aac *taken);   // moved up by some
                                        // rows, or 0 if there's no room
    void FUN_005165f0(ResearchNode *place, int by, Class_00734aac *taken); // and down again
    void FUN_005168a0();                // 0x5168b0
    void FUN_005168b0();                // the queue brought up to date
    void FUN_005169c0(ResearchQueue *queue);    // where its entries aren't the same
    // A place and the ones under it: done or not, the cost, the time and the queue
    void FUN_00516ab0(ResearchNode *place, PlayerPart *part, SortedNumberArray *items,
                      ResearchQueue *queue);

    // Emptied and filled again from a column and a row
    __forceinline void scroll(int column, int row)
    {
        FUN_00515380();
        first_column = column;
        first_row = row;
        put();
        FUN_005138f0();
    }
    __forceinline void put()
    {
        for (int i = 0; i < field_90.count; i++)
            FUN_00513e40(field_90.elements[i], 0);
    }

    // A button, 0 past the end
    __forceinline Button *button(int column, int row)
    {
        int index = row * field_f8 + column;
        return index < field_124.count ? field_124.elements[index] : 0;
    }

    ResearchNodeArray field_90;         // the places that have none above them
    Class_00734a9c field_a4;            // all of them, by their items
    ResearchQueue field_c0;             // the queue shown
    int field_d4;                       // how many columns there are
    int field_d8;                       // and rows
    int field_dc;
    int field_e0;
    int field_e4;                       // the money shown
    int field_e8;                       // where the places go
    int field_ec;
    int field_f0;
    int field_f4;
    int field_f8;                       // how many columns are shown
    int field_fc;                       // and rows
    int field_100;                      // how large one is
    int first_column;                   // the first column shown
    int first_row;                      // and row
    int field_10c;                      // 1: a button that can't scroll is hidden, not
                                        // disabled (0x78144c)
    Control *field_110;                 // the money's text
    Control *field_114;                 // the buttons that scroll it: right,
    Control *field_118;                 // left,
    Control *field_11c;                 // down
    Control *field_120;                 // and up
    Buttons field_124;                  // the buttons
    ResearchNodeArray field_138;        // the places they show,
    Controls field_14c;                 // their numbers in the queue
    Tips field_160;           // and their tips
    Controls field_174;                 // the lines between them
    int field_188;                      // 1 while the right button is down,
    int field_18c;                      // and once it has moved far enough
    int field_190;                      // where the mouse was
    int field_194;
    int field_198;                      // whether the researches are stopped, as shown
};

// --- the players' dialogs (src/allies.cpp) -----------------------------------

// A player chosen for what's selected (0xa4 bytes; kind 15; resource 0x92)
class Class_00734abc : public Dialog {
public:
    static const Vftable vftable;

    Class_00734abc *construct();        // the constructor
    Class_00734abc *FUN_00516d40(unsigned flags);   // the deleting destructor
    int FUN_00516d90();                 // opened
    int FUN_00516e00();                 // its kind
    void FUN_00516f10();                // the list filled

    NumberArray field_90;               // the players' numbers, by the list's entries
};

// The alliances (0xf8 bytes; kind 16; resource 0x96)
class Class_00734b54 : public Dialog {
public:
    static const Vftable vftable;

    Class_00734b54 *construct();        // the constructor
    Class_00734b54 *FUN_005172b0(unsigned flags);   // the deleting destructor
    int FUN_00517370();                 // opened
    int FUN_005173e0();                 // its kind
    void FUN_00517740();                // brought up to date
    void FUN_00517b10();                // filled
    void FUN_005187f0();                // the first list scrolled, the others with it
    void FUN_00518820();                // the second
    void FUN_00518850();                // and the third
    void FUN_00518880(const WideText *text, int what); // a button given
    void give(const WideText *text, int what);                // the same, inline
    void FUN_005188e0(int state);       // the buttons for a player
    void FUN_00518ce0();                // an alliance offered to the player selected,
    void FUN_00518d20();                // made neutral
    void FUN_00518d60();                // or an enemy

    ListControl *field_90;              // the lists: names,
    ListControl *field_94;              // races
    ListControl *field_98;              // and what each is to the player
    Control *field_9c[4];               // the buttons
    int field_ac[4];                    // what each does: 1 an alliance offered, 2 neutral,
                                        // 3 an enemy, 4 the dialog closed; 0 nothing
    NumberArray field_bc;               // the players, by entry: their numbers,
    NumberArray field_d0;               // the names' colours less 1
    NumberArray field_e4;               // and what they were to the player: 0 offered an
                                        // alliance, 1 an ally, 2 an enemy, 3 neutral
};

// An alliance another player offers (0x94 bytes; kind 17; resource 0x97)
class Class_00734bec : public Dialog {
public:
    static const Vftable vftable;

    Class_00734bec *construct();        // the constructor
    Class_00734bec *FUN_00518dc0(unsigned flags);   // the deleting destructor
    int FUN_00518df0(int player);       // opened
    int FUN_00518e60();                 // its kind
    void FUN_00518f30();                // the question's text
    int FUN_0062f4c0();                 // field_90

    int field_90;                       // the player who offers it
};

// Units or money given to an ally (0xb8 bytes; kind 18; resource 0x98)
class Class_00734c84 : public Dialog {
public:
    static const Vftable vftable;

    Class_00734c84 *construct();        // the constructor
    Class_00734c84 *FUN_005192b0(unsigned flags);   // the deleting destructor
    int FUN_0062f4c0();                 // field_90
    int FUN_00519310(int money);        // opened
    int FUN_00519380();                 // its kind
    void FUN_00519660();                // the lists filled again if the allies have changed
    void FUN_00519690();                // its controls set
    void FUN_00519940();                // the lists filled

    int field_90;                       // 1 for money
    NumberArray field_94;               // the allies' numbers, by entry
    WORD field_a8;                      // the allies when the lists were filled, by bit
    BYTE unknown_aa[2];
    ListControl *field_ac;              // the lists: names
    ListControl *field_b0;              // and races
    Control *field_b4;                  // the button of the amount
};

// A script chosen for what's selected (0xa8 bytes; kind 23; resource 0x9f)
class Class_00734fbc : public Dialog {
public:
    static const Vftable vftable;

    Class_00734fbc *construct();        // the constructor
    Class_00734fbc *FUN_00523500(unsigned flags);   // the deleting destructor
    int FUN_00523550();                 // opened
    int FUN_005235c0();                 // its kind
    void FUN_005236f0();                // the list filled

    IdArray field_90;                   // the scripts, by entry
    int field_a4;                       // the entry the units have now: -1 none, -2 they
                                        // differ
};

// --- the statistics (src/statistics.cpp) --------------------------------------

// Class_00730980 (src/daystats.h) that sorts itself (0x18 bytes; vtables 0x7350ec and 0x734e4c)
class Class_007350ec { public: static const Vftable vftable; };
class SortedStatistics : public Class_00730980 {
public:
    static const Vftable vftable;

    typedef int (__stdcall *Compare)(const PartStatistics *a, const PartStatistics *b);

    SortedStatistics *construct(Compare compare);       // the constructor
    void sort_range(int first, int last);       // sorted, the last element with -1

    Compare field_14;                   // 0x524b20
};

// A line of a page (0x58 bytes): a number of each player's
struct Type_00734f00 {
    WideText field_0;                     // its text
    int field_4;                        // 1 if it's shown
    unsigned field_8;                   // bits; 0 and 1: a bar shows it, 2: a number,
                                        // 4: the bar's whole is another line's
    int field_c;                        // -1 at first
    int field_10;
    int field_14;                       // that line
    int field_18;                       // the player whose picture it has, by its index in the
                                        // statistics' elements, or -1
    NumberArray field_1c;               // by the player: the numbers,
    NumberArray field_30;               // how much of them is shown yet,
    NumberArray field_44;               // and how much of the bar, in hundredths

    __forceinline void destruct();      // the destructor, inline
    void FUN_0051ee80();                // and out of line
};

// A page's lines, an array (0x14 bytes)
class Class_00734f00 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00734f00 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00525f80(int size, int grow, int release);     // MFC's SetSize

    Type_00734f00 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A page of the statistics (0x110 bytes; kind 21)
class StatisticsPage : public Class_0073c5d0 {
public:
    static const Vftable vftable;

    StatisticsPage *construct(SortedStatistics *parts);     // the constructor
    StatisticsPage *FUN_0051b2a0(unsigned flags);   // the deleting destructor
    int FUN_0051b3c0(TabControl *tabs, int index, int kind);        // made, a page of the tabs
    void FUN_0051f460(int *top, int *height);   // where its first line is, and how high each
    void FUN_0051f5f0();                // its names, its texts and its bars made
    int FUN_0051ef10();                 // its kind
    int FUN_0051ef20(unsigned message, int a, int b);   // a message: whether it's done with
    void FUN_0051f080();                // the time passed, the numbers grown
    int FUN_0051f140(int part, int what);       // a number of a part's
    void FUN_005204b0(int percent);     // the numbers grown to so much of the greatest
    void FUN_005206d0();                // and back to 0

    // The numbers from 0 again, growing or not
    __forceinline void restart(int growing)
    {
        field_104 = growing;
        field_108 = 0;
    }

    int field_94;                       // which page: 0 the summary, 1 the money, 2 the units,
                                        // 3 and 4 who destroyed whose units and buildings
    SortedStatistics *field_98;         // the parts
    Class_00734f00 graph_lines;         // the lines
    NumberArray field_b0;
    NumberArray field_c4;               // the greatest number of each line that's shown
    int field_d8;                       // 1 if its columns are no wider than they need
    Controls field_dc;   // the texts
    Controls field_f0;   // and the bars
    int field_104;                      // 1 while the numbers grow
    __int64 field_108;                  // the clock when they began to, 0 at first
};

// A player's picture shown in a window (__stdcall; src/statisticspages.cpp)
extern "C" void __stdcall FUN_0051abb0(const PartStatistics *part, Dialog *window,
                                       const RECT *where);

// The statistics (0xb0 bytes; kind 20)
class Class_00734db4 : public Dialog {
public:
    static const Vftable vftable;

    __forceinline Class_00734db4 *construct();      // the constructor
    Class_00734db4 *FUN_0051a270(unsigned flags);   // the deleting destructor
    int FUN_0051a340();                 // its kind
    void FUN_0051a5e0();                // its button, its tabs and its pages made
    void FUN_0051a880();                // and the players' names

    BackgroundWindow *field_90;         // the picture behind, held
    TabControl *field_94;               // the tabs
    SortedStatistics field_98;          // the parts
};

// --- a campaign chosen (src/campaignpage.cpp) --------------------------------

// The campaigns of a kind to choose from (0xd8 bytes; kind 24; resources 0xa5 and 0x3cae
// with descriptions)
class Class_00735054 : public Dialog {
public:
    static const Vftable vftable;

    Class_00735054 *construct();        // the constructor
    Class_00735054 *FUN_005240d0(unsigned flags);   // the deleting destructor
    int FUN_00524360();                 // its kind
    void FUN_005245e0();                // its title and its list filled

    BackgroundWindow *field_90;         // the picture behind, held
    int field_94;                       // 1 the campaigns, 0 the tutorials
    Class_00730a00 field_98;            // their files,
    LSClass_0074faa4 field_ac;          // their titles
    LSClass_0074faa4 field_c0;          // and their descriptions
    ByteText field_d4;                  // the one chosen, started once it's closed
};

// --- a game saved or loaded (src/savedialog.cpp) ----------------------------

// The files' dialog (0xe0 bytes; kind 22; resources 0x9d and 0x3caa)
class Class_00734f14 : public Dialog {
public:
    static const Vftable vftable;

    Class_00734f14 *construct();        // the constructor
    Class_00734f14 *FUN_005207f0(unsigned flags);   // the deleting destructor
    int FUN_00520a60();                 // its kind
    // The files and their titles: a mission's saves (0x520a70), the others'
    // (0x5210b0), and a third kind to load (0x521530)
    void FUN_00520a70(Class_00734fac *files, WideTextArray *titles, NumberArray *numbers,
                      int *seen);
    void FUN_005210b0(Class_00734fac *files, WideTextArray *titles, NumberArray *numbers,
                      int *seen);
    void FUN_00521530(Class_00734fac *files, WideTextArray *titles, NumberArray *numbers);
    void FUN_00521ea0(ByteText *out, int number);       // a file's name, for a number
    int FUN_00522610();                 // what a question's answer leads to, once there's one
    void FUN_00522980();                // its list filled
    void FUN_00522bb0();                // saved
    void FUN_00522e10();                // loaded
    void FUN_005231e0(int question, const WideText *text);            // a question asked

    Dialog *field_90;                   // the window it was opened over, held
    int field_94;                       // 1 if it paused the game
    int field_98;                       // 1 to load, 0 to save
    int field_9c;                       // what the menu's 0x64f300 gets once it's closed
    int field_a0;                       // the question asked: 1 a file replaced, 2 deleted,
                                        // 3 loaded though the land has changed; 0 none
    int field_a4;                       // 1 unless a file has been chosen
    Class_00734fac field_a8;            // the files,
    WideTextArray field_bc;               // and their titles, by the list's entries
    ListControl *field_d0;              // the list
    WideText field_d4;                    // the title to save with, at first
    ByteText field_d8;                  // the file to load
    int field_dc;                       // the entry the question is about
};

// Opened over a window, if there's one, its place the middle if number is -1
extern "C" Class_00734f14 *__stdcall FUN_00520950(int load, int number, Dialog *over);

#endif
