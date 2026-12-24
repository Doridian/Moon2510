// The interface (GameInterface, src/game.h), which shows one part of a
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
#include "buildingkind.h"
#include "turnflags.h"
#include "gamestate.h"
#include "objectkind.h"

extern "C" int FUN_00569c90();         // the minimap drawn anew (src/mapview.cpp)
extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_game_state;            // 3 and up: no game is shown
extern "C" int g_frame_count;           // the tick
extern "C" unsigned g_panels_shown;     // bits: the panels shown

extern "C" int is_paused();             // whether the game is paused
extern "C" int __stdcall FUN_00657c20(const WCHAR *text, int a);    // the console's text shown
extern "C" int __stdcall show_message(const WCHAR *text);
extern "C" void __stdcall FUN_005186e0(WideText *text, int colour);           // in a colour,
extern "C" void __stdcall FUN_00518410(WideText *text, int race);             // or a race's
extern "C" Dialog *__stdcall FUN_0051a040(int a);           // a dialog made
extern "C" void __stdcall FUN_005271d0(int index, const ProductionRecord *record);

static inline int player_number(const PlayerPart *part)
{
    return part->player_number;
}

// A string set to another (src/production.h's share) for a function's own
// static string, whose count is read again
// after it's written
static __forceinline void share_static(WideText &to, const WideText &from)
{
    WideText::Buffer *buffer = to.buffer;
    if (buffer) {
        buffer->references--;
        if (!*(volatile unsigned *)&buffer->references)
            deallocate(buffer);
    }
    to.buffer = from.buffer;
    to.buffer->references++;
}

// And to a text, or emptied without one
static __forceinline void set_text(WideText &to, const WCHAR *text)
{
    if (text)
        to.assign(text);
    else {
        WideText empty;
        empty.init();
        share(to, empty);
        empty.release();
    }
}

// --- its fields -------------------------------------------------------------

PlayerPart *GameInterface::get_part()
{
    return part;
}

ListSlot *GameInterface::selected_here()
{
    return &selected[level_index];
}

void GameInterface::FUN_0047f9e0(MapObject *object)
{
    field_324 = 1;
    field_328 |= 1 << object->player_part()->get_level_index();
}

SelectionCommandArray *GameInterface::FUN_0048de70()
{
    return &field_240;
}

Level *GameInterface::FUN_0048e320()
{
    return field_2a4.FUN_004c82b0();
}

int GameInterface::FUN_0048e330(const ProductionRecord *record)
{
    PlayerPart *part = this->part;
    return FUN_005273f0(part->player->race, record);
}

void GameInterface::FUN_0048e350(const ProductionRecord *record)
{
    FUN_005271d0(part->player->race, record);
}

Class_00731034 *GameInterface::FUN_00490ce0()
{
    return &field_e8;
}

int GameInterface::FUN_00490cf0(CountedObject *building)
{
    for (int i = 0; i < field_e8.count; i++)
        if (building == *&field_e8.elements[i].field_0)
            return i;
    return -1;
}

int GameInterface::FUN_00490d20(int group, Type_00490760 *building)
{
    for (int i = 0; i < building->field_4.count; i++) {
        Type_00490d20 entry = building->field_4.elements[i];
        if (group == entry.field_0)
            return i;
    }
    return -1;
}

int SelectionCommandArray::FUN_00477e00(int command)
{
    for (int i = 0; i < count; i++)
        if (elements[i].command_type == command)
            return i;
    return -1;
}

int GameInterface::FUN_004834b0()
{
    return g_frame_count - field_1fc;
}

void GameInterface::FUN_004834c0()
{
    FUN_00481a20();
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
    if (g_game_state < GAME_NONE && g_interface) {
        g_interface->field_374 = 0x80000000;
        g_interface->field_378 = 0x80000000;
        g_interface->field_384 = 0xff;
        g_interface->field_385 = 0xff;
        WideText empty;
        empty.init();
        share(g_interface->field_380, empty);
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
    if (is_paused() && g_turn_flags & TURNS_NETWORK)
        return 1;
    return 0;
}

extern "C" int commands_are_blocked()
{
    return stopped();
}

// --- what the part shown tells it -------------------------------------------

// The dialog shown while it's open, if it's of a kind

void GameInterface::FUN_004892c0(Building *building)
{
    if (field_34c)
        field_34c->FUN_004eefd0();
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->FUN_004f9c60(building);
}

void GameInterface::FUN_00489490(CountedObject *object)
{
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->FUN_004f9be0(object);
}

void GameInterface::FUN_004894d0(CountedObject *object)
{
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->FUN_004f9c20(object);
}

void GameInterface::FUN_00489510(Building *building, int a)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_ENERGY_TRANSMITTER) {
        if (field_32c >= 0) {
            if (!a)
                field_330 = 0;
        } else {
            field_330 = a;
            field_32c = 0;
        }
    }
}

void GameInterface::FUN_00489560()
{
    field_2dc.FUN_004b89b0();
}

void GameInterface::FUN_00489570(UnitList *unit)
{
    if (field_350)
        field_350->FUN_004f00c0();
    FUN_00489e10(0);
    FUN_00480330(0);
    if (unit)
        FUN_0047fed0(unit, 0, level_index);
    FUN_00489f80(1, 0, 0);
}

