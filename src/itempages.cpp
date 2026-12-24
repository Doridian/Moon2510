// More of the pages of items and of the panels they're in (src/pages.h;
// the rest is in src/pages.cpp): a page made, an item's texts changed, tips
// closed, and what the panels leave of the screen.
#include <windows.h>
#include <stdlib.h>
#include "lists.h"
#include "pages.h"
#include "pagetools.h"
#include "pagestrings.h"
#include "building.h"
#include "production.h"
#include "vehicle.h"
#include "dialog.h"
#include "builder.h"
#include "looks.h"
#include "port.h"
#include "gamestate.h"

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int g_game_state;            // the game's state (src/natives_player.cpp)
extern "C" int g_screen_width;          // the screen's width
extern "C" int g_screen_height;         // and height
extern "C" Building *g_production_building;  // the building whose production is shown
extern "C" CountedObject *DAT_00780ecc;     // or the object that builds
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int a,
                                   int b);      // a text cut to a width (src/selection.cpp)
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);

extern "C" float g_screen_scale;        // the interface's scale
extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one

static __forceinline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

// --- the pages of items -----------------------------------------------------

// Made as a page of the tabs, its name the long or the short one by the
// tabs' shape; the page they showed has its tips turned off
int ItemPage::FUN_004e5550(TabControl *tabs, int index, WideText *name,
                           WideText *name_short)
{
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(DAT_00781138, DAT_0078113c, 1, FUN_004e5760)
    tabs->place_inside_frame(&rect);
    FUN_0063a510(0x10000001, &rect, 0);
    if (rect.right - rect.left > rect.bottom - rect.top)
        DAT_00781138.ref(name);
    else
        DAT_00781138.ref(name_short);
    if (tabs->page_index >= 0) {
        Dialog *shown = (Dialog *)tabs->pages.elements[tabs->page_index];
        if (shown) {
            if (shown->class_bits() == 1) {
                SelectionPage *page = (SelectionPage *)tabs->current();
                page->FUN_004e3320(0);
                page->turn_picture_tip(0);
                page->FUN_004e3910(0);
            } else
                ((ItemPage *)tabs->current())->FUN_004e6260(1, 0);
        }
    }
    if (!tabs->insert_page(index, this, DAT_00781138.buffer->text, 0))
        return 0;
    if (outermost() && g_selection_panel && outermost() == g_selection_panel)
        field_98 = 1;
    else if (outermost() && g_production_panel && outermost() == (Dialog *)g_production_panel)
        field_9c = 1;
    return FUN_004e5790(&rect);
}

// The line of an item's tip changed, and what its label shows: the line, or
// its name
void ItemPage::FUN_004ec280(int index, WideText *text)
{
    if (index >= field_d4.count || index >= field_c0.count)
        return;
    field_d4.elements[index].ref(text);
    if (index < first_item || index >= items_shown + first_item ||
        index - first_item >= item_buttons.count)
        return;
    if (FUN_0071f1df_s42() && index >= field_e8.count)
        return;
    if (FUN_0071f1df_s45() && index >= field_fc.count)
        return;
    if (FUN_0071f1df_s65() && index < field_d4.count &&
        field_d4.elements[index].buffer->length) {
        START_STATIC(DAT_007810c4, DAT_007810c8, 1, FUN_004ec650)
        DAT_007810c4.ref(&field_d4.elements[index]);
        wrap_text(&DAT_007810c4, field_240, g_looks[52], -1, 1);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&DAT_007810c4);
    } else if (g_items_have_tips && FUN_0071f1df()) {
        if (FUN_0071f1df_s65() && index - first_item < item_names.count &&
            item_names.elements[index - first_item]) {
            START_STATIC(DAT_007810bc, DAT_007810c8, 4, FUN_004ec5f0)
            item_names.elements[index - first_item]->get_text(&DAT_007810bc);
            if (DAT_007810bc.buffer->length) {
                WideText empty;
                empty.init();
                item_names.elements[index - first_item]->set_text(&empty);
                empty.release();
            }
        }
    } else {
        START_STATIC(DAT_007810c0, DAT_007810c8, 2, FUN_004ec620)
        DAT_007810c0.ref(&field_c0.elements[index]);
        wrap_text(&DAT_007810c0, field_240, g_looks[52], -1, 0);
        if (index - first_item < item_names.count && item_names.elements[index - first_item])
            item_names.elements[index - first_item]->set_text(&DAT_007810c0);
    }
}

