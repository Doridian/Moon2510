// The windows that hold controls (Dialog, src/window.h): made, shown,
// slid in and out, and told of the mouse and the keys, which they hand to the
// child with the focus, to the one at the point or to their procedure.
#include <windows.h>
#include <ctype.h>
#include "controls.h"
#include "globals.h"
#include "views.h"
#include "gamestate.h"

extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00668980(Window *window);              // taken off the screen
extern "C" void __stdcall FUN_006681b0(Dialog *window, int a);          // the window with the keys
extern "C" void FUN_00651fe0();
extern "C" void __stdcall FUN_00652cd0(int hide);
extern "C" void __stdcall pause_game(int pause);
extern "C" int is_paused();             // whether the game stands still
extern "C" int g_game_state;            // the game's kind: 4 and more in the main menu

// The windows shown, the last the topmost
extern "C" Class_0073b254 DAT_00a3d2b0;
extern "C" Type_00752078 g_panels_shown;

// Where it stands, in its slide: bits 24 to 31 of field_6c
const DWORD SLIDING = 0xff000000;

// --- made --------------------------------------------------------------------------------

__forceinline void Dialog::construct_window()
{
    construct();
    field_58.buffer = 0;
    field_58.init();
    style = 0;
    field_60 = 0;
    dialog_flags = 0;
    focus = 0;
    construct_window_array(&children);
    field_8c = 0;
}

Dialog *Dialog::FUN_00626d60()
{
    construct_window();
    keep_vftable(this, &vftable);
    return this;
}

Dialog *Dialog::FUN_00626db0(const char *name, Look *look)
{
    construct_window();
    set_vftable(this, &vftable);
    make_from_resource(name, look);
    return this;
}

Dialog *Dialog::FUN_00626e10(unsigned style, const RECT *rect,
                             Look *look)
{
    construct_window();
    set_vftable(this, &vftable);
    FUN_00626f20(style, rect, look);
    return this;
}

void Dialog::destruct()
{
    set_vftable(this, &vftable);
    if (field_8c)
        field_8c->LS_0066c210();
    let_go_window(field_8c);
    destroy_windows(&children);
    let_go_window(focus);
    field_58.release();
    field_58.buffer = 0;
    Window::destruct();
}

int Dialog::FUN_00626f10()
{
    dialog_flags &= ~0x8000;
    return 1;
}

int Dialog::FUN_00626f20(unsigned style, const RECT *rect, Look *look)
{
    RECT place = { 0, 0, 0, 0 };
    if (this->style || children.count)
        return 0;
    if (!look)
        look = g_looks[0];
    place = FUN_00628840(rect, look, style);
    if (!Window::FUN_0065f100(&place, look))
        return 0;
    this->style = style;
    dialog_flags |= (style & 0x100 && look->values(0, 3) ? 0x40000 : 0) | 0xc000;
    if (this->style & 0x10000000) {
        this->style &= ~0x10000000;
        if (dialog_flags & 0x40000)
            FUN_00629d30(screen_place.left, screen_place.top, -1);
        set_shown(5);
    }
    take(field_8c, LS_0066c0f0(this));
    return 1;
}

// A size placed on the screen (src/windowbase.cpp)
extern "C" RECT *__stdcall LS_0067c6a0(RECT *out, const SIZE *size, int);

