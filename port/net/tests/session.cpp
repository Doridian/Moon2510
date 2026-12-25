// port/net/session.cpp against players that send what they like: a link.h of this file's own
// stands for the connection, and nothing of the game's is in the program. By hand, from the
// tree's root, while tools/hub.py doesn't run it:
//   g++ $(python3 -c "import sys; sys.path.insert(0, 'tools'); import port; \
//       print(*port.flags('g++', 64))") -w -O1 -g -no-pie port/net/tests/session.cpp \
//       -Wl,--unresolved-symbols=ignore-all -o build/session-test && build/session-test
// (What the rest of session.cpp asks of the game stays unresolved, and isn't called.)
#include "../session.cpp"

#include <stdarg.h>
#include <stdio.h>

static const int OTHER = 2;                 // the guest that sends
static const int SENT = 400, SIZE = 0x20000; // 50 MB: 13 seconds of what the hub lets one send

static int g_step;

extern "C" {
DWORD g_turn_flags;
HANDLE DAT_00a3e9a8;
int link_own_player(void) { return 1; }
int link_host_player(void) { return 1; }
int link_description(void *, int) { return 0; }
int link_put_out(int) { return 1; }
BOOL __stdcall SetEvent(HANDLE) { return 1; }

int link_next(LinkEvent *event, void *buffer, int size)
{
    static const char line[] = "host: I give up";
    memset(event, 0, sizeof *event);
    if (g_step > SENT + 1)
        return 0;
    event->player = OTHER;
    event->kind = !g_step ? LINK_CAME : g_step <= SENT ? LINK_MESSAGE : LINK_CHAT;
    event->size = !g_step ? 1 : g_step <= SENT ? SIZE : (int)sizeof line - 1;
    if (event->size > size)
        return -1;
    memset(buffer, FOR_SETUP, event->size);
    if (event->kind == LINK_CHAT)
        memcpy(buffer, line, event->size);
    else if (event->kind == LINK_MESSAGE)
        event->value = 1;
    g_step++;
    return 1;
}
}

namespace platform {
void note(const char *, ...) {}
}

int main()
{
    bool good = true;
    g_first_host = 1;
    g_host = 1;
    g_running = true;
    std::thread listener(listen_to_link);
    TurnTransport &transport = g_transport;
    // As the receiving thread does in a game that runs: it takes every message, and of a
    // MESSAGE_DATA only notes that there's one (FUN_0069b640); what it's of is read on the
    // setup's page alone
    alignas(16) static BYTE room[0x1000];
    DWORD from = 0, to = 0, size;
    int taken = 0, chat_from = -1;
    while (chat_from < 0) {
        size = sizeof room;
        LONG result = transport.Receive(&from, &to, 1, room, &size);
        if (result == TRANSPORT_NO_MESSAGES) {
            struct timespec time = {0, 1000000};
            nanosleep(&time, 0);
            continue;
        }
        taken++;
        g_turn_flags |= TURNS_RUNNING;      // (the guest is in: the game begins)
        if (((Message *)room)->type == MESSAGE_CHAT)
            chat_from = (int)from;
    }
    size_t kept = 0;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_running = false;
        for (auto &player : g_setup)
            for (Bytes &one : player.second)
                kept += one.size();
    }
    listener.join();
    printf("%d messages taken; %zu MB of the setup's kept for a game that runs\n", taken, kept >> 20);
    if (kept > 16 << 20) {
        printf("BAD: a guest fills the host's memory\n");
        good = false;
    }
    const ChatMessage *chat = (const ChatMessage *)room;
    bool named = chat_from == OTHER;
    for (int field : chat->field_4)
        named |= field == OTHER;
    printf("a line of player %d's, who names itself host: the game is told it's from %d\n", OTHER, chat_from);
    if (!named) {
        printf("BAD: whose line it is, which the hub knows, isn't told\n");
        good = false;
    }
    return good ? 0 : 1;
}
