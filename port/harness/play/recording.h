// A person's game recorded, and played again (port/harness/play/recording.cpp).
#ifndef E2150_RECORDING_H
#define E2150_RECORDING_H

#include <windows.h>

// The events' file: RecordingHeader, then each event, its header and SIZE
// bytes. tools/recording.py reads it.
struct RecordingHeader {
    char magic[4];      // "E2RC"
    DWORD version;
};

#define RECORDING_VERSION 1

struct RecordedEvent {
    DWORD tick;         // the world tick counter: before the next tick runs
    BYTE kind;
    BYTE player;        // the part it's for: its player's number and its level's index
    BYTE level;
    BYTE unused;
    DWORD size;         // the bytes that follow
};

enum {
    EVENT_START = 1,    // a game loaded: StartedGame
    EVENT_END = 2,      // left, or another about to be loaded: the trace's records so far
    EVENT_ORDER = 3,    // an order waiting in a part's queue: OrderedUnits, then its UnitRefs
    EVENT_DESIGN = 4,   // a design in it: Design, then its name
    EVENT_GLOBAL = 5,   // one of the campaign's numbers set by a dialog: its index, its value
    EVENT_CONSOLE = 6   // a line given to the console: its text
};

struct StartedGame {
    DWORD number;       // its saved game is NUMBER.sav beside the events
    DWORD traced;       // the trace's records before its first tick
    int random[3];      // the generators' states then
};

struct OrderedUnits {
    WORD type;
    WORD units;
    BYTE params[0x14];  // port/harness/play/world.h, PARAMS
    WORD target[2];     // a UnitRef (port/harness/play/orders.h)
};

struct Design {
    int what;           // 1 a new one, 2 one changed: PendingOrder's kind
    int fields[6];      // ProductionRecord's +0x4 to +0x18
    BYTE id[16];        // its +0x1c
    int places[8];      // and +0x2c
};

const char *recording_install();    // from E2150_RECORD_DIR or E2150_PLAY_DIR; a line for the log
void recording_before_tick();       // on the tick thread, before each world tick
void recording_after_tick();
void recording_frame();             // on the main thread, as a frame begins
DWORD recording_hash();             // what the ticks' hashes start from: orders_hash, but for a recording,
                                    // whose interface isn't there when it's played
void recording_close();
DWORD recording_place();            // how far the events of a game played have been done,
void recording_goes_back(DWORD place);  // and from where they're done again (savetrial.cpp)

#endif
