// The script natives counting a player's buildings and units (docs/HOOK.md,
// "The script natives"): the overloads that need nothing but their report.
#include <windows.h>
#include "player.h"
#include "building.h"
#include "lists.h"
#include "scripterror.h"
#include "port.h"
#include "objectkind.h"

extern "C" const char DAT_00749bcc[];   // GetNumberOfBuildings
extern "C" const char DAT_00749be4[];   // GetNumberOfUnits

// With three integers: nothing counted, 0
extern "C" int __stdcall GetNumberOfBuildings_456(PlayerPart *player, int a, int b, int c)
{
    if (!player)
        ReportScriptError_III(DAT_00749bcc, 0, a, b, c);
    return 0;
}

extern "C" int __stdcall GetNumberOfUnits_459(PlayerPart *player, int a, int b, int c)
{
    if (!player)
        ReportScriptError_III(DAT_00749be4, 0, a, b, c);
    return 0;
}

// How many buildings the player has
extern "C" int __stdcall GetNumberOfBuildings_458(PlayerPart *player)
{
    if (player) {
        ObjectArray *buildings = *player->buildings_slot();
        if (buildings)
            return buildings->count;
    } else {
        ReportScriptError_V(DAT_00749bcc, 0);
    }
    return 0;
}

// How many of the player's buildings, and the buildings they carry, are of
// the kind. The walk lets go of the buildings no longer live (field_4's bit
// 0 clear) as it meets them.
extern "C" int __stdcall GetNumberOfBuildings_457(PlayerPart *player, int kind)
{
    if (player) {
        ObjectArray **list = player->buildings_slot();
        int count = 0;
        int i = -1;
        while (List<ByDestructor>::next_live(*list, i)) {
            Building *building = static_cast<Building *>((*list)->elements[i]);
            if (building->building_kind == kind)
                count++;
            int carried = building->carried.count;
            if (carried > 0) {
                CountedObject **each = building->carried.elements;
                do {
                    if (static_cast<Building *>(*each)->building_kind == kind)
                        count++;
                    each++;
                } while (--carried);
            }
        }
        return count;
    }
    ReportScriptError_I(DAT_00749bcc, 0, kind);
    return 0;
}

// How many units the player has: the objects of the grid's cells the player
// has a stake in, within the player's level, that are units (kind bits
// 0xc00101) and the player's. The walk lets go of objects no longer live.
extern "C" int __stdcall GetNumberOfUnits_461(PlayerPart *player)
{
    if (player) {
        Level *level = player->get_level();
        unsigned right = (level->edges.right + 3) >> 2;
        unsigned top = level->edges.top >> 2;
        unsigned bottom = (level->edges.bottom + 3) >> 2;
        int count = 0;
        for (unsigned x = level->edges.left >> 2; x < right; x++) {
            for (unsigned y = top; y < bottom; y++) {
                if (!DAT_0088a0a0[y * GRID_WIDTH + x][player->player_number])
                    continue;
                CellArray **cell = &g_cells[y * GRID_WIDTH + x];
                int i = -1;
                while (List<Inline>::next_live(*cell, i)) {
                    MapObject *object = static_cast<MapObject *>((*cell)->elements[i]);
                    if ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
                        && object->player_part() == player
                        && (object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE)
                        count++;
                }
            }
        }
        return count;
    }
    ReportScriptError_V(DAT_00749be4, 0);
    return 0;
}

// Every unit (kind bits 0xc00101) or building (0x10101) of the player's,
// within its level, given to the other player (slot 360, ChangePlayer's),
// in the same walk as GetNumberOfUnits_461's
#define GIVE_ALL_NATIVE(name, string, kind)                                             \
    extern "C" const char string[];                                                     \
    extern "C" void __stdcall name(PlayerPart *player, PlayerPart *other)               \
    {                                                                                   \
        if (player && other) {                                                          \
            Level *level = player->get_level();                                         \
            unsigned right = (level->edges.right + 3) >> 2;                             \
            unsigned top = level->edges.top >> 2;                                       \
            unsigned bottom = (level->edges.bottom + 3) >> 2;                           \
            for (unsigned x = level->edges.left >> 2; x < right; x++) {                 \
                for (unsigned y = top; y < bottom; y++) {                               \
                    if (!DAT_0088a0a0[y * GRID_WIDTH + x][player->player_number])       \
                        continue;                                                       \
                    CellArray **cell = &g_cells[y * GRID_WIDTH + x];                    \
                    int i = -1;                                                         \
                    while (List<Inline>::next_live(*cell, i)) {                        \
                        CountedObject **slot = &(*cell)->elements[i];                   \
                        MapObject *object = static_cast<MapObject *>(*slot);            \
                        if ((object->class_bits() & kind) == kind                       \
                            && object->player_part() == player)                         \
                            static_cast<CActive *>(object)->ChangePlayer(other, 1);        \
                    }                                                                   \
                }                                                                       \
            }                                                                           \
            return;                                                                     \
        }                                                                               \
        ReportScriptError_X(string, player, SHOWN_ADDRESS(other));                           \
    }

