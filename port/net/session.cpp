// What the game asks of a network game's connection (src/network.h, src/turntransport.h),
// answered over port/net/link.h: DirectPlay's place in the original.
//
// link.h is only asked, never calls. A thread here (listen_to_link) takes what
// happened and puts it in a queue, and wakes the game's receiving thread
// (src/turnthread.cpp), which takes it from there by TurnTransport::Receive, the
// way it took DirectPlay's: messages by their sender, and news as messages from
// player 0. All that touches the game's own things runs on the game's threads.
//
// A message's first byte says which of two it is: a turn queue's, or one of the
// setup before a game. In the original those were DirectPlay's data of a player,
// of which only the last is kept. Here a player's come one by one, so that none
// is lost when two are sent quickly; of the host's state only the last counts.
#include <atomic>                       // (before windows.h, whose max is a macro)
#include <memory>

#include "link.h"
#include "session.h"
#include "pages.h"

#include "../platform/error.h"
#include "../platform/windows_objects.h"
#include "../runtime/pacelog.h"
#include "../runtime/runtime.h"
#include "../runtime/samegame.h"
#include "../../src/network.h"
#include "../../src/gamesetup.h"
#include "../../src/mission.h"
#include "../../src/state.h"
#include "../../src/turnlink.h"
#include "../../src/turnmessages.h"
#include "../../src/turns.h"

#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <stddef.h>
#include <string>
#include <thread>
#include <time.h>
#include <unistd.h>
#include <vector>

extern "C" {
extern DWORD g_turn_flags;
extern int g_deciding_player;
extern WORD g_places_without_machine;
extern PlayersArray g_session_players;
extern WideText g_player_name;                 // this player's name
extern const DWORD g_player_name_colours[16];
extern HANDLE g_lines_mutex;
extern HANDLE g_sender_end_event;
extern HANDLE g_turn_thread_wake_event;  // wakes the receiving thread,
extern HANDLE g_turn_thread;            // which is this,
extern DWORD g_turn_thread_id;          // by this id

int __stdcall make_host_player(int host);       // src/setupstart.cpp
unsigned __stdcall receive_and_send_messages(void *);  // the receiving thread
uintptr_t begin_thread(void *, unsigned, unsigned (*start)(void *), void *argument, unsigned,
                       unsigned *id);           // the C runtime's _beginthreadex
int __stdcall show_menu_page(int page);
int __stdcall end_game_with_text(const WCHAR *text);  // the game ended, with a text

// What a turn does, by whether this machine decides (src/turnqueue.cpp). They're
// set by start_deciding too, for one that decides from then on
extern int (__stdcall *g_take_transport_message)(const Message *message, int size);
extern int (__stdcall *g_take_turn_message)(const BYTE *message, int size, DWORD from);
extern int (__stdcall *g_write_turn_message)(BYTE **message, int *size, int *room);
extern int (__stdcall *g_make_turn)();
extern int (__stdcall *g_carry_out_turn)();
extern int (__stdcall *g_check_turn_tick)();
extern int (__stdcall *g_check_lost_machines)(BYTE machine);
int __stdcall take_transport_message_as_decider(const Message *message, int size);
int __stdcall take_message_as_decider(const BYTE *message, int size, DWORD from);
int __stdcall write_message_as_decider(BYTE **message, int *size, int *room);
int __stdcall make_turn();
int __stdcall carry_out_turn_as_decider();
int __stdcall check_tick_as_decider();
int __stdcall remove_lost_machines(BYTE machine);
int __stdcall take_transport_message_as_follower(const Message *message, int size);
int __stdcall take_message_as_follower(const BYTE *message, int size, DWORD from);
int __stdcall write_message_as_follower(BYTE **message, int *size, int *room);
int __stdcall carry_out_turn_as_follower();
int __stdcall check_tick_as_follower();
int __stdcall check_decider_is_there(int a);
}

// The setup and the turns each have a name of their own for one array's players
static_assert(sizeof(SessionPlayer) == sizeof(SessionMachine)
              && offsetof(SessionPlayer, name) == offsetof(SessionMachine, name)
              && offsetof(SessionPlayer, data_changed) == offsetof(SessionMachine, data_changed)
              && offsetof(SessionPlayer, last_heard) == offsetof(SessionMachine, last_heard)
              && offsetof(SessionPlayer, player_flags) == offsetof(SessionMachine, machine_number),
              "a player of the session is laid out in two ways");

