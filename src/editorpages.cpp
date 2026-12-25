// The map editor's panel made: its seven pages, and on each its labels,
// sliders, lists and buttons (MapEditor::make_panel_pages).
#include <windows.h>
#include "editor.h"
#include "widgets.h"
#include "string.h"
#include "controls.h"
#include "editorcontrols.h"
#include "editorwidgets.h"
#include "editorwater.h"

extern "C" const char g_empty_text[];
extern "C" const char DAT_00754610[];       // ?
extern "C" const WCHAR g_wide_integer_format[];  // %d

// The looks of the number's box, and of the buttons that change it
enum { LOOK_EDIT = 6, LOOK_MORE = 53, LOOK_LESS = 55 };

const unsigned CHILD = 0x90000000;          // the controls' flags
const unsigned SLIDER = CHILD | 8;
const unsigned COMBO = CHILD | 3;
const unsigned EDIT_ONLY_READ = CHILD | 0x800;
const unsigned LIST = CHILD | 0x200400;

// The buttons' flags (MapEditor::make_buttons's): one of them pressed at a time, or each by
// itself
const unsigned CHOICE = 0x1009;
const unsigned SWITCHES = 0x1003;

const float LIST_SHARE = 0.41666666f;       // of the page's width, for the list of entries
const int GENERATOR_WIDTH = 0x50;           // the generator's sliders
const int GENERATOR_HEIGHT = 0xf;

static __forceinline TabControl *tabs()
{
    return (TabControl *)child(g_selection_panel, 0x210d);
}

// Where the next controls of a page go: the page wider than it's high has
// them side by side, and another below each other
struct Place {
    __forceinline Place(const RECT &area, int is_wide) : area(area), is_wide(is_wide)
    {
        x = area.left;
        y = area.top;
    }
    __forceinline void after(const SIZE &size)
    {
        if (is_wide)
            x += size.cx;
        else
            y += size.cy;
    }
    __forceinline RECT rest() const
    {
        RECT left = {x, y, area.right, area.bottom};
        return left;
    }

    const RECT &area;
    int is_wide;
    int x;
    int y;
};

template <class CONTROL>
static __forceinline CONTROL *make()
{
    CONTROL *made = (CONTROL *)allocate_cleared(sizeof(CONTROL));
    return made ? made->construct() : 0;
}

static __forceinline void make_slider(Dialog *const &page, int id, const RECT &place)
{
    make<Slider>()->make_slider(SLIDER, &place, page, id, 0);
}

static __forceinline void make_box(Dialog *const &page, int id, const RECT &place)
{
    make<EditControl>()->make_edit(EDIT_ONLY_READ, &place, page, id, 0);
}

static __forceinline void make_combo(Dialog *const &page, int id, const RECT &place)
{
    make<ComboBox>()->make_combo_box(COMBO, &place, page, id, 0);
}

// look: its number, below 0 for none
static __forceinline void make_button(Dialog *const &page, int id, const char *text, const RECT &place,
                                      int look)
{
    Button *button = make<Button>();
    button->make_button(text, CHILD, &place, page, id, look < 0 ? 0 : g_looks[look]);
}

// A page put in the panel, its tab with only its name's first letter unless
// it's wide
static __forceinline int make_page(Dialog *&slot, int index, const RECT &area, int is_wide,
                                   WideText &text, const char *name)
{
    InnerDialog *page = (InnerDialog *)allocate_cleared(sizeof(InnerDialog));
    page = page ? page->construct_called() : 0;
    set_window(slot, (Dialog *)page);
    page->make_inner_dialog(0x10000001, &area, 0);
    look_up_text(&text, name);
    if (!is_wide)
        text.own_char(1) = 0;
    InnerDialog *made = (InnerDialog *)slot;
    return tabs()->insert_page(index, made, text.buffer->text, 0);
}

// A label where the next controls go
static __forceinline void add_label(Dialog *const &page, Place &at, WideText &text, const char *name)
{
    look_up_text(&text, name);
    SIZE size = measure(text, LOOK_LABEL);
    RECT place = {at.x, at.y, at.x + size.cx, at.y + size.cy};
    make_label(text.buffer->text, CHILD, place, page);
    at.after(size);
}

