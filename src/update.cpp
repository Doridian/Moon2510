// The interface's update each tick (GameInterface, src/game.h), and the
// two files of the player's directory whose ids its player is given.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "index.h"
#include "lists.h"
#include "params.h"
#include "production.h"
#include "mission.h"
#include "player.h"
#include "stream.h"
#include "string.h"
#include "dialog.h"
#include "playerdir.h"
#include "turnflags.h"
#include "objectkind.h"

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_interface_show_map_at_start;  // two settings
extern "C" int g_interface_show_panel_at_start;
extern "C" HINSTANCE g_instance;
extern "C" const GUID g_null_id;        // no id

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall show_production_panel(int show);
extern "C" void __stdcall show_map(int shown);
extern "C" void __stdcall show_selection_panel(int shown);
extern "C" void __stdcall pause_game(int paused);
extern "C" int __stdcall show_lasting_text(const WCHAR *text, int lasting);  // the console's text shown
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" void __stdcall list_object_ids(IdArray *ids);
extern "C" int g_shows_temperature;     // whether the temperature's shown,
extern "C" int g_shows_time;            // and the time
extern "C" void __stdcall load_banner(ByteText *name, int colour);          // the file
                                        // of a player's colour read, by its name


// --- the player's files -----------------------------------------------------

// A file of the player's directory, by its string resource, if the index
// has it: 0 and empty if it hasn't
#define PLAYERS_FILE(function, resource, directory, directory_end, name, name_end, guard) \
    STATIC_STRING(directory, directory_end) \
    STATIC_STRING(name, name_end) \
    extern "C" BYTE guard; \
    extern "C" int __stdcall function(ByteText *out)      \
    { \
        START_STATIC(directory, guard, 1, directory_end) \
        START_STATIC(name, guard, 2, name_end) \
        if (name.buffer->length == 0) {   \
            char text[256]; \
            unsigned length = LoadStringA(g_instance, resource, text, 255);   \
            assign(name, text, length); \
        } \
        in_players(directory); \
        ByteText path;      \
        out->ref(join_strings(&path, &directory, &name)); \
        path.release(); \
        if (g_index.stamp_of(out->buffer->text) != 0)              \
            return 1; \
        ByteText empty;      \
        empty.init(); \
        out->ref(&empty); \
        empty.release(); \
        return 0; \
    }

PLAYERS_FILE(read_player_file_names, 0x1b04, DAT_0076bfc0, FUN_00494300, DAT_0076bfbc, FUN_004942d0,
             DAT_0076bfc4)
PLAYERS_FILE(FUN_00494330, 0x1b06, DAT_0076bfb4, FUN_004945f0, DAT_0076bfb0, FUN_004945c0,
             DAT_0076bfb8)

// A held id let go of, out of line, and the entry's name
static __forceinline void drop(IndexRecord &entry)
{
    ((HeldReference *)&entry.archive_id)->let_go_called();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
}

static __forceinline void drop_id(IndexRecord &entry)
{
    if (entry.archive_id)
        entry.archive_id->release_reference();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
}

static __forceinline void drop_all(IndexRecord &entry)
{
    entry.destruct();
}

// The id an entry holds, or none
static __forceinline const GUID *id_of(const IndexRecord &entry)
{
    return entry.archive_id ? &entry.archive_id->id : &g_null_id;
}

// The id the index holds for a name; done: how the entry is let go of
#define ID_OF(name, done) \
static __forceinline const GUID *name(const char *file) \
{ \
    IndexRecord entry;   \
    entry.construct();    \
    if (!g_index.find_file(file, &entry)) {         \
        drop(entry); \
        return &g_null_id;    \
    } \
    const GUID *id = id_of(entry); \
    done(entry); \
    return id; \
}
ID_OF(file_id, drop)
ID_OF(file_id_again, drop_id)
ID_OF(file_id_update, drop_all)

