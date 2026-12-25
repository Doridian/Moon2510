// The page of what's selected made, let go of, and shown again
// (SelectionPage, src/pages.h; its smaller functions are in src/pages.cpp)
#include <windows.h>
#include <stdlib.h>
#include "objectkind.h"
#include "lists.h"
#include "pages.h"
#include "pagetools.h"
#include "pagestrings.h"
#include "game.h"
#include "params.h"
#include "part.h"
#include "player.h"
#include "vehicle.h"
#include "vehicle731b44.h"
#include "level.h"
#include "terrain.h"
#include "command.h"
#include "keys.h"

extern "C" CountedObject *g_selected_object;  // the object it shows, held
extern "C" int __stdcall FUN_006be830(int x, int y, const RECT *edges);   // src/terrain.cpp's

// One of three parts of a rectangle, side by side or one above another
extern "C" void __stdcall FUN_004d53e0(const RECT *all, int width, int height, int index,
                                       int down, RECT *part)
{
    if (down) {
        int step = ((all->bottom - 4 * height - all->top) / 3 + height) * index;
        part->left = all->left;
        part->right = all->right;
        part->top = all->top + step;
        part->bottom = all->top + step + height;
    } else {
        int step = ((all->right - 4 * width - all->left) / 3 + width) * index;
        part->left = all->left + step;
        part->right = all->left + step + width;
        part->top = all->top;
        part->bottom = all->bottom;
    }
}

SelectionPage *SelectionPage::construct()
{
    FUN_0063a450();
    field_a0.buffer = 0;
    field_a0.init();
    field_d8 = 0;
    field_dc = 0;
    for (int i = 0; i < 4; i++)
        field_e0[i] = 0;
    field_f0.construct();
    field_134.construct();
    field_14c.construct();
    field_160.construct();
    field_174.construct();
    field_188.construct();
    memset(&field_1a0, 0, sizeof field_1a0);
    memset(&field_1b0, 0, sizeof field_1b0);
    memset(&field_204, 0, sizeof field_204);
    set_vftable(this, &vftable);
    clear(g_selected_object, 0);
    field_94 = 0;
    field_10c = 0;
    field_110 = 0;
    field_1f0 = 0;
    field_114 = 0;
    field_118 = 0;
    field_11c = 0;
    field_120 = 0;
    DAT_00746568 = g_parameters.FUN_004ba710(3);
    DAT_0074656c = g_parameters.FUN_004ba710(4);
    return this;
}

static __forceinline void release_called(ControlTip **tip)
{
    ((HeldReference *)tip)->FUN_006cde90();
}

// close_tip_called for a tip in a list, which is looked up again after each call
static __forceinline void close_tip_at(Tips &tips, int at)
{
    if (tips.elements[at] && tips.elements[at]->FUN_00546c50_s3())
        tips.elements[at]->FUN_0063aa60();
    ControlTip *&tip = tips.elements[at];
    if (tip)
        tip->release_reference();
    tip = 0;
}

void SelectionPage::destruct()
{
    set_vftable(this, &vftable);
    int i, count = field_14c.count;
    for (i = 0; i < count; i++)
        close_tip_at(field_14c, i);
    count = field_14c.count;
    if (count > 0) {
        for (ControlTip **tip = field_14c.elements; count; count--, tip++)
            release_called(tip);
        field_14c.count = 0;
    }
    close_tip_called(field_dc);
    empty_text(field_a0);
    for (i = 0; i < 4; i++)
        close_tip_called(field_e0[i]);
    count = field_f0.count;
    for (i = 0; i < count; i++)
        close_tip_at(field_f0, i);
    count = field_f0.count;
    if (count > 0) {
        for (ControlTip **tip = field_f0.elements; count; count--, tip++)
            ((HeldReference *)tip)->deleting_destructor(0);
        field_f0.count = 0;
    }
    field_188.destroy();
    set_vftable(&field_174, &LSClass_0074faa4::vftable);
    if (field_174.elements) {
        destruct_strings(field_174.elements, field_174.count);
        deallocate(field_174.elements);
        field_174.elements = 0;
    }
    set_vftable(&field_174, &ArrayRoot::vftable);
    field_160.destroy();
    set_vftable(&field_14c, &Class_00733d90::vftable);
    if (field_14c.elements) {
        ControlTip **tip = field_14c.elements;
        for (count = field_14c.count; count; count--, tip++)
            ((HeldReference *)tip)->deleting_destructor(0);
        deallocate(field_14c.elements);
        field_14c.elements = 0;
    }
    set_vftable(&field_14c, &ArrayRoot::vftable);
    field_134.FUN_00524c00();
    field_f0.FUN_00524c80();
    ControlTip **tip = &field_e0[4];
    for (i = 5; --i >= 0;)
        release_called(--tip);
    release_called(&field_d8);
    field_a0.destroy();
    Dialog::destruct();
}

