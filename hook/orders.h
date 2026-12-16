// Orders by tick (hook/orders.cpp).
#ifndef E2150_ORDERS_H
#define E2150_ORDERS_H

#include <windows.h>

struct OrderFileHeader {
    char magic[4];      // "E2OR"
    DWORD version;
};

struct OrderRecord {
    DWORD tick;         // the world tick counter when it's given, before that tick runs
    WORD type;          // the command's type
    WORD units;         // how many UnitRefs follow
    BYTE params[0x18];  // the command's parameters: world.h, PARAMS
};

// A unit by its place in the grid at that tick boundary.
struct UnitRef {
    WORD cell;          // y * 64 + x
    WORD rank;          // among the cell's live objects
};

#define ORDERS_VERSION 1

const char *orders_install();   // from E2150_ORDERS_OUT or _IN; a line for hook.log, or NULL
void orders_before_tick();      // on the tick thread, before each world tick
void orders_close();

#endif
