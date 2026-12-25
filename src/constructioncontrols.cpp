// The controls of the dialog that builds, changes and makes units made
// (src/dialog.h's ConstructionDialog; ConstructionDialog::make_controls): its title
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
#include "constructionids.h"

extern "C" MapObject *g_designed_object;    // the unit it changes, or 0
extern "C" ObjectArray g_models_shown;      // the models shown
extern "C" int is_paused();                 // whether the game is paused
extern "C" const MeshPose *__stdcall FUN_004e4f30(int number, Mesh **meshes, int page);
extern "C" const char g_empty_text[];       // an empty text
extern "C" const WCHAR g_empty_wide_text[];  // and in UTF-16

extern "C" int LSDAT_007650b0;              // there's a button for all the buildings' shields,
extern "C" int LSDAT_007a2640;              // with a look, not a text
extern "C" int LSDAT_007650ac;              // and one that stops the production
extern "C" int LSDAT_007a263c;
extern "C" int g_controls_have_tips;        // whether the controls have tips
// How a mesh is seen, by the console's variables or not
extern "C" int g_animbutton_useconsole;
extern "C" float g_animbutton_alpha;
extern "C" float g_animbutton_speed_beta;
extern "C" float g_animbutton_speed_phi;
extern "C" float g_animbutton_x;
extern "C" float g_animbutton_y;
extern "C" float g_animbutton_z;
extern "C" float g_animbutton_beta;
extern "C" float g_animbutton_speed_alpha;

// The looks used here, by their numbers
enum { TEXT = 2, BUTTON = 3, DESCRIPTION = 6, FRAME = 7, TABS = 8, SEPARATOR = 21, GAP = 24,
       PAUSED = 37, NOT_PAUSED = 39, BACK = 41, ON = 42, CLOSE = 45, SAVE = 46, NEW = 52,
       RIGHT = 53, LEFT = 55, VALUES = 56, TITLE = 61 };

static __forceinline int magnitude(int number)
{
    return number < 0 ? -number : number;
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
    page->record_ids.elements = 0;
    page->record_ids.grow_by = 0;
    page->record_ids.room = 0;
    page->record_ids.count = 0;
    set_vftable(&page->record_ids, &NumberArrayBase::vftable);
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
        found.let_go_called();
        return 0;
    }
    const int *values = found.held->values.of_kind(kind);
    found.let_go_called();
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
    g_looks[TITLE]->states.find_state(0, &found.held);
    LookState *state = found.held;
    int font = state->values.first_called();
    GameFont *made;
    if (font < 0) {
        if (state)
            state->release_reference();
        made = 0;
    } else {
        made = g_font_list[font];
        found.let_go_called();
    }
    return made->line();
}

#define SIZE_IN(text_, look)                                                   \
    measure_text(text_.buffer->text, 0, g_looks[look]->found_font_called(0), -1, 0)
#define WIDTH_OF(text_, look)                                                  \
    measure_text(text_.buffer->text, 0, g_looks[look]->found_font_first(0), -1, 0).cx

#define TIP(dialog, text_, guard, bit, destroyed, key, button)                 \
    if (g_controls_have_tips) {                                                \
        FORMAT(text_, guard, bit, destroyed, key)                              \
        ControlTip *tip = new_tip();                                           \
        tip->make_for_control(text_.buffer->text, button, 1, 0, 0);            \
        dialog->kind_tips.add_window(tip);                                      \
    }

extern "C" BYTE g_make_controls_statics, g_make_controls_statics_2, g_make_controls_statics_3;
STATIC_TEXT(g_constructor_new_text, destruct_constructor_new_text)
STATIC_TEXT(g_contructor_button_move_left_text, destruct_contructor_button_move_left_text)
STATIC_TEXT(g_contructor_button_move_right_text, destruct_contructor_button_move_right_text)
STATIC_TEXT(g_contructor_button_delete_text, destruct_contructor_button_delete_text)
STATIC_TEXT(g_contructor_button_save_text, destruct_contructor_button_save_text)
STATIC_TEXT(g_constructor_script_text, destruct_constructor_script_text)
STATIC_TEXT(g_constructor_name_text, destruct_constructor_name_text)
STATIC_TEXT(g_constructor_update_in_constructioncontrols_text,
            destruct_constructor_update_in_constructioncontrols_text)
STATIC_TEXT(g_constructor_add_to_list_in_constructioncontrols_text,
            destruct_constructor_add_to_list_in_constructioncontrols_text)
