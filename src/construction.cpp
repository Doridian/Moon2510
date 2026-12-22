// The insides of the dialog that builds, changes and makes units
// (src/dialog.h's Class_00734658; its smallest functions are in
// src/gamedialogs.cpp): its two rows of buttons, parts and models, that
// scroll, and what's chosen in them.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unit.h"
#include "unitbase.h"

extern "C" Class_0073d150 *const DAT_00733cb0;  // 0, in .rdata
extern "C" float DAT_00a3d2e0;          // the screen's width in 640ths
extern "C" int DAT_00a3d238;            // the screen's width, where the dialogs go
extern "C" int DAT_00a3d23c;            // and its height
extern "C" unsigned DAT_00a3ea10;
extern "C" int DAT_00781454;
extern "C" const char DAT_00759e7c[];   // ""

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" int FUN_004913a0();
extern "C" int FUN_004913e0();
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int __stdcall FUN_004f83d0(Class_0073b1bc *dialog, unsigned message, int a, int b);

// What it changes, kept while it's open
extern "C" Class_00730aec *DAT_00780e0c;
extern "C" BYTE DAT_00780c7c;

// A distance, near enough: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

static __forceinline int is_in(const RECT *rect, int x, int y)
{
    POINT at;
    at.x = x;
    at.y = y;
    return PtInRect(rect, at);
}

static __forceinline void SetRect_(RECT *rect, int left, int top, int right, int bottom)
{
    rect->left = left;
    rect->top = top;
    rect->right = right;
    rect->bottom = bottom;
}

int Class_00734658::FUN_004f8210(int made, Class_00730aec *building)
{
    RECT place = {0, 0, 0, 0};
    if (!(DAT_00a3ea10 & 4) && !FUN_0040b030() && (made == 0 ? FUN_004913a0() : FUN_004913e0())) {
        FUN_00652db0(1);
        field_70 = 1;
    } else
        field_70 = 0;
    field_68 = made;
    Class_00730aec *old = DAT_00780e0c;
    DAT_00780e0c = building;
    if (building)
        building->field_8++;
    release(old);
    if (DAT_00780df8.field_8 > 0) {
        Class_0073d150 **element = DAT_00780df8.field_4;
        for (int n = DAT_00780df8.field_8; n--; element++) {
            if (*element)
                (*element)->give_up();
        }
        DAT_00780df8.field_8 = 0;
    }
    SetRect_(&place, 0, 0, DAT_00a3d238, DAT_00a3d23c);
    int border = DAT_00a3d2ec[0]->field_8;
    int width = size_of(border) / 2;
    int height = size_of(border) / 2;
    place.left += width;
    place.top += height;
    place.right -= width;
    place.bottom -= height;
    DAT_00781454 = 1;
    FUN_0050a480(0);
    FUN_00626f20(0x10000001, &place, 0);
    FUN_00629420(FUN_004f83d0, 0, 1, 1);
    FUN_004fb020();
    return 1;
}

// --- dragged ---------------------------------------------------------------------

int Class_00734658::FUN_004f93c0(int x, int y, unsigned keys)
{
    if (is_in(&field_264, x, y))
        return FUN_004f94c0(x, y, keys, 1);
    if (field_68 == 1 && is_in(&field_274, x, y))
        return FUN_004f94c0(x, y, keys, 0);
    if (field_68 == 0 && field_288 && field_288->current()) {
        if (is_in(&field_288->FUN_006676d0(), x, y))
            return field_288->current()->FUN_00667c90(x, y, keys);
    }
    return FUN_0062a9f0(x, y, keys);
}

