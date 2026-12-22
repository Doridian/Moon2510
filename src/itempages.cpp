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

extern "C" unsigned DAT_00752078;       // which panels are shown and where, by bit
extern "C" int DAT_00745420;            // the game's state (src/natives_player.cpp)
extern "C" int DAT_00a3d238;            // the screen's width
extern "C" int DAT_00a3d23c;            // and height
extern "C" Class_0072c744 *DAT_00780ed4;    // the building whose production is shown
extern "C" Class_0073d150 *DAT_00780ecc;    // or the object that builds
extern "C" int __stdcall FUN_004e16a0(LSType_00715ff0 *text, int width, Class_0073c898 *look, int a,
                                      int b);   // a text cut to a width (src/selection.cpp)
extern "C" void __cdecl FUN_00408c50(LSType_00715ff0 *out, const WCHAR *format, ...);

extern "C" float DAT_00a3d2e0;          // the interface's scale
extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one

static __forceinline Class_0073b5e8 *new_bar()
{
    Class_0073b5e8 *bar = (Class_0073b5e8 *)FUN_006f32e0(sizeof *bar);
    return bar ? bar->FUN_00630960() : 0;
}

// --- the pages of items -----------------------------------------------------

// Made as a page of the tabs, its name the long or the short one by the
// tabs' shape; the page they showed has its tips turned off
int Class_00733da8::FUN_004e5550(Class_0073b520 *tabs, int index, LSType_00715ff0 *name,
                                 LSType_00715ff0 *name_short)
{
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(DAT_00781138, DAT_0078113c, 1, FUN_004e5760)
    tabs->FUN_00667850(&rect);
    FUN_0063a510(0x10000001, &rect, 0);
    if (rect.right - rect.left > rect.bottom - rect.top)
        DAT_00781138.ref(name);
    else
        DAT_00781138.ref(name_short);
    if (tabs->field_90 >= 0) {
        Class_0073b1bc *shown = (Class_0073b1bc *)tabs->field_68.field_4[tabs->field_90];
        if (shown) {
            if (shown->FUN_00404110() == 1) {
                Class_00733ce4 *page = (Class_00733ce4 *)tabs->current();
                page->FUN_004e3320(0);
                page->turn_picture_tip(0);
                page->FUN_004e3910(0);
            } else
                ((Class_00733da8 *)tabs->current())->FUN_004e6260(1, 0);
        }
    }
    if (!tabs->FUN_00639730(index, this, DAT_00781138.field_0->field_c, 0))
        return 0;
    if (outermost() && DAT_00a3d25c && outermost() == DAT_00a3d25c)
        field_98 = 1;
    else if (outermost() && DAT_00a3d258 && outermost() == (Class_0073b1bc *)DAT_00a3d258)
        field_9c = 1;
    return FUN_004e5790(&rect);
}

void Class_00733da8::LS_004ecb90()
{
    CLOSE_TIPS(field_1e4)
}

// The line of an item's tip changed, and what its label shows: the line, or
// its name
void Class_00733da8::FUN_004ec280(int index, LSType_00715ff0 *text)
{
    if (index >= field_d4.field_8 || index >= field_c0.field_8)
        return;
    field_d4.field_4[index].ref(text);
    if (index < field_238 || index >= field_228 + field_238 ||
        index - field_238 >= field_194.field_8)
        return;
    if (FUN_0071f1df_s42() && index >= field_e8.field_8)
        return;
    if (FUN_0071f1df_s45() && index >= field_fc.field_8)
        return;
    if (FUN_0071f1df_s65() && index < field_d4.field_8 &&
        field_d4.field_4[index].field_0->field_8) {
        START_STATIC(DAT_007810c4, DAT_007810c8, 1, FUN_004ec650)
        DAT_007810c4.ref(&field_d4.field_4[index]);
        FUN_004e16a0(&DAT_007810c4, field_240, DAT_00a3d2ec[52], -1, 1);
        if (index - field_238 < field_1a8.field_8 && field_1a8.field_4[index - field_238])
            field_1a8.field_4[index - field_238]->FUN_0062b8c0(&DAT_007810c4);
    } else if (DAT_00781450 && FUN_0071f1df()) {
        if (FUN_0071f1df_s65() && index - field_238 < field_1a8.field_8 &&
            field_1a8.field_4[index - field_238]) {
            START_STATIC(DAT_007810bc, DAT_007810c8, 4, FUN_004ec5f0)
            field_1a8.field_4[index - field_238]->FUN_0062b830(&DAT_007810bc);
            if (DAT_007810bc.field_0->field_8) {
                LSType_00715ff0 empty;
                empty.init();
                field_1a8.field_4[index - field_238]->FUN_0062b8c0(&empty);
                empty.release();
            }
        }
    } else {
        START_STATIC(DAT_007810c0, DAT_007810c8, 2, FUN_004ec620)
        DAT_007810c0.ref(&field_c0.field_4[index]);
        FUN_004e16a0(&DAT_007810c0, field_240, DAT_00a3d2ec[52], -1, 0);
        if (index - field_238 < field_1a8.field_8 && field_1a8.field_4[index - field_238])
            field_1a8.field_4[index - field_238]->FUN_0062b8c0(&DAT_007810c0);
    }
}