RECT Dialog::FUN_00628840(const RECT *rect, Look *look, unsigned style)
{
    RECT place = *rect;
    if (style & 0x10000) {
        place.left = 0;
        place.top = 0;
        place.right = (int)DAT_009dcfc8;
        place.bottom = (int)DAT_009dcfc4;
    } else if (style & WS_THICKFRAME) {
        place.left += GetSystemMetrics(SM_CXFRAME);
        place.right -= GetSystemMetrics(SM_CXFRAME);
        place.top += GetSystemMetrics(SM_CYFRAME);
        place.bottom -= GetSystemMetrics(SM_CYFRAME);
        if (!(style & 1))
            to_pixels(place);
    } else if (style & WS_DLGFRAME) {
        if (!(style & 1))
            to_pixels(place);
    } else {
        if (style & WS_BORDER) {
            place.left += GetSystemMetrics(SM_CXBORDER);
            place.right -= GetSystemMetrics(SM_CXBORDER);
            place.top += GetSystemMetrics(SM_CYBORDER);
            place.bottom -= GetSystemMetrics(SM_CYBORDER);
        }
        if (!(style & 1))
            to_pixels(place);
        // Its borders around it
        place.left -= width(look->freed_piece(0, 3));
        place.right += width(look->freed_piece(0, 4));
        place.top -= height(look->freed_piece(0, 1));
        place.bottom += height(look->piece(0, 2));
    }
    SIZE size = { place.right - place.left, place.bottom - place.top };
    if (style & 0x800 || style & 0x400) {
        RECT placed;
        place = *LS_0067c6a0(&placed, &size, style & 0x800);
    }
    return place;
}

int Dialog::close(int a)
{
    if (field_8c)
        field_8c->LS_0066c210();
    if (dialog_flags & 0x8000) {
        if (dialog_flags & 0x40000 && !(dialog_flags & 0x4000)) {
            set_shown(0);
            field_4c_result = a;
            dialog_flags &= ~0x40000;
        } else {
            dialog_flags &= ~0x8000;
            FUN_005e4480(0, 0);
            ++references;
            FUN_00668980(this);
            if (field_60)
                message(WM_DESTROY, 0, a);
            if (dialog_flags & 0x200000)
                FUN_00652cd0(0);
            give_up();
            return 1;
        }
    }
    return 0;
}

int Dialog::FUN_00627990()
{
    for (int i = children.count - 1; i >= 0; i--)
        ((Control *)children.elements[i])->close();
    return 1;
}

int Dialog::FUN_006279c0()
{
    return dialog_flags & 0x8000;
}

const int *Look::FUN_00629170(WORD state, int kind)
{
    return values(state, kind);
}

// --- its children ------------------------------------------------------------------------

Window *Dialog::FUN_006291e0(int index)
{
    if (index >= children.count)
        return 0;
    HeldWindow held(children.elements[index]);
    return held.field_0;
}

int Dialog::FUN_00629220(Window *child)
{
    if (style & 0x100 && dialog_flags & 0x40000) {
        // A child is placed for the window slid in
        if (dialog_flags & 0x80000 && field_64 != screen_place.top)
            child->move_by(0, screen_place.top - field_64);
        if (!(dialog_flags & 0x80000) && field_64 != screen_place.left)
            child->move_by(screen_place.left - field_64, 0);
    }
    for (int i = 0; i < children.count; i++)
        if (children.elements[i] == child)
            return 0;
    children.add(child);
    child->give_up();
    return 1;
}

int Dialog::FUN_00629300(Window *child)
{
    if (style & 0x100 && dialog_flags & 0x40000) {
        if (dialog_flags & 0x80000 && field_64 != screen_place.top)
            child->move_by(0, field_64 - screen_place.top);
        if (!(dialog_flags & 0x80000) && field_64 != screen_place.left)
            child->move_by(field_64 - screen_place.left, 0);
    }
    int i;
    for (i = children.count - 1; i >= 0; i--)
        if (children.elements[i] == child)
            break;
    children.remove_at(i);
    if (child == focus)
        clear_slot(focus);
    return 1;
}

int Dialog::FUN_0062a030(Dialog *other)
{
    for (int i = 0; i < other->children.count; i++) {
        children.add(other->children.elements[i]);
        ((Control *)other->children.elements[i])->field_58 = this;
        clear_slot(other->children.elements[i]);
    }
    return 1;
}

Window *Dialog::control(int id)
{
    for (int i = 0; i < children.count; i++) {
        Window *found;
        HeldWindow held(children.elements[i]);
        if (held.field_0
            && (found = ((Control *)HeldWindow(children.elements[i]).field_0)->FUN_0062b810(id)) != 0)
            return found;
    }
    return 0;
}

