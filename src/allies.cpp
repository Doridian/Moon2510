// The dialogs of the players (src/dialog.h): one chosen for what's selected,
// the alliances, one offered, units or money given to an ally, and the
// script of what's selected. And the texts they share: a player's name when
// it has none, a text in a player's colour.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "player.h"
#include "part.h"
#include "lists.h"
#include "repair.h"
#include "mission.h"
#include "resize.h"

extern "C" BYTE DAT_00780a2c, DAT_00780a3c, DAT_00780a4c, DAT_00780a60, DAT_00780a68;
extern "C" BYTE DAT_00780a7c, DAT_00780a14, DAT_00780a8c, DAT_00780ab0, DAT_00780ac4;
extern "C" BYTE DAT_00780acc;

// The players' colours (0xaabbggrr), by number
extern "C" unsigned DAT_00746514[];

// The amounts of money to give, and the one chosen
extern "C" int DAT_007466c0[4];
extern "C" int DAT_00781464;

extern "C" void __stdcall FUN_00518410(LSType_00715ff0 *name, int race);
extern "C" void __stdcall FUN_005186e0(LSType_00715ff0 *text, int colour);

// What another player is to the one shown: 0 offered an alliance, 1 an
// ally, 2 an enemy, 3 neutral
static __forceinline int standing(int number)
{
    Class_00730a1c *player = DAT_00767a68->FUN_0047e0a0()->field_8;
    int bit = 1 << number;
    int standing;
    if (player->field_70 & bit)
        standing = 0;
    else if (player->field_3c & bit)
        standing = 1;
    else {
        standing = 2;
        if (!(player->field_46 & bit))
            standing = 3;
    }
    return standing;
}

// --- a player chosen for what's selected ------------------------------------

Class_00734abc *Class_00734abc::FUN_00516d10()
{
    FUN_00626d60();
    start_array(field_90);
    set_vftable(this, &Class_00734abc::vftable);
    return this;
}

