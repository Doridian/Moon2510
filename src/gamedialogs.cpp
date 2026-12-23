// The dialogs over a level where things are made: the construction (its
// small functions only), the researches in a list and the research tree
// (src/dialog.h).
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "player.h"

static Class_0073d150 *const DAT_00733cb0 = 0;  // 0, in .rdata
extern "C" int FUN_0040b030();          // whether the game is paused

extern "C" int LSDAT_007a263c;          // the button that stops the researches has a look
extern "C" const char DAT_00759e7c[];   // an empty text

extern "C" BYTE DAT_00780df0, DAT_00780bf4, DAT_00780bec, DAT_00780b08, DAT_00780b00;

// A control of a dialog's says that the game is paused, or nothing
#define SAY_PAUSED(id, string, guard, destroyed)                              \
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);             \
    if (control) {                                                            \
        START_STATIC(string, guard, 1, destroyed)                             \
        look_up(string, "translateFullDialogInfoGamePaused");                 \
        LSType_00715ff0 text;                                                   \
        text.init();                                                          \
        if (FUN_0040b030())                                                   \
            share_text(text, string);                                         \
        control->FUN_0062b8c0(&text);                                         \
        drop_text(text);                                                      \
    }

// The button that stops the researches or goes on with them, when that has
// changed: made again with its other look, or given its other text
#define SHOW_STOPPED(shown, id, guard, stop, stop_destroyed, on, on_destroyed, after)     \
    if (shown != DAT_00767a68->FUN_0047e0a0()->field_8->field_294) {                      \
        shown = DAT_00767a68->FUN_0047e0a0()->field_8->field_294;                         \
        Class_0073badc *control = (Class_0073badc *)FUN_0062a140(id);                     \
        if (control) {                                                                    \
            if (LSDAT_007a263c) {                                                         \
                RECT place = control->field_20;                                           \
                control->FUN_0062b190();                                                  \
                Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);  \
                button = button ? button->FUN_0062c570() : 0;                             \
                button->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, this, id,          \
                                     DAT_00a3d2ec[shown ? 39 : 37]);                      \
                after;                                                                    \
                return;                                                                   \
            }                                                                             \
            START_STATIC(stop, guard, 2, stop_destroyed)                                  \
            START_STATIC(on, guard, 4, on_destroyed)                                      \
            if (!stop.field_0->field_8) {                                                 \
                look_up_text(&stop, "translatePauseResearching");                         \
                look_up_text(&on, "translateResumeResearching");                          \
            }                                                                             \
            LSType_00715ff0 text;                                                         \
            text.init();                                                                  \
            if (DAT_00767a68->FUN_0047e0a0()->field_8->field_294)                         \
                share_text(text, on);                                                     \
            else                                                                          \
                share_text(text, stop);                                                   \
            control->FUN_0062b8c0(&text);                                                 \
            drop_text(text);                                                              \
        }                                                                                 \
    }

// All the money of the player whose part is shown: that of each of its
// parts with labs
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

Class_0073b1bc *Class_0073b520::FUN_004f8f20(int index)
{
    return page(index);
}

// --- the construction ------------------------------------------------------------

int Class_00734658::FUN_004f83a0()
{
    return 10;
}

int Class_00734658::FUN_004f83b0()
{
    return field_90 == 0;
}

int Class_00734658::FUN_004f83c0()
{
    return field_90 == 1;
}

STATIC_TEXT(DAT_00780dec, FUN_004f9010)

void Class_00734658::FUN_004f8f40()
{
    SAY_PAUSED(0x603d, DAT_00780dec, DAT_00780df0, FUN_004f9010)
}

void Class_00734658::FUN_004f9be0(Class_0073d150 *object)
{
    if (field_90 == 1
        && DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_1b4[6].field_8 > 0)
        added((Class_0072c744 *)object);
}

void Class_00734658::FUN_004f9c20(Class_0073d150 *object)
{
    if (field_90 == 1
        && DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_1b4[6].field_8 > 0)
        FUN_004f95f0((Class_0072c744 *)object, 0);
}

void Class_00734658::FUN_004f9c60(Class_0072c744 *building)
{
    added(building);
}

void Class_00734658::FUN_004f9d80(int id)
{
    FUN_004f9da0(id, -1, 0);
}

int Class_007346f0::FUN_0050aec0()
{
    return 11;
}

// --- the researches --------------------------------------------------------------

