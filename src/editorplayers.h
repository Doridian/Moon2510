// What the map editor does with a player it makes. For src/editorlevel.cpp and
// src/editorputchosen.cpp.
#ifndef E2150_EDITORPLAYERS_H
#define E2150_EDITORPLAYERS_H

#include "editor.h"

extern "C" WORD g_unseen_cells[2][GRID_WIDTH][GRID_WIDTH];  // the players a cell is hidden from
extern "C" void __stdcall redraw_map_cell(int x, int y, int layer);

// A cell of a layer hidden no longer from a player and those whose view it has
static __forceinline void show_cell_to(Player *owner, int x, int y, int layer)
{
    WORD &cell = g_unseen_cells[layer][y][x];
    WORD bits = cell;
    if ((WORD)((owner->friends | owner->lent_views) & bits)) {
        cell = owner->not_friends & owner->views_not_lent & bits;
        if (g_sight_shown_bit & (WORD)((owner->friends | owner->lent_views) & bits))
            redraw_map_cell(x, y, layer);
    }
}

static __forceinline void show_cell(Player *player, int x, int y, int layer)
{
    show_cell_to(player->part_in(0)->player, x, y, layer);
}

// Every player the friend of all the others
static __forceinline void make_friends()
{
    int all = 0;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            all |= 1 << i;
    for (Player **player = g_players; player < g_players + 16; player++)
        if (*player)
            (*player)->FUN_0046fc70(~(*player)->player_bit & all);
}

#endif
