// The commands the interface gives (Class_00730f90, src/game.h): each makes
// a command (src/command.h) of its type and hands it to 0x491770, which
// gives it to what's selected through the player's part, or in a game of
// several machines encodes it for all of them. The numbers of the objects a
// command names go in a message in full or as what changed since the last
// (0x492340); the sending itself is elsewhere.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "player.h"
#include "command.h"
#include "interface.h"
#include "unit.h"
#include "window.h"

// Bits of the game running; 2: it's one of several machines, 0: and not the
// one that decides (0x4865d0, 0x486640 and 0x486110 act only while it's clear)
extern "C" int DAT_00a3ea10;
extern "C" int DAT_00745420;
extern "C" unsigned DAT_00740f20;       // the ticks a second
extern "C" int DAT_0074570c;            // whether a change of speed is told

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" void __stdcall FUN_00699880(int a);
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" void FUN_0065a860();         // the speed, up, down and as at first
extern "C" void FUN_0065a890();
extern "C" void FUN_0065a8c0();
extern "C" int __stdcall FUN_006595b0(const char *text);

// A part's player's number (0x5371e0), inline
static inline int player_number(const Class_00733b90 *part)
{
    return part->field_1c;
}

// --- the numbers ------------------------------------------------------------

void Type_00491420::FUN_00491410()
{
    if (field_8)
        FUN_0071e2bc(field_8);
}

Type_00491420 *Type_00491420::FUN_00491420(const Type_00491420 *from)
{
    if (from->field_4 > 0) {
        if (from->field_4 > field_0) {
            if (field_8)
                FUN_0071e2bc(field_8);
            field_0 = from->field_4;
            field_4 = from->field_4;
            field_8 = (int *)FUN_006f32e0(field_0 * sizeof(int));
            memcpy(field_8, from->field_8, field_4 * sizeof(int));
        } else {
            field_4 = from->field_4;
            memcpy(field_8, from->field_8, field_4 * sizeof(int));
        }
    } else
        field_4 = from->field_4;
    return this;
}

void Type_00491420::FUN_004914b0(const int *from, int count)
{
    if (count > 0) {
        if (count > field_0) {
            if (field_8)
                FUN_0071e2bc(field_8);
            field_0 = count;
            field_4 = count;
            field_8 = (int *)FUN_006f32e0(count * sizeof(int));
            memcpy(field_8, from, field_4 * sizeof(int));
        } else {
            field_4 = count;
            memcpy(field_8, from, field_4 * sizeof(int));
        }
    } else
        field_4 = count;
}

void Type_00491420::FUN_00491530(const int *from, int count)
{
    if (!from || !count)
        return;
    if (field_4 + count > field_0) {
        field_0 = field_4 + count;
        int *numbers = (int *)FUN_006f32e0(field_0 * sizeof(int));
        if (field_4 > 0)
            memcpy(numbers, field_8, field_4 * sizeof(int));
        if (field_8)
            FUN_0071e2bc(field_8);
        field_8 = numbers;
    }
    memcpy(&field_8[field_4], from, count * sizeof(int));
    field_4 += count;
}

// The numbers to take out, copied: each found is replaced by the last
extern "C" int *DAT_0076cbbc;
extern "C" int DAT_0076cbc0;            // and how many there's room for

void Type_00491420::FUN_004915c0(const int *gone, int count)
{
    if (!gone || !count || !field_8 || !field_4)
        return;
    if (DAT_0076cbc0 < count) {
        if (DAT_0076cbbc)
            FUN_0071e2bc(DAT_0076cbbc);
        DAT_0076cbc0 = count;
        DAT_0076cbbc = (int *)FUN_006f32e0(count * sizeof(int));
    }
    int *left = DAT_0076cbbc;
    memcpy(left, gone, count * sizeof(int));
    int kept = 0;
    int i = 0;
    int old_count = field_4;
    while (i < old_count) {
        for (int j = 0; j < count; j++)
            if (field_8[i] == left[j])
                break;
        if (j < count) {
            if (j < count - 1)
                left[j] = left[count - 1];
            count--;
            field_4--;
            i++;
        } else {
            if (i != kept)
                field_8[kept] = field_8[i];
            i++;
            kept++;
        }
    }
}

