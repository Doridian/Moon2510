// The insides of the dialog that builds, changes and makes units
// (src/dialog.h's ConstructionDialog; its smallest functions are in
// src/gamedialogs.cpp): its two rows of buttons, parts and models, that
// scroll, and what's chosen in them.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unit.h"
#include "unitbase.h"
#include "port.h"
#include "turnflags.h"
#include "objectkind.h"

static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata
extern "C" float g_screen_scale;        // the screen's width in 640ths
extern "C" int g_screen_width;          // the screen's width, where the dialogs go
extern "C" int g_screen_height;         // and its height
extern "C" unsigned g_turn_flags;
extern "C" int DAT_00781454;

extern "C" int is_paused();             // whether the game is paused
extern "C" int FUN_004913a0();
extern "C" int FUN_004913e0();
extern "C" void __stdcall pause_game(int paused);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int __stdcall FUN_004f83d0(Dialog *dialog, unsigned message, int a, int b);

// What it changes, kept while it's open
extern "C" MapObject *DAT_00780e0c;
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

int ConstructionDialog::FUN_004f8210(int made, MapObject *building)
{
    RECT place = {0, 0, 0, 0};
    if (!(g_turn_flags & TURNS_NETWORK) && !is_paused()
        && (made == 0 ? FUN_004913a0() : FUN_004913e0())) {
        pause_game(1);
        field_98 = 1;
    } else
        field_98 = 0;
    field_90 = made;
    MapObject *old = DAT_00780e0c;
    DAT_00780e0c = building;
    if (building)
        building->references++;
    release(old);
    if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++) {
            if (*element)
                (*element)->give_up();
        }
        g_dialog_objects.count = 0;
    }
    SetRect_(&place, 0, 0, g_screen_width, g_screen_height);
    int border = g_looks[0]->width;
    int width = size_of(border) / 2;
    int height = size_of(border) / 2;
    place.left += width;
    place.top += height;
    place.right -= width;
    place.bottom -= height;
    DAT_00781454 = 1;
    FUN_0050a480(0);
    FUN_00626f20(0x10000001, &place, 0);
    set_procedure(FUN_004f83d0, 0, 1, 1);
    FUN_004fb020();
    return 1;
}

// --- dragged ---------------------------------------------------------------------

int ConstructionDialog::FUN_004f93c0(int x, int y, unsigned keys)
{
    if (is_in(&field_28c, x, y))
        return FUN_004f94c0(x, y, keys, 1);
    if (field_90 == 1 && is_in(&field_29c, x, y))
        return FUN_004f94c0(x, y, keys, 0);
    if (field_90 == 0 && kind_tabs && kind_tabs->current()) {
        if (is_in(TEMPORARY(kind_tabs->inner_place()), x, y))
            return kind_tabs->current()->FUN_00667c90(x, y, keys);
    }
    return FUN_0062a9f0(x, y, keys);
}

int ConstructionDialog::FUN_004f94c0(int x, int y, unsigned keys, int parts)
{
    if (keys & 2) {
        if (!field_3fc) {
            field_3fc = 1;
            field_404 = x;
            field_408 = y;
        } else if (!field_400) {
            if (distance(size_of(field_404 - x), size_of(field_408 - y))
                >= (int)(g_screen_scale * 5.0f))
                field_400 = 1;
        }
        if (field_400 && size_of(x - field_404) >= field_268 / 2) {
            if (x < field_404) {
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
            field_404 = x;
            field_408 = y;
        }
        return -1;
    }
    field_3fc = 0;
    field_400 = 0;
    return -1;
}

// --- a unit or building changed --------------------------------------------------

void ConstructionDialog::FUN_004f9c80(MapObject *object, int what)
{
    if (object && (object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING && field_90 == 1) {
        if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
            FUN_00500970(object);
            if (field_94 == 1) {
                if (DAT_00780e0c == object) {
                    int model = place_of(g_models_shown, object);
                    if (model != -1) {
                        FUN_004fe970(model);
                        FUN_004ff070(model - first_model, 0, 1);
                    } else {
                        chosen_model = -1;
                        FUN_00502ef0(object);
                    }
                } else {
                    int count = g_dialog_objects.count;
                    int i;
                    for (i = 0; i < count; i++) {
                        if (object == g_dialog_objects.elements[i])
                            break;
                    }
                    if (i < count)
                        FUN_00508bb0(1, FUN_00509890());
                }
            }
        }
    }
}

int ConstructionDialog::FUN_00503530(MapObject *a, MapObject *b)
{
    if (!a || !b || a->entry_id != b->entry_id)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (a->child(i) && !b->child(i))
            return 0;
        if (!a->child(i) && b->child(i))
            return 0;
        if (a->child(i) && b->child(i)) {
            unsigned kind = a->child(i)->entry_id;
            if ((kind ^ b->child(i)->entry_id) & 0xffff0000)
                return 0;
            if (a->child(i)->child(0) && !b->child(i)->child(0))
                return 0;
            if (!a->child(i)->child(0) && b->child(i)->child(0))
                return 0;
            if (a->child(i)->child(0) && b->child(i)->child(0)) {
                kind = a->child(i)->child(0)->entry_id;
                if ((kind ^ b->child(i)->child(0)->entry_id) & 0xffff0000)
                    return 0;
            }
        }
    }
    return 1;
}

