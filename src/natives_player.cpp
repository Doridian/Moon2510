// The script natives for players. Each gets the player's part in the
// level (Class_00733b90) as its first argument, and reports a call
// without one. __stdcall, as every native is.
#include <windows.h>
#include "player.h"
#include "unit.h"
#include "command.h"
#include "scripterror.h"
#include "array.h"
#include "game.h"
#include "levels.h"
#include "mission.h"
#include "script.h"
#include "ai.h"
#include "port.h"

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
extern "C" const char DAT_00749c18[];   // GetStartingPointX
extern "C" const char DAT_00749c2c[];   // GetStartingPointY
extern "C" const char DAT_00749e74[];   // ChooseEnemy
extern "C" const char DAT_00749b68[];   // SetAlly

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
        return player->field_134.field_0[0];
    ReportScriptError_V(DAT_00749ac8, 0);
    return 0;
}

extern "C" int __stdcall GetMoneySentToBase(Class_00733b90 *player)
{
    if (player)
        return player->field_134.field_0[14];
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

extern "C" const char DAT_00749dc0[];   // SetName
extern "C" const char DAT_00749dc8[];   // GetName

// The string table's copy of a text (DAT_00a66d2c: added if it isn't there)

extern "C" void __stdcall SetName(Class_00733b90 *player, const char *name)
{
    if (player && name) {
        Class_00730a1c *whole = player->field_8;
        if (whole)
            whole->FUN_0046ddc0(FUN_006eda90(name));
        return;
    }
    ReportScriptError_S(DAT_00749dc0, player, name);
}

extern "C" const WCHAR *__stdcall GetName(Class_00733b90 *player)
{
    if (player) {
        if (player->field_8)
            return player->field_8->FUN_0046de30();
    } else {
        ReportScriptError_V(DAT_00749dc8, 0);
    }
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
        return player->field_8->field_19c[index];
    ReportScriptError_I(DAT_00749b80, 0, index);
    return 0;
}

extern "C" void __stdcall SetScriptData(Class_00733b90 *player, int index, int value)
{
    if (player) {
        player->field_8->field_19c[index] = value;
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

// -1 if the player's starting point isn't set
extern "C" int __stdcall GetStartingPointX(Class_00733b90 *player)
{
    if (player) {
        Class_0073a940 *level = player->FUN_004c82b0();
        if (level) {
            int n = player->field_1c;
            int x = !(level->field_48.field_24[n].field_4 & 1) ? -1 : level->field_48.field_24[n].field_0;
            if (x >= 0)
                x += level->field_8.left;
            return x;
        }
        return 0;
    }
    ReportScriptError_V(DAT_00749c18, 0);
    return 0;
}

extern "C" int __stdcall GetStartingPointY(Class_00733b90 *player)
{
    if (player) {
        Class_0073a940 *level = player->FUN_004c82b0();
        if (level) {
            int n = player->field_1c;
            int y = !(level->field_48.field_24[n].field_4 & 1) ? -1 : level->field_48.field_24[n].field_1;
            if (y >= 0)
                y += level->field_8.top;
            return y;
        }
        return 0;
    }
    ReportScriptError_V(DAT_00749c2c, 0);
    return 0;
}

extern "C" void __stdcall ChooseEnemy(Class_00733b90 *player, Class_00733b90 *enemy)
{
    if (player && enemy && player != enemy) {
        int number = enemy->field_1c;
        if (DAT_00767a6c[number])
            player->FUN_004c8ff0()->field_ec = number;
        return;
    }
    // the message prints the enemy as a 32-bit word, as the original does
    ReportScriptError_X(DAT_00749e74, player, SHOWN_ADDRESS(enemy));
}

// The player's command of this type about the other player, carried out
// at once (FUN_004c96e0)
static inline void diplomacy(WORD type, Class_00733b90 *player, Class_00733b90 *other)
{
    Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
    command = command ? command->FUN_00455b50(type) : 0;
    command->field_10[0] = (BYTE)number_of(player);
    command->field_10[1] = (BYTE)number_of(other);
    player->FUN_004c96e0(command);
    command->give_up();
}

extern "C" void __stdcall SetEnemy(Class_00733b90 *player, Class_00733b90 *enemy)
{
    if (player && enemy) {
        diplomacy(0x159, player, enemy);
        return;
    }
    ReportScriptError_X(DAT_00749a8c, player, SHOWN_ADDRESS(enemy));
}

extern "C" void __stdcall SetAlly(Class_00733b90 *player, Class_00733b90 *ally)
{
    if (player && ally) {
        diplomacy(0x15b, player, ally);
        return;
    }
    ReportScriptError_X(DAT_00749b68, player, SHOWN_ADDRESS(ally));
}

extern "C" void __stdcall SetNeutral(Class_00733b90 *player, Class_00733b90 *other)
{
    if (player && other) {
        diplomacy(0x15a, player, other);
        return;
    }
    ReportScriptError_X(DAT_00749a98, player, SHOWN_ADDRESS(other));
}

extern "C" void __stdcall AIEnableFeatures(Class_00733b90 *player, unsigned features, int enable)
{
    if (player && DAT_00749874) {
        if (enable) {
            player->FUN_004c8ff0()->field_1c4 |= features & 0xfffffff2;
            return;
        }
        player->FUN_004c8ff0()->field_1c4 &= ~(features & 0xfffffff2);
        return;
    }
    ReportScriptError_I(DAT_007498a8, player, features);
}

// The methods behind them

void Class_00733b90::FUN_004c9220(int amount)
{
    field_48 += amount;
    field_134.field_0[0] += amount;
    field_134.field_0[2] += amount;
}

void Class_00733b90::FUN_004c9250(int amount)
{
    field_48 = amount;
    field_134.field_0[0] += amount;
    field_134.field_0[2] += amount;
}

void Class_00730a1c::FUN_00473510(int enabled)
{
    field_64 = enabled;
}

void Class_00730a1c::FUN_00473520(int limit)
{
    field_68 = limit;
}

int Class_00730a1c::LS_0054c0a0()
{
    return field_64;
}

int Class_00730a1c::FUN_006320b0()
{
    return field_68;
}

void Class_00733b90::FUN_004cf920(const char *name, int enabled)
{
    field_8->FUN_004733d0(field_10, name, enabled);
}

void Class_00733b90::FUN_004cf940(const char *name, int enabled)
{
    field_8->FUN_00473380(name, enabled);
}

Class_0073a940 *Class_00733b90::FUN_004c82b0()
{
    return field_c;
}

Class_0073ab3c *Class_00733b90::FUN_004c8ff0()
{
    return field_12c;
}

extern "C" const char DAT_00749af4[];   // GetMoneySentToOrbit

extern "C" int __stdcall GetMoneySentToOrbit_440(Class_00733b90 *player)
{
    if (player)
        return player->field_8->field_88;
    ReportScriptError_V(DAT_00749af4, 0);
    return 0;
}

extern "C" void __stdcall FUN_0058db20(Class_00733b90 *player, int a)
{
    if (player)
        player->field_130 = a;
}

extern "C" void __stdcall FUN_0058d2b0(Class_00733b90 *player, int a)
{
    if (player && a >= 0 && a < 32)
        player->FUN_004c8ff0()->field_140 = a;
}

extern "C" int __stdcall FUN_0058e180(Class_00733b90 *player)
{
    if (player)
        return player->FUN_004c8ff0()->field_1c4 & 1;
    return 0;
}

extern "C" const char DAT_00749d54[];   // IsPointLocated

// Whether the point (in tiles, in layer 0 or 1) is in the level and not
// marked with the player's bit
extern "C" int __stdcall IsPointLocated_450(Class_00733b90 *player, int x, int y, int layer)
{
    if (player && (layer == 0 || layer == 1)) {
        RECT *edges = &player->FUN_004c82b0()->field_8;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt))
            return (DAT_00767f70[layer][y / 4][x / 4] & player->field_8->field_30) == 0;
    }
    ReportScriptError_III(DAT_00749d54, player, x, y, layer);
    return 0;
}

extern "C" const char DAT_00749b90[];   // GetScriptUnit

extern "C" Class_0073d150 *__stdcall GetScriptUnit_467(Class_00733b90 *player, int number)
{
    if (player) {
        Class_00730a1c *owner = player->field_8;
        return owner->FUN_004735b0(number);
    }
    ReportScriptError_I(DAT_00749b90, 0, number);
    return 0;
}

extern "C" void __stdcall FUN_005725c0(int a, int b, int c, int d, int e, int f, int level);

// The player's level's index, the level asked for each time round
static inline int level_index_of(Class_00733b90 *player)
{
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == player->FUN_004c82b0())
            return i;
    return -1;
}

