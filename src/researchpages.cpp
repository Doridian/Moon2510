// The researches' pages (src/dialog.h's LabPage): one for each kind
// of item, its lines what can be researched and how far each is.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

extern "C" float g_screen_scale;        // the screen's width in 640ths
extern "C" int DAT_0078144c;            // 1: buttons that can't scroll are hidden
extern "C" int DAT_007466b4;            // whether the pages have tips
extern "C" int DAT_007466b8;
extern "C" int g_ticks_a_second;        // ticks to a second of the times shown
extern "C" BYTE DAT_00780bcc, DAT_00780b40, DAT_00780b30;

// A distance, near enough: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// An array emptied, its room kept
template <class A>
static __forceinline void empty(A &array)
{
    if (array.count > 0)
        array.count = 0;
}

// MFC's Copy, inline
static __forceinline void copy_words(NumberArray &to, const NumberArray &from)
{
    to.FUN_006c5cd0(from.count, -1, 1);
    int *out = to.elements;
    const int *in = from.elements;
    for (int n = from.count; n; n--)
        *out++ = *in++;
}

// And a queue's (ResearchQueue::copy with this loop's test)
static __forceinline void copy_queue(ResearchQueue &to, const ResearchQueue &from)
{
    to.FUN_00474800(from.count, -1, 1);
    ResearchQueueEntry *out = to.elements;
    const ResearchQueueEntry *in = from.elements;
    for (int n = from.count; n; n--)
        *out++ = *in++;
}

LabPage *LabPage::construct()
{
    FUN_0063a450();
    start_empty(field_b4, &Class_0073494c::vftable);
    start_empty(field_cc, &Class_00733d90::vftable);
    start_array(field_fc, &NumberArray::vftable);
    start_array(field_110, &ResearchQueue::vftable);
    set_vftable(this, &LabPage::vftable);
    field_98 = 0;
    field_9c = 0;
    field_94 = 0;
    field_c8 = DAT_007466b4;
    field_e0 = DAT_0078144c;
    field_e4 = DAT_007466b8;
    field_e8 = 0;
    field_ec = 0;
    field_124 = (int)(g_screen_scale * 4.0f);
    return this;
}