// A bar of an item being made, and its texts beside it: made again narrower
// than they were, 3/5 of the width for the second and what's left for the third
void ItemPage::FUN_004eccd0(int index, int whole, int left)
{
    FUN_004ed0d0();
    int first = first_item;
    field_14c = index;
    field_150 = whole;
    field_154 = left;
    if (index < first || index >= items_shown + first)
        return;
    field_224 = index - first;
    int height = g_looks[17]->height;
    RECT rect = { 0, 0, 0, 0 };
    RECT bar = { 0, 0, 0, 0 };
    item_buttons.elements[field_224]->place_inside_frame(&rect);
    bar.left = rect.left - (int)(g_screen_scale * -2.0f);
    int edge = (int)(g_screen_scale * 2.0f);
    bar.right = rect.right - edge;
    bar.bottom = rect.bottom - edge;
    bar.top = bar.bottom - height;
    field_220 = new_bar();
    field_220->FUN_00630a10(0x90800000, &bar, item_buttons.elements[field_224]->field_84, 0x6012, 0);
    field_220->set_range(0, field_150);
    field_220->set_value(field_154);
    SIZE size = LS_00678500(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    if (FUN_0071f1df_s42() && !(g_items_have_tips && FUN_0071f1df_s43())) {
        field_1bc.elements[field_224]->close();
        RECT line = rect;
        line.right = (rect.right - rect.left) * 3 / 5 + rect.left;
        int step = (int)(g_screen_scale * -2.0f);
        line.left -= step;
        line.bottom += step - g_looks[17]->height;
        line.top = line.bottom - (int)(g_screen_scale * 2.0f) - size.cy;
        TextControl *label = new_label();
        label->make_text(field_e8.elements[first_item + field_224].buffer->text, 0x90000000,
                         &line, item_buttons.elements[field_224]->field_84, field_224 + 0x6300,
                         g_looks[52]);
        field_1bc.elements[field_224] = label;
    }
    if (FUN_0071f1df_s45() && !(g_items_have_tips && FUN_0071f1df_s46())) {
        field_1d0.elements[field_224]->close();
        RECT line = rect;
        line.left = (rect.right - rect.left) * 3 / 5 + rect.left;
        edge = (int)(g_screen_scale * 2.0f);
        line.right -= edge;
        line.bottom += (int)(g_screen_scale * -2.0f) - g_looks[17]->height;
        line.top = line.bottom - edge - size.cy;
        TextControl *label = new_label();
        label->make_text(field_fc.elements[first_item + field_224].buffer->text, 0x90000002,
                         &line, item_buttons.elements[field_224]->field_84, field_224 + 0x6380,
                         g_looks[52]);
        field_1d0.elements[field_224] = label;
    }
}

// The bar closed, and its texts as wide as the others'
void ItemPage::FUN_004ed0d0()
{
    if (!field_220) {
        field_14c = -1;
        return;
    }
    field_220->close();
    field_220 = 0;
    RECT rect = { 0, 0, 0, 0 };
    item_buttons.elements[field_224]->place_inside_frame(&rect);
    SIZE size = LS_00678500(" ", 0, g_looks[52]->found_font_first(0), -1, 0);
    if (FUN_0071f1df_s42() && !(g_items_have_tips && FUN_0071f1df_s43())) {
        field_1bc.elements[field_224]->close();
        RECT line = rect;
        line.right = (rect.right - rect.left) * 3 / 5 + rect.left;
        line.left += (int)(g_screen_scale * 2.0f);
        line.top = line.bottom - (int)(g_screen_scale * 2.0f) - size.cy;
        TextControl *label = new_label();
        label->make_text(field_e8.elements[first_item + field_224].buffer->text, 0x90000000,
                         &line, item_buttons.elements[field_224]->field_84, field_224 + 0x6300,
                         g_looks[52]);
        field_1bc.elements[field_224] = label;
    }
    if (FUN_0071f1df_s45() && !(g_items_have_tips && FUN_0071f1df_s46())) {
        field_1d0.elements[field_224]->close();
        RECT line = rect;
        line.left = (rect.right - rect.left) * 3 / 5 + rect.left;
        int edge = (int)(g_screen_scale * 2.0f);
        line.right -= edge;
        line.top = line.bottom - edge - size.cy;
        TextControl *label = new_label();
        label->make_text(field_fc.elements[first_item + field_224].buffer->text, 0x90000002,
                         &line, item_buttons.elements[field_224]->field_84, field_224 + 0x6380,
                         g_looks[52]);
        field_1d0.elements[field_224] = label;
    }
    field_224 = -1;
    field_14c = -1;
}

void ItemPage::LS_004ed8e0()
{
    forget_meshes();
}

// Its messages (Windows' numbers): a button (0): the arrows (0x6010 back,
// 0x6011 forward; with Shift by all it shows) and the items (from 0x6200);
// a double click (0x203) and the right button let go (0x205) over an item
int ItemPage::FUN_004e5c90(unsigned message, unsigned id, unsigned position)
{
    int i, count;
    switch (message) {
    case 2:
        return 1;
    case 0:
        switch (id) {
        case 0x6010: {
            int page = (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80);
            if (first_item) {
                if (page) {
                    if (first_item > items_shown)
                        first_item -= items_shown;
                    else
                        first_item = 0;
                } else
                    first_item--;
                FUN_004e6bb0();
            }
            FUN_004e6720();
            return 1;
        }
        case 0x6011:
            FUN_004e6a60((DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80));
            return 1;
        }
        if (id < 0x6200 || (short)id >= items_shown + 0x6200)
            return 0;
        if (FUN_0071f1df_s49()) {
            if (FUN_0071f1df_s50()) {
                int &pressed = field_110.elements[first_item + id - 0x6200];
                pressed = !pressed;
            } else if ((int)(id - 0x6200) < item_buttons.count)
                item_buttons.elements[id - 0x6200]->set_checked(
                    field_110.elements[first_item + id - 0x6200]);
        }
        FUN_0071f1df_s52(first_item + id - 0x6200, 0);
        return 1;
    case 0x203:
        count = item_buttons.count;
        for (i = 0; i < count; i++) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&item_buttons.elements[i]->screen_place, point)) {
                FUN_0071f1df_s52(first_item + i, 1);
                return 1;
            }
        }
        return 0;
    case 0x205:
        if (!field_250) {
            count = item_buttons.count;
            for (i = 0; i < count; i++) {
                POINT point = { LOWORD(position), HIWORD(position) };
                if (PtInRect(&item_buttons.elements[i]->screen_place, point)) {
                    if (FUN_0071f1df_s53(first_item + i))
                        return 1;
                    break;
                }
            }
            if (FUN_0071f1df_s51() && DAT_007465b4 && outermost()) {
                POINT point = { LOWORD(position), HIWORD(position) };
                if (PtInRect(TEMPORARY(outermost()->inner_place()), point)) {
                    FUN_004e64d0();
                    return 1;
                }
            }
        } else {
            field_24c = 0;
            field_250 = 0;
        }
        return 0;
    }
    return 0;
}

