// Games started: a campaign, one from the dialogs'
// settings, the editor's flat level; and the hash tables set up at the start
#include <windows.h>
#include "gamestart.h"
#include "script.h"
#include "progress.h"
#include "index.h"
#include "mission.h"
#include "setsize.h"
#include "state.h"
#include "saved.h"
#include "editor.h"
#include "../port/runtime/fixes.h"

// --- the hash tables --------------------------------------------------------

// A hash table (the shape of MFC's CMap), as far as its buckets being set
// before anything is in it
template <class Entry>
class Table {
public:
    // The buckets, emptied and as many as this (MFC's InitHashTable)
    inline void init_table(unsigned size)
    {
        if (buckets) {
            deallocate(buckets);
            buckets = 0;
        }
        buckets = (Entry **)allocate_cleared(size * sizeof(Entry *));
        memset(buckets, 0, size * sizeof(Entry *));
        field_8 = size;
    }

    Vftable *field_0;                   // the vtable
    Entry **buckets;                    // the buckets
    unsigned field_8;                   // how many
};

// The entries, by their tables' vtables; src/script.h has the scripts'
struct TextByKeyEntry;
struct ObjectNumberEntry;
struct MeshTableEntry;
struct EntrySoundEntry;
struct SoundEntry;
struct SoundLoop;
struct SoundPackEntry;

extern "C" Table<TextByKeyEntry> g_texts_by_key;  // the strings by key (src/strings.cpp)
extern "C" Table<ObjectNumberEntry> g_objects_by_number;
extern "C" Table<MeshTableEntry> g_mesh_table;
extern "C" Table<EntrySoundEntry> g_entry_sounds;
extern "C" Table<SoundEntry> g_sounds;
extern "C" Table<SoundLoop> g_sound_loops;
extern "C" Table<SoundPackEntry> g_sound_packs;

extern "C" void init_tables()
{
    ((Table<LoadedScriptEntry> *)&g_loaded_scripts)->init_table(101);
    g_texts_by_key.init_table(1511);
    g_objects_by_number.init_table(503);
    g_mesh_table.init_table(503);
    g_entry_sounds.init_table(101);
    g_sounds.init_table(1009);
    g_sound_loops.init_table(1009);
    g_sound_packs.init_table(101);
}

// --- a game's defaults ------------------------------------------------------

extern "C" void undo_cheats();
extern "C" void forget_terrain_file();
extern "C" void set_editor_defaults();

static inline void set_defaults()
{
    undo_cheats();
    set_editor_defaults();
    g_resource_load = 8;
    g_money_per_load = 250;
    g_artefact_respawn_divide = 4;
    g_research_cost_divisor = 1;
    g_research_divisor = 1;
}

// --- a campaign -------------------------------------------------------------

extern "C" const char g_campaigns_directory[];  // the campaigns' directory
extern "C" const char g_script_file_ending[];  // and their files' extension
extern "C" int start_campaign(const char *name);            // a campaign's script started

// The name the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static inline const char *title_of(const char *file)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(file, &entry)) {
        let_go(entry);
        return 0;
    }
    const char *title = entry.entry_name.buffer->text;
    let_go(entry);
    return title;
}

// A campaign started by its name, shown on the progress window by its title,
// and saved as the last game
extern "C" int start_campaign_by_name(const char *name)
{
    reset_progress();
    g_keeps_briefing_picture = 0;
    g_loaded_game_version = 0;
    leave();
    destroy_all(CALLS_DESTROY);
    moon_own_mends_again();
    set_defaults();
    ByteText file;
    file.init();
    WideText title;
    title.init();
    file.assign(g_campaigns_directory);
    file.append(name);
    file.append(g_script_file_ending);
    const char *key = title_of(file.buffer->text);
    if (key && look_up_text(&title, key))
        show_progress(title.buffer->text, 1);
    if (start_campaign(name)) {
        set_tick_rate(20);
        change(0, CALLS_EVENT);
    }
    save_last();
    title.release();
    file.release();
    return 1;
}

// --- a game from the dialogs ------------------------------------------------

enum {
    PLAYER_KIND = 0x1f,
    PLAYER_NONE = 0x11,
    PLAYER_SHOWN = 0x20                 // the one played here
};

