// Whether a game that's loaded goes on as the one that was saved (tools/save_check.py):
//
//   MOON_SAVE_TRIAL=FIRST:EVERY:LENGTH[:COUNT]  so many ticks after the game's first, and every
//                      so many after that, it's saved. It plays on for LENGTH ticks, each of
//                      which is kept; then the save is loaded, and it plays the same ticks again.
//                      Both have to be the same, as the trace has them, but for the second
//                      random numbers. It ends the program after COUNT
//
//   MOON_SAVE_FILES=FILE  instead: at that first tick it's saved, and then each of the files that FILE
//                      names, a line each, is loaded in its place, as damaged ones. What was loaded
//                      plays for LENGTH ticks. It says of each whether it was, and ends the program
//
// What's looked at is the trace's records (trace.h). At the first difference both ticks and those
// before them are written to trial.A.trace and trial.B.trace beside the log, for tools/trace.py diff.
// In a person's recorded game what the player did is done again from there, and in one of tools/replay.py's
// its orders are given again; where these save or load themselves, a trial says nothing.
#include <mutex>                        // (before windows.h, whose max is a macro)
#include <string>
#include <vector>
#include "../platform/files.h"
#include "../platform/system.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "play/orders.h"
#include "play/recording.h"
#include "windows_more.h"
#include "savetrial.h"
#include "play/saves.h"
#include "../runtime/runtime.h"
#include "../runtime/savenote.h"
#include "../runtime/wholesave.h"
#include "../../src/globals.h"
#include "../../src/index.h"

extern "C" int load_game_called(const char *file, int takes_copy);
extern "C" int set_game_paused(int paused);
extern "C" HWND g_hMainWindow;

namespace {

typedef std::vector<BYTE> Tick;         // its records, as the trace has them

const size_t SHOWN = 20;                // ticks before the first difference, written with it

enum { WAITS, FIRST_TIME, LOADS, SECOND_TIME, TRIES } g_doing = WAITS;
unsigned g_first, g_every, g_length, g_count;
unsigned g_ticks, g_next, g_done, g_failed;
std::vector<Tick> g_kept, g_again;
DWORD g_place, g_orders_place;          // in a recorded game's events, and in the harness's orders
unsigned g_compared;

bool is_asked()
{
    static const char *const asked = getenv("MOON_SAVE_TRIAL");
    static const bool sound = asked && sscanf(asked, "%u:%u:%u:%u", &g_first, &g_every, &g_length, &g_count) >= 3;
    return sound;
}

void write_ticks(const char *which, const std::vector<Tick> &ticks, size_t to)
{
    const char *const directory = getenv("MOON_SAVE_TRIAL_DIR");
    const std::string name = std::string(directory ? directory : ".") + "/trial." + std::to_string(g_done) + "." + which + ".trace";
    FILE *file = platform::os::open_stream(name.c_str(), "wb");
    if (!file)
        return;
    TraceHeader header = {{'E', '2', 'T', 'R'}, TRACE_VERSION, sizeof(TickRecord), sizeof(PlayerRecord), sizeof(ObjectRecord)};
    fwrite(&header, sizeof header, 1, file);
    for (size_t i = to > SHOWN ? to - SHOWN : 0; i <= to && i < ticks.size(); i++)
        fwrite(ticks[i].data(), 1, ticks[i].size(), file);
    fclose(file);
}

// The interface's own, which a load makes anew: not compared
Tick as_compared(const Tick &tick)
{
    Tick made = tick;
    TickRecord *head = (TickRecord *)made.data();
    head->random[1] = head->hash = 0;
    return made;
}

void result(int differs)
{
    char line[200];
    const TickRecord *start = (const TickRecord *)g_kept[0].data();
    if (differs < 0)
        snprintf(line, sizeof line, "trial %u: saved at tick %u: the same for %zu ticks\n", g_done, start->worldTicks - 1, g_kept.size());
    else
        snprintf(line, sizeof line, "trial %u: saved at tick %u: DIFFERS after %d ticks, at %u\n", g_done, start->worldTicks - 1, differs + 1,
                 start->worldTicks + differs);
    say(line);
    if (differs >= 0) {
        g_failed++;
        write_ticks("A", g_kept, differs);
        write_ticks("B", g_again, differs);
    }
    g_done++;
    g_doing = WAITS;
    g_next = g_ticks + g_every;
    g_kept.clear();
    g_again.clear();
    if (g_count && g_done == g_count) {
        snprintf(line, sizeof line, "trials: %u done, %u differ\n", g_done, g_failed);
        say(line);
        _exit(0);
    }
}

// The next of the files put in the save's place
void put_next()
{
    static const char *const list = getenv("MOON_SAVE_FILES");
    static FILE *const names = list ? platform::os::open_stream(list, "rb") : 0;
    char name[1000];
    if (!names || !fgets(name, sizeof name, names)) {
        say("files: all tried\n");
        _exit(0);
    }
    name[strcspn(name, "\r\n")] = 0;
    say((std::string("files: ") + name + "\n").c_str());
    std::vector<char> content;
    if (FILE *from = platform::os::open_stream(name, "rb")) {
        char some[4096];
        for (size_t size; (size = fread(some, 1, sizeof some, from)) > 0;)
            content.insert(content.end(), some, some + size);
        fclose(from);
    }
    const std::string place = moon_path_of("replay.sav");
    platform::File file;
    if (content.empty() || !file.open(place.c_str(), platform::File::Write)
        || !file.write(content.data(), (uint32_t)content.size())) {
        say("files: it can't be put in the save's place\n");
        _exit(1);
    }
    file.close();
    g_index.add_file(g_data_directory.buffer->text, "replay.sav");      // (its record is of the one before)
    // What the game is going to read, for the tool to compare
    if (!file.open(place.c_str(), platform::File::Read))
        _exit(1);
    std::string there((size_t)file.size(), 0);
    file.read(&there[0], (uint32_t)there.size());
    char sum[41];
    moon_sha1(there.data(), there.size(), sum);
    say((std::string("files: in place: ") + sum + "\n").c_str());
}

// On the main thread, from its message pump, as port/harness/play/saves.cpp loads
void CALLBACK try_files(HWND window, UINT, UINT id, DWORD)
{
    KillTimer(window, id);
    for (;;) {
        put_next();
        const int is_loaded = load_game_called("replay.sav", 0);
        say(is_loaded ? "files: loaded\n" : "files: refused\n");
        if (is_loaded)
            break;
    }
    g_next = g_ticks + g_length;
    set_game_paused(0);
}

void try_next()
{
    g_next = 0xffffffff;
    set_game_paused(1);
    if (!SetTimer(g_hMainWindow, 1, 1, try_files))
        say("files: no timer\n");
}

}