int Class_00734658::FUN_004f94c0(int x, int y, unsigned keys, int parts)
{
    if (keys & 2) {
        if (!field_3c0) {
            field_3c0 = 1;
            field_3c8 = x;
            field_3cc = y;
        } else if (!field_3c4) {
            if (distance(size_of(field_3c8 - x), size_of(field_3cc - y))
                >= (int)(DAT_00a3d2e0 * 5.0f))
                field_3c4 = 1;
        }
        if (field_3c4 && size_of(x - field_3c8) >= field_240 / 2) {
            if (x < field_3c8) {
                if (parts)
                    FUN_004fec10(0);
                else
                    FUN_004fe720(0);
            } else {
                if (parts)
                    FUN_004feb90(0);
                else
                    FUN_004fe4f0(0);
            }
            field_3c8 = x;
            field_3cc = y;
        }
        return 1;
    }
    field_3c0 = 0;
    field_3c4 = 0;
    return 0;
}

// --- a unit or building changed --------------------------------------------------

void Class_00734658::FUN_004f9c80(Class_00730aec *object, int what)
{
    if (object && (object->FUN_00404110() & 0x10101) == 0x10101 && field_68 == 1) {
        if ((object->FUN_00404110() & 0x10101) == 0x10101) {
            FUN_00500970(object);
            if (field_6c == 1) {
                if (DAT_00780e0c == object) {
                    int model = place_of(DAT_00780e18, object);
                    if (model != -1) {
                        FUN_004fe970(model);
                        FUN_004ff070(model - field_238, 0, 1);
                    } else {
                        field_168 = -1;
                        FUN_00502ef0(object);
                    }
                } else {
                    int count = DAT_00780df8.field_8;
                    int i;
                    for (i = 0; i < count; i++) {
                        if (object == DAT_00780df8.field_4[i])
                            break;
                    }
                    if (i < count)
                        FUN_00508bb0(1, FUN_00509890());
                }
            }
        }
    }
}

int Class_00734658::FUN_00503530(Class_00730aec *a, Class_00730aec *b)
{
    if (!a || !b || a->field_c != b->field_c)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (a->FUN_005463a0(i) && !b->FUN_005463a0(i))
            return 0;
        if (!a->FUN_005463a0(i) && b->FUN_005463a0(i))
            return 0;
        if (a->FUN_005463a0(i) && b->FUN_005463a0(i)) {
            unsigned kind = a->FUN_005463a0(i)->field_c;
            if ((kind ^ b->FUN_005463a0(i)->field_c) & 0xffff0000)
                return 0;
            if (a->FUN_005463a0(i)->FUN_005463a0(0) && !b->FUN_005463a0(i)->FUN_005463a0(0))
                return 0;
            if (!a->FUN_005463a0(i)->FUN_005463a0(0) && b->FUN_005463a0(i)->FUN_005463a0(0))
                return 0;
            if (a->FUN_005463a0(i)->FUN_005463a0(0) && b->FUN_005463a0(i)->FUN_005463a0(0)) {
                kind = a->FUN_005463a0(i)->FUN_005463a0(0)->field_c;
                if ((kind ^ b->FUN_005463a0(i)->FUN_005463a0(0)->field_c) & 0xffff0000)
                    return 0;
            }
        }
    }
    return 1;
}

void Class_00734658::FUN_005036c0(Class_00730aec *object)
{
    if (!object)
        return;
    if (DAT_00780df8.field_8 > 0) {
        Class_0073d150 **element = DAT_00780df8.field_4;
        for (int n = DAT_00780df8.field_8; n--; element++)
            FUN_00497010(element);
        DAT_00780df8.field_8 = 0;
    }
    for (int i = 0; i < DAT_00780e18.field_8; i++) {
        Class_00730aec *other = (Class_00730aec *)DAT_00780e18.field_4[i];
        if (other == object || !FUN_00503530(object, other))
            continue;
        Class_0073d150 *added = DAT_00780e18.field_4[i];
        int index = DAT_00780df8.field_8;
        if (index >= DAT_00780df8.field_8)
            DAT_00780df8.FUN_0056cee0(index + 1, -1, 1);
        Class_0073d150 *&slot = DAT_00780df8.field_4[index];
        Class_0073d150 *old = slot;
        slot = added;
        if (added)
            added->field_8++;
        release(old);
        if (i >= field_238 && i < field_24c + field_238 && i - field_238 < field_320.field_8)
            field_320.field_4[i - field_238]->FUN_0062d470(1);
    }
}

