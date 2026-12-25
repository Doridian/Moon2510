// port/net/hublink.cpp and the hub's library in programs of their own (tools/hub.py
// check): two in a session, and what the library leaves of the program it's in. One
// argument, what to be: see main.
#include "../link.h"
#include "../../runtime/runtime.h"
#include <dirent.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <thread>
#include <unistd.h>

static void check(bool good, const char *what, int line)
{
    if (!good) {
        fprintf(stderr, "hublink: line %d: %s (%s)\n", line, what, link_error());
        exit(1);
    }
}
#define CHECK(good) check(good, #good, __LINE__)

// What a call of link.h's has to leave as it was
struct State {
    unsigned short x87;
    unsigned sse;
    sigset_t blocked;
    struct sigaction handlers[NSIG];
};

static void read_state(State &state)
{
    memset(&state, 0, sizeof state);
    __asm__ __volatile__("fnstcw %0\n\tstmxcsr %1" : "=m"(state.x87), "=m"(state.sse));
    pthread_sigmask(SIG_SETMASK, 0, &state.blocked);
    for (int number = 1; number < NSIG; number++)
        if (number != SIGURG) {
            sigaction(number, 0, &state.handlers[number]);
            state.handlers[number].sa_flags &= ~0x04000000;     // SA_RESTORER: the C library's own
        }
}

static void check_state(const State &before, const char *call, int line)
{
    static thread_local State now;
    read_state(now);
    check(now.x87 == before.x87, "the x87's control word", line);
    check(now.sse == before.sse, "MXCSR", line);
    for (int number = 1; number < NSIG; number++) {
        check(sigismember(&now.blocked, number) == sigismember(&before.blocked, number), "the blocked signals", line);
        if (now.handlers[number].sa_sigaction != before.handlers[number].sa_sigaction
            || now.handlers[number].sa_flags != before.handlers[number].sa_flags)
            fprintf(stderr, "hublink: signal %d: handler %p, flags %#x before, %p, %#x after\n", number,
                    (void *)before.handlers[number].sa_sigaction, before.handlers[number].sa_flags,
                    (void *)now.handlers[number].sa_sigaction, now.handlers[number].sa_flags);
        check(now.handlers[number].sa_sigaction == before.handlers[number].sa_sigaction
              && now.handlers[number].sa_flags == before.handlers[number].sa_flags, call, line);
    }
}

template <typename Call> static auto kept(Call call, const char *text, int line)
{
    static thread_local State before;
    read_state(before);
    auto result = call();
    check_state(before, text, line);
    return result;
}
#define KEPT(call) kept([&] { return call; }, "a signal's handler", __LINE__)

// Control words that neither Go nor the C library would set: single precision and
// rounding down, no denormals in SSE, and a signal blocked
static void set_strange_state()
{
    unsigned short x87 = 0x047f;
    unsigned sse = 0xbf80;
    __asm__ __volatile__("fldcw %0\n\tldmxcsr %1" : : "m"(x87), "m"(sse));
    sigset_t blocked;
    sigemptyset(&blocked);
    sigaddset(&blocked, SIGUSR1);
    pthread_sigmask(SIG_BLOCK, &blocked, 0);
}

static int threads()
{
    int count = 0;
    DIR *tasks = opendir("/proc/self/task");
    while (dirent *entry = readdir(tasks))
        count += entry->d_name[0] != '.';
    closedir(tasks);
    return count;
}

static unsigned char room[LINK_MESSAGE_MOST];

static LinkEvent next()
{
    LinkEvent event;
    for (int i = 0; i < 10000; i++) {
        if (KEPT(link_next(&event, room, sizeof room)))
            return event;
        usleep(1000);
    }
    check(false, "an event in ten seconds", __LINE__);
    return event;
}

static LinkEvent expect(int line, int kind, int player, int value, int size)
{
    LinkEvent event = next();
    if (event.kind != kind || event.player != player || event.value != value || event.size != size) {
        fprintf(stderr, "hublink: line %d: event %d, player %d, value %d, size %d\n", line, event.kind,
                event.player, event.value, event.size);
        exit(1);
    }
    return event;
}
#define EXPECT(...) expect(__LINE__, __VA_ARGS__)

static void fill(unsigned char *bytes, int size)
{
    for (int i = 0; i < size; i++)
        bytes[i] = (unsigned char)(i * 7 + i / 251);
}

