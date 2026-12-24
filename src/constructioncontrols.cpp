// The controls of the dialog that builds, changes and makes units made
// (src/dialog.h's ConstructionDialog; 0x4fb020, Lost Souls' 0x4fb450): its title
// and its money, the frames, the design's picture and what's said of it, the
// name and the script, the buttons that scroll and the tabs of the records.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unit.h"
#include "unitbase.h"
#include "pagetools.h"
#include "designstart.h"
#include "race.h"

extern "C" MapObject *DAT_00780e0c;         // the unit it changes, or 0
extern "C" ObjectArray g_models_shown;      // the models shown
extern "C" int is_paused();                 // whether the game is paused
extern "C" const Type_004e4970 *__stdcall FUN_004e4f30(int number, Mesh **meshes, int page);
extern "C" const char g_empty_text[];       // an empty text
extern "C" const WCHAR g_empty_wide_text[];  // and in UTF-16

extern "C" int LSDAT_007650b0;              // there's a button for all the buildings' shields,
extern "C" int LSDAT_007a2640;              // with a look, not a text
extern "C" int LSDAT_007650ac;              // and one that stops the production
extern "C" int LSDAT_007a263c;
extern "C" int DAT_00746584;                // whether the controls have tips
// How a mesh is seen, by the console's variables or not
extern "C" int DAT_0078143c;
extern "C" float DAT_00781440;
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;
extern "C" float DAT_00746554;
extern "C" float DAT_00746558;
extern "C" float DAT_0074655c;
extern "C" float DAT_00746560;
extern "C" float DAT_00746564;

