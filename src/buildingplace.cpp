// The buildings (Class_0072c744, src/building.h) put in their places: a
// building hung from a transport and set down, the walls and marks at its
// edges, the tiles one that carries others can put them on, and an artefact
// put on a tile.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "params.h"
#include "effects.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0072c740 = 0;

extern "C" WORD DAT_0099c8b8[256][256];     // the ground's height, by tile
extern "C" WORD DAT_007e80a0[256][256];     // by tile, bit 15 where a wall stands

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);
extern "C" int __stdcall FUN_006ae180(RECT tiles, const RECT *edges, int *height, float *volume);
// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);

// Whether two tiles are beside each other, on one of the four sides
static __forceinline int beside(int x, int y, int other_x, int other_y)
{
    return size_of(x - other_x) == 0 && size_of(y - other_y) == 1
        || size_of(x - other_x) == 1 && size_of(y - other_y) == 0;
}

struct Edges : public RECT {
    __forceinline Edges(int left_, int top_, int right_, int bottom_)
    {
        left = left_;
        top = top_;
        right = right_;
        bottom = bottom_;
    }
};

Type_0041dee0 *Type_0041dee0::FUN_0041dee0(int left_, int top_, int right_, int bottom_)
{
    left = left_;
    top = top_;
    right = right_;
    bottom = bottom_;
    return this;
}

// --- hung from a transport, and set down ------------------------------------

int Class_0072c744::FUN_0041a4f0(int x, int y, int direction)
{
    Edges edges(0, 0, 0, 0);
    unsigned cells = FUN_00546c20(direction);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    FUN_0054a2d0(cells & 0xffff, &rows);
    FUN_0054a320(rows, x - left - 1, y - up - 1, &edges);
    int height = DAT_0099c8b8[y][x];
    float volume;
    FUN_006ae180(edges, &FUN_00477690()->FUN_004c82b0()->field_8, &height, &volume);
    return height;
}

void Class_0072c744::FUN_0041a5c0(const Type_004127b0 *position, const BYTE *angles, int height)
{
    field_260 = height;
    field_fc = 0x24;
    FUN_004180b0();
    FUN_004157b0();
    field_4 &= ~0x10;
    field_3e = 50;
    field_3c = 50;
    int x = position->tile_x();
    int y = position->tile_y();
    FUN_0041a410(1, x, y, angles[0]);
    {
        int x = position->tile_x();
        int y = position->tile_y();
        unsigned cells = FUN_00546c20(angles[0]);
        unsigned left = cells >> 30;
        unsigned up = cells >> 28 & 3;
        cells &= 0xffff;
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & cells)
                    DAT_007e80a0[down - up + y][along - left + x] |= 0x8000;
                cell >>= 1;
            }
    }
    FUN_00477700(position, angles, 1);
    FUN_0054c020();
    Edges edges(0, 0, 0, 0);
    unsigned cells = FUN_00546c20(angles[0]);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    FUN_0054a2d0(cells & 0xffff, &rows);
    FUN_0054a320(rows, x - left - 1, y - up - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
    FUN_00477690()->FUN_004c82b0()->FUN_00561180(&edges, 0);
}

void Class_0072c744::FUN_0041ad80(int x, int y, int direction)
{
    FUN_0041a410(0, x, y, direction);
    unsigned cells = FUN_00546c20(direction);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    cells &= 0xffff;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++)
        for (int along = 0; along < 4; along++) {
            if (cell & cells)
                DAT_007e80a0[down - up + y][along - left + x] &= 0x7fff;
            cell >>= 1;
        }
    field_8++;
    field_fc = values()->field_7c;
    if (field_4 & 0x20)
        field_4 |= 0x10;
    WORD most = field_3e;
    WORD now = (WORD)field_10[14];
    field_3e = now;
    if (field_3c >= most || most == 0)
        field_3c = now;
    else
        field_3c = field_3c * now / most;
    FUN_004180b0();
    FUN_004157b0();
    FUN_004778a0(8);
    FUN_00477700(&field_24, &field_2a, 2);
    FUN_0049bd80(x, y, 0, direction, 1);
    if (values()->field_7c == 0x19) {
        int layer;
        int entry;
        if (field_24.layer() == 0) {
            layer = 1;
            entry = (field_c & 0xffff0000) + 1;
        } else {
            layer = 0;
            entry = field_c & 0xffff0000;
        }
        Class_0072c744 *other = (Class_0072c744 *)FUN_00475550(entry, FUN_00477690(), 1);
        hold(field_294, other);
        hold(other->field_294, this);
        other->FUN_0049bd80(x, y, layer, direction, 1);
        other->give_up();
    }
    give_up();
}

