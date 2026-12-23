// The researches' two windows made and told what happens: the labs' pages
// (src/dialog.h's Class_00734818, src/researchpages.cpp) and the tree
// (Class_00734a04, src/researchtree.cpp), with the tree's places and lines.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "mesh.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "unitbase.h"

#pragma inline_depth(255)

extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
extern "C" float DAT_00a3d2dc;          // its height in 480ths
extern "C" int DAT_00a3d530;            // where the mouse is, in eighths
extern "C" int DAT_00a3d534;
extern "C" unsigned DAT_00a3ea10;
extern "C" int DAT_00781460;            // the button to the other window has a look
extern "C" int LSDAT_007650c0;          // the researches can be stopped here,
extern "C" int LSDAT_007a263c;          // and that button has a look
extern "C" int DAT_00781458;            // the page shown last
extern "C" int DAT_00780bd0;            // the space around a line's controls
extern "C" const char DAT_00759e7c[];   // an empty text
extern "C" const WCHAR LSDAT_0077ae2c[];
extern "C" const WCHAR DAT_00745ccc[];  // the end of a line
extern "C" float DAT_00746564;          // how a mesh turns while DAT_0078143c is set
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;
extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down,
extern "C" BYTE DAT_00a3d456;           // and the right one
extern "C" BYTE DAT_00a3d2a5;           // the key
extern "C" int DAT_0075e718;            // the keys that scroll: left,
extern "C" int DAT_0075e71c;            // right,
extern "C" int DAT_0075e720;            // up
extern "C" int DAT_0075e724;            // and down
extern "C" BYTE DAT_00780c0c, DAT_00780b20, DAT_00780bf4, DAT_00780b00, DAT_00780af0;
extern "C" LSType_00715ff0 DAT_00780bf0;    // src/gamedialogs.cpp's: the game's paused
extern "C" LSType_00715ff0 DAT_00780afc;

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" int FUN_004902e0();
extern "C" int FUN_004913c0();
extern "C" int __stdcall FUN_00483c00(int place, int key);
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int __stdcall FUN_00515150(int time, LSType_00715ff0 *out);
extern "C" void __stdcall FUN_00510e00(int state, LSType_00715ff0 *out);
extern "C" Class_0073c8d0 *__stdcall FUN_00668150(int x, int y);
extern "C" void FUN_0050c780();
extern "C" void FUN_00513d80();

static __forceinline int shift() { return (DAT_00a3d44a & 0x80) || (DAT_00a3d456 & 0x80); }
static __forceinline int magnitude(int a) { return a < 0 ? -a : a; }

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

// All the money of the player's labs
static __forceinline int all_money()
{
    Class_00730a1c *player = DAT_00767a68->FUN_0047e0a0()->field_8;
    int money = 0;
    for (int i = 0; i < 4; i++) {
        if (player->field_14c[i] > 0 && player->FUN_0046ded0(i))
            money += player->FUN_0046ded0(i)->field_48;
    }
    return money;
}

// The queue's entry of an item, or -1
static __forceinline int in_queue(const Class_00730a48 *queue, int item)
{
    for (int i = 0; i < queue->field_8; i++) {
        if (item == queue->field_4[i].field_0)
            return i;
    }
    return -1;
}

STATIC_TEXT(DAT_00780c08, FUN_0050c1b0)
STATIC_TEXT(LSDAT_007a1da4, FUN_0050c180)
STATIC_TEXT(LSDAT_007a1da0, LS_0050ce40)
STATIC_TEXT(LSDAT_007a1d9c, LS_0050ce10)
STATIC_TEXT(LSDAT_007a1d98, LS_0050cde0)
STATIC_TEXT(DAT_00780bfc, FUN_0050c120)
STATIC_TEXT(DAT_00780bf8, FUN_0050c0f0)

STATIC_TEXT(DAT_00780b1c, FUN_00512e90)
STATIC_TEXT(LSDAT_007a1cac, FUN_00512e60)
STATIC_TEXT(LSDAT_007a1ca8, FUN_00512e30)
STATIC_TEXT(LSDAT_007a1ca4, FUN_00512e00)
STATIC_TEXT(LSDAT_007a1ca0, FUN_00512dd0)
STATIC_TEXT(LSDAT_007a1c9c, LS_00514040)
STATIC_TEXT(LSDAT_007a1c98, LS_00514010)

#define SAME_TEXT(text, guard, bit, destroyed, key)                                       \
    START_STATIC(text, guard, bit, destroyed)                                             \
    look_up_once(text, key);

