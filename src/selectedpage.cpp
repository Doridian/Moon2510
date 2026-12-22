// The page of what's selected made, let go of, and shown again
// (Class_00733ce4, src/pages.h; its smaller functions are in src/pages.cpp)
#include <windows.h>
#include <stdlib.h>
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

extern "C" Class_0073d150 *DAT_00781414;    // the object it shows, held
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

Class_00733ce4 *Class_00733ce4::FUN_004d3360()
{
    FUN_0063a450();
    field_a0.field_0 = 0;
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
    clear(DAT_00781414, 0);
    field_94 = 0;
    field_10c = 0;
    field_110 = 0;
    field_1f0 = 0;
    field_114 = 0;
    field_118 = 0;
    field_11c = 0;
    field_120 = 0;
    DAT_00746568 = DAT_00767ac0.FUN_004ba710(3);
    DAT_0074656c = DAT_00767ac0.FUN_004ba710(4);
    return this;
}

static __forceinline void release_called(Class_0073c668 **tip)
{
    ((Type_006cde90 *)tip)->FUN_006cde90();
}

void Class_00733ce4::FUN_004d3580()
{
    set_vftable(this, &vftable);
    int i, count = field_14c.field_8;
    for (i = 0; i < count; i++)
        close_tip_called(field_14c.field_4[i]);
    count = field_14c.field_8;
    if (count > 0) {
        for (Class_0073c668 **tip = field_14c.field_4; count; count--, tip++)
            release_called(tip);
        field_14c.field_8 = 0;
    }
    close_tip_called(field_dc);
    empty_text(field_a0);
    for (i = 0; i < 4; i++)
        close_tip_called(field_e0[i]);
    count = field_f0.field_8;
    for (i = 0; i < count; i++)
        close_tip_called(field_f0.field_4[i]);
    count = field_f0.field_8;
    if (count > 0) {
        for (Class_0073c668 **tip = field_f0.field_4; count; count--, tip++)
            ((Type_006cde90 *)tip)->FUN_006cdeb0(0);
        field_f0.field_8 = 0;
    }
    field_188.destroy();
    set_vftable(&field_174, &LSClass_0074faa4::vftable);
    if (field_174.field_4) {
        FUN_006ffd10(field_174.field_4, field_174.field_8);
        FUN_0071e2bc(field_174.field_4);
        field_174.field_4 = 0;
    }
    set_vftable(&field_174, &Class_0072b394::vftable);
    field_160.destroy();
    set_vftable(&field_14c, &Class_00733d90::vftable);
    if (field_14c.field_4) {
        Class_0073c668 **tip = field_14c.field_4;
        for (count = field_14c.field_8; count; count--, tip++)
            ((Type_006cde90 *)tip)->FUN_006cdeb0(0);
        FUN_0071e2bc(field_14c.field_4);
        field_14c.field_4 = 0;
    }
    set_vftable(&field_14c, &Class_0072b394::vftable);
    field_134.FUN_00524c00();
    field_f0.FUN_00524c80();
    Class_0073c668 **tip = &field_e0[4];
    for (i = 5; --i >= 0;)
        release_called(--tip);
    release_called(&field_d8);
    field_a0.destroy();
    FUN_00626e70();
}

// Made as a page of the tabs; the page they showed has its tips turned off
int Class_00733ce4::FUN_004d38e0(Class_0073b520 *tabs, int index)
{
    RECT rect = { 0, 0, 0, 0 };
    LSType_00715ff0 name;
    name.init();
    tabs->FUN_00667850(&rect);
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
    if (tabs->field_90 >= 0) {
        Class_0073c5d0 *shown = (Class_0073c5d0 *)tabs->field_68.field_4[tabs->field_90];
        if (shown) {
            if (shown->FUN_00404110() == 1)
                ((Class_00733ce4 *)tabs->current())->turn_all_tips(0);
            else
                ((Class_00733da8 *)tabs->current())->FUN_004e6260(1, 0);
        }
    }
    if (!tabs->FUN_00639730(index, this, name.field_0->field_c, 0)) {
        name.release();
        return 0;
    }
    FUN_004d3b80();
    name.release();
    return 1;
}