// --- what lies along its edges ----------------------------------------------

void Class_0072c744::FUN_0041a7d0(int x, int y, int layer, int direction)
{
    int entry = values()->field_130;
    if (entry == -1)
        return;
    unsigned cells = field_14->field_1ac[direction >> 6];
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    FUN_0054a2d0(cells & 0xffff, &rows);
    x = x - left - 1;
    y = y - up - 1;
    for (int row = 0; row < 6; row++)
        for (int column = 0; column < 6; column++) {
            if (!(((unsigned __int64)1 << (45 - row * 8 - column)) & rows))
                continue;
            if (!(((unsigned __int64)1 << (53 - row * 8 - column)) & rows))
                FUN_0041ab70(x + column, y + row, layer, 0, entry);
            if (!(((unsigned __int64)1 << (44 - row * 8 - column)) & rows))
                FUN_0041ab70(x + column, y + row, layer, 1, entry);
            if (!(((unsigned __int64)1 << (37 - row * 8 - column)) & rows))
                FUN_0041ab70(x + column, y + row, layer, 2, entry);
            if (!(((unsigned __int64)1 << (46 - row * 8 - column)) & rows))
                FUN_0041ab70(x + column, y + row, layer, 3, entry);
        }
}

// A mark for each tile of its footprint
void Class_0072c744::FUN_0041a9a0(int x, int y, int layer, int direction)
{
    Type_004127b0 position(0, 0, 0);
    BYTE directions[3] = { 0, 0, 0 };
    Held<Class_0072f9b0> mark(0, 0);
    int entry = values()->field_130;
    if (entry == -1)
        return;
    directions[0] = 0;
    unsigned cells = field_14->field_1ac[direction >> 6];
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    cells &= 0xffff;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++)
        for (int along = 0; along < 4; along++) {
            if (cell & cells) {
                position.field_0 = (along - left + x) * 256 + 128;
                position.field_2 = (down - up + y) * 256 + 128;
                position.field_4 = layer ? 0x800 : DAT_0099c8b8[down - up + y][along - left + x];
                position.field_4 += layer << 13;
                Class_0072f9b0 *made = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
                made = made ? made->FUN_0045eaf0() : 0;
                if (mark.field_0)
                    mark.field_0->give_up();
                mark.field_0 = made;
                made->FUN_004768f0(entry);
                made->FUN_0054b6f0(FUN_00477df0());
                made->FUN_00477700(&position, directions, 1);
                made->FUN_0045ebd0();
            }
            cell >>= 1;
        }
}

// One at the middle of a tile's side: 0 the top, 1 the right, 2 the bottom,
// 3 the left
void Class_0072c744::FUN_0041ab70(int x, int y, int layer, int side, int entry)
{
    Type_004127b0 position(Type_004127b0::unset);
    BYTE directions[3];
    directions[1] = 0;
    directions[2] = 0;
    if (side == 0) {
        position.field_0 = x * 256 + 128;
        position.field_2 = y << 8;
        position.field_4 = layer ? 0x800 : DAT_0099c8b8[y][x];
        position.field_4 += layer << 13;
        directions[0] = 0;
    } else if (side == 1) {
        position.field_0 = (x + 1) << 8;
        position.field_2 = y * 256 + 128;
        position.field_4 = layer ? 0x800 : DAT_0099c8b8[y][x + 1];
        position.field_4 += layer << 13;
        directions[0] = 0x40;
    } else if (side == 2) {
        position.field_0 = x * 256 + 128;
        position.field_2 = (y + 1) << 8;
        position.field_4 = layer ? 0x800 : DAT_0099c8b8[y + 1][x];
        position.field_4 += layer << 13;
        directions[0] = 0x80;
    } else {
        position.field_0 = x << 8;
        position.field_2 = y * 256 + 128;
        position.field_4 = layer ? 0x800 : DAT_0099c8b8[y][x];
        position.field_4 += layer << 13;
        directions[0] = 0xc0;
    }
    Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
    mark = mark ? mark->FUN_0045eaf0() : 0;
    mark->FUN_004768f0(entry);
    mark->FUN_0054b6f0(FUN_00477df0());
    mark->FUN_00477700(&position, directions, 1);
    mark->FUN_0045ebd0();
    mark->give_up();
}