// What both windows have over their pages, from the right: the buttons that
// close it, open the other one and stop the researches; the money; whether
// the game is paused. And the title at the left. `area` is what's left
#define MADE(paused_field, procedure, guard, other_text, other_destroyed, other_key, \
             other_look, stopped, stop_text, stop_destroyed, on_text, on_destroyed,       \
             title_text, title_destroyed, title_key, money_text, money_destroyed,         \
             number_text, number_destroyed, money, money_label, paused_text,              \
             paused_destroyed, close_id, other_id, stop_id, title_id, number_id,          \
             paused_id, stop_font, text_font)                                             \
    RECT area = {0, 0, 0, 0};                                                             \
    if (!paused) {                                                                        \
        if (!(DAT_00a3ea10 & 4) && !FUN_0040b030() && FUN_004913c0()) {                   \
            FUN_00652db0(1);                                                              \
            paused_field = 1;                                                             \
        } else                                                                            \
            paused_field = 0;                                                             \
    } else                                                                                \
        paused_field = page;                                                              \
    Type_0041dee0 screen;                                                                 \
    screen.FUN_0041dee0(0, 0, DAT_00a3d238, DAT_00a3d23c);                                \
    int border = DAT_00a3d2ec[0]->field_8;                                                \
    area.left = screen.left + magnitude(border) / 2;                                      \
    area.right = screen.right - magnitude(border) / 2;                                    \
    area.top = screen.top + magnitude(border) / 2;                                        \
    area.bottom = screen.bottom - magnitude(border) / 2;                                  \
    DAT_00781454 = 1;                                                                     \
    FUN_0050a480(0);                                                                      \
    FUN_00626f20(0x10000001, &area, 0);                                                   \
    FUN_00629420(procedure, 0, 1, 1);                                                     \
    area = FUN_006676d0();                                                                \
    RECT at;                                                                              \
    int height = DAT_00a3d2ec[45]->field_c;                                               \
    int width = DAT_00a3d2ec[45]->field_8;                                                \
    at.left = area.right - width;                                                         \
    at.top = area.top;                                                                    \
    at.right = area.right;                                                                \
    at.bottom = height + area.top;                                                        \
    new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, close_id,             \
                               DAT_00a3d2ec[45]);                                         \
    int used;                                                                             \
    if (!DAT_00781460) {                                                                  \
        SAME_TEXT(other_text, guard, 1, other_destroyed, other_key)                       \
        int across = FUN_00665980(other_text.chars(), 0,                                  \
                                  DAT_00a3d2ec[3]->found_font_called(0), -1, 0).cx        \
            + magnitude(DAT_00a3d2ec[3]->field_8);                                        \
        at.right = at.left - (int)(DAT_00a3d2e0 + DAT_00a3d2e0);                          \
        at.left = at.right - across;                                                      \
        new_button()->LS_00639810(other_text.chars(), 0x90000000, &at, this, other_id,    \
                                  DAT_00a3d2ec[3]);                                       \
        used = across - scaled(-2.0f) + width;                                            \
    } else {                                                                              \
        at.right = at.left;                                                               \
        at.left -= width;                                                                 \
        new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, other_id,         \
                                   DAT_00a3d2ec[other_look]);                             \
        used = width * 2;                                                                 \
    }                                                                                     \
    stopped = DAT_00767a68->FUN_0047e0a0()->field_8->field_294;                           \
    if (LSDAT_007650c0) {                                                                 \
        if (!LSDAT_007a263c) {                                                            \
            START_STATIC(stop_text, guard, 2, stop_destroyed)                             \
            START_STATIC(on_text, guard, 4, on_destroyed)                                 \
            if (!stop_text.field_0->field_8) {                                            \
                look_up_text(&stop_text, "translatePauseResearching");                    \
                look_up_text(&on_text, "translateResumeResearching");                     \
            }                                                                             \
            LSType_00715ff0 text;                                                         \
            text.init();                                                                  \
            if (DAT_00767a68->FUN_0047e0a0()->field_8->field_294)                         \
                share_text(text, on_text);                                                \
            else                                                                          \
                share_text(text, stop_text);                                              \
            int on_width = FUN_00665980(on_text.chars(), 0,                               \
                                        DAT_00a3d2ec[3]->stop_font(0), -1, 0).cx;         \
            int stop_width = FUN_00665980(stop_text.chars(), 0,                           \
                                          DAT_00a3d2ec[3]->stop_font(0), -1, 0).cx;       \
            int across = (on_width > stop_width ? on_width : stop_width)                  \
                + magnitude(DAT_00a3d2ec[3]->field_8);                                    \
            at.right = at.left - (int)(DAT_00a3d2e0 + DAT_00a3d2e0);                      \
            at.left = at.right - across;                                                  \
            new_button()->LS_00639810(text.chars(), 0x90000000, &at, this, stop_id,       \
                                      DAT_00a3d2ec[3]);                                   \
            used += across - scaled(-2.0f);                                               \
            drop_text(text);                                                              \
        } else {                                                                          \
            int across = DAT_00a3d2ec[37]->field_8;                                       \
            at.right = at.left - (DAT_00781460 ? 0 : (int)(DAT_00a3d2e0 + DAT_00a3d2e0)); \
            at.left = at.right - across;                                                  \
            new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, stop_id,      \
                                       DAT_00a3d2ec[stopped ? 39 : 37]);                  \
            if (!DAT_00781460)                                                            \
                used += (int)(DAT_00a3d2e0 + DAT_00a3d2e0) + across;                      \
            else                                                                          \
                used += across;                                                           \
        }                                                                                 \
    }                                                                                     \
    int line = DAT_00a3d2ec[61]->found_font_first(0)->line();                             \
    SAME_TEXT(title_text, guard, 8, title_destroyed, title_key)                           \
    int across = FUN_00665980(title_text.chars(), 0,                                      \
                              DAT_00a3d2ec[61]->found_font_first(0), -1, 0).cx;           \
    at.left = area.left - scaled(-10.0f);                                                 \
    at.right = across + at.left;                                                          \
    at.top = area.top - scaled(-4.0f);                                                    \
    int below = line + at.top;                                                            \
    at.bottom = below;                                                                    \
    new_label()->FUN_0062baf0(title_text.chars(), 0x90000000, &at, this, title_id,        \
                              DAT_00a3d2ec[61]);                                          \
    SAME_TEXT(money_text, guard, 0x10, money_destroyed, "translateResearchCenterMoney")   \
    int money_width = FUN_00665980(money_text.chars(), 0,                                 \
                                   DAT_00a3d2ec[2]->found_font_first(0), -1, 0).cx;       \
    int digits = LS_00678500("7654321", 0, DAT_00a3d2ec[2]->found_font_first(0), -1, 0).cx; \
    at = area;                                                                            \
    at.right = area.right - (int)DAT_00a3d2e0 - used;                                     \
    at.left = at.right - digits;                                                          \
    at.top += (DAT_00a3d2ec[45]->field_c - DAT_00a3d2ec[2]->text_font(0)->line()) / 2;    \
    at.bottom = DAT_00a3d2ec[2]->text_font(0)->line() + at.top;                           \
    START_STATIC(number_text, guard, 0x20, number_destroyed)                              \
    money = all_money();                                                                  \
    LS_00408f00(&number_text, L"%d", money);                                              \
    money_label = new_label();                                                            \
    ((Class_0073b310 *)money_label)->FUN_0062baf0(number_text.chars(), 0x90000000, &at,   \
                                                  this, number_id, DAT_00a3d2ec[2]);      \
    at.right = at.left;                                                                   \
    at.left -= money_width;                                                               \
    new_label()->FUN_0062baf0(money_text.chars(), 0x90000000, &at, this, title_id,        \
                              DAT_00a3d2ec[2]);                                           \
    SAME_TEXT(paused_text, guard, 0x40, paused_destroyed,                                 \
              "translateFullDialogInfoGamePaused")                                        \
    LSType_00715ff0 shown;                                                                \
    shown.init();                                                                         \
    if (FUN_0040b030())                                                                   \
        share_text(shown, paused_text);                                                   \
    SIZE size = FUN_00665980(paused_text.chars(), 0,                                      \
                             DAT_00a3d2ec[2]->text_font(0), -1, 0);                       \
    if (LSDAT_007650c0 && !LSDAT_007a263c && !DAT_00781460) {                             \
        at.right = area.right;                                                            \
        at.left = area.right - size.cx;                                                   \
        at.top = area.top + 2 + height;                                                   \
        at.bottom = size.cy + at.top;                                                     \
    } else {                                                                              \
        at.right = at.left - scaled(10.0f);                                               \
        at.left = at.right - size.cx;                                                     \
    }                                                                                     \
    new_label()->FUN_0062baf0(shown.chars(), 0x90000000, &at, this, paused_id,            \
                              DAT_00a3d2ec[2]);                                           \
    area.top = below - scaled(-4.0f);