Class_00734abc *Class_00734abc::FUN_00516d40(unsigned flags)
{
    set_vftable(this, &Class_00734abc::vftable);
    destroy_array(field_90, &Class_0072b6b0::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_00516e10(Class_0073b1bc *window, unsigned message, int a, int b);

int Class_00734abc::FUN_00516d90()
{
    open_dialog(this, 0x92, FUN_00516e10);
    return 1;
}

int Class_00734abc::FUN_00516e00()
{
    return 15;
}

extern "C" int __stdcall FUN_00516e10(Class_0073b1bc *window, unsigned message, int a, int b)
{
    switch (message) {
    case 1:
        ((Class_00734abc *)window)->FUN_00516f10();
        return 1;
    case 0:
        switch (a) {
        case 1: {
            if (FUN_004902e0())
                break;
            Class_00734abc *dialog = (Class_00734abc *)window;
            Class_0073b8b0 *list = (Class_0073b8b0 *)dialog->FUN_0062a140(0x509);
            if (list) {
                int index = list->selection();
                if (index != -1 && index < dialog->field_90.field_8)
                    DAT_00767a68->FUN_0048d4c0(dialog->field_90.field_4[index]);
            }
            dialog->FUN_006278e0(-1);
            break;
        }
        case 2:
            window->FUN_006278e0(-1);
            return 1;
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->FUN_006278e0(-1);
            return 1;
        }
        FUN_00629760(window, 0x101, a, b);
        return 1;
    default:
        FUN_00629760(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(DAT_00780ac8, FUN_005171f0)

// The players' names, the one's shown first, and the one what's selected paints
// with now selected, when it's the same for all
void Class_00734abc::FUN_00516f10()
{
    START_STATIC(DAT_00780ac8, DAT_00780acc, 1, FUN_005171f0)
    int own = DAT_00767a68->FUN_0047e0a0()->field_8->field_38;
    Class_0073b8b0 *list = (Class_0073b8b0 *)FUN_0062a140(0x509);
    DAT_00767a68->FUN_0047e0a0()->field_8->FUN_0046de40((LSType_00715ff0 *)&DAT_00780ac8);
    FUN_00518410(&DAT_00780ac8, DAT_00767a68->FUN_0047e0a0()->field_8->field_2c);
    field_90.add_sized(own);
    list->append(DAT_00780ac8.field_0->field_c, own + 1);
    for (Class_00730a1c **slot = DAT_00767a6c; slot < DAT_00767a6c + 16; slot++) {
        Class_00730a1c *player = *slot;
        if (!player || player->field_38 == own)
            continue;
        int number = player->field_38;
        player->FUN_0046de40((LSType_00715ff0 *)&DAT_00780ac8);
        FUN_00518410(&DAT_00780ac8, player->field_2c);
        field_90.add_sized(number);
        list->append(DAT_00780ac8.field_0->field_c, number + 1);
    }
    Class_0072bcd4 **selected = &DAT_00767a68->FUN_0047edc0()->field_0;
    int i = -1;
    int painted = -1;
    int found = 0;
    while (List<ByDeleting>::next_live(*selected, i)) {
        Class_007355e0 *unit = (Class_007355e0 *)(*selected)->field_4[i];
        if (!unit || (unit->FUN_00404110() & 0x20c00101) != 0x20c00101
            || !unit->FUN_0049bd90_s232())
            continue;
        if (!found) {
            found = 1;
            painted = unit->field_1a8;
        } else if (painted != -1 && unit->field_1a8 != painted)
            painted = -1;
    }
    if (painted != -1) {
        int n;
        for (n = 0; n < field_90.field_8; n++)
            if (field_90.field_4[n] == painted)
                break;
        if (n < field_90.field_8)
            list->FUN_00634dc0(n);
    }
}

// --- the alliances ----------------------------------------------------------

Class_00734b54 *Class_00734b54::FUN_00517220()
{
    FUN_00626d60();
    start_array(field_bc);
    start_array(field_d0);
    start_array(field_e4);
    set_vftable(this, &Class_00734b54::vftable);
    field_90 = 0;
    field_94 = 0;
    field_98 = 0;
    field_9c[0] = 0;
    field_9c[1] = 0;
    field_9c[2] = 0;
    field_9c[3] = 0;
    return this;
}

Class_00734b54 *Class_00734b54::FUN_005172b0(unsigned flags)
{
    set_vftable(this, &Class_00734b54::vftable);
    destroy_array(field_e4, &Class_0072b6b0::vftable);
    destroy_array(field_d0, &Class_0072b6b0::vftable);
    destroy_array(field_bc, &Class_0072b6b0::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00734b54::FUN_005187f0()
{
    int first = field_90->field_e0;
    if (first != -1) {
        field_94->FUN_00635320(first);
        field_98->FUN_00635320(first);
    }
}

void Class_00734b54::FUN_00518820()
{
    int first = field_94->field_e0;
    if (first != -1) {
        field_90->FUN_00635320(first);
        field_98->FUN_00635320(first);
    }
}

void Class_00734b54::FUN_00518850()
{
    int first = field_98->field_e0;
    if (first != -1) {
        field_90->FUN_00635320(first);
        field_94->FUN_00635320(first);
    }
}

// The first button that does nothing yet
__forceinline void Class_00734b54::give(const LSType_00715ff0 *text, int what)
{
    for (int i = 0; i < 4; i++)
        if (!field_ac[i])
            break;
    if (i < 4) {
        field_ac[i] = what;
        field_9c[i]->FUN_0062b8c0(text);
        field_9c[i]->FUN_0062b3e0(5);
    }
}

void Class_00734b54::FUN_00518ce0()
{
    int index = field_90->selection();
    if (index != -1)
        DAT_00767a68->FUN_0048de80(field_bc.field_4[index]);
}

void Class_00734b54::FUN_00518d20()
{
    int index = field_90->selection();
    if (index != -1)
        DAT_00767a68->FUN_0048def0(field_bc.field_4[index]);
}

void Class_00734b54::FUN_00518d60()
{
    int index = field_90->selection();
    if (index != -1)
        DAT_00767a68->FUN_0048df60(field_bc.field_4[index]);
}

extern "C" int __stdcall FUN_005173f0(Class_0073b1bc *window, unsigned message, int a, int b);

int Class_00734b54::FUN_00517370()
{
    open_dialog(this, 0x96, FUN_005173f0);
    return 1;
}

int Class_00734b54::FUN_005173e0()
{
    return 16;
}

// 0x518ce0, inline: VC6 has it so for the second button alone
static __forceinline void offer(Class_00734b54 *dialog)
{
    int index = dialog->field_90->FUN_00409090();
    if (index != -1)
        DAT_00767a68->FUN_0048de80(dialog->field_bc.field_4[index]);
}

// What a button does, while the player's commands are taken
static __forceinline void press(Class_00734b54 *dialog, int button)
{
    switch (dialog->field_ac[button]) {
    case 1:
        if (!FUN_004902e0()) {
            if (button == 1)
                offer(dialog);
            else
                dialog->FUN_00518ce0();
        }
        break;
    case 2:
        if (!FUN_004902e0())
            dialog->FUN_00518d20();
        break;
    case 3:
        if (!FUN_004902e0())
            dialog->FUN_00518d60();
        break;
    case 4:
        dialog->FUN_006278e0(-1);
        break;
    }
}

extern "C" int __stdcall FUN_005173f0(Class_0073b1bc *window, unsigned message, int a, int b)
{
    Class_00734b54 *dialog = (Class_00734b54 *)window;
    switch (message) {
    case 1:
        dialog->FUN_00517b10();
        return 1;
    case 0:
        switch (a) {
        case 0x517:
            press(dialog, 0);
            return 1;
        case 0x518:
            press(dialog, 1);
            return 1;
        case 0x519:
            press(dialog, 2);
            return 1;
        case 0x51a:
            press(dialog, 3);
            return 1;
        }
        return 1;
    case 0x11:
        switch (a) {
        case 0x516: {
            int index = dialog->field_90->FUN_00409090();
            dialog->field_94->FUN_00634dc0(index);
            dialog->field_98->FUN_00634dc0(index);
            if (index != -1)
                dialog->FUN_005188e0(dialog->field_e4.field_4[index]);
            return 1;
        }
        case 0x51b: {
            int index = dialog->field_94->FUN_00409090();
            dialog->field_90->FUN_00634dc0(index);
            dialog->field_98->FUN_00634dc0(index);
            if (index != -1)
                dialog->FUN_005188e0(dialog->field_e4.field_4[index]);
            return 1;
        }
        case 0x469: {
            int index = dialog->field_98->FUN_00409090();
            dialog->field_90->FUN_00634dc0(index);
            dialog->field_94->FUN_00634dc0(index);
            if (index != -1)
                dialog->FUN_005188e0(dialog->field_e4.field_4[index]);
            return 1;
        }
        }
        return 1;
    case 0x115:
        if (a == 0x516)
            dialog->FUN_005187f0();
        else if (a == 0x51b)
            dialog->FUN_00518820();
        else if (a == 0x469)
            dialog->FUN_00518850();
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->FUN_006278e0(-1);
            return 1;
        }
        FUN_00629760(window, 0x101, a, b);
        return 1;
    default:
        FUN_00629760(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(DAT_00780ac0, FUN_00517ae0)
STATIC_TEXT(DAT_00780abc, FUN_00517ab0)
STATIC_TEXT(DAT_00780ab8, FUN_00517a80)
STATIC_TEXT(DAT_00780ab4, FUN_00517a50)

// Those whose standing has changed have their entries put in again
void Class_00734b54::FUN_00517740()
{
    int count = field_bc.field_8;
    for (int i = 0; i < count; i++) {
        int now = standing(field_bc.field_4[i]);
        if (now == field_e4.field_4[i])
            continue;
        LSType_00715ff0 text;
        text.init();
        field_e4.field_4[i] = now;
        switch (now) {
        case 0:
            START_STATIC(DAT_00780ac0, DAT_00780ac4, 1, FUN_00517ae0)
            look_up(DAT_00780ac0, "translateAllianceStatusWaiting");
            text.release();
            text.field_0 = DAT_00780ac0.field_0;
            text.field_0->field_0++;
            break;
        case 1:
            START_STATIC(DAT_00780abc, DAT_00780ac4, 2, FUN_00517ab0)
            look_up(DAT_00780abc, "translateAllianceStatusAlly");
            text.release();
            text.field_0 = DAT_00780abc.field_0;
            text.field_0->field_0++;
            break;
        case 2:
            START_STATIC(DAT_00780ab8, DAT_00780ac4, 4, FUN_00517a80)
            look_up(DAT_00780ab8, "translateAllianceStatusNeutral");
            text.release();
            text.field_0 = DAT_00780ab8.field_0;
            text.field_0->field_0++;
            break;
        case 3:
            START_STATIC(DAT_00780ab4, DAT_00780ac4, 8, FUN_00517a50)
            look_up(DAT_00780ab4, "translateAllianceStatusEnemy");
            text.release();
            text.field_0 = DAT_00780ab4.field_0;
            text.field_0->field_0++;
            break;
        }
        int selected = field_98->selection() == i;
        field_98->FUN_006331e0(i);
        field_98->insert(i, text.field_0->field_c, field_d0.field_4[i] + 1);
        if (selected) {
            field_98->FUN_00634dc0(i);
            FUN_005188e0(now);
        }
        int first = field_90->field_e0;
        if (first != -1) {
            field_94->FUN_00635320(first);
            field_98->FUN_00635320(first);
        }
        text.release();
    }
}

STATIC_TEXT(DAT_00780aac, FUN_005183e0)
STATIC_TEXT(DAT_00780aa8, FUN_005183b0)
STATIC_TEXT(DAT_00780aa4, FUN_00518380)
STATIC_TEXT(DAT_00780aa0, FUN_00518350)
STATIC_TEXT(DAT_00780a9c, FUN_00518320)
STATIC_TEXT(DAT_00780a98, FUN_005182f0)
STATIC_TEXT(DAT_00780a94, FUN_005182c0)
STATIC_TEXT(DAT_00780a90, FUN_00518290)
STATIC_TEXT(DAT_00780a88, FUN_00518260)
STATIC_TEXT(DAT_00780a84, FUN_00518230)
STATIC_TEXT(DAT_00780a80, FUN_00518200)

// --- a player's name when it has none ---------------------------------------

STATIC_TEXT(DAT_00780a78, FUN_005186b0)
STATIC_TEXT(DAT_00780a74, FUN_00518680)
STATIC_TEXT(DAT_00780a70, FUN_00518650)
STATIC_TEXT(DAT_00780a6c, FUN_00518620)

// A string shared with a static one, the count read once
static __forceinline void share_name(LSType_00715ff0 *to, LSType_00715ff0 &from)
{
    to->release();
    to->field_0 = from.field_0;
    from.field_0->field_0++;
}

extern "C" void __stdcall FUN_00518410(LSType_00715ff0 *name, int race)
{
    if (name->field_0->field_8)
        return;
    switch (race) {
    case 1: {
        START_STATIC(DAT_00780a74, DAT_00780a7c, 2, FUN_00518680)
        look_up(DAT_00780a74, "translatePlayerNameUCS");
        share_name(name, DAT_00780a74);
        return;
    }
    case 2: {
        START_STATIC(DAT_00780a78, DAT_00780a7c, 1, FUN_005186b0)
        look_up(DAT_00780a78, "translatePlayerNameED");
        share_name(name, DAT_00780a78);
        return;
    }
    case 3: {
        START_STATIC(DAT_00780a70, DAT_00780a7c, 4, FUN_00518650)
        look_up(DAT_00780a70, "translatePlayerNameLC");
        share_name(name, DAT_00780a70);
        return;
    }
    default: {
        START_STATIC(DAT_00780a6c, DAT_00780a7c, 8, FUN_00518620)
        look_up(DAT_00780a6c, "translatePlayerNameED");
        share_name(name, DAT_00780a6c);
        return;
    }
    }
}

STATIC_TEXT(DAT_00780a64, FUN_005187c0)

// A text in a player's colour: the tags the library's texts have around it.
// It goes through the code page's bytes, where the closing tag is added
extern "C" void __stdcall FUN_005186e0(LSType_00715ff0 *text, int colour)
{
    START_STATIC(DAT_00780a64, DAT_00780a68, 1, FUN_005187c0)
    LS_00408f00(&DAT_00780a64, L"<0x%X>", DAT_00746514[colour]);
    LSType_00715ff0 joined, coloured;
    Type_006fe590 bytes, closed;
    LS_00716de0(&joined, &DAT_00780a64, text)->LS_00717cd0(&bytes);
    FUN_006ff6a0(&closed, &bytes, "<*>")->LS_00717dd0(&coloured);
    text->release();
    text->field_0 = coloured.field_0;
    text->field_0->field_0++;
    drop_text(coloured);
    coloured.field_0 = 0;
    closed.destroy();
    bytes.destroy();
    drop_text(joined);
}

// --- the alliances' lists and buttons ---------------------------------------

STATIC_TEXT(DAT_00780a5c, FUN_00518cb0)
STATIC_TEXT(DAT_00780a58, FUN_00518c80)
STATIC_TEXT(DAT_00780a54, FUN_00518c50)
STATIC_TEXT(DAT_00780a50, FUN_00518c20)

void Class_00734b54::FUN_005188e0(int state)
{
    for (int i = 0; i < 4; i++) {
        field_ac[i] = 0;
        field_9c[i]->FUN_0062b3e0(0);
    }
    START_STATIC(DAT_00780a5c, DAT_00780a60, 1, FUN_00518cb0)
    START_STATIC(DAT_00780a58, DAT_00780a60, 2, FUN_00518c80)
    START_STATIC(DAT_00780a54, DAT_00780a60, 4, FUN_00518c50)
    START_STATIC(DAT_00780a50, DAT_00780a60, 8, FUN_00518c20)
    if (!DAT_00780a5c.field_0->field_8) {
        look_up_text(&DAT_00780a5c, "translateDialogAllianceNeutral");
        look_up_text(&DAT_00780a58, "translateDialogAllianceEnemy");
        look_up_text(&DAT_00780a54, "translateDialogAllianceAlly");
        look_up_text(&DAT_00780a50, "translateDialogButtonClose");
    }
    switch (state) {
    case 0:
        give(&DAT_00780a5c, 2);
        give(&DAT_00780a58, 3);
        give(&DAT_00780a50, 4);
        return;
    case 1:
        give(&DAT_00780a5c, 2);
        give(&DAT_00780a58, 3);
        give(&DAT_00780a50, 4);
        return;
    case 2:
        FUN_00518880(&DAT_00780a54, 1);
        FUN_00518880(&DAT_00780a58, 3);
        break;
    case 3:
        FUN_00518880(&DAT_00780a54, 1);
        FUN_00518880(&DAT_00780a5c, 2);
        break;
    }
    FUN_00518880(&DAT_00780a50, 4);
}

void Class_00734b54::FUN_00518880(const LSType_00715ff0 *text, int what)
{
    give(text, what);
}

// --- an alliance offered ----------------------------------------------------

Class_00734bec *Class_00734bec::FUN_00518da0()
{
    FUN_00626d60();
    set_vftable(this, &Class_00734bec::vftable);
    return this;
}

Class_00734bec *Class_00734bec::FUN_00518dc0(unsigned flags)
{
    set_vftable(this, &Class_00734bec::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_00518e70(Class_0073b1bc *window, unsigned message, int a, int b);

int Class_00734bec::FUN_00518df0(int player)
{
    field_90 = player;
    open_dialog(this, 0x97, FUN_00518e70);
    return 1;
}

int Class_00734bec::FUN_00518e60()
{
    return 17;
}

extern "C" int __stdcall FUN_00518e70(Class_0073b1bc *window, unsigned message, int a, int b)
{
    switch (message) {
    case 1:
        ((Class_00734bec *)window)->FUN_00518f30();
        return 1;
    case 0:
        switch (a) {
        case 0x519: {
            if (FUN_004902e0())
                break;
            Class_00734bec *dialog = (Class_00734bec *)window;
            DAT_00767a68->FUN_0048dfd0(dialog->field_90, 1);
            dialog->FUN_006278e0(-1);
            break;
        }
        case 2: {
            Class_00734bec *dialog = (Class_00734bec *)window;
            DAT_00767a68->FUN_0048dfd0(dialog->field_90, 0);
            dialog->FUN_006278e0(-1);
            break;
        }
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            Class_00734bec *dialog = (Class_00734bec *)window;
            DAT_00767a68->FUN_0048dfd0(dialog->field_90, 0);
            dialog->FUN_006278e0(-1);
            return 1;
        }
        FUN_00629760(window, 0x101, a, b);
        return 1;
    default:
        FUN_00629760(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(DAT_00780a48, FUN_00519240)
STATIC_TEXT(DAT_00780a44, FUN_00519210)
STATIC_TEXT(DAT_00780a40, FUN_005191e0)

// The question, and the name of the player who asks after it
void Class_00734bec::FUN_00518f30()
{
    if (!DAT_00767a6c[field_90])
        return;
    START_STATIC(DAT_00780a48, DAT_00780a4c, 1, FUN_00519240)
    look_up(DAT_00780a48, "translateAllianceMessageFromPlayer");
    START_STATIC(DAT_00780a44, DAT_00780a4c, 2, FUN_00519210)
    START_STATIC(DAT_00780a40, DAT_00780a4c, 4, FUN_005191e0)
    DAT_00767a6c[field_90]->FUN_0046de40((LSType_00715ff0 *)&DAT_00780a40);
    FUN_00518410(&DAT_00780a40, DAT_00767a6c[field_90]->field_2c);
    FUN_005186e0(&DAT_00780a40, DAT_00767a6c[field_90]->field_38);
    share_text(DAT_00780a44, DAT_00780a48);
    append_text(DAT_00780a44, DAT_00780a40.field_0->field_c);
    ((Class_0073badc *)FUN_0062a140(0x51a))->FUN_0062b8c0(&DAT_00780a44);
}

// --- units or money given to an ally ----------------------------------------

Class_00734c84 *Class_00734c84::FUN_00519270()
{
    FUN_00626d60();
    start_array(field_94, &Class_0072b6b0::vftable);
    field_ac = 0;
    field_b0 = 0;
    field_b4 = 0;
    set_vftable(this, &Class_00734c84::vftable);
    return this;
}

Class_00734c84 *Class_00734c84::FUN_005192b0(unsigned flags)
{
    set_vftable(this, &Class_00734c84::vftable);
    destroy_array(field_94, &Class_0072b6b0::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The first amount again, as a game begins
extern "C" void FUN_00519300()
{
    DAT_00781464 = 0;
}

extern "C" int __stdcall FUN_00519390(Class_0073b1bc *window, unsigned message, int a, int b);

int Class_00734c84::FUN_00519310(int money)
{
    field_90 = money;
    open_dialog(this, 0x98, FUN_00519390);
    return 1;
}

int Class_00734c84::FUN_00519380()
{
    return 18;
}

STATIC_TEXT(DAT_00780a10, FUN_00519dc0)

extern "C" int __stdcall FUN_00519390(Class_0073b1bc *window, unsigned message, int a, int b)
{
    Class_00734c84 *dialog = (Class_00734c84 *)window;
    switch (message) {
    case 1:
        dialog->FUN_00519690();
        return 1;
    case 0:
        switch (a) {
        case 1: {
            if (FUN_004902e0())
                break;
            int index = dialog->field_ac->selection();
            if (index != -1) {
                if (!dialog->field_90)
                    DAT_00767a68->FUN_0048e050(dialog->field_94.field_4[index]);
                else
                    DAT_00767a68->FUN_0048e0b0(dialog->field_94.field_4[index],
                                               DAT_007466c0[DAT_00781464]);
            }
            if (dialog->field_90)
                break;
            dialog->FUN_006278e0(-1);
            return 1;
        }
        case 8:
            dialog->FUN_006278e0(-1);
            return 1;
        case 0x51c: {
            // The next amount, or the first past what the player has
            if (FUN_004902e0())
                break;
            int amount;
            if (DAT_00781464 >= 3
                || (amount = DAT_007466c0[++DAT_00781464],
                    DAT_00767a68->FUN_0047e0a0()->field_48 < amount))
                DAT_00781464 = 0;
            START_STATIC(DAT_00780a10, DAT_00780a14, 1, FUN_00519dc0)
            LS_00408f00(&DAT_00780a10, L"%d", DAT_007466c0[DAT_00781464]);
            dialog->field_b4->FUN_0062b8c0(&DAT_00780a10);
            return 1;
        }
        }
        return 1;
    case 0x11:
        switch (a) {
        case 0x516:
            dialog->field_b0->FUN_00634dc0(dialog->field_ac->selection());
            break;
        case 0x51b:
            dialog->field_ac->FUN_00634dc0(dialog->field_b0->selection());
            break;
        }
        return 1;
    case 0x115:
        if (a == 0x516) {
            int first = dialog->field_ac->field_e0;
            if (first != -1)
                dialog->field_b0->FUN_00635320(first);
        } else if (a == 0x51b) {
            int first = dialog->field_b0->field_e0;
            if (first != -1)
                dialog->field_ac->FUN_00635320(first);
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->FUN_006278e0(-1);
            return 1;
        }
        FUN_00629760(window, 0x101, a, b);
        return 1;
    default:
        FUN_00629760(window, message, a, b);
        return 1;
    }
}

void Class_00734c84::FUN_00519660()
{
    if (DAT_00767a68->FUN_0047e0a0()->field_8->field_3c != field_a8)
        FUN_00519940();
}

STATIC_TEXT(DAT_00780a38, FUN_00519910)
STATIC_TEXT(DAT_00780a34, FUN_005198e0)
STATIC_TEXT(DAT_00780a30, FUN_005198b0)

void Class_00734c84::FUN_00519690()
{
    LSType_00715ff0 title;
    title.init();
    field_ac = (Class_0073b8b0 *)FUN_0062a140(0x516);
    field_b0 = (Class_0073b8b0 *)FUN_0062a140(0x51b);
    field_b4 = (Class_0073badc *)FUN_0062a140(0x51c);
    if (field_90 == 1) {
        START_STATIC(DAT_00780a38, DAT_00780a3c, 1, FUN_00519910)
        look_up(DAT_00780a38, "translateDialogGiveMoneyToAlly");
        share_text(title, DAT_00780a38);
        field_b4->FUN_0062b3e0(5);
        START_STATIC(DAT_00780a34, DAT_00780a3c, 2, FUN_005198e0)
        LS_00408f00(&DAT_00780a34, L"%d", DAT_007466c0[DAT_00781464]);
        field_b4->FUN_0062b8c0(&DAT_00780a34);
    } else {
        START_STATIC(DAT_00780a30, DAT_00780a3c, 4, FUN_005198b0)
        look_up(DAT_00780a30, "translateDialogGiveUnitsToAlly");
        share_text(title, DAT_00780a30);
        ((Class_0073badc *)FUN_0062a140(0x51c))->FUN_0062b3e0(0);
    }
    ((Class_0073badc *)FUN_0062a140(0x51d))->FUN_0062b8c0(&title);
    FUN_00519940();
    drop_text(title);
}

STATIC_TEXT(DAT_00780a28, FUN_00519d90)
STATIC_TEXT(DAT_00780a24, FUN_00519d60)
STATIC_TEXT(DAT_00780a20, FUN_00519d30)
STATIC_TEXT(DAT_00780a1c, FUN_00519d00)
STATIC_TEXT(DAT_00780a18, FUN_00519cd0)

void Class_00734c84::FUN_00519940()
{
    START_STATIC(DAT_00780a28, DAT_00780a2c, 1, FUN_00519d90)
    START_STATIC(DAT_00780a24, DAT_00780a2c, 2, FUN_00519d60)
    if (field_94.field_8 > 0)
        field_94.field_8 = 0;
    field_ac->FUN_006350c0();
    field_b0->FUN_006350c0();
    field_a8 = DAT_00767a68->FUN_0047e0a0()->field_8->field_3c;
    int own = DAT_00767a68->FUN_0047e0a0()->field_1c;
    int level = DAT_00767a68->FUN_0047e0a0()->FUN_004c82c0();
    for (Class_00730a1c **slot = DAT_00767a6c; slot < DAT_00767a6c + 16; slot++) {
        // A person's, or one the computer plays whose feature bit 0 is set
        Class_00730a1c *player = *slot;
        int number;
        if (!player || (number = player->field_34) == own
            || (player->FUN_0046ded0(level) && player->FUN_0046ded0(level)->FUN_004c8ff0()
                && !(player->FUN_0046ded0(level)->FUN_004c8ff0()->field_1c4 & 1))
            || !(field_a8 & 1 << number))
            continue;
        field_94.add_sized(number);
        player->FUN_0046de40((LSType_00715ff0 *)&DAT_00780a28);
        FUN_00518410(&DAT_00780a28, player->field_2c);
        field_ac->append(DAT_00780a28.field_0->field_c, player->field_38 + 1);
        switch (player->field_2c) {
        case 1:
            START_STATIC(DAT_00780a1c, DAT_00780a2c, 8, FUN_00519d00)
            look_up(DAT_00780a1c, "translateRaceUCS");
            share_text(DAT_00780a24, DAT_00780a1c);
            break;
        case 2:
            START_STATIC(DAT_00780a20, DAT_00780a2c, 4, FUN_00519d30)
            look_up(DAT_00780a20, "translateRaceED");
            share_text(DAT_00780a24, DAT_00780a20);
            break;
        case 3:
            START_STATIC(DAT_00780a18, DAT_00780a2c, 0x10, FUN_00519cd0)
            look_up(DAT_00780a18, "translateRaceLC");
            share_text(DAT_00780a24, DAT_00780a18);
            break;
        }
        field_b0->append(DAT_00780a24.field_0->field_c, player->field_38 + 1);
    }
    if (field_ac->field_78.field_8 == 1) {
        field_ac->FUN_00634dc0(0);
        field_b0->FUN_00634dc0(0);
    }
}

// Made last, for the function before the lists'
void Class_00734b54::FUN_00517b10()
{
    field_90 = (Class_0073b8b0 *)FUN_0062a140(0x516);
    field_94 = (Class_0073b8b0 *)FUN_0062a140(0x51b);
    field_98 = (Class_0073b8b0 *)FUN_0062a140(0x469);
    field_9c[0] = (Class_0073badc *)FUN_0062a140(0x517);
    field_9c[1] = (Class_0073badc *)FUN_0062a140(0x518);
    field_9c[2] = (Class_0073badc *)FUN_0062a140(0x519);
    field_9c[3] = (Class_0073badc *)FUN_0062a140(0x51a);
    START_STATIC(DAT_00780aac, DAT_00780ab0, 1, FUN_005183e0)
    START_STATIC(DAT_00780aa8, DAT_00780ab0, 2, FUN_005183b0)
    START_STATIC(DAT_00780aa4, DAT_00780ab0, 4, FUN_00518380)
    int own = DAT_00767a68->FUN_0047e0a0()->field_1c;
    int level = DAT_00767a68->FUN_0047e0a0()->FUN_004c82c0();
    for (Class_00730a1c **slot = DAT_00767a6c; slot < DAT_00767a6c + 16; slot++) {
        // A person's, or one the computer plays whose feature bit 0 is set
        Class_00730a1c *player = *slot;
        int number;
        if (!player || (number = player->field_34) == own
            || (player->FUN_0046ded0(level) && player->FUN_0046ded0(level)->FUN_004c8ff0()
                && !(player->FUN_0046ded0(level)->FUN_004c8ff0()->field_1c4 & 1)))
            continue;
        field_bc.add_sized(number);
        field_d0.add_sized(player->field_38);
        player->FUN_0046de40((LSType_00715ff0 *)&DAT_00780aac);
        FUN_00518410(&DAT_00780aac, player->field_2c);
        field_90->append(DAT_00780aac.field_0->field_c, player->field_38 + 1);
        switch (player->field_2c) {
        case 1:
            START_STATIC(DAT_00780a9c, DAT_00780ab0, 0x10, FUN_00518320)
            look_up(DAT_00780a9c, "translateRaceUCS");
            share_text(DAT_00780aa8, DAT_00780a9c);
            break;
        case 2:
            START_STATIC(DAT_00780aa0, DAT_00780ab0, 8, FUN_00518350)
            look_up(DAT_00780aa0, "translateRaceED");
            share_text(DAT_00780aa8, DAT_00780aa0);
            break;
        case 3:
            START_STATIC(DAT_00780a98, DAT_00780ab0, 0x20, FUN_005182f0)
            look_up(DAT_00780a98, "translateRaceLC");
            share_text(DAT_00780aa8, DAT_00780a98);
            break;
        }
        field_94->append(DAT_00780aa8.field_0->field_c, player->field_38 + 1);
        int now = standing(number);
        switch (now) {
        case 0:
            START_STATIC(DAT_00780a94, DAT_00780ab0, 0x40, FUN_005182c0)
            look_up(DAT_00780a94, "translateAllianceStatusWaiting");
            share_text(DAT_00780aa4, DAT_00780a94);
            break;
        case 1:
            START_STATIC(DAT_00780a90, DAT_00780ab0, 0x80, FUN_00518290)
            look_up(DAT_00780a90, "translateAllianceStatusAlly");
            share_text(DAT_00780aa4, DAT_00780a90);
            break;
        case 2:
            START_STATIC(DAT_00780a88, DAT_00780a8c, 1, FUN_00518260)
            look_up(DAT_00780a88, "translateAllianceStatusNeutral");
            share_text(DAT_00780aa4, DAT_00780a88);
            break;
        case 3:
            START_STATIC(DAT_00780a84, DAT_00780a8c, 2, FUN_00518230)
            look_up(DAT_00780a84, "translateAllianceStatusEnemy");
            share_text(DAT_00780aa4, DAT_00780a84);
            break;
        }
        field_98->append(DAT_00780aa4.field_0->field_c, player->field_38 + 1);
        field_e4.add_sized(now);
    }
    for (int i = 0; i < 4; i++) {
        field_ac[i] = 0;
        field_9c[i]->FUN_0062b3e0(0);
    }
    START_STATIC(DAT_00780a80, DAT_00780a8c, 4, FUN_00518200)
    look_up(DAT_00780a80, "translateDialogButtonClose");
    FUN_00518880(&DAT_00780a80, 4);
}

// --- a script for what's selected -------------------------------------------

Class_00734fbc *Class_00734fbc::FUN_005234d0()
{
    FUN_00626d60();
    start_array(field_90);
    set_vftable(this, &Class_00734fbc::vftable);
    field_a4 = -1;
    return this;
}

Class_00734fbc *Class_00734fbc::FUN_00523500(unsigned flags)
{
    set_vftable(this, &Class_00734fbc::vftable);
    destroy_array(field_90, &Class_007309f0::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_005235d0(Class_0073b1bc *window, unsigned message, int a, int b);

int Class_00734fbc::FUN_00523550()
{
    open_dialog(this, 0x9f, FUN_005235d0);
    return 1;
}

int Class_00734fbc::FUN_005235c0()
{
    return 23;
}

extern "C" int __stdcall FUN_005235d0(Class_0073b1bc *window, unsigned message, int a, int b)
{
    switch (message) {
    case 1:
        ((Class_00734fbc *)window)->FUN_005236f0();
        return 1;
    case 0:
        switch (a) {
        case 1: {
            if (FUN_004902e0())
                break;
            Class_00734fbc *dialog = (Class_00734fbc *)window;
            Class_0073b8b0 *list = (Class_0073b8b0 *)dialog->FUN_0062a140(0x55e);
            if (list) {
                int index = list->selection();
                if (index != -1 && index != dialog->field_a4 && index < dialog->field_90.field_8)
                    DAT_00767a68->FUN_0048e120(
                        *(Type_0048e120 *)&dialog->field_90.field_4[index]);
            }
            dialog->FUN_006278e0(-1);
            break;
        }
        case 2:
            window->FUN_006278e0(-1);
            return 1;
        }
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b) {
            window->FUN_006278e0(-1);
            return 1;
        }
        FUN_00629760(window, 0x101, a, b);
        return 1;
    default:
        FUN_00629760(window, message, a, b);
        return 1;
    }
}

// --- the scripts there are for what's selected ------------------------------

extern "C" BYTE DAT_0076d03c;
extern "C" Class_007309d0 DAT_0076d020;     // the scripts: their ids,
extern "C" LSClass_0074facc DAT_0076d008;   // what they're called,
extern "C" Class_0072b6a0 DAT_0076cff0;     // the sorts of units they're for
extern "C" Class_0072b6a0 DAT_0076cfd8;     // and whether each is in the list

STATIC_TEXT(DAT_0076d038, FUN_00524020)
STATIC_TEXT(DAT_0076d034, FUN_00523ff0)

extern "C" void __cdecl FUN_00523fb0() { destroy_array(DAT_0076d020, &Class_007309f0::vftable); }
extern "C" void __cdecl FUN_00523f60() { DAT_0076d008.destruct(); }
extern "C" void __cdecl FUN_00523f20() { destroy_array(DAT_0076cff0, &Class_0072b6b0::vftable); }
extern "C" void __cdecl FUN_00523ee0() { destroy_array(DAT_0076cfd8, &Class_0072b6b0::vftable); }

#define START_ARRAY(array, bit, destroyed)                                     \
    if (!(DAT_0076d03c & bit)) {                                               \
        DAT_0076d03c |= bit;                                                   \
        construct_array(&array);                                               \
        atexit(destroyed);                                                     \
    }

static __forceinline void empty_scripts()
{
    if (DAT_0076d020.field_8 > 0)
        DAT_0076d020.field_8 = 0;
    if (DAT_0076d008.field_8 > 0) {
        FUN_006ffd10((Type_006fe590 *)DAT_0076d008.field_4, DAT_0076d008.field_8);
        DAT_0076d008.field_8 = 0;
    }
    if (DAT_0076cff0.field_8 > 0)
        DAT_0076cff0.field_8 = 0;
    if (DAT_0076cfd8.field_8 > 0)
        DAT_0076cfd8.field_8 = 0;
}

extern "C" void __stdcall FUN_00475ac0(Class_007309d0 *ids, LSClass_00751158 *titles,
                                       Class_0072b6a0 *sorts);
extern "C" int __stdcall FUN_00476690(Class_00730aec *object, int sort);

void Class_00734fbc::FUN_005236f0()
{
    Class_0072bcd4 **selected = &DAT_00767a68->FUN_0047edc0()->field_0;
    Class_0073badc *title = (Class_0073badc *)FUN_0062a140(0x55f);
    LSType_00715ff0 text;
    text.init();
    int i = -1;
    int several = 0;
    if (List<ByDeleting>::next_live(*selected, i) && List<ByDeleting>::next_live(*selected, i))
        several = 1;
    if (several) {
        START_STATIC(DAT_0076d038, DAT_0076d03c, 1, FUN_00524020)
        look_up(DAT_0076d038, "translateChangeScriptSelectScriptMultiple");
        share_text(text, DAT_0076d038);
    } else {
        START_STATIC(DAT_0076d034, DAT_0076d03c, 2, FUN_00523ff0)
        look_up(DAT_0076d034, "translateChangeScriptSelectScriptSingle");
        share_text(text, DAT_0076d034);
    }
    if (title)
        title->FUN_0062b8c0(&text);
    i = -1;
    if (List<ByDestructor>::next_live(*selected, i)) {
        Class_00730aec *first = (Class_00730aec *)(*selected)->field_4[0];
        if (first->FUN_00477690() && first->FUN_00477690() == DAT_00767a68->FUN_0047e0a0()) {
            Class_0073b8b0 *list = (Class_0073b8b0 *)FUN_0062a140(0x55e);
            START_ARRAY(DAT_0076d020, 4, FUN_00523fb0)
            START_ARRAY(DAT_0076d008, 8, FUN_00523f60)
            START_ARRAY(DAT_0076cff0, 0x10, FUN_00523f20)
            START_ARRAY(DAT_0076cfd8, 0x20, FUN_00523ee0)
            empty_scripts();
            FUN_00475ac0(&DAT_0076d020, (LSClass_00751158 *)&DAT_0076d008, &DAT_0076cff0);
            DAT_00767a68->FUN_00494020(&DAT_0076d020, &DAT_0076d008, &DAT_0076cff0);
            int count = DAT_0076d020.field_8;
            for (int n = 0; n < count; n++)
                DAT_0076cfd8.add_sized(0);
            int lines = 0;
            GUID chosen;
            field_a4 = -1;
            i = -1;
            while (List<ByDestructor>::next_live(*selected, i)) {
                Class_00730aec *object = (Class_00730aec *)(*selected)->field_4[i];
                GUID script;
                if ((object->FUN_00404110() & 0x400101) == 0x400101)
                    ((Class_0073619c *)object)->FUN_00536110(&script);
                else if ((object->FUN_00404110() & 0x20101) == 0x20101)
                    ((Class_00733594 *)object)->FUN_004c19a0(&script);
                else {
                    field_a4 = -2;
                    continue;
                }
                int known = 0;
                for (int k = 0; k < count; k++) {
                    int same = !memcmp(&script, &DAT_0076d020.field_4[k], sizeof(GUID));
                    if (same)
                        known = 1;
                    if (!FUN_00476690(object, DAT_0076cff0.field_4[k]))
                        continue;
                    if (!DAT_0076cfd8.field_4[k]) {
                        list->append(DAT_0076d008.field_4[k].field_0->field_c, 0);
                        int at = field_90.field_8;
                        const GUID *id = &DAT_0076d020.field_4[k];
                        field_90.FUN_004741c0(at + 1, -1, 1);
                        field_90.field_4[at] = *id;
                        DAT_0076cfd8.field_4[k] = 1;
                        if (field_a4 != -2 && same) {
                            if (field_a4 >= 0)
                                field_a4 = -2;
                            else {
                                field_a4 = lines;
                                chosen = script;
                            }
                        }
                        lines++;
                    } else if (field_a4 >= 0 && same && memcmp(&script, &chosen, sizeof(GUID)))
                        field_a4 = -2;
                }
                if (!known)
                    field_a4 = -2;
            }
            if (field_a4 >= 0) {
                list->FUN_00634dc0(field_a4);
                list->FUN_00633b60(field_a4);
            }
            empty_scripts();
        }
    }
    text.release();
}
