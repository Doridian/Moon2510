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
#include "turnflags.h"

extern "C" int DAT_0074119c;            // the resources are shown in steps of the first,
extern "C" int DAT_007411a0;            // as the second each
extern "C" const WCHAR LSDAT_00770e30[];   // and written like this
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);
extern "C" int __stdcall FUN_00464530(const Type_0046a2b0 *settings);

// Whether the players' races are given by the map: the box is on and the
// script of the game's kind lets it
static __forceinline int by_map(GameSetup &setup, Dialog *page)
{
    return ((Button *)page->control(BY_MAP_ID))->is_checked() && setup.game_script
           && !call_script_event(setup.game_script, EVENT_RACES);
}

static __forceinline void drop_header(Type_00568f70 &header)
{
    header.field_b8.release();
    header.field_b8.buffer = 0;
    header.field_a4.release();
    header.field_a4.buffer = 0;
    header.header.field_0.release();
    header.header.field_0.buffer = 0;
}

// A map's header by its id, made if there's none (MFC's operator [])
__forceinline Type_0064db00 *Class_0073c724::at(const GUID *id)
{
    unsigned hash = FUN_00700500(*id) % field_8;
    if (buckets)
        for (Entry *entry = buckets[hash]; entry; entry = entry->field_0)
            if (!memcmp(&entry->field_8, id, sizeof *id))
                return &entry->field_18;
    if (!buckets) {
        unsigned buckets = field_8;
        this->buckets = (Entry **)allocate_cleared(buckets * sizeof *this->buckets);
        memset(this->buckets, 0, buckets * sizeof *this->buckets);
        field_8 = buckets;
    }
    Entry *entry = LS_0065da80();
    entry->field_4 = hash;
    entry->field_8 = *id;
    entry->field_0 = buckets[hash];
    buckets[hash] = entry;
    return &entry->field_18;
}

// Whether a map has a player's starting point
static __forceinline int has_start(const MissionHeader &map, int player)
{
    return (map.starting_points[player].field_4 & 1 ? map.starting_points[player].field_0 : -1) >= 0;
}

// The boxes of the races: the map's own in them, where they aren't the
// players' to choose
__forceinline void GameSetup::show_races(Dialog *page)
{
    if (call_script_event(game_script, EVENT_RACES)) {
        for (int i = 0; i < PLACES; i++)
            box(page, RACES_ID + i)->enable(1);
    } else {
        int id = RACES_ID;
        for (int i = 0; i < PLACES; i++) {
            if (has_start(chosen_map.header, i)) {
                box(page, id)->select_line((int)chosen_map.header.starting_points[i].field_4 >> 2 & 3);
                box(page, id)->enable(0);
                id++;
            }
        }
    }
}

// What the map has to mine
__forceinline void GameSetup::show_resources(Dialog *page, WideText *text)
{
    int steps = chosen_map.header.field_18 / DAT_0074119c;
    if (chosen_map.header.field_18 % DAT_0074119c)
        steps++;
    format_wide(text, LSDAT_00770e30, steps * DAT_007411a0);
    page->FUN_0062afc0(RESOURCES_ID, text);
}

__forceinline void GameSetup::drop_script()
{
    if (game_script) {
        game_script->FUN_006ce200();
        deallocate(game_script);
    }
    field_e0.take(0);
}

