// A saved game made and loaded by the harness (port/harness/play/saves.cpp).
#ifndef E2150_SAVES_H
#define E2150_SAVES_H

void say(const char *text);     // a line of the log

// On the tick thread, between ticks; how: SAVE_ORDER's first parameter
enum { SAVE_OWN = 0, SAVE_QUICK = 1, SAVE_MISSION = 2 };
void save_game(int how);
void load_game();               // the same; no tick is to run until the loaded game's first

#endif
