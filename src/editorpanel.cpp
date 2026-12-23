// The map editor's panel: its pages made, and what they show (0x6b2c40 to
// 0x6c33d0).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"

#include "params.h"
#include "marks.h"
#include "mesh.h"

extern "C" const WCHAR DAT_007536a8[];  // %u
extern "C" const WCHAR LSDAT_00764114[];    // %d
extern "C" const WCHAR LSDAT_0077ae2c[];    // no text
extern "C" const char DAT_007545dc[];   // "translateEditorUnits"
extern "C" const char DAT_007545f4[];   // "translateEditorBuildings"
extern "C" const char DAT_00754634[];   // "translateEditorPlayer"
extern "C" const char DAT_007547f8[];   // "translateEditorMarkers"
extern "C" const char DAT_00754810[];   // "translateEditorArtefacts"
extern "C" const char DAT_0075482c[];   // "translateEditorStartingPoints"
extern "C" const char DAT_0075484c[];   // "translateEditorMarker"

// The panel's controls, by their pages
enum {
    // the objects
    BUTTON_LIFE_25 = 0x455, BUTTON_LIFE_50 = 0x456, BUTTON_LIFE_100 = 0x457,
    EDIT_NUMBER = 0x500, LIST_ENTRIES = 0x528, COMBO_RACE = 0x52a, COMBO_GROUP = 0x52b, TEXT_NUMBER = 0x55d,
    // the heights' shapes, the ground's kinds, and whether each is painted over
    BUTTON_SHAPE = 0x430, BUTTON_KIND = 0x4d8, BUTTON_OVER = 0x4e1,
    // what's laid or put on the ground
    BUTTON_RESOURCES = 0x4e0, BUTTON_GROUP_B = 0x4e9, BUTTON_GROUP_A = 0x4ee, BUTTON_WATER = 0x4f3,
    BUTTON_SINGLE = 0x506, BUTTON_LAID = 0x51f,
    // the tunnels: which sixteen, which of those, and how wide
    BUTTON_TUNNELS = 0x4b9, BUTTON_TUNNEL = 0x4bd, BUTTON_TUNNEL_SIZE = 0x4cd
};

static __forceinline Class_0073b264 *button(Class_0073b1bc *page, int id)
{
    return (Class_0073b264 *)page->FUN_0062a140(id);
}

static __forceinline Class_0073b690 *slider(Class_0073b1bc *page, int id)
{
    return (Class_0073b690 *)page->FUN_0062a140(id);
}

static __forceinline Class_0073b520 *panel_tabs()
{
    return (Class_0073b520 *)child(DAT_00a3d25c, 0x210d);
}

// A slider's range, and what a step and a page of it are
static __forceinline void set_range(Class_0073b1bc *page, int id, int low, int high, int step)
{
    slider(page, id)->FUN_00630700(low, high, 0);
    slider(page, id)->field_88 = step;
    slider(page, id)->field_8c = step;
}

// The panel's pages made, and each control shown as the editor's state is
void Class_0073cd9c::FUN_006b2c40()
{
    LSType_00715ff0 text;
    RECT place = {0, 0, 0, 0};
    int i;
    text.init();
    for (i = 0; i < 9; i++)
        set_window(field_14d4[i], (Class_0073b1bc *)DAT_0073cd98);
    panel_tabs()->FUN_006679c0(&place);
    if (place.bottom - place.top > place.right - place.left || !FUN_006b6ca0(field_14d4)) {
        text.release();
        return;
    }
    panel_tabs()->FUN_00639e80(field_14f8);

    // The ground's kinds
    button(field_14d4[0], field_8a8 + 0x4d8)->FUN_0062d470(1);
    set_range(field_14d4[0], 0x420, 0, 4, 1);
    slider(field_14d4[0], 0x420)->FUN_006307c0(DAT_00753b80);

    // Its heights
    button(field_14d4[1], field_894 + 0x430)->FUN_0062d470(1);
    set_range(field_14d4[1], 0x449, 0, 4, 1);
    slider(field_14d4[1], 0x449)->FUN_006307c0(DAT_00753b80);
    slider(field_14d4[1], 0x421)->FUN_006307c0(5);
    set_range(field_14d4[1], 0x421, 5, 30, 5);
    slider(field_14d4[1], 0x421)->FUN_006307c0(field_89c);

    // What's laid on it
    set_range(field_14d4[3], 0x48e, 1, 4, 1);
    slider(field_14d4[3], 0x48e)->FUN_006307c0(DAT_00753b80 >= 1 ? DAT_00753b80 : 1);

    // The objects; choosing the first group mustn't change the mode
    Class_0073b744 *groups = (Class_0073b744 *)field_14d4[2]->FUN_0062a140(0x52a);
    field_8b8 = 0;
    groups->FUN_006391b0(0);
    unsigned mode = DAT_00a66a1c & 0x3ffc0;
    FUN_006c0620(field_14d4[2], 0x52a);
    if ((DAT_00a66a1c & 0x3ffc0) != mode)
        FUN_006a7110(mode);
    switch (field_8e4) {
    case 25:
        button(field_14d4[2], 0x455)->FUN_0062d470(1);
        break;
    case 50:
        button(field_14d4[2], 0x456)->FUN_0062d470(1);
        break;
    case 100:
        button(field_14d4[2], 0x457)->FUN_0062d470(1);
        break;
    }
    button(field_14d4[2], 0x454)->FUN_0062d470(field_8e8);

    if (DAT_00a66a1c & 0x8000) {
        for (i = 0; i < 5; i++)
            if (field_b7c & 1 << i)
                button(field_14d4[3], i + 0x4e9)->FUN_0062d470(1);
    } else if (DAT_00a66a1c & 0x10000) {
        for (i = 0; i < 5; i++)
            if (field_e00 & 1 << i)
                button(field_14d4[3], i + 0x4ee)->FUN_0062d470(1);
    } else if (DAT_00a66a1c & 0x2000)
        button(field_14d4[3], field_f7c + 0x506)->FUN_0062d470(1);
    else if (DAT_00a66a1c & 0x800)
        button(field_14d4[3], field_1018 + 0x51f)->FUN_0062d470(1);
    else if (DAT_00a66a1c & 0x40)
        button(field_14d4[3], 0x4e0)->FUN_0062d470(1);
    else if (DAT_00a66a1c & 0x4000)
        button(field_14d4[3], 0x4f3)->FUN_0062d470(1);
    LS_00408f00(&text, DAT_007536a8, (unsigned)(field_8f4 * DAT_007411a0) / DAT_0074119c);
    field_14d4[3]->FUN_0062afc0(0x52d, &text);

    // The tunnels
    button(field_14d4[4], 0x4b9)->FUN_0062d470(1);
    button(field_14d4[4], 0x4cd)->FUN_0062d470(1);

    set_range(field_14d4[5], 0x519, 100, 1000, 100);
    slider(field_14d4[5], 0x519)->FUN_006307c0(1000);
    set_range(field_14d4[5], 0x51b, 1, 10, 1);
    slider(field_14d4[5], 0x51b)->FUN_006307c0(5);
    button(field_14d4[6], 0x51c)->FUN_0062d470(1);
    button(field_14d4[6], 0x51e)->FUN_0062d470(1);
    text.release();
}

