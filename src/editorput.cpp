// What the map editor puts on the ground: what's held made again, what
// stands on changed ground put at its height, and things put at random under
// the brush (0x6ad5f0 to 0x6b1670, 0x6c33d0).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "lists.h"
#include "string.h"
#include "editorshown.h"

extern "C" int __stdcall FUN_00561e90(Type_004127b0 *position);     // the ground's height there

// --- after the ground's height has changed ----------------------------------

static __forceinline int inside(int x, int y)
{
    const RECT &edges = DAT_00767abc->field_8;
    return x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom;
}

static __forceinline int water_at(const Type_004127b0 &position)
{
    return DAT_008180a0[position.field_2 >> 8][position.field_0 >> 8] & 0x1fff;
}

// The tiles become those with all that was changed: whole cells around them
// if a building's place was levelled
void Class_0073cd9c::FUN_006af330(RECT *tiles)
{
    int levelled = 0;
    BYTE directions[3] = {0, 0, 0};
    Type_004127b0 position(0, 0, 0);
    Class_0073a940 *level = DAT_00767abc;
    tiles->left = max(level->field_8.left, tiles->left - 1);
    tiles->right = min(level->field_8.right, tiles->right + 1);
    tiles->top = max(level->field_8.top, tiles->top - 1);
    tiles->bottom = min(level->field_8.bottom, tiles->bottom + 1);
    for (int cell_y = tiles->top >> 2; cell_y < tiles->bottom >> 2; cell_y++)
        for (int cell_x = tiles->left >> 2; cell_x < tiles->right >> 2; cell_x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[cell_y * GRID_WIDTH + cell_x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                if (!is_kind(object, 0x101) && !(is_kind(object, 0x201) && !(object->field_10[21] & 0x100)))
                    continue;
                position = object->field_24;
                if (position.field_4 & 0xe000)      // in a tunnel
                    continue;
                directions[0] = object->field_2a;
                directions[1] = object->field_2b;
                directions[2] = object->field_2c;
                if (is_kind(object, 0x10101)) {
                    // A building: the corners of all its tiles at their mean
                    int cells = object->field_14->field_1ac[directions[0] >> 6];
                    int left = (position.field_0 >> 8) - (cells >> 30 & 3);
                    int top = (position.field_2 >> 8) - (cells >> 28 & 3);
                    int bit = 0x8000;
                    int total = 0, corners = 0;
                    int x, y;
                    for (y = top; y < top + 4; y++)
                        for (x = left; x < left + 4; x++, bit >>= 1)
                            if (cells & bit && inside(x, y)) {
                                total += DAT_0099c8b8[y][x] + DAT_0099c8b8[y][x + 1] + DAT_0099c8b8[y + 1][x]
                                         + DAT_0099c8b8[y + 1][x + 1];
                                corners += 4;
                                set_kind(x, y, 3);
                                set_kind(x + 1, y, 3);
                                set_kind(x, y + 1, 3);
                                set_kind(x + 1, y + 1, 3);
                            }
                    if (corners <= 0)
                        continue;
                    levelled = 1;
                    int height = total / corners;
                    bit = 0x8000;
                    for (y = top; y < top + 4; y++)
                        for (x = left; x < left + 4; x++, bit >>= 1)
                            if (cells & bit && inside(x, y)) {
                                set_ground(x, y, height);
                                set_ground(x + 1, y, height);
                                set_ground(x, y + 1, height);
                                set_ground(x + 1, y + 1, height);
                            }
                    position.field_4 = height;
                } else if (is_kind(object, 0x201) || is_kind(object, 0x80101))
                    FUN_00561e90(&position);
                else {
                    switch (object->field_10[38] >> 3 & 7) {
                    case 2:             // on the water,
                        position.field_4 = water_at(position);
                        break;
                    case 1: {           // or on whichever is higher
                        int water = water_at(position);
                        if (FUN_00561e90(&position) > water)
                            position.field_4 = FUN_00561e90(&position);
                        else
                            position.field_4 = water_at(position);
                        break;
                    }
                    default:
                        FUN_00561e90(&position);
                        break;
                    }
                }
                object->FUN_00477700(&position, directions, 0);
            }
        }
    if (levelled) {
        RECT cells = {(tiles->left & ~3) - 4, (tiles->top & ~3) - 4, (tiles->right & ~3) + 4,
                      (tiles->bottom & ~3) + 4};
        if (cells.left < tiles->left)
            tiles->left = cells.left;
        if (cells.right > tiles->right)
            tiles->right = cells.right;
        if (cells.top < tiles->top)
            tiles->top = cells.top;
        if (cells.bottom > tiles->bottom)
            tiles->bottom = cells.bottom;
    }
}

