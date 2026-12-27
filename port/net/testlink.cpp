// The connection of the tests (port/net/link.h) for programs on one machine: a
// Unix socket to the hub that tools/netplay.py has, which loses, delays and swaps
// messages by a seed. No use for playing: nothing is encrypted, and `listen` and
// the invite are only the socket's path, "test:PATH".
//
// What goes over the socket is little-endian: how many bytes follow (an int), a
// byte that says what they are, and its own, as listed below.
#include "link.h"

#include <condition_variable>
#include <deque>
#include <errno.h>
#include <fcntl.h>
#include <map>
#include <memory>
#include <mutex>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/socket.h>
#include <sys/un.h>
#include <thread>
#include <time.h>
#include <unistd.h>
#include <vector>

namespace {

typedef std::vector<unsigned char> Bytes;

// To the hub
enum {
    TO_HELLO = 1,                       // a byte, 1 for link_host; the name
    TO_SEND = 2,                        // to, the message's number, a byte: sure; the message
    TO_DATA = 3,                        // the data
    TO_PUT_OUT = 4,                     // the player
    TO_CHAT = 5,                        // to; the line
    TO_DESCRIBE = 6,                    // the description
    TO_BYE = 7
};
// And from it
enum {
    FROM_WELCOME = 64,                  // the own number, the host's
    FROM_REFUSED = 65,                  // why
    FROM_EVENT = 66,                    // kind, player, value; its bytes
    FROM_DESCRIPTION = 67               // the description
};
const size_t FRAME_MOST = LINK_MESSAGE_MOST + 64;

struct Frame {
    Bytes bytes;
    int number;                         // of link_send's, or 0
    int to;
    bool sure;
    bool begun;                         // some of it is written
};

struct Came {                           // from the hub, to be taken by link_next
    LinkEvent event;
    Bytes bytes;
    bool description;                   // no event: the description
};

struct Player {
    Bytes data;
};

struct Connection {
    int socket = -1;
    int wake[2] = {-1, -1};             // a byte here ends the thread's poll
    std::deque<Frame> out;
    std::deque<Came> in;
    Bytes reading;
    int own = 0, host = 0;
    std::string refused;
    bool closing = false, over = false;