namespace {

typedef std::vector<BYTE> Bytes;
typedef std::vector<WCHAR> Characters;        // with its 0
// (not of WCHAR: that's wchar_t made 16 bits wide, and the C++ library's own functions
// for its strings are for 32)
typedef std::u16string Line;

// DirectPlay's answers and bits that the game knows
const LONG FAILED_CALL = (LONG)0x80004005;
const LONG ON_ITS_WAY = (LONG)0x8000000a;
enum { SEND_SURE = 1, SEND_TELLS_NOT = 0x400 };

enum { FOR_SETUP = 1, FOR_TURNS = 2 };  // a message's first byte

// What the receiving thread is to get
struct News {
    DWORD from;                         // 0: `type` says what
    Bytes bytes;                        // a player's message
    DWORD type;                         // MESSAGE_*
    DWORD id;                           // whose
    DWORD flags;                        // one that's gone: NETWORK_HOST, it was the host
    int number;                         // a message sent, and whether it went
    LONG result;
    Characters text;                    // a name, or what's said:
    Line name, shown_name;              // by whom; empty once it's in the text
};

std::mutex g_lock;                      // these; no function of the game's is called with it held
std::deque<News> g_news;
size_t g_news_bytes;                    // how much is in them
std::map<DWORD, std::deque<Bytes>> g_setup;     // the setup's messages of each player, not read yet
Bytes g_state;                          // the host's, the last
std::map<DWORD, Characters> g_there;    // the others, and their names, which the hub says
std::set<int> g_parts;                  // files' parts on their way
int g_first_host;                       // who was the host as this program came, by the
                                        // connection's number,
DWORD g_host;                           // and who's the host now, by the game's
bool g_running;                         // the listening thread is to go on
int g_ended;                            // why the session is over: LINK_LOST's, 0: it isn't
bool g_told;                            // and the player knows

std::thread g_listener;
bool g_host_is_new;                     // and the player hasn't been told
std::string g_invite;                   // under the lock too: the hub can say another
std::string g_error;

// What another player can send faster than the game reads it. Beyond the news' limits
// the rest stays at the connection, which has limits of its own; a guest
// beyond the setup's is no program of ours
const size_t NEWS_MOST = 4096, NEWS_BYTES_MOST = 0x1000000;
const size_t SETUP_MOST = 256, SETUP_BYTES_MOST = 0x80000;

// Marks that turn a line around or can't be seen: one name could pass for another by them
bool is_hidden(unsigned c)
{
    return (c >= 0x7f && c <= 0x9f) || c == 0xad || c == 0x61c || (c >= 0x200b && c <= 0x200f)
        || (c >= 0x2028 && c <= 0x202e) || (c >= 0x2060 && c <= 0x206f) || c == 0xfeff;
}

// Texts between the connection's UTF-8 and the game's UTF-16. What makes no sense
// in one that came is a '?', a control character a blank, and what's hidden left out
Characters wide(const BYTE *at, size_t size)
{
    Characters made;
    for (const BYTE *end = at + size; at < end;) {
        unsigned c = *at++;
        int more = c < 0x80 ? 0 : c < 0xc2 ? -1 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : c < 0xf5 ? 3 : -1;
        if (more > 0)
            c &= 0x3f >> more;
        for (; more > 0 && at < end && (*at & 0xc0) == 0x80; more--)
            c = c << 6 | (*at++ & 0x3f);
        if (more || (c >= 0xd800 && c < 0xe000) || c > 0x10ffff)
            c = '?';
        if (is_hidden(c))
            continue;
        if (c >= 0x10000) {
            made.push_back((WCHAR)(0xd800 + ((c - 0x10000) >> 10)));
            c = 0xdc00 + ((c - 0x10000) & 0x3ff);
        }
        made.push_back((WCHAR)(c < ' ' ? ' ' : c));
    }
    made.push_back(0);
    return made;
}

std::string narrow(const WCHAR *text, size_t most)
{
    std::string made = platform::utf8_of(text);
    while (made.size() > most || (!made.empty() && made.size() == most && (made.back() & 0xc0) == 0xc0)) {
        while (!made.empty() && (made.back() & 0xc0) == 0x80)
            made.pop_back();
        if (!made.empty())
            made.pop_back();
    }
    return made;
}

// A player's number at the connection and in the game, where the session's first host
// is 1 (the server's player in DirectPlay, src/transfers.cpp counts on it). At
// a hub that runs by itself it can have another number; 1 is gone then
DWORD game_number(int player) { return player == g_first_host ? 1 : (DWORD)player; }
int link_number(DWORD player) { return player == 1 ? g_first_host : (int)player; }
DWORD own_number() { return game_number(link_own_player()); }

int int_at(const Bytes &bytes, size_t at)
{
    int value;
    memcpy(&value, &bytes[at], sizeof value);
    return value;
}

int send(DWORD to, int kind, const void *data, int size, bool sure)
{
    Bytes bytes(size + 1);
    bytes[0] = (BYTE)kind;
    memcpy(&bytes[1], data, size);
    return link_send(to ? link_number(to) : LINK_ALL, bytes.data(), (int)bytes.size(), sure);
}

// --- what comes ---------------------------------------------------------------------

size_t bytes_of(const News &news) { return news.bytes.size() + news.text.size() * sizeof(WCHAR); }

void add_news(News news)
{
    g_news_bytes += bytes_of(news);
    g_news.push_back(std::move(news));
}

News news_of(DWORD type, DWORD id)
{
    News news = {};
    news.type = type;
    news.id = id;
    return news;
}

// Whether players may still come: the description's first byte (src/setupnetwork.cpp)
bool is_open()
{
    BYTE described[LINK_DESCRIPTION_MOST];
    int size = link_description(described, sizeof described);
    return !(g_turn_flags & TURNS_RUNNING)
        && (size == 0 || described[0] == '0' || described[0] == '1' || described[0] == 'B' || described[0] == 'b');
}

// Whether a guest has no more of the setup's waiting than one of ours can have
bool has_room_for_setup(const std::deque<Bytes> &waiting, size_t more)
{
    for (const Bytes &one : waiting)
        more += one.size();
    return waiting.size() < SETUP_MOST && more <= SETUP_BYTES_MOST;
}

void take_message(const LinkEvent &event, const Bytes &bytes)
{
    DWORD from = game_number(event.player);
    if (bytes[0] == FOR_SETUP) {
        // Only the setup's pages read them
        if (g_turn_flags & TURNS_RUNNING)
            return;
        if (own_number() == 1 && !has_room_for_setup(g_setup[from], bytes.size())) {
            platform::log_line("the network: player %u is put out: too much of a setup", from);
            link_put_out(event.player);
            return;
        }
        // To the host anyone's, to a guest only the host's
        if (own_number() == 1)
            g_setup[from].emplace_back(bytes.begin() + 1, bytes.end());
        else if (from == 1)
            g_state.assign(bytes.begin() + 1, bytes.end());
        else
            return;
        add_news(news_of(MESSAGE_DATA, from));
    } else if (bytes[0] == FOR_TURNS && bytes.size() >= 9 && int_at(bytes, 1) == (int)bytes.size() - 1) {
        News news = {};
        news.from = from;
        news.bytes.assign(bytes.begin() + 1, bytes.end());
        add_news(news);
    } else {
        platform::note("the network: %d bytes of player %u's make no sense", (int)bytes.size(), from);
    }
}

Line line_of(const WCHAR *text)
{
    Line made;
    while (*text)
        made += (char16_t)*text++;
    return made;
}

Line line_of(const char *text) { return Line(text, text + strlen(text)); }

Line name_of(DWORD player) { return line_of(g_there[player].data()); }

// With its number, if another player has the same name
Line shown_name_of(DWORD player)
{
    Line name = name_of(player);
    bool twice = name.empty() || name == line_of(g_player_name.buffer->text);
    for (auto &other : g_there)
        twice |= other.first != player && name == line_of(other.second.data());
    return twice ? name + line_of((" (" + std::to_string(player) + ")").c_str()) : name;
}

// Whether the host has closed the session: it says so in the description, then puts
// everybody out (GameSetup::leave_session)
bool is_over()
{
    BYTE described[LINK_DESCRIPTION_MOST];
    return link_description(described, sizeof described) > 0 && described[0] == '3';
}

void take_event(const LinkEvent &event, const Bytes &bytes)
{
    DWORD player = event.player == LINK_ALL ? 0 : game_number(event.player);
    bool is_host = g_host == own_number();
    switch (event.kind) {
    case LINK_MESSAGE:
        if (g_there.count(player))
            take_message(event, bytes);
        break;
    case LINK_CAME:
        platform::log_line("the network: player %u came", player);
        if (is_host && !is_open()) {
            platform::log_line("the network: player %u is put out: the session is closed", player);
            link_put_out(event.player);
            break;
        }
        g_there[player] = wide(bytes.data(), bytes.size());
        if (is_host) {
            News news = news_of(MESSAGE_CREATED, player);
            news.text = g_there[player];
            add_news(news);
        }
        break;
    case LINK_GONE: {
        platform::log_line("the network: player %u is gone (%d)", player, event.value);
        g_setup.erase(player);
        if (!g_there.erase(player))
            break;
        News news = news_of(MESSAGE_DESTROYED, player);
        news.flags = player == g_host ? NETWORK_HOST : 0;
        add_news(news);
        if (player == 1 && !(g_turn_flags & TURNS_RUNNING))
            g_ended = 3;
        if (player == 1) {
            // The setup goes no further without it: its page looks for a state,
            // and there's none
            g_state.clear();
            add_news(news_of(MESSAGE_DATA, 1));
        }
        break;
    }
    case LINK_HOST_NOW:
        platform::note("the network: player %u is the host now", player);
        g_host = player;
        g_host_is_new = true;
        if (player == own_number())
            add_news(news_of(MESSAGE_HOST, player));
        break;
    case LINK_CHAT: {
        if (!g_there.count(player))
            break;
        News news = news_of(MESSAGE_CHAT, player);
        news.text = wide(bytes.data(), bytes.size());
        news.name = name_of(player);
        news.shown_name = shown_name_of(player);
        add_news(news);
        break;
    }
    case LINK_SENT: {
        int number = event.value < 0 ? -event.value : event.value;
        if (g_parts.erase(number)) {
            News news = news_of(MESSAGE_SENT, player);
            news.number = number;
            news.result = event.value < 0 ? FAILED_CALL : 0;
            add_news(news);
        }
        break;
    }
    case LINK_INVITE:
        g_invite.assign((const char *)bytes.data(), bytes.size());
        break;
    case LINK_LOST:
        platform::note("the network: the session is over (%d)", event.value);
        g_ended = event.value == 2 && is_over() ? 3 : event.value;
        g_state.clear();
        add_news(news_of(MESSAGE_DATA, 1));
        break;
    }
}

void listen_to_link()
{
    Bytes bytes(0x1000);
    std::unique_lock<std::mutex> lock(g_lock);
    while (g_running) {
        LinkEvent event;
        bool full = g_news.size() >= NEWS_MOST || g_news_bytes >= NEWS_BYTES_MOST;
        int come = full ? 0 : link_next(&event, bytes.data(), (int)bytes.size());
        if (come < 0) {
            bytes.resize(event.size);
            continue;
        }
        if (come) {
            size_t room = bytes.size();
            bytes.resize(event.size);
            take_event(event, bytes);
            bytes.resize(room);
            if (!g_news.empty())
                SetEvent(g_turn_thread_wake_event);
            continue;
        }
        lock.unlock();
        struct timespec time = {0, 2000000};
        nanosleep(&time, 0);
        lock.lock();
    }
}

// --- a line of chat -----------------------------------------------------------------

// The sender's program has put a name in front of its line, and could have put any, and
// the marks of a colour ("<0x00ff00ff>name:<*> text", or "name: text"; format_said_line,
// src/turnthread.cpp). So a line is taken apart here and made anew, with the
// name that the hub says it's from and the colour that the player has here

// Without marks: a "<<>" is a '<'
Line without_marks(const WCHAR *text)
{
    Line made;
    for (; *text; text++) {
        if (*text != '<') {
            made += (char16_t)*text;
        } else if (text[1] == '<' && text[2] == '>') {
            made += (char16_t)*text;
            text += 2;
        } else {
            while (text[1] && *text != '>')
                text++;
        }
    }
    return made;
}

Line with_marks_shown(const Line &text)
{
    Line made;
    for (char16_t c : text) {
        made += c;
        if (c == '<')
            made += line_of("<>");
    }
    return made;
}

Line said_by(const News &news)
{
    Line line = without_marks(news.text.data()), own = news.name + line_of(": ");
    if (line.compare(0, own.size(), own) == 0)
        line.erase(0, own.size());
    int colour = -1;
    for (int i = 0; g_turn_flags & TURNS_RUNNING && i < g_session_players.count; i++) {
        const SessionPlayer &one = g_session_players.elements[i];
        if ((DWORD)one.number == news.id && one.player_flags < 16 && g_players[one.player_flags])
            colour = g_players[one.player_flags]->colour;
    }
    bool coloured = colour >= 0 && colour < 16;
    Line made;
    if (coloured) {
        char mark[20];
        snprintf(mark, sizeof mark, "<0x%08x>", (unsigned)g_player_name_colours[colour]);
        made += line_of(mark);
    }
    return made + with_marks_shown(news.shown_name) + line_of(coloured ? ":<*> " : ": ") + with_marks_shown(line);
}

// --- what the game asks for -----------------------------------------------------------

template <class Record> Record *put_record(BYTE *data)
{
    memset(data, 0, sizeof(Record));
    return (Record *)data;
}

// A text at the end of a message, which points at it
const WCHAR *put_text(BYTE *at, const Characters &text)
{
    memcpy(at, text.data(), text.size() * sizeof(WCHAR));
    return (const WCHAR *)at;
}

DWORD size_of(const News &news)
{
    if (news.from)
        return (DWORD)news.bytes.size();
    switch (news.type) {
    case MESSAGE_CREATED:
    case MESSAGE_DESTROYED:
        return (DWORD)(sizeof(MachineMessage) + (news.text.size() + 1) * sizeof(WCHAR));
    case MESSAGE_CHAT:
        return (DWORD)(sizeof(ChatMessage) + sizeof(ChatText) + (news.text.size() + 1) * sizeof(WCHAR));
    case MESSAGE_DATA:
        return sizeof(DataMessage);
    case MESSAGE_SENT:
        return sizeof(SentMessage);
    }
    return sizeof(Message);
}

void write_news(const News &news, BYTE *data)
{
    if (news.from) {
        memcpy(data, news.bytes.data(), news.bytes.size());
        return;
    }
    switch (news.type) {
    case MESSAGE_CREATED:
    case MESSAGE_DESTROYED: {
        MachineMessage *message = put_record<MachineMessage>(data);
        message->kind = 1;
        message->id = news.id;
        message->name = put_text(data + sizeof *message, news.text.empty() ? Characters(1) : news.text);
        message->flags = news.flags;
        break;
    }
    case MESSAGE_CHAT: {
        ChatMessage *message = put_record<ChatMessage>(data);
        ChatText *chat = put_record<ChatText>(data + sizeof *message);
        chat->size = sizeof *chat;
        chat->text = put_text((BYTE *)(chat + 1), news.text);
        message->chat = chat;
        break;
    }
    case MESSAGE_DATA: {
        DataMessage *message = put_record<DataMessage>(data);
        message->kind = 1;
        message->id = news.id;
        break;
    }
    case MESSAGE_SENT: {
        SentMessage *message = put_record<SentMessage>(data);
        message->from = own_number();
        message->to = news.id;
        message->number = news.number;
        message->result = news.result;
        break;
    }
    default:
        put_record<Message>(data);
    }
    ((Message *)data)->type = news.type;
}

// The session as the game knows it. The slots nobody calls say so
class LinkTransport final : public TurnTransport {
#define UNUSED(slot) LONG __stdcall slot() override { return FAILED_CALL; }
    LONG __stdcall QueryInterface(const GUID &, void **) override { return FAILED_CALL; }
    DWORD __stdcall AddRef() override { return 1; }
    DWORD __stdcall Release() override { return 1; }
    UNUSED(slot_3) UNUSED(slot_4) UNUSED(slot_5) UNUSED(slot_6) UNUSED(slot_7) UNUSED(slot_8)
    UNUSED(slot_10) UNUSED(slot_11) UNUSED(slot_12) UNUSED(slot_13) UNUSED(slot_14) UNUSED(slot_15)
    UNUSED(slot_16) UNUSED(slot_17) UNUSED(slot_18) UNUSED(slot_19) UNUSED(slot_21) UNUSED(slot_22)
    UNUSED(slot_23) UNUSED(slot_24) UNUSED(slot_27) UNUSED(slot_28) UNUSED(slot_29) UNUSED(slot_30)
    UNUSED(slot_31) UNUSED(slot_32) UNUSED(slot_33) UNUSED(slot_34) UNUSED(slot_35) UNUSED(slot_36)
    UNUSED(slot_37) UNUSED(slot_38) UNUSED(slot_39) UNUSED(slot_41) UNUSED(slot_42) UNUSED(slot_43)
    UNUSED(slot_44) UNUSED(slot_45) UNUSED(slot_47) UNUSED(slot_48)
#undef UNUSED