// Only for the part 0x47e0a0 gives: its arguments and its level's index to
// 0x5725c0
extern "C" void __stdcall FUN_005884b0(Class_00733b90 *player, int a, int b, int c, int d, int e,
                                       int f)
{
    if (player == DAT_00767a68->FUN_0047e0a0())
        FUN_005725c0(a, b, c, d, e, f, level_index_of(player));
}

// The player's AI's arrays at +0x14c and +0x188, with an index below 32, to
// the AI's 0x579230 (which acts only while its player's +0x48 is 2)
extern "C" void __stdcall FUN_0058d340(Class_00733b90 *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->FUN_004c8ff0()->FUN_00579230(&player->FUN_004c8ff0()->field_14c, index);
}

extern "C" void __stdcall FUN_0058d400(Class_00733b90 *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->FUN_004c8ff0()->FUN_00579230(&player->FUN_004c8ff0()->field_188, index);
}

extern "C" const char DAT_00749d80[];   // Defeat
extern "C" const char DAT_00749d88[];   // the key of the text Defeat shows its own player
extern "C" int DAT_00745420;            // 2: Defeat shows its text with 0x699970
extern "C" void __stdcall FUN_006958c0(int a);
extern "C" void __stdcall FUN_00699970(const WCHAR *text);
extern "C" void __stdcall FUN_00657b80(const WCHAR *text);
extern "C" class Class_0073b1bc *__stdcall FUN_006279d0(
    const WCHAR *text, unsigned kind,
    int (__stdcall *procedure)(Class_0073b1bc *window, unsigned message, int id, int param),
    int *out, class Class_0073c898 *look, Class_0073c898 *text_look, int slides);