void GameSetup::FUN_0063f480(Dialog *page, int index)
{
    Text text;
    Type_0064db00 *known = field_4.find(&field_e8.elements[index]);
    Type_0064db00 *map = (Type_0064db00 *)&chosen_map;
    if (known) {
        map->FUN_0064c730(known->field_0);
    } else {
        FUN_005602e0(&field_e8.elements[index], &chosen_map, 0);
        Type_00568f70 copy;
        copy.header.FUN_0063f860(&chosen_map.header);
        copy.field_a4.copy(&chosen_map.field_a4);
        copy.field_a8 = chosen_map.field_a8;
        copy.field_b8.copy(&chosen_map.field_b8);
        copy.field_bc = chosen_map.field_bc;
        field_4.at(field_e8.FUN_00458ea0(index))->FUN_0064c730(copy);
        drop_header(copy);
    }
    look_up_text(&text, chosen_map.field_b8.buffer->text);
    page->FUN_0062afc0(TILES_ID, &text);
    const char *size;
    if (chosen_map.header.field_1c <= 0x60)
        size = "translateEditorNewSmall";
    else if (chosen_map.header.field_1c <= 0xa0)
        size = "translateEditorNewMedium";
    else if (chosen_map.header.field_1c <= 0xc0)
        size = "translateEditorNewLarge";
    else
        size = "translateEditorNewExtraLarge";
    look_up_text(&text, size);
    page->FUN_0062afc0(SIZE_ID, &text);
    show_resources(page, &text);
    int places = chosen_map.header.FUN_00568b50();
    int i;
    for (i = 0; i < places; i++) {
        box(page, RACES_ID + i)->select_line(0);
        box(page, PLAYERS_ID + i)->select_line(0);
        box(page, PLAYERS_ID + i)->set_shown(5);
        box(page, RACES_ID + i)->set_shown(0);
        place_owners[i] = 0;
    }
    for (; i < PLACES; i++) {
        box(page, PLAYERS_ID + i)->set_shown(0);
        box(page, RACES_ID + i)->set_shown(0);
        place_owners[i] = -1;
    }
    show_races(page);
}

void GameSetup::FUN_0063f8d0(Dialog *page, int kind)
{
    Text text;
    drop_script();
    {
        ByteText path;
        g_index.name_of_id(&path, &field_fc.elements[kind]);
        field_e0.take(load_script_by_path(path.buffer->text));
        path.release();
    }
    if (field_e0.field_0) {
        Type_006ce670_0 nobody;
        nobody.player = 0;
        game_script = start_script_copy(field_e0.field_0, nobody);
    }
    call_script_handler(game_script, 2);
    int shown = 0;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (!has_choice(game_script, slot))
            continue;
        text.assign(choice_text(game_script, slot));
        box(page, CHOICE_TITLES_ID + shown)->set_shown(5);
        box(page, CHOICES_ID + shown)->set_shown(5);
        ComboBox *choices = box(page, CHOICES_ID + shown);
        choices->list->clear();
        choices->field_68->FUN_0062b8a0(g_empty_wide_text);
        show_choice(page, game_script, slot, shown);
        shown++;
    }
    for (; shown < CHOICES; shown++) {
        box(page, CHOICES_ID + shown)->set_shown(0);
        box(page, CHOICE_TITLES_ID + shown)->set_shown(0);
    }
    Class_0073c3d4 *maps = (Class_0073c3d4 *)page->control(MAPS_ID);
    if (!(maps->control_flags & 0x300000) && maps->selected_line >= 0)
        show_races(page);
}

void GameSetup::FUN_0063fd60(Dialog *page, int which, int state)
{
    FUN_006ce280(game_script, which + FIRST_CHOICE, state);
    Class_0073c3d4 *maps = (Class_0073c3d4 *)page->control(MAPS_ID);
    if (!(maps->control_flags & 0x300000) && maps->selected_line >= 0) {
        show_races(page);
        Text text;
        show_resources(page, &text);
    }
    int id = CHOICES_ID;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (has_choice(game_script, slot)) {
            int value = choice(game_script, slot);
            box(page, id)->select_line(value);
            id++;
        }
    }
}

__forceinline void GameSetup::leave_script()
{
    if (field_e0.field_0)
        field_e0.field_0->release_reference();
    RunningScript *copy = game_script;
    field_e0.field_0 = 0;
    flags = 0;
    if (copy) {
        copy->FUN_006ce200();
        deallocate(copy);
        game_script = 0;
    }
}

