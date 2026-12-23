// The page of the menu a game is set up on (src/gamesetup.h): the maps and
// the game's kinds it lists, what's shown of the ones chosen, and what the
// page does without a network. The kind's script says which choices it has
// (docs/SCRIPTS.md, "Game type"): its slots 4 to 9, in the page's boxes from
// CHOICES_ID on.
#include <windows.h>
#include <stdlib.h>
#include "gamesetup.h"
#include "setuppage.h"
#include "sessiongame.h"
#include "names.h"
#include "progress.h"

extern "C" int DAT_0074119c;            // the resources are shown in steps of the first,
extern "C" int DAT_007411a0;            // as the second each
extern "C" const WCHAR LSDAT_00770e30[];   // and written like this
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);
extern "C" int __stdcall FUN_00464530(const Type_0046a2b0 *settings);

// Whether the players' races are given by the map: the box is on and the
// script of the game's kind lets it
static __forceinline int by_map(Type_00644e90 &setup, Class_0073b1bc *page)
{
    return ((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d460() && setup.field_e4
           && !FUN_006ce3a0(setup.field_e4, EVENT_RACES);
}

static __forceinline void drop_header(Type_00568f70 &header)
{
    header.field_b8.release();
    header.field_b8.field_0 = 0;
    header.field_a4.release();
    header.field_a4.field_0 = 0;
    header.field_0.field_0.release();
    header.field_0.field_0.field_0 = 0;
}

// A map's header by its id, made if there's none (MFC's operator [])
__forceinline Type_0064db00 *Class_0073c724::at(const GUID *id)
{
    unsigned hash = FUN_00700500(*id) % field_8;
    if (field_4)
        for (Entry *entry = field_4[hash]; entry; entry = entry->field_0)
            if (!memcmp(&entry->field_8, id, sizeof *id))
                return &entry->field_18;
    if (!field_4) {
        unsigned buckets = field_8;
        field_4 = (Entry **)FUN_006f32e0(buckets * sizeof *field_4);
        memset(field_4, 0, buckets * sizeof *field_4);
        field_8 = buckets;
    }
    Entry *entry = LS_0065da80();
    entry->field_4 = hash;
    entry->field_8 = *id;
    entry->field_0 = field_4[hash];
    field_4[hash] = entry;
    return &entry->field_18;
}

// Whether a map has a player's starting point
static __forceinline int has_start(const Type_00568a30 &map, int player)
{
    return (map.field_24[player].field_4 & 1 ? map.field_24[player].field_0 : -1) >= 0;
}

// The boxes of the races: the map's own in them, where they aren't the
// players' to choose
__forceinline void Type_00644e90::show_races(Class_0073b1bc *page)
{
    if (FUN_006ce3a0(field_e4, EVENT_RACES)) {
        for (int i = 0; i < PLACES; i++)
            box(page, RACES_ID + i)->FUN_0062b220(1);
    } else {
        int id = RACES_ID;
        for (int i = 0; i < PLACES; i++) {
            if (has_start(field_20.field_0, i)) {
                box(page, id)->FUN_006391b0((int)field_20.field_0.field_24[i].field_4 >> 2 & 3);
                box(page, id)->FUN_0062b220(0);
                id++;
            }
        }
    }
}

// What the map has to mine
__forceinline void Type_00644e90::show_resources(Class_0073b1bc *page, LSType_00715ff0 *text)
{
    int steps = field_20.field_0.field_18 / DAT_0074119c;
    if (field_20.field_0.field_18 % DAT_0074119c)
        steps++;
    LS_00408f00(text, LSDAT_00770e30, steps * DAT_007411a0);
    page->FUN_0062afc0(RESOURCES_ID, text);
}

__forceinline void Type_00644e90::drop_script()
{
    if (field_e4) {
        field_e4->FUN_006ce200();
        FUN_0071e2bc(field_e4);
    }
    field_e0.take(0);
}

void Type_00644e90::FUN_0063f480(Class_0073b1bc *page, int index)
{
    Text text;
    Type_0064db00 *known = field_4.find(&field_e8.field_4[index]);
    Type_0064db00 *map = (Type_0064db00 *)&field_20;
    if (known) {
        map->FUN_0064c730(known->field_0);
    } else {
        FUN_005602e0(&field_e8.field_4[index], &field_20, 0);
        Type_00568f70 copy;
        copy.field_0.FUN_0063f860(&field_20.field_0);
        copy.field_a4.copy(&field_20.field_a4);
        copy.field_a8 = field_20.field_a8;
        copy.field_b8.copy(&field_20.field_b8);
        copy.field_bc = field_20.field_bc;
        field_4.at(field_e8.FUN_00458ea0(index))->FUN_0064c730(copy);
        drop_header(copy);
    }
    look_up_text(&text, field_20.field_b8.field_0->field_c);
    page->FUN_0062afc0(TILES_ID, &text);
    const char *size;
    if (field_20.field_0.field_1c <= 0x60)
        size = "translateEditorNewSmall";
    else if (field_20.field_0.field_1c <= 0xa0)
        size = "translateEditorNewMedium";
    else if (field_20.field_0.field_1c <= 0xc0)
        size = "translateEditorNewLarge";
    else
        size = "translateEditorNewExtraLarge";
    look_up_text(&text, size);
    page->FUN_0062afc0(SIZE_ID, &text);
    show_resources(page, &text);
    int places = field_20.field_0.FUN_00568b50();
    int i;
    for (i = 0; i < places; i++) {
        box(page, RACES_ID + i)->FUN_006391b0(0);
        box(page, PLAYERS_ID + i)->FUN_006391b0(0);
        box(page, PLAYERS_ID + i)->FUN_0062b3e0(5);
        box(page, RACES_ID + i)->FUN_0062b3e0(0);
        field_290[i] = 0;
    }
    for (; i < PLACES; i++) {
        box(page, PLAYERS_ID + i)->FUN_0062b3e0(0);
        box(page, RACES_ID + i)->FUN_0062b3e0(0);
        field_290[i] = -1;
    }
    show_races(page);
}

void Type_00644e90::FUN_0063f8d0(Class_0073b1bc *page, int kind)
{
    Text text;
    drop_script();
    {
        Type_006fe590 path;
        DAT_00759f58.FUN_006f7a70(&path, &field_fc.field_4[kind]);
        field_e0.take(FUN_006cf060(path.field_0->field_c));
        path.release();
    }
    if (field_e0.field_0) {
        Type_006ce670_0 nobody;
        nobody.player = 0;
        field_e4 = FUN_006ce670(field_e0.field_0, nobody);
    }
    FUN_006ce230(field_e4, 2);
    int shown = 0;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (!has_choice(field_e4, slot))
            continue;
        text.assign(choice_text(field_e4, slot));
        box(page, CHOICE_TITLES_ID + shown)->FUN_0062b3e0(5);
        box(page, CHOICES_ID + shown)->FUN_0062b3e0(5);
        Class_0073b744 *choices = box(page, CHOICES_ID + shown);
        choices->field_6c->FUN_006350c0();
        choices->field_68->FUN_0062b8a0(LSDAT_0077ae2c);
        show_choice(page, field_e4, slot, shown);
        shown++;
    }
    for (; shown < CHOICES; shown++) {
        box(page, CHOICES_ID + shown)->FUN_0062b3e0(0);
        box(page, CHOICE_TITLES_ID + shown)->FUN_0062b3e0(0);
    }
    Class_0073c3d4 *maps = (Class_0073c3d4 *)page->FUN_0062a140(MAPS_ID);
    if (!(maps->field_64 & 0x300000) && maps->field_c8 >= 0)
        show_races(page);
}

void Type_00644e90::FUN_0063fd60(Class_0073b1bc *page, int which, int state)
{
    FUN_006ce280(field_e4, which + FIRST_CHOICE, state);
    Class_0073c3d4 *maps = (Class_0073c3d4 *)page->FUN_0062a140(MAPS_ID);
    if (!(maps->field_64 & 0x300000) && maps->field_c8 >= 0) {
        show_races(page);
        Text text;
        show_resources(page, &text);
    }
    int id = CHOICES_ID;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (has_choice(field_e4, slot)) {
            int value = choice(field_e4, slot);
            box(page, id)->FUN_006391b0(value);
            id++;
        }
    }
}

