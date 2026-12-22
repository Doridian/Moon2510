// The vehicles that build (Class_0072d2e4, src/builder.h): what their work
// begins with and a tick of it, by the kind of work; and the points of a
// bridge and the ground at its ends for the works 5 and 6.
#include <windows.h>
#include <string.h>
#include "builder.h"
#include "angles.h"
#include "arrays.h"
#include "bridgeends.h"
#include "building.h"
#include "effects.h"
#include "player.h"
#include "site.h"

#pragma inline_depth(255)

extern "C" Class_0073a940 *DAT_00767abc;        // the current level
extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height, by a tile's corner
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it
extern "C" WORD DAT_0097c8b8[256][256];         // the tunnels', 0x200 more where there's none
extern "C" BYTE DAT_007b00a0[256][256];         // by tile the tunnels' look
extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2

// A tile or a corner of the map view drawn again
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);
// The bridge's part on a tile, held; what was in the slot is let go of
extern "C" void __stdcall FUN_00549510(int x, int y, int layer, Class_00733060 **part);
// The piece and the angle of a wall for a tile, with the tile that's next, and
// of a bridge (src/scenery.cpp, src/bridge.cpp)
extern "C" void __stdcall FUN_004bf670(int entry, int x, int y, int next_x, int next_y,
                                       int *piece, int *facing);
extern "C" void __stdcall FUN_004c00b0(Class_0072cd10 *places, int index, int way,
                                       unsigned height, int *piece, int *facing);
extern "C" int __stdcall FUN_0043fc90(int work, int x, int y, int layer,
                                      const Type_004127b0 *position, const RECT *edges, int own,
                                      int any);

#define GROUND DAT_0099c8b8
const DWORD BRIDGE = 5;                 // the ground's kind under one
const DWORD TAKEN = 0x7000;             // what stands on a tile on the surface
const DWORD TUNNEL = 0x80000;
const int TUNNELS_GROUND = 0x800;

#define LEVEL() FUN_00477690()->FUN_004c82b0()

static __forceinline void show(int what, int x, int y, int layer)
{
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(what, x, y, layer);
}

// An object made, by its constructor
static __forceinline Class_0072cdc4 *make_site()
{
    Class_0072cdc4 *site = (Class_0072cdc4 *)FUN_006f32e0(sizeof(Class_0072cdc4));
    return site ? site->FUN_00439470() : 0;
}

static __forceinline Class_00733060 *make_part()
{
    Class_00733060 *part = (Class_00733060 *)FUN_006f32e0(sizeof(Class_00733060));
    return part ? part->FUN_004bdae0() : 0;
}

// A corner's terrain made the kind 3
static __forceinline void pave(int x, int y)
{
    DAT_008780a0[y][x] = DAT_008780a0[y][x] & ~7 | 3;
    show(8, x, y, 0);
}

static __forceinline void set_edges(RECT &edges, int left, int top, int right, int bottom)
{
    edges.left = left;
    edges.top = top;
    edges.right = right;
    edges.bottom = bottom;
}

// What stands on a tile, in a layer; 4 is a building
static __forceinline int standing(int x, int y, int layer)
{
    return DAT_008dc8a0[y][x] >> (BYTE)(layer * 3 + 12) & 7;
}

// Whether there's a building on one of the four tiles about a corner
static __forceinline int by_building(int x, int y, int layer)
{
    return standing(x, y, layer) == 4 || standing(x - 1, y, layer) == 4
           || standing(x, y - 1, layer) == 4 || standing(x - 1, y - 1, layer) == 4;
}

// A corner's height, and with it that of what stands there, if nothing does
static __forceinline void set_height(int x, int y, int layer, int height)
{
    GROUND[y][x] = (WORD)height;
    show(2, x, y, 0);
    if (standing(x, y, layer) == 0
        && (layer != 0 || (DAT_008dc8a0[y][x] & 15) != BRIDGE))
        DAT_0095c8b8[layer][y][x] = (WORD)height;
}

// How much a step changes a corner by: a hundredth of the way, at least 1
static __forceinline void set_step(Type_0044c530 *corner)
{
    corner->field_3 = (BYTE)(corner->field_4 / 100);
    if (corner->field_3 == 0) {
        if (corner->field_4 > 0)
            corner->field_3 = 1;
        else if (corner->field_4 < 0)
            corner->field_3 = 0xff;
    }
}

// The tiles about one, in the level's edges
static __forceinline void tiles_about(const RECT &area, int x, int y, RECT *around)
{
    around->left = x < area.left ? area.left : x;
    around->right = x + 1 >= area.right ? area.right - 1 : x + 1;
    around->top = y < area.top ? area.top : y;
    around->bottom = y + 1 >= area.bottom ? area.bottom - 1 : y + 1;
}

