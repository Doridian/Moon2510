// The dialog that builds, changes and makes units (src/dialog.h's
// ConstructionDialog) made and destroyed, laid out, and kept up with the
// buildings, the units and the records
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unit.h"
#include "unitbase.h"
#include "pagetools.h"
#include "port.h"

static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata
extern "C" float g_screen_scale;        // the interface's scale

// What it changes, kept while it's open
extern "C" MapObject *DAT_00780e0c;

// An array of held objects emptied
template <class A>
static __forceinline void empty(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            let_go(*gone);
        list.count = 0;
    }
}

// --- made and destroyed ------------------------------------------------------

ConstructionDialog *ConstructionDialog::construct()
{
    FUN_00626d60();
    field_a4.construct();
    field_114.construct();
    start_array(field_16c);
    start_array(field_19c);
    shown_design.construct();
    start_array(field_220);
    start_array(field_234);
    field_27c.left = 0;
    field_27c.top = 0;
    field_27c.right = 0;
    field_27c.bottom = 0;
    field_28c.left = 0;
    field_28c.top = 0;
    field_28c.right = 0;
    field_28c.bottom = 0;
    field_29c.left = 0;
    field_29c.top = 0;
    field_29c.right = 0;
    field_29c.bottom = 0;
    start_empty(field_2d0, &Class_00733d90::vftable);
    start_empty(field_2e4, &WordArray::vftable);
    start_empty(field_2f8, &WordArray::vftable);
    start_empty(field_30c, &Class_00733d90::vftable);
    start_empty(field_320, &WordArray::vftable);
    start_empty(field_334, &WordArray::vftable);
    start_empty(field_348, &WordArray::vftable);
    start_empty(field_35c, &Class_00733d90::vftable);
    start_empty(field_370, &WordArray::vftable);
    start_empty(field_384, &WordArray::vftable);
    start_empty(field_398, &WordArray::vftable);
    start_empty(field_3ac, &WordArray::vftable);
    start_empty(field_3c0, &WordArray::vftable);
    start_empty(field_3d4, &WordArray::vftable);
    start_empty(field_3e8, &WordArray::vftable);
    start_array(field_40c, &NumberArray::vftable);
    start_array(field_420, &NumberArray::vftable);
    set_vftable(this, &vftable);
    field_98 = 0;
    field_164 = 0;
    field_2ac = 0;
    kind_tabs = 0;
    field_2b4 = 0;
    field_2bc = 0;
    field_2b8 = 0;
    field_2cc = 0;
    field_2c8 = 0;
    field_2c4 = 0;
    field_2c0 = 0;
    field_248 = 0;
    field_24c = 0;
    field_250 = DAT_0078144c;
    field_254 = g_items_have_tips;
    field_3fc = 0;
    field_400 = 0;
    empty(g_models_shown);
    clear(DAT_00780e0c, DAT_00733cb0);
    empty(g_dialog_objects);
    field_258 = DAT_00746588;
    field_25c = DAT_0074658c;
    field_434 = 0;
    return this;
}