void Type_00491420::FUN_004916e0(int number)
{
    add(number);
}

// --- a command given --------------------------------------------------------

void Class_00730f90::FUN_00491770(Class_0072dd94 *command, Class_0072b384 *objects)
{
    if (!(DAT_00a3ea10 & 4)) {
        field_8->FUN_004c9fb0(command, &field_c[field_1c]);
        if (FUN_0040b030() && !(DAT_00a3ea10 & 4)) {
            field_2e4 = 0;
            FUN_00652db0(0);
        }
    } else if (command->field_c != 0x123 || field_818) {
        if (command && DAT_00767a68 && DAT_00767a68->field_8) {
            BYTE *message = 0;
            int size = FUN_00491f80(&message, command, objects);
            if (size > 0)
                FUN_00699610(message, size);
        }
    }
}

int Type_00491cb0::FUN_00491cb0(Class_0072dd94 *command)
{
    if (field_0) {
        if (!command)
            return 0;
        if (field_0->field_10[0] == command->field_10[0]
            && field_0->field_10[1] == command->field_10[1]
            && field_0->field_10[2] == command->field_10[2]
            && field_0->field_10[3] == command->field_10[3]
            && field_0->field_10[4] == command->field_10[4]
            && field_0->field_10[5] == command->field_10[5]
            && field_0->field_18 == command->field_18 && field_0->field_1c == command->field_1c
            && field_0->field_20 == command->field_20) {
            release(command);
            return 1;
        }
    }
    release(command);
    return 0;
}

BYTE Class_00730f90::FUN_00492340(Type_00491420 *last, Type_00491420 *changed)
{
    Type_00491420 *selected = &field_378;
    selected->field_4 = 0;
    {
        int index = -1;
        while (field_c[field_1c].FUN_00455890(&index))
            selected->FUN_004916e0(
                ((Class_007372b8 *)field_c[field_1c].field_0->field_4[index])->FUN_00637f40());
    }
    if (selected->field_4 == last->field_4
        && (!selected->field_4
            || !memcmp(selected->field_8, last->field_8, selected->field_4 * sizeof(int)))) {
        changed->field_4 = 0;
        return 1;
    }
    if (field_378.field_4 != last->field_4 && field_378.field_4 && last->field_4) {
        int more = field_378.field_4 - last->field_4;
        if ((more < 0 ? -more : more)
            < (field_378.field_4 < last->field_4 ? field_378.field_4 : last->field_4)) {
            if (field_378.field_4 > last->field_4) {
                if (!memcmp(field_378.field_8, last->field_8, last->field_4 * sizeof(int))) {
                    changed->FUN_004914b0(&field_378.field_8[last->field_4], more);
                    last->FUN_00491420(selected);
                    return 2;
                }
                last->FUN_00491420(selected);
                changed->FUN_00491420(selected);
                return 0;
            }
            changed->field_4 = 0;
            int kept = 0;
            int i = 0;
            while (kept < field_378.field_4 && i < last->field_4) {
                int number = last->field_8[i];
                if (field_378.field_8[kept] == number) {
                    kept++;
                    i++;
                } else {
                    changed->add(number);
                    i++;
                }
            }
            if (kept == field_378.field_4) {
                if (i < last->field_4)
                    changed->FUN_00491530(&last->field_8[i], last->field_4 - i);
                last->FUN_00491420(selected);
                return 3;
            }
            last->FUN_00491420(selected);
            changed->FUN_00491420(selected);
            return 0;
        }
    }
    last->FUN_00491420(selected);
    changed->FUN_00491420(selected);
    return 0;
}