// Everything that was listed for the page let go of
__forceinline void GameSetup::empty()
{
    field_4.empty();
    field_fc.FUN_004741c0(0, -1, 1);
    field_110.FUN_004741c0(0, -1, 1);
    field_e8.FUN_004741c0(0, -1, 1);
    field_224.set_size(0, -1, 1);
    field_138.FUN_004741c0(0, -1, 1);
    transfers.FUN_0064d4c0(0, -1, 1);
    player_files.FUN_0064d630(0, -1, 1);
}

extern "C" int __stdcall FUN_0063bc30(Dialog *page, unsigned message, unsigned id, int param)
{
    GameSetup &setup = DAT_00a3ce10;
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
            for (int i = 0; i < GameSetup::PLACES; i++) {
                if (setup.place_owners[i] < 0)
                    break;
                if (setup.place_owners[i])
                    box(page, GameSetup::RACES_ID + i)->set_shown(show);
            }
            break;
        }
        }
        break;
    case 1:
        setup.flags = 0;
        if (!setup.FUN_0063d070(page, 0)) {
            setup.flags = 0x200;
        } else {
            ((Class_0073c3d4 *)page->control(MAPS_ID))->select_line(0);
            setup.FUN_00645350(page, 0);
        }
        break;
    case 2:
        if (setup.flags) {
            setup.flags = 0;
            setup.game_script = 0;
            FUN_00464530(&setup.field_14c);
        }
        setup.empty();
        break;
    case 5: {
        int line = box(page, id)->list->selection();
        if (id >= GameSetup::PLAYERS_ID
            && id < GameSetup::PLAYERS_ID + GameSetup::PLACES)
            setup.FUN_00645440(page, id - GameSetup::PLAYERS_ID, line);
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
        if (setup.flags & 0x200) {
            page->message(0, 0xa1, 0);
            setup.flags = 0;
        }
        break;
    }
    return 1;
}

// --- the page between machines ----------------------------------------------------

extern "C" int g_turn_flags;            // bits: 0-3 the machine is 4 the host or 5 a guest;
                                        // 20 the player's name is of bytes
extern "C" ByteText DAT_00789da8;       // that name, of bytes
extern "C" WideText DAT_00789db4;           // and of UTF-16
extern "C" const char g_empty_text[];   // an empty text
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
static __forceinline void say(Dialog *page)
{
    Text line;
    Text typed;
    page->LS_006374c0(LINE_ID, &typed);
    page->LS_00637590(LINE_ID, g_empty_text);
    if (!typed.buffer->length)
        return;
    if (g_turn_flags & TURNS_LOBBY && typed.own_char(0) == '/' && g_turn_flags & TURNS_NETWORK) {
        ByteText bytes;
        typed.to_bytes(&bytes);
        ByteText command;
        command.copy(&bytes);
        FUN_00685330(command.buffer->text);
        command.release();
        bytes.release();
        bytes.buffer = 0;
        return;
    }
    {
        ByteText bytes;
        WideText own;
        own.buffer = 0;
        if (g_turn_flags & TURNS_LOBBY) {
            bytes.copy(&DAT_00789da8);
        } else {
            own.copy(&DAT_00789db4);
            own.to_bytes(&bytes);
        }
        WideText name;
        bytes.to_wide(&name);
        WideText both;
        WideText whole;
        line.ref(LS_00716de0(&whole, LS_00716ea0(&both, &name, DAT_007454d0), &typed));
        whole.release();
        whole.buffer = 0;
        both.release();
        both.buffer = 0;
        name.release();
        name.buffer = 0;
        bytes.release();
        bytes.buffer = 0;
        own.release();
    }
    FUN_00698450(line.buffer->text, 0, 0xffff);
}

