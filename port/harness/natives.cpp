// The natives called as a bad script would: MOON_TRY_NATIVES=TICK:RUNS[:NATIVE], in a
// game at that tick. Each native, or the one, gets so many lists of arguments of its
// kinds, good ones and bad ones by chance, in a copy of the program (fork). A copy that
// ends is said, with the arguments, and the next one goes on after it.
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <string>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <windows.h>
#include "../runtime/runtime.h"
#include "../runtime/natives.h"
#include "../../src/address.h"
#include "../../src/globals.h"
#include "../../src/level.h"
#include "../../src/mission.h"
#include "../../src/objectkind.h"
#include "../../src/player.h"
#include "../../src/script.h"
#include "../../src/unit.h"
#include "play/trace.h"

namespace {

unsigned g_chance = 1;

unsigned chance(unsigned below)
{
    g_chance = g_chance * 1664525 + 1013904223;
    return (g_chance >> 8) % below;
}

std::map<char, std::vector<int>> g_words;       // of the objects there are, by their kinds' letters

// An argument for a kind: a good one mostly
int by_chance(char kind)
{
    static const int numbers[] = {0, 1, 2, 3, 4, 7, 8, 15, 16, 17, 20, 31, 32, 33, 64, 100, 127, 128, 255, 256, 257,
                                  1000, 4096, 0xffff, 0x10000, 0x7fffffff, -1, -2, -100, -0x10000, (int)0x80000000};
    unsigned what = chance(24);
    switch (kind) {
    case 'n':
        return what < 8 ? (int)chance(3) : what < 16 ? (int)chance(300) : numbers[chance(sizeof numbers / sizeof *numbers)];
    case 'v':
        return moon_variable_cell(4 * chance(40));
    case 't':
    case 'w':
        return what < 2 ? 0 : moon_text_cell(chance(4000));
    }
    if (what < 2)
        return 0;
    if (what == 2)
        kind = "mpabcu"[chance(6)];     // of another kind, or of none
    if (what == 3)
        return (int)chance(0x7fffffff);
    const std::vector<int> &words = g_words[kind];
    return words.empty() ? 0 : words[chance((unsigned)words.size())];
}

struct Shared {                         // what a copy says before each call
    int run;
    int arguments[12];
    int refused, called;
};

}

void moon_try_natives(unsigned tick)
{
    static const char *const asked = getenv("MOON_TRY_NATIVES");
    static bool done;
    unsigned at = 0, runs = 0;
    int only = -1;
    if (!asked || done || sscanf(asked, "%u:%u:%d", &at, &runs, &only) < 2 || tick < at)
        return;
    done = true;
    RunningScript *script = 0;
    for (int i = 0; i < 4; i++) {
        if (!g_levels[i] || !g_levels[i]->mission)
            continue;
        g_words['m'].push_back(ADDRESS_WORD(g_levels[i]->mission));
        if (g_levels[i]->mission->script)
            script = g_levels[i]->mission->script;
        for (int player = 0; player < 16; player++)
            if (PlayerPart *part = g_players[player] ? g_players[player]->part_in(i) : 0) {
                g_words['p'].push_back(ADDRESS_WORD(part));
                UnitListArray *groups = *part->groups_slot();
                for (int k = 0; groups && k < groups->count; k++)
                    for (char kind : {'u', 'b', 'c'})
                        g_words[kind].push_back(ADDRESS_WORD(groups->elements[k]));
            }
    }
    for (int i = 0; i < GRID_WIDTH * GRID_WIDTH; i++)
        for (int k = 0; g_cells[i] && k < g_cells[i]->count; k++) {
            CountedObject *object = g_cells[i]->elements[k];
            int word = ADDRESS_WORD(object);
            if (IS_A(object, OBJECT_ACTIVE)) {
                for (char kind : {'a', 'b', 'c'})
                    g_words[kind].push_back(word);
            } else if (!(i % 64))
                g_words['b'].push_back(word);
        }
    if (!script) {
        say("natives: there's no script\n");
        return;
    }
    char line[400];
    for (const auto &kind : g_words) {
        snprintf(line, sizeof line, "natives: %d objects of kind %c\n", (int)kind.second.size(), kind.first);
        say(line);
    }
    Shared *shared = (Shared *)mmap(0, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    NativeKnown known;
    int ended = 0, called = 0, refused = 0, silent = 0;
    for (int native = only < 0 ? 0 : only; moon_native_known(native, &known) && (only < 0 || native == only); native++) {
        const char *kinds = known.kinds;
        if (!kinds)
            continue;
        int count = (int)strlen(kinds), failures = 0;
        memset(shared, 0, sizeof *shared);
        shared->run = -1;
        while (shared->run + 1 < (int)runs && failures < 6) {
            fflush(0);
            pid_t child = fork();
            if (!child) {
                signal(SIGALRM, SIG_DFL);
                for (int one : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGTERM})
                    if (only < 0)
                        signal(one, SIG_DFL);
                if (only < 0 && !freopen("/dev/null", "w", stderr))
                    _exit(1);
                alarm(20);
                for (int run = shared->run + 1; run < (int)runs; run++) {
                    g_chance = (unsigned)(native * 7919 + run * 104729 + 1);
                    chance(2);
                    for (int i = 0; i < count && i < 12; i++) {
                        shared->arguments[i] = by_chance(kinds[i]);
                    }
                    shared->run = run;
                    if (moon_try_native(script, native, shared->arguments))
                        shared->called++;
                    else
                        shared->refused++;
                }
                _exit(0);
            }
            int status = 0;
            waitpid(child, &status, 0);
            if (WIFEXITED(status) && !WEXITSTATUS(status))
                break;
            failures++;
            ended++;
            std::string said;
            for (int i = 0; i < count && i < 12; i++) {
                char one[16];
                snprintf(one, sizeof one, " %c%#x", kinds[i], (unsigned)shared->arguments[i]);
                said += one;
            }
            snprintf(line, sizeof line, "natives: %d at %p: signal %d:%s\n", native, (void *)known.native,
                     WIFSIGNALED(status) ? WTERMSIG(status) : -WEXITSTATUS(status), said.c_str());
            say(line);
        }
        called += shared->called;
        refused += shared->refused;
        silent += !shared->called;
    }
    snprintf(line, sizeof line, "natives: %d called, %d refused, %d copies ended, %d natives never called\n", called, refused, ended, silent);
    say(line);
}
