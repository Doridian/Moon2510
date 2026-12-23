// The music: which track is played, by the kinds of the race's in the
// parameters' music entries (the schema's CMusicPackData). In a level the
// game's Class_00732ca4 (src/game.h) goes from one to the next; around it
// 0x4b8d40 and 0x4b8f50 play one track again and again.
#include <windows.h>
#include "address.h"
#include "game.h"
#include "params.h"
#include "serial.h"
#include "names.h"
#include "console.h"

// A music entry's values (0x4c bytes). The group's first is the menus', one
// for each race follows. Tracks are named by their file.
struct Type_004b8880 {
    ADDRESS_FIELD(const char) field_0;  // the menus'; the rest is for a race:
    ADDRESS_FIELD(const char) field_4;  // the one 0x4b8d40 plays
    ADDRESS_FIELD(const char) field_8;  // the two 0x4b8f50 chooses from
    ADDRESS_FIELD(const char) field_c;
    ADDRESS_FIELD(const char) field_10[5];  // kind 1: by day
    ADDRESS_FIELD(const char) field_24[5];  // kind 2: by night
    ADDRESS_FIELD(const char) field_38[5];  // kind 3: once asked for
};

extern "C" int DAT_00745420;            // the game's state: 3 and up, no game is shown
extern "C" unsigned DAT_00767a50;       // the tick
extern "C" int DAT_00740f20;            // ticks a second

extern "C" int DAT_00746398;            // whether there's music (the console's
                                        // Sound.PlayMusic)
extern "C" int DAT_0074639c;            // the race whose track 0x4b8d40 plays, 0 the menus'
extern "C" volatile int DAT_00a3e160;   // the track is played again when it ends (volatile:
                                        // the original keeps each store where it is)
extern "C" volatile int DAT_00a3e168;            // it's to stop
extern "C" volatile int DAT_00a3e170;            // one plays

extern "C" int __stdcall FUN_00674740(const char *file);    // a track played
extern "C" void __stdcall FUN_00675680();   // and stopped
extern "C" void __stdcall FUN_004b8d40(int race);

// The music group's entry of a race; of the menus
static __forceinline const Type_004b8880 *tracks_of(const int &race)
{
    int id = (DAT_00767ac0.FUN_004ba710(0xf) & 0xffff0000) + race - 1;
    return (const Type_004b8880 *)DAT_00767ac0.values(id);
}
static __forceinline const Type_004b8880 *menu_tracks()
{
    int id = DAT_00767ac0.FUN_004ba710(0xf);
    return (const Type_004b8880 *)DAT_00767ac0.values(id);
}

// --- the console's variable -------------------------------------------------

extern "C" void __stdcall FUN_004b8930(int on)
{
    DAT_00746398 = on;
    if (DAT_00745420 < 3 && DAT_00767a68) {
        Class_00732ca4 *music = &DAT_00767a68->field_2dc;
        if (!on) {
            FUN_00675680();
            music->field_40 = 0;
        } else {
            music->field_2c = 0;
            music->field_40 = 0;
        }
        return;
    }
    if (DAT_00745420 != 3) {
        if (!on) {
            DAT_00a3e160 = 0;
            FUN_00675680();
        } else
            FUN_004b8d40(DAT_0074639c);
    }
}

extern "C" int DAT_0076cce0;            // whether it was taken
extern "C" void FUN_004b8560()
{
    DAT_0076cce0 = Command().FUN_006f07c0("Sound.PlayMusic", FUN_004b8930)->FUN_006f1480();
}

// --- a level's --------------------------------------------------------------

Class_00732ca4 *Class_00732ca4::FUN_004b85d0()
{
    FUN_006ffb60();
    set_vftable(this, &vftable);
    field_8 = 0;
    field_30 = 0;
    return this;
}