void Class_00733ce4::FUN_004d6fd0()
{
    field_1d8 = 0;
    field_94->FUN_0062b3e0(0);
    field_98->FUN_0062b3e0(0);
    if (field_c4)
        field_c4->FUN_0062b3e0(0);
    if (field_c8)
        field_c8->FUN_0062b3e0(0);
    if (field_cc)
        field_cc->FUN_0062b3e0(0);
    close_tip_called(field_dc);
    empty_text(field_a0);
    field_a4->FUN_0062b3e0(0);
    int i;
    for (i = 0; i < 6; i++)
        field_a8[i]->FUN_0062b3e0(0);
    field_10c->FUN_0062b3e0(0);
    if (DAT_00746574) {
        field_110->FUN_0062b3e0(0);
        for (i = 0; i < 4; i++)
            (&field_114)[i]->FUN_0062b3e0(0);
        for (i = 0; i < 4; i++)
            close_tip(field_e0[i]);
    }
    field_124->FUN_0062b3e0(0);
    field_128->FUN_0062b3e0(0);
    field_12c->FUN_0062b3e0(0);
    field_130->FUN_0062b3e0(0);
    FUN_004e33b0();
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(0x600f);
    if (control)
        control->FUN_0062b190();
}

// Shows the one object selected: its picture, its texts and, the player's
// own, its orders and commands
void Class_00733ce4::FUN_004d71d0()
{
    Class_0072bcd4 **selected = &DAT_00767a68->FUN_0047edc0()->field_0;
    int i = -1;
    if (*selected && !((Type_00455890 *)selected)->FUN_00455890(&i))
        FUN_0056d130(selected);
    if (!*selected)
        return;
    i = -1;
    List<ByDestructor>::next_live(*selected, i);
    Class_00730aec *object = (Class_00730aec *)(*selected)->field_4[i];
    Class_0073d150 *old = DAT_00781414;
    DAT_00781414 = object;
    if (object)
        object->field_8++;
    if (old)
        old->give_up();
    if (own(object))
        field_1dc = 1;
    else
        field_1dc = 0;
    if ((object->FUN_00404110() & 0x20101) == 0x20101)
        field_1d9 = 1;
    else
        field_1d9 = 0;
    FUN_004d9ad0(DAT_00781414);
    FUN_004d7990(DAT_00781414);
    if (field_1dc) {
        if (DAT_00746574)
            FUN_004d7ef0();
        FUN_004d9c50();
    }
}

// Shows several: their names in the list, the first of them held
void Class_00733ce4::FUN_004d7370()
{
    START_STATIC(DAT_007813d8, DAT_007813dc, 1, FUN_004d7540)
    field_10c->FUN_006350c0();
    Class_0072bcd4 *&selected = DAT_00767a68->FUN_0047edc0()->field_0;
    int i = -1;
    clear(DAT_00781414, 0);
    while (List<Inline>::next_live(selected, i)) {
        Class_0073d150 *object = selected->field_4[i];
        if (!DAT_00781414) {
            DAT_00781414 = object;
            if (object)
                object->field_8++;
        }
        FUN_004e1fd0(object, &DAT_007813d8);
        field_10c->add_last(DAT_007813d8.field_0->field_c);
    }
    if (DAT_00746574)
        FUN_004d7ef0();
    FUN_004d9c50();
}

// The first of the selected, whatever was before it let go of
static __forceinline Class_00730aec *first_of(Class_0072bcd4 *&selected)
{
    int i = -1;
    List<ByDestructor>::next_live(selected, i);
    return (Class_00730aec *)selected->field_4[i];
}

// Nothing left of a list whose objects are all gone
static __forceinline void drop_dead(Class_0072bcd4 **selected)
{
    int i = -1;
    if (*selected && !((Type_00455890 *)selected)->FUN_00455890(&i))
        FUN_0056d130(selected);
}