int Class_00730f90::FUN_00491f80(BYTE **out, Class_0072dd94 *command, Class_0072b384 *objects)
{
    BYTE kind;
    if (objects) {
        field_36c.field_4 = 0;
        for (int i = 0; i < objects->field_8; i++)
            field_36c.add(((Class_007372b8 *)objects->field_4[i])->FUN_00637f40());
        kind = 4;
    } else
        kind = FUN_00492340(&field_360, &field_36c);
    int size = kind == 1 ? 0x28 : 0x28 + field_36c.count() * sizeof(int);
    if (size > field_388) {
        if (field_384)
            FUN_0071e2bc(field_384);
        field_388 = size;
        field_384 = (BYTE *)FUN_006f32e0(size);
    }
    Type_00491f80 *message = (Type_00491f80 *)field_384;
    *out = field_384;
    if (!message || !command || !DAT_00767a68 || !DAT_00767a68->field_8)
        return 0;
    message->field_0 = 0;
    message->field_4 = size;
    message->field_8 = player_number(field_8);
    message->field_c = command->field_c;
    message->field_e[0] = command->field_10[0];
    message->field_e[1] = command->field_10[1];
    message->field_e[2] = command->field_10[2];
    message->field_e[3] = command->field_10[3];
    message->field_e[4] = command->field_10[4];
    message->field_e[5] = command->field_10[5];
    message->field_14 = command->field_18;
    message->field_18 = command->field_1c;
    message->field_1c = command->field_20;
    if (message->field_c == 0x123)
        *(Type_0048e120 *)message->field_e = *(Type_0048e120 *)command->field_10;
    if (command->field_24 && (command->field_24->FUN_00404110() & 1) == 1)
        message->field_20 = ((Class_007372b8 *)command->field_24)->FUN_00637f40();
    else
        message->field_20 = 0;
    message->field_24 = kind;
    if (kind != 1) {
        message->field_26 = field_36c.count();
        if (message->field_26 > 0) {
            memcpy(message->field_28, field_36c.field_8, field_36c.field_4 * sizeof(int));
            FUN_00494930(1, message->field_28, field_36c.field_4);
        }
    } else
        message->field_26 = 0;
    return message->field_4;
}

// The numbers' low words before their high ones, or put together again
void Class_00730f90::FUN_00494930(int split, int *numbers, int count)
{
    if (!numbers || !count)
        return;
    int size = count * sizeof(int);
    if (field_390 < size) {
        if (field_38c)
            FUN_0071e2bc(field_38c);
        field_390 = size;
        field_38c = (BYTE *)FUN_006f32e0(size);
    }
    if (split) {
        WORD *low = (WORD *)field_38c;
        WORD *high = low + count;
        for (int i = 0; i < count; i++) {
            low[i] = numbers[i];
            high[i] = numbers[i] >> 16;
        }
        memcpy(numbers, field_38c, size);
    } else {
        memcpy(field_38c, numbers, size);
        WORD *low = (WORD *)field_38c;
        WORD *high = low + count;
        for (int i = 0; i < count; i++)
            numbers[i] = (high[i] << 16) + low[i];
    }
}

// --- the commands by type ---------------------------------------------------

// A command of the type given, without parameters
#define GIVE(type)                                                              \
    Class_0072dd94 *command = make_command(type);                               \
    FUN_00491770(command, 0);                                                   \
    release(command)

void Class_00730f90::FUN_00489bd0()
{
    GIVE(0xf2);
}

void Class_00730f90::FUN_00489c30()
{
    GIVE(0xf3);
}

void Class_00730f90::FUN_00489c90()
{
    GIVE(0xf5);
}

void Class_00730f90::FUN_00489cf0()
{
    GIVE(0xf6);
}

void Class_00730f90::FUN_00489d50()
{
    GIVE(0xf7);
}

void Class_00730f90::FUN_00489db0()
{
    GIVE(0xf4);
}

void Class_00730f90::FUN_0048b0f0()
{
    if (field_238) {
        GIVE(0xf7);
        field_238 = 0;
    }
}

void Class_00730f90::FUN_0048b160()
{
    GIVE(0xf4);
    field_238 = 0;
}