// --- things at random -------------------------------------------------------

// The last picks, for nothing that's found to read them
extern "C" int DAT_00753d98;
extern "C" int DAT_00753d9c;
extern "C" int DAT_00753da0;
extern "C" int DAT_00753da4;

// One of so many at random, each as often
static __forceinline int pick(int count)
{
    int drawn = land_random();
    int share = 0x7fff / count;
    int picked = 0;
    for (int at = share; at <= drawn; at += share)
        picked++;
    return picked;
}

// How many things out of 0x8000 tiles, by the brush's force
const int OFTEN = 0x1999, SELDOM = 0xfff, RARELY = 0xaaa, ALWAYS = 0x8000;

// In some of the tiles whatever of the kind stood there is taken away and
// another put: by the mode one of the kinds pressed, and one of its entries.
// The first four of the mode 0x8000's are the small ones, for the small brush
void Class_0073cd9c::FUN_006b1670(RECT tiles)
{
    Class_00730aec *put = 0;
    char name[0x40];
    srand(GetTickCount());
    int chance;
    if (DAT_00a66a1c & EDIT_SMALL)
        chance = RARELY;
    else
        chance = DAT_00a66a1c & EDIT_MIDDLE ? SELDOM : OFTEN;
    Class_0073a940 *level = DAT_00767abc;
    if (tiles.right >= level->field_8.right - 1)
        tiles.right = level->field_8.right - 1;
    if (tiles.bottom >= level->field_8.bottom - 1)
        tiles.bottom = level->field_8.bottom - 1;
    if (tiles.left <= level->field_8.left + 1)
        tiles.left = level->field_8.left + 1;
    if (tiles.top <= level->field_8.top + 1)
        tiles.top = level->field_8.top + 1;
    if (DAT_00753b80 == 1)
        chance = ALWAYS;
    WORD first_y = (WORD)tiles.top;
    int columns = 0, rows = 0;
    for (int cell_y = tiles.top >> 2; cell_y <= tiles.bottom >> 2; cell_y++) {
        WORD first_x = (WORD)tiles.left;
        for (int cell_x = tiles.left >> 2; cell_x <= tiles.right >> 2; cell_x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[cell_y * GRID_WIDTH + cell_x];
            rows = 0;
            for (int y = first_y; y >> 2 == cell_y && y < tiles.bottom; y++) {
                columns = 0;
                for (int x = first_x; x >> 2 == cell_x && x < tiles.right; x++, columns++) {
                    if (land_random() > chance)
                        continue;
                    int index = -1, taken = 0;
                    while (List<Inline>::next_live(cell, index)) {
                        Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                        if (is_kind(object, 0x201)) {
                            Type_004127b0 at = object->field_24;
                            if (at.field_0 >> 8 == x && at.field_2 >> 8 == y) {
                                object->FUN_00476a20(0);
                                break;
                            }
                        } else if (is_kind(object, 0x80101)) {
                            Type_004127b0 at = object->field_24;
                            if (at.field_0 >> 8 == x && at.field_2 >> 8 == y) {
                                taken = 1;
                                break;
                            }
                        }
                    }
                    if (taken || DAT_008dc8a0[y][x] & 0x7000)
                        continue;
                    if (DAT_00a66a1c & MODE_GROUP_B) {
                        if (!field_b7c)
                            goto done;
                        int kind = random_bit(field_b7c);
                        DAT_00753d98 = pick(field_b54[kind]);
                        strcpy(name, field_8fc[kind].field_0[DAT_00753d98]);
                    } else {
                        if (!field_e00) {
                            land_random();
                            goto done;
                        }
                        int kind = random_bit(field_e00);
                        int count = field_dd8[kind];
                        int small_ones;
                        switch (DAT_00753b80) {
                        case 1:
                            DAT_00753d9c = pick(count);
                            strcpy(name, field_b80[kind].field_0[DAT_00753d9c]);
                            break;
                        case 2:
                        case 3:
                        case 4:
                            if (DAT_00753b80 == 2)
                                small_ones = land_random() > 0x3fff || count <= 4;
                            else
                                small_ones = count <= 4;
                            if (small_ones) {
                                DAT_00753da4 = pick(count);
                                if (count <= DAT_00753da4)
                                    DAT_00753da4 = 0;
                                strcpy(name, field_b80[kind].field_0[DAT_00753da4]);
                            } else {
                                DAT_00753da0 = pick(count);
                                if (count <= DAT_00753da0 + 4)
                                    DAT_00753da0 = 0;
                                strcpy(name, field_b80[kind].field_0[DAT_00753da0 + 4]);
                            }
                            break;
                        }
                    }
                    Class_00730aec *made = FUN_00475550(DAT_00767ac0.FUN_004ba660(name), 0, 1);
                    let_go(put);
                    put = made;
                    made->FUN_0049bd80(x, y, 0, 0, 1);
                }
                rows++;
            }
            first_x += columns;
        }
        first_y += rows;
    }
done:
    let_go(put);
}