void ConstructionDialog::FUN_005036c0(MapObject *object)
{
    if (!object)
        return;
    if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++)
            FUN_00497010(element);
        g_dialog_objects.count = 0;
    }
    for (int i = 0; i < g_models_shown.count; i++) {
        MapObject *other = (MapObject *)g_models_shown.elements[i];
        if (other == object || !FUN_00503530(object, other))
            continue;
        CountedObject *added = g_models_shown.elements[i];
        int index = g_dialog_objects.count;
        if (index >= g_dialog_objects.count)
            g_dialog_objects.FUN_0056cee0(index + 1, -1, 1);
        CountedObject *&slot = g_dialog_objects.elements[index];
        CountedObject *old = slot;
        slot = added;
        if (added)
            added->references++;
        release(old);
        if (i >= first_model && i < field_274 + first_model && i - first_model < field_348.count)
            field_348.elements[i - first_model]->set_checked(1);
    }
}

// --- the models ------------------------------------------------------------------

void ConstructionDialog::FUN_004fe4f0(int page)
{
    if (first_model) {
        if (page) {
            if (first_model > field_274)
                first_model -= field_274;
            else
                first_model = 0;
        } else
            first_model--;
        FUN_005058d0(first_model);
        press_models();
    }
    model_buttons();
}

void ConstructionDialog::FUN_004fe720(int page)
{
    if (g_models_shown.count - first_model > field_274) {
        if (page) {
            if (g_models_shown.count - first_model - field_274 <= field_274) {
                first_model = g_models_shown.count - field_274;
                if (first_model < 0)
                    first_model = 0;
            } else
                first_model += field_274;
        } else
            first_model++;
        FUN_005058d0(first_model);
        press_models();
    }
    model_buttons();
}

void ConstructionDialog::FUN_004fe970(int model)
{
    if (!model_shown(model)) {
        if (model < first_model)
            FUN_005058d0(model);
        else
            FUN_005058d0(model - field_274 + 1);
        press_models();
    }
    model_buttons();
}

void ConstructionDialog::FUN_004ff070(int button, int same, int keep)
{
    int model = first_model + button;
    if (chosen_model != -1 && model_shown(chosen_model))
        field_348.elements[chosen_model - first_model]->set_checked(0);
    press_same(0);
    if (model_shown(model))
        field_348.elements[model - first_model]->set_checked(1);
    if (model >= g_models_shown.count)
        return;
    chosen_model = model;
    if (same)
        FUN_005036c0((MapObject *)g_models_shown.elements[model]);
    else if (keep)
        press_same(1);
    else if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++) {
            if (*element)
                (*element)->give_up();
        }
        g_dialog_objects.count = 0;
    }
    FUN_00502ef0((MapObject *)g_models_shown.elements[chosen_model]);
}

// --- the parts -------------------------------------------------------------------

void ConstructionDialog::FUN_004feb90(int page)
{
    if (field_264) {
        if (page) {
            if (field_264 > field_278)
                field_264 -= field_278;
            else
                field_264 = 0;
        } else
            field_264--;
        FUN_00505db0(field_264);
        press_chosen();
    }
    FUN_00509400();
}

void ConstructionDialog::FUN_004fec10(int page)
{
    if (field_220.count > field_278 * 2) {
        int count = columns();
        if (count - field_264 > field_278) {
            if (page) {
                count -= field_278;
                if (count - field_264 <= field_278) {
                    field_264 = count;
                    if (field_264 < 0)
                        field_264 = 0;
                } else
                    field_264 += field_278;
            } else
                field_264++;
            FUN_00505db0(field_264);
            press_chosen();
        }
    }
    FUN_00509400();
}

void ConstructionDialog::FUN_004fecd0(int part)
{
    if (FUN_00506630(part) == -1) {
        int count = columns();
        if (part < count) {
            if (part < field_264)
                FUN_00505db0(part);
            else
                FUN_00505db0(part - field_278 + 1);
        } else {
            if (part - count < field_264)
                FUN_00505db0(part - count);
            else
                FUN_00505db0(part - field_278 - count + 1);
        }
        press_chosen();
    }
    FUN_00509400();
}

void ConstructionDialog::FUN_004fed70(int button, int next)
{
    if (field_198 != -1) {
        int old = FUN_00506630(field_198);
        if (old != -1)
            field_2f8.elements[old]->set_checked(0);
    }
    if (button >= field_2f8.count)
        return;
    field_2f8.elements[button]->set_checked(1);
    int part;
    if (field_220.count <= field_278 * 2)
        part = button;
    else {
        int count = columns();
        if (button < field_278)
            part = field_264 + button;
        else
            part = field_264 - field_278 + count + button;
    }
    if (part != field_198)
        FUN_00501800(part);
    if (next == 1 && chosen_part_kind != -1 && chosen_part_kind < field_2e4.count - 1
        && chosen_part_kind < field_2e4.count) {
        field_2e4.elements[chosen_part_kind]->set_checked(0);
        field_2e4.elements[chosen_part_kind + 1]->set_checked(1);
        chosen_part_kind++;
        FUN_00505cd0();
    }
}

