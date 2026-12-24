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
#include "editorshown.h"
#include "race.h"

extern "C" const WCHAR DAT_007536a8[];  // %u
extern "C" const WCHAR LSDAT_00764114[];    // %d
extern "C" const WCHAR g_empty_wide_text[];  // no text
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

static __forceinline Button *button(Dialog *page, int id)
{
    return (Button *)page->control(id);
}

static __forceinline Class_0073b690 *slider(Dialog *page, int id)
{
    return (Class_0073b690 *)page->control(id);
}

static __forceinline TabControl *panel_tabs()
{
    return (TabControl *)child(g_selection_panel, 0x210d);
}

// A slider's range, and what a step and a page of it are
static __forceinline void set_range(Dialog *page, int id, int low, int high, int step)
{
    slider(page, id)->set_range(low, high, 0);
    slider(page, id)->field_88 = step;
    slider(page, id)->field_8c = step;
}

// The panel's pages made, and each control shown as the editor's state is
void MapEditor::fill_panel()
{
    WideText text;
    RECT place = {0, 0, 0, 0};
    int i;
    text.init();
    for (i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)DAT_0073cd98);
    panel_tabs()->FUN_006679c0(&place);
    if (place.bottom - place.top > place.right - place.left || !make_panel_pages(pages)) {
        text.release();
        return;
    }
    panel_tabs()->FUN_00639e80(page);

    // The ground's kinds
    button(pages[0], kind_button + 0x4d8)->set_checked(1);
    set_range(pages[0], 0x420, 0, 4, 1);
    slider(pages[0], 0x420)->set_value(g_brush_size);

    // Its heights
    button(pages[1], height_shape + 0x430)->set_checked(1);
    set_range(pages[1], 0x449, 0, 4, 1);
    slider(pages[1], 0x449)->set_value(g_brush_size);
    slider(pages[1], 0x421)->set_value(5);
    set_range(pages[1], 0x421, 5, 30, 5);
    slider(pages[1], 0x421)->set_value(noise_force);

    // What's laid on it
    set_range(pages[3], 0x48e, 1, 4, 1);
    slider(pages[3], 0x48e)->set_value(g_brush_size >= 1 ? g_brush_size : 1);

    // The objects; choosing the first group mustn't change the mode
    ComboBox *groups = (ComboBox *)pages[2]->control(0x52a);
    race = 0;
    groups->select_line(0);
    unsigned mode = g_editor_bits & 0x3ffc0;
    combo_chosen(pages[2], 0x52a);
    if ((g_editor_bits & 0x3ffc0) != mode)
        set_mode(mode);
    switch (life) {
    case 25:
        button(pages[2], 0x455)->set_checked(1);
        break;
    case 50:
        button(pages[2], 0x456)->set_checked(1);
        break;
    case 100:
        button(pages[2], 0x457)->set_checked(1);
        break;
    }
    button(pages[2], 0x454)->set_checked(field_8e8);

    if (g_editor_bits & 0x8000) {
        for (i = 0; i < 5; i++)
            if (group_b_pressed & 1 << i)
                button(pages[3], i + 0x4e9)->set_checked(1);
    } else if (g_editor_bits & 0x10000) {
        for (i = 0; i < 5; i++)
            if (group_a_pressed & 1 << i)
                button(pages[3], i + 0x4ee)->set_checked(1);
    } else if (g_editor_bits & 0x2000)
        button(pages[3], single + 0x506)->set_checked(1);
    else if (g_editor_bits & 0x800)
        button(pages[3], laid + 0x51f)->set_checked(1);
    else if (g_editor_bits & 0x40)
        button(pages[3], 0x4e0)->set_checked(1);
    else if (g_editor_bits & 0x4000)
        button(pages[3], 0x4f3)->set_checked(1);
    format_wide(&text, DAT_007536a8, (unsigned)(resources * DAT_007411a0) / DAT_0074119c);
    pages[3]->FUN_0062afc0(0x52d, &text);

    // The tunnels
    button(pages[4], 0x4b9)->set_checked(1);
    button(pages[4], 0x4cd)->set_checked(1);

    set_range(pages[5], 0x519, 100, 1000, 100);
    slider(pages[5], 0x519)->set_value(1000);
    set_range(pages[5], 0x51b, 1, 10, 1);
    slider(pages[5], 0x51b)->set_value(5);
    button(pages[6], 0x51c)->set_checked(1);
    button(pages[6], 0x51e)->set_checked(1);
    text.release();
}