Control *Dialog::FUN_0062adb0(Control *control, int *index)
{
    for (*index = children.count - 1; *index >= 0; --*index)
        if (HeldWindow(children.elements[*index]).is(control))
            break;
    while (*index >= 0
           && (((Control *)HeldWindow(children.elements[*index]).field_0)->control_flags
               & 0x80000000) == 0)
        --*index;
    if (*index < 0)
        *index = 0;
    HeldWindow held(children.elements[*index]);
    return (Control *)held.field_0;
}

// --- its controls' texts -----------------------------------------------------------------

int Dialog::LS_006374c0(int id, WideText *out)
{
    Control *control = (Control *)this->control(id);
    if (control)
        out->assign(control->FUN_0062b510());
    else
        out->assign(g_empty_wide_text);
    return out->buffer->length;
}

void Dialog::FUN_0062af90(int id, const WCHAR *text)
{
    Control *control = (Control *)this->control(id);
    if (control)
        control->FUN_005463a0_s37(text);
}

void Dialog::FUN_0062afc0(int id, const WideText *text)
{
    Control *control = (Control *)this->control(id);
    if (control)
        control->FUN_005463a0_s37(text->buffer->text);
}

int Dialog::message(int message, int id, int param)
{
    return field_60(this, message, id, param);
}

// --- its procedure -----------------------------------------------------------------------

int Dialog::set_procedure(int (__stdcall *procedure)(Dialog *dialog,
                                                     unsigned message, int a, int b),
                          int a, int modal, int b)
{
    if (!style)
        return 2;
    field_60 = procedure ? procedure : default_dialog_procedure;
    if (modal)
        FUN_00651fe0();
    if (!field_60(this, WM_CREATE, 0, a))
        return 2;
    if (modal) {
        dialog_flags |= 0x810000;
        FUN_006681b0(this, 1);
    }
    if (b)
        dialog_flags |= 0x200000;
    int last = DAT_00a3d2b0.count;
    if (last >= DAT_00a3d2b0.count)
        DAT_00a3d2b0.FUN_0063b4f0(last + 1, -1, 1);
    assign_window(DAT_00a3d2b0.elements[last], this);
    update();
    if (dialog_flags & 0x200000 && g_game_state < GAME_NONE)
        FUN_00652cd0(!(dialog_flags & SLIDING) && !(dialog_flags & 0x4000));
    style |= 0x20;
    // One that doesn't slide in is there at once
    if (!(dialog_flags & 0x40000) && dialog_flags & 0x8000)
        message(0x14, field_4c_result, 0);
    return 1;
}

extern "C" int __stdcall FUN_006299b0(Dialog *window, unsigned message, int id, int param)
{
    if (message == 0) {
        if (window->dialog_flags & 0x20000)
            pause_game(is_paused() == 0);
        if (window->field_4c)
            *window->field_4c = id;
        return window->close(-1);
    }
    return default_dialog_procedure(window, message, id, param);
}

// --- shown, and slid ---------------------------------------------------------------------

int Dialog::set_shown(int show)
{
    if (window_flags == -1)
        return 0;
    unsigned style = this->style;
    if (!show) {
        if (!(style & 0x10000000))
            return style & 0x10000000;
        style &= ~0x10000000;
    } else {
        if (style & 0x10000000)
            return style & 0x10000000;
        style |= 0x10000000;
    }
    this->style = style;
    if (dialog_flags & 0x40000
        && (!(dialog_flags & SLIDING) || (dialog_flags & SLIDING) == 0x1000000
            || (dialog_flags & SLIDING) == (DWORD)(*look->values(0, 3) + 3) << 24)) {
        int step = this->style & 0x10000000 ? 3 : *look->values(0, 3) + 1;
        dialog_flags = dialog_flags & 0xffbfff | step << 24;
        look->play_called(~this->style >> 28 & 1);
    } else if (this->style & 0x10000000)
        dialog_flags &= ~0x4000;
    else if (!(dialog_flags & SLIDING))
        dialog_flags |= 0x4000;
    if (dialog_flags & 0x200000)
        FUN_00652cd0(!(dialog_flags & SLIDING) && !(dialog_flags & 0x4000));
    update();
    return ~this->style >> 28 & 1;
}

