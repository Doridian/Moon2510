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
    unknown_434 = 0;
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
    old.field_0 = field_1b0.field_0;
    old.field_4 = field_1b0.field_4;
    old.field_8 = field_1b0.field_8;
    memcpy(old.field_18, field_1b0.field_18, sizeof old.field_18);
    old.field_68.field_0 = field_1b0.field_68.field_0;
    old.field_68.field_0->field_0++;
    old.field_6c = field_1b0.field_6c;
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
    {
        Class_00732cc0 record;
        Type_004b9770 design;
        field_1b0 = *design.FUN_004b97c0(record.FUN_004b9210(&field_1b0));
        design.field_68.release();
        record.FUN_004b9460();
    }
    if (changed)
        FUN_00506b10(&field_1b0);
    int found = -1;
    if (chosen != -1) {
        int place = place_of(field_19c, kind);
        if (place != -1) {
            if (field_18c >= 0 && field_18c < field_2e4.field_8)
                field_2e4.field_4[field_18c]->FUN_0062d470(0);
            if (place >= 0 && place < field_2e4.field_8)
                field_2e4.field_4[place]->FUN_0062d470(1);
            field_18c = place;
            FUN_00505cd0();
            if (part != -1) {
                if (kind == -1)
                    found = place_of(field_220, part);
                else {
                    for (int j = 0; j < field_220.field_8; j++) {
                        if ((field_220.field_4[j] & 0xffff0000) == (part & 0xffff0000)) {
                            found = j;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (found != -1) {
        int button = FUN_00506630(field_198);
        if (button >= 0 && button < field_2f8.field_8)
            field_2f8.field_4[button]->FUN_0062d470(0);
        button = FUN_00506630(found);
        if (button >= 0 && button < field_2f8.field_8)
            field_2f8.field_4[button]->FUN_0062d470(1);
        FUN_00501800(found);
    } else if (changed)
        FUN_00502d30(0);
    old.field_68.release();
}