// A player given its files: the first read by its name, the second's id kept
static __forceinline void give_first(int player, const GUID *id)
{
    if (g_players[player] && memcmp(id, &g_no_guid, sizeof *id) != 0) {
        int colour = g_players[player]->colour;
        ByteText name;
        g_index.name_of_id(&name, id);
        load_banner(&name, colour);
        name.release();
    }
}

static __forceinline void give_second(int player, const GUID *id)
{
    if (g_players[player] && memcmp(id, &g_no_guid, sizeof *id) != 0)
        g_players[player]->FUN_0046de70((const Type_0046de70 *)id);
}

STATIC_STRING(DAT_0076cb94, FUN_0047d620)
STATIC_STRING(DAT_0076cb90, FUN_0047d5f0)
extern "C" BYTE g_interface_shown_statics;

void GameInterface::interface_shown()
{
    if (g_production_panel) {
        int shown = g_production_panel->show_selected();
        if (shown == 1)
            show_production_panel(1);
        else if (shown == 2)
            show_production_panel(0);
    }
    if (!(g_turn_flags & TURNS_NETWORK)) {
        START_STATIC(DAT_0076cb94, g_interface_shown_statics, 1, FUN_0047d620)
        START_STATIC(DAT_0076cb90, g_interface_shown_statics, 2, FUN_0047d5f0)
        if (read_player_file_names(&DAT_0076cb94)) {
            const GUID *id = file_id(DAT_0076cb94.buffer->text);
            give_first(part->player_number, id);
        }
        if (FUN_00494330(&DAT_0076cb90)) {
            const GUID *id = file_id_again(DAT_0076cb90.buffer->text);
            give_second(part->player_number, id);
        }
    }
    show_pause(is_paused(), 0);
}

// --- the players' files sent ------------------------------------------------

STATIC_STRING(DAT_0076bfcc, FUN_00493d40)
STATIC_STRING(DAT_0076bfc8, FUN_00493d10)
extern "C" BYTE g_send_player_files_statics;

// This player's files, found again and sent to the other machines
void GameInterface::send_player_files()
{
    int player = part->player_number;
    if (files_by_player[player].file_ids.count > 0)
        files_by_player[player].file_ids.count = 0;
    START_STATIC(DAT_0076bfcc, g_send_player_files_statics, 1, FUN_00493d40)
    START_STATIC(DAT_0076bfc8, g_send_player_files_statics, 2, FUN_00493d10)
    if (read_player_file_names(&DAT_0076bfcc))
        files_by_player[player].first_id = *file_id(DAT_0076bfcc.buffer->text);
    else
        files_by_player[player].first_id = g_no_guid;
    if (FUN_00494330(&DAT_0076bfc8))
        files_by_player[player].second_id = *file_id(DAT_0076bfc8.buffer->text);
    else
        files_by_player[player].second_id = g_no_guid;
    list_object_ids(&files_by_player[player].file_ids);
    int size = (files_by_player[player].file_ids.count + 3) * sizeof(GUID);
    if (size > waiting_size) {
        if (waiting_bytes)
            deallocate(waiting_bytes);
        waiting_size = size;
        waiting_bytes = (BYTE *)allocate_cleared(size);
    }
    PlayerFilesMessage *message = (PlayerFilesMessage *)waiting_bytes;
    message->kind = 3;
    message->size = size & 0xffff;
    message->player = (BYTE)part->player_number;
    message->first_id = files_by_player[player].first_id;
    message->second_id = files_by_player[player].second_id;
    message->id_count = files_by_player[player].file_ids.count;
    if (message->id_count > 0)
        memcpy(message->ids, files_by_player[player].file_ids.elements,
               message->id_count * sizeof(GUID));
    FUN_00699610((BYTE *)message, size);
}

// --- what's shown, each 15 ticks --------------------------------------------

STATIC_TEXT(g_temperature_format_text, destruct_temperature_format_text)
extern "C" BYTE g_refresh_status_line_statics;

// One of the panel's texts set, and to nothing
static __forceinline void show(int id, WideText &text)
{
    ((Control *)child(g_text_panel, id))->set_text(&text);
}

static __forceinline void show_none(int id)
{
    WideText empty;
    empty.init();
    show(id, empty);
    empty.release();
}

