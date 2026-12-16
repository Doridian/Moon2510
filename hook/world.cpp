// The harness's view of the game's world (hook/world.h).
#include <windows.h>
#include "world.h"

extern "C" GridList *DAT_009cc8b8[];
extern "C" Level *DAT_00767abc;     // the current level; after the world tick, 0x4c82b0's

typedef int (__fastcall *GiveMethod)(void *self, int, Class_0072dd94 *command);

bool grid_bounds(int &x0, int &y0, int &x1, int &y1)
{
    const Level *level = DAT_00767abc;
    if (!level)
        return false;
    x0 = level->field_8 >> 2;
    x1 = level->field_10 >> 2;
    y0 = level->field_c >> 2;
    y1 = level->field_14 >> 2;
    return x0 >= 0 && y0 >= 0 && x1 <= GRID_WIDTH && y1 <= GRID_WIDTH;
}

GridList *grid_cell(int cell)
{
    return DAT_009cc8b8[cell];
}

bool grid_find(const GridObject *object, WORD &cell, WORD &rank)
{
    int x0, y0, x1, y1;
    if (!grid_bounds(x0, y0, x1, y1))
        return false;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            const GridList *list = grid_cell(y * GRID_WIDTH + x);
            if (!list)
                continue;
            WORD live = 0;
            for (int i = 0; i < list->count; i++) {
                const GridObject *o = list->items[i];
                if (!o || !(o->field_4 & 1))
                    continue;
                if (o == object) {
                    cell = (WORD)(y * GRID_WIDTH + x);
                    rank = live;
                    return true;
                }
                live++;
            }
        }
    }
    return false;
}

GridObject *grid_at(WORD cell, WORD rank)
{
    if (cell >= GRID_WIDTH * GRID_WIDTH)
        return NULL;
    const GridList *list = grid_cell(cell);
    if (!list)
        return NULL;
    WORD live = 0;
    for (int i = 0; i < list->count; i++) {
        GridObject *o = list->items[i];
        if (!o || !(o->field_4 & 1))
            continue;
        if (live++ == rank)
            return o;
    }
    return NULL;
}

Class_0072dd94 *new_command(WORD type, const BYTE *params)
{
    Class_0072dd94 *c = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
    if (!c)
        return NULL;
    c = c->FUN_00455b50(type);
    for (int i = 0; i < (int)sizeof c->field_10; i++)
        c->field_10[i] = params[i];
    return c;
}

void give_command(GridObject *object, Class_0072dd94 *command)
{
    ((GiveMethod)(*(void ***)object)[0x568 / 4])(object, 0, command);
}