    LONG __stdcall DestroyPlayer(DWORD id) override
    {
        platform::log_line("the network: player %u is put out by the game's turns", id);
        return link_put_out(link_number(id)) ? 0 : FAILED_CALL;
    }

    // Only two numbers are ever looked for in it, and nothing sets them (src/turnqueue.cpp)
    LONG __stdcall GetPlayerData(DWORD, BYTE *, DWORD *size, DWORD) override
    {
        *size = 0;
        return FAILED_CALL;
    }

    LONG __stdcall Receive(DWORD *from, DWORD *to, DWORD, BYTE *data, DWORD *size) override
    {
        std::lock_guard<std::mutex> lock(g_lock);
        if (g_news.empty())
            return TRANSPORT_NO_MESSAGES;
        News &news = g_news.front();
        if (!news.shown_name.empty()) {
            // (now, on the game's thread, with the turns' mutex held: the player's colour)
            Line line = said_by(news);
            g_news_bytes -= bytes_of(news);
            news.text.assign(line.c_str(), line.c_str() + line.size() + 1);
            g_news_bytes += bytes_of(news);
            news.shown_name.clear();
        }
        DWORD needed = size_of(news);
        bool fits = data && *size >= needed;
        *size = needed;
        if (!fits)
            return TRANSPORT_TOO_SMALL;
        write_news(news, data);
        *from = news.from;
        *to = own_number();
        g_news_bytes -= bytes_of(news);
        g_news.pop_front();
        return 0;
    }