void Dialog::FUN_00629d30(int left, int top, int upright)
{
    RECT place = { left, top, left + width(screen_place), top + height(screen_place) };
    if (!(dialog_flags & 0x40000)) {
        move_by(left - screen_place.left, top - screen_place.top);
        return;
    }
    field_68 = FUN_00629e80(&place, &upright);
    if (upright)
        field_64 = place.top;
    else
        field_64 = place.left;
    dialog_flags = dialog_flags & ~0x80000 | (upright ? 0x80000 : 0);
    if (!(dialog_flags & 0x4000)) {
        move_by(left - screen_place.left, top - screen_place.top);
        return;
    }
    move_by(left - screen_place.left, top - screen_place.top);
    FUN_00629a10(&left, &top, 0, 0, 0);
    move_by(left, top);
}

void Dialog::FUN_00629e30(int upright, int to, int from)
{
    if (to != from) {
        if (upright)
            dialog_flags |= 0x80000;
        else
            dialog_flags &= ~0x80000;
        dialog_flags |= 0x40000;
        field_64 = to;
        field_68 = from;
    } else
        dialog_flags &= ~0x40000;
}

// Whether a window can slide from an edge: the panels are on one
__forceinline int is_free(int edge)
{
    return g_game_state >= GAME_NONE || (g_panels_shown.bits & 3) != (DWORD)edge;
}

int Dialog::FUN_00629e80(const RECT *place, int *upright)
{
    int least = 0x7fffffff;
    int edge = 0;
    if (is_free(0) && (*upright == -1 || *upright == 0)) {
        least = place->bottom;
        edge = 0;
    }
    if (is_free(1)) {
        int left = (int)DAT_009dcfc4 - place->top;
        if (left < least && (*upright == -1 || *upright == 1)) {
            least = left;
            edge = 1;
        }
    }
    if (is_free(2) && place->right < least
        && (*upright == -1 || *upright == 2)) {
        least = place->right;
        edge = 2;
    }
    if (is_free(3)) {
        int left = (int)DAT_009dcfc8 - place->left;
        if (left < least && (*upright == -1 || *upright == 3)) {
            least = left;
            edge = 3;
        }
    }
    switch (edge) {
    case 0:
        *upright = 1;
        return place->top - least;
    case 1:
        *upright = 1;
        return place->top + least;
    case 2:
        *upright = 0;
        return place->left - least;
    case 3:
        *upright = 0;
        return place->left + least;
    default:
        __assume(0);
    }
}

RECT Dialog::FUN_00629fb0()
{
    return shown_place();
}

// --- its slots ---------------------------------------------------------------------------

int Dialog::FUN_0062a110()
{
    return dialog_flags & 0x4000 ? -1 : dialog_flags & 0x1fff;
}

int Dialog::FUN_0062a130()
{
    return dialog_flags & 0x200000;
}

Window *Dialog::FUN_0062a1d0(int *captured)
{
    *captured = dialog_flags & 0x400000;
    return focus;
}

void Dialog::FUN_0062a1f0(Window *child, int capture)
{
    HeldWindow held(focus);
    if (child && child == focus) {
        if (capture)
            dialog_flags |= 0x400000;
        else
            dialog_flags &= ~0x400000;
        FUN_006681b0(this, dialog_flags & 0x10000 ? 1 : capture);
    } else {
        if (focus)
            focus->set_focus(0);
        held.set(child);
        if (child) {
            if (capture)
                dialog_flags |= 0x400000;
            else
                dialog_flags &= ~0x400000;
            assign_window(focus, child);
            FUN_006681b0(this, dialog_flags & 0x10000 ? 1 : capture);
            focus->set_focus(1);
            LS_0066c120(focus);
        } else {
            if (!focus)
                return;
            if (!(dialog_flags & 0x10000)) {
                dialog_flags &= ~0x800000;
                FUN_006681b0(0, 0);
            } else {
                dialog_flags |= 0x800000;
                FUN_006681b0(this, 1);
            }
            clear_slot(focus);
            return;
        }
    }
}

