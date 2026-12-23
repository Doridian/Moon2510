// The map editor's state and its small functions (0x6a12d0 to 0x6c5c90): its
// console commands, its slots and its brushes. What it does to the ground is
// in src/editorland.cpp.
#include <windows.h>
#include <stdlib.h>
#include "editor.h"
#include "console.h"
#include "counted.h"
#include "string.h"
#include "controls.h"
#include "building.h"
#include "lists.h"
#include "mission.h"

extern "C" int __stdcall FUN_004692a0(Class_0073a940 *level, int a);    // a level drawn again
extern "C" int __stdcall FUN_006a7d10(const char *text);
extern "C" int __stdcall FUN_006a1440();
extern "C" void __stdcall FUN_006baf00();
extern "C" void __stdcall FUN_006c0430();
extern "C" void __stdcall FUN_006b9be0(const char *text);

// --- the console's commands -------------------------------------------------

#define REGISTER(function, done, record, name, handler)                         \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)->FUN_006f1480();                 \
    }

REGISTER(FUN_006a12d0, DAT_00a66a18, FUN_006f1080, DAT_00754380, FUN_006a7d10)

extern "C" int DAT_00745420;            // the game's state: 3 the editor

// The object put with the mouse given to a player, by number
extern "C" int __stdcall LS_006d7470(int number)
{
    if (number < 0 || number >= 16 || !DAT_00767a6c[number] || DAT_00745420 != 3)
        return 0;
    Class_00730aec *object = (Class_00730aec *)((Class_0073cd9c *)DAT_00767a68)->field_101c;
    if (!object || (object->FUN_00404110() & 0x101) != 0x101)
        return 0;
    object = (Class_00730aec *)((Class_0073cd9c *)DAT_00767a68)->field_101c;
    object->FUN_004776b0(DAT_00767a6c[number]->FUN_0046ded0(0));
    DAT_00767a68->FUN_0047fe00(0);
    Class_0073cd9c *editor = (Class_0073cd9c *)DAT_00767a68;
    let_go(editor->field_101c);
    editor->field_101c = 0;
    let_go(((Class_0073cd9c *)DAT_00767a68)->field_e04);
    editor->field_e04 = 0;
    return 1;
}

extern "C" int LSDAT_00a89a38;
extern "C" void LS_006b8840()
{
    LSDAT_00a89a38 = Command().FUN_006f0ec0("Editor.SetObjectPlayer", LS_006d7470)->FUN_006f1480();
}

extern "C" int DAT_00a66a14;
extern "C" const char DAT_00754390[];
extern "C" void FUN_006a1340()
{
    DAT_00a66a14 = Command().FUN_006f0090(DAT_00754390, DAT_00a66a2c)
                       ->FUN_006f1410(0, 1)->FUN_006f1480();
}

REGISTER(FUN_006a13d0, DAT_00a66a10, FUN_006f0d00, DAT_007543a4, FUN_006a1440)
REGISTER(FUN_006a1450, DAT_00a66a0c, FUN_006f0600, DAT_007543b4, FUN_006baf00)
REGISTER(FUN_006a14c0, DAT_00a66a08, FUN_006f0600, DAT_007543c8, FUN_006c0430)
REGISTER(FUN_006a1530, DAT_00a66a04, FUN_006f0b40, DAT_007543e0, FUN_006b9be0)

// The level drawn again
extern "C" int __stdcall FUN_006a1440()
{
    return FUN_004692a0(DAT_00767abc, 0);
}

// --- what's there from the program's start to its end -----------------------

extern "C" BYTE DAT_00a669ec;           // those already ended, by bit
extern "C" BYTE LSDAT_00a69a00;

extern "C" void FUN_006a15d0()
{
    if (!(DAT_00a669ec & 1)) {
        DAT_00a669ec |= 1;
        Class_0073d150 **slot = DAT_00a669f0 + 5;
        int count = 5;
        do {
            let_go(*--slot);
        } while (--count);
    }
}

extern "C" void FUN_006a15a0()
{
    for (int i = 0; i < 5; i++)
        DAT_00a669f0[i] = 0;
    atexit(FUN_006a15d0);
}

extern "C" void LS_006b8b20()
{
    if (!(LSDAT_00a69a00 & 1)) {
        LSDAT_00a69a00 |= 1;
        DAT_00a469e0.destroy();
    }
}

extern "C" void LS_006b8b00()
{
    DAT_00a469e0.init();
    atexit(LS_006b8b20);
}