// --- its work begun -------------------------------------------------------------

// Whether the player still has to pay for what's put down
#define UNPAID(object) ((object)->field_10[0x10 / 4] && !FUN_00477690()->field_48)

BYTE Class_0072d2e4::FUN_0043cbb0()
{
    int piece;
    int facing;
    switch (field_198) {
    case 1:
        if (!field_19c)
            return 1;
        if (UNPAID(field_19c))
            return 1;
        if (field_19c) {
            Type_004127b0 place(field_1a4, field_1a5, field_1a6);
            if (((Class_0072c744 *)field_19c)->FUN_00428600(&place, field_1a7 >> 6, 0)) {
                if (field_1a0) {
                    ((Class_007372b8 *)field_1a0)->FUN_0054b6f0(FUN_00477df0());
                    if (field_1a0 != field_19c) {
                        Type_004127b0 at(field_1a4, field_1a5, field_1a6);
                        ((Class_007372b8 *)field_1a0)
                            ->FUN_0054b720_s322(field_19c, &at, field_1a7, 1, 0);
                    }
                    field_1a0->FUN_0049bd80(field_1a4, field_1a5, field_1a6, field_1a7, 1);
                }
                clear(field_19c, 0);
                return 2;
            }
        }
        if (field_19c)
            FUN_00477690()->FUN_004cc8e0(field_1a4, field_1a5, field_1a6, field_1a7,
                                         field_19c->field_c, 0);
        clear(field_19c, 0);
        clear(field_1a0, 0);
        return 0;
    case 2:
        if (field_1b8 == 0) {
            if (field_1bc.field_8 <= 0)
                return 0;
            if (!FUN_0043fc90(field_198, field_1bc.field_4[0].field_0,
                              field_1bc.field_4[0].field_2, layer(), &field_24,
                              &LEVEL()->field_8, 1, 1))
                return 0;
            int next_x = -1;
            int next_y = -1;
            if (values()->field_c8 == -1)
                return 0;
            if (field_1bc.field_8 >= 2) {
                next_x = field_1bc.field_4[1].field_0;
                next_y = field_1bc.field_4[1].field_2;
            }
            FUN_004bf670(values()->field_c8, field_1bc.field_4[0].field_0,
                         field_1bc.field_4[0].field_2, next_x, next_y, &piece, &facing);
            Class_007372b8 *wall = (Class_007372b8 *)
                FUN_00475550((values()->field_c8 & 0xffff0000) + piece, 0, 1);
            if (UNPAID(wall)) {
                wall->give_up();
                return 1;
            }
            int entry = wall->field_10[0x5c / 4];
            if (entry != -1) {
                Class_0072cdc4 *site = make_site();
                site->FUN_004768f0(entry);
                site->FUN_0054b6f0(FUN_00477df0());
                site->FUN_0043a0a0(FUN_00477690());
                Type_004127b0 at(field_1bc.field_4[0].field_0, field_1bc.field_4[0].field_2,
                                 layer());
                site->FUN_0054b720_s322(wall, &at, facing, 0, 0);
                site->FUN_0049bd80(field_1bc.field_4[0].field_0, field_1bc.field_4[0].field_2,
                                   layer(), facing, 1);
                hold(field_1a0, (Class_00730aec *)site);
                site->give_up();
            } else {
                wall->FUN_0054b6f0(FUN_00477df0());
                wall->FUN_0049bd80(field_1bc.field_4[0].field_0, field_1bc.field_4[0].field_2,
                                   layer(), facing, 1);
                hold(field_1a0, (Class_00730aec *)wall);
            }
            wall->give_up();
            return 2;
        } else {
            if (field_1bc.field_8 <= 0)
                return 0;
            if (!FUN_0043fc90(field_198, field_1bc.field_4[0].field_0,
                              field_1bc.field_4[0].field_2, layer(), &field_24,
                              &LEVEL()->field_8, 1, 1))
                return 0;
            if (values()->field_c8 == -1)
                return 0;
            Class_007372b8 *made =
                (Class_007372b8 *)FUN_00475550(values()->field_c8, FUN_00477690(), 1);
            if (UNPAID(made)) {
                made->give_up();
                return 1;
            }
            int entry = made->field_10[0xac / 4];
            if (entry != -1) {
                Class_007372b8 *site =
                    (Class_007372b8 *)FUN_00475550(entry, FUN_00477690(), 1);
                site->FUN_0054b6f0(FUN_00477df0());
                Type_004127b0 at(field_1bc.field_4[0].field_0, field_1bc.field_4[0].field_2,
                                 layer());
                site->FUN_0054b720_s322(made, &at, 0, 0, 0);
                site->FUN_0049bd80(field_1bc.field_4[0].field_0, field_1bc.field_4[0].field_2,
                                   layer(), 0, 1);
                hold(field_1f4, (Class_00730aec *)made);
                hold(field_1a0, (Class_00730aec *)site);
                site->give_up();
            } else {
                hold(field_1f4, (Class_00730aec *)made);
                made->FUN_0054b6f0(FUN_00477df0());
                made->FUN_0049bd80(field_1bc.field_4[0].field_0, field_1bc.field_4[0].field_2,
                                   layer(), 0, 1);
                hold(field_1a0, (Class_00730aec *)made);
            }
            made->give_up();
            return 2;
        }
    case 3: {
        if (field_1bc.field_8 <= 0)
            return 0;
        if (values()->field_e0 == 0)
            return 0;
        field_1b4 = values()->field_e0;
        FUN_00445d20();
        FUN_00446fe0();
        int count = field_1dc.field_8;
        if (count <= 0)
            return 0;
        for (int i = 0; i < count; i++)
            pave(field_1dc.field_4[i].field_0, field_1dc.field_4[i].field_1);
        int x = field_1bc.field_4[0].field_0;
        int y = field_1bc.field_4[0].field_2;
        RECT tiles;
        set_edges(tiles, x - 3, y - 3, x + 4, y + 4);
        LEVEL()->FUN_00561180(&tiles, 0);
        return 2;
    }
    case 4: {
        if (field_1bc.field_8 <= 0)
            return 0;
        RECT area = LEVEL()->field_8;
        int x = field_1bc.field_4[0].field_0;
        int y = field_1bc.field_4[0].field_2;
        RECT around;
        tiles_about(area, x, y, &around);
        for (int row = around.top; row <= around.bottom; row++)
            for (int column = around.left; column <= around.right; column++)
                if (field_1f8 & 1 << ((row - y) * 2 + column - x))
                    pave(column, row);
        RECT tiles;
        set_edges(tiles, around.left - 1, around.top - 1, around.right + 2, around.bottom + 2);
        LEVEL()->FUN_00561180(&tiles, 0);
        return 2;
    }
    case 5:
    case 6: {
        if (field_204 || field_208) {
            int any = 0;
            int i;
            for (i = 0; i < field_20c; i++) {
                Type_0044c530 *corner = &field_1dc.field_4[i];
                if (corner->field_2 == 1) {
                    any = 1;
                    pave(corner->field_0, corner->field_1);
                }
            }
            if (field_208)
                for (i = 0; i < field_20c; i++) {
                    Type_0044c530 *corner = &field_1dc.field_4[i];
                    int ground = GROUND[corner->field_1][corner->field_0];
                    if (corner->field_2 == 1) {
                        corner->field_4 = field_228 - ground;
                        set_step(corner);
                    } else if (ground > field_228 - 0x20) {
                        corner->field_4 = field_228 - ground - 0x20;
                        set_step(corner);
                    } else {
                        corner->field_4 = 0;
                        corner->field_3 = 0;
                    }
                }
            if (!any)
                return 2;
            LEVEL()->FUN_00561180(&field_214, 0);
            return 2;
        }
        if (field_1bc.field_8 <= 0 || field_224 >= field_1bc.field_8)
            return 0;
        Type_004127b0 *point = &field_1bc.field_4[field_224];
        DWORD cell = DAT_008dc8a0[point->field_2][point->field_0];
        if (((cell & TAKEN) || (cell & 15) == BRIDGE)
            && (point->field_0 != tile_x() || point->field_2 != tile_y()))
            return 0;
        if (values()->field_d0 == -1)
            return 0;
        // The way its end goes, if it's one, and what the part keeps of it
        int way, kept;
        if (point->field_4 == 1) {
            way = kept = -1;
            FUN_004c00b0(&field_1bc, field_224, -1, field_228, &piece, &facing);
        } else if (point->field_4 == 2) {
            if (field_224 == 0 || field_224 == 1 && field_198 == 5) {
                kept = way = (signed char)field_22c;
                FUN_004c00b0(&field_1bc, field_224, way, field_228, &piece, &facing);
            } else {
                way = (signed char)field_22d;
                kept = -1;
                field_210 = 1;
                FUN_004c00b0(&field_1bc, field_224, way, field_228, &piece, &facing);
                if (field_1d0.field_4 == 0xffff) {
                    field_1d0.field_0 = field_1bc.field_4[field_224].field_0;
                    field_1d0.field_2 = field_1bc.field_4[field_224].field_2;
                    field_1d0.field_4 = (signed char)field_22d;
                    field_1d6.field_4 = 0xffff;
                } else {
                    field_1d6.field_0 = field_1bc.field_4[field_224].field_0;
                    field_1d6.field_2 = field_1bc.field_4[field_224].field_2;
                    field_1d6.field_4 = (signed char)field_22d;
                }
            }
        } else {
            clear(field_1a0, 0);
            return 0;
        }
        Class_00733060 *part = make_part();
        part->FUN_004768f0((values()->field_d0 & 0xffff0000) + piece);
        if (UNPAID(part)) {
            part->give_up();
            return 1;
        }
        int entry = part->field_10[0x5c / 4];
        if (entry != -1) {
            Class_0072cdc4 *site = make_site();
            site->FUN_004768f0(entry);
            site->FUN_0043a0a0(FUN_00477690());
            site->FUN_0043a0b0(field_228, (signed char)kept);
            Type_004127b0 at(field_1bc.field_4[field_224].field_0,
                             field_1bc.field_4[field_224].field_2, 0);
            site->FUN_0054b720_s322(part, &at, facing, 0, 0);
            site->FUN_0054b6f0(FUN_00477df0());
            site->FUN_004c0f30(field_1bc.field_4[field_224].field_0,
                               field_1bc.field_4[field_224].field_2, field_228, way);
            site->FUN_0049bd80(field_1bc.field_4[field_224].field_0,
                               field_1bc.field_4[field_224].field_2, 0, facing, 1);
            hold(field_1a0, (Class_00730aec *)site);
            site->give_up();
        } else {
            part->FUN_0054b6f0(FUN_00477df0());
            part->FUN_004c0f30(field_1bc.field_4[field_224].field_0,
                               field_1bc.field_4[field_224].field_2, field_228, way);
            part->FUN_004be510(field_1bc.field_4[field_224].field_0,
                               field_1bc.field_4[field_224].field_2, facing, field_228,
                               (BYTE)kept);
            hold(field_1a0, (Class_00730aec *)part);
        }
        part->give_up();
        return 2;
    }
    case 7:
    case 8:
        if (values()->field_e4 == 0)
            return 0;
        field_1b4 = values()->field_e4;
        return 2;
    case 9: {
        if (field_1bc.field_8 <= 0)
            return 0;
        if (values()->field_d8 == 0)
            return 0;
        int x = field_1bc.field_4[0].field_0;
        int y = field_1bc.field_4[0].field_2;
        int on = layer();
        if (on == 0) {
            if ((DAT_008dc8a0[y][x] & 15) == 4)
                return 0;
            DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~0xb | 4;
            show(1, x, y, 0);
        } else {
            DAT_008dc8a0[y][x] &= ~(1 << (layer() + 0x12));
            show(1, x, y, on);
            show(1, x, y, on);
        }
        x = field_1bc.field_4[0].field_0;
        y = field_1bc.field_4[0].field_2;
        RECT tiles;
        set_edges(tiles, x - 1, y - 1, x + 2, y + 2);
        LEVEL()->FUN_00561180(&tiles, 0);
        field_1b4 = values()->field_d8;
        return 2;
    }
    }
    return 0;
}