static bool filled(const unsigned char *bytes, int size)
{
    for (int i = 0; i < size; i++)
        if (bytes[i] != (unsigned char)(i * 7 + i / 251))
            return false;
    return true;
}

static char invite[LINK_INVITE_MOST];       // the host's

static void host_session(const char *listen, bool first)
{
    char small[20];
    CHECK(!KEPT(link_host(listen, "host", small, sizeof small)));
    CHECK(KEPT(link_host(listen, "host", invite, sizeof invite)));
    CHECK(!KEPT(link_host(listen, "host", invite, sizeof invite)) && strstr(link_error(), "already"));
    CHECK(KEPT(link_own_player()) == 1 && KEPT(link_host_player()) == 1);
    CHECK(KEPT(link_describe("a session", 9)) && KEPT(link_set_data("red", 3)));
    usleep(100000);
    printf("%s\n", invite);
    fflush(stdout);
    EXPECT(LINK_CAME, 2, 0, 5);
    CHECK(!memcmp(room, "guest", 5));
    if (!first)
        return;
    // From another thread, as the game's own does
    int number = 0;
    std::thread([&number] {
        set_strange_state();
        static unsigned char large[LINK_MESSAGE_MOST];
        fill(large, sizeof large);
        number = KEPT(link_send(2, large, sizeof large, 1));
        CHECK(!KEPT(link_send(2, large, sizeof large + 1, 1)));
        CHECK(!KEPT(link_send(7, large, 1, 1)));
    }).join();
    CHECK(number > 0);
    EXPECT(LINK_SENT, 0, number, 0);
    EXPECT(LINK_MESSAGE, 2, 1, LINK_MESSAGE_MOST);
    CHECK(filled(room, LINK_MESSAGE_MOST));
    EXPECT(LINK_CHAT, 2, 0, 5);
    EXPECT(LINK_MESSAGE, 2, 0, 1000);
    CHECK(filled(room, 1000));
    CHECK(KEPT(link_waiting()) == 0 && !KEPT(link_cancel(number)));
    EXPECT(LINK_GONE, 2, 1, 0);
}

static void read_invite(char *invite, int size)
{
    CHECK(fgets(invite, size, stdin) != 0);
    invite[strcspn(invite, "\n")] = 0;
}

static void guest_session()
{
    char invite[LINK_INVITE_MOST + 2];
    read_invite(invite, sizeof invite);
    CHECK(KEPT(link_join(invite, "guest")));
    CHECK(KEPT(link_own_player()) == 2 && KEPT(link_host_player()) == 1);
    char bytes[16];
    CHECK(KEPT(link_description(bytes, sizeof bytes)) == 9 && !memcmp(bytes, "a session", 9));
    EXPECT(LINK_CAME, 1, 0, 4);
    EXPECT(LINK_DATA, 1, 0, 3);
    CHECK(KEPT(link_player_data(1, bytes, 2)) == 3 && KEPT(link_player_data(1, bytes, sizeof bytes)) == 3);
    CHECK(!memcmp(bytes, "red", 3));
}

static void guest()
{
    guest_session();
    LinkEvent event;
    for (int got = 0; got != -1; usleep(1000)) {        // one that doesn't fit stays
        got = KEPT(link_next(&event, room, 100));
        CHECK(got != 1);
    }
    CHECK(event.kind == LINK_MESSAGE && event.size == LINK_MESSAGE_MOST);
    EXPECT(LINK_MESSAGE, 1, 1, LINK_MESSAGE_MOST);
    CHECK(filled(room, LINK_MESSAGE_MOST));
    CHECK(!KEPT(link_put_out(1)) && !KEPT(link_describe("x", 1)) && !KEPT(link_chat(1, "\xff")));
    int number = KEPT(link_send(LINK_ALL, room, LINK_MESSAGE_MOST, 1));
    CHECK(number > 0);
    CHECK(KEPT(link_chat(LINK_ALL, "hello")));
    EXPECT(LINK_SENT, 0, number, 0);
    usleep(200000);             // (the chat before what may overtake it)
    CHECK(KEPT(link_send(1, room, 1000, 0)));
    usleep(200000);
    kept([] { link_close(); return 0; }, "a signal's handler", __LINE__);
    CHECK(!KEPT(link_own_player()) && !KEPT(link_send(1, room, 1, 1)));

    guest_session();
    EXPECT(LINK_LOST, 0, 2, 0);
    kept([] { link_close(); return 0; }, "a signal's handler", __LINE__);

    // The host closes, and in the last one its program just ends
    for (int i = 0; i < 2; i++) {
        guest_session();
        EXPECT(LINK_MESSAGE, 1, 1, 8);
        EXPECT(LINK_LOST, 0, 3, 0);
        CHECK(!KEPT(link_next(&event, room, sizeof room)) && !KEPT(link_send(1, room, 1, 1)));
        CHECK(KEPT(link_own_player()) == 2);
        kept([] { link_close(); return 0; }, "a signal's handler", __LINE__);
    }
}