// The door's tile, from the points of its mesh's slots 0x2e and 0x2f: the last
// of its own, that way, in its four by four
void Class_0072c744::FUN_0042a9e0(int facing, int *x, int *y, unsigned *side)
{
    Type_004127b0 from(0, 0, 0);
    Type_004127b0 to(0, 0, 0);
    unsigned cells = field_14->field_1ac[facing];
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    field_14->FUN_005f0100(0x2e, facing << 6, &from);
    field_14->FUN_005f0100(0x2f, facing << 6, &to);
    from.field_0 += 128;
    from.field_2 += 128;
    to.field_0 += 128;
    to.field_2 += 128;
    int direction = direction_of((short)to.field_0 - (short)from.field_0,
                                 (short)to.field_2 - (short)from.field_2);
    *side = direction;
    if (direction > 0xe0 || direction <= 0x20)
        *side = 0;
    else if (direction <= 0x60)
        *side = 1;
    else if (direction <= 0xa0)
        *side = 2;
    else
        *side = 3;
    *x = ((short)from.field_0 >> 8) + left;
    *y = ((short)from.field_2 >> 8) + up;
    switch (*side) {
    case 0:
        while (*y > 0 && cells & 1 << (15 - (*y - 1) * 4 - *x))
            --*y;
        break;
    case 1:
        while (*x < 3 && cells & 1 << (15 - *y * 4 - (*x + 1)))
            ++*x;
        break;
    case 2:
        while (*y < 3 && cells & 1 << (15 - (*y + 1) * 4 - *x))
            ++*y;
        break;
    case 3:
        while (*x > 0 && cells & 1 << (15 - *y * 4 - (*x - 1)))
            --*x;
        break;
    }
}

// Where a wall is cut in two: after which of its tiles
static __forceinline int cut(int first, int last, int side, int later)
{
    int before = side == 3 || side == 0 ? later == 0 : later != 0;
    if (last == first)
        return before ? first - 1 : first;
    if (last - first == 1)
        return first;
    if (last - first == 2)
        return before ? first : first + 1;
    return first + 1;
}

// One of the two halves of the marks round it, by the side it's on
void Class_0072c744::FUN_0042b0e0(int later, int side)
{
    int entry = values()->field_130;
    if (entry == -1)
        return;
    int x = field_24.tile_x();
    int y = field_24.tile_y();
    int layer = field_24.layer();
    unsigned cells = field_14->field_1ac[field_2a >> 6];
    x -= cells >> 30;
    y -= cells >> 28 & 3;
    unsigned __int64 rows;
    FUN_0054a2d0(cells & 0xffff, &rows);
    x--;
    y--;
    int left = 0x7fffffff;
    int top = 0x7fffffff;
    int right = -0x7fffffff;
    int bottom = -0x7fffffff;
    int i;
    int j;
    for (j = 0; j < 6; j++)
        for (i = 0; i < 6; i++)
            if (rows & (unsigned __int64)1 << (45 - j * 8 - i)) {
                if (x + i < left)
                    left = x + i;
                if (x + i > right)
                    right = x + i;
                if (y + j < top)
                    top = y + j;
                if (y + j > bottom)
                    bottom = y + j;
            }
    int column = cut(left, right, side, later);
    int row = cut(top, bottom, side, later);
    for (j = 0; j < 6; j++)
        for (i = 0; i < 6; i++) {
            if (!(rows & (unsigned __int64)1 << (45 - j * 8 - i)))
                continue;
            if (!(rows & (unsigned __int64)1 << (45 - (j - 1) * 8 - i))
                && (side == 0 || (side == 1 && x + i > column) || (side == 3 && x + i <= column)))
                FUN_0041ab70(x + i, y + j, layer, 0, entry);
            if (!(rows & (unsigned __int64)1 << (45 - j * 8 - (i + 1)))
                && (side == 1 || (side == 2 && y + j > row) || (side == 0 && y + j <= row)))
                FUN_0041ab70(x + i, y + j, layer, 1, entry);
            if (!(rows & (unsigned __int64)1 << (45 - (j + 1) * 8 - i))
                && (side == 2 || (side == 1 && x + i > column) || (side == 3 && x + i <= column)))
                FUN_0041ab70(x + i, y + j, layer, 2, entry);
            if (!(rows & (unsigned __int64)1 << (45 - j * 8 - (i - 1)))
                && (side == 3 || (side == 2 && y + j > row) || (side == 0 && y + j <= row)))
                FUN_0041ab70(x + i, y + j, layer, 3, entry);
        }
}

