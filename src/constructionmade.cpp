// The dialog that builds, changes and makes units (src/dialog.h's
// Class_00734658) made and destroyed, laid out, and kept up with the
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

static Class_0073d150 *const DAT_00733cb0 = 0;  // 0, in .rdata
extern "C" float DAT_00a3d2e0;          // the interface's scale

// What it changes, kept while it's open
extern "C" Class_00730aec *DAT_00780e0c;

// An array of held objects emptied
template <class A>
static __forceinline void empty(A &list)
{
    if (list.field_8 > 0) {
        Class_0073d150 **gone = list.field_4;
        for (int count = list.field_8; count; count--, gone++)
            let_go(*gone);
        list.field_8 = 0;
    }
}

// --- made and destroyed ------------------------------------------------------

Class_00734658 *Class_00734658::FUN_004f79b0()
{
    FUN_00626d60();
    field_a4.FUN_004b9770();
    field_114.FUN_004b9140();
    start_array(field_16c);
    start_array(field_19c);
    field_1b0.FUN_004b9770();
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
    start_empty(field_2e4, &Class_00731084::vftable);
    start_empty(field_2f8, &Class_00731084::vftable);
    start_empty(field_30c, &Class_00733d90::vftable);
    start_empty(field_320, &Class_00731084::vftable);
    start_empty(field_334, &Class_00731084::vftable);
    start_empty(field_348, &Class_00731084::vftable);
    start_empty(field_35c, &Class_00733d90::vftable);
    start_empty(field_370, &Class_00731084::vftable);
    start_empty(field_384, &Class_00731084::vftable);
    start_empty(field_398, &Class_00731084::vftable);
    start_empty(field_3ac, &Class_00731084::vftable);
    start_empty(field_3c0, &Class_00731084::vftable);
    start_empty(field_3d4, &Class_00731084::vftable);
    start_empty(field_3e8, &Class_00731084::vftable);
    start_array(field_40c, &Class_0072b6a0::vftable);
    start_array(field_420, &Class_0072b6a0::vftable);
    set_vftable(this, &vftable);
    field_98 = 0;
    field_164 = 0;
    field_2ac = 0;
    field_2b0 = 0;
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
    field_254 = DAT_00781450;
    field_3fc = 0;
    field_400 = 0;
    empty(DAT_00780e18);
    clear(DAT_00780e0c, DAT_00733cb0);
    empty(DAT_00780df8);
    field_258 = DAT_00746588;
    field_25c = DAT_0074658c;
    field_434 = 0;
    return this;
}

Class_00734658 *Class_00734658::FUN_004f7e30(unsigned flags)
{
    FUN_004f7e60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00734658::FUN_004f7e60()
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
    field_234.FUN_00438a50();
    field_220.FUN_00438a50();
    field_1b0.field_68.release();
    field_1b0.field_68.field_0 = 0;
    field_19c.FUN_00438a50();
    field_16c.FUN_00496260();
    field_114.FUN_004b9460();
    field_a4.field_68.release();
    field_a4.field_68.field_0 = 0;
    FUN_00626e70();
}

// --- laid out ----------------------------------------------------------------

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// What a look says of a kind, or 0 if it has no such state
static __forceinline const int *found_values(Class_0073c898 *look, int kind)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    if (!found.field_0) {
        found.FUN_006cde90();
        return 0;
    }
    const int *values = found.field_0->field_8.FUN_0065bfe0(kind);
    found.FUN_006cde90();
    return values;
}

