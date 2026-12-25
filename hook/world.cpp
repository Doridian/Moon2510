// The harness's view of the game's world (hook/world.h).
#include <windows.h>
#include "world.h"

#ifndef PORT
// What the trace reads is where its name says, checked as this is compiled
#define PLACED(object, field, at) \
    typedef char placed_##object##_##field[(int)&((object *)0)->field == at ? 1 : -1]
PLACED(MapObject, position, 0x24);
PLACED(MapObject, heading, 0x2a);
PLACED(MapObject, parent, 0x30);
PLACED(CActive, object_number, 0x64);
PLACED(CActive, kept_timed_flags, 0xc7);
PLACED(CActive, held_target, 0xcc);
PLACED(CActive, command, 0xd4);
PLACED(CActive, command_flags, 0xd8);
PLACED(CActive, commands, 0xdc);
PLACED(CActive, command_index, 0xf0);
PLACED(Building, building_kind, 0xfc);
PLACED(Building, money, 0x21c);
PLACED(Player, parts, 0x8);
PLACED(Player, allies, 0x3c);
PLACED(Player, research, 0x58);
PLACED(Player, alliances_offered, 0x70);
PLACED(Player, alliances_received, 0x72);
PLACED(Player, alliance_offer_numbers, 0x74);
PLACED(Player, research_queue, 0x12c);
PLACED(Player, research_index, 0x140);
PLACED(PlayerPart, lent_view, 0x22);
PLACED(PlayerPart, money, 0x48);
PLACED(PlayerPart, statistics, 0x134);
PLACED(PlayerPart, pending_orders, 0x10c);
PLACED(Level, edges, 0x8);
#endif

extern "C" Level *g_current_level;           // the current level; after the world tick, get_level's

// A level's cells, from the tiles it covers (+8 to +0x14), or false
static bool level_bounds(const Level *level, int &x0, int &y0, int &x1, int &y1)
{
    if (!level)
        return false;
    x0 = level->edges.left >> 2;
    x1 = level->edges.right >> 2;
    y0 = level->edges.top >> 2;
    y1 = level->edges.bottom >> 2;
    return x0 >= 0 && y0 >= 0 && x1 <= GRID_WIDTH && y1 <= GRID_WIDTH;
}

bool grid_bounds(int &x0, int &y0, int &x1, int &y1)
{
    return level_bounds(g_current_level, x0, y0, x1, y1);
}

CellArray *grid_cell(int cell)
{
    return g_cells[cell];
}

int grid_cells(WORD *cells)
{
    static BYTE seen[GRID_WIDTH * GRID_WIDTH];
    int n = 0, i;
    for (i = 0; i < GRID_WIDTH * GRID_WIDTH; i++)
        seen[i] = 0;
    for (int level = 0; level < 4; level++) {
        int x0, y0, x1, y1;
        if (!level_bounds(g_levels[level], x0, y0, x1, y1))
            continue;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                int cell = y * GRID_WIDTH + x;
                if (!seen[cell]) {
                    seen[cell] = 1;
                    cells[n++] = (WORD)cell;
                }
            }
    }
    return n;
}

bool grid_find(const GridObject *object, WORD &cell, WORD &rank)
{
    static WORD cells[GRID_WIDTH * GRID_WIDTH];
    int n = grid_cells(cells);
    for (int c = 0; c < n; c++) {
        const CellArray *list = grid_cell(cells[c]);
        if (!list)
            continue;
        WORD live = 0;
        for (int i = 0; i < list->count; i++) {
            const GridObject *o = static_cast<const GridObject *>(list->elements[i]);
            if (!o || !(o->flags & 1))
                continue;
            if (o == object) {
                cell = cells[c];
                rank = live;
                return true;
            }
            live++;
        }
    }
    return false;
}

GridObject *grid_at(WORD cell, WORD rank)
{
    if (cell >= GRID_WIDTH * GRID_WIDTH)
        return NULL;
    const CellArray *list = grid_cell(cell);
    if (!list)
        return NULL;
    WORD live = 0;
    for (int i = 0; i < list->count; i++) {
        GridObject *o = static_cast<GridObject *>(list->elements[i]);
        if (!o || !(o->flags & 1))
            continue;
        if (live++ == rank)
            return o;
    }
    return NULL;
}

static DWORD dword_at(const BYTE *b)
{
    return b[0] | (DWORD)b[1] << 8 | (DWORD)b[2] << 16 | (DWORD)b[3] << 24;
}

static void put_dword(BYTE *b, DWORD v)
{
    b[0] = (BYTE)v;
    b[1] = (BYTE)(v >> 8);
    b[2] = (BYTE)(v >> 16);
    b[3] = (BYTE)(v >> 24);
}

UnitCommand *new_command(WORD type, const BYTE *params, GridObject *target)
{
    UnitCommand *c = (UnitCommand *)allocate_command(sizeof(UnitCommand));
    if (!c)
        return NULL;
    c = c->construct(type);
    for (int i = 0; i < (int)sizeof c->parameters; i++)
        c->parameters[i] = params[i];
    c->field_16[0] = params[6];
    c->field_16[1] = params[7];
    c->parameter = dword_at(params + 8);
    c->field_1c = (int)dword_at(params + 12);
    c->field_20 = (int)dword_at(params + 16);
    hold(c->target_object, (CountedObject *)target);
    return c;
}

void command_params(const UnitCommand *c, BYTE *params)
{
    for (int i = 0; i < (int)sizeof c->parameters; i++)
        params[i] = c->parameters[i];
    params[6] = c->field_16[0];
    params[7] = c->field_16[1];
    put_dword(params + 8, c->parameter);
    put_dword(params + 12, (DWORD)c->field_1c);
    put_dword(params + 16, (DWORD)c->field_20);
}

void give_command(GridObject *object, UnitCommand *command)
{
    static_cast<CActive *>(static_cast<CountedObject *>(object))->give_command(command);
}

PlayerPart *player_part(WORD number)
{
    const Level *level = g_current_level;
    if (number >= 16 || !g_players[number] || !level)
        return NULL;
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return g_players[number]->parts[i];
    return NULL;
}
