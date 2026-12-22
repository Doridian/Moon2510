// The rows of the ground a rectangle drawn with the mouse covers, as the camera
// turns it (src/spans.h).
#include <windows.h>
#include <stdlib.h>
#include "angles.h"
#include "points.h"
#include "position.h"
#include "spans.h"

extern "C" Class_0072cd10 DAT_0076c168;     // the points of a side
extern "C" BYTE DAT_0076c17c;
extern "C" void __cdecl FUN_004812b0();


static __forceinline void keep_within(Type_004127b0 &tile, const RECT *edges)
{
    if (tile.field_0 < edges->left)
        tile.field_0 = (WORD)edges->left;
    else if (tile.field_0 >= edges->right)
        tile.field_0 = (WORD)edges->right - 1;
    if (tile.field_2 < edges->top)
        tile.field_2 = (WORD)edges->top;
    else if (tile.field_2 >= edges->bottom)
        tile.field_2 = (WORD)edges->bottom - 1;
}

// A position to its tile
static __forceinline void to_tile(Type_004127b0 &position)
{
    position.field_0 = position.field_0 >> 8;
    position.field_2 = position.field_2 >> 8;
}

extern "C" void __stdcall FUN_00480ce0(const RECT *edges, short x1, short y1, short x2, short y2,
                                       int camera, Type_004812f0 *rows)
{
    Type_004127b0 first(0, 0, 0);
    Type_004127b0 second(0, 0, 0);
    Type_004127b0 last(0, 0, 0);
    Type_004127b0 fourth(0, 0, 0);
    if (!(DAT_0076c17c & 1)) {
        DAT_0076c17c |= 1;
        construct_array(&DAT_0076c168);
        atexit(FUN_004812b0);
    }
    if (DAT_0076c168.field_8 > 0)
        DAT_0076c168.field_8 = 0;
    memset(rows, 0xff, 256 * sizeof *rows);

    first.field_0 = (x1 << 8) + 0x80;
    first.field_2 = (y1 << 8) + 0x80;
    last.field_0 = (x2 << 8) + 0x80;
    last.field_2 = (y2 << 8) + 0x80;
    int way_x = last.field_0 - first.field_0;
    int way_y = last.field_2 - first.field_2;
    WORD middle_x = way_x / 2 + first.field_0;
    WORD middle_y = way_y / 2 + first.field_2;
    // the other two corners are the first turned about the middle, one way and
    // the other
    BYTE angle = (camera - angle_of(way_x, way_y) - 0x40) * 2;
    BYTE opposite = angle + 0x80;
    int x = first.field_0 - middle_x;
    int y = first.field_2 - middle_y;
    second.field_0 = (WORD)(int)(DAT_00a69900[angle] * x - DAT_00a69d00[angle] * y + middle_x);
    second.field_2 = (WORD)(int)(DAT_00a69900[angle] * y + DAT_00a69d00[angle] * x + middle_y);
    fourth.field_0
        = (WORD)(int)(DAT_00a69900[opposite] * x - DAT_00a69d00[opposite] * y + middle_x);
    fourth.field_2
        = (WORD)(int)(DAT_00a69900[opposite] * y + DAT_00a69d00[opposite] * x + middle_y);
    to_tile(first);
    to_tile(second);
    to_tile(last);
    to_tile(fourth);
    keep_within(first, edges);
    keep_within(second, edges);
    keep_within(last, edges);
    keep_within(fourth, edges);

    for (int side = 0; side < 4; side++) {
        if (DAT_0076c168.field_8 > 0)
            DAT_0076c168.field_8 = 0;
        switch (side) {
        case 0:
            FUN_00411ea0(by_value(first), by_value(second), 1, &DAT_0076c168);
            break;
        case 1:
            FUN_00411ea0(by_value(second), by_value(last), 1, &DAT_0076c168);
            break;
        case 2:
            FUN_00411ea0(by_value(last), by_value(fourth), 1, &DAT_0076c168);
            break;
        case 3:
            FUN_00411ea0(by_value(fourth), by_value(first), 1, &DAT_0076c168);
            break;
        }
        for (int i = 0; i < DAT_0076c168.field_8; i++) {
            Type_004812f0 *row = &rows[DAT_0076c168.field_4[i].field_2];
            if (row->field_0 == -1) {
                row->field_0 = DAT_0076c168.field_4[i].field_0;
                rows[DAT_0076c168.field_4[i].field_2].field_4 = DAT_0076c168.field_4[i].field_0;
            } else if (DAT_0076c168.field_4[i].field_0 < row->field_0) {
                row->field_0 = DAT_0076c168.field_4[i].field_0;
            } else if (DAT_0076c168.field_4[i].field_0 > row->field_4) {
                row->field_4 = DAT_0076c168.field_4[i].field_0;
            }
        }
    }
    if (DAT_0076c168.field_8 > 0)
        DAT_0076c168.field_8 = 0;
}
