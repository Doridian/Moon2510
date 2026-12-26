// A line of a lab's page (src/dialog.h's LabLine): its button with the
// item's picture, its texts, the bar and the tip, made and brought up to date.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "mesh.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"
#include "researchlists.h"

#pragma inline_depth(255)

extern "C" int g_line_margin;           // the space around a line's controls
extern "C" const WCHAR g_empty_wide_text[];  // an empty text
extern "C" float g_animbutton_speed_alpha;  // how a mesh turns while g_animbutton_useconsole is set
extern "C" float g_animbutton_speed_beta;
extern "C" float g_animbutton_speed_phi;
extern "C" BYTE g_make_line_statics, g_refresh_line_statics, g_refresh_line_statics_2;

// The texts of a time and of what an entry of the queue is doing
// (src/researchpages.cpp)
extern "C" int __stdcall research_time_text(int time, int seconds, WideText *out);
extern "C" void __stdcall queue_state_text(int state, WideText *out);

STATIC_TEXT(g_research_cost_text, destruct_research_cost_text)
STATIC_TEXT(g_researches_cost_in_researchlines_2_text, destruct_researches_cost_in_researchlines_2_text)
STATIC_TEXT(g_researches_cost_in_researchlines_1_text, destruct_researches_cost_in_researchlines_1_text)
STATIC_TEXT(g_research_tip_resume_cancel_in_researchlines_1_text,
            destruct_research_tip_resume_cancel_in_researchlines_1_text)
STATIC_TEXT(g_research_tip_pause_cancel_in_researchlines_1_text,
            destruct_research_tip_pause_cancel_in_researchlines_1_text)
STATIC_TEXT(g_research_tip_research_in_researchlines_1_text,
            destruct_research_tip_research_in_researchlines_1_text)

STATIC_TEXT(g_unqueued_line_text, destruct_unqueued_line_text)
STATIC_TEXT(g_researches_cost_in_researchlines_3_text, destruct_researches_cost_in_researchlines_3_text)
STATIC_TEXT(g_research_tip_research_in_researchlines_2_text,
            destruct_research_tip_research_in_researchlines_2_text)
STATIC_TEXT(g_research_time_left_text, destruct_research_time_left_text)
STATIC_TEXT(g_researches_cost_in_researchlines_4_text, destruct_researches_cost_in_researchlines_4_text)
STATIC_TEXT(g_research_tip_resume_cancel_in_researchlines_2_text,
            destruct_research_tip_resume_cancel_in_researchlines_2_text)
STATIC_TEXT(g_research_tip_pause_cancel_in_researchlines_2_text,
            destruct_research_tip_pause_cancel_in_researchlines_2_text)
STATIC_TEXT(g_changed_cost_text, destruct_changed_cost_text)
STATIC_TEXT(g_researches_cost_in_researchlines_5_text, destruct_researches_cost_in_researchlines_5_text)
STATIC_TEXT(g_changed_time_text, destruct_changed_time_text)
STATIC_TEXT(g_changed_queue_number_text, destruct_changed_queue_number_text)
STATIC_TEXT(g_changed_queue_state_text, destruct_changed_queue_state_text)
STATIC_TEXT(g_research_tip_resume_cancel_in_researchlines_3_text,
            destruct_research_tip_resume_cancel_in_researchlines_3_text)
STATIC_TEXT(g_research_tip_pause_cancel_in_researchlines_3_text,
            destruct_research_tip_pause_cancel_in_researchlines_3_text)

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

// A text of the line's: so many lines and spaces down, beside the picture
#define TEXT_AT(place_, number, high)                                                     \
    place_.left = picture.right + g_line_margin;                                          \
    place_.right = place.right - g_line_margin;                                           \
    place_.top = g_line_margin * (number + 1) + line * number + place.top;                \
    place_.bottom = place_.top + high;

// The picture's square at the line's left
#define PICTURE                                                                           \
    picture.bottom = place.bottom - g_line_margin;                                        \
    picture.top = place.top + g_line_margin;                                              \
    picture.left = place.left + g_line_margin;                                            \
    picture.right = picture.bottom - picture.top + picture.left;