// Made as a page of the tabs; the page they showed has its tips turned off
int SelectionPage::FUN_004d38e0(TabControl *tabs, int index)
{
    RECT rect = { 0, 0, 0, 0 };
    WideText name;
    name.init();
    tabs->place_inside_frame(&rect);
    FUN_0063a510(0x10000001, &rect, 0);
    if (rect.right - rect.left > rect.bottom - rect.top)
        field_19c = 1;
    else
        field_19c = 0;
    if (field_19c) {
        START_STATIC(DAT_00781404, DAT_00781408, 1, FUN_004d3b50)
        look_up_once(DAT_00781404, "translateTabUnitsLong");
        name.ref(&DAT_00781404);
    } else {
        START_STATIC(DAT_00781400, DAT_00781408, 2, FUN_004d3b20)
        look_up_once(DAT_00781400, "translateTabUnitsShort");
        name.ref(&DAT_00781400);
    }
    if (tabs->page_index >= 0) {
        Class_0073c5d0 *shown = (Class_0073c5d0 *)tabs->pages.elements[tabs->page_index];
        if (shown) {
            if (shown->class_bits() == 1)
                ((SelectionPage *)tabs->current())->turn_all_tips(0);
            else
                ((ItemPage *)tabs->current())->FUN_004e6260(1, 0);
        }
    }
    if (!tabs->insert_page(index, this, name.buffer->text, 0)) {
        name.release();
        return 0;
    }
    FUN_004d3b80();
    name.release();
    return 1;
}

void SelectionPage::FUN_004d6fd0()
{
    shown_kind = 0;
    field_94->set_shown(0);
    field_98->set_shown(0);
    if (field_c4)
        field_c4->set_shown(0);
    if (field_c8)
        field_c8->set_shown(0);
    if (field_cc)
        field_cc->set_shown(0);
    close_tip_called(field_dc);
    empty_text(field_a0);
    field_a4->set_shown(0);
    int i;
    for (i = 0; i < 6; i++)
        field_a8[i]->set_shown(0);
    field_10c->set_shown(0);
    if (DAT_00746574) {
        field_110->set_shown(0);
        for (i = 0; i < 4; i++)
            (&field_114)[i]->set_shown(0);
        for (i = 0; i < 4; i++)
            close_tip(field_e0[i]);
    }
    field_124->set_shown(0);
    field_128->set_shown(0);
    field_12c->set_shown(0);
    field_130->set_shown(0);
    FUN_004e33b0();
    Control *control = (Control *)this->control(0x600f);
    if (control)
        control->close();
}

// Shows the one object selected: its picture, its texts and, the player's
// own, its orders and commands
void SelectionPage::FUN_004d71d0()
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    int i = -1;
    if (*selected && !((ListSlot *)selected)->next(&i))
        FUN_0056d130(selected);
    if (!*selected)
        return;
    i = -1;
    List<ByDestructor>::next_live(*selected, i);
    MapObject *object = (MapObject *)(*selected)->elements[i];
    CountedObject *old = g_selected_object;
    g_selected_object = object;
    if (object)
        object->references++;
    if (old)
        old->give_up();
    if (own(object))
        field_1dc = 1;
    else
        field_1dc = 0;
    if (IS_A(object, OBJECT_UNIT_LIST))
        field_1d9 = 1;
    else
        field_1d9 = 0;
    FUN_004d9ad0(g_selected_object);
    FUN_004d7990(g_selected_object);
    if (field_1dc) {
        if (DAT_00746574)
            FUN_004d7ef0();
        FUN_004d9c50();
    }
}

// Shows several: their names in the list, the first of them held
void SelectionPage::FUN_004d7370()
{
    START_STATIC(DAT_007813d8, DAT_007813dc, 1, FUN_004d7540)
    field_10c->clear();
    ObjectArray *&selected = g_interface->selected_here()->array;
    int i = -1;
    clear(g_selected_object, 0);
    while (List<Inline>::next_live(selected, i)) {
        CountedObject *object = selected->elements[i];
        if (!g_selected_object) {
            g_selected_object = object;
            if (object)
                object->references++;
        }
        name_of_object(object, &DAT_007813d8);
        field_10c->add_last(DAT_007813d8.buffer->text);
    }
    if (DAT_00746574)
        FUN_004d7ef0();
    FUN_004d9c50();
}

// The first of the selected, whatever was before it let go of
static __forceinline MapObject *first_of(ObjectArray *&selected)
{
    int i = -1;
    List<ByDestructor>::next_live(selected, i);
    return (MapObject *)selected->elements[i];
}