// --- the models ------------------------------------------------------------------

void Class_00734658::FUN_004fe4f0(int page)
{
    if (field_238) {
        if (page) {
            if (field_238 > field_24c)
                field_238 -= field_24c;
            else
                field_238 = 0;
        } else
            field_238--;
        FUN_005058d0(field_238);
        press_models();
    }
    model_buttons();
}

void Class_00734658::FUN_004fe720(int page)
{
    if (DAT_00780e18.field_8 - field_238 > field_24c) {
        if (page) {
            if (DAT_00780e18.field_8 - field_238 - field_24c <= field_24c) {
                field_238 = DAT_00780e18.field_8 - field_24c;
                if (field_238 < 0)
                    field_238 = 0;
            } else
                field_238 += field_24c;
        } else
            field_238++;
        FUN_005058d0(field_238);
        press_models();
    }
    model_buttons();
}

void Class_00734658::FUN_004fe970(int model)
{
    if (!model_shown(model)) {
        if (model < field_238)
            FUN_005058d0(model);
        else
            FUN_005058d0(model - field_24c + 1);
        press_models();
    }
    model_buttons();
}

void Class_00734658::FUN_004ff070(int button, int same, int keep)
{
    int model = field_238 + button;
    if (field_168 != -1 && model_shown(field_168))
        field_320.field_4[field_168 - field_238]->FUN_0062d470(0);
    press_same(0);
    if (model_shown(model))
        field_320.field_4[model - field_238]->FUN_0062d470(1);
    if (model >= DAT_00780e18.field_8)
        return;
    field_168 = model;
    if (same)
        FUN_005036c0((Class_00730aec *)DAT_00780e18.field_4[model]);
    else if (keep)
        press_same(1);
    else if (DAT_00780df8.field_8 > 0) {
        Class_0073d150 **element = DAT_00780df8.field_4;
        for (int n = DAT_00780df8.field_8; n--; element++) {
            if (*element)
                (*element)->give_up();
        }
        DAT_00780df8.field_8 = 0;
    }
    FUN_00502ef0((Class_00730aec *)DAT_00780e18.field_4[field_168]);
}

