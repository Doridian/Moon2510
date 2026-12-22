// The interface's update each tick (Class_00730f90, src/game.h), and the
// two files of the player's directory whose ids its player is given.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "index.h"
#include "lists.h"
#include "params.h"
#include "production.h"
#include "mission.h"
#include "player.h"
#include "stream.h"
#include "string.h"
#include "dialog.h"

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_00745714;            // two settings
extern "C" int DAT_00745718;
extern "C" HINSTANCE DAT_00a6a104;
extern "C" Type_006fe590 DAT_00789dac;  // the player's directory
extern "C" const GUID DAT_00730960;     // no id

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652a70(int a);
extern "C" void __stdcall FUN_00652810(int a);
extern "C" void __stdcall FUN_00652910(int a);
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" int __stdcall FUN_00657c20(const char *text, int a);     // the console's text shown
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" void __stdcall FUN_00475e30(Class_007309d0 *ids);
extern "C" int DAT_0076cbb0;            // whether the temperature's shown,
extern "C" int DAT_007456fc;            // and the time
extern "C" void __stdcall FUN_005d94d0(Type_006fe590 *name, int player);    // a player's file
                                        // read, by its name


// --- the player's files -----------------------------------------------------

// Text of a known length copied into a string, and a character added to one,
// inline (as in src/saved.cpp)
static __forceinline void assign(Type_006fe590 &string, const char *text, unsigned length)
{
    if (!string.field_0)
        string.FUN_006fe590(length);
    else if (string.field_0->field_0 > 1 || string.field_0->field_4 < length)
        string.FUN_006fe660(string.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = string.field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

static __forceinline void append(Type_006fe590 &string, char c)
{
    if (!string.field_0)
        string.FUN_006fe5c0(1);
    else if (string.field_0->field_0 > 1 || string.field_0->field_4 < string.field_0->field_8 + 1)
        string.FUN_006fe5c0(string.field_0->field_8 + 1);
    Type_006fe590::Buffer *buffer = string.field_0;
    unsigned &length = buffer->field_8;
    buffer->field_c[length] = c;
    buffer->field_c[length + 1] = 0;
    length++;
}

// The player's directory, with a backslash at its end
static __forceinline void in_players(Type_006fe590 &directory)
{
    directory.assign(DAT_00789dac.field_0->field_c);
    unsigned length = directory.field_0->field_8;
    if (length > 0 && directory.own()[length - 1] != '\\')
        append(directory, '\\');
}

// A file of the player's directory, by its string resource, if the index
// has it: 0 and empty if it hasn't
#define PLAYERS_FILE(function, resource, directory, directory_end, name, name_end, guard) \
    STATIC_STRING(directory, directory_end) \
    STATIC_STRING(name, name_end) \
    extern "C" BYTE guard; \
    extern "C" int __stdcall function(Type_006fe590 *out) \
    { \
        START_STATIC(directory, guard, 1, directory_end) \
        START_STATIC(name, guard, 2, name_end) \
        if (name.field_0->field_8 == 0) { \
            char text[256]; \
            unsigned length = LoadStringA(DAT_00a6a104, resource, text, 255); \
            assign(name, text, length); \
        } \
        in_players(directory); \
        Type_006fe590 path; \
        out->ref(FUN_006ff5c0(&path, &directory, &name)); \
        path.release(); \
        if (DAT_00759f58.FUN_006f77c0(out->field_0->field_c) != 0) \
            return 1; \
        Type_006fe590 empty; \
        empty.init(); \
        out->ref(&empty); \
        empty.release(); \
        return 0; \
    }

PLAYERS_FILE(FUN_00494040, 0x1b04, DAT_0076bfc0, FUN_00494300, DAT_0076bfbc, FUN_004942d0,
             DAT_0076bfc4)
PLAYERS_FILE(FUN_00494330, 0x1b06, DAT_0076bfb4, FUN_004945f0, DAT_0076bfb0, FUN_004945c0,
             DAT_0076bfb8)

// A held id let go of, out of line, and the entry's name
static __forceinline void drop(Type_006f67d0 &entry)
{
    ((Type_006cde90 *)&entry.field_14)->FUN_006cde90();
    entry.field_c.release();
    entry.field_c.field_0 = 0;
}

static __forceinline void drop_id(Type_006f67d0 &entry)
{
    if (entry.field_14)
        entry.field_14->FUN_00462c20();
    entry.field_c.release();
    entry.field_c.field_0 = 0;
}

static __forceinline void drop_all(Type_006f67d0 &entry)
{
    entry.FUN_00408670();
}

// The id an entry holds, or none
static __forceinline const GUID *id_of(const Type_006f67d0 &entry)
{
    return entry.field_14 ? &entry.field_14->field_8 : &DAT_00730960;
}

// The id the index holds for a name; done: how the entry is let go of
#define ID_OF(name, done) \
static __forceinline const GUID *name(const char *file) \
{ \
    Type_006f67d0 entry; \
    entry.FUN_006f67d0(); \
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) { \
        drop(entry); \
        return &DAT_00730960; \
    } \
    const GUID *id = id_of(entry); \
    done(entry); \
    return id; \
}
ID_OF(file_id, drop)
ID_OF(file_id_again, drop_id)
ID_OF(file_id_update, drop_all)

// A player given its files: the first read by its name, the second's id kept
static __forceinline void give_first(int player, const GUID *id)
{
    if (DAT_00767a6c[player] && memcmp(id, &DAT_0073ded8, sizeof *id) != 0) {
        Type_006fe590 name;
        DAT_00759f58.FUN_006f7a70(&name, id);
        FUN_005d94d0(&name, player);
        name.release();
    }
}

static __forceinline void give_second(int player, const GUID *id)
{
    if (DAT_00767a6c[player] && memcmp(id, &DAT_0073ded8, sizeof *id) != 0)
        DAT_00767a6c[player]->FUN_0046de70((const Type_0046de70 *)id);
}

STATIC_STRING(DAT_0076cb94, FUN_0047d620)
STATIC_STRING(DAT_0076cb90, FUN_0047d5f0)
extern "C" BYTE DAT_0076cb98;

void Class_00730f90::FUN_0047d370()
{
    if (DAT_00a3d258) {
        int shown = DAT_00a3d258->FUN_004f3040();
        if (shown == 1)
            FUN_00652a70(1);
        else if (shown == 2)
            FUN_00652a70(0);
    }
    if (!(DAT_00a3ea10 & 4)) {
        START_STATIC(DAT_0076cb94, DAT_0076cb98, 1, FUN_0047d620)
        START_STATIC(DAT_0076cb90, DAT_0076cb98, 2, FUN_0047d5f0)
        if (FUN_00494040(&DAT_0076cb94)) {
            const GUID *id = file_id(DAT_0076cb94.field_0->field_c);
            give_first(field_8->field_1c, id);
        }
        if (FUN_00494330(&DAT_0076cb90)) {
            const GUID *id = file_id_again(DAT_0076cb90.field_0->field_c);
            give_second(field_8->field_1c, id);
        }
    }
    FUN_0048f560(FUN_0040b030(), 0);
}

// --- the players' files sent ------------------------------------------------

STATIC_STRING(DAT_0076bfcc, FUN_00493d40)
STATIC_STRING(DAT_0076bfc8, FUN_00493d10)
extern "C" BYTE DAT_0076bfd0;

// This player's files, found again and sent to the other machines
void Class_00730f90::FUN_004939c0()
{
    int player = field_8->field_1c;
    if (field_458[player].field_8.field_8 > 0)
        field_458[player].field_8.field_8 = 0;
    START_STATIC(DAT_0076bfcc, DAT_0076bfd0, 1, FUN_00493d40)
    START_STATIC(DAT_0076bfc8, DAT_0076bfd0, 2, FUN_00493d10)
    if (FUN_00494040(&DAT_0076bfcc))
        field_458[player].field_1c = *file_id(DAT_0076bfcc.field_0->field_c);
    else
        field_458[player].field_1c = DAT_0073ded8;
    if (FUN_00494330(&DAT_0076bfc8))
        field_458[player].field_2c = *file_id(DAT_0076bfc8.field_0->field_c);
    else
        field_458[player].field_2c = DAT_0073ded8;
    FUN_00475e30(&field_458[player].field_8);
    int size = (field_458[player].field_8.field_8 + 3) * sizeof(GUID);
    if (size > field_388) {
        if (field_384)
            FUN_0071e2bc(field_384);
        field_388 = size;
        field_384 = (BYTE *)FUN_006f32e0(size);
    }
    Type_004939c0 *message = (Type_004939c0 *)field_384;
    message->field_0 = 3;
    message->field_4 = size & 0xffff;
    message->field_8 = (BYTE)field_8->field_1c;
    message->field_c = field_458[player].field_1c;
    message->field_1c = field_458[player].field_2c;
    message->field_2c = field_458[player].field_8.field_8;
    if (message->field_2c > 0)
        memcpy(message->field_30, field_458[player].field_8.field_4,
               message->field_2c * sizeof(GUID));
    FUN_00699610((BYTE *)message, size);
}

// --- what's shown, each 15 ticks --------------------------------------------

STATIC_STRING(DAT_0076c0d4, FUN_0048ea50)
extern "C" BYTE DAT_0076c0d8;

// One of the panel's texts set, and to nothing
static __forceinline void show(int id, Type_006fe590 &text)
{
    ((Class_0073badc *)child(DAT_00a3d224, id))->FUN_0062b8c0(&text);
}

static __forceinline void show_none(int id)
{
    Type_006fe590 empty;
    empty.init();
    show(id, empty);
    empty.release();
}

// A minute, the last ten's
static __forceinline int tens(int minute)
{
    if (minute % 10)
        minute = minute / 10 * 10;
    return minute;
}

// The temperature, the time, the wind and the level's text, each if it has
// changed
void Class_00730f90::FUN_0047e970()
{
    Type_006fe590 text;
    text.init();
    int temperature = field_8->FUN_004c82b0()->field_e8;
    if (temperature != field_320) {
        if (DAT_0076cbb0) {
            START_STATIC(DAT_0076c0d4, DAT_0076c0d8, 1, FUN_0048ea50)
            if (DAT_0076c0d4.field_0->field_8 == 0)
                DAT_00757544(&DAT_0076c0d4, "translateTemperatureFormat");
            FUN_00408c50(&text, DAT_0076c0d4.field_0->field_c, temperature);
            show(0x2110, text);
        } else if (field_320 == 0x80000000 && !DAT_007456fc)
            show_none(0x2110);
        field_320 = temperature;
    }
    int time = (int)(DAT_00767a50 & 0x3fff) * 1440 / 0x3fff;
    int hour = time / 60;
    int minute = time % 60;
    if (hour != field_330 || minute / 10 != field_331 / 10) {
        if (DAT_007456fc) {
            minute = tens(minute);
            FUN_0048f220(hour, minute, &text);
            show(0x2110, text);
        } else if (field_330 == 0xff && !DAT_0076cbb0)
            show_none(0x2110);
        field_331 = (BYTE)minute;
        field_330 = (BYTE)hour;
    }
    Class_0073a940 *level = field_8->FUN_004c82b0();
    int x = level->field_ec;
    int y = level->field_f0;
    if (x != field_324 || y != field_328) {
        if (field_8->FUN_004c82b0()->field_f4 > 0)
            FUN_0048ea80(field_8->FUN_004c82b0()->field_f4, x, y, &text);
        else {
            Type_006fe590 empty;
            empty.init();
            text.ref(&empty);
            empty.release();
        }
        show(0x2111, text);
        field_324 = x;
        field_328 = y;
    }
    int index = field_8->FUN_004c82c0();
    if (!same(field_32c, field_278[index].field_0->field_c)) {
        share(field_32c, field_278[index]);
        FUN_00657c20(field_32c.field_0->field_c, 1);
    }
    text.release();
}

// --- the wind ---------------------------------------------------------------

extern "C" const int DAT_00757140[];    // arc tangents, by the tangent in 256ths

// The angle from a point to another: 0 up, 0x40 right (as in src/effects.cpp)
static __forceinline int angle_to(int x, int y)
{
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return y < 0 ? 0 : 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return DAT_00757140[y * 256 / x] + 0x40;
            return 0x80 - DAT_00757140[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - DAT_00757140[-(y * 256 / x)] & 0xff;
        return DAT_00757140[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - DAT_00757140[-(y * 256 / x)];
        return DAT_00757140[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return DAT_00757140[y * 256 / x] + 0xc0;
    return 0x100 - DAT_00757140[x * 256 / y];
}

STATIC_STRING(DAT_0076c0a8, FUN_0048f070)
STATIC_STRING(DAT_0076c0b0, FUN_0048f0a0)
STATIC_STRING(DAT_0076c0b4, FUN_0048f0d0)
STATIC_STRING(DAT_0076c0b8, FUN_0048f100)
STATIC_STRING(DAT_0076c0bc, FUN_0048f130)
STATIC_STRING(DAT_0076c0c0, FUN_0048f160)
STATIC_STRING(DAT_0076c0c4, FUN_0048f190)
STATIC_STRING(DAT_0076c0c8, FUN_0048f1c0)
STATIC_STRING(DAT_0076c0cc, FUN_0048f1f0)
extern "C" BYTE DAT_0076c0ac;
extern "C" BYTE DAT_0076c0d0;

// A static text, read from the language table the first time
#define STATIC_TEXT(string, guard, bit, destroyed, key)                         \
    START_STATIC(string, guard, bit, destroyed)                                 \
    if (string.field_0->field_8 == 0)                                           \
        DAT_00757544(&string, key);

// A wind as text: its strength, and where it comes from. The game's bug: the
// north-east is only 0x90 and 0x91, and the rest of it is called east.
void Class_00730f90::FUN_0048ea80(int strength, int x, int y, Type_006fe590 *out)
{
    STATIC_TEXT(DAT_0076c0cc, DAT_0076c0d0, 1, FUN_0048f1f0, "translateWindFormat")
    BYTE angle = (BYTE)angle_to(x, y);
    FUN_00408c50(out, DAT_0076c0cc.field_0->field_c, strength);
    Type_006fe590 from;
    from.init();
    if (angle >= 0xf0 || angle < 0x10) {
        STATIC_TEXT(DAT_0076c0c8, DAT_0076c0d0, 2, FUN_0048f1c0, "translateWindDirectionS")
        from.ref(&DAT_0076c0c8);
    } else if (angle < 0x30) {
        STATIC_TEXT(DAT_0076c0c4, DAT_0076c0d0, 4, FUN_0048f190, "translateWindDirectionSW")
        from.ref(&DAT_0076c0c4);
    } else if (angle < 0x50) {
        STATIC_TEXT(DAT_0076c0c0, DAT_0076c0d0, 8, FUN_0048f160, "translateWindDirectionW")
        from.ref(&DAT_0076c0c0);
    } else if (angle < 0x70) {
        STATIC_TEXT(DAT_0076c0bc, DAT_0076c0d0, 0x10, FUN_0048f130, "translateWindDirectionNW")
        from.ref(&DAT_0076c0bc);
    } else if (angle < 0x90) {
        STATIC_TEXT(DAT_0076c0b8, DAT_0076c0d0, 0x20, FUN_0048f100, "translateWindDirectionN")
        from.ref(&DAT_0076c0b8);
    } else if (angle < 0x92) {
        STATIC_TEXT(DAT_0076c0b4, DAT_0076c0d0, 0x40, FUN_0048f0d0, "translateWindDirectionNE")
        from.ref(&DAT_0076c0b4);
    } else if (angle < 0xd0) {
        STATIC_TEXT(DAT_0076c0b0, DAT_0076c0d0, 0x80, FUN_0048f0a0, "translateWindDirectionE")
        from.ref(&DAT_0076c0b0);
    } else {
        STATIC_TEXT(DAT_0076c0a8, DAT_0076c0ac, 1, FUN_0048f070, "translateWindDirectionSE")
        from.ref(&DAT_0076c0a8);
    }
    append(*out, ' ');
    out->append(from.field_0->field_c);
    from.release();
}

// Whether an object is of a kind
static __forceinline int is_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

// A slot's list given an object, made if there's none
static __forceinline void add_to(Type_00455890 *slot, Class_0073d150 *object)
{
    if (!slot->field_0)
        slot->field_0 = (Class_0072bcd4 *)new_array((Class_0072b384 *)0);
    add(slot->field_0, object);
}

static __forceinline Class_0072b6fc *at(const Type_00455890 *slot, int i)
{
    return (Class_0072b6fc *)slot->field_0->field_4[i];
}

// What's selected in each level rid of what's gone, hidden or in another
// level. A building of the kind 0x1a gives its place to the vehicle on its
// tile, if there's one.
void Class_00730f90::FUN_0047efc0()
{
    int changed = 0;
    for (int level = 0; level < 4; level++) {
        int i = -1;
        Class_0073d150 *instead = 0;
        while (List<ByDeleting>::next_live(field_c[level].field_0, i)) {
            Class_0072b6fc *object;
            start(object, at(&field_c[level], i));
            if (!(object->field_4 & 2)
                    && !(is_kind(object, 0x20101)
                         && ((Class_00733594 *)object)->FUN_004c2f70())
                || !(object->field_4 & 4) && !is_kind(object, 0x20101)
                || !object->FUN_0054b6c0(bit_of(field_8)) && !is_kind(object, 0x20101)
                || object->FUN_00477690()->FUN_004c82c0() != level) {
                object->FUN_00410640(0, 1);
                field_c[level].FUN_0056cbf0(i);
                i--;
                if (level == field_1c)
                    changed = 1;
                if (is_kind(object, 0x10101) && object->field_10[0x7c / 4] == 0x1a
                    && object->FUN_0054b6c0(bit_of(field_8))) {
                    Type_004127b0 place(&object->field_28);
                    FUN_00549010(place.field_0 >> 8, place.field_2 >> 8, place.field_4 >> 13,
                                 &instead);
                    if (!instead || !is_kind(instead, 0x10101))
                        clear(instead, DAT_00730f8c);
                }
            }
            release(object);
        }
        if (instead) {
            Class_0072bcd4 *array = field_c[level].field_0;
            if (array && array->field_8 > 0) {
                Class_0073d150 **gone = (Class_0073d150 **)array->field_4;
                for (int count = array->field_8; count--; gone++)
                    Inline::let_go(gone);
                array->field_8 = 0;
            }
            add_to(&field_c[level], instead);
            ((Class_0072b6fc *)instead)->FUN_00410640(1, 1);
            if (DAT_00a3d258) {
                int shown = DAT_00a3d258->FUN_004f3350();
                if (shown == 1)
                    FUN_00652a70(1);
                else if (shown == 2)
                    FUN_00652a70(0);
            }
            let_go(instead);
        }
    }
    if (changed)
        FUN_00489f80(0, 0, 1);
}

// An element let go of, and the list once it's empty
static __forceinline void drop_at(Type_00455890 *slot, int i)
{
    List<ByDeleting>::remove_at(slot->field_0, i);
    if (slot->field_0->field_8 == 0)
        FUN_0056d130(&slot->field_0);
}

// In the levels whose bits are set in +0x2d4, what's selected now that an
// object may be another player's: of several, those of others are no longer;
// one alone stays, selected again
void Class_00730f90::FUN_0047fa20()
{
    for (int level = 0; level < 4; level++) {
        Type_00455890 *slot = &field_c[level];
        if (field_2d4 & 1 << level && slot->field_0) {
            if (slot->field_0->field_8 > 1) {
                int i = -1;
                int told = 0;
                while (List<ByDeleting>::next_live_at(slot->field_0, i)) {
                    if (bit_of(at(slot, i)->FUN_00477690()) != bit_of(field_8)) {
                        if (!told && level == field_1c) {
                            told = 1;
                            FUN_00489e10(0);
                        }
                        at(slot, i)->FUN_00410640(0, 1);
                        drop_at(slot, i);
                        i--;
                    }
                }
                if (level == field_1c) {
                    if (!told)
                        FUN_00489e10(0);
                    FUN_00489f80(1, 0, 0);
                }
            } else {
                int i = -1;
                if (List<ByDestructor>::next_live_at(slot->field_0, i) && level == field_1c) {
                    Class_0072b6fc *object;
                    start(object, at(slot, i));
                    FUN_00489e10(0);
                    at(slot, i)->FUN_00410640(0, 1);
                    drop_at(slot, i);
                    FUN_00489f80(1, 0, 0);
                    FUN_00489e10(0);
                    object->FUN_00410640(1, 1);
                    add_to(slot, object);
                    FUN_00489f80(1, 0, 0);
                    release(object);
                }
            }
        }
    }
}

// --- each tick --------------------------------------------------------------

// The window at +0x334 closed and what it was for let go of, inline
__forceinline void Class_00730f90::close_window()
{
    if (field_340 > 0) {
        field_340 = 0;
        clear_window(field_2cc);
        if (field_334 && field_334->FUN_00546c50_s3())
            field_334->FUN_0063aa60();
        clear_window(field_334);
    }
}

// The buildings no longer live (their object's bit 1) taken out
static __forceinline void tidy(Class_00731034 *array)
{
    int count = array->field_8;
    for (int i = 0; i < count;) {
        if (!(array->field_4[i].field_0->field_4 & 2)) {
            array->remove_at_out(i);
            count--;
        } else
            i++;
    }
}

STATIC_STRING(DAT_0076cb88, FUN_0047e940)
STATIC_STRING(DAT_0076cb84, FUN_0047e910)
STATIC_STRING(DAT_0076cb80, FUN_0047e8e0)
extern "C" BYTE DAT_0076cb8c;

int Class_00730f90::FUN_0047e0b0(int a)
{
    if (FUN_0040b030() && OPEN() && DIALOG(20))
        return 1;
    if (field_20) {
        field_20 = 0;
        if (DAT_00a3ea10 & 4)
            FUN_004939c0();
        else {
            START_STATIC(DAT_0076cb88, DAT_0076cb8c, 1, FUN_0047e940)
            START_STATIC(DAT_0076cb84, DAT_0076cb8c, 2, FUN_0047e910)
            if (FUN_00494040(&DAT_0076cb88)) {
                const GUID *id = file_id_update(DAT_0076cb88.field_0->field_c);
                give_first(field_8->field_1c, id);
            }
            if (FUN_00494330(&DAT_0076cb84)) {
                const GUID *id = file_id_update(DAT_0076cb84.field_0->field_c);
                give_second(field_8->field_1c, id);
            }
        }
        if (DAT_00745714)
            FUN_00652810(1);
        else
            FUN_00652810(0);
        if (DAT_00745718)
            FUN_00652910(1);
        else
            FUN_00652910(0);
    }
    int begun = 0;
    if (field_2e4 >= 0 && field_2e4-- <= 0) {
        field_2e4 = -1;
        begun = 1;
        field_230 = 0;
        field_3c.FUN_0053d590();
        field_228 = 0;
    }
    if (!(DAT_00a3ea10 & 4) || field_818)
        field_250.start();
    field_288.FUN_004b89c0();
    if (field_230-- <= 0) {
        field_230 = 15;
        FUN_0048dcc0();
    }
    field_3c.FUN_0053d5a0();
    if (field_2d0) {
        FUN_0047fa20();
        field_2d0 = 0;
        field_2d4 = 0;
    }
    if (field_2d8 >= 0 && field_2d8-- <= 0) {
        field_3c.FUN_0053dd60(field_2dc);
        field_2dc = 0;
        field_2d8 = -1;
    }
    if (field_228-- <= 0) {
        field_228 = 15;
        FUN_0047efc0();
        FUN_0047f3e0();
        tidy(&field_e8);
        field_2f0->FUN_004e25c0();
        if (field_2f4)
            field_2f4->FUN_004ee000();
        field_2f8->FUN_004eec70();
        if (field_2fc)
            field_2fc->FUN_004efd70();
        if (field_300)
            field_300->FUN_004f0c90();
        if (DAT_00a3d258)
            DAT_00a3d258->FUN_004f2c40();
        // An offer of an alliance shown, once no dialog is
        if (field_22c > 0)
            field_22c--;
        else if (field_8->field_8->field_6e && !OPEN()) {
            close_window();
            clear_window(field_2e8);
            Class_00734bec *dialog = (Class_00734bec *)FUN_006f32e0(0x6c);
            dialog = dialog ? dialog->FUN_00518da0() : 0;
            dialog->FUN_00518df0(field_8->field_8->FUN_00470340());
            set_window(field_2e8, (Class_0073b1bc *)dialog);
        }
        if (OPEN() && DIALOG(17)) {
            const Class_00730a1c *player = field_8->field_8;
            if (!(player->field_6e & (1 << ((Class_00734bec *)field_2e8)->FUN_0062f4c0()))) {
                field_2e8->FUN_006278e0(-1);
                clear_window(field_2e8);
            }
        }
        if (field_2e8) {
            if (field_2e8->FUN_00546c50_s3()) {
                if (DIALOG(12))
                    ((Class_00734818 *)field_2e8)->FUN_0050c860();
                else if (DIALOG(14))
                    ((Class_00734a04 *)field_2e8)->FUN_00513bb0();
                else if (DIALOG(16))
                    ((Class_00734b54 *)field_2e8)->FUN_00517740();
                else if (DIALOG(18))
                    ((Class_00734c84 *)field_2e8)->FUN_00519660();
                else if (DIALOG(10))
                    ((Class_00734658 *)field_2e8)->FUN_004f9040();
            } else
                clear_window(field_2e8);
        }
        START_STATIC(DAT_0076cb80, DAT_0076cb8c, 4, FUN_0047e8e0)
        int money = field_8->field_48;
        if (money != field_318) {
            field_318 = money;
            FUN_00408c50(&DAT_0076cb80, "%d", money);
            ((Class_0073badc *)child(DAT_00a3d254, 0x2110))->FUN_0062b8c0(&DAT_0076cb80);
        }
        money = field_8->FUN_004ce120();
        if (money != field_31c) {
            field_31c = money;
            FUN_00408c50(&DAT_0076cb80, "%d", money);
            ((Class_0073badc *)child(DAT_00a3d254, 0x2111))->FUN_0062b8c0(&DAT_0076cb80);
        }
        FUN_0047e970();
    }
    if (begun)
        FUN_00652db0(1);
    return 1;
}