// A minute, the last ten's
static __forceinline int tens(int minute)
{
    if (minute % 10)
        minute = minute / 10 * 10;
    return minute;
}

// The temperature, the time, the wind and the level's text, each if it has
// changed
void GameInterface::refresh_status_line()
{
    WideText text;
    text.init();
    int temperature = part->get_level()->daylight;
    if (temperature != shown_temperature) {
        if (g_shows_temperature) {
            START_STATIC(g_temperature_format_text, g_refresh_status_line_statics, 1,
                         destruct_temperature_format_text)
            if (g_temperature_format_text.buffer->length == 0)
                look_up_text(&g_temperature_format_text, "translateTemperatureFormat");
            format_wide(&text, g_temperature_format_text.buffer->text, temperature);
            show(0x2110, text);
        } else if (shown_temperature == 0x80000000 && !g_shows_time)
            show_none(0x2110);
        shown_temperature = temperature;
    }
    int time = (int)(g_world_tick & 0x3fff) * 1440 / 0x3fff;
    int hour = time / 60;
    int minute = time % 60;
    if (hour != shown_hour || minute / 10 != shown_minute / 10) {
        if (g_shows_time) {
            minute = tens(minute);
            format_time(hour, minute, &text);
            show(0x2110, text);
        } else if (shown_hour == 0xff && !g_shows_temperature)
            show_none(0x2110);
        shown_minute = (BYTE)minute;
        shown_hour = (BYTE)hour;
    }
    Level *level = part->get_level();
    int x = level->wind_x;
    int y = level->wind_y;
    if (x != shown_wind_x || y != shown_wind_y) {
        if (part->get_level()->wind_strength > 0)
            format_wind(part->get_level()->wind_strength, x, y, &text);
        else {
            WideText empty;
            empty.init();
            text.ref(&empty);
            empty.release();
        }
        show(0x2111, text);
        shown_wind_x = x;
        shown_wind_y = y;
    }
    int index = part->get_level_index();
    if (!same(shown_console_text, console_texts[index].buffer->text)) {
        share(shown_console_text, console_texts[index]);
        show_lasting_text(shown_console_text.buffer->text, 1);
    }
    text.release();
}

// --- the wind ---------------------------------------------------------------