// The player defeated, once (the AI's bit 0 at +0x1c4): for the part the
// game object gives, its mission's +0x78 cleared and a text shown; for the
// others, a text with the player's name
extern "C" void __stdcall Defeat(Class_00733b90 *player)
{
    if (player && (player->FUN_004c8ff0()->field_1c4 & 1)) {
        player->FUN_004c8ff0()->field_1c4 &= ~1;
        if (DAT_00767a68->FUN_0047e0a0() == player) {
            player->FUN_004c82b0()->field_20->field_78 = 0;
            LSType_00715ff0 text;
            text.init();
            look_up_text(&text, DAT_00749d88);
            if (player->FUN_004c8ff0()->field_1c8 & 0x80000000) {
                player->FUN_004c8ff0()->field_1c8 &= 0x7fffffff;
                FUN_006958c0(0);
            }
            if (DAT_00745420 == 2)
                FUN_00699970(text.field_0->field_c);
            else
                FUN_00657b80(text.field_0->field_c);
            text.release();
        } else {
            Class_00730a1c *owner = player->field_8;
            if (owner && !DAT_00767a68->field_334) {
                LSType_00715ff0 text;
                text.init();
                FUN_006fead0(&text, DAT_00749d64, owner->FUN_0046de30(), LAST_TEXT);
                FUN_006279d0(text.field_0->field_c, 0, 0, 0, 0, 0, 1);
                text.release();
            }
        }
    } else
        ReportScriptError_V(DAT_00749d80, player);
}

extern "C" const char LSDAT_00763d7c[];  // the suffix of the AI's scripts

// The player's AI given a script, by its name, to run
extern "C" void __stdcall SetAIScript(Class_00733b90 *player, const char *name)
{
    if (player && name) {
        Class_0073ab3c *ai = player->FUN_004c8ff0();
        Type_006fe590 path;
        path.init();
        path.assign(DAT_007498c8);
        path.append(name);
        path.append(LSDAT_00763d7c);
        Class_0073ceec *script = FUN_006cf060(path.field_0->field_c);
        Type_006ce670_0 owner;
        owner.player = ai->field_44;
        ai->field_2c8 = FUN_006ce670(script, owner);
        FUN_006ce4f0(ai->field_2c8);
        if (script)
            script->FUN_006cef40();
        path.release();
    }
}

// The other four of the AI's arrays, as 0x58d340's
extern "C" void __stdcall FUN_0058d380(Class_00733b90 *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->FUN_004c8ff0()->FUN_00579230(&player->FUN_004c8ff0()->field_174, index);
}

extern "C" void __stdcall FUN_0058d3c0(Class_00733b90 *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->FUN_004c8ff0()->FUN_00579230(&player->FUN_004c8ff0()->field_160, index);
}

extern "C" void __stdcall FUN_0058d440(Class_00733b90 *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->FUN_004c8ff0()->FUN_00579230(&player->FUN_004c8ff0()->field_1b0, index);
}

extern "C" void __stdcall FUN_0058d480(Class_00733b90 *player, int index)
{
    if (player && index >= 0 && index < 32)
        player->FUN_004c8ff0()->FUN_00579230(&player->FUN_004c8ff0()->field_19c, index);
}

// The AI's +0x2a4, when above 200
extern "C" void __stdcall FUN_0058dfc0(Class_00733b90 *player, int value)
{
    if (player && value > 200)
        player->FUN_004c8ff0()->field_2a4 = value;
}

extern "C" const char DAT_00749da0[];   // Victory
extern "C" const char DAT_00749da8[];   // the key of the text Victory shows

