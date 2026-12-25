// A line of a lab's page (src/dialog.h's Class_00734964): its button with the
// item's picture, its texts, the bar and the tip, made and brought up to date.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "mesh.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

#pragma inline_depth(255)

extern "C" int DAT_00780bd0;            // the space around a line's controls
extern "C" const WCHAR g_empty_wide_text[];  // an empty text
extern "C" float DAT_00746564;          // how a mesh turns while DAT_0078143c is set
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;
extern "C" BYTE DAT_00780b9c, DAT_00780b80, DAT_00780b5c;

// The texts of a time and of what an entry of the queue is doing
// (src/researchpages.cpp)
extern "C" int __stdcall research_time_text(int time, int seconds, WideText *out);
extern "C" void __stdcall FUN_00510e00(int state, WideText *out);

STATIC_TEXT(DAT_00780b98, FUN_0050f840)
STATIC_TEXT(DAT_00780b94, FUN_0050f810)
STATIC_TEXT(DAT_00780b90, FUN_0050f7e0)
STATIC_TEXT(DAT_00780b8c, FUN_0050f7b0)
STATIC_TEXT(DAT_00780b88, FUN_0050f780)
STATIC_TEXT(DAT_00780b84, FUN_0050f750)

STATIC_TEXT(DAT_00780b7c, FUN_00510a20)
STATIC_TEXT(DAT_00780b78, FUN_005109f0)
STATIC_TEXT(DAT_00780b74, FUN_005109c0)
STATIC_TEXT(DAT_00780b70, FUN_00510990)
STATIC_TEXT(DAT_00780b6c, FUN_00510960)
STATIC_TEXT(DAT_00780b68, FUN_00510930)
STATIC_TEXT(DAT_00780b64, FUN_00510900)
STATIC_TEXT(DAT_00780b60, FUN_005108d0)
STATIC_TEXT(DAT_00780b58, FUN_005108a0)
STATIC_TEXT(DAT_00780b54, FUN_00510870)
STATIC_TEXT(DAT_00780b50, FUN_00510840)
STATIC_TEXT(DAT_00780b4c, FUN_00510810)
STATIC_TEXT(DAT_00780b48, FUN_005107e0)
STATIC_TEXT(DAT_00780b44, FUN_005107b0)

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
#define TEXT_AT(place, number, high)                                                      \
    place.left = picture.right + DAT_00780bd0;                                            \
    place.right = field_4.right - DAT_00780bd0;                                           \
    place.top = DAT_00780bd0 * (number + 1) + line * number + field_4.top;                \
    place.bottom = place.top + high;

// The picture's square at the line's left
#define PICTURE                                                                           \
    picture.bottom = field_4.bottom - DAT_00780bd0;                                       \
    picture.top = field_4.top + DAT_00780bd0;                                             \
    picture.left = field_4.left + DAT_00780bd0;                                           \
    picture.right = picture.bottom - picture.top + picture.left;

// Its number in the queue, at the picture's corner
#define NUMBER(text)                                                                      \
    if (field_34 == -1)                                                                   \
        empty_text(text);                                                                 \
    else                                                                                  \
        format_wide(&text, L"%d", field_34);

#define TIP_TEXT(text, own, guard, bit, destroyed, key)                                   \
    {                                                                                     \
        START_STATIC(own, guard, bit, destroyed)                                          \
        look_up_once(own, key);                                                           \
        share_text(text, own);                                                            \
    }

