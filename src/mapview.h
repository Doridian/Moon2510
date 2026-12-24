// What the map view shows: a level as a player sees it, on a surface
// (src/mapview.cpp)
#ifndef E2150_MAPVIEW_H
#define E2150_MAPVIEW_H

#include "player.h"
#include "serial.h"
#include "views.h"

extern "C" int FUN_00569460();              // its surfaces let go of
extern "C" int __stdcall FUN_00569ad0(Level *level);
extern "C" int __stdcall FUN_00569b90(Level *level);
extern "C" int __stdcall FUN_00569bb0(Player *player);
extern "C" int __stdcall FUN_00569c70(Player *player);
extern "C" void FUN_00569d50();             // all of it drawn again

// (src/mapview.cpp)
extern "C" int __stdcall FUN_0056aec0(int x, int y, int other_x, int other_y);

// Where it's drawn, a control of the screen's: 0 while there's none
extern "C" MapScroller *g_map_scroller;
extern "C" Texture *DAT_0078a06c;           // its surfaces, a texture: those with the ground, then
                                            // as many with the marks; 0 while there are none
extern "C" int DAT_0078a010;                // its surfaces across and down: twice that many squared
extern "C" SavedRect g_shown_area;          // what it shows of the level, in points
extern "C" SavedRect g_shown_tiles;         // the tiles the view shows, drawn lighter

// Its colours, a picture (0x569070): a row of the heights above the level's,
// of those below and of the water's, darker from the third on for the second
// way; the sixth is of the marks on the ground (g_resources), and the last
// has the rest, by number
enum { SHADES = 128, SHADE_FLAT_WATER = 117, SHADE_WATER = 119, SHADE_GROUND = 120 };
extern "C" int DAT_0078a094[8][SHADES];
extern "C" DWORD DAT_00789e00[32][4];       // the players' colours, by the kind of mark

extern "C" int __stdcall FUN_00569f30(int scale);
extern "C" int FUN_00569de0();              // the scale that shows all of the level
extern "C" int __stdcall FUN_00569070(unsigned colours, unsigned players);
extern "C" int __stdcall FUN_00569650(MapScroller *map);
extern "C" int __stdcall FUN_0056a4b0(BYTE kind, WORD players, BYTE player, int x, int y, int layer,
                                      int shown);
extern "C" int __stdcall FUN_0056a730(unsigned what, unsigned x, unsigned y, unsigned layer);
extern "C" int FUN_0056af50();
extern "C" int __stdcall FUN_0056b300(int left, int top, int right, int bottom);
extern "C" int __stdcall FUN_0056b430(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall FUN_0056bce0(int x, int y);
extern "C" int __stdcall FUN_0056bdb0(int *x, int *y, int *last_x, int *last_y, int in_surface);
extern "C" Level *__stdcall FUN_0056bf40(int *x, int *y, int *last_x, int *last_y);
extern "C" int __stdcall FUN_0056c000(int x, int y, int keys);
extern "C" int __stdcall FUN_0056c120(int a);

// All of it drawn again, for the player's bit and those whose sight the
// level's bits 8 to 11 ask for: its own, its allies', neutrals', enemies'
static __forceinline void refresh()
{
    int scale = g_map_level->field_24;
    DAT_0078b094 = DAT_009d08c8->player_bit;
    DAT_0078b096 = 0;
    if (g_map_level->field_28 & 0x100)
        DAT_0078b096 = DAT_009d08c8->player_bit;
    if (g_map_level->field_28 & 0x200)
        DAT_0078b096 |= DAT_009d08c8->field_3c;
    if (g_map_level->field_28 & 0x400)
        DAT_0078b096 |= DAT_009d08c8->field_46;
    if (g_map_level->field_28 & 0x800)
        DAT_0078b096 |= DAT_009d08c8->field_48;
    g_map_level->field_24 = 0;
    FUN_00569f30(scale);
}

#endif