static __forceinline void add_text(ComboBox *box, WideText &text, const char *name)
{
    look_up_text(&text, name);
    box->list->add_last(text.buffer->text);
}

// Two controls a page has one below the other: a label and its slider
static __forceinline void label_and_slider(Dialog *const &page, RECT &place, int height,
                                           WideText &text, int id)
{
    place.bottom = place.top + height;
    make_label(text.buffer->text, CHILD, place, page);
    place.top = place.bottom;
    place.bottom += height;
    make_slider(page, id, place);
    place.top = place.bottom;
}

// --- the pages --------------------------------------------------------------

__forceinline int MapEditor::make_kinds_page(const RECT &area, int is_wide, WideText &text)
{
    Place at(area, is_wide);
    if (!make_page(pages[0], 0, area, is_wide, text, "translateTabTextures"))
        return 0;
    add_label(pages[0], at, text, "translateTabTerrain");
    at.after(make_buttons(pages[0], at.rest(), 8, CHOICE, 1, 7, 1, 7, 0, 0, 0, 0, -1));
    add_label(pages[0], at, text, "translateEditorHold");
    at.after(make_buttons(pages[0], at.rest(), 8, SWITCHES, 1, 0x2d, 1, 0x2d, 0, 0, 0, 0, -1));
    SIZE size = make_buttons(pages[0], at.rest(), 3, 0, 1, 0x11, 1, 0x11, 0, 1, 0, 0, -1);

    // The brush's size at the page's foot
    look_up_text(&text, "translateEditorBrushSize");
    SIZE label = measure(text, LOOK_LABEL);
    RECT place;
    place.left = at.x;
    place.right = (label.cx > size.cx ? label.cx : size.cx) + at.x;
    place.bottom = area.bottom;
    place.top = place.bottom - label.cy;
    make_slider(pages[0], 0x420, place);
    place.bottom = place.top;
    place.top -= label.cy;
    make_label(text.buffer->text, CHILD, place, pages[0]);
    at.after(size);
    make_buttons(pages[0], at.rest(), 2, SWITCHES, 1, 0xf, 1, 0xf, 0, 1, 0, 0, -1);
    return 1;
}

__forceinline int MapEditor::make_heights_page(const RECT &area, int is_wide, WideText &text)
{
    if (!make_page(pages[1], 1, area, is_wide, text, "translateEditorAltitiudes"))
        return 0;
    Place at(area, is_wide);
    at.after(make_buttons(pages[1], at.rest(), 11, CHOICE, 0, BUTTON_SHAPE, 1, 0x14, 0, 0, 0, 0, -1));
    SIZE size = make_buttons(pages[1], at.rest(), 1, 0, 1, 0x3f, 1, 0x3f, 0, 0, 0, 0, -1);
    look_up_text(&text, "translateEditorBrushSize");
    SIZE label = measure(text, LOOK_LABEL);
    RECT place;
    place.left = at.x;
    place.top = area.bottom - label.cy * 4;
    place.right = at.x + (label.cx > size.cx ? label.cx : size.cx);
    label_and_slider(pages[1], place, label.cy, text, 0x449);
    look_up_text(&text, "translateEditorBrushForce");
    label_and_slider(pages[1], place, label.cy, text, 0x421);
    return 1;
}