ControlTip *Class_00734964::FUN_0050ec70(Dialog *window, const RECT *where, int tips,
                                         int numbers, int number, int item,
                                         const ResearchQueueEntry *entry)
{
    RECT picture = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    START_STATIC(DAT_00780b98, DAT_00780b9c, 1, FUN_0050f840)
    ResearchItem *research = &g_parameters.items.elements[item];
    PlayerPart *part = g_interface->get_part();
    field_14 = item;
    field_18 = number;
    Button *frame = new_button();
    frame->LS_00639810(g_empty_wide_text, 0x90000007, where, window, field_18 + 0x6500,
                       g_looks[7]);
    frame->place_inside_frame(&field_4);
    PICTURE
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    button = button ? button->construct() : 0;
    button->FUN_0062e490(0x90000000, &picture, window, number + 0x6580, 0);
    if (research->field_28) {
        Mesh *meshes[9];
        memset(meshes, 0, sizeof meshes);
        const Type_004e4970 *look = (const Type_004e4970 *)values_of(
            (DAT_00746568 & 0xffff0000) + research->field_2c);
        Mesh *mesh = load_mesh(research->field_28);
        if (meshes[0])
            meshes[0]->release_reference();
        meshes[0] = mesh;
        if (DAT_0078143c)
            button->FUN_0062ec80(meshes, part->player->colour, DAT_0074655c, DAT_00746554,
                                 DAT_00746558, DAT_00781440, DAT_00746560);
        else
            button->FUN_0062ec80(meshes, part->player->colour, look ? look->field_0[2] : 2.0f,
                                 look ? look->field_0[0] : 0.0f, look ? look->field_0[1] : 0.0f,
                                 look ? look->field_0[3] : 0.0f, look ? look->field_0[4] : 1.0f);
        if (DAT_0078143c)
            button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
        else
            button->FUN_0062ed00(0.125f, 0.0f, 0.0f);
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
        key.append(research->field_1c);
        look_up_text(&DAT_00780b98, key.buffer->text);
        key.release();
    }
    label->make_text(DAT_00780b98.chars(), 0x9000000c, &at, window, number + 0x6600,
                     g_looks[2]);
    TEXT_AT(at, 1, line)
    if (entry) {
        START_STATIC(DAT_00780b90, DAT_00780b9c, 4, FUN_0050f7e0)
        look_up_once(DAT_00780b90, "translateResearchesCost");
        format_wide(&DAT_00780b98, DAT_00780b90.chars(), entry->field_1c - entry->field_8);
    } else {
        START_STATIC(DAT_00780b94, DAT_00780b9c, 2, FUN_0050f810)
        look_up_once(DAT_00780b94, "translateResearchesCost");
        format_wide(&DAT_00780b98, DAT_00780b94.chars(), research->FUN_00531eb0());
    }
    new_label()->make_text(DAT_00780b98.chars(), 0x9000000c, &at, window, number + 0x6680,
                           g_looks[2]);
    TEXT_AT(at, 2, line)
    if (entry)
        field_2c = research_time_text(entry->field_20, 1, &DAT_00780b98);
    else
        research_time_text(part->FUN_004c96c0(research->FUN_00531f20()), 0, &DAT_00780b98);
    new_label()->make_text(DAT_00780b98.chars(), 0x9000000c, &at, window, number + 0x6700,
                           g_looks[2]);
    if (entry) {
        field_1c = 1;
        field_30 = entry->field_4;
        field_24 = entry->field_20;
        field_28 = entry->field_24;
        field_20 = entry->field_1c - entry->field_8;
        field_34 = entry->field_28;
        TEXT_AT(at, 3, line)
        FUN_00510e00(entry->field_4, &DAT_00780b98);
        new_label()->make_text(DAT_00780b98.chars(), 0x9000000c, &at, window, number + 0x6780,
                               g_looks[2]);
        if (numbers) {
            int height = g_looks[52]->found_font_freed(0)->line();
            button->place_inside_frame(&at);
            at.top = at.bottom - height;
            at.left = at.right - (at.right - at.left) / 2;
            NUMBER(DAT_00780b98)
            new_label()->make_text(DAT_00780b98.chars(), 0x90000002, &at, button->field_84,
                                   number + 0x6880, g_looks[52]);
        }
        TEXT_AT(at, 4, g_looks[17]->height)
        ProgressBar *bar = new_bar();
        bar->FUN_00630a10(0x90800000, &at, window, number + 0x6800, 0);
        bar->set_range(0, entry->field_24);
        bar->set_value(entry->field_24 - entry->field_20);
    } else {
        field_1c = 0;
        field_30 = -1;
        field_24 = -1;
        field_28 = -1;
        field_2c = -1;
        field_20 = -1;
        field_34 = -1;
    }
    if (!tips)
        return 0;
    ControlTip *tip = new_tip();
    if (entry) {
        if (entry->field_4 == 1)
            TIP_TEXT(DAT_00780b98, DAT_00780b8c, DAT_00780b9c, 8, FUN_0050f7b0,
                     "translateResearchTipResumeCancel")
        else
            TIP_TEXT(DAT_00780b98, DAT_00780b88, DAT_00780b9c, 0x10, FUN_0050f780,
                     "translateResearchTipPauseCancel")
    } else
        TIP_TEXT(DAT_00780b98, DAT_00780b84, DAT_00780b9c, 0x20, FUN_0050f750,
                 "translateResearchTipResearch")
    tip->FUN_0063a7c0(DAT_00780b98.chars(), button, 1, 0, 0);
    return tip;
}