// The label that says whether the game is paused
#define SAY_PAUSED(dialog, id, string, guard, destroyed)                                  \
    Class_0073badc *control = (Class_0073badc *)dialog->FUN_0062a140(id);                 \
    if (control) {                                                                        \
        SAME_TEXT(string, guard, 1, destroyed, "translateFullDialogInfoGamePaused")       \
        LSType_00715ff0 text;                                                             \
        text.init();                                                                      \
        if (FUN_0040b030())                                                               \
            share_text(text, string);                                                     \
        control->FUN_0062b8c0(&text);                                                     \
        drop_text(text);                                                                  \
    }

// --- the labs' pages ------------------------------------------------------------------

extern "C" int __stdcall FUN_0050c1f0(Class_0073b1bc *window, unsigned message, int id,
                                      int param);

static __forceinline Class_0073b520 *new_tabs()
{
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_006f32e0(sizeof *tabs);
    return tabs ? tabs->FUN_00639410() : 0;
}

int Class_00734818::FUN_0050b580(int paused, int page, int item)
{
    field_a0 = item;
    MADE(field_9c, FUN_0050c1f0, DAT_00780c0c, DAT_00780c08, FUN_0050c1b0,
         "translateResearchTreeDialogTitle", 41, field_a4, LSDAT_007a1da4, FUN_0050c180,
         LSDAT_007a1da0, LS_0050ce40, LSDAT_007a1d9c, LS_0050ce10,
         "translateResearchesDialogTitle", LSDAT_007a1d98, LS_0050cde0, DAT_00780bfc,
         FUN_0050c120, field_94, field_98, DAT_00780bf8, FUN_0050c0f0, 0x6018, 0x6019, 0x601d,
         0x601a, 0x601b, 0x601c, found_font_first, found_font)
    field_90 = new_tabs();
    field_90->FUN_00639560(0x90000000, &area, this, 0x6015, 0);
    for (int i = 0; i < 4; i++) {
        Class_007348b4 *made = (Class_007348b4 *)FUN_006f32e0(sizeof *made);
        made = made ? made->FUN_0050c970() : 0;
        made->FUN_0050cba0(field_90, i, i);
        if (made)
            made->give_up();
    }
    if (DAT_00781458 >= field_90->field_7c.field_8)
        DAT_00781458 = 0;
    if (field_90->field_90 != -1) {
        ((Class_007348b4 *)field_90->current())->show_tips(0);
        if (field_90->page(DAT_00781458))
            ((Class_007348b4 *)field_90->page(DAT_00781458))->show_tips(1);
    }
    field_90->FUN_00639e80(DAT_00781458);
    drop_text(shown);
    return 1;
}

