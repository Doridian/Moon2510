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