// --- tunnels ----------------------------------------------------------------

extern "C" DWORD DAT_008dc8a0[256][256];
extern "C" WORD DAT_0097c8b8[256][256];     // the tunnels' heights: 0x200 more where there's none
extern "C" BYTE DAT_007b00a0[256][256];     // their looks: 0x40 none, 0x41 marked
extern "C" int __stdcall FUN_006b9ac0(int left, int top, int right, int bottom);   // their walls again


const int DEPTH = 0x200;

// With the left button tunnels dug on some tiles, with one of the looks
// chosen, and with the right one filled again, what stands in them taken
// away. While the button 0x52c is pressed the tiles without one are only
// marked, or no longer
void Class_0073cd9c::FUN_006b9480(RECT tiles, int keys)
{
    int x, y;
    if (keys & 1) {
        if (field_f94) {
            for (y = tiles.top; y < tiles.bottom; y++)
                for (x = tiles.left; x < tiles.right; x++)
                    if (!(DAT_008dc8a0[y][x] & TUNNEL))
                        DAT_007b00a0[y][x] = 0x41;
            return;
        }
        if (!field_f84)
            return;
        Class_0073a940 *level = DAT_00767abc;
        int border = level->field_34;
        if (tiles.left <= level->field_8.left + border || tiles.top <= level->field_8.top + border
            || tiles.right >= level->field_8.right - border - 1
            || tiles.bottom >= level->field_8.bottom - border - 1)
            return;
        for (y = tiles.top; y < tiles.bottom; y++)
            for (x = tiles.left; x < tiles.right; x++) {
                if (!(DAT_008dc8a0[y][x] & TUNNEL)) {
                    DAT_008dc8a0[y][x] |= TUNNEL;
                    tell_map(1, x, y, 1);
                    tell_map(1, x, y, 1);
                    DAT_0097c8b8[y][x] -= DEPTH;
                }
                int look = random_bit(field_f84);
                DAT_007b00a0[y][x] = (BYTE)((field_f80 << 4) + look);
            }
        FUN_006b9ac0(tiles.left - 1, tiles.top - 1, tiles.right + 1, tiles.bottom + 1);
    } else if (keys & 2) {
        for (y = tiles.top; y < tiles.bottom; y++)
            for (x = tiles.left; x < tiles.right; x++) {
                if (!field_f94 && DAT_008dc8a0[y][x] & TUNNEL) {
                    DAT_008dc8a0[y][x] &= ~TUNNEL;
                    tell_map(1, x, y, 1);
                    tell_map(1, x, y, 1);
                    DAT_0097c8b8[y][x] += DEPTH;
                    DAT_007b00a0[y][x] = 0x40;
                } else if (DAT_007b00a0[y][x] == 0x41)
                    DAT_007b00a0[y][x] = 0x40;
            }
        for (int cell_y = tiles.top >> 2; cell_y <= tiles.bottom >> 2; cell_y++)
            for (int cell_x = tiles.left >> 2; cell_x <= tiles.right >> 2; cell_x++) {
                Class_00733c70 *&cell = DAT_009cc8b8[cell_y * GRID_WIDTH + cell_x];
                int index = -1;
                while (List<Inline>::next_live(cell, index)) {
                    Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                    Type_004127b0 at = object->field_24;
                    if ((at.field_4 & 0xe000) == 0x2000
                        && at.field_0 >> 8 >= tiles.left && at.field_0 >> 8 < tiles.right
                        && at.field_2 >> 8 >= tiles.top && at.field_2 >> 8 < tiles.bottom)
                        object->FUN_00476a20(0);
                }
            }
        FUN_006b9ac0(tiles.left - 1, tiles.top - 1, tiles.right + 1, tiles.bottom + 1);
    }
}

// --- what's held to put -----------------------------------------------------

extern "C" const char DAT_007544b4[];   // MARKPOINT