void GameInterface::FUN_004895c0(CountedObject *unit)
{
    if (field_350)
        field_350->FUN_004f00c0();
}

void GameInterface::FUN_004897c0(CActive *vehicle, int kind, CountedObject *building)
{
    if (vehicle && vehicle->player_part()->get_level_index() == level_index && field_354)
        field_354->FUN_004f18e0(vehicle);
    if (kind == 1 && vehicle && building)
        FUN_004907c0(vehicle, (Building *)building);
}

void GameInterface::FUN_00489820(CActive *vehicle)
{
    if (field_354)
        field_354->FUN_004f1ae0(vehicle);
}

// A file of the kind 0x1701 found by a name: its number, or 0
extern "C" __int64 __cdecl FUN_00466910(int kind, const char *directory, const char *name);
extern "C" int __stdcall FUN_00553de0(const ByteText *name);
class Type_00789d50;
extern "C" Type_00789d50 DAT_00789d50;
extern "C" void __stdcall show_films(Type_00789d50 *queue, int a);

static __forceinline void tell(const ByteText &name)
{
    if (FUN_00466910(0x1701, g_empty_text, name.buffer->text))
        show_films(&DAT_00789d50, FUN_00553de0(&name));
}

void GameInterface::FUN_00489840(int item, int a)
{
    if (field_348)
        field_348->FUN_004ee0f0();
    if (g_production_panel)
        g_production_panel->FUN_004f3560(item);
    if (!a) {
        const char *text = g_parameters.items.elements[item].field_20;
        if (text) {
            ByteText name;
            name.make(text);
            tell(name);
            name.release();
        }
    }
    field_2a4.FUN_00527a80(item);
    if (OPEN()) {
        if (DIALOG(10))
            ((ConstructionDialog *)dialog)->FUN_004fa240(item);
        else if (DIALOG(14))
            ((ResearchTree *)dialog)->FUN_00516810(item);
    }
}

void GameInterface::FUN_00489990(const ByteText &text)
{
    tell(text);
}

void GameInterface::FUN_004899d0(int id, int other, BYTE change)
{
    if (g_production_panel)
        g_production_panel->FUN_004f34c0(id, other, change);
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->FUN_004f9da0(id, other, change);
}

void GameInterface::FUN_00489a40(int id)
{
    if (g_production_panel)
        g_production_panel->FUN_004f3510(id);
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->FUN_004f9d80(id);
}