    LONG __stdcall Send(DWORD, DWORD to, DWORD flags, const BYTE *data, DWORD size) override
    {
        return send(to, FOR_TURNS, data, (int)size, (flags & SEND_SURE) != 0) ? 0 : FAILED_CALL;
    }

    LONG __stdcall SendChatMessage(DWORD, DWORD to, DWORD, ChatText *chat) override
    {
        return link_chat(to ? link_number(to) : LINK_ALL, narrow(chat->text, LINK_CHAT_MOST).c_str()) ? 0 : FAILED_CALL;
    }

    LONG __stdcall GetPlayerFlags(DWORD id, DWORD *flags) override
    {
        std::lock_guard<std::mutex> lock(g_lock);
        if (id != own_number() && !g_there.count(id))
            return FAILED_CALL;
        *flags = id == g_host ? NETWORK_HOST : 0;
        return 0;
    }

    // One that's told of when it has gone is a file's part
    LONG __stdcall SendEx(DWORD, DWORD to, DWORD flags, const BYTE *data, DWORD size, DWORD, DWORD,
                          int *, int *number) override
    {
        std::lock_guard<std::mutex> lock(g_lock);
        int sent = send(to, FOR_TURNS, data, (int)size, (flags & SEND_SURE) != 0);
        if (!sent)
            return FAILED_CALL;
        if (number)
            *number = sent;
        if (!(flags & SEND_TELLS_NOT))
            g_parts.insert(sent);
        return ON_ITS_WAY;
    }

