// The interface (Class_00730f90, src/game.h), which shows one part of a
// player: what the part tells it of what it holds, passed on to the panel's
// pages and the dialog shown (src/window.h); the console's text; what's
// selected; the notices of diplomacy; and the settings and small functions
// around them. The commands it gives are in src/orders.cpp.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "keys.h"
#include "looks.h"
#include "lists.h"
#include "params.h"
#include "mission.h"
#include "view.h"
#include "pages.h"
#include "dialog.h"
#include "spans.h"

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_00745420;            // 3 and up: no game is shown
extern "C" int DAT_00759f2c;            // the tick
extern "C" unsigned DAT_00752078;       // bits: the panels shown

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" int __stdcall FUN_00657c20(const WCHAR *text, int a);    // the console's text shown
extern "C" int __stdcall FUN_006595b0(const char *text);
extern "C" void __stdcall FUN_005186e0(Type_006fe590 *text, int colour);    // in a colour,
extern "C" void __stdcall FUN_00518410(Type_006fe590 *text, int race);      // or a race's
extern "C" Class_0073b1bc *__stdcall FUN_0051a040(int a);   // a dialog made
extern "C" void __stdcall FUN_005271d0(int index, const Class_00732cc0 *record);

static inline int player_number(const Class_00733b90 *part)
{
    return part->field_1c;
}