// Something of an object changed: 1 and 2 a building's
void GameInterface::FUN_00489aa0(CActive *unit, int a)
{
    if (selection_page)
        selection_page->FUN_004da730(unit, a);
    if (field_34c && (unit->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
        && ((BYTE)a == 1 || (BYTE)a == 2))
        field_34c->FUN_004eefd0();
    if (OPEN() && DIALOG(10) && ((ConstructionDialog *)dialog)->FUN_004f83c0()
        && (unit->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
        ((ConstructionDialog *)dialog)->FUN_004f9c80(unit, a);
}

void GameInterface::FUN_00489b50()
{
    if (OPEN()) {
        if (DIALOG(12))
            ((Class_00734818 *)dialog)->FUN_0050c830();
        else if (DIALOG(14))
            ((ResearchTree *)dialog)->FUN_005168a0();
    }
}

void GameInterface::FUN_00489ba0(int entry, int enabled)
{
    if (field_348)
        field_348->FUN_004ee0f0();
    if (g_production_panel)
        g_production_panel->FUN_004f3570(entry, enabled);
}

// --- the console's text -----------------------------------------------------

// The window at +0x334 closed and what it was for let go of, inline
__forceinline void GameInterface::close_window()
{
    if (field_394 > 0) {
        field_394 = 0;
        clear_window(field_320);
        if (field_388 && field_388->FUN_00546c50_s3())
            field_388->FUN_0063aa60();
        clear_window(field_388);
    }
}

void GameInterface::FUN_00483400()
{
    close_window();
}

// A mission ends: the dialog 0x51a040 makes is shown in place of any other
void GameInterface::FUN_0048e370()
{
    if (dialog && dialog->FUN_00546c50_s3())
        dialog->FUN_00546c50();
    close_window();
    set_window(dialog, FUN_0051a040(1));
}

// Its text is UTF-16 in Lost Souls: the cast goes when the players' names are too
static __forceinline void colour_text(WideText *text, int colour)
{
    FUN_005186e0((WideText *)text, colour);
}

STATIC_TEXT(DAT_0076c0f4, FUN_0048e660)
STATIC_TEXT(DAT_0076c0ec, FUN_0048e810)
STATIC_TEXT(DAT_0076c0e4, FUN_0048e960)
STATIC_TEXT(DAT_0076c0dc, FUN_0048ea20)
extern "C" BYTE DAT_0076c0f8;
extern "C" BYTE DAT_0076c0f0;
extern "C" BYTE DAT_0076c0e8;
extern "C" BYTE DAT_0076c0e0;

void GameInterface::set_console_text(Level *level, const WCHAR *text)
{
    int index = ::level_index(level);
    START_STATIC(DAT_0076c0f4, DAT_0076c0f8, 1, FUN_0048e660)
    share_static(DAT_0076c0f4, field_2cc[index]);
    if (!text) {
        WideText empty;
        empty.init();
        share(field_2cc[index], empty);
        empty.release();
    } else
        field_2cc[index].assign(text);
    if (!same(field_2cc[index], DAT_0076c0f4.buffer->text) && level == part->get_level()
        && !is_paused()) {
        share(field_380, field_2cc[index]);
        FUN_00657c20(field_380.buffer->text, 1);
    }
}

void GameInterface::FUN_0048e690(Level *level, const WideText &text)
{
    int index = ::level_index(level);
    START_STATIC(DAT_0076c0ec, DAT_0076c0f0, 1, FUN_0048e810)
    share_static(DAT_0076c0ec, field_2cc[index]);
    share(field_2cc[index], text);
    if (!same(field_2cc[index], DAT_0076c0ec.buffer->text) && level == part->get_level()
        && !is_paused()) {
        share(field_380, field_2cc[index]);
        FUN_00657c20(field_380.buffer->text, 1);
    }
}

void GameInterface::set_coloured_console_text(Level *level, int colour, const WCHAR *text)
{
    START_STATIC(DAT_0076c0e4, DAT_0076c0e8, 1, FUN_0048e960)
    if (text)
        DAT_0076c0e4.assign(text);
    else {
        WideText empty;
        empty.init();
        share_static(DAT_0076c0e4, empty);
        empty.release();
    }
    colour_text(&DAT_0076c0e4, colour);
    FUN_0048e690(level, DAT_0076c0e4);
}

void GameInterface::FUN_0048e990(Level *level, int colour, const WideText &text)
{
    START_STATIC(DAT_0076c0dc, DAT_0076c0e0, 1, FUN_0048ea20)
    share_static(DAT_0076c0dc, text);
    colour_text(&DAT_0076c0dc, colour);
    FUN_0048e690(level, DAT_0076c0dc);
}

// --- the time, the money, the pause -----------------------------------------

STATIC_TEXT(DAT_0076c0a0, FUN_0048f330)
STATIC_TEXT(DAT_0076c09c, FUN_0048f300)
STATIC_TEXT(DAT_0076c094, FUN_0048f4a0)
STATIC_TEXT(DAT_0076c08c, FUN_0048f760)
extern "C" BYTE DAT_0076c0a4;
extern "C" BYTE DAT_0076c098;
extern "C" BYTE DAT_0076c090;

// Before noon and after, by the language table's formats
void GameInterface::FUN_0048f220(int hour, int minute, WideText *out)
{
    START_STATIC(DAT_0076c0a0, DAT_0076c0a4, 1, FUN_0048f330)
    START_STATIC(DAT_0076c09c, DAT_0076c0a4, 2, FUN_0048f300)
    if (!DAT_0076c0a0.buffer->length) {
        look_up_text(&DAT_0076c0a0, "translateClockTimeAM");
        look_up_text(&DAT_0076c09c, "translateClockTimePM");
    }
    if (hour >= 12) {
        if (hour > 12)
            hour -= 12;
        format_wide(out, DAT_0076c09c.buffer->text, hour, minute);
    } else
        format_wide(out, DAT_0076c0a0.buffer->text, hour, minute);
}

void GameInterface::FUN_0048f360()
{
    field_36c = -1;
    field_370 = -1;
}

void GameInterface::FUN_0048f370()
{
    if (g_game_state != GAME_EDITOR && child(g_top_bar, 0x2110) && child(g_top_bar, 0x2111)) {
        START_STATIC(DAT_0076c094, DAT_0076c098, 1, FUN_0048f4a0)
        field_36c = part->money;
        format_wide(&DAT_0076c094, L"%d", field_36c);
        ((Control *)child(g_top_bar, 0x2110))->set_text(&DAT_0076c094);
        field_370 = part->FUN_004ce120();
        format_wide(&DAT_0076c094, L"%d", field_370);
        ((Control *)child(g_top_bar, 0x2111))->set_text(&DAT_0076c094);
    }
}

void GameInterface::FUN_0048f4d0(int resumed)
{
    if (resumed) {
        field_3b0 = 0;
        FUN_0048f560(0, 0);
    }
    if (OPEN()) {
        if (DIALOG(10))
            ((ConstructionDialog *)dialog)->FUN_004f8f40();
        else if (DIALOG(12))
            ((Class_00734818 *)dialog)->FUN_0050c6b0();
        else if (DIALOG(14))
            ((ResearchTree *)dialog)->FUN_00513cb0();
    }
}

void GameInterface::FUN_0048f560(int paused, int a)
{
    if (!child(DAT_00a3d224, 0x2112))
        return;
    if (paused) {
        START_STATIC(DAT_0076c08c, DAT_0076c090, 1, FUN_0048f760)
        if (DAT_0076c08c.buffer->length == 0)
            look_up_text(&DAT_0076c08c, "translatePauseMode");
        WideText text;
        text.buffer = DAT_0076c08c.buffer;
        text.buffer->references++;
        int bits = g_turn_flags;
        if (bits & 4 && (~bits & 1 || field_3b0 || a)) {
            text.assign(L"<l4>");
            text.append(DAT_0076c08c.buffer->text);
        }
        FUN_00657c20(text.buffer->text, 1);
        text.release();
    } else {
        share(field_380, field_2cc[level_index]);
        FUN_00657c20(field_380.buffer->text, 1);
    }
}

void GameInterface::FUN_00494900(int a)
{
    if (is_paused())
        FUN_0048f560(1, a);
}

// --- what's selected --------------------------------------------------------

int GameInterface::FUN_0047fe00(CountedObject *object)
{
    FUN_00489e10(0);
    FUN_00480330(0);
    int selected;
    if (!object)
        selected = 1;
    else
        selected = FUN_0047fed0((CActive *)object, 1, level_index);
    FUN_00489f80(1, 0, 0);
    return selected;
}

int GameInterface::FUN_0047fe50(CountedObject *object)
{
    FUN_00489e10(0);
    int selected = FUN_0047fed0((CActive *)object, 1, level_index);
    FUN_00489f80(1, 0, 0);
    return selected;
}

int GameInterface::FUN_0047fe90(CountedObject *object, int a)
{
    FUN_00480330(0);
    if (!object)
        return 1;
    return FUN_0047fed0((CActive *)object, a, level_index);
}

// --- the panel's tabs -------------------------------------------------------

// The tabs of the panel's pages, or 0 without the panel
static __forceinline TabControl *tabs()
{
    return (TabControl *)child(g_selection_panel, 0x210d);
}

void GameInterface::FUN_00486e40()
{
    if (g_panels_shown & 0x10 && g_selection_panel && g_selection_panel->control(0x210d)
        && tabs()->page_index != -1) {
        if (tabs()->current()->class_bits() == 1)
            ((SelectionPage *)tabs()->current())->FUN_004e64d0();
        else
            ((ItemPage *)tabs()->current())->FUN_004e64d0();
    }
}

void GameInterface::FUN_00486f30()
{
    if (g_panels_shown & 0x20 && g_production_panel && g_production_panel->page_tabs
        && g_production_panel->page_tabs->page_index != -1)
        ((ItemPage *)g_production_panel->page_tabs->current())->FUN_004e64d0();
}

// The items of the page shown by the panel (its bit of g_panels_shown 0x10) or
// by the window (0x20) moved
static __forceinline SelectionPage *shown_page()
{
    return (SelectionPage *)tabs()->current();
}

#define MOVE_ITEMS(in_panel, move_commands, move_items)                         \
    if (in_panel) {                                                             \
        if (g_panels_shown & 0x10 && g_selection_panel && g_selection_panel->control(0x210d) \
            && tabs()->page_index != -1) {                                      \
            if (shown_page()->class_bits() == 1) {                              \
                SelectionPage *page = shown_page();                             \
                if (page->shown_kind && page->field_1dc)                        \
                    shown_page()->move_commands();                              \
            } else {                                                            \
                ((ItemPage *)tabs()->current())->move_items(0);                 \
            }                                                                   \
        }                                                                       \
    } else if (g_panels_shown & 0x20 && g_production_panel && g_production_panel->page_tabs \
               && g_production_panel->page_tabs->page_index != -1) {            \
        ((ItemPage *)g_production_panel->page_tabs->current())->move_items(0);  \
    }

// The forms 0 and 1 of g_panels_shown have the panel move by the first two and
// the window by the others; in the forms 2 and 3 it's the other way round
extern "C" void FUN_00487250()
{
    MOVE_ITEMS((g_panels_shown & 3) == 0 || (g_panels_shown & 3) == 1, FUN_004e3c90, FUN_004e6930)
}

extern "C" void FUN_004873d0()
{
    MOVE_ITEMS((g_panels_shown & 3) == 0 || (g_panels_shown & 3) == 1, FUN_004e3d80, FUN_004e6a60)
}

extern "C" void LS_00488190()
{
    MOVE_ITEMS((g_panels_shown & 3) == 2 || (g_panels_shown & 3) == 3, FUN_004e3c90, FUN_004e6930)
}

extern "C" void LS_00488330()
{
    MOVE_ITEMS((g_panels_shown & 3) == 2 || (g_panels_shown & 3) == 3, FUN_004e3d80, FUN_004e6a60)
}

void GameInterface::FUN_0048ba50()
{
    if (selection_page && g_panels_shown & 0x10)
        FUN_0048ba70(field_358[0]);
}

void GameInterface::FUN_0048ba70(int tab)
{
    if (tabs()->page_index != -1 && tabs()->page_index != tab) {
        if (tabs()->current()->class_bits() == 1)
            ((SelectionPage *)tabs()->current())->FUN_004e3240(1, 0);
        else
            ((ItemPage *)tabs()->current())->FUN_004e6260(1, 0);
        if (tabs()->pages.get(tab)) {
            if (tabs()->pages.get(tab)->class_bits() == 1)
                ((SelectionPage *)tabs()->pages.get(tab))->FUN_004e3240(0, 1);
            else
                ((ItemPage *)tabs()->pages.get(tab))->FUN_004e6260(0, 1);
        }
    }
    field_290 = tab;
    tabs()->FUN_00639e80(tab);
}

// --- the part shown ---------------------------------------------------------

static __forceinline PlayerPart *part_in(Player *player, int level)
{
    return player->part_in(level);
}

void GameInterface::FUN_0047d950(Level *level)
{
    if (!part && level)
        FUN_0047d650(part_in(g_players[0], ::level_index(level)));
}

// Another part shown: what's kept for the race and the level is made again,
// and a dialog that's of the old one's closed
void GameInterface::FUN_0047d650(PlayerPart *part)
{
    if (this->part) {
        FUN_00489e10(1);
        this->part->FUN_004c8230(0);
    }
    this->part = part;
    if (!part)
        return;
    part->FUN_004c8230(this);
    if (!field_2a4.field_4)
        field_2a4.FUN_00526ec0(this->part->player->race, 1);
    field_2dc.FUN_004b8830(this->part->player->race);
    int shown = 0;
    if (!order_marks.marked_part) {
        shown = 1;
        order_marks.FUN_00538b30(this->part);
    }
    if (this->part->get_level()) {
        int level = this->part->get_level_index();
        if (level != -1) {
            level_index = level;
            if (!shown) {
                shown = 1;
                order_marks.FUN_00538b30(this->part);
            }
            FUN_00489f80(1, 1, 0);
            if (child(DAT_00a3d224, 0x2112) && !is_paused()) {
                share(field_380, field_2cc[level]);
                FUN_00657c20(field_380.buffer->text, 1);
            }
        }
    } else
        level_index = 0;
    if (!shown)
        order_marks.FUN_00538b30(this->part);
    if (field_348)
        field_348->FUN_004ee0f0();
    if (field_34c)
        field_34c->FUN_004eefd0();
    if (field_350)
        field_350->FUN_004f00c0();
    if (field_354)
        field_354->FUN_004f0ea0();
    if (dialog) {
        if (dialog->FUN_00546c50_s3()) {
            if (DIALOG(16) || DIALOG(17) || DIALOG(20) || DIALOG(22)
                || DIALOG(10) && ((ConstructionDialog *)dialog)->FUN_004f83b0()
                || DIALOG(12) || DIALOG(14) || DIALOG(20)
                || DIALOG(18) && ((Class_00734c84 *)dialog)->FUN_0062f4c0() == 1)
                return;
            dialog->close(-1);
            clear_window(dialog);
        } else
            clear_window(dialog);
    }
}

// Whether a list has a live element; if not, it's given back
static __forceinline int any(ListSlot *slot)
{
    int i = -1;
    if (!slot->array)
        return 0;
    if (!slot->next(&i) && slot->array) {
        slot->array->deleting_destructor(1);
        slot->array = 0;
    }
    if (!slot->array)
        return 0;
    return 1;
}

// Whether what's selected takes the player's orders: its first live object
// is the player's, and of one of two kinds
int GameInterface::FUN_0047f640()
{
    if (any(&selected[level_index])) {
        int i = -1;
        List<Inline>::next_live(selected[level_index].array, i);
        MapObject *object = (MapObject *)selected[level_index].array->elements[i];
        if (object->player_part()
            && bit_of(object->player_part()) == bit_of(part)
            && ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
                || (object->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST))
            return 1;
    }
    return 0;
}

void GameInterface::FUN_00489310(Building *building)
{
    if (field_34c)
        field_34c->FUN_004eefd0();
    if (OPEN() && DIALOG(10))
        ((ConstructionDialog *)dialog)->FUN_004f95f0(building, 0);
    if (building && building->FUN_0042ea00()) {
        for (int i = 0; i < field_e8.count; i++)
            if (building == *&field_e8.elements[i].field_0) {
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
    return key ? g_keyboard[key] & 0x80 : !FUN_00459290();
}

// Whether there's more than the one level
static __forceinline int several_levels()
{
    int levels = 0;
    int i;
    for (i = 0; i < 4; i++)
        if (g_levels[i])
            levels++;
    if (levels > 1 || DAT_009d0944)
        return 1;
    for (i = 1; i < 4; i++)
        if (g_levels[i])
            return 1;
    return DAT_009d0944 != 0;
}

// Whether a key is a command's, by its place: one that's for games with one
// level or for those with more (bits 5 and 4)
static __forceinline int gives(int place, int key, int more)
{
    return DAT_0075eb70[place].field_4 == key
           && DAT_007422a8[place].field_4 & (more ? 0x10 : 0x20)
           && (DAT_007422a8[place].field_4 & 8 || held(DAT_0075eb70[place].field_8));
}

extern "C" int __stdcall FUN_00483c00(int place, int key)
{
    int more = several_levels();
    if (gives(place, key, more))
        return 1;
    return 0;
}

// Whether a command's key is down, by its number
extern "C" BYTE __stdcall LS_004849b0(int number)
{
    if (!DAT_00a3d2c4 && g_game_state < GAME_NONE && DAT_0075e3c8[number] != -1
        && DAT_0075eb70[DAT_0075e3c8[number]].field_4)
        return g_keyboard[DAT_0075eb70[DAT_0075e3c8[number]].field_4] >> 7;
    return 0;
}

// Whether command 234's key is held
extern "C" int FUN_00483c70()
{
    int place = DAT_0075e3c8[234];
    if (place != -1 && g_keyboard[DAT_0075eb70[place].field_4] & 0x80
        && held(DAT_0075eb70[place].field_8))
        return 1;
    return 0;
}

int GameInterface::FUN_00483a40(int key, int *paused)
{
    *paused = 0;
    if (DAT_0075e3c8[152] != -1 && FUN_00483c00(DAT_0075e3c8[152], key)) {
        if (!(LSDAT_009f1b1c & 2))
            FUN_00484c40();
        return 1;
    }
    if (DAT_0075e3c8[153] != -1 && FUN_00483c00(DAT_0075e3c8[153], key)) {
        if (!(LSDAT_009f1b1c & 1))
            FUN_00484e20(0);
        return 1;
    }
    if (DAT_0075e3c8[154] != -1 && FUN_00483c00(DAT_0075e3c8[154], key)) {
        if (!(LSDAT_009f1b1c & 4))
            FUN_00485360();
        return 1;
    }
    if (DAT_0075e3c8[168] != -1 && FUN_00483c00(DAT_0075e3c8[168], key)
        && !(g_turn_flags & TURNS_NETWORK)) {
        FUN_00486110();
        *paused = 1;
        return 1;
    }
    return 0;
}

int GameInterface::FUN_00483980(unsigned key, BYTE state)
{
    if (state & 0x80)
        return 0;
    key &= 0xff;
    if (key == 1) {
        FUN_00487ac0();
        return 1;
    }
    if (is_paused() && g_turn_flags & TURNS_NETWORK
        && !(DAT_0075e3c8[168] != -1 && FUN_00483c00(DAT_0075e3c8[168], key)))
        return 1;
    return FUN_00483d00(key, 1);
}

int GameInterface::FUN_00483cc0(BYTE key)
{
    if (!stopped())
        return FUN_00483d00(key, 0);
    return 1;
}

int GameInterface::FUN_00483d00(int key, int pressed)
{
    int more = several_levels();
    for (int i = 0; i < 210; i++) {
        if (gives(i, key, more)
            && (pressed ? DAT_007422a8[i].field_4 & 1 : DAT_007422a8[i].field_4 & 2)) {
            int command = DAT_007422a8[i].field_0;
            if (command >= 134 && command <= 281) {
                FUN_00483e00(DAT_007422a8[i].field_0, pressed, 1);
                return 1;
            }
            int button = field_240.FUN_00477e00(command);
            if (button != -1 && field_240.elements[button].field_10) {
                if (selection_page)
                    selection_page->FUN_004e3360(button);
                return 1;
            }
        }
    }
    return 0;
}

// --- the mouse --------------------------------------------------------------

int GameInterface::FUN_00487c60(const Position *position, BYTE keys)
{
    FUN_004891f0(keys);
    return 1;
}

int GameInterface::FUN_00488410(const Position *position, int b)
{
    field_23c = 1;
    return 1;
}

int GameInterface::FUN_00488420(const Position *position, int b)
{
    return 1;
}

int GameInterface::FUN_00488430(const Position *position, int b)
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
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_84 == 0;
    return 0;
}

// The cursor for what an order would do on the tile the mouse is over
void GameInterface::FUN_004891f0(int keys)
{
    if (mouse_state == 4) {
        int x = DAT_009dcd8c;
        int y = DAT_009dcd90;
        RECT edges = part->get_level()->edges;
        if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
            int cursor = order_marks.FUN_00539a20(x, y, !view_surface(), keys, 0, -1);
            if (cursor != field_20c) {
                field_20c = cursor;
                FUN_004834c0();
            }
        }
    }
}

// The rectangle the mouse drags, by its corners
extern "C" int g_drawn_left;            // x,
extern "C" int g_drawn_right;
extern "C" int g_drawn_top;             // and y
extern "C" int g_drawn_bottom;

void GameInterface::FUN_00481360(RECT *out)
{
    int x1 = g_drawn_left;
    int x2 = g_drawn_right;
    int y1 = g_drawn_top;
    int y2 = g_drawn_bottom;
    if (x1 < part->get_level()->edges.left)
        x1 = part->get_level()->edges.left;
    if (x1 >= part->get_level()->edges.right)
        x1 = part->get_level()->edges.right - 1;
    if (x2 < part->get_level()->edges.left)
        x2 = part->get_level()->edges.left;
    if (x2 >= part->get_level()->edges.right)
        x2 = part->get_level()->edges.right - 1;
    if (y1 < part->get_level()->edges.top)
        y1 = part->get_level()->edges.top;
    if (y1 >= part->get_level()->edges.bottom)
        y1 = part->get_level()->edges.bottom - 1;
    if (y2 < part->get_level()->edges.top)
        y2 = part->get_level()->edges.top;
    if (y2 >= part->get_level()->edges.bottom)
        y2 = part->get_level()->edges.bottom - 1;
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

void GameInterface::FUN_004814b0(RECT *out)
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

STATIC_TEXT(DAT_0076c084, FUN_00490090)
STATIC_TEXT(DAT_0076c074, FUN_0048ffd0)
STATIC_TEXT(DAT_0076c070, FUN_0048ffa0)
STATIC_TEXT(DAT_0076c06c, FUN_0048ff70)
STATIC_TEXT(DAT_0076c068, FUN_0048ff40)
STATIC_TEXT(DAT_0076c060, FUN_0048ff10)
STATIC_TEXT(DAT_0076c080, FUN_00490060)
STATIC_TEXT(DAT_0076c07c, FUN_00490030)
STATIC_TEXT(DAT_0076c078, FUN_00490000)
extern "C" BYTE DAT_0076c088;
extern "C" BYTE DAT_0076c064;

#define NOTICE(string, guard, bit, destroyed, key)                              \
    START_STATIC(string, guard, bit, destroyed)                                 \
    if (!string.buffer->length)                                                 \
        look_up_text(&string, key);

// Whether a player's part in level 0 has an AI that isn't on (feature 0)
static __forceinline int idle(int number)
{
    return g_players[number]->part_in(0)
        && g_players[number]->part_in(0)->get_ai()
        && !(g_players[number]->part_in(0)->get_ai()->features & 1);
}

// Only in a skirmish: one level, and no script of its own
void GameInterface::FUN_0048f790(int number, int other, int change)
{
    WideText text;
    text.init();
    WideText name;
    name.init();
    int mission = 0;
    WideText other_name;
    other_name.init();
    int own = player_number(part);
    if (g_players[number] && g_players[other]) {
        FUN_00569c90();
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (g_levels[i])
                levels++;
        if (levels > 1)
            goto done;
        for (int j = 1; j < 4; j++)
            if (g_levels[j]) {
                mission = 1;
                break;
            }
        if (DAT_009d0944 || mission
            || g_players[number]->field_4c == 2 && g_players[other]->field_4c == 2
            || number != own && other != own || idle(number) || idle(other))
            goto done;
        g_players[number]->FUN_0046de40((WideText *)&name);
        FUN_00518410(&name, g_players[number]->race);
        FUN_005186e0(&name, g_players[number]->colour);
        g_players[other]->FUN_0046de40((WideText *)&other_name);
        FUN_00518410(&other_name, g_players[other]->race);
        FUN_005186e0(&other_name, g_players[other]->colour);
        switch (change) {
        case 0:
            if (own == number) {
                if (OPEN() && DIALOG(16))
                    break;
                NOTICE(DAT_0076c084, DAT_0076c088, 1, FUN_00490090,
                       "translateDialogPlayerBecomeAlly")
                format_wide(&text, DAT_0076c084.buffer->text, other_name.buffer->text);
                show_message(text.buffer->text);
            } else if (own == other) {
                NOTICE(DAT_0076c080, DAT_0076c088, 2, FUN_00490060,
                       "translateDialogPlayerBecomeAlly")
                format_wide(&text, DAT_0076c080.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            } else {
                NOTICE(DAT_0076c07c, DAT_0076c088, 4, FUN_00490030,
                       "translateDialog2PlayersAllies")
                format_wide(&text, DAT_0076c07c.buffer->text, name.buffer->text,
                             other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 1:
            if (own == number)
                break;
            if (own == other) {
                NOTICE(DAT_0076c078, DAT_0076c088, 8, FUN_00490000,
                       "translateDialogPlayerBecomeNeutral")
                format_wide(&text, DAT_0076c078.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            } else {
                NOTICE(DAT_0076c074, DAT_0076c088, 0x10, FUN_0048ffd0,
                       "translateDialog2PlayersNeutral")
                format_wide(&text, DAT_0076c074.buffer->text, name.buffer->text,
                             other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 2:
            if (own == number)
                break;
            if (own == other) {
                NOTICE(DAT_0076c070, DAT_0076c088, 0x20, FUN_0048ffa0,
                       "translateDialogPlayerBecomeEnemy")
                format_wide(&text, DAT_0076c070.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            } else {
                NOTICE(DAT_0076c06c, DAT_0076c088, 0x40, FUN_0048ff70,
                       "translateDialog2PlayersEnemies")
                format_wide(&text, DAT_0076c06c.buffer->text, name.buffer->text,
                             other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 3:
            if (own == other) {
                NOTICE(DAT_0076c068, DAT_0076c088, 0x80, FUN_0048ff40,
                       "translateDialogAllianceRequest")
                format_wide(&text, DAT_0076c068.buffer->text, name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        case 4:
            if (own == number) {
                NOTICE(DAT_0076c060, DAT_0076c064, 1, FUN_0048ff10,
                       "translateDialogAllianceRejected")
                format_wide(&text, DAT_0076c060.buffer->text, other_name.buffer->text);
                show_message(text.buffer->text);
            }
            break;
        }
    }
done:
    other_name.release();
    other_name.buffer = 0;
    name.release();
    name.buffer = 0;
    text.release();
}

// --- the end of a mission ---------------------------------------------------

STATIC_TEXT(DAT_0076c058, FUN_004902b0)
STATIC_TEXT(DAT_0076c054, FUN_00490280)
STATIC_TEXT(DAT_0076c050, FUN_00490250)
extern "C" BYTE DAT_0076c05c;

// The same as share, the count reached through the string shared
static __forceinline void share_from(WideText &to, const WideText &from)
{
    to.release();
    to.buffer = from.buffer;
    from.buffer->references++;
}

// What's asked before a mission is left: with the money the player's part in
// the base has to send, and whether anyone there can take it
void GameInterface::FUN_004900c0(WideText *out)
{
    PlayerPart *base = part->player->part_in(0);
    START_STATIC(DAT_0076c058, DAT_0076c05c, 1, FUN_004902b0)
    START_STATIC(DAT_0076c054, DAT_0076c05c, 2, FUN_00490280)
    START_STATIC(DAT_0076c050, DAT_0076c05c, 4, FUN_00490250)
    if (!DAT_0076c058.buffer->length) {
        look_up_text(&DAT_0076c058, "translateEndMissionQuestion");
        look_up_text(&DAT_0076c054, "translateEndMissionQuestionGoodResources");
        look_up_text(&DAT_0076c050, "translateEndMissionQuestionResourcesNotSecure");
    }
    int money;
    if (!base) {
        share_from(*out, DAT_0076c058);
        return;
    }
    if (base->FUN_004d0640(&money)) {
        if (base->FUN_004cffe0())
            format_wide(out, DAT_0076c054.buffer->text, money);
        else
            format_wide(out, DAT_0076c050.buffer->text, money);
    } else
        share_from(*out, DAT_0076c058);
}

// --- shown again ------------------------------------------------------------

// A text added at the end, its length read again for each use
static __forceinline void append_again(WideText &to, const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    if (!to.buffer)
        to.reserve(length);
    else if (to.buffer->references > 1 || to.buffer->room < to.buffer->length + length)
        to.reserve(to.buffer->length + length);
    WideText::Buffer *buffer = to.buffer;
    memcpy(buffer->text + buffer->length, text, length * sizeof(WCHAR));
    buffer->text[buffer->length + length] = 0;
    buffer->length += length;
}

STATIC_TEXT(DAT_0076c048, FUN_00490f60)
extern "C" BYTE DAT_0076c04c;

// The weather, the time and the console's text unknown, and shown again;
// while the game is paused, the pause in the console's place
void GameInterface::FUN_00490d60()
{
    field_374 = 0x80000000;
    field_378 = 0x80000000;
    field_384 = 0xff;
    field_385 = 0xff;
    WideText empty;
    empty.init();
    share(field_380, empty);
    empty.release();
    FUN_0047e970();
    if (is_paused()) {
        START_STATIC(DAT_0076c048, DAT_0076c04c, 1, FUN_00490f60)
        if (DAT_0076c048.buffer->length == 0)
            look_up_text(&DAT_0076c048, "translatePauseMode");
        WideText text;
        text.buffer = DAT_0076c048.buffer;
        text.buffer->references++;
        int bits = g_turn_flags;
        if (bits & 4 && (~bits & 1 || field_3b0)) {
            text.assign(L"<l4>");
            append_again(text, DAT_0076c048.buffer->text);
        }
        FUN_00657c20(text.buffer->text, 1);
        text.release();
    }
}

// --- the voices -------------------------------------------------------------

extern "C" WordArray DAT_0076c030;
extern "C" BYTE DAT_0076c044;

extern "C" void FUN_00491190()
{
    destruct_array(&DAT_0076c030, &WordArray::vftable, (unsigned *)0);
}

// Whether an entry is for an item no one can research: it needs itself
static __forceinline int never(const ParameterEntry *entry)
{
    if (!entry->field_8)
        return 0;
    unsigned item = *entry->field_c;
    return g_parameters.items.elements[item].field_30
        && *(unsigned *)g_parameters.items.elements[item].field_34 == item;
}

// The voices of the race's vehicles, each once, held: those of the groups of
// the type 1, by each one's first entry, but for the flying ones and those
// that can't be had
void GameInterface::FUN_00490f90()
{
    if (!(DAT_0076c044 & 1)) {
        DAT_0076c044 |= 1;
        set_vftable(&DAT_0076c030, &WordArray::vftable);
        DAT_0076c030.elements = 0;
        DAT_0076c030.grow_by = 0;
        DAT_0076c030.room = 0;
        DAT_0076c030.count = 0;
        atexit(FUN_00491190);
    }
    if (DAT_0076c030.count > 0)
        DAT_0076c030.count = 0;
    Class_00731014 *voices = &field_398;
    if (voices->count > 0) {
        Type_00497460 *gone = voices->elements;
        for (int count = voices->count; count; count--, gone++)
            gone->deleting_destructor(0);
        voices->count = 0;
    }
    int race = part->player->race;
    int groups = g_parameters.groups.count;
    for (int i = 0; i < groups; i++) {
        int id = i << 16;
        const ParameterGroup *group = &g_parameters.groups.elements[id >> 16];
        if (group->field_4 != race || group->field_8 != 1)
            continue;
        const ParameterEntry *entry = &group->entries[id & 0xffff];
        if (never(entry))
            continue;
        const ParameterValue *values = entry->values;
        if ((values[0x98 / 4].word >> 3 & 7) == 2)
            continue;
        unsigned voice = values[0x5c / 4].word;
        if (voice == -1)
            continue;
        int found;
        for (found = 0; found < DAT_0076c030.count; found++)
            if (DAT_0076c030.elements[found] == voice)
                break;
        if (found != DAT_0076c030.count)
            continue;
        int index = DAT_0076c030.count;
        DAT_0076c030.FUN_00496090(index + 1, -1, 1);
        DAT_0076c030.elements[index] = voice;
        MessageSoundArray *made = FUN_00675a30(values[0x5c / 4].word);
        if (made) {
            int last = voices->count;
            voices->FUN_004970f0(last + 1, -1, 1);
            MessageSoundArray *old = voices->elements[last].field_0;
            voices->elements[last].field_0 = made;
            made->field_14++;
            if (old)
                old->release_reference();
            made->release_reference();
        }
    }
}