// The looks used here, by their numbers
enum { TEXT = 2, BUTTON = 3, DESCRIPTION = 6, FRAME = 7, TABS = 8, SEPARATOR = 21, GAP = 24,
       PAUSED = 37, NOT_PAUSED = 39, BACK = 41, ON = 42, CLOSE = 45, SAVE = 46, NEW = 52,
       RIGHT = 53, LEFT = 55, VALUES = 56, TITLE = 61 };

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline MeshButton *new_picture()
{
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline EditControl *new_edit()
{
    EditControl *edit = (EditControl *)allocate_cleared(sizeof *edit);
    return edit ? edit->construct() : 0;
}

static __forceinline ComboBox *new_list()
{
    ComboBox *list = (ComboBox *)allocate_cleared(sizeof *list);
    return list ? list->construct() : 0;
}

static __forceinline TabControl *new_tabs()
{
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    return tabs ? tabs->construct() : 0;
}

// A page of records' constructor, inline
static __forceinline ProductionItemPage *new_page()
{
    ProductionItemPage *page = (ProductionItemPage *)allocate_cleared(sizeof *page);
    if (!page)
        return 0;
    page->construct();
    page->field_260.elements = 0;
    page->field_260.grow_by = 0;
    page->field_260.room = 0;
    page->field_260.count = 0;
    set_vftable(&page->field_260, &Class_0072b6b0::vftable);
    set_vftable(page, &ProductionItemPage::vftable);
    return page;
}

// A page's reference given up
static __forceinline void let_go(ProductionItemPage *page)
{
    if (page && --page->references == 0)
        page->deleting_destructor(1);
}

// What a look says of a kind in its first state, or 0
static __forceinline const int *found_values(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    if (!found.held) {
        found.FUN_006cde90();
        return 0;
    }
    const int *values = found.held->values.FUN_0065bfe0(kind);
    found.FUN_006cde90();
    return values;
}

// A local text let go of: it always has one
static __forceinline void drop(WideText &text)
{
    if (--text.buffer->references == 0)
        deallocate(text.buffer);
}

static __forceinline void give_text(WideText &to, const WideText &from)
{
    drop(to);
    to.buffer = from.buffer;
    to.buffer->references++;
}

// The first state's font, by the call that finds a state's first
static __forceinline int title_line()
{
    HeldReference found;
    found.held = 0;
    g_looks[TITLE]->states.FUN_004961e0(0, &found.held);
    Class_0073c894 *state = found.held;
    int font = state->values.FUN_00494e60();
    GameFont *made;
    if (font < 0) {
        if (state)
            state->release_reference();
        made = 0;
    } else {
        made = DAT_00a3d304[font];
        found.FUN_006cde90();
    }
    return made->line();
}

#define SIZE_IN(text_, look)                                                   \
    measure_text(text_.buffer->text, 0, g_looks[look]->found_font_called(0), -1, 0)
#define WIDTH_OF(text_, look)                                                  \
    measure_text(text_.buffer->text, 0, g_looks[look]->found_font_first(0), -1, 0).cx

#define TIP(text_, guard, bit, destroyed, key, button)                         \
    if (DAT_00746584) {                                                        \
        FORMAT(text_, guard, bit, destroyed, key)                              \
        ControlTip *tip = new_tip();                                           \
        tip->FUN_0063a7c0(text_.buffer->text, button, 1, 0, 0);                \
        field_2d0.add_window(tip);                                                    \
    }

extern "C" BYTE LSDAT_007a1f8c, LSDAT_007a1f68, LSDAT_007a1f44;
STATIC_TEXT(DAT_00780d94, FUN_004fdc50)
STATIC_TEXT(DAT_00780d9c, FUN_004fdc80)
STATIC_TEXT(DAT_00780da0, FUN_004fdcb0)
STATIC_TEXT(DAT_00780da4, FUN_004fdce0)
STATIC_TEXT(DAT_00780da8, FUN_004fdd10)
STATIC_TEXT(DAT_00780dac, FUN_004fdd40)
STATIC_TEXT(DAT_00780db0, FUN_004fdd70)
STATIC_TEXT(DAT_00780db4, FUN_004fdda0)
STATIC_TEXT(DAT_00780db8, FUN_004fddd0)
STATIC_TEXT(DAT_00780dc0, FUN_004fde00)
STATIC_TEXT(DAT_00780dcc, FUN_004fde90)
STATIC_TEXT(DAT_00780dd0, FUN_004fdec0)
STATIC_TEXT(DAT_00780dd4, FUN_004fdef0)
STATIC_TEXT(DAT_00780dd8, FUN_004fdf20)
STATIC_TEXT(DAT_00780ddc, FUN_004fdf50)
STATIC_TEXT(LSDAT_007a1f78, LS_004fea50)
STATIC_TEXT(LSDAT_007a1f70, LS_004fe9f0)
STATIC_TEXT(LSDAT_007a1f6c, LS_004fe9c0)
STATIC_TEXT(LSDAT_007a1f64, LS_004fe990)
STATIC_TEXT(LSDAT_007a1f60, LS_004fe960)

void ConstructionDialog::FUN_004fb020()
{
    RECT kinds = { 0, 0, 0, 0 };
    RECT parts = { 0, 0, 0, 0 };
    RECT design = { 0, 0, 0, 0 };
    RECT corner = { 0, 0, 0, 0 };
    RECT models = { 0, 0, 0, 0 };
    RECT made = { 0, 0, 0, 0 };         // what it's made of: its name and script, or its state
    RECT picture = { 0, 0, 0, 0 };
    RECT about = { 0, 0, 0, 0 };        // what it adds up to
    FUN_004ff290(&kinds, &parts, &design, &corner, &models, &field_268);
    FUN_004ff730(&design, &made, &picture, &about);
    field_27c.left = kinds.left - scaled(-8.0f);
    field_27c.right = kinds.right - scaled(8.0f);
    field_27c.top = kinds.top - scaled(-8.0f);
    field_27c.bottom = kinds.bottom - scaled(8.0f);

    // The title
    START_STATIC(DAT_00780ddc, LSDAT_007a1f8c, 1, FUN_004fdf50)
    RECT place = { 0, 0, 0, 0 };
    int line = title_line();
    if (field_90 == 0) {
        FORMAT(DAT_00780dd8, LSDAT_007a1f8c, 2, FUN_004fdf20, "translateConstructorDialogTitle")
        DAT_00780ddc.ref(&DAT_00780dd8);
    } else {
        FORMAT(DAT_00780dd4, LSDAT_007a1f8c, 4, FUN_004fdef0,
               "translateConstructorBuildingsDialogTitle")
        DAT_00780ddc.ref(&DAT_00780dd4);
    }
    SIZE size = SIZE_IN(DAT_00780ddc, TITLE);
    place_inside_frame(&place);
    place.left += scaled(10.0f);
    place.right = size.cx + place.left;
    place.top += scaled(4.0f);
    place.bottom = place.top + line;
    new_label()->make_text(DAT_00780ddc.buffer->text, 0x90000000, &place, this, 0x6027,
                           g_looks[TITLE]);

    // From the right: the button that closes it, one more, the money and
    // whether the game is paused
    if (field_90 == 1) {
        int width = 0;
        if (LSDAT_007650b0
            && g_interface->get_part()->player->research->best_entries[6].count > 0) {
            if (LSDAT_007a2640) {
                place_inside_frame(&place);
                place.right -= g_looks[CLOSE]->width;
                width = g_looks[PAUSED]->width;
                place.left = place.right - width;
                place.bottom = g_looks[PAUSED]->height + place.top;
                new_button()->make_button(g_empty_text, 0x90000000, &place, this, 0x603f,
                                          g_looks[field_434 ? NOT_PAUSED : PAUSED]);
            } else {
                FORMAT(DAT_00780dd0, LSDAT_007a1f8c, 8, FUN_004fdec0,
                       "translateUpgradeAllShieldsInBuildings")
                place_inside_frame(&place);
                size = SIZE_IN(DAT_00780dd0, BUTTON);
                width = magnitude(g_looks[BUTTON]->width) + size.cx;
                place.right += scaled(-2.0f) - g_looks[CLOSE]->width;
                place.left = place.right - width;
                place.bottom = g_looks[BUTTON]->height + place.top;
                new_button()->LS_00639810(DAT_00780dd0.buffer->text, 0x90000000, &place, this,
                                          0x603f, g_looks[BUTTON]);
                width += scaled(2.0f);
            }
        }
        FORMAT(LSDAT_007a1f78, LSDAT_007a1f8c, 0x10, LS_004fea50, "translateConstructionCenterMoney")
        SIZE word = SIZE_IN(LSDAT_007a1f78, TEXT);
        SIZE number = LS_00678500("7654321", 0, g_looks[TEXT]->found_font_called(0), -1, 0);
        place_inside_frame(&place);
        place.right += -scaled(10.0f) - g_looks[CLOSE]->width - width;
        place.left = place.right - number.cx;
        int high = g_looks[CLOSE]->height;
        GameFont *font = g_looks[TEXT]->found_font_called(0);
        place.top += (high - font->line_height - font->size(font->field_52065)) / 2;
        place.bottom = g_looks[TEXT]->found_font_called(0)->line() + place.top;
        START_STATIC(DAT_00780dcc, LSDAT_007a1f8c, 0x20, FUN_004fde90)
        field_164 = g_interface->get_part()->money;
        format_wide(&DAT_00780dcc, L"%d", field_164);
        field_2ac = new_label();
        ((TextControl *)field_2ac)->make_text(DAT_00780dcc.buffer->text, 0x90000000, &place, this, 0x603b,
                                g_looks[TEXT]);
        place.right = place.left;
        place.left -= word.cx;
        new_label()->make_text(LSDAT_007a1f78.buffer->text, 0x90000000, &place, this, 0x603c,
                               g_looks[TEXT]);
        FORMAT(LSDAT_007a1f70, LSDAT_007a1f8c, 0x40, LS_004fe9f0,
               "translateFullDialogInfoGamePaused")
        WideText paused;
        paused.init();
        if (is_paused())
            give_text(paused, LSDAT_007a1f70);
        size = SIZE_IN(LSDAT_007a1f70, TEXT);
        place.right = place.left - scaled(10.0f);
        place.left = place.right - size.cx;
        new_label()->make_text(paused.buffer->text, 0x90000000, &place, this, 0x603d,
                               g_looks[TEXT]);
        drop(paused);
    } else {
        int width = 0;
        field_434 = g_interface->get_part()->player->field_298;
        if (LSDAT_007650ac) {
            if (LSDAT_007a263c) {
                place_inside_frame(&place);
                width = g_looks[PAUSED]->width;
                place.right -= g_looks[CLOSE]->width;
                place.left = place.right - width;
                place.bottom = g_looks[PAUSED]->height + place.top;
                new_button()->make_button(g_empty_text, 0x90000000, &place, this, 0x603e,
                                          g_looks[field_434 ? NOT_PAUSED : PAUSED]);
            } else {
                START_STATIC(LSDAT_007a1f6c, LSDAT_007a1f8c, 0x80, LS_004fe9c0)
                START_STATIC(LSDAT_007a1f64, LSDAT_007a1f68, 1, LS_004fe990)
                if (!LSDAT_007a1f6c.buffer->length) {
                    look_up_text(&LSDAT_007a1f6c, "translatePauseProduction");
                    look_up_text(&LSDAT_007a1f64, "translateResumeProduction");
                }
                WideText text;
                text.init();
                if (g_interface->get_part()->player->field_298)
                    give_text(text, LSDAT_007a1f64);
                else
                    give_text(text, LSDAT_007a1f6c);
                place_inside_frame(&place);
                int resume = SIZE_IN(LSDAT_007a1f64, BUTTON).cx;
                int pause = SIZE_IN(LSDAT_007a1f6c, BUTTON).cx;
                width = (resume > pause ? resume : pause) + magnitude(g_looks[BUTTON]->width);
                place.right += scaled(-2.0f) - g_looks[CLOSE]->width;
                place.left = place.right - width;
                place.bottom = g_looks[BUTTON]->height + place.top;
                new_button()->LS_00639810(text.buffer->text, 0x90000000, &place, this, 0x603e,
                                          g_looks[BUTTON]);
                width += scaled(2.0f);
                drop(text);
            }
        }
        FORMAT(LSDAT_007a1f60, LSDAT_007a1f68, 2, LS_004fe960, "translateFullDialogInfoGamePaused")
        place_inside_frame(&place);
        size = SIZE_IN(LSDAT_007a1f60, TEXT);
        place.right += -scaled(10.0f) - g_looks[CLOSE]->width - width;
        place.left = place.right - size.cx;
        int high = g_looks[CLOSE]->height;
        GameFont *font = g_looks[TEXT]->found_font_called(0);
        place.top += (high - font->line_height - font->size(font->field_52065)) / 2;
        place.bottom = g_looks[TEXT]->found_font_called(0)->line() + place.top;
        WideText paused;
        paused.init();
        if (is_paused())
            give_text(paused, LSDAT_007a1f60);
        new_label()->make_text(paused.buffer->text, 0x90000000, &place, this, 0x603d,
                               g_looks[TEXT]);
        drop(paused);
    }

    // The frames
    new_button()->LS_00639810(g_empty_wide_text, 0x90000007, &kinds, this, 0x601e, g_looks[FRAME]);
    new_button()->LS_00639810(g_empty_wide_text, 0x90000007, &parts, this, 0x601f, g_looks[FRAME]);
    new_button()->LS_00639810(g_empty_wide_text, 0x90000007, &design, this, 0x6020,
                              g_looks[FRAME]);
    if (field_90 == 1)
        new_button()->LS_00639810(g_empty_wide_text, 0x90000007, &models, this, 0x6023,
                                  g_looks[FRAME]);
    field_2b4 = new_picture();
    field_2b4->FUN_0062e490(0x90000000, &picture, this, 0x602e, 0);
    field_2b4->FUN_0062ed00(0.125f, 0.0f, 0.0f);

    // What it adds up to: a text in each quarter
    new_label()->LS_00638770(g_empty_text, 0x90000000, &about, this, 0x6021,
                             g_looks[DESCRIPTION]);
    RECT quarter = { 0, 0, 0, 0 };
    int margin = magnitude(g_looks[DESCRIPTION]->height) / 2 - scaled(-4.0f);
    Look *values = g_looks[VALUES];
    line = values->found_font_called(0)->line();
    int half = (about.right - magnitude(g_looks[GAP]->width) - about.left) / 2 + about.left;
    quarter.left = about.left + margin;
    quarter.top = about.top + margin;
    quarter.right = half;
    quarter.bottom = about.bottom - line - margin;
    field_2c0 = new_label();
    ((TextControl *)field_2c0)->LS_00638770(g_empty_text, 0x8000000c, &quarter, this, 0x602f, values);
    quarter.left = half;
    quarter.top = about.top + margin;
    quarter.right = about.right - margin;
    quarter.bottom = about.bottom - line - margin;
    field_2c4 = new_label();
    ((TextControl *)field_2c4)->LS_00638770(g_empty_text, 0x8000000c, &quarter, this, 0x6030, values);
    quarter.left = margin + about.left;
    quarter.top = about.bottom - line - margin;
    quarter.right = half;
    quarter.bottom = about.bottom - margin;
    field_2c8 = new_label();
    ((TextControl *)field_2c8)->LS_00638770(g_empty_text, 0x8000000c, &quarter, this, 0x6031, values);
    quarter.left = half;
    quarter.top = about.bottom - line - margin;
    quarter.right = about.right - margin;
    quarter.bottom = about.bottom - margin;
    field_2cc = new_label();
    ((TextControl *)field_2cc)->LS_00638770(g_empty_text, 0x8000000c, &quarter, this, 0x6032, values);

    // The buttons that add the design to the records and change one, as wide
    // as the wider text
    START_STATIC(DAT_00780dc0, LSDAT_007a1f68, 4, FUN_004fde00)
    RECT button = { 0, 0, 0, 0 };
    int widest = 0;
    int high = g_looks[BUTTON]->height;
    FORMAT(DAT_00780db8, LSDAT_007a1f68, 8, FUN_004fddd0, "translateConstructorAddToList")
    DAT_00780dc0.ref(&DAT_00780db8);
    int wide = WIDTH_OF(DAT_00780dc0, BUTTON);
    if (wide > widest)
        widest = wide;
    FORMAT(DAT_00780db4, LSDAT_007a1f68, 0x10, FUN_004fdda0, "translateConstructorUpdate")
    DAT_00780dc0.ref(&DAT_00780db4);
    wide = WIDTH_OF(DAT_00780dc0, BUTTON);
    if (wide > widest)
        widest = wide;
    widest += scaled(40.0f);
    button.left = (made.right - made.left) / 2 - widest / 2 + made.left;
    button.right = widest + button.left;
    button.bottom = made.bottom;
    button.top = button.bottom - high;
    field_2bc = new_button();
    ((Button *)field_2bc)->make_button(g_empty_text, 0x80000000, &button, this, 0x602c,
                                       g_looks[BUTTON]);
    button.bottom = button.top - scaled(4.0f);
    button.top = button.bottom - high;
    field_2b8 = new_button();
    ((Button *)field_2b8)->make_button(g_empty_text, 0x80000000, &button, this, 0x602b,
                                       g_looks[BUTTON]);

    // The name and the script, or the unit's state
    RECT list = { 0, 0, 0, 0 };
    if (field_90 == 0) {
        RECT word = { 0, 0, 0, 0 };
        RECT edit = { 0, 0, 0, 0 };
        START_STATIC(DAT_00780db0, LSDAT_007a1f68, 0x20, FUN_004fdd70)
        START_STATIC(DAT_00780dac, LSDAT_007a1f68, 0x40, FUN_004fdd40)
        if (!DAT_00780db0.buffer->length) {
            look_up_text(&DAT_00780db0, "translateConstructorName");
            look_up_text(&DAT_00780dac, "translateConstructorScript");
        }
        int name = WIDTH_OF(DAT_00780db0, TEXT);
        int script = WIDTH_OF(DAT_00780dac, TEXT);
        int words = name > script ? name : script;
        line = g_looks[TEXT]->found_font_first(0)->line();
        int edited = magnitude(g_looks[DESCRIPTION]->height)
            + g_looks[DESCRIPTION]->found_font_first(0)->line();
        int listed = magnitude(g_looks[DESCRIPTION]->height)
            + g_looks[DESCRIPTION]->found_font_first(0)->line();
        word.left = made.left;
        word.right = words + made.left;
        word.bottom = scaled(2.0f) - (edited - line) / 2 + made.top + edited;
        word.top = word.bottom - line;
        new_label()->make_text(DAT_00780db0.buffer->text, 0x90000002, &word, this, 0x6027,
                               g_looks[TEXT]);
        edit.left = word.right - scaled(-8.0f);
        edit.right = made.right;
        edit.top = made.top - scaled(-2.0f);
        edit.bottom = edit.top + edited;
        EditControl *control = new_edit();
        control->FUN_006357c0(0x90000080, &edit, this, 0x6029, 0);
        control->FUN_00635b90(1);
        word.left = made.left;
        word.right = words + made.left;
        word.bottom = scaled(2.0f) - (listed - line) / 2 - scaled(-5.0f) + listed + edited + made.top;
        word.top = word.bottom - line;
        new_label()->make_text(DAT_00780dac.buffer->text, 0x90000002, &word, this, 0x6027,
                               g_looks[TEXT]);
        list.left = word.right - scaled(-8.0f);
        list.right = made.right;
        list.top = scaled(2.0f) - scaled(-5.0f) + made.top + edited;
        list.bottom = made.bottom;
        new_list()->FUN_00638060(0x90000003, &list, this, 0x602a, 0);
    } else {
        line = g_looks[TEXT]->found_font_first(0)->line();
        list.left = made.left;
        list.right = made.right;
        list.top = made.top - scaled(-2.0f);
        list.bottom = list.top + line * 3;
        new_label()->LS_00638770(g_empty_text, 0x90000000, &list, this, 0x6028, g_looks[TEXT]);
    }

    // The buttons that scroll the parts, and the one that closes it
    int parts_left = parts.left - scaled(-8.0f);
    int models_left = models.left - scaled(-8.0f);
    int models_right = models.right - scaled(8.0f);
    Look *arrow = g_looks[ON];
    int ends = magnitude(arrow->height);
    wide = arrow->width;
    const RECT &arrow_piece = arrow->held_piece(0, 0);
    int step = arrow_piece.bottom - arrow_piece.top;
    high = (field_268 / 2 - ends) / step * step + ends;     // whole pieces, half a row at most
    RECT scroll;
    scroll.right = parts.right - scaled(8.0f);
    scroll.left = scroll.right - wide;
    scroll.bottom = (parts.bottom - parts.top) / 2 + parts.top;
    scroll.top = scroll.bottom - high;
    new_button()->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6026, g_looks[BACK]);
    scroll.right = parts.right - scaled(8.0f);
    scroll.left = scroll.right - wide;
    scroll.top = (parts.bottom - parts.top) / 2 + parts.top;
    scroll.bottom = scroll.top + high;
    new_button()->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6025, g_looks[ON]);
    int parts_right = scroll.left - scaled(4.0f);
    FUN_00509360(0);
    FUN_005093b0(0);
    RECT close = { 0, 0, 0, 0 };
    place_inside_frame(&close);
    close.left = close.right - g_looks[CLOSE]->width;
    close.bottom = g_looks[CLOSE]->height + close.top;
    new_button()->make_button(g_empty_text, 0x90000000, &close, this, 0x602d, g_looks[CLOSE]);
    // The same of the models
    if (field_90 == 1) {
        scroll.right = models.right - scaled(8.0f);
        scroll.left = scroll.right - wide;
        scroll.bottom = (models.bottom - models.top) / 2 + models.top;
        scroll.top = scroll.bottom - high;
        new_button()->make_button(g_empty_text, 0x90000000, &scroll, this, 0x603a,
                                  g_looks[BACK]);
        scroll.right = models.right - scaled(8.0f);
        scroll.left = scroll.right - wide;
        scroll.top = (models.bottom - models.top) / 2 + models.top;
        scroll.bottom = scroll.top + high;
        new_button()->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6039,
                                  g_looks[ON]);
        models_right = scroll.left - scaled(8.0f);
        FUN_00509570(0);
        FUN_005095c0(0);
    }

    // The buttons over the tabs, from the right: the records saved, one
    // taken out, and moved
    if (field_90 == 0) {
        Look *tabs = g_looks[TABS];
        Look *tab = g_looks[*found_values(tabs, 2)];
        int around = g_looks[FRAME]->height;
        int border = tabs->height;
        int edge = tab->height;
        const RECT &piece = tab->held_piece(0, 2);
        int tall = piece.bottom - piece.top;
        int between = g_looks[SEPARATOR]->height;
        int bottom = magnitude(around) / 2 + magnitude(border) / 2 + models.top
            + magnitude(between) / 2 - magnitude(tall) * 2 + magnitude(edge);
        int right = -(magnitude(tabs->width) / 2) - magnitude(g_looks[FRAME]->width) / 2
            + models.right;
        int side = g_looks[CLOSE]->width;
        int count = 1;
        Button *control;
        if (g_interface->FUN_0048e320()) {
            scroll.left = right - side;
            scroll.top = bottom - side;
            scroll.right = side + scroll.left;
            scroll.bottom = bottom;
            control = new_button();
            control->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6038, g_looks[SAVE]);
            count = 2;
            TIP(DAT_00780da8, LSDAT_007a1f68, 0x80, FUN_004fdd10, "translateContructorButtonSave",
                control)
        }
        scroll.left = right - count * side;
        scroll.right = scroll.left + side;
        scroll.top = bottom - side;
        scroll.bottom = bottom;
        control = new_button();
        control->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6037, g_looks[CLOSE]);
        count++;
        TIP(DAT_00780da4, LSDAT_007a1f44, 1, FUN_004fdce0, "translateContructorButtonDelete", control)
        scroll.left = right - count * side;
        scroll.right = side + scroll.left;
        scroll.top = bottom - side;
        scroll.bottom = bottom;
        control = new_button();
        control->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6035, g_looks[RIGHT]);
        count++;
        TIP(DAT_00780da0, LSDAT_007a1f44, 2, FUN_004fdcb0, "translateContructorButtonMoveRight",
            control)
        scroll.left = right - count * side;
        scroll.right = side + scroll.left;
        scroll.top = bottom - side;
        scroll.bottom = bottom;
        control = new_button();
        control->make_button(g_empty_text, 0x90000000, &scroll, this, 0x6036, g_looks[LEFT]);
        TIP(DAT_00780d9c, LSDAT_007a1f44, 4, FUN_004fdc80, "translateContructorButtonMoveLeft",
            control)
    }

    // How many parts and models fit, and how wide each is then
    field_28c.left = parts_left;
    field_28c.right = parts_right;
    field_28c.top = parts.top - scaled(-8.0f);
    field_28c.bottom = parts.bottom - scaled(8.0f);
    field_278 = (field_28c.right - scaled(4.0f) - field_28c.left) / (field_268 - scaled(-4.0f));
    field_270 = ((1 - field_278) * scaled(4.0f) + field_28c.right - field_28c.left) / field_278;
    field_29c.left = models_left;
    field_29c.right = models_right;
    field_29c.top = models.top - scaled(-8.0f);
    field_29c.bottom = models.bottom - scaled(8.0f);
    field_274 = (field_29c.right - scaled(4.0f) - field_29c.left) / (field_268 - scaled(-4.0f));
    field_26c = ((1 - field_274) * scaled(4.0f) + field_29c.right - field_29c.left) / field_274;

    // The button for a design from nothing
    if (field_90 == 0) {
        scroll.left = corner.left - scaled(-8.0f);
        scroll.right = scroll.left + field_268;
        scroll.bottom = -(magnitude(g_looks[SEPARATOR]->height) / 2)
            - magnitude(g_looks[TABS]->height) / 2
            - magnitude(g_looks[FRAME]->height) / 2 + corner.bottom;
        scroll.top = scroll.bottom - field_268;
        MeshButton *fresh = new_picture();
        fresh->FUN_0062e490(0x90000000, &scroll, this, 0x6033, 0);
        NineMeshes meshes;
        const Type_004e4970 *look = FUN_004e4f30(1, meshes.field_0, 1);
        if (DAT_0078143c)
            fresh->FUN_0062ec80(meshes.field_0, g_interface->get_part()->player->colour,
                                DAT_0074655c, DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);
        else {
            int colour = g_interface->get_part()->player->colour;
            fresh->FUN_0062ec80(meshes.field_0, colour, look ? look->field_0[2] : 2.0f,
                                look ? look->field_0[0] : 0.0f, look ? look->field_0[1] : 0.0f,
                                look ? look->field_0[3] : 0.0f, look ? look->field_0[4] : 1.0f);
        }
        if (DAT_0078143c)
            fresh->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
        else
            fresh->FUN_0062ed00(0.125f, 0.0f, 0.0f);
        line = g_looks[NEW]->found_font_freed(0)->line();
        FORMAT(DAT_00780d94, LSDAT_007a1f44, 8, FUN_004fdc50, "translateConstructorNew")
        fresh->place_inside_frame(&scroll);
        if (!field_254) {
            scroll.bottom = scroll.top + line * 2;
            new_label()->make_text(DAT_00780d94.buffer->text, 0x90000000, &scroll,
                                   fresh->field_84, 0x6034, g_looks[NEW]);
        } else {
            ControlTip *tip = new_tip();
            tip->FUN_0063a7c0(DAT_00780d94.buffer->text, fresh, 1, 0, 0);
            field_2d0.add_window(tip);
        }
        meshes.drop();
    }
    chosen_part_kind = -1;
    first_model = 0;
    field_264 = 0;
    field_194 = -1;
    chosen_model = -1;

    // The records by their kinds, ships only where a level has water
    if (field_90 == 0) {
        models.left += magnitude(g_looks[FRAME]->height) / 2;
        models.right -= magnitude(g_looks[FRAME]->height) / 2;
        models.top += magnitude(g_looks[FRAME]->height) / 2;
        models.bottom -= magnitude(g_looks[FRAME]->height) / 2;
        kind_tabs = new_tabs();
        kind_tabs->FUN_00639560(0x90000000, &models, this, 0x6014, 0);
        ProductionItemPage *military = new_page();
        military->FUN_0050a7b0(kind_tabs, 0, 0x10);
        ProductionItemPage *civil = new_page();
        civil->FUN_0050a7b0(kind_tabs, 1, 0x20);
        if (g_interface->get_part()->player->race != RACE_LC) {
            for (int i = 0; i < 4; i++) {
                if (g_levels[i] && g_levels[i]->header.field_14 == 1) {
                    ProductionItemPage *ships = new_page();
                    ships->FUN_0050a7b0(kind_tabs, 2, 2);
                    let_go(ships);
                    break;
                }
            }
        }
        show_page(0);
        let_go(civil);
        let_go(military);
    } else
        FUN_00505000(0);

    MapObject *object = DAT_00780e0c;
    if (field_90 != 0) {
        FUN_005066c0();
        if (object) {
            int model = -1;
            for (int i = 0; i < g_models_shown.count; i++) {
                if (object == g_models_shown.elements[i]) {
                    model = i;
                    break;
                }
            }
            if (model != -1) {
                FUN_004fe970(model);
                FUN_004ff070(model - first_model, 0, 0);
            } else {
                chosen_model = -1;
                FUN_00502ef0(object);
            }
        }
        return;
    }
    start_design();
}