static void host()
{
    host_session("127.0.0.1:0", true);
    kept([] { link_close(); return 0; }, "a signal's handler", __LINE__);
    // One that's put out had the invite: there's another then
    host_session("127.0.0.1:0", false);
    CHECK(KEPT(link_put_out(2)));
    EXPECT(LINK_GONE, 2, 2, 0);
    LinkEvent event = EXPECT(LINK_INVITE, 0, 0, (int)strlen(invite));
    const char *key = strrchr(invite, '.');
    CHECK(key && !memcmp(room, invite, key - invite) && memcmp(room, invite, event.size) != 0);
    kept([] { link_close(); return 0; }, "a signal's handler", __LINE__);
    host_session("[::1]:0", false);
    CHECK(KEPT(link_send(2, "farewell", 8, 1)));
    kept([] { link_close(); return 0; }, "a signal's handler", __LINE__);
    host_session("127.0.0.1:0", false);
    CHECK(KEPT(link_send(2, "farewell", 8, 1)));
}

static void without_session()
{
    LinkEvent event;
    int count = threads();
    CHECK(!KEPT(link_next(&event, room, sizeof room)) && event.kind == LINK_NOTHING);
    CHECK(!KEPT(link_own_player()) && !KEPT(link_host_player()) && !KEPT(link_waiting()));
    CHECK(!KEPT(link_send(LINK_ALL, "x", 1, 1)) && *link_error());
    link_close();
    CHECK(threads() == count);
    FILE *maps = fopen("/proc/self/maps", "r");
    char line[1000];
    while (fgets(line, sizeof line, maps))
        CHECK(!strstr(line, "moon2510-net"));
    fclose(maps);
}

#pragma GCC diagnostic ignored "-Winfinite-recursion"
static int __attribute__((noinline)) endless(volatile int *before)
{
    volatile int here[1000];
    here[0] = *before + 1;
    return endless(here) + here[1];
}

int main(int, char **arguments)
{
    const char *what = arguments[1];
    prctl(PR_SET_DUMPABLE, 0);          // no core files of faults that are meant
    moon_watch_faults();
    set_strange_state();
    without_session();
    char invite[LINK_INVITE_MOST];
    if (!strcmp(what, "before"))
        return 0;
    if (!strcmp(what, "refused")) {
        CHECK(!KEPT(link_host("127.0.0.1:0", "x", invite, sizeof invite)));
        char why[256];
        snprintf(why, sizeof why, "%s", link_error());
        puts(why);
        CHECK(strstr(why, "Playing over a network"));   // (words for a player)
        CHECK(!KEPT(link_join("x", "x")) && !strcmp(link_error(), why));
        LinkEvent event;
        CHECK(!KEPT(link_next(&event, room, sizeof room)));
        return 0;
    }
    if (!strcmp(what, "host")) {
        host();
        exit(0);
    }
    if (!strcmp(what, "guest")) {
        guest();
        return 0;
    }
    // Faults while a session runs
    CHECK(KEPT(link_host("127.0.0.1:0", "x", invite, sizeof invite)));
    volatile int zero = 0;
    if (!strcmp(what, "fault"))
        *(volatile int *)(intptr_t)zero = 1;
    if (!strcmp(what, "fault-thread"))
        std::thread([&zero] {
            KEPT(link_waiting());       // a thread that Go knows
            *(volatile int *)(intptr_t)zero = 1;
        }).join();
    if (!strcmp(what, "overflow"))
        return endless(&zero);
    if (!strcmp(what, "division"))
        return 1000 / zero;
    if (!strcmp(what, "abort"))
        abort();
    if (!strcmp(what, "quit"))
        raise(SIGQUIT);
    return 2;
}
