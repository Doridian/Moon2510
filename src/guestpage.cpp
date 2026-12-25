// The setup's page as a guest sees it: the kind of game, the map and the choices
// the host has made (src/sessiongame.h) shown on the same controls the host has
// (src/setuppage.h), which a guest can't change.
#include <windows.h>
#include <string.h>
#include "setuppage.h"
#include "sessiongame.h"
#include "names.h"

extern "C" int g_resource_load;         // the resources are shown in steps of the first,
extern "C" int g_money_per_load;        // as the second each
extern "C" const WCHAR g_guest_number_format[];  // how a number is written
extern "C" int __stdcall read_map_header(const GUID *id, FullMissionHeader *header, unsigned version);
extern "C" void __cdecl format_language_text(WideText *out, const char *key, ...);
// A control's tip, with a text where the control's is too long to be seen
extern "C" void __stdcall add_tip_for_cut_text(TextControl *control, const WideText *text);

enum { PLACES_TEXT_ID = 0x487 };        // how many can play on the map

static __forceinline void tip(Dialog *page, int id, const WideText *text)
{
    add_tip_for_cut_text((TextControl *)page->control(id), text);
}

// The name the index has for a file, or 0
static __forceinline const char *title_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        ((HeldReference &)entry.archive_id).let_go_called();
        entry.entry_name.release();
        entry.entry_name.buffer = 0;
        return 0;
    }
    const char *title = entry.entry_name.buffer->text;
    entry.destruct();
    return title;
}

static __forceinline void take_path(ByteText *path, GUID id)
{
    ByteText found;
    g_index.name_of_id(&found, &id);
    path->ref(&found);
    found.release();
    found.buffer = 0;
}

// What the script lets the host choose, as it's chosen now; the boxes left over
// are hidden
static __forceinline void show_choices(GameSetup *setup, Dialog *page, WideText &text)
{
    int shown = 0;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (!has_choice(setup->game_script, slot))
            continue;
        box(page, CHOICE_TITLES_ID + shown)->set_shown(5);
        box(page, CHOICES_ID + shown)->set_shown(5);
        page->set_text(CHOICE_TITLES_ID + shown, choice_title(setup->game_script, slot));
        text.assign(choice_state(setup->game_script, slot, choice(setup->game_script, slot)));
        page->set_wide_text(CHOICES_ID + shown, &text);
        tip(page, CHOICES_ID + shown, &text);
        shown++;
    }
    for (; shown < CHOICES; shown++) {
        box(page, CHOICE_TITLES_ID + shown)->set_shown(0);
        box(page, CHOICES_ID + shown)->set_shown(0);
    }
}

// As many places shown as the map has room for players
static __forceinline void show_places(GameSetup *setup, Dialog *page, int places, int &i)
{
    for (i = 0; i < setup->PLACES; i++) {
        if (i < places) {
            box(page, setup->PLAYERS_ID + i)->set_shown(5);
            box(page, setup->RACES_ID + i)->set_shown(5);
        } else {
            box(page, setup->PLAYERS_ID + i)->set_shown(0);
            box(page, setup->RACES_ID + i)->set_shown(0);
        }
    }
}