__forceinline void Type_00644e90::leave_script()
{
    if (field_e0.field_0)
        field_e0.field_0->FUN_006cef40();
    Type_006ce670 *copy = field_e4;
    field_e0.field_0 = 0;
    field_0 = 0;
    if (copy) {
        copy->FUN_006ce200();
        FUN_0071e2bc(copy);
        field_e4 = 0;
    }
}

// Everything that was listed for the page let go of
__forceinline void Type_00644e90::empty()
{
    field_4.empty();
    field_fc.FUN_004741c0(0, -1, 1);
    field_110.FUN_004741c0(0, -1, 1);
    field_e8.FUN_004741c0(0, -1, 1);
    field_224.FUN_004095a0(0, -1, 1);
    field_138.FUN_004741c0(0, -1, 1);
    field_268.FUN_0064d4c0(0, -1, 1);
    field_27c.FUN_0064d630(0, -1, 1);
}

extern "C" int __stdcall FUN_0063bc30(Class_0073b1bc *page, unsigned message, unsigned id, int param)
{
    Type_00644e90 &setup = DAT_00a3ce10;
    switch (message) {
    case 0:
        switch (id) {
        case 0xa1:
            setup.leave_script();
            break;
        case 0x109:
            setup.LS_00655e30(page);
            return 0;
        case BY_MAP_ID: {
            int show = by_map(setup, page) ? 0 : 5;
            for (int i = 0; i < Type_00644e90::PLACES; i++) {
                if (setup.field_290[i] < 0)
                    break;
                if (setup.field_290[i])
                    box(page, Type_00644e90::RACES_ID + i)->FUN_0062b3e0(show);
            }
            break;
        }
        }
        break;
    case 1:
        setup.field_0 = 0;
        if (!setup.FUN_0063d070(page, 0)) {
            setup.field_0 = 0x200;
        } else {
            ((Class_0073c3d4 *)page->FUN_0062a140(MAPS_ID))->FUN_00634dc0(0);
            setup.FUN_00645350(page, 0);
        }
        break;
    case 2:
        if (setup.field_0) {
            setup.field_0 = 0;
            setup.field_e4 = 0;
            FUN_00464530(&setup.field_14c);
        }
        setup.empty();
        break;
    case 5: {
        int line = box(page, id)->field_6c->selection();
        if (id >= Type_00644e90::PLAYERS_ID
            && id < Type_00644e90::PLAYERS_ID + Type_00644e90::PLACES)
            setup.FUN_00645440(page, id - Type_00644e90::PLAYERS_ID, line);
        else if (id >= CHOICES_ID && id < CHOICES_ID + CHOICES)
            setup.FUN_0063fd60(page, id - CHOICES_ID, line);
        else if (id == KINDS_ID)
            setup.FUN_0063f8d0(page, line);
        break;
    }
    case 0x11:
        if (id == MAPS_ID)
            setup.FUN_00645350(page, param);
        break;
    case 0x113:
        if (setup.field_0 & 0x200) {
            page->FUN_0062aff0(0, 0xa1, 0);
            setup.field_0 = 0;
        }
        break;
    }
    return 1;
}