// A bar of an item being made, and its texts beside it: made again narrower
// than they were, 3/5 of the width for the second and what's left for the third
void Class_00733da8::FUN_004eccd0(int index, int whole, int left)
{
    FUN_004ed0d0();
    int first = field_238;
    field_14c = index;
    field_150 = whole;
    field_154 = left;
    if (index < first || index >= field_228 + first)
        return;
    field_224 = index - first;
    int height = DAT_00a3d2ec[17]->field_c;
    RECT rect = { 0, 0, 0, 0 };
    RECT bar = { 0, 0, 0, 0 };
    field_194.field_4[field_224]->FUN_00667850(&rect);
    bar.left = rect.left - (int)(DAT_00a3d2e0 * -2.0f);
    int edge = (int)(DAT_00a3d2e0 * 2.0f);
    bar.right = rect.right - edge;
    bar.bottom = rect.bottom - edge;
    bar.top = bar.bottom - height;
    field_220 = new_bar();
    field_220->FUN_00630a10(0x90800000, &bar, field_194.field_4[field_224]->field_84, 0x6012, 0);
    field_220->FUN_00630c60(0, field_150);
    field_220->FUN_00630d40(field_154);
    SIZE size = LS_00678500(L" ", 0, DAT_00a3d2ec[52]->found_font_first(0), -1, 0);
    if (FUN_0071f1df_s42() && !(DAT_00781450 && FUN_0071f1df_s43())) {
        field_1bc.field_4[field_224]->FUN_0062b190();
        RECT line = rect;
        line.right = (rect.right - rect.left) * 3 / 5 + rect.left;
        int step = (int)(DAT_00a3d2e0 * -2.0f);
        line.left -= step;
        line.bottom += step - DAT_00a3d2ec[17]->field_c;
        line.top = line.bottom - (int)(DAT_00a3d2e0 * 2.0f) - size.cy;
        Class_0073b310 *label = new_label();
        label->FUN_0062baf0(field_e8.field_4[field_238 + field_224].field_0->field_c, 0x90000000,
                            &line, field_194.field_4[field_224]->field_84, field_224 + 0x6300,
                            DAT_00a3d2ec[52]);
        field_1bc.field_4[field_224] = label;
    }
    if (FUN_0071f1df_s45() && !(DAT_00781450 && FUN_0071f1df_s46())) {
        field_1d0.field_4[field_224]->FUN_0062b190();
        RECT line = rect;
        line.left = (rect.right - rect.left) * 3 / 5 + rect.left;
        edge = (int)(DAT_00a3d2e0 * 2.0f);
        line.right -= edge;
        line.bottom += (int)(DAT_00a3d2e0 * -2.0f) - DAT_00a3d2ec[17]->field_c;
        line.top = line.bottom - edge - size.cy;
        Class_0073b310 *label = new_label();
        label->FUN_0062baf0(field_fc.field_4[field_238 + field_224].field_0->field_c, 0x90000002,
                            &line, field_194.field_4[field_224]->field_84, field_224 + 0x6380,
                            DAT_00a3d2ec[52]);
        field_1d0.field_4[field_224] = label;
    }
}

