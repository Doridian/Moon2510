// The map editor's level (0x6b5610, 0x6bf630, 0x6c4cb0): one shown, and what
// it's checked for before it's saved.
#include <windows.h>
#include <stdio.h>
#include "editor.h"
#include "string.h"
#include "lists.h"
#include "levels.h"
#include "views.h"
#include "region.h"

extern "C" const char DAT_00754870[];   // "translateEditorWrongObjects"
extern "C" const char DAT_007547cc[];   // "translateEditorStartingPointRequired"
extern "C" WORD DAT_00767f70[2][GRID_WIDTH][GRID_WIDTH];    // the players a cell is hidden from
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);
extern "C" int __stdcall FUN_00569bb0(Class_00730a1c *player);

// --- players ----------------------------------------------------------------

// A cell of a layer hidden no longer from a player and those whose view it has
static __forceinline void show_cell(Class_00730a1c *player, int x, int y, int layer)
{
    Class_00730a1c *owner = player->FUN_0046ded0(0)->field_8;
    WORD &cell = DAT_00767f70[layer][y][x];
    WORD bits = cell;
    if ((WORD)((owner->field_42 | owner->field_3e) & bits)) {
        cell = owner->field_44 & owner->field_40 & bits;
        if (DAT_0078b094 & (WORD)((owner->field_42 | owner->field_3e) & bits))
            FUN_0046fa20(x, y, layer);
    }
}

// A player made for the editor, which sees the whole level
static __forceinline Class_00730a1c *make_player(int number, int race)
{
    Class_00730a1c *player = FUN_00469510(number, number, race, 0, 0, 0, 0);
    for (int y = DAT_00767abc->field_8.top >> 2; y < DAT_00767abc->field_8.bottom >> 2; y++)
        for (int x = DAT_00767abc->field_8.left >> 2; x < DAT_00767abc->field_8.right >> 2; x++) {
            show_cell(player, x, y, 0);
            show_cell(player, x, y, 1);
        }
    return player;
}

// Every player the friend of all the others
static __forceinline void make_friends()
{
    int all = 0;
    for (int i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            all |= 1 << i;
    for (Class_00730a1c **player = DAT_00767a6c; player < DAT_00767a6c + 16; player++)
        if (*player)
            (*player)->FUN_0046fc70(~(*player)->field_30 & all);
}

// A starting point's object put at a tile, and the level told
__forceinline void Class_0073cd9c::put_start(Class_0073a940 *level, Class_00730a1c *player, int number,
                                             int x, int y)
{
    Class_00730aec *object = FUN_00475550(field_1100, player->FUN_0046ded0(0), 1);
    let_go(field_10c0[number]);
    field_10c0[number] = object;
    object->FUN_0049bd80(x, y, 0, 0, 1);
    if (x >= 0 && y >= 0) {
        x -= level->field_8.left;
        y -= level->field_8.top;
    }
    level->field_48.FUN_00568b00(number, x, y);
}

// --- shown ------------------------------------------------------------------

__forceinline void Class_0073cd9c::count_resources()
{
    LSType_00715ff0 text;
    text.init();
    field_8f4 = 0;
    for (int y = DAT_00767abc->field_8.top; y < DAT_00767abc->field_8.bottom; y++)
        for (int x = DAT_00767abc->field_8.left; x < DAT_00767abc->field_8.right; x++)
            field_8f4 += DAT_009bc8b8[y][x];
    text.release();
}

void Class_0073cd9c::FUN_006b5610(Class_0073a940 *level)
{
    int i;
    for (i = 0; i < 16; i++) {
        const Type_00568a30::Start &start = level->field_48.field_24[i];
        if (start.field_4 & 1) {
            int x = level->field_8.left + start.field_0;
            int y = level->field_8.top + start.field_1;
            int race = (!(start.field_4 & 1) ? -1 : start.field_0) < 0 ? -1 : start.field_4 >> 2 & 3;
            put_start(level, make_player(i, race > 0 ? race : 1), i, x, y);
        }
    }
    count_resources();
    LSType_00715ff0 text;
    text.init();
    LS_00408f00(&text, L"%u", (unsigned)(field_8f4 * DAT_007411a0) / DAT_0074119c);
    field_14d4[3]->FUN_0062afc0(0x52d, &text);
    FUN_006ab5f0(0);
    FUN_006bf630(0);
    if (!FUN_0047e0a0()) {
        for (i = 0; i < 16; i++)
            if (DAT_00767a6c[i] && level->field_48.field_24[i].field_4 & 1) {
                FUN_0047d650(DAT_00767a6c[i]->FUN_0046ded0(0));
                DAT_00a469e8 = i;
                break;
            }
    }
    if (!FUN_0047e0a0()) {
        Class_00730a1c *player = FUN_00469510(0, 0, 1, 0, 0, 0, 0);
        FUN_0047d650(player->FUN_0046ded0(0));
        put_start(level, player, 0,
                  level->field_8.left + (level->field_8.right - level->field_8.left) / 2,
                  level->field_8.top + (level->field_8.bottom - level->field_8.top) / 2);
        DAT_00a469e8 = 0;
    }
    make_friends();
    RECT &edges = DAT_00767abc->field_8;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = edges.right >> 2, bottom = edges.bottom >> 2;
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                if (!object->field_30)
                    ((Class_007372b8 *)object)->FUN_00547ac0_s303(1);
            }
        }
    FUN_00569bb0(FUN_0047e0a0()->field_8);
    unsigned mode = DAT_00a66a1c & 0x3ffc0;
    FUN_006a7110(0);
    FUN_006a7110(mode);
    if (DAT_00a66a1c & 0x1400)
        FUN_006c0620(field_14d4[2], 0x52b);
    field_1128.left = field_1128.right = field_1128.top = field_1128.bottom = 0;
    text.release();
}

