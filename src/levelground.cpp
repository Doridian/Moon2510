// A level's ground (Class_0073a940): its land's grids read, and what a saved
// game has changed in them; and what's worked out from them, all of it or
// what is among some tiles.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "vehicle.h"
#include "names.h"
#include "landfile.h"
#include "serial.h"
#include "resize.h"
#include "levels.h"
#include "lists.h"
#include "region.h"

extern "C" BYTE DAT_007b00a0[256][256];         // by tile, below 0x40 where a tunnel is dug
extern "C" WORD DAT_0095c8b8[2][256][256];      // the heights of what stands, by layer
extern "C" WORD DAT_0097c8b8[256][256];         // the tunnels', 0x200 more where there's none
extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2
extern "C" BYTE DAT_008080a0[256][256];
extern "C" WORD DAT_008880a0[GRID_WIDTH * GRID_WIDTH];
extern "C" DWORD DAT_0091c8b8[256][256];
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];

// The loading window's bar moved on by a step (src/playersave.cpp)
extern "C" void __stdcall FUN_0046a0d0(int step);
extern "C" int __stdcall FUN_006abd00(Class_0073a940 *level, RECT tiles, int layer);
extern "C" void __stdcall FUN_0056b430(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall FUN_00547d50(int x, int y);    // the ground's height

enum { NAME_LND = 0x1301 };

// --- a land's file --------------------------------------------------------------------

// A land's file opened by its name, up to its grids; its tile set is the
// level's already
static __forceinline bool open_land(Class_0073cfb0 &land, const char *name, const GUID *id,
                                    unsigned &magic)
{
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    land.FUN_006eee00(file ? file->FUN_006f5730(
        FUN_00462c40(&Name_maps(), NAME_LND, DAT_00759e7c, name)->chars(), MODE_READ | 0x6000) : 0);
    magic = value_of(id);
    return read_magic(land, magic, MAGIC_LND_4, MAGIC_LND_3);
}

static __forceinline void skip_land_header(Class_0073cfb0 &land, unsigned magic, Type_006fe590 &name)
{
    int skipped;
    land.FUN_006f4590(&skipped, sizeof skipped);    // the size,
    land.FUN_006f4590(&skipped, sizeof skipped);
    land.FUN_006f4590(&skipped, sizeof skipped);
    FUN_006ff0e0(&land, &name);                     // the name,
    if ((magic & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000)) {
        GUID tiles;
        land.FUN_006f4590(&tiles, sizeof tiles);    // and the tile set, by its id or its name
    } else
        FUN_006ff0e0(&land, &name);
}

// The grids of the level's land read from its file
int Class_0073a940::FUN_0055d5b0(const char *file)
{
    Type_006fe590 name;
    name.init();
    Class_0073cfb0 land;
    unsigned magic;
    if (!open_land(land, file, &field_48.field_4, magic)) {
        land.FUN_006eeed0();
        name.release();
        return 0;
    }
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    skip_land_header(land, magic, name);
    int y;
    for (y = top; y < height + top; y++)
        land.FUN_006f4590(&DAT_0099c8b8[y][left], width * sizeof(WORD));
    for (y = top; y < height + top; y++)
        land.FUN_006f4590(&DAT_007b00a0[y][left], width);
    for (y = top; y < height + top; y++)
        land.FUN_006f4590(&DAT_008780a0[y][left], width);
    for (y = top; y < height + top; y++)
        land.FUN_006f4590(&DAT_009bc8b8[y][left], width);
    int skipped;
    land.FUN_006f4590(&skipped, sizeof skipped);
    for (y = top; y < height + top; y++)
        for (int x = left; x < width + left; x++)
            land.FUN_006f4590(&DAT_008180a0[y][x], sizeof(WORD));
    if (!land.good()) {
        land.FUN_006eeed0();
        name.release();
        return 0;
    }
    land.FUN_006eeed0();
    name.release();
    return 1;
}

// The grids read: the land's, and how much each number has changed since
int Class_0073a940::FUN_0055d9a0(Class_0073d078 *stream, const char *name)
{
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    if (!FUN_0055d5b0(name))
        return 0;
    FUN_0046a0d0(2);
    int x, y;
    WORD more;
    BYTE more_byte;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->FUN_006f4590(&more, sizeof more);
            DAT_0099c8b8[y][x] += more;
            DAT_0095c8b8[0][y][x] = DAT_0099c8b8[y][x];
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->FUN_006f4590(&more_byte, sizeof more_byte);
            DAT_0097c8b8[y][x] = 0xa00;
            DAT_007b00a0[y][x] += more_byte;
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->FUN_006f4590(&more_byte, sizeof more_byte);
            DAT_008780a0[y][x] += more_byte;
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->FUN_006f4590(&more, sizeof more);
            DAT_008180a0[y][x] += more;
        }
    for (y = top; y < height + top; y++)
        stream->FUN_006f4590(&DAT_009bc8b8[y][left], width);
    FUN_0046a0d0(3);
    return 1;
}