// The bar closed, and its texts as wide as the others'
void Class_00733da8::FUN_004ed0d0()
{
    if (!field_220) {
        field_14c = -1;
        return;
    }
    field_220->FUN_0062b190();
    field_220 = 0;
    RECT rect = { 0, 0, 0, 0 };
    field_194.field_4[field_224]->FUN_00667850(&rect);
    SIZE size = LS_00678500(L" ", 0, DAT_00a3d2ec[52]->found_font_first(0), -1, 0);
    if (FUN_0071f1df_s42() && !(DAT_00781450 && FUN_0071f1df_s43())) {
        field_1bc.field_4[field_224]->FUN_0062b190();
        RECT line = rect;
        line.right = (rect.right - rect.left) * 3 / 5 + rect.left;
        line.left += (int)(DAT_00a3d2e0 * 2.0f);
        line.top = line.bottom - (int)(DAT_00a3d2e0 * 2.0f) - size.cy;
        Class_0073b310 *label = new_label();
        label->FUN_0062baf0(field_e8.field_4[field_238 + field_224].field_0->field_c, 0x90000000,
                            &line, field_194.field_4[field_224]->field_84, field_224 + 0x6300,
                            DAT_00a3d2ec[52]);
        field_1bc.field_4[field_224] = label;
    }
    if (FUN_0071f1df_s45() && !(DAT_00781450 && FUN_0071f1df_s46())) {
        field_1d0.field_4[field_224]->FUN_0062b190();
        RECT line = rect;
        line.left = (rect.right - rect.left) * 3 / 5 + rect.left;
        int edge = (int)(DAT_00a3d2e0 * 2.0f);
        line.right -= edge;
        line.top = line.bottom - edge - size.cy;
        Class_0073b310 *label = new_label();
        label->FUN_0062baf0(field_fc.field_4[field_238 + field_224].field_0->field_c, 0x90000002,
                            &line, field_194.field_4[field_224]->field_84, field_224 + 0x6380,
                            DAT_00a3d2ec[52]);
        field_1d0.field_4[field_224] = label;
    }
    field_224 = -1;
    field_14c = -1;
}

void Class_00733da8::LS_004ed8e0()
{
    forget_meshes();
}