// --- a tick of it ---------------------------------------------------------------

// MFC's RemoveAt of one corner, inline
static __forceinline void remove_corner(Class_0072d8b0 *corners, int index)
{
    int move = corners->field_8 - index - 1;
    if (move)
        memcpy(&corners->field_4[index], &corners->field_4[index + 1],
               move * sizeof *corners->field_4);
    corners->field_8--;
}

// The way a bridge's end goes written in its part
static __forceinline void tell_end(Type_004127b0 *end)
{
    if ((short)end->field_4 != -1) {
        Class_00733060 *part = 0;
        FUN_00549510((short)end->field_0, (short)end->field_2, 0, &part);
        if (part)
            part->FUN_004c0f20((BYTE)end->field_4);
        end->field_4 = 0xffff;
        let_go(part);
    }
}

// As high as the ground at a corner of its second array
static __forceinline int ground_at(const Type_0044c530 *corner, int layer)
{
    return layer ? TUNNELS_GROUND : GROUND[corner->field_1][corner->field_0];
}

int Class_0072d2e4::FUN_0043e0b0()
{
    switch (field_198) {
    case 1:
        if (!field_1a0)
            return 0;
        if (field_1a0->field_4 & 2) {
            if ((field_1a0->FUN_00404110() & 0x10101) == 0x10101) {
                Class_0072c744 *building = (Class_0072c744 *)field_1a0;
                if (building->field_fc == 0x1a && building->field_150 == 0x13
                    && !(building->field_120 & 7))
                    return 1;
            } else if (((Class_007372b8 *)field_1a0)->FUN_0049bd90_s323()) {
                return 1;
            }
        }
        clear(field_1a0, 0);
        return 0;
    case 2:
        if (!field_1a0)
            return 0;
        if (field_1a0->field_4 & 2) {
            if (((Class_007372b8 *)field_1a0)->FUN_0049bd90_s323())
                return 1;
            if (field_1b8 == 1) {
                if (field_1f0 && field_1f4)
                    ((Class_0072c744 *)field_1f4)
                        ->FUN_0042bc20((Class_0072c744 *)field_1f0, 0);
                hold(field_1f0, field_1f4);
                clear(field_1f4, 0);
            }
        }
        clear(field_1a0, 0);
        return 0;
    case 3:
        if (field_1b4 > 0) {
            field_1b4--;
            int count = field_1dc.field_8;
            for (int i = 0; i < count;) {
                int now = ground_at(&field_1dc.field_4[i], layer());
                Type_0044c530 *corner = &field_1dc.field_4[i];
                int height = (signed char)corner->field_3 + now;
                if (height < 0)
                    height = 0;
                if (!by_building(corner->field_0, corner->field_1, layer())
                    && absolute(height - now) < 0x40)
                    set_height(corner->field_0, corner->field_1, layer(), height);
                field_1dc.field_4[i].field_8 += (signed char)field_1dc.field_4[i].field_3;
                if (absolute(field_1dc.field_4[i].field_8)
                    < absolute(field_1dc.field_4[i].field_4)) {
                    i++;
                } else {
                    remove_corner(&field_1dc, i);
                    count--;
                }
            }
            return 1;
        }
        if (field_1b4 == 0 && field_1bc.field_8) {
            field_1b4 = -1;
            int count = field_1dc.field_8;
            for (int i = 0; i < count; i++) {
                int now = ground_at(&field_1dc.field_4[i], layer());
                Type_0044c530 *corner = &field_1dc.field_4[i];
                int height = corner->field_4 - corner->field_8 + now;
                if (height < 0)
                    height = 0;
                if (!by_building(corner->field_0, corner->field_1, layer())
                    && absolute(height - now) < 0x40)
                    set_height(corner->field_0, corner->field_1, layer(), height);
            }
            if (field_1dc.field_8 > 0)
                field_1dc.field_8 = 0;
            int x = field_1bc.field_4[0].field_0;
            int y = field_1bc.field_4[0].field_2;
            RECT tiles;
            set_edges(tiles, x - 3, y - 3, x + 4, y + 4);
            LEVEL()->FUN_00561180(&tiles, 0);
            FUN_00445750();
        }
        return 0;
    case 4:
        if (field_1b4 > 0) {
            field_1b4--;
            if (field_1bc.field_8) {
                int on = layer();
                RECT area = LEVEL()->field_8;
                int x = field_1bc.field_4[0].field_0;
                int y = field_1bc.field_4[0].field_2;
                RECT around;
                tiles_about(area, x, y, &around);
                for (int row = around.top; row <= around.bottom; row++)
                    for (int column = around.left; column <= around.right; column++) {
                        int bit = 1 << ((row - y) * 2 + column - x);
                        if (!(field_1f8 & bit))
                            continue;
                        int now = on ? TUNNELS_GROUND : GROUND[row][column];
                        int height = field_1fc;
                        if (absolute(now - height) > field_200) {
                            height = now > height ? now - field_200 : now + field_200;
                            if (!by_building(column, row, on) && absolute(field_200) < 0x40)
                                set_height(column, row, on, height);
                        } else {
                            if (!by_building(column, row, on) && absolute(height - now) < 0x40)
                                set_height(column, row, on, height);
                            field_1f8 &= ~bit;
                        }
                    }
                return 1;
            }
        } else if (field_1b4 == 0) {
            field_1b4 = -1;
            if (field_1bc.field_8) {
                int on = layer();
                RECT area = LEVEL()->field_8;
                int x = field_1bc.field_4[0].field_0;
                int y = field_1bc.field_4[0].field_2;
                RECT around;
                tiles_about(area, x, y, &around);
                for (int row = around.top; row <= around.bottom; row++)
                    for (int column = around.left; column <= around.right; column++) {
                        if (!(field_1f8 & 1 << ((row - y) * 2 + column - x)))
                            continue;
                        if (!by_building(column, row, on)
                            && absolute(field_1fc - GROUND[row][column]) < 0x40)
                            set_height(column, row, on, field_1fc);
                    }
                RECT tiles;
                set_edges(tiles, around.left - 3, around.top - 3, around.right + 4,
                          around.bottom + 4);
                LEVEL()->FUN_00561180(&tiles, 0);
                FUN_00445750();
            }
        }
        return 0;
    case 5:
    case 6:
        if (!field_204 && !field_208) {
            if (!field_1a0)
                return 0;
            if (field_1a0->field_4 & 2 && ((Class_007372b8 *)field_1a0)->FUN_0049bd90_s323())
                return 1;
            clear(field_1a0, 0);
            return 0;
        }
        if (field_1b4 > 0) {
            field_1b4--;
            for (int i = 0; i < field_20c;) {
                int now = ground_at(&field_1dc.field_4[i], layer());
                Type_0044c530 *corner = &field_1dc.field_4[i];
                int height = (signed char)corner->field_3 + now;
                if (height < 0)
                    height = 0;
                if (absolute(now - height) < 0x40)
                    set_height(corner->field_0, corner->field_1, layer(), height);
                field_1dc.field_4[i].field_8 += (signed char)field_1dc.field_4[i].field_3;
                if (absolute(field_1dc.field_4[i].field_8)
                    < absolute(field_1dc.field_4[i].field_4)) {
                    i++;
                } else {
                    remove_corner(&field_1dc, i);
                    field_20c--;
                }
            }
            return 1;
        }
        if (field_1b4 != 0)
            return 0;
        field_1b4 = -1;
        while (field_20c > 0) {
            int now = ground_at(field_1dc.field_4, layer());
            Type_0044c530 *corner = field_1dc.field_4;
            int height = corner->field_4 - corner->field_8 + now;
            if (height < 0)
                height = 0;
            if (absolute(now - height) < 0x80)
                set_height(corner->field_0, corner->field_1, layer(), height);
            remove_corner(&field_1dc, 0);
            field_20c--;
        }
        if (field_208) {
            tell_end(&field_1d0);
            tell_end(&field_1d6);
        }
        LEVEL()->FUN_00561180(&field_214, 0);
        return 0;
    case 7:
    case 8: {
        if (field_1b4 > 0) {
            field_1b4--;
            return 1;
        }
        if (field_1b4 != 0)
            return 0;
        field_1b4 = -1;
        if (field_224 >= field_1bc.field_8)
            return 0;
        int x = field_1bc.field_4[field_224].field_0;
        int y = field_1bc.field_4[field_224].field_2;
        if (!(DAT_008dc8a0[y][x] & TUNNEL))
            DAT_0097c8b8[y][x] -= 0x200;
        DAT_008dc8a0[y][x] |= TUNNEL;
        show(1, x, y, 1);
        show(1, x, y, 1);
        // Its ends look like one another, and what's between by turns
        int look = values()->field_d4;
        if (!(field_198 == 8 && (field_224 == 0 || field_224 == field_1bc.field_8 - 1))
            && !(field_198 == 7 && (field_224 <= 1 || field_224 >= field_1bc.field_8 - 2)))
            look += field_224 % 4;
        DAT_007b00a0[y][x] = (BYTE)look;
        RECT tiles;
        set_edges(tiles, x - 1, y - 1, x + 2, y + 2);
        LEVEL()->FUN_00561180(&tiles, 1);
        return 0;
    }
    case 9:
        if (field_1b4 > 0) {
            field_1b4--;
            return 1;
        }
        if (field_1b4 == 0)
            field_1b4 = -1;
        return 0;
    }
    return 0;
}

