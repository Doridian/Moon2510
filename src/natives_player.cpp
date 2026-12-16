// The script natives for players. Each gets the player's part in the
// level (Class_00733b90) as its first argument, and reports a call
// without one. __stdcall, as every native is.
#include <windows.h>
#include "player.h"
#include "scripterror.h"

// The natives' names, the original's strings, which their reports give
extern "C" const char DAT_00749aa4[];   // AddMoney
extern "C" const char DAT_00749ab0[];   // SetMoney
extern "C" const char DAT_00749abc[];   // GetMoney
extern "C" const char DAT_00749ac8[];   // GetMoneyCollectedByNow
extern "C" const char DAT_00749ae0[];   // GetMoneySentToBase
extern "C" const char DAT_00749b08[];   // EnableSendingToBase
extern "C" const char DAT_00749b1c[];   // EnableMilitaryUnitsLimit
extern "C" const char DAT_00749b38[];   // SetMilitaryUnitsLimit
extern "C" const char DAT_00749b50[];   // GetMilitaryUnitsLimit
extern "C" const char DAT_00749b70[];   // SetScriptData
extern "C" const char DAT_00749b80[];   // GetScriptData
extern "C" const char DAT_00749e18[];   // GetIFF
extern "C" const char DAT_00749e2c[];   // EnableResearch
extern "C" const char DAT_00749e48[];   // EnableBuilding
extern "C" const char DAT_00749e20[];   // GetNumber
extern "C" const char DAT_00749e6c[];   // GetRace

extern "C" void __stdcall AddMoney(Class_00733b90 *player, int amount)
{
    if (player) {
        player->FUN_004c9220(amount);
        return;
    }
    ReportScriptError_I(DAT_00749aa4, 0, amount);
}

extern "C" void __stdcall SetMoney(Class_00733b90 *player, int amount)
{
    if (player) {
        player->FUN_004c9250(amount);
        return;
    }
    ReportScriptError_I(DAT_00749ab0, 0, amount);
}

extern "C" int __stdcall GetMoney(Class_00733b90 *player)
{
    if (player)
        return player->FUN_004c9280();
    ReportScriptError_V(DAT_00749abc, 0);
    return 0;
}

extern "C" int __stdcall GetMoneyCollectedByNow(Class_00733b90 *player)
{
    if (player)
        return player->field_134;
    ReportScriptError_V(DAT_00749ac8, 0);
    return 0;
}

extern "C" int __stdcall GetMoneySentToBase(Class_00733b90 *player)
{
    if (player)
        return player->field_16c;
    ReportScriptError_V(DAT_00749ae0, 0);
    return 0;
}

extern "C" void __stdcall EnableSendingToBase(Class_00733b90 *player, int enabled)
{
    if (player) {
        player->FUN_004cf960(enabled);
        return;
    }
    ReportScriptError_V(DAT_00749b08, 0);
}

extern "C" void __stdcall EnableMilitaryUnitsLimit(Class_00733b90 *player, int enabled)
{
    if (player) {
        player->field_8->FUN_00473510(enabled);
        return;
    }
    ReportScriptError_V(DAT_00749b1c, 0);
}

extern "C" void __stdcall SetMilitaryUnitsLimit(Class_00733b90 *player, int limit)
{
    if (player) {
        player->field_8->FUN_00473520(limit);
        return;
    }
    ReportScriptError_V(DAT_00749b38, 0);
}

extern "C" int __stdcall GetMilitaryUnitsLimit(Class_00733b90 *player)
{
    if (player)
        return player->field_8->FUN_006320b0();
    ReportScriptError_V(DAT_00749b50, 0);
    return 0;
}

extern "C" int __stdcall GetNumber(Class_00733b90 *player)
{
    if (player)
        return player->field_1c;
    ReportScriptError_V(DAT_00749e20, 0);
    return 0;
}

extern "C" int __stdcall GetRace(Class_00733b90 *player)
{
    if (player)
        return player->field_8->field_2c;
    ReportScriptError_V(DAT_00749e6c, 0);
    return 0;
}

extern "C" int __stdcall GetIFF(Class_00733b90 *player)
{
    if (player)
        return player->field_8->field_30;
    ReportScriptError_V(DAT_00749e18, 0);
    return 0;
}

extern "C" int __stdcall GetScriptData(Class_00733b90 *player, int index)
{
    if (player)
        return player->field_8->field_184[index];
    ReportScriptError_I(DAT_00749b80, 0, index);
    return 0;
}

extern "C" void __stdcall SetScriptData(Class_00733b90 *player, int index, int value)
{
    if (player) {
        player->field_8->field_184[index] = value;
        return;
    }
    ReportScriptError_II(DAT_00749b70, 0, index, value);
}

extern "C" void __stdcall EnableResearch(Class_00733b90 *player, const char *name, int enabled)
{
    if (player) {
        player->FUN_004cf940(name, enabled);
        return;
    }
    ReportScriptError_SI(DAT_00749e2c, 0, name, enabled);
}

extern "C" void __stdcall EnableBuilding(Class_00733b90 *player, const char *name, int enabled)
{
    if (player) {
        player->FUN_004cf920(name, enabled);
        return;
    }
    ReportScriptError_SI(DAT_00749e48, 0, name, enabled);
}

// The methods behind them

void Class_00733b90::FUN_004c9220(int amount)
{
    field_48 += amount;
    field_134 += amount;
    field_13c += amount;
}

void Class_00733b90::FUN_004c9250(int amount)
{
    field_48 = amount;
    field_134 += amount;
    field_13c += amount;
}

void Class_00730a1c::FUN_00473510(int enabled)
{
    field_60 = enabled;
}

void Class_00730a1c::FUN_00473520(int limit)
{
    field_64 = limit;
}

int Class_00730a1c::FUN_006320b0()
{
    return field_64;
}

void Class_00733b90::FUN_004cf920(const char *name, int enabled)
{
    field_8->FUN_004733d0(field_10, name, enabled);
}

void Class_00733b90::FUN_004cf940(const char *name, int enabled)
{
    field_8->FUN_00473380(name, enabled);
}