// A control of the line's by its number's place, and its text set
#define SET_TEXT(id, text)                                                                \
    {                                                                                     \
        Control *control = (Control *)window->control(field_18 + id);                     \
        if (control)                                                                      \
            control->set_text(&text);                                                     \
    }
#define CLOSE(id)                                                                         \
    {                                                                                     \
        Control *control = (Control *)window->control(field_18 + id);                     \
        if (control)                                                                      \
            control->close();                                                             \
    }

// The tip made for the button, or for its place without one
#define SHOW_TIP(tip, text)                                                               \
    {                                                                                     \
        Control *over = (Control *)window->control(field_18 + 0x6580);                    \
        if (over)                                                                         \
            tip->FUN_0063a7c0(text.chars(), over, 1, 0, 0);                               \
        else                                                                              \
            tip->FUN_0063a850(text.chars(), &picture, 1, 0, 0, 0);                        \
    }

// The place in the queue taken from the picture
static __forceinline void remove_number(Class_00734964 *line, Dialog *window, int numbers)
{
    if (numbers) {
        MeshButton *button = (MeshButton *)window->control(line->field_18 + 0x6580);
        if (button) {
            Control *control =
                (Control *)button->field_84->control(line->field_18 + 0x6880);
            if (control)
                control->close();
        }
    }
}