// Nothing left of a list whose objects are all gone
static __forceinline void drop_dead(ObjectArray **selected)
{
    int i = -1;
    if (*selected && !((ListSlot *)selected)->next(&i))
        FUN_0056d130(selected);
}

void SelectionPage::FUN_004d5490(int force)
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    drop_dead(selected);
    if (!*selected) {
        clear(g_selected_object, 0);
        FUN_004d6fd0();
        return;
    }
    int i = -1;
    List<ByDestructor>::next_live(*selected, i);
    int single = !List<ByDestructor>::next_live(*selected, i);
    MapObject *object = first_of(*selected);
    int mine = own(object);
    if (!single) {
        FUN_004d6350(mine);
        FUN_004d7370();
    } else if (object != g_selected_object || shown_kind == 2 || force) {
        if (IS_A(object, OBJECT_BUILDING)) {
            FUN_004d6730(mine);
            FUN_004d7570();
        } else if (IS_A(object, OBJECT_TRANSPORT)) {
            FUN_004d6b80(mine);
            FUN_004d7780();
        } else {
            FUN_004d5f00(mine, object);
            FUN_004d71d0();
        }
    }
}

// One object held as what's shown, its picture and its texts; whether it's
// the player's
static __forceinline int show_one(SelectionPage *page)
{
    ObjectArray **selected = &g_interface->selected_here()->array;
    drop_dead(selected);
    if (!*selected)
        return 0;
    MapObject *object = first_of(*selected);
    CountedObject *old = g_selected_object;
    g_selected_object = object;
    if (object)
        object->references++;
    if (old)
        old->give_up();
    if (own(object))
        page->field_1dc = 1;
    else
        page->field_1dc = 0;
    page->field_1d9 = 0;
    page->FUN_004d9ad0(g_selected_object);
    page->FUN_004d7990(g_selected_object);
    if (!page->field_1dc)
        return 0;
    page->FUN_004d9c50();
    // Values no object has, for the texts to be made anew
    page->shown_values[0] = 0xabcdefab;
    page->shown_values[1] = 0xbcdefabc;
    page->shown_values[2] = 0xcdefabcd;
    page->shown_values[3] = 0xdefabcde;
    page->shown_values[4] = 0xefabcdef;
    page->shown_values[5] = 0xfabcdefa;
    page->shown_values[6] = 0xabcdefab;
    page->shown_values[7] = 0xbcdefabc;
    page->shown_values[8] = 0xcdefabcd;
    page->shown_values[9] = 0xdefabcde;
    Control *control = (Control *)page->control(0x600f);
    if (control)
        control->close();
    return 1;
}

void SelectionPage::FUN_004d7570()
{
    if (show_one(this))
        FUN_004da780();
}

void SelectionPage::FUN_004d7780()
{
    if (show_one(this))
        FUN_004e09a0();
}

void SelectionPage::FUN_004d8c50(MapObject *object)
{
    field_21c = 0xabcdefab;
    field_220 = 0xbcdefabc;
    field_224 = 0xcdefabcd;
    field_228 = 0xdefabcde;
    field_22c = 0xefabcdef;
    field_230 = 0xfabcdefa;
    field_234 = 0xabcdefab;
    field_238 = 0xbcdefabc;
    field_23c = 0xcdefabcd;
    field_240 = 0xdefabcde;
    field_244 = 0xefabcdef;
    field_248 = 0xfabcdefa;
    FUN_004d8d50(object, &field_21c, &field_228, &field_22c, &field_230, &field_234, &field_238,
                 &field_23c, &field_240, &field_244, &field_248);
    FUN_004d8ea0(field_21c, field_228, field_22c, field_230, field_234, field_238, field_23c,
                 field_240, field_244, field_248);
}

void SelectionPage::FUN_004d8d50(MapObject *object, int *state, int *hp, int *shield, int *b,
                                 int *armour, int *c, int *d, int *ammo, int *mines,
                                 int *resources)
{
    CActive *unit = (CActive *)object;
    if (!unit)
        return;
    if (unit->electronics == 0x400)
        *state = 2;
    else
        *state = (unit->flags & 8) >> 3;
    *hp = unit->GetHP();
    *shield = unit->GetShield();
    *b = unit->FUN_005463b0_s51();
    *armour = unit->entry_values[16];
    *c = unit->FUN_00415120();
    *d = unit->FUN_004151b0();
    if ((WORD)unit->FUN_005463b0_s59() > 0)
        *ammo = unit->GetAmmo();
    else
        *ammo = -1;
    if (IS_A(unit, OBJECT_MINELAYER))
        *mines = ((MineLayer *)unit)->field_198;
    else
        *mines = -1;
    if ((unit->class_bits() & 0x4c00101) == 0x4c00101 &&
        ((Class_00731b44 *)unit)->FUN_0049b0a0()) {
        Position tile;
        tile.x = tile.y = tile.z = 0;
        ((Class_00731b44 *)unit)->FUN_0049b0b0(&tile);
        *resources = FUN_006be830(tile.x, tile.y,
                                 &unit->player_part()->get_level()->edges);
    } else
        *resources = -1;
}