extern "C" void LS_006b8b80()
{
    if (!(LSDAT_00a69a00 & 2)) {
        LSDAT_00a69a00 |= 2;
        DAT_00a469dc.destroy();
    }
}

extern "C" void LS_006b8b60()
{
    DAT_00a469dc.init();
    atexit(LS_006b8b80);
}

extern "C" void FUN_006a16e0()
{
    DAT_00a469c8.left = 0;
    DAT_00a469c8.top = 0;
    DAT_00a469c8.right = 0;
    DAT_00a469c8.bottom = 0;
}

extern "C" void FUN_006a1720()
{
    if (!(LSDAT_00a69a00 & 4)) {
        LSDAT_00a69a00 |= 4;
        if (DAT_00a469c4)
            DAT_00a469c4->give_up();
    }
}

extern "C" void FUN_006a1700()
{
    DAT_00a469c4 = 0;
    atexit(FUN_006a1720);
}

// An array of strings given back
template <class Array>
static __forceinline void end(Array *array)
{
    set_vftable(array, &Array::vftable);
    if (array->field_4) {
        FUN_006ffd10(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

// --- its state --------------------------------------------------------------

static __forceinline void set_empty(Type_006fe590 &string)
{
    Type_006fe590 empty;
    empty.init();
    string.ref(&empty);
    empty.release();
}

static __forceinline void set_empty(LSType_00715ff0 &string)
{
    LSType_00715ff0 empty;
    empty.init();
    string.ref(&empty);
    empty.release();
}

// Its two strings, and the mouse's object
static __forceinline void clear_names()
{
    set_empty(DAT_00a469e0);
    set_empty(DAT_00a469dc);
}

// The editor's defaults, before a game or the editor is started
extern "C" void FUN_006a1760()
{
    DAT_00a66a1c = 0;
    for (int i = 0; i < 5; i++)
        clear(DAT_00a669f0[i], DAT_0073cd98);
    for (int kind = 0; kind < 8; kind++)
        DAT_00753b60[kind] = 1;
    DAT_00753b80 = 2;
    DAT_00a66a20 = 0;
    DAT_00a66a24 = 0;
    DAT_00a469e8 = 0;
    DAT_00a66a28 = 0;
    DAT_00a66a2c = 0;
    DAT_00753b84 = 1;
    DAT_00a469e4 = 0;
    clear_names();
    RECT none;
    none.left = 0;
    none.top = 0;
    none.right = 0;
    none.bottom = 0;
    DAT_00a469c8 = none;
    set_window(DAT_00a469c4, (Class_0073b1bc *)DAT_0073cd98);
}

Class_0073cd9c *Class_0073cd9c::FUN_006a18d0()
{
    int i;
    FUN_0047b4b0();
    field_884 = 0;
    field_888 = 0;
    field_88c = 0;
    field_890 = 0;
    field_8ec = 0;
    field_e04 = 0;
    field_101c = 0;
    field_1020.FUN_006fff60();
    field_1034.FUN_006fff60();
    field_1048.FUN_006fff60();
    field_105c.FUN_006fff60();
    field_1070.FUN_006fff60();
    field_1084.FUN_006fff60();
    field_1098.FUN_006fff60();
    field_10ac.FUN_006fff60();
    memset(field_10c0, 0, sizeof field_10c0);
    memset(&field_1118, 0, sizeof field_1118);
    memset(&field_1128, 0, sizeof field_1128);
    memset(&field_1138, 0, sizeof field_1138);
    memset(field_14d4, 0, sizeof field_14d4);
    set_vftable(this, &vftable);
    DAT_0074119c = 8;
    DAT_007411a0 = 250;
    field_110c = 0;
    field_1110 = 0;
    field_1114 = 0;
    DAT_00a66a1c = EDIT_MIDDLE | 0x100;
    memset(field_1148, 0, sizeof field_1148);
    field_894 = 0;
    field_8a8 = 4;
    field_878 = 4;
    field_898 = 8;
    field_8c4 = -1;
    field_8c8 = -1;
    DAT_00753b80 = 2;
    for (i = 0; i < 9; i++)
        set_window(field_14d4[i], (Class_0073b1bc *)DAT_0073cd98);
    FUN_006a6e30(2);
    FUN_006a76b0(2);
    for (i = 0; i < 5; i++)
        clear(DAT_00a669f0[i], DAT_0073cd98);
    field_1128.bottom = 0;
    field_1128.top = 0;
    field_1128.right = 0;
    field_1128.left = 0;
    clear(field_101c, DAT_0073cd98);
    field_8bc = 0;
    field_8c0 = 0;
    field_870 = 1;
    field_8d8 = 1;
    srand(GetTickCount());
    field_14fc = 0;
    DAT_00753b84 = 1;
    DAT_00a66a24 = 0;
    DAT_00a66a28 = 0;
    clear_names();
    return this;
}

Class_0073cd9c *Class_0073cd9c::FUN_006a1c00(unsigned flags)
{
    FUN_006a1c30();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" float DAT_007510ac;          // four of the camera's settings
extern "C" float DAT_007510b4;
extern "C" float DAT_007510b8;
extern "C" float DAT_007510bc;

void Class_0073cd9c::FUN_006a1c30()
{
    int i;
    set_vftable(this, &vftable);
    for (i = 0; i < 9; i++)
        set_window(field_14d4[i], (Class_0073b1bc *)DAT_0073cd98);
    if (field_8ec)
        clear(field_8ec, DAT_0073cd98);
    if (field_874 || DAT_00a66a1c & 0x400 && field_8b8 > 0 && field_8c4 >= 0)
        field_874 = 0;
    if (field_14fc) {
        field_14fc->FUN_00669b20();
        field_14fc = 0;
    }
    DAT_007510ac = 16.0f;
    DAT_007510b4 = 1e-4f;
    DAT_007510b8 = 1e-4f;
    DAT_007510bc = 10.0f;
    if (DAT_00a469c4) {
        DAT_00a469c4->FUN_006278e0(-1);
        set_window(DAT_00a469c4, (Class_0073b1bc *)DAT_0073cd98);
    }
    for (i = 9; --i >= 0;)
        if (field_14d4[i])
            field_14d4[i]->give_up();
    let_go_all(field_10c0, 16);
    field_10ac.FUN_00409700();
    field_1098.FUN_00409700();
    field_1084.FUN_00409700();
    field_1070.FUN_00409700();
    end((Class_0072b690 *)&field_105c);
    end((Class_0072b690 *)&field_1048);
    end((Class_0072b690 *)&field_1034);
    end((Class_0072b690 *)&field_1020);
    let_go(field_101c);
    let_go(field_e04);
    let_go(field_8ec);
    FUN_0047bbd0();
}

Class_0073ca8c *Class_0073cd9c::FUN_006a1bf0()
{
    return field_14fc;
}

void Class_0073cd9c::FUN_006a3b80()
{
    Class_0073b520 *tabs = (Class_0073b520 *)child(DAT_00a3d25c, 0x210d);
    for (int page = tabs->field_7c.field_8; --page >= 0;)
        tabs->FUN_00639cd0(page);
    if (field_14fc) {
        field_14fc->FUN_00669b20();
        field_14fc = 0;
    }
    if (field_874) {
        field_3c.FUN_0053b500();
        field_874 = 0;
    }
    for (int i = 0; i < 9; i++)
        set_window(field_14d4[i], (Class_0073b1bc *)DAT_0073cd98);
}

void Class_0073cd9c::FUN_006a5eb0()
{
    if (DAT_00a66a1c & 0x800) {
        if (field_874)
            field_3c.FUN_0053b500();
        field_8d8 = 0;
        if (field_8b4 == 1)
            field_3c.FUN_005393b0(1);
        else
            field_3c.FUN_00539310(1);
        field_874 = 1;
    } else if (DAT_00a66a1c & 0x80) {
        if (field_874) {
            field_3c.FUN_0053b500();
            field_8d8 = 0;
            if (field_f88 <= 1)
                field_3c.FUN_00539490(2);
            else
                field_3c.FUN_00539450(2);
        }
    } else if (field_101c) {
        FUN_0047fe90(0, 1);
        clear(field_101c, DAT_0073cd98);
        clear(field_e04, DAT_0073cd98);
    }
}

int Class_0073cd9c::FUN_006b2760(int a, int b, int c)
{
    return 1;
}

int Class_0073cd9c::FUN_006b2770(int a, int b)
{
    if (field_23c) {
        field_23c = 0;
        FUN_0047fe90(0, 1);
        clear(field_101c, DAT_0073cd98);
    }
    return 1;
}

// --- its brushes ------------------------------------------------------------

// The brush's force: its bit, and what it adds to heights and resources
__forceinline void Class_0073cd9c::set_force(unsigned bit, int heights, int resources)
{
    DAT_00a66a1c = DAT_00a66a1c & ~(EDIT_SMALL | EDIT_MIDDLE | EDIT_LARGE) | bit;
    field_880 = heights;
    field_8f0 = resources;
}

void Class_0073cd9c::FUN_006a76b0(int change)
{
    switch (change) {
    case 0:
        if (DAT_00a66a1c & EDIT_SMALL)
            set_force(EDIT_MIDDLE, 15, 10);
        else if (DAT_00a66a1c & EDIT_MIDDLE)
            set_force(EDIT_LARGE, 20, 15);
        else if (DAT_00a66a1c & EDIT_LARGE)
            return;
        break;
    case 1:
        if (DAT_00a66a1c & EDIT_SMALL)
            return;
        if (DAT_00a66a1c & EDIT_MIDDLE)
            set_force(EDIT_SMALL, 10, 5);
        else if (DAT_00a66a1c & EDIT_LARGE)
            set_force(EDIT_MIDDLE, 15, 10);
        break;
    case 2:
        if (DAT_00a66a1c & EDIT_SMALL)
            set_force(EDIT_SMALL, 10, 5);
        else if (DAT_00a66a1c & EDIT_MIDDLE)
            set_force(EDIT_MIDDLE, 15, 10);
        else if (DAT_00a66a1c & EDIT_LARGE)
            set_force(EDIT_LARGE, 20, 15);
        break;
    }
    FUN_006a8180();
}

// The button of the terrain's kind +0x854 pressed or not
#define PRESS(pressed)                                                          \
    ((Class_0073b264 *)field_14d4[0]->FUN_0062a140(field_8a8 + 0x4d8))->FUN_0062d470(pressed)

void Class_0073cd9c::FUN_006a77c0(int key)
{
    if (!(DAT_00a66a1c & 0x100))
        return;
    switch (key) {
    case 0x139:
        if (field_878 < 7) {
            PRESS(0);
            field_8a8 = ++field_878;
            PRESS(1);
        }
        break;
    case 0x13a:
        if (field_878 > 0) {
            PRESS(0);
            field_8a8 = --field_878;
            PRESS(1);
        }
        break;
    }
}

extern "C" int DAT_00a30474[63];

void Class_0073cd9c::FUN_006a7890(int kind)
{
    if (!(DAT_00a66a1c & 0x100))
        FUN_006a7110(0x100);
    PRESS(0);
    int tile = 0;
    field_878 = kind;
    field_8a8 = kind;
    switch (kind) {
    case 0: tile = 31; break;
    case 1: tile = 28; break;
    case 2: tile = 29; break;
    case 3: tile = 30; break;
    case 4: tile = 32; break;
    case 5: tile = 34; break;
    case 6: tile = 35; break;
    case 7: tile = 33; break;
    }
    DAT_00a30474[0] = tile;
    PRESS(1);
}

// --- its screen -------------------------------------------------------------

// The screen made again for the mode it's in
static __forceinline void show_mode(Class_0073cd9c *editor)
{
    editor->FUN_006c5070(0x10000000);
    if (DAT_00a66a1c & 0x400)
        editor->FUN_006afac0();
    else if (DAT_00a66a1c & 0x1000)
        editor->FUN_006ae700();
    else
        editor->FUN_006c16e0(0, 0);
}

extern "C" unsigned DAT_00752078;

// The screen's size changed: the dialog closed, and the panel again
void Class_00730f90::FUN_006c58d0()
{
    Class_0073cd9c *editor = (Class_0073cd9c *)this;
    if (DAT_00a469c4) {
        DAT_00a469c4->FUN_006278e0(-1);
        set_window(DAT_00a469c4, (Class_0073b1bc *)DAT_0073cd98);
    }
    if (DAT_00752078 & 0x10
        && (editor->field_14f8 == 2 || editor->field_14f8 == 3 && DAT_00a66a1c & 0x1a800))
        show_mode(editor);
}

void Class_0073cd9c::FUN_006c5970(int a)
{
    if (field_14f8 == 2 || field_14f8 == 3 && DAT_00a66a1c & 0x1a800) {
        if (DAT_00a469c4)
            DAT_00a469c4->FUN_00629520(a ? 5 : 0);
        else if (a)
            show_mode(this);
    }
}

// --- its dialogs ------------------------------------------------------------

extern "C" int __stdcall FUN_00629760(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int a);
extern "C" const WCHAR DAT_007544e0[];   // "!%s"
extern "C" const char DAT_007544e4[];   // "translateEditorInvalidName"
extern "C" const GUID DAT_0073ded8;     // no id

// The procedure of the dialog a level is saved with, by the name in its
// child 0x46c: its .lnd and its .mis. A name that begins with '!' (the
// game's own levels') isn't taken, unless the console's variable allows it
extern "C" int __stdcall FUN_006b5040(Class_0073b1bc *dialog, unsigned message, int id, int param)
{
    if (message == 0) {
        if (id == 2) {
            dialog->FUN_006278e0(-1);
            return FUN_00629760(dialog, message, id, param);
        }
        if (id != 1)
            return FUN_00629760(dialog, message, id, param);
    } else if (message != 0x501 || id != 0x46c || param != 1)
        return FUN_00629760(dialog, message, id, param);
    LSType_00715ff0 name;
    name.init();
    dialog->LS_006374c0(0x46c, &name);
    if (!DAT_00a66a2c && name.own_char(0) == '!') {
        LSType_00715ff0 invalid;
        invalid.init();
        look_up_text(&invalid, DAT_007544e4);
        LS_00408f00(&name, DAT_007544e0, invalid.field_0->field_c);
        dialog->FUN_0062afc0(0x46c, &name);
        invalid.release();
    }
    if (name.field_0->field_8) {
        Type_006fe590 land;
        DAT_00767abc->SaveLnd(name.LS_00717cd0(&land)->field_0->field_c, &DAT_0073ded8, 0);
        land.release();
        Type_006fe590 mission;
        SaveMisAndLnd(name.LS_00717cd0(&mission)->field_0->field_c, &DAT_0073ded8, 0);
        mission.release();
    }
    dialog->FUN_006278e0(-1);
    name.release();
    return FUN_00629760(dialog, message, id, param);
}

// A window's procedure that does what every dialog's does
extern "C" int __stdcall FUN_006c5050(Class_0073b1bc *window, unsigned message, int id, int param)
{
    return FUN_00629760(window, message, id, param);
}

extern "C" int DAT_00a3d238;            // the screen's width, where the dialogs go
extern "C" int DAT_00a3d23c;            // and its height

extern "C" int __stdcall FUN_006beaa0(Class_0073b1bc *window, unsigned message, int id, int param);

// The players' window opened: wider with more than 8 of them. Its places are
// for a screen of 640 by 480
extern "C" void FUN_006bf560()
{
    RECT place;
    place.left = 0;
    place.top = 0;
    int players = 0;
    for (int i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            players++;
    int width = 200;
    if (players > 8)
        width = 400;
    place.right = (int)(DAT_00a3d238 * width * (1.0f / 640));
    place.bottom = (int)(DAT_00a3d23c * 250 * (1.0f / 480));
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    window = window ? window->FUN_00626e10(0x10400801, &place, 0) : 0;
    window->FUN_00629420(FUN_006beaa0, players, 1, 0);
    window->give_up();
}

// --- the level's objects ----------------------------------------------------

// The buildings of a player's part that have their +0x118 set, brought up
// to date
void Class_0073cd9c::FUN_006c0250(Class_00733b90 *part)
{
    if (part) {
        Class_0072bcd4 **list = part->FUN_004cb610();
        int index = -1;
        while (List<ByDestructor>::next_live(*list, index)) {
            Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[index];
            if (building->field_118)
                building->FUN_00425590();
        }
        list = part->FUN_004cb620();
        index = -1;
        while (List<Inline>::next_live(*list, index)) {
            Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[index];
            if (building->field_118)
                building->FUN_00425590();
        }
    }
}

// What's held, the part shown and the players let go of, as a level goes
void Class_0073cd9c::FUN_006b5470(Class_0073a940 *level, int a)
{
    if (field_8c4 >= 0 && field_8b8 > 0 && field_8ec
        && (field_8ec->FUN_00404110() & 0x10101) == 0x10101)
        field_3c.FUN_0053b500();
    FUN_0047fe90(0, 1);
    clear(field_101c, DAT_0073cd98);
    FUN_0047d650(0);
    clear(field_8ec, DAT_0073cd98);
    clear(field_e04, DAT_0073cd98);
    for (int i = 0; i < 16; i++) {
        clear(field_10c0[i], DAT_0073cd98);
        if (DAT_00767a6c[i])
            FUN_00468ee0(DAT_00767a6c[i]);
    }
    if (DAT_00a469c4) {
        DAT_00a469c4->FUN_006278e0(-1);
        set_window(DAT_00a469c4, (Class_0073b1bc *)DAT_0073cd98);
    }
}

// --- its functions' statics, ended ------------------------------------------

extern "C" LSClass_0074fc38 DAT_00a40260;   // two arrays of strings 0x6b37e0 fills: UTF-16,
extern "C" Class_0072b690 DAT_00a40278;     // and bytes

extern "C" void FUN_006b4a10()
{
    end(&DAT_00a40260);
}

extern "C" void FUN_006b4a60()
{
    end(&DAT_00a40278);
}