// --- a bridge's points ----------------------------------------------------------

// MFC's Add for a corner to be so high
static __forceinline void add_corner(Class_0072d8b0 *corners, const Corner &at, int kind,
                                     int height)
{
    Type_0044c530 corner((BYTE)at.x, (BYTE)at.y, (BYTE)kind);
    corner.field_4 = height - GROUND[at.y][at.x];
    set_step(&corner);
    int index = corners->field_8;
    corners->FUN_0044c530(index + 1, -1, 1);
    corners->field_4[index] = corner;
}

// One at a bridge's end, and the one under it, if that's too high
static __forceinline void add_end(Class_0072d8b0 *corners, const Corner &end,
                                  const Corner &under, int height)
{
    add_corner(corners, end, 1, height);
    if (GROUND[under.y][under.x] > height - 0x20)
        add_corner(corners, under, 2, height - 0x20);
}

// The points from the first of no use on taken out
static __forceinline void drop_points(Class_0072cd10 *points)
{
    for (int i = 0; i < points->field_8; i++)
        if (points->field_4[i].field_4 == 0) {
            int count = points->field_8 - i;
            int move = points->field_8 - count - i;
            if (move)
                memcpy(&points->field_4[i], &points->field_4[i + count],
                       move * sizeof *points->field_4);
            points->field_8 -= count;
            break;
        }
}