// --- the page between machines ----------------------------------------------------

extern "C" int DAT_00a3ea10;            // bits: 0-3 the machine is 4 the host or 5 a guest;
                                        // 20 the player's name is of bytes
extern "C" Type_006fe590 DAT_00789da8;  // that name, of bytes
extern "C" LSType_00715ff0 DAT_00789db4;    // and of UTF-16
extern "C" const char DAT_00759e7c[];   // an empty text
extern "C" const WCHAR DAT_007454d0[];  // between who says it and what's said
// A line said to the players given by their bits, or to one
extern "C" int __stdcall FUN_00698450(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" void __stdcall FUN_00685330(const char *command);    // a line with a / before it
extern "C" void FUN_00680bb0();         // the connection's messages taken

enum {
    MACHINE = 0xf, MACHINE_HOST = 4, MACHINE_GUEST = 5,
    LINES_ID = 0x55c,                   // what the players say,
    LINE_ID = 0x55d,                    // and what this one is saying
    TRANSFER_ID = 0x56e,                // whether files may come,
    TRANSFER_TEXT_ID = 0x599            // and what's said of them
};

// A line the player has typed: to the others, or a command
static __forceinline void say(Class_0073b1bc *page)
{
    Text line;
    Text typed;
    page->LS_006374c0(LINE_ID, &typed);
    page->LS_00637590(LINE_ID, DAT_00759e7c);
    if (!typed.field_0->field_8)
        return;
    if (DAT_00a3ea10 & 0x100000 && typed.own_char(0) == '/' && DAT_00a3ea10 & 4) {
        Type_006fe590 bytes;
        typed.LS_00717cd0(&bytes);
        Type_006fe590 command;
        command.copy(&bytes);
        FUN_00685330(command.field_0->field_c);
        command.release();
        bytes.release();
        bytes.field_0 = 0;
        return;
    }
    {
        Type_006fe590 bytes;
        LSType_00715ff0 own;
        own.field_0 = 0;
        if (DAT_00a3ea10 & 0x100000) {
            bytes.copy(&DAT_00789da8);
        } else {
            own.copy(&DAT_00789db4);
            own.LS_00717cd0(&bytes);
        }
        LSType_00715ff0 name;
        bytes.LS_00717dd0(&name);
        LSType_00715ff0 both;
        LSType_00715ff0 whole;
        line.ref(LS_00716de0(&whole, LS_00716ea0(&both, &name, DAT_007454d0), &typed));
        whole.release();
        whole.field_0 = 0;
        both.release();
        both.field_0 = 0;
        name.release();
        name.field_0 = 0;
        bytes.release();
        bytes.field_0 = 0;
        own.release();
    }
    FUN_00698450(line.field_0->field_c, 0, 0xffff);
}

extern "C" int __stdcall FUN_0063c550(Class_0073b1bc *page, unsigned message, unsigned id, int param)
{
    Type_00644e90 &setup = DAT_00a3ce10;
    switch (message) {
    case 0:
        switch (id) {
        case 0x85:
            if (!setup.FUN_006473b0(page))
                return 0;
            return ~DAT_00a3ea10 >> 20 & 1;
        case 0x108:
            if (!(setup.field_0 & 0x100) && !(setup.field_0 & 0x40))
                setup.FUN_00646fb0(page);
            return 0;
        case BY_MAP_ID:
            setup.FUN_00647800(page);
            break;
        case TRANSFER_ID:
            if (setup.field_0 & 6
                && !((Class_0073b264 *)page->FUN_0062a140(TRANSFER_ID))->FUN_0062d460()) {
                ((Class_0073badc *)page->FUN_0062a140(TRANSFER_TEXT_ID))->FUN_0062b3e0(0);
                if (!setup.FUN_00647900(page, 1))
                    return 0;
            }
            break;
        }
        break;
    case 1:
        setup.field_330 = 7;
        setup.field_310 = (BYTE *)FUN_006f32e0(0x104);
        if (!setup.field_310) {
            setup.field_0 = 0x200;
            break;
        }
        setup.field_314 = 0x104;
        if (page->FUN_0062a140(LINE_ID))
            ((Class_0073b97c *)page->FUN_0062a140(LINE_ID))->FUN_00635b90(1);
        if (page->FUN_0062a140(LINES_ID))
            ((Class_0073b8b0 *)page->FUN_0062a140(LINES_ID))->FUN_006350c0();
        setup.field_344 = page;
        if ((DAT_00a3ea10 & MACHINE) == MACHINE_HOST)
            setup.FUN_006456c0(page);
        else if ((DAT_00a3ea10 & MACHINE) == MACHINE_GUEST)
            setup.FUN_00645940(page);
        break;
    case 2:
        setup.FUN_00647a20(page);
        break;
    case 5: {
        if (setup.field_0 & 0x100)
            break;
        int line = box(page, id)->field_6c->selection();
        if ((DAT_00a3ea10 & MACHINE) == MACHINE_HOST) {
            if (id == KINDS_ID)
                setup.FUN_00646770(page, line);
            else if (id >= CHOICES_ID && id <= CHOICES_ID + CHOICES)
                setup.FUN_00646850(page, id - CHOICES_ID, line);
            else if (id >= Type_00644e90::PLAYERS_ID
                     && id < Type_00644e90::PLAYERS_ID + Type_00644e90::PLACES)
                setup.FUN_006469f0(page, id - Type_00644e90::PLAYERS_ID, line);
            setup.field_320 = 0;
        } else if ((DAT_00a3ea10 & MACHINE) == MACHINE_GUEST) {
            if (id < Type_00644e90::RACES_ID
                || id >= Type_00644e90::RACES_ID + Type_00644e90::PLACES)
                break;
            BYTE chosen[2];
            chosen[0] = (BYTE)(id - Type_00644e90::RACES_ID);
            chosen[1] = (BYTE)line;
            if (!setup.FUN_0064b080(1, page, chosen))
                return 0;
            box(page, id)->FUN_006391b0(setup.field_30c);
            SYSTEMTIME system;
            union {
                FILETIME file;
                __int64 value;
            } time;
            GetSystemTime(&system);
            SystemTimeToFileTime(&system, &time.file);
            setup.field_320 = time.value;
        }
        break;
    }
    case 0x11:
        if (id == MAPS_ID)
            setup.FUN_00646570(page, param);
        break;
    case 0x14:
        FUN_00680bb0();
        setup.FUN_00645dc0(page);
        break;
    case 0x113:
        if (!setup.FUN_006461c0(page))
            break;
        if ((DAT_00a3ea10 & MACHINE) == MACHINE_GUEST) {
            if (!setup.FUN_00646310(page))
                return 0;
        } else if ((DAT_00a3ea10 & MACHINE) == MACHINE_HOST) {
            setup.FUN_00646460(page);
        }
        break;
    case 0x210:
        if (setup.field_0 & 0x100)
            break;
        if ((DAT_00a3ea10 & MACHINE) != MACHINE_GUEST)
            break;
        if (id < Type_00644e90::PLAYERS_ID
            || id >= Type_00644e90::PLAYERS_ID + Type_00644e90::PLACES)
            break;
        if (!setup.FUN_00646eb0(page, id - Type_00644e90::PLAYERS_ID))
            return 0;
        break;
    case 0x501:
        if (!(setup.field_0 & 0x100) && id == LINE_ID && param == 1)
            say(page);
        break;
    }
    return 1;
}

// --- the setup, made at the start ---------------------------------------------------

extern "C" void FUN_0063bc20()
{
    DAT_00a3ce10.FUN_00644ff0();
}

extern "C" void FUN_0063bc00()
{
    DAT_00a3ce10.FUN_00644e90();
    atexit(FUN_0063bc20);
}
