// The artefacts (Class_0072bcf8): made at a tile, taken by the unit that
// comes there, and shown to one player or to all.
#include <windows.h>
#include "artefact.h"
#include "player.h"
#include "mesh.h"
#include "stream.h"
#include "serial.h"

extern "C" Class_0073a940 *DAT_00767abc;    // the current level
extern "C" int DAT_0074112c;            // artefactRespawnDivide

// Whether the saved game being read is of this version or later (src/setup.cpp)
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

// An object made of an entry, for a player's part
extern "C" Class_00730aec *__stdcall FUN_00475550(int entry, Class_00733b90 *part, int a);

Class_0072bcf8 *Class_0072bcf8::FUN_004163d0()
{
    FUN_0054faf0();
    set_vftable(this, &vftable);
    field_78 = -1;
    field_7c = -1;
    field_80 = -1;
    field_84 = 0;
    field_86 = 30;
    return this;
}

Class_0072bcf8 *Class_0072bcf8::FUN_00416410(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0054fb40();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072bcf8::FUN_00416440(Class_0073d078 *stream)
{
    int result = FUN_0054fb50(stream);
    if (!result)
        return result;
    read_value(stream, field_78);
    read_value(stream, field_7c);
    if (FUN_00464ae0(0, 10)) {
        read_value(stream, field_80);
        read_value(stream, field_84);
        read_value(stream, field_86);
    } else {
        field_80 = -1;
        field_84 = 0;
        field_86 = 0;
    }
    return 1;
}

int Class_0072bcf8::FUN_004164f0(Class_0073d078 *stream)
{
    int result = FUN_0054fb90(stream);
    if (!result)
        return result;
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_80);
    write_value(stream, field_84);
    write_value(stream, field_86);
    return 1;
}

int Class_0072bcf8::FUN_00416590(int a)
{
    field_3c[0]++;
    if (field_3c[0] == field_14->frames(0))
        field_3c[0] = 0;
    return FUN_0054fdb0(a);
}

// An artefact made at a tile, of the entry with an id
static __forceinline int make_artefact(int id, int x, int y, int layer, int number, int message,
                                       int player)
{
    Class_0072bcf8 *artefact = (Class_0072bcf8 *)FUN_00475550(id, 0, 1);
    if (!artefact)
        return 0;
    artefact->field_78 = number;
    artefact->field_7c = message;
    artefact->field_80 = player;
    if (player != -1 && (player >= 16 || !DAT_00767a6c[player]))
        artefact->field_80 = -1;
    artefact->FUN_0049bd80(x, y, layer, 0, 1);
    release(artefact);
    return 1;
}

// Of the entry with a name: CreateArtefact's
extern "C" int __stdcall FUN_004165d0(const char *name, int x, int y, int layer, int number,
                                      int message, int player)
{
    if (!name)
        return 0;
    int id = DAT_00767ac0.FUN_004ba660(name);
    if (id == -1)
        return 0;
    return make_artefact(id, x, y, layer, number, message, player);
}

// With an id: the level's, for those to come back (0x568470)
extern "C" int __stdcall FUN_00416680(int id, int x, int y, int layer, int number, int message,
                                      int player)
{
    return make_artefact(id, x, y, layer, number, message, player);
}

// Taken, or not after all: its entry's value +0x68 is the ticks until another
// is there; 0 if it stays, -1 if it doesn't come back
__forceinline void Class_0072bcf8::leave(int &taken)
{
    unsigned ticks = field_10[0x68 / 4];
    if (ticks != -1 && DAT_0074112c != -1) {
        if (!ticks) {
            taken = 0;
            return;
        }
        if (DAT_0074112c > 0)
            ticks /= DAT_0074112c;
        DAT_00767abc->FUN_00568470(field_c, field_28.tile_x(), field_28.tile_y(),
                                   field_28.layer(), field_78, field_7c, ticks);
    }
    FUN_00476a20(0);
}

