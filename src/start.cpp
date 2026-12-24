// Games started (0x463370 to 0x464a60): a campaign, one from the dialogs'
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

// --- the hash tables --------------------------------------------------------

// A hash table (the shape of MFC's CMap), as far as its buckets being set
// before anything is in it
template <class Entry>
class Table {
public:
    // The buckets, emptied and as many as this (MFC's InitHashTable)
    __forceinline void init_table(unsigned size)
    {
        if (field_4) {
            deallocate(field_4);
            field_4 = 0;
        }
        field_4 = (Entry **)allocate_cleared(size * sizeof(Entry *));
        memset(field_4, 0, size * sizeof(Entry *));
        field_8 = size;
    }

    Vftable *field_0;                   // the vtable
    Entry **field_4;                    // the buckets
    unsigned field_8;                   // how many
};

// The entries, by their tables' vtables; src/script.h has the scripts'
struct Type_0073cd40;
struct Type_007372a8;
struct Type_0073ae84;
struct Type_0073cc2c;
struct Type_0073cc4c;
struct Type_0073cc5c;
struct Type_0073cc6c;

extern "C" Table<Type_0073cd40> DAT_00a66d28;   // the strings by key (src/strings.cpp)
extern "C" Table<Type_007372a8> DAT_00789cd0;
extern "C" Table<Type_0073ae84> DAT_009dc510;
extern "C" Table<Type_0073cc2c> DAT_00a3e188;
extern "C" Table<Type_0073cc4c> DAT_00a3e1d0;
extern "C" Table<Type_0073cc5c> DAT_00a3e1b0;
extern "C" Table<Type_0073cc6c> DAT_00a3e1f8;

extern "C" void FUN_00463370()
{
    ((Table<Type_0073cedc> *)&DAT_00a66cb8)->init_table(101);
    DAT_00a66d28.init_table(1511);
    DAT_00789cd0.init_table(503);
    DAT_009dc510.init_table(503);
    DAT_00a3e188.init_table(101);
    DAT_00a3e1d0.init_table(1009);
    DAT_00a3e1b0.init_table(1009);
    DAT_00a3e1f8.init_table(101);
}

// --- a game's defaults ------------------------------------------------------

extern "C" void FUN_004027d0();
extern "C" void FUN_005625f0();
extern "C" void FUN_006a1760();

static __forceinline void set_defaults()
{
    FUN_004027d0();
    FUN_006a1760();
    DAT_0074119c = 8;
    DAT_007411a0 = 250;
    DAT_0074112c = 4;
    DAT_00748e9c = 1;
    DAT_00748e98 = 1;
}

// --- a campaign -------------------------------------------------------------

extern "C" const char DAT_007454a0[];   // the campaigns' directory
extern "C" const char LSDAT_00763d7c[];   // and their files' extension
extern "C" int __stdcall FUN_00570c60(const char *name);    // a campaign's script started

// The name the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static __forceinline const char *title_of(const char *file)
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
extern "C" int __stdcall FUN_00463580(const char *name)
{
    reset_progress();
    LSDAT_00788cbc = 0;
    DAT_00767a4c = 0;
    leave();
    destroy_all(CALLS_DESTROY);
    set_defaults();
    ByteText file;
    file.init();
    WideText title;
    title.init();
    file.assign(DAT_007454a0);
    file.append(name);
    file.append(LSDAT_00763d7c);
    const char *key = title_of(file.buffer->text);
    if (key && look_up_text(&title, key))
        show_progress(title.buffer->text, 1);
    if (FUN_00570c60(name)) {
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

extern "C" int __stdcall LoadMisAndLnd(const GUID *id, RunningScript *script, unsigned b, int c, int d);

// A random number, 0 to 0x7fff
static __forceinline int random()
{
    g_random_state = g_random_state * 0x343fd + 0x269ec3;
    return g_random_state >> 16 & 0x7fff;
}

// The players' colours: their own numbers' among those there are, shuffled
// (by who plays and their races too, as the numbers go on by them)
static __forceinline void shuffle(const Type_0046a2b0 *settings, int *colours)
{
    int players = 0;
    int i;
    for (i = 0; i < 16; i++) {
        if ((settings->field_0[i] & PLAYER_KIND) != PLAYER_NONE) {
            int n;
            for (n = i / 2; n > 0; n--)
                random();
            for (n = 0; n < (settings->field_0[i] >> 8 & 3); n++)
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
        if ((settings->field_0[i] & PLAYER_KIND) != PLAYER_NONE) {
            int drawn = random() % left.count;
            colours[i] = left.elements[drawn];
            left.remove_at(drawn);
        }
    if (left.elements)
        deallocate(left.elements);
}

extern "C" int __stdcall FUN_00464530(const Type_0046a2b0 *settings)
{
    reset_progress();
    LSDAT_00788cbc = 0;
    DAT_00767a4c = 0;
    leave();
    destroy_all(CALLS_DESTROY);
    if (settings->field_c4 & 0x80000000)
        FUN_005625f0();
    set_defaults();
    int colours[16];
    int i;
    if (settings->field_c4 & 0x20000000)
        shuffle(settings, colours);
    else
        for (i = 0; i < 16; i++)
            colours[i] = i;
    for (i = 0; i < 16; i++) {
        int flags = settings->field_0[i];
        int kind = flags & PLAYER_KIND;
        if (kind != PLAYER_NONE) {
            const WCHAR *name = settings->field_80[i].buffer->text;
            int shown = flags & PLAYER_SHOWN;
            int race = (flags >> 8) & 3;
            make_player(i, colours[i], race, kind, shown, 0, name, true);
        }
    }
    if (!LoadMisAndLnd(&settings->field_c8, settings->field_c0,
                       ((settings->field_c4 >> 26) & 16) | (settings->field_c4 & 15), 0, -1))
        return 0;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            g_players[i]->FUN_0046d000(settings->field_40[i]);
    for (i = 0; i < 16; i++)
        if ((settings->field_0[i] & PLAYER_KIND) != PLAYER_NONE
            && (settings->field_0[i] & PLAYER_SHOWN))
            make_game(g_players[i], 0);
    set_tick_rate(20);
    change(settings->field_c4 & 0x80000000 ? 2 : 1, CALLS_DESTROY | CALLS_EVENT);
    if (!(settings->field_c4 & 0x80000000))
        save_last();
    return 1;
}

// --- the editor -------------------------------------------------------------

extern "C" int __stdcall load_profile(const WCHAR *name, int kind); // a player by name, read,
extern "C" int __stdcall create_profile(const WCHAR *name, int kind); // and made (src/profiles.cpp)
extern "C" const WCHAR DAT_007454c8[];  // "Editor"

// The editor started, on a flat level of 96 by 96 tiles
extern "C" int FUN_004648e0()
{
    FUN_006a1760();
    if (!load_profile(DAT_007454c8, -1))
        create_profile(DAT_007454c8, -1);
    load_profile(DAT_007454c8, -1);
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