__forceinline int MapEditor::make_objects_page(const RECT &area, int is_wide, WideText &text)
{
    if (!make_page(pages[2], 2, area, is_wide, text, "translateTabEditorBuildings"))
        return 0;
    Dialog *const &page = pages[2];
    int x = area.left, y = area.top;

    // The player's number, and the buttons to change it
    look_up_text(&text, "translateEditorPlayer");
    SIZE size = measure(text, LOOK_EDIT);
    RECT place;
    place.top = y + size.cy * 4 + size.cy / 2;
    place.left = x + size.cy / 2;
    place.right = place.left + size.cx;
    place.bottom = place.top + size.cy;
    TextControl *label = make<TextControl>();
    label->make_text(text.buffer->text, CHILD, &place, page, TEXT_NUMBER, g_looks[LOOK_LABEL]);
    int button = g_looks[LOOK_MORE]->width;
    place.left = place.right;
    place.right += size.cx / 2;
    place.bottom = place.top + size.cy - g_looks[LOOK_EDIT]->height;
    make_box(page, EDIT_NUMBER, place);
    place.left = place.right;
    place.right += button;
    make_button(page, BUTTON_LESS, g_empty_text, place, LOOK_LESS);
    place.left = place.right;
    place.right += button;
    make_button(page, BUTTON_MORE, g_empty_text, place, LOOK_MORE);
    place.left = place.right + button / 2;

    look_up_text(&text, "translateEditorStartingPoint");
    size = measure(text, LOOK_LABEL);
    place.right = size.cx / 2 + size.cy + size.cx + x;
    make_button(page, BUTTON_PLAYERS, DAT_00754610, place, -1);

    // What there is to put: whose, what kind of thing and which
    place.left = size.cy + x;
    place.top = size.cy + size.cy / 2 + y;
    place.bottom = area.bottom;
    make_combo(page, COMBO_GROUP, place);
    place.top = y;
    ComboBox *races = make<ComboBox>();
    races->make_combo_box(COMBO, &place, page, COMBO_RACE, 0);
    add_text(races, text, "translateRaceUCS");
    add_text(races, text, "translateRaceED");
    add_text(races, text, "translateRaceLC");
    add_text(races, text, "translateRaceNeutral");
    ComboBox *groups = (ComboBox *)page->control(COMBO_GROUP);
    add_text(groups, text, "translateEditorBuildings");
    add_text(groups, text, "translateEditorUnits");
    look_up_text(&text, "translateEditorBuildings");
    size = measure(text, LOOK_LABEL);
    int wide = (int)((area.right - x) * LIST_SHARE);
    place.left = place.right + size.cy / 2;
    place.top = y;
    place.right = place.left + wide;
    place.bottom = area.bottom;
    make<ListControl>()->make_list(LIST, &place, page, LIST_ENTRIES, 0);
    RECT rest = {place.left + size.cy / 2 + wide, y, area.right, area.bottom};
    make_buttons(page, rest, 4, SWITCHES, 1, 0x1f, 1, 0x1f, 0, 0, 0, 0, -1);
    return 1;
}

// A label over a box with a number, both without the room there is around the
// box's text
static __forceinline void label_over_box(Dialog *const &page, RECT &place, int height, WideText &text,
                                         int id)
{
    make_label(text.buffer->text, CHILD, place, page);
    place.top = place.bottom;
    place.bottom += height;
    make_box(page, id, place);
}

__forceinline int MapEditor::make_special_page(const RECT &area, int is_wide, WideText &text)
{
    if (!make_page(pages[3], 3, area, is_wide, text, "translateEditorTabSpecial"))
        return 0;
    Dialog *const &page = pages[3];
    Place at(area, is_wide);
    at.after(make_group_buttons(page, at.rest()));
    at.after(make_buttons(page, at.rest(), 4, CHOICE, 1, 0x26, 1, 0x26, 0, 1, 0, 0, -1));
    RECT place;
    place.left = at.x;
    place.top = at.y;
    look_up_text(&text, "translateEditorBrushSize");
    SIZE size = measure(text, LOOK_LABEL);
    place.right = place.left + size.cx;
    place.bottom = place.top + size.cy;
    make_label(text.buffer->text, CHILD, place, page);

    look_up_text(&text, "translateEditorResourcesAll");
    size = measure(text, LOOK_LABEL);
    place.top = place.bottom + size.cy / 2;
    place.right = place.left + size.cx;
    place.bottom = place.top + size.cy;
    make_slider(page, 0x48e, place);
    int height = size.cy - g_looks[LOOK_EDIT]->height;
    place.top = place.bottom + height / 2;
    place.bottom = place.top + height;
    label_over_box(page, place, height, text, TEXT_WORTH);

    look_up_text(&text, "translateEditorResourcesInDeposit");
    size = measure(text, LOOK_LABEL);
    height = size.cy - g_looks[LOOK_EDIT]->height;
    place.bottom = place.top;
    place.top -= height;
    place.left = place.right + height / 2;
    place.right = place.left + size.cx;
    label_over_box(page, place, height, text, 0x52e);
    name_water_buttons(page);
    return 1;
}