// Its number in the queue, at the picture's corner
#define NUMBER(text)                                                                      \
    if (queue_place == -1)                                                                \
        empty_text(text);                                                                 \
    else                                                                                  \
        format_wide(&text, L"%d", queue_place);

#define TIP_TEXT(text, own, guard, bit, destroyed, key)                                   \
    {                                                                                     \
        START_STATIC(own, guard, bit, destroyed)                                          \
        look_up_once(own, key);                                                           \
        share_text(text, own);                                                            \
    }

ControlTip *LabLine::make_line(Dialog *window, const RECT *where, int tips,
                               int numbers, int number, int item,
                               const ResearchQueueEntry *entry)
{
    RECT picture = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    START_STATIC(g_research_cost_text, g_make_line_statics, 1, destruct_research_cost_text)
    ResearchItem *research = &g_parameters.items.elements[item];
    PlayerPart *part = g_interface->get_part();
    this->item = item;
    line_number = number;
    Button *frame = new_button();
    frame->make_by_text(g_empty_wide_text, 0x90000007, where, window, line_number + 0x6500,
                        g_looks[7]);
    frame->place_inside_frame(&place);
    PICTURE
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    button = button ? button->construct() : 0;
    button->make_mesh_button(0x90000000, &picture, window, number + 0x6580, 0);
    if (research->mesh_name) {
        Mesh *meshes[9];
        memset(meshes, 0, sizeof meshes);
        const MeshPose *look = (const MeshPose *)values_of(
            (g_page_poses & 0xffff0000) + research->mesh_pose);
        Mesh *mesh = load_mesh(research->mesh_name);
        if (meshes[0])
            meshes[0]->release_reference();
        meshes[0] = mesh;
        if (g_animbutton_useconsole)
            button->set_meshes(meshes, part->player->colour, g_animbutton_z, g_animbutton_x,
                               g_animbutton_y, g_animbutton_alpha, g_animbutton_beta);
        else
            button->set_meshes(meshes, part->player->colour, look ? look->numbers[2] : 2.0f,
                               look ? look->numbers[0] : 0.0f, look ? look->numbers[1] : 0.0f,
                               look ? look->numbers[3] : 0.0f, look ? look->numbers[4] : 1.0f);
        if (g_animbutton_useconsole)
            button->set_turning(g_animbutton_speed_alpha, g_animbutton_speed_beta, g_animbutton_speed_phi);
        else
            button->set_turning(0.125f, 0.0f, 0.0f);
        Mesh **end = &meshes[9];
        for (int i = 9; i; i--)
            if (*--end)
                (*end)->release_reference();
    }
    int line = g_looks[2]->found_font_first(0)->line();
    TEXT_AT(at, 0, line)
    TextControl *label = new_label();
    {
        ByteText key;
        key.make("translate");
        key.append(research->name);
        look_up_text(&g_research_cost_text, key.buffer->text);
        key.release();
    }
    label->make_text(g_research_cost_text.chars(), 0x9000000c, &at, window, number + 0x6600,
                     g_looks[2]);
    TEXT_AT(at, 1, line)
    if (entry) {
        START_STATIC(g_researches_cost_in_researchlines_1_text, g_make_line_statics, 4,
                     destruct_researches_cost_in_researchlines_1_text)
        look_up_once(g_researches_cost_in_researchlines_1_text, "translateResearchesCost");
        format_wide(&g_research_cost_text, g_researches_cost_in_researchlines_1_text.chars(), entry->cost
                    - entry->paid);
    } else {
        START_STATIC(g_researches_cost_in_researchlines_2_text, g_make_line_statics, 2,
                     destruct_researches_cost_in_researchlines_2_text)
        look_up_once(g_researches_cost_in_researchlines_2_text, "translateResearchesCost");
        format_wide(&g_research_cost_text, g_researches_cost_in_researchlines_2_text.chars(),
                    research->get_cost());
    }
    new_label()->make_text(g_research_cost_text.chars(), 0x9000000c, &at, window, number + 0x6680,
                           g_looks[2]);
    TEXT_AT(at, 2, line)
    if (entry)
        shown_time = research_time_text(entry->time_left, 1, &g_research_cost_text);
    else
        research_time_text(part->time_at_research_rate(research->get_time()), 0, &g_research_cost_text);
    new_label()->make_text(g_research_cost_text.chars(), 0x9000000c, &at, window, number + 0x6700,
                           g_looks[2]);
    if (entry) {
        is_queued = 1;
        queue_state = entry->queue_state;
        ticks_left = entry->time_left;
        ticks_whole = entry->whole_time;
        money_left = entry->cost - entry->paid;
        queue_place = entry->queue_number;
        TEXT_AT(at, 3, line)
        queue_state_text(entry->queue_state, &g_research_cost_text);
        new_label()->make_text(g_research_cost_text.chars(), 0x9000000c, &at, window, number + 0x6780,
                               g_looks[2]);
        if (numbers) {
            int height = g_looks[52]->found_font_freed(0)->line();
            button->place_inside_frame(&at);
            at.top = at.bottom - height;
            at.left = at.right - (at.right - at.left) / 2;
            NUMBER(g_research_cost_text)
            new_label()->make_text(g_research_cost_text.chars(), 0x90000002, &at, button->mesh_window,
                                   number + 0x6880, g_looks[52]);
        }
        TEXT_AT(at, 4, g_looks[17]->height)
        ProgressBar *bar = new_bar();
        bar->make_progress_bar(0x90800000, &at, window, number + 0x6800, 0);
        bar->set_range(0, entry->whole_time);
        bar->set_value(entry->whole_time - entry->time_left);
    } else {
        is_queued = 0;
        queue_state = -1;
        ticks_left = -1;
        ticks_whole = -1;
        shown_time = -1;
        money_left = -1;
        queue_place = -1;
    }
    if (!tips)
        return 0;
    ControlTip *tip = new_tip();
    if (entry) {
        if (entry->queue_state == RESEARCH_IS_HELD)
            TIP_TEXT(g_research_cost_text, g_research_tip_resume_cancel_in_researchlines_1_text,
                     g_make_line_statics, 8, destruct_research_tip_resume_cancel_in_researchlines_1_text,
                     "translateResearchTipResumeCancel")
        else
            TIP_TEXT(g_research_cost_text, g_research_tip_pause_cancel_in_researchlines_1_text,
                     g_make_line_statics, 0x10, destruct_research_tip_pause_cancel_in_researchlines_1_text,
                     "translateResearchTipPauseCancel")
    } else
        TIP_TEXT(g_research_cost_text, g_research_tip_research_in_researchlines_1_text, g_make_line_statics,
                 0x20, destruct_research_tip_research_in_researchlines_1_text,
                 "translateResearchTipResearch")
    tip->make_for_control(g_research_cost_text.chars(), button, 1, 0, 0);
    return tip;
}