Class_00734818 *Class_00734818::FUN_0050b520()
{
    FUN_00626d60();
    field_90 = 0;
    field_98 = 0;
    field_94 = 0;
    field_9c = 0;
    field_a0 = 0;
    field_a4 = 0;
    set_vftable(this, &Class_00734818::vftable);
    return this;
}

Class_00734818 *Class_00734818::FUN_0050b550(unsigned flags)
{
    set_vftable(this, &Class_00734818::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00734818::FUN_0050c1e0()
{
    return 12;
}

STATIC_TEXT(DAT_00780bf0, FUN_0050c780)

void Class_00734818::FUN_0050c6b0()
{
    SAY_PAUSED(0x601c, DAT_00780bf0, DAT_00780bf4, FUN_0050c780)
}

int Class_00734818::FUN_0050c7b0()
{
    int was = field_9c;
    field_9c = 0;
    return was;
}

int Class_00734818::FUN_0050c7c0()
{
    int was = field_a0;
    field_a0 = 0;
    return was;
}

int Class_00734818::FUN_0050c7d0(int x, int y, unsigned keys)
{
    if (field_90 && field_90->current() && !field_90->current()->FUN_00667c90(x, y, keys))
        FUN_0062a9f0(x, y, keys);
    return -1;
}

void Class_00734818::FUN_0050c830()
{
    Class_007348b4 *page;
    for (int i = 0; (page = (Class_007348b4 *)field_90->page(i)) != 0; i++)
        page->FUN_0050dd40(1);
}

STATIC_TEXT(DAT_00780be8, FUN_0050c940)
STATIC_TEXT(LSDAT_007a1d7c, LS_0050d8f0)
STATIC_TEXT(LSDAT_007a1d78, LS_0050d8c0)

void Class_00734818::FUN_0050c860()
{
    int money = all_money();
    if (money != field_94) {
        field_94 = money;
        START_STATIC(DAT_00780be8, DAT_00780bec, 1, FUN_0050c940)
        LS_00408f00(&DAT_00780be8, L"%d", field_94);
        if (field_98)
            field_98->FUN_0062b8c0(&DAT_00780be8);
    }
    Class_007348b4 *page;
    for (int i = 0; (page = (Class_007348b4 *)field_90->page(i)) != 0; i++)
        page->FUN_0050dd40(0);
    SHOW_STOPPED(field_a4, 0x601d, DAT_00780bec, LSDAT_007a1d7c, LS_0050d8f0, LSDAT_007a1d78,
                 LS_0050d8c0, (void)0)
}

int Class_007348b4::FUN_0050d2f0()
{
    return 13;
}

void Class_007348b4::FUN_0050d8b0()
{
    if (!field_c8)
        return;
    int count = field_cc.field_8;
    for (int i = 0; i < count; i++) {
        if (field_cc.field_4[i] && field_cc.field_4[i]->FUN_00546c50_s3())
            field_cc.field_4[i]->FUN_0063aa60();
        Class_0073c668 *none = *(Class_0073c668 *const *)&DAT_00733cb0;
        Class_0073c668 **tip = &field_cc.field_4[i];
        if (*tip)
            (*tip)->give_up();
        *tip = none;
    }
    if (field_cc.field_8 > 0) {
        Class_0073c668 **tip = field_cc.field_4;
        for (int n = field_cc.field_8; n; n--, tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        field_cc.field_8 = 0;
    }
}

void Class_007348b4::FUN_0050d990(int on)
{
    if (!field_c8)
        return;
    int count = field_cc.field_8;
    for (int i = 0; i < count; i++) {
        Class_0073c668 *tip = field_cc.field_4[i];
        if (tip)
            tip->FUN_0063ac10(on);
    }
}

// --- the research tree -----------------------------------------------------------

void Type_00511020::FUN_00511020()
{
    int i = 0;
    field_18 = 0;
    for (; i < field_1c.field_8; i++) {
        Type_00511020 *place = field_1c.field_4[i];
        if (place) {
            place->FUN_00511020();
            FUN_0071e2bc(place);
            field_1c.field_4[i] = 0;
        }
    }
    field_1c.FUN_006c5cd0(0, -1, 1);
    destroy_array(field_1c, &Class_00734968::vftable);
}

Class_00734a04 *Class_00734a04::FUN_00511660(unsigned flags)
{
    FUN_00511690();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00734a04::FUN_00512ec0()
{
    return 14;
}

void Class_00734a04::FUN_00513a50(int page)
{
    if (field_d4 - field_104 > field_f8) {
        if (page) {
            if (field_d4 - field_104 - field_f8 <= field_f8) {
                field_104 = field_d4 - field_f8;
                if (field_104 < 0)
                    field_104 = 0;
            } else
                field_104 += field_f8;
        } else
            field_104++;
        scroll(field_104, field_108);
    }
    FUN_005138f0();
}

void Class_00734a04::FUN_00513b00(int page)
{
    if (field_d8 - field_108 > field_fc) {
        if (page) {
            if (field_d8 - field_108 - field_fc <= field_fc) {
                field_108 = field_d8 - field_fc;
                if (field_108 < 0)
                    field_108 = 0;
            } else
                field_108 += field_fc;
        } else
            field_108++;
        scroll(field_104, field_108);
    }
    FUN_005138f0();
}

STATIC_TEXT(DAT_00780b04, FUN_00513c80)
STATIC_TEXT(LSDAT_007a1c8c, LS_00515120)
STATIC_TEXT(LSDAT_007a1c88, LS_005150f0)

void Class_00734a04::FUN_00513bb0()
{
    int money = all_money();
    if (money != field_e4) {
        field_e4 = money;
        START_STATIC(DAT_00780b04, DAT_00780b08, 1, FUN_00513c80)
        LS_00408f00(&DAT_00780b04, L"%d", field_e4);
        if (field_110)
            field_110->FUN_0062b8c0(&DAT_00780b04);
    }
    SHOW_STOPPED(field_198, 0x604e, DAT_00780b08, LSDAT_007a1c8c, LS_00515120, LSDAT_007a1c88,
                 LS_005150f0, FUN_005168b0())
    FUN_005168b0();
}

STATIC_TEXT(DAT_00780afc, FUN_00513d80)

void Class_00734a04::FUN_00513cb0()
{
    SAY_PAUSED(0x6049, DAT_00780afc, DAT_00780b00, FUN_00513d80)
}

int Class_00734a04::FUN_00513db0()
{
    int was = field_e0;
    field_e0 = 0;
    return was;
}

int Class_00734a04::FUN_00513dd0()
{
    int was = field_dc;
    field_dc = 0;
    return was;
}

void Class_00734a04::FUN_00513df0(int column, int row)
{
    scroll(column, row);
}

void Class_00734a04::FUN_00513e40(Type_00511020 *place, int hidden)
{
    if (!place)
        return;
    if (hidden) {
        place->field_38 = -1;
        place->field_3c = -1;
        for (int i = 0; i < place->field_1c.field_8; i++)
            FUN_00513e40(place->field_1c.field_4[i], 1);
        return;
    }
    if (place->field_30 < field_104 + field_f8 && place->field_34 < field_108 + field_fc) {
        if (place->field_30 >= field_104 && place->field_34 >= field_108) {
            place->field_38 = place->field_30 - field_104;
            place->field_3c = place->field_34 - field_108;
            FUN_00513f50(place, place->field_38, place->field_3c);
        } else {
            place->field_38 = -1;
            place->field_3c = -1;
        }
        for (int i = 0; i < place->field_1c.field_8; i++)
            FUN_00513e40(place->field_1c.field_4[i], 0);
        return;
    }
    place->field_38 = -1;
    place->field_3c = -1;
    for (int i = 0; i < place->field_1c.field_8; i++)
        FUN_00513e40(place->field_1c.field_4[i], 1);
}

int Class_00734a04::FUN_005167c0(Type_00511020 *place)
{
    if (!place)
        return 0;
    int last = place->field_34;
    for (int i = 0; i < place->field_1c.field_8; i++) {
        int row = FUN_005167c0(place->field_1c.field_4[i]);
        if (row > last)
            last = row;
    }
    return last;
}

void Class_00734a04::FUN_00516810(unsigned item)
{
    Class_00734a9c::Entry *entry = map_find(field_a4, item);
    if (entry) {
        Type_00511020 *place = entry->field_c;
        if (place) {
            place->field_4 = 1;
            place->field_40 = 1;
            if (place->field_38 != -1) {
                Class_0073b264 *shown = button(place->field_38, place->field_3c);
                if (shown)
                    shown->FUN_0062d470(1);
            }
        }
    }
}