// --- the combo boxes --------------------------------------------------------

static __forceinline Class_0073b744 *combo(Class_0073b1bc *page, int id)
{
    return (Class_0073b744 *)page->FUN_0062a140(id);
}

static __forceinline void add_line(Class_0073b744 *box, LSType_00715ff0 &text, const char *key)
{
    look_up_text(&text, key);
    Class_0073c3d4 *list = box->field_6c;
    list->FUN_006326d0(list->field_78.field_8, text.field_0->field_c, 0);
}

static __forceinline void show_dialog(int show)
{
    if (DAT_00a469c4)
        DAT_00a469c4->FUN_00629520(show);
}

__forceinline void Class_0073cd9c::drop_chosen()
{
    clear(field_8ec, DAT_0073cd98);
}

// A building shown at the mouse taken away
__forceinline void Class_0073cd9c::hide_building()
{
    if (!(DAT_00a66a1c & (PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS)) && field_8b8 > 0 && field_8c4 >= 0
        && field_8ec && is_kind(field_8ec, 0x10101))
        field_3c.FUN_0053b500();
}

// The number an object is put with shown, and what it's a number of
static __forceinline void show_number(Class_0073b1bc *window, LSType_00715ff0 &text, const char *key,
                                      int number)
{
    look_up_text(&text, key);
    window->FUN_0062afc0(TEXT_NUMBER, &text);
    LS_00408f00(&text, LSDAT_00764114, number);
    window->FUN_0062afc0(EDIT_NUMBER, &text);
    DAT_00a30474[0] = 0x3b;
}