void savetrial_tick(const TickRecord &head, const PlayerRecord *players, const ObjectRecord *objects)
{
    if (!is_asked() || head.state > 2)
        return;
    g_ticks++;
    if (!g_next)
        g_next = g_first + 1;
    if (g_doing == TRIES) {
        if (g_ticks >= g_next)
            try_next();
        return;
    }
    if (g_doing == WAITS && g_ticks >= g_next) {
        moon_saves_whole = !getenv("MOON_SAVE_ORIGINAL");
        save_game(SAVE_OWN);
        moon_saves_whole = false;
        if (getenv("MOON_SAVE_FILES")) {
            g_doing = TRIES;
            return;
        }
        g_place = recording_place();
        g_orders_place = orders_place();
        g_doing = FIRST_TIME;
        return;
    }
    if (g_doing != FIRST_TIME && g_doing != SECOND_TIME && g_doing != LOADS)
        return;
    Tick tick(sizeof head + head.players * sizeof *players + head.objects * sizeof *objects);
    memcpy(tick.data(), &head, sizeof head);
    memcpy(tick.data() + sizeof head, players, head.players * sizeof *players);
    memcpy(tick.data() + sizeof head + head.players * sizeof *players, objects, head.objects * sizeof *objects);
    if (g_doing == FIRST_TIME) {
        g_kept.push_back(std::move(tick));
        if (g_kept.size() == g_length) {
            g_doing = LOADS;
            load_game();
        }
        return;
    }
    if (g_doing == LOADS) {
        g_doing = SECOND_TIME;
        g_compared = 0;
    }
    g_again.push_back(std::move(tick));
    if (as_compared(g_kept[g_compared]) != as_compared(g_again[g_compared]))
        return result((int)g_compared);
    if (++g_compared == g_kept.size())
        result(-1);
}

void savetrial_before_tick()
{
    if (is_asked() && g_doing == LOADS) {
        recording_goes_back(g_place);
        orders_go_back(g_orders_place);
    }
}