ConstructionDialog *ConstructionDialog::FUN_004f7e30(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void ConstructionDialog::destruct()
{
    set_vftable(this, &vftable);
    CLOSE_TIPS_CALLED(field_2d0)
    CLOSE_TIPS_CALLED(field_30c)
    CLOSE_TIPS_CALLED(field_35c)
    field_420.FUN_00438a50();
    field_40c.FUN_00438a50();
    field_3e8.destroy();
    field_3d4.destroy();
    field_3c0.destroy();
    field_3ac.destroy();
    field_398.destroy();
    field_384.FUN_00524c00();
    field_370.FUN_00524c00();
    field_35c.FUN_00524c80();
    field_348.FUN_00524c00();
    field_334.FUN_00524c00();
    field_320.FUN_00524c00();
    field_30c.FUN_00524c80();
    field_2f8.FUN_00524c00();
    field_2e4.FUN_00524c00();
    field_2d0.FUN_00524c80();
    field_234.destruct();
    field_220.destruct();
    shown_design.design_name.release();
    shown_design.design_name.buffer = 0;
    field_19c.destruct();
    field_16c.destruct();
    field_114.FUN_004b9460();
    field_a4.design_name.release();
    field_a4.design_name.buffer = 0;
    Dialog::destruct();
}

// --- laid out ----------------------------------------------------------------

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// What a look says of a kind, or 0 if it has no such state
static __forceinline const int *found_values(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(0, &found.held);
    if (!found.held) {
        found.FUN_006cde90();
        return 0;
    }
    const int *values = found.held->values.FUN_0065bfe0(kind);
    found.FUN_006cde90();
    return values;
}

// Its places, from the top: the picture's and what's beside it, the parts',
// and the models' with a square picture left of them; and how high the kinds
// of parts' row is
void ConstructionDialog::FUN_004ff290(RECT *picture, RECT *beside, RECT *parts, RECT *corner,
                                      RECT *models, int *row)
{
    RECT all = { 0, 0, 0, 0 };
    place_inside_frame(&all);
    GameFont *font = g_looks[61]->called_font_first(0);
    all.top += font->size(font->field_52065) + (font->line_height - scaled(-4.0f));
    int margin = scaled(-8.0f);
    all.top -= margin;
    all.left -= margin;
    margin = scaled(8.0f);
    all.right -= margin;
    all.bottom -= margin;
    int frame = g_looks[7]->height;
    font = g_looks[*found_values(g_looks[5], 2)]->called_font_first(0);
    int shadow = font->size(font->field_52065);
    frame = magnitude(frame);
    margin = scaled(-8.0f);
    int height = ((font->line_height - scaled(-3.0f) + shadow) * 5 - margin) * 2 - scaled(3.0f)
        + frame;
    int fits = (margin * 3 - magnitude(g_looks[7]->height) + height) / 2;
    *row = fits;
    int least = scaled(80.0f);
    if (fits < least) {
        *row = least;
        frame = magnitude(g_looks[7]->height);
        height = least * 2 - scaled(-8.0f) * 3 + frame;
    }
    picture->left = all.left;
    int width = (all.right - all.left) * 2 / 7;
    picture->right = width - -(scaled(-8.0f) / 2) + all.left;
    picture->top = all.top;
    picture->bottom = height + all.top;
    beside->left = picture->right - scaled(-8.0f);
    beside->right = all.right;
    beside->top = picture->top;
    beside->bottom = picture->bottom;
    if (field_90 == 0) {
        Look *tabs = g_looks[8];
        Look *tab = g_looks[*found_values(tabs, 2)];
        models->left = all.left;
        models->right = all.right;
        models->bottom = all.bottom;
        int around = g_looks[7]->height;
        int border = tabs->height;
        int edge = tab->height;
        const RECT &piece = tab->held_piece(0, 2);
        int high = piece.bottom - piece.top;
        int other = g_looks[21]->height;
        models->top = models->bottom - magnitude(other) - magnitude(edge) - magnitude(border)
            - magnitude(around) - *row + magnitude(high);
        models->left += models->bottom - models->top;
        corner->left = all.left;
        corner->right = models->left;
        corner->top = models->top;
        corner->bottom = models->bottom;
    } else {
        models->left = all.left;
        models->right = all.right;
        models->bottom = all.bottom;
        frame = magnitude(g_looks[7]->height);
        models->top = all.bottom - -scaled(-8.0f) * 2 - frame - *row;
    }
    parts->left = all.left;
    parts->right = all.right;
    parts->top = picture->bottom - scaled(-8.0f);
    parts->bottom = models->top - scaled(8.0f);
}

// --- kept up -----------------------------------------------------------------

// A page scrolled so that an item shows, the arrows on from it by a call or not
static __forceinline void show_item(ProductionItemPage *page, int item, int called)
{
    if (!(item >= page->first_item && item < page->items_shown + page->first_item)) {
        if (item >= page->first_item) {
            page->start_from(item - page->items_shown + 1);
            if (called)
                page->FUN_004e6720();
            else
                page->arrows();
        } else {
            page->start_from(item);
            page->arrows();
        }
    }
}

void ConstructionDialog::FUN_004fdf80()
{
    if (field_248) {
        FUN_00504010();
        return;
    }
    if (field_24c) {
        if (field_90)
            FUN_005047f0();
        else
            FUN_00504590();
        return;
    }
    if (field_90 == 1) {
        if (chosen_model != -1)
            FUN_004fe970(chosen_model);
        return;
    }
    if (field_94 != 3 || chosen_model == -1)
        return;
    if (kind_tabs->page_index != field_194)
        show_chosen_page();
    ProductionItemPage *page = (ProductionItemPage *)kind_tabs->page(field_194);
    show_item(page, chosen_model, 1);
    if (page->item_count <= page->items_shown) {
        page->enable_back(0);
        page->FUN_004e66e0(0);
        return;
    }
    if (page->first_item > 0)
        page->FUN_004e66a0(1);
    else
        page->FUN_004e66a0(0);
    page->arrow_forward();
}

// A record changed: the pages filled again, and the one chosen, whose line
// may be another
void ConstructionDialog::FUN_004f9da0(int id, int other, BYTE)
{
    if (field_90)
        return;
    int visible = 0;
    if (field_94 == 3 && chosen_model != -1) {
        ProductionItemPage *page = (ProductionItemPage *)kind_tabs->page(field_194);
        visible = chosen_model >= page->first_item && chosen_model < page->items_shown + page->first_item;
        if (id == field_168 || other == field_168)
            visible = 1;
    }
    ProductionItemPage *page;
    int i;
    for (i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++)
        page->FUN_0050aed0();
    if (field_9c) {
        int record = field_a0;
        if (record == -1) {
            ProductionRecord *made = g_interface->get_part()->player->research->FUN_0052d3a0(id);
            if (!made || !made->FUN_004b9700(&field_a4))
                return;
            record = id;
        } else if (id != record)
            return;
        field_9c = 0;
        if (record != -1)
            FUN_00503ba0(record);
        return;
    }
    if (field_94 != 3 || chosen_model == -1)
        return;
    int current = kind_tabs->page_index == field_194;
    for (i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++) {
        int line = page->field_260.index_of(field_168);
        if (line == -1)
            continue;
        chosen_model = line;
        field_194 = i;
        ((ProductionItemPage *)kind_tabs->page(i))->press_item(line, 1);
        if (current)
            show_chosen_page();
        if (visible) {
            show_item(page, chosen_model, 0);
            page->arrows();
        }
        return;
    }
    chosen_model = -1;
    field_194 = -1;
    FUN_005066c0();
}

// The design there is, before it's made again
static __forceinline void keep_design(VehicleDesign &old, const VehicleDesign &design)
{
    old.field_0 = design.field_0;
    old.shield = design.shield;
    old.field_8 = design.field_8;
    memcpy(old.places, design.places, sizeof old.places);
    old.design_name.buffer = design.design_name.buffer;
    old.design_name.buffer->references++;
    old.field_6c = design.field_6c;
}

// It made again by way of a record: what fits in its places set right
static __forceinline void remake_design(ConstructionDialog *dialog)
{
    ProductionRecord record;
    VehicleDesign design;
    dialog->shown_design = *design.FUN_004b97c0(record.FUN_004b9210(&dialog->shown_design));
    design.design_name.release();
    record.FUN_004b9460();
}

// The kind of parts there was shown again, and its part chosen: 0 if it's gone
static __forceinline int choose_again(ConstructionDialog *dialog, int chosen, int kind, int part)
{
    int found = -1;
    if (chosen != -1) {
        int place = place_of(dialog->field_19c, kind);
        if (place != -1) {
            if (dialog->chosen_part_kind >= 0 && dialog->chosen_part_kind < dialog->field_2e4.count)
                dialog->field_2e4.elements[dialog->chosen_part_kind]->set_checked(0);
            if (place >= 0 && place < dialog->field_2e4.count)
                dialog->field_2e4.elements[place]->set_checked(1);
            dialog->chosen_part_kind = place;
            dialog->FUN_00505cd0();
            if (part != -1) {
                if (kind == -1)
                    found = place_of(dialog->field_220, part);
                else {
                    for (int j = 0; j < dialog->field_220.count; j++) {
                        if ((dialog->field_220.elements[j] & 0xffff0000) == (part & 0xffff0000)) {
                            found = j;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (found == -1)
        return 0;
    int button = dialog->FUN_00506630(dialog->field_198);
    if (button >= 0 && button < dialog->field_2f8.count)
        dialog->field_2f8.elements[button]->set_checked(0);
    button = dialog->FUN_00506630(found);
    if (button >= 0 && button < dialog->field_2f8.count)
        dialog->field_2f8.elements[button]->set_checked(1);
    dialog->FUN_00501800(found);
    return 1;
}

// A building changed, or added: the models listed again. If the one it
// changes is gone, the next of the same make takes its place, and the design
// with what was changed in it
void ConstructionDialog::FUN_004f95f0(Building *building, int added)
{
    if (field_90 != 1)
        return;
    int visible = chosen_model != -1 && model_shown(chosen_model);
    FUN_00505000(1);
    if (field_94 != 1 || !DAT_00780e0c)
        return;
    chosen_model = place_of(g_models_shown, (CountedObject *)DAT_00780e0c);
    if (chosen_model != -1) {
        if (visible)
            FUN_004fe970(chosen_model);
        if (model_shown(chosen_model)) {
            if (chosen_model - first_model >= field_348.count)
                return;
            field_348.elements[chosen_model - first_model]->set_checked(1);
        }
        if (!added && FUN_00503530(DAT_00780e0c, (MapObject *)building))
            FUN_00502d30(0);
        return;
    }
    if (DAT_00780e0c && (DAT_00780e0c->flags & 2))
        return;
    if (g_dialog_objects.count <= 0) {
        field_194 = -1;
        FUN_005066c0();
        return;
    }
    hold(DAT_00780e0c, (MapObject *)g_dialog_objects.elements[0]);
    int move = g_dialog_objects.count - 1;
    if (g_dialog_objects.elements[0])
        g_dialog_objects.elements[0]->give_up();
    if (move)
        memcpy(g_dialog_objects.elements, g_dialog_objects.elements + 1, move * sizeof *g_dialog_objects.elements);
    g_dialog_objects.count--;
    chosen_model = place_of(g_models_shown, (CountedObject *)DAT_00780e0c);
    int chosen = chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = field_19c.elements[chosen];
    int part = -1;
    if (field_198 != -1)
        part = field_220.elements[field_198];
    VehicleDesign old;
    keep_design(old, shown_design);
    FUN_00502ef0(DAT_00780e0c);
    int changed = 0;
    if (old.shield != field_114.shield) {
        changed = 1;
        shown_design.shield = old.shield;
    }
    for (int i = 0; i < 4; i++) {
        int item = old.places[i].field_8;
        if (item != -1 && item != field_114.places[i].equipment) {
            item = g_interface->get_part()->player->research->FUN_0052c0d0(item);
            if (item != -1) {
                changed = 1;
                shown_design.places[i].field_8 = item;
            }
        }
        item = old.places[i].field_10;
        if (item != -1 && item != field_114.places[i].entry_in_equipment) {
            item = g_interface->get_part()->player->research->FUN_0052c0d0(item);
            if (item != -1) {
                changed = 1;
                shown_design.places[i].field_10 = item;
            }
        }
    }
    remake_design(this);
    if (changed)
        FUN_00506b10(&shown_design);
    if (!choose_again(this, chosen, kind, part) && changed)
        FUN_00502d30(0);
    old.design_name.release();
}

// A record's design made again, with what was chosen, typed and picked before
static __forceinline void remake_record(ConstructionDialog *dialog)
{
    int i;
    int item;
    if (dialog->chosen_model != -1)
        ((ProductionItemPage *)dialog->kind_tabs->page(dialog->field_194))->press_item(dialog->chosen_model, 1);
    int chosen = dialog->chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = dialog->field_19c.elements[chosen];
    int part = -1;
    if (dialog->field_198 != -1)
        part = dialog->field_220.elements[dialog->field_198];
    VehicleDesign old;
    keep_design(old, dialog->shown_design);
    Control *name = (Control *)dialog->control(0x6029);
    if (name)
        name->get_text(&old.design_name);
    int script = -1;
    ComboBox *scripts = (ComboBox *)dialog->control(0x602a);
    if (scripts)
        script = scripts->list->selection();
    dialog->FUN_00503800(dialog->field_168);
    Player *player = g_interface->get_part()->player;
    ProductionRecord *record = player->research->FUN_0052d3a0(dialog->field_168);
    int changed = 0;
    if (record) {
        if (old.shield != record->shield) {
            changed = 1;
            dialog->shown_design.shield = old.shield;
        }
        for (i = 0; i < 4; i++) {
            if (old.places[i].field_8 != -1
                && (record->places[i].equipment ^ old.places[i].field_8) & 0xffff0000) {
                item = g_interface->get_part()->player->research->FUN_0052c0d0(
                    old.places[i].field_8);
                if (item != -1) {
                    changed = 1;
                    dialog->shown_design.places[i].field_8 = item;
                }
            }
            if (old.places[i].field_10 != -1
                && (record->places[i].entry_in_equipment ^ old.places[i].field_10) & 0xffff0000) {
                item = g_interface->get_part()->player->research->FUN_0052c0d0(
                    old.places[i].field_10);
                if (item != -1) {
                    changed = 1;
                    dialog->shown_design.places[i].field_10 = item;
                }
            }
        }
        remake_design(dialog);
        if (changed)
            dialog->FUN_00506b10(&dialog->shown_design);
    }
    if (scripts && script != -1 && script < scripts->list->texts.count)
        scripts->select_line(script);
    if (choose_again(dialog, chosen, kind, part))
        changed = 0;
    name = (Control *)dialog->control(0x6029);
    if (name)
        name->set_text(&old.design_name);
    if (changed)
        dialog->FUN_00502d30(0);
    old.design_name.release();
}

// The same of a new one, that is in no record yet
static __forceinline void remake_new_design(ConstructionDialog *dialog)
{
    int i;
    int item;
    int chosen = dialog->chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = dialog->field_19c.elements[chosen];
    int part = -1;
    if (dialog->field_198 != -1)
        part = dialog->field_220.elements[dialog->field_198];
    VehicleDesign old;
    keep_design(old, dialog->shown_design);
    Control *name = (Control *)dialog->control(0x6029);
    if (name)
        name->get_text(&old.design_name);
    int script = -1;
    ComboBox *scripts = (ComboBox *)dialog->control(0x602a);
    if (scripts)
        script = scripts->list->selection();
    dialog->FUN_00503e30();
    int changed = 0;
    if (old.field_0 != -1)
        dialog->shown_design.field_0 =
            g_interface->get_part()->player->research->FUN_0052c1a0(old.field_0);
    if (old.shield != -1) {
        changed = 1;
        dialog->shown_design.shield = old.shield;
    }
    for (i = 0; i < 4; i++) {
        if (old.places[i].field_8 != -1) {
            item = g_interface->get_part()->player->research->FUN_0052c0d0(
                old.places[i].field_8);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].field_8 = item;
            }
        }
        if (old.places[i].field_10 != -1) {
            item = g_interface->get_part()->player->research->FUN_0052c0d0(
                old.places[i].field_10);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].field_10 = item;
            }
        }
    }
    remake_design(dialog);
    if (changed)
        dialog->FUN_00506b10(&dialog->shown_design);
    if (chosen != -1) {
        if (choose_again(dialog, chosen, kind, part))
            changed = 0;
        name = (Control *)dialog->control(0x6029);
        if (name)
            name->set_text(&old.design_name);
        if (scripts && script != -1 && script < scripts->list->texts.count)
            scripts->select_line(script);
    }
    if (changed)
        dialog->FUN_00502d30(0);
    old.design_name.release();
}

// The same of a building's, or of the model chosen
static __forceinline void remake_model(ConstructionDialog *dialog)
{
    int i;
    int item;
    int chosen = dialog->chosen_part_kind;
    int kind = 0;
    if (chosen != -1)
        kind = dialog->field_19c.elements[chosen];
    int part = -1;
    if (dialog->field_198 != -1)
        part = dialog->field_220.elements[dialog->field_198];
    VehicleDesign old;
    keep_design(old, dialog->shown_design);
    if (dialog->chosen_model == -1)
        dialog->FUN_00502ef0(DAT_00780e0c);
    else
        dialog->FUN_004ff070(dialog->chosen_model - dialog->first_model, 0, 1);
    int changed = 0;
    if (old.shield != dialog->field_114.shield) {
        changed = 1;
        dialog->shown_design.shield = old.shield;
    }
    for (i = 0; i < 4; i++) {
        item = old.places[i].field_8;
        if (item != -1 && item != dialog->field_114.places[i].equipment) {
            item = g_interface->get_part()->player->research->FUN_0052c0d0(item);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].field_8 = item;
            }
        }
        item = old.places[i].field_10;
        if (item != -1 && item != dialog->field_114.places[i].entry_in_equipment) {
            item = g_interface->get_part()->player->research->FUN_0052c0d0(item);
            if (item != -1) {
                changed = 1;
                dialog->shown_design.places[i].field_10 = item;
            }
        }
    }
    remake_design(dialog);
    if (changed)
        dialog->FUN_00506b10(&dialog->shown_design);
    if (!choose_again(dialog, chosen, kind, part) && changed)
        dialog->FUN_00502d30(0);
    old.design_name.release();
}

// An item researched: the design with the best there is now of what it had,
// as the pages, the models and what was chosen are shown again
void ConstructionDialog::FUN_004fa240(int)
{
    int i;
    if (field_90 == 1) {
        if (chosen_model == -1 && !DAT_00780e0c)
            return;
        remake_model(this);
        return;
    }
    ProductionItemPage *page;
    for (i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++)
        page->FUN_0050aed0();
    if (field_94 == 2) {
        remake_new_design(this);
    } else if (field_94 == 3) {
        remake_record(this);
    }
}

// --- every frame -------------------------------------------------------------

extern "C" int LSDAT_007a263c;          // the button that stops the production has a look
                                        // for each state, not two texts
extern "C" int LSDAT_007650b0;          // there's a button for all the buildings' shields
extern "C" int LSDAT_007a2640;          // with a look, not a text
extern "C" BYTE LSDAT_007a1fa0;
extern "C" const char g_empty_text[];   // an empty text

STATIC_TEXT(DAT_00780de4, FUN_004f9390)
STATIC_TEXT(LSDAT_007a1f98, LS_004f9780)
STATIC_TEXT(LSDAT_007a1f94, LS_004f9750)
STATIC_TEXT(LSDAT_007a1f90, LS_004f9720)

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// A model's control in an array of theirs, if it's shown and has one
#define MODEL_CONTROL(array, model)                                            \
    if (model_shown(model) && model - first_model < array.count)               \
        array.elements[model - first_model]

// The money, the buildings' hit points and shields and the two buttons
// brought up to date
void ConstructionDialog::FUN_004f9040()
{
    if (field_90 == 1) {
        PlayerPart *part = g_interface->get_part();
        if (part->money != field_164) {
            field_164 = part->money;
            START_STATIC(DAT_00780de4, LSDAT_007a1fa0, 1, FUN_004f9390)
            format_wide(&DAT_00780de4, L"%d", field_164);
            if (field_2ac)
                field_2ac->set_text(&DAT_00780de4);
        }
        if (field_258 || field_25c) {
            int count = g_models_shown.count;
            for (int i = 0; i < count; i++) {
                if (field_258) {
                    int hp = ((MapObject *)g_models_shown.elements[i])->GetHP();
                    if (hp != field_40c.elements[i]) {
                        field_40c.elements[i] = hp;
                        if (model_shown(i) && i - first_model < field_3c0.count) {
                            // (Its place first: the building's method comes after)
                            ProgressBar **bar = &field_3c0.elements[i - first_model];
                            (*bar)->set_value(
                                hp * 100
                                / ((MapObject *)g_models_shown.elements[i])->max_hp());
                        }
                        if (model_shown(i) && i - first_model < field_3d4.count) {
                            // (Its place first: the building's method comes after)
                            ProgressBar **bar = &field_3d4.elements[i - first_model];
                            (*bar)->set_value(
                                hp * 100
                                / ((MapObject *)g_models_shown.elements[i])->max_hp());
                        }
                    }
                }
                if (field_25c) {
                    int shield = ((MapObject *)g_models_shown.elements[i])->GetShield();
                    if (shield != field_420.elements[i]) {
                        field_420.elements[i] = shield;
                        if (model_shown(i) && i - first_model < field_3e8.count) {
                            if (((MapObject *)g_models_shown.elements[i])->FUN_005463b0_s51()) {
                                ProgressBar *bar = field_3e8.elements[i - first_model];
                                if (bar->control_flags & 0x4000) {
                                    bar->set_shown(5);
                                    MODEL_CONTROL(field_3c0, i)->set_shown(0);
                                    MODEL_CONTROL(field_3d4, i)->set_shown(5);
                                    if (!field_254 && i - first_model < field_3ac.count)
                                        field_3ac.elements[i - first_model]->move_by(
                                            0, -(g_looks[68]->height + scaled(2.0f)));
                                }
                                ProgressBar **shown_bar = &field_3e8.elements[i - first_model];
                                (*shown_bar)->set_value(
                                    shield * 100
                                    / ((MapObject *)g_models_shown.elements[i])->FUN_005463b0_s51());
                            } else {
                                ProgressBar *bar = field_3e8.elements[i - first_model];
                                if (!(bar->control_flags & 0x4000)) {
                                    bar->set_shown(0);
                                    MODEL_CONTROL(field_3c0, i)->set_shown(5);
                                    MODEL_CONTROL(field_3d4, i)->set_shown(0);
                                    if (!field_254 && i - first_model < field_3ac.count)
                                        field_3ac.elements[i - first_model]->move_by(
                                            0, g_looks[68]->height + scaled(2.0f));
                                }
                            }
                        }
                    }
                }
            }
        }
        if (LSDAT_007650b0 && !control(0x603f)
            && g_interface->get_part()->player->research->best_entries[6].count > 0) {
            if (field_90 == 1)
                FUN_004f95f0(0, 1);
            RECT place = { 0, 0, 0, 0 };
            int width;
            if (LSDAT_007a2640) {
                place_inside_frame(&place);
                width = g_looks[37]->width;
                place.right -= g_looks[45]->width;
                place.left = place.right - width;
                place.bottom = g_looks[37]->height + place.top;
                new_button()->make_button(g_empty_text, 0x90000000, &place, this, 0x603f,
                                          g_looks[field_434 ? 39 : 37]);
            } else {
                FORMAT(LSDAT_007a1f98, LSDAT_007a1fa0, 2, LS_004f9780,
                       "translateUpgradeAllShieldsInBuildings")
                place_inside_frame(&place);
                SIZE size = measure_text(LSDAT_007a1f98.buffer->text, 0,
                                         g_looks[3]->found_font(0), -1, 0);
                width = magnitude(g_looks[3]->width) + size.cx;
                place.right += scaled(-2.0f) - g_looks[45]->width;
                place.left = place.right - width;
                place.bottom = g_looks[3]->height + place.top;
                new_button()->LS_00639810(LSDAT_007a1f98.buffer->text, 0x90000000, &place, this,
                                          0x603f, g_looks[3]);
                width += scaled(2.0f);
            }
            // The texts beside it make room
            Window *control = this->control(0x603b);
            if (control)
                control->move_by(-width, 0);
            control = this->control(0x603c);
            if (control)
                control->move_by(-width, 0);
            control = this->control(0x603d);
            if (control)
                control->move_by(-width, 0);
        }
        return;
    }
    if (field_434 == g_interface->get_part()->player->field_298)
        return;
    field_434 = g_interface->get_part()->player->field_298;
    Control *button = (Control *)control(0x603e);
    if (!button)
        return;
    if (LSDAT_007a263c) {
        RECT place = button->screen_place;
        button->close();
        new_button()->make_button(g_empty_text, 0x90000000, &place, this, 0x603e,
                                  g_looks[field_434 ? 39 : 37]);
        return;
    }
    START_STATIC(LSDAT_007a1f94, LSDAT_007a1fa0, 4, LS_004f9750)
    START_STATIC(LSDAT_007a1f90, LSDAT_007a1fa0, 8, LS_004f9720)
    if (!LSDAT_007a1f94.buffer->length) {
        look_up_text(&LSDAT_007a1f94, "translatePauseProduction");
        look_up_text(&LSDAT_007a1f90, "translateResumeProduction");
    }
    WideText text;
    text.init();
    if (g_interface->get_part()->player->field_298)
        share_text(text, LSDAT_007a1f90);
    else
        share_text(text, LSDAT_007a1f94);
    button->set_text(&text);
    drop_text(text);
}

// --- its procedure -----------------------------------------------------------

extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one
extern "C" BYTE DAT_00a3d43d;           // control,
extern "C" BYTE DAT_00a3d4bd;           // the right one
extern "C" BYTE DAT_00a3d2a5;           // the key pressed or released, by its place
extern "C" int DAT_0075e718;            // the keys that scroll it back
extern "C" int DAT_0075e71c;            // and on
extern "C" int DAT_00781454;            // 1 while it's open
extern "C" int __stdcall FUN_00483c00(int place, int key);
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int is_paused();             // whether the game is paused

extern "C" WideText DAT_00780dec;           // src/gamedialogs.cpp
extern "C" void FUN_004f9010();
extern "C" BYTE DAT_00780df0;

static __forceinline int shift() { return (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80); }

static __forceinline int is_at(const RECT *rect, DWORD position)
{
    POINT at;
    at.x = LOWORD(position);
    at.y = HIWORD(position);
    return PtInRect(rect, at);
}

template <class A>
static __forceinline void empty_calling(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            FUN_00497010(gone);
        list.count = 0;
    }
}