// --- the combo boxes --------------------------------------------------------

static __forceinline ComboBox *combo(Dialog *page, int id)
{
    return (ComboBox *)page->control(id);
}

static __forceinline void add_line(ComboBox *box, WideText &text, const char *key)
{
    look_up_text(&text, key);
    Class_0073c3d4 *list = box->list;
    list->FUN_006326d0(list->texts.count, text.buffer->text, 0);
}

static __forceinline void show_dialog(int show)
{
    if (g_editor_preview)
        g_editor_preview->set_shown(show);
}

__forceinline void MapEditor::drop_chosen()
{
    clear(chosen, DAT_0073cd98);
}

// A building shown at the mouse taken away
__forceinline void MapEditor::hide_building()
{
    if (!(g_editor_bits & (PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS)) && race > 0 && object_line >= 0
        && chosen && is_kind(chosen, 0x10101))
        order_marks.FUN_0053b500();
}

// The number an object is put with shown, and what it's a number of
static __forceinline void show_number(Dialog *window, WideText &text, const char *key,
                                      int number)
{
    look_up_text(&text, key);
    window->FUN_0062afc0(TEXT_NUMBER, &text);
    format_wide(&text, LSDAT_00764114, number);
    window->FUN_0062afc0(EDIT_NUMBER, &text);
    DAT_00a30474[0] = 0x3b;
}

// A line of the objects' two combo boxes chosen: whose they are (a race's, or
// nobody's), or which group of them
void MapEditor::combo_chosen(Dialog *window, int id)
{
    int line = combo(window, id)->list->selection();
    WideText text;
    text.init();
    switch ((unsigned)id) {
    case COMBO_GROUP:
        hide_building();
        if (!race) {
            switch (line) {
            case 0:                     // starting points
                object_line = -1;
                g_editor_bits = g_editor_bits & ~(PUT_MARKERS | PUT_ARTEFACTS) | PUT_POINTS;
                set_mode(MODE_OBJECTS);
                drop_chosen();
                footprint = 0;
                make_chosen();
                show_chosen();
                show_number(window, text, DAT_00754634, player);
                break;
            case 1:                     // buildings
                object_line = -1;
                g_editor_bits &= ~(PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS);
                set_mode(MODE_OBJECTS);
                footprint = 0;
                drop_chosen();
                show_chosen();
                show_number(window, text, DAT_00754634, player);
                break;
            case 2:                     // artefacts
                object_line = -1;
                g_editor_bits = g_editor_bits & ~(PUT_POINTS | PUT_MARKERS) | PUT_ARTEFACTS;
                drop_chosen();
                make_chosen();
                show_chosen();
                set_mode(MODE_OBJECTS);
                footprint = 0;
                brush_tiles = 1;
                break;
            case 3:                     // markers
                object_line = -1;
                g_editor_bits = g_editor_bits & ~(PUT_POINTS | PUT_ARTEFACTS) | PUT_MARKERS;
                footprint = 0;
                drop_chosen();
                make_chosen();
                show_chosen();
                set_mode(MODE_OBJECTS);
                show_number(window, text, DAT_0075484c, marker);
                break;
            default:
                text.release();
                return;
            }
        } else {
            switch (line) {
            case 0:                     // the race's buildings,
                object_line = -1;
                g_editor_bits &= ~(PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS);
                set_mode(MODE_OBJECTS);
                footprint = 0;
                drop_chosen();
                show_chosen();
                show_number(window, text, DAT_00754634, player);
                break;
            case 1:                     // or its units
                drop_chosen();
                object_line = -1;
                unit_line = -1;
                g_editor_bits &= ~(PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS);
                set_mode(MODE_UNITS);
                footprint = 0;
                brush_tiles = 0;
                show_number(window, text, DAT_00754634, player);
                break;
            }
        }
        FUN_006bd650(line, race);
        break;

    case COMBO_RACE:
        hide_building();
        object_line = -1;
        if (!race && line != 3) {
            // From nobody's to a race's: there are other groups
            ComboBox *groups = combo(pages[2], COMBO_GROUP);
            WideText name;
            name.init();
            groups->list->clear();
            groups->field_68->FUN_0062b8a0(g_empty_wide_text);
            add_line(groups, name, DAT_007545f4);
            add_line(groups, name, DAT_007545dc);
            race = line + 1;
            combo(window, COMBO_GROUP)->select_line(0);
            combo_chosen(window, COMBO_GROUP);
            name.release();
        } else if (race && line == 3) {
            ComboBox *groups = combo(pages[2], COMBO_GROUP);
            groups->list->clear();
            groups->field_68->FUN_0062b8a0(g_empty_wide_text);
            add_line(groups, text, DAT_0075482c);
            add_line(groups, text, DAT_007545f4);
            add_line(groups, text, DAT_00754810);
            add_line(groups, text, DAT_007547f8);
            race = 0;
            combo(window, COMBO_GROUP)->select_line(0);
            combo_chosen(window, COMBO_GROUP);
        } else {
            int group = combo(pages[2], COMBO_GROUP)->list->selection();
            race = line == 3 ? 0 : line + 1;
            FUN_006bd650(group, race);
            footprint = 0;
            brush_tiles = 0;
            drop_chosen();
        }
        switch (race) {
        case 0: DAT_00a30474[0] = 0x3b; break;
        case RACE_UCS: DAT_00a30474[0] = 0x38; break;
        case RACE_ED: DAT_00a30474[0] = 0x39; break;
        case RACE_LC: DAT_00a30474[0] = 0x3a; break;
        default: DAT_00a30474[0] = 0; break;
        }
        break;
    }
    if (g_editor_preview && !(g_editor_bits & (PUT_POINTS | PUT_MARKERS))) {
        // Nothing chosen yet to show in the window beside the panel
        MeshButton *view = (MeshButton *)g_editor_preview->control(0x3e8);
        if (view)
            show_nothing(view);
    }
    text.release();
}

