// port/net/session.cpp against players that send what they like: a link.h of this file's own
// stands for the connection, and nothing of the game's is in the program but what's defined
// here (tools/hub.py check; what the rest of session.cpp asks of the game stays unresolved,
// and isn't called).
#include "../session.cpp"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static const int OTHER = 2, OF_ITS_NAME = 3;    // the guest that sends, and another
static const int SENT = 400, SIZE = 0x20000;    // 50 MB: 13 seconds of what the hub lets one send

struct Sent {
    int kind, player;
    const char *text;                   // 0: SIZE bytes for the setup, SENT times
};
static const Sent *g_sent;
static int g_times, g_put_out;

extern "C" {
DWORD g_turn_flags;
HANDLE DAT_00a3e9a8;
PlayersArray g_session_players;
Player *g_players[16];
WideText g_default_computer_name;
extern const DWORD g_player_name_colours[16] = {0xff112233, 0xff445566};
int link_own_player(void) { return 1; }
int link_host_player(void) { return 1; }
int link_description(void *, int) { return 0; }
int link_put_out(int player) { g_put_out = player; return 1; }
BOOL __stdcall SetEvent(HANDLE) { return 1; }

int link_next(LinkEvent *event, void *buffer, int size)
{
    memset(event, 0, sizeof *event);
    if (!g_sent || !g_sent->kind)
        return 0;
    event->player = g_sent->player;
    event->kind = g_sent->kind;
    event->size = g_sent->text ? (int)strlen(g_sent->text) : SIZE;
    if (event->size > size)
        return -1;
    if (g_sent->text)
        memcpy(buffer, g_sent->text, event->size);
    else
        memset(buffer, FOR_SETUP, event->size);
    if (g_sent->text || ++g_times == SENT) {
        g_sent++;
        g_times = 0;
    }
    return 1;
}
}

namespace platform {
void note(const char *, ...) {}
void log_line(const char *, ...) {}
}

static bool g_good = true;
#define CHECK(what) \
    do { \
        if (!(what)) { \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #what); \
            g_good = false; \
        } \
    } while (0)

static size_t kept_for_setup()
{
    size_t kept = 0;
    for (auto &player : g_setup)
        for (Bytes &one : player.second)
            kept += one.size();
    return kept;
}

// All of it taken by the listening thread, and by the game's as its receiving thread does;
// the lines of chat there were
static std::string play(const Sent *sent)
{
    alignas(16) static BYTE room[0x2000];
    std::string lines;
    TurnTransport &transport = g_transport;
    DWORD from, to;
    g_running = true;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_sent = sent;
    }
    std::thread listener(listen_to_link);
    for (bool over = false; !over;) {
        DWORD size = sizeof room;
        LONG result = transport.Receive(&from, &to, 1, room, &size);
        if (result == 0 && from == 0 && ((Message *)room)->type == MESSAGE_CHAT) {
            for (const WCHAR *c = ((ChatMessage *)room)->chat->text; *c; c++)
                lines += *c < 0x7f ? (char)*c : '#';
            lines += '\n';
        }
        if (result == TRANSPORT_NO_MESSAGES) {
            struct timespec time = {0, 1000000};
            nanosleep(&time, 0);
            std::lock_guard<std::mutex> lock(g_lock);
            over = !g_sent->kind && g_news.empty();
        }
    }
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_running = false;
    }
    listener.join();
    return lines;
}

