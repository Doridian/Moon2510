// The researches' pages (src/dialog.h's LabPage): one for each kind
// of item, its lines what can be researched and how far each is.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

extern "C" float g_screen_scale;        // the screen's width in 640ths
extern "C" int g_hide_unusable_arrows;  // 1: buttons that can't scroll are hidden
extern "C" int g_research_tips_shown;   // whether the pages have tips
extern "C" int g_research_numbers_shown;
extern "C" int g_ticks_a_second;        // ticks to a second of the times shown
extern "C" BYTE g_refresh_lab_page_statics, g_research_time_text_statics, g_queue_state_text_statics;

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
    to.set_size_called(from.count, -1, 1);
    int *out = to.elements;
    const int *in = from.elements;
    for (int n = from.count; n; n--)
        *out++ = *in++;
}

// And a queue's (ResearchQueue::copy with this loop's test)
static __forceinline void copy_queue(ResearchQueue &to, const ResearchQueue &from)
{
    to.set_size(from.count, -1, 1);
    ResearchQueueEntry *out = to.elements;
    const ResearchQueueEntry *in = from.elements;
    for (int n = from.count; n; n--)
        *out++ = *in++;
}

LabPage *LabPage::construct()
{
    construct_called();
    start_empty(lines, &LabLineArray::vftable);
    start_empty(tips, &TipArray::vftable);
    start_array(items, &NumberArray::vftable);
    start_array(queue, &ResearchQueue::vftable);
    set_vftable(this, &LabPage::vftable);
    up_button = 0;
    down_button = 0;
    tips_are_on = 0;
    has_tips = g_research_tips_shown;
    hides_scroll_buttons = g_hide_unusable_arrows;
    shows_research_numbers = g_research_numbers_shown;
    right_button_down = 0;
    is_dragging = 0;
    margin = (int)(g_screen_scale * 4.0f);
    return this;
}