STATIC_TEXT(g_measured_button_text, destruct_measured_button_text)
STATIC_TEXT(g_construction_number_text, destruct_construction_number_text)
STATIC_TEXT(g_upgrade_all_shields_in_buildings_in_constructioncontrols_text,
            destruct_upgrade_all_shields_in_buildings_in_constructioncontrols_text)
STATIC_TEXT(g_constructor_buildings_dialog_title_text, destruct_constructor_buildings_dialog_title_text)
STATIC_TEXT(g_constructor_dialog_title_text, destruct_constructor_dialog_title_text)
STATIC_TEXT(g_construction_title_text, destruct_construction_title_text)
STATIC_TEXT(g_construction_center_money_text, destruct_construction_center_money_text)
STATIC_TEXT(g_full_dialog_info_game_paused_in_constructioncontrols_1_text,
            destruct_full_dialog_info_game_paused_in_constructioncontrols_1_text)
STATIC_TEXT(g_pause_production_in_constructioncontrols_text,
            destruct_pause_production_in_constructioncontrols_text)
STATIC_TEXT(g_resume_production_in_constructioncontrols_text,
            destruct_resume_production_in_constructioncontrols_text)
STATIC_TEXT(g_full_dialog_info_game_paused_in_constructioncontrols_2_text,
            destruct_full_dialog_info_game_paused_in_constructioncontrols_2_text)

// The building it is opened for: as one of the models shown, or by itself
static __forceinline void show_object(ConstructionDialog *dialog, MapObject *object)
{
    int model = -1;
    for (int i = 0; i < g_models_shown.count; i++) {
        if (object == g_models_shown.elements[i]) {
            model = i;
            break;
        }
    }
    if (model != -1) {
        dialog->scroll_models_to(model);
        dialog->press_model(model - dialog->first_model, 0, 0);
    } else {
        dialog->chosen_model = -1;
        dialog->show_unit_design(object);
    }
}

// The records by their kinds, ships only where a level has water
static __forceinline void make_record_tabs(ConstructionDialog *dialog, RECT &models)
{
    models.left += magnitude(g_looks[FRAME]->height) / 2;
    models.right -= magnitude(g_looks[FRAME]->height) / 2;
    models.top += magnitude(g_looks[FRAME]->height) / 2;
    models.bottom -= magnitude(g_looks[FRAME]->height) / 2;
    dialog->kind_tabs = new_tabs();
    dialog->kind_tabs->make_tabs(0x90000000, &models, dialog, CONSTRUCTION_KINDS, 0);
    ProductionItemPage *military = new_page();
    military->make_production_page(dialog->kind_tabs, 0, 0x10);
    ProductionItemPage *civil = new_page();
    civil->make_production_page(dialog->kind_tabs, 1, 0x20);
    if (g_interface->get_part()->player->race != RACE_LC) {
        for (int i = 0; i < 4; i++) {
            if (g_levels[i] && g_levels[i]->header.liquid == 1) {
                ProductionItemPage *ships = new_page();
                ships->make_production_page(dialog->kind_tabs, 2, 2);
                let_go(ships);
                break;
            }
        }
    }
    dialog->show_page(0);
    let_go(civil);
    let_go(military);
}

// The button for a design from nothing, with a picture
static __forceinline void make_new_button(ConstructionDialog *dialog, const RECT &corner)
{
    int line;
    RECT scroll;
    scroll.left = corner.left - scaled(-8.0f);
    scroll.right = scroll.left + dialog->part_height;
    scroll.bottom = -(magnitude(g_looks[SEPARATOR]->height) / 2)
        - magnitude(g_looks[TABS]->height) / 2
        - magnitude(g_looks[FRAME]->height) / 2 + corner.bottom;
    scroll.top = scroll.bottom - dialog->part_height;
    MeshButton *fresh = new_picture();
    fresh->make_mesh_button(0x90000000, &scroll, dialog, CONSTRUCTION_NEW, 0);
    NineMeshes meshes;
    const MeshPose *look = FUN_004e4f30(1, meshes.meshes, 1);
    if (g_animbutton_useconsole)
        fresh->set_meshes(meshes.meshes, g_interface->get_part()->player->colour,
                          g_animbutton_z, g_animbutton_x, g_animbutton_y, g_animbutton_alpha,
                          g_animbutton_beta);
    else {
        int colour = g_interface->get_part()->player->colour;
        fresh->set_meshes(meshes.meshes, colour, look ? look->numbers[2] : 2.0f,
                          look ? look->numbers[0] : 0.0f, look ? look->numbers[1] : 0.0f,
                          look ? look->numbers[3] : 0.0f, look ? look->numbers[4] : 1.0f);
    }
    if (g_animbutton_useconsole)
        fresh->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
    else
        fresh->set_turning(0.125f, 0.0f, 0.0f);
    line = g_looks[NEW]->found_font_freed(0)->line();
    FORMAT(g_constructor_new_text, g_make_controls_statics_3, 8, destruct_constructor_new_text,
           "translateConstructorNew")
    fresh->place_inside_frame(&scroll);
    if (!dialog->parts_have_tips) {
        scroll.bottom = scroll.top + line * 2;
        new_label()->make_text(g_constructor_new_text.buffer->text, 0x90000000, &scroll,
                               fresh->mesh_window, CONSTRUCTION_NEW_LABEL, g_looks[NEW]);
    } else {
        ControlTip *tip = new_tip();
        tip->make_for_control(g_constructor_new_text.buffer->text, fresh, 1, 0, 0);
        dialog->kind_tips.add_window(tip);
    }
    meshes.drop();
}