ControlTip *Class_00734964::FUN_0050f9a0(Dialog *window, int tips, int numbers,
                                         int item, const ResearchQueueEntry *entry)
{
    if (!entry) {
        if (!field_1c)
            return 0;
        RECT picture = {0, 0, 0, 0};
        START_STATIC(DAT_00780b7c, DAT_00780b80, 1, FUN_00510a20)
        field_1c = 0;
        field_30 = -1;
        field_24 = -1;
        field_28 = -1;
        field_2c = -1;
        field_20 = -1;
        field_34 = -1;
        ResearchItem *research = &g_parameters.items.elements[field_14];
        PlayerPart *part = g_interface->get_part();
        START_STATIC(DAT_00780b78, DAT_00780b80, 2, FUN_005109f0)
        look_up_once(DAT_00780b78, "translateResearchesCost");
        format_wide(&DAT_00780b7c, DAT_00780b78.chars(), research->FUN_00531eb0());
        SET_TEXT(0x6680, DAT_00780b7c)
        research_time_text(part->FUN_004c96c0(research->FUN_00531f20()), 0, &DAT_00780b7c);
        SET_TEXT(0x6700, DAT_00780b7c)
        CLOSE(0x6780)
        remove_number(this, window, numbers);
        CLOSE(0x6800)
        if (!tips)
            return 0;
        PICTURE
        ControlTip *tip = new_tip();
        TIP_TEXT(DAT_00780b7c, DAT_00780b74, DAT_00780b80, 4, FUN_005109c0,
                 "translateResearchTipResearch")
        SHOW_TIP(tip, DAT_00780b7c)
        return tip;
    }
    if (!field_1c) {
        RECT picture = {0, 0, 0, 0};
        RECT at = {0, 0, 0, 0};
        START_STATIC(DAT_00780b70, DAT_00780b80, 8, FUN_00510990)
        field_1c = 1;
        field_30 = entry->field_4;
        field_24 = entry->field_20;
        field_28 = entry->field_24;
        field_20 = entry->field_1c - entry->field_8;
        field_34 = entry->field_28;
        START_STATIC(DAT_00780b6c, DAT_00780b80, 0x10, FUN_00510960)
        look_up_once(DAT_00780b6c, "translateResearchesCost");
        format_wide(&DAT_00780b70, DAT_00780b6c.chars(), field_20);
        SET_TEXT(0x6680, DAT_00780b70)
        field_2c = research_time_text(entry->field_20, 1, &DAT_00780b70);
        SET_TEXT(0x6700, DAT_00780b70)
        int line = g_looks[2]->found_font(0)->line();
        PICTURE
        if (numbers) {
            MeshButton *button = (MeshButton *)window->control(field_18 + 0x6580);
            if (button) {
                int height = g_looks[52]->found_font(0)->line();
                button->place_inside_frame(&at);
                at.top = at.bottom - height;
                at.left = at.right - (at.right - at.left) / 2;
                NUMBER(DAT_00780b70)
                new_label()->make_text(DAT_00780b70.chars(), 0x90000002, &at,
                                       button->field_84, field_18 + 0x6880, g_looks[52]);
            }
        }
        TEXT_AT(at, 3, line)
        FUN_00510e00(entry->field_4, &DAT_00780b70);
        new_label()->make_text(DAT_00780b70.chars(), 0x9000000c, &at, window,
                               field_18 + 0x6780, g_looks[2]);
        TEXT_AT(at, 4, g_looks[17]->height)
        ProgressBar *bar = new_bar();
        bar->FUN_00630a10(0x90800000, &at, window, field_18 + 0x6800, 0);
        bar->set_range(0, entry->field_24);
        bar->set_value(entry->field_24 - entry->field_20);
        if (!tips)
            return 0;
        ControlTip *tip = new_tip();
        if (entry->field_4 == 1)
            TIP_TEXT(DAT_00780b70, DAT_00780b68, DAT_00780b80, 0x20, FUN_00510930,
                     "translateResearchTipResumeCancel")
        else
            TIP_TEXT(DAT_00780b70, DAT_00780b64, DAT_00780b80, 0x40, FUN_00510900,
                     "translateResearchTipPauseCancel")
        SHOW_TIP(tip, DAT_00780b70)
        return tip;
    }
    int cost = entry->field_1c - entry->field_8;
    if (cost != field_20) {
        field_20 = cost;
        START_STATIC(DAT_00780b60, DAT_00780b80, 0x80, FUN_005108d0)
        START_STATIC(DAT_00780b58, DAT_00780b5c, 1, FUN_005108a0)
        look_up_once(DAT_00780b58, "translateResearchesCost");
        format_wide(&DAT_00780b60, DAT_00780b58.chars(), field_20);
        SET_TEXT(0x6680, DAT_00780b60)
    }
    if (entry->field_24 != field_28) {
        field_28 = entry->field_24;
        ProgressBar *bar = (ProgressBar *)window->control(field_18 + 0x6800);
        if (bar)
            bar->set_range(0, field_28);
    }
    if (entry->field_20 != field_24) {
        field_24 = entry->field_20;
        START_STATIC(DAT_00780b54, DAT_00780b5c, 2, FUN_00510870)
        int time = research_time_text(entry->field_20, 1, &DAT_00780b54);
        if (field_2c != time) {
            field_2c = time;
            SET_TEXT(0x6700, DAT_00780b54)
        }
        ProgressBar *bar = (ProgressBar *)window->control(field_18 + 0x6800);
        if (bar)
            bar->set_value(field_28 - field_24);
    }
    if (numbers && entry->field_28 != field_34) {
        field_34 = entry->field_28;
        START_STATIC(DAT_00780b50, DAT_00780b5c, 4, FUN_00510840)
        MeshButton *button = (MeshButton *)window->control(field_18 + 0x6580);
        if (button) {
            Control *control =
                (Control *)button->field_84->control(field_18 + 0x6880);
            if (control) {
                NUMBER(DAT_00780b50)
                control->set_text(&DAT_00780b50);
            }
        }
    }
    if (entry->field_4 == field_30)
        return 0;
    START_STATIC(DAT_00780b4c, DAT_00780b5c, 8, FUN_00510810)
    FUN_00510e00(entry->field_4, &DAT_00780b4c);
    SET_TEXT(0x6780, DAT_00780b4c)
    ControlTip *tip = 0;
    if ((field_30 == 1 || entry->field_4 == 1) && tips) {
        RECT picture;
        PICTURE
        tip = new_tip();
        if (entry->field_4 == 1)
            TIP_TEXT(DAT_00780b4c, DAT_00780b48, DAT_00780b5c, 0x10, FUN_005107e0,
                     "translateResearchTipResumeCancel")
        else
            TIP_TEXT(DAT_00780b4c, DAT_00780b44, DAT_00780b5c, 0x20, FUN_005107b0,
                     "translateResearchTipPauseCancel")
        SHOW_TIP(tip, DAT_00780b4c)
    }
    field_30 = entry->field_4;
    return tip;
}