// The angle from a point to another: 0 up, 0x40 right (as in src/effects.cpp)
static __forceinline int angle_to(int x, int y)
{
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

STATIC_TEXT(g_wind_direction_se_text, destruct_wind_direction_se_text)
STATIC_TEXT(g_wind_direction_e_text, destruct_wind_direction_e_text)
STATIC_TEXT(g_wind_direction_ne_text, destruct_wind_direction_ne_text)
STATIC_TEXT(g_wind_direction_n_text, destruct_wind_direction_n_text)
STATIC_TEXT(g_wind_direction_nw_text, destruct_wind_direction_nw_text)
STATIC_TEXT(g_wind_direction_w_text, destruct_wind_direction_w_text)
STATIC_TEXT(g_wind_direction_sw_text, destruct_wind_direction_sw_text)
STATIC_TEXT(g_wind_direction_s_text, destruct_wind_direction_s_text)
STATIC_TEXT(g_wind_format_text, destruct_wind_format_text)
extern "C" BYTE DAT_0076c0ac;
extern "C" BYTE DAT_0076c0d0;

// A static text, read from the language table the first time
#define STATIC_LOOKED_UP(string, guard, bit, destroyed, key)                         \
    START_STATIC(string, guard, bit, destroyed)                                 \
    if (string.buffer->length == 0)                                             \
        look_up_text(&string, key);

// A wind as text: its strength, and where it comes from. The game's bug: the
// north-east is only 0x90 and 0x91, and the rest of it is called east.
void GameInterface::format_wind(int strength, int x, int y, WideText *out)
{
    STATIC_LOOKED_UP(g_wind_format_text, DAT_0076c0d0, 1, destruct_wind_format_text, "translateWindFormat")
    BYTE angle = (BYTE)angle_to(x, y);
    format_wide(out, g_wind_format_text.buffer->text, strength);
    WideText from;
    from.init();
    if (angle >= 0xf0 || angle < 0x10) {
        STATIC_LOOKED_UP(g_wind_direction_s_text, DAT_0076c0d0, 2, destruct_wind_direction_s_text,
                         "translateWindDirectionS")
        from.ref(&g_wind_direction_s_text);
    } else if (angle < 0x30) {
        STATIC_LOOKED_UP(g_wind_direction_sw_text, DAT_0076c0d0, 4, destruct_wind_direction_sw_text,
                         "translateWindDirectionSW")
        from.ref(&g_wind_direction_sw_text);
    } else if (angle < 0x50) {
        STATIC_LOOKED_UP(g_wind_direction_w_text, DAT_0076c0d0, 8, destruct_wind_direction_w_text,
                         "translateWindDirectionW")
        from.ref(&g_wind_direction_w_text);
    } else if (angle < 0x70) {
        STATIC_LOOKED_UP(g_wind_direction_nw_text, DAT_0076c0d0, 0x10, destruct_wind_direction_nw_text,
                         "translateWindDirectionNW")
        from.ref(&g_wind_direction_nw_text);
    } else if (angle < 0x90) {
        STATIC_LOOKED_UP(g_wind_direction_n_text, DAT_0076c0d0, 0x20, destruct_wind_direction_n_text,
                         "translateWindDirectionN")
        from.ref(&g_wind_direction_n_text);
    } else if (angle < 0x92) {
        STATIC_LOOKED_UP(g_wind_direction_ne_text, DAT_0076c0d0, 0x40, destruct_wind_direction_ne_text,
                         "translateWindDirectionNE")
        from.ref(&g_wind_direction_ne_text);
    } else if (angle < 0xd0) {
        STATIC_LOOKED_UP(g_wind_direction_e_text, DAT_0076c0d0, 0x80, destruct_wind_direction_e_text,
                         "translateWindDirectionE")
        from.ref(&g_wind_direction_e_text);
    } else {
        STATIC_LOOKED_UP(g_wind_direction_se_text, DAT_0076c0ac, 1, destruct_wind_direction_se_text,
                         "translateWindDirectionSE")
        from.ref(&g_wind_direction_se_text);
    }
    out->append(L" ", 1);
    out->append(from.buffer->text);
    from.release();
}

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// A slot's list given an object, made if there's none
static __forceinline void add_to(ListSlot *slot, CountedObject *object)
{
    if (!slot->array)
        slot->array = (ObjectArray *)new_array((OrderArray *)0);
    add(slot->array, object);
}

static __forceinline CActive *at(const ListSlot *slot, int i)
{
    return (CActive *)slot->array->elements[i];
}

// What's selected in each level rid of what's gone, hidden or in another
// level. A building of the kind 0x1a gives its place to the vehicle on its
// tile, if there's one.
void GameInterface::drop_gone_selected()
{
    int changed = 0;
    for (int level = 0; level < 4; level++) {
        int i = -1;
        CountedObject *instead = 0;
        while (List<ByDeleting>::next_live(selected[level].array, i)) {
            CActive *object;
            start(object, at(&selected[level], i));
            if (!(object->flags & 2)
                    && !(is_kind(object, OBJECT_UNIT_LIST)
                         && ((UnitList *)object)->FUN_004c2f70())
                || !(object->flags & 4) && !is_kind(object, OBJECT_UNIT_LIST)
                || !object->is_seen_by(bit_of(part)) && !is_kind(object, OBJECT_UNIT_LIST)
                || object->player_part()->get_level_index() != level) {
                object->set_told(0, 1);
                selected[level].let_go_at(i);
                i--;
                if (level == level_index)
                    changed = 1;
                if (is_kind(object, OBJECT_BUILDING) && object->entry_values[0x7c / 4] == 0x1a
                    && object->is_seen_by(bit_of(part))) {
                    Position place(&object->position);
                    first_object_on(place.x >> 8, place.y >> 8, place.z >> 13,
                                    &instead);
                    if (!instead || !is_kind(instead, OBJECT_BUILDING))
                        clear(instead, g_null_object_game);
                }
            }
            release(object);
        }
        if (instead) {
            ObjectArray *array = selected[level].array;
            if (array && array->count > 0) {
                CountedObject **gone = (CountedObject **)array->elements;
                for (int count = array->count; count; count--, gone++)
                    Inline::let_go(gone);
                array->count = 0;
            }
            add_to(&selected[level], instead);
            ((CActive *)instead)->set_told(1, 1);
            if (g_production_panel) {
                int shown = g_production_panel->show_selected_building();
                if (shown == 1)
                    show_production_panel(1);
                else if (shown == 2)
                    show_production_panel(0);
            }
            let_go(instead);
        }
    }
    if (changed)
        show_selection_again(0, 0, 1);
}

// An element let go of, and the list once it's empty
static __forceinline void drop_at(ListSlot *slot, int i)
{
    List<ByDeleting>::remove_at(slot->array, i);
    if (slot->array->count == 0)
        delete_object_array(&slot->array);
}

// In the levels whose bits are set in changed_levels, what's selected now that an
// object may be another player's: of several, those of others are no longer;
// one alone stays, selected again
void GameInterface::refresh_levels()
{
    for (int level = 0; level < 4; level++) {
        ListSlot *slot = &selected[level];
        if (changed_levels & 1 << level && slot->array) {
            if (slot->array->count > 1) {
                int i = -1;
                int told = 0;
                while (List<ByDeleting>::next_live_at(slot->array, i)) {
                    if (bit_of(at(slot, i)->player_part()) != bit_of(part)) {
                        if (!told && level == level_index) {
                            told = 1;
                            give_up_mouse_action(0);
                        }
                        at(slot, i)->set_told(0, 1);
                        drop_at(slot, i);
                        i--;
                    }
                }
                if (level == level_index) {
                    if (!told)
                        give_up_mouse_action(0);
                    show_selection_again(1, 0, 0);
                }
            } else {
                int i = -1;
                if (List<ByDestructor>::next_live_at(slot->array, i) && level == level_index) {
                    CActive *object;
                    start(object, at(slot, i));
                    give_up_mouse_action(0);
                    at(slot, i)->set_told(0, 1);
                    drop_at(slot, i);
                    show_selection_again(1, 0, 0);
                    give_up_mouse_action(0);
                    object->set_told(1, 1);
                    add_to(slot, object);
                    show_selection_again(1, 0, 0);
                    release(object);
                }
            }
        }
    }
}

// --- each tick --------------------------------------------------------------

// The tip over a building closed and the building let go of, inline
__forceinline void GameInterface::close_window()
{
    if (building_tip_shown > 0) {
        building_tip_shown = 0;
        clear_window(tip_building);
        if (building_tip && building_tip->is_window_open())
            building_tip->close_tip();
        clear_window(building_tip);
    }
}

// The buildings no longer live (their object's bit 1) taken out
static __forceinline void tidy(BuildingGroupsArray *array)
{
    int count = array->count;
    for (int i = 0; i < count;) {
        if (!(array->elements[i].building->flags & 2)) {
            array->remove_at_out(i);
            count--;
        } else
            i++;
    }
}

STATIC_STRING(DAT_0076cb88, FUN_0047e940)
STATIC_STRING(DAT_0076cb84, FUN_0047e910)
STATIC_TEXT(DAT_0076cb80, FUN_0047e8e0)
extern "C" BYTE g_update_interface_statics;

// The interface's work of a tick. The panels and dialogs are brought up to date every 15th only
int GameInterface::update_interface(int a)
{
    if (is_paused() && OPEN() && DIALOG(20))
        return 1;
    if (field_20) {
        field_20 = 0;
        if (g_turn_flags & TURNS_NETWORK)
            send_player_files();
        else {
            START_STATIC(DAT_0076cb88, g_update_interface_statics, 1, FUN_0047e940)
            START_STATIC(DAT_0076cb84, g_update_interface_statics, 2, FUN_0047e910)
            if (read_player_file_names(&DAT_0076cb88)) {
                const GUID *id = file_id_update(DAT_0076cb88.buffer->text);
                give_first(part->player_number, id);
            }
            if (FUN_00494330(&DAT_0076cb84)) {
                const GUID *id = file_id_update(DAT_0076cb84.buffer->text);
                give_second(part->player_number, id);
            }
        }
        if (g_interface_show_map_at_start)
            show_map(1);
        else
            show_map(0);
        if (g_interface_show_panel_at_start)
            show_selection_panel(1);
        else
            show_selection_panel(0);
    }
    int begun = 0;
    if (field_338 >= 0 && field_338-- <= 0) {
        field_338 = -1;
        begun = 1;
        field_284 = 0;
        order_marks.forget_place();
        field_27c = 0;
    }
    if (!(g_turn_flags & TURNS_NETWORK) || sends_commands)
        later_orders.start();
    level_music.tick_music();
    if (field_284-- <= 0) {
        field_284 = 15;
        commands_changed();
    }
    order_marks.refresh();
    if (levels_to_refresh) {
        refresh_levels();
        levels_to_refresh = 0;
        changed_levels = 0;
    }
    if (reach_ticks_left >= 0 && reach_ticks_left-- <= 0) {
        order_marks.refresh_reaches(changed_reaches);
        changed_reaches = 0;
        reach_ticks_left = -1;
    }
    if (field_27c-- <= 0) {
        field_27c = 15;
        drop_gone_selected();
        drop_gone_from_groups();
        tidy(&building_groups);
        selection_page->refresh();
        if (build_page)
            build_page->refresh();
        buildings_page->refresh();
        if (platoons_page)
            platoons_page->refresh();
        if (vehicles_page)
            vehicles_page->refresh();
        if (g_production_panel)
            g_production_panel->refresh();
        // An offer of an alliance shown, once no dialog is
        if (offer_ticks_left > 0)
            offer_ticks_left--;
        else if (part->player->alliances_received && !OPEN()) {
            close_window();
            clear_window(dialog);
            AllianceOfferDialog *dialog = (AllianceOfferDialog *)allocate_cleared(sizeof(AllianceOfferDialog));
            dialog = dialog ? dialog->construct() : 0;
            dialog->open_offer(part->player->FUN_00470340());
            set_window(this->dialog, (Dialog *)dialog);
        }
        if (OPEN() && DIALOG(17)) {
            const Player *player = part->player;
            if (!(player->alliances_received & (1 << ((AllianceOfferDialog *)dialog)->FUN_0062f4c0()))) {
                dialog->close(-1);
                clear_window(dialog);
            }
        }
        if (dialog) {
            if (dialog->is_window_open()) {
                if (DIALOG(12))
                    ((ResearchesDialog *)dialog)->refresh();
                else if (DIALOG(14))
                    ((ResearchTree *)dialog)->refresh();
                else if (DIALOG(16))
                    ((AlliancesDialog *)dialog)->refresh();
                else if (DIALOG(18))
                    ((GiftDialog *)dialog)->refresh();
                else if (DIALOG(10))
                    ((ConstructionDialog *)dialog)->refresh();
            } else
                clear_window(dialog);
        }
        START_STATIC(DAT_0076cb80, g_update_interface_statics, 4, FUN_0047e8e0)
        int money = part->money;
        if (money != shown_money) {
            shown_money = money;
            format_wide(&DAT_0076cb80, L"%d", money);
            ((Control *)child(g_top_bar, 0x2110))->set_text(&DAT_0076cb80);
        }
        money = part->FUN_004ce120();
        if (money != shown_source_power) {
            shown_source_power = money;
            format_wide(&DAT_0076cb80, L"%d", money);
            ((Control *)child(g_top_bar, 0x2111))->set_text(&DAT_0076cb80);
        }
        refresh_status_line();
    }
    if (begun)
        pause_game(1);
    return 1;
}