// The player's victory, for the part the game object gives: its mission's
// +0x78 set and a text shown, the music for a victory shared or alone (the AI's bit 0 at +0x1c4 is only tested)
extern "C" void __stdcall Victory(Class_00733b90 *player)
{
    if (player && (player->FUN_004c8ff0()->field_1c4 & 1)) {
        if (DAT_00767a68->FUN_0047e0a0() == player) {
            player->FUN_004c82b0()->field_20->field_78 = 1;
            LSType_00715ff0 text;
            text.init();
            look_up_text(&text, DAT_00749da8);
            if (player->FUN_004c8ff0()->field_1c8 & 0x80000000) {
                player->FUN_004c8ff0()->field_1c8 &= 0x7fffffff;
                int another = 0;
                for (int i = 0; i < 16; i++)
                    if (DAT_00767a6c[i]
                        && DAT_00767a6c[i]->FUN_0046ded0(player->FUN_004c82c0())
                        && DAT_00767a6c[i]->FUN_0046ded0(player->FUN_004c82c0())->field_8->field_4c != 2
                        && !(DAT_00767a6c[i]->FUN_0046ded0(player->FUN_004c82c0())->FUN_004c8ff0()->field_1c4 & 1))
                        another = 1;
                FUN_006958c0(another ? 1 : 2);
            }
            if (DAT_00745420 == 2)
                FUN_00699970(text.field_0->field_c);
            else
                FUN_00657b80(text.field_0->field_c);
            text.release();
        }
    } else
        ReportScriptError_V(DAT_00749da0, player);
}

extern "C" void __stdcall FUN_005727c0(int a, int b, int c, int d, int e, int f, int level, int g,
                                       int h);

// As 0x5884b0, with eight arguments, to 0x5727c0
extern "C" void __stdcall FUN_00588510(Class_00733b90 *player, int a, int b, int c, int d, int e,
                                       int f, int g, int h)
{
    if (player == DAT_00767a68->FUN_0047e0a0())
        FUN_005727c0(a, b, c, d, e, f, level_index_of(player), g, h);
}

// An object made from its names (0x588800), or 0
extern "C" Class_0073d150 *__stdcall FUN_00588800(Class_00733b90 *player, const char *a,
                                                  const char *b, const char *c, const char *d,
                                                  const char *e, const char *f, int g);

// An object made from its names and put on the map for the player's AI;
// returned if that worked and its bit 2 at +4 is set, else 0
extern "C" Class_0073d150 *__stdcall FUN_00588630(Class_00733b90 *player, int x, int y, int a,
                                                  const char *s1, const char *s2,
                                                  const char *s3, const char *s4,
                                                  const char *s5, const char *s6, int g)
{
    Class_0073d150 *object = FUN_00588800(player, s1, s2, s3, s4, s5, s6, g);
    if (!object)
        return 0;
    object->field_8++;
    release(object);
    int b, c;
    if (!player->FUN_004c8ff0()->FUN_00583620(object, a, x, y, &b, &c)
        && !player->FUN_004c8ff0()->FUN_00583620(object, a, x, y, &b, &c)) {
        release(object);
        return 0;
    }
    if (object->field_4 & 4) {
        release(object);
        return object;
    }
    release(object);
    return 0;
}

extern "C" Class_0073d150 *__stdcall FUN_005885f0(Class_00733b90 *player, int x, int y, int a,
                                                  const char *s1, const char *s2,
                                                  const char *s3, const char *s4,
                                                  const char *s5, const char *s6)
{
    return FUN_00588630(player, x, y, a, s1, s2, s3, s4, s5, s6, -1);
}

extern "C" void __stdcall FUN_0058d2e0(Class_00733b90 *player, int a)
{
    if (player && a >= 0 && a < 32)
        player->FUN_004c8ff0()->field_144 = a;
}

extern "C" void __stdcall FUN_0058d310(Class_00733b90 *player, int a)
{
    if (player && a >= 0 && a < 32)
        player->FUN_004c8ff0()->field_148 = a;
}

// The other player's bit among this part's
extern "C" int __stdcall IsAlly(Class_00733b90 *player, Class_00733b90 *other)
{
    if (player && other)
        return other->field_8->field_30 & player->field_20;
    return 0;
}

extern "C" void __stdcall FUN_0058e230(Class_00733b90 *player, int a)
{
    if (player && player->field_8)
        player->field_8->field_28c = a;
}

extern "C" void __stdcall FUN_0058e280(Class_00733b90 *player, int a)
{
    if (player && player->field_8)
        player->field_8->field_290 = a;
}

extern "C" int __stdcall GetMoneySentToOrbit_1003(Class_00733b90 *player)
{
    if (player)
        return player->field_8->FUN_004739b0();
    ReportScriptError_V(DAT_00749af4, 0);
    return 0;
}

extern "C" int __cdecl FUN_005370a0()
{
    return player_count();
}

extern "C" Class_00730a1c *__stdcall FUN_005370f0(int number)
{
    return DAT_00767a6c[number];
}

// Registered without the script's object: the highest player number taken
extern "C" int __stdcall GetHighestPlayerNumber()
{
    return FUN_005370a0() - 1;
}