extern "C" int __stdcall FUN_0050c1f0(Class_0073b1bc *window, unsigned message, int id,
                                      int param)
{
    Class_00734818 *dialog = (Class_00734818 *)window;
    switch (message) {
    case 0:                             // a control
        if (FUN_004902e0() && id != 0x6018)
            return 1;
        switch (id) {
        case 0x6018:
        close:
            if (dialog->field_90) {
                DAT_00781458 = dialog->field_90->field_90;
                if (DAT_00781458 == -1)
                    DAT_00781458 = 0;
            }
            dialog->FUN_006278e0(-1);
            return 1;
        case 0x6019:
            DAT_00767a68->FUN_00484e20(0);
            return 1;
        case 0x601d:
            DAT_00767a68->LS_00490140(!DAT_00767a68->FUN_0047e0a0()->field_8->field_294);
            return 1;
        }
        if (!((Class_007348b4 *)dialog->field_90->current())->FUN_0050d300(0, id, param))
            return FUN_00629760(dialog, 0, id, param);
        return 1;
    case 1:
        return 1;
    case 2:                             // closed
        if (dialog->field_90) {
            Class_007348b4 *page;
            for (int i = 0; (page = (Class_007348b4 *)dialog->field_90->page(i)) != 0; i++)
                page->FUN_0050d300(2, id, param);
        }
        if (dialog->field_9c)
            FUN_00652db0(0);
        DAT_00781454 = 0;
        FUN_0050a480(1);
        return 1;
    case 0x101: {                       // a key let go
        if ((char)param == VK_ESCAPE)
            goto close;
        if (FUN_004902e0())
            return 1;
        int paused = 0;
        if (DAT_00767a68->FUN_00483a40(DAT_00a3d2a5, &paused)) {
            if (!paused)
                return 1;
            SAY_PAUSED(dialog, 0x601c, DAT_00780bf0, DAT_00780bf4, FUN_0050c780)
            return 1;
        }
        if (DAT_0075e720 != -1 && FUN_00483c00(DAT_0075e720, DAT_00a3d2a5)) {
            if (!dialog->field_90 || !dialog->field_90->current())
                return 1;
            Class_007348b4 *page = (Class_007348b4 *)dialog->field_90->current();
            if (page->field_ac > 0) {
                page->field_ac -= 2;
                page->FUN_0050e080(page->field_ac);
            }
            page->FUN_0050dbd0();
            return 1;
        }
        if (DAT_0075e724 != -1 && FUN_00483c00(DAT_0075e724, DAT_00a3d2a5)) {
            if (dialog->field_90 && dialog->field_90->current())
                ((Class_007348b4 *)dialog->field_90->current())->FUN_0050d9d0(0);
            return 1;
        }
        FUN_00629760(dialog, 0x101, id, param);
        return 1;
    }
    case (unsigned)-552:                // another page
        if (dialog->field_90->field_90 == param)
            return 1;
        ((Class_007348b4 *)dialog->field_90->current())->show_tips(0);
        if (dialog->field_90->page(param))
            ((Class_007348b4 *)dialog->field_90->page(param))->show_tips(1);
        return 1;
    }
    if (!FUN_004902e0() && dialog->field_90 && dialog->field_90->current()
        && !((Class_007348b4 *)dialog->field_90->current())->FUN_0050d300(message, id, param))
        return FUN_00629760(dialog, message, id, param);
    return 1;
}

void Class_007348b4::FUN_0050d0d0()
{
    RECT area = {0, 0, 0, 0};
    RECT at = {0, 0, 0, 0};
    FUN_00667850(&area);
    Class_0073c898 *look = DAT_00a3d2ec[44];
    int across = look->field_8;
    int height = look->field_c;
    const RECT *piece = &look->held_piece(0, 0);
    int width = magnitude(across) + (piece->right - piece->left) * 3;
    at.left = width * -2 - scaled(7.0f) + area.right;
    at.right = width + at.left;
    at.top = area.bottom - (int)(field_124 * DAT_00a3d2e0) - height;
    at.bottom = at.top + height;
    Class_0073b264 *button = new_button();
    field_9c = button;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, 0x6017, DAT_00a3d2ec[43]);
    at.left = area.right - scaled(7.0f) - width;
    at.right = width + at.left;
    at.top = area.bottom - (int)(field_124 * DAT_00a3d2e0) - height;
    at.bottom = at.top + height;
    button = new_button();
    field_98 = button;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, 0x6016, DAT_00a3d2ec[44]);
    if (field_e0)
        field_98->FUN_0062b3e0(0);
    else
        field_98->FUN_0062b220(0);
    if (field_e0)
        field_9c->FUN_0062b3e0(0);
    else
        field_9c->FUN_0062b220(0);
}

extern "C" int __stdcall FUN_00510a50(Class_0073b1bc *window)
{
    RECT area = {0, 0, 0, 0};
    RECT inside = {0, 0, 0, 0};
    window->FUN_00667850(&area);
    area.right = (area.right - area.left) / 10 + area.left;
    area.bottom = (area.bottom - area.top) / 10 + area.top;
    Class_0073b264 *button = new_button();
    button->LS_00639810(LSDAT_0077ae2c, 0x80000007, &area, window, 0x6500, DAT_00a3d2ec[7]);
    button->FUN_00667850(&inside);
    button->FUN_0062b190();
    return (DAT_00a3d2ec[2]->found_font_freed(0)->line() * 2 + DAT_00780bd0 * 3) * 2
        + DAT_00a3d2ec[17]->field_c - inside.bottom - area.top + inside.top + area.bottom;
}

// --- the tree ---------------------------------------------------------------------------

extern "C" int __stdcall FUN_00512ed0(Class_0073b1bc *window, unsigned message, int id,
                                      int param);

// A button that can't scroll is hidden or disabled
#define CANT_SCROLL(button)                                                               \
    if (field_10c)                                                                        \
        button->FUN_0062b3e0(0);                                                          \
    else                                                                                  \
        button->FUN_0062b220(0);