GIVE_ALL_NATIVE(GiveAllUnitsTo_466, DAT_00749ba0, 0xc00101)
GIVE_ALL_NATIVE(GiveAllBuildingsTo_464, DAT_00749bb0, 0x10101)

// How many of the player's units there are of the kinds the mask asks for:
// the walk of GetNumberOfUnits_461, each unit's class tested against the
// mask's bits 8 to 18, then its parameter entry's field 38 (bits 3 to 5)
// against bits 0 to 3
extern "C" int __stdcall GetNumberOfUnits_460(PlayerPart *player, int mask)
{
    if (player) {
        Level *level = player->get_level();
        unsigned right = (level->edges.right + 3) >> 2;
        unsigned top = level->edges.top >> 2;
        unsigned bottom = (level->edges.bottom + 3) >> 2;
        int count = 0;
        for (unsigned x = level->edges.left >> 2; x < right; x++) {
            for (unsigned y = top; y < bottom; y++) {
                if (!DAT_0088a0a0[y * GRID_WIDTH + x][player->player_number])
                    continue;
                CellArray **cell = &g_cells[y * GRID_WIDTH + x];
                int i = -1;
                while (List<Inline>::next_live(*cell, i)) {
                    MapObject *object = static_cast<MapObject *>((*cell)->elements[i]);
                    if ((object->class_bits() & OBJECT_VEHICLE) != OBJECT_VEHICLE
                        || object->player_part() != player)
                        continue;
                    int asked;
                    if ((object->class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER)
                        asked = mask & 0x100;
                    else if ((object->class_bits() & OBJECT_BUILDER) == OBJECT_BUILDER)
                        asked = mask & 0x200;
                    else if ((object->class_bits() & 0x4c00101) == 0x4c00101)
                        asked = mask & 0x400;
                    else if ((object->class_bits() & OBJECT_SUPPLY_VEHICLE) == OBJECT_SUPPLY_VEHICLE)
                        asked = mask & 0x800;
                    else if ((object->class_bits() & OBJECT_CARRIER) == OBJECT_CARRIER)
                        asked = mask & 0x20000;
                    else if ((object->class_bits() & OBJECT_REPAIR_VEHICLE) == OBJECT_REPAIR_VEHICLE)
                        asked = mask & 0x40000;
                    else if ((object->class_bits() & OBJECT_TRANSPORTER) == OBJECT_TRANSPORTER)
                        asked = mask & 0x40000;
                    else if ((object->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
                        if (object->FUN_0049bd90_s133())
                            asked = mask & 0x8000;
                        else if (object->FUN_0049bd90_s134())
                            asked = mask & 0x4000;
                        else if (object->FUN_0049bd90_s132())
                            asked = mask & 0x10000;
                        else if (object->FUN_0049bd90_s119())
                            asked = mask & 0x2000;
                        else
                            asked = mask & 0x1000;
                    } else
                        continue;
                    if (!asked)
                        continue;
                    switch ((object->entry_values[38] >> 3) & 7) {
                    case 0:
                        if (mask & 1)
                            count++;
                        break;
                    case 1:
                        if (mask & 2)
                            count++;
                        break;
                    case 2:
                        if (mask & 4)
                            count++;
                        break;
                    case 3:
                    case 4:
                    case 5:
                        if (mask & 8)
                            count++;
                        break;
                    }
                }
            }
        }
        return count;
    }
    ReportScriptError_I(DAT_00749be4, 0, mask);
    return 0;
}
