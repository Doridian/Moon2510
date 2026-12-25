// The artefacts (Artefact, src/artefact.cpp), on a class that looks for
// something on its tile and is told of it (WatchingScenery, src/effects.h).
#ifndef E2150_ARTEFACT_H
#define E2150_ARTEFACT_H

#include "unitbase.h"
#include "effects.h"

// An artefact (0x88 bytes, kind 0x1020201), which the script native
// CreateArtefact makes: ARTEFACT_KINDS says what a unit gets that takes it
class Artefact : public WatchingScenery {
public:
    static const Vftable vftable;

    Artefact *construct();              // the constructor
    Artefact *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written
    int own_tick(int bits);             // a tick
    int own_take_by_unit(CActive *unit); // taken by a unit; 0 if it was
    int take(CActive *unit);            // its own part of that, inline
    void leave(int &taken);             // the last part of that, inline
    void own_set_seen_by_player(int slow);  // seen by its player only
    int own_is_seen_by(WORD players);   // which of the players see it
    int own_is_seen_by_all(WORD players);  // whether all of them do
    WORD own_players_seeing();          // those who see it
    void own_seen_by_more(WORD players);  // seen by more

    int script_number;                  // the number the mission's script is told
    int message_kind;                   // which message goes with that: 1 or 2
    int only_seen_by;                   // the player who sees it, or -1: as any object
    WORD seen_by_before;                // who saw it before own_set_seen_by_player
    BYTE calls_to_go;                   // the calls of own_set_seen_by_player with 0 to go until that
                                        // is set again, 30 at first
    BYTE unknown_7f;
};

#endif
