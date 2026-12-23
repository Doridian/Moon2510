// The script natives counting a player's buildings and units (docs/HOOK.md,
// "The script natives"): the overloads that need nothing but their report.
#include <windows.h>
#include "player.h"
#include "building.h"
#include "lists.h"
#include "scripterror.h"
#include "port.h"

extern "C" const char DAT_00749bcc[];   // GetNumberOfBuildings
extern "C" const char DAT_00749be4[];   // GetNumberOfUnits

// With three integers: nothing counted, 0
extern "C" int __stdcall GetNumberOfBuildings_456(Class_00733b90 *player, int a, int b, int c)
{
    if (!player)
        ReportScriptError_III(DAT_00749bcc, 0, a, b, c);
    return 0;
}

extern "C" int __stdcall GetNumberOfUnits_459(Class_00733b90 *player, int a, int b, int c)
{
    if (!player)
        ReportScriptError_III(DAT_00749be4, 0, a, b, c);
    return 0;
}

// How many buildings the player has
extern "C" int __stdcall GetNumberOfBuildings_458(Class_00733b90 *player)
{
    if (player) {
        Class_0072bcd4 *buildings = *player->FUN_004cb610();
        if (buildings)
            return buildings->field_8;
    } else {
        ReportScriptError_V(DAT_00749bcc, 0);
    }
    return 0;
}

// How many of the player's buildings, and the buildings they carry, are of
// the kind. The walk lets go of the buildings no longer live (field_4's bit
// 0 clear) as it meets them.
extern "C" int __stdcall GetNumberOfBuildings_457(Class_00733b90 *player, int kind)
{
    if (player) {
        Class_0072bcd4 **list = player->FUN_004cb610();
        int count = 0;
        int i = -1;
        while (List<ByDestructor>::next_live(*list, i)) {
            Class_0072c744 *building = static_cast<Class_0072c744 *>((*list)->field_4[i]);
            if (building->field_fc == kind)
                count++;
            int carried = building->field_158.field_8;
            if (carried > 0) {
                Class_0073d150 **each = building->field_158.field_4;
                do {
                    if (static_cast<Class_0072c744 *>(*each)->field_fc == kind)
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
extern "C" int __stdcall GetNumberOfUnits_461(Class_00733b90 *player)
{
    if (player) {
        Class_0073a940 *level = player->FUN_004c82b0();
        unsigned right = (level->field_8.right + 3) >> 2;
        unsigned top = level->field_8.top >> 2;
        unsigned bottom = (level->field_8.bottom + 3) >> 2;
        int count = 0;
        for (unsigned x = level->field_8.left >> 2; x < right; x++) {
            for (unsigned y = top; y < bottom; y++) {
                if (!DAT_0088a0a0[y * GRID_WIDTH + x][player->field_1c])
                    continue;
                Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
                int i = -1;
                while (List<Inline>::next_live(*cell, i)) {
                    Class_00730aec *object = static_cast<Class_00730aec *>((*cell)->field_4[i]);
                    if ((object->FUN_00404110() & 0xc00101) == 0xc00101
                        && object->FUN_00477690() == player
                        && (object->FUN_00404110() & 0xc00101) == 0xc00101)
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
    extern "C" void __stdcall name(Class_00733b90 *player, Class_00733b90 *other)       \
    {                                                                                   \
        if (player && other) {                                                          \
            Class_0073a940 *level = player->FUN_004c82b0();                             \
            unsigned right = (level->field_8.right + 3) >> 2;                           \
            unsigned top = level->field_8.top >> 2;                                     \
            unsigned bottom = (level->field_8.bottom + 3) >> 2;                         \
            for (unsigned x = level->field_8.left >> 2; x < right; x++) {               \
                for (unsigned y = top; y < bottom; y++) {                               \
                    if (!DAT_0088a0a0[y * GRID_WIDTH + x][player->field_1c])            \
                        continue;                                                       \
                    Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];          \
                    int i = -1;                                                         \
                    while (List<Inline>::next_live(*cell, i)) {                        \
                        Class_0073d150 **slot = &(*cell)->field_4[i];                   \
                        Class_00730aec *object = static_cast<Class_00730aec *>(*slot);  \
                        if ((object->FUN_00404110() & kind) == kind                     \
                            && object->FUN_00477690() == player)                        \
                            static_cast<Class_0072b6fc *>(object)->ChangePlayer(other, 1); \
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
extern "C" int __stdcall GetNumberOfUnits_460(Class_00733b90 *player, int mask)
{
    if (player) {
        Class_0073a940 *level = player->FUN_004c82b0();
        unsigned right = (level->field_8.right + 3) >> 2;
        unsigned top = level->field_8.top >> 2;
        unsigned bottom = (level->field_8.bottom + 3) >> 2;
        int count = 0;
        for (unsigned x = level->field_8.left >> 2; x < right; x++) {
            for (unsigned y = top; y < bottom; y++) {
                if (!DAT_0088a0a0[y * GRID_WIDTH + x][player->field_1c])
                    continue;
                Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
                int i = -1;
                while (List<Inline>::next_live(*cell, i)) {
                    Class_00730aec *object = static_cast<Class_00730aec *>((*cell)->field_4[i]);
                    if ((object->FUN_00404110() & 0xc00101) != 0xc00101
                        || object->FUN_00477690() != player)
                        continue;
                    int asked;
                    if ((object->FUN_00404110() & 0x8c00101) == 0x8c00101)
                        asked = mask & 0x100;
                    else if ((object->FUN_00404110() & 0x2c00101) == 0x2c00101)
                        asked = mask & 0x200;
                    else if ((object->FUN_00404110() & 0x4c00101) == 0x4c00101)
                        asked = mask & 0x400;
                    else if ((object->FUN_00404110() & 0x1c00101) == 0x1c00101)
                        asked = mask & 0x800;
                    else if ((object->FUN_00404110() & 0x10c00101) == 0x10c00101)
                        asked = mask & 0x20000;
                    else if ((object->FUN_00404110() & 0x20c00101) == 0x20c00101)
                        asked = mask & 0x40000;
                    else if ((object->FUN_00404110() & 0x40c00101) == 0x40c00101)
                        asked = mask & 0x40000;
                    else if ((object->FUN_00404110() & 0xc00101) == 0xc00101) {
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
                    switch ((object->field_10[38] >> 3) & 7) {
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