static __forceinline void change_model(ConstructionDialog *dialog)
{
    if (dialog->field_248 && dialog->field_24c)
        dialog->FUN_00504590();
    else if (dialog->field_248)
        dialog->FUN_00504010();
    else if (dialog->field_24c) {
        if (dialog->field_90 == 0)
            dialog->FUN_00504590();
        else
            dialog->FUN_005047f0();
    }
}

static __forceinline void show_whether_paused(Control *control)
{
    FORMAT(DAT_00780dec, DAT_00780df0, 1, FUN_004f9010,
           "translateFullDialogInfoGamePaused")
    WideText text;
    text.init();
    if (is_paused())
        share_text(text, DAT_00780dec);
    control->set_text(&text);
    drop_text(text);
}

// A line up
static __forceinline void scroll_up(ConstructionDialog *dialog)
{
    if (dialog->field_90)
        dialog->FUN_004fe4f0(0);
    else if (dialog->kind_tabs && dialog->kind_tabs->current()) {
        ItemPage *page = (ItemPage *)dialog->kind_tabs->current();
        if (page->first_item) {
            page->first_item--;
            page->FUN_004e6bb0();
        }
        page->FUN_004e6720();
    }
}

static __forceinline void take_last_part_out(ConstructionDialog *dialog)
{
    dialog->FUN_00501a60();
    if (dialog->chosen_part_kind > 0) {
        dialog->field_2e4.elements[dialog->chosen_part_kind]->set_checked(0);
        dialog->field_2e4.elements[dialog->chosen_part_kind - 1]->set_checked(1);
        dialog->chosen_part_kind--;
        dialog->FUN_00505cd0();
    }
}