// A string set to another (src/production.h's share) for a function's own
// static string, whose count is read again
// after it's written
static __forceinline void share_static(Type_006fe590 &to, const Type_006fe590 &from)
{
    Type_006fe590::Buffer *buffer = to.field_0;
    if (buffer) {
        buffer->field_0--;
        if (!*(volatile unsigned *)&buffer->field_0)
            FUN_0071e2bc(buffer);
    }
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

static __forceinline void share_static(LSType_00715ff0 &to, const LSType_00715ff0 &from)
{
    LSType_00715ff0::Buffer *buffer = to.field_0;
    if (buffer) {
        buffer->field_0--;
        if (!*(volatile unsigned *)&buffer->field_0)
            FUN_0071e2bc(buffer);
    }
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

// And to a text, or emptied without one
static __forceinline void set_text(Type_006fe590 &to, const char *text)
{
    if (text)
        to.assign(text);
    else {
        Type_006fe590 empty;
        empty.init();
        share(to, empty);
        empty.release();
    }
}

// --- its fields -------------------------------------------------------------

Class_00733b90 *Class_00730f90::FUN_0047e0a0()
{
    return field_8;
}

Type_00455890 *Class_00730f90::FUN_0047edc0()
{
    return &field_c[field_1c];
}

void Class_00730f90::FUN_0047f9e0(Class_00730aec *object)
{
    field_324 = 1;
    field_328 |= 1 << object->FUN_00477690()->FUN_004c82c0();
}

Class_00731024 *Class_00730f90::FUN_0048de70()
{
    return &field_240;
}

Class_0073a940 *Class_00730f90::FUN_0048e320()
{
    return field_2a4.FUN_004c82b0();
}

int Class_00730f90::FUN_0048e330(const Class_00732cc0 *record)
{
    Class_00733b90 *part = field_8;
    return FUN_005273f0(part->field_8->field_2c, record);
}

void Class_00730f90::FUN_0048e350(const Class_00732cc0 *record)
{
    FUN_005271d0(field_8->field_8->field_2c, record);
}

Class_00731034 *Class_00730f90::FUN_00490ce0()
{
    return &field_e8;
}

int Class_00730f90::FUN_00490cf0(Class_0073d150 *building)
{
    for (int i = 0; i < field_e8.field_8; i++)
        if (building == *&field_e8.field_4[i].field_0)
            return i;
    return -1;
}

int Class_00730f90::FUN_00490d20(int group, Type_00490760 *building)
{
    for (int i = 0; i < building->field_4.field_8; i++) {
        Type_00490d20 entry = building->field_4.field_4[i];
        if (group == entry.field_0)
            return i;
    }
    return -1;
}

int Class_00731024::FUN_00477e00(int command)
{
    for (int i = 0; i < field_8; i++)
        if (field_4[i].field_0 == command)
            return i;
    return -1;
}

int Class_00730f90::FUN_004834b0()
{
    return DAT_00759f2c - field_1fc;
}

int Class_00730f90::FUN_004834c0()
{
    return FUN_00481a20();
}

// --- the settings of what it shows ------------------------------------------

extern "C" int DAT_007456f8;
extern "C" int DAT_0076cbb0;            // one or the other, of these two
extern "C" int DAT_007456fc;
extern "C" int DAT_00745700;
extern "C" int DAT_0076cbb4;
extern "C" int DAT_00745704;
extern "C" int DAT_00745708;

extern "C" void __stdcall FUN_004911d0(int value)
{
    DAT_007456f8 = value;
}

extern "C" int FUN_004911e0()
{
    return DAT_007456f8;
}

// What the panel shows of the weather, the time and the console, unknown
static __forceinline void show_again()
{
    if (DAT_00745420 < 4 && DAT_00767a68) {
        DAT_00767a68->field_374 = 0x80000000;
        DAT_00767a68->field_378 = 0x80000000;
        DAT_00767a68->field_384 = 0xff;
        DAT_00767a68->field_385 = 0xff;
        LSType_00715ff0 empty;
        empty.init();
        share(DAT_00767a68->field_380, empty);
        empty.release();
    }
}

extern "C" void __stdcall FUN_004911f0(int value)
{
    DAT_0076cbb0 = value;
    if (value)
        DAT_007456fc = 0;
    show_again();
}

extern "C" int FUN_004912b0()
{
    return DAT_0076cbb0;
}

extern "C" void __stdcall FUN_004912c0(int value)
{
    DAT_007456fc = value;
    if (value)
        DAT_0076cbb0 = 0;
    show_again();
}

extern "C" int FUN_00491380()
{
    return DAT_007456fc;
}

extern "C" void __stdcall FUN_00491390(int value)
{
    DAT_00745700 = value;
}

extern "C" int FUN_004913a0()
{
    return DAT_00745700;
}

extern "C" void __stdcall FUN_004913b0(int value)
{
    DAT_0076cbb4 = value;
}

extern "C" int FUN_004913c0()
{
    return DAT_0076cbb4;
}

extern "C" void __stdcall FUN_004913d0(int value)
{
    DAT_00745704 = value;
}

extern "C" int FUN_004913e0()
{
    return DAT_00745704;
}

extern "C" void __stdcall FUN_004913f0(int value)
{
    DAT_00745708 = value;
}

extern "C" int FUN_00491400()
{
    return DAT_00745708;
}

// Whether a game of several machines is paused
static __forceinline int stopped()
{
    if (FUN_0040b030() && DAT_00a3ea10 & 4)
        return 1;
    return 0;
}

extern "C" int FUN_004902e0()
{
    return stopped();
}

// --- what the part shown tells it -------------------------------------------

// The dialog shown while it's open, if it's of a kind

void Class_00730f90::FUN_004892c0(Class_0072c744 *building)
{
    if (field_34c)
        field_34c->FUN_004eefd0();
    if (OPEN() && DIALOG(10))
        ((Class_00734658 *)field_33c)->FUN_004f9c60(building);
}

void Class_00730f90::FUN_00489490(Class_0073d150 *object)
{
    if (OPEN() && DIALOG(10))
        ((Class_00734658 *)field_33c)->FUN_004f9be0(object);
}

void Class_00730f90::FUN_004894d0(Class_0073d150 *object)
{
    if (OPEN() && DIALOG(10))
        ((Class_00734658 *)field_33c)->FUN_004f9c20(object);
}

void Class_00730f90::FUN_00489510(Class_0072c744 *building, int a)
{
    if (building->field_fc == 1 || building->field_fc == 3) {
        if (field_32c >= 0) {
            if (!a)
                field_330 = 0;
        } else {
            field_330 = a;
            field_32c = 0;
        }
    }
}

void Class_00730f90::FUN_00489560()
{
    field_2dc.FUN_004b89b0();
}

void Class_00730f90::FUN_00489570(Class_00733594 *unit)
{
    if (field_350)
        field_350->FUN_004f00c0();
    FUN_00489e10(0);
    FUN_00480330(0);
    if (unit)
        FUN_0047fed0(unit, 0, field_1c);
    FUN_00489f80(1, 0, 0);
}

void Class_00730f90::FUN_004895c0(Class_0073d150 *unit)
{
    if (field_350)
        field_350->FUN_004f00c0();
}

void Class_00730f90::FUN_004897c0(Class_0072b6fc *vehicle, int kind, int a)
{
    if (vehicle && vehicle->FUN_00477690()->FUN_004c82c0() == field_1c && field_354)
        field_354->FUN_004f18e0(vehicle);
    if (kind == 1 && vehicle && a)
        FUN_004907c0(vehicle, (Class_0072c744 *)a);
}

void Class_00730f90::FUN_00489820(Class_0072b6fc *vehicle)
{
    if (field_354)
        field_354->FUN_004f1ae0(vehicle);
}

// A file of the kind 0x1701 found by a name: its number, or 0
extern "C" __int64 __cdecl FUN_00466910(int kind, const char *directory, const char *name);
extern "C" int __stdcall FUN_00553de0(const Type_006fe590 *name);
class Type_00789d50;
extern "C" Type_00789d50 DAT_00789d50;
extern "C" void __stdcall FUN_00679930(Type_00789d50 *queue, int a);

static __forceinline void tell(const Type_006fe590 &name)
{
    if (FUN_00466910(0x1701, DAT_00759e7c, name.field_0->field_c))
        FUN_00679930(&DAT_00789d50, FUN_00553de0(&name));
}

void Class_00730f90::FUN_00489840(int item, int a)
{
    if (field_348)
        field_348->FUN_004ee0f0();
    if (DAT_00a3d258)
        DAT_00a3d258->FUN_004f3560(item);
    if (!a) {
        const char *text = DAT_00767ac0.field_18.field_4[item].field_20;
        if (text) {
            Type_006fe590 name;
            name.make(text);
            tell(name);
            name.release();
        }
    }
    field_2a4.FUN_00527a80(item);
    if (OPEN()) {
        if (DIALOG(10))
            ((Class_00734658 *)field_33c)->FUN_004fa240(item);
        else if (DIALOG(14))
            ((Class_00734a04 *)field_33c)->FUN_00516810(item);
    }
}

void Class_00730f90::FUN_00489990(const Type_006fe590 &text)
{
    tell(text);
}

void Class_00730f90::FUN_004899d0(int id, int other, BYTE change)
{
    if (DAT_00a3d258)
        DAT_00a3d258->FUN_004f34c0(id, other, change);
    if (OPEN() && DIALOG(10))
        ((Class_00734658 *)field_33c)->FUN_004f9da0(id, other, change);
}

void Class_00730f90::FUN_00489a40(int id)
{
    if (DAT_00a3d258)
        DAT_00a3d258->FUN_004f3510(id);
    if (OPEN() && DIALOG(10))
        ((Class_00734658 *)field_33c)->FUN_004f9d80(id);
}

// Something of an object changed: 1 and 2 a building's
void Class_00730f90::FUN_00489aa0(Class_0072b6fc *unit, int a)
{
    if (field_344)
        field_344->FUN_004da730(unit, a);
    if (field_34c && (unit->FUN_00404110() & 0x10101) == 0x10101
        && ((BYTE)a == 1 || (BYTE)a == 2))
        field_34c->FUN_004eefd0();
    if (OPEN() && DIALOG(10) && ((Class_00734658 *)field_33c)->FUN_004f83c0()
        && (unit->FUN_00404110() & 0x10101) == 0x10101)
        ((Class_00734658 *)field_33c)->FUN_004f9c80(unit, a);
}

void Class_00730f90::FUN_00489b50()
{
    if (OPEN()) {
        if (DIALOG(12))
            ((Class_00734818 *)field_33c)->FUN_0050c830();
        else if (DIALOG(14))
            ((Class_00734a04 *)field_33c)->FUN_005168a0();
    }
}

void Class_00730f90::FUN_00489ba0(int entry, int enabled)
{
    if (field_348)
        field_348->FUN_004ee0f0();
    if (DAT_00a3d258)
        DAT_00a3d258->FUN_004f3570(entry, enabled);
}

// --- the console's text -----------------------------------------------------

// The window at +0x334 closed and what it was for let go of, inline
__forceinline void Class_00730f90::close_window()
{
    if (field_394 > 0) {
        field_394 = 0;
        clear_window(field_320);
        if (field_388 && field_388->FUN_00546c50_s3())
            field_388->FUN_0063aa60();
        clear_window(field_388);
    }
}

void Class_00730f90::FUN_00483400()
{
    close_window();
}

// A mission ends: the dialog 0x51a040 makes is shown in place of any other
void Class_00730f90::FUN_0048e370()
{
    if (field_33c && field_33c->FUN_00546c50_s3())
        field_33c->FUN_00546c50();
    close_window();
    set_window(field_33c, FUN_0051a040(1));
}

// Its text is UTF-16 in Lost Souls: the cast goes when the players' names are too
static __forceinline void colour_text(LSType_00715ff0 *text, int colour)
{
    FUN_005186e0((Type_006fe590 *)text, colour);
}

STATIC_TEXT(DAT_0076c0f4, FUN_0048e660)
STATIC_TEXT(DAT_0076c0ec, FUN_0048e810)
STATIC_TEXT(DAT_0076c0e4, FUN_0048e960)
STATIC_TEXT(DAT_0076c0dc, FUN_0048ea20)
extern "C" BYTE DAT_0076c0f8;
extern "C" BYTE DAT_0076c0f0;
extern "C" BYTE DAT_0076c0e8;
extern "C" BYTE DAT_0076c0e0;

void Class_00730f90::FUN_0048e460(Class_0073a940 *level, const WCHAR *text)
{
    int index = level_index(level);
    START_STATIC(DAT_0076c0f4, DAT_0076c0f8, 1, FUN_0048e660)
    share_static(DAT_0076c0f4, field_2cc[index]);
    if (!text) {
        LSType_00715ff0 empty;
        empty.init();
        share(field_2cc[index], empty);
        empty.release();
    } else
        field_2cc[index].assign(text);
    if (!same(field_2cc[index], DAT_0076c0f4.field_0->field_c) && level == field_8->FUN_004c82b0()
        && !FUN_0040b030()) {
        share(field_380, field_2cc[index]);
        FUN_00657c20(field_380.field_0->field_c, 1);
    }
}

void Class_00730f90::FUN_0048e690(Class_0073a940 *level, const LSType_00715ff0 &text)
{
    int index = level_index(level);
    START_STATIC(DAT_0076c0ec, DAT_0076c0f0, 1, FUN_0048e810)
    share_static(DAT_0076c0ec, field_2cc[index]);
    share(field_2cc[index], text);
    if (!same(field_2cc[index], DAT_0076c0ec.field_0->field_c) && level == field_8->FUN_004c82b0()
        && !FUN_0040b030()) {
        share(field_380, field_2cc[index]);
        FUN_00657c20(field_380.field_0->field_c, 1);
    }
}

void Class_00730f90::FUN_0048e840(Class_0073a940 *level, int colour, const WCHAR *text)
{
    START_STATIC(DAT_0076c0e4, DAT_0076c0e8, 1, FUN_0048e960)
    if (text)
        DAT_0076c0e4.assign(text);
    else {
        LSType_00715ff0 empty;
        empty.init();
        share_static(DAT_0076c0e4, empty);
        empty.release();
    }
    colour_text(&DAT_0076c0e4, colour);
    FUN_0048e690(level, DAT_0076c0e4);
}

void Class_00730f90::FUN_0048e990(Class_0073a940 *level, int colour, const LSType_00715ff0 &text)
{
    START_STATIC(DAT_0076c0dc, DAT_0076c0e0, 1, FUN_0048ea20)
    share_static(DAT_0076c0dc, text);
    colour_text(&DAT_0076c0dc, colour);
    FUN_0048e690(level, DAT_0076c0dc);
}

// --- the time, the money, the pause -----------------------------------------

STATIC_STRING(DAT_0076c0a0, FUN_0048f330)
STATIC_STRING(DAT_0076c09c, FUN_0048f300)
STATIC_STRING(DAT_0076c094, FUN_0048f4a0)
STATIC_TEXT(DAT_0076c08c, FUN_0048f760)
extern "C" BYTE DAT_0076c0a4;
extern "C" BYTE DAT_0076c098;
extern "C" BYTE DAT_0076c090;

// Before noon and after, by the language table's formats
void Class_00730f90::FUN_0048f220(int hour, int minute, Type_006fe590 *out)
{
    START_STATIC(DAT_0076c0a0, DAT_0076c0a4, 1, FUN_0048f330)
    START_STATIC(DAT_0076c09c, DAT_0076c0a4, 2, FUN_0048f300)
    if (!DAT_0076c0a0.field_0->field_8) {
        DAT_00757544(&DAT_0076c0a0, "translateClockTimeAM");
        DAT_00757544(&DAT_0076c09c, "translateClockTimePM");
    }
    if (hour >= 12) {
        if (hour > 12)
            hour -= 12;
        FUN_00408c50(out, DAT_0076c09c.field_0->field_c, hour, minute);
    } else
        FUN_00408c50(out, DAT_0076c0a0.field_0->field_c, hour, minute);
}

void Class_00730f90::FUN_0048f360()
{
    field_36c = -1;
    field_370 = -1;
}

void Class_00730f90::FUN_0048f370()
{
    if (DAT_00745420 != 3 && child(DAT_00a3d254, 0x2110) && child(DAT_00a3d254, 0x2111)) {
        START_STATIC(DAT_0076c094, DAT_0076c098, 1, FUN_0048f4a0)
        field_36c = field_8->field_48;
        FUN_00408c50(&DAT_0076c094, "%d", field_36c);
        ((Class_0073badc *)child(DAT_00a3d254, 0x2110))->FUN_0062b8c0(&DAT_0076c094);
        field_370 = field_8->FUN_004ce120();
        FUN_00408c50(&DAT_0076c094, "%d", field_370);
        ((Class_0073badc *)child(DAT_00a3d254, 0x2111))->FUN_0062b8c0(&DAT_0076c094);
    }
}

void Class_00730f90::FUN_0048f4d0(int resumed)
{
    if (resumed) {
        field_3b0 = 0;
        FUN_0048f560(0, 0);
    }
    if (OPEN()) {
        if (DIALOG(10))
            ((Class_00734658 *)field_33c)->FUN_004f8f40();
        else if (DIALOG(12))
            ((Class_00734818 *)field_33c)->FUN_0050c6b0();
        else if (DIALOG(14))
            ((Class_00734a04 *)field_33c)->FUN_00513cb0();
    }
}

void Class_00730f90::FUN_0048f560(int paused, int a)
{
    if (!child(DAT_00a3d224, 0x2112))
        return;
    if (paused) {
        START_STATIC(DAT_0076c08c, DAT_0076c090, 1, FUN_0048f760)
        if (DAT_0076c08c.field_0->field_8 == 0)
            look_up_text(&DAT_0076c08c, "translatePauseMode");
        LSType_00715ff0 text;
        text.field_0 = DAT_0076c08c.field_0;
        text.field_0->field_0++;
        int bits = DAT_00a3ea10;
        if (bits & 4 && (~bits & 1 || field_3b0 || a)) {
            text.assign(L"<l4>");
            text.append(DAT_0076c08c.field_0->field_c);
        }
        FUN_00657c20(text.field_0->field_c, 1);
        text.release();
    } else {
        share(field_380, field_2cc[field_1c]);
        FUN_00657c20(field_380.field_0->field_c, 1);
    }
}

void Class_00730f90::FUN_00494900(int a)
{
    if (FUN_0040b030())
        FUN_0048f560(1, a);
}

// --- what's selected --------------------------------------------------------

int Class_00730f90::FUN_0047fe00(Class_0073d150 *object)
{
    FUN_00489e10(0);
    FUN_00480330(0);
    int selected;
    if (!object)
        selected = 1;
    else
        selected = FUN_0047fed0((Class_0072b6fc *)object, 1, field_1c);
    FUN_00489f80(1, 0, 0);
    return selected;
}

int Class_00730f90::FUN_0047fe50(Class_0073d150 *object)
{
    FUN_00489e10(0);
    int selected = FUN_0047fed0((Class_0072b6fc *)object, 1, field_1c);
    FUN_00489f80(1, 0, 0);
    return selected;
}

int Class_00730f90::FUN_0047fe90(Class_0073d150 *object, int a)
{
    FUN_00480330(0);
    if (!object)
        return 1;
    return FUN_0047fed0((Class_0072b6fc *)object, a, field_1c);
}

// --- the panel's tabs -------------------------------------------------------

// The tabs of the panel's pages, or 0 without the panel
static __forceinline Class_0073b520 *tabs()
{
    return (Class_0073b520 *)child(DAT_00a3d25c, 0x210d);
}

void Class_00730f90::FUN_00486e40()
{
    if (DAT_00752078 & 0x10 && DAT_00a3d25c && DAT_00a3d25c->FUN_0062a140(0x210d)
        && tabs()->field_90 != -1) {
        if (tabs()->current()->FUN_00404110() == 1)
            ((Class_00733ce4 *)tabs()->current())->FUN_004e64d0();
        else
            ((Class_00733da8 *)tabs()->current())->FUN_004e64d0();
    }
}

void Class_00730f90::FUN_00486f30()
{
    if (DAT_00752078 & 0x20 && DAT_00a3d258 && DAT_00a3d258->field_94
        && DAT_00a3d258->field_94->field_90 != -1)
        ((Class_00733da8 *)DAT_00a3d258->field_94->current())->FUN_004e64d0();
}

// The items of the page shown by the panel (its bit of DAT_00752078 0x10) or
// by the window (0x20) moved
static __forceinline Class_00733ce4 *shown_page()
{
    return (Class_00733ce4 *)tabs()->current();
}

#define MOVE_ITEMS(in_panel, move_commands, move_items)                         \
    if (in_panel) {                                                             \
        if (DAT_00752078 & 0x10 && DAT_00a3d25c && DAT_00a3d25c->FUN_0062a140(0x210d) \
            && tabs()->field_90 != -1) {                                        \
            if (shown_page()->FUN_00404110() == 1) {                            \
                Class_00733ce4 *page = shown_page();                            \
                if (page->field_1d8 && page->field_1dc)                         \
                    shown_page()->move_commands();                              \
            } else {                                                            \
                ((Class_00733da8 *)tabs()->current())->move_items(0);           \
            }                                                                   \
        }                                                                       \
    } else if (DAT_00752078 & 0x20 && DAT_00a3d258 && DAT_00a3d258->field_94    \
               && DAT_00a3d258->field_94->field_90 != -1) {                     \
        ((Class_00733da8 *)DAT_00a3d258->field_94->current())->move_items(0);   \
    }

// The forms 0 and 1 of DAT_00752078 have the panel move by the first two and
// the window by the others; in the forms 2 and 3 it's the other way round
extern "C" void FUN_00487250()
{
    MOVE_ITEMS((DAT_00752078 & 3) == 0 || (DAT_00752078 & 3) == 1, FUN_004e3c90, FUN_004e6930)
}

extern "C" void FUN_004873d0()
{
    MOVE_ITEMS((DAT_00752078 & 3) == 0 || (DAT_00752078 & 3) == 1, FUN_004e3d80, FUN_004e6a60)
}

extern "C" void LS_00488190()
{
    MOVE_ITEMS((DAT_00752078 & 3) == 2 || (DAT_00752078 & 3) == 3, FUN_004e3c90, FUN_004e6930)
}

extern "C" void LS_00488330()
{
    MOVE_ITEMS((DAT_00752078 & 3) == 2 || (DAT_00752078 & 3) == 3, FUN_004e3d80, FUN_004e6a60)
}

void Class_00730f90::FUN_0048ba50()
{
    if (field_344 && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[0]);
}

void Class_00730f90::FUN_0048ba70(int tab)
{
    if (tabs()->field_90 != -1 && tabs()->field_90 != tab) {
        if (tabs()->current()->FUN_00404110() == 1)
            ((Class_00733ce4 *)tabs()->current())->FUN_004e3240(1, 0);
        else
            ((Class_00733da8 *)tabs()->current())->FUN_004e6260(1, 0);
        if (tabs()->field_68.get(tab)) {
            if (tabs()->field_68.get(tab)->FUN_00404110() == 1)
                ((Class_00733ce4 *)tabs()->field_68.get(tab))->FUN_004e3240(0, 1);
            else
                ((Class_00733da8 *)tabs()->field_68.get(tab))->FUN_004e6260(0, 1);
        }
    }
    field_290 = tab;
    tabs()->FUN_00639e80(tab);
}

// --- the part shown ---------------------------------------------------------

static __forceinline Class_00733b90 *part_in(Class_00730a1c *player, int level)
{
    return player->FUN_0046ded0(level);
}

void Class_00730f90::FUN_0047d950(Class_0073a940 *level)
{
    if (!field_8 && level)
        FUN_0047d650(part_in(DAT_00767a6c[0], level_index(level)));
}

// Another part shown: what's kept for the race and the level is made again,
// and a dialog that's of the old one's closed
void Class_00730f90::FUN_0047d650(Class_00733b90 *part)
{
    if (field_8) {
        FUN_00489e10(1);
        field_8->FUN_004c8230(0);
    }
    field_8 = part;
    if (!part)
        return;
    part->FUN_004c8230(this);
    if (!field_2a4.field_4)
        field_2a4.FUN_00526ec0(field_8->field_8->field_2c, 1);
    field_2dc.FUN_004b8830(field_8->field_8->field_2c);
    int shown = 0;
    if (!field_3c.field_20) {
        shown = 1;
        field_3c.FUN_00538b30(field_8);
    }
    if (field_8->FUN_004c82b0()) {
        int level = field_8->FUN_004c82c0();
        if (level != -1) {
            field_1c = level;
            if (!shown) {
                shown = 1;
                field_3c.FUN_00538b30(field_8);
            }
            FUN_00489f80(1, 1, 0);
            if (child(DAT_00a3d224, 0x2112) && !FUN_0040b030()) {
                share(field_380, field_2cc[level]);
                FUN_00657c20(field_380.field_0->field_c, 1);
            }
        }
    } else
        field_1c = 0;
    if (!shown)
        field_3c.FUN_00538b30(field_8);
    if (field_348)
        field_348->FUN_004ee0f0();
    if (field_34c)
        field_34c->FUN_004eefd0();
    if (field_350)
        field_350->FUN_004f00c0();
    if (field_354)
        field_354->FUN_004f0ea0();
    if (field_33c) {
        if (field_33c->FUN_00546c50_s3()) {
            if (DIALOG(16) || DIALOG(17) || DIALOG(20) || DIALOG(22)
                || DIALOG(10) && ((Class_00734658 *)field_33c)->FUN_004f83b0()
                || DIALOG(12) || DIALOG(14) || DIALOG(20)
                || DIALOG(18) && ((Class_00734c84 *)field_33c)->FUN_0062f4c0() == 1)
                return;
            field_33c->FUN_006278e0(-1);
            clear_window(field_33c);
        } else
            clear_window(field_33c);
    }
}

// Whether a list has a live element; if not, it's given back
static __forceinline int any(Type_00455890 *slot)
{
    int i = -1;
    if (!slot->field_0)
        return 0;
    if (!slot->FUN_00455890(&i) && slot->field_0) {
        slot->field_0->FUN_00416340(1);
        slot->field_0 = 0;
    }
    if (!slot->field_0)
        return 0;
    return 1;
}

// Whether what's selected takes the player's orders: its first live object
// is the player's, and of one of two kinds
int Class_00730f90::FUN_0047f640()
{
    if (any(&field_c[field_1c])) {
        int i = -1;
        List<Inline>::next_live(field_c[field_1c].field_0, i);
        Class_00730aec *object = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
        if (object->FUN_00477690()
            && bit_of(object->FUN_00477690()) == bit_of(field_8)
            && ((object->FUN_00404110() & 0xc00101) == 0xc00101
                || (object->FUN_00404110() & 0x20101) == 0x20101))
            return 1;
    }
    return 0;
}

void Class_00730f90::FUN_00489310(Class_0072c744 *building)
{
    if (field_34c)
        field_34c->FUN_004eefd0();
    if (OPEN() && DIALOG(10))
        ((Class_00734658 *)field_33c)->FUN_004f95f0(building, 0);
    if (building && building->FUN_0042ea00()) {
        for (int i = 0; i < field_e8.field_8; i++)
            if (building == *&field_e8.field_4[i].field_0) {
                if (i != -1)
                    field_e8.remove_at(i);
                return;
            }
    }
}

// --- the keys ---------------------------------------------------------------

// Whether the key a command's key is held with is down: with none, that no
// such key is
static __forceinline int held(int key)
{
    return key ? DAT_00a3d420[key] & 0x80 : !FUN_00459290();
}

// Whether a key is a command's, by its place: one that's for games with one
// level or for those with more (bits 5 and 4)
extern "C" int __stdcall FUN_00483c00(int place, int key)
{
    int more = 0;
    int levels = 0;
    int i;
    for (i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            levels++;
    if (levels > 1 || DAT_009d0944) {
        more = 1;
    } else {
        for (i = 1; i < 4; i++)
            if (DAT_00767aac[i]) {
                more = 1;
                break;
            }
    }
    if (DAT_0075eb70[place].field_4 == key && DAT_007422a8[place].field_4 & (more ? 0x10 : 0x20)
        && (DAT_007422a8[place].field_4 & 8 || held(DAT_0075eb70[place].field_8)))
        return 1;
    return 0;
}

// Whether a command's key is down, by its number
extern "C" BYTE __stdcall LS_004849b0(int number)
{
    if (!DAT_00a3d2c4 && DAT_00745420 < 4 && DAT_0075e3c8[number] != -1
        && DAT_0075eb70[DAT_0075e3c8[number]].field_4)
        return DAT_00a3d420[DAT_0075eb70[DAT_0075e3c8[number]].field_4] >> 7;
    return 0;
}

// Whether command 216's key is held
extern "C" int FUN_00483c70()
{
    int place = DAT_0075e3c8[216];
    if (place != -1 && DAT_00a3d420[DAT_0075eb70[place].field_4] & 0x80
        && held(DAT_0075eb70[place].field_8))
        return 1;
    return 0;
}

int Class_00730f90::FUN_00483a40(int key, int *paused)
{
    *paused = 0;
    if (DAT_0075e3c8[138] != -1 && FUN_00483c00(DAT_0075e3c8[138], key)) {
        FUN_00484c40();
        return 1;
    }
    if (DAT_0075e3c8[139] != -1 && FUN_00483c00(DAT_0075e3c8[139], key)) {
        FUN_00484e20(0);
        return 1;
    }
    if (DAT_0075e3c8[140] != -1 && FUN_00483c00(DAT_0075e3c8[140], key)) {
        FUN_00485360();
        return 1;
    }
    if (DAT_0075e3c8[154] != -1 && FUN_00483c00(DAT_0075e3c8[154], key) && !(DAT_00a3ea10 & 4)) {
        FUN_00486110();
        *paused = 1;
        return 1;
    }
    return 0;
}

int Class_00730f90::FUN_00483980(unsigned key, BYTE state)
{
    if (state & 0x80)
        return 0;
    key &= 0xff;
    if (key == 1) {
        FUN_00487ac0();
        return 1;
    }
    if (FUN_0040b030() && DAT_00a3ea10 & 4
        && !(DAT_0075e3c8[154] != -1 && FUN_00483c00(DAT_0075e3c8[154], key)))
        return 1;
    return FUN_00483d00(key, 1);
}

int Class_00730f90::FUN_00483cc0(BYTE key)
{
    if (!stopped())
        return FUN_00483d00(key, 0);
    return 1;
}

int Class_00730f90::FUN_00483d00(int key, int pressed)
{
    for (int i = 0; i < 170; i++) {
        if (FUN_00483c00(i, key)
            && (pressed ? DAT_007422a8[i].field_4 & 1 : DAT_007422a8[i].field_4 & 2)) {
            int command = DAT_007422a8[i].field_0;
            if (command >= 122 && command <= 241) {
                FUN_00483e00(DAT_007422a8[i].field_0, pressed, 1);
                return 1;
            }
            int button = field_240.FUN_00477e00(command);
            if (button != -1 && field_240.field_4[button].field_10) {
                if (field_344)
                    field_344->FUN_004e3360(button);
                return 1;
            }
        }
    }
    return 0;
}

// --- the mouse --------------------------------------------------------------

int Class_00730f90::FUN_00487c60(const Type_004127b0 *position, BYTE keys)
{
    FUN_004891f0(keys);
    return 1;
}

int Class_00730f90::FUN_00488410(int a, int b)
{
    field_23c = 1;
    return 1;
}

int Class_00730f90::FUN_00488420(int a, int b)
{
    return 1;
}

int Class_00730f90::FUN_00488430(int a, int b)
{
    if (field_23c) {
        field_23c = 0;
        FUN_00487ac0();
    }
    return 1;
}

// Whether the current view shows the surface
static __forceinline int view_surface()
{
    Class_0073c828 *view = current_view();
    if (view)
        return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_84 == 0;
    return 0;
}

// The cursor for what an order would do on the tile the mouse is over
void Class_00730f90::FUN_004891f0(int keys)
{
    if (field_204 == 4) {
        int x = DAT_009dcd8c;
        int y = DAT_009dcd90;
        RECT edges = field_8->FUN_004c82b0()->field_8;
        if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
            int cursor = field_3c.FUN_00539a20(x, y, !view_surface(), keys, 0, -1);
            if (cursor != field_20c) {
                field_20c = cursor;
                FUN_004834c0();
            }
        }
    }
}

// The rectangle the mouse drags, by its corners
extern "C" int DAT_007518f8;            // x,
extern "C" int DAT_007518fc;
extern "C" int DAT_00751900;            // and y
extern "C" int DAT_00751904;

void Class_00730f90::FUN_00481360(RECT *out)
{
    int x1 = DAT_007518f8;
    int x2 = DAT_007518fc;
    int y1 = DAT_00751900;
    int y2 = DAT_00751904;
    if (x1 < field_8->FUN_004c82b0()->field_8.left)
        x1 = field_8->FUN_004c82b0()->field_8.left;
    if (x1 >= field_8->FUN_004c82b0()->field_8.right)
        x1 = field_8->FUN_004c82b0()->field_8.right - 1;
    if (x2 < field_8->FUN_004c82b0()->field_8.left)
        x2 = field_8->FUN_004c82b0()->field_8.left;
    if (x2 >= field_8->FUN_004c82b0()->field_8.right)
        x2 = field_8->FUN_004c82b0()->field_8.right - 1;
    if (y1 < field_8->FUN_004c82b0()->field_8.top)
        y1 = field_8->FUN_004c82b0()->field_8.top;
    if (y1 >= field_8->FUN_004c82b0()->field_8.bottom)
        y1 = field_8->FUN_004c82b0()->field_8.bottom - 1;
    if (y2 < field_8->FUN_004c82b0()->field_8.top)
        y2 = field_8->FUN_004c82b0()->field_8.top;
    if (y2 >= field_8->FUN_004c82b0()->field_8.bottom)
        y2 = field_8->FUN_004c82b0()->field_8.bottom - 1;
    if (x1 < x2) {
        out->left = x1;
        out->right = x2;
    } else {
        out->left = x2;
        out->right = x1;
    }
    if (y1 < y2) {
        out->top = y1;
        out->bottom = y2;
    } else {
        out->top = y2;
        out->bottom = y1;
    }
}

void Class_00730f90::FUN_004814b0(RECT *out)
{
    FUN_00481360(out);
    out->left >>= 2;
    out->right >>= 2;
    out->top >>= 2;
    out->bottom >>= 2;
}

// 256 points of a shape, -1 for none, by fours: each four's least x and
// greatest y, in the grid's cells
extern "C" void __stdcall FUN_004812f0(const Type_004812f0 *points, Type_004812f0 *out)
{
    memset(out, 0xff, 64 * sizeof *out);
    for (int i = 0; i < 256; i++)
        if (points[i].field_0 != -1) {
            int cell = i >> 2;
            int x = points[i].field_0 >> 2;
            int y = points[i].field_4 >> 2;
            if (out[cell].field_0 == -1) {
                out[cell].field_0 = x;
                out[cell].field_4 = y;
            } else {
                if (x < out[cell].field_0)
                    out[cell].field_0 = x;
                if (y > out[cell].field_4)
                    out[cell].field_4 = y;
            }
        }
}

extern "C" int __stdcall FUN_00481960(int x, int y)
{
    return corners(x, y);
}

// Whether any tile of a cell has them
extern "C" int __stdcall FUN_004819a0(int x, int y)
{
    int left = x * 4;
    int right = left + 3;
    int top = y * 4;
    int bottom = top + 3;
    for (int j = top; j <= bottom; j++)
        for (int i = left; i <= right; i++)
            if (corners(i, j))
                return 1;
    return 0;
}

// --- the notices of diplomacy -----------------------------------------------

STATIC_STRING(DAT_0076c084, FUN_00490090)
STATIC_STRING(DAT_0076c074, FUN_0048ffd0)
STATIC_STRING(DAT_0076c070, FUN_0048ffa0)
STATIC_STRING(DAT_0076c06c, FUN_0048ff70)
STATIC_STRING(DAT_0076c068, FUN_0048ff40)
STATIC_STRING(DAT_0076c060, FUN_0048ff10)
STATIC_STRING(DAT_0076c080, FUN_00490060)
STATIC_STRING(DAT_0076c07c, FUN_00490030)
STATIC_STRING(DAT_0076c078, FUN_00490000)
extern "C" BYTE DAT_0076c088;
extern "C" BYTE DAT_0076c064;

#define NOTICE(string, guard, bit, destroyed, key)                              \
    START_STATIC(string, guard, bit, destroyed)                                 \
    if (!string.field_0->field_8)                                               \
        DAT_00757544(&string, key);

// Whether a player's part in level 0 has an AI that isn't on (feature 0)
static __forceinline int idle(int number)
{
    return DAT_00767a6c[number]->FUN_0046ded0(0)
        && DAT_00767a6c[number]->FUN_0046ded0(0)->FUN_004c8ff0()
        && !(DAT_00767a6c[number]->FUN_0046ded0(0)->FUN_004c8ff0()->field_1c4 & 1);
}

// Only in a skirmish: one level, and no script of its own
void Class_00730f90::FUN_0048f790(int number, int other, int change)
{
    Type_006fe590 text;
    text.init();
    Type_006fe590 name;
    name.init();
    int mission = 0;
    Type_006fe590 other_name;
    other_name.init();
    int own = player_number(field_8);
    if (DAT_00767a6c[number] && DAT_00767a6c[other]) {
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (DAT_00767aac[i])
                levels++;
        if (levels > 1)
            goto done;
        for (int j = 1; j < 4; j++)
            if (DAT_00767aac[j]) {
                mission = 1;
                break;
            }
        if (DAT_009d0944 || mission
            || DAT_00767a6c[number]->field_4c == 2 && DAT_00767a6c[other]->field_4c == 2
            || number != own && other != own || idle(number) || idle(other))
            goto done;
        DAT_00767a6c[number]->FUN_0046de40((LSType_00715ff0 *)&name);
        FUN_00518410(&name, DAT_00767a6c[number]->field_2c);
        FUN_005186e0(&name, DAT_00767a6c[number]->field_38);
        DAT_00767a6c[other]->FUN_0046de40((LSType_00715ff0 *)&other_name);
        FUN_00518410(&other_name, DAT_00767a6c[other]->field_2c);
        FUN_005186e0(&other_name, DAT_00767a6c[other]->field_38);
        switch (change) {
        case 0:
            if (own == number) {
                if (OPEN() && DIALOG(16))
                    break;
                NOTICE(DAT_0076c084, DAT_0076c088, 1, FUN_00490090,
                       "translateDialogPlayerBecomeAlly")
                FUN_00408c50(&text, DAT_0076c084.field_0->field_c, other_name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            } else if (own == other) {
                NOTICE(DAT_0076c080, DAT_0076c088, 2, FUN_00490060,
                       "translateDialogPlayerBecomeAlly")
                FUN_00408c50(&text, DAT_0076c080.field_0->field_c, name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            } else {
                NOTICE(DAT_0076c07c, DAT_0076c088, 4, FUN_00490030,
                       "translateDialog2PlayersAllies")
                FUN_00408c50(&text, DAT_0076c07c.field_0->field_c, name.field_0->field_c,
                             other_name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            }
            break;
        case 1:
            if (own == number)
                break;
            if (own == other) {
                NOTICE(DAT_0076c078, DAT_0076c088, 8, FUN_00490000,
                       "translateDialogPlayerBecomeNeutral")
                FUN_00408c50(&text, DAT_0076c078.field_0->field_c, name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            } else {
                NOTICE(DAT_0076c074, DAT_0076c088, 0x10, FUN_0048ffd0,
                       "translateDialog2PlayersNeutral")
                FUN_00408c50(&text, DAT_0076c074.field_0->field_c, name.field_0->field_c,
                             other_name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            }
            break;
        case 2:
            if (own == number)
                break;
            if (own == other) {
                NOTICE(DAT_0076c070, DAT_0076c088, 0x20, FUN_0048ffa0,
                       "translateDialogPlayerBecomeEnemy")
                FUN_00408c50(&text, DAT_0076c070.field_0->field_c, name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            } else {
                NOTICE(DAT_0076c06c, DAT_0076c088, 0x40, FUN_0048ff70,
                       "translateDialog2PlayersEnemies")
                FUN_00408c50(&text, DAT_0076c06c.field_0->field_c, name.field_0->field_c,
                             other_name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            }
            break;
        case 3:
            if (own == other) {
                NOTICE(DAT_0076c068, DAT_0076c088, 0x80, FUN_0048ff40,
                       "translateDialogAllianceRequest")
                FUN_00408c50(&text, DAT_0076c068.field_0->field_c, name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            }
            break;
        case 4:
            if (own == number) {
                NOTICE(DAT_0076c060, DAT_0076c064, 1, FUN_0048ff10,
                       "translateDialogAllianceRejected")
                FUN_00408c50(&text, DAT_0076c060.field_0->field_c, other_name.field_0->field_c);
                FUN_006595b0(text.field_0->field_c);
            }
            break;
        }
    }
done:
    other_name.release();
    other_name.field_0 = 0;
    name.release();
    name.field_0 = 0;
    text.release();
}

// --- the end of a mission ---------------------------------------------------

STATIC_STRING(DAT_0076c058, FUN_004902b0)
STATIC_STRING(DAT_0076c054, FUN_00490280)
STATIC_STRING(DAT_0076c050, FUN_00490250)
extern "C" BYTE DAT_0076c05c;

// The same as share, the count reached through the string shared
static __forceinline void share_from(Type_006fe590 &to, const Type_006fe590 &from)
{
    to.release();
    to.field_0 = from.field_0;
    from.field_0->field_0++;
}

// What's asked before a mission is left: with the money the player's part in
// the base has to send, and whether anyone there can take it
void Class_00730f90::FUN_004900c0(Type_006fe590 *out)
{
    Class_00733b90 *base = field_8->field_8->FUN_0046ded0(0);
    START_STATIC(DAT_0076c058, DAT_0076c05c, 1, FUN_004902b0)
    START_STATIC(DAT_0076c054, DAT_0076c05c, 2, FUN_00490280)
    START_STATIC(DAT_0076c050, DAT_0076c05c, 4, FUN_00490250)
    if (!DAT_0076c058.field_0->field_8) {
        DAT_00757544(&DAT_0076c058, "translateEndMissionQuestion");
        DAT_00757544(&DAT_0076c054, "translateEndMissionQuestionGoodResources");
        DAT_00757544(&DAT_0076c050, "translateEndMissionQuestionResourcesNotSecure");
    }
    int money;
    if (!base) {
        share_from(*out, DAT_0076c058);
        return;
    }
    if (base->FUN_004d0640(&money)) {
        if (base->FUN_004cffe0())
            FUN_00408c50(out, DAT_0076c054.field_0->field_c, money);
        else
            FUN_00408c50(out, DAT_0076c050.field_0->field_c, money);
    } else
        share_from(*out, DAT_0076c058);
}

// --- shown again ------------------------------------------------------------

// A text added at the end, its length read again for each use
static __forceinline void append_again(Type_006fe590 &to, const char *text)
{
    unsigned length = strlen(text);
    if (!to.field_0)
        to.FUN_006fe5c0(length);
    else if (to.field_0->field_0 > 1 || to.field_0->field_4 < to.field_0->field_8 + length)
        to.FUN_006fe5c0(to.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = to.field_0;
    memcpy(buffer->field_c + buffer->field_8, text, length);
    buffer->field_c[buffer->field_8 + length] = 0;
    buffer->field_8 += length;
}

static __forceinline void append_again(LSType_00715ff0 &to, const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    if (!to.field_0)
        to.FUN_006fe5c0(length);
    else if (to.field_0->field_0 > 1 || to.field_0->field_4 < to.field_0->field_8 + length)
        to.FUN_006fe5c0(to.field_0->field_8 + length);
    LSType_00715ff0::Buffer *buffer = to.field_0;
    memcpy(buffer->field_c + buffer->field_8, text, length * sizeof(WCHAR));
    buffer->field_c[buffer->field_8 + length] = 0;
    buffer->field_8 += length;
}

STATIC_TEXT(DAT_0076c048, FUN_00490f60)
extern "C" BYTE DAT_0076c04c;

// The weather, the time and the console's text unknown, and shown again;
// while the game is paused, the pause in the console's place
void Class_00730f90::FUN_00490d60()
{
    field_374 = 0x80000000;
    field_378 = 0x80000000;
    field_384 = 0xff;
    field_385 = 0xff;
    LSType_00715ff0 empty;
    empty.init();
    share(field_380, empty);
    empty.release();
    FUN_0047e970();
    if (FUN_0040b030()) {
        START_STATIC(DAT_0076c048, DAT_0076c04c, 1, FUN_00490f60)
        if (DAT_0076c048.field_0->field_8 == 0)
            look_up_text(&DAT_0076c048, "translatePauseMode");
        LSType_00715ff0 text;
        text.field_0 = DAT_0076c048.field_0;
        text.field_0->field_0++;
        int bits = DAT_00a3ea10;
        if (bits & 4 && (~bits & 1 || field_3b0)) {
            text.assign(L"<l4>");
            append_again(text, DAT_0076c048.field_0->field_c);
        }
        FUN_00657c20(text.field_0->field_c, 1);
        text.release();
    }
}

// --- the voices -------------------------------------------------------------

extern "C" Class_00731084 DAT_0076c030;
extern "C" BYTE DAT_0076c044;

extern "C" void FUN_00491190()
{
    destruct_array(&DAT_0076c030, &Class_00731084::vftable, (unsigned *)0);
}

// Whether an entry is for an item no one can research: it needs itself
static __forceinline int never(const Class_00738318 *entry)
{
    if (!entry->field_8)
        return 0;
    unsigned item = *entry->field_c;
    return DAT_00767ac0.field_18.field_4[item].field_30
        && *(unsigned *)DAT_00767ac0.field_18.field_4[item].field_34 == item;
}

// The voices of the race's vehicles, each once, held: those of the groups of
// the type 1, by each one's first entry, but for the flying ones and those
// that can't be had
void Class_00730f90::FUN_00490f90()
{
    if (!(DAT_0076c044 & 1)) {
        DAT_0076c044 |= 1;
        set_vftable(&DAT_0076c030, &Class_00731084::vftable);
        DAT_0076c030.field_4 = 0;
        DAT_0076c030.field_10 = 0;
        DAT_0076c030.field_c = 0;
        DAT_0076c030.field_8 = 0;
        atexit(FUN_00491190);
    }
    if (DAT_0076c030.field_8 > 0)
        DAT_0076c030.field_8 = 0;
    Class_00731014 *voices = &field_398;
    if (voices->field_8 > 0) {
        Type_00497460 *gone = voices->field_4;
        for (int count = voices->field_8; count; count--, gone++)
            gone->FUN_00497460(0);
        voices->field_8 = 0;
    }
    int race = field_8->field_8->field_2c;
    int groups = DAT_00767ac0.field_4.field_8;
    for (int i = 0; i < groups; i++) {
        int id = i << 16;
        const Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[id >> 16];
        if (group->field_4 != race || group->field_8 != 1)
            continue;
        const Class_00738318 *entry = &group->field_10[id & 0xffff];
        if (never(entry))
            continue;
        const Type_00550230 *values = entry->field_18;
        if ((values[0x98 / 4].word >> 3 & 7) == 2)
            continue;
        unsigned voice = values[0x5c / 4].word;
        if (voice == -1)
            continue;
        int found;
        for (found = 0; found < DAT_0076c030.field_8; found++)
            if (DAT_0076c030.field_4[found] == voice)
                break;
        if (found != DAT_0076c030.field_8)
            continue;
        int index = DAT_0076c030.field_8;
        DAT_0076c030.FUN_00496090(index + 1, -1, 1);
        DAT_0076c030.field_4[index] = voice;
        Type_00675a30 *made = FUN_00675a30(values[0x5c / 4].word);
        if (made) {
            int last = voices->field_8;
            voices->FUN_004970f0(last + 1, -1, 1);
            Type_00675a30 *old = voices->field_4[last].field_0;
            voices->field_4[last].field_0 = made;
            made->field_14++;
            if (old)
                old->FUN_00675910();
            made->FUN_00675910();
        }
    }
}