// A line of the objects' two combo boxes chosen: whose they are (a race's, or
// nobody's), or which group of them
void Class_0073cd9c::FUN_006c0620(Class_0073b1bc *window, int id)
{
    int line = combo(window, id)->field_6c->selection();
    LSType_00715ff0 text;
    text.init();
    switch (id) {
    case COMBO_GROUP:
        hide_building();
        if (!field_8b8) {
            switch (line) {
            case 0:                     // starting points
                field_8c4 = -1;
                DAT_00a66a1c = DAT_00a66a1c & ~(PUT_MARKERS | PUT_ARTEFACTS) | PUT_POINTS;
                FUN_006a7110(MODE_OBJECTS);
                drop_chosen();
                field_8bc = 0;
                FUN_006afac0();
                FUN_006ae700();
                show_number(window, text, DAT_00754634, field_8e0);
                break;
            case 1:                     // buildings
                field_8c4 = -1;
                DAT_00a66a1c &= ~(PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS);
                FUN_006a7110(MODE_OBJECTS);
                field_8bc = 0;
                drop_chosen();
                FUN_006ae700();
                show_number(window, text, DAT_00754634, field_8e0);
                break;
            case 2:                     // artefacts
                field_8c4 = -1;
                DAT_00a66a1c = DAT_00a66a1c & ~(PUT_POINTS | PUT_MARKERS) | PUT_ARTEFACTS;
                drop_chosen();
                FUN_006afac0();
                FUN_006ae700();
                FUN_006a7110(MODE_OBJECTS);
                field_8bc = 0;
                field_87c = 1;
                break;
            case 3:                     // markers
                field_8c4 = -1;
                DAT_00a66a1c = DAT_00a66a1c & ~(PUT_POINTS | PUT_ARTEFACTS) | PUT_MARKERS;
                field_8bc = 0;
                drop_chosen();
                FUN_006afac0();
                FUN_006ae700();
                FUN_006a7110(MODE_OBJECTS);
                show_number(window, text, DAT_0075484c, field_1108);
                break;
            default:
                text.release();
                return;
            }
        } else {
            switch (line) {
            case 0:                     // the race's buildings,
                field_8c4 = -1;
                DAT_00a66a1c &= ~(PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS);
                FUN_006a7110(MODE_OBJECTS);
                field_8bc = 0;
                drop_chosen();
                FUN_006ae700();
                show_number(window, text, DAT_00754634, field_8e0);
                break;
            case 1:                     // or its units
                drop_chosen();
                field_8c4 = -1;
                field_8c8 = -1;
                DAT_00a66a1c &= ~(PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS);
                FUN_006a7110(MODE_UNITS);
                field_8bc = 0;
                field_87c = 0;
                show_number(window, text, DAT_00754634, field_8e0);
                break;
            }
        }
        FUN_006bd650(line, field_8b8);
        break;

    case COMBO_RACE:
        hide_building();
        field_8c4 = -1;
        if (!field_8b8 && line != 3) {
            // From nobody's to a race's: there are other groups
            Class_0073b744 *groups = combo(field_14d4[2], COMBO_GROUP);
            LSType_00715ff0 name;
            name.init();
            groups->field_6c->FUN_006350c0();
            groups->field_68->FUN_0062b8a0(LSDAT_0077ae2c);
            add_line(groups, name, DAT_007545f4);
            add_line(groups, name, DAT_007545dc);
            field_8b8 = line + 1;
            combo(window, COMBO_GROUP)->FUN_006391b0(0);
            FUN_006c0620(window, COMBO_GROUP);
            name.release();
        } else if (field_8b8 && line == 3) {
            Class_0073b744 *groups = combo(field_14d4[2], COMBO_GROUP);
            groups->field_6c->FUN_006350c0();
            groups->field_68->FUN_0062b8a0(LSDAT_0077ae2c);
            add_line(groups, text, DAT_0075482c);
            add_line(groups, text, DAT_007545f4);
            add_line(groups, text, DAT_00754810);
            add_line(groups, text, DAT_007547f8);
            field_8b8 = 0;
            combo(window, COMBO_GROUP)->FUN_006391b0(0);
            FUN_006c0620(window, COMBO_GROUP);
        } else {
            int group = combo(field_14d4[2], COMBO_GROUP)->field_6c->selection();
            field_8b8 = line == 3 ? 0 : line + 1;
            FUN_006bd650(group, field_8b8);
            field_8bc = 0;
            field_87c = 0;
            drop_chosen();
        }
        switch (field_8b8) {
        case 0: DAT_00a30474[0] = 0x3b; break;
        case 1: DAT_00a30474[0] = 0x38; break;
        case 2: DAT_00a30474[0] = 0x39; break;
        case 3: DAT_00a30474[0] = 0x3a; break;
        default: DAT_00a30474[0] = 0; break;
        }
        break;
    }
    if (DAT_00a469c4 && !(DAT_00a66a1c & (PUT_POINTS | PUT_MARKERS))) {
        // Nothing chosen yet to show in the window beside the panel
        Class_0073bd58 *view = (Class_0073bd58 *)DAT_00a469c4->FUN_0062a140(0x3e8);
        if (view) {
            NineMeshes meshes;
            for (int i = 0; i < 5; i++)
                view->FUN_0062f060(i);
            view->FUN_0062ec80(meshes.field_0, 0, 0, 0.5f, 0, 0, 0);
            meshes.drop();
        }
    }
    text.release();
}

// --- the pages --------------------------------------------------------------

static __forceinline int is_pressed(Class_0073b1bc *page, int id)
{
    return button(page, id)->FUN_0062d460();
}

// The first of some buttons that's pressed: count if none is
static __forceinline int first_pressed(Class_0073b1bc *page, int first, int count)
{
    int i;
    for (i = 0; i < count; i++)
        if (is_pressed(page, first + i))
            break;
    return i;
}

static __forceinline void hide_dialog()
{
    show_dialog(0);
}

// A page of the panel shown: the mode its buttons say
void Class_0073cd9c::FUN_006c1190(Class_0073b1bc *window, int page)
{
    int i;
    switch (page) {
    case 0:
        field_14f8 = 0;
        if (!(DAT_00a66a1c & MODE_KINDS))
            FUN_006a7110(MODE_KINDS);
        hide_dialog();
        break;
    case 1:
        field_14f8 = 1;
        if (!(DAT_00a66a1c & MODE_HEIGHTS))
            FUN_006a7110(MODE_HEIGHTS);
        hide_dialog();
        break;
    case 2: {
        field_14f8 = 2;
        int group = combo(field_14d4[2], COMBO_GROUP)->field_6c->selection();
        if (!field_8b8 || !group) {
            if (!(DAT_00a66a1c & MODE_OBJECTS)) {
                FUN_006a7110(MODE_OBJECTS);
                FUN_006afac0();
                FUN_006ae700();
            }
        } else if (group == 1) {
            if (!(DAT_00a66a1c & MODE_UNITS))
                FUN_006a7110(MODE_UNITS);
            FUN_006ae700();
        }
        if (DAT_00a66a1c & MODE_UNITS && field_8c8 >= 0
            && field_8c8 < ((Class_0073b8b0 *)field_14d4[2]->FUN_0062a140(LIST_ENTRIES))->field_78.field_8) {
            ((Class_0073b8b0 *)field_14d4[2]->FUN_0062a140(LIST_ENTRIES))->FUN_00634dc0(field_8c8);
            show_dialog(5);
        } else if (field_8ec && field_8c4 >= 0
                   && field_8c4
                          < ((Class_0073b8b0 *)field_14d4[2]->FUN_0062a140(LIST_ENTRIES))->field_78.field_8) {
            ((Class_0073b8b0 *)field_14d4[2]->FUN_0062a140(LIST_ENTRIES))->FUN_00634dc0(field_8c4);
            show_dialog(5);
        }
        FUN_0047fe90(0, 1);
        clear(field_101c, DAT_0073cd98);
        clear(field_e04, DAT_0073cd98);
        break;
    }
    case 3:
        field_14f8 = 3;
        i = first_pressed(window, BUTTON_GROUP_A, 5);
        if (i < 5) {
            FUN_006a7110(MODE_GROUP_A);
            DAT_00753b80 = field_8b4;
            field_e00 |= 1 << i;
            for (; i < 5; i++)
                if (is_pressed(window, BUTTON_GROUP_A + i))
                    field_e00 |= 1 << i;
        }
        i = first_pressed(window, BUTTON_GROUP_B, 5);
        if (i < 5) {
            FUN_006a7110(MODE_GROUP_B);
            DAT_00753b80 = field_8b4;
            field_b7c |= 1 << i;
            for (; i < 5; i++)
                if (is_pressed(window, BUTTON_GROUP_B + i))
                    field_b7c |= 1 << i;
        }
        if (first_pressed(window, BUTTON_SINGLE, 3) < 3) {
            FUN_006a7110(MODE_SINGLE);
            return;
        }
        if (first_pressed(window, BUTTON_LAID, 4) < 4) {
            FUN_006a7110(MODE_LAID);
            return;
        }
        if (is_pressed(window, BUTTON_WATER)) {
            FUN_006a7110(MODE_WATER);
            hide_dialog();
        } else if (is_pressed(window, BUTTON_RESOURCES)) {
            FUN_006a7110(MODE_RESOURCES);
            DAT_00753b80 = field_8b4;
            hide_dialog();
        } else if (!(DAT_00a66a1c & (MODE_GROUP_A | MODE_GROUP_B | MODE_SINGLE | MODE_LAID)))
            hide_dialog();
        else if (DAT_00a469c4) {
            show_dialog(5);
            FUN_006c16e0(0, 0);
        } else
            FUN_006c5070(0x10000000);
        break;
    case 4:
        field_14f8 = 4;
        FUN_006a7110(MODE_TUNNELS);
        hide_dialog();
        break;
    case 5:
    case 6:
        field_14f8 = 5;
        hide_dialog();
        break;
    }
}