// Its entry's value +0x60, by bit: 0 to 6 give hit points, temperature,
// electronics, shield and ammunition, 5 for the other weapons, and a shield
// (+0x64); 7 money, so much; 8 shows the player a layer; 15 tells the
// mission's script, which says whether it's taken
__forceinline int Class_0072bcf8::take(Class_0072b6fc *unit)
{
    int taken = 0;
    if (field_10[0x60 / 4] & 0x8000) {
        if (DAT_00767abc->field_20) {
            int player = unit->FUN_00477690()->field_1c;
            Class_0073ac24 *mission = DAT_00767abc->field_20;
            taken = mission->FUN_005b54f0(field_78, player);
            if (taken) {
                if (field_7c == 1)
                    unit->FUN_004107b0(0x13, 1);
                else if (field_7c == 2)
                    unit->FUN_004107b0(0x14, 1);
            }
        }
    } else {
        if (field_10[0x60 / 4] & 1)
            taken = unit->FUN_004152f0();
        if (field_10[0x60 / 4] & 2)
            taken |= unit->FUN_00415310();
        if (field_10[0x60 / 4] & 4)
            taken |= unit->FUN_00415340();
        if (field_10[0x60 / 4] & 8)
            taken |= unit->FUN_00415370();
        if (field_10[0x60 / 4] & 0x10)
            taken |= unit->FUN_004154f0();
        if (field_10[0x60 / 4] & 0x20)
            taken |= unit->FUN_00415640();
        if (field_10[0x60 / 4] & 0x40)
            taken |= unit->FUN_00415750(field_10[0x64 / 4]);
        if (field_10[0x60 / 4] & 0x80) {
            unit->FUN_00477690()->FUN_004c9090(field_10[0x64 / 4], 2);
            taken = 1;
        }
        if (field_10[0x60 / 4] & 0x100) {
            int layer = field_10[0x64 / 4];
            Class_00733b90 *part = unit->FUN_00477690();
            part->field_8->FUN_0046fbc0(part->field_c, layer);
            taken = 1;
        }
        if (taken)
            unit->FUN_004107d0(0x12, &field_28, 0);
    }
    if (taken)
        leave(taken);
    return !taken;
}

int Class_0072bcf8::FUN_00416710(Class_0072b6fc *unit)
{
    if (!unit || (unit->FUN_00404110() & 0x101) != 0x101)
        return 1;
    return take(unit);
}

void Class_0072bcf8::FUN_00416930(int a)
{
    if (field_80 == -1)
        return;
    if (field_86 && !a) {
        field_86--;
        return;
    }
    if (field_80 < 16 && DAT_00767a6c[field_80]) {
        field_86 = 30;
        if ((field_84 & DAT_0078b094) && !(field_60 & DAT_0078b094))
        {
            FUN_00547ac0_s318(0);
            field_84 = field_60;
            field_60 = DAT_00767a6c[field_80]->field_42;
        } else {
            field_84 = field_60;
            field_60 = DAT_00767a6c[field_80]->field_42;
        }
    }
}

int Class_0072bcf8::FUN_004169e0(WORD players)
{
    if (field_80 != -1)
        return (field_84 | field_60) & players;
    return field_60 & players;
}

int Class_0072bcf8::FUN_00416a30(WORD players)
{
    return (WORD)(field_60 & players) == players;
}

WORD Class_0072bcf8::FUN_00416a50()
{
    if (field_80 != -1)
        return field_84 | field_60;
    return field_60;
}

// The players it's shown to are told, if it's for all
void Class_0072bcf8::FUN_00416a70(WORD players)
{
    if (field_80 != -1) {
        if ((DAT_0078b094 & players) && !(field_84 & players)) {
            field_60 |= players;
            FUN_00547ac0_s318(1);
        } else
            field_60 |= players;
        return;
    }
    if (DAT_0078b094 & players) {
        field_60 |= players;
        FUN_00547ac0_s318(1);
    } else
        field_60 |= players;
    int level = level_index(DAT_00767abc);
    for (int i = 0; i < 16; i++)
        if ((players & 1 << i) && DAT_00767a6c[i]
            && DAT_00767a6c[i]->FUN_0046ded0(level)) {
            Class_00730a1c *player = DAT_00767a6c[i];
            player->FUN_0046ded0(level)->FUN_004cb510(0x11, &field_28, 0);
        }
}