// The grids written: how much each number has changed since the land's file
int Class_0073a940::FUN_0055e070(Class_0073d078 *stream, const char *file)
{
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    Class_0073cfb0 land;
    unsigned magic;
    if (!open_land(land, file, &field_48.field_4, magic)) {
        land.FUN_006eeed0();
        return 0;
    }
    Type_006fe590 name;
    name.init();
    skip_land_header(land, magic, name);
    int x, y;
    WORD was;
    BYTE was_byte;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.FUN_006f4590(&was, sizeof was);
            was = DAT_0099c8b8[y][x] - was;
            stream->FUN_006f4990(&was, sizeof was);
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.FUN_006f4590(&was_byte, sizeof was_byte);
            was_byte = DAT_007b00a0[y][x] - was_byte;
            stream->FUN_006f4990(&was_byte, sizeof was_byte);
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.FUN_006f4590(&was_byte, sizeof was_byte);
            was_byte = DAT_008780a0[y][x] - was_byte;
            stream->FUN_006f4990(&was_byte, sizeof was_byte);
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++)
            land.FUN_006f4590(&was_byte, sizeof was_byte);
    int skipped;
    land.FUN_006f4590(&skipped, sizeof skipped);
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.FUN_006f4590(&was, sizeof was);
            was = DAT_008180a0[y][x] - was;
            stream->FUN_006f4990(&was, sizeof was);
        }
    for (y = top; y < height + top; y++)
        stream->FUN_006f4990(&DAT_009bc8b8[y][left], width);
    name.release();
    name.field_0 = 0;
    land.FUN_006eeed0();
    return 1;
}

// --- what's worked out from the grids --------------------------------------------------

// The objects told that the game goes on once it's read: those that aren't
// vehicles first
void Class_0073a940::FUN_0055e7b0()
{
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    FUN_00560c60(0x80000003);
    FUN_0046a0d0(7);
    field_108.FUN_0056dcf0();
    int x, y;
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                Class_007372b8 *object = (Class_007372b8 *)(*cell)->field_4[i];
                if (!object->field_30 && (object->FUN_00404110() & 0xc00101) != 0xc00101)
                    object->FUN_00546bc0();
            }
            FUN_0046a0d0(6);
        }
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                Class_007372b8 *object = (Class_007372b8 *)(*cell)->field_4[i];
                if (!object->field_30 && (object->FUN_00404110() & 0xc00101) == 0xc00101)
                    object->FUN_00546bc0();
            }
            FUN_0046a0d0(6);
        }
    FUN_00560c60(0);
}

// A tile nobody can go to
static __forceinline void wall_off(int x, int y)
{
    DAT_0095c8b8[0][y][x] = 0x1fff;
    DAT_008dc8a0[y][x] = 0xff;
}