// --- the buttons ------------------------------------------------------------

static __forceinline void press(Class_0073b1bc *page, int id, int pressed)
{
    button(page, id)->FUN_0062d470(pressed);
}

// Some buttons no longer pressed
static __forceinline void unpress(Class_0073b1bc *page, int first, int count)
{
    for (int id = first; id <= first + count - 1; id++)
        press(page, id, 0);
}

static __forceinline void unpress_ground(Class_0073b1bc *page)
{
    press(page, BUTTON_RESOURCES, 0);
    press(page, BUTTON_WATER, 0);
}

// A mesh put in a place that holds one
static __forceinline Class_0073ae94 *hold_mesh(Class_0073ae94 *&place, const char *name)
{
    Class_0073ae94 *mesh = FUN_005ef7a0(name);
    if (place)
        place->FUN_005efa20();
    place = mesh;
    return mesh;
}

// A button of the panel pressed. Those of the ground's things show what's
// chosen in the window beside it: the first in the middle, up to four others
// around it
void Class_0073cd9c::FUN_006c16e0(Class_0073b1bc *window, int id)
{
    int i;
    if (id >= BUTTON_KIND && id <= BUTTON_KIND + 7) {
        FUN_006a7890(id - BUTTON_KIND);
        return;
    }
    if (id >= BUTTON_SHAPE && id <= BUTTON_SHAPE + 10) {
        FUN_006a7970(id - BUTTON_SHAPE);
        return;
    }
    if (id >= BUTTON_OVER && id <= BUTTON_OVER + 7) {
        DAT_00753b60[id - BUTTON_OVER] = 1 - DAT_00753b60[id - BUTTON_OVER];
        return;
    }
    if (id >= BUTTON_GROUP_B && id <= BUTTON_GROUP_B + 4) {
        i = id - BUTTON_GROUP_B;
        if (field_b54[i] <= 0) {
            press(window, id, 0);
            return;
        }
        if (!(DAT_00a66a1c & MODE_GROUP_B)) {
            FUN_006a7110(MODE_GROUP_B);
            unpress(window, BUTTON_GROUP_A, 5);
            unpress(window, BUTTON_SINGLE, 3);
            unpress(window, BUTTON_LAID, 4);
            unpress_ground(window);
        }
        if (is_pressed(window, id))
            field_b7c |= 1 << i;
        else
            field_b7c &= ~(1 << i);
        DAT_00753b80 = field_8b4;
    } else if (id >= BUTTON_GROUP_A && id <= BUTTON_GROUP_A + 4) {
        i = id - BUTTON_GROUP_A;
        if (field_dd8[i] <= 0) {
            press(window, id, 0);
            return;
        }
        if (!(DAT_00a66a1c & MODE_GROUP_A)) {
            FUN_006a7110(MODE_GROUP_A);
            unpress(window, BUTTON_GROUP_B, 5);
            unpress(window, BUTTON_LAID, 4);
            unpress(window, BUTTON_SINGLE, 3);
            unpress_ground(window);
        }
        if (is_pressed(window, id))
            field_e00 |= 1 << i;
        else
            field_e00 &= ~(1 << i);
        DAT_00753b80 = field_8b4;
    } else if (id >= BUTTON_SINGLE && id <= BUTTON_SINGLE + 2) {
        i = id - BUTTON_SINGLE;
        if (!field_f70[i]) {
            press(window, id, 0);
            FUN_006a7110(0);
        } else if (!(DAT_00a66a1c & MODE_SINGLE)) {
            FUN_006a7110(MODE_SINGLE);
            unpress(window, BUTTON_GROUP_A, 5);
            unpress(window, BUTTON_GROUP_B, 5);
            unpress(window, BUTTON_LAID, 4);
            unpress_ground(window);
        }
        if (field_f70[i])
            field_f7c = i;
    } else if (id >= BUTTON_LAID && id <= BUTTON_LAID + 3) {
        if (!(DAT_00a66a1c & MODE_LAID)) {
            FUN_006a7110(MODE_LAID);
            unpress(window, BUTTON_GROUP_A, 5);
            unpress(window, BUTTON_GROUP_B, 5);
            unpress(window, BUTTON_SINGLE, 3);
            unpress_ground(window);
        }
        field_1018 = id - BUTTON_LAID;
    } else if (id >= BUTTON_LIFE_25 && id <= BUTTON_LIFE_100) {
        switch (id) {
        case BUTTON_LIFE_25:
            press(window, BUTTON_LIFE_25, 1);
            press(window, BUTTON_LIFE_100, 0);
            press(window, BUTTON_LIFE_50, 0);
            field_8e4 = 25;
            break;
        case BUTTON_LIFE_50:
            press(window, BUTTON_LIFE_50, 1);
            press(window, BUTTON_LIFE_100, 0);
            press(window, BUTTON_LIFE_25, 0);
            field_8e4 = 50;
            break;
        case BUTTON_LIFE_100:
            field_8e4 = 100;
            press(window, BUTTON_LIFE_100, 1);
            press(window, BUTTON_LIFE_50, 0);
            press(window, BUTTON_LIFE_25, 0);
            break;
        }
        return;
    } else if (id >= BUTTON_TUNNELS && id <= BUTTON_TUNNELS + 3) {
        field_f80 = id - BUTTON_TUNNELS;
        return;
    } else if (id >= BUTTON_TUNNEL && id <= BUTTON_TUNNEL + 15) {
        if (is_pressed(window, id))
            field_f84 |= 1 << (id - BUTTON_TUNNEL);
        else
            field_f84 &= ~(1 << (id - BUTTON_TUNNEL));
        return;
    } else if (id >= BUTTON_TUNNEL_SIZE && id <= BUTTON_TUNNEL_SIZE + 2) {
        field_f88 = id - BUTTON_TUNNEL_SIZE;
        DAT_00753b80 = field_f88;
        FUN_006a6e30(2);
        return;
    } else if (id) {
        FUN_006c2270(window, id);
        if (field_14f8 == 3 && DAT_00a469c4 && DAT_00a66a1c & (MODE_RESOURCES | MODE_WATER))
            DAT_00a469c4->FUN_00629520(0);
        return;
    }

    if (!DAT_00a469c4)
        FUN_006c5070(0x10000000);
    float turned = 0;
    int entries[5] = {-1, -1, -1, -1, -1};
    if (DAT_00a66a1c & MODE_GROUP_A) {
        turned = 1;
        for (i = 0; i < 5; i++)
            if (field_e00 & 1 << i)
                entries[i] = DAT_00767ac0.FUN_004ba660(field_b80[i].field_0);
    } else if (DAT_00a66a1c & MODE_GROUP_B) {
        for (i = 0; i < 5; i++)
            if (field_b7c & 1 << i)
                entries[i] = DAT_00767ac0.FUN_004ba660(field_8fc[i].field_0);
    } else if (DAT_00a66a1c & MODE_SINGLE)
        entries[0] = DAT_00767ac0.FUN_004ba660(field_e08[field_f7c].field_0);
    else if (DAT_00a66a1c & MODE_LAID)
        entries[0] = DAT_00767ac0.FUN_004ba660(field_f98[field_1018]);
    Class_0073bd58 *view = (Class_0073bd58 *)DAT_00a469c4->FUN_0062a140(0x3e8);
    NineMeshes middle, around;
    int count = 0;
    for (i = 0; i < 5; i++)
        view->FUN_0062f060(i);
    for (i = 0; i < 5; i++) {
        if (entries[i] == -1)
            continue;
        Type_00550230 *values = DAT_00767ac0.values_by_id(entries[i]);
        if (!values || !hold_mesh(middle.field_0[0] ? around.field_0[count++] : middle.field_0[0], values[1].text)) {
            around.drop();
            middle.drop();
            return;
        }
    }
    view->FUN_0062ec80(middle.field_0, 0, 6.0f, 0, turned, 0, 0.8f);
    while (--count >= 0) {
        float across, down;
        switch (count) {
        case 0: across = -0.5f; down = 0.5f; break;
        case 1: across = 0.5f; down = 0.5f; break;
        case 2: across = 0.5f; down = -0.5f; break;
        case 3: across = -0.5f; down = -0.5f; break;
        default: across = 0; down = 0; break;
        }
        view->FUN_0062ee60(count, around.field_0[count], 0, 0, 0, across, down, 0);
    }
    view->FUN_0062ed00(-0.1f, 0, 0);
    DAT_00a469c4->FUN_00629520(5);
    around.drop();
    middle.drop();
}