extern "C" int __stdcall FUN_0063c550(Dialog *page, unsigned message, unsigned id, int param)
{
    GameSetup &setup = DAT_00a3ce10;
    switch (message) {
    case 0:
        switch (id) {
        case 0x85:
            if (!setup.FUN_006473b0(page))
                return 0;
            return ~g_turn_flags >> 20 & 1;
        case 0x108:
            if (!(setup.flags & 0x100) && !(setup.flags & 0x40))
                setup.FUN_00646fb0(page);
            return 0;
        case BY_MAP_ID:
            setup.FUN_00647800(page);
            break;
        case TRANSFER_ID:
            if (setup.flags & 6
                && !((Button *)page->control(TRANSFER_ID))->is_checked()) {
                ((Control *)page->control(TRANSFER_TEXT_ID))->set_shown(0);
                if (!setup.FUN_00647900(page, 1))
                    return 0;
            }
            break;
        }
        break;
    case 1:
        setup.field_330 = 7;
        setup.field_310 = (BYTE *)allocate_cleared(0x104);
        if (!setup.field_310) {
            setup.flags = 0x200;
            break;
        }
        setup.field_314 = 0x104;
        if (page->control(LINE_ID))
            ((EditControl *)page->control(LINE_ID))->FUN_00635b90(1);
        if (page->control(LINES_ID))
            ((ListControl *)page->control(LINES_ID))->clear();
        setup.field_344 = page;
        if ((g_turn_flags & MACHINE) == MACHINE_HOST)
            setup.FUN_006456c0(page);
        else if ((g_turn_flags & MACHINE) == MACHINE_GUEST)
            setup.FUN_00645940(page);
        break;
    case 2:
        setup.FUN_00647a20(page);
        break;
    case 5: {
        if (setup.flags & 0x100)
            break;
        int line = box(page, id)->list->selection();
        if ((g_turn_flags & MACHINE) == MACHINE_HOST) {
            if (id == KINDS_ID)
                setup.FUN_00646770(page, line);
            else if (id >= CHOICES_ID && id <= CHOICES_ID + CHOICES)
                setup.FUN_00646850(page, id - CHOICES_ID, line);
            else if (id >= GameSetup::PLAYERS_ID
                     && id < GameSetup::PLAYERS_ID + GameSetup::PLACES)
                setup.FUN_006469f0(page, id - GameSetup::PLAYERS_ID, line);
            setup.field_320 = 0;
        } else if ((g_turn_flags & MACHINE) == MACHINE_GUEST) {
            if (id < GameSetup::RACES_ID
                || id >= GameSetup::RACES_ID + GameSetup::PLACES)
                break;
            BYTE chosen[2];
            chosen[0] = (BYTE)(id - GameSetup::RACES_ID);
            chosen[1] = (BYTE)line;
            if (!setup.send_to_others(1, page, chosen))
                return 0;
            box(page, id)->select_line(setup.field_30c);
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
        if ((g_turn_flags & MACHINE) == MACHINE_GUEST) {
            if (!setup.FUN_00646310(page))
                return 0;
        } else if ((g_turn_flags & MACHINE) == MACHINE_HOST) {
            setup.FUN_00646460(page);
        }
        break;
    case 0x210:
        if (setup.flags & 0x100)
            break;
        if ((g_turn_flags & MACHINE) != MACHINE_GUEST)
            break;
        if (id < GameSetup::PLAYERS_ID
            || id >= GameSetup::PLAYERS_ID + GameSetup::PLACES)
            break;
        if (!setup.FUN_00646eb0(page, id - GameSetup::PLAYERS_ID))
            return 0;
        break;
    case 0x501:
        if (!(setup.flags & 0x100) && id == LINE_ID && param == 1)
            say(page);
        break;
    }
    return 1;
}

// --- the setup, made at the start ---------------------------------------------------

extern "C" void FUN_0063bc20()
{
    DAT_00a3ce10.destruct();
}

extern "C" void FUN_0063bc00()
{
    DAT_00a3ce10.construct();
    atexit(FUN_0063bc20);
}