// What its heading is off by as it works, by the work
static __forceinline BYTE heading_off(const Type_0043bf80 *values, int work)
{
    switch (work) {
    case 1:
    case 2:
    case 5:
    case 6:
        return (BYTE)values->field_e8;
    case 3:
        return (BYTE)values->field_f0;
    case 4:
    case 7:
    case 8:
    case 9:
        return (BYTE)values->field_ec;
    }
    return 0;
}

// Which way it goes from two tiles beside each other: 0 or 1 down or up, 2 or
// 3 right or left
static __forceinline int way_of(const Type_004127b0 &a, const Type_004127b0 &b, int dx, int dy)
{
    if (absolute(a.field_2 - b.field_2) == 0)
        return dy > 0 ? 0 : 1;
    if (absolute(a.field_0 - b.field_0) == 0)
        return dx > 0 ? 2 : 3;
    return -1;
}

static __forceinline int way_of(int dx, int dy)
{
    if (absolute(dx) > absolute(dy))
        return dx > 0 ? 2 : 3;
    return dy > 0 ? 0 : 1;
}

// Where it stands for its first point, on a tile found; it turns to another
#define STAND(found, to_x, to_y)                                                                  \
    field_1a8 = (BYTE)found.field_0;                                                              \
    field_1a9 = (BYTE)found.field_2;                                                              \
    field_1aa = 0;                                                                                \
    field_1ab = (BYTE)angle_of((to_x) - (BYTE)found.field_0, (to_y) - (BYTE)found.field_2);