// The record changes places with the next
static __forceinline void change_with_next(ConstructionDialog *dialog)
{
    int line = dialog->chosen_model;
    if (line == -1)
        return;
    int page = dialog->field_194;
    if (line >= ((ProductionItemPage *)dialog->kind_tabs->page(page))->field_260.count - 1)
        return;
    GameInterface *game = g_interface;
    game->FUN_0048e240(
        dialog->field_168,
        ((ProductionItemPage *)dialog->kind_tabs->FUN_004f8f20(page))->FUN_0050b4f0(line + 1));
}

// And with the one before
static __forceinline void change_with_one_before(ConstructionDialog *dialog)
{
    int line = dialog->chosen_model;
    if (line == -1 || line <= 0)
        return;
    ProductionItemPage *page = (ProductionItemPage *)dialog->kind_tabs->page(dialog->field_194);
    int id = dialog->field_168;
    GameInterface *game = g_interface;
    game->FUN_0048e240(page->FUN_0050b4f0(line - 1), id);
}

static __forceinline void closed(ConstructionDialog *dialog, int a, int b)
{
    int i;
    if (dialog->kind_tabs) {
        ItemPage *page;
        for (i = 0; (page = (ItemPage *)dialog->kind_tabs->page(i)) != 0; i++)
            page->FUN_004e5c90(2, a, b);
    }
    empty_calling(g_models_shown);
    dialog->field_40c.clear();
    dialog->field_420.clear();
    clear(DAT_00780e0c, DAT_00733cb0);
    empty_calling(g_dialog_objects);
    if (dialog->field_98)
        pause_game(0);
    DAT_00781454 = 0;
    FUN_0050a480(1);
}