// --- the pages --------------------------------------------------------------

static __forceinline int is_pressed(Dialog *page, int id)
{
    return button(page, id)->is_checked();
}

// The first of some buttons that's pressed: count if none is
static __forceinline int first_pressed(Dialog *page, int first, int count)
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
void MapEditor::FUN_006c1190(Dialog *window, int page)
{
    int i;
    switch (page) {
    case 0:
        this->page = 0;
        if (!(g_editor_bits & MODE_KINDS))
            set_mode(MODE_KINDS);
        hide_dialog();
        break;
    case 1:
        this->page = 1;
        if (!(g_editor_bits & MODE_HEIGHTS))
            set_mode(MODE_HEIGHTS);
        hide_dialog();
        break;
    case 2: {
        this->page = 2;
        int group = combo(pages[2], COMBO_GROUP)->list->selection();
        if (!race || !group) {
            if (!(g_editor_bits & MODE_OBJECTS)) {
                set_mode(MODE_OBJECTS);
                make_chosen();
                show_chosen();
            }
        } else if (group == 1) {
            if (!(g_editor_bits & MODE_UNITS))
                set_mode(MODE_UNITS);
            show_chosen();
        }
        if (g_editor_bits & MODE_UNITS && unit_line >= 0
            && unit_line < ((ListControl *)pages[2]->control(LIST_ENTRIES))->texts.count) {
            ((ListControl *)pages[2]->control(LIST_ENTRIES))->select_line(unit_line);
            show_dialog(5);
        } else if (chosen && object_line >= 0
                   && object_line
                          < ((ListControl *)pages[2]->control(LIST_ENTRIES))->texts.count) {
            ((ListControl *)pages[2]->control(LIST_ENTRIES))->select_line(object_line);
            show_dialog(5);
        }
        FUN_0047fe90(0, 1);
        clear(held_object, DAT_0073cd98);
        clear(field_e04, DAT_0073cd98);
        break;
    }
    case 3:
        this->page = 3;
        i = first_pressed(window, BUTTON_GROUP_A, 5);
        if (i < 5) {
            set_mode(MODE_GROUP_A);
            g_brush_size = laid_brush;
            group_a_pressed |= 1 << i;
            for (; i < 5; i++)
                if (is_pressed(window, BUTTON_GROUP_A + i))
                    group_a_pressed |= 1 << i;
        }
        i = first_pressed(window, BUTTON_GROUP_B, 5);
        if (i < 5) {
            set_mode(MODE_GROUP_B);
            g_brush_size = laid_brush;
            group_b_pressed |= 1 << i;
            for (; i < 5; i++)
                if (is_pressed(window, BUTTON_GROUP_B + i))
                    group_b_pressed |= 1 << i;
        }
        if (first_pressed(window, BUTTON_SINGLE, 3) < 3) {
            set_mode(MODE_SINGLE);
            return;
        }
        if (first_pressed(window, BUTTON_LAID, 4) < 4) {
            set_mode(MODE_LAID);
            return;
        }
        if (is_pressed(window, BUTTON_WATER)) {
            set_mode(MODE_WATER);
            hide_dialog();
        } else if (is_pressed(window, BUTTON_RESOURCES)) {
            set_mode(MODE_RESOURCES);
            g_brush_size = laid_brush;
            hide_dialog();
        } else if (!(g_editor_bits & (MODE_GROUP_A | MODE_GROUP_B | MODE_SINGLE | MODE_LAID)))
            hide_dialog();
        else if (g_editor_preview) {
            show_dialog(5);
            button_pressed(0, 0);
        } else
            open_preview(0x10000000);
        break;
    case 4:
        this->page = 4;
        set_mode(MODE_TUNNELS);
        hide_dialog();
        break;
    case 5:
    case 6:
        this->page = 5;
        hide_dialog();
        break;
    }
}