// --- the buttons that do something at once ----------------------------------

enum {
    BUTTON_SCATTER = 0x41c, BUTTON_UNSCATTER = 0x41d, BUTTON_ALIVE = 0x454, BUTTON_PAINT_ALL = 0x490,
    BUTTON_SMOOTH = 0x4d4, BUTTON_WATER_BACK = 0x4d6, BUTTON_MARK_TUNNELS = 0x4d7, BUTTON_ADD = 0x4f4,
    BUTTON_4F5 = 0x4f5, BUTTON_LESS = 0x501, BUTTON_MORE = 0x502, BUTTON_KINDS_BY_HEIGHT = 0x516,
    BUTTON_517 = 0x517, BUTTON_FRACTAL = 0x518, SLIDER_HEIGHT = 0x519, BUTTON_NOISE = 0x51a,
    SLIDER_ROUGHNESS = 0x51b, BUTTON_CAMERA_BORDER = 0x51c, BUTTON_CAMERA_FAR = 0x51d,
    BUTTON_CAMERA_NEAR = 0x51e, BUTTON_DIG = 0x524, BUTTON_ADDED = 0x525, BUTTON_526 = 0x526,
    BUTTON_HEIGHTS_BACK = 0x529, BUTTON_52C = 0x52c, TEXT_WORTH = 0x52d, BUTTON_PLAYERS = 0x52f,
    BUTTON_NO_WATER = 0x56d
};