// Its messages (Windows' numbers): a button (0): the arrows (0x6010 back,
// 0x6011 forward; with Shift by all it shows) and the items (from 0x6200);
// a double click (0x203) and the right button let go (0x205) over an item
int Class_00733da8::FUN_004e5c90(unsigned message, unsigned id, unsigned position)
{
    int i, count;
    switch (message) {
    case 2:
        return 1;
    case 0:
        switch (id) {
        case 0x6010: {
            int page = (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80);
            if (field_238) {
                if (page) {
                    if (field_238 > field_228)
                        field_238 -= field_228;
                    else
                        field_238 = 0;
                } else
                    field_238--;
                FUN_004e6bb0();
            }
            FUN_004e6720();
            return 1;
        }
        case 0x6011:
            FUN_004e6a60((DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80));
            return 1;
        }
        if (id < 0x6200 || (short)id >= field_228 + 0x6200)
            return 0;
        if (FUN_0071f1df_s49()) {
            if (FUN_0071f1df_s50()) {
                int &pressed = field_110.field_4[field_238 + id - 0x6200];
                pressed = !pressed;
            } else if ((int)(id - 0x6200) < field_194.field_8)
                field_194.field_4[id - 0x6200]->FUN_0062d470(
                    field_110.field_4[field_238 + id - 0x6200]);
        }
        FUN_0071f1df_s52(field_238 + id - 0x6200, 0);
        return 1;
    case 0x203:
        count = field_194.field_8;
        for (i = 0; i < count; i++) {
            POINT point = { LOWORD(position), HIWORD(position) };
            if (PtInRect(&field_194.field_4[i]->field_20, point)) {
                FUN_0071f1df_s52(field_238 + i, 1);
                return 1;
            }
        }
        return 0;
    case 0x205:
        if (!field_250) {
            count = field_194.field_8;
            for (i = 0; i < count; i++) {
                POINT point = { LOWORD(position), HIWORD(position) };
                if (PtInRect(&field_194.field_4[i]->field_20, point)) {
                    if (FUN_0071f1df_s53(field_238 + i))
                        return 1;
                    break;
                }
            }
            if (FUN_0071f1df_s51() && DAT_007465b4 && outermost()) {
                POINT point = { LOWORD(position), HIWORD(position) };
                if (PtInRect(&outermost()->FUN_006676d0(), point)) {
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
static __forceinline void insert_before(Class_0072bcd4 *list, int index, Class_0073d150 *object)
{
    insert_at(list, index, object);
}

extern "C" void __stdcall FUN_004ef920(Class_0072bcd4 *buildings)
{
    Class_0072bcd4 *&own = *DAT_00767a68->FUN_0047e0a0()->FUN_004cb610();
    Class_0072c744 *held = 0;
    int i;
    if (buildings->field_8 > 0) {
        Class_0073d150 **gone = buildings->field_4;
        for (int count = buildings->field_8; count; count--, gone++)
            FUN_00497010(gone);
        buildings->field_8 = 0;
    }
    i = -1;
    while (List<ByDestructor>::next_live(own, i)) {
        Class_0072c744 *old = held;
        held = (Class_0072c744 *)own->field_4[i];
        if (held)
            held->field_8++;
        if (old)
            old->give_up();
        int place, count = buildings->field_8;
        for (place = 0; place < count; place++)
            if (held->field_c < ((Class_0072c744 *)buildings->field_4[place])->field_c) {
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

void Class_007343b0::LS_004f4990()
{
    CLOSE_TIPS(field_98)
}

extern "C" int __stdcall FUN_00654860(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall LS_00635430(Class_0073b1bc *window, unsigned message, int id, int param);

// The panel's messages (Windows' numbers): made (1), let go of (2), drawn
// again as the options have changed (0x14), and its tabs' page chosen
// (-0x228); the rest goes to the page shown
extern "C" int __stdcall FUN_004f28d0(Class_007343b0 *panel, unsigned message, int id, int param)
{
    if (FUN_00654860(panel, message, id, param))
        return 1;
    int i;
    Class_00733da8 *page;
    switch (message) {
    case 1:
        panel->field_90 = 0;
        panel->FUN_004f3040();
        panel->field_ac = DAT_0074657c;
        return 1;
    case 2:
        if (panel->field_94)
            for (i = 0; (page = (Class_00733da8 *)panel->field_94->page(i)) != 0; i++)
                page->FUN_004e5c90(2, id, param);
        clear(DAT_00780ed4, 0);
        clear(DAT_00780ecc, 0);
        return 1;
    case 0x14:
        if (!panel->field_90) {
            if (panel->field_94) {
                panel->field_94->FUN_0062b190();
                panel->field_94 = 0;
            }
            panel->LS_004f4990();
        } else if (panel->field_94) {
            for (i = 0; (page = (Class_00733da8 *)panel->field_94->page(i)) != 0; i++) {
                if (!DAT_00781450)
                    continue;
                int shown;
                if (page->field_98)
                    shown = DAT_00752078 & 0x10;
                else if (page->field_9c)
                    shown = DAT_00752078 & 0x20;
                else
                    continue;
                if (shown)
                    page->FUN_004ed490();
                else
                    page->LS_004ecb90();
            }
        }
        panel->FUN_004f4270();
        if (!(DAT_00752078 & 0x20) && DAT_00a3d2c4 == panel)
            set_window(DAT_00a3d2c4, (Class_0073c8d0 *)0);
        return 1;
    case -0x228:
        if (panel->field_94)
            for (i = 0; (page = (Class_00733da8 *)panel->field_94->page(i)) != 0; i++)
                page->FUN_004e6260(panel->field_94->current() == page, i == param);
        return 1;
    }
    if (FUN_004902e0())
        return 1;
    if (panel->field_94 && panel->field_94->current() && panel->field_90 &&
        ((Class_00733da8 *)panel->field_94->current())->FUN_004e5c90(message, id, param))
        return 1;
    return LS_00635430(panel, message, id, param);
}

// Where the panel is for an object kept: the page shown, and the first item
// each page shows
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;

static __forceinline int place_of(Class_0073d150 *object)
{
    for (int i = 0, count = DAT_00780ee0.field_8; i < count; i++)
        if (DAT_00780ee0.field_4[i].field_0 == object)
            return i;
    return -1;
}

static __forceinline void set_place(Type_00780ee4 &place, const Type_00780ee4 &from)
{
    Class_0073d150 *old = place.field_0;
    place.field_0 = from.field_0;
    if (place.field_0)
        place.field_0->field_8++;
    if (old)
        old->give_up();
    place.field_4 = from.field_4;
    int count = from.field_8.field_8;
    ((Words *)&place.field_8)->FUN_006c5cd0(count, -1, 1);
    int *to = place.field_8.field_4;
    for (const int *item = from.field_8.field_4; count; count--)
        *to++ = *item++;
}

void Class_007343b0::FUN_004f35f0(Class_0073d150 *object)
{
    if (!field_94)
        return;
    int shown = field_94->field_90;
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
            object->field_8++;
        int index = DAT_00780ee0.field_8;
        if (index >= DAT_00780ee0.field_8)
            ((Class_00734390 *)&DAT_00780ee0)->FUN_00524d20(index + 1, -1, 1);
        set_place(DAT_00780ee0.field_4[index], kept);
        place = DAT_00780ee0.field_8 - 1;
        kept.destroy();
    }
    DAT_00780ee0.field_4[place].field_4 = shown;
    DAT_00780ee0.field_4[place].field_8.clear();
    Class_00733da8 *page;
    for (int i = 0; (page = (Class_00733da8 *)field_94->page(i)) != 0; i++) {
        int first = page->field_238;
        int index = DAT_00780ee0.field_4[place].field_8.field_8;
        DAT_00780ee0.field_4[place].field_8.set_size(index + 1);
        DAT_00780ee0.field_4[place].field_8.field_4[index] = first;
    }
}

static __forceinline Class_00734448 *new_page()
{
    Class_00734448 *page = (Class_00734448 *)FUN_006f32e0(sizeof *page);
    return page ? page->construct() : 0;
}

// Shows what a building makes: its pages by what sort of building it is
void Class_007343b0::FUN_004f3a70(Class_0073d150 *object)
{
    if (field_94) {
        field_94->FUN_0062b190();
        field_94 = 0;
    }
    LS_004f4990();
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_006f32e0(sizeof *tabs);
    field_94 = tabs ? tabs->FUN_00639410() : 0;
    field_94->FUN_00639560(0x90000000, &FUN_006676d0(), this, 0x6014, 0);
    Class_0072c744 *old = DAT_00780ed4;
    DAT_00780ed4 = (Class_0072c744 *)object;
    if (object)
        object->field_8++;
    if (old)
        old->give_up();
    int kind = DAT_00780ed4->values()->field_7c;
    if (kind == 7) {
        Class_00734448 *page = new_page();
        page->FUN_004f4d60(field_94, 0, 2);
        if (page)
            page->FUN_00462c20();
    } else {
        Class_00734448 *first = new_page();
        Class_00734448 *second;
        if (kind == 0x21) {
            first->FUN_004f4d60(field_94, 0, 0x10);
            second = new_page();
            second->FUN_004f4d60(field_94, 1, 0x20);
        } else {
            first->FUN_004f4d60(field_94, 0, 1);
            second = new_page();
            second->FUN_004f4d60(field_94, 1, 4);
        }
        if (second)
            second->FUN_00462c20();
        if (first)
            first->FUN_00462c20();
    }
    FUN_004f3900(DAT_00780ed4);
    FUN_004f4270();
}

// Its pages' tips made again, if the options have them and the tabs are
// wider than they're tall
void Class_007343b0::FUN_004f4270()
{
    CLOSE_TIPS_CALLED(field_98)
    if (!(DAT_00752078 & 0x20) || !field_94 || !DAT_0074657c)
        return;
    RECT rect = FUN_006676d0();
    RECT again = FUN_006676d0();
    if (again.right - again.left >= rect.bottom - rect.top)
        return;
    rect.left = rect.top = rect.right = rect.bottom = 0;
    START_STATIC(DAT_00780ec4, DAT_00780ec8, 1, FUN_004f4ac0)
    Class_0073b1bc *page;
    for (int i = 0; (page = field_94->page(i)) != 0; i++) {
        LSType_00715ff0 text;
        const char *key;
        if (page->FUN_00404110() == 8) {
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
            HeldWindow label((Class_0073c8d0 *)field_94->field_7c.field_4[i]);
            rect = label.field_0->field_20;
        }
        Class_0073c668 *tip = new_tip();
        tip->FUN_0063a850(DAT_00780ec4.field_0->field_c, &rect, 1, 0, 0, 0);
        if (DAT_00781454)
            tip->FUN_0063ac10(0);
        ADD_TIP(field_98, tip)
    }
}

// Whether there's something of a sort for an object to build: a command it
// can be given, for sort 2, or a building of its player's race
extern "C" int __stdcall LS_004f40d0(Class_0072b6fc *object, int sort)
{
    if (sort == 2 && object &&
        (object->LS_00478fe0_s396(0x27) || object->LS_00478fe0_s396(0x28) ||
         object->LS_00478fe0_s396(0x26) || object->LS_00478fe0_s396(0x25) ||
         object->LS_00478fe0_s396(0x23) || object->LS_00478fe0_s396(0x22) ||
         object->LS_00478fe0_s396(0x21)))
        return 1;
    int race = DAT_00767a68->FUN_0047e0a0()->field_8->field_2c;
    for (int i = 0; i < DAT_00767ac0.field_4.field_8; i++) {
        int id = i << 16;
        if (DAT_00767ac0.field_4.field_4[id >> 16].field_8 == 4 &&
            DAT_00767ac0.field_4.field_4[id >> 16].field_4 == race &&
            values_of(id)[33].word == (unsigned)sort)
            return 1;
    }
    return 0;
}

// Made, as a page of the tabs: for what's made on land (1), on water (2), in
// the air (4), for the military (0x10) or the civilians (0x20)
#define NAMES(long_, bit, long_destroyed, long_key, short_, bit_2, short_destroyed, short_key, guard) \
    START_STATIC(long_, guard, bit, long_destroyed)                            \
    START_STATIC(short_, guard, bit_2, short_destroyed)                        \
    if (!long_.field_0->field_8) {                                             \
        look_up_text(&long_, long_key);                                        \
        look_up_text(&short_, short_key);                                      \
    }                                                                          \
    name.ref(&long_);                                                          \
    name_short.ref(&short_);

int Class_00734448::FUN_004f4d60(Class_0073b520 *tabs, int index, int sort)
{
    LSType_00715ff0 name;
    LSType_00715ff0 name_short;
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
    if (!DAT_00780ed4)
        return;
    Class_00732cc0 *record = DAT_00780ed4->FUN_0042ec60(id);
    if (!record)
        return;
    START_STATIC(DAT_00780e64, DAT_00780e68, 1, FUN_004f6570)
    DAT_00780e64.ref(&record->field_4c);
    if (group != -1) {
        START_STATIC(DAT_00780e60, DAT_00780e68, 2, FUN_004f6540)
        START_STATIC(DAT_00780e5c, DAT_00780e68, 4, FUN_004f6510)
        look_up_once(DAT_00780e60, "translateNewUnitGroupFormat");
        FUN_00408c50(&DAT_00780e5c, DAT_00780e60.field_0->field_c, group + 1);
        DAT_00780e64.append(L'\n');
        DAT_00780e64.append(DAT_00780e5c.field_0->field_c);
    }
    FUN_004eb8f0(index, &DAT_00780e64);
}

// --- the screen -------------------------------------------------------------

// Where something of a size goes to be in the middle of what the panels
// leave of the screen
extern "C" void __stdcall FUN_004f7600(int width, int height, POINT *place)
{
    Type_0041dee0 screen;
    screen.FUN_0041dee0(0, 0, DAT_00a3d238, DAT_00a3d23c);
    RECT room = screen;
    if (DAT_00a3d254) {
        RECT panel = DAT_00a3d254->field_20;
        if (DAT_00752078 & 8)
            room.bottom = panel.top;
        else
            room.top = panel.bottom;
    }
    if (DAT_00a3d25c && DAT_00752078 & 0x10) {
        RECT panel = DAT_00a3d25c->field_20;
        switch (DAT_00752078 & 3) {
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
    if (DAT_00a3d258 && DAT_00752078 & 0x20) {
        RECT panel = DAT_00a3d258->field_20;
        int down = DAT_00745420 < 4 && (DAT_00752078 & 3) >= 2;     // above or below, not beside
        int side = ~DAT_00752078 & 4;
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
void Class_00734550::FUN_004f72a0(int index, LSType_00715ff0 *name, LSType_00715ff0 *cost)
{
    int item, n = -1;
    for (item = 0; item < 8; item++) {
        if (field_278 & 1 << item)
            n++;
        if (n == index)
            break;
    }
    if (item < 8) {
        Class_00731024 *commands = DAT_00767a68->FUN_0048de70();
        int command = commands->FUN_00477e00(DAT_00746684[item]);
        if (command != -1)
            name->ref(&commands->field_4[command].field_14);
        else
            empty_text(*name);
        if (DAT_00746694[item] && DAT_00780ecc) {
            int price = ((Class_0072d2e4 *)DAT_00780ecc)->FUN_004473e0(DAT_00746684[item]);
            if (price > 0) {
                FUN_00408c50(cost, L"%d", price);
                return;
            }
        }
    } else
        empty_text(*name);
    empty_text(*cost);
}
