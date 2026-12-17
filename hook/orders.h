// Orders by tick (hook/orders.cpp).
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

struct OrderRecord {
    DWORD tick;         // the world tick counter when it's given, before that tick runs
    WORD type;          // the command's type
    WORD units;         // how many UnitRefs follow
    BYTE params[0x14];  // the command's parameters: world.h, PARAMS
    UnitRef target;     // its target (an attack's unit, ...), or NO_CELL
};

#define ORDERS_VERSION 2

const char *orders_install();   // from E2150_ORDERS_OUT or _IN; a line for hook.log, or NULL
void orders_before_tick();      // on the tick thread, before each world tick
void orders_close();

#endif