    LONG __stdcall GetMessageQueue(DWORD, DWORD, DWORD, int *count, DWORD *bytes) override
    {
        *count = link_waiting();
        if (bytes)
            *bytes = 0;
        return 0;
    }

    LONG __stdcall CancelMessage(int number, DWORD) override
    {
        return link_cancel(number) ? 0 : FAILED_CALL;
    }
};

LinkTransport g_transport;

void close_event(HANDLE &event)
{
    HANDLE closed = event;
    event = 0;
    if (closed)
        CloseHandle(closed);
}

}

// --- the session ----------------------------------------------------------------------

extern "C" {

// The session left (0x691130): the receiving thread ended, unless it's that one
// that asks. With the program's end the original gives up more, which the
// system does here
int __stdcall end_session(int)
{
    if (g_sender_end_event)
        SetEvent(g_sender_end_event);
    if (g_turn_thread && GetCurrentThreadId() != g_turn_thread_id) {
        WaitForSingleObject(g_turn_thread, INFINITE);
        close_event(g_turn_thread);
        g_turn_thread_id = 0;
    }
    g_transfers.set_size(0, -1, 1);
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_running = false;
    }
    if (g_listener.joinable())
        g_listener.join();
    link_close();
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_news.clear();
        g_news_bytes = 0;
        g_setup.clear();
        g_state.clear();
        g_there.clear();
        g_parts.clear();
        g_first_host = 0;
        g_host = 0;
    }
    g_own_player = 0;
    g_turn_flags &= ~0xf;
    close_event(g_turn_thread_wake_event);
    return 1;
}