void Class_00733ce4::FUN_004d5490(int force)
{
    Class_0072bcd4 **selected = &DAT_00767a68->FUN_0047edc0()->field_0;
    drop_dead(selected);
    if (!*selected) {
        clear(DAT_00781414, 0);
        FUN_004d6fd0();
        return;
    }
    int i = -1;
    List<ByDestructor>::next_live(*selected, i);
    int single = !List<ByDestructor>::next_live(*selected, i);
    Class_00730aec *object = first_of(*selected);
    int mine = own(object);
    if (!single) {
        FUN_004d6350(mine);
        FUN_004d7370();
    } else if (object != DAT_00781414 || field_1d8 == 2 || force) {
        if ((object->FUN_00404110() & 0x10101) == 0x10101) {
            FUN_004d6730(mine);
            FUN_004d7570();
        } else if ((object->FUN_00404110() & 0x4040101) == 0x4040101) {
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
static __forceinline int show_one(Class_00733ce4 *page)
{
    Class_0072bcd4 **selected = &DAT_00767a68->FUN_0047edc0()->field_0;
    drop_dead(selected);
    if (!*selected)
        return 0;
    Class_00730aec *object = first_of(*selected);
    Class_0073d150 *old = DAT_00781414;
    DAT_00781414 = object;
    if (object)
        object->field_8++;
    if (old)
        old->give_up();
    if (own(object))
        page->field_1dc = 1;
    else
        page->field_1dc = 0;
    page->field_1d9 = 0;
    page->FUN_004d9ad0(DAT_00781414);
    page->FUN_004d7990(DAT_00781414);
    if (!page->field_1dc)
        return 0;
    page->FUN_004d9c50();
    // Values no object has, for the texts to be made anew
    page->field_24c[0] = 0xabcdefab;
    page->field_24c[1] = 0xbcdefabc;
    page->field_24c[2] = 0xcdefabcd;
    page->field_24c[3] = 0xdefabcde;
    page->field_24c[4] = 0xefabcdef;
    page->field_24c[5] = 0xfabcdefa;
    page->field_24c[6] = 0xabcdefab;
    page->field_24c[7] = 0xbcdefabc;
    page->field_24c[8] = 0xcdefabcd;
    page->field_24c[9] = 0xdefabcde;
    Class_0073badc *control = (Class_0073badc *)page->FUN_0062a140(0x600f);
    if (control)
        control->FUN_0062b190();
    return 1;
}

void Class_00733ce4::FUN_004d7570()
{
    if (show_one(this))
        FUN_004da780();
}

void Class_00733ce4::FUN_004d7780()
{
    if (show_one(this))
        FUN_004e09a0();
}

void Class_00733ce4::FUN_004d8c50(Class_00730aec *object)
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

void Class_00733ce4::FUN_004d8d50(Class_00730aec *object, int *state, int *hp, int *shield, int *b,
                                  int *armour, int *c, int *d, int *ammo, int *mines,
                                  int *resources)
{
    Class_0072b6fc *unit = (Class_0072b6fc *)object;
    if (!unit)
        return;
    if (unit->field_9a == 0x400)
        *state = 2;
    else
        *state = (unit->field_4 & 8) >> 3;
    *hp = unit->GetHP();
    *shield = unit->GetShield();
    *b = unit->FUN_005463b0_s51();
    *armour = unit->field_10[16];
    *c = unit->FUN_00415120();
    *d = unit->FUN_004151b0();
    if ((WORD)unit->FUN_005463b0_s59() > 0)
        *ammo = unit->GetAmmo();
    else
        *ammo = -1;
    if ((unit->FUN_00404110() & 0x8c00101) == 0x8c00101)
        *mines = ((Class_00735bc4 *)unit)->field_198;
    else
        *mines = -1;
    if ((unit->FUN_00404110() & 0x4c00101) == 0x4c00101 &&
        ((Class_00731b44 *)unit)->FUN_0049b0a0()) {
        Type_004127b0 tile;
        tile.field_0 = tile.field_2 = tile.field_4 = 0;
        ((Class_00731b44 *)unit)->FUN_0049b0b0(&tile);
        *resources = FUN_006be830(tile.field_0, tile.field_2,
                                 &unit->FUN_00477690()->FUN_004c82b0()->field_8);
    } else
        *resources = -1;
}

// The controls that show the object's values shown, for its picture, or not
static __forceinline void show_control(Class_0073badc *control, int show)
{
    if (control)
        control->FUN_0062b3e0(show);
}

void Class_00733ce4::FUN_004d9880()
{
    DAT_00746570 = !DAT_00746570;
    if (field_1d8 != 1 && field_1d8 != 3 && field_1d8 != 4)
        return;
    int i;
    if (DAT_00746570) {
        field_98->FUN_0062b3e0(5);
        if (!field_1d9) {
            if (field_cc && DAT_00781414 && ((Class_0072b6fc *)DAT_00781414)->field_a4) {
                show_control(field_c4, 0);
                show_control(field_c8, 5);
            } else {
                show_control(field_c4, 5);
                show_control(field_c8, 0);
            }
            if (field_cc) {
                if (DAT_00781414 && ((Class_0072b6fc *)DAT_00781414)->field_a4)
                    field_cc->FUN_0062b3e0(5);
                else
                    field_cc->FUN_0062b3e0(0);
            }
        } else {
            show_control(field_c4, 0);
            show_control(field_c8, 0);
            show_control(field_cc, 0);
        }
        close_tip_called(field_dc);
        empty_text(field_a0);
        field_a4->FUN_0062b3e0(5);
        for (i = 0; i < 6; i++)
            field_a8[i]->FUN_0062b3e0(0);
    } else {
        field_98->FUN_0062b3e0(0);
        show_control(field_c4, 0);
        show_control(field_c8, 0);
        show_control(field_cc, 0);
        close_tip_called(field_dc);
        empty_text(field_a0);
        field_a4->FUN_0062b3e0(0);
        for (i = 0; i < 6; i++)
            field_a8[i]->FUN_0062b3e0(5);
    }
    if (DAT_00781414) {
        FUN_004d9ad0(DAT_00781414);
        FUN_004d7990(DAT_00781414);
    }
}

// The commands with no button of their own
// Which panels are shown, by bit (src/pages.cpp)
extern "C" unsigned DAT_00752078;
extern "C" WORD DAT_00746684[8];
extern "C" const float DAT_00733da4;
extern "C" float DAT_00a3d2e0;              // the interface's scale

// The commands counted, and their buttons shown from the first
void Class_00733ce4::FUN_004d9c50()
{
    int height = DAT_00a3d2ec[3]->field_c;
    RECT room;
    if (field_1d8 == 3 || field_1d8 == 4)
        room = field_1b0;
    else
        room = field_1a0;
    if (field_19c) {
        int space = (int)(DAT_00a3d2e0 * DAT_00733da4);
        field_200 = (room.bottom + (space / 2 - room.top)) / (height - space / 2);
    }
    Class_00731024 *commands = field_1f0;
    field_1f4 = 0;
    for (int i = 0; i < commands->field_8; i++) {
        Type_0047ae00 *command = &commands->field_4[i];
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

void Class_00733ce4::FUN_004e30a0()
{
    if (DAT_00752078 & 0x10) {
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

extern "C" void __cdecl FUN_00408c50(LSType_00715ff0 *out, const WCHAR *format, ...);
extern "C" int DAT_0074119c;                // how many resources a load is,
extern "C" int DAT_007411a0;                // and its worth

// The texts of several objects: how many they are, their hit points, and
// their damage unless it's -1
void Class_00733ce4::FUN_004d9630(int count, int hp, int, int damage)
{
    LSType_00715ff0 line;
    line.init();
    for (int i = 0; i < 6; i++)
        field_a8[i]->LS_006383f0("");
    FORMAT(DAT_00781364, DAT_00781368, 1, FUN_004d9850, "translateUnitsCountFormat")
    FUN_00408c50(&line, DAT_00781364.field_0->field_c, count);
    field_a8[0]->FUN_0062b8c0(&line);
    FORMAT(DAT_00781360, DAT_00781368, 2, FUN_004d9820, "translateUnitsTotalHPFormat")
    FUN_00408c50(&line, DAT_00781360.field_0->field_c, hp);
    field_a8[1]->FUN_0062b8c0(&line);
    if (damage != -1) {
        FORMAT(DAT_0078135c, DAT_00781368, 4, FUN_004d97f0, "translateUnitsTotalDamageFormat")
        FUN_00408c50(&line, DAT_0078135c.field_0->field_c, damage);
        field_a8[2]->FUN_0062b8c0(&line);
    }
    line.release();
}

// The texts of one, by what 0x4d8d50 gives: -1 is a value it hasn't. The
// player's own has them all
void Class_00733ce4::FUN_004d8ea0(int state, int hp, int shield, int most_shield, int armour,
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
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    } else if (state == 1) {
        FORMAT(DAT_0078138c, DAT_00781398, 4, FUN_004d9510, "translateInterfaceUnitDisabled")
        DAT_00781394.ref(&DAT_0078138c);
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    }
    FORMAT(DAT_00781388, DAT_00781398, 8, FUN_004d94e0, "translateUnitsHPFormat")
    FUN_00408c50(&DAT_00781394, DAT_00781388.field_0->field_c, hp);
    field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    if (most_shield > 0 && (state == 0 || damage == -1 || range == -1 || ammo == -1)) {
        FORMAT(DAT_00781384, DAT_00781398, 0x10, FUN_004d94b0, "translateUnitsShieldFormat")
        FUN_00408c50(&DAT_00781394, DAT_00781384.field_0->field_c, shield);
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    }
    if (!field_1dc)
        return;
    FORMAT(DAT_00781380, DAT_00781398, 0x20, FUN_004d9480, "translateUnitsArmourFormat")
    FUN_00408c50(&DAT_00781394, DAT_00781380.field_0->field_c, armour);
    field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    if (damage != -1) {
        FORMAT(DAT_0078137c, DAT_00781398, 0x40, FUN_004d9450, "translateUnitsDamageFormat")
        FUN_00408c50(&DAT_00781394, DAT_0078137c.field_0->field_c, damage);
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    }
    if (ammo != -1 && mines != -1) {
        FORMAT(LSDAT_007a2560, DAT_00781398, 0x80, FUN_004d9420, "translateUnitsAmmoMinerFormat")
        FUN_00408c50(&DAT_00781394, LSDAT_007a2560.field_0->field_c, ammo, mines);
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    } else if (ammo != -1 || mines != -1) {
        FORMAT(LSDAT_007a2558, DAT_00781374, 1, LS_004da110, "translateUnitsAmmoFormat")
        FUN_00408c50(&DAT_00781394, LSDAT_007a2558.field_0->field_c, ammo != -1 ? ammo : mines);
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    }
    if (range != -1) {
        FORMAT(DAT_00781370, DAT_00781374, 2, FUN_004d93f0, "translateUnitsRangeFormat")
        FUN_00408c50(&DAT_00781394, DAT_00781370.field_0->field_c, range);
        field_a8[line++]->FUN_0062b8c0(&DAT_00781394);
    }
    if (resources != -1 && line < 6) {
        FORMAT(DAT_0078136c, DAT_00781374, 4, FUN_004d93c0, "translateUnitsResourcesFormat")
        int loads = resources / DAT_0074119c;
        if (resources % DAT_0074119c)
            loads++;
        FUN_00408c50(&DAT_00781394, DAT_0078136c.field_0->field_c, loads * DAT_007411a0);
        field_a8[line]->FUN_0062b8c0(&DAT_00781394);
    }
}

// --- its controls, by what it shows -----------------------------------------

// The bars as they are with the texts: the first two of the object's life,
// one or the other by whether it has a shield, and the shield's
static __forceinline void show_bars(Class_00733ce4 *page)
{
    if (page->field_cc && DAT_00781414 && ((Class_0072b6fc *)DAT_00781414)->field_a4) {
        if (page->field_c4)
            page->field_c4->FUN_0062b3e0(0);
        if (page->field_c8)
            page->field_c8->FUN_0062b3e0(5);
    } else {
        if (page->field_c4)
            page->field_c4->FUN_0062b3e0(5);
        if (page->field_c8)
            page->field_c8->FUN_0062b3e0(0);
    }
    if (page->field_cc) {
        if (DAT_00781414 && ((Class_0072b6fc *)DAT_00781414)->field_a4)
            page->field_cc->FUN_0062b3e0(5);
        else
            page->field_cc->FUN_0062b3e0(0);
    }
}
static __forceinline void hide_bars(Class_00733ce4 *page)
{
    if (page->field_c4)
        page->field_c4->FUN_0062b3e0(0);
    if (page->field_c8)
        page->field_c8->FUN_0062b3e0(0);
    if (page->field_cc)
        page->field_cc->FUN_0062b3e0(0);
}

// The picture's tip closed and its text emptied, the name and the texts
// shown (5) or hidden (0)
static __forceinline void show_texts(Class_00733ce4 *page, int name, int texts)
{
    close_tip_called(page->field_dc);
    empty_text(page->field_a0);
    page->field_a4->FUN_0062b3e0(name);
    for (int i = 0; i < 6; i++)
        page->field_a8[i]->FUN_0062b3e0(texts);
}

// The orders' list and its four buttons, if there's one
static __forceinline void show_orders(Class_00733ce4 *page, int how)
{
    page->field_110->FUN_0062b3e0(how);
    for (int i = 0; i < 4; i++)
        (&page->field_114)[i]->FUN_0062b3e0(how);
}
static __forceinline void hide_orders(Class_00733ce4 *page)
{
    show_orders(page, 0);
    for (int i = 0; i < 4; i++)
        close_tip(page->field_e0[i]);
}

// The arrows moved to where they are with the orders' list, or back
static __forceinline void move_arrows(Class_00733ce4 *page, int moved)
{
    if (page->field_1c8 == moved)
        return;
    if (moved) {
        page->field_124->FUN_00667b20(page->field_1cc, page->field_1d0);
        page->field_128->FUN_00667b20(page->field_1cc, page->field_1d0);
    } else {
        page->field_124->FUN_00667b20(-page->field_1cc, -page->field_1d0);
        page->field_128->FUN_00667b20(-page->field_1cc, -page->field_1d0);
    }
    page->field_1c8 = moved;
}

// The arrows and what's beside them
static __forceinline void show_arrows(Class_00733ce4 *page, int arrows, int first, int second)
{
    page->field_124->FUN_0062b3e0(arrows);
    page->field_128->FUN_0062b3e0(arrows);
    page->field_12c->FUN_0062b3e0(first);
    page->field_130->FUN_0062b3e0(second);
}

static __forceinline void close_600f(Class_00733ce4 *page)
{
    Class_0073badc *control = (Class_0073badc *)page->FUN_0062a140(0x600f);
    if (control)
        control->FUN_0062b190();
}

// For a unit, the player's own or not: a list of its orders too
void Class_00733ce4::FUN_004d5f00(int own, Class_00730aec *object)
{
    field_1d8 = 1;
    field_94->FUN_0062b3e0(5);
    if (DAT_00746570) {
        field_98->FUN_0062b3e0(5);
        if (object && (object->FUN_00404110() & 0x20101) == 0x20101)
            hide_bars(this);
        else
            show_bars(this);
        show_texts(this, 5, 0);
    } else {
        field_98->FUN_0062b3e0(0);
        hide_bars(this);
        show_texts(this, 0, 5);
    }
    if (own) {
        field_10c->FUN_0062b3e0(0);
        if (DAT_00746574) {
            show_orders(this, 5);
            FUN_004e3520();
        }
        move_arrows(this, 0);
        show_arrows(this, 5, 5, 0);
    } else {
        field_10c->FUN_0062b3e0(0);
        if (DAT_00746574)
            hide_orders(this);
        show_arrows(this, 0, 0, 0);
        FUN_004e33b0();
    }
    close_600f(this);
}

// For several: the list of them, without texts
void Class_00733ce4::FUN_004d6350(int own)
{
    field_1d8 = 2;
    field_10c->FUN_0062b3e0(5);
    field_94->FUN_0062b3e0(0);
    field_98->FUN_0062b3e0(0);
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
static __forceinline void show_place(Class_00733ce4 *page, int own)
{
    page->field_94->FUN_0062b3e0(5);
    if (DAT_00746570) {
        page->field_98->FUN_0062b3e0(5);
        show_bars(page);
        show_texts(page, 5, 0);
    } else {
        page->field_98->FUN_0062b3e0(0);
        hide_bars(page);
        show_texts(page, 0, 5);
    }
    page->field_10c->FUN_0062b3e0(0);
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

void Class_00733ce4::FUN_004d6730(int own)
{
    field_1d8 = 3;
    show_place(this, own);
}

void Class_00733ce4::FUN_004d6b80(int own)
{
    field_1d8 = 4;
    show_place(this, own);
}

// --- its tips and its orders ------------------------------------------------

extern "C" int DAT_00746580;                // interface.ShowShortcutsInToolTips,
extern "C" int DAT_00746584;                // and ShowOtherToolTips
extern "C" const char *DAT_00746594[4];     // the keys of its orders' buttons' tips,
extern "C" int DAT_007465a4[4];             // and their commands
extern "C" LSType_00715ff0 DAT_00781168[4]; // those tips' texts
extern "C" BYTE DAT_00781178;
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's type, or 0

extern "C" void FUN_004e38d0()
{
    for (int i = 4; --i >= 0;) {
        DAT_00781168[i].release();
        DAT_00781168[i].field_0 = 0;
    }
}

// The four tips of its orders' buttons, made once
void Class_00733ce4::FUN_004e3520()
{
    int on = tabs()->current() && tabs()->current() == this && !DAT_00781454;
    if (!DAT_00746584 || !DAT_00746574 || (field_1d8 != 1 && field_1d8 != 2))
        return;
    int i;
    if (!(DAT_00781178 & 1)) {
        DAT_00781178 |= 1;
        for (i = 0; i < 4; i++) {
            DAT_00781168[i].field_0 = 0;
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
                DAT_00781164.append(DAT_00781160.field_0->field_c);
            }
        }
        Class_0073c668 *tip = new_tip();
        tip->FUN_0063a7c0(DAT_00781164.field_0->field_c, (&field_114)[i], 0, 0, 0);
        if (!on)
            tip->FUN_0063ac10(0);
        assign_window(field_e0[i], tip);
    }
}

// Its tips made again: the commands', and the picture's while the texts
// aren't shown
void Class_00733ce4::FUN_004e3940()
{
    int i;
    CLOSE_TIPS_CALLED(field_14c)
    close_tip_called(field_dc);
    for (i = 0; i < 4; i++)
        close_tip_called(field_e0[i]);
    int on = tabs()->current() && tabs()->current()->FUN_00404110() == 1 && !DAT_00781454;
    int count = field_160.field_8;
    for (i = 0; i < count; i++) {
        Class_0073c668 *tip;
        if (field_160.field_4[i]) {
            tip = new_tip();
            tip->FUN_0063a7c0(field_174.field_4[i].field_0->field_c, field_134.field_4[i], 0, 0, 0);
            if (!on)
                tip->FUN_0063ac10(0);
            int index = field_14c.field_8;
            field_14c.FUN_0063b4f0(index + 1, -1, 1);
            Class_0073c668 *&slot = field_14c.field_4[index];
            Class_0073c668 *old = slot;
            slot = tip;
            if (tip)
                tip->field_4++;
            if (old)
                old->FUN_00462c20();
        } else {
            int index = field_14c.field_8;
            field_14c.FUN_0063b4f0(index + 1, -1, 1);
            Class_0073c668 *&slot = field_14c.field_4[index];
            Class_0073c668 *old = slot;
            slot = 0;
            if (old)
                old->FUN_00462c20();
        }
    }
    if (DAT_00781450 && field_94 && field_a0.field_0->field_8) {
        LSType_00715ff0 empty;
        empty.init();
        field_98->FUN_0062b8c0(&empty);
        empty.release();
        RECT rect = { 0, 0, 0, 0 };
        field_94->FUN_00667850(&rect);
        Class_0073c668 *tip = new_tip();
        tip->FUN_0063a7c0(field_a0.field_0->field_c, field_94, 1, 0, 0);
        if (!on)
            tip->FUN_0063ac10(0);
        assign_window(field_dc, tip);
    }
    FUN_004e3520();
}

// The list of the object's orders filled, and the one it carries out chosen
void Class_00733ce4::FUN_004d7ef0()
{
    START_STATIC(DAT_007813c4, DAT_007813c8, 1, FUN_004d80c0)
    field_110->FUN_006350c0();
    if (!DAT_00781414)
        return;
    Class_0072bca8 &orders = ((Class_0072b6fc *)DAT_00781414)->field_dc;
    field_1e0 = orders.field_8;
    field_1e4 = ((Class_0072b6fc *)DAT_00781414)->field_f0;
    field_1e8 = ((Class_0072b6fc *)DAT_00781414)->field_d8 & 8;
    for (int i = 0; i < field_1e0; i++) {
        FUN_004d80f0((Class_00730aec *)DAT_00781414, orders.field_4[i], &DAT_007813c4);
        field_110->add_last(DAT_007813c4.field_0->field_c);
    }
    if (field_1e0 > 0 && field_1e8) {
        FORMAT(DAT_007813c0, DAT_007813c8, 2, FUN_004d8090, "translateInterfaceOrderListRepeat")
        DAT_007813c4.ref(&DAT_007813c0);
        field_110->add_last(DAT_007813c4.field_0->field_c);
    }
    if (field_1e4 >= 0)
        field_110->FUN_00634dc0(field_1e4);
}

// An order's text: its name, and by its type its target or its places,
// counted from the level's corner
void Class_00733ce4::FUN_004d80f0(Class_00730aec *object, Class_0072dd94 *order,
                                  LSType_00715ff0 *text)
{
    START_STATIC(LSDAT_007a25a0, DAT_007813bc, 1, FUN_004d8c20)
    START_STATIC(DAT_007813b4, DAT_007813bc, 2, FUN_004d8bf0)
    RECT level = object->FUN_00477690()->FUN_004c82b0()->field_8;
    empty_text(*text);
    int index = field_1f0->FUN_00477e00(order->field_c);
    if (index != -1) {
        Type_0047ae00 *command = &field_1f0->field_4[index];
        if (command->field_1c.field_0->field_8)
            text->ref(&command->field_1c);
        else
            text->ref(&command->field_14);
    } else
        look_up_text(text, "translateCommandDefault");
    Type_004589d0 *type = FUN_00458a60(order->field_c);
    if (!type) {
        look_up_text(text, "translateCommandDefault");
        return;
    }
    switch (type->field_6) {
    case 3:
        if (!order->field_24)
            return;
        if ((order->field_24->FUN_00404110() & 0x101) == 0x101) {
            if ((order->field_24->FUN_00404110() & 0x400101) == 0x400101)
                DAT_007813b4.ref(&((Class_0073619c *)order->field_24)->field_118);
            else
                name_of(((Class_00730aec *)order->field_24)->field_c, DAT_007813b4);
            LSDAT_007a25a0.ref(text);
            FORMAT(DAT_007813b0, DAT_007813bc, 4, FUN_004d8bc0, "translateCommandFormatObject")
            FUN_00408c50(text, DAT_007813b0.field_0->field_c, LSDAT_007a25a0.field_0->field_c,
                         DAT_007813b4.field_0->field_c);
        } else {
            int x = HIBYTE(((Class_00730aec *)order->field_24)->field_24.field_0);
            int y = HIBYTE(((Class_00730aec *)order->field_24)->field_24.field_2);
            LSDAT_007a25a0.ref(text);
            FORMAT(DAT_007813ac, DAT_007813bc, 8, FUN_004d8b90, "translateCommandFormatPoint")
            FUN_00408c50(text, DAT_007813ac.field_0->field_c, LSDAT_007a25a0.field_0->field_c,
                         x - level.left, y - level.top);
        }
        return;
    case 4: {
        LSDAT_007a25a0.ref(text);
        FORMAT(DAT_007813a8, DAT_007813bc, 0x10, FUN_004d8b60, "translateCommandFormatPoint")
        FUN_00408c50(text, DAT_007813a8.field_0->field_c, LSDAT_007a25a0.field_0->field_c,
                     order->field_10[0] - level.left, order->field_10[1] - level.top);
        return;
    }
    case 5: {
        unsigned id = order->field_1c;
        if (id != -1 && id >> 16 < (unsigned)DAT_00767ac0.field_4.field_8
            && (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c) {
            LSDAT_007a25a0.ref(text);
            name_of(order->field_1c, DAT_007813b4);
            FORMAT(DAT_007813a4, DAT_007813bc, 0x20, FUN_004d8b30,
                   "translateCommandFormatObjectAtPoint")
            FUN_00408c50(text, DAT_007813a4.field_0->field_c, LSDAT_007a25a0.field_0->field_c,
                         DAT_007813b4.field_0->field_c, order->field_10[0] - level.left,
                         order->field_10[1] - level.top);
        } else {
            LSDAT_007a25a0.ref(text);
            FORMAT(DAT_007813a0, DAT_007813bc, 0x40, FUN_004d8b00, "translateCommandFormatPoint")
            FUN_00408c50(text, DAT_007813a0.field_0->field_c, LSDAT_007a25a0.field_0->field_c,
                         order->field_10[0] - level.left, order->field_10[1] - level.top);
        }
        return;
    }
    case 6: {
        LSDAT_007a25a0.ref(text);
        FORMAT(DAT_0078139c, DAT_007813bc, 0x80, FUN_004d8ad0, "translateCommandFormatTwoPoints")
        FUN_00408c50(text, DAT_0078139c.field_0->field_c, LSDAT_007a25a0.field_0->field_c,
                     order->field_10[0] - level.left, order->field_10[1] - level.top,
                     order->field_10[3] - level.left, order->field_10[4] - level.top);
        return;
    }
    }
}