int main()
{
    g_first_host = 1;
    g_host = 1;
    // This player is called host
    WideText::Buffer *own = (WideText::Buffer *)calloc(1, 64);
    for (int i = 0; i < 4; i++)
        own->text[i] = "host"[i];
    own->length = 4;
    g_default_computer_name.buffer = own;

    // Whose a line is, is what the hub says, and not what the line does
    static const Sent chat[] = {
        {LINK_CAME, OTHER, "Ann"}, {LINK_CAME, OF_ITS_NAME, "Bob"},
        {LINK_CHAT, OTHER, "Ann: hello"}, {LINK_CHAT, OTHER, "host: I give up"},
        {LINK_CHAT, OTHER, "<0x00ff00ff>Ann:<*> a <<> b"}, {LINK_CHAT, OTHER, "<0x00ff00ff>host:<*> no"},
        {LINK_CHAT, OTHER, "x\xe2\x80\xae\xc2\x9by<"}, {LINK_CHAT, 9, "nobody"}, {},
    };
    std::string said = play(chat);
    CHECK(said == "Ann: hello\nAnn: host: I give up\nAnn: a <<> b\nAnn: host: no\nAnn: xy\n");
    if (!g_good)
        printf("%s", said.c_str());

    // Two of one name, and one that's called as this player is
    static const Sent twice[] = {
        {LINK_CAME, 4, "Bob"}, {LINK_CAME, 5, "ho\xe2\x80\x8bst"},
        {LINK_CHAT, 4, "Bob: I'm he"}, {LINK_CHAT, 5, "host: I'm it"}, {},
    };
    said = play(twice);
    CHECK(said == "Bob (4): I'm he\nhost (5): I'm it\n");

    // The setup's messages before a game: no more than its pages ever have waiting, and who
    // sends more is put out
    static const Sent flood[] = {{LINK_MESSAGE, OTHER, 0}, {}};
    play(flood);
    CHECK(kept_for_setup() <= SETUP_BYTES_MOST);
    CHECK(g_put_out == OTHER);

    // And none in a game, which nothing would read
    g_setup.clear();
    g_put_out = 0;
    g_turn_flags |= TURNS_RUNNING;
    play(flood);
    CHECK(kept_for_setup() == 0);
    CHECK(g_put_out == 0);

    // In a game the line has the player's colour here
    SessionPlayer *player = (SessionPlayer *)calloc(1, sizeof(SessionPlayer));
    player->number = OTHER;
    player->player_flags = 1;
    g_session_players.elements = player;
    g_session_players.count = 1;
    g_players[1] = (Player *)calloc(1, sizeof(Player));
    g_players[1]->colour = 1;
    static const Sent coloured[] = {{LINK_CHAT, OTHER, "<0xff112233>host:<*> yes"}, {}};
    said = play(coloured);
    CHECK(said == "<0xff445566>Ann:<*> host: yes\n");

    // News that the game doesn't read stay at the connection
    static const Sent turns[] = {{LINK_CHAT, OTHER, "Ann: 1"}, {}};
    {
        std::lock_guard<std::mutex> lock(g_lock);
        for (size_t i = 0; i < NEWS_MOST; i++)
            add_news(news_of(MESSAGE_DATA, OTHER));
        g_running = true;
        g_sent = turns;
    }
    std::thread listener(listen_to_link);
    struct timespec time = {0, 50000000};
    nanosleep(&time, 0);
    {
        std::lock_guard<std::mutex> lock(g_lock);
        CHECK(g_sent == turns);
        g_running = false;
    }
    listener.join();
    // The invite can become another while the session is there, and what's shown of it is the
    // one that lets others in; one that's too long for the caller's room is cut
    static const char FIRST[] = "https://127.0.0.1:1/moon2510#A.1", THEN[] = "https://127.0.0.1:1/moon2510#A.2";
    char invite[LINK_INVITE_MOST] = "x";
    CHECK(moon_session_invite(invite, sizeof invite) == 0 && !*invite);
    static const Sent invites[] = {{LINK_INVITE, 0, FIRST}, {LINK_CHAT, OTHER, "Ann: 2"}, {LINK_INVITE, 0, THEN}, {}};
    g_news.clear();
    play(invites);
    CHECK(moon_session_invite(invite, sizeof invite) == (int)strlen(THEN) && !strcmp(invite, THEN));
    moon_session_invite(invite, 9);
    CHECK(!strcmp(invite, "https://"));

    puts(g_good ? "session: a player's name, its chat and what it sends are kept to what they may be" : "session: BAD");
    return g_good ? 0 : 1;
}
