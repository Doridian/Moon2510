// The connection of a network game (port/net/link.h) over the hub's library,
// port/net/hub, which is Go: libmoon2510-net.so beside the program
// (docs/NETPLAY.md, "The hub"). It's opened by the first link_host or link_join and
// stays: until then nothing of Go's is in the program, whose threads, signal handlers
// and address space are as without it, and without the file only these two fail.
//
// Each call into it leaves the caller's thread as it was: the control
// words of the x87 and SSE too, by which the game's numbers are what they are.
#include "link.h"
#include "../platform/system.h"
#include <atomic>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

namespace os = platform::os;

// As in port/net/hub/library/main.go
static const int LIBRARY_VERSION = 2;

// {what it gives, its name after moon_net_, what it takes}
#define FUNCTIONS(ONE) \
    ONE(int, host, (const char *listen, const char *name, char *invite, int size, char *wrong, int room)) \
    ONE(int, join, (const char *invite, const char *name, char *wrong, int room)) \
    ONE(int, own_player, (void)) \
    ONE(int, host_player, (void)) \
    ONE(int, send, (int to, const void *data, int size, int sure, char *wrong, int room)) \
    ONE(int, cancel, (int message)) \
    ONE(int, waiting, (void)) \
    ONE(int, next, (LinkEvent *event, void *buffer, int size)) \
    ONE(int, set_data, (const void *data, int size, char *wrong, int room)) \
    ONE(int, player_data, (int player, void *buffer, int size)) \
    ONE(int, put_out, (int player, char *wrong, int room)) \
    ONE(int, chat, (int to, const char *text, char *wrong, int room)) \
    ONE(int, describe, (const void *data, int size, char *wrong, int room)) \
    ONE(int, description, (void *buffer, int size)) \
    ONE(void, close, (void)) \
    ONE(void, finish, (void))

struct Library {
#define ONE(result, name, takes) result (*name) takes;
    FUNCTIONS(ONE)
#undef ONE
};

static Library library;
static std::atomic<bool> loaded;

static thread_local char wrong[256];

// The caller's thread as it was before a call: the control words of the x87 and SSE,
// and which signals it has blocked
class AsItWas {
    os::BlockedSignals blocked;
#if defined(__x86_64__)
    unsigned short x87;
    unsigned sse;
#endif
public:
    AsItWas()
    {
#if defined(__x86_64__)
        __asm__ __volatile__("fnstcw %0\n\tstmxcsr %1" : "=m"(x87), "=m"(sse));
#endif
    }
    ~AsItWas()
    {
#if defined(__x86_64__)
        __asm__ __volatile__("fldcw %0\n\tldmxcsr %1" : : "m"(x87), "m"(sse));
#endif
        blocked.put_back();
    }
};

static void finish()
{
    AsItWas caller;
    library.finish();
}

static int none(const char *why)
{
    snprintf(wrong, sizeof wrong, "%s", why);
    return 0;
}

static bool load()
{
    static std::mutex loading;
    std::lock_guard<std::mutex> lock(loading);
    if (loaded)
        return true;
    static char unfit[256];             // why, once it's in the program for good and of no use
    if (*unfit)
        return none(unfit);
    // Beside the program, and looked for nowhere else
    std::string program = os::program_path();
    std::string path = program.substr(0, program.rfind('/') + 1) + os::NET_LIBRARY;
    if (program.empty() || !os::exists(path)) {
        snprintf(wrong, sizeof wrong, "Playing over a network isn't in this build: there's no %s beside the program.", os::NET_LIBRARY);
        return false;
    }
    // Go has put its own handlers in front of the program's once it's there. They go back,
    // so that a fault is reported as in any game
    os::keep_crash_handlers();
    void *opened = os::open_library(path.c_str());
    if (!opened) {
        const char *why = os::library_error();
        snprintf(wrong, sizeof wrong, "%s can't be opened: %s", os::NET_LIBRARY, why ? why : "no reason given");
        return false;
    }
    int version = 0;
    int (*get_version)(void) = (int (*)(void))os::find_function(opened, "moon_net_version");
    if (get_version)
        version = get_version();        // (waits until Go has started, its handlers with it)
    os::put_back_crash_handlers();
    bool whole = version == LIBRARY_VERSION;
#define ONE(result, name, takes) \
    if (whole) \
        whole = (library.name = (result (*) takes)os::find_function(opened, "moon_net_" #name)) != 0;
    FUNCTIONS(ONE)
#undef ONE
    if (!whole) {
        snprintf(unfit, sizeof unfit, "Playing over a network doesn't work: the file %s beside the program is of another "
            "version than the program (%d, not %d). Install the program and that file together, from one download.",
            os::NET_LIBRARY, version, LIBRARY_VERSION);
        return none(unfit);
    }
    atexit(finish);
    loaded = true;
    return true;
}

static const char NO_SESSION[] = "there's no session";

extern "C" {

int link_host(const char *listen, const char *name, char *invite, int invite_size)
{
    AsItWas caller;
    return load() ? library.host(listen, name, invite, invite_size, wrong, sizeof wrong) : 0;
}

int link_join(const char *invite, const char *name)
{
    AsItWas caller;
    return load() ? library.join(invite, name, wrong, sizeof wrong) : 0;
}

int link_own_player(void)
{
    AsItWas caller;
    return loaded ? library.own_player() : 0;
}

int link_host_player(void)
{
    AsItWas caller;
    return loaded ? library.host_player() : 0;
}

int link_send(int to, const void *data, int size, int sure)
{
    AsItWas caller;
    return loaded ? library.send(to, data, size, sure, wrong, sizeof wrong) : none(NO_SESSION);
}

int link_cancel(int message)
{
    AsItWas caller;
    return loaded ? library.cancel(message) : 0;
}

int link_waiting(void)
{
    AsItWas caller;
    return loaded ? library.waiting() : 0;
}

int link_next(LinkEvent *event, void *buffer, int size)
{
    AsItWas caller;
    if (loaded)
        return library.next(event, buffer, size);
    memset(event, 0, sizeof *event);
    return 0;
}

int link_set_data(const void *data, int size)
{
    AsItWas caller;
    return loaded ? library.set_data(data, size, wrong, sizeof wrong) : none(NO_SESSION);
}

int link_player_data(int player, void *buffer, int size)
{
    AsItWas caller;
    return loaded ? library.player_data(player, buffer, size) : 0;
}

int link_put_out(int player)
{
    AsItWas caller;
    return loaded ? library.put_out(player, wrong, sizeof wrong) : none(NO_SESSION);
}

int link_chat(int to, const char *text)
{
    AsItWas caller;
    return loaded ? library.chat(to, text, wrong, sizeof wrong) : none(NO_SESSION);
}

int link_describe(const void *data, int size)
{
    AsItWas caller;
    return loaded ? library.describe(data, size, wrong, sizeof wrong) : none(NO_SESSION);
}

int link_description(void *buffer, int size)
{
    AsItWas caller;
    return loaded ? library.description(buffer, size) : 0;
}

void link_close(void)
{
    AsItWas caller;
    if (loaded)
        library.close();
}

const char *link_error(void)
{
    return wrong;
}

}