int __stdcall send_to_others(const void *data, int size)
{
    DWORD to = g_own_player == 1 ? 0 : 1;       // the host's to all, a guest's to the host
    return send(to, FOR_SETUP, data, size, true) != 0;
}

// The host's state, as often as it's asked for
int __stdcall next_setup_message(void *buffer, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    if ((int)g_state.size() <= size)
        memcpy(buffer, g_state.data(), g_state.size());
    return (int)g_state.size();
}

// What a player has sent, one at a time. The game asks once for each news of it,
// but for several at once only once: so it's told again of the next
int __stdcall next_setup_message_of(int player, void *buffer, int size)
{
    DWORD id = g_session_players.elements[player].number;
    std::lock_guard<std::mutex> lock(g_lock);
    std::deque<Bytes> &waiting = g_setup[id];
    if (waiting.empty())
        return 0;
    int has = (int)waiting.front().size();
    if (has <= size)
        memcpy(buffer, waiting.front().data(), has);
    else
        platform::note("the network: %d bytes of player %u's setup are too many", has, id);
    waiting.pop_front();
    if (!waiting.empty()) {
        add_news(news_of(MESSAGE_DATA, id));
        SetEvent(g_turn_thread_wake_event);
    }
    return has <= size ? has : 0;
}

int __stdcall put_player_out(int player)
{
    int id = g_session_players.elements[player].number;
    if (id == g_own_player) {
        end_session(0);
        return 1;
    }
    SYSTEMTIME time;
    unsigned __int64 now;
    GetSystemTime(&time);
    SystemTimeToFileTime(&time, (FILETIME *)&now);
    platform::log_line("the network: player %d is put out by the setup, last heard of %lld ms ago", id,
                       (long long)(now - g_session_players.elements[player].last_heard) / 10000);
    g_session_players.elements[player].name.destroy();
    int moved = g_session_players.count - (player + 1);
    if (moved)
        memmove((void *)&g_session_players.elements[player], (void *)&g_session_players.elements[player + 1],
                moved * sizeof(SessionPlayer));
    g_session_players.count--;
    g_players_changed = 1;
    link_put_out(link_number(id));
    return 1;
}

// The session's description. One that doesn't fit isn't copied, and none of the
// callers looks: they get an empty one, of no kind of session
int __stdcall read_session_description(BYTE *buffer, int size)
{
    int has = link_description(buffer, size);
    if (has <= size)
        return has;
    if (size > 0)
        buffer[0] = 0;
    return 0;
}

int __stdcall set_session_description(const BYTE *buffer, int size) { return link_describe(buffer, size); }

// What a session found says of itself is its description, as it is
int __stdcall read_found_session_description(const char *text, BYTE *buffer, int size)
{
    int length = (int)strlen(text);
    if (length > size)
        length = size;
    memcpy(buffer, text, length);
    return length;
}

// The matchmaker's: there's none
void __stdcall send_lobby_line(const char *) {}
void __stdcall tell_lobby_of_game(int) {}
void __cdecl tell_matchmaker_left() {}
void take_connection_messages() {}

}