// The controls that show the object's values shown, for its picture, or not
static __forceinline void show_control(Control *control, int show)
{
    if (control)
        control->set_shown(show);
}

void SelectionPage::FUN_004d9880()
{
    DAT_00746570 = !DAT_00746570;
    if (shown_kind != 1 && shown_kind != 3 && shown_kind != 4)
        return;
    int i;
    if (DAT_00746570) {
        field_98->set_shown(5);
        if (!field_1d9) {
            if (field_cc && g_selected_object && ((CActive *)g_selected_object)->field_a4) {
                show_control(field_c4, 0);
                show_control(field_c8, 5);
            } else {
                show_control(field_c4, 5);
                show_control(field_c8, 0);
            }
            if (field_cc) {
                if (g_selected_object && ((CActive *)g_selected_object)->field_a4)
                    field_cc->set_shown(5);
                else
                    field_cc->set_shown(0);
            }
        } else {
            show_control(field_c4, 0);
            show_control(field_c8, 0);
            show_control(field_cc, 0);
        }
        close_tip_called(field_dc);
        empty_text(field_a0);
        field_a4->set_shown(5);
        for (i = 0; i < 6; i++)
            field_a8[i]->set_shown(0);
    } else {
        field_98->set_shown(0);
        show_control(field_c4, 0);
        show_control(field_c8, 0);
        show_control(field_cc, 0);
        close_tip_called(field_dc);
        empty_text(field_a0);
        field_a4->set_shown(0);
        for (i = 0; i < 6; i++)
            field_a8[i]->set_shown(5);
    }
    if (g_selected_object) {
        FUN_004d9ad0(g_selected_object);
        FUN_004d7990(g_selected_object);
    }
}

// The commands with no button of their own
// Which panels are shown, by bit (src/pages.cpp)
extern "C" unsigned g_panels_shown;
extern "C" WORD DAT_00746684[8];
extern "C" const float DAT_00733da4;
extern "C" float g_screen_scale;            // the interface's scale

// The commands counted, and their buttons shown from the first
void SelectionPage::FUN_004d9c50()
{
    int height = g_looks[3]->height;
    RECT room;
    if (shown_kind == 3 || shown_kind == 4)
        room = field_1b0;
    else
        room = field_1a0;
    if (field_19c) {
        int space = (int)(g_screen_scale * DAT_00733da4);
        field_200 = (room.bottom + (space / 2 - room.top)) / (height - space / 2);
    }
    SelectionCommandArray *commands = field_1f0;
    field_1f4 = 0;
    for (int i = 0; i < commands->count; i++) {
        MenuCommand *command = &commands->elements[i];
        int j;
        for (j = 0; j < 8; j++)
            if (DAT_00746684[j] == *(WORD *)command)
                break;
        if (j == 8 && !command->field_c)
            field_1f4++;
    }
    FUN_004d9e10(0);
    if (field_1f8 == 0)
        enable_back(0);
    else
        enable_back(1);
    if (field_1fc >= field_1f4 - 1)
        enable_forward(0);
    else
        enable_forward(1);
}

void SelectionPage::FUN_004e30a0()
{
    if (g_panels_shown & 0x10) {
        FUN_004e3940();
        FUN_004e3fa0();
        return;
    }
    CLOSE_TIPS(field_14c)
    close_tip(field_dc);
    for (int i = 0; i < 4; i++)
        close_tip(field_e0[i]);
    FUN_004e3fa0();
}

// --- its texts --------------------------------------------------------------

extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);
extern "C" int DAT_0074119c;                // how many resources a load is,
extern "C" int DAT_007411a0;                // and its worth

// The texts of several objects: how many they are, their hit points, and
// their damage unless it's -1
void SelectionPage::FUN_004d9630(int count, int hp, int, int damage)
{
    WideText line;
    line.init();
    for (int i = 0; i < 6; i++)
        field_a8[i]->LS_006383f0("");
    FORMAT(DAT_00781364, DAT_00781368, 1, FUN_004d9850, "translateUnitsCountFormat")
    format_wide(&line, DAT_00781364.buffer->text, count);
    field_a8[0]->set_text(&line);
    FORMAT(DAT_00781360, DAT_00781368, 2, FUN_004d9820, "translateUnitsTotalHPFormat")
    format_wide(&line, DAT_00781360.buffer->text, hp);
    field_a8[1]->set_text(&line);
    if (damage != -1) {
        FORMAT(DAT_0078135c, DAT_00781368, 4, FUN_004d97f0, "translateUnitsTotalDamageFormat")
        format_wide(&line, DAT_0078135c.buffer->text, damage);
        field_a8[2]->set_text(&line);
    }
    line.release();
}