LabPage *LabPage::FUN_0050ca60(unsigned flags)
{
    set_vftable(this, &LabPage::vftable);
    FUN_0050d8b0();
    destroy_array(field_110, &Class_00730a98::vftable);
    destroy_array(field_fc, &Class_0072b6b0::vftable);
    set_vftable(&field_cc, &Class_00733d90::vftable);
    if (field_cc.elements) {
        ControlTip **tip = field_cc.elements;
        for (int n = field_cc.count; n; n--, tip++) {
            if (*tip)
                (*tip)->release_reference();
        }
        deallocate(field_cc.elements);
        field_cc.elements = 0;
    }
    set_vftable(&field_cc, &ArrayRoot::vftable);
    set_vftable(&field_b4, &Class_0073494c::vftable);
    if (field_b4.elements) {
        Class_00734964 *line = field_b4.elements;
        for (int n = field_b4.count; n; n--, line++)
            line->deleting_destructor(0);
        deallocate(field_b4.elements);
        field_b4.elements = 0;
    }
    set_vftable(&field_b4, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int LabPage::FUN_0050d690(int x, int y, unsigned keys)
{
    if (keys & 2) {
        if (!field_e8) {
            field_e8 = 1;
            field_f0 = x;
            field_f4 = y;
        } else if (!field_ec) {
            if (distance(size_of(field_f0 - x), size_of(field_f4 - y))
                >= (int)(g_screen_scale * 5.0f))
                field_ec = 1;
        }
        if (field_ec && size_of(y - field_f4) >= field_a4 / 2) {
            if (y < field_f4)
                FUN_0050d9d0(0);
            else {
                if (first_line > 0) {
                    first_line -= 2;
                    FUN_0050e080(first_line);
                }
                set_buttons();
            }
            field_f4 = y;
            field_f0 = x;
        }
        return -1;
    }
    field_e8 = 0;
    field_ec = 0;
    return -1;
}

void LabPage::FUN_0050d9d0(int page)
{
    int count = field_fc.count;
    if (field_b0 < count - 1) {
        if (page) {
            if (count % 2)
                count = count / 2 * 2 + 2;
            if (count - field_a8 * 2 - first_line <= field_a8 * 2) {
                first_line = count - field_a8 * 2;
                if (first_line < 0)
                    first_line = 0;
            } else
                first_line += field_a8 * 2;
        } else
            first_line = first_line + 2;
        FUN_0050e080(first_line);
    }
    set_buttons();
}

void LabPage::FUN_0050db50(int on)
{
    up(on);
}

void LabPage::FUN_0050db90(int on)
{
    down(on);
}

void LabPage::FUN_0050dbd0()
{
    set_buttons();
}

void LabPage::FUN_0050dcb0(int line)
{
    if (line < field_fc.count)
        g_interface->FUN_0048d330(field_fc.elements[line]);
}

void LabPage::FUN_0050dce0(int line)
{
    if (line < field_fc.count)
        g_interface->FUN_0048d390(field_fc.elements[line]);
}

void LabPage::FUN_0050dd10(int line)
{
    if (line < field_fc.count)
        g_interface->FUN_0048d3f0(field_fc.elements[line]);
}

extern "C" NumberArray DAT_00780bb8;        // 0x50dd40's, kept between its calls: the items
extern "C" ResearchQueue DAT_00780ba0;      // and the queue's entries

extern "C" void __cdecl FUN_0050e000()
{
    destroy_array(DAT_00780ba0, &Class_00730a98::vftable);
}

extern "C" void __cdecl FUN_0050e040()
{
    destroy_array(DAT_00780bb8, &Class_0072b6b0::vftable);
}

__forceinline void LabPage::items_of_kind(NumberArray *out, int kind)
{
    SortedNumberArray *items = g_interface->get_part()->FUN_004c96a0();
    empty(*out);
    int count = items->count;
    for (int i = 0; i < count; i++) {
        int item = items->elements[i];
        if (g_parameters.items.elements[item].field_24 == kind)
            out->add_sized(item);
    }
}

__forceinline void LabPage::queue_of_kind(ResearchQueue *out, int kind)
{
    ResearchQueue *queue = g_interface->get_part()->FUN_004c96b0();
    empty(*out);
    int count = queue->count;
    int i;
    for (i = 0; i < count; i++) {
        if (g_parameters.items.elements[queue->elements[i].field_0].field_24 == kind)
            out->add(queue->elements[i]);
    }
}

void LabPage::FUN_0050dd40(int all)
{
    if (!(DAT_00780bcc & 1)) {
        DAT_00780bcc |= 1;
        start_array(DAT_00780bb8, &NumberArray::vftable);
        atexit(FUN_0050e040);
    }
    if (!(DAT_00780bcc & 2)) {
        DAT_00780bcc |= 2;
        start_array(DAT_00780ba0, &ResearchQueue::vftable);
        atexit(FUN_0050e000);
    }
    int changed = 0;
    empty(DAT_00780bb8);
    empty(DAT_00780ba0);
    items_of_kind(&DAT_00780bb8, field_f8);
    queue_of_kind(&DAT_00780ba0, field_f8);
    if (!all) {
        changed = DAT_00780ba0.count != field_110.count
            || (DAT_00780ba0.elements && field_110.elements
                && memcmp(DAT_00780ba0.elements, field_110.elements,
                          DAT_00780ba0.count * sizeof(ResearchQueueEntry)));
    }
    if (DAT_00780bb8.count != field_fc.count || all) {
        copy_words(field_fc, DAT_00780bb8);
        copy_queue(field_110, DAT_00780ba0);
        FUN_0050e080(first_line);
        if (field_fc.count <= field_a8 * 2) {
            up(0);
            FUN_0050db90(0);
        } else {
            if (first_line > 0)
                FUN_0050db50(1);
            else
                FUN_0050db50(0);
            if (field_b0 < field_fc.count - 1)
                FUN_0050db90(1);
            else
                FUN_0050db90(0);
        }
    } else if (changed
               || (DAT_00780bb8.elements && field_fc.elements
                   && memcmp(DAT_00780bb8.elements, field_fc.elements,
                             field_fc.count * sizeof(int))))
        FUN_0050e360(&DAT_00780bb8, &DAT_00780ba0, changed);
    empty(DAT_00780bb8);
    empty(DAT_00780ba0);
}

extern "C" int __stdcall FUN_0050ec10(int item, const ResearchQueue *queue)
{
    for (int i = 0; i < queue->count; i++) {
        if (item == queue->elements[i].field_0)
            return i;
    }
    return -1;
}

Class_00734964 *Class_00734964::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00734964::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void Class_00734964::FUN_0050f870(Dialog *window)
{
    Control *control = (Control *)window->control(field_18 + 0x6500);
    if (control)
        control->close();
    MeshButton *button = (MeshButton *)window->control(field_18 + 0x6580);
    if (button) {
        control = (Control *)button->field_84->control(field_18 + 0x6880);
        if (control)
            control->close();
        button->close();
    }
    control = (Control *)window->control(field_18 + 0x6600);
    if (control)
        control->close();
    control = (Control *)window->control(field_18 + 0x6680);
    if (control)
        control->close();
    control = (Control *)window->control(field_18 + 0x6700);
    if (control)
        control->close();
    control = (Control *)window->control(field_18 + 0x6780);
    if (control)
        control->close();
    control = (Control *)window->control(field_18 + 0x6800);
    if (control)
        control->close();
}

// --- texts ----------------------------------------------------------------------

STATIC_TEXT(DAT_00780b3c, FUN_00510dd0)
STATIC_TEXT(DAT_00780b38, FUN_00510da0)
STATIC_TEXT(DAT_00780b34, FUN_00510d70)

// A time, in minutes and seconds; it returns the seconds
extern "C" int __stdcall research_time_text(int time, int seconds, WideText *out)
{
    time /= g_ticks_a_second;
    if (time < 60) {
        START_STATIC(DAT_00780b3c, DAT_00780b40, 1, FUN_00510dd0)
        look_up(DAT_00780b3c, "translateResearchesTimeSec");
        format_wide(out, DAT_00780b3c.buffer->text, time);
    } else if (seconds || time % 60) {
        START_STATIC(DAT_00780b38, DAT_00780b40, 2, FUN_00510da0)
        look_up(DAT_00780b38, "translateResearchesTimeMinSec");
        format_wide(out, DAT_00780b38.buffer->text, time / 60, time % 60);
    } else {
        START_STATIC(DAT_00780b34, DAT_00780b40, 4, FUN_00510d70)
        look_up(DAT_00780b34, "translateResearchesTimeMin");
        format_wide(out, DAT_00780b34.buffer->text, time / 60);
    }
    return time;
}

STATIC_TEXT(DAT_00780b2c, FUN_00510ff0)
STATIC_TEXT(DAT_00780b28, FUN_00510fc0)
STATIC_TEXT(DAT_00780b24, FUN_00510f90)

// A string let go of and another shared, its count written once
static __forceinline void take_text(WideText *to, const WideText &from)
{
    WideText::Buffer *buffer = to->buffer;
    if (buffer && --buffer->references == 0)
        deallocate(buffer);
    to->buffer = from.buffer;
    from.buffer->references++;
}

// What an entry of the queue is doing, by its +4
extern "C" void __stdcall FUN_00510e00(int state, WideText *out)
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
static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata
extern "C" BYTE DAT_00780be4;

// How high a line is, with that space (__stdcall)
extern "C" int __stdcall FUN_00510a50(Dialog *window);

STATIC_TEXT(DAT_00780be0, FUN_0050d0a0)
STATIC_TEXT(DAT_00780bdc, FUN_0050d070)
STATIC_TEXT(DAT_00780bd8, FUN_0050d040)
STATIC_TEXT(DAT_00780bd4, FUN_0050d010)

static __forceinline void drop(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer && --buffer->references == 0)
        deallocate(buffer);
}

// How many rows there's room for, with a space around the controls
#define FIT(border)                                                                     \
    DAT_00780bd0 = (int)(g_screen_scale * border);                                      \
    field_a4 = FUN_00510a50(this);                                                      \
    field_a8 = ((int)(g_screen_scale * -7.0f) - (int)(g_screen_scale * 4.0f) - area.top  \
                - buttons + area.bottom)                                                \
        / (field_a4 - (int)(g_screen_scale * -7.0f));

int LabPage::FUN_0050cba0(TabControl *tabs, int index, int kind)
{
    RECT area = {0, 0, 0, 0};
    WideText name;
    name.init();
    field_f8 = kind;
    tabs->place_inside_frame(&area);
    FUN_0063a510(0x10000001, &area, 0);
    switch (field_f8) {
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
    if (tabs->page_index >= 0) {
        LabPage *shown = (LabPage *)tabs->pages.elements[tabs->page_index];
        if (shown) {
            shown->field_94 = 0;
            shown->FUN_0050d990(0);
        }
    }
    if (!tabs->insert_page(index, this, name.buffer->text, 0)) {
        drop(name);
        return 0;
    }
    place_inside_frame(&area);
    int buttons = g_looks[44]->height;
    field_a0 = (area.right + (int)(g_screen_scale * -7.0f) * 3 - area.left) / 2;
    FIT(4.0f)
    int rows = field_a8;
    if (rows < 4) {
        FIT(3.0f)
        if (field_a8 == rows) {
            FIT(4.0f)
        }
    }
    FUN_0050d0d0();
    first_line = 0;
    FUN_0050dd40(1);
    drop(name);
    return 1;
}

// Where a line goes, two to a row
#define PLACE(at, number)                                                               \
    {                                                                                   \
        int space = (int)(g_screen_scale * -7.0f);                                       \
        at.left = (field_a0 - space) * ((number) % 2) - space + area.left;              \
        at.right = field_a0 + at.left;                                                  \
        at.top = (field_a4 - space) * ((number) / 2) - space + area.top;                \
        at.bottom = field_a4 + at.top;                                                  \
    }

void LabPage::FUN_0050e080(int first)
{
    int room = field_a8 * 2;
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    if (field_fc.count <= room)
        first = 0;
    first_line = first;
    int i;
    int count = field_b4.count;
    for (i = 0; i < count; i++)
        field_b4.elements[i].FUN_0050f870(this);
    if (field_b4.count > 0) {
        Class_00734964 *line = field_b4.elements;
        for (int n = field_b4.count; n; n--, line++)
            line->deleting_destructor(0);
        field_b4.count = 0;
    }
    FUN_0050d8b0();
    place_inside_frame(&area);
    count = field_fc.count;
    int number = 0;
    for (i = first_line; i < count; i++, number++) {
        if (number >= room)
            break;
        Class_00734964 line;
        PLACE(at, number)
        ControlTip *tip = line.FUN_0050ec70(this, &at, field_c8, field_e4, number,
                                            field_fc.elements[i],
                                            entry(field_fc.elements[i], &field_110));
        field_b4.add(line);
        if (!field_94 && field_c8)
            tip->FUN_0063ac10(0);
        if (field_c8)
            field_cc.add_window(tip);
    }
    field_b0 = i - 1;
}

// A line's tip closed and another put in its place
#define NEW_TIP(line, tip, test)                                                        \
    {                                                                                   \
        if (field_cc.elements[line - first_line]                                        \
            && field_cc.elements[line - first_line]->FUN_00546c50_s3())                 \
            field_cc.elements[line - first_line]->FUN_0063aa60();                       \
        {                                                                               \
            ControlTip *none = 0;                                                       \
            set_window(field_cc.elements[line - first_line], none);                     \
            ControlTip **slot = &field_cc.elements[line - first_line];                  \
            ControlTip *old = *slot;                                                    \
            *slot = tip;                                                                \
            if (test)                                                                   \
                tip->references++;                                                      \
            if (old && --old->references == 0)                                          \
                old->deleting_destructor(1);                                            \
        }                                                                               \
    }

void LabPage::FUN_0050e360(NumberArray *items, ResearchQueue *queue, int changed)
{
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    place_inside_frame(&area);
    int count = items->count;
    for (int i = 0; i < count; i++) {
        if (items->elements[i] != field_fc.elements[i]) {
            field_fc.elements[i] = items->elements[i];
            if (i < first_line || i > field_b0)
                continue;
            field_b4.elements[i - first_line].FUN_0050f870(this);
            int number = i - first_line;
            PLACE(at, number)
            ControlTip *tip = field_b4.elements[number].FUN_0050ec70(
                this, &at, field_c8, field_e4, number, field_fc.elements[i],
                entry(field_fc.elements[i], queue));
            if (!field_94 && field_c8)
                tip->FUN_0063ac10(0);
            if (field_c8)
                NEW_TIP(i, tip, tip)
        } else if (changed) {
            int item = field_fc.elements[i];
            int before = find(item, &field_110);
            int now = find(item, queue);
            if ((before == -1 && now == -1) || i < first_line || i > field_b0)
                continue;
            ControlTip *tip = field_b4.elements[i - first_line].FUN_0050f9a0(
                this, field_c8, field_e4, item, now == -1 ? 0 : &queue->elements[now]);
            if (tip) {
                if (!field_94)
                    tip->FUN_0063ac10(0);
                NEW_TIP(i, tip, 1)
            }
        }
    }
    if (changed)
        field_110.copy_inline(queue);
}

// --- what it's told ---------------------------------------------------------------

extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one
extern "C" int DAT_007465b4;            // 1: the right button goes on to the next tab

int LabPage::FUN_0050d300(unsigned message, int id, int where)
{
    switch (message) {
    default:
        return 0;
    case 0x205: {
        if (!field_ec) {
            int count = field_b0 - first_line + 1;
            for (int i = 0; i < count; i++) {
                Window *button = control(i + 0x6580);
                if (!button)
                    continue;
                POINT at;
                at.x = LOWORD(where);
                at.y = HIWORD(where);
                if (PtInRect(&button->screen_place, at)) {
                    int line = first_line + i;
                    if (line < field_fc.count
                        && FUN_0050ec10(field_fc.elements[line], &field_110) != -1)
                        FUN_0050dce0(line);
                    return 1;
                }
            }
            if (DAT_007465b4) {
                int next = -1;
                int shown = tabs()->page_index;
                if (shown < tabs()->labels.count - 1)
                    next = tabs()->page_index + 1;
                else if (tabs()->labels.count > 0)
                    next = 0;
                if (next != -1) {
                    if (tabs()->page_index != -1 && tabs()->page_index != next) {
                        ((LabPage *)tabs()->current())->show_tips(0);
                        if (tabs()->page(next))
                            ((LabPage *)tabs()->page(next))->show_tips(1);
                    }
                    ((TabControl *)parent())->FUN_00639e80(next);
                    return 0;
                }
            }
            break;
        }
        field_ec = 0;
        field_e8 = 0;
        break;
    }
    case 0:
        switch ((unsigned)id) {
        default:
            if ((unsigned)id >= 0x6580 && (short)id <= field_b0 - first_line + 0x6580) {
                int line = first_line + id - 0x6580;
                if (line < field_fc.count) {
                    if (FUN_0050ec10(field_fc.elements[line], &field_110) == -1)
                        FUN_0050dcb0(line);
                    else
                        FUN_0050dd10(line);
                }
                return 1;
            }
            return 0;
        case 0x6017:
            FUN_0050d9d0((DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80));
            return 1;
        case 0x6016: {
            int page = (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80);
            if (first_line > 0) {
                if (page) {
                    first_line -= field_a8 * 2;
                    if (first_line < 0)
                        first_line = 0;
                    FUN_0050e080(first_line);
                } else {
                    first_line -= 2;
                    FUN_0050e080(first_line);
                }
            }
            FUN_0050dbd0();
            return 1;
        }
        }
    }
    return 0;
}