// A double click: a part, and the next kind
static __forceinline void choose_part_at(ConstructionDialog *dialog, int b)
{
    int i;
    if (commands_are_blocked())
        return;
    int count = dialog->field_2f8.count;
    for (i = 0; i < count; i++) {
        Window *control = dialog->control(i + 0x6980);
        if (control && is_at(&control->screen_place, b)) {
            dialog->FUN_004fed70(i, 1);
            return;
        }
    }
}

// The right button released, not after a drag
static __forceinline void release_right(ConstructionDialog *dialog, int a, int b)
{
    if (commands_are_blocked())
        return;
    if (dialog->field_400) {
        dialog->field_3fc = 0;
        dialog->field_400 = 0;
        return;
    }
    if (is_at(&dialog->field_28c, b)) {     // the last part taken out
        if (!dialog->field_94)
            return;
        take_last_part_out(dialog);
        return;
    }
    if (dialog->kind_tabs && dialog->kind_tabs->current()
        && is_at(TEMPORARY(dialog->kind_tabs->inner_place()), b))
        ((ItemPage *)dialog->kind_tabs->current())->FUN_004e5c90(0x205, a, b);
}

// A key pressed
static __forceinline void press_key(ConstructionDialog *dialog, int a, int b)
{
    if ((BYTE)b == 0x1b) {
        dialog->close(-1);
        return;
    }
    if (commands_are_blocked())
        return;
    int paused = 0;
    if (g_interface->FUN_00483a40(DAT_00a3d2a5, &paused)) {
        if (!paused)
            return;
        Control *control = (Control *)dialog->control(0x603d);
        if (control) {
            show_whether_paused(control);
        }
        return;
    }
    if (DAT_0075e718 != -1 && FUN_00483c00(DAT_0075e718, DAT_00a3d2a5)) {
        scroll_up(dialog);
        return;
    }
    if (DAT_0075e71c != -1 && FUN_00483c00(DAT_0075e71c, DAT_00a3d2a5)) {
        if (dialog->field_90)
            dialog->FUN_004fe720(0);
        else if (dialog->kind_tabs && dialog->kind_tabs->current())
            ((ItemPage *)dialog->kind_tabs->current())->FUN_004e6a60(0);
        return;
    }
    default_dialog_procedure(dialog, 0x101, a, b);
}