// Whether there's a player of this number
extern "C" int __stdcall IsPlayer(int number)
{
    if (number >= 0 && number < 16)
        return FUN_005370f0(number) != 0;
    return 0;
}

// The player of this number to 0x4695b0 for the level, if both are there;
// else the first player, for level 1
extern "C" void __stdcall FUN_00572340(int number, int level)
{
    if (DAT_00767aac[level] && number < player_count() && DAT_00767a6c[number]) {
        FUN_004695b0(DAT_00767a6c[number], level);
        return;
    }
    FUN_004695b0(DAT_00767a6c[0], 1);
}

extern "C" const char DAT_00749e3c[];   // AddResearch

extern "C" void __stdcall AddResearch(Class_00733b90 *player, const char *name)
{
    if (player) {
        int index = DAT_00767ac0.FUN_004ba6b0(name);
        if (index != -1) {
            player->field_8->FUN_0046e170(index);
            if (player->field_8->field_4c == 2)
                player->field_8->FUN_0046def0()->FUN_00576e90();
        }
    } else
        ReportScriptError_S(DAT_00749e3c, 0, name);
}

extern "C" void __stdcall FUN_0058db40(Class_00733b90 *player, Class_00733b90 *other)
{
    if (player && other) {
        player->field_8->FUN_0046f960(other->field_8);
        if (player->field_8->field_4c == 2)
            player->field_8->FUN_0046def0()->FUN_00576e90();
    }
}

extern "C" const char DAT_00749bf8[];   // AIEnable
extern "C" const char DAT_00749c04[];   // AIEnableFeatures2

// The AI's bit 20 at +0x1c4
extern "C" void __stdcall AIEnable(Class_00733b90 *player, int enable)
{
    if (player && DAT_00749874) {
        if (enable) {
            player->FUN_004c8ff0()->field_1c4 |= 0x100000;
            return;
        }
        player->FUN_004c8ff0()->field_1c4 &= ~0x100000;
        return;
    }
    ReportScriptError_I(DAT_00749bf8, player, enable);
}

// As AIEnableFeatures, for the AI's +0x1c8 (bits 1 to 30)
extern "C" void __stdcall AIEnableFeatures2(Class_00733b90 *player, unsigned features, int enable)
{
    if (player && DAT_00749874) {
        if (enable) {
            player->FUN_004c8ff0()->field_1c8 |= features & 0x7ffffffe;
            return;
        }
        player->FUN_004c8ff0()->field_1c8 &= ~(features & 0xfffffffe);
        return;
    }
    ReportScriptError_I(DAT_00749c04, player, features);
}

extern "C" const char DAT_00749e58[];   // CreateDefaultUnit
extern "C" const char DAT_007498dc[];   // the names CreateDefaultUnit makes from, by race
extern "C" const char DAT_007498e4[];
extern "C" const char DAT_007498ec[];
extern "C" const char DAT_007498f4[];

// An object of the player's race made at a point (0x588630)
extern "C" void __stdcall CreateDefaultUnit(Class_00733b90 *player, int x, int y, int a)
{
    if (player) {
        switch (player->field_8->field_2c) {
        case 1:
            FUN_00588630(player, x, y, a, 0, DAT_007498ec, 0, 0, 0, 0, -1);
            break;
        case 2:
            FUN_00588630(player, x, y, a, 0, DAT_007498f4, 0, 0, 0, 0, -1);
            break;
        case 3:
            FUN_00588630(player, x, y, a, 0, DAT_007498dc, DAT_007498e4, 0, 0, 0, -1);
            break;
        }
    } else
        ReportScriptError_III(DAT_00749e58, 0, x, y, a);
}

extern "C" int __stdcall FUN_0058dff0(Class_00733b90 *player)
{
    if (player)
        return player->FUN_004c8ff0()->field_2a4;
    return 0;
}

extern "C" void __stdcall FUN_0058d980(Class_00733b90 *player, int value)
{
    if (player)
        player->FUN_004c8ff0()->field_2b0.add(value);
}

extern "C" void __stdcall FUN_0058dad0(Class_00733b90 *player)
{
    if (player)
        player->FUN_004c8ff0()->field_2b0.set_size(0);
}

// A point of the AI's, by its index: the array grown to it first
#define SET_POINT_NATIVE(name, string, array)                                           \
    extern "C" const char string[];                                                     \
    extern "C" void __stdcall name(Class_00733b90 *player, int index, int x, int y, int z)    \
    {                                                                                   \
        if (player) {                                                                   \
            if (player->FUN_004c8ff0()->array.field_8 < index + 1)                      \
                player->FUN_004c8ff0()->array.set_size(index + 1);                      \
            player->FUN_004c8ff0()->array.field_4[index].field_0 = x;                   \
            player->FUN_004c8ff0()->array.field_4[index].field_2 = y;                   \
            player->FUN_004c8ff0()->array.field_4[index].field_4 = z;                   \
        } else                                                                          \
            ReportScriptError_V(string, 0);                                             \
    }