// Over the tabs, from the right: the records saved, one taken out, and moved
static __forceinline void make_record_buttons(ConstructionDialog *dialog, const RECT &models)
{
    RECT scroll;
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
    if (g_interface->get_shown_level()) {
        scroll.left = right - side;
        scroll.top = bottom - side;
        scroll.right = side + scroll.left;
        scroll.bottom = bottom;
        control = new_button();
        control->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_SAVE, g_looks[SAVE]);
        count = 2;
        TIP(dialog, g_contructor_button_save_text, g_make_controls_statics_2, 0x80,
            destruct_contructor_button_save_text,
            "translateContructorButtonSave", control)
    }
    scroll.left = right - count * side;
    scroll.right = scroll.left + side;
    scroll.top = bottom - side;
    scroll.bottom = bottom;
    control = new_button();
    control->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_REMOVE, g_looks[CLOSE]);
    count++;
    TIP(dialog, g_contructor_button_delete_text, g_make_controls_statics_3, 1,
        destruct_contructor_button_delete_text, "translateContructorButtonDelete",
        control)
    scroll.left = right - count * side;
    scroll.right = side + scroll.left;
    scroll.top = bottom - side;
    scroll.bottom = bottom;
    control = new_button();
    control->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_NEXT, g_looks[RIGHT]);
    count++;
    TIP(dialog, g_contructor_button_move_right_text, g_make_controls_statics_3, 2,
        destruct_contructor_button_move_right_text, "translateContructorButtonMoveRight",
        control)
    scroll.left = right - count * side;
    scroll.right = side + scroll.left;
    scroll.top = bottom - side;
    scroll.bottom = bottom;
    control = new_button();
    control->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_PREVIOUS, g_looks[LEFT]);
    TIP(dialog, g_contructor_button_move_left_text, g_make_controls_statics_3, 4,
        destruct_contructor_button_move_left_text, "translateContructorButtonMoveLeft",
        control)
}

// How many parts and models fit, and how wide each is then
static __forceinline void measure_lists(ConstructionDialog *dialog, const RECT &parts,
                                        const RECT &models, int parts_left, int parts_right,
                                        int models_left, int models_right)
{
    dialog->parts_place.left = parts_left;
    dialog->parts_place.right = parts_right;
    dialog->parts_place.top = parts.top - scaled(-8.0f);
    dialog->parts_place.bottom = parts.bottom - scaled(8.0f);
    dialog->part_columns = (dialog->parts_place.right - scaled(4.0f) - dialog->parts_place.left)
        / (dialog->part_height - scaled(-4.0f));
    dialog->part_width = ((1 - dialog->part_columns) * scaled(4.0f) + dialog->parts_place.right
                          - dialog->parts_place.left) / dialog->part_columns;
    dialog->models_place.left = models_left;
    dialog->models_place.right = models_right;
    dialog->models_place.top = models.top - scaled(-8.0f);
    dialog->models_place.bottom = models.bottom - scaled(8.0f);
    dialog->models_across = (dialog->models_place.right - scaled(4.0f) - dialog->models_place.left)
        / (dialog->part_height - scaled(-4.0f));
    dialog->model_width = ((1 - dialog->models_across) * scaled(4.0f) + dialog->models_place.right
                           - dialog->models_place.left) / dialog->models_across;
}

