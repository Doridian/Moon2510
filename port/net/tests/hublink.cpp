// port/net/hublink.cpp and the hub's library in programs of their own (tools/hub.py
// check): two in a session, and what the library leaves of the program it's in. The first
// argument is what to be, see main, the second a log if there's to be one.
#include "../link.h"
#include "../../runtime/runtime.h"
#include "../../platform/error.h"
#include "../../platform/system.h"
#include "around.h"
#include <chrono>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>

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
    std::string handlers;
};

static void read_state(State &state)
{
    __asm__ __volatile__("fnstcw %0\n\tstmxcsr %1" : "=m"(state.x87), "=m"(state.sse));
    state.handlers = handlers_now();
}

static void check_state(const State &before, int line)
{
    static thread_local State now;
    read_state(now);
    check(now.x87 == before.x87, "the x87's control word", line);
    check(now.sse == before.sse, "MXCSR", line);
    if (now.handlers != before.handlers)
        fprintf(stderr, "hublink: before:\n%s\nafter:\n%s\n", before.handlers.c_str(), now.handlers.c_str());
    check(now.handlers == before.handlers, "the signals' handlers, and the blocked ones", line);
}

template <typename Call> static auto kept(Call call, int line)
{
    static thread_local State before;
    read_state(before);
    auto result = call();
    check_state(before, line);
    return result;
}
#define KEPT(call) kept([&] { return call; }, __LINE__)

// Control words that neither Go nor the C library would set: single precision and
// rounding down, no denormals in SSE, and a signal blocked
static void set_strange_state()
{
    unsigned short x87 = 0x047f;
    unsigned sse = 0xbf80;
    __asm__ __volatile__("fldcw %0\n\tldmxcsr %1" : : "m"(x87), "m"(sse));
    block_a_signal();
}

static void wait_ms(int milliseconds) { std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds)); }

static unsigned char room[LINK_MESSAGE_MOST];

static LinkEvent next()
{
    LinkEvent event;
    for (int i = 0; i < 10000; i++) {
        if (KEPT(link_next(&event, room, sizeof room)))
            return event;
        wait_ms(1);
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
    wait_ms(100);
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
    for (int got = 0; got != -1; wait_ms(1)) {        // one that doesn't fit stays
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
    wait_ms(200);             // (the chat before what may overtake it)
    CHECK(KEPT(link_send(1, room, 1000, 0)));
    wait_ms(200);
    kept([] { link_close(); return 0; }, __LINE__);
    CHECK(!KEPT(link_own_player()) && !KEPT(link_send(1, room, 1, 1)));

    guest_session();
    EXPECT(LINK_LOST, 0, 2, 0);
    kept([] { link_close(); return 0; }, __LINE__);

    // The host closes, and in the last one its program just ends
    for (int i = 0; i < 2; i++) {
        guest_session();
        EXPECT(LINK_MESSAGE, 1, 1, 8);
        EXPECT(LINK_LOST, 0, 3, 0);
        CHECK(!KEPT(link_next(&event, room, sizeof room)) && !KEPT(link_send(1, room, 1, 1)));
        CHECK(KEPT(link_own_player()) == 2);
        kept([] { link_close(); return 0; }, __LINE__);
    }
}

static void host()
{
    host_session("127.0.0.1:0", true);
    kept([] { link_close(); return 0; }, __LINE__);
    // One that's put out had the invite: there's another then
    host_session("127.0.0.1:0", false);
    CHECK(KEPT(link_put_out(2)));
    EXPECT(LINK_GONE, 2, 2, 0);
    LinkEvent event = EXPECT(LINK_INVITE, 0, 0, (int)strlen(invite));
    const char *key = strrchr(invite, '.');
    CHECK(key && !memcmp(room, invite, key - invite) && memcmp(room, invite, event.size) != 0);
    kept([] { link_close(); return 0; }, __LINE__);
    host_session("[::1]:0", false);
    CHECK(KEPT(link_send(2, "farewell", 8, 1)));
    kept([] { link_close(); return 0; }, __LINE__);
    host_session("127.0.0.1:0", false);
    CHECK(KEPT(link_send(2, "farewell", 8, 1)));
}

static void without_session()
{
    LinkEvent event;
    int count = threads_now();
    CHECK(!KEPT(link_next(&event, room, sizeof room)) && event.kind == LINK_NOTHING);
    CHECK(!KEPT(link_own_player()) && !KEPT(link_host_player()) && !KEPT(link_waiting()));
    CHECK(!KEPT(link_send(LINK_ALL, "x", 1, 1)) && *link_error());
    link_close();
    CHECK(threads_now() == count);
    CHECK(!has_the_library());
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
    const char *what = arguments[1], *log = arguments[2];      // log: or none
    if (!strcmp(what, "last")) {
        puts(moon_ended_by_mistake(log) ? "ended by a mistake" : "ended as it was to");
        return 0;
    }
    around_start();
    moon_watch_faults();
    if (log)
        platform::log_start(log);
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
            platform::os::run_watched([&zero] { *(volatile int *)(intptr_t)zero = 1; });
        }).join();
    if (!strcmp(what, "overflow"))
        return endless(&zero);
    if (!strcmp(what, "division"))
        return 1000 / zero;
    if (!strcmp(what, "abort"))
        abort();
    if (!strcmp(what, "quit"))
        tell_to_end();
    return 2;
}
