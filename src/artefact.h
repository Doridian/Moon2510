// The artefacts (Class_0072bcf8, src/artefact.cpp), on a class that looks for
// something on its tile and tells its slot 327 of it (src/effects.h).
#ifndef E2150_ARTEFACT_H
#define E2150_ARTEFACT_H

#include "unitbase.h"
#include "effects.h"

// An artefact (0x88 bytes, kind 0x1020201): CreateArtefact's. What it does
// for the unit that takes it is by the bits of its entry's value +0x60.
class Class_0072bcf8 : public Class_00737df8 {
public:
    static const Vftable vftable;

    Class_0072bcf8 *FUN_004163d0();     // the constructor
    Class_0072bcf8 *FUN_00416410(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00416440(Class_0073d078 *stream);   // slot 1: read
    int FUN_004164f0(Class_0073d078 *stream);   // slot 2: written
    int FUN_00416590(int a);            // slot 40: a tick
    int FUN_00416710(Class_0072b6fc *unit); // slot 327: taken by a unit; 0 if it was
    int take(Class_0072b6fc *unit);     // its own part of that, inline
    void leave(int &taken);             // the last part of that, inline
    void FUN_00416930(int a);           // slot 303: seen by its player only
    int FUN_004169e0(WORD players);     // slot 304: which of the players see it
    int FUN_00416a30(WORD players);     // slot 306: whether all of them do
    WORD FUN_00416a50();                // slot 44: those who see it
    void FUN_00416a70(WORD players);    // slot 308: seen by more

    int field_70;                       // the number the mission's script is told
    int field_74;                       // which message goes with that: 1 or 2
    int field_78;                       // the player who sees it, or -1: as any object
    WORD field_7c;                      // +0x60 as it was before (0x416930)
    BYTE field_7e;                      // the calls of slot 303 with 0 to go until +0x60
                                        // is set again, 30 at first
    BYTE unknown_7f;
};

#endif