// --- the buildings it carries: where they can be ----------------------------

// The next of those it's to carry put on a tile, or for a builder's
// (Class_00738318's group kind 3) told to be made there
void Class_0072c744::FUN_0041df00(int x, int y, int direction)
{
    if (DAT_00767ac0.field_4.field_4[(int)field_c >> 16].field_4 == 3) {
        if (FUN_0041ea40()) {
            field_138++;
            int index = field_13c.field_8;
            field_13c.FUN_00416040(index + 1, -1, 1);
            field_13c.field_4[index].copy(Type_004127b0((WORD)x, (WORD)y, 0));
            FUN_00477690()->FUN_004ce2e0(this, values()->field_dc, x, y, direction);
            FUN_004157b0();
        }
        return;
    }
    if (!FUN_0041ea40())
        return;
    Class_0072c744 *building =
        (Class_0072c744 *)FUN_00475550(values()->field_dc, FUN_00477690(), 1);
    if (FUN_0041e4c0(building, x, y, field_24.layer(), 0, 0)) {
        hold(building->field_154, this);
        int entry = building->values()->field_ac;
        if (entry != -1) {
            Class_0072c744 *base = (Class_0072c744 *)FUN_00475550(entry, FUN_00477690(), 1);
            if (field_134)
                field_134->give_up();
            field_134 = base;
            base->FUN_0054b6f0(FUN_00477df0());
            Type_004127b0 position((WORD)x, (WORD)y, field_24.layer());
            field_134->FUN_0054b720_s322(building, &position, direction << 6, 1, 0);
            BYTE facing = FUN_0041e210(x, y, field_134->values()->field_134);
            field_134->FUN_0049bd80(position.field_0, position.field_2, position.field_4, facing, 1);
        } else {
            hold(field_134, building);
            field_134->FUN_0054b6f0(FUN_00477df0());
            Type_004127b0 position((WORD)x, (WORD)y, field_24.layer());
            field_134->FUN_0049bd80(position.field_0, position.field_2, position.field_4,
                                    direction << 6, 1);
        }
    } else if (!building)
        return;
    building->give_up();
}

// The way it faces on a tile beside another
static __forceinline int facing_from(int x, int y, int other_x, int other_y, int first)
{
    if (size_of(x - other_x) == 0) {
        if (y - other_y == 1)
            return 0x80 - first;
        return -first;
    }
    if (x - other_x == 1)
        return 0x40 - first;
    return 0xc0 - first;
}

// The direction to give one on a tile, so that the first of its sides that
// joins is to this or to one it carries; 0 beside neither
int Class_0072c744::FUN_0041e210(int x, int y, Type_0042b000 sides)
{
    if (sides.bits_0 & 2)
        return 0;
    int first;
    if (sides.sides == 15)
        first = 0;
    else if (sides.sides & 1)
        first = 0;
    else if (sides.sides & 2)
        first = 0x40;
    else
        first = sides.sides & 4 ? 0x80 : 0xc0;
    int at_x = field_24.tile_x();
    int at_y = field_24.tile_y();
    unsigned cells = field_14->field_1ac[field_2a >> 6];
    int left = at_x - (cells >> 30);
    int top = at_y - (cells >> 28 & 3);
    cells &= 0xffff;
    int cell = 0x8000;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if ((cell & cells) && beside(x, y, left + column, top + row))
                return facing_from(x, y, left + column, top + row, first);
            cell >>= 1;
        }
    for (int i = 0; i < field_158.field_8; i++) {
        Class_0072c744 *carried = (Class_0072c744 *)field_158.field_4[i];
        Type_004127b0 place(&carried->field_24);
        int other_x = place.field_0 >> 8;
        int other_y = place.field_2 >> 8;
        if (beside(x, y, other_x, other_y))
            return facing_from(x, y, other_x, other_y, first);
    }
    return 0;
}

