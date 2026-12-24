// The harness's view of the game's world (hook/world.h).
#include <windows.h>
#include "world.h"

#ifndef PORT
// What the trace reads is where its name says, checked as this is compiled
#define PLACED(object, field, at) \
    typedef char placed_##object##_##field[(int)&((object *)0)->field == at ? 1 : -1]
PLACED(Class_00730aec, field_24, 0x24);
PLACED(Class_00730aec, field_2a, 0x2a);
PLACED(Class_00730aec, field_30, 0x30);
PLACED(Class_0072b6fc, field_64, 0x64);
PLACED(Class_0072b6fc, field_c7, 0xc7);
PLACED(Class_0072b6fc, field_cc, 0xcc);
PLACED(Class_0072b6fc, field_d4, 0xd4);
PLACED(Class_0072b6fc, field_d8, 0xd8);
PLACED(Class_0072b6fc, field_dc, 0xdc);
PLACED(Class_0072b6fc, field_f0, 0xf0);
PLACED(Class_0072c744, field_fc, 0xfc);
PLACED(Class_0072c744, field_21c, 0x21c);
PLACED(Class_00730a1c, field_8, 0x8);
PLACED(Class_00730a1c, field_3c, 0x3c);
PLACED(Class_00730a1c, field_58, 0x58);
PLACED(Class_00730a1c, field_70, 0x70);
PLACED(Class_00730a1c, field_72, 0x72);
PLACED(Class_00730a1c, field_74, 0x74);
PLACED(Class_00730a1c, field_12c, 0x12c);
PLACED(Class_00730a1c, field_140, 0x140);
PLACED(Class_00733b90, field_22, 0x22);
PLACED(Class_00733b90, field_48, 0x48);
PLACED(Class_00733b90, field_134, 0x134);
PLACED(Class_00733b90, field_10c, 0x10c);
PLACED(Class_0073a940, field_8, 0x8);
#endif

extern "C" Class_0073a940 *DAT_00767abc;     // the current level; after the world tick, 0x4c82b0's

// A level's cells, from the tiles it covers (+8 to +0x14), or false
static bool level_bounds(const Class_0073a940 *level, int &x0, int &y0, int &x1, int &y1)
{
    if (!level)
        return false;
    x0 = level->field_8.left >> 2;
    x1 = level->field_8.right >> 2;
    y0 = level->field_8.top >> 2;
    y1 = level->field_8.bottom >> 2;
    return x0 >= 0 && y0 >= 0 && x1 <= GRID_WIDTH && y1 <= GRID_WIDTH;
}

bool grid_bounds(int &x0, int &y0, int &x1, int &y1)
{
    return level_bounds(DAT_00767abc, x0, y0, x1, y1);
}

Class_00733c70 *grid_cell(int cell)
{
    return DAT_009cc8b8[cell];
}

int grid_cells(WORD *cells)
{
    static BYTE seen[GRID_WIDTH * GRID_WIDTH];
    int n = 0, i;
    for (i = 0; i < GRID_WIDTH * GRID_WIDTH; i++)
        seen[i] = 0;
    for (int level = 0; level < 4; level++) {
        int x0, y0, x1, y1;
        if (!level_bounds(DAT_00767aac[level], x0, y0, x1, y1))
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
        const Class_00733c70 *list = grid_cell(cells[c]);
        if (!list)
            continue;
        WORD live = 0;
        for (int i = 0; i < list->field_8; i++) {
            const GridObject *o = static_cast<const GridObject *>(list->field_4[i]);
            if (!o || !(o->field_4 & 1))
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
    const Class_00733c70 *list = grid_cell(cell);
    if (!list)
        return NULL;
    WORD live = 0;
    for (int i = 0; i < list->field_8; i++) {
        GridObject *o = static_cast<GridObject *>(list->field_4[i]);
        if (!o || !(o->field_4 & 1))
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

Class_0072dd94 *new_command(WORD type, const BYTE *params, GridObject *target)
{
    Class_0072dd94 *c = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
    if (!c)
        return NULL;
    c = c->FUN_00455b50(type);
    for (int i = 0; i < (int)sizeof c->field_10; i++)
        c->field_10[i] = params[i];
    c->field_16[0] = params[6];
    c->field_16[1] = params[7];
    c->field_18 = dword_at(params + 8);
    c->field_1c = (int)dword_at(params + 12);
    c->field_20 = (int)dword_at(params + 16);
    hold(c->field_24, (Class_0073d150 *)target);
    return c;
}

void command_params(const Class_0072dd94 *c, BYTE *params)
{
    for (int i = 0; i < (int)sizeof c->field_10; i++)
        params[i] = c->field_10[i];
    params[6] = c->field_16[0];
    params[7] = c->field_16[1];
    put_dword(params + 8, c->field_18);
    put_dword(params + 12, (DWORD)c->field_1c);
    put_dword(params + 16, (DWORD)c->field_20);
}

void give_command(GridObject *object, Class_0072dd94 *command)
{
    static_cast<Class_0072b6fc *>(static_cast<Class_0073d150 *>(object))->FUN_005463a0_s346(command);
}

Class_00733b90 *player_part(WORD number)
{
    const Class_0073a940 *level = DAT_00767abc;
    if (number >= 16 || !DAT_00767a6c[number] || !level)
        return NULL;
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == level)
            return DAT_00767a6c[number]->field_8[i];
    return NULL;
}
