// Network games saved and gone on with, beside the game's own code (docs/NETPLAY.md, "Saved and gone
// on with"). Saving is an order in the turns, given by the machine that decides: all machines carry it
// out after the same tick, each writes a save of its own, and the next tick waits for it.
#ifndef MOON_SAVEDPLAY_H
#define MOON_SAVEDPLAY_H

#include <windows.h>

// How it came to be saved
enum SavedHow { SAVED_BY_HAND, SAVED_BY_ITSELF, SAVED_QUICKLY };

struct SessionSettings;
class Dialog;
class GameSetup;
class GameStart;

// --- saving (savedplay.cpp) -----------------------------------------------------------------

enum { ORDER_SAVE = 4 };                // the kind of the turns' order, after the game's own (src/received.cpp)

bool moon_is_network_game();            // whether one's being played,
bool moon_saves_for_all();              // and whether this machine is the one that saves it
// (src/savedialog.cpp) The titles and files of the network games that the player has saved here, not
// those that saved themselves, by their number from 0 on; 0 after the last
const WCHAR *moon_save_by_hand(int index, const char **file);
bool moon_delete_saved_game(int number);
// Whether the player may save: always in a game alone. A guest is told that they can't
bool moon_may_save();
// Asked for by this machine's player: SavedHow, and a title
void moon_ask_for_save(int how, const WCHAR *title);
const char *moon_wrong_in_save_order(const BYTE *order, int size);
void moon_save_ordered(const BYTE *order, int size);
// (src/winmain.cpp) after each tick, on the ticks' thread: what was ordered is done
void moon_tick_over();
// (src/setupnetwork.cpp, src/setupstart.cpp) What the game that starts was set up with, and who plays
void moon_note_session(const SessionSettings &game);
void moon_note_start(const GameStart *start);

// --- going on (savedstart.cpp) --------------------------------------------------------------

struct SavedGame;                       // savedgame.h, which has these two
const SavedGame *moon_goes_on_with();
void moon_go_on_with(const SavedGame *game);

// In place of a new game's start (src/setupstart.cpp): the save loaded and its sides given to those
// who play them now. 0: it couldn't be
int moon_start_saved_game(const GameStart *start);

// The session's page, whose map and choices are the save's (src/setupnetwork.cpp)
void moon_show_saved_game(GameSetup *setup, Dialog *page);      // the host's as it opens
bool moon_is_saves_choice(unsigned id); // whether a control can't be used, as the save has its choice
void moon_seat_players(GameSetup *setup);       // before the places are given: who comes back gets theirs
void moon_show_sides(GameSetup *setup, Dialog *page);           // the races, and who's waited for
// A side given by the host: open, a computer's or its own. The line of its box
void moon_give_side(GameSetup *setup, Dialog *page, int place, int line);
void moon_fill_sides(GameSetup *setup); // at the start, the open ones: a computer plays them, which is told
// The text of an open place on a guest's page, or 0 for the usual
const WCHAR *moon_open_side_text(const GameSetup *setup, int place);

#endif