    ~Connection()
    {
        for (int file : {socket, wake[0], wake[1]})
            if (file >= 0)
                close(file);
    }
};
typedef std::shared_ptr<Connection> Held;

std::mutex g_lock;                      // all of this and what's in a Connection
std::condition_variable g_changed;
Held g_link;
bool g_connecting, g_lost;
int g_own, g_host, g_last_number;
std::map<int, Player> g_players;        // as of the last event taken, this one too
Bytes g_description;
int g_leaving;                          // connections that still send what was sure
thread_local std::string g_error;

int fail(const std::string &why)
{
    g_error = why;
    return 0;
}

void put(Bytes &bytes, int number)
{
    for (int shift = 0; shift < 32; shift += 8)
        bytes.push_back((unsigned char)((unsigned)number >> shift));
}

int number_at(const unsigned char *at)
{
    return (int)(at[0] | at[1] << 8 | at[2] << 16 | (unsigned)at[3] << 24);
}

Frame frame(int kind, const Bytes &head, const void *data = 0, size_t size = 0)
{
    Frame made = {};
    put(made.bytes, (int)(1 + head.size() + size));
    made.bytes.push_back((unsigned char)kind);
    made.bytes.insert(made.bytes.end(), head.begin(), head.end());
    if (size)
        made.bytes.insert(made.bytes.end(), (const unsigned char *)data, (const unsigned char *)data + size);
    return made;
}

void wake(Connection &link)
{
    char byte = 0;
    ssize_t written = write(link.wake[1], &byte, 1);    // full: it wakes anyway
    (void)written;
}

void add_event(Connection &link, int kind, int player, int value, const unsigned char *data = 0,
               size_t size = 0)
{
    Came came = {};
    came.event.kind = kind;
    came.event.player = player;
    came.event.size = (int)size;
    came.event.value = value;
    came.bytes.assign(data, data + size);
    link.in.push_back(came);
}

// A frame from the hub; false: it makes no sense
bool take_frame(Connection &link, const unsigned char *at, size_t size)
{
    int kind = *at++;
    size--;
    switch (kind) {
    case FROM_WELCOME:
        if (size != 8 || link.own)
            return false;
        link.own = number_at(at);
        link.host = number_at(at + 4);
        return link.own > 0 && link.host > 0;
    case FROM_REFUSED:
        link.refused.assign((const char *)at, size);
        return false;
    case FROM_EVENT: {
        if (size < 12)
            return false;
        int event = number_at(at), player = number_at(at + 4), value = number_at(at + 8);
        size_t most = event == LINK_MESSAGE ? LINK_MESSAGE_MOST : event == LINK_CAME ? LINK_NAME_MOST
            : event == LINK_DATA ? LINK_DATA_MOST : event == LINK_CHAT ? LINK_CHAT_MOST : 0;
        if (event <= LINK_NOTHING || event > LINK_LOST || size - 12 > most
            || (event == LINK_MESSAGE && size == 12))
            return false;
        add_event(link, event, player, value, at + 12, size - 12);
        return event != LINK_LOST;
    }
    case FROM_DESCRIPTION: {
        if (size > LINK_DESCRIPTION_MOST)
            return false;
        Came came = {};
        came.description = true;
        came.bytes.assign(at, at + size);
        link.in.push_back(came);
        return true;
    }
    }
    return false;
}

bool read_some(Connection &link)
{
    unsigned char bytes[0x10000];
    ssize_t count = recv(link.socket, bytes, sizeof bytes, 0);
    if (count < 0)
        return errno == EAGAIN || errno == EINTR;
    if (!count)
        return false;
    link.reading.insert(link.reading.end(), bytes, bytes + count);
    size_t at = 0;
    while (link.reading.size() - at >= 4) {
        size_t size = (unsigned)number_at(&link.reading[at]);
        if (!size || size > FRAME_MOST)
            return false;
        if (link.reading.size() - at - 4 < size)
            break;
        if (!take_frame(link, &link.reading[at + 4], size))
            return false;
        at += 4 + size;
    }
    link.reading.erase(link.reading.begin(), link.reading.begin() + at);
    return true;
}

bool write_some(Connection &link)
{
    while (!link.out.empty()) {
        Frame &next = link.out.front();
        ssize_t count = send(link.socket, next.bytes.data(), next.bytes.size(), MSG_NOSIGNAL);
        if (count < 0)
            return errno == EAGAIN || errno == EINTR;
        next.begun = true;
        next.bytes.erase(next.bytes.begin(), next.bytes.begin() + count);
        if (!next.bytes.empty())
            return true;
        link.out.pop_front();
    }
    return true;
}

void run(Held held)
{
    Connection &link = *held;
    std::unique_lock<std::mutex> lock(g_lock);
    time_t end = 0;
    for (;;) {
        if (link.closing && !end)
            end = time(0) + 2;
        if (link.closing && (link.out.empty() || time(0) >= end))
            break;
        struct pollfd files[2] = {{link.socket, (short)(POLLIN | (link.out.empty() ? 0 : POLLOUT)), 0},
                                  {link.wake[0], POLLIN, 0}};
        lock.unlock();
        poll(files, 2, 200);
        char bytes[64];
        while (read(link.wake[0], bytes, sizeof bytes) > 0)
            ;
        lock.lock();
        bool good = true;
        if (files[0].revents & (POLLIN | POLLHUP | POLLERR))
            good = read_some(link);
        if (good)
            good = write_some(link);
        g_changed.notify_all();
        if (!good) {
            if (link.in.empty() || link.in.back().event.kind != LINK_LOST || link.in.back().description)
                add_event(link, LINK_LOST, 0, 1);
            break;
        }
    }
    link.over = true;
    if (link.closing)
        g_leaving--;
    shutdown(link.socket, SHUT_RDWR);
    g_changed.notify_all();
}

// What link_close left on its way gets a second at the program's end
void wait_for_leaving()
{
    std::unique_lock<std::mutex> lock(g_lock);
    g_changed.wait_for(lock, std::chrono::seconds(1), [] { return !g_leaving; });
}

void forget()
{
    if (g_link) {
        if (!g_link->over) {
            g_link->closing = true;
            g_leaving++;
            g_link->out.push_back(frame(TO_BYE, Bytes()));
            wake(*g_link);
        }
        g_link.reset();
    }
    g_lost = false;
    g_own = g_host = g_last_number = 0;
    g_players.clear();
    g_description.clear();
}

int start(const char *path, const char *name, bool host)
{
    static std::once_flag once;
    std::call_once(once, [] { atexit(wait_for_leaving); });
    std::unique_lock<std::mutex> lock(g_lock);
    if (g_link || g_connecting)
        return fail("there's a session already");
    size_t size = name ? strlen(name) : 0;
    if (!size || size > LINK_NAME_MOST)
        return fail("a name has 1 to 64 bytes");
    struct sockaddr_un address = {};
    address.sun_family = AF_UNIX;
    if (!path || !*path || strlen(path) >= sizeof address.sun_path)
        return fail("not a socket's path");
    strcpy(address.sun_path, path);
    Held link = std::make_shared<Connection>();
    link->socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (link->socket < 0 || connect(link->socket, (struct sockaddr *)&address, sizeof address))
        return fail(std::string("no hub at ") + path + ": " + strerror(errno));
    if (pipe(link->wake))
        return fail(strerror(errno));
    // (each by itself: a Mac has no pipe2)
    for (int file : {link->socket, link->wake[0], link->wake[1]}) {
        fcntl(file, F_SETFL, O_NONBLOCK);
        fcntl(file, F_SETFD, FD_CLOEXEC);
    }
    link->out.push_back(frame(TO_HELLO, Bytes(1, host ? 1 : 0), name, size));
    // The thread takes none of the program's signals
    sigset_t all, before;
    sigfillset(&all);
    pthread_sigmask(SIG_SETMASK, &all, &before);
    std::thread(run, link).detach();
    pthread_sigmask(SIG_SETMASK, &before, 0);
    g_connecting = true;
    g_changed.wait_for(lock, std::chrono::seconds(15), [&] { return link->own || link->over; });
    g_connecting = false;
    if (!link->own || !link->refused.empty()) {
        if (!link->over) {
            link->closing = true;
            g_leaving++;
            link->out.clear();
        }
        return fail(!link->refused.empty() ? link->refused : "the hub doesn't answer");
    }
    g_link = link;
    g_own = link->own;
    g_host = link->host;
    g_players[g_own];
    return 1;
}

bool refused_to(int to)
{
    if (!g_link || g_lost)
        return !fail("no session");
    if (to != LINK_ALL && (to == g_own || !g_players.count(to)))
        return !fail("no such player");
    return false;
}

void queue(const Frame &made)
{
    g_link->out.push_back(made);
    wake(*g_link);
}

}