// Its places, from the top: the picture's and what's beside it, the parts',
// and the models' with a square picture left of them; and how high the kinds
// of parts' row is
void Class_00734658::FUN_004ff290(RECT *picture, RECT *beside, RECT *parts, RECT *corner,
                                  RECT *models, int *row)
{
    RECT all = { 0, 0, 0, 0 };
    FUN_00667850(&all);
    Type_0065de70 *font = DAT_00a3d2ec[61]->called_font_first(0);
    all.top += font->size(font->field_52065) + (font->field_52060 - scaled(-4.0f));
    int margin = scaled(-8.0f);
    all.top -= margin;
    all.left -= margin;
    margin = scaled(8.0f);
    all.right -= margin;
    all.bottom -= margin;
    int frame = DAT_00a3d2ec[7]->field_c;
    font = DAT_00a3d2ec[*found_values(DAT_00a3d2ec[5], 2)]->called_font_first(0);
    int shadow = font->size(font->field_52065);
    frame = magnitude(frame);
    margin = scaled(-8.0f);
    int height = ((font->field_52060 - scaled(-3.0f) + shadow) * 5 - margin) * 2 - scaled(3.0f)
        + frame;
    int fits = (margin * 3 - magnitude(DAT_00a3d2ec[7]->field_c) + height) / 2;
    *row = fits;
    int least = scaled(80.0f);
    if (fits < least) {
        *row = least;
        frame = magnitude(DAT_00a3d2ec[7]->field_c);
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
        Class_0073c898 *tabs = DAT_00a3d2ec[8];
        Class_0073c898 *tab = DAT_00a3d2ec[*found_values(tabs, 2)];
        models->left = all.left;
        models->right = all.right;
        models->bottom = all.bottom;
        int around = DAT_00a3d2ec[7]->field_c;
        int border = tabs->field_c;
        int edge = tab->field_c;
        const RECT &piece = tab->held_piece(0, 2);
        int high = piece.bottom - piece.top;
        int other = DAT_00a3d2ec[21]->field_c;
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
        frame = magnitude(DAT_00a3d2ec[7]->field_c);
        models->top = all.bottom - -scaled(-8.0f) * 2 - frame - *row;
    }
    parts->left = all.left;
    parts->right = all.right;
    parts->top = picture->bottom - scaled(-8.0f);
    parts->bottom = models->top - scaled(8.0f);
}

// --- kept up -----------------------------------------------------------------

