// A session begun by its host, and its game started from the setup
// (src/gamesetup.h).
#include <windows.h>
#include <string.h>
#include "gamesetup.h"
#include "sessionstream.h"
#include "network.h"
#include "turnflags.h"

extern "C" DWORD g_turn_flags;          // bits: 0-3 what the machine is: 0xc the host's game, 0xd
                                        // a guest's
extern "C" PlayersArray g_session_players;  // the session's players
extern "C" ByteText DAT_00789da8;       // the player's name, of bytes
extern "C" WideText DAT_00789db4;           // and of UTF-16
extern "C" int DAT_00a3ea18;            // the host's number
extern "C" WORD DAT_00a3ea1c;           // the places without a machine, in bits
extern "C" void FUN_0054bf40();         // the levels are of several machines
extern "C" void FUN_0054bf50();
extern "C" int __stdcall FUN_00464530(const Type_0046a2b0 *settings);

// The random numbers, the same on every machine
extern "C" int g_random_state;
extern "C" int DAT_00757138;
extern "C" int LSDAT_00775eb0;
extern "C" int g_land_random_state;
extern "C" int LSDAT_00775eb8;
extern "C" int LSDAT_00775ebc;
extern "C" int LSDAT_00775ec0;

// The machines' ticks and what they send each other for them
struct Type_00a3e838 {
    int field_0;
    int field_4;
    int field_8;
    int field_c;
    int field_10;
    int field_14;
    int field_18;
    int field_1c[16];                   // by place
    Type_0064d910 field_5c;             // the orders awaited,
    Type_0064d910 field_70;             // and those of the ticks to come
};

struct Step {                           // field_70's elements
    int field_0;
    int field_4;
    BYTE field_8;
    WORD field_a;                       // the places that have answered, in bits
    int field_c;
    int field_10;
};

extern "C" Type_00a3e838 DAT_00a3e838;

// The place of a player, by its number
static __forceinline BYTE place_of(int player)
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].field_0 == player)
            return g_session_players.elements[i].field_18;
    return 0xff;
}

// An empty one put after the players, for which the array grows (MFC's SetAtGrow)
static __forceinline void add_player()
{
    int index = g_session_players.count;
    Type_0064c990 player;
    Type_0064c990 copy(player);
    if (index >= g_session_players.count)
        g_session_players.FUN_0064c990(index + 1, -1, 1);
    g_session_players.elements[index].LS_0065d8c0(copy);
}

// A text of bytes, let go of at the end
struct OwnName : public ByteText {
    __forceinline OwnName() { init(); }
    __forceinline ~OwnName() { release(); }
};

// The host's own player, the first of the session, and the empty game sent.
// Not the host's: nothing but its name read
extern "C" int __stdcall make_host_player(int host)
{
    OwnName name;
    if (g_turn_flags & TURNS_LOBBY) {
        ByteText bytes;
        bytes.copy(&DAT_00789da8);
        name.ref(&bytes);
        bytes.release();
    } else {
        ByteText bytes;
        WideText own;
        own.copy(&DAT_00789db4);
        name.ref(own.to_bytes(&bytes));
        bytes.release();
        own.release();
    }
    if (host) {
        add_player();
        g_session_players.elements->field_4.ref(&name);
        g_session_players.elements->field_8 = 0;
        g_session_players.elements->field_0 = g_own_player;
        SYSTEMTIME system;
        union {
            FILETIME file;
            __int64 value;
        } time;
        GetSystemTime(&system);
        SystemTimeToFileTime(&system, &time.file);
        g_session_players.elements->field_10 = time.value;
        g_session_players.elements->field_18 = 7;
        DAT_00a3e9dc = 1;

        unsigned char *bytes = 0;
        int size = 0;
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        SessionGame game;
        game.FUN_0063b7f0(&stream);
        for (int i = 0; i < g_session_players.count; i++) {
            write_number(&stream, g_session_players.elements[i].field_0);
            write_text(&stream, g_session_players.elements[i].field_4.buffer->text);
        }
        write_number(&stream, 0);
        write_number(&stream, 0);
        if (!stream.FUN_006eef90())
            return 0;
        if (bytes) {
            if (!FUN_00696a20(bytes, size))
                return 0;
            deallocate(bytes);
        }
    }
    return 1;
}

extern "C" int __stdcall FUN_0063cc90(Type_0046a2b0 *start, int host)
{
    FUN_0054bf40();
    FUN_0054bf50();
    g_random_state = 1;
    DAT_00757138 = 1;
    LSDAT_00775eb0 = 1;
    g_land_random_state = 1;
    LSDAT_00775eb8 = 1;
    LSDAT_00775ebc = 1;
    LSDAT_00775ec0 = 1;
    int i;
    for (i = 0; i < 15; i++) {
        int kind = start->field_0[i] & 0x1f;
        if (kind != 0x10 && kind != 0x11)
            g_session_players.elements[kind].field_18 = (BYTE)i;
    }
    DAT_00a3ea1c = 0;
    for (i = 0; i < g_session_players.count; i++) {
        int attempt;
        for (attempt = 1; attempt <= 4; attempt++) {
            DWORD flags = 0;
            if (network_player_flags(g_session_players.elements[i].field_0, &flags) == 0) {
                DAT_00a3ea1c |= 1 << g_session_players.elements[i].field_18;
                if (flags == NETWORK_HOST)
                    DAT_00a3ea18 = g_session_players.elements[i].field_0;
                break;
            }
        }
        if (attempt > 4) {
            DAT_00a3ea1c |= 1 << g_session_players.elements[i].field_18;
            if (i == 0)
                DAT_00a3ea18 = g_session_players.elements[0].field_0;
        }
    }
    DAT_00a3ea1c = ~DAT_00a3ea1c;
    g_turn_flags = (g_turn_flags & ~0xf) | (host ? 0xc : 0xd) | 0x200;
    DAT_00a3e838.field_8 = 0;
    memset(&DAT_00a3e838.field_10, 0, 19 * sizeof(int));
    DAT_00a3e838.field_0 = 0;
    DAT_00a3e838.field_4 = 0;
    DAT_00a3e838.field_18 = 1;
    DAT_00a3e838.field_14 = 1;
    DAT_00a3e838.field_10 = 1;
    DAT_00a3e838.field_c = 2;
    if (host) {
        for (i = 0; i < 16; i++)
            DAT_00a3e838.field_1c[i] = 1;
    } else {
        DAT_00a3e838.field_1c[0] = 1;
    }
    DAT_00a3e838.field_5c.FUN_0064d910(0, -1, 1);
    DAT_00a3e838.field_70.FUN_0064d910(0, -1, 1);
    Step step;
    step.field_0 = 0;
    step.field_10 = 0;
    step.field_c = 0;
    step.field_8 = 0;
    step.field_a = (WORD)(1 << place_of(g_own_player)) | DAT_00a3ea1c;
    int index = DAT_00a3e838.field_70.count;
    array_set_size(&DAT_00a3e838.field_70, index + 1);
    *(Step *)&DAT_00a3e838.field_70.elements[index] = step;
    FUN_00464530(start);
    return 1;
}