void ConstructionDialog::FUN_00505cd0()
{
    if (field_220.count > 0)
        field_220.count = 0;
    if (field_234.count > 0)
        field_234.count = 0;
    if (chosen_part_kind != -1) {
        FUN_00509c50(field_19c.elements[chosen_part_kind]);
        field_198 = FUN_0050a340(field_19c.elements[chosen_part_kind]);
        if (field_198 != -1) {
            field_264 = 0;
            int button = FUN_00506630(field_198);
            if (button != -1) {
                FUN_00505db0(0);
                field_2f8.elements[button]->set_checked(1);
            } else
                FUN_004fecd0(field_198);
            FUN_00509400();
            return;
        }
    } else
        field_198 = -1;
    FUN_00505db0(0);
    FUN_00509400();
}

int ConstructionDialog::FUN_00506630(int part)
{
    int button = -1;
    if (field_220.count <= field_278 * 2)
        return part;
    int count = columns();
    if (part < count) {
        if (part >= field_264 && part < field_264 + field_278)
            button = part - field_264;
    } else {
        if (part >= field_264 + count && part < field_264 + field_278 + count)
            button = field_278 - field_264 - count + part;
    }
    return button;
}

void ConstructionDialog::FUN_00507950()
{
    int i;
    int count = field_320.count;
    for (i = 0; i < count; i++)
        field_320.elements[i]->close();
    if (field_320.count > 0)
        field_320.count = 0;
    count = field_334.count;
    for (i = 0; i < count; i++)
        field_334.elements[i]->close();
    if (field_334.count > 0)
        field_334.count = 0;
    count = field_30c.count;
    for (i = 0; i < count; i++) {
        if (field_30c.elements[i] && field_30c.elements[i]->FUN_00546c50_s3())
            field_30c.elements[i]->FUN_0063aa60();
        ControlTip *none = 0;
        set_window(field_30c.elements[i], none);
    }
    if (field_30c.count > 0) {
        ControlTip **tip = field_30c.elements;
        for (int n = field_30c.count; n; n--, tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        field_30c.count = 0;
    }
    count = field_2f8.count;
    for (i = 0; i < count; i++)
        field_2f8.elements[i]->close();
    if (field_2f8.count > 0)
        field_2f8.count = 0;
    set_button(0x6025, 0);
    set_button(0x6026, 0);
}

// --- the cost --------------------------------------------------------------------

STATIC_TEXT(DAT_00780c78, FUN_00508d40)
STATIC_TEXT(DAT_00780c74, FUN_00508d10)

void ConstructionDialog::FUN_00508bb0(int shown, int cost)
{
    if (!shown) {
        field_2c8->set_shown(0);
        return;
    }
    field_2c8->set_shown(5);
    START_STATIC(DAT_00780c78, DAT_00780c7c, 1, FUN_00508d40)
    DAT_00780c78.assign(g_empty_wide_text);
    if (cost != -1) {
        START_STATIC(DAT_00780c74, DAT_00780c7c, 2, FUN_00508d10)
        look_up(DAT_00780c74, "translateConstructorCost");
        format_wide(&DAT_00780c78, DAT_00780c74.buffer->text, cost);
    }
    field_2c8->set_text(&DAT_00780c78);
}

// --- the buttons that scroll -----------------------------------------------------

void ConstructionDialog::FUN_00509360(int on)
{
    set_button(0x6025, on);
}

void ConstructionDialog::FUN_005093b0(int on)
{
    set_button(0x6026, on);
}

void ConstructionDialog::FUN_00509400()
{
    int parts = field_220.count;
    if (parts <= field_278 * 2) {
        set_button(0x6025, 0);
        FUN_005093b0(0);
        return;
    }
    if (field_264 > 0)
        set_button(0x6025, 1);
    else
        set_button(0x6025, 0);
    int count = parts / 2;
    if (parts % 2)
        count++;
    if (count - field_264 <= field_278)
        set_button(0x6026, 0);
    else
        set_button(0x6026, 1);
}

void ConstructionDialog::FUN_00509570(int on)
{
    set_button(0x6039, on);
}

void ConstructionDialog::FUN_005095c0(int on)
{
    set_button(0x603a, on);
}

void ConstructionDialog::FUN_00509610()
{
    if (g_models_shown.count <= field_274) {
        set_button(0x6039, 0);
        FUN_005095c0(0);
        return;
    }
    if (first_model > 0)
        set_button(0x6039, 1);
    else
        set_button(0x6039, 0);
    if (g_models_shown.count - first_model <= field_274)
        set_button(0x603a, 0);
    else
        set_button(0x603a, 1);
}