SET_POINT_NATIVE(SetPointToAssemble, DAT_00749dd0, field_f0)
SET_POINT_NATIVE(SetPointToGuard, DAT_00749de4, field_104)
SET_POINT_NATIVE(SetPointToQuarter, DAT_00749df4, field_118)
SET_POINT_NATIVE(SetPointToAvoid, DAT_00749e08, field_12c)

extern "C" void __stdcall FUN_0058d8f0(Class_00733b90 *player)
{
    if (player)
        player->FUN_004c8ff0()->field_20c.remove_all();
}

extern "C" void __stdcall GetScriptUnit_468(Class_00733b90 *player, int number, Class_0073d150 *object)
{
    if (player) {
        player->field_8->LS_00475090(number, object, 0);
        return;
    }
    ReportScriptError_I(DAT_00749b90, 0, number);
}

extern "C" const char DAT_00749ba0[];   // GiveAllUnitsTo
extern "C" const char DAT_00749bb0[];   // GiveAllBuildingsTo
extern "C" const char DAT_00749bc4[];   // GiveTo

// These two overloads only report a missing player
extern "C" void __stdcall GiveAllUnitsTo_465(Class_00733b90 *player, Class_00733b90 *other, int a,
                                             int b, int c)
{
    if (!player || !other)
        ReportScriptError_X2(DAT_00749ba0, player, SHOWN_ADDRESS(other), a, b, c);
}

extern "C" void __stdcall GiveAllBuildingsTo_463(Class_00733b90 *player, Class_00733b90 *other,
                                                 int a, int b, int c)
{
    if (!player || !other)
        ReportScriptError_X2(DAT_00749bb0, player, SHOWN_ADDRESS(other), a, b, c);
}

// A unit to the other player (slot 360, ChangePlayer's)
extern "C" void __stdcall GiveTo(Class_00733b90 *player, Class_00733b90 *other, Class_0072b6fc *unit)
{
    if (player && other && unit && (unit->FUN_00404110() & 0x101) == 0x101) {
        unit->ChangePlayer(other, 1);
        return;
    }
    ReportScriptError_XX(DAT_00749bc4, player, SHOWN_ADDRESS(other), SHOWN_ADDRESS(unit));
}

// As IsPointLocated_450, in layer 0
extern "C" int __stdcall IsPointLocated_449(Class_00733b90 *player, int x, int y)
{
    if (player) {
        RECT *edges = &player->FUN_004c82b0()->field_8;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt))
            return (DAT_00767f70[0][y / 4][x / 4] & player->field_8->field_30) == 0;
    }
    ReportScriptError_III(DAT_00749d54, player, x, y, 0);
    return 0;
}

// A command to each unit with a list in one of the AI's arrays that has
// units in its list (slot 346), as Attack and RussianAttack have it inline
static inline void give_to_groups(Class_00733c60 &groups, Class_0072dd94 *command)
{
    for (int i = 0; i < groups.field_8; i++)
        if (groups.field_4[i]->field_114.field_8)
            groups.field_4[i]->FUN_005463a0_s346(command);
}

extern "C" const char DAT_0074a510[];   // Attack

// The AI's groups sent to a point (a move, type 7)
extern "C" void __stdcall Attack_422(Class_00733b90 *player, int x, int y, int layer)
{
    if (player) {
        RECT *edges = &player->FUN_004c82b0()->field_8;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt) && (layer == 0 || layer == 1)) {
            Class_0073ab3c *ai = player->FUN_004c8ff0();
            Class_0072dd94 *command = make_command(7);
            command->field_10[0] = (BYTE)x;
            command->field_10[1] = (BYTE)y;
            command->field_10[2] = (BYTE)layer;
            give_to_groups(ai->field_14c, command);
            give_to_groups(ai->field_160, command);
            give_to_groups(ai->field_174, command);
            release(command);
            return;
        }
    }
    ReportScriptError_III(DAT_0074a510, player, x, y, layer);
}

// The AI's groups sent to attack an object (type 8)
extern "C" void __stdcall Attack_421(Class_00733b90 *player, Class_0073d150 *target)
{
    if (player && target) {
        Class_0073ab3c *ai = player->FUN_004c8ff0();
        Class_0072dd94 *command = make_command(8);
        command->field_10[0] = 0;
        command->field_10[1] = 0;
        command->field_10[2] = 0;
        hold(command->field_24, target);
        give_to_groups(ai->field_14c, command);
        give_to_groups(ai->field_160, command);
        give_to_groups(ai->field_174, command);
        release(command);
        return;
    }
    ReportScriptError_X(DAT_0074a510, player, SHOWN_ADDRESS(target));
}