extern "C" {

int link_host(const char *listen, const char *name, char *invite, int invite_size)
{
    std::string text = std::string("test:") + (listen ? listen : "");
    if (!invite || invite_size <= (int)text.size())
        return fail("no room for the invite");
    if (!start(listen, name, true))
        return 0;
    strcpy(invite, text.c_str());
    return 1;
}

int link_join(const char *invite, const char *name)
{
    if (!invite || strncmp(invite, "test:", 5))
        return fail("not an invite");
    return start(invite + 5, name, false);
}

int link_own_player(void)
{
    std::lock_guard<std::mutex> lock(g_lock);
    return g_own;
}

int link_host_player(void)
{
    std::lock_guard<std::mutex> lock(g_lock);
    return g_host;
}

int link_send(int to, const void *data, int size, int sure)
{
    std::lock_guard<std::mutex> lock(g_lock);
    if (refused_to(to))
        return 0;
    if (!data || size <= 0 || size > LINK_MESSAGE_MOST)
        return fail("a message has 1 to 0x40000 bytes");
    size_t waiting = 0;
    for (const Frame &one : g_link->out)
        waiting += one.bytes.size();
    if (waiting + size > LINK_WAITING_MOST)
        return fail("too much waits already");
    Bytes head;
    put(head, to);
    put(head, ++g_last_number);
    head.push_back(sure ? 1 : 0);
    Frame made = frame(TO_SEND, head, data, size);
    made.number = g_last_number;
    made.to = to;
    made.sure = sure != 0;
    queue(made);
    return made.number;
}

int link_cancel(int message)
{
    std::lock_guard<std::mutex> lock(g_lock);
    if (!g_link)
        return fail("no session");
    for (auto one = g_link->out.begin(); one != g_link->out.end(); ++one) {
        if (one->number == message && one->sure && !one->begun) {
            add_event(*g_link, LINK_SENT, one->to, -message);
            g_link->out.erase(one);
            return 1;
        }
    }
    return fail("it has left");
}

int link_waiting(void)
{
    std::lock_guard<std::mutex> lock(g_lock);
    int count = 0;
    if (g_link)
        for (const Frame &one : g_link->out)
            count += one.number != 0;
    return count;
}

int link_next(LinkEvent *event, void *buffer, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    memset(event, 0, sizeof *event);
    while (g_link && !g_lost && !g_link->in.empty()) {
        Came &next = g_link->in.front();
        int player = next.event.player;
        if (next.description) {
            // The host's is what it said itself, whatever was on its way before
            if (g_host != g_own)
                g_description = next.bytes;
        } else if (next.event.kind != LINK_CAME && next.event.kind != LINK_SENT
                   && next.event.kind != LINK_LOST && next.event.kind != LINK_HOST_NOW
                   && !g_players.count(player)) {
            // An unsure message before its sender's LINK_CAME, or after its LINK_GONE
        } else {
            *event = next.event;
            if (event->size > size)
                return -1;
            if (event->size)
                memcpy(buffer, next.bytes.data(), event->size);
            switch (event->kind) {
            case LINK_CAME:
                g_players[player];
                break;
            case LINK_GONE:
                g_players.erase(player);
                break;
            case LINK_DATA:
                g_players[player].data = next.bytes;
                break;
            case LINK_HOST_NOW:
                g_host = player;
                break;
            case LINK_LOST:
                g_lost = true;
                break;
            }
            g_link->in.pop_front();
            return 1;
        }
        g_link->in.pop_front();
    }
    return 0;
}

int link_set_data(const void *data, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    if (!g_link || g_lost)
        return fail("no session");
    if (size < 0 || size > LINK_DATA_MOST || (size && !data))
        return fail("a player's data has up to 256 bytes");
    const unsigned char *bytes = (const unsigned char *)data;
    g_players[g_own].data.assign(bytes, bytes + size);
    queue(frame(TO_DATA, Bytes(), data, size));
    return 1;
}

int link_player_data(int player, void *buffer, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    auto found = g_players.find(player);
    if (found == g_players.end())
        return fail("no such player");
    int has = (int)found->second.data.size();
    if (has && has <= size)
        memcpy(buffer, found->second.data.data(), has);
    return has;
}

int link_put_out(int player)
{
    std::lock_guard<std::mutex> lock(g_lock);
    if (player == LINK_ALL || refused_to(player))
        return fail("no such player");
    if (g_host != g_own)
        return fail("only the host may");
    Bytes head;
    put(head, player);
    queue(frame(TO_PUT_OUT, head));
    return 1;
}

int link_chat(int to, const char *text)
{
    std::lock_guard<std::mutex> lock(g_lock);
    size_t size = text ? strlen(text) : 0;
    if (refused_to(to))
        return 0;
    if (!size || size > LINK_CHAT_MOST)
        return fail("a line has 1 to 1024 bytes");
    Bytes head;
    put(head, to);
    queue(frame(TO_CHAT, head, text, size));
    return 1;
}

int link_describe(const void *data, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    if (!g_link || g_lost || g_host != g_own)
        return fail("only the host may");
    if (size < 0 || size > LINK_DESCRIPTION_MOST || (size && !data))
        return fail("a description has up to 4096 bytes");
    const unsigned char *bytes = (const unsigned char *)data;
    g_description.assign(bytes, bytes + size);
    queue(frame(TO_DESCRIBE, Bytes(), data, size));
    return 1;
}

int link_description(void *buffer, int size)
{
    std::lock_guard<std::mutex> lock(g_lock);
    int has = (int)g_description.size();
    if (has && has <= size)
        memcpy(buffer, g_description.data(), has);
    return has;
}

void link_close(void)
{
    std::lock_guard<std::mutex> lock(g_lock);
    forget();
}

const char *link_error(void) { return g_error.c_str(); }

}