// Whether one it's to carry can be on a tile: 0 no; 3 yes; or what 0x42a030
// says of the building's supply. any: not only a tile that none is to be on
// already; occupied: nor only an empty one
BYTE Class_0072c744::FUN_0041e4c0(Class_0072c744 *building, int x, int y, int layer, int any,
                                  int occupied)
{
    int own = field_24.layer();
    if (layer != own)
        return 0;
    if (own == 0) {
        switch (DAT_008dc8a0[y][x] & 15) {
        case 0:
        case 2:
        case 4:
        case 7:
            break;
        default:
            return 0;
        }
    } else if (!(DAT_008dc8a0[y][x] >> (own + 18) & 1))
        return 0;
    if (DAT_009bc8b8[y][x] && own != 1)
        return 0;
    Edges edges(0, 0, 0, 0);
    *(RECT *)&edges = FUN_00477690()->FUN_004c82b0()->field_8;
    if (((DAT_008dc8a0[y][x] >> (own * 3 + 12) & 7)
         || own == 0 && (DAT_008dc8a0[y][x] & 15) == 5) && !occupied)
        return 0;
    if (FUN_0042a240(x, y, own, &edges))
        return 0;
    if (!any)
        for (int i = 0; i < field_13c.field_8; i++)
            if (x == field_13c.field_4[i].field_0 && y == field_13c.field_4[i].field_2)
                return 0;
    if (x < edges.left + 2 || x > edges.right - 3 || y < edges.top + 2 || y > edges.bottom - 3)
        return 0;
    int height;
    float volume;
    if (!FUN_006ae180(Edges(x - 1, y - 1, x + 1, y + 1), &FUN_00477690()->FUN_004c82b0()->field_8,
                      &height, &volume))
        return 0;
    if (!FUN_0041e6e0(x, y, own, height))
        return 0;
    if (!building || building->field_fc == 0x17 || building->field_fc == 0x16)
        return 3;
    Type_004127b0 position((WORD)x, (WORD)y, own);
    return building->FUN_0042a030(&position, building->values()->field_d4);
}

// Whether a tile is beside it, one it carries or one it's to carry, with no
// other building too high or low around it
int Class_0072c744::FUN_0041e6e0(int x, int y, int layer, int height)
{
    int i;
    if (FUN_0054a3e0(x, y, layer) && !FUN_0041e870(x, y, layer, height))
        return 1;
    int count = field_158.field_8;
    for (i = 0; i < count; i++) {
        Class_0072c744 *carried = (Class_0072c744 *)field_158.field_4[i];
        Type_004127b0 place(&carried->field_24);
        int at_x = place.field_0 >> 8;
        int at_y = place.field_2 >> 8;
        if (beside(x, y, at_x, at_y) && !FUN_0041e870(x, y, layer, height))
            return 1;
    }
    count = field_13c.field_8;
    for (i = 0; i < count; i++) {
        const Type_004127b0 *place = &field_13c.field_4[i];
        if (beside(x, y, place->field_0, place->field_2) && !FUN_0041e870(x, y, layer, height))
            return 1;
    }
    return 0;
}

// Whether a building on one of the eight tiles around stands over 0x30 higher
// or lower
int Class_0072c744::FUN_0041e870(int x, int y, int layer, int height)
{
    Held<Class_0072c744> found(0, 0);
    Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
    int left = x - 1 < level->field_8.left ? level->field_8.left : x - 1;
    int top = y - 1 < level->field_8.top ? level->field_8.top : y - 1;
    int right = x + 1 < level->field_8.right ? x + 1 : level->field_8.right - 1;
    int bottom = y + 1 < level->field_8.bottom ? y + 1 : level->field_8.bottom - 1;
    for (int at_y = top; at_y <= bottom; at_y++)
        for (int at_x = left; at_x <= right; at_x++) {
            if (at_x == x && at_y == y)
                continue;
            if ((BYTE)(DAT_008dc8a0[at_y][at_x] >> ((BYTE)layer * 3 + 12) & 7) != 4)
                continue;
            FUN_00549010(at_x, at_y, layer, (Class_0073d150 **)&found.field_0);
            if (found.field_0 && (found.field_0->FUN_00404110() & 0x10101) == 0x10101) {
                int at = found.field_0->field_fc == 0x24 ? found.field_0->field_260
                                                         : found.field_0->field_24.field_4;
                if (size_of(at - height) > 0x30)
                    return 1;
            }
        }
    return 0;
}