// The texts of one, by what 0x4d8d50 gives: -1 is a value it hasn't. The
// player's own has them all
void SelectionPage::FUN_004d8ea0(int state, int hp, int shield, int most_shield, int armour,
                                 int damage, int range, int ammo, int mines, int resources)
{
    START_STATIC(DAT_00781394, DAT_00781398, 1, FUN_004d9570)
    for (int i = 0; i < 6; i++)
        field_a8[i]->LS_006383f0("");
    int line = 0;
    if (state == 2) {
        FORMAT(DAT_00781390, DAT_00781398, 2, FUN_004d9540,
               "translateInterfaceUnitComplitelyDisabled")
        DAT_00781394.ref(&DAT_00781390);
        field_a8[line++]->set_text(&DAT_00781394);
    } else if (state == 1) {
        FORMAT(DAT_0078138c, DAT_00781398, 4, FUN_004d9510, "translateInterfaceUnitDisabled")
        DAT_00781394.ref(&DAT_0078138c);
        field_a8[line++]->set_text(&DAT_00781394);
    }
    FORMAT(DAT_00781388, DAT_00781398, 8, FUN_004d94e0, "translateUnitsHPFormat")
    format_wide(&DAT_00781394, DAT_00781388.buffer->text, hp);
    field_a8[line++]->set_text(&DAT_00781394);
    if (most_shield > 0 && (state == 0 || damage == -1 || range == -1 || ammo == -1)) {
        FORMAT(DAT_00781384, DAT_00781398, 0x10, FUN_004d94b0, "translateUnitsShieldFormat")
        format_wide(&DAT_00781394, DAT_00781384.buffer->text, shield);
        field_a8[line++]->set_text(&DAT_00781394);
    }
    if (!field_1dc)
        return;
    FORMAT(DAT_00781380, DAT_00781398, 0x20, FUN_004d9480, "translateUnitsArmourFormat")
    format_wide(&DAT_00781394, DAT_00781380.buffer->text, armour);
    field_a8[line++]->set_text(&DAT_00781394);
    if (damage != -1) {
        FORMAT(DAT_0078137c, DAT_00781398, 0x40, FUN_004d9450, "translateUnitsDamageFormat")
        format_wide(&DAT_00781394, DAT_0078137c.buffer->text, damage);
        field_a8[line++]->set_text(&DAT_00781394);
    }
    if (ammo != -1 && mines != -1) {
        FORMAT(LSDAT_007a2560, DAT_00781398, 0x80, FUN_004d9420, "translateUnitsAmmoMinerFormat")
        format_wide(&DAT_00781394, LSDAT_007a2560.buffer->text, ammo, mines);
        field_a8[line++]->set_text(&DAT_00781394);
    } else if (ammo != -1 || mines != -1) {
        FORMAT(LSDAT_007a2558, DAT_00781374, 1, LS_004da110, "translateUnitsAmmoFormat")
        format_wide(&DAT_00781394, LSDAT_007a2558.buffer->text, ammo != -1 ? ammo : mines);
        field_a8[line++]->set_text(&DAT_00781394);
    }
    if (range != -1) {
        FORMAT(DAT_00781370, DAT_00781374, 2, FUN_004d93f0, "translateUnitsRangeFormat")
        format_wide(&DAT_00781394, DAT_00781370.buffer->text, range);
        field_a8[line++]->set_text(&DAT_00781394);
    }
    if (resources != -1 && line < 6) {
        FORMAT(DAT_0078136c, DAT_00781374, 4, FUN_004d93c0, "translateUnitsResourcesFormat")
        int loads = resources / DAT_0074119c;
        if (resources % DAT_0074119c)
            loads++;
        format_wide(&DAT_00781394, DAT_0078136c.buffer->text, loads * DAT_007411a0);
        field_a8[line]->set_text(&DAT_00781394);
    }
}

// --- its controls, by what it shows -----------------------------------------

// The bars as they are with the texts: the first two of the object's life,
// one or the other by whether it has a shield, and the shield's
static __forceinline void show_bars(SelectionPage *page)
{
    if (page->field_cc && g_selected_object && ((CActive *)g_selected_object)->field_a4) {
        if (page->field_c4)
            page->field_c4->set_shown(0);
        if (page->field_c8)
            page->field_c8->set_shown(5);
    } else {
        if (page->field_c4)
            page->field_c4->set_shown(5);
        if (page->field_c8)
            page->field_c8->set_shown(0);
    }
    if (page->field_cc) {
        if (g_selected_object && ((CActive *)g_selected_object)->field_a4)
            page->field_cc->set_shown(5);
        else
            page->field_cc->set_shown(0);
    }
}
static __forceinline void hide_bars(SelectionPage *page)
{
    if (page->field_c4)
        page->field_c4->set_shown(0);
    if (page->field_c8)
        page->field_c8->set_shown(0);
    if (page->field_cc)
        page->field_cc->set_shown(0);
}

