// A network game for the harness (tools/netplay.py): the session's page without
// a hand on the mouse. The host chooses the map by its line in the list and starts
// once so many are ready; a guest's page needs nobody.
//
//   MOON_NET_START=N   the host starts when N players are ready, itself counted
//   MOON_NET_MAP=N     the map's line, from 0
#include <windows.h>
#include <stdlib.h>
#include "../../src/setuppage.h"
#include "../../src/network.h"
#include "../../src/turnflags.h"
#include "../../hook/trace.h"

extern "C" DWORD g_turn_flags;
extern "C" PlayersArray g_session_players;

static int number(const char *name, int none)
{
    const char *text = getenv(name);
    return text ? atoi(text) : none;
}

// Each frame, on the main thread
void net_game_frame()
{
    static const int wanted = number("MOON_NET_START", 0);
    static const int map = number("MOON_NET_MAP", -1);
    static bool chosen, started;
    Dialog *page = g_game_setup.session_page;
    if (!wanted || started || !page || (g_turn_flags & 0xf) != TURNS_NETWORK || !g_turns_mutex)
        return;
    if (!chosen) {
        chosen = true;
        if (map >= 0) {
            ((ListControl *)page->control(MAPS_ID))->select_line(map);
            page->message(0x11, MAPS_ID, map);
        }
        return;
    }
    int ready = 0;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    for (int i = 0; i < g_session_players.count; i++)
        ready += g_session_players.elements[i].player_flags == 7;
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    if (ready < wanted)
        return;
    started = true;
    say("the network game starts\n");
    page->message(0, 0x108, 0);
}