extern "C" int __stdcall FUN_004f83d0(Dialog *window, unsigned message, int a, int b)
{
    ConstructionDialog *dialog = (ConstructionDialog *)window;
    int i;
    switch (message) {
    case 0:                             // a control
        if (commands_are_blocked() && a != 0x602d)
            return 1;
        switch (a) {
        case 0x602e:
            dialog->FUN_004fdf80();
            return 1;
        case 0x602b:
            if (dialog->field_248 && dialog->field_24c)
                dialog->FUN_00504010();
            return 1;
        case 0x602c:
            change_model(dialog);
            return 1;
        case 0x6033:
            dialog->FUN_00503e30();
            return 1;
        case 0x6035:
            change_with_next(dialog);
            return 1;
        case 0x6036:
            change_with_one_before(dialog);
            return 1;
        case 0x6037:
            if (dialog->chosen_model == -1)
                return 1;
            g_interface->FUN_0048e2c0(dialog->field_168);
            dialog->FUN_005066c0();
            return 1;
        case 0x6038:
            dialog->FUN_004fe260();
            return 1;
        case 0x6025:
            dialog->FUN_004feb90(shift());
            return 1;
        case 0x6026:
            dialog->FUN_004fec10(shift());
            return 1;
        case 0x6039:
            dialog->FUN_004fe4f0(shift());
            return 1;
        case 0x603a:
            dialog->FUN_004fe720(shift());
            return 1;
        case 0x603e:
            g_interface->LS_004901b0(!g_interface->get_part()->player->field_298);
            return 1;
        case 0x603f:
            g_interface->LS_00490220();
            return 1;
        case 0x602d:
            dialog->close(-1);
            return 1;
        default: {
            unsigned id = a;
            if (dialog->kind_tabs && (id == 0x6010 || id == 0x6011 || (id >= 0x6200 && id < 0x6280)))
                ((ItemPage *)dialog->kind_tabs->current())->FUN_004e5c90(0, id, b);
            else if (id >= 0x6900 && a < dialog->field_2e4.count + 0x6900) {
                dialog->chosen_part_kind = a - 0x6900;
                dialog->FUN_00505cd0();
            } else if (id >= 0x6980 && a < dialog->field_2f8.count + 0x6980)
                dialog->FUN_004fed70(a - 0x6980, 0);
            else if (id >= 0x6b00 && a < dialog->field_348.count + 0x6b00)
                dialog->FUN_004ff070(a - 0x6b00, (DAT_00a3d43d & 0x80) || (DAT_00a3d4bd & 0x80), 0);
            return 1;
        }
        }
    case 2:
        closed(dialog, a, b);
        return 1;
    case 0x101:
        press_key(dialog, a, b);
        return 1;
    case 0x203:
        choose_part_at(dialog, b);
        return 1;
    case 5:
    case 0x300:                         // the name edited
        if (!commands_are_blocked())
            dialog->FUN_004fee80();
        return 1;
    case 0x205:
        release_right(dialog, a, b);
        return 1;
    case (unsigned)-0x228: {            // another tab
        if (dialog->kind_tabs) {
            ItemPage *page;
            for (i = 0; (page = (ItemPage *)dialog->kind_tabs->page(i)) != 0; i++)
                page->FUN_004e6260(dialog->kind_tabs->current() == page, i == b);
        }
        return 1;
    }
    }
    return 1;
}
