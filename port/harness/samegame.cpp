// A session whose players haven't the same game, and one that asks for files
// (tools/same_check.py), by the session's page:
//
//   MOON_NET_PROGRAM=1    this program passes for one of another version
//   MOON_NET_FILES=1      files are sent and taken, as in the original
//   MOON_NET_ASKS=ID      the host's page asks each player for its file of that id,
//   MOON_NET_SENDS=ID     and sends each its own of that id, whether it's asked or not
//   MOON_NET_LINES=1      what the page has among the players' lines goes to the log,
//                         and that it was cleared
#include <stdlib.h>
#include <string>
#include <windows.h>
#include "../platform/windows_objects.h"
#include "../runtime/samegame.h"
#include "../../src/network.h"
#include "../../src/setuppage.h"
#include "../../src/turnflags.h"
#include "../../src/state.h"
#include "../../hook/trace.h"

extern "C" DWORD g_turn_flags;
extern "C" PlayersArray g_session_players;

enum { LINES_ID = 0x55c };              // the page's
enum { SENT = 0x100, COMES = 0x200, OF_A_PLAYER = 0x10, NOT_ASKED = 0, BEGUN = 3 };     // FileTransfer's

static void say_lines(Dialog *page)
{
    static int said;
    ListControl *list = (ListControl *)page->control(LINES_ID);
    if (!list)
        return;
    if (list->texts.count < said) {
        said = 0;
        say("the page's lines are gone\n");
    }
    for (; said < list->texts.count; said++)
        say(("the page says: " + platform::utf8_of(list->texts.elements[said].chars()) + "\n").c_str());
}

// As the original's host has it for a file that it asked for, or that a guest did
static void add_transfers(const char *id, DWORD flags, int state)
{
    for (int i = 1; id && i < g_session_players.count; i++) {
        int player = g_session_players.elements[i].number;
        FileTransferArray &transfers = g_game_setup.transfers;
        int j = 0;
        while (j < transfers.count && transfers.elements[j].other_player != player)
            j++;
        if (j < transfers.count)
            continue;
        FileTransfer transfer = {};
        transfer.file_id = text_to_guid(id);
        transfer.other_player = player;
        transfer.transfer_flags = flags;
        transfer.transfer_state = state;
        transfer.transfer_number = state;
        transfers.add(transfer);
    }
}

// Each frame, on the main thread
void same_game_frame()
{
    static const bool changed = getenv("MOON_NET_PROGRAM") && (moon_program_sum[0] ^= 1, true);
    static const bool files = getenv("MOON_NET_FILES") && (moon_sends_files = true);
    static const char *const asks = getenv("MOON_NET_ASKS"), *const sends = getenv("MOON_NET_SENDS");
    static const bool lines = getenv("MOON_NET_LINES") != 0;
    (void)changed, (void)files;
    Dialog *page = g_game_setup.session_page;
    // (the page's gone with its buffer)
    if (!page || !g_game_setup.message_buffer || !(g_turn_flags & TURNS_NETWORK) || g_turn_flags & TURNS_RUNNING || !g_turns_mutex)
        return;
    if (lines)
        say_lines(page);
    if (!asks && !sends)
        return;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    add_transfers(asks, COMES | OF_A_PLAYER, NOT_ASKED);
    add_transfers(sends, SENT | OF_A_PLAYER, BEGUN);
    ReleaseSemaphore(g_turns_mutex, 1, 0);
}
