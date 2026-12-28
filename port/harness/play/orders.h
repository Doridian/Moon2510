// Orders by tick (port/harness/play/orders.cpp).
#ifndef E2150_ORDERS_H
#define E2150_ORDERS_H

#include <windows.h>

struct OrderFileHeader {
    char magic[4];      // "E2OR"
    DWORD version;
};

// A unit by its place in the grid at that tick boundary.
struct UnitRef {
    WORD cell;          // y * 64 + x; NO_CELL: none
    WORD rank;          // among the cell's live objects
};

const WORD NO_CELL = 0xFFFF;
// Not a unit but a player: rank is its number (g_players). Its order is
// carried out by its part in the current level, as the diplomacy natives'
// are (carry_out_player_command): research (0x116) and the other player commands.
const WORD PLAYER_CELL = 0xFFFE;

// Not a command but the harness's own: the campaign's mission to go to, its
// number in the params' first word, left for the campaign's next tick as
// the globe's dialog leaves it when it closes (start_chosen_mission, from mission_window_procedure).
// The click comes at no particular tick; this one comes at its order's.
const WORD MISSION_ORDER = 0xFFFF;

// The harness's own too (port/harness/play/saves.cpp; port/harness/play/records.h has 0xFFFA to
// 0xFFFE): the game saved, before this tick,
// as the parameters' first says (0 to a file of the harness's, 1 as the
// game's quick save, 2 as at a mission's end),
// and that save loaded instead of the tick; the world tick counter goes back
// to the save's, and the orders after it are by the counter from there.
const WORD SAVE_ORDER = 0xFFF9;
const WORD LOAD_ORDER = 0xFFF8;

struct OrderRecord {
    DWORD tick;         // the world tick counter when it's given, before that tick runs
    WORD type;          // the command's type
    WORD units;         // how many UnitRefs follow
    BYTE params[0x14];  // the command's parameters: world.h, PARAMS
    UnitRef target;     // its target (an attack's unit, ...), or NO_CELL
};

#define ORDERS_VERSION 2

const char *orders_install();   // from E2150_ORDERS_OUT or _IN; a line for the log, or NULL
bool orders_before_tick();      // on the tick thread, before each world tick; false: the
                                // tick isn't to run, another game is loaded
// What orders of the harness's own (port/harness/play/records.h) read back, hashed into
// every tick's hash after it
void orders_answer(const void *data, DWORD size);
DWORD orders_hash();
DWORD orders_place();           // how far those to give have been given,
void orders_go_back(DWORD place);   // and from where they're given again (savetrial.cpp)
void orders_close();

#endif