LabPage *LabPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &LabPage::vftable);
    close_tips();
    destroy_array(queue, &ResearchQueueBase::vftable);
    destroy_array(items, &NumberArrayBase::vftable);
    set_vftable(&tips, &TipArray::vftable);
    if (tips.elements) {
        ControlTip **tip = tips.elements;
        for (int n = tips.count; n; n--, tip++) {
            if (*tip)
                (*tip)->release_reference();
        }
        deallocate(tips.elements);
        tips.elements = 0;
    }
    set_vftable(&tips, &ArrayRoot::vftable);
    set_vftable(&lines, &LabLineArray::vftable);
    if (lines.elements) {
        LabLine *line = lines.elements;
        for (int n = lines.count; n; n--, line++)
            line->deleting_destructor(0);
        deallocate(lines.elements);
        lines.elements = 0;
    }
    set_vftable(&lines, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int LabPage::own_mouse_moved(int x, int y, unsigned keys)
{
    if (keys & 2) {
        if (!right_button_down) {
            right_button_down = 1;
            press_x = x;
            press_y = y;
        } else if (!is_dragging) {
            if (distance(size_of(press_x - x), size_of(press_y - y))
                >= (int)(g_screen_scale * 5.0f))
                is_dragging = 1;
        }
        if (is_dragging && size_of(y - press_y) >= line_height / 2) {
            if (y < press_y)
                scroll_down(0);
            else {
                if (first_line > 0) {
                    first_line -= 2;
                    show_lines_from(first_line);
                }
                set_buttons();
            }
            press_y = y;
            press_x = x;
        }
        return -1;
    }
    right_button_down = 0;
    is_dragging = 0;
    return -1;
}

void LabPage::scroll_down(int page)
{
    int count = items.count;
    if (last_line < count - 1) {
        if (page) {
            if (count % 2)
                count = count / 2 * 2 + 2;
            if (count - rows_shown * 2 - first_line <= rows_shown * 2) {
                first_line = count - rows_shown * 2;
                if (first_line < 0)
                    first_line = 0;
            } else
                first_line += rows_shown * 2;
        } else
            first_line = first_line + 2;
        show_lines_from(first_line);
    }
    set_buttons();
}

void LabPage::enable_up(int on)
{
    up(on);
}

void LabPage::enable_down(int on)
{
    down(on);
}

void LabPage::refresh_scroll_buttons()
{
    set_buttons();
}

void LabPage::start_item(int line)
{
    if (line < items.count)
        g_interface->give_research_command(items.elements[line]);
}

void LabPage::give_up_item(int line)
{
    if (line < items.count)
        g_interface->give_research_out_command(items.elements[line]);
}

void LabPage::hold_item(int line)
{
    if (line < items.count)
        g_interface->give_research_hold_command(items.elements[line]);
}

extern "C" NumberArray g_shown_research_items;  // LabPage::refresh's, kept between its calls: the items
extern "C" ResearchQueue g_shown_research_queue;  // and the queue's entries

extern "C" void __cdecl destruct_shown_research_queue()
{
    destroy_array(g_shown_research_queue, &ResearchQueueBase::vftable);
}

extern "C" void __cdecl destruct_shown_research_items()
{
    destroy_array(g_shown_research_items, &NumberArrayBase::vftable);
}

__forceinline void LabPage::items_of_kind(NumberArray *out, int kind)
{
    SortedNumberArray *items = g_interface->get_part()->get_open_items();
    empty(*out);
    int count = items->count;
    for (int i = 0; i < count; i++) {
        int item = items->elements[i];
        if (g_parameters.items.elements[item].research_kind == kind)
            out->add_sized(item);
    }
}

__forceinline void LabPage::queue_of_kind(ResearchQueue *out, int kind)
{
    ResearchQueue *queue = g_interface->get_part()->get_research_queue();
    empty(*out);
    int count = queue->count;
    int i;
    for (i = 0; i < count; i++) {
        if (g_parameters.items.elements[queue->elements[i].item_index].research_kind == kind)
            out->add(queue->elements[i]);
    }
}

void LabPage::refresh(int all)
{
    if (!(g_refresh_lab_page_statics & 1)) {
        g_refresh_lab_page_statics |= 1;
        start_array(g_shown_research_items, &NumberArray::vftable);
        atexit(destruct_shown_research_items);
    }
    if (!(g_refresh_lab_page_statics & 2)) {
        g_refresh_lab_page_statics |= 2;
        start_array(g_shown_research_queue, &ResearchQueue::vftable);
        atexit(destruct_shown_research_queue);
    }
    int changed = 0;
    empty(g_shown_research_items);
    empty(g_shown_research_queue);
    items_of_kind(&g_shown_research_items, item_kind);
    queue_of_kind(&g_shown_research_queue, item_kind);
    if (!all) {
        changed = g_shown_research_queue.count != queue.count
            || (g_shown_research_queue.elements && queue.elements
                && memcmp(g_shown_research_queue.elements, queue.elements,
                          g_shown_research_queue.count * sizeof(ResearchQueueEntry)));
    }
    if (g_shown_research_items.count != items.count || all) {
        copy_words(items, g_shown_research_items);
        copy_queue(queue, g_shown_research_queue);
        show_lines_from(first_line);
        if (items.count <= rows_shown * 2) {
            up(0);
            enable_down(0);
        } else {
            if (first_line > 0)
                enable_up(1);
            else
                enable_up(0);
            if (last_line < items.count - 1)
                enable_down(1);
            else
                enable_down(0);
        }
    } else if (changed
               || (g_shown_research_items.elements && items.elements
                   && memcmp(g_shown_research_items.elements, items.elements,
                             items.count * sizeof(int))))
        list_items(&g_shown_research_items, &g_shown_research_queue, changed);
    empty(g_shown_research_items);
    empty(g_shown_research_queue);
}

extern "C" int __stdcall find_in_queue(int item, const ResearchQueue *queue)
{
    for (int i = 0; i < queue->count; i++) {
        if (item == queue->elements[i].item_index)
            return i;
    }
    return -1;
}

LabLine *LabLine::deleting_destructor(unsigned flags)
{
    set_vftable(this, &LabLine::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void LabLine::close_line(Dialog *window)
{
    Control *control = (Control *)window->control(line_number + 0x6500);
    if (control)
        control->close();
    MeshButton *button = (MeshButton *)window->control(line_number + 0x6580);
    if (button) {
        control = (Control *)button->mesh_window->control(line_number + 0x6880);
        if (control)
            control->close();
        button->close();
    }
    control = (Control *)window->control(line_number + 0x6600);
    if (control)
        control->close();
    control = (Control *)window->control(line_number + 0x6680);
    if (control)
        control->close();
    control = (Control *)window->control(line_number + 0x6700);
    if (control)
        control->close();
    control = (Control *)window->control(line_number + 0x6780);
    if (control)
        control->close();
    control = (Control *)window->control(line_number + 0x6800);
    if (control)
        control->close();
}

// --- texts ----------------------------------------------------------------------

STATIC_TEXT(g_researches_time_sec_text, destruct_researches_time_sec_text)
STATIC_TEXT(g_researches_time_min_sec_text, destruct_researches_time_min_sec_text)
STATIC_TEXT(g_researches_time_min_text, destruct_researches_time_min_text)

// A time, in minutes and seconds; it returns the seconds
extern "C" int __stdcall research_time_text(int time, int seconds, WideText *out)
{
    time /= g_ticks_a_second;
    if (time < 60) {
        START_STATIC(g_researches_time_sec_text, g_research_time_text_statics, 1,
                     destruct_researches_time_sec_text)
        look_up(g_researches_time_sec_text, "translateResearchesTimeSec");
        format_wide(out, g_researches_time_sec_text.buffer->text, time);
    } else if (seconds || time % 60) {
        START_STATIC(g_researches_time_min_sec_text, g_research_time_text_statics, 2,
                     destruct_researches_time_min_sec_text)
        look_up(g_researches_time_min_sec_text, "translateResearchesTimeMinSec");
        format_wide(out, g_researches_time_min_sec_text.buffer->text, time / 60, time % 60);
    } else {
        START_STATIC(g_researches_time_min_text, g_research_time_text_statics, 4,
                     destruct_researches_time_min_text)
        look_up(g_researches_time_min_text, "translateResearchesTimeMin");
        format_wide(out, g_researches_time_min_text.buffer->text, time / 60);
    }
    return time;
}

STATIC_TEXT(g_research_status_waiting_text, destruct_research_status_waiting_text)
STATIC_TEXT(g_research_status_paused_text, destruct_research_status_paused_text)
STATIC_TEXT(g_research_status_researching_text, destruct_research_status_researching_text)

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
extern "C" void __stdcall queue_state_text(int state, WideText *out)
{
    switch (state) {
    case 0:
        START_STATIC(g_research_status_waiting_text, g_queue_state_text_statics, 1,
                     destruct_research_status_waiting_text)
        look_up(g_research_status_waiting_text, "translateResearchStatusWaiting");
        take_text(out, g_research_status_waiting_text);
        break;
    case 1:
        START_STATIC(g_research_status_paused_text, g_queue_state_text_statics, 2,
                     destruct_research_status_paused_text)
        look_up(g_research_status_paused_text, "translateResearchStatusPaused");
        take_text(out, g_research_status_paused_text);
        break;
    case 2:
        START_STATIC(g_research_status_researching_text, g_queue_state_text_statics, 4,
                     destruct_research_status_researching_text)
        look_up(g_research_status_researching_text, "translateResearchStatusResearching");
        take_text(out, g_research_status_researching_text);
        break;
    }
}

// --- made, and its lines ----------------------------------------------------------

extern "C" int g_line_margin;           // the space around a line's controls
static CountedObject *const g_null_object_pages = 0;  // 0, in .rdata
extern "C" BYTE g_make_lab_page_statics;

// How high a line is, with that space (__stdcall)
extern "C" int __stdcall lab_line_height(Dialog *window);

STATIC_TEXT(g_tab_chassis_text, destruct_tab_chassis_text)
STATIC_TEXT(g_tab_weapon_text, destruct_tab_weapon_text)
STATIC_TEXT(g_tab_ammo_text, destruct_tab_ammo_text)
STATIC_TEXT(g_tab_special_text, destruct_tab_special_text)

static __forceinline void drop(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer && --buffer->references == 0)
        deallocate(buffer);
}

// How many rows there's room for, with a space around the controls
#define FIT(border)                                                                     \
    g_line_margin = (int)(g_screen_scale * border);                                     \
    line_height = lab_line_height(this);                                                \
    rows_shown = ((int)(g_screen_scale * -7.0f) - (int)(g_screen_scale * 4.0f) - area.top \
                  - buttons + area.bottom)                                              \
        / (line_height - (int)(g_screen_scale * -7.0f));

int LabPage::make_lab_page(TabControl *tabs, int index, int kind)
{
    RECT area = {0, 0, 0, 0};
    WideText name;
    name.init();
    item_kind = kind;
    tabs->place_inside_frame(&area);
    make_inner_dialog(0x10000001, &area, 0);
    switch (item_kind) {
    case 0:
        START_STATIC(g_tab_chassis_text, g_make_lab_page_statics, 1, destruct_tab_chassis_text)
        look_up(g_tab_chassis_text, "translateTabChassis");
        take_text(&name, g_tab_chassis_text);
        break;
    case 1:
        START_STATIC(g_tab_weapon_text, g_make_lab_page_statics, 2, destruct_tab_weapon_text)
        look_up(g_tab_weapon_text, "translateTabWeapon");
        take_text(&name, g_tab_weapon_text);
        break;
    case 2:
        START_STATIC(g_tab_ammo_text, g_make_lab_page_statics, 4, destruct_tab_ammo_text)
        look_up(g_tab_ammo_text, "translateTabAmmo");
        take_text(&name, g_tab_ammo_text);
        break;
    case 3:
        START_STATIC(g_tab_special_text, g_make_lab_page_statics, 8, destruct_tab_special_text)
        look_up(g_tab_special_text, "translateTabSpecial");
        take_text(&name, g_tab_special_text);
        break;
    }
    if (tabs->page_index >= 0) {
        LabPage *shown = (LabPage *)tabs->pages.elements[tabs->page_index];
        if (shown) {
            shown->tips_are_on = 0;
            shown->set_tips_on(0);
        }
    }
    if (!tabs->insert_page(index, this, name.buffer->text, 0)) {
        drop(name);
        return 0;
    }
    place_inside_frame(&area);
    int buttons = g_looks[44]->height;
    line_width = (area.right + (int)(g_screen_scale * -7.0f) * 3 - area.left) / 2;
    FIT(4.0f)
    int rows = rows_shown;
    if (rows < 4) {
        FIT(3.0f)
        if (rows_shown == rows) {
            FIT(4.0f)
        }
    }
    make_scroll_buttons();
    first_line = 0;
    refresh(1);
    drop(name);
    return 1;
}

// Where a line goes, two to a row
#define PLACE(at, number)                                                               \
    {                                                                                   \
        int space = (int)(g_screen_scale * -7.0f);                                       \
        at.left = (line_width - space) * ((number) % 2) - space + area.left;            \
        at.right = line_width + at.left;                                                \
        at.top = (line_height - space) * ((number) / 2) - space + area.top;             \
        at.bottom = line_height + at.top;                                               \
    }

void LabPage::show_lines_from(int first)
{
    int room = rows_shown * 2;
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    if (items.count <= room)
        first = 0;
    first_line = first;
    int i;
    int count = lines.count;
    for (i = 0; i < count; i++)
        lines.elements[i].close_line(this);
    if (lines.count > 0) {
        LabLine *line = lines.elements;
        for (int n = lines.count; n; n--, line++)
            line->deleting_destructor(0);
        lines.count = 0;
    }
    close_tips();
    place_inside_frame(&area);
    count = items.count;
    int number = 0;
    for (i = first_line; i < count; i++, number++) {
        if (number >= room)
            break;
        LabLine line;
        PLACE(at, number)
        ControlTip *tip = line.make_line(this, &at, has_tips, shows_research_numbers, number,
                                         items.elements[i],
                                         entry(items.elements[i], &queue));
        lines.add(line);
        if (!tips_are_on && has_tips)
            tip->set_on(0);
        if (has_tips)
            tips.add_window(tip);
    }
    last_line = i - 1;
}

// A line's tip closed and another put in its place
#define NEW_TIP(line, tip, test)                                                        \
    {                                                                                   \
        if (tips.elements[line - first_line]                                            \
            && tips.elements[line - first_line]->is_window_open())                      \
            tips.elements[line - first_line]->close_tip();                              \
        {                                                                               \
            ControlTip *none = 0;                                                       \
            set_window(tips.elements[line - first_line], none);                         \
            ControlTip **slot = &tips.elements[line - first_line];                      \
            ControlTip *old = *slot;                                                    \
            *slot = tip;                                                                \
            if (test)                                                                   \
                tip->references++;                                                      \
            if (old && --old->references == 0)                                          \
                old->deleting_destructor(1);                                            \
        }                                                                               \
    }

void LabPage::list_items(NumberArray *items, ResearchQueue *queue, int changed)
{
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    place_inside_frame(&area);
    int count = items->count;
    for (int i = 0; i < count; i++) {
        if (items->elements[i] != this->items.elements[i]) {
            this->items.elements[i] = items->elements[i];
            if (i < first_line || i > last_line)
                continue;
            lines.elements[i - first_line].close_line(this);
            int number = i - first_line;
            PLACE(at, number)
            ControlTip *tip = lines.elements[number].make_line(
                this, &at, has_tips, shows_research_numbers, number, this->items.elements[i],
                entry(this->items.elements[i], queue));
            if (!tips_are_on && has_tips)
                tip->set_on(0);
            if (has_tips)
                NEW_TIP(i, tip, tip)
        } else if (changed) {
            int item = this->items.elements[i];
            int before = find(item, &this->queue);
            int now = find(item, queue);
            if ((before == -1 && now == -1) || i < first_line || i > last_line)
                continue;
            ControlTip *tip = lines.elements[i - first_line].refresh_line(
                this, has_tips, shows_research_numbers, item, now == -1 ? 0 : &queue->elements[now]);
            if (tip) {
                if (!tips_are_on)
                    tip->set_on(0);
                NEW_TIP(i, tip, 1)
            }
        }
    }
    if (changed)
        this->queue.copy_inline(queue);
}

// --- what it's told ---------------------------------------------------------------

extern "C" BYTE g_left_shift_key;       // bit 7: the left shift key is down,
extern "C" BYTE g_right_shift_key;      // and the right one
extern "C" int g_right_button_switches_tab;  // 1: the right button goes on to the next tab

int LabPage::page_told(unsigned message, int id, int where)
{
    switch (message) {
    default:
        return 0;
    case WM_RBUTTONUP: {
        if (!is_dragging) {
            int count = last_line - first_line + 1;
            for (int i = 0; i < count; i++) {
                Window *button = control(i + 0x6580);
                if (!button)
                    continue;
                POINT at;
                at.x = LOWORD(where);
                at.y = HIWORD(where);
                if (PtInRect(&button->screen_place, at)) {
                    int line = first_line + i;
                    if (line < items.count
                        && find_in_queue(items.elements[line], &queue) != -1)
                        give_up_item(line);
                    return 1;
                }
            }
            if (g_right_button_switches_tab) {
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
                    ((TabControl *)parent())->show_page(next);
                    return 0;
                }
            }
            break;
        }
        is_dragging = 0;
        right_button_down = 0;
        break;
    }
    case 0:
        switch ((unsigned)id) {
        default:
            if ((unsigned)id >= 0x6580 && (short)id <= last_line - first_line + 0x6580) {
                int line = first_line + id - 0x6580;
                if (line < items.count) {
                    if (find_in_queue(items.elements[line], &queue) == -1)
                        start_item(line);
                    else
                        hold_item(line);
                }
                return 1;
            }
            return 0;
        case 0x6017:
            scroll_down((g_left_shift_key & 0x80) || (g_right_shift_key & 0x80));
            return 1;
        case 0x6016: {
            int page = (g_left_shift_key & 0x80) || (g_right_shift_key & 0x80);
            if (first_line > 0) {
                if (page) {
                    first_line -= rows_shown * 2;
                    if (first_line < 0)
                        first_line = 0;
                    show_lines_from(first_line);
                } else {
                    first_line -= 2;
                    show_lines_from(first_line);
                }
            }
            refresh_scroll_buttons();
            return 1;
        }
        }
    }
    return 0;
}