// The picture's tip closed and its text emptied, the name and the texts
// shown (5) or hidden (0)
static __forceinline void show_texts(SelectionPage *page, int name, int texts)
{
    close_tip_called(page->field_dc);
    empty_text(page->field_a0);
    page->field_a4->set_shown(name);
    for (int i = 0; i < 6; i++)
        page->field_a8[i]->set_shown(texts);
}

// The orders' list and its four buttons, if there's one
static __forceinline void show_orders(SelectionPage *page, int how)
{
    page->field_110->set_shown(how);
    for (int i = 0; i < 4; i++)
        (&page->field_114)[i]->set_shown(how);
}
static __forceinline void hide_orders(SelectionPage *page)
{
    show_orders(page, 0);
    for (int i = 0; i < 4; i++)
        close_tip(page->field_e0[i]);
}

// The arrows moved to where they are with the orders' list, or back
static __forceinline void move_arrows(SelectionPage *page, int moved)
{
    if (page->field_1c8 == moved)
        return;
    if (moved) {
        page->field_124->move_by(page->field_1cc, page->field_1d0);
        page->field_128->move_by(page->field_1cc, page->field_1d0);
    } else {
        page->field_124->move_by(-page->field_1cc, -page->field_1d0);
        page->field_128->move_by(-page->field_1cc, -page->field_1d0);
    }
    page->field_1c8 = moved;
}

// The arrows and what's beside them
static __forceinline void show_arrows(SelectionPage *page, int arrows, int first, int second)
{
    page->field_124->set_shown(arrows);
    page->field_128->set_shown(arrows);
    page->field_12c->set_shown(first);
    page->field_130->set_shown(second);
}

static __forceinline void close_600f(SelectionPage *page)
{
    Control *control = (Control *)page->control(0x600f);
    if (control)
        control->close();
}

// For a unit, the player's own or not: a list of its orders too
void SelectionPage::FUN_004d5f00(int own, MapObject *object)
{
    shown_kind = 1;
    field_94->set_shown(5);
    if (DAT_00746570) {
        field_98->set_shown(5);
        if (object && IS_A(object, OBJECT_UNIT_LIST))
            hide_bars(this);
        else
            show_bars(this);
        show_texts(this, 5, 0);
    } else {
        field_98->set_shown(0);
        hide_bars(this);
        show_texts(this, 0, 5);
    }
    if (own) {
        field_10c->set_shown(0);
        if (DAT_00746574) {
            show_orders(this, 5);
            FUN_004e3520();
        }
        move_arrows(this, 0);
        show_arrows(this, 5, 5, 0);
    } else {
        field_10c->set_shown(0);
        if (DAT_00746574)
            hide_orders(this);
        show_arrows(this, 0, 0, 0);
        FUN_004e33b0();
    }
    close_600f(this);
}

// For several: the list of them, without texts
void SelectionPage::FUN_004d6350(int own)
{
    shown_kind = 2;
    field_10c->set_shown(5);
    field_94->set_shown(0);
    field_98->set_shown(0);
    hide_bars(this);
    show_texts(this, 0, 0);
    if (own) {
        if (DAT_00746574) {
            show_orders(this, 5);
            FUN_004e3520();
        }
        move_arrows(this, 0);
        show_arrows(this, 5, 5, 0);
    } else {
        if (DAT_00746574)
            hide_orders(this);
        show_arrows(this, 0, 0, 0);
        FUN_004e33b0();
    }
    close_600f(this);
}

// For a building or a transporter: no orders
static __forceinline void show_place(SelectionPage *page, int own)
{
    page->field_94->set_shown(5);
    if (DAT_00746570) {
        page->field_98->set_shown(5);
        show_bars(page);
        show_texts(page, 5, 0);
    } else {
        page->field_98->set_shown(0);
        hide_bars(page);
        show_texts(page, 0, 5);
    }
    page->field_10c->set_shown(0);
    if (DAT_00746574)
        hide_orders(page);
    if (own) {
        move_arrows(page, 1);
        show_arrows(page, 5, 0, 5);
    } else {
        show_arrows(page, 0, 0, 0);
        page->FUN_004e33b0();
    }
    close_600f(page);
}

void SelectionPage::FUN_004d6730(int own)
{
    shown_kind = 3;
    show_place(this, own);
}

void SelectionPage::FUN_004d6b80(int own)
{
    shown_kind = 4;
    show_place(this, own);
}

// --- its tips and its orders ------------------------------------------------