// A control of the line's by its number's place, and its text set
#define SET_TEXT(id, text)                                                                \
    {                                                                                     \
        Control *control = (Control *)window->control(line_number + id);                  \
        if (control)                                                                      \
            control->set_text(&text);                                                     \
    }
#define CLOSE(id)                                                                         \
    {                                                                                     \
        Control *control = (Control *)window->control(line_number + id);                  \
        if (control)                                                                      \
            control->close();                                                             \
    }

// The tip made for the button, or for its place without one
#define SHOW_TIP(tip, text)                                                               \
    {                                                                                     \
        Control *over = (Control *)window->control(line_number + 0x6580);                 \
        if (over)                                                                         \
            tip->make_for_control(text.chars(), over, 1, 0, 0);                           \
        else                                                                              \
            tip->make_tip(text.chars(), &picture, 1, 0, 0, 0);                            \
    }

// The place in the queue taken from the picture
static __forceinline void remove_number(LabLine *line, Dialog *window, int numbers)
{
    if (numbers) {
        MeshButton *button = (MeshButton *)window->control(line->line_number + 0x6580);
        if (button) {
            Control *control =
                (Control *)button->mesh_window->control(line->line_number + 0x6880);
            if (control)
                control->close();
        }
    }
}

ControlTip *LabLine::refresh_line(Dialog *window, int tips, int numbers,
                                  int item, const ResearchQueueEntry *entry)
{
    if (!entry) {
        if (!is_queued)
            return 0;
        RECT picture = {0, 0, 0, 0};
        START_STATIC(g_unqueued_line_text, g_refresh_line_statics, 1, destruct_unqueued_line_text)
        is_queued = 0;
        queue_state = -1;
        ticks_left = -1;
        ticks_whole = -1;
        shown_time = -1;
        money_left = -1;
        queue_place = -1;
        ResearchItem *research = &g_parameters.items.elements[this->item];
        PlayerPart *part = g_interface->get_part();
        START_STATIC(g_researches_cost_in_researchlines_3_text, g_refresh_line_statics, 2,
                     destruct_researches_cost_in_researchlines_3_text)
        look_up_once(g_researches_cost_in_researchlines_3_text, "translateResearchesCost");
        format_wide(&g_unqueued_line_text, g_researches_cost_in_researchlines_3_text.chars(),
                    research->get_cost());
        SET_TEXT(0x6680, g_unqueued_line_text)
        research_time_text(part->time_at_research_rate(research->get_time()), 0, &g_unqueued_line_text);
        SET_TEXT(0x6700, g_unqueued_line_text)
        CLOSE(0x6780)
        remove_number(this, window, numbers);
        CLOSE(0x6800)
        if (!tips)
            return 0;
        PICTURE
        ControlTip *tip = new_tip();
        TIP_TEXT(g_unqueued_line_text, g_research_tip_research_in_researchlines_2_text,
                 g_refresh_line_statics, 4,
                 destruct_research_tip_research_in_researchlines_2_text,
                 "translateResearchTipResearch")
        SHOW_TIP(tip, g_unqueued_line_text)
        return tip;
    }
    if (!is_queued) {
        RECT picture = {0, 0, 0, 0};
        RECT at = {0, 0, 0, 0};
        START_STATIC(g_research_time_left_text, g_refresh_line_statics, 8, destruct_research_time_left_text)
        is_queued = 1;
        queue_state = entry->queue_state;
        ticks_left = entry->time_left;
        ticks_whole = entry->whole_time;
        money_left = entry->cost - entry->paid;
        queue_place = entry->queue_number;
        START_STATIC(g_researches_cost_in_researchlines_4_text, g_refresh_line_statics, 0x10,
                     destruct_researches_cost_in_researchlines_4_text)
        look_up_once(g_researches_cost_in_researchlines_4_text, "translateResearchesCost");
        format_wide(&g_research_time_left_text, g_researches_cost_in_researchlines_4_text.chars(),
                    money_left);
        SET_TEXT(0x6680, g_research_time_left_text)
        shown_time = research_time_text(entry->time_left, 1, &g_research_time_left_text);
        SET_TEXT(0x6700, g_research_time_left_text)
        int line = g_looks[2]->found_font(0)->line();
        PICTURE
        if (numbers) {
            MeshButton *button = (MeshButton *)window->control(line_number + 0x6580);
            if (button) {
                int height = g_looks[52]->found_font(0)->line();
                button->place_inside_frame(&at);
                at.top = at.bottom - height;
                at.left = at.right - (at.right - at.left) / 2;
                NUMBER(g_research_time_left_text)
                new_label()->make_text(g_research_time_left_text.chars(), 0x90000002, &at,
                                       button->mesh_window, line_number + 0x6880, g_looks[52]);
            }
        }
        TEXT_AT(at, 3, line)
        queue_state_text(entry->queue_state, &g_research_time_left_text);
        new_label()->make_text(g_research_time_left_text.chars(), 0x9000000c, &at, window,
                               line_number + 0x6780, g_looks[2]);
        TEXT_AT(at, 4, g_looks[17]->height)
        ProgressBar *bar = new_bar();
        bar->make_progress_bar(0x90800000, &at, window, line_number + 0x6800, 0);
        bar->set_range(0, entry->whole_time);
        bar->set_value(entry->whole_time - entry->time_left);
        if (!tips)
            return 0;
        ControlTip *tip = new_tip();
        if (entry->queue_state == RESEARCH_IS_HELD)
            TIP_TEXT(g_research_time_left_text, g_research_tip_resume_cancel_in_researchlines_2_text,
                     g_refresh_line_statics, 0x20,
                     destruct_research_tip_resume_cancel_in_researchlines_2_text,
                     "translateResearchTipResumeCancel")
        else
            TIP_TEXT(g_research_time_left_text, g_research_tip_pause_cancel_in_researchlines_2_text,
                     g_refresh_line_statics, 0x40, destruct_research_tip_pause_cancel_in_researchlines_2_text,
                     "translateResearchTipPauseCancel")
        SHOW_TIP(tip, g_research_time_left_text)
        return tip;
    }
    int cost = entry->cost - entry->paid;
    if (cost != money_left) {
        money_left = cost;
        START_STATIC(g_changed_cost_text, g_refresh_line_statics, 0x80, destruct_changed_cost_text)
        START_STATIC(g_researches_cost_in_researchlines_5_text, g_refresh_line_statics_2, 1,
                     destruct_researches_cost_in_researchlines_5_text)
        look_up_once(g_researches_cost_in_researchlines_5_text, "translateResearchesCost");
        format_wide(&g_changed_cost_text, g_researches_cost_in_researchlines_5_text.chars(), money_left);
        SET_TEXT(0x6680, g_changed_cost_text)
    }
    if (entry->whole_time != ticks_whole) {
        ticks_whole = entry->whole_time;
        ProgressBar *bar = (ProgressBar *)window->control(line_number + 0x6800);
        if (bar)
            bar->set_range(0, ticks_whole);
    }
    if (entry->time_left != ticks_left) {
        ticks_left = entry->time_left;
        START_STATIC(g_changed_time_text, g_refresh_line_statics_2, 2, destruct_changed_time_text)
        int time = research_time_text(entry->time_left, 1, &g_changed_time_text);
        if (shown_time != time) {
            shown_time = time;
            SET_TEXT(0x6700, g_changed_time_text)
        }
        ProgressBar *bar = (ProgressBar *)window->control(line_number + 0x6800);
        if (bar)
            bar->set_value(ticks_whole - ticks_left);
    }
    if (numbers && entry->queue_number != queue_place) {
        queue_place = entry->queue_number;
        START_STATIC(g_changed_queue_number_text, g_refresh_line_statics_2, 4,
                     destruct_changed_queue_number_text)
        MeshButton *button = (MeshButton *)window->control(line_number + 0x6580);
        if (button) {
            Control *control =
                (Control *)button->mesh_window->control(line_number + 0x6880);
            if (control) {
                NUMBER(g_changed_queue_number_text)
                control->set_text(&g_changed_queue_number_text);
            }
        }
    }
    if (entry->queue_state == queue_state)
        return 0;
    START_STATIC(g_changed_queue_state_text, g_refresh_line_statics_2, 8, destruct_changed_queue_state_text)
    queue_state_text(entry->queue_state, &g_changed_queue_state_text);
    SET_TEXT(0x6780, g_changed_queue_state_text)
    ControlTip *tip = 0;
    if ((queue_state == RESEARCH_IS_HELD || entry->queue_state == RESEARCH_IS_HELD) && tips) {
        RECT picture;
        PICTURE
        tip = new_tip();
        if (entry->queue_state == RESEARCH_IS_HELD)
            TIP_TEXT(g_changed_queue_state_text, g_research_tip_resume_cancel_in_researchlines_3_text,
                     g_refresh_line_statics_2, 0x10,
                     destruct_research_tip_resume_cancel_in_researchlines_3_text,
                     "translateResearchTipResumeCancel")
        else
            TIP_TEXT(g_changed_queue_state_text, g_research_tip_pause_cancel_in_researchlines_3_text,
                     g_refresh_line_statics_2, 0x20,
                     destruct_research_tip_pause_cancel_in_researchlines_3_text,
                     "translateResearchTipPauseCancel")
        SHOW_TIP(tip, g_changed_queue_state_text)
    }
    queue_state = entry->queue_state;
    return tip;
}