// The bridge's points begun again
#define BEGIN_POINTS()                                                                            \
    field_1d0.field_4 = 0xffff;                                                                   \
    field_1d6.field_4 = 0xffff;                                                                   \
    field_204 = 0;                                                                                \
    field_208 = 0;                                                                                \
    field_224 = 0;                                                                                \
    field_20c = 0;                                                                                \
    field_210 = 0;                                                                                \
    field_1bc.FUN_00416040(0, -1, 1);

// Two tiles wide
int Class_0072d2e4::FUN_00447450(int x, int y, int z, int to_x, int to_y, int to_z)
{
    Type_004127b0 from(x, y, z);
    Type_004127b0 to(to_x, to_y, to_z);
    BEGIN_POINTS()
    if (!FUN_00440820(by_value(from), by_value(to), &field_1bc, &field_228))
        return 0;
    drop_points(&field_1bc);
    if (field_1bc.field_8 < 2)
        return 0;
    int dx = to.field_0 - from.field_0;
    int dy = to.field_2 - from.field_2;
    Type_004127b0 *points = field_1bc.field_4;
    field_22c = (BYTE)way_of(points[0], points[1], dx, dy);
    int i;
    for (i = 2; i < field_1bc.field_8; i++)
        if (points[i].field_4 == 2)
            break;
    if (i < field_1bc.field_8 - 1)
        field_22d = (BYTE)way_of(points[i], points[i + 1], -dx, -dy);
    else
        field_22d = 0xff;
    Type_004127b0 before(0, 0, 0);
    Type_004127b0 second_before(0, 0, 0);
    int first_on = (DAT_008dc8a0[points[0].field_2][points[0].field_0] & 15) == BRIDGE;
    int second_on = (DAT_008dc8a0[points[1].field_2][points[1].field_0] & 15) == BRIDGE;
    Corner end[3], under[3];
    if (!first_on || !second_on) {
        before = points[0];
        second_before = points[1];
        if (absolute(points[1].field_2 - points[0].field_2) == 0) {
            if (dy > 0) {
                before.field_2--;
                second_before.field_2--;
            } else {
                before.field_2++;
                second_before.field_2++;
            }
        } else {
            if (dx > 0) {
                before.field_0--;
                second_before.field_0--;
            } else {
                before.field_0++;
                second_before.field_0++;
            }
        }
        int used[3];
        find_corners(points[0], points[1], dx, dy, end, under);
        find_used(points[0], points[1], !first_on, !second_on, used);
        RECT around;
        find_edges(end, used, &around);
        field_214.left = around.left - 3;
        field_214.right = around.right + 4;
        field_214.top = around.top - 3;
        field_214.bottom = around.bottom + 4;
        if (field_1dc.field_8 > 0)
            field_1dc.field_8 = 0;
        if (used[0])
            add_end(&field_1dc, end[0], under[0], field_228);
        if (used[1])
            add_end(&field_1dc, end[1], under[1], field_228);
        if (used[2])
            add_end(&field_1dc, end[2], under[2], field_228);
        field_20c = field_1dc.field_8;
    }
    for (i = 2; i < field_1bc.field_8; i++)
        if (field_1bc.field_4[i].field_4 == 2)
            break;
    if (i < field_1bc.field_8 - 1) {
        points = &field_1bc.field_4[i];
        if (points[0].field_4 == 2 && points[1].field_4 == 2) {
            find_corners(points[0], points[1], dx > 0 ? 0 : 1, dy > 0 ? 0 : 1, end, under);
            add_end(&field_1dc, end[0], under[0], field_228);
            add_end(&field_1dc, end[1], under[1], field_228);
            add_end(&field_1dc, end[2], under[2], field_228);
        }
    }
    Type_004127b0 found(0, 0, 0);
    if (first_on && second_on) {
        field_224 = 2;
        if (!FUN_0043ff80())
            return 0;
        if (!FUN_0043fda0(field_224, &found))
            return 0;
        const Type_004127b0 *point = &field_1bc.field_4[field_224];
        STAND(found, point->field_0, point->field_2)
        field_1ab = (BYTE)(field_1ab - heading_off(values(), field_198)) & 0xe0;
        return 1;
    }
    Type_004127b0 *stood = &before;
    if (first_on) {
        stood = &second_before;
        if (!FUN_00445480(second_before.field_0, second_before.field_2, 0, &found))
            return 0;
    } else if (!FUN_00445480(before.field_0, before.field_2, 0, &found)) {
        if (second_on)
            return 0;
        stood = &second_before;
        if (!FUN_00445480(second_before.field_0, second_before.field_2, 0, &found))
            return 0;
    }
    STAND(found, (BYTE)stood->field_0, (BYTE)stood->field_2)
    field_1b4 = 100;
    field_204 = 1;
    field_1ab = (BYTE)(field_1ab - (BYTE)values()->field_ec) & 0xe0;
    return 1;
}