extern "C" int DAT_00746580;                // interface.ShowShortcutsInToolTips,
extern "C" int DAT_00746584;                // and ShowOtherToolTips
extern "C" const char *DAT_00746594[4];     // the keys of its orders' buttons' tips,
extern "C" int DAT_007465a4[4];             // and their commands
extern "C" WideText DAT_00781168[4]; // those tips' texts
extern "C" BYTE DAT_00781178;
extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0

extern "C" void FUN_004e38d0()
{
    for (int i = 4; --i >= 0;) {
        DAT_00781168[i].release();
        DAT_00781168[i].buffer = 0;
    }
}

// The four tips of its orders' buttons, made once
void SelectionPage::FUN_004e3520()
{
    int on = tabs()->current() && tabs()->current() == this && !DAT_00781454;
    if (!DAT_00746584 || !DAT_00746574 || (shown_kind != 1 && shown_kind != 2))
        return;
    int i;
    if (!(DAT_00781178 & 1)) {
        DAT_00781178 |= 1;
        for (i = 0; i < 4; i++) {
            DAT_00781168[i].buffer = 0;
            DAT_00781168[i].init();
        }
        atexit(FUN_004e38d0);
    }
    if (field_e0[0])
        return;
    START_STATIC(DAT_00781164, DAT_00781178, 2, FUN_004e38a0)
    START_STATIC(DAT_00781160, DAT_00781178, 4, FUN_004e3870)
    for (i = 0; i < 4; i++) {
        if (!(&field_114)[i])
            continue;
        look_up_once(DAT_00781168[i], DAT_00746594[i]);
        DAT_00781164.ref(&DAT_00781168[i]);
        if (DAT_00746580) {
            int place = DAT_0075e3c8[DAT_007465a4[i]];
            if (place != -1 && DAT_0075eb70[place].field_0 && DAT_0075eb70[place].field_4) {
                FUN_00408990(place, DAT_0075eb70[place].field_4, DAT_0075eb70[place].field_8,
                             &DAT_00781160, 1);
                DAT_00781164.append(L"\n");
                DAT_00781164.append(DAT_00781160.buffer->text);
            }
        }
        ControlTip *tip = new_tip();
        tip->FUN_0063a7c0(DAT_00781164.buffer->text, (&field_114)[i], 0, 0, 0);
        if (!on)
            tip->FUN_0063ac10(0);
        assign_window(field_e0[i], tip);
    }
}

// Its tips made again: the commands', and the picture's while the texts
// aren't shown
void SelectionPage::FUN_004e3940()
{
    int i;
    CLOSE_TIPS_CALLED(field_14c)
    close_tip_called(field_dc);
    for (i = 0; i < 4; i++)
        close_tip_called(field_e0[i]);
    int on = tabs()->current() && tabs()->current()->class_bits() == 1 && !DAT_00781454;
    int count = field_160.count;
    for (i = 0; i < count; i++) {
        ControlTip *tip;
        if (field_160.elements[i]) {
            tip = new_tip();
            tip->FUN_0063a7c0(field_174.elements[i].buffer->text, field_134.elements[i], 0, 0, 0);
            if (!on)
                tip->FUN_0063ac10(0);
            int index = field_14c.count;
            field_14c.FUN_0063b4f0(index + 1, -1, 1);
            ControlTip *&slot = field_14c.elements[index];
            ControlTip *old = slot;
            slot = tip;
            if (tip)
                tip->references++;
            if (old)
                old->release_reference();
        } else {
            int index = field_14c.count;
            field_14c.FUN_0063b4f0(index + 1, -1, 1);
            ControlTip *&slot = field_14c.elements[index];
            ControlTip *old = slot;
            slot = 0;
            if (old)
                old->release_reference();
        }
    }
    if (g_items_have_tips && field_94 && field_a0.buffer->length) {
        WideText empty;
        empty.init();
        field_98->set_text(&empty);
        empty.release();
        RECT rect = { 0, 0, 0, 0 };
        field_94->place_inside_frame(&rect);
        ControlTip *tip = new_tip();
        tip->FUN_0063a7c0(field_a0.buffer->text, field_94, 1, 0, 0);
        if (!on)
            tip->FUN_0063ac10(0);
        assign_window(field_dc, tip);
    }
    FUN_004e3520();
}