extern "C" const char DAT_00740cb0[];   // %d
extern "C" const char DAT_007544a0[];   // %s # %s %s %s %s
extern "C" const char DAT_00754864[];   // %1.1f,%1.1f
extern "C" int DAT_007510a0;            // the camera's: whether it stays within the level's border,
extern "C" float DAT_007510ac;          // its greatest distance,
extern "C" float DAT_007510b4;          // and how it follows the ground
extern "C" float DAT_007510b8;
extern "C" float DAT_007510bc;

extern "C" int FUN_006b6280();
extern "C" int __stdcall FUN_006b63e0(const char *text, int flat);
extern "C" void __stdcall FUN_006bd520(int);
extern "C" void __stdcall FUN_006b1160(int left, int top, int right, int bottom);
extern "C" void __stdcall FUN_006b99b0(int shown);
extern "C" void FUN_006bf560();
extern "C" int __stdcall FUN_006abd00(Class_0073a940 *level, RECT tiles, int layer);

const WORD WATER_BITS = 0x1fff;

// The ground's heights kept, for BUTTON_HEIGHTS_BACK
static __forceinline void keep_heights()
{
    const Class_0073a940 *level = DAT_00767abc;
    for (int y = level->field_8.top; y < level->field_8.bottom; y++)
        for (int x = level->field_8.left; x < level->field_8.right; x++)
            DAT_00a469ec[y][x] = DAT_0099c8b8[y][x];
}

// After the whole ground has changed: its kinds, its bounds, its slopes and
// the water found again
__forceinline void Class_0073cd9c::settle_ground()
{
    RECT all = DAT_00767abc->field_8;
    FUN_006af330(&all);
    FUN_006ab5f0(1);
    FUN_006c3d80(DAT_00767abc->field_8, 0, 0x200);
    const RECT &edges = DAT_00767abc->field_8;
    FUN_006b1160(edges.left, edges.top, edges.right, edges.bottom);
}

static __forceinline void choose_entry(Class_0073b1bc *window, int line)
{
    ((Class_0073b8b0 *)window->FUN_0062a140(LIST_ENTRIES))->FUN_00634dc0(line);
}

// Which line of the list a marker's is: -1 if there's no such marker
static __forceinline int marker_line(int number)
{
    int x, y;
    unsigned z;
    WORD w;
    int line = -1;
    if (DAT_00767abc->FUN_00562890(number, &x, &y, &z, &w))
        for (int i = 0; i <= number; i++)
            if (DAT_00767abc->FUN_00562890(i, &x, &y, &z, &w))
                line++;
    return line;
}

// And a player's starting point's
static __forceinline int point_line(int player)
{
    Class_0073a940 *level = DAT_00767abc;
    int line = -1;
    if (starting_x(level, player) >= 0)
        for (int i = 0; i <= player; i++)
            if (starting_x(level, i) >= 0)
                line++;
    return line;
}

// The number of the marker or the player to put with, one more or less
__forceinline void Class_0073cd9c::change_number(Class_0073b1bc *window, int more)
{
    char text[8];
    if (DAT_00a66a1c & PUT_MARKERS) {
        if (more ? field_1108 < 0x3ff : field_1108 > 0)
            field_1108 += more ? 1 : -1;
        sprintf(text, DAT_00740cb0, field_1108);
        choose_entry(window, marker_line(field_1108));
    } else {
        if (more ? field_8e0 < 14 : field_8e0 > 0)
            field_8e0 += more ? 1 : -1;
        sprintf(text, DAT_00740cb0, field_8e0);
        if (DAT_00a66a1c & PUT_POINTS)
            choose_entry(window, point_line(field_8e0));
    }
    window->LS_00637590(EDIT_NUMBER, text);
}

