// The researches' pages (src/dialog.h's Class_007348b4): one for each kind
// of item, its lines what can be researched and how far each is.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"

extern "C" float DAT_00a3d2e0;          // the screen's width in 640ths
extern "C" int DAT_0078144c;            // 1: buttons that can't scroll are hidden
extern "C" int DAT_007466b4;            // whether the pages have tips
extern "C" int DAT_007466b8;
extern "C" int DAT_00740f20;            // ticks to a second of the times shown
extern "C" BYTE DAT_00780bcc, DAT_00780b40, DAT_00780b30;

static __forceinline int size_of(int x)
{
    return x < 0 ? -x : x;
}

// A distance, near enough: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// An array emptied, its room kept
template <class A>
static __forceinline void empty(A &array)
{
    if (array.field_8 > 0)
        array.field_8 = 0;
}

// MFC's Copy, inline
static __forceinline void copy_words(Class_0072b6a0 &to, const Class_0072b6a0 &from)
{
    to.FUN_006c5cd0(from.field_8, -1, 1);
    int *out = to.field_4;
    const int *in = from.field_4;
    for (int n = from.field_8; n; n--)
        *out++ = *in++;
}

// And a queue's (Class_00730a48::copy with this loop's test)
static __forceinline void copy_queue(Class_00730a48 &to, const Class_00730a48 &from)
{
    to.FUN_00474800(from.field_8, -1, 1);
    Type_0046e880 *out = to.field_4;
    const Type_0046e880 *in = from.field_4;
    for (int n = from.field_8; n; n--)
        *out++ = *in++;
}

Class_007348b4 *Class_007348b4::FUN_0050c970()
{
    FUN_0063a450();
    start_empty(field_8c, &Class_0073494c::vftable);
    start_empty(field_a4, &Class_00733d90::vftable);
    start_array(field_d4, &Class_0072b6a0::vftable);
    start_array(field_e8, &Class_00730a48::vftable);
    set_vftable(this, &Class_007348b4::vftable);
    field_70 = 0;
    field_74 = 0;
    field_6c = 0;
    field_a0 = DAT_007466b4;
    field_b8 = DAT_0078144c;
    field_bc = DAT_007466b8;
    field_c0 = 0;
    field_c4 = 0;
    field_fc = (int)(DAT_00a3d2e0 * 4.0f);
    return this;
}