__forceinline int MapEditor::make_tunnels_page(const RECT &area, int is_wide, WideText &text)
{
    if (!make_page(pages[4], 4, area, is_wide, text, "translateEditorTabTunnels"))
        return 0;
    Place at(area, is_wide);
    at.after(make_buttons(pages[4], at.rest(), 4, CHOICE, 1, 0, 1, 0, 0, 0, 0, 0, -1));
    at.after(make_buttons(pages[4], at.rest(), 16, SWITCHES, 0, BUTTON_TUNNEL, 0, 0, 1, 0, 0,
                          g_wide_integer_format, -1));
    at.after(make_buttons(pages[4], at.rest(), 3, CHOICE, 1, 4, 1, 4, 0, 1, 0, 0, -1));
    make_buttons(pages[4], at.rest(), 3, SWITCHES, 1, 0x2a, 1, 0x2a, 0, 1, 0, 0, -1);
    return 1;
}

__forceinline int MapEditor::make_generator_page(const RECT &area, int is_wide, WideText &text)
{
    if (!make_page(pages[5], 5, area, is_wide, text, "translateEditorGenerator"))
        return 0;
    Dialog *const &page = pages[5];
    Place at(area, is_wide);
    look_up_text(&text, "translateEditorAltitude");
    SIZE size = measure(text, LOOK_LABEL);
    SIZE half = {size.cx / 2, size.cy / 2};
    at.after(half);
    RECT place = {at.x, at.y, at.x + size.cx, at.y + size.cy};
    make_label(text.buffer->text, CHILD, place, page);
    place.top = place.bottom;
    place.right = place.left + GENERATOR_WIDTH;
    place.bottom += GENERATOR_HEIGHT;
    make_slider(page, SLIDER_HEIGHT, place);
    place.top = place.bottom;
    look_up_text(&text, "translateEditorSharpness");
    size = measure(text, LOOK_LABEL);
    place.right = place.left + size.cx;
    place.bottom = place.top + size.cy;
    make_label(text.buffer->text, CHILD, place, page);
    place.top = place.bottom;
    place.right = place.left + GENERATOR_WIDTH;
    place.bottom += GENERATOR_HEIGHT;
    make_slider(page, SLIDER_ROUGHNESS, place);
    at.x += GENERATOR_WIDTH;
    at.after(make_buttons(page, at.rest(), 3, 0, 1, 0x35, 1, 0x35, 0, 1, 0, 0, -1));
    make_buttons(page, at.rest(), 4, SWITCHES, 1, 0x38, 1, 0x38, 0, 1, 0, 0, -1);
    return 1;
}

__forceinline int MapEditor::make_view_page(const RECT &area, int is_wide, WideText &text)
{
    if (!make_page(pages[6], 6, area, is_wide, text, "translateEditorView"))
        return 0;
    look_up_text(&text, "translateEditorViewMargin");
    SIZE size = measure(text, LOOK_LABEL);
    RECT rest = area;
    if (is_wide)
        rest.left += size.cx;
    make_buttons(pages[6], rest, 3, SWITCHES, 1, 0x3c, 1, 0x3c, 0, 1, 0, 0, -1);
    return 1;
}

// The panel's pages, or 0 when one can't be put in it
int MapEditor::make_panel_pages(Dialog **windows)
{
    RECT area = {0, 0, 0, 0};
    WideText text;
    text.init();
    tabs()->place_inside_frame(&area);
    int is_wide = area.right - area.left > area.bottom - area.top;
    int all = make_kinds_page(area, is_wide, text) && make_heights_page(area, is_wide, text)
        && make_objects_page(area, is_wide, text) && make_special_page(area, is_wide, text)
        && make_tunnels_page(area, is_wide, text) && make_generator_page(area, is_wide, text)
        && make_view_page(area, is_wide, text);
    text.release();
    return all;
}
