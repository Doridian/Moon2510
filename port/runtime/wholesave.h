// What the original's saved games leave out, so that a game that's loaded goes on as the one that
// was saved, to the last bit (docs/NETPLAY.md, "Saved and gone on with").
#ifndef MOON_WHOLESAVE_H
#define MOON_WHOLESAVE_H

class ObjectStream;
class Stream;

// Whether a packed file can be unpacked to its end, whose sum zlib has there: not if it was damaged
// or cut off. Asked before a save is loaded, which the original reads as if it were a good one
bool moon_unpacks(Stream *stream);

// Whether saves are written with it. Off, they're the original's, and a game loaded from one goes on
// as the original's does
extern bool moon_saves_whole;

// Then a note says so at the save's end (GAME_NOTE, savenote.h)
void moon_note_game(const char *file);

// (src/saved.cpp) As it's written: the levels and the players are, and the interface is next
void moon_world_written(ObjectStream *stream);
// After all that the original writes, where its reader has stopped
void moon_write_left_out(ObjectStream *stream);
// Before the levels are put together from what was read: nothing that was read goes until what was
// left out is read, too. The original lets go of what only the interface held
void moon_hold_what_was_read(const char *file, ObjectStream *stream);
// And read, if there is any; once everything else is in its place
int moon_read_left_out(const char *file, ObjectStream *stream);

#endif