// The receiving thread and all it needs started, as the original does once it has
// made its player (0x6ad4e0)
static int begin(bool host)
{
    std::unique_lock<std::mutex> lock(g_lock);
    g_first_host = link_host_player();
    g_host = 1;
    // Whoever comes first at a hub that runs by itself is the host
    host = own_number() == 1;
    g_ended = 0;
    g_told = false;
    g_host_is_new = false;
    g_own_player = own_number();
    g_turn_transport = &g_transport;
    close_event(g_turn_thread_wake_event);
    close_event(g_sender_end_event);
    g_turn_thread_wake_event = CreateEventA(0, 0, 0, 0);
    g_sender_end_event = CreateEventA(0, 1, 0, 0);
    if (host) {
        g_take_transport_message = take_transport_message_as_decider;
        g_take_turn_message = take_message_as_decider;
        g_write_turn_message = write_message_as_decider;
        g_make_turn = make_turn;
        g_carry_out_turn = carry_out_turn_as_decider;
        g_check_turn_tick = check_tick_as_decider;
        g_check_lost_machines = remove_lost_machines;
    } else {
        g_take_transport_message = take_transport_message_as_follower;
        g_take_turn_message = take_message_as_follower;
        g_write_turn_message = write_message_as_follower;
        g_make_turn = []() -> int { return 1; };
        g_carry_out_turn = carry_out_turn_as_follower;
        g_check_turn_tick = check_tick_as_follower;
        g_check_lost_machines = [](BYTE machine) -> int { return check_decider_is_there(machine); };
    }
    g_running = true;
    lock.unlock();
    g_players_changed = 1;
    g_session_players.set_size(0, -1, 1);
    g_turn_flags = (g_turn_flags & ~0xf) | TURNS_NETWORK | (host ? 0 : TURNS_FOLLOWS);
    if (!make_host_player(host)) {
        g_error = "the connection was lost";
        end_session(0);
        return 0;
    }
    if (host) {
        // Open, but not until its page says so ('1'), and its name
        std::string said = "0" + narrow(g_player_name.buffer->text, LINK_NAME_MOST);
        link_describe(said.data(), (int)said.size());
    }
    unsigned id = 0;
    g_turn_thread = (HANDLE)begin_thread(0, 0, receive_and_send_messages, 0, 0, &id);
    g_turn_thread_id = id;
    // It makes what holds the turns, which the page takes at once
    while (!*(HANDLE volatile *)&g_lines_mutex)
        nanosleep((const struct timespec[]){{0, 1000000}}, 0);
    g_listener = std::thread([] { listen_to_link(); });
    return 1;
}

static std::string own_name()
{
    std::string name = narrow(g_player_name.buffer->text, LINK_NAME_MOST);
    return name.empty() ? "?" : name;
}

static std::string g_listens;           // where this program's own hub does

const char *moon_session_listens_only_at;

int moon_session_reachable()
{
    return g_listens.compare(0, 4, "127.") && g_listens.compare(0, 5, "[::1]") && g_listens.compare(0, 1, "/");
}

int moon_session_host(const char *listen)
{
    g_listens = listen;
    char invite[LINK_INVITE_MOST + 1];
    end_session(0);
    g_invite.clear();
    if (moon_session_listens_only_at)
        listen = moon_session_listens_only_at;
    if (!link_host(listen, own_name().c_str(), invite, sizeof invite)) {
        g_error = link_error();
        return 0;
    }
    g_invite = invite;
    int addresses = 1;
    for (char c : g_invite)
        addresses += c == ',';
    platform::log_line("an invite was made, for %d address%s", addresses, addresses == 1 ? "" : "es");
    return begin(true);
}

int moon_session_join(const char *invite)
{
    end_session(0);
    g_invite.clear();
    if (!link_join(invite, own_name().c_str())) {
        g_error = link_error();
        return 0;
    }
    return begin(false);
}

const char *moon_session_invite_instead;

int moon_session_invite(char *invite, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    return snprintf(invite, size, "%s", moon_session_invite_instead ? moon_session_invite_instead : g_invite.c_str());
}
const char *moon_session_error() { return g_error.c_str(); }

// --- on the main thread, each frame ------------------------------------------------------

extern "C" {
extern int g_view_layout;               // the menu is shown from 4 on
extern Dialog *g_main_menu_window;
int __stdcall show_message(const WCHAR *text);                  // a line shown in the game
int __stdcall load_profile(const WCHAR *name, int kind);        // a player's file read,
int __stdcall create_profile(const WCHAR *name, int kind);      // and made (src/profiles.cpp)
}

enum { SKIRMISH_PLAYER = 3 };           // a player's kind: neither campaign's
enum { HOST_PAGE = 0x86, GUEST_PAGE = 0x87 };   // pages of the skirmish's menu, 0x80

static std::string g_listen, g_joined, g_name;
static bool g_asked;
static bool g_hosts;
static bool g_page_due;                 // a guest's page, once there's something to show on it

void moon_session_ask(const char *listen, const char *invite, const char *name)
{
    g_listen = listen ? listen : "";
    g_joined = invite ? invite : "";
    g_hosts = listen != 0;
    g_name = name && *name ? name : "Player";
    g_asked = listen || invite;
}

// The first in a hub that runs by itself is the host, though it has joined
static void show_session_page()
{
    if ((g_turn_flags & 0xf) == TURNS_NETWORK)
        show_menu_page(HOST_PAGE);
    else
        g_page_due = true;
}

// The menu's join. The thread owns what it's given and what it says until it has ended
namespace {
struct Joining {
    std::string invite, name, error;
    bool joined = false;
    std::atomic<bool> over{false};
};
std::shared_ptr<Joining> g_joining;
bool g_join_unwanted;
}

void moon_session_join_begin(const char *invite)
{
    if (g_joining)
        return;
    end_session(0);
    g_page_due = false;
    g_invite.clear();
    g_join_unwanted = false;
    g_joining = std::make_shared<Joining>();
    g_joining->invite = invite;
    g_joining->name = own_name();
    std::thread([its = g_joining] {
        its->joined = link_join(its->invite.c_str(), its->name.c_str()) != 0;
        if (!its->joined)
            its->error = link_error();
        its->over = true;
    }).detach();
}

int moon_session_joining() { return g_joining != 0; }