// The player's buildings into the page's list, by their +0xc
static __forceinline void insert_before(ObjectArray *list, int index, CountedObject *object)
{
    insert_at(list, index, object);
}

extern "C" void __stdcall FUN_004ef920(ObjectArray *buildings)
{
    ObjectArray *&own = *g_interface->get_part()->buildings_slot();
    Building *held = 0;
    int i;
    if (buildings->count > 0) {
        CountedObject **gone = buildings->elements;
        for (int count = buildings->count; count; count--, gone++)
            FUN_00497010(gone);
        buildings->count = 0;
    }
    i = -1;
    while (List<ByDestructor>::next_live(own, i)) {
        Building *old = held;
        held = (Building *)own->elements[i];
        if (held)
            held->references++;
        if (old)
            old->give_up();
        int place, count = buildings->count;
        for (place = 0; place < count; place++)
            if (held->entry_id < ((Building *)buildings->elements[place])->entry_id) {
                insert_before(buildings, place, held);
                break;
            }
        if (place == count)
            add(buildings, held);
    }
    if (held)
        held->give_up();
}

// --- the panel of what's made -----------------------------------------------

extern "C" int __stdcall FUN_00654860(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall LS_00635430(Dialog *window, unsigned message, int id, int param);

// The panel's messages (Windows' numbers): made (1), let go of (2), drawn
// again as the options have changed (0x14), and its tabs' page chosen
// (-0x228); the rest goes to the page shown
extern "C" int __stdcall FUN_004f28d0(ProductionPanel *panel, unsigned message, int id, int param)
{
    if (FUN_00654860(panel, message, id, param))
        return 1;
    int i;
    ItemPage *page;
    switch (message) {
    case 1:
        panel->field_90 = 0;
        panel->FUN_004f3040();
        panel->field_ac = DAT_0074657c;
        return 1;
    case 2:
        if (panel->page_tabs)
            for (i = 0; (page = (ItemPage *)panel->page_tabs->page(i)) != 0; i++)
                page->FUN_004e5c90(2, id, param);
        clear(g_production_building, 0);
        clear(DAT_00780ecc, 0);
        return 1;
    case 0x14:
        if (!panel->field_90) {
            if (panel->page_tabs) {
                panel->page_tabs->close();
                panel->page_tabs = 0;
            }
            panel->FUN_004f4af0();
        } else if (panel->page_tabs) {
            for (i = 0; (page = (ItemPage *)panel->page_tabs->page(i)) != 0; i++) {
                if (!g_items_have_tips)
                    continue;
                int shown;
                if (page->field_98)
                    shown = g_panels_shown & 0x10;
                else if (page->field_9c)
                    shown = g_panels_shown & 0x20;
                else
                    continue;
                if (shown)
                    page->FUN_004ed490();
                else
                    page->FUN_004ed3c0();
            }
        }
        panel->make_page_tips();
        if (!(g_panels_shown & 0x20) && DAT_00a3d2c4 == panel)
            set_window(DAT_00a3d2c4, (Window *)0);
        return 1;
    case (unsigned)-0x228:
        if (panel->page_tabs)
            for (i = 0; (page = (ItemPage *)panel->page_tabs->page(i)) != 0; i++)
                page->FUN_004e6260(panel->page_tabs->current() == page, i == param);
        return 1;
    }
    if (commands_are_blocked())
        return 1;
    if (panel->page_tabs && panel->page_tabs->current() && panel->field_90 &&
        ((ItemPage *)panel->page_tabs->current())->FUN_004e5c90(message, id, param))
        return 1;
    return LS_00635430(panel, message, id, param);
}

// Where the panel is for an object kept: the page shown, and the first item
// each page shows
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;

static __forceinline int place_of(CountedObject *object)
{
    for (int i = 0, count = DAT_00780ee0.count; i < count; i++)
        if (DAT_00780ee0.elements[i].field_0 == object)
            return i;
    return -1;
}

static __forceinline void set_place(Type_00780ee4 &place, const Type_00780ee4 &from)
{
    CountedObject *old = place.field_0;
    place.field_0 = from.field_0;
    if (place.field_0)
        place.field_0->references++;
    if (old)
        old->give_up();
    place.field_4 = from.field_4;
    int count = from.field_8.count;
    ((Words *)&place.field_8)->FUN_006c5cd0(count, -1, 1);
    int *to = place.field_8.elements;
    for (const int *item = from.field_8.elements; count; count--)
        *to++ = *item++;
}

void ProductionPanel::FUN_004f35f0(CountedObject *object)
{
    if (!page_tabs)
        return;
    int shown = page_tabs->page_index;
    if (shown == -1)
        shown = 0;
    int place = place_of(object);
    if (place == -1) {
        Type_00780ee4 kept;
        kept.field_0 = 0;
        kept.field_8.construct();
        kept.field_4 = 0;
        kept.field_0 = object;
        if (object)
            object->references++;
        int index = DAT_00780ee0.count;
        if (index >= DAT_00780ee0.count)
            ((Class_00734390 *)&DAT_00780ee0)->FUN_00524d20(index + 1, -1, 1);
        set_place(DAT_00780ee0.elements[index], kept);
        place = DAT_00780ee0.count - 1;
        kept.destroy();
    }
    DAT_00780ee0.elements[place].field_4 = shown;
    DAT_00780ee0.elements[place].field_8.clear();
    ItemPage *page;
    for (int i = 0; (page = (ItemPage *)page_tabs->page(i)) != 0; i++) {
        int first = page->first_item;
        int index = DAT_00780ee0.elements[place].field_8.count;
        DAT_00780ee0.elements[place].field_8.set_size(index + 1);
        DAT_00780ee0.elements[place].field_8.elements[index] = first;
    }
}

static __forceinline Class_00734448 *new_page()
{
    Class_00734448 *page = (Class_00734448 *)allocate_cleared(sizeof *page);
    return page ? page->construct() : 0;
}

// Shows what a building makes: its pages by what sort of building it is
void ProductionPanel::FUN_004f3a70(CountedObject *object)
{
    if (page_tabs) {
        page_tabs->close();
        page_tabs = 0;
    }
    FUN_004f4af0();
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    page_tabs = tabs ? tabs->construct() : 0;
    page_tabs->FUN_00639560(0x90000000, TEMPORARY(inner_place()), this, 0x6014, 0);
    Building *old = g_production_building;
    g_production_building = (Building *)object;
    if (object)
        object->references++;
    if (old)
        old->give_up();
    int kind = g_production_building->values()->kind;
    if (kind == 7) {
        Class_00734448 *page = new_page();
        page->FUN_004f4d60(page_tabs, 0, 2);
        if (page)
            page->release_reference();
    } else {
        Class_00734448 *first = new_page();
        Class_00734448 *second;
        if (kind == 0x21) {
            first->FUN_004f4d60(page_tabs, 0, 0x10);
            second = new_page();
            second->FUN_004f4d60(page_tabs, 1, 0x20);
        } else {
            first->FUN_004f4d60(page_tabs, 0, 1);
            second = new_page();
            second->FUN_004f4d60(page_tabs, 1, 4);
        }
        if (second)
            second->release_reference();
        if (first)
            first->release_reference();
    }
    FUN_004f3900(g_production_building);
    make_page_tips();
}

// Its pages' tips made again, if the options have them and the tabs are
// wider than they're tall
void ProductionPanel::make_page_tips()
{
    CLOSE_TIPS_CALLED(field_98)
    if (!(g_panels_shown & 0x20) || !page_tabs || !DAT_0074657c)
        return;
    RECT rect = inner_place();
    RECT again = inner_place();
    if (again.right - again.left >= rect.bottom - rect.top)
        return;
    rect.left = rect.top = rect.right = rect.bottom = 0;
    START_STATIC(DAT_00780ec4, DAT_00780ec8, 1, FUN_004f4ac0)
    Dialog *page;
    for (int i = 0; (page = page_tabs->page(i)) != 0; i++) {
        WideText text;
        const char *key;
        if (page->class_bits() == 8) {
            switch (((Class_00734448 *)page)->field_25c) {
            case 1:
                key = "translateTabProductionLandTip";
                break;
            case 2:
                key = "translateTabProductionWaterTip";
                break;
            case 4:
                key = "translateTabProductionAirTip";
                break;
            case 0x10:
                key = "translateTabProductionMilitaryTip";
                break;
            case 0x20:
            default:
                key = "translateTabProductionCivilTip";
                break;
            }
        } else {
            switch (((Class_00734550 *)page)->field_25c) {
            case 0:
                key = "translateTabBuildingsProductionTip";
                break;
            case 1:
                key = "translateTabBuildingsEconomyTip";
                break;
            case 2:
                key = "translateTabBuildingsDefenseTip";
                break;
            case 3:
            default:
                key = "translateTabBuildingsOtherTip";
                break;
            }
        }
        text.init();
        look_up_once(text, key);
        DAT_00780ec4.ref(&text);
        text.release();
        {
            HeldWindow label((Window *)page_tabs->labels.elements[i]);
            rect = label.field_0->screen_place;
        }
        ControlTip *tip = new_tip();
        tip->FUN_0063a850(DAT_00780ec4.buffer->text, &rect, 1, 0, 0, 0);
        if (DAT_00781454)
            tip->FUN_0063ac10(0);
        ADD_TIP(field_98, tip)
    }
}

// Made, as a page of the tabs: for what's made on land (1), on water (2), in
// the air (4), for the military (0x10) or the civilians (0x20)
#define NAMES(long_, bit, long_destroyed, long_key, short_, bit_2, short_destroyed, short_key, guard) \
    START_STATIC(long_, guard, bit, long_destroyed)                            \
    START_STATIC(short_, guard, bit_2, short_destroyed)                        \
    if (!long_.buffer->length) {                                               \
        look_up_text(&long_, long_key);                                        \
        look_up_text(&short_, short_key);                                      \
    }                                                                          \
    name.ref(&long_);                                                          \
    name_short.ref(&short_);

int Class_00734448::FUN_004f4d60(TabControl *tabs, int index, int sort)
{
    WideText name;
    WideText name_short;
    name.init();
    name_short.init();
    switch (sort) {
    case 1:
        NAMES(DAT_00780ebc, 1, FUN_004f5440, "translateTabProductionLandLong",
              DAT_00780eb8, 2, FUN_004f5410, "translateTabProductionLandShort", DAT_00780ec0)
        break;
    case 2:
        NAMES(DAT_00780eb4, 4, FUN_004f53e0, "translateTabProductionWaterLong",
              DAT_00780eb0, 8, FUN_004f53b0, "translateTabProductionWaterShort", DAT_00780ec0)
        break;
    case 4:
        NAMES(DAT_00780eac, 0x10, FUN_004f5380, "translateTabProductionAirLong",
              DAT_00780ea8, 0x20, FUN_004f5350, "translateTabProductionAirShort", DAT_00780ec0)
        break;
    case 0x10:
        NAMES(DAT_00780ea4, 0x40, FUN_004f5320, "translateTabProductionMilitaryLong",
              DAT_00780ea0, 0x80, FUN_004f52f0, "translateTabProductionMilitaryShort", DAT_00780ec0)
        break;
    case 0x20:
        NAMES(DAT_00780e98, 1, FUN_004f52c0, "translateTabProductionCivilLong",
              DAT_00780e94, 2, FUN_004f5290, "translateTabProductionCivilShort", DAT_00780e9c)
        break;
    }
    int made = FUN_004e5550(tabs, index, &name, &name_short);
    field_25c = sort;
    FUN_004f58d0();
    name_short.release();
    name.release();
    return made;
}

// A record's name changed, with the number of the group it's for, or -1
void Class_00734448::FUN_004f6300(int id, int index, int group)
{
    if (!g_production_building)
        return;
    ProductionRecord *record = g_production_building->FUN_0042ec60(id);
    if (!record)
        return;
    START_STATIC(DAT_00780e64, DAT_00780e68, 1, FUN_004f6570)
    DAT_00780e64.ref(&record->record_name);
    if (group != -1) {
        START_STATIC(DAT_00780e60, DAT_00780e68, 2, FUN_004f6540)
        START_STATIC(DAT_00780e5c, DAT_00780e68, 4, FUN_004f6510)
        look_up_once(DAT_00780e60, "translateNewUnitGroupFormat");
        format_wide(&DAT_00780e5c, DAT_00780e60.buffer->text, group + 1);
        DAT_00780e64.append(L'\n');
        DAT_00780e64.append(DAT_00780e5c.buffer->text);
    }
    FUN_004eb8f0(index, &DAT_00780e64);
}

// --- the screen -------------------------------------------------------------

// Where something of a size goes to be in the middle of what the panels
// leave of the screen
extern "C" void __stdcall FUN_004f7600(int width, int height, POINT *place)
{
    Type_0041dee0 screen;
    screen.FUN_0041dee0(0, 0, g_screen_width, g_screen_height);
    RECT room = screen;
    if (g_top_bar) {
        RECT panel = g_top_bar->screen_place;
        if (g_panels_shown & 8)
            room.bottom = panel.top;
        else
            room.top = panel.bottom;
    }
    if (g_selection_panel && g_panels_shown & 0x10) {
        RECT panel = g_selection_panel->screen_place;
        switch (g_panels_shown & 3) {
        case 0:
            room.top = panel.bottom;
            break;
        case 2:
            room.left = panel.right;
            break;
        case 3:
            room.right = panel.left;
            break;
        default:
            room.bottom = panel.top;
            break;
        }
    }
    if (g_production_panel && g_panels_shown & 0x20) {
        RECT panel = g_production_panel->screen_place;
        int down = g_game_state < GAME_NONE && (g_panels_shown & 3) >= 2;   // above or below, not beside
        int side = ~g_panels_shown & 4;
        if (!down)
            side |= 8;
        switch (side) {
        case 0:
            room.top = panel.bottom;
            break;
        case 4:
            room.bottom = panel.top;
            break;
        case 8:
            room.left = panel.right;
            break;
        case 12:
            room.right = panel.left;
            break;
        }
    }
    place->x = (room.right - room.left - width) / 2 + room.left;
    place->y = (room.bottom - room.top - height) / 2 + room.top;
}

// --- what an object can build -----------------------------------------------

extern "C" WORD DAT_00746684[8];        // the eight commands after the buildings,
extern "C" int DAT_00746694[8];         // and whether each has a price

// A command's name, and what it costs the object, by its place among those
// it has
void Class_00734550::FUN_004f72a0(int index, WideText *name, WideText *cost)
{
    int item, n = -1;
    for (item = 0; item < 8; item++) {
        if (field_278 & 1 << item)
            n++;
        if (n == index)
            break;
    }
    if (item < 8) {
        SelectionCommandArray *commands = g_interface->FUN_0048de70();
        int command = commands->FUN_00477e00(DAT_00746684[item]);
        if (command != -1)
            name->ref(&commands->elements[command].command_name);
        else
            empty_text(*name);
        if (DAT_00746694[item] && DAT_00780ecc) {
            int price = ((BuilderVehicle *)DAT_00780ecc)->FUN_004473e0(DAT_00746684[item]);
            if (price > 0) {
                format_wide(cost, L"%d", price);
                return;
            }
        }
    } else
        empty_text(*name);
    empty_text(*cost);
}
