// The bridges' pieces (Scenery, src/effects.h): each is chosen by the
// sides on which there's another, of the same height.
#include <windows.h>
#include "effects.h"
#include "position.h"
#include "array.h"
#include "lists.h"
#include "params.h"
#include "mapfind.h"
#include "vehicle.h"
#include "player.h"

extern "C" DWORD g_tiles[256][256];             // by tile, y first: what's there
extern "C" WORD g_sight_shown_bit;              // the player whose sight is shown, by bit
extern "C" const BYTE DAT_007464f4[4][7];       // a piece's sides, by its angle and number: bit 0
                                                // up, 1 right, 2 down, 3 left
extern "C" const int DAT_00732de4[16][5];       // the piece for sides, by the way it goes,
extern "C" const int DAT_00732f24[16][5];       // and its angle, in quarters

int Scenery::FUN_004c0040()
{
    DWORD bits = entry_values[0x54 / 4];
    return bits & 0xa6 || bits & 0xb00;
}

void Scenery::own_seen_by_more(WORD players)
{
    seen_by |= players;
    if (g_sight_shown_bit & players)
        show_on_tiles(1);
}

void Scenery::set_way(BYTE direction)
{
    way = direction;
}

// Whether there's a bridge at a tile at a height
static __forceinline int bridge_at(int x, int y, unsigned height)
{
    int found = 0;
    if ((g_tiles[y][x] & 15) == 5) {
        Scenery *bridge = 0;
        bridge_part_at(x, y, 0, (CountedObject **)&bridge);
        if (bridge) {
            if (bridge->position.z == height)
                found = 1;
            bridge->give_up();
        }
    }
    return found;
}

// The piece and the angle for one of the places a bridge is built through, by
// the four places before and after it, the way it goes and the bridges beside it
extern "C" void __stdcall bridge_piece_at(PositionArray *places, int index, int way,
                                          unsigned height, int *piece, int *facing)
{
    BYTE sides = 0;
    int first = index - 4;
    if (first < 0)
        first = 0;
    int last = places->count - 1;
    if (last >= index + 4)
        last = index + 4;
    int x = places->elements[index].x;
    int y = places->elements[index].y;
    for (int i = first; i <= last; i++)
        if (i != index) {
            if (!places->elements[i].z)
                break;
            int across = x - places->elements[i].x;
            int down = y - places->elements[i].y;
            if (across == 0) {
                if (down == 1)
                    sides |= 1;
                else if (down == -1)
                    sides |= 4;
            }
            if (down == 0) {
                if (across == 1)
                    sides |= 8;
                else if (across == -1)
                    sides |= 2;
            }
        }
    switch (way) {
    case 0:
        sides |= 1;
        break;
    case 1:
        sides |= 4;
        break;
    case 2:
        sides |= 8;
        break;
    case 3:
        sides |= 2;
        break;
    }
    if (bridge_at(x, y - 1, height))
        sides |= 1;
    if (bridge_at(x, y + 1, height))
        sides |= 4;
    if (bridge_at(x - 1, y, height))
        sides |= 8;
    if (bridge_at(x + 1, y, height))
        sides |= 2;
    *piece = DAT_00732de4[sides][way];
    *facing = DAT_00732f24[sides][way] << 6;
}

// The bridge at a tile told that this one's beside it
static __forceinline void tell(Scenery *bridge, int x, int y, int side)
{
    if ((g_tiles[y][x] & 15) == 5) {
        Scenery *beside = 0;
        bridge_part_at(x, y, 0, (CountedObject **)&beside);
        if (beside && beside->position.z == bridge->position.z)
            beside->bridge_beside(side);
        release(beside);
    }
}

void Scenery::tell_bridges_beside()
{
    int y = high_byte(position.y);
    int x = high_byte(position.x);
    tell(this, x, y - 1, 1);
    tell(this, x, y + 1, 0);
    tell(this, x - 1, y, 3);
    tell(this, x + 1, y, 2);
}

void Scenery::bridge_beside(int side)
{
    int number = entry_id & 0xffff;
    BYTE sides = DAT_007464f4[heading >> 6][number];
    BYTE now = sides;
    switch (side) {
    case 0:
        sides |= 1;
        break;
    case 1:
        sides |= 4;
        break;
    case 2:
        sides |= 8;
        break;
    case 3:
        sides |= 2;
        break;
    default:
        return;
    }
    if (sides == now)
        return;
    int piece = DAT_00732de4[sides][(signed char)way];
    int facing = DAT_00732f24[sides][(signed char)way] << 6;
    if (facing != heading)
        heading = facing;
    if (piece != number) {
        int entry = (entry_id & 0xffff0000) + piece;
        const ParameterValue *values = g_parameters.values(entry);
        if (!values)
            return;
        entry_id = entry;
        entry_values = (DWORD *)values;
        Mesh *mesh = load_mesh(values[1].text);
        if (!mesh)
            return;
        if (this->mesh)
            this->mesh->release_reference();
        this->mesh = mesh;
    }
}