void Class_0073cd9c::FUN_006c2270(Class_0073b1bc *window, int id)
{
    int x, y;
    switch (id) {
    case BUTTON_RESOURCES:
        unpress(window, BUTTON_GROUP_A, 5);
        unpress(window, BUTTON_GROUP_B, 5);
        unpress(window, BUTTON_LAID, 4);
        press(window, BUTTON_WATER, 0);
        press(window, BUTTON_SINGLE + 1, 0);
        press(window, BUTTON_SINGLE, 0);
        press(window, BUTTON_SINGLE + 2, 0);
        if (!(DAT_00a66a1c & MODE_RESOURCES))
            FUN_006a7110(MODE_RESOURCES);
        DAT_00753b80 = field_8b4;
        break;
    case BUTTON_WATER:
        unpress(window, BUTTON_GROUP_A, 5);
        unpress(window, BUTTON_GROUP_B, 5);
        unpress(window, BUTTON_LAID, 4);
        press(window, BUTTON_RESOURCES, 0);
        press(window, BUTTON_SINGLE + 1, 0);
        press(window, BUTTON_SINGLE, 0);
        press(window, BUTTON_SINGLE + 2, 0);
        if (!(DAT_00a66a1c & MODE_WATER))
            FUN_006a7110(MODE_WATER);
        break;
    case BUTTON_ADD:
        if (DAT_00a66a1c & 0x10)
            DAT_00a66a1c &= ~0x10;
        else
            DAT_00a66a1c |= 0x10;
        break;
    case BUTTON_4F5:
        DAT_00a66a20 = !DAT_00a66a20;
        break;
    case BUTTON_WATER_BACK:             // the water as it was kept
        if (DAT_00a66a1c & MODE_WATER) {
            Class_0073a940 *level = DAT_00767abc;
            for (y = level->field_8.top; y < level->field_8.bottom; y++)
                for (x = level->field_8.left; x < level->field_8.right; x++) {
                    DAT_008180a0[y][x] = DAT_00a469ec[y][x] | DAT_008180a0[y][x] & ~WATER_BITS;
                    tell_map(2, x, y, 0);
                }
            DAT_00767abc->FUN_00561180(&level->field_8, 0);
            press(field_14d4[3], BUTTON_WATER, 1);
            FUN_006b1160(level->field_8.left, level->field_8.top, level->field_8.right,
                         level->field_8.bottom);
        }
        press(field_14d4[3], BUTTON_WATER_BACK, 0);
        break;
    case BUTTON_ALIVE:
        field_8e8 = 100 - field_8e8;
        break;
    case BUTTON_PAINT_ALL:
        FUN_006b51c0();
        break;
    case BUTTON_SCATTER: {              // a point of the kind's in each square of the brush's size
        RECT edges = DAT_00767abc->field_8;
        int apart = field_8b0 + 4;
        for (y = edges.top; y < edges.bottom - 1; y += apart)
            for (x = edges.left; x < edges.right - 1; x += apart) {
                int at_x = x + (int)(land_random() * (float)apart * (1 / 32767.0f));
                int at_y = y + (int)(land_random() * (float)apart * (1 / 32767.0f));
                if (at_x < edges.right - 1 && at_y < edges.bottom - 1)
                    FUN_006acc90(-1, 1, at_x, at_y);
            }
        break;
    }
    case BUTTON_UNSCATTER: {            // and none
        RECT edges = DAT_00767abc->field_8;
        for (y = edges.top; y < edges.bottom; y++)
            for (x = edges.left; x < edges.right; x++)
                FUN_006acc90(-1, 0, x, y);
        break;
    }
    case BUTTON_SMOOTH:
        FUN_006c3d80(DAT_00767abc->field_8, 0, 0x200);
        break;
    case BUTTON_MARK_TUNNELS:
        field_f8c = is_pressed(field_14d4[4], BUTTON_MARK_TUNNELS);
        FUN_006b99b0(field_f8c);
        break;
    case BUTTON_MORE:
        change_number(window, 1);
        break;
    case BUTTON_LESS:
        change_number(window, 0);
        break;
    case BUTTON_KINDS_BY_HEIGHT:
        FUN_006ba4c0(DAT_00767abc->field_8);
        press(window, BUTTON_KINDS_BY_HEIGHT, 0);
        break;
    case BUTTON_517: {
        FUN_006b6280();
        RECT all = DAT_00767abc->field_8;
        FUN_006af330(&all);
        press(window, BUTTON_517, 0);
        break;
    }
    case BUTTON_FRACTAL: {              // the ground made at random: its height and how rough
        int height = slider(window, SLIDER_HEIGHT)->field_98;
        int rough = slider(window, SLIDER_ROUGHNESS)->field_98;
        char text[40];
        sprintf(text, DAT_00754864, 1.26f - rough * 0.06f, (double)height);
        keep_heights();
        FUN_006b63e0(text, !is_pressed(window, BUTTON_ADDED));
        settle_ground();
        break;
    }
    case BUTTON_NOISE: {
        float height = (float)slider(window, SLIDER_HEIGHT)->field_98;
        float rough = slider(window, SLIDER_ROUGHNESS)->field_98 * 0.027f + 0.22f;
        keep_heights();
        FUN_006b5ca0(8, height, rough, !is_pressed(window, BUTTON_ADDED));
        settle_ground();
        break;
    }
    case BUTTON_CAMERA_BORDER:
        DAT_007510a0 = is_pressed(window, BUTTON_CAMERA_BORDER);
        break;
    case BUTTON_CAMERA_FAR:
    case BUTTON_CAMERA_NEAR: {
        int far_one;
        if (id == BUTTON_CAMERA_FAR) {
            far_one = is_pressed(window, BUTTON_CAMERA_FAR);
            press(window, BUTTON_CAMERA_NEAR, !far_one);
        } else {
            far_one = !is_pressed(window, BUTTON_CAMERA_NEAR);
            press(window, BUTTON_CAMERA_FAR, far_one);
        }
        if (far_one)
            DAT_007510ac = 40;
        else {
            DAT_007510ac = 16;
            DAT_007510b4 = 0.0001f;
            DAT_007510b8 = 0.0001f;
            DAT_007510bc = 10;
        }
        break;
    }
    case BUTTON_DIG:                    // a tunnel dug from one tile to another
        if (is_pressed(window, BUTTON_DIG)) {
            field_874 = 1;
            if (field_f88 > 1)
                field_3c.FUN_00539450(2);
            else
                field_3c.FUN_00539490(2);
        } else {
            field_3c.FUN_0053b500();
            field_874 = 0;
            DAT_00a30474[0] = 12;
            DAT_00a30474[1] = 13;
            DAT_00a30474[2] = 12;
        }
        break;
    case BUTTON_526:
        keep_heights();
        FUN_006bd520(0);
        FUN_006c3d80(DAT_00767abc->field_8, 0, 0x200);
        break;
    case BUTTON_HEIGHTS_BACK: {
        Class_0073a940 *level = DAT_00767abc;
        for (y = level->field_8.top; y < level->field_8.bottom; y++)
            for (x = level->field_8.left; x < level->field_8.right; x++)
                set_ground(x, y, DAT_00a469ec[y][x]);
        DAT_00767abc->FUN_00561180(&level->field_8, 0);
        press(window, BUTTON_HEIGHTS_BACK, 0);
        break;
    }
    case BUTTON_52C:
        field_f94 = is_pressed(window, BUTTON_52C);
        break;
    case BUTTON_PLAYERS:
        FUN_006bf630(0);
        FUN_006bf560();
        break;
    case BUTTON_NO_WATER: {
        Class_0073a940 *level = DAT_00767abc;
        for (y = level->field_8.top; y < level->field_8.bottom; y++)
            for (x = level->field_8.left; x < level->field_8.right; x++) {
                DAT_008180a0[y][x] &= ~WATER_BITS;
                tell_map(2, x, y, 0);
            }
        FUN_006abd00(level, level->field_8, 0);
        press(field_14d4[3], BUTTON_NO_WATER, 0);
        if (DAT_00a66a1c & MODE_RESOURCES)
            press(window, BUTTON_RESOURCES, 1);
        else if (DAT_00a66a1c & MODE_WATER)
            press(window, BUTTON_WATER, 1);
        break;
    }
    }
}

