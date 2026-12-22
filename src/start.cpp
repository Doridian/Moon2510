// Games started (0x463370 to 0x464a60): a campaign, one from the dialogs'
// settings, the editor's flat level; and the hash tables set up at the start
#include <windows.h>
#include "script.h"
#include "progress.h"
#include "index.h"
#include "state.h"
#include "saved.h"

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
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_4 = (Entry **)FUN_006f32e0(size * sizeof(Entry *));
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
extern "C" const char DAT_00745498[];   // and their files' extension
extern "C" int __stdcall FUN_00570c60(const char *name);    // a campaign's script started

// The name the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static __forceinline const char *title_of(const char *file)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        let_go(entry);
        return 0;
    }
    const char *title = entry.field_c.field_0->field_c;
    let_go(entry);
    return title;
}

// A campaign started by its name, shown on the progress window by its title,
// and saved as the last game
extern "C" int __stdcall FUN_00463580(const char *name)
{
    DAT_00767a4c = 0;
    leave();
    destroy_all(CALLS_DESTROY);
    set_defaults();
    Type_006fe590 file;
    file.init();
    Type_006fe590 title;
    title.init();
    file.assign(DAT_007454a0);
    file.append(name);
    file.append(DAT_00745498);
    const char *key = title_of(file.field_0->field_c);
    if (key && DAT_00757544(&title, key))
        show_progress(title.field_0->field_c, 1);
    if (FUN_00570c60(name)) {
        FUN_0040b260(20);
        change(0, CALLS_EVENT);
    }
    save_last();
    drop(title);
    file.release();
    return 1;
}

// --- a game from the dialogs ------------------------------------------------

// What a game is started with
struct Type_00464530 {
    int field_0[16];                    // the players: PLAYER_*, with the race in bits 8-9
    Type_006ce670 *field_40[16];        // their computers' scripts (0x46d000)
    Type_006fe590 field_80[16];         // their names
    int field_c0;                       // LoadMisAndLnd's
    DWORD field_c4;                     // bits 0-3 and 30: LoadMisAndLnd's; bit 31: state 2
    GUID field_c8;                      // the level's .mis, by its id in the index
};

enum {
    PLAYER_KIND = 0x1f,
    PLAYER_NONE = 0x11,
    PLAYER_SHOWN = 0x20                 // the one played here
};

extern "C" int __stdcall LoadMisAndLnd(const GUID *id, int a, unsigned b, int c, int d);

extern "C" int __stdcall FUN_00464530(const Type_00464530 *settings)
{
    DAT_00767a4c = 0;
    leave();
    destroy_all(CALLS_DESTROY);
    if (settings->field_c4 & 0x80000000)
        FUN_005625f0();
    set_defaults();
    int i;
    for (i = 0; i < 16; i++) {
        int flags = settings->field_0[i];
        int kind = flags & PLAYER_KIND;
        if (kind != PLAYER_NONE) {
            const char *name = settings->field_80[i].field_0->field_c;
            int shown = flags & PLAYER_SHOWN;
            int race = (flags >> 8) & 3;
            make_player(i, race, kind, shown, 0, name, true);
        }
    }
    if (!LoadMisAndLnd(&settings->field_c8, settings->field_c0,
                       ((settings->field_c4 >> 26) & 16) | (settings->field_c4 & 15), 0, -1))
        return 0;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            DAT_00767a6c[i]->FUN_0046d000(settings->field_40[i]);
    for (i = 0; i < 16; i++)
        if ((settings->field_0[i] & PLAYER_KIND) != PLAYER_NONE
            && (settings->field_0[i] & PLAYER_SHOWN))
            make_game(DAT_00767a6c[i], 0);
    if (settings->field_c4 & 0x80000000)
        FUN_0040b260(20);
    else
        FUN_0040b260(20);
    change(settings->field_c4 & 0x80000000 ? 2 : 1, CALLS_DESTROY | CALLS_EVENT);
    if (!(settings->field_c4 & 0x80000000))
        save_last();
    return 1;
}

// --- the editor -------------------------------------------------------------

// The editor's game (0x14b0 bytes; constructor 0x6a18d0)
class Class_0073cd9c : public Class_00730f90 {
public:
    virtual int FUN_006a1f80(int width, int height, int a);
    virtual int FUN_00547ac0(int a);

    Class_0073cd9c *FUN_006a18d0();     // the constructor

    BYTE unknown_81c[0x14b0 - 0x81c];
};

extern "C" int __stdcall FUN_00552f10(const char *name, int a);     // a parameter file by its
extern "C" int __stdcall FUN_005526f0(const char *name, int a);     // name, read and written
extern "C" const char DAT_007454c8[];   // "Editor"

// The editor started, on a flat level of 96 by 96 tiles
extern "C" int FUN_004648e0()
{
    FUN_006a1760();
    if (!FUN_00552f10(DAT_007454c8, -1))
        FUN_005526f0(DAT_007454c8, -1);
    FUN_00552f10(DAT_007454c8, -1);
    Class_0073cd9c *game = (Class_0073cd9c *)FUN_006f32e0(sizeof(Class_0073cd9c));
    game = game ? game->FUN_006a18d0() : 0;
    if (!flat_level(96, 96, CALLS_DESTROY | CALLS_EVENT))
        return 0;
    if (!DAT_00767a68)
        DAT_00767a68 = game;
    game->FUN_006a1f80(96, 96, 0);
    change(3, CALLS_DESTROY);
    return 1;
}