// Those that scroll the models
static __forceinline void make_model_arrows(ConstructionDialog *dialog, const RECT &models,
                                            int high, int wide, int &models_right)
{
    RECT scroll;
    scroll.right = models.right - scaled(8.0f);
    scroll.left = scroll.right - wide;
    scroll.bottom = (models.bottom - models.top) / 2 + models.top;
    scroll.top = scroll.bottom - high;
    new_button()->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_MODELS_FORWARD,
                              g_looks[BACK]);
    scroll.right = models.right - scaled(8.0f);
    scroll.left = scroll.right - wide;
    scroll.top = (models.bottom - models.top) / 2 + models.top;
    scroll.bottom = scroll.top + high;
    new_button()->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_MODELS_BACK,
                              g_looks[ON]);
    models_right = scroll.left - scaled(8.0f);
    dialog->enable_models_back(0);
    dialog->enable_models_forward(0);
}

// The buttons that scroll the parts; how wide and high such buttons are, and how
// far they leave the parts room
static __forceinline void make_part_arrows(ConstructionDialog *dialog, const RECT &parts, int &high,
                                           int &wide, int &parts_right)
{
    Look *arrow = g_looks[ON];
    int ends = magnitude(arrow->height);
    wide = arrow->width;
    const RECT &arrow_piece = arrow->held_piece(0, 0);
    int step = arrow_piece.bottom - arrow_piece.top;
    // whole pieces, half a row at most
    high = (dialog->part_height / 2 - ends) / step * step + ends;
    RECT scroll;
    scroll.right = parts.right - scaled(8.0f);
    scroll.left = scroll.right - wide;
    scroll.bottom = (parts.bottom - parts.top) / 2 + parts.top;
    scroll.top = scroll.bottom - high;
    new_button()->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_PARTS_FORWARD,
                              g_looks[BACK]);
    scroll.right = parts.right - scaled(8.0f);
    scroll.left = scroll.right - wide;
    scroll.top = (parts.bottom - parts.top) / 2 + parts.top;
    scroll.bottom = scroll.top + high;
    new_button()->make_button(g_empty_text, 0x90000000, &scroll, dialog, CONSTRUCTION_PARTS_BACK,
                              g_looks[ON]);
    parts_right = scroll.left - scaled(4.0f);
    dialog->enable_parts_back(0);
    dialog->enable_parts_forward(0);
}

static __forceinline void make_close_button(ConstructionDialog *dialog)
{
    RECT close = { 0, 0, 0, 0 };
    dialog->place_inside_frame(&close);
    close.left = close.right - g_looks[CLOSE]->width;
    close.bottom = g_looks[CLOSE]->height + close.top;
    new_button()->make_button(g_empty_text, 0x90000000, &close, dialog, CONSTRUCTION_CLOSE, g_looks[CLOSE]);
}

// The name to be typed and the script to be chosen, each after its word
static __forceinline void make_name_and_script(ConstructionDialog *dialog, const RECT &made)
{
    int line;
    RECT list = { 0, 0, 0, 0 };
    RECT word = { 0, 0, 0, 0 };
    RECT edit = { 0, 0, 0, 0 };
    START_STATIC(g_constructor_name_text, g_make_controls_statics_2, 0x20, destruct_constructor_name_text)
    START_STATIC(g_constructor_script_text, g_make_controls_statics_2, 0x40, destruct_constructor_script_text)
    if (!g_constructor_name_text.buffer->length) {
        look_up_text(&g_constructor_name_text, "translateConstructorName");
        look_up_text(&g_constructor_script_text, "translateConstructorScript");
    }
    int name = WIDTH_OF(g_constructor_name_text, TEXT);
    int script = WIDTH_OF(g_constructor_script_text, TEXT);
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
    new_label()->make_text(g_constructor_name_text.buffer->text, 0x90000002, &word, dialog,
                           CONSTRUCTION_LABEL,
                           g_looks[TEXT]);
    edit.left = word.right - scaled(-8.0f);
    edit.right = made.right;
    edit.top = made.top - scaled(-2.0f);
    edit.bottom = edit.top + edited;
    EditControl *control = new_edit();
    control->make_edit(0x90000080, &edit, dialog, CONSTRUCTION_NAME, 0);
    control->set_wrapped(1);
    word.left = made.left;
    word.right = words + made.left;
    word.bottom = scaled(2.0f) - (listed - line) / 2 - scaled(-5.0f) + listed + edited + made.top;
    word.top = word.bottom - line;
    new_label()->make_text(g_constructor_script_text.buffer->text, 0x90000002, &word, dialog,
                           CONSTRUCTION_LABEL,
                           g_looks[TEXT]);
    list.left = word.right - scaled(-8.0f);
    list.right = made.right;
    list.top = scaled(2.0f) - scaled(-5.0f) + made.top + edited;
    list.bottom = made.bottom;
    new_list()->make_combo_box(0x90000003, &list, dialog, CONSTRUCTION_SCRIPT, 0);
}

