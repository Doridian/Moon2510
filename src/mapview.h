// What the map view shows: a level as a player sees it, on a surface
// (src/mapview.cpp)
#ifndef E2150_MAPVIEW_H
#define E2150_MAPVIEW_H

#include "player.h"
#include "serial.h"
#include "views.h"

extern "C" int close_map();                 // its surfaces let go of
extern "C" int __stdcall show_map_level(Level *level);
extern "C" int __stdcall forget_map_level(Level *level);
extern "C" int __stdcall set_map_player(Player *player);
extern "C" int __stdcall forget_map_player(Player *player);
extern "C" void redraw_map();               // all of it drawn again

// (src/mapview.cpp)
extern "C" int __stdcall differ_on_map(int x, int y, int other_x, int other_y);

// Where it's drawn, a control of the screen's: 0 while there's none
extern "C" MapScroller *g_map_scroller;
extern "C" Texture *g_map_view_texture;     // its surfaces, a texture: those with the ground, then
                                            // as many with the marks; 0 while there are none
extern "C" int g_map_surfaces_across;       // its surfaces across and down: twice that many squared
extern "C" SavedRect g_shown_area;          // what it shows of the level, in points
extern "C" SavedRect g_shown_tiles;         // the tiles the view shows, drawn lighter

// Its colours, a picture (load_map_colours): a row of the heights above the level's,
// of those below and of the water's, darker from the third on for the second
// way; the sixth is of the marks on the ground (g_resources), and the last
// has the rest, by number
enum { SHADES = 128, SHADE_FLAT_WATER = 117, SHADE_WATER = 119, SHADE_GROUND = 120 };
extern "C" int g_map_shades[8][SHADES];
extern "C" DWORD g_map_mark_colours[32][4];  // the players' colours, by the kind of mark
extern "C" const BYTE g_map_colour_by_kind[9];  // which of a player's colours a kind of object has

extern "C" int __stdcall set_map_scale(int scale);
extern "C" int whole_map_scale();           // the scale that shows all of the level
extern "C" int __stdcall load_map_colours(unsigned colours, unsigned players);
extern "C" int __stdcall make_map_surfaces(MapScroller *map);
extern "C" int __stdcall mark_on_map(BYTE kind, WORD players, BYTE player, int x, int y, int layer,
                                     int shown);
extern "C" int __stdcall redraw_map_tile(unsigned what, unsigned x, unsigned y, unsigned layer);
extern "C" int light_camera_tiles();
extern "C" int __stdcall unlight_map_tiles(int left, int top, int right, int bottom);
extern "C" int __stdcall redraw_map_area(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall scroll_map_to(int x, int y);
extern "C" int __stdcall map_surface_of_tile(int *x, int *y, int *last_x, int *last_y, int in_surface);
extern "C" Level *__stdcall map_tiles_at_point(int *x, int *y, int *last_x, int *last_y);
extern "C" int __stdcall bring_camera_to_map_point(int x, int y, int keys);
extern "C" int __stdcall update_map(int a);

#ifdef PORT
// The port shows a picture of its own instead, made for each frame
// (port/runtime/minimap.cpp)
bool moon_minimap_is_live();            // whether it's that one
Texture *moon_minimap_texture(int size);  // its picture, so many points across and down,
void moon_forget_minimap();             // and that let go of
void moon_draw_minimap();               // drawn, before the windows are
bool moon_take_mark(unsigned kind, unsigned player, int x, int y);  // a mark it asked an object for
Level *moon_minimap_tiles(int *x, int *y, int *last_x, int *last_y);  // map_tiles_at_point's
#define TILES_AT_POINT (moon_minimap_is_live() ? moon_minimap_tiles : map_tiles_at_point)
#else
#define TILES_AT_POINT map_tiles_at_point
#endif

// All of it drawn again, for the player's bit and those whose sight the
// level's bits 8 to 11 ask for: its own, its allies', neutrals', enemies'
static __forceinline void refresh()
{
    int scale = g_map_level->map_scale;
    g_sight_shown_bit = g_shown_player->player_bit;
    g_map_sight_players = 0;
    if (g_map_level->map_bits & 0x100)
        g_map_sight_players = g_shown_player->player_bit;
    if (g_map_level->map_bits & 0x200)
        g_map_sight_players |= g_shown_player->allies;
    if (g_map_level->map_bits & 0x400)
        g_map_sight_players |= g_shown_player->neutrals;
    if (g_map_level->map_bits & 0x800)
        g_map_sight_players |= g_shown_player->enemies;
    g_map_level->map_scale = 0;
    set_map_scale(scale);
}

#endif