extern "C" const char DAT_0074a518[];   // RussianAttack

// As Attack_422, to all six of the AI's arrays
extern "C" void __stdcall RussianAttack_423(Class_00733b90 *player, int x, int y, int layer)
{
    if (player) {
        RECT *edges = &player->FUN_004c82b0()->field_8;
        POINT pt;
        pt.x = x;
        pt.y = y;
        if (PtInRect(edges, pt) && (layer == 0 || layer == 1)) {
            Class_0073ab3c *ai = player->FUN_004c8ff0();
            Class_0072dd94 *command = make_command(7);
            command->field_10[0] = (BYTE)x;
            command->field_10[1] = (BYTE)y;
            command->field_10[2] = (BYTE)layer;
            give_to_groups(ai->field_14c, command);
            give_to_groups(ai->field_160, command);
            give_to_groups(ai->field_174, command);
            give_to_groups(ai->field_188, command);
            give_to_groups(ai->field_19c, command);
            give_to_groups(ai->field_1b0, command);
            release(command);
            return;
        }
    }
    ReportScriptError_III(DAT_0074a518, player, x, y, layer);
}

// As Attack_421, to all six
extern "C" void __stdcall RussianAttack_420(Class_00733b90 *player, Class_0073d150 *target)
{
    if (player && target) {
        Class_0073ab3c *ai = player->FUN_004c8ff0();
        Class_0072dd94 *command = make_command(8);
        command->field_10[0] = 0;
        command->field_10[1] = 0;
        command->field_10[2] = 0;
        hold(command->field_24, target);
        give_to_groups(ai->field_14c, command);
        give_to_groups(ai->field_160, command);
        give_to_groups(ai->field_174, command);
        give_to_groups(ai->field_188, command);
        give_to_groups(ai->field_19c, command);
        give_to_groups(ai->field_1b0, command);
        release(command);
        return;
    }
    ReportScriptError_X(DAT_0074a518, player, SHOWN_ADDRESS(target));
}

// An object made from its names (0x588800) put at a point through its slot
// 13; returned if its bit 2 at +4 is then set, else 0. As 0x588630, it's an
// equivalent for the reference taken and given back at once.
extern "C" Class_0073d150 *__stdcall FUN_00588740(Class_00733b90 *player, int x, int y, int a,
                                                  const char *s1, const char *s2,
                                                  const char *s3, const char *s4,
                                                  const char *s5, const char *s6)
{
    Class_00730aec *object =
        static_cast<Class_00730aec *>(FUN_00588800(player, s1, s2, s3, s4, s5, s6, -1));
    if (!object)
        return 0;
    object->field_8++;
    release(object);
    object->FUN_0049bd80(x, y, a, 0, 1);
    if (object->field_4 & 4) {
        release(object);
        return object;
    }
    release(object);
    return 0;
}

extern "C" int __stdcall FUN_0058e250(Class_00733b90 *player)
{
    if (player && player->field_8)
        return player->field_8->field_28c;
    return 0;
}

extern "C" int __stdcall FUN_0058e2a0(Class_00733b90 *player)
{
    if (player && player->field_8)
        return player->field_8->field_290;
    return 0;
}

// The first player whose +0x48 is 1: its +0x84, or 0
extern "C" int __stdcall FUN_00572a60()
{
    for (int i = 0; i < 16; i++) {
        Class_00730a1c *player = DAT_00767a6c[i];
        if (player && player->field_4c == 1)
            return player->field_88;
    }
    return 0;
}

// The other player's bit in this one's +0x42 or +0x44
extern "C" int __stdcall IsNeutral(Class_00733b90 *player, Class_00733b90 *other)
{
    if (player && other)
        return player->field_8->field_46 & other->field_8->field_30;
    return 0;
}

extern "C" int __stdcall IsEnemy(Class_00733b90 *player, Class_00733b90 *other)
{
    if (player && other)
        return player->field_8->field_48 & other->field_8->field_30;
    return 0;
}

// The AI's chosen player's part in the same level, if its AI has feature
// bit 0; else 0
extern "C" Class_00733b90 *__stdcall FUN_0058e1b0(Class_00733b90 *player)
{
    if (player) {
        Class_0073ab3c *ai = player->FUN_004c8ff0();
        if (ai->field_ec >= 0) {
            Class_0073a940 *level = player->FUN_004c82b0();
            Class_00730a1c *chosen = DAT_00767a6c[ai->field_ec];
            if (chosen) {
                int index;
                for (index = 0; index < 4; index++)
                    if (DAT_00767aac[index] == level)
                        goto found;
                index = -1;
            found:
                Class_00733b90 *part = chosen->FUN_0046ded0(index);
                if (part && part->FUN_004c8ff0()->field_1c4 & 1)
                    return part;
            }
        }
    }
    return 0;
}