int Dialog::FUN_0062a350(int focus)
{
    HeldSlot held;
    if (!focus) {
        if (!this->focus)
            return 1;
        held.copy(this->focus);
        held.field_0->set_focus(0);
    } else {
        if (!this->focus)
            return 1;
        held.copy(this->focus);
        held.field_0->set_focus(1);
    }
    return 1;
}

// The mouse handed on: to the child that keeps it or is at the point,
// unless the window slides
#define HAND_ON(slot)                                                           \
    HeldSlot held;                                                            \
    if (!(dialog_flags & SLIDING)) {                                            \
        held.copy(focus);                                                       \
        if (held.field_0 && dialog_flags & 0x400000                             \
            || (held.set(FUN_00667ca0(x, y)), held.field_0))                    \
            return held.field_0->slot(x, y, keys);                              \
    }

int Dialog::FUN_0062a3b0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s17)
    if (!message(WM_LBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        dialog_flags |= 0x800000;
        FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::FUN_0062a4c0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s18)
    if (!message(WM_LBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::FUN_0062a5d0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s19)
    if (!message(WM_RBUTTONDOWN, 0, MAKELPARAM(x, y))) {
        dialog_flags |= 0x800000;
        FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::FUN_0062a6e0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s20)
    if (!message(WM_RBUTTONUP, 0, MAKELPARAM(x, y))) {
        if (!(BYTE)keys)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::FUN_0062a7f0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s21)
    if (!message(0x210, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::FUN_0062a8f0(int x, int y, int keys)
{
    HAND_ON(FUN_00667c90_s22)
    if (!message(WM_LBUTTONDBLCLK, 0, MAKELPARAM(x, y)))
        return 0;
    return 1;
}

int Dialog::FUN_0062a9f0(int x, int y, unsigned keys)
{
    HAND_ON(FUN_00667c90)
    message(WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    return -1;
}

int Dialog::FUN_0062aad0(int key, int b)
{
    HeldSlot held;
    if (!(dialog_flags & SLIDING) && !(key & 0x3000000)) {
        held.copy(focus);
        if (held.field_0)
            return held.field_0->FUN_00630160(key, b);
    }
    if (!(dialog_flags & SLIDING) && FUN_0062aca0(tolower(key >> 8 & 0xffff)))
        return 1;
    if (!message(WM_KEYDOWN, 0, key)) {
        dialog_flags |= 0x800000;
        FUN_006681b0(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::FUN_0062abe0(int key, int b)
{
    HeldSlot held;
    if (!(dialog_flags & SLIDING)) {
        held.copy(focus);
        if (held.field_0)
            return held.field_0->FUN_00630160_s24(key, b);
    }
    if (!message(WM_KEYUP, 0, key)) {
        if (!(BYTE)b)
            FUN_005e4480(0, 0);
        return 0;
    }
    return 1;
}

int Dialog::FUN_0062aca0(int id)
{
    HeldSlot child;
    if (id)
        for (int i = children.count - 1; i >= 0; i--) {
            child.copy(children.elements[i]);
            if (((Control *)child.field_0)->FUN_005463a0_s35(id))
                return 1;
        }
    return 0;
}

int Dialog::FUN_0062ad30(DWORD ticks)
{
    return message(WM_TIMER, 0, ticks);
}

Window *Dialog::FUN_0062ad50(int x, int y)
{
    HeldSlot found;
    for (int i = children.count - 1; i >= 0; i--) {
        found.set(children.elements[i]->FUN_00667ca0(x, y));
        if (found.field_0)
            return found.field_0;
    }
    return 0;
}