// --- checked before it's saved ----------------------------------------------

// The part shown changed: what's at the mouse was the one's before
__forceinline void Class_0073cd9c::drop_held()
{
    if (field_8ec) {
        clear(field_8ec, DAT_0073cd98);
        FUN_006afac0();
    }
}

// Whether a tile isn't a cliff and has a way out
static __forceinline int can_start(int x, int y)
{
    if ((int)(DAT_008dc8a0[y][x] & 0xf) >= 8)
        return 0;
    for (int way = 0; way <= 7; way++)
        if (is_open(x, y, 0, way))
            return 1;
    return 0;
}

// A starting point under water or on a slope put on the nearest tile it can
// be on, around it ring by ring. With none in the level it's taken away, and 0
int Class_0073cd9c::FUN_006c5360(int player)
{
    Class_0073a940 *level = DAT_00767abc;
    const Type_00568a30::Start &start = level->field_48.field_24[player];
    int x = player, y = player;             // the original's own, if it isn't set
    if (start.field_4 & 1) {
        x = level->field_8.left + start.field_0;
        y = level->field_8.top + start.field_1;
    }
    if (DAT_0099c8b8[y][x] > (DAT_008180a0[y][x] & 0x1fff)) {
        int slope = DAT_008dc8a0[y][x] & 0xf;
        if (slope != 0xb && slope != 0xc)
            return 1;
    }
    int inside;
    int side = 2;
    do {
        x--;
        y--;
        inside = 0;
        int i = 0;
        if (y >= DAT_00767abc->field_8.top) {
            inside = 1;
            for (; i < side; i++, x++)
                if (x >= DAT_00767abc->field_8.left && x < DAT_00767abc->field_8.right && can_start(x, y))
                    goto found;
        } else {
            x += side;
            i += side;
        }
        if (x < DAT_00767abc->field_8.right) {
            inside = 1;
            for (; i < 2 * side; i++, y++)
                if (y >= DAT_00767abc->field_8.top && y < DAT_00767abc->field_8.bottom && can_start(x, y))
                    goto found;
        } else {
            y += side;
            i += side;
        }
        if (y < DAT_00767abc->field_8.bottom) {
            inside = 1;
            for (; i < 3 * side; i++, x--)
                if (x >= DAT_00767abc->field_8.left && x < DAT_00767abc->field_8.right && can_start(x, y))
                    goto found;
        } else {
            x -= side;
            i += side;
        }
        if (x >= DAT_00767abc->field_8.left) {
            inside = 1;
            for (; i < 4 * side; i++, y--)
                if (y >= DAT_00767abc->field_8.top && y < DAT_00767abc->field_8.bottom && can_start(x, y))
                    goto found;
        } else {
            y -= side;
        }
        side += 2;
    } while (inside);
    ((Class_00730aec *)field_10c0[player])->FUN_00476a20(0);
    level->field_48.FUN_00568b00(player, -1, -1);
    return 0;
found:
    int kept = field_8e0;
    unsigned mode = DAT_00a66a1c;
    field_8e0 = player;
    DAT_00a66a1c |= 1;
    FUN_006c33d0(Type_004127b0(x, y, 0));
    field_8e0 = kept;
    DAT_00a66a1c = mode;
    return 1;
}