// --- the window beside it ---------------------------------------------------

// Nothing shown there
static __forceinline void show_nothing(Class_0073bd58 *view)
{
    NineMeshes meshes;
    for (int i = 0; i < 5; i++)
        view->FUN_0062f060(i);
    view->FUN_0062ec80(meshes.field_0, 0, 0, 0.5f, 0, 0, 0);
    meshes.drop();
}

// The first word of a line
static __forceinline int word_length(const Class_0073d17c *names, int line)
{
    Type_006fe590 name;
    name.copy(&names->field_4[line]);
    int length = name.FUN_006ff540(' ', -1);
    name.release();
    return length;
}

// What's chosen in the list of objects shown: a building at the mouse, a unit
// (with its chassis' weapons, "name@part" in the line) beside the panel
void Class_0073cd9c::FUN_006ae700()
{
    int i;
    if (DAT_00a66a1c & MODE_OBJECTS && field_8ec)
        field_8bc = ((Class_00730aec *)field_8ec)->field_14->field_1ac[field_8c0];
    if (DAT_00a66a1c & MODE_OBJECTS) {
        if (DAT_00a66a1c & (PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS) || field_8c4 < 0)
            return;
        Class_0073d17c *names;
        switch (field_8b8) {
        case 1: names = &field_1020; break;
        case 2: names = &field_1034; break;
        case 3: names = &field_1048; break;
        default: return;
        }
        if (field_8c4 >= names->field_8)
            return;
        int length = word_length(names, field_8c4);
        if (length < 0) {
            if (field_8c4 >= names->field_8)
                return;
            Type_006fe590 name;
            name.copy(&names->field_4[field_8c4]);
            length = name.field_0->field_8;
            name.release();
        }
        if (field_8c4 >= names->field_8)
            return;
        Type_006fe590 name, word;
        name.copy(&names->field_4[field_8c4]);
        int entry = DAT_00767ac0.FUN_004ba660(name.FUN_006ff440(&word, length)->field_0->field_c);
        word.release();
        name.release();
        if (field_8ec && is_kind(field_8ec, 0x10101))
            field_3c.FUN_00539510(entry, 3);
        return;
    }
    if (!(DAT_00a66a1c & MODE_UNITS))
        return;
    Class_0073d17c *lines;
    switch (field_8b8) {
    case 1: lines = &field_105c; break;
    case 2: lines = &field_1070; break;
    case 3: lines = &field_1084; break;
    default: return;
    }
    Class_0073ae94 *mesh = 0;
    char names[5][0x20];
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    if (field_8c8 >= 0) {
        Type_006fe590 line;
        line.copy(&lines->field_4[field_8c8]);
        sscanf(line.field_0->field_c, DAT_007544a0, names[0], names[1], names[2], names[3], names[4]);
        line.release();
        int entry = DAT_00767ac0.FUN_004ba660(names[0]);
        if (entry == -1)
            return;
        Type_00550230 *values = DAT_00767ac0.values_by_id(entry);
        if (!values)
            return;
        mesh = FUN_005ef7a0(values[1].text);
        if (!mesh)
            return;
        field_8bc = mesh->field_1ac[field_8c0];
        if (!DAT_00a469c4)
            FUN_006c5070(0x10000000);
        Class_0073bd58 *view = (Class_0073bd58 *)DAT_00a469c4->FUN_0062a140(0x3e8);
        NineMeshes meshes;
        // How it's shown: the entry of the chassis' own group its value 3 says
        values = DAT_00767ac0.values_by_id(entry);
        const float *look = (const float *)DAT_00767ac0.values_by_id(
            (DAT_00767ac0.FUN_004ba710(3) & 0xffff0000) + values[3].word);
        int count = 0;
        for (i = 0; i < 5; i++) {
            char *name = names[i];
            if (!strlen(name))
                break;
            char *part = strchr(name, '@');
            if (part) {
                *part = 0;
                int other = DAT_00767ac0.FUN_004ba660(part + 1);
                if (other == -1)
                    continue;
                values = DAT_00767ac0.values_by_id(other);
                if (!values || !hold_mesh(meshes.field_0[count + 4], values[1].text))
                    continue;
            }
            int own = DAT_00767ac0.FUN_004ba660(name);
            if (own == -1)
                continue;
            values = DAT_00767ac0.values_by_id(own);
            if (!values)
                continue;
            hold_mesh(meshes.field_0[count++], values[1].text);
        }
        for (i = 0; i < 5; i++)
            view->FUN_0062f060(i);
        view->FUN_0062ec80(meshes.field_0, 0, look[2], look[0], look[1], look[3], look[4]);
        view->FUN_0062ed00(-0.1f, 0, 0);
        meshes.drop();
    } else {
        if (!DAT_00a469c4)
            return;
        Class_0073bd58 *view = (Class_0073bd58 *)DAT_00a469c4->FUN_0062a140(0x3e8);
        if (view)
            show_nothing(view);
    }
    show_dialog(5);
    if (mesh)
        mesh->FUN_005efa20();
}