Class_00732ca4 *Class_00732ca4::FUN_004b85f0(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_00675680();
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00732ca4::FUN_004b8620()
{
    set_vftable(this, &vftable);
    FUN_00675680();
    set_vftable(this, &Class_0072b394::vftable);
}

int Class_00732ca4::FUN_004b8640(Class_0073d078 *stream)
{
    int result = Class_0073d138::FUN_006ffb90(stream);
    if (!result)
        return result;
    read_value(stream, field_8);
    read_value(stream, field_c);
    read_value(stream, field_10);
    read_value(stream, field_14);
    read_value(stream, field_18);
    read_value(stream, field_1c);
    read_value(stream, field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    read_value(stream, field_2c);
    FUN_004b8880();
    DAT_00a3e160 = field_40 = 0;
    return 1;
}

int Class_00732ca4::FUN_004b8720(Class_0073d078 *stream)
{
    int result = Class_0073d138::FUN_006ffbb0(stream);
    if (!result)
        return result;
    write_value(stream, field_8);
    write_value(stream, field_c);
    write_value(stream, field_10);
    write_value(stream, field_14);
    write_value(stream, field_18);
    write_value(stream, field_1c);
    write_value(stream, field_20);
    write_value(stream, field_24);
    write_value(stream, field_28);
    write_value(stream, field_2c);
    return 1;
}

void Class_00732ca4::FUN_004b8830(int race)
{
    DAT_00a3e160 = 0;
    if (race == field_8)
        return;
    field_8 = race;
    FUN_004b8880();
    field_40 = 0;
    field_24 = 0;
    field_28 = -1;
    field_10 = 0;
    field_c = -1;
    field_2c = -1;
    field_14 = -1;
    field_18 = -1;
    field_1c = -1;
    field_20 = 0;
}

void Class_00732ca4::FUN_004b8880()
{
    field_30 = tracks_of(field_8);
    int i;
    field_34 = 0;
    for (i = 0; i < 5 && field_30->field_10[i]; i++)
        field_34++;
    field_38 = 0;
    for (i = 0; i < 5 && field_30->field_24[i]; i++)
        field_38++;
    field_3c = 0;
    for (i = 0; i < 5 && field_30->field_38[i]; i++)
        field_3c++;
}

void Class_00732ca4::FUN_004b89b0()
{
    field_24 = 1;
    field_28 = DAT_00767a50;
}

// Kind 3 as it's asked for, and again within 19 seconds of it; else by the
// time of the day, which is 0x4000 ticks
void Class_00732ca4::FUN_004b89c0()
{
    if (DAT_00746398) {
        if (field_2c <= 0) {
            field_2c = 60;
            if (!DAT_00a3e170)
                field_40 = 0;
            if (field_24 && field_40 != 3)
                FUN_004b8a80(3);
            field_24 = 0;
            if (field_40 == 0) {
                int seconds = (DAT_00767a50 - field_28) / DAT_00740f20;
                if (field_28 != -1 && seconds > 0 && seconds < 20) {
                    FUN_004b8a80(3);
                    return;
                }
                int time = DAT_00767a50 >> 6 & 0xff;
                if (time >= 0x40 && time <= 0xca)
                    FUN_004b8a80(1);
                else
                    FUN_004b8a80(2);
            }
        } else
            field_2c--;
    }
}

// A track played, its file named by the program's resource: the name is
// taken as the call is made, after the empty string. then is done before the
// file's name is let go of.
#define PLAY(name, then)                                                        \
    {                                                                           \
        Type_006fe590 file, made, empty;                                        \
        empty.init();                                                           \
        Type_006fe590 *named = FUN_00462c40(&made, 0x1901, DAT_00759e7c,        \
                                            (const char *)(name));              \
        empty.release();                                                        \
        file.copy(named);                                                       \
        made.release();                                                         \
        made.field_0 = 0;                                                       \
        FUN_00674740(file.field_0->field_c);                                    \
        then;                                                                   \
        file.release();                                                         \
    }

// The next of the kind; the last of kind 3 once more first
void Class_00732ca4::FUN_004b8a80(int kind)
{
    Type_006fe590 name;
    name.init();
    int next;
    switch (kind) {
    case 1:
        field_10 = 1;
        field_20 = 0;
        next = (field_14 + 1) % field_34;
        field_c = next;
        field_14 = next;
        if (field_30->field_10[field_c])
            name.assign(field_30->field_10[field_c]);
        break;
    case 2:
        field_10 = 2;
        field_20 = 0;
        next = (field_18 + 1) % field_38;
        field_c = next;
        field_18 = next;
        if (field_30->field_24[field_c])
            name.assign(field_30->field_24[field_c]);
        break;
    case 3:
        if (field_10 == 3 && field_20 < 1 && field_c != -1 && field_c < field_3c) {
            field_20++;
            next = field_c;
        } else {
            field_20 = 1;
            next = (field_1c + 1) % field_3c;
        }
        field_c = next;
        field_1c = next;
        field_10 = 3;
        if (field_30->field_38[field_c])
            name.assign(field_30->field_38[field_c]);
        break;
    default:
        name.release();
        return;
    }
    if (name.field_0->field_8 > 0) {
        PLAY(name.field_0->field_c, field_40 = kind)
    }
    name.release();
}

// --- outside one ------------------------------------------------------------

// A race's track, or the menus', again and again; not once more if it plays
extern "C" void __stdcall FUN_004b8d40(int race)
{
    if (!DAT_00746398)
        return;
    if (DAT_00a3e170 && !DAT_00a3e168 && DAT_00a3e160 && race == DAT_0074639c)
        return;
    if (race >= 1 && race <= 3) {
        DAT_0074639c = race;
        const Type_004b8880 *tracks = tracks_of(DAT_0074639c);
        DAT_00a3e160 = 1;
        if (tracks->field_4)
            PLAY(tracks->field_4, (void)0)
    } else {
        DAT_0074639c = 0;
        const Type_004b8880 *tracks = menu_tracks();
        DAT_00a3e160 = 1;
        if (tracks->field_0)
            PLAY(tracks->field_0, (void)0)
    }
}

// The same with one of a race's two others
extern "C" void __stdcall FUN_004b8f50(int race, int first)
{
    if (!DAT_00746398)
        return;
    if (race >= 1 && race <= 3) {
        DAT_0074639c = -1;
        const Type_004b8880 *tracks = tracks_of(race);
        DAT_00a3e160 = 1;
        if (first ? tracks->field_8 : tracks->field_c)
            PLAY(first ? tracks->field_8 : tracks->field_c, (void)0)
    } else {
        const Type_004b8880 *tracks = menu_tracks();
        DAT_00a3e160 = 1;
        if (tracks->field_0)
            PLAY(tracks->field_0, (void)0)
    }
}