// All that's by tile, by cell and by sector: bit 0, cleared first, and the
// land's border walled off; bit 1, not worked out again; bit 31, nothing is
// from now on, until it's called without
int Class_0073a940::FUN_00560c60(int bits)
{
    field_28 &= 0x7fffffff;
    int x, y;
    if (bits & 1) {
        for (y = field_8.top; y < field_8.bottom; y++)
            for (x = field_8.left; x < field_8.right; x++) {
                if (DAT_007b00a0[y][x] < 0x40) {
                    DAT_008dc8a0[y][x] = 0x80000;
                    DAT_0097c8b8[y][x] = 0x800;
                } else
                    DAT_008dc8a0[y][x] = 0;
            }
        for (x = field_8.left; x < field_8.right; x++) {
            for (y = field_8.top; y < field_34 + field_8.top; y++)
                wall_off(x, y);
            for (y = field_8.bottom - 1; y > field_8.bottom - field_34 - 1; y--)
                wall_off(x, y);
        }
        for (y = field_8.top; y < field_8.bottom; y++) {
            for (x = field_8.left; x < field_34 + field_8.left; x++)
                wall_off(x, y);
            for (x = field_8.right - 1; x > field_8.right - field_34 - 1; x--)
                wall_off(x, y);
        }
        for (y = field_8.top; y < field_8.bottom; y++)
            memset(&DAT_007c00a0[y][field_8.left], 0,
                   (field_8.right - field_8.left) * sizeof(WORD));
        for (y = field_8.top; y < field_8.bottom; y++)
            memset(&DAT_007e80a0[y][field_8.left], 0,
                   (field_8.right - field_8.left) * sizeof(WORD));
        // 128 bytes a row, but as many cleared as a row has tiles: the last
        // rows of a wide level go past its end, in the original into the
        // grid that's just been cleared
        for (y = field_8.top; y < field_8.bottom; y++) {
#ifdef PORT
            if (y * 128 + field_8.right > (int)sizeof DAT_007e00a0)
                break;
#endif
            memset(&DAT_007e00a0[y][field_8.left], 0, field_8.right - field_8.left);
        }
        for (y = field_8.top; y < field_8.bottom; y++)
            memset(&DAT_008080a0[y][field_8.left], 0, field_8.right - field_8.left);
        int column = field_8.left >> 2;
        int columns = ((field_8.right - 1) >> 2) - column + 1;
        int first = field_8.top >> 2;
        int last = (field_8.bottom - 1) >> 2;
        for (y = first; y <= last; y++)
            memset(&DAT_0088a0a0[y * GRID_WIDTH + column], 0, columns * sizeof DAT_0088a0a0[0]);
        for (y = first; y <= last; y++)
            memset(&DAT_008880a0[y * GRID_WIDTH + column], 0, columns * sizeof(WORD));
        for (y = first; y <= last; y++)
            memset(&DAT_0078b09c[y][column], 0, columns);
        for (int layer = 0; layer < 2; layer++)
            for (int kind = 0; kind < 2; kind++)
                for (y = field_8.top; y < field_8.bottom; y++)
                    memset(&DAT_0089c8a0[layer][kind][y][field_8.left], 0,
                           field_8.right - field_8.left);
        for (y = field_8.top; y < field_8.bottom; y++)
            memset(&DAT_0091c8b8[y][field_8.left], 0,
                   (field_8.right - field_8.left) * sizeof(DWORD));
    }
    if (!(bits & 2)) {
        if (!FUN_00561180(&field_8, 0))
            return 0;
        if (!FUN_00561180(&field_8, 1))
            return 0;
    }
    if (bits < 0)
        field_28 |= 0x80000000;
    return 1;
}

// What's worked out from the ground of some tiles made again: what they are,
// their regions, the map view, and how high it's flown over them
int Class_0073a940::FUN_00561180(const RECT *tiles, int layer)
{
    if ((int)field_28 < 0)
        return 1;
    if (FUN_006abd00(this, *tiles, layer)) {
        FUN_0046a0d0(8);
        FUN_00562dc0(tiles, layer);
    } else
        FUN_0046a0d0(8);
    FUN_0046a0d0(9);
    if (DAT_009d08c4 == this)
        FUN_0056b430(tiles->left, tiles->top, tiles->right, tiles->bottom, layer, 1);
    if (layer == 0) {
        for (int y = tiles->top - 2; y < tiles->bottom + 2; y++)
            for (int x = tiles->left - 2; x < tiles->right + 2; x++) {
                int mean = 0;
                if (y <= field_8.top || y >= field_8.bottom - 1 || x <= field_8.left
                    || x >= field_8.right - 1)
                    continue;
                // The mean of the 25 around, the tile's own where there's none
                for (int down = -2; down <= 2; down++)
                    for (int across = -2; across <= 2; across++) {
                        if (down + y > field_8.top && down + y < field_8.bottom - 1
                            && across + x > field_8.left && across + x < field_8.right - 1)
                            mean += FUN_00547d50(across + x, down + y);
                        else
                            mean += FUN_00547d50(x, y);
                    }
                mean /= 25;
                if (mean < FUN_00547d50(x, y) - 0x60)
                    mean = FUN_00547d50(x, y) - 0x60;
                if (y < field_8.top + field_34 || y >= field_8.bottom - field_34
                    || x < field_8.left + field_34 || x >= field_8.right - field_34)
                    DAT_007c00a0[y][x] = (WORD)((mean + 0x180) >> 1) | 0xf000;
                else {
                    WORD kind;
                    if ((FUN_00547d50(x, y) - field_2c) / 64 < 0)
                        kind = 1;
                    else
                        kind = (mean < FUN_00547d50(x, y))
                               + (FUN_00547d50(x, y) - field_2c) / 64 ? 3 : 1;
                    DAT_007c00a0[y][x] = (WORD)((mean + 0x180) >> 1) | kind << 12;
                }
            }
        FUN_0046a0d0(10);
    }
    int shown = FUN_00618500(tiles, layer);
    if (layer == 0)
        FUN_0046a0d0(11);
    return shown;
}
