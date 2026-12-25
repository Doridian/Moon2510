// The artefacts (Artefact, src/artefact.cpp), on a class that looks for
// something on its tile and tells its slot 327 of it (src/effects.h).
#ifndef E2150_ARTEFACT_H
#define E2150_ARTEFACT_H

#include "unitbase.h"
#include "effects.h"

// An artefact (0x88 bytes, kind 0x1020201): CreateArtefact's. What it does
// for the unit that takes it is by the bits of its entry's value +0x60.
class Artefact : public WatchingScenery {
public:
    static const Vftable vftable;

    Artefact *construct();              // the constructor
    Artefact *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    int own_tick(int a);                // slot 40: a tick
    int FUN_00416710(CActive *unit); // slot 327: taken by a unit; 0 if it was
    int take(CActive *unit);            // its own part of that, inline
    void leave(int &taken);             // the last part of that, inline
    void own_set_seen_by_player(int a);  // slot 303: seen by its player only
    int own_is_seen_by(WORD players);   // slot 304: which of the players see it
    int FUN_00416a30(WORD players);     // slot 306: whether all of them do
    WORD own_players_seeing();          // slot 44: those who see it
    void own_seen_by_more(WORD players);  // slot 308: seen by more

    int script_number;                  // the number the mission's script is told
    int message_kind;                   // which message goes with that: 1 or 2
    int only_seen_by;                   // the player who sees it, or -1: as any object
    WORD field_7c;                      // +0x60 as it was before (own_set_seen_by_player)
    BYTE calls_to_go;                   // the calls of slot 303 with 0 to go until +0x60
                                        // is set again, 30 at first
    BYTE unknown_7f;
};

#endif
