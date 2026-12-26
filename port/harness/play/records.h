// The harness's own orders for the production records, the research and the
// parameter database (port/harness/play/records.cpp): what a dialog, a script or a saved
// game would have the game do, at a tick that's the same in every run.
#ifndef E2150_RECORDS_H
#define E2150_RECORDS_H

#include <windows.h>
#include "world.h"

// Types past the game's own (MISSION_ORDER is another, port/harness/play/orders.h). Each
// is for a player; its params are five words, little-endian.
//
// A design finished (Player::add_design) and one changed (Player::change_design), which the game
// takes from the queue at the part's +0x10c in its next tick (PlayerPart::carry_out_waiting_orders; the
// design dialog fills it). Word 0: the record it starts from, by its id, or
// -1 for the unit that's the order's target (ProductionRecord::construct_from_unit). The rest, -1 to keep:
// word 1 the entry it's built on, 2 its shield, 3 the equipment in its first
// place, 4 the equipment in that. -2 empties one. A changed one keeps its id.
const WORD RECORD_ADDED = 0xFFFE;
const WORD RECORD_CHANGED = 0xFFFD;
// Asked of a player's record (word 0, by its id) what the dialogs and the
// computer player ask; the answers go into the trace (orders_hash)
const WORD RECORD_ASKED = 0xFFFC;
// Written to memory, read back into others, and written again, as a saved
// game's or a file's: word 0 is 0 for the player's records, 1 for the
// parameter database. The bytes go into the trace.
const WORD STREAMED = 0xFFFB;
// What the natives EnableResearch, EnableBuilding and AddResearch do
// (Player::enable_research, Player::enable_building, Player::finish_researching): word 0 is 0, 1 or 2 for
// which, 1 the item's index or the building's entry id, 2 whether it's enabled
const WORD ENABLED = 0xFFFA;

bool record_order(WORD type, const BYTE *params, WORD player, GridObject *target);

#endif