// --- the buttons ------------------------------------------------------------

static __forceinline void press(Dialog *page, int id, int pressed)
{
    button(page, id)->set_checked(pressed);
}

// Some buttons no longer pressed
static __forceinline void unpress(Dialog *page, int first, int count)
{
    for (int id = first; id <= first + count - 1; id++)
        press(page, id, 0);
}

static __forceinline void unpress_ground(Dialog *page)
{
    press(page, BUTTON_RESOURCES, 0);
    press(page, BUTTON_WATER, 0);
}

// A button of the panel pressed. Those of the ground's things show what's
// chosen in the window beside it: the first in the middle, up to four others
// around it
void MapEditor::button_pressed(Dialog *window, int id)
{
    int i;
    if (id >= BUTTON_KIND && id <= BUTTON_KIND + 7) {
        choose_ground_kind(id - BUTTON_KIND);
        return;
    }
    if (id >= BUTTON_SHAPE && id <= BUTTON_SHAPE + 10) {
        choose_height_shape(id - BUTTON_SHAPE);
        return;
    }
    if (id >= BUTTON_OVER && id <= BUTTON_OVER + 7) {
        g_paint_over_kinds[id - BUTTON_OVER] = 1 - g_paint_over_kinds[id - BUTTON_OVER];
        return;
    }
    if (id >= BUTTON_GROUP_B && id <= BUTTON_GROUP_B + 4) {
        i = id - BUTTON_GROUP_B;
        if (group_b_counts[i] <= 0) {
            press(window, id, 0);
            return;
        }
        if (!(g_editor_bits & MODE_GROUP_B)) {
            set_mode(MODE_GROUP_B);
            unpress(window, BUTTON_GROUP_A, 5);
            unpress(window, BUTTON_SINGLE, 3);
            unpress(window, BUTTON_LAID, 4);
            unpress_ground(window);
        }
        if (is_pressed(window, id))
            group_b_pressed |= 1 << i;
        else
            group_b_pressed &= ~(1 << i);
        g_brush_size = laid_brush;
    } else if (id >= BUTTON_GROUP_A && id <= BUTTON_GROUP_A + 4) {
        i = id - BUTTON_GROUP_A;
        if (group_a_counts[i] <= 0) {
            press(window, id, 0);
            return;
        }
        if (!(g_editor_bits & MODE_GROUP_A)) {
            set_mode(MODE_GROUP_A);
            unpress(window, BUTTON_GROUP_B, 5);
            unpress(window, BUTTON_LAID, 4);
            unpress(window, BUTTON_SINGLE, 3);
            unpress_ground(window);
        }
        if (is_pressed(window, id))
            group_a_pressed |= 1 << i;
        else
            group_a_pressed &= ~(1 << i);
        g_brush_size = laid_brush;
    } else if (id >= BUTTON_SINGLE && id <= BUTTON_SINGLE + 2) {
        i = id - BUTTON_SINGLE;
        if (!field_f70[i]) {
            press(window, id, 0);
            set_mode(0);
        } else if (!(g_editor_bits & MODE_SINGLE)) {
            set_mode(MODE_SINGLE);
            unpress(window, BUTTON_GROUP_A, 5);
            unpress(window, BUTTON_GROUP_B, 5);
            unpress(window, BUTTON_LAID, 4);
            unpress_ground(window);
        }
        if (field_f70[i])
            single = i;
    } else if (id >= BUTTON_LAID && id <= BUTTON_LAID + 3) {
        if (!(g_editor_bits & MODE_LAID)) {
            set_mode(MODE_LAID);
            unpress(window, BUTTON_GROUP_A, 5);
            unpress(window, BUTTON_GROUP_B, 5);
            unpress(window, BUTTON_SINGLE, 3);
            unpress_ground(window);
        }
        laid = id - BUTTON_LAID;
    } else if (id >= BUTTON_LIFE_25 && id <= BUTTON_LIFE_100) {
        switch ((unsigned)id) {
        case BUTTON_LIFE_25:
            press(window, BUTTON_LIFE_25, 1);
            press(window, BUTTON_LIFE_100, 0);
            press(window, BUTTON_LIFE_50, 0);
            life = 25;
            break;
        case BUTTON_LIFE_50:
            press(window, BUTTON_LIFE_50, 1);
            press(window, BUTTON_LIFE_100, 0);
            press(window, BUTTON_LIFE_25, 0);
            life = 50;
            break;
        case BUTTON_LIFE_100:
            life = 100;
            press(window, BUTTON_LIFE_100, 1);
            press(window, BUTTON_LIFE_50, 0);
            press(window, BUTTON_LIFE_25, 0);
            break;
        }
        return;
    } else if (id >= BUTTON_TUNNELS && id <= BUTTON_TUNNELS + 3) {
        tunnel_set = id - BUTTON_TUNNELS;
        return;
    } else if (id >= BUTTON_TUNNEL && id <= BUTTON_TUNNEL + 15) {
        if (is_pressed(window, id))
            tunnel_looks |= 1 << (id - BUTTON_TUNNEL);
        else
            tunnel_looks &= ~(1 << (id - BUTTON_TUNNEL));
        return;
    } else if (id >= BUTTON_TUNNEL_SIZE && id <= BUTTON_TUNNEL_SIZE + 2) {
        tunnel_size = id - BUTTON_TUNNEL_SIZE;
        g_brush_size = tunnel_size;
        change_brush_size(2);
        return;
    } else if (id) {
        do_button(window, id);
        if (page == 3 && g_editor_preview && g_editor_bits & (MODE_RESOURCES | MODE_WATER))
            g_editor_preview->set_shown(0);
        return;
    }

    if (!g_editor_preview)
        open_preview(0x10000000);
    float turned = 0;
    int entries[5] = {-1, -1, -1, -1, -1};
    if (g_editor_bits & MODE_GROUP_A) {
        turned = 1;
        for (i = 0; i < 5; i++)
            if (group_a_pressed & 1 << i)
                entries[i] = g_parameters.find_entry(group_a_names[i].field_0[0]);
    } else if (g_editor_bits & MODE_GROUP_B) {
        for (i = 0; i < 5; i++)
            if (group_b_pressed & 1 << i)
                entries[i] = g_parameters.find_entry(group_b_names[i].field_0[0]);
    } else if (g_editor_bits & MODE_SINGLE)
        entries[0] = g_parameters.find_entry(field_e08[single].field_0[0]);
    else if (g_editor_bits & MODE_LAID)
        entries[0] = g_parameters.find_entry(field_f98[laid]);
    MeshButton *view = (MeshButton *)g_editor_preview->control(0x3e8);
    NineMeshes middle, around;
    int count = 0;
    for (i = 0; i < 5; i++)
        view->FUN_0062f060(i);
    for (i = 0; i < 5; i++) {
        if (entries[i] == -1)
            continue;
        ParameterValue *values = g_parameters.values_by_id(entries[i]);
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
    g_editor_preview->set_shown(5);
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
extern "C" const char DAT_00754864[];   // %1.1f,%1.1f
extern "C" int DAT_007510a0;            // the camera's: whether it stays within the level's border,
extern "C" float DAT_007510ac;          // its greatest distance,
extern "C" float DAT_007510b4;          // and how it follows the ground
extern "C" float DAT_007510b8;
extern "C" float DAT_007510bc;

extern "C" int FUN_006b6280();
extern "C" int __stdcall add_fractal_ground(const char *text, int flat);
extern "C" void __stdcall FUN_006bd520(int);
extern "C" void __stdcall find_water(int left, int top, int right, int bottom);
extern "C" void __stdcall show_tunnels(int shown);
extern "C" void open_players_window();
extern "C" int __stdcall FUN_006abd00(Level *level, RECT tiles, int layer);

const WORD WATER_BITS = 0x1fff;

// The ground's heights kept, for BUTTON_HEIGHTS_BACK
static __forceinline void keep_heights()
{
    const Level *level = g_current_level;
    for (int y = level->edges.top; y < level->edges.bottom; y++)
        for (int x = level->edges.left; x < level->edges.right; x++)
            g_kept_heights[y][x] = g_ground_height[y][x];
}

// After the whole ground has changed: its kinds, its bounds, its slopes and
// the water found again
__forceinline void MapEditor::settle_ground()
{
    RECT all = g_current_level->edges;
    settle_objects(&all);
    bound_heights(1);
    FUN_006c3d80(g_current_level->edges, 0, 0x200);
    const RECT &edges = g_current_level->edges;
    find_water(edges.left, edges.top, edges.right, edges.bottom);
}

static __forceinline void choose_entry(Dialog *window, int line)
{
    ((ListControl *)window->control(LIST_ENTRIES))->select_line(line);
}

// Which line of the list a marker's is: -1 if there's no such marker
static __forceinline int marker_line(int number)
{
    int x, y;
    unsigned z;
    WORD w;
    int line = -1;
    if (g_current_level->FUN_00562890(number, &x, &y, &z, &w))
        for (int i = 0; i <= number; i++)
            if (g_current_level->FUN_00562890(i, &x, &y, &z, &w))
                line++;
    return line;
}

// And a player's starting point's
static __forceinline int point_line(int player)
{
    Level *level = g_current_level;
    int line = -1;
    if (starting_x(level, player) >= 0)
        for (int i = 0; i <= player; i++)
            if (starting_x(level, i) >= 0)
                line++;
    return line;
}

// The number of the marker or the player to put with, one more or less
__forceinline void MapEditor::change_number(Dialog *window, int more)
{
    char text[8];
    if (g_editor_bits & PUT_MARKERS) {
        if (more ? marker < 0x3ff : marker > 0)
            marker += more ? 1 : -1;
        sprintf(text, DAT_00740cb0, marker);
        choose_entry(window, marker_line(marker));
    } else {
        if (more ? player < 14 : player > 0)
            player += more ? 1 : -1;
        sprintf(text, DAT_00740cb0, player);
        if (g_editor_bits & PUT_POINTS)
            choose_entry(window, point_line(player));
    }
    window->LS_00637590(EDIT_NUMBER, text);
}

// The resources laid from now on, in place of what was pressed
static __forceinline void put_resources(MapEditor *editor, Dialog *window)
{
    unpress(window, BUTTON_GROUP_A, 5);
    unpress(window, BUTTON_GROUP_B, 5);
    unpress(window, BUTTON_LAID, 4);
    press(window, BUTTON_WATER, 0);
    press(window, BUTTON_SINGLE + 1, 0);
    press(window, BUTTON_SINGLE, 0);
    press(window, BUTTON_SINGLE + 2, 0);
    if (!(g_editor_bits & MODE_RESOURCES))
        editor->set_mode(MODE_RESOURCES);
    g_brush_size = editor->laid_brush;
}

// The same for water
static __forceinline void put_water(MapEditor *editor, Dialog *window)
{
    unpress(window, BUTTON_GROUP_A, 5);
    unpress(window, BUTTON_GROUP_B, 5);
    unpress(window, BUTTON_LAID, 4);
    press(window, BUTTON_RESOURCES, 0);
    press(window, BUTTON_SINGLE + 1, 0);
    press(window, BUTTON_SINGLE, 0);
    press(window, BUTTON_SINGLE + 2, 0);
    if (!(g_editor_bits & MODE_WATER))
        editor->set_mode(MODE_WATER);
}

// The same another way
static __forceinline void make_noise_ground(MapEditor *editor, Dialog *window)
{
    float height = (float)slider(window, SLIDER_HEIGHT)->field_98;
    float rough = slider(window, SLIDER_ROUGHNESS)->field_98 * 0.027f + 0.22f;
    keep_heights();
    editor->add_noise(8, height, rough, !is_pressed(window, BUTTON_ADDED));
    editor->settle_ground();
}

// A tunnel dug from one tile to another
static __forceinline void dig_or_stop(MapEditor *editor, Dialog *window)
{
    if (is_pressed(window, BUTTON_DIG)) {
        editor->is_marking = 1;
        if (editor->tunnel_size > 1)
            editor->order_marks.FUN_00539450(2);
        else
            editor->order_marks.FUN_00539490(2);
    } else {
        editor->order_marks.FUN_0053b500();
        editor->is_marking = 0;
        DAT_00a30474[0] = 12;
        DAT_00a30474[1] = 13;
        DAT_00a30474[2] = 12;
    }
}

// The heights as they were kept
static __forceinline void heights_back(MapEditor *editor, Dialog *window)
{
    int x, y;
    Level *level = g_current_level;
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++)
            set_ground(x, y, g_kept_heights[y][x]);
    g_current_level->ground_changed(&level->edges, 0);
    press(window, BUTTON_HEIGHTS_BACK, 0);
}

static __forceinline void take_points_away(MapEditor *editor)
{
    int x, y;
    RECT edges = g_current_level->edges;
    for (y = edges.top; y < edges.bottom; y++)
        for (x = edges.left; x < edges.right; x++)
            FUN_006acc90(-1, 0, x, y);
}

// The ground made at random, by its height and how rough it is
static __forceinline void make_fractal_ground(MapEditor *editor, Dialog *window)
{
    int height = slider(window, SLIDER_HEIGHT)->field_98;
    int rough = slider(window, SLIDER_ROUGHNESS)->field_98;
    char text[40];
    sprintf(text, DAT_00754864, 1.26f - rough * 0.06f, (double)height);
    keep_heights();
    add_fractal_ground(text, !is_pressed(window, BUTTON_ADDED));
    editor->settle_ground();
}

void MapEditor::do_button(Dialog *window, int id)
{
    int x, y;
    switch ((unsigned)id) {
    case BUTTON_RESOURCES:
        put_resources(this, window);
        break;
    case BUTTON_WATER:
        put_water(this, window);
        break;
    case BUTTON_ADD:
        if (g_editor_bits & 0x10)
            g_editor_bits &= ~0x10;
        else
            g_editor_bits |= 0x10;
        break;
    case BUTTON_4F5:
        DAT_00a66a20 = !DAT_00a66a20;
        break;
    case BUTTON_WATER_BACK:             // the water as it was kept
        if (g_editor_bits & MODE_WATER) {
            Level *level = g_current_level;
            for (y = level->edges.top; y < level->edges.bottom; y++)
                for (x = level->edges.left; x < level->edges.right; x++) {
                    g_water_height[y][x] = g_kept_heights[y][x] | g_water_height[y][x] & ~WATER_BITS;
                    tell_map(2, x, y, 0);
                }
            g_current_level->ground_changed(&level->edges, 0);
            press(pages[3], BUTTON_WATER, 1);
            find_water(level->edges.left, level->edges.top, level->edges.right,
                       level->edges.bottom);
        }
        press(pages[3], BUTTON_WATER_BACK, 0);
        break;
    case BUTTON_ALIVE:
        field_8e8 = 100 - field_8e8;
        break;
    case BUTTON_PAINT_ALL:
        paint_over_all();
        break;
    case BUTTON_SCATTER: {              // a point of the kind's in each square of the brush's size
        RECT edges = g_current_level->edges;
        int apart = kinds_brush + 4;
        for (y = edges.top; y < edges.bottom - 1; y += apart)
            for (x = edges.left; x < edges.right - 1; x += apart) {
                int at_x = x + (int)(land_random() * (float)apart * (1 / 32767.0f));
                int at_y = y + (int)(land_random() * (float)apart * (1 / 32767.0f));
                if (at_x < edges.right - 1 && at_y < edges.bottom - 1)
                    FUN_006acc90(-1, 1, at_x, at_y);
            }
        break;
    }
    case BUTTON_UNSCATTER:
        take_points_away(this);
        break;
    case BUTTON_SMOOTH:
        FUN_006c3d80(g_current_level->edges, 0, 0x200);
        break;
    case BUTTON_MARK_TUNNELS:
        field_f8c = is_pressed(pages[4], BUTTON_MARK_TUNNELS);
        show_tunnels(field_f8c);
        break;
    case BUTTON_MORE:
        change_number(window, 1);
        break;
    case BUTTON_LESS:
        change_number(window, 0);
        break;
    case BUTTON_KINDS_BY_HEIGHT:
        kinds_by_height(g_current_level->edges);
        press(window, BUTTON_KINDS_BY_HEIGHT, 0);
        break;
    case BUTTON_517: {
        FUN_006b6280();
        RECT all = g_current_level->edges;
        settle_objects(&all);
        press(window, BUTTON_517, 0);
        break;
    }
    case BUTTON_FRACTAL:
        make_fractal_ground(this, window);
        break;
    case BUTTON_NOISE:
        make_noise_ground(this, window);
        break;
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
    case BUTTON_DIG:
        dig_or_stop(this, window);
        break;
    case BUTTON_526:
        keep_heights();
        FUN_006bd520(0);
        FUN_006c3d80(g_current_level->edges, 0, 0x200);
        break;
    case BUTTON_HEIGHTS_BACK:
        heights_back(this, window);
        break;
    case BUTTON_52C:
        field_f94 = is_pressed(window, BUTTON_52C);
        break;
    case BUTTON_PLAYERS:
        check_starting_points(0);
        open_players_window();
        break;
    case BUTTON_NO_WATER: {
        Level *level = g_current_level;
        for (y = level->edges.top; y < level->edges.bottom; y++)
            for (x = level->edges.left; x < level->edges.right; x++) {
                g_water_height[y][x] &= ~WATER_BITS;
                tell_map(2, x, y, 0);
            }
        FUN_006abd00(level, level->edges, 0);
        press(pages[3], BUTTON_NO_WATER, 0);
        if (g_editor_bits & MODE_RESOURCES)
            press(window, BUTTON_RESOURCES, 1);
        else if (g_editor_bits & MODE_WATER)
            press(window, BUTTON_WATER, 1);
        break;
    }
    }
}

// --- the window beside it ---------------------------------------------------

// What's chosen in the list of objects shown: a building at the mouse, a unit
// (with its chassis' weapons, "name@part" in the line) beside the panel
void MapEditor::show_chosen()
{
    int i;
    if (g_editor_bits & MODE_OBJECTS && chosen)
        footprint = ((MapObject *)chosen)->mesh->turned_footprints[facing];
    if (g_editor_bits & MODE_OBJECTS) {
        if (g_editor_bits & (PUT_POINTS | PUT_MARKERS | PUT_ARTEFACTS) || object_line < 0)
            return;
        ByteTextArray *names;
        switch (race) {
        case RACE_UCS: names = &field_1020; break;
        case RACE_ED: names = &field_1034; break;
        case RACE_LC: names = &field_1048; break;
        default: return;
        }
        int length;
        if (!first_word(names, object_line, length))
            return;
        ByteText name, word;
        name.copy(&names->elements[object_line]);
        int entry = g_parameters.find_entry(name.left(&word, length)->buffer->text);
        word.release();
        name.release();
        if (chosen && is_kind(chosen, 0x10101))
            order_marks.FUN_00539510(entry, 3);
        return;
    }
    if (!(g_editor_bits & MODE_UNITS))
        return;
    ByteTextArray *lines;
    switch (race) {
    case RACE_UCS: lines = &field_105c; break;
    case RACE_ED: lines = &field_1070; break;
    case RACE_LC: lines = &field_1084; break;
    default: return;
    }
    Mesh *mesh = 0;
    char names[5][0x20];
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    if (unit_line >= 0) {
        ByteText line;
        line.copy(&lines->elements[unit_line]);
        sscanf(line.buffer->text, DAT_007544a0, names[0], names[1], names[2], names[3], names[4]);
        line.release();
        int entry = g_parameters.find_entry(names[0]);
        if (entry == -1)
            return;
        ParameterValue *values = g_parameters.values_by_id(entry);
        if (!values)
            return;
        mesh = load_mesh(values[1].text);
        if (!mesh)
            return;
        footprint = mesh->turned_footprints[facing];
        if (!g_editor_preview)
            open_preview(0x10000000);
        MeshButton *view = (MeshButton *)g_editor_preview->control(0x3e8);
        NineMeshes meshes;
        const float *look = shown_look(g_parameters.values_by_id(entry));
        int count = 0;
        for (i = 0; i < 5; i++) {
            if (!strlen(names[i]))
                break;
            add_named_mesh(meshes, count, names[i]);
        }
        for (i = 0; i < 5; i++)
            view->FUN_0062f060(i);
        view->FUN_0062ec80(meshes.field_0, 0, look[2], look[0], look[1], look[3], look[4]);
        view->FUN_0062ed00(-0.1f, 0, 0);
        meshes.drop();
    } else {
        if (!g_editor_preview)
            return;
        MeshButton *view = (MeshButton *)g_editor_preview->control(0x3e8);
        if (view)
            show_nothing(view);
    }
    show_dialog(5);
    if (mesh)
        mesh->release_reference();
}