// And one
int Class_0072d2e4::FUN_00449280(int x, int y, int z, int to_x, int to_y, int to_z)
{
    Type_004127b0 from(x, y, z);
    Type_004127b0 to(to_x, to_y, to_z);
    BEGIN_POINTS()
    if (!FUN_00441370(by_value(from), by_value(to), &field_1bc, &field_228))
        return 0;
    drop_points(&field_1bc);
    if (field_1bc.field_8 < 1)
        return 0;
    int dx = to.field_0 - from.field_0;
    int dy = to.field_2 - from.field_2;
    int across = absolute(dx) > absolute(dy);
    int onward = across ? dx > 0 : dy > 0;
    field_22c = (BYTE)way_of(dx, dy);
    int i;
    for (i = 1; i < field_1bc.field_8; i++)
        if (field_1bc.field_4[i].field_4 == 2)
            break;
    if (i < field_1bc.field_8)
        field_22d = (BYTE)way_of(-dx, -dy);
    else
        field_22d = 0xff;
    Type_004127b0 before(0, 0, 0);
    Corner end[2], under[2];
    Type_004127b0 *first = field_1bc.field_4;
    if ((DAT_008dc8a0[first->field_2][first->field_0] & 15) != BRIDGE) {
        before = *first;
        if (absolute(dx) > absolute(dy)) {
            if (dx > 0)
                before.field_0--;
            else
                before.field_0++;
        } else {
            if (dy > 0)
                before.field_2--;
            else
                before.field_2++;
        }
        find_ends(first->field_0, first->field_2, across, onward, end, under);
        field_214.left = least(end[0].x, end[1].x) - 3;
        field_214.right = most(end[0].x, end[1].x) + 4;
        field_214.top = least(end[0].y, end[1].y) - 3;
        field_214.bottom = most(end[0].y, end[1].y) + 4;
        if (field_1dc.field_8 > 0)
            field_1dc.field_8 = 0;
        add_end(&field_1dc, end[0], under[0], field_228);
        add_end(&field_1dc, end[1], under[1], field_228);
        field_20c = field_1dc.field_8;
    }
    for (i = 1; i < field_1bc.field_8; i++)
        if (field_1bc.field_4[i].field_4 == 2)
            break;
    if (i < field_1bc.field_8) {
        find_ends(field_1bc.field_4[i].field_0, field_1bc.field_4[i].field_2, across, !onward,
                  end, under);
        add_end(&field_1dc, end[0], under[0], field_228);
        add_end(&field_1dc, end[1], under[1], field_228);
    }
    Type_004127b0 found(0, 0, 0);
    first = field_1bc.field_4;
    if ((DAT_008dc8a0[first->field_2][first->field_0] & 15) == BRIDGE) {
        field_224 = 1;
        if (!FUN_0043ff80())
            return 0;
        if (!FUN_0043fda0(field_224, &found))
            return 0;
        const Type_004127b0 *point = &field_1bc.field_4[field_224];
        STAND(found, point->field_0, point->field_2)
        field_1ab = (BYTE)(field_1ab - heading_off(values(), field_198)) & 0xe0;
        return 1;
    }
    if (!FUN_00445480(before.field_0, before.field_2, 0, &found))
        return 0;
    STAND(found, before.field_0, before.field_2)
    field_1b4 = 100;
    field_204 = 1;
    field_1ab = (BYTE)(field_1ab - (BYTE)values()->field_ec) & 0xe0;
    return 1;
}