void Class_00734658::FUN_005076a0()
{
    int i, count;
    count = field_348.field_8;
    for (i = 0; i < count; i++)
        field_348.field_4[i]->FUN_0062b190();
    if (field_348.field_8 > 0)
        field_348.field_8 = 0;
    count = field_35c.field_8;
    for (i = 0; i < count; i++)
        field_35c.field_4[i]->FUN_0062b190();
    if (field_35c.field_8 > 0)
        field_35c.field_8 = 0;
    count = field_370.field_8;
    for (i = 0; i < count; i++)
        field_370.field_4[i]->FUN_0062b190();
    if (field_370.field_8 > 0)
        field_370.field_8 = 0;
    count = field_384.field_8;
    for (i = 0; i < count; i++)
        field_384.field_4[i]->FUN_0062b190();
    if (field_384.field_8 > 0)
        field_384.field_8 = 0;
    count = field_398.field_8;
    for (i = 0; i < count; i++)
        field_398.field_4[i]->FUN_0062b190();
    if (field_398.field_8 > 0)
        field_398.field_8 = 0;
    count = field_3ac.field_8;
    for (i = 0; i < count; i++)
        field_3ac.field_4[i]->FUN_0062b190();
    if (field_3ac.field_8 > 0)
        field_3ac.field_8 = 0;
    count = field_334.field_8;
    for (i = 0; i < count; i++) {
        if (field_334.field_4[i] && field_334.field_4[i]->FUN_00546c50_s3())
            field_334.field_4[i]->FUN_0063aa60();
        Class_0073c668 *none = *(Class_0073c668 *const *)&DAT_00733cb0;
        set_window(field_334.field_4[i], none);
    }
    if (field_334.field_8 > 0) {
        Class_0073c668 **tip = field_334.field_4;
        for (int n = field_334.field_8; n--; tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        field_334.field_8 = 0;
    }
    field_320.close_all();
    set_button(0x6037, 0);
    set_button(0x6038, 0);
}

// --- the parts -------------------------------------------------------------------

void Class_00734658::FUN_004feb90(int page)
{
    if (field_23c) {
        if (page) {
            if (field_23c > field_250)
                field_23c -= field_250;
            else
                field_23c = 0;
        } else
            field_23c--;
        FUN_00505db0(field_23c);
        press_chosen();
    }
    FUN_00509400();
}

void Class_00734658::FUN_004fec10(int page)
{
    if (field_1f8.field_8 > field_250 * 2) {
        int count = columns();
        if (count - field_23c > field_250) {
            if (page) {
                count -= field_250;
                if (count - field_23c <= field_250) {
                    field_23c = count;
                    if (field_23c < 0)
                        field_23c = 0;
                } else
                    field_23c += field_250;
            } else
                field_23c++;
            FUN_00505db0(field_23c);
            press_chosen();
        }
    }
    FUN_00509400();
}

void Class_00734658::FUN_004fecd0(int part)
{
    if (FUN_00506630(part) == -1) {
        int count = columns();
        if (part < count) {
            if (part < field_23c)
                FUN_00505db0(part);
            else
                FUN_00505db0(part - field_250 + 1);
        } else {
            if (part - count < field_23c)
                FUN_00505db0(part - count);
            else
                FUN_00505db0(part - field_250 - count + 1);
        }
        press_chosen();
    }
    FUN_00509400();
}

void Class_00734658::FUN_004fed70(int button, int next)
{
    if (field_170 != -1) {
        int old = FUN_00506630(field_170);
        if (old != -1)
            field_2d0.field_4[old]->FUN_0062d470(0);
    }
    if (button >= field_2d0.field_8)
        return;
    field_2d0.field_4[button]->FUN_0062d470(1);
    int part;
    if (field_1f8.field_8 <= field_250 * 2)
        part = button;
    else {
        int count = columns();
        if (button < field_250)
            part = field_23c + button;
        else
            part = field_23c - field_250 + count + button;
    }
    if (part != field_170)
        FUN_00501800(part);
    if (next == 1 && field_164 != -1 && field_164 < field_2bc.field_8 - 1
        && field_164 < field_2bc.field_8) {
        field_2bc.field_4[field_164]->FUN_0062d470(0);
        field_2bc.field_4[field_164 + 1]->FUN_0062d470(1);
        field_164++;
        FUN_00505cd0();
    }
}

void Class_00734658::FUN_00505cd0()
{
    if (field_1f8.field_8 > 0)
        field_1f8.field_8 = 0;
    if (field_20c.field_8 > 0)
        field_20c.field_8 = 0;
    if (field_164 != -1) {
        FUN_00509c50(field_174.field_4[field_164]);
        field_170 = FUN_0050a340(field_174.field_4[field_164]);
        if (field_170 != -1) {
            field_23c = 0;
            int button = FUN_00506630(field_170);
            if (button != -1) {
                FUN_00505db0(0);
                field_2d0.field_4[button]->FUN_0062d470(1);
            } else
                FUN_004fecd0(field_170);
            FUN_00509400();
            return;
        }
    } else
        field_170 = -1;
    FUN_00505db0(0);
    FUN_00509400();
}

int Class_00734658::FUN_00506630(int part)
{
    int button = -1;
    if (field_1f8.field_8 <= field_250 * 2)
        return part;
    int count = columns();
    if (part < count) {
        if (part >= field_23c && part < field_23c + field_250)
            button = part - field_23c;
    } else {
        if (part >= field_23c + count && part < field_23c + field_250 + count)
            button = field_250 - field_23c - count + part;
    }
    return button;
}

void Class_00734658::FUN_00507950()
{
    int i;
    int count = field_2f8.field_8;
    for (i = 0; i < count; i++)
        field_2f8.field_4[i]->FUN_0062b190();
    if (field_2f8.field_8 > 0)
        field_2f8.field_8 = 0;
    count = field_30c.field_8;
    for (i = 0; i < count; i++)
        field_30c.field_4[i]->FUN_0062b190();
    if (field_30c.field_8 > 0)
        field_30c.field_8 = 0;
    count = field_2e4.field_8;
    for (i = 0; i < count; i++) {
        if (field_2e4.field_4[i] && field_2e4.field_4[i]->FUN_00546c50_s3())
            field_2e4.field_4[i]->FUN_0063aa60();
        Class_0073c668 *none = *(Class_0073c668 *const *)&DAT_00733cb0;
        set_window(field_2e4.field_4[i], none);
    }
    if (field_2e4.field_8 > 0) {
        Class_0073c668 **tip = field_2e4.field_4;
        for (int n = field_2e4.field_8; n--; tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        field_2e4.field_8 = 0;
    }
    count = field_2d0.field_8;
    for (i = 0; i < count; i++)
        field_2d0.field_4[i]->FUN_0062b190();
    if (field_2d0.field_8 > 0)
        field_2d0.field_8 = 0;
    set_button(0x6023, 0);
    set_button(0x6024, 0);
}

// --- the cost --------------------------------------------------------------------

STATIC_STRING(DAT_00780c78, FUN_00508d40)
STATIC_STRING(DAT_00780c74, FUN_00508d10)

void Class_00734658::FUN_00508bb0(int shown, int cost)
{
    if (!shown) {
        field_2a0->FUN_0062b3e0(0);
        return;
    }
    field_2a0->FUN_0062b3e0(5);
    START_STATIC(DAT_00780c78, DAT_00780c7c, 1, FUN_00508d40)
    DAT_00780c78.assign(DAT_00759e7c);
    if (cost != -1) {
        START_STATIC(DAT_00780c74, DAT_00780c7c, 2, FUN_00508d10)
        look_up(DAT_00780c74, "translateConstructorCost");
        FUN_00408c50(&DAT_00780c78, DAT_00780c74.field_0->field_c, cost);
    }
    field_2a0->FUN_0062b8c0(&DAT_00780c78);
}

// --- the buttons that scroll -----------------------------------------------------

void Class_00734658::FUN_00509360(int on)
{
    set_button(0x6023, on);
}

void Class_00734658::FUN_005093b0(int on)
{
    set_button(0x6024, on);
}

void Class_00734658::FUN_00509400()
{
    int parts = field_1f8.field_8;
    if (parts <= field_250 * 2) {
        set_button(0x6023, 0);
        FUN_005093b0(0);
        return;
    }
    if (field_23c > 0)
        set_button(0x6023, 1);
    else
        set_button(0x6023, 0);
    int count = parts / 2;
    if (parts % 2)
        count++;
    if (count - field_23c <= field_250)
        set_button(0x6024, 0);
    else
        set_button(0x6024, 1);
}

void Class_00734658::FUN_00509570(int on)
{
    set_button(0x6037, on);
}

void Class_00734658::FUN_005095c0(int on)
{
    set_button(0x6038, on);
}

void Class_00734658::FUN_00509610()
{
    if (DAT_00780e18.field_8 <= field_24c) {
        set_button(0x6037, 0);
        FUN_005095c0(0);
        return;
    }
    if (field_238 > 0)
        set_button(0x6037, 1);
    else
        set_button(0x6037, 0);
    if (DAT_00780e18.field_8 - field_238 <= field_24c)
        set_button(0x6038, 0);
    else
        set_button(0x6038, 1);
}
