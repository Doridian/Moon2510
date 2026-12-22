// The harness's own orders that make something to draw (hook/scene.h).
#include "scene.h"
#include "../src/objects.h"
#include "../src/player.h"
#include "../src/terrain.h"
#include "../src/view.h"

extern "C" void __stdcall FUN_005725c0(int x, int y, int height, int a, int b, int tunnels, int level);

extern "C" unsigned DAT_00767a50;    // the world tick counter

static void mark(int entry, int x, int y, BYTE turn)
{
    Class_0072f9b0 *made = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
    if (!made)
        return;
    made->FUN_0045eaf0();
    Type_004127b0 at((WORD)(x << 8 | 0x80), (WORD)(y << 8 | 0x80), DAT_0099c8b8[y & 255][x & 255]);
    BYTE turned[4] = { turn, 0, 0, 0 };
    made->FUN_004768f0(entry);
    made->FUN_0054b6f0(0xffff);         // seen by every player
    made->FUN_00477700(&at, turned, 1);
    made->FUN_0045ebd0();
    made->give_up();
}

bool scene_order(WORD type, const BYTE *params)
{
    const short *p = (const short *)params;
    Class_0073a940 *level;
    switch (type) {
    case VIEWED:
        FUN_005725c0(p[0], p[1], p[2], p[3], p[4], p[5], p[6]);
        return true;
    case WEATHER:
        level = current_view_level();
        if (!level)
            return true;
        switch (p[0]) {
        case 0: level->FUN_00567ee0(p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
        case 1: level->FUN_00567f10(p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
        case 2: level->FUN_00567f80(p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9]); break;
        case 3: level->FUN_00567fc0(p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], -1, -1); break;
        case 4: level->FUN_00568070(p[1], p[2], p[3]); break;
        case 5: level->FUN_00568000(p[1], p[2], p[3], p[4], p[5]); break;
        }
        return true;
    case WAITED:
        DAT_00767a50 += *(const DWORD *)params;
        return true;
    case MARKED:
        mark(p[0] << 16 | p[1], p[2], p[3], (BYTE)p[4]);
        return true;
    case SETTING:
        if (p[0] == FOG_OF_WAR)
            FUN_00618840(p[1]);
        else if (p[1])
            FUN_00618870(p[0]);
        else
            FUN_00618a60(p[0]);
        return true;
    }
    return false;
}