// The list of the object's orders filled, and the one it carries out chosen
void SelectionPage::FUN_004d7ef0()
{
    START_STATIC(DAT_007813c4, DAT_007813c8, 1, FUN_004d80c0)
    field_110->clear();
    if (!g_selected_object)
        return;
    CommandArray &orders = ((CActive *)g_selected_object)->commands;
    field_1e0 = orders.count;
    field_1e4 = ((CActive *)g_selected_object)->command_index;
    field_1e8 = ((CActive *)g_selected_object)->command_flags & 8;
    for (int i = 0; i < field_1e0; i++) {
        FUN_004d80f0((MapObject *)g_selected_object, orders.elements[i], &DAT_007813c4);
        field_110->add_last(DAT_007813c4.buffer->text);
    }
    if (field_1e0 > 0 && field_1e8) {
        FORMAT(DAT_007813c0, DAT_007813c8, 2, FUN_004d8090, "translateInterfaceOrderListRepeat")
        DAT_007813c4.ref(&DAT_007813c0);
        field_110->add_last(DAT_007813c4.buffer->text);
    }
    if (field_1e4 >= 0)
        field_110->select_line(field_1e4);
}

// An order's text: its name, and by its type its target or its places,
// counted from the level's corner
void SelectionPage::FUN_004d80f0(MapObject *object, UnitCommand *order,
                                 WideText *text)
{
    START_STATIC(LSDAT_007a25a0, DAT_007813bc, 1, FUN_004d8c20)
    START_STATIC(DAT_007813b4, DAT_007813bc, 2, FUN_004d8bf0)
    RECT level = object->player_part()->get_level()->edges;
    empty_text(*text);
    int index = field_1f0->FUN_00477e00(order->type);
    if (index != -1) {
        MenuCommand *command = &field_1f0->elements[index];
        if (command->field_1c.buffer->length)
            text->ref(&command->field_1c);
        else
            text->ref(&command->command_name);
    } else
        look_up_text(text, "translateCommandDefault");
    CommandType *type = FUN_00458a60(order->type);
    if (!type) {
        look_up_text(text, "translateCommandDefault");
        return;
    }
    switch (type->field_6) {
    case 3:
        if (!order->target_object)
            return;
        if (IS_A(order->target_object, OBJECT_ACTIVE)) {
            if ((order->target_object->class_bits() & 0x400101) == 0x400101)
                DAT_007813b4.ref(&((ScriptedUnit *)order->target_object)->field_118);
            else
                name_of(((MapObject *)order->target_object)->entry_id, DAT_007813b4);
            LSDAT_007a25a0.ref(text);
            FORMAT(DAT_007813b0, DAT_007813bc, 4, FUN_004d8bc0, "translateCommandFormatObject")
            format_wide(text, DAT_007813b0.buffer->text, LSDAT_007a25a0.buffer->text,
                         DAT_007813b4.buffer->text);
        } else {
            int x = HIBYTE(((MapObject *)order->target_object)->position.x);
            int y = HIBYTE(((MapObject *)order->target_object)->position.y);
            LSDAT_007a25a0.ref(text);
            FORMAT(DAT_007813ac, DAT_007813bc, 8, FUN_004d8b90, "translateCommandFormatPoint")
            format_wide(text, DAT_007813ac.buffer->text, LSDAT_007a25a0.buffer->text,
                         x - level.left, y - level.top);
        }
        return;
    case 4: {
        LSDAT_007a25a0.ref(text);
        FORMAT(DAT_007813a8, DAT_007813bc, 0x10, FUN_004d8b60, "translateCommandFormatPoint")
        format_wide(text, DAT_007813a8.buffer->text, LSDAT_007a25a0.buffer->text,
                     order->parameters[0] - level.left, order->parameters[1] - level.top);
        return;
    }
    case 5: {
        int id = order->field_1c;
        if (id != -1 && id >> 16 < g_parameters.groups.count
            && (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
            LSDAT_007a25a0.ref(text);
            name_of(order->field_1c, DAT_007813b4);
            FORMAT(DAT_007813a4, DAT_007813bc, 0x20, FUN_004d8b30,
                   "translateCommandFormatObjectAtPoint")
            format_wide(text, DAT_007813a4.buffer->text, LSDAT_007a25a0.buffer->text,
                         DAT_007813b4.buffer->text, order->parameters[0] - level.left,
                         order->parameters[1] - level.top);
        } else {
            LSDAT_007a25a0.ref(text);
            FORMAT(DAT_007813a0, DAT_007813bc, 0x40, FUN_004d8b00, "translateCommandFormatPoint")
            format_wide(text, DAT_007813a0.buffer->text, LSDAT_007a25a0.buffer->text,
                         order->parameters[0] - level.left, order->parameters[1] - level.top);
        }
        return;
    }
    case 6: {
        LSDAT_007a25a0.ref(text);
        FORMAT(DAT_0078139c, DAT_007813bc, 0x80, FUN_004d8ad0, "translateCommandFormatTwoPoints")
        format_wide(text, DAT_0078139c.buffer->text, LSDAT_007a25a0.buffer->text,
                     order->parameters[0] - level.left, order->parameters[1] - level.top,
                     order->parameters[3] - level.left, order->parameters[4] - level.top);
        return;
    }
    }
}