// Players without a unit taken away, another one's part shown if it was
// theirs. Then with a, 0 and a message if one left has no starting point
int Class_0073cd9c::FUN_006bf630(int a)
{
    Class_0073a940 *level = DAT_00767abc;
    int changed = 0;
    int units[16] = {0};
    int i;
    for (int y = level->field_8.top >> 2; y < level->field_8.bottom >> 2; y++)
        for (int x = level->field_8.left >> 2; x < level->field_8.right >> 2; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                if (is_kind(object, 0x101))
                    units[object->FUN_0049bd90_s81()]++;
            }
        }
    int players = 0;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            players++;
    if (players > 1) {
        for (i = 0; i < 16; i++) {
            if (!DAT_00767a6c[i] || units[i])
                continue;
            Class_00733b90 *part = DAT_00767a6c[i]->FUN_0046ded0(0);
            if (FUN_0047e0a0() != part) {
                FUN_00468ee0(DAT_00767a6c[i]);
                continue;
            }
            FUN_0047d650(0);
            FUN_00468ee0(DAT_00767a6c[i]);
            int other;
            for (other = 0; other < 16; other++)
                if (DAT_00767a6c[other]) {
                    FUN_0047d650(DAT_00767a6c[other]->FUN_0046ded0(0));
                    DAT_00a469e8 = other;
                    changed = 1;
                    drop_held();
                    break;
                }
            if (other == 16) {
                FUN_0047d650(make_player(0, 1)->FUN_0046ded0(0));
                DAT_00a469e8 = 0;
                drop_held();
            }
        }
        make_friends();
        if (changed)
            FUN_00569bb0(FUN_0047e0a0()->field_8);
    }
    if (a) {
        LSType_00715ff0 format, text;
#ifdef PORT
        WCHAR missing[48];              // the original's 32 are too few for 14 players and more
#else
        WCHAR missing[32];
#endif
        WCHAR *end = missing;
        format.init();
        text.init();
        missing[0] = 0;
        for (i = 0; i < 16; i++)
            if (DAT_00767a6c[i]
                && !(level->field_48.field_24[i].field_4 & 1 && FUN_006c5360(i))) {
#ifdef PORT                              // whose swprintf has 32-bit characters
                char number[8];
                sprintf(number, "%d,", i);
                for (int at = 0; !at || number[at - 1]; at++)
                    end[at] = number[at];
#else
                swprintf(end, L"%d,", i);
#endif
                end += wcslen(end);
            }
        if (wcslen(missing)) {
            end[-1] = 0;
            look_up_text(&format, DAT_007547cc);
            LS_00408f00(&text, format.field_0->field_c, missing);
            FUN_006279d0(text.field_0->field_c, 0, 0, 0, 0, 0, 0);
            text.release();
            format.release();
            return 0;
        }
        text.release();
        format.release();
    }
    return 1;
}

// Objects where they can't be: a building under water that isn't of kind 7, a
// thing not made for water or for land. Taken away with a, else 0 and a question
int Class_0073cd9c::FUN_006c4cb0(int a)
{
    int found = 0;
    RECT all = DAT_00767abc->field_8;
    if (DAT_00a66a1c & 0x400000)
        return 0;
    FUN_006af330(&all);
    RECT &edges = DAT_00767abc->field_8;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = edges.right >> 2, bottom = edges.bottom >> 2;
    for (int cell_y = top; cell_y < bottom; cell_y++)
        for (int cell_x = left; cell_x < right; cell_x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[cell_y * GRID_WIDTH + cell_x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                Type_004127b0 at = object->field_24;
                int x = at.field_0 >> 8, y = at.field_2 >> 8;
                if (DAT_0099c8b8[y][x] <= (DAT_008180a0[y][x] & 0x1fff)) {
                    if (is_kind(object, 0x10101) && object->field_10[31] != 7) {
                        if (a)
                            FUN_006bfee0((Class_0072c744 *)object);
                        found = 1;
                    } else if (is_kind(object, 0xc00101)) {
                        unsigned way = object->field_10[38] >> 3 & 7;
                        if (way != 1 && way != 2) {
                            found = 1;
                            if (a)
                                object->FUN_00476a20(0);
                        }
                    }
                } else if (is_kind(object, 0xc00101)) {
                    unsigned way = object->field_10[38] >> 3 & 7;
                    if (way != 3 && way != 4 && way != 5) {
                        int slope = DAT_008dc8a0[y][x] & 0xf;
                        if (slope == 0xb || slope == 0xc) {
                            found = 1;
                            if (a)
                                object->FUN_00476a20(0);
                        }
                    }
                }
            }
        }
    if (!a && found) {
        LSType_00715ff0 text;
        text.init();
        look_up_text(&text, DAT_00754870);
        field_1500 = -1;
        FUN_006279d0(text.field_0->field_c, 1, 0, &field_1500, 0, 0, 0);
        DAT_00a66a1c |= 0x400000;
        text.release();
        return 0;
    }
    return 1;
}