// --- where it can stand -----------------------------------------------------

BYTE Class_0072c744::FUN_00428600(const Type_004127b0 *position, int direction, int a)
{
    Type_004127b0 point(0, 0, 0);
    return FUN_00428630(position, direction, a, 0, &point);
}

// Whether a source reaches a tile for it: 3 one does (or it needs none), 2
// none has enough left, 1 none does
BYTE Class_0072c744::FUN_0042a030(const Type_004127b0 *position, int needed)
{
    int kind = values()->field_7c;
    if (kind != 1 && kind != 2 && kind != 3 && kind != 4 && kind != 0x16) {
        if (kind == 0x17)
            return 3;
        if (needed == 0)
            return 3;
    } else if (kind == 0x17 || kind == 0x16)
        return 3;
    int any = 0;
    int index = -1;
    Type_004127b0 middle(position->field_0 * 256 + 128, position->field_2 * 256 + 128, 0);
    Held<Class_0072c744> source(0, 0);
    for (;;) {
        source = FUN_0041efa0(&index, &middle);
        if (!source.field_0)
            break;
        any = 1;
        if (values()->field_7c == 4 || values()->field_7c == 1 || values()->field_7c == 2
            || source.field_0->FUN_0041f9e0(needed))
            return 3;
    }
    if (any)
        return 2;
    if (values()->field_7c == 1 || values()->field_7c == 2) {
        Class_0072bcd4 **buildings = FUN_00477690()->FUN_004c82d0();
        int first = -1;
        int none = *buildings == 0;
        if (!none) {
            if (!((Type_00455890 *)buildings)->FUN_00455890(&first) && *buildings) {
                (*buildings)->FUN_00416340(1);
                *buildings = 0;
            }
            none = *buildings == 0;
        }
        return none ? 3 : 1;
    }
    return 1;
}

int Class_0072c744::FUN_00419e10(int x, int y, int layer, int direction)
{
    FUN_00547380(0, -1, -1, -1, -1);
    FUN_005466c0(x, y, layer, direction, 3);
    FUN_00418d50(x, y, layer, direction, 0);
    FUN_00547380(4, -1, -1, -1, -1);
    return 1;
}

// The points before its two doors, as tiles: x and y of each, or -1
void Class_0072c744::FUN_00429e00(int x, int y, int facing, int *a, int *b, int *c, int *d)
{
    Type_004127b0 offset(0, 0, 0);
    *d = -1;
    *c = -1;
    *b = -1;
    *a = -1;
    Type_004127b0 middle(x * 256 + 128, y * 256 + 128, 0);
    if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7 || field_fc == 0x10
        || field_fc == 0x19 || field_fc == 0x1e) {
        field_14->FUN_005f0100(0x2f, facing, &offset);
        if (offset.field_0 != 0x8000) {
            *a = (WORD)(offset.field_0 + middle.field_0) >> 8;
            *b = (WORD)(offset.field_2 + middle.field_2) >> 8;
        }
    } else if (field_fc == 0x1d) {
        field_14->FUN_005f0100(0x30, facing, &offset);
        if (offset.field_0 != 0x8000) {
            *a = (WORD)(offset.field_0 + middle.field_0) >> 8;
            *b = (WORD)(offset.field_2 + middle.field_2) >> 8;
        }
    } else if (field_fc == 9 || field_fc == 0x1f || field_fc == 0x20 || field_fc == 10
               || field_fc == 0xb) {
        if (values()->field_f4 & 0x31) {
            field_14->FUN_005f0100(0x14, facing, &offset);
            if (offset.field_0 != 0x8000) {
                *a = (WORD)(offset.field_0 + middle.field_0) >> 8;
                *b = (WORD)(offset.field_2 + middle.field_2) >> 8;
            }
            field_14->FUN_005f0100(0x15, facing, &offset);
            if (offset.field_0 != 0x8000) {
                *c = (WORD)(offset.field_0 + middle.field_0) >> 8;
                *d = (WORD)(offset.field_2 + middle.field_2) >> 8;
            }
        }
    }
}