extern "C" int LoadMisAndLnd(const GUID *id, RunningScript *script, unsigned version, int index,
                             int number);

// A random number, 0 to 0x7fff
static inline int random()
{
    g_random_state = g_random_state * 0x343fd + 0x269ec3;
    return g_random_state >> 16 & 0x7fff;
}

// The players' colours: their own numbers' among those there are, shuffled
// (by who plays and their races too, as the numbers go on by them)
static inline void shuffle(const GameStart *settings, int *colours)
{
    int players = 0;
    int i;
    for (i = 0; i < 16; i++) {
        if ((settings->place_values[i] & PLAYER_KIND) != PLAYER_NONE) {
            int n;
            for (n = i / 2; n > 0; n--)
                random();
            for (n = 0; n < (settings->place_values[i] >> 8 & 3); n++)
                random();
            players++;
        }
        colours[i] = i;
    }
    NumberArray left;
    construct_array(&left);
    array_set_size(&left, players, -1, 1);
    for (i = 0; i < left.count; i++)
        left.elements[i] = i;
    for (i = 0; i < 16; i++)
        if ((settings->place_values[i] & PLAYER_KIND) != PLAYER_NONE) {
            int drawn = random() % left.count;
            colours[i] = left.elements[drawn];
            left.remove_at(drawn);
        }
    if (left.elements)
        deallocate(left.elements);
}

// A game started as the dialogs have it: its players made, its map read, and an interface for those
// of them who are shown; 0 if the map cannot be read
extern "C" int start_game(const GameStart *settings)
{
    reset_progress();
    g_keeps_briefing_picture = 0;
    g_loaded_game_version = 0;
    leave();
    destroy_all(CALLS_DESTROY);
    moon_own_mends_again();
    if (settings->start_flags & 0x80000000)
        forget_terrain_file();
    set_defaults();
    int colours[16];
    int i;
    if (settings->start_flags & 0x20000000)
        shuffle(settings, colours);
    else
        for (i = 0; i < 16; i++)
            colours[i] = i;
    for (i = 0; i < 16; i++) {
        int flags = settings->place_values[i];
        int kind = flags & PLAYER_KIND;
        if (kind != PLAYER_NONE) {
            const WCHAR *name = settings->player_names[i].buffer->text;
            int shown = flags & PLAYER_SHOWN;
            int race = (flags >> 8) & 3;
            make_player(i, colours[i], race, kind, shown, 0, name, true);
        }
    }
    if (!LoadMisAndLnd(&settings->map_id, settings->kind_script,
                       ((settings->start_flags >> 26) & 16) | (settings->start_flags & 15), 0, -1))
        return 0;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            g_players[i]->set_ai_script(settings->place_scripts[i]);
    for (i = 0; i < 16; i++)
        if ((settings->place_values[i] & PLAYER_KIND) != PLAYER_NONE
            && (settings->place_values[i] & PLAYER_SHOWN))
            make_game(g_players[i], 0);
    set_tick_rate(20);
    change(settings->start_flags & 0x80000000 ? 2 : 1, CALLS_DESTROY | CALLS_EVENT);
    if (!(settings->start_flags & 0x80000000))
        save_last();
    return 1;
}

// --- the editor -------------------------------------------------------------

extern "C" int load_profile(const WCHAR *name, int kind);           // a player by name, read,
extern "C" int create_profile(const WCHAR *name, int kind);           // and made (src/profiles.cpp)
extern "C" const WCHAR g_editor_name[];  // "Editor"

// The editor started, on a flat level of 96 by 96 tiles
extern "C" int start_editor()
{
    set_editor_defaults();
    if (!load_profile(g_editor_name, -1))
        create_profile(g_editor_name, -1);
    load_profile(g_editor_name, -1);
    MapEditor *game = (MapEditor *)allocate_cleared(sizeof(MapEditor));
    game = game ? game->construct() : 0;
    if (!flat_level(96, 96, CALLS_DESTROY | CALLS_EVENT))
        return 0;
    if (!g_interface)
        g_interface = game;
    game->make_windows(96, 96, 0);
    change(3, CALLS_DESTROY);
    return 1;
}