// The research queue's commands: an item queued, taken out and held (0x4c96e0)
void Class_00730f90::FUN_0048d330(int item)
{
    Class_0072dd94 *command = make_command(0x116);
    command->field_18 = item;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048d390(int item)
{
    Class_0072dd94 *command = make_command(0x117);
    command->field_18 = item;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048d3f0(int item)
{
    Class_0072dd94 *command = make_command(0x118);
    command->field_18 = item;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048d450(int a, BYTE b)
{
    Class_0072dd94 *command = make_command(0x105);
    command->field_18 = a;
    command->field_10[0] = b;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048d4c0(BYTE a)
{
    Class_0072dd94 *command = make_command(0x15);
    command->field_10[0] = a;
    FUN_00491770(command, 0);
    release(command);
}

// Diplomacy's (src/diplomacy.cpp): the player shown and another
void Class_00730f90::FUN_0048de80(BYTE other)
{
    Class_0072dd94 *command = make_command(0x11f);
    command->field_10[0] = player_number(field_8);
    command->field_10[1] = other;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048def0(BYTE other)
{
    Class_0072dd94 *command = make_command(0x11e);
    command->field_10[0] = player_number(field_8);
    command->field_10[1] = other;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048df60(BYTE other)
{
    Class_0072dd94 *command = make_command(0x11d);
    command->field_10[0] = player_number(field_8);
    command->field_10[1] = other;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048dfd0(BYTE other, BYTE accept)
{
    Class_0072dd94 *command = make_command(0x120);
    command->field_10[0] = other;
    command->field_10[1] = player_number(field_8);
    command->field_10[3] = accept;
    FUN_00491770(command, 0);
    field_22c = 5;
    release(command);
}

void Class_00730f90::FUN_0048e050(BYTE a)
{
    Class_0072dd94 *command = make_command(0x121);
    command->field_10[0] = a;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048e0b0(BYTE a, int b)
{
    Class_0072dd94 *command = make_command(0x122);
    command->field_10[0] = a;
    command->field_18 = b;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048e120(Type_0048e120 a)
{
    Class_0072dd94 *command = make_command(0x123);
    *(Type_0048e120 *)command->field_10 = a;
    FUN_00491770(command, 0);
    field_234 = 1;
    release(command);
}

void Class_00730f90::FUN_0048e1a0(int a)
{
    Class_0072dd94 *command = make_command(0x126);
    Class_00733b90 *part = field_8;
    int level = 0;
    for (; level < 4; level++)
        if (DAT_00767aac[level] == part->FUN_004c82b0())
            goto found;
    level = -1;
found:
    command->field_10[0] = level;
    command->field_1c = a;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048e240(int a, int b)
{
    Class_0072dd94 *command = make_command(0x11a);
    command->field_18 = a;
    command->field_10[0] = b;
    command->field_10[1] = b >> 8;
    command->field_10[2] = b >> 16;
    command->field_10[3] = b >> 24;
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048e2c0(int a)
{
    Class_0072dd94 *command = make_command(0x119);
    command->field_18 = a;
    FUN_00491770(command, 0);
    release(command);
}

// For the machine that decides, of a game of several
void Class_00730f90::FUN_004865d0(int a)
{
    int bits = DAT_00a3ea10;
    if (bits & 4 && ~bits & 1) {
        Class_0072dd94 *command = make_command(0x9e);
        command->field_18 = a;
        FUN_00491770(command, 0);
        release(command);
    }
}

void Class_00730f90::FUN_00486640(int a)
{
    int bits = DAT_00a3ea10;
    if (bits & 4 && ~bits & 1) {
        Class_0072dd94 *command = make_command(0x9f);
        command->field_18 = a;
        FUN_00491770(command, 0);
        release(command);
    }
}

void Class_00730f90::FUN_004866b0(BYTE a)
{
    if (DAT_00a3ea10 & 4) {
        Class_0072dd94 *command = make_command(0xa0);
        command->field_10[0] = a;
        FUN_00491770(command, 0);
        release(command);
    }
}

extern "C" BYTE DAT_0076c150;
extern "C" BYTE DAT_0076c148;
extern "C" BYTE DAT_0076c140;
extern "C" BYTE DAT_0076c138;
STATIC_STRING(DAT_0076c14c, FUN_00486270)
STATIC_STRING(DAT_0076c144, FUN_00486380)
STATIC_STRING(DAT_0076c13c, FUN_00486490)
STATIC_STRING(DAT_0076c134, FUN_004865a0)

// The game faster, up to 50 ticks a second
void Class_00730f90::FUN_004862a0()
{
    if (DAT_00a3ea10 & 4) {
        if (DAT_00740f20 < 50) {
            GIVE(0x9b);
        }
    } else if (DAT_00740f20 < 50) {
        FUN_0065a860();
        if (DAT_0074570c) {
            START_STATIC(DAT_0076c144, DAT_0076c148, 1, FUN_00486380)
            if (!DAT_0076c144.field_0->field_8)
                DAT_00757544(&DAT_0076c144, "translateMessageSpeedUp");
            FUN_006595b0(DAT_0076c144.field_0->field_c);
        }
    }
}

// Slower, down to 5
void Class_00730f90::FUN_004863b0()
{
    if (DAT_00a3ea10 & 4) {
        if (DAT_00740f20 > 5) {
            GIVE(0x9c);
        }
    } else if (DAT_00740f20 > 5) {
        FUN_0065a890();
        if (DAT_0074570c) {
            START_STATIC(DAT_0076c13c, DAT_0076c140, 1, FUN_00486490)
            if (!DAT_0076c13c.field_0->field_8)
                DAT_00757544(&DAT_0076c13c, "translateMessageSpeedDown");
            FUN_006595b0(DAT_0076c13c.field_0->field_c);
        }
    }
}

// And at 20
void Class_00730f90::FUN_004864c0()
{
    if (DAT_00a3ea10 & 4) {
        if (DAT_00740f20 != 20) {
            GIVE(0x9d);
        }
    } else if (DAT_00740f20 != 20) {
        FUN_0065a8c0();
        if (DAT_0074570c) {
            START_STATIC(DAT_0076c134, DAT_0076c138, 1, FUN_004865a0)
            if (!DAT_0076c134.field_0->field_8)
                DAT_00757544(&DAT_0076c134, "translateMessageSpeedDefault");
            FUN_006595b0(DAT_0076c134.field_0->field_c);
        }
    }
}

// The game paused, or let go on. In a game of several machines each player
// can pause it 5 times, and only the one who did, or the one who decides,
// lets it go on.
void Class_00730f90::FUN_00486110()
{
    int bits = DAT_00a3ea10;
    if (bits & 4) {
        if (FUN_0040b030()) {
            if (field_35c || (DAT_00745420 == 2 && DAT_00a3ea10 & 4 && ~DAT_00a3ea10 & 1))
                FUN_00699880(0);
        } else if (!field_35c) {
            if (field_358 < 5) {
                Class_0072dd94 *command = make_command(0x9a);
                command->field_10[0] = 1;
                FUN_00491770(command, 0);
                field_35c = 1;
                field_358++;
                release(command);
            } else {
                START_STATIC(DAT_0076c14c, DAT_0076c150, 1, FUN_00486270)
                if (!DAT_0076c14c.field_0->field_8)
                    DAT_00757544(&DAT_0076c14c, "translateNetMessagePauseLimitExeeded");
                FUN_006595b0(DAT_0076c14c.field_0->field_c);
            }
        }
    } else {
        FUN_00652db0(!FUN_0040b030());
        if (!FUN_0040b030())
            field_2e4 = -1;
    }
}

// Escape or the right button: the order being given put off, by a command
// each kind of it has; the drag or the place given up; or nothing selected
void Class_00730f90::FUN_00487ac0()
{
    switch (field_1d4) {
    case 0:
        if (field_238) {
            if (field_238 == 1) {
                {
                    GIVE(0xf3);
                }
                if (field_2f0)
                    field_2f0->FUN_004e2ae0(0);
            } else {
                {
                    GIVE(0xf6);
                }
                if (field_2f0)
                    field_2f0->FUN_004e2b20(0);
            }
            field_238 = 0;
        } else {
            FUN_00489e10(0);
            FUN_00480330(0);
            FUN_00489f80(1, 0, 0);
        }
        break;
    case 1:
        field_1f4 = -1;
        field_1f8 = -1;
        field_3c.FUN_0053d860(0, &field_1fc, &field_202, field_208, field_1d5);
        field_1d4 = 0;
        field_1e4 = 2;
        FUN_004834c0();
        break;
    case 2:
    case 3:
        field_1d4 = 0;
        field_1e4 = 2;
        FUN_004834c0();
        break;
    case 4:
        field_3c.FUN_0053b500();
        field_1d4 = 0;
        field_1e4 = 2;
        FUN_004834c0();
        break;
    }
}