Class_007348b4 *Class_007348b4::FUN_0050ca60(unsigned flags)
{
    set_vftable(this, &Class_007348b4::vftable);
    FUN_0050d8b0();
    destroy_array(field_e8, &Class_00730a98::vftable);
    destroy_array(field_d4, &Class_0072b6b0::vftable);
    set_vftable(&field_a4, &Class_00733d90::vftable);
    if (field_a4.field_4) {
        Class_0073c668 **tip = field_a4.field_4;
        for (int n = field_a4.field_8; n--; tip++) {
            if (*tip)
                (*tip)->FUN_00462c20();
        }
        FUN_0071e2bc(field_a4.field_4);
        field_a4.field_4 = 0;
    }
    set_vftable(&field_a4, &Class_0072b394::vftable);
    set_vftable(&field_8c, &Class_0073494c::vftable);
    if (field_8c.field_4) {
        Class_00734964 *line = field_8c.field_4;
        for (int n = field_8c.field_8; n--; line++)
            line->FUN_0050ec40(0);
        FUN_0071e2bc(field_8c.field_4);
        field_8c.field_4 = 0;
    }
    set_vftable(&field_8c, &Class_0072b394::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007348b4::FUN_0050d690(int x, int y, unsigned keys)
{
    if (keys & 2) {
        if (!field_c0) {
            field_c0 = 1;
            field_c8 = x;
            field_cc = y;
        } else if (!field_c4) {
            if (distance(size_of(field_c8 - x), size_of(field_cc - y))
                >= (int)(DAT_00a3d2e0 * 5.0f))
                field_c4 = 1;
        }
        if (field_c4 && size_of(y - field_cc) >= field_7c / 2) {
            if (y < field_cc)
                FUN_0050d9d0(0);
            else {
                if (field_84 > 0) {
                    field_84 -= 2;
                    FUN_0050e080(field_84);
                }
                set_buttons();
            }
            field_cc = y;
            field_c8 = x;
        }
        return 1;
    }
    field_c0 = 0;
    field_c4 = 0;
    return 0;
}

void Class_007348b4::FUN_0050d9d0(int page)
{
    int count = field_d4.field_8;
    if (field_88 < count - 1) {
        if (page) {
            if (count % 2)
                count = count / 2 * 2 + 2;
            if (count - field_80 * 2 - field_84 <= field_80 * 2) {
                field_84 = count - field_80 * 2;
                if (field_84 < 0)
                    field_84 = 0;
            } else
                field_84 += field_80 * 2;
        } else
            field_84 = field_84 + 2;
        FUN_0050e080(field_84);
    }
    set_buttons();
}

void Class_007348b4::FUN_0050db50(int on)
{
    up(on);
}

void Class_007348b4::FUN_0050db90(int on)
{
    down(on);
}

void Class_007348b4::FUN_0050dbd0()
{
    set_buttons();
}

void Class_007348b4::FUN_0050dcb0(int line)
{
    if (line < field_d4.field_8)
        DAT_00767a68->FUN_0048d330(field_d4.field_4[line]);
}

void Class_007348b4::FUN_0050dce0(int line)
{
    if (line < field_d4.field_8)
        DAT_00767a68->FUN_0048d390(field_d4.field_4[line]);
}

void Class_007348b4::FUN_0050dd10(int line)
{
    if (line < field_d4.field_8)
        DAT_00767a68->FUN_0048d3f0(field_d4.field_4[line]);
}

extern "C" Class_0072b6a0 DAT_00780bb8;     // 0x50dd40's, kept between its calls: the items
extern "C" Class_00730a48 DAT_00780ba0;     // and the queue's entries

extern "C" void __cdecl FUN_0050e000()
{
    destroy_array(DAT_00780ba0, &Class_00730a98::vftable);
}

extern "C" void __cdecl FUN_0050e040()
{
    destroy_array(DAT_00780bb8, &Class_0072b6b0::vftable);
}

void Class_007348b4::FUN_0050dd40(int all)
{
    if (!(DAT_00780bcc & 1)) {
        DAT_00780bcc |= 1;
        start_array(DAT_00780bb8, &Class_0072b6a0::vftable);
        atexit(FUN_0050e040);
    }
    if (!(DAT_00780bcc & 2)) {
        DAT_00780bcc |= 2;
        start_array(DAT_00780ba0, &Class_00730a48::vftable);
        atexit(FUN_0050e000);
    }
    int changed = 0;
    empty(DAT_00780bb8);
    empty(DAT_00780ba0);
    FUN_0050e9a0(&DAT_00780bb8, field_d0);
    FUN_0050eab0(&DAT_00780ba0, field_d0);
    if (!all) {
        changed = DAT_00780ba0.field_8 != field_e8.field_8
            || (DAT_00780ba0.field_4 && field_e8.field_4
                && memcmp(DAT_00780ba0.field_4, field_e8.field_4,
                          DAT_00780ba0.field_8 * sizeof(Type_0046e880)));
    }
    if (DAT_00780bb8.field_8 != field_d4.field_8 || all) {
        copy_words(field_d4, DAT_00780bb8);
        copy_queue(field_e8, DAT_00780ba0);
        FUN_0050e080(field_84);
        if (field_d4.field_8 <= field_80 * 2) {
            up(0);
            FUN_0050db90(0);
        } else {
            if (field_84 > 0)
                FUN_0050db50(1);
            else
                FUN_0050db50(0);
            if (field_88 < field_d4.field_8 - 1)
                FUN_0050db90(1);
            else
                FUN_0050db90(0);
        }
    } else if (changed
               || (DAT_00780bb8.field_4 && field_d4.field_4
                   && memcmp(DAT_00780bb8.field_4, field_d4.field_4,
                             field_d4.field_8 * sizeof(int))))
        FUN_0050e360(&DAT_00780bb8, &DAT_00780ba0, changed);
    empty(DAT_00780bb8);
    empty(DAT_00780ba0);
}

// Two items are listed in the other order than they are in the parameters
void Class_007348b4::FUN_0050e9a0(Class_0072b6a0 *out, int kind)
{
    Class_0072cd70 *items = DAT_00767a68->FUN_0047e0a0()->FUN_004c96a0();
    empty(*out);
    int count = items->field_8;
    int i;
    for (i = 0; i < count; i++) {
        int item = items->field_4[i];
        if (DAT_00767ac0.field_18.field_4[item].field_24 == kind)
            out->add_sized(item);
    }
    int a = DAT_00767ac0.FUN_004ba6b0("RES_ED_UA31");
    int b = DAT_00767ac0.FUN_004ba6b0("RES_ED_UA42");
    int at_a = -1, at_b = -1;
    for (i = 0; i < out->field_8; i++) {
        if (out->field_4[i] == a)
            at_a = i;
        else if (out->field_4[i] == b)
            at_b = i;
    }
    if (at_a != -1 && at_b != -1 && at_a < at_b) {
        out->field_4[at_a] = b;
        out->field_4[at_b] = a;
    }
}

void Class_007348b4::FUN_0050eab0(Class_00730a48 *out, int kind)
{
    Class_00730a48 *queue = DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0();
    empty(*out);
    int count = queue->field_8;
    int i;
    for (i = 0; i < count; i++) {
        if (DAT_00767ac0.field_18.field_4[queue->field_4[i].field_0].field_24 == kind)
            out->add(queue->field_4[i]);
    }
    int a = DAT_00767ac0.FUN_004ba6b0("RES_ED_UA31");
    int b = DAT_00767ac0.FUN_004ba6b0("RES_ED_UA42");
    int at_a = -1, at_b = -1;
    for (i = 0; i < out->field_8; i++) {
        if (out->field_4[i].field_0 == a)
            at_a = i;
        else if (out->field_4[i].field_0 == b)
            at_b = i;
    }
    if (at_a != -1 && at_b != -1 && at_a < at_b) {
        Type_0046e880 entry;
        entry = out->field_4[at_a];
        out->field_4[at_a] = out->field_4[at_b];
        out->field_4[at_b] = entry;
    }
}

extern "C" int __stdcall FUN_0050ec10(int item, const Class_00730a48 *queue)
{
    for (int i = 0; i < queue->field_8; i++) {
        if (item == queue->field_4[i].field_0)
            return i;
    }
    return -1;
}

Class_00734964 *Class_00734964::FUN_0050ec40(unsigned flags)
{
    set_vftable(this, &Class_00734964::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00734964::FUN_0050f870(Class_0073b1bc *window)
{
    Class_0073badc *control = (Class_0073badc *)window->FUN_0062a140(field_18 + 0x6500);
    if (control)
        control->FUN_0062b190();
    Class_0073bd58 *button = (Class_0073bd58 *)window->FUN_0062a140(field_18 + 0x6580);
    if (button) {
        control = (Class_0073badc *)button->field_60->FUN_0062a140(field_18 + 0x6880);
        if (control)
            control->FUN_0062b190();
        button->FUN_0062b190();
    }
    control = (Class_0073badc *)window->FUN_0062a140(field_18 + 0x6600);
    if (control)
        control->FUN_0062b190();
    control = (Class_0073badc *)window->FUN_0062a140(field_18 + 0x6680);
    if (control)
        control->FUN_0062b190();
    control = (Class_0073badc *)window->FUN_0062a140(field_18 + 0x6700);
    if (control)
        control->FUN_0062b190();
    control = (Class_0073badc *)window->FUN_0062a140(field_18 + 0x6780);
    if (control)
        control->FUN_0062b190();
    control = (Class_0073badc *)window->FUN_0062a140(field_18 + 0x6800);
    if (control)
        control->FUN_0062b190();
}

// --- texts ----------------------------------------------------------------------

STATIC_STRING(DAT_00780b3c, FUN_00510dd0)
STATIC_STRING(DAT_00780b38, FUN_00510da0)
STATIC_STRING(DAT_00780b34, FUN_00510d70)

// A time, in minutes and seconds; it returns the seconds
extern "C" int __stdcall FUN_00510be0(int time, int seconds, Type_006fe590 *out)
{
    time /= DAT_00740f20;
    if (time < 60) {
        START_STATIC(DAT_00780b3c, DAT_00780b40, 1, FUN_00510dd0)
        look_up(DAT_00780b3c, "translateResearchesTimeSec");
        FUN_00408c50(out, DAT_00780b3c.field_0->field_c, time);
    } else if (seconds || time % 60) {
        START_STATIC(DAT_00780b38, DAT_00780b40, 2, FUN_00510da0)
        look_up(DAT_00780b38, "translateResearchesTimeMinSec");
        FUN_00408c50(out, DAT_00780b38.field_0->field_c, time / 60, time % 60);
    } else {
        START_STATIC(DAT_00780b34, DAT_00780b40, 4, FUN_00510d70)
        look_up(DAT_00780b34, "translateResearchesTimeMin");
        FUN_00408c50(out, DAT_00780b34.field_0->field_c, time / 60);
    }
    return time;
}

STATIC_STRING(DAT_00780b2c, FUN_00510ff0)
STATIC_STRING(DAT_00780b28, FUN_00510fc0)
STATIC_STRING(DAT_00780b24, FUN_00510f90)

// A string let go of and another shared, its count written once
static __forceinline void take_text(Type_006fe590 *to, const Type_006fe590 &from)
{
    Type_006fe590::Buffer *buffer = to->field_0;
    if (buffer && --buffer->field_0 == 0)
        FUN_0071e2bc(buffer);
    to->field_0 = from.field_0;
    from.field_0->field_0++;
}

// What an entry of the queue is doing, by its +4
extern "C" void __stdcall FUN_00510e00(int state, Type_006fe590 *out)
{
    switch (state) {
    case 0:
        START_STATIC(DAT_00780b2c, DAT_00780b30, 1, FUN_00510ff0)
        look_up(DAT_00780b2c, "translateResearchStatusWaiting");
        take_text(out, DAT_00780b2c);
        break;
    case 1:
        START_STATIC(DAT_00780b28, DAT_00780b30, 2, FUN_00510fc0)
        look_up(DAT_00780b28, "translateResearchStatusPaused");
        take_text(out, DAT_00780b28);
        break;
    case 2:
        START_STATIC(DAT_00780b24, DAT_00780b30, 4, FUN_00510f90)
        look_up(DAT_00780b24, "translateResearchStatusResearching");
        take_text(out, DAT_00780b24);
        break;
    }
}

// --- made, and its lines ----------------------------------------------------------

extern "C" int DAT_00780bd0;            // the space around a line's controls
extern "C" Class_0073d150 *const DAT_00733cb0;  // 0, in .rdata
extern "C" BYTE DAT_00780be4;

// How high a line is, with that space (__stdcall)
extern "C" int __stdcall FUN_00510a50(Class_0073b1bc *window);

STATIC_STRING(DAT_00780be0, FUN_0050d0a0)
STATIC_STRING(DAT_00780bdc, FUN_0050d070)
STATIC_STRING(DAT_00780bd8, FUN_0050d040)
STATIC_STRING(DAT_00780bd4, FUN_0050d010)

static __forceinline void drop(Type_006fe590 &text)
{
    Type_006fe590::Buffer *buffer = text.field_0;
    if (buffer && --buffer->field_0 == 0)
        FUN_0071e2bc(buffer);
}

// How many rows there's room for, with a space around the controls
#define FIT(border)                                                                     \
    DAT_00780bd0 = (int)(DAT_00a3d2e0 * border);                                        \
    field_7c = FUN_00510a50(this);                                                      \
    field_80 = ((int)(DAT_00a3d2e0 * -7.0f) - (int)(DAT_00a3d2e0 * 4.0f) - area.top      \
                - buttons + area.bottom)                                                \
        / (field_7c - (int)(DAT_00a3d2e0 * -7.0f));

int Class_007348b4::FUN_0050cba0(Class_0073b520 *tabs, int index, int kind)
{
    RECT area = {0, 0, 0, 0};
    Type_006fe590 name;
    name.init();
    field_d0 = kind;
    tabs->FUN_00667850(&area);
    FUN_0063a510(0x10000001, &area, 0);
    switch (field_d0) {
    case 0:
        START_STATIC(DAT_00780be0, DAT_00780be4, 1, FUN_0050d0a0)
        look_up(DAT_00780be0, "translateTabChassis");
        take_text(&name, DAT_00780be0);
        break;
    case 1:
        START_STATIC(DAT_00780bdc, DAT_00780be4, 2, FUN_0050d070)
        look_up(DAT_00780bdc, "translateTabWeapon");
        take_text(&name, DAT_00780bdc);
        break;
    case 2:
        START_STATIC(DAT_00780bd8, DAT_00780be4, 4, FUN_0050d040)
        look_up(DAT_00780bd8, "translateTabAmmo");
        take_text(&name, DAT_00780bd8);
        break;
    case 3:
        START_STATIC(DAT_00780bd4, DAT_00780be4, 8, FUN_0050d010)
        look_up(DAT_00780bd4, "translateTabSpecial");
        take_text(&name, DAT_00780bd4);
        break;
    }
    if (tabs->field_6c >= 0) {
        Class_007348b4 *shown = (Class_007348b4 *)tabs->field_44.field_4[tabs->field_6c];
        if (shown) {
            shown->field_6c = 0;
            shown->FUN_0050d990(0);
        }
    }
    if (!tabs->FUN_00639730(index, this, name.field_0->field_c)) {
        drop(name);
        return 0;
    }
    FUN_00667850(&area);
    int buttons = DAT_00a3d2ec[44]->field_c;
    field_78 = (area.right + (int)(DAT_00a3d2e0 * -7.0f) * 3 - area.left) / 2;
    FIT(4.0f)
    int rows = field_80;
    if (rows < 4) {
        FIT(3.0f)
        if (field_80 == rows) {
            FIT(4.0f)
        }
    }
    FUN_0050d0d0();
    field_84 = 0;
    FUN_0050dd40(1);
    drop(name);
    return 1;
}

// Where a line goes, two to a row
#define PLACE(at, number)                                                               \
    {                                                                                   \
        int space = (int)(DAT_00a3d2e0 * -7.0f);                                         \
        at.left = (field_78 - space) * ((number) % 2) - space + area.left;              \
        at.right = field_78 + at.left;                                                  \
        at.top = (field_7c - space) * ((number) / 2) - space + area.top;                \
        at.bottom = field_7c + at.top;                                                  \
    }

void Class_007348b4::FUN_0050e080(int first)
{
    int room = field_80 * 2;
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    if (field_d4.field_8 <= room)
        first = 0;
    field_84 = first;
    int i;
    int count = field_8c.field_8;
    for (i = 0; i < count; i++)
        field_8c.field_4[i].FUN_0050f870(this);
    if (field_8c.field_8 > 0) {
        Class_00734964 *line = field_8c.field_4;
        for (int n = field_8c.field_8; n--; line++)
            line->FUN_0050ec40(0);
        field_8c.field_8 = 0;
    }
    FUN_0050d8b0();
    FUN_00667850(&area);
    count = field_d4.field_8;
    int number = 0;
    for (i = field_84; i < count; i++, number++) {
        if (number >= room)
            break;
        Class_00734964 line;
        PLACE(at, number)
        Class_0073c668 *tip = line.FUN_0050ec70(this, &at, field_a0, field_bc, number,
                                                field_d4.field_4[i],
                                                entry(field_d4.field_4[i], &field_e8));
        field_8c.add(line);
        if (!field_6c && field_a0)
            tip->FUN_0063ac10(0);
        if (field_a0)
            field_a4.add_window(tip);
    }
    field_88 = i - 1;
}

// A line's tip closed and another put in its place
#define NEW_TIP(line, tip, test)                                                        \
    {                                                                                   \
        if (field_a4.field_4[line - field_84]                                           \
            && field_a4.field_4[line - field_84]->FUN_00546c50_s3())                    \
            field_a4.field_4[line - field_84]->FUN_0063aa60();                          \
        {                                                                               \
            Class_0073c668 *none = *(Class_0073c668 *const *)&DAT_00733cb0;             \
            set_window(field_a4.field_4[line - field_84], none);                        \
            Class_0073c668 **slot = &field_a4.field_4[line - field_84];                 \
            Class_0073c668 *old = *slot;                                                \
            *slot = tip;                                                                \
            if (test)                                                                   \
                tip->field_4++;                                                         \
            if (old && --old->field_4 == 0)                                             \
                old->FUN_006ffca0(1);                                                   \
        }                                                                               \
    }

void Class_007348b4::FUN_0050e360(Class_0072b6a0 *items, Class_00730a48 *queue, int changed)
{
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    FUN_00667850(&area);
    int count = items->field_8;
    for (int i = 0; i < count; i++) {
        if (items->field_4[i] != field_d4.field_4[i]) {
            field_d4.field_4[i] = items->field_4[i];
            if (i < field_84 || i > field_88)
                continue;
            field_8c.field_4[i - field_84].FUN_0050f870(this);
            int number = i - field_84;
            PLACE(at, number)
            Class_0073c668 *tip = field_8c.field_4[number].FUN_0050ec70(
                this, &at, field_a0, field_bc, number, field_d4.field_4[i],
                entry(field_d4.field_4[i], queue));
            if (!field_6c && field_a0)
                tip->FUN_0063ac10(0);
            if (field_a0)
                NEW_TIP(i, tip, tip)
        } else if (changed) {
            int item = field_d4.field_4[i];
            int before = find(item, &field_e8);
            int now = find(item, queue);
            if ((before == -1 && now == -1) || i < field_84 || i > field_88)
                continue;
            Class_0073c668 *tip = field_8c.field_4[i - field_84].FUN_0050f9a0(
                this, field_a0, field_bc, item, now == -1 ? 0 : &queue->field_4[now]);
            if (tip) {
                if (!field_6c)
                    tip->FUN_0063ac10(0);
                NEW_TIP(i, tip, 1)
            }
        }
    }
    if (changed)
        field_e8.copy_inline(queue);
}

// --- what it's told ---------------------------------------------------------------

extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one
extern "C" int DAT_007465b4;            // 1: the right button goes on to the next tab

// 0x50d990, inline: a page's tips shown when the mouse is over them, or not
static __forceinline void show_tips(Class_007348b4 *page, int on)
{
    page->field_6c = on;
    if (page->field_a0) {
        int count = page->field_a4.field_8;
        for (int i = 0; i < count; i++) {
            Class_0073c668 *tip = page->field_a4.field_4[i];
            if (tip)
                tip->FUN_0063ac10(on);
        }
    }
}

int Class_007348b4::FUN_0050d300(unsigned message, int id, int where)
{
    switch (message) {
    default:
        return 0;
    case 0x205: {
        if (!field_c4) {
            int count = field_88 - field_84 + 1;
            for (int i = 0; i < count; i++) {
                Class_0073c8d0 *button = FUN_0062a140(i + 0x6580);
                if (!button)
                    continue;
                POINT at;
                at.x = LOWORD(where);
                at.y = HIWORD(where);
                if (PtInRect(&button->field_20, at)) {
                    int line = field_84 + i;
                    if (line < field_d4.field_8
                        && FUN_0050ec10(field_d4.field_4[line], &field_e8) != -1)
                        FUN_0050dce0(line);
                    return 1;
                }
            }
            if (DAT_007465b4) {
                int next = -1;
                int shown = tabs()->field_6c;
                if (shown < tabs()->field_58.field_8 - 1)
                    next = tabs()->field_6c + 1;
                else if (tabs()->field_58.field_8 > 0)
                    next = 0;
                if (next != -1) {
                    if (tabs()->field_6c != -1 && tabs()->field_6c != next) {
                        show_tips((Class_007348b4 *)tabs()->current(), 0);
                        if (tabs()->page(next))
                            show_tips((Class_007348b4 *)tabs()->page(next), 1);
                    }
                    ((Class_0073b520 *)FUN_0049bd90())->FUN_00639e80(next);
                    return 0;
                }
            }
            break;
        }
        field_c4 = 0;
        field_c0 = 0;
        break;
    }
    case 0:
        switch ((unsigned)id) {
        default:
            if ((unsigned)id >= 0x6580 && (short)id <= field_88 - field_84 + 0x6580) {
                int line = field_84 + id - 0x6580;
                if (line < field_d4.field_8) {
                    if (FUN_0050ec10(field_d4.field_4[line], &field_e8) == -1)
                        FUN_0050dcb0(line);
                    else
                        FUN_0050dd10(line);
                }
                return 1;
            }
            return 0;
        case 0x6016:
            FUN_0050d9d0((DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80));
            return 1;
        case 0x6015: {
            int page = (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80);
            if (field_84 > 0) {
                if (page) {
                    field_84 -= field_80 * 2;
                    if (field_84 < 0)
                        field_84 = 0;
                    FUN_0050e080(field_84);
                } else {
                    field_84 -= 2;
                    FUN_0050e080(field_84);
                }
            }
            FUN_0050dbd0();
            return 1;
        }
        }
    }
    return 0;
}