// The host's game shown. changed has what's new in it (CHANGED_*), and which of
// its files are here (FOUND_*): without its files the kind or the map stays
// empty. The setup's flag 0x10 has everything shown again
void GameSetup::show_host_game(Dialog *page, const SessionSettings *game, unsigned changed)
{
    ByteText name;
    name.init();
    ByteText path;
    path.init();
    WideText text;
    text.buffer = 0;
    text.init();
    if (changed & CHANGED_KIND || flags & 0x10) {
        RunningScript *old = game_script;
        if (old) {
            old->end();
            deallocate(old);
            game_script = 0;
        }
        if (changed & FOUND_KIND) {
            take_path(&path, game->file_ids.elements[FILE_KIND]);
            name.assign(title_of(path.buffer->text));
            if (!name.buffer->length) {
                WideText wide;
                path.to_wide(&wide);
                text.ref(&wide);
                wide.release();
            } else {
                look_up_text(&text, name.buffer->text);
            }
            LoadedScript *script = load_script_by_path(path.buffer->text);
            if (script) {
                ScriptOwner nobody;
                nobody.player = 0;
                game_script = start_script_copy(script, nobody);
            }
            if (game_script)
                call_script_handler(game_script, 2);
            if (script)
                script->release_reference();
        }
        tip(page, KINDS_ID, &text);
        GUID id = game->file_ids.elements[FILE_KIND];
        int i;
        for (i = 0; i < listed_ids.count; i++)
            if (listed_ids.elements[i] == id)
                break;
        if (i >= listed_ids.count && text.buffer->length) {
            Text marked;
            format_language_text(&marked, "translateUserGameTypeFormat", text.buffer->text);
            text.ref(&marked);
        }
        page->set_wide_text(KINDS_ID, &text);
    }
    if (!(changed & FOUND_KIND)) {
        text.assign(g_empty_wide_text);
        page->set_wide_text(KINDS_ID, &text);
        tip(page, KINDS_ID, &text);
    }
    if ((changed & CHANGED_MAP || flags & 0x10) && changed & FOUND_LAND && changed & FOUND_MAP) {
        GUID id = game->file_ids.elements[FILE_MAP];
        if (!read_map_header(&id, &chosen_map, 0)) {
            changed &= ~(FOUND_LAND | FOUND_MAP);
        } else {
            if (!strlen(chosen_map.land_name.buffer->text)) {
                take_path(&path, game->file_ids.elements[FILE_MAP]);
                ByteText part;
                path.ref(path.right(&part, path.buffer->length
                                                      - path.find_last('\\', -1) - 1));
                part.release();
                path.ref(path.left(&part, path.find('.', -1)));
                part.release();
                page->set_byte_text(MAPS_ID, &path);
            } else {
                page->set_byte_characters(MAPS_ID, chosen_map.land_name.buffer->text);
            }
            look_up_text(&text, chosen_map.tile_set_file.buffer->text);
            page->set_wide_text(TILES_ID, &text);
            tip(page, TILES_ID, &text);
            const char *size;
            if (chosen_map.header.land_width <= 0x60)
                size = "translateEditorNewSmall";
            else if (chosen_map.header.land_width <= 0xa0)
                size = "translateEditorNewMedium";
            else if (chosen_map.header.land_width <= 0xc0)
                size = "translateEditorNewLarge";
            else
                size = "translateEditorNewExtraLarge";
            look_up_text(&text, size);
            page->set_wide_text(SIZE_ID, &text);
            int steps = chosen_map.header.resources_left / g_resource_load;
            if (chosen_map.header.resources_left % g_resource_load)
                steps++;
            format_wide(&text, g_guest_number_format, steps * g_money_per_load);
            page->set_wide_text(RESOURCES_ID, &text);
            format_wide(&text, g_guest_number_format, chosen_map.header.count_starts());
            page->set_wide_text(PLACES_TEXT_ID, &text);
        }
    }
    unsigned has_map = changed & FOUND_MAP;
    if (!has_map || !(changed & FOUND_LAND)) {
        text.assign(g_empty_wide_text);
        page->set_wide_text(MAPS_ID, &text);
        page->set_wide_text(TILES_ID, &text);
        page->set_wide_text(SIZE_ID, &text);
        page->set_wide_text(RESOURCES_ID, &text);
        page->set_wide_text(PLACES_TEXT_ID, &text);
        tip(page, TILES_ID, &text);
    }
    if (!game_script || game->choices_size != (int)game_script->script.loaded->variables_size) {
        text.assign(g_empty_wide_text);
        for (int i = 0; i < CHOICES; i++)
            tip(page, CHOICES_ID + i, &text);
    } else {
        memcpy(game_script->variables(), game->choices, game_script->script.loaded->variables_size);
        show_choices(this, page, text);
    }
    int places = changed & FOUND_LAND && has_map && game_script ? chosen_map.header.count_starts() : 0;
    int i;
    ::show_places(this, page, places, i);
    int chosen = game_script && call_script_event(game_script, EVENT_RACES);
    for (i = 0; i < PLACES; i++) {
        ComboBox *race = box(page, RACES_ID + i);
        if (race->list->control_flags & 0x4000) {
            if (!chosen)
                race->select_line(chosen_map.header.starting_points[i].start_flags & 1
                                       ? (int)chosen_map.header.starting_points[i].start_flags >> 2 & 3 : 0);
            else
                race->select_line((char)game->chosen_races[i]);
            race->enable(0);
        }
    }
    ((Button *)page->control(BY_MAP_ID))->set_checked(game->session_state & 1);
    flags &= ~0x10;
    text.release();
    text.buffer = 0;
    path.release();
    path.buffer = 0;
    name.release();
}