// A page scrolled so that an item shows, the arrows on from it by a call or not
static __forceinline void show_item(Class_007346f0 *page, int item, int called)
{
    if (!(item >= page->field_238 && item < page->field_228 + page->field_238)) {
        if (item >= page->field_238) {
            page->start_from(item - page->field_228 + 1);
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

void Class_00734658::FUN_004fdf80()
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
        if (field_190 != -1)
            FUN_004fe970(field_190);
        return;
    }
    if (field_94 != 3 || field_190 == -1)
        return;
    if (field_2b0->field_90 != field_194)
        show_chosen_page();
    Class_007346f0 *page = (Class_007346f0 *)field_2b0->page(field_194);
    show_item(page, field_190, 1);
    if (page->field_234 <= page->field_228) {
        page->enable_back(0);
        page->FUN_004e66e0(0);
        return;
    }
    if (page->field_238 > 0)
        page->FUN_004e66a0(1);
    else
        page->FUN_004e66a0(0);
    page->arrow_forward();
}

// A record changed: the pages filled again, and the one chosen, whose line
// may be another
void Class_00734658::FUN_004f9da0(int id, int other, BYTE)
{
    if (field_90)
        return;
    int visible = 0;
    if (field_94 == 3 && field_190 != -1) {
        Class_007346f0 *page = (Class_007346f0 *)field_2b0->page(field_194);
        visible = field_190 >= page->field_238 && field_190 < page->field_228 + page->field_238;
        if (id == field_168 || other == field_168)
            visible = 1;
    }
    Class_007346f0 *page;
    int i;
    for (i = 0; (page = (Class_007346f0 *)field_2b0->page(i)) != 0; i++)
        page->FUN_0050aed0();
    if (field_9c) {
        int record = field_a0;
        if (record == -1) {
            Class_00732cc0 *made = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052d3a0(id);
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
    if (field_94 != 3 || field_190 == -1)
        return;
    int current = field_2b0->field_90 == field_194;
    for (i = 0; (page = (Class_007346f0 *)field_2b0->page(i)) != 0; i++) {
        int line = page->field_260.index_of(field_168);
        if (line == -1)
            continue;
        field_190 = line;
        field_194 = i;
        ((Class_007346f0 *)field_2b0->page(i))->press_item(line, 1);
        if (current)
            show_chosen_page();
        if (visible) {
            show_item(page, field_190, 0);
            page->arrows();
        }
        return;
    }
    field_190 = -1;
    field_194 = -1;
    FUN_005066c0();
}

// The design there is, before it's made again
static __forceinline void keep_design(Type_004b9770 &old, const Type_004b9770 &design)
{
    old.field_0 = design.field_0;
    old.field_4 = design.field_4;
    old.field_8 = design.field_8;
    memcpy(old.field_18, design.field_18, sizeof old.field_18);
    old.field_68.field_0 = design.field_68.field_0;
    old.field_68.field_0->field_0++;
    old.field_6c = design.field_6c;
}

// It made again by way of a record: what fits in its places set right
static __forceinline void remake_design(Class_00734658 *dialog)
{
    Class_00732cc0 record;
    Type_004b9770 design;
    dialog->field_1b0 = *design.FUN_004b97c0(record.FUN_004b9210(&dialog->field_1b0));
    design.field_68.release();
    record.FUN_004b9460();
}

// The kind of parts there was shown again, and its part chosen: 0 if it's gone
static __forceinline int choose_again(Class_00734658 *dialog, int chosen, int kind, int part)
{
    int found = -1;
    if (chosen != -1) {
        int place = place_of(dialog->field_19c, kind);
        if (place != -1) {
            if (dialog->field_18c >= 0 && dialog->field_18c < dialog->field_2e4.field_8)
                dialog->field_2e4.field_4[dialog->field_18c]->FUN_0062d470(0);
            if (place >= 0 && place < dialog->field_2e4.field_8)
                dialog->field_2e4.field_4[place]->FUN_0062d470(1);
            dialog->field_18c = place;
            dialog->FUN_00505cd0();
            if (part != -1) {
                if (kind == -1)
                    found = place_of(dialog->field_220, part);
                else {
                    for (int j = 0; j < dialog->field_220.field_8; j++) {
                        if ((dialog->field_220.field_4[j] & 0xffff0000) == (part & 0xffff0000)) {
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
    if (button >= 0 && button < dialog->field_2f8.field_8)
        dialog->field_2f8.field_4[button]->FUN_0062d470(0);
    button = dialog->FUN_00506630(found);
    if (button >= 0 && button < dialog->field_2f8.field_8)
        dialog->field_2f8.field_4[button]->FUN_0062d470(1);
    dialog->FUN_00501800(found);
    return 1;
}

// A building changed, or added: the models listed again. If the one it
// changes is gone, the next of the same make takes its place, and the design
// with what was changed in it
void Class_00734658::FUN_004f95f0(Class_0072c744 *building, int added)
{
    if (field_90 != 1)
        return;
    int visible = field_190 != -1 && model_shown(field_190);
    FUN_00505000(1);
    if (field_94 != 1 || !DAT_00780e0c)
        return;
    field_190 = place_of(DAT_00780e18, (Class_0073d150 *)DAT_00780e0c);
    if (field_190 != -1) {
        if (visible)
            FUN_004fe970(field_190);
        if (model_shown(field_190)) {
            if (field_190 - field_260 >= field_348.field_8)
                return;
            field_348.field_4[field_190 - field_260]->FUN_0062d470(1);
        }
        if (!added && FUN_00503530(DAT_00780e0c, (Class_00730aec *)building))
            FUN_00502d30(0);
        return;
    }
    if (DAT_00780e0c && (DAT_00780e0c->field_4 & 2))
        return;
    if (DAT_00780df8.field_8 <= 0) {
        field_194 = -1;
        FUN_005066c0();
        return;
    }
    hold(DAT_00780e0c, (Class_00730aec *)DAT_00780df8.field_4[0]);
    int move = DAT_00780df8.field_8 - 1;
    if (DAT_00780df8.field_4[0])
        DAT_00780df8.field_4[0]->give_up();
    if (move)
        memcpy(DAT_00780df8.field_4, DAT_00780df8.field_4 + 1, move * sizeof *DAT_00780df8.field_4);
    DAT_00780df8.field_8--;
    field_190 = place_of(DAT_00780e18, (Class_0073d150 *)DAT_00780e0c);
    int chosen = field_18c;
    int kind = 0;
    if (chosen != -1)
        kind = field_19c.field_4[chosen];
    int part = -1;
    if (field_198 != -1)
        part = field_220.field_4[field_198];
    Type_004b9770 old;
    keep_design(old, field_1b0);
    FUN_00502ef0(DAT_00780e0c);
    int changed = 0;
    if (old.field_4 != field_114.field_18) {
        changed = 1;
        field_1b0.field_4 = old.field_4;
    }
    for (int i = 0; i < 4; i++) {
        int item = old.field_18[i].field_8;
        if (item != -1 && item != field_114.field_2c[i].field_0) {
            item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(item);
            if (item != -1) {
                changed = 1;
                field_1b0.field_18[i].field_8 = item;
            }
        }
        item = old.field_18[i].field_10;
        if (item != -1 && item != field_114.field_2c[i].field_4) {
            item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(item);
            if (item != -1) {
                changed = 1;
                field_1b0.field_18[i].field_10 = item;
            }
        }
    }
    remake_design(this);
    if (changed)
        FUN_00506b10(&field_1b0);
    if (!choose_again(this, chosen, kind, part) && changed)
        FUN_00502d30(0);
    old.field_68.release();
}

// An item researched: the design with the best there is now of what it had,
// as the pages, the models and what was chosen are shown again
void Class_00734658::FUN_004fa240(int)
{
    int i, item;
    if (field_90 == 1) {
        if (field_190 == -1 && !DAT_00780e0c)
            return;
        int chosen = field_18c;
        int kind = 0;
        if (chosen != -1)
            kind = field_19c.field_4[chosen];
        int part = -1;
        if (field_198 != -1)
            part = field_220.field_4[field_198];
        Type_004b9770 old;
        keep_design(old, field_1b0);
        if (field_190 == -1)
            FUN_00502ef0(DAT_00780e0c);
        else
            FUN_004ff070(field_190 - field_260, 0, 1);
        int changed = 0;
        if (old.field_4 != field_114.field_18) {
            changed = 1;
            field_1b0.field_4 = old.field_4;
        }
        for (i = 0; i < 4; i++) {
            item = old.field_18[i].field_8;
            if (item != -1 && item != field_114.field_2c[i].field_0) {
                item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(item);
                if (item != -1) {
                    changed = 1;
                    field_1b0.field_18[i].field_8 = item;
                }
            }
            item = old.field_18[i].field_10;
            if (item != -1 && item != field_114.field_2c[i].field_4) {
                item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(item);
                if (item != -1) {
                    changed = 1;
                    field_1b0.field_18[i].field_10 = item;
                }
            }
        }
        remake_design(this);
        if (changed)
            FUN_00506b10(&field_1b0);
        if (!choose_again(this, chosen, kind, part) && changed)
            FUN_00502d30(0);
        old.field_68.release();
        return;
    }
    Class_007346f0 *page;
    for (i = 0; (page = (Class_007346f0 *)field_2b0->page(i)) != 0; i++)
        page->FUN_0050aed0();
    if (field_94 == 2) {                // a new design
        int chosen = field_18c;
        int kind = 0;
        if (chosen != -1)
            kind = field_19c.field_4[chosen];
        int part = -1;
        if (field_198 != -1)
            part = field_220.field_4[field_198];
        Type_004b9770 old;
        keep_design(old, field_1b0);
        Class_0073badc *name = (Class_0073badc *)FUN_0062a140(0x6029);
        if (name)
            name->FUN_0062b830(&old.field_68);
        int script = -1;
        Class_0073b744 *scripts = (Class_0073b744 *)FUN_0062a140(0x602a);
        if (scripts)
            script = scripts->field_6c->selection();
        FUN_00503e30();
        int changed = 0;
        if (old.field_0 != -1)
            field_1b0.field_0 =
                DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c1a0(old.field_0);
        if (old.field_4 != -1) {
            changed = 1;
            field_1b0.field_4 = old.field_4;
        }
        for (i = 0; i < 4; i++) {
            if (old.field_18[i].field_8 != -1) {
                item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(
                    old.field_18[i].field_8);
                if (item != -1) {
                    changed = 1;
                    field_1b0.field_18[i].field_8 = item;
                }
            }
            if (old.field_18[i].field_10 != -1) {
                item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(
                    old.field_18[i].field_10);
                if (item != -1) {
                    changed = 1;
                    field_1b0.field_18[i].field_10 = item;
                }
            }
        }
        remake_design(this);
        if (changed)
            FUN_00506b10(&field_1b0);
        if (chosen != -1) {
            if (choose_again(this, chosen, kind, part))
                changed = 0;
            name = (Class_0073badc *)FUN_0062a140(0x6029);
            if (name)
                name->FUN_0062b8c0(&old.field_68);
            if (scripts && script != -1 && script < scripts->field_6c->field_78.field_8)
                scripts->FUN_006391b0(script);
        }
        if (changed)
            FUN_00502d30(0);
        old.field_68.release();
    } else if (field_94 == 3) {         // a record's
        if (field_190 != -1)
            ((Class_007346f0 *)field_2b0->page(field_194))->press_item(field_190, 1);
        int chosen = field_18c;
        int kind = 0;
        if (chosen != -1)
            kind = field_19c.field_4[chosen];
        int part = -1;
        if (field_198 != -1)
            part = field_220.field_4[field_198];
        Type_004b9770 old;
        keep_design(old, field_1b0);
        Class_0073badc *name = (Class_0073badc *)FUN_0062a140(0x6029);
        if (name)
            name->FUN_0062b830(&old.field_68);
        int script = -1;
        Class_0073b744 *scripts = (Class_0073b744 *)FUN_0062a140(0x602a);
        if (scripts)
            script = scripts->field_6c->selection();
        FUN_00503800(field_168);
        Class_00732cc0 *record =
            DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052d3a0(field_168);
        int changed = 0;
        if (record) {
            if (old.field_4 != record->field_18) {
                changed = 1;
                field_1b0.field_4 = old.field_4;
            }
            for (i = 0; i < 4; i++) {
                if (old.field_18[i].field_8 != -1
                    && (record->field_2c[i].field_0 ^ old.field_18[i].field_8) & 0xffff0000) {
                    item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(
                        old.field_18[i].field_8);
                    if (item != -1) {
                        changed = 1;
                        field_1b0.field_18[i].field_8 = item;
                    }
                }
                if (old.field_18[i].field_10 != -1
                    && (record->field_2c[i].field_4 ^ old.field_18[i].field_10) & 0xffff0000) {
                    item = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(
                        old.field_18[i].field_10);
                    if (item != -1) {
                        changed = 1;
                        field_1b0.field_18[i].field_10 = item;
                    }
                }
            }
            remake_design(this);
            if (changed)
                FUN_00506b10(&field_1b0);
        }
        if (scripts && script != -1 && script < scripts->field_6c->field_78.field_8)
            scripts->FUN_006391b0(script);
        if (choose_again(this, chosen, kind, part))
            changed = 0;
        name = (Class_0073badc *)FUN_0062a140(0x6029);
        if (name)
            name->FUN_0062b8c0(&old.field_68);
        if (changed)
            FUN_00502d30(0);
        old.field_68.release();
    }
}

// --- every frame -------------------------------------------------------------

extern "C" int LSDAT_007a263c;          // the button that stops the production has a look
                                        // for each state, not two texts
extern "C" int LSDAT_007650b0;          // there's a button for all the buildings' shields
extern "C" int LSDAT_007a2640;          // with a look, not a text
extern "C" BYTE LSDAT_007a1fa0;
extern "C" const char DAT_00759e7c[];   // an empty text

STATIC_TEXT(DAT_00780de4, FUN_004f9390)
STATIC_TEXT(LSDAT_007a1f98, LS_004f9780)
STATIC_TEXT(LSDAT_007a1f94, LS_004f9750)
STATIC_TEXT(LSDAT_007a1f90, LS_004f9720)

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

// A model's control in an array of theirs, if it's shown and has one
#define MODEL_CONTROL(array, model)                                            \
    if (model_shown(model) && model - field_260 < array.field_8)               \
        array.field_4[model - field_260]

// The money, the buildings' hit points and shields and the two buttons
// brought up to date
void Class_00734658::FUN_004f9040()
{
    if (field_90 == 1) {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        if (part->field_48 != field_164) {
            field_164 = part->field_48;
            START_STATIC(DAT_00780de4, LSDAT_007a1fa0, 1, FUN_004f9390)
            LS_00408f00(&DAT_00780de4, L"%d", field_164);
            if (field_2ac)
                field_2ac->FUN_0062b8c0(&DAT_00780de4);
        }
        if (field_258 || field_25c) {
            int count = DAT_00780e18.field_8;
            for (int i = 0; i < count; i++) {
                if (field_258) {
                    int hp = ((Class_00730aec *)DAT_00780e18.field_4[i])->GetHP();
                    if (hp != field_40c.field_4[i]) {
                        field_40c.field_4[i] = hp;
                        MODEL_CONTROL(field_3c0, i)->FUN_00630d40(
                            hp * 100
                            / ((Class_00730aec *)DAT_00780e18.field_4[i])->FUN_005463b0_s49());
                        MODEL_CONTROL(field_3d4, i)->FUN_00630d40(
                            hp * 100
                            / ((Class_00730aec *)DAT_00780e18.field_4[i])->FUN_005463b0_s49());
                    }
                }
                if (field_25c) {
                    int shield = ((Class_00730aec *)DAT_00780e18.field_4[i])->GetShield();
                    if (shield != field_420.field_4[i]) {
                        field_420.field_4[i] = shield;
                        if (model_shown(i) && i - field_260 < field_3e8.field_8) {
                            if (((Class_00730aec *)DAT_00780e18.field_4[i])->FUN_005463b0_s51()) {
                                Class_0073b5e8 *bar = field_3e8.field_4[i - field_260];
                                if (bar->field_64 & 0x4000) {
                                    bar->FUN_0062b3e0(5);
                                    MODEL_CONTROL(field_3c0, i)->FUN_0062b3e0(0);
                                    MODEL_CONTROL(field_3d4, i)->FUN_0062b3e0(5);
                                    if (!field_254 && i - field_260 < field_3ac.field_8)
                                        field_3ac.field_4[i - field_260]->FUN_00667b20(
                                            0, -(DAT_00a3d2ec[68]->field_c + scaled(2.0f)));
                                }
                                field_3e8.field_4[i - field_260]->FUN_00630d40(
                                    shield * 100
                                    / ((Class_00730aec *)DAT_00780e18.field_4[i])->FUN_005463b0_s51());
                            } else {
                                Class_0073b5e8 *bar = field_3e8.field_4[i - field_260];
                                if (!(bar->field_64 & 0x4000)) {
                                    bar->FUN_0062b3e0(0);
                                    MODEL_CONTROL(field_3c0, i)->FUN_0062b3e0(5);
                                    MODEL_CONTROL(field_3d4, i)->FUN_0062b3e0(0);
                                    if (!field_254 && i - field_260 < field_3ac.field_8)
                                        field_3ac.field_4[i - field_260]->FUN_00667b20(
                                            0, DAT_00a3d2ec[68]->field_c + scaled(2.0f));
                                }
                            }
                        }
                    }
                }
            }
        }
        if (LSDAT_007650b0 && !FUN_0062a140(0x603f)
            && DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_1b4[6].field_8 > 0) {
            if (field_90 == 1)
                FUN_004f95f0(0, 1);
            RECT place = { 0, 0, 0, 0 };
            int width;
            if (LSDAT_007a2640) {
                FUN_00667850(&place);
                width = DAT_00a3d2ec[37]->field_8;
                place.right -= DAT_00a3d2ec[45]->field_8;
                place.left = place.right - width;
                place.bottom = DAT_00a3d2ec[37]->field_c + place.top;
                new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, this, 0x603f,
                                          DAT_00a3d2ec[field_434 ? 39 : 37]);
            } else {
                FORMAT(LSDAT_007a1f98, LSDAT_007a1fa0, 2, LS_004f9780,
                       "translateUpgradeAllShieldsInBuildings")
                FUN_00667850(&place);
                SIZE size = FUN_00665980(LSDAT_007a1f98.field_0->field_c, 0,
                                         DAT_00a3d2ec[3]->found_font(0), -1, 0);
                width = magnitude(DAT_00a3d2ec[3]->field_8) + size.cx;
                place.right += scaled(-2.0f) - DAT_00a3d2ec[45]->field_8;
                place.left = place.right - width;
                place.bottom = DAT_00a3d2ec[3]->field_c + place.top;
                new_button()->LS_00639810(LSDAT_007a1f98.field_0->field_c, 0x90000000, &place, this,
                                          0x603f, DAT_00a3d2ec[3]);
                width += scaled(2.0f);
            }
            // The texts beside it make room
            Class_0073c8d0 *control = FUN_0062a140(0x603b);
            if (control)
                control->FUN_00667b20(-width, 0);
            control = FUN_0062a140(0x603c);
            if (control)
                control->FUN_00667b20(-width, 0);
            control = FUN_0062a140(0x603d);
            if (control)
                control->FUN_00667b20(-width, 0);
        }
        return;
    }
    if (field_434 == DAT_00767a68->FUN_0047e0a0()->field_8->field_298)
        return;
    field_434 = DAT_00767a68->FUN_0047e0a0()->field_8->field_298;
    Class_0073badc *button = (Class_0073badc *)FUN_0062a140(0x603e);
    if (!button)
        return;
    if (LSDAT_007a263c) {
        RECT place = button->field_20;
        button->FUN_0062b190();
        new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, this, 0x603e,
                                  DAT_00a3d2ec[field_434 ? 39 : 37]);
        return;
    }
    START_STATIC(LSDAT_007a1f94, LSDAT_007a1fa0, 4, LS_004f9750)
    START_STATIC(LSDAT_007a1f90, LSDAT_007a1fa0, 8, LS_004f9720)
    if (!LSDAT_007a1f94.field_0->field_8) {
        look_up_text(&LSDAT_007a1f94, "translatePauseProduction");
        look_up_text(&LSDAT_007a1f90, "translateResumeProduction");
    }
    LSType_00715ff0 text;
    text.init();
    if (DAT_00767a68->FUN_0047e0a0()->field_8->field_298)
        share_text(text, LSDAT_007a1f90);
    else
        share_text(text, LSDAT_007a1f94);
    button->FUN_0062b8c0(&text);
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
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int FUN_0040b030();          // whether the game is paused

extern "C" LSType_00715ff0 DAT_00780dec;    // src/gamedialogs.cpp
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
    if (list.field_8 > 0) {
        Class_0073d150 **gone = list.field_4;
        for (int count = list.field_8; count; count--, gone++)
            FUN_00497010(gone);
        list.field_8 = 0;
    }
}

extern "C" int __stdcall FUN_004f83d0(Class_0073b1bc *window, unsigned message, int a, int b)
{
    Class_00734658 *dialog = (Class_00734658 *)window;
    int i;
    switch (message) {
    case 0:                             // a control
        if (FUN_004902e0() && a != 0x602d)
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
            return 1;
        case 0x6033:
            dialog->FUN_00503e30();
            return 1;
        case 0x6035: {                  // the record changes places with the next
            int line = dialog->field_190;
            if (line == -1)
                return 1;
            int page = dialog->field_194;
            if (line >= ((Class_007346f0 *)dialog->field_2b0->page(page))->field_260.field_8 - 1)
                return 1;
            Class_00730f90 *game = DAT_00767a68;
            game->FUN_0048e240(
                dialog->field_168,
                ((Class_007346f0 *)dialog->field_2b0->FUN_004f8f20(page))->FUN_0050b4f0(line + 1));
            return 1;
        }
        case 0x6036: {                  // or with the one before
            int line = dialog->field_190;
            if (line == -1 || line <= 0)
                return 1;
            Class_007346f0 *page = (Class_007346f0 *)dialog->field_2b0->page(dialog->field_194);
            int id = dialog->field_168;
            Class_00730f90 *game = DAT_00767a68;
            game->FUN_0048e240(page->FUN_0050b4f0(line - 1), id);
            return 1;
        }
        case 0x6037:
            if (dialog->field_190 == -1)
                return 1;
            DAT_00767a68->FUN_0048e2c0(dialog->field_168);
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
            DAT_00767a68->LS_004901b0(!DAT_00767a68->FUN_0047e0a0()->field_8->field_298);
            return 1;
        case 0x603f:
            DAT_00767a68->LS_00490220();
            return 1;
        case 0x602d:
            dialog->FUN_006278e0(-1);
            return 1;
        default: {
            unsigned id = a;
            if (dialog->field_2b0 && (id == 0x6010 || id == 0x6011 || (id >= 0x6200 && id < 0x6280)))
                ((Class_00733da8 *)dialog->field_2b0->current())->FUN_004e5c90(0, id, b);
            else if (id >= 0x6900 && a < dialog->field_2e4.field_8 + 0x6900) {
                dialog->field_18c = a - 0x6900;
                dialog->FUN_00505cd0();
            } else if (id >= 0x6980 && a < dialog->field_2f8.field_8 + 0x6980)
                dialog->FUN_004fed70(a - 0x6980, 0);
            else if (id >= 0x6b00 && a < dialog->field_348.field_8 + 0x6b00)
                dialog->FUN_004ff070(a - 0x6b00, (DAT_00a3d43d & 0x80) || (DAT_00a3d4bd & 0x80), 0);
            return 1;
        }
        }
    case 2: {                           // closed
        if (dialog->field_2b0) {
            Class_00733da8 *page;
            for (i = 0; (page = (Class_00733da8 *)dialog->field_2b0->page(i)) != 0; i++)
                page->FUN_004e5c90(2, a, b);
        }
        empty_calling(DAT_00780e18);
        dialog->field_40c.clear();
        dialog->field_420.clear();
        clear(DAT_00780e0c, DAT_00733cb0);
        empty_calling(DAT_00780df8);
        if (dialog->field_98)
            FUN_00652db0(0);
        DAT_00781454 = 0;
        FUN_0050a480(1);
        return 1;
    }
    case 0x101: {                       // a key
        if ((BYTE)b == 0x1b) {
            dialog->FUN_006278e0(-1);
            return 1;
        }
        if (FUN_004902e0())
            return 1;
        int paused = 0;
        if (DAT_00767a68->FUN_00483a40(DAT_00a3d2a5, &paused)) {
            if (!paused)
                return 1;
            Class_0073badc *control = (Class_0073badc *)dialog->FUN_0062a140(0x603d);
            if (control) {
                FORMAT(DAT_00780dec, DAT_00780df0, 1, FUN_004f9010,
                       "translateFullDialogInfoGamePaused")
                LSType_00715ff0 text;
                text.init();
                if (FUN_0040b030())
                    share_text(text, DAT_00780dec);
                control->FUN_0062b8c0(&text);
                drop_text(text);
            }
            return 1;
        }
        if (DAT_0075e718 != -1 && FUN_00483c00(DAT_0075e718, DAT_00a3d2a5)) {
            if (dialog->field_90)
                dialog->FUN_004fe4f0(0);
            else if (dialog->field_2b0 && dialog->field_2b0->current()) {
                Class_00733da8 *page = (Class_00733da8 *)dialog->field_2b0->current();
                if (page->field_238) {
                    page->field_238--;
                    page->FUN_004e6bb0();
                }
                page->FUN_004e6720();
            }
            return 1;
        }
        if (DAT_0075e71c != -1 && FUN_00483c00(DAT_0075e71c, DAT_00a3d2a5)) {
            if (dialog->field_90)
                dialog->FUN_004fe720(0);
            else if (dialog->field_2b0 && dialog->field_2b0->current())
                ((Class_00733da8 *)dialog->field_2b0->current())->FUN_004e6a60(0);
            return 1;
        }
        FUN_00629760(dialog, 0x101, a, b);
        return 1;
    }
    case 0x203: {                       // a double click: a part, and the next kind
        if (FUN_004902e0())
            return 1;
        int count = dialog->field_2f8.field_8;
        for (i = 0; i < count; i++) {
            Class_0073c8d0 *control = dialog->FUN_0062a140(i + 0x6980);
            if (control && is_at(&control->field_20, b)) {
                dialog->FUN_004fed70(i, 1);
                return 1;
            }
        }
        return 1;
    }
    case 5:
    case 0x300:                         // the name edited
        if (!FUN_004902e0())
            dialog->FUN_004fee80();
        return 1;
    case 0x205: {                       // the right button released, not after a drag
        if (FUN_004902e0())
            return 1;
        if (dialog->field_400) {
            dialog->field_3fc = 0;
            dialog->field_400 = 0;
            return 1;
        }
        if (is_at(&dialog->field_28c, b)) {     // the last part taken out
            if (!dialog->field_94)
                return 1;
            dialog->FUN_00501a60();
            if (dialog->field_18c > 0) {
                dialog->field_2e4.field_4[dialog->field_18c]->FUN_0062d470(0);
                dialog->field_2e4.field_4[dialog->field_18c - 1]->FUN_0062d470(1);
                dialog->field_18c--;
                dialog->FUN_00505cd0();
            }
            return 1;
        }
        if (dialog->field_2b0 && dialog->field_2b0->current()
            && is_at(TEMPORARY(dialog->field_2b0->FUN_006676d0()), b))
            ((Class_00733da8 *)dialog->field_2b0->current())->FUN_004e5c90(0x205, a, b);
        return 1;
    }
    case (unsigned)-0x228: {            // another tab
        if (dialog->field_2b0) {
            Class_00733da8 *page;
            for (i = 0; (page = (Class_00733da8 *)dialog->field_2b0->page(i)) != 0; i++)
                page->FUN_004e6260(dialog->field_2b0->current() == page, i == b);
        }
        return 1;
    }
    }
    return 1;
}
