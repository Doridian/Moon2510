// The dialogs over a level where things are made: the construction (its
// small functions only), the researches in a list and the research tree
// (src/dialog.h).
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "player.h"

static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata
extern "C" int is_paused();             // whether the game is paused

extern "C" int LSDAT_007a263c;          // the button that stops the researches has a look
extern "C" const char g_empty_text[];   // an empty text

extern "C" BYTE DAT_00780df0, DAT_00780bf4, DAT_00780bec, DAT_00780b08, DAT_00780b00;

// A control of a dialog's says that the game is paused, or nothing
#define SAY_PAUSED(id, string, guard, destroyed)                              \
    Control *control = (Control *)this->control(id);                          \
    if (control) {                                                            \
        START_STATIC(string, guard, 1, destroyed)                             \
        look_up(string, "translateFullDialogInfoGamePaused");                 \
        WideText text;                                                          \
        text.init();                                                          \
        if (is_paused())                                                      \
            share_text(text, string);                                         \
        control->set_text(&text);                                             \
        drop_text(text);                                                      \
    }

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// The button that stops the player's researches, or lets them go on: as they
// are now, if shown says otherwise
#define SHOW_STOPPED(shown, id, pause, resume, guard, pause_destroyed, resume_destroyed, after)  \
    if (shown != g_interface->get_part()->player->field_294) {                \
        shown = g_interface->get_part()->player->field_294;                   \
        Control *button = (Control *)control(id);                             \
        if (button) {                                                         \
            if (LSDAT_007a263c) {                                             \
                RECT place = button->screen_place;                            \
                button->close();                                              \
                new_button()->make_button(g_empty_text, 0x90000000, &place, this, id,  \
                                          g_looks[shown ? 39 : 37]);          \
                after                                                         \
                return;                                                       \
            }                                                                 \
            START_STATIC(pause, guard, 2, pause_destroyed)                    \
            START_STATIC(resume, guard, 4, resume_destroyed)                  \
            if (!pause.buffer->length) {                                      \
                look_up_text(&pause, "translatePauseResearching");            \
                look_up_text(&resume, "translateResumeResearching");          \
            }                                                                 \
            WideText text;                                                    \
            text.init();                                                      \
            if (g_interface->get_part()->player->field_294)                   \
                share_text(text, resume);                                     \
            else                                                              \
                share_text(text, pause);                                      \
            button->set_text(&text);                                          \
            drop_text(text);                                                  \
        }                                                                     \
    }

// All the money of the player whose part is shown: that of each of its
// parts with labs
static __forceinline int all_money()
{
    Player *player = g_interface->get_part()->player;
    int money = 0;
    for (int i = 0; i < 4; i++) {
        if (player->field_14c[i] > 0 && player->part_in(i))
            money += player->part_in(i)->money;
    }
    return money;
}

Dialog *TabControl::FUN_004f8f20(int index)
{
    return page(index);
}

// --- the construction ------------------------------------------------------------

int ConstructionDialog::FUN_004f83a0()
{
    return 10;
}

int ConstructionDialog::FUN_004f83b0()
{
    return field_90 == 0;
}

int ConstructionDialog::FUN_004f83c0()
{
    return field_90 == 1;
}

STATIC_TEXT(DAT_00780dec, FUN_004f9010)

void ConstructionDialog::FUN_004f8f40()
{
    SAY_PAUSED(0x603d, DAT_00780dec, DAT_00780df0, FUN_004f9010)
}

void ConstructionDialog::FUN_004f9be0(CountedObject *object)
{
    if (field_90 == 1
        && g_interface->get_part()->player->research->best_entries[6].count > 0)
        added((Building *)object);
}

void ConstructionDialog::FUN_004f9c20(CountedObject *object)
{
    if (field_90 == 1
        && g_interface->get_part()->player->research->best_entries[6].count > 0)
        FUN_004f95f0((Building *)object, 0);
}

void ConstructionDialog::FUN_004f9c60(Building *building)
{
    added(building);
}

void ConstructionDialog::FUN_004f9d80(int id)
{
    FUN_004f9da0(id, -1, 0);
}

int ProductionItemPage::FUN_0050aec0()
{
    return 11;
}

// --- the researches --------------------------------------------------------------

Class_00734818 *Class_00734818::construct()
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
    destruct();
    if (flags & 1)
        deallocate(this);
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
    LabPage *page;
    for (int i = 0; (page = (LabPage *)field_90->page(i)) != 0; i++)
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
        format_wide(&DAT_00780be8, L"%d", field_94);
        if (field_98)
            field_98->set_text(&DAT_00780be8);
    }
    LabPage *page;
    for (int i = 0; (page = (LabPage *)field_90->page(i)) != 0; i++)
        page->FUN_0050dd40(0);
    SHOW_STOPPED(field_a4, 0x601d, LSDAT_007a1d7c, LSDAT_007a1d78, DAT_00780bec, LS_0050d8f0, LS_0050d8c0, ;)
}

int LabPage::FUN_0050d2f0()
{
    return 13;
}

