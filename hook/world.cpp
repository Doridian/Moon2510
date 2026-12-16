// The harness's view of the game's world (hook/world.h).
#include <windows.h>
#include "world.h"

extern "C" GridList *DAT_009cc8b8[];
extern "C" Level *DAT_00767abc;     // the current level; after the world tick, 0x4c82b0's

extern "C" void *__stdcall FUN_004614b0(unsigned size);                 // the commands' pool
// __thiscall, called as __fastcall: the object in ECX, nothing in EDX
extern "C" Command *__fastcall FUN_00455b50(void *memory, int, int type);  // a command

typedef void (__fastcall *Method)(void *self, int);
typedef void (__fastcall *Method1)(void *self, int, int argument);
typedef int (__fastcall *GiveMethod)(void *self, int, Command *command);

void release(Counted *object)
{
    if (!object || --object->refs != 0)
        return;
    if (object->flags & 1)
        ((Method)object->vtable[0x14 / 4])(object, 0);
    ((Method1)object->vtable[0xc / 4])(object, 0, 1);
}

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
                if (!o || !(o->flags & 1))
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
        if (!o || !(o->flags & 1))
            continue;
        if (live++ == rank)
            return o;
    }
    return NULL;
}

Command *new_command(WORD type, const BYTE *params)
{
    void *memory = FUN_004614b0(sizeof(Command));
    if (!memory)
        return NULL;
    Command *c = FUN_00455b50(memory, 0, type);
    for (int i = 0; i < (int)sizeof c->params; i++)
        c->params[i] = params[i];
    return c;
}

void give_command(GridObject *object, Command *command)
{
    ((GiveMethod)object->vtable[0x568 / 4])(object, 0, command);
}