// An object added to the AI's array at +0x20c, held
extern "C" void __stdcall FUN_0058d690(Class_00733b90 *player, Class_0073d150 *object)
{
    if (player && object) {
        Class_0073ab50 *objects = &player->FUN_004c8ff0()->field_20c;
        int index = objects->field_8;
        objects->set_size(index + 1);
        hold(objects->field_4[index], object);
    }
}

// --- Lost Souls' own --------------------------------------------------------

// GetScriptUnit_468 with the player's part's last argument given
extern "C" void __stdcall LS_00588e40(Class_00733b90 *player, int number, Class_0073d150 *object,
                                      int a)
{
    if (player) {
        player->field_8->LS_00475090(number, object, a);
        return;
    }
    ReportScriptError_I(DAT_00749b90, 0, number);
}

extern "C" const char LSDAT_007689b8[]; // GetSideColor
extern "C" const char LSDAT_007689c8[]; // SetSideColor
extern "C" const char LSDAT_00768a04[]; // EnableCommand
extern "C" const char LSDAT_00768a14[]; // IsCommandEnabled
extern "C" const char LSDAT_00768a28[]; // IsCommandDisabled
extern "C" const char LSDAT_00768a3c[]; // SetBuildingTypeRecyclePercent
extern "C" const char LSDAT_00768a5c[]; // GetBuildingTypeRecyclePercent
extern "C" const char LSDAT_00768a7c[]; // SetDefaultUnitsRecyclePercent
extern "C" const char LSDAT_00768a9c[]; // GetDefaultUnitsRecyclePercent
extern "C" const char LSDAT_00768aec[]; // AddUnitToSpecialTab

extern "C" int __stdcall GetSideColor(Class_00733b90 *player)
{
    if (player)
        return player->field_8->field_38;
    ReportScriptError_V(LSDAT_007689b8, 0);
    return 0;
}

extern "C" void __stdcall SetSideColor(Class_00733b90 *player, int color)
{
    if (player) {
        if (color >= 0 && color < 16)
            player->field_8->field_38 = color;
        return;
    }
    ReportScriptError_V(LSDAT_007689c8, 0);
}

extern "C" void __stdcall EnableCommand(Class_00733b90 *player, int type, int enabled)
{
    if (player) {
        player->LS_004d0bc0(type, enabled);
        return;
    }
    ReportScriptError_II(LSDAT_00768a04, 0, type, enabled);
}

extern "C" int __stdcall IsCommandEnabled(Class_00733b90 *player, int type)
{
    if (player)
        return player->LS_004d0f60(type);
    ReportScriptError_I(LSDAT_00768a14, 0, type);
    return 0;
}

extern "C" int __stdcall IsCommandDisabled(Class_00733b90 *player, int type)
{
    if (player)
        return player->LS_004d0ed0(type);
    ReportScriptError_I(LSDAT_00768a28, 0, type);
    return 0;
}

extern "C" void __stdcall SetBuildingTypeRecyclePercent(Class_00733b90 *player, int type,
                                                        int percent)
{
    if (player) {
        player->LS_004d0ff0(type, percent);
        return;
    }
    ReportScriptError_II(LSDAT_00768a3c, 0, type, percent);
}

extern "C" int __stdcall GetBuildingTypeRecyclePercent(Class_00733b90 *player, int type)
{
    if (player)
        return player->LS_004d1040(type);
    ReportScriptError_I(LSDAT_00768a5c, 0, type);
    return 0;
}

extern "C" void __stdcall SetDefaultUnitsRecyclePercent(Class_00733b90 *player, int percent)
{
    if (player) {
        player->LS_004d1070(percent);
        return;
    }
    ReportScriptError_I(LSDAT_00768a7c, 0, percent);
}

extern "C" int __stdcall GetDefaultUnitsRecyclePercent(Class_00733b90 *player)
{
    if (player)
        return player->LS_004d1080();
    ReportScriptError_V(LSDAT_00768a9c, 0);
    return 0;
}

// Only for a unit of the player's own
extern "C" void __stdcall AddUnitToSpecialTab(Class_00733b90 *player, Class_0073d150 *unit, int added,
                                              int place)
{
    if (player && unit && (unit->FUN_00404110() & 0x101) == 0x101
        && static_cast<Class_00730aec *>(unit)->FUN_00477690()->field_8->field_30
            == player->field_8->field_30) {
        player->field_8->LS_00475560(unit, added, place);
        return;
    }
    ReportScriptError_X(LSDAT_00768aec, player, SHOWN_ADDRESS(unit));
}

extern "C" void __stdcall LS_005913f0(Class_00733b90 *player, int value)
{
    if (player && value >= 0)
        player->field_2c8 = value;
}

extern "C" int __stdcall LS_00591410(Class_00733b90 *player)
{
    if (player)
        return player->field_2c8;
    return 0;
}