void LabPage::FUN_0050d8b0()
{
    if (!field_c8)
        return;
    int count = field_cc.count;
    for (int i = 0; i < count; i++) {
        if (field_cc.elements[i] && field_cc.elements[i]->FUN_00546c50_s3())
            field_cc.elements[i]->FUN_0063aa60();
        ControlTip *none = *(ControlTip *const *)&DAT_00733cb0;
        ControlTip **tip = &field_cc.elements[i];
        if (*tip)
            (*tip)->give_up();
        *tip = none;
    }
    if (field_cc.count > 0) {
        ControlTip **tip = field_cc.elements;
        for (int n = field_cc.count; n; n--, tip++) {
            if (*tip)
                (*tip)->give_up();
        }
        field_cc.count = 0;
    }
}

void LabPage::FUN_0050d990(int on)
{
    if (!field_c8)
        return;
    int count = field_cc.count;
    for (int i = 0; i < count; i++) {
        ControlTip *tip = field_cc.elements[i];
        if (tip)
            tip->FUN_0063ac10(on);
    }
}

// --- the research tree -----------------------------------------------------------

void ResearchNode::destruct()
{
    int i = 0;
    field_18 = 0;
    for (; i < children.count; i++) {
        ResearchNode *place = children.elements[i];
        if (place) {
            place->destruct();
            deallocate(place);
            children.elements[i] = 0;
        }
    }
    children.FUN_006c5cd0(0, -1, 1);
    destroy_array(children, &ResearchNodeArray::vftable);
}

ResearchTree *ResearchTree::FUN_00511660(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchTree::FUN_00512ec0()
{
    return 14;
}

void ResearchTree::FUN_00513a50(int page)
{
    if (field_d4 - first_column > field_f8) {
        if (page) {
            if (field_d4 - first_column - field_f8 <= field_f8) {
                first_column = field_d4 - field_f8;
                if (first_column < 0)
                    first_column = 0;
            } else
                first_column += field_f8;
        } else
            first_column++;
        scroll(first_column, first_row);
    }
    FUN_005138f0();
}

void ResearchTree::FUN_00513b00(int page)
{
    if (field_d8 - first_row > field_fc) {
        if (page) {
            if (field_d8 - first_row - field_fc <= field_fc) {
                first_row = field_d8 - field_fc;
                if (first_row < 0)
                    first_row = 0;
            } else
                first_row += field_fc;
        } else
            first_row++;
        scroll(first_column, first_row);
    }
    FUN_005138f0();
}

STATIC_TEXT(DAT_00780b04, FUN_00513c80)
STATIC_TEXT(LSDAT_007a1c8c, LS_00515120)
STATIC_TEXT(LSDAT_007a1c88, LS_005150f0)

void ResearchTree::FUN_00513bb0()
{
    int money = all_money();
    if (money != field_e4) {
        field_e4 = money;
        START_STATIC(DAT_00780b04, DAT_00780b08, 1, FUN_00513c80)
        format_wide(&DAT_00780b04, L"%d", field_e4);
        if (field_110)
            field_110->set_text(&DAT_00780b04);
    }
    SHOW_STOPPED(field_198, 0x604e, LSDAT_007a1c8c, LSDAT_007a1c88, DAT_00780b08, LS_00515120, LS_005150f0,
                 FUN_005168b0();)
    FUN_005168b0();
}

STATIC_TEXT(DAT_00780afc, FUN_00513d80)

void ResearchTree::FUN_00513cb0()
{
    SAY_PAUSED(0x6049, DAT_00780afc, DAT_00780b00, FUN_00513d80)
}

int ResearchTree::FUN_00513db0()
{
    int was = field_e0;
    field_e0 = 0;
    return was;
}

int ResearchTree::FUN_00513dd0()
{
    int was = field_dc;
    field_dc = 0;
    return was;
}

void ResearchTree::FUN_00513df0(int column, int row)
{
    scroll(column, row);
}

void ResearchTree::FUN_00513e40(ResearchNode *place, int hidden)
{
    if (!place)
        return;
    if (hidden) {
        place->field_38 = -1;
        place->field_3c = -1;
        for (int i = 0; i < place->children.count; i++)
            FUN_00513e40(place->children.elements[i], 1);
        return;
    }
    if (place->field_30 < first_column + field_f8 && place->field_34 < first_row + field_fc) {
        if (place->field_30 >= first_column && place->field_34 >= first_row) {
            place->field_38 = place->field_30 - first_column;
            place->field_3c = place->field_34 - first_row;
            FUN_00513f50(place, place->field_38, place->field_3c);
        } else {
            place->field_38 = -1;
            place->field_3c = -1;
        }
        for (int i = 0; i < place->children.count; i++)
            FUN_00513e40(place->children.elements[i], 0);
        return;
    }
    place->field_38 = -1;
    place->field_3c = -1;
    for (int i = 0; i < place->children.count; i++)
        FUN_00513e40(place->children.elements[i], 1);
}

int ResearchTree::FUN_005167c0(ResearchNode *place)
{
    if (!place)
        return 0;
    int last = place->field_34;
    int count = place->children.count;
    ResearchNode **child = place->children.elements;
    for (int i = 0; i < count; i++) {
        int row = FUN_005167c0(child[i]);
        if (row > last)
            last = row;
    }
    return last;
}

void ResearchTree::FUN_00516810(unsigned item)
{
    Class_00734a9c::Entry *entry = map_find(field_a4, item);
    if (entry) {
        ResearchNode *place = entry->field_c;
        if (place) {
            place->field_4 = 1;
            place->field_40 = 1;
            if (place->field_38 != -1) {
                Button *shown = button(place->field_38, place->field_3c);
                if (shown)
                    shown->set_checked(1);
            }
        }
    }
}
