// The harness's own orders that make something to draw (hook/scene.h).
#include "scene.h"
#include "../src/objects.h"
#include "../src/player.h"
#include "../src/terrain.h"
#include "../src/view.h"
#include "../src/game.h"
#include "../src/lists.h"
#include "../src/unit.h"
#include "../src/shot.h"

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

extern "C" void *__stdcall FUN_00460b30(unsigned size);    // the beams' pool
extern "C" void *__stdcall FUN_0045fcf0(unsigned size);    // the shots'

static void join(int entry, Class_00730aec *from, Class_00730aec *to)
{
    Class_0072c21c *made = (Class_0072c21c *)FUN_00460b30(sizeof(Class_0072c21c));
    if (!made)
        return;
    made->FUN_00416b80();
    made->FUN_004768f0(entry);
    made->FUN_00416e90(from, to);
    made->give_up();
}

static Type_004127b0 above(int x, int y, int height)
{
    return Type_004127b0((WORD)(x << 8 | 0x80), (WORD)(y << 8 | 0x80),
                         (WORD)(DAT_0099c8b8[y & 255][x & 255] + height));
}

static void shoot(int entry, Type_004127b0 from, Type_004127b0 to)
{
    Class_00732114 *made = (Class_00732114 *)FUN_0045fcf0(sizeof(Class_00732114));
    if (!made)
        return;
    BYTE turned[4] = { 0, 0, 0, 0 };
    made->FUN_0049ba30();
    made->FUN_004768f0(entry);
    made->FUN_0054b6f0(0xffff);         // seen by every player
    made->FUN_0049bea0(0, 0x10, 0, 0, 0);
    made->FUN_00477700(&from, turned, 1);
    made->FUN_0049ca20(&to);
    made->give_up();
}

extern "C" int DAT_009db890, DAT_009db88c, DAT_009db888, DAT_009db884, DAT_009db880, DAT_009db87c;
extern "C" int DAT_007501c8, LSDAT_009fca4c, DAT_009db8e0;

static void bars(WORD which)
{
    DAT_009db890 = (which & BAR_HP) != 0;
    DAT_009db88c = (which & BAR_SHIELD) != 0;
    DAT_009db888 = (which & BAR_ELECTRONICS) != 0;
    DAT_009db884 = (which & BAR_AMMO) != 0;
    DAT_009db880 = (which & BAR_RANK) != 0;
    DAT_009db87c = (which & BAR_TEMPERATURE) != 0;
    DAT_007501c8 = (which & BAR_UNDER_MOUSE) != 0;
    LSDAT_009fca4c = (which & BAR_HIT_LATELY) != 0;
    DAT_009db8e0 = (which & BAR_OTHERS_MARKS) != 0;
}

static void state(Class_0072b6fc *unit, int which, short value)
{
    switch (which) {
    case STATE_HP: unit->field_3c = value; break;
    case STATE_SHIELD_KIND: unit->FUN_0040d7d0(value); break;
    case STATE_SHIELD: unit->field_ac = value; break;
    case STATE_ELECTRONICS: unit->field_9a = value; break;
    case STATE_TEMPERATURE: unit->field_9e = value; break;
    case STATE_RANK: unit->field_ba = (BYTE)value; break;
    case STATE_SEEN: unit->FUN_0054b6f0((WORD)value); break;
    case STATE_HIT_NOW: unit->field_d0 = DAT_00767a50; break;
    }
}

static bool unit_order(WORD type, const short *p, Class_00730aec *const *objects, int count)
{
    int i;
    switch (type) {
    case BARRED:
        bars(p[0]);
        return true;
    case SELECTED:
        DAT_00767a68->FUN_00480330(0);
        for (i = 0; i < count; i++)
            DAT_00767a68->FUN_0047fed0(static_cast<Class_0072b6fc *>(objects[i]), 0,
                                       DAT_00767a68->field_1c);
        return true;
    case GROUPED:
        if (count) {
            Class_0072b384 *list = (Class_0072b384 *)new_array((Class_0072b384 *)0);
            for (i = 0; i < count; i++)
                add(list, objects[i]);
            objects[0]->FUN_00477690()->FUN_004ca340(list);
            ((Class_0072bcd4 *)list)->FUN_00416340(1);     // the deleting destructor
        }
        return true;
    case JOINED:
        if (count == 2)
            join(p[0] << 16 | p[1], objects[0], objects[1]);
        return true;
    case STATED:
        for (i = 0; i < count; i++)
            state(static_cast<Class_0072b6fc *>(objects[i]), p[0], p[1]);
        return true;
    }
    return false;
}

bool scene_order(WORD type, const BYTE *params, Class_00730aec *const *objects, int count)
{
    const short *p = (const short *)params;
    Class_0073a940 *level;
    if (unit_order(type, p, objects, count))
        return true;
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
    case SHOT:
        shoot(p[0] << 16 | p[1], above(p[2], p[3], p[4]), above(p[5], p[6], 0));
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