int Class_00734a04::FUN_00511940(int paused, int page, int item)
{
    field_dc = item;
    MADE(field_e0, FUN_00512ed0, DAT_00780b20, DAT_00780b1c, FUN_00512e90,
         "translateResearchesDialogTitle", 42, field_198, LSDAT_007a1cac, FUN_00512e60,
         LSDAT_007a1ca8, FUN_00512e30, LSDAT_007a1ca4, FUN_00512e00,
         "translateResearchTreeDialogTitle", LSDAT_007a1ca0, FUN_00512dd0, LSDAT_007a1c9c,
         LS_00514040, field_e4, field_110, LSDAT_007a1c98, LS_00514010, 0x6046, 0x6047, 0x604e,
         0x6045, 0x6048, 0x6049, found_font_called, found_font_first)
    // The buttons that scroll it: up and down under it, left and right beside it
    int down_height = DAT_00a3d2ec[44]->field_c;
    int down_width = DAT_00a3d2ec[44]->field_8;
    const RECT *piece = &DAT_00a3d2ec[44]->found_piece_freed(0, 0);
    down_width = magnitude(down_width) + (piece->right - piece->left) * 3;
    at.left = (area.right - area.left) / 2 - down_width + area.left;
    at.right = down_width + at.left;
    at.top = area.bottom - scaled(4.0f) - down_height;
    at.bottom = down_height + at.top;
    Class_0073b264 *button = new_button();
    field_11c = button;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, 0x604d, DAT_00a3d2ec[43]);
    at.left = at.right;
    at.right += down_width;
    button = new_button();
    field_120 = button;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, 0x604c, DAT_00a3d2ec[44]);
    int side_width = DAT_00a3d2ec[42]->field_8;
    int side_height = DAT_00a3d2ec[42]->field_c;
    piece = &DAT_00a3d2ec[42]->found_piece_freed(0, 0);
    side_height = magnitude(side_height) + (piece->bottom - piece->top) * 3;
    at.left = area.right - scaled(4.0f) - side_width;
    at.right = at.left + side_width;
    at.top = (area.bottom - area.top) / 2 - side_height + area.top;
    at.bottom = side_height + at.top;
    button = new_button();
    field_114 = button;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, 0x604b, DAT_00a3d2ec[41]);
    at.top = at.bottom;
    at.bottom += side_height;
    button = new_button();
    field_118 = button;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &at, this, 0x604a, DAT_00a3d2ec[42]);
    CANT_SCROLL(field_118)
    CANT_SCROLL(field_114)
    CANT_SCROLL(field_120)
    CANT_SCROLL(field_11c)
    // The room for the places: four rows, and as many columns as fit
    field_e8 = area.left - scaled(-5.0f);
    field_ec = area.top - scaled(-5.0f);
    field_f0 = scaled(-4.0f) - scaled(5.0f) - side_width + area.right;
    field_f4 = scaled(-4.0f) - scaled(5.0f) - down_height + area.bottom;
    field_fc = 4;
    field_100 = (field_f4 - field_ec) * 3 / 16;
    field_f8 = (field_f0 - field_e8) * 4 / (field_100 * 5);
    FUN_005154e0();
    array_set_size(&field_124, field_f8 * field_fc);
    array_set_size(&field_138, field_f8 * field_fc);
    array_set_size(&field_14c, field_f8 * field_fc);
    array_set_size(&field_160, field_f8 * field_fc);
    for (int i = 0; i < field_124.field_8; i++) {
        field_124.field_4[i] = 0;
        field_138.field_4[i] = 0;
        field_14c.field_4[i] = 0;
        Class_0073c668 *&tip = field_160.field_4[i];
        if (tip)
            tip->give_up();
        tip = 0;
    }
    field_104 = 0;
    field_108 = 0;
    FUN_00515380();
    field_104 = 0;
    field_108 = 0;
    put();
    FUN_005138f0();
    drop_text(shown);
    return 1;
}