// The unit's state, in three lines
static __forceinline void make_state(ConstructionDialog *dialog, const RECT &made)
{
    int line;
    RECT list = { 0, 0, 0, 0 };
    line = g_looks[TEXT]->found_font_first(0)->line();
    list.left = made.left;
    list.right = made.right;
    list.top = made.top - scaled(-2.0f);
    list.bottom = list.top + line * 3;
    new_label()->make_byte_text(g_empty_text, 0x90000000, &list, dialog, CONSTRUCTION_TEXT, g_looks[TEXT]);
}

// What it adds up to: a text in each quarter
static __forceinline void make_sums(ConstructionDialog *dialog, RECT &about)
{
    int line;
    new_label()->make_byte_text(g_empty_text, 0x90000000, &about, dialog, CONSTRUCTION_ABOUT,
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
    dialog->protection_text = new_label();
    ((TextControl *)dialog->protection_text)->make_byte_text(g_empty_text, 0x8000000c, &quarter, dialog,
        CONSTRUCTION_PROTECTION, values);
    quarter.left = half;
    quarter.top = about.top + margin;
    quarter.right = about.right - margin;
    quarter.bottom = about.bottom - line - margin;
    dialog->weapon_text = new_label();
    ((TextControl *)dialog->weapon_text)->make_byte_text(g_empty_text, 0x8000000c, &quarter, dialog,
        CONSTRUCTION_WEAPON, values);
    quarter.left = margin + about.left;
    quarter.top = about.bottom - line - margin;
    quarter.right = half;
    quarter.bottom = about.bottom - margin;
    dialog->cost_text = new_label();
    ((TextControl *)dialog->cost_text)->make_byte_text(g_empty_text, 0x8000000c, &quarter, dialog,
        CONSTRUCTION_COST, values);
    quarter.left = half;
    quarter.top = about.bottom - line - margin;
    quarter.right = about.right - margin;
    quarter.bottom = about.bottom - margin;
    dialog->time_text = new_label();
    ((TextControl *)dialog->time_text)->make_byte_text(g_empty_text, 0x8000000c, &quarter, dialog,
        CONSTRUCTION_TIME, values);
}

// The four parts' frames, and the design's picture
static __forceinline void make_frames(ConstructionDialog *dialog, RECT &kinds, RECT &parts,
                                      RECT &design, RECT &models, RECT &picture)
{
    new_button()->make_by_text(g_empty_wide_text, 0x90000007, &kinds, dialog, CONSTRUCTION_KINDS_FRAME,
        g_looks[FRAME]);
    new_button()->make_by_text(g_empty_wide_text, 0x90000007, &parts, dialog, CONSTRUCTION_PARTS_FRAME,
        g_looks[FRAME]);
    new_button()->make_by_text(g_empty_wide_text, 0x90000007, &design, dialog, CONSTRUCTION_DESIGN_FRAME,
                               g_looks[FRAME]);
    if (dialog->is_for_buildings == 1)
        new_button()->make_by_text(g_empty_wide_text, 0x90000007, &models, dialog, CONSTRUCTION_MODELS_FRAME,
                                   g_looks[FRAME]);
    dialog->design_picture = new_picture();
    dialog->design_picture->make_mesh_button(0x90000000, &picture, dialog, CONSTRUCTION_PICTURE, 0);
    dialog->design_picture->set_turning(0.125f, 0.0f, 0.0f);
}

// The button for all the buildings' shields, and how wide it is
static __forceinline void make_shields_button(ConstructionDialog *dialog, RECT &place,
                                              SIZE &size, int &width)
{
    if (LSDAT_007650b0
        && g_interface->get_part()->player->research->best_entries[6].count > 0) {
        if (LSDAT_007a2640) {
            dialog->place_inside_frame(&place);
            place.right -= g_looks[CLOSE]->width;
            width = g_looks[PAUSED]->width;
            place.left = place.right - width;
            place.bottom = g_looks[PAUSED]->height + place.top;
            new_button()->make_button(g_empty_text, 0x90000000, &place, dialog, CONSTRUCTION_SHIELDS,
                                      g_looks[dialog->production_waits ? NOT_PAUSED : PAUSED]);
        } else {
            FORMAT(g_upgrade_all_shields_in_buildings_in_constructioncontrols_text, g_make_controls_statics,
                   8, destruct_upgrade_all_shields_in_buildings_in_constructioncontrols_text,
                   "translateUpgradeAllShieldsInBuildings")
            dialog->place_inside_frame(&place);
            size = SIZE_IN(g_upgrade_all_shields_in_buildings_in_constructioncontrols_text, BUTTON);
            width = magnitude(g_looks[BUTTON]->width) + size.cx;
            place.right += scaled(-2.0f) - g_looks[CLOSE]->width;
            place.left = place.right - width;
            place.bottom = g_looks[BUTTON]->height + place.top;
            new_button()->make_by_text(g_upgrade_all_shields_in_buildings_in_constructioncontrols_text.buffer->text, 0x90000000, &place, dialog,
                                       CONSTRUCTION_SHIELDS, g_looks[BUTTON]);
            width += scaled(2.0f);
        }
    }
}

// For buildings, from the right: the button for all their shields, once there are
// any, the money, and whether the game is paused
static __forceinline void make_buildings_bar(ConstructionDialog *dialog)
{
    RECT place = { 0, 0, 0, 0 };
    SIZE size;
    int width = 0;
    make_shields_button(dialog, place, size, width);
    FORMAT(g_construction_center_money_text, g_make_controls_statics, 0x10,
           destruct_construction_center_money_text, "translateConstructionCenterMoney")
    SIZE word = SIZE_IN(g_construction_center_money_text, TEXT);
    SIZE number = measure_byte_text("7654321", 0, g_looks[TEXT]->found_font_called(0), -1, 0);
    dialog->place_inside_frame(&place);
    place.right += -scaled(10.0f) - g_looks[CLOSE]->width - width;
    place.left = place.right - number.cx;
    int high = g_looks[CLOSE]->height;
    GameFont *font = g_looks[TEXT]->found_font_called(0);
    place.top += (high - font->line_height - font->size(font->shadow_y)) / 2;
    place.bottom = g_looks[TEXT]->found_font_called(0)->line() + place.top;
    START_STATIC(g_construction_number_text, g_make_controls_statics, 0x20, destruct_construction_number_text)
    dialog->shown_money = g_interface->get_part()->money;
    format_wide(&g_construction_number_text, L"%d", dialog->shown_money);
    dialog->money_text = new_label();
    ((TextControl *)dialog->money_text)->make_text(g_construction_number_text.buffer->text, 0x90000000,
                                                   &place,
        dialog, CONSTRUCTION_MONEY_LABEL, g_looks[TEXT]);
    place.right = place.left;
    place.left -= word.cx;
    new_label()->make_text(g_construction_center_money_text.buffer->text, 0x90000000, &place, dialog,
                           CONSTRUCTION_MONEY,
                           g_looks[TEXT]);
    FORMAT(g_full_dialog_info_game_paused_in_constructioncontrols_1_text, g_make_controls_statics, 0x40,
           destruct_full_dialog_info_game_paused_in_constructioncontrols_1_text,
           "translateFullDialogInfoGamePaused")
    WideText paused;
    paused.init();
    if (is_paused())
        give_text(paused, g_full_dialog_info_game_paused_in_constructioncontrols_1_text);
    size = SIZE_IN(g_full_dialog_info_game_paused_in_constructioncontrols_1_text, TEXT);
    place.right = place.left - scaled(10.0f);
    place.left = place.right - size.cx;
    new_label()->make_text(paused.buffer->text, 0x90000000, &place, dialog, CONSTRUCTION_PAUSED,
                           g_looks[TEXT]);
    drop(paused);
}

// The buttons that add the design to the records and change one, as wide
// as the wider text
static __forceinline void make_design_buttons(ConstructionDialog *dialog, const RECT &made)
{
    START_STATIC(g_measured_button_text, g_make_controls_statics_2, 4, destruct_measured_button_text)
    RECT button = { 0, 0, 0, 0 };
    int widest = 0;
    int high = g_looks[BUTTON]->height;
    FORMAT(g_constructor_add_to_list_in_constructioncontrols_text, g_make_controls_statics_2, 8,
           destruct_constructor_add_to_list_in_constructioncontrols_text, "translateConstructorAddToList")
    g_measured_button_text.ref(&g_constructor_add_to_list_in_constructioncontrols_text);
    int wide = WIDTH_OF(g_measured_button_text, BUTTON);
    if (wide > widest)
        widest = wide;
    FORMAT(g_constructor_update_in_constructioncontrols_text, g_make_controls_statics_2, 0x10,
           destruct_constructor_update_in_constructioncontrols_text, "translateConstructorUpdate")
    g_measured_button_text.ref(&g_constructor_update_in_constructioncontrols_text);
    wide = WIDTH_OF(g_measured_button_text, BUTTON);
    if (wide > widest)
        widest = wide;
    widest += scaled(40.0f);
    button.left = (made.right - made.left) / 2 - widest / 2 + made.left;
    button.right = widest + button.left;
    button.bottom = made.bottom;
    button.top = button.bottom - high;
    dialog->change_button = new_button();
    ((Button *)dialog->change_button)->make_button(g_empty_text, 0x80000000, &button, dialog,
                                                  CONSTRUCTION_CHANGE,
                                       g_looks[BUTTON]);
    button.bottom = button.top - scaled(4.0f);
    button.top = button.bottom - high;
    dialog->add_button = new_button();
    ((Button *)dialog->add_button)->make_button(g_empty_text, 0x80000000, &button, dialog, CONSTRUCTION_ADD,
                                       g_looks[BUTTON]);
}

// The button that stops the production and lets it go on, and how wide it is
static __forceinline void make_pause_button(ConstructionDialog *dialog, RECT &place, int &width)
{
    if (LSDAT_007650ac) {
        if (LSDAT_007a263c) {
            dialog->place_inside_frame(&place);
            width = g_looks[PAUSED]->width;
            place.right -= g_looks[CLOSE]->width;
            place.left = place.right - width;
            place.bottom = g_looks[PAUSED]->height + place.top;
            new_button()->make_button(g_empty_text, 0x90000000, &place, dialog, CONSTRUCTION_PAUSE,
                                      g_looks[dialog->production_waits ? NOT_PAUSED : PAUSED]);
        } else {
            START_STATIC(g_pause_production_in_constructioncontrols_text, g_make_controls_statics, 0x80,
                         destruct_pause_production_in_constructioncontrols_text)
            START_STATIC(g_resume_production_in_constructioncontrols_text, g_make_controls_statics_2, 1,
                         destruct_resume_production_in_constructioncontrols_text)
            if (!g_pause_production_in_constructioncontrols_text.buffer->length) {
                look_up_text(&g_pause_production_in_constructioncontrols_text, "translatePauseProduction");
                look_up_text(&g_resume_production_in_constructioncontrols_text, "translateResumeProduction");
            }
            WideText text;
            text.init();
            if (g_interface->get_part()->player->is_production_paused)
                give_text(text, g_resume_production_in_constructioncontrols_text);
            else
                give_text(text, g_pause_production_in_constructioncontrols_text);
            dialog->place_inside_frame(&place);
            int resume = SIZE_IN(g_resume_production_in_constructioncontrols_text, BUTTON).cx;
            int pause = SIZE_IN(g_pause_production_in_constructioncontrols_text, BUTTON).cx;
            width = (resume > pause ? resume : pause) + magnitude(g_looks[BUTTON]->width);
            place.right += scaled(-2.0f) - g_looks[CLOSE]->width;
            place.left = place.right - width;
            place.bottom = g_looks[BUTTON]->height + place.top;
            new_button()->make_by_text(text.buffer->text, 0x90000000, &place, dialog, CONSTRUCTION_PAUSE,
                                       g_looks[BUTTON]);
            width += scaled(2.0f);
            drop(text);
        }
    }
}

// For units: the button that stops the production or lets it go on, and whether
// the game is paused
static __forceinline void make_units_bar(ConstructionDialog *dialog)
{
    RECT place = { 0, 0, 0, 0 };
    SIZE size;
    int width = 0;
    dialog->production_waits = g_interface->get_part()->player->is_production_paused;
    make_pause_button(dialog, place, width);
    FORMAT(g_full_dialog_info_game_paused_in_constructioncontrols_2_text, g_make_controls_statics_2, 2,
           destruct_full_dialog_info_game_paused_in_constructioncontrols_2_text,
           "translateFullDialogInfoGamePaused")
    dialog->place_inside_frame(&place);
    size = SIZE_IN(g_full_dialog_info_game_paused_in_constructioncontrols_2_text, TEXT);
    place.right += -scaled(10.0f) - g_looks[CLOSE]->width - width;
    place.left = place.right - size.cx;
    int high = g_looks[CLOSE]->height;
    GameFont *font = g_looks[TEXT]->found_font_called(0);
    place.top += (high - font->line_height - font->size(font->shadow_y)) / 2;
    place.bottom = g_looks[TEXT]->found_font_called(0)->line() + place.top;
    WideText paused;
    paused.init();
    if (is_paused())
        give_text(paused, g_full_dialog_info_game_paused_in_constructioncontrols_2_text);
    new_label()->make_text(paused.buffer->text, 0x90000000, &place, dialog, CONSTRUCTION_PAUSED,
                           g_looks[TEXT]);
    drop(paused);
}

// The title, which says whether units or buildings are designed
static __forceinline void make_title(ConstructionDialog *dialog)
{
    START_STATIC(g_construction_title_text, g_make_controls_statics, 1, destruct_construction_title_text)
    RECT place = { 0, 0, 0, 0 };
    int line = title_line();
    if (dialog->is_for_buildings == 0) {
        FORMAT(g_constructor_dialog_title_text, g_make_controls_statics, 2,
               destruct_constructor_dialog_title_text, "translateConstructorDialogTitle")
        g_construction_title_text.ref(&g_constructor_dialog_title_text);
    } else {
        FORMAT(g_constructor_buildings_dialog_title_text, g_make_controls_statics, 4,
               destruct_constructor_buildings_dialog_title_text,
               "translateConstructorBuildingsDialogTitle")
        g_construction_title_text.ref(&g_constructor_buildings_dialog_title_text);
    }
    SIZE size = SIZE_IN(g_construction_title_text, TITLE);
    dialog->place_inside_frame(&place);
    place.left += scaled(10.0f);
    place.right = size.cx + place.left;
    place.top += scaled(4.0f);
    place.bottom = place.top + line;
    new_label()->make_text(g_construction_title_text.buffer->text, 0x90000000, &place, dialog,
                           CONSTRUCTION_LABEL,
                           g_looks[TITLE]);
}

void ConstructionDialog::make_controls()
{
    RECT kinds = { 0, 0, 0, 0 };
    RECT parts = { 0, 0, 0, 0 };
    RECT design = { 0, 0, 0, 0 };
    RECT corner = { 0, 0, 0, 0 };
    RECT models = { 0, 0, 0, 0 };
    RECT made = { 0, 0, 0, 0 };         // what it's made of: its name and script, or its state
    RECT picture = { 0, 0, 0, 0 };
    RECT about = { 0, 0, 0, 0 };        // what it adds up to
    find_places(&kinds, &parts, &design, &corner, &models, &part_height);
    split_picture_room(&design, &made, &picture, &about);
    kinds_place.left = kinds.left - scaled(-8.0f);
    kinds_place.right = kinds.right - scaled(8.0f);
    kinds_place.top = kinds.top - scaled(-8.0f);
    kinds_place.bottom = kinds.bottom - scaled(8.0f);

    make_title(this);
    if (is_for_buildings == 1)
        make_buildings_bar(this);
    else
        make_units_bar(this);

    make_frames(this, kinds, parts, design, models, picture);
    make_sums(this, about);
    make_design_buttons(this, made);
    if (is_for_buildings == 0)
        make_name_and_script(this, made);
    else
        make_state(this, made);

    int parts_left, parts_right, models_left, models_right;
    parts_left = parts.left - scaled(-8.0f);
    models_left = models.left - scaled(-8.0f);
    models_right = models.right - scaled(8.0f);
    int high, wide;
    make_part_arrows(this, parts, high, wide, parts_right);
    make_close_button(this);
    if (is_for_buildings == 1)
        make_model_arrows(this, models, high, wide, models_right);
    if (is_for_buildings == 0)
        make_record_buttons(this, models);
    measure_lists(this, parts, models, parts_left, parts_right, models_left, models_right);
    if (is_for_buildings == 0)
        make_new_button(this, corner);
    chosen_part_kind = -1;
    first_model = 0;
    first_part_column = 0;
    record_page = -1;
    chosen_model = -1;

    if (is_for_buildings == 0)
        make_record_tabs(this, models);
    else
        list_models_again(0);

    MapObject *object = g_designed_object;
    if (is_for_buildings != 0) {
        clear_design_shown();
        if (object)
            show_object(this, object);
        return;
    }
    start_design();
}