// What's chosen in the panel made, to put with the mouse, and shown in the
// window beside the panel: a building or an artefact with the parts its line
// names, or a point
int Class_0073cd9c::FUN_006afac0()
{
    Type_006fe590 name;
    Class_0073d17c *lines = 0;
    int entry, i;
    name.init();
    if (DAT_00a469c4 && !(DAT_00a66a1c & PUT_POINTS) && !(DAT_00a66a1c & PUT_MARKERS) && field_8c4 < 0) {
        Class_0073bd58 *view = (Class_0073bd58 *)DAT_00a469c4->FUN_0062a140(0x3e8);
        if (view)
            show_nothing(view);
    }
    if (DAT_00a66a1c & PUT_POINTS) {
        entry = field_1100;
        name.assign(DAT_007544b4);
    } else if (DAT_00a66a1c & PUT_MARKERS) {
        entry = field_1104;
        name.assign(DAT_007544b4);
    } else if (DAT_00a66a1c & PUT_ARTEFACTS) {
        if (field_8c4 < 0 || field_8c4 >= field_10ac.field_8) {
            name.release();
            return 0;
        }
        entry = DAT_00767ac0.FUN_004ba660(field_10ac.field_4[field_8c4].field_0->field_c);
        name.ref(&field_10ac.field_4[field_8c4]);
        lines = &field_10ac;
        field_87c = 1;
    } else {
        if (field_8c4 < 0) {
            clear(field_8ec, DAT_0073cd98);
            name.release();
            return 0;
        }
        switch (field_8b8) {
        case 0: lines = &field_1098; break;
        case 1: lines = &field_1020; break;
        case 2: lines = &field_1034; break;
        case 3: lines = &field_1048; break;
        default:
            name.release();
            return 0;
        }
        int length;
        if (!first_word(lines, field_8c4, length)) {
            name.release();
            return 0;
        }
        Type_006fe590 line, word;
        line.copy(&lines->field_4[field_8c4]);
        entry = DAT_00767ac0.FUN_004ba660(line.FUN_006ff440(&word, length)->field_0->field_c);
        word.release();
        line.release();
        Type_006fe590 again, part;
        again.copy(&lines->field_4[field_8c4]);
        name.ref(again.FUN_006ff440(&part, length));
        part.release();
        again.release();
    }
    Class_00730aec *object = FUN_00475550(entry, FUN_0047e0a0(), 1);
    if (!object) {
        name.release();
        return 0;
    }
    let_go(field_8ec);
    field_8ec = object;
    if (!DAT_00a469c4)
        FUN_006c5070(0x10000000);
    if (entry == -1) {
        DAT_00a469c4->FUN_00629520(0);
        name.release();
        return 1;
    }
    Class_0073bd58 *view = (Class_0073bd58 *)DAT_00a469c4->FUN_0062a140(0x3e8);
    NineMeshes meshes;
    int own_parts = 0;                  // whether the entry's own weapons are shown
    int parts = 1;
    if (!lines && field_8c4 >= 0) {
        meshes.drop();
        name.release();
        return 0;
    }
    const Type_00550230 *values = DAT_00767ac0.values_by_id(entry);
    const float *look = shown_look(values);
    float distance = look[2];
    if (!field_8b8) {                   // nobody's: farther for a high one
        distance += 3;
        WORD height = object->field_14->field_17c[0];
        if (height > 200)
            distance += 3;
        if (height > 500)
            distance += 3;
    }
    for (i = 0; i < 5; i++)
        view->FUN_0062f060(i);
    char names[5][0x20];
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    if (field_8c4 < 0)
        strcpy(names[0], DAT_00767ac0.entry_by_id(entry)->field_4);
    else {
        Type_006fe590 line;
        line.copy(&lines->field_4[field_8c4]);
        parts = sscanf(line.field_0->field_c, DAT_007544a0, names[0], names[1], names[2], names[3], names[4]);
        line.release();
    }
    int own[5];                         // the entry's own parts, from the second on
    own[0] = 0;
    if ((values[0].word & 0x10101) == 0x10101 && parts == 1) {
        own[1] = values[35].word;
        own[2] = values[37].word;
        own[3] = values[39].word;
        own[4] = values[41].word;
        own_parts = 1;
    }
    int count = 0;
    for (i = 0; i < 5; i++) {
        if (strlen(names[i]))
            add_named_mesh(meshes, count, names[i]);
        else if (own_parts && own[i] != -1)
            hold_mesh(meshes.field_0[count++], DAT_00767ac0.values_by_id(own[i])[1].text);
    }
    view->FUN_0062ec80(meshes.field_0, 0, distance, look[0], look[1], look[3], look[4]);
    view->FUN_0062ed00(-0.1f, 0, 0);
    DAT_00a469c4->FUN_00629520(5);
    meshes.drop();
    name.release();
    return 1;
}