extern "C" int __stdcall FUN_00512ed0(Class_0073b1bc *window, unsigned message, int id,
                                      int param)
{
    Class_00734a04 *dialog = (Class_00734a04 *)window;
    switch (message) {
    case 0:                             // a control
        if (FUN_004902e0() && id != 0x6046)
            return 1;
        switch ((unsigned)id) {
        case 0x6046:
            dialog->FUN_006278e0(-1);
            return 1;
        case 0x6047:
            DAT_00767a68->FUN_00484e20(0);
            return 1;
        case 0x604a: {
            int page = shift();
            if (dialog->field_104 > 0) {
                if (page) {
                    dialog->field_104 -= dialog->field_f8;
                    if (dialog->field_104 < 0)
                        dialog->field_104 = 0;
                } else
                    dialog->field_104--;
                dialog->FUN_00513df0(dialog->field_104, dialog->field_108);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        case 0x604b:
            dialog->FUN_00513a50(shift());
            return 1;
        case 0x604c: {
            int page = shift();
            if (dialog->field_108 > 0) {
                if (page) {
                    dialog->field_108 -= dialog->field_fc;
                    if (dialog->field_108 < 0)
                        dialog->field_108 = 0;
                } else
                    dialog->field_108--;
                dialog->FUN_00513df0(dialog->field_104, dialog->field_108);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        case 0x604d:
            dialog->FUN_00513b00(shift());
            return 1;
        case 0x604e:
            DAT_00767a68->LS_00490140(!DAT_00767a68->FUN_0047e0a0()->field_8->field_294);
            return 1;
        }
        if ((unsigned)id >= 0x6f80 && id < dialog->field_fc * dialog->field_f8 + 0x6f80
            && dialog->field_124.field_4[id - 0x6f80]) {
            int index = id - 0x6f80;
            if (index >= dialog->field_138.field_8 || dialog->field_138.field_4[index]->field_4)
                return 1;
            if (in_queue(DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0(),
                         dialog->field_138.field_4[index]->field_0) != -1)
                DAT_00767a68->FUN_0048d3f0(dialog->field_138.field_4[index]->field_0);
            else
                DAT_00767a68->FUN_0048d330(dialog->field_138.field_4[index]->field_0);
            return 1;
        }
        return FUN_00629760(dialog, 0, id, param);
    case 1:
        return 1;
    case 2:                             // closed
        if (dialog->field_e0)
            FUN_00652db0(0);
        DAT_00781454 = 0;
        FUN_0050a480(1);
        return 1;
    case 0x101: {                       // a key let go
        if ((BYTE)param == VK_ESCAPE) {
            dialog->FUN_006278e0(-1);
            return 1;
        }
        if (FUN_004902e0())
            return 1;
        int paused = 0;
        if (DAT_00767a68->FUN_00483a40(DAT_00a3d2a5, &paused)) {
            if (!paused)
                return 1;
            SAY_PAUSED(dialog, 0x6049, DAT_00780afc, DAT_00780b00, FUN_00513d80)
            return 1;
        }
        if (DAT_0075e720 != -1 && FUN_00483c00(DAT_0075e720, DAT_00a3d2a5)) {
            if (dialog->field_108 > 0) {
                dialog->field_108--;
                dialog->FUN_00513df0(dialog->field_104, dialog->field_108);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        if (DAT_0075e724 != -1 && FUN_00483c00(DAT_0075e724, DAT_00a3d2a5)) {
            dialog->FUN_00513b00(0);
            return 1;
        }
        if (DAT_0075e718 != -1 && FUN_00483c00(DAT_0075e718, DAT_00a3d2a5)) {
            if (dialog->field_104 > 0) {
                dialog->field_104--;
                dialog->FUN_00513df0(dialog->field_104, dialog->field_108);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        if (DAT_0075e71c != -1 && FUN_00483c00(DAT_0075e71c, DAT_00a3d2a5)) {
            dialog->FUN_00513a50(0);
            return 1;
        }
        switch ((BYTE)param) {
        case VK_PRIOR:
            if (dialog->field_108 > 0) {
                dialog->field_108 -= dialog->field_fc;
                if (dialog->field_108 < 0)
                    dialog->field_108 = 0;
                dialog->FUN_00513df0(dialog->field_104, dialog->field_108);
            }
            dialog->FUN_005138f0();
            return 1;
        case VK_NEXT:
            dialog->FUN_00513b00(1);
            return 1;
        case VK_HOME:
            if (dialog->field_108 > 0) {
                dialog->field_108 = 0;
                dialog->FUN_00513df0(dialog->field_104, 0);
            }
            dialog->FUN_005138f0();
            return 1;
        case VK_END:
            if (dialog->field_d8 - dialog->field_108 > dialog->field_fc) {
                dialog->field_108 = dialog->field_d8 - dialog->field_fc;
                if (dialog->field_108 < 0)
                    dialog->field_108 = 0;
                dialog->FUN_00513df0(dialog->field_104, dialog->field_108);
            }
            dialog->FUN_005138f0();
            return 1;
        }
        FUN_00629760(dialog, 0x101, id, param);
        return 1;
    }
    case 0x205: {                       // the right button let go: out of the queue
        if (dialog->field_18c) {
            dialog->field_18c = 0;
            dialog->field_188 = 0;
            return 1;
        }
        for (int i = 0; i < dialog->field_124.field_8; i++) {
            Class_0073b264 *button = dialog->field_124.field_4[i];
            if (!button)
                continue;
            POINT point;
            point.x = LOWORD(param);
            point.y = HIWORD(param);
            if (!PtInRect(&button->field_20, point))
                continue;
            if (i < dialog->field_138.field_8 && !dialog->field_138.field_4[i]->field_4
                && in_queue(DAT_00767a68->FUN_0047e0a0()->FUN_004c96b0(),
                            dialog->field_138.field_4[i]->field_0) != -1)
                DAT_00767a68->FUN_0048d390(dialog->field_138.field_4[i]->field_0);
            return 1;
        }
        return 1;
    }
    }
    if (!FUN_004902e0())
        return FUN_00629760(dialog, message, id, param);
    return 1;
}

void Class_00734a04::FUN_00513f50(Type_00511020 *place, int column, int row)
{
    if (!place)
        return;
    RECT at;
    int size = field_100;
    at.left = (size / 4 + size) * column + size / 8 + field_e8;
    at.right = size + at.left;
    at.top = size / 6 + (size / 3 + size) * row + field_ec;
    at.bottom = size + at.top;
    Class_0073bd58 *button = (Class_0073bd58 *)FUN_006f32e0(sizeof *button);
    button = button ? button->FUN_0062e270() : 0;
    button->FUN_0062e490(0x90001002, &at, this, field_f8 * row + 0x6f80 + column, 0);
    if (place->field_4)
        button->FUN_0062d470(1);
    int index = field_f8 * row + column;
    if (index < field_124.field_8) {
        field_124.field_4[index] = button;
        field_138.field_4[field_f8 * row + column] = place;
    }
    const Class_00735bb0 *item = &DAT_00767ac0.field_18.field_4[place->field_0];
    if (item->field_28) {
        Class_0073ae94 *meshes[9];
        memset(meshes, 0, sizeof meshes);
        const Type_004e4970 *look =
            (const Type_004e4970 *)values_of((DAT_00746568 & 0xffff0000) + item->field_2c);
        Class_0073ae94 *mesh = FUN_005ef7a0(item->field_28);
        if (meshes[0])
            meshes[0]->FUN_005efa20();
        meshes[0] = mesh;
        if (DAT_0078143c)
            button->FUN_0062ec80(meshes, DAT_00767a68->FUN_0047e0a0()->field_8->field_38,
                                 DAT_0074655c, DAT_00746554, DAT_00746558, DAT_00781440,
                                 DAT_00746560);
        else {
            int colour = DAT_00767a68->FUN_0047e0a0()->field_8->field_38;
            button->FUN_0062ec80(meshes, colour, look ? look->field_0[2] : 2.0f,
                                 look ? look->field_0[0] : 0.0f, look ? look->field_0[1] : 0.0f,
                                 look ? look->field_0[3] : 0.0f, look ? look->field_0[4] : 1.0f);
        }
        if (DAT_0078143c)
            button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
        else
            button->FUN_0062ed00(0.125f, 0.0f, 0.0f);
        Class_0073ae94 **end = &meshes[9];
        for (int i = 9; i; i--)
            if (*--end)
                (*end)->FUN_005efa20();
    }
    // Its number in the queue, in the button's corner
    Class_0073b310 *label = new_label();
    RECT corner = {0, 0, 0, 0};
    button->FUN_00667850(&corner);
    corner.left += (corner.right - corner.left) * 2 / 3;
    corner.top = corner.bottom - DAT_00a3d2ec[2]->found_font(0)->line();
    LSType_00715ff0 text;
    text.init();
    if (place->field_14 != -1)
        LS_00408f00(&text, L"%d", place->field_14);
    label->FUN_0062baf0(text.chars(), 0x90000002, &corner, button->field_84,
                        field_f8 * row + 0x7000 + column, DAT_00a3d2ec[2]);
    index = field_f8 * row + column;
    if (index < field_14c.field_8)
        field_14c.field_4[index] = label;
    FUN_00514390(place, column, row);
    FUN_005144e0(place, &at, column, row);
    place->field_40 = 0;
    drop_text(text);
}

// How far a line to the right of a place goes: to the next column, or to the
// room's edge
#define REACH(end, where)                                                                 \
    if (column < field_f8 - 1)                                                            \
        end = field_100 / 4 + where->right;                                               \
    else {                                                                                \
        int gap = scaled(-5.0f);                                                          \
        int edge = field_f0;                                                              \
        if (field_100 / 8 - gap + where->right >= edge)                                   \
            edge -= gap;                                                                  \
        end = field_100 / 4 + where->right;                                               \
        if (edge <= end)                                                                  \
            end = edge;                                                                   \
    }

void Class_00734a04::FUN_005144e0(Type_00511020 *place, const RECT *where, int column, int row)
{
    if (!place)
        return;
    RECT area = {0, 0, 0, 0};
    FUN_00667850(&area);
    if (place->field_1c.field_8 > 0) {
        // To the ones under it: the first is beside it, the others below that
        int y = field_100 / 2 + where->top;
        int end;
        REACH(end, where)
        FUN_00514950(where->right, y, end, y, 0);
        if (place->field_1c.field_8 > 1) {
            unsigned ends = 2;
            int x = field_100 / 8 + where->right;
            int top = field_100 / 2 + where->top;
            int last = place->field_1c.field_4[place->field_1c.field_8 - 1]->field_34 - field_108;
            int bottom;
            if (last < field_fc) {
                ends = 6;
                bottom = (field_100 / 3 + field_100) * (last - row) + top;
            } else
                bottom = field_f4;
            FUN_00514950(x, top, x, bottom, ends);
            int count = place->field_1c.field_8;
            if (count >= field_fc - row)
                count = field_fc - row;
            for (int i = 1; i < count; i++) {
                int left = field_100 / 8 + where->right;
                REACH(end, where)
                y = (place->field_1c.field_4[i]->field_34 - field_108 - row)
                        * (field_100 / 3 + field_100)
                    + field_100 / 2 + where->top;
                FUN_00514950(left, y, end, y, 1);
            }
        }
    }
    // From the one above it, when that isn't shown
    Type_00511020 *above = place->field_18;
    if (above && above->field_3c == -1 && above->field_1c.field_8 > 0) {
        int number = 0;
        for (; number < above->field_1c.field_8; number++)
            if (place == above->field_1c.field_4[number])
                break;
        if (number < above->field_1c.field_8) {
            if (place == above->field_1c.field_4[0]) {
                int y = field_100 / 2 + where->top;
                int left = where->left - field_100 / 4;
                if (left < area.left)
                    left = area.left;
                FUN_00514950(left, y, where->left, y, 0);
            }
            above = place->field_18;
            int count = above->field_1c.field_8;
            if (count > 1
                && (number == 0 || above->field_1c.field_4[number - 1]->field_3c == -1)) {
                int x = where->left - field_100 / 8;
                int top;
                unsigned ends;
                if (number == 0) {
                    ends = 2;
                    top = field_100 / 2 + where->top;
                } else {
                    top = field_ec;
                    ends = 0;
                }
                int last = above->field_1c.field_4[count - 1]->field_34 - field_108;
                int bottom;
                if (last < field_fc) {
                    ends |= 4;
                    bottom = (field_100 / 3 + field_100) * (last - row) + field_100 / 2 + where->top;
                } else
                    bottom = field_f4;
                FUN_00514950(x, top, x, bottom, ends);
            }
            if (place != place->field_18->field_1c.field_4[0]) {
                int y = field_100 / 2 + where->top;
                FUN_00514950(where->left - field_100 / 8, y, where->left, y, 1);
            }
        }
    }
}

void Class_00734a04::FUN_00514950(int left, int top, int right, int bottom, unsigned ends)
{
    RECT at;
    int look;
    if (left == right) {
        if (DAT_00a3d2ec[67]) {
            look = 67;
            if (ends && DAT_00a3d2ec[66]) {
                int thick = magnitude(DAT_00a3d2ec[66]->field_c);
                if (ends & 2)
                    top += thick / 2 + thick % 2;
                if (ends & 4)
                    bottom += thick / 2 + thick % 2;
            }
        } else
            look = 7;
        int width = magnitude(DAT_00a3d2ec[look]->field_8);
        at.left = left - width / 2;
        at.right = width + at.left;
        at.top = top;
        at.bottom = bottom;
    } else {
        if (DAT_00a3d2ec[66]) {
            look = 66;
            if (ends & 1 && DAT_00a3d2ec[67]) {
                int thick = magnitude(DAT_00a3d2ec[67]->field_8);
                left += thick / 2 + thick % 2;
            }
        } else
            look = 7;
        int height = magnitude(DAT_00a3d2ec[look]->field_c);
        at.left = left;
        at.right = right;
        at.top = top - height / 2;
        at.bottom = height + at.top;
    }
    Class_0073b310 *line = new_label();
    line->LS_00638770(DAT_00759e7c, 0x90000000, &at, this, field_174.field_8 + 0x7080,
                      DAT_00a3d2ec[look]);
    int index = field_174.field_8;
    array_set_size(&field_174, index + 1);
    field_174.field_4[index] = line;
}

// --- a place's tip -----------------------------------------------------------------------

STATIC_TEXT(DAT_00780aec, FUN_00515120)
STATIC_TEXT(DAT_00780ae8, FUN_005150f0)
STATIC_TEXT(DAT_00780ae4, FUN_005150c0)
STATIC_TEXT(DAT_00780ae0, FUN_00515090)

// A text made of others, taken for one of them
struct JoinedText : public LSType_00715ff0 {
    __forceinline JoinedText() {}
    __forceinline ~JoinedText() { drop_text(*this); }
};

extern "C" void __stdcall FUN_00514cb0(Type_00511020 *place, LSType_00715ff0 *out)
{
    if (!place) {
        empty_text(*out);
        return;
    }
    const Class_00735bb0 *item = &DAT_00767ac0.field_18.field_4[place->field_0];
    {
        Type_006fe590 key;
        key.make("translate");
        key.append(item->field_1c);
        look_up_text(out, key.field_0->field_c);
        key.release();
    }
    if (place->field_4)
        return;
    START_STATIC(DAT_00780aec, DAT_00780af0, 1, FUN_00515120)
    START_STATIC(DAT_00780ae8, DAT_00780af0, 2, FUN_005150f0)
    START_STATIC(DAT_00780ae4, DAT_00780af0, 4, FUN_005150c0)
    look_up_once(DAT_00780aec, "translateResearchTreeCostFormat");
    LS_00408f00(&DAT_00780ae8, DAT_00780aec.chars(), place->field_8);
    FUN_00515150(place->field_c, &DAT_00780ae4);
    {
        JoinedText a, b, c, d;
        share_text(*out,
                   *LS_00716de0(&d,
                                LS_00716ea0(&c,
                                            LS_00716de0(&b, LS_00716ea0(&a, out, DAT_00745ccc),
                                                        &DAT_00780ae8),
                                            DAT_00745ccc),
                                &DAT_00780ae4));
    }
    if (place->field_10 != -1) {
        START_STATIC(DAT_00780ae0, DAT_00780af0, 8, FUN_00515090)
        FUN_00510e00(place->field_10, &DAT_00780ae0);
        JoinedText a, b;
        share_text(*out, *LS_00716de0(&b, LS_00716ea0(&a, out, DAT_00745ccc), &DAT_00780ae0));
    }
}

int Class_00734978::FUN_005110f0(DWORD ticks)
{
    if (!(field_58 & 0x10000)) {
        int y = DAT_00a3d534 / 8;
        int x = DAT_00a3d530 / 8;
        POINT point = { x, y };
        if (PtInRect(&field_60, point) && (!field_70 || FUN_00668150(x, y) == field_70)) {
            if (field_7c == -1) {
                field_74 = x;
                field_7c = ticks;
                field_78 = y;
                return 1;
            }
            if (field_7c >= ticks) {
                if (x != field_74 || y != field_78) {
                    field_74 = x;
                    field_7c = ticks;
                    field_78 = y;
                }
                return 1;
            }
            int hidden = field_58 & 0x4000;
            if (!hidden && (!field_80 || !field_80->field_40))
                return 1;
            if (field_80 && field_80->field_40) {
                field_80->field_40 = 0;
                FUN_00514cb0(field_80, &field_5c);
                SIZE size = FUN_00665980(field_5c.chars(), 0, DAT_00a3d2ec[19]->found_font_first(0),
                                         -1, 0);
                int across = field_20.right - field_20.left;
                if (across < size.cx || across - size.cx > 10) {
                    field_20.right = field_20.left + magnitude(DAT_00a3d2ec[19]->field_8) + size.cx;
                    field_8.FUN_0063b4f0(0, -1, 1);
                }
                int height = field_20.bottom - field_20.top;
                if (height < size.cy || height - size.cy > 10) {
                    field_20.bottom = field_20.top + magnitude(DAT_00a3d2ec[19]->field_c) + size.cy;
                    field_8.FUN_0063b4f0(0, -1, 1);
                }
            }
            if (!hidden) {
                FUN_0065f2c0();
                return 1;
            }
            int below = (int)(DAT_00a3d2dc * 24.0f);
            field_58 &= ~0x4000;
            // Below the mouse, or above it where there's no room
            if (field_20.bottom - field_20.top + below + y > DAT_00a3d23c)
                below = field_20.top - field_20.bottom;
            if (field_20.right - field_20.left + x > DAT_00a3d238)
                x = field_20.left - field_20.right + DAT_00a3d238;
            FUN_00667b20(x - field_20.left, y + below - field_20.top);
            FUN_0065f2c0();
            return 1;
        }
    }
    if (field_7c != -1) {
        field_7c = -1;
        if (!(field_58 & 0x4000)) {
            field_58 |= 0x4000;
            FUN_0065f2c0();
        }
    }
    return 1;
}