int moon_session_join_end(const char **why)
{
    if (g_joining && g_joining->over) {
        std::shared_ptr<Joining> its = std::move(g_joining);
        g_joining.reset();
        if (g_join_unwanted) {
            if (its->joined)
                link_close();
            return JOIN_NOTHING;
        }
        if (!its->joined || !begin(false)) {
            if (!its->joined)
                g_error = its->error;
            platform::log_line("the session couldn't be joined");
            *why = g_error.c_str();
            return JOIN_FAILED;
        }
        show_session_page();
        return JOIN_DONE;
    }
    // A game that has begun has no page to go to
    BYTE described[LINK_DESCRIPTION_MOST];
    if (g_page_due && link_description(described, sizeof described) > 0 && described[0] == '2') {
        moon_session_join_give_up();
        return JOIN_TOO_LATE;
    }
    return JOIN_NOTHING;
}

void moon_session_join_give_up()
{
    g_join_unwanted = true;
    if (g_page_due) {
        g_page_due = false;
        end_session(0);
    }
}

// Told to the player. The log, which is what a player sends when something has gone wrong,
// gets words of its own: why a connection failed can have an address in it, and
// an invite is as good as a key
static void tell(const char *text, const char *logged)
{
    platform::log_line("%s", logged);
    Characters shown = wide((const BYTE *)text, strlen(text));
    if (g_turn_flags & TURNS_RUNNING)
        end_game_with_text(shown.data());  // it ends the game once it's read
    else
        show_message_box(shown.data(), 0, 0, 0, g_looks[58], 0, 0);
}

// The invite of a session asked for on the command's line, where the player sees it and
// nothing keeps it: a terminal, or a window of the game's
static void show_invite(const char *invite)
{
    if (isatty(STDOUT_FILENO)) {
        printf("The invite for the others:\n%s\n", invite);
        fflush(stdout);
        return;
    }
    Characters shown = wide((const BYTE *)invite, strlen(invite));
    show_message_box(shown.data(), 0, 0, 0, g_looks[58], 0, 0);
}
void (*moon_invite_to)(const char *invite) = show_invite;

static void begin_asked()
{
    Characters name = wide((const BYTE *)g_name.data(), g_name.size());
    if (!load_profile(name.data(), SKIRMISH_PLAYER)
        && !(create_profile(name.data(), SKIRMISH_PLAYER) && load_profile(name.data(), SKIRMISH_PLAYER))) {
        tell("Could not create the player.", "the player's file can't be made");
        return;
    }
    bool host = g_hosts;
    if (!(host ? moon_session_host(g_listen.c_str()) : moon_session_join(g_joined.c_str()))) {
        tell(moon_words_for(moon_session_error()), host ? "no session could be made" : "the session couldn't be joined");
        return;
    }
    if (host) {
        char made[LINK_INVITE_MOST];
        moon_session_invite(made, sizeof made);
        moon_invite_to(made);
    }
    show_session_page();
}

// A guest's page takes the session for lost if there's no state of the host's to be
// read. In DirectPlay whoever joined had the last one at once; here it's the
// next that the host sends, which it does when somebody comes. And the host
// may not have its own page yet, which is what opens the session
static bool can_show_guest_page()
{
    std::lock_guard<std::mutex> lock(g_lock);
    BYTE described[LINK_DESCRIPTION_MOST];
    return !g_state.empty() && link_description(described, sizeof described) > 0
        && (described[0] == '1' || described[0] == 'B' || described[0] == 'b');
}

// In a game the line that says who has left comes with the turns; this one, that it goes on
static void tell_of_new_host()
{
    Line said;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        if (!g_host_is_new)
            return;
        g_host_is_new = false;
        if (!(g_turn_flags & TURNS_RUNNING))
            return;
        if (g_host == own_number()) {
            said = u"The host has left. You are the new host.";
        } else {
            said = u"The host has left. New host: ";
            said += name_of(g_host);
        }
    }
    platform::log_line("the network: the host has left, this machine is %s", g_host == own_number()
                       ? "the new one" : "a guest of the new one");
    show_message((const WCHAR *)said.c_str());
}

void moon_net_frame()
{
    moon_pace_frame();
    tell_of_new_host();
    if (g_asked && g_view_layout >= 4 && g_main_menu_window) {
        g_asked = false;
        begin_asked();
    }
    moon_pages_frame();
    if (g_page_due && can_show_guest_page()) {
        g_page_due = false;
        show_menu_page(GUEST_PAGE);
    }
    int ended;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        ended = g_told ? 0 : g_ended;
        g_told |= ended != 0;
    }
    if (ended) {
        g_page_due = false;
        std::string said = ended == 3 ? "The host has left the game."
            : ended == 2 ? "You were removed from the game."
            : "Connection lost.";
        if (ended == 2 && !(g_turn_flags & TURNS_RUNNING) && *moon_what_was_missing())
            said += std::string(" ") + moon_what_was_missing();
        const char *why = said.c_str();
        if (moon_pages_session_over(why))
            platform::log_line("%s", why);
        else
            tell(why, why);
    }
}

// A line said, put at the end of the page's list (0x6a3880)
extern "C" int __stdcall add_chat_line(ListControl *list, const WCHAR *text, int colour)
{
    list->append(text, colour);
    return 1;
}
