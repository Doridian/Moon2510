// The setup of a game between machines (src/gamesetup.h), the game's side:
// what its pages do as their time comes and things are chosen, and the
// messages the machines send each other. What carries them is behind
// src/network.h.
#include <windows.h>
#include <string.h>
#include "gamesetup.h"
#include "sessiongame.h"
#include "network.h"
#include "names.h"
#include "looks.h"
#include "stream.h"
#include "views.h"
#include "game.h"

extern "C" int DAT_00a3ea10;            // bits: 0-3 what the machine is, 4 the host, 5 a guest
extern "C" PlayersArray DAT_00a3e9e8;   // the session's players
extern "C" int DAT_00a3d158;            // how often the host told the others of the state
extern "C" Type_006fe590 DAT_0075a028;  // the empty one
extern "C" Class_0073c898 **DAT_00a3d2ec;   // the looks
extern "C" Type_006fe590 DAT_00789da8;  // the player's name, of bytes
extern "C" LSType_00715ff0 DAT_00789db4;    // and of UTF-16
extern "C" int DAT_00a3d170;            // on and off each half second, for names that blink,
extern "C" DWORD DAT_00a3d174;          // and when it last changed
extern "C" int DAT_00a3d178;            // counts to 5 for the line that blinks
extern "C" GUID DAT_00a3d160;           // the host's program's id
extern "C" int DAT_00740f20;            // the ticks a second,
extern "C" int DAT_00a3e9d0;            // and what the commands 0xad
extern "C" int DAT_00a3e9d4;            // and 0xac set
extern "C" void __stdcall FUN_0069ed10(int a);      // the latter's
extern "C" void __stdcall FUN_0040b260(int rate);
extern "C" int __stdcall FUN_0063cc90(Type_0046a2b0 *start, int host);     // the game started
extern "C" int __stdcall FUN_00698450(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" int __cdecl _wcsnicmp(const WCHAR *a, const WCHAR *b, size_t count);
extern "C" const WCHAR LSDAT_0077ae2c[];    // empty
extern "C" const WCHAR LSDAT_00764114[];    // a number as it's written
extern "C" const WCHAR LSDAT_00770ee4[];    // how a line of another colour begins,
extern "C" const WCHAR DAT_00751f04[];  // and one of that
extern "C" const WCHAR DAT_00751fb4[];  // a place's name when its script has none
extern "C" const char DAT_00751f90[];   // the texts' keys: a guest lacks nothing,
extern "C" const char DAT_00751fb8[];   // a file comes,
extern "C" const char DAT_00751fd8[];   // there aren't players enough,
extern "C" const char DAT_00751ff8[];   // the game starts
extern "C" const char DAT_00751e50[];   // a place that's free,
extern "C" const char DAT_00751e30[];   // one that's closed,
extern "C" const char DAT_00751e04[];   // the races,
extern "C" const char DAT_00751f24[];   // and whether to leave
extern "C" const char DAT_00751f54[];   // what the matchmaker is told: a session open,
extern "C" const char DAT_00751f3c[];   // one joined,
extern "C" const char DAT_00751f84[];   // and left
extern "C" const char DAT_0075201c[];   // what a file's name gets if there's one already
extern "C" GUID DAT_00a3e938;           // the session's id,
extern "C" Type_006fe590 DAT_00a3e690;  // its name
extern "C" Type_006fe590 DAT_00a3e694;  // and the room's
extern "C" Type_006fe590 *__stdcall FUN_00698820(Type_006fe590 *out, const char *text, int a);
                                        // a text as the matchmaker's lines have it
extern "C" int DAT_00759f2c;            // the time
extern "C" SessionsArray DAT_00a3e988;  // the sessions found

class Class_0073ccc0 { public: static const Vftable vftable; };
SessionsArray *SessionsArray::FUN_0069ff40(unsigned flags)
{
    set_vftable(this, &Class_0073ccc0::vftable);
    if (field_4) {
        Type_0064cee0 *session = field_4;
        for (int count = field_8; count; count--, session++) {
            session->field_50.release();
            session->field_50.field_0 = 0;
        }
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" const char DAT_00751f6c[];   // the sound of a line come
extern "C" void __stdcall FUN_00494620(Class_007309d0 *ids);    // the ids of the game's files
extern "C" void __stdcall FUN_0069ec00(LSClass_00751158 *out);  // the lines come from others
extern "C" int __stdcall FUN_0068e270(Class_0073b8b0 *list, const WCHAR *text, int colour);

extern "C" Sound *__stdcall FUN_006762a0(const char *name);     // a reference held

enum {
    MAPS_ID = 0x511,                    // the page's: the maps' list,
    KINDS_ID = 0x524,                   // the kinds of game's box,
    BY_MAP_ID = 0x553,                  // whether the races are the map's,
    DOWNLOAD_ID = 0x56e,                // whether files that are missing may come,
    MISSING_ID = 0x599,                 // that one is,
    LINES_ID = 0x55c                    // and what the players say
};

// The messages, by what follows the sender and the message
enum {
    SETUP_CHOICE = 1,                   // two bytes: a place and a race
    SETUP_TRANSFER = 2,                 // a file's id and the transfer's bits
    SETUP_NUMBER = 4,                   // a number; 0x10 and 0x20 too
    SETUP_STOP = 8,                     // nothing: no file is to come
    SETUP_NUMBER_10 = 0x10,
    SETUP_ALIVE = 0x20,
    SETUP_FILES = 0x40                  // the ids of the files the player has
};

// The state the host sends: what its game's bits say, besides bit 0,
enum {
    STATE_STARTS = 2,
    STATE_CANCELLED = 4,
    STATE_WAITS = 8                     // for the guests, that nothing is missing
};

// and what it says to a player after it, by its number
enum {
    SAY_COMES = 1,                      // a file comes: the transfer, its bits and the name
    SAY_SEND = 2,                       // a file is asked for, by its id
    SAY_STOP = 3,                       // a transfer isn't wanted
    SAY_COMES_AGAIN = 4,                // 1 with the id before the name
    SAY_FILES = 5                       // its files are asked for
};

static __forceinline unsigned __int64 now()
{
    SYSTEMTIME system;
    union {
        FILETIME file;
        unsigned __int64 value;
    } time;
    GetSystemTime(&system);
    SystemTimeToFileTime(&system, &time.file);
    return time.value;
}

static __forceinline Class_0073b744 *box(Class_0073b1bc *page, int id)
{
    return (Class_0073b744 *)page->FUN_0062a140(id);
}

static __forceinline void construct_ids(Class_007309d0 *ids)
{
    set_vftable(ids, &Class_007309d0::vftable);
    ids->field_4 = 0;
    ids->field_10 = 0;
    ids->field_c = 0;
    ids->field_8 = 0;
}

// Whose the transfers' number is: the machine it comes to
static __forceinline int taker(const Type_0064d4c0 *transfer)
{
    return transfer->field_18 & 0x100 ? DAT_00a3ea14 : transfer->field_10;
}

BYTE Type_00644e90::FUN_006456c0(Class_0073b1bc *page)
{
    if (!FUN_0063d070(page, 1)) {
        field_0 = 0x200;
        return 0;
    }
    ((Class_0073b8b0 *)page->FUN_0062a140(MAPS_ID))->FUN_00634dc0(0);
    if (!FUN_00646570(page, 0))
        return 0;
    // The host's own files, those with a name, are the first player's
    Class_007309d0 ids;
    construct_ids(&ids);
    FUN_00494620(&ids);
    {
        Type_0064db90 own;
        own.field_0 = DAT_00a3ea14;
        own.field_4 = 1;
        Type_006fe590 name;
        name.copy(&DAT_0075a028);
        for (int i = ids.field_8 - 1; i >= 0; i--) {
            Type_006fe590 its;
            DAT_00759f58.FUN_006f7a70(&its, &ids.field_4[i]);
            name.ref(&its);
            its.release();
            if (name.field_0->field_8) {
                int index = own.field_8.field_8;
                own.field_8.FUN_004741c0(index + 1, -1, 1);
                own.field_8.field_4[index] = ids.field_4[i];
            }
        }
        if (own.field_8.field_8) {
            int index = field_27c.field_8;
            field_27c.FUN_0064d630(index + 1, -1, 1);
            Type_0064db90 *its = &field_27c.field_4[index];
            its->field_0 = own.field_0;
            its->field_8.FUN_004741c0(own.field_8.field_8, -1, 1);
            GUID *to = its->field_8.field_4;
            const GUID *from = own.field_8.field_4;
            for (int count = own.field_8.field_8; count; count--)
                *to++ = *from++;
        }
        field_0 = 0;
        field_320 = now();
        DAT_00a3d158 = 0;
        name.release();
    }
    destruct_ids(&ids);
    return 1;
}

BYTE Type_00644e90::FUN_006461c0(Class_0073b1bc *page)
{
    if ((DAT_00a3ea10 & 0x400000) && field_330 == 6) {
        field_330 = -1;
    } else if ((field_0 & 0x200) || ((field_0 & 0x400) && field_318 != -1)) {
        field_330 = 6;
    } else {
        if (field_0 & 0x40)
            return 0;
        if (field_0 & 0x400)
            return 0;
        LSClass_00751158 lines;
        set_vftable(&lines, &LSClass_0074fc38::vftable);
        lines.field_4 = 0;
        lines.field_10 = 0;
        lines.field_c = 0;
        lines.field_8 = 0;
        FUN_0069ec00(&lines);
        if (lines.field_8) {
            Class_0073b8b0 *list = (Class_0073b8b0 *)page->FUN_0062a140(LINES_ID);
            for (int i = 0; i < lines.field_8; i++)
                FUN_0068e270(list, lines.field_4[i].field_0->field_c, 1);
            if (list->field_78.field_8)
                list->FUN_00633b60(list->field_78.field_8 - 1);
            if (field_0 & 0x100) {
                Sound *sound = FUN_006762a0(DAT_00751f6c);
                if (sound) {
                    FUN_006756a0(sound);
                    sound->FUN_00676180();
                }
            }
        }
        lines.destruct();
        return 1;
    }
    page->FUN_0062aff0(0, 0x85, 0);
    return 0;
}

BYTE Type_00644e90::FUN_00646310(Class_0073b1bc *page)
{
    if (now() - DAT_00a3e9e0 > 450000000) {         // 45 seconds
        now();
        now();
        now();
        lose(6);
        now();
        page->FUN_0062aff0(0, 0x85, 0);
        return 0;
    }
    if (now() - field_320 >= 30000000) {            // 3 seconds
        if (!FUN_0064b080(SETUP_ALIVE, page, &field_340))
            return 0;
        field_320 = now();
    }
    return FUN_006431d0(page) != 0;
}

BYTE Type_00644e90::FUN_00646460(Class_0073b1bc *page)
{
    WaitForSingleObject(DAT_00a3e9b4, INFINITE);
    int changed = FUN_00643920(page);
    if (field_0 & 0x40) {
        page->FUN_006278e0(-1);
        return 1;
    }
    int told = 0;
    if (now() - field_320 >= 50000000 || changed || DAT_00a3e9dc) {     // 5 seconds
        field_320 = now();
        FUN_006423d0(page, (field_0 & 0x100 | 0xc0) >> 6, 0);
        DAT_00a3d158++;
        told = 1;
    }
    FUN_00641d90(page, told);
    DAT_00a3e9dc = 0;
    if (!(field_0 & 0x40))
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    return 1;
}

// The transfers of a kind given up, and the bits that say one is sent
static __forceinline void give_up(Type_00644e90 *setup, DWORD kinds)
{
    Class_0073c714 &transfers = setup->field_268;
    for (int i = transfers.field_8 - 1; i >= 0; i--) {
        Type_0064d4c0 *transfer = &transfers.field_4[i];
        if (transfer->field_18 & kinds) {
            FUN_00697ce0(transfer->field_14, taker(transfer));
            transfers.remove_at(i);
        }
    }
    int sent = 0;
    while (sent < transfers.field_8 && !(transfers.field_4[sent].field_18 & 0x100))
        sent++;
    if (sent >= transfers.field_8)
        setup->field_0 = setup->field_0 & ~8 | 0x10;
}

BYTE Type_00644e90::FUN_00646570(Class_0073b1bc *page, int a)
{
    int races[PLACES + 1];
    int i;
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        int place = 0;
        while (place < PLACES && field_2cc[place] != DAT_00a3e9e8.field_4[i].field_0)
            place++;
        races[i] = place < PLACES && field_290[place] == 0x100
                       ? box(page, RACES_ID + place)->field_6c->selection() : 0;
    }
    FUN_0063f480(page, a);
    give_up(this, 6);
    memset(field_2cc, 0, sizeof field_2cc);
    for (i = 0; i < DAT_00a3e9e8.field_8 && field_290[i] != -1; i++) {
        field_290[i] = 0x100;
        field_2cc[i] = DAT_00a3e9e8.field_4[i].field_0;
        box(page, RACES_ID + i)->FUN_006391b0(races[i]);
    }
    field_320 = 0;
    return 1;
}

BYTE Type_00644e90::FUN_00646770(Class_0073b1bc *page, int a)
{
    FUN_0063f8d0(page, a);
    give_up(this, 1);
    return 1;
}

BYTE Type_00644e90::FUN_00646850(Class_0073b1bc *page, int a, int b)
{
    int i;
    FUN_0063fd60(page, a, b);
    if (FUN_006ce3a0(field_e4, 9)) {
        for (i = 0; i < PLACES; i++)
            if (field_290[i] >= 0x100
                && DAT_00a3e9e8.field_4[field_290[i] - 0x100].field_0 != DAT_00a3ea14)
                box(page, RACES_ID + i)->FUN_0062b220(0);
    }
    int by_map = field_e4 && !FUN_006ce3a0(field_e4, 9);
    int show = ((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d460() && by_map ? 0 : 5;
    int start = 0;
    for (i = 0; i < PLACES && field_290[i] >= 0; i++, start++) {
        if (by_map) {
            while (!(field_20.field_0.field_24[start].field_4 & 1))
                start++;
            box(page, PLAYERS_ID + i)
                ->FUN_006391b0(field_20.field_0.field_24[start].field_4 >> 2 & 3);
        }
        if (show == 0 || field_290[i] > 1 && field_290[i] <= 0x100)
            box(page, RACES_ID + i)->FUN_0062b3e0(show);
    }
    return 1;
}

BYTE Type_00644e90::FUN_00646eb0(Class_0073b1bc *page, int place)
{
    if (field_290[place] == 0) {
        int own = 0;
        while (own < DAT_00a3e9e8.field_8 && DAT_00a3e9e8.field_4[own].field_0 != DAT_00a3ea14)
            own++;
        int was = 0;
        while (was < PLACES && field_290[was] != -1 && field_290[was] != own + 0x100)
            was++;
        int race = 0;
        if (was < PLACES && field_290[was] != -1 && was >= 0)
            race = box(page, RACES_ID + was)->field_6c->selection();
        BYTE choice[2];
        choice[0] = place;
        choice[1] = race;
        if (!FUN_0064b080(SETUP_CHOICE, page, choice))
            return 0;
        field_320 = now();
    }
    return 1;
}

BYTE Type_00644e90::FUN_00647800(Class_0073b1bc *page)
{
    if ((DAT_00a3ea10 & 0xf) == 4) {
        int show = ready(page) ? 0 : 5;
        for (int i = 0; i < PLACES && field_290[i] != -1; i++)
            if (field_290[i] > 1)
                box(page, RACES_ID + i)->FUN_0062b3e0(show);
        field_320 = 0;
    } else if ((DAT_00a3ea10 & 0xf) == 5) {
        // A guest can't: it's as it was
        int on = ((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d460();
        ((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d470(on == 0);
    }
    return 1;
}

BYTE Type_00644e90::FUN_00647900(Class_0073b1bc *page, int tell)
{
    for (int i = 0; i < field_268.field_8; i++) {
        if (field_268.field_4[i].field_18 & 0x200) {
            FUN_00697ce0(field_268.field_4[i].field_14, DAT_00a3e9e8.field_4[0].field_0);
            Type_006fe590 name;
            FUN_006f6150(DAT_00759f58.FUN_006f7a70(&name, &field_268.field_4[i].field_0)
                             ->field_0->field_c);
            name.release();
            field_268.remove_at(i);
            i--;
        }
    }
    if (tell && !FUN_0064b080(SETUP_STOP, page, 0))
        return 0;
    field_0 &= ~6;
    return 1;
}

void Type_00644e90::FUN_00649c70(int player)
{
    for (int i = field_268.field_8 - 1; i >= 0; i--) {
        Type_0064d4c0 *transfer = &field_268.field_4[i];
        if ((transfer->field_18 & 0x100) && transfer->field_10 == player) {
            FUN_00697ce0(transfer->field_14, DAT_00a3ea14);
            field_268.remove_at(i);
        }
    }
    if (field_268.field_8 == 0 && (field_0 & 8))
        field_0 &= ~8;
    field_0 = 0x10;
}

void Type_00644e90::FUN_0064a1c0(int player, int transfer)
{
    for (int i = 0; i < field_268.field_8; i++) {
        Type_0064d4c0 *its = &field_268.field_4[i];
        if (its->field_10 != player || !(its->field_18 & 0x200))
            continue;
        if (its->field_1c == 0) {
            FUN_006974e0(transfer, player, 0);
            field_268.field_4[i].field_14 = transfer;
            field_268.field_4[i].field_1c = 1;
        } else if (its->field_1c == 1 || its->field_1c == 2) {
            FUN_00697ce0(its->field_14, its->field_10);
            FUN_006974e0(transfer, player, 0);
            field_268.field_4[i].field_14 = transfer;
            field_268.remove_at(i);
        }
        return;
    }
}

void Type_00644e90::FUN_0064a2b0(int player)
{
    for (int i = 0; i < field_268.field_8; i++) {
        Type_0064d4c0 *transfer = &field_268.field_4[i];
        if (transfer->field_10 == player && (transfer->field_18 & 0x100)
            && (transfer->field_1c == 1 || transfer->field_1c == 3)) {
            transfer->field_1c = 2;
            FUN_006972a0(field_268.field_4[i].field_14);
            return;
        }
    }
}

int Type_00644e90::FUN_0064b080(int message, Class_0073b1bc *page, const void *data)
{
    unsigned char *bytes = 0;
    int size = 0;
    Class_0073d0a0 *memory = (Class_0073d0a0 *)FUN_006f32e0(sizeof(Class_0073d0a0));
    if (memory) {
        size = 0;
        bytes = 0;
        memory = memory->FUN_006f5250(&bytes, &size, 0x6002, -1, 0);
    }
    Class_0073cfb0 stream;
    stream.FUN_006eee00(memory);
    int sender = DAT_00a3ea14;
    stream.FUN_006f4990(&sender, 4);
    int kind = message;
    stream.FUN_006f4990(&kind, 4);
    DWORD value;
    switch (message) {
    case SETUP_CHOICE: {
        BYTE one = ((const BYTE *)data)[0];
        stream.FUN_006f4990(&one, 1);
        one = ((const BYTE *)data)[1];
        stream.FUN_006f4990(&one, 1);
        break;
    }
    case SETUP_TRANSFER:
        stream.FUN_006f4990(data, sizeof(GUID));
        value = ((const Type_0064d4c0 *)data)->field_18 & 0x9f;
        stream.FUN_006f4990(&value, 4);
        break;
    case SETUP_NUMBER:
    case SETUP_NUMBER_10:
    case SETUP_ALIVE:
        value = *(const DWORD *)data;
        stream.FUN_006f4990(&value, 4);
        break;
    case SETUP_FILES: {
        Type_006fe590 name;
        name.copy(&DAT_0075a028);
        Class_007309d0 ids;
        construct_ids(&ids);
        FUN_00494620(&ids);
        for (int i = ids.field_8 - 1; i >= 0; i--) {
            Type_006fe590 its;
            DAT_00759f58.FUN_006f7a70(&its, &ids.field_4[i]);
            name.ref(&its);
            its.release();
            if (!name.field_0->field_8) {
                int move = ids.field_8 - i - 1;
                if (move)
                    memcpy(&ids.field_4[i], &ids.field_4[i + 1], move * sizeof(GUID));
                ids.field_8--;
            }
        }
        value = ids.field_8;
        stream.FUN_006f4990(&value, 4);
        for (int j = 0; j < ids.field_8; j++)
            stream.FUN_006f4990(&ids.field_4[j], sizeof(GUID));
        destruct_ids(&ids);
        name.release();
        break;
    }
    }
    stream.FUN_006eef90();
    if (bytes) {
        if (!FUN_00696a20(bytes, size)) {
            FUN_0071e2bc(bytes);
            lose(6);
            page->FUN_0062aff0(0, 0x85, 0);
            if (field_334) {
                field_334->FUN_006278e0(-1);
                field_334 = 0;
            }
            stream.FUN_006eeed0();
            return 0;
        }
        FUN_0071e2bc(bytes);
    }
    stream.FUN_006eeed0();
    return 1;
}

// What the connection says of a transfer (called back by it): the host's
// page or a guest's is told
extern "C" int __stdcall FUN_00640f10(int transfer, int player, int over)
{
    switch (DAT_00a3ea10 & 0xf) {
    case 4:
        DAT_00a3ce10.FUN_006486f0(transfer, player, over);
        break;
    case 5:
        DAT_00a3ce10.FUN_00648950(transfer, player, over);
        break;
    }
    return 0;
}

// --- the transfers ------------------------------------------------------------

enum {
    TRANSFER_KIND = 0x9f,               // 1 the game's kind, 2 the map, 4 its .lnd, 8 a computer
                                        // player's script, 0x10 what a guest has and the host lacks
    TRANSFER_SENT = 0x100,
    TRANSFER_COMES = 0x200
};

// A file's id is the index's name for it
static __forceinline void remove_file(const GUID *id)
{
    Type_006fe590 path;
    FUN_006f6150(DAT_00759f58.FUN_006f7a70(&path, id)->field_0->field_c);
    path.release();
}

// The title the index has for a file, or 0. The index holds it too
static __forceinline const char *title_of(const GUID *id)
{
    Type_006fe590 path;
    const char *file = DAT_00759f58.FUN_006f7a70(&path, id)->field_0->field_c;
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    const char *title;
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        title = 0;
        entry.FUN_00408670();
    } else {
        title = entry.field_c.field_0->field_c;
        entry.FUN_00408670();
    }
    path.release();
    return title;
}

// A file as it's shown: its title in the player's language, or its name
static __forceinline void show_name(LSType_00715ff0 *out, Type_006fe590 *key, const GUID *id,
                                    const Type_006fe590 *path)
{
    key->assign(title_of(id));
    if (key->field_0->field_8 == 0) {
        LSType_00715ff0 wide;
        path->LS_00717dd0(&wide);
        out->ref(&wide);
        wide.release();
    } else {
        look_up_text(out, key->field_0->field_c);
    }
}

int Type_00644e90::FUN_006486f0(int number, int player, int over)
{
    int i = 0;
    if (player == DAT_00a3ea14) {
        while (i < field_268.field_8 && (field_268.field_4[i].field_14 != number
                                         || !(field_268.field_4[i].field_18 & TRANSFER_SENT)))
            i++;
        if (i < field_268.field_8) {
            if (!over) {
                // It can be sent: it's asked for by the player's index
                Type_0064d4c0 *transfer = &field_268.field_4[i];
                int index = 0;
                while (index < DAT_00a3e9e8.field_8
                       && DAT_00a3e9e8.field_4[index].field_0 != transfer->field_10)
                    index++;
                if (index < DAT_00a3e9e8.field_8) {
                    transfer->field_14 = FUN_00697020(&transfer->field_0, index);
                    field_268.field_4[i].field_1c = 3;
                }
            } else {
                field_268.remove_at(i);
                if (!field_268.any(TRANSFER_SENT))
                    field_0 &= ~8;
            }
        }
    } else {
        while (i < field_268.field_8 && (field_268.field_4[i].field_14 != number
                                         || field_268.field_4[i].field_10 != player))
            i++;
        if (i < field_268.field_8) {
            if ((field_268.field_4[i].field_18 & TRANSFER_COMES) && !over)
                remove_file(&field_268.field_4[i].field_0);
            field_268.remove_at(i);
            if (!field_268.any(TRANSFER_COMES))
                field_0 &= ~4;
        }
    }
    field_0 |= 0x10;
    return 1;
}

int Type_00644e90::FUN_00648950(int number, int player, int over)
{
    int i = 0;
    while (i < field_268.field_8 && field_268.field_4[i].field_14 != number)
        i++;
    if (i >= field_268.field_8)
        return 1;
    if (player == DAT_00a3ea14) {
        if (over) {
            field_268.remove_at(i);
            field_0 &= ~8;
        }
        return 1;
    }
    Type_0064d4c0 *transfer = &field_268.field_4[i];
    if (!over) {
        remove_file(&transfer->field_0);
    } else if ((transfer->field_18 & TRANSFER_KIND) == 8) {
        // A computer player's script: it has a title now
        for (int j = 0; j < field_138.field_8; j++) {
            if (memcmp(&field_138.field_4[j], &transfer->field_0, sizeof(GUID)))
                continue;
            Type_006fe590 path;
            path.copy(&DAT_0075a028);
            Type_006fe590 key;
            key.copy(&DAT_0075a028);
            LSType_00715ff0 name;
            name.field_0 = 0;
            name.init();
            Type_006fe590 its;
            DAT_00759f58.FUN_006f7a70(&its, &field_138.field_4[j]);
            path.ref(&its);
            its.release();
            if (path.field_0->field_8) {
                show_name(&name, &key, &field_138.field_4[j], &path);
                field_224.field_4[j + 3].ref(&name);
            }
            name.release();
            key.release();
            path.release();
            break;
        }
    }
    field_0 = field_0 & ~4 | 0x1010;
    field_268.remove_at(i);
    return 1;
}

void Type_00644e90::FUN_00649e60(Class_0073b1bc *page, int player, int index, GUID *id, DWORD bits)
{
    int i = 0;
    while (i < field_268.field_8 && (field_268.field_4[i].field_10 != player
                                     || !(field_268.field_4[i].field_18 & TRANSFER_SENT)))
        i++;
    if (i < field_268.field_8)
        return;
    Type_0064d4c0 transfer;
    transfer.field_10 = player;
    transfer.field_1c = 1;
    transfer.field_0 = *id;
    transfer.field_20 = 0;
    transfer.field_24 = 0;
    transfer.field_18 = bits | TRANSFER_SENT;
    Type_006fe590 path;
    DAT_00759f58.FUN_006f7a70(&path, id);
    // One held in an archive: the archive goes
    Type_006fe590 other;
    DAT_00759f58.FUN_006f7ba0(&other, path.field_0->field_c);
    const GUID *its = &file_id(other.field_0->field_c, false);
    other.release();
    path.release();
    GUID found = *its;
    if (memcmp(&found, &DAT_0073ded8, sizeof found)) {
        *id = found;
        transfer.field_18 |= 0x80;
    }
    transfer.field_14 = FUN_00697020(id, index);
    field_268.add(transfer);
    field_0 |= 8;
}

void Type_00644e90::FUN_0064ae60()
{
    if (field_0 & 4)
        return;
    Type_006fe590 name;
    name.copy(&DAT_0075a028);
    for (int i = 0; i < field_27c.field_8; i++) {
        Type_0064db90 *its = &field_27c.field_4[i];
        if (its->field_4)
            continue;
        int j = 0;
        while (j < field_268.field_8 && field_268.field_4[j].field_10 != its->field_0)
            j++;
        if (j < field_268.field_8)
            break;
        j = 0;
        while (j < DAT_00a3e9e8.field_8 && DAT_00a3e9e8.field_4[j].field_0 != its->field_0)
            j++;
        if (j >= DAT_00a3e9e8.field_8)
            break;
        for (j = 0; j < field_27c.field_4[i].field_8.field_8; j++) {
            Type_006fe590 path;
            DAT_00759f58.FUN_006f7a70(&path, &field_27c.field_4[i].field_8.field_4[j]);
            name.ref(&path);
            path.release();
            if (name.field_0->field_8 == 0) {
                Type_0064d4c0 transfer;
                transfer.field_10 = field_27c.field_4[i].field_0;
                transfer.field_0 = field_27c.field_4[i].field_8.field_4[j];
                transfer.field_14 = 0;
                transfer.field_20 = 0;
                transfer.field_24 = 0;
                transfer.field_1c = 0;
                transfer.field_18 = TRANSFER_COMES | 0x10;
                field_268.add(transfer);
                field_0 |= 4;
                break;
            }
        }
        if (j >= field_27c.field_4[i].field_8.field_8)
            field_27c.field_4[i].field_4 = 1;
    }
    name.release();
}

void Type_00644e90::FUN_00649b40(Class_0073b1bc *page)
{
    LSType_00715ff0 text;
    text.field_0 = 0;
    text.init();
    look_up_text(&text, DAT_00751fb8);
    for (int i = 0; i < field_268.field_8; i++) {
        DWORD bits = field_268.field_4[i].field_18;
        if (!(bits & TRANSFER_COMES))
            continue;
        switch (bits & TRANSFER_KIND) {
        case 1:
            page->FUN_0062afc0(KINDS_ID, &text);
            break;
        case 2:
        case 4:
            page->FUN_0062afc0(MAPS_ID, &text);
            break;
        }
        DAT_00a3d178++;
        if (DAT_00a3d178 % 5 == 0) {
            DAT_00a3d178 = 0;
            Class_0073b1bc *line = (Class_0073b1bc *)page->FUN_0062a140(MISSING_ID);
            box(page, MISSING_ID)->FUN_0062b3e0(~line->field_64 & 0x4000 ? 0 : 5);
        }
    }
    text.release();
}

// A control's text that doesn't fit gets a tip that shows all of it
extern "C" void __stdcall FUN_00643fb0(Class_0073b310 *control, const LSType_00715ff0 *text)
{
    RECT rect = { 0, 0, 0, 0 };
    if (control->field_5c)
        control->field_5c->FUN_0063aa60();
    if (text->field_0->field_8 == 0)
        return;
    rect = control->field_20;
    SIZE size = FUN_00665980(text->field_0->field_c, 0, DAT_00a3d2ec[2]->found_font_let_go(0), -1,
                             0);
    if (rect.right - rect.left < size.cx) {
        Class_0073c668 *tip = (Class_0073c668 *)FUN_006f32e0(sizeof *tip);
        if (tip)
            tip = tip->FUN_0063a730();
        tip->FUN_0063a850(text->field_0->field_c, &rect, 1, 0, 0, 0);
        control->FUN_0062b4b0(tip);
    }
}

// --- the players' places --------------------------------------------------------

void Type_00644e90::FUN_00649d30(Class_0073b1bc *page, int player, int place, int race)
{
    int i;
    for (i = 0; i < PLACES; i++) {
        if (field_2cc[i] == player) {
            field_2cc[i] = 0;
            field_290[i] = 0;
        }
    }
    if (place < 0)
        return;
    if (field_290[place] != 0) {
        place = 0;
        while (field_290[place] != 0)
            if (++place >= PLACES)
                return;
    }
    if (place >= PLACES)
        return;
    i = 0;
    while (i < DAT_00a3e9e8.field_8 && DAT_00a3e9e8.field_4[i].field_0 != player)
        i++;
    if (i >= DAT_00a3e9e8.field_8 || field_2cc[place])
        return;
    field_2cc[place] = player;
    field_290[place] = 0x100;
    int show = 5;
    if (!field_e4 || FUN_006ce3a0(field_e4, 9))
        box(page, RACES_ID + place)->FUN_006391b0(race);
    else if (((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d460())
        show = 0;
    box(page, RACES_ID + place)->FUN_0062b3e0(show);
}

void Type_00644e90::FUN_00648d80(Class_0073b1bc *page, int missing)
{
    int i;
    int show = ready(page) ? 0 : 5;
    int open = races_open();
    if ((missing & 7) || !field_e4) {
        memset(field_290, -1, PLACES);      // (of its 60 bytes)
        for (i = 0; i < PLACES; i++) {
            box(page, RACES_ID + i)->FUN_0062b3e0(0);
            box(page, PLAYERS_ID + i)->FUN_0062b3e0(0);
        }
        return;
    }
    for (i = 0; i < PLACES; i++) {
        Class_0073b744 *race = box(page, RACES_ID + i);
        int who = field_290[i];
        if (who == 0) {
            page->FUN_0062afc0(PLAYERS_ID + i, &field_224.field_4[0]);
            race->FUN_0062b3e0(0);
        } else if (who == 1) {
            page->FUN_0062afc0(PLAYERS_ID + i, &field_224.field_4[1]);
            race->FUN_0062b3e0(0);
        } else if (who == -1) {
            box(page, PLAYERS_ID + i)->FUN_0062b3e0(0);
            race->FUN_0062b3e0(0);
        } else if (who < 0x100) {
            if (field_224.field_4[who + 1].field_0->field_8) {
                page->FUN_0062afc0(PLAYERS_ID + i, &field_224.field_4[who + 1]);
            } else {
                LSType_00715ff0 name;
                name.field_0 = 0;
                name.make(DAT_00751fb4);
                page->FUN_0062afc0(PLAYERS_ID + i, &name);
                name.release();
            }
            race->FUN_0062b3e0(show);
            race->FUN_0062b220(0);
        } else if (who - 0x100 >= DAT_00a3e9e8.field_8) {
            field_290[i] = 0;
            page->FUN_0062afc0(PLAYERS_ID + i, &field_224.field_4[0]);
            race->FUN_0062b3e0(0);
        } else {
            page->LS_00637670(PLAYERS_ID + i, &DAT_00a3e9e8.field_4[who - 0x100].field_4);
            race->FUN_0062b3e0(show);
            if (DAT_00a3e9e8.field_4[field_290[i] - 0x100].field_0 == DAT_00a3ea14) {
                race->FUN_0062b220(open);
                field_30c = race->field_6c->selection();
            } else {
                race->FUN_0062b220(0);
            }
        }
    }
}

// The first line but the two of a place's box: the player's own name. The line
// is put in out of line, or not (called)
static __forceinline void show_own(Class_0073b744 *who, int called)
{
    Type_006fe590 bytes;
    Type_006fe590 made;
    LSType_00715ff0 text;
    const Type_006fe590 *its;
    bytes.field_0 = 0;
    made.field_0 = 0;
    text.field_0 = 0;
    if (DAT_00a3ea10 & 0x100000) {
        bytes.copy(&DAT_00789da8);
        its = &bytes;
    } else {
        text.copy(&DAT_00789db4);
        its = text.LS_00717cd0(&made);
    }
    Type_006fe590 name;
    name.field_0 = 0;
    name.make(its->field_0->field_c);
    LSType_00715ff0 wide;
    name.LS_00717dd0(&wide);
    LSType_00715ff0 held;
    held.copy(&wide);
    if (called)
        who->field_6c->FUN_004090b0(2, held.field_0->field_c, 0);
    else
        who->field_6c->FUN_006326d0(2, held.field_0->field_c, 0);
    held.release();
    wide.release();
    name.release();
    made.release();
    text.release();
    bytes.release();
}

int Type_00644e90::FUN_00641d90(Class_0073b1bc *page, int now)
{
    if (GetTickCount() - DAT_00a3d174 <= 500) {
        if (!now)
            return 1;
    } else {
        DAT_00a3d170 = DAT_00a3d170 == 0;
        DAT_00a3d174 = GetTickCount();
    }
    int show = ready(page) ? 0 : 5;
    int open = races_open();
    if (((Class_0073b8b0 *)page->FUN_0062a140(MAPS_ID))->selection() < 0)
        return 1;
    for (int i = 0; i < PLACES; i++) {
        Class_0073b744 *who = box(page, PLAYERS_ID + i);
        Class_0073b744 *race = box(page, RACES_ID + i);
        if (~who->field_6c->field_64 & 0x4000)
            continue;
        if (field_290[i] == -1) {
            who->FUN_0062b3e0(0);
            race->FUN_0062b3e0(0);
        } else if (field_290[i] == 0 || field_290[i] == 1) {
            who->field_6c->FUN_006331e0(2);
            show_own(who, 1);
            who->FUN_006391b0(field_290[i]);
            race->FUN_0062b3e0(0);
        } else if (field_290[i] == 0x100) {
            int player = 0;
            while (player < DAT_00a3e9e8.field_8
                   && DAT_00a3e9e8.field_4[player].field_0 != field_2cc[i])
                player++;
            // Its name blinks until it's ready, or as a file goes to it
            int waits = DAT_00a3e9e8.field_4[player].field_18 != 7;
            if (field_0 & 0xc) {
                for (int j = 0; j < field_268.field_8; j++) {
                    if (field_268.field_4[j].field_10 == field_2cc[i]) {
                        waits = DAT_00a3d170;
                        break;
                    }
                }
            }
            LSType_00715ff0 shown;
            shown.copy(&who->field_6c->field_78.field_4[2]);
            const WCHAR *said = shown.field_0->field_c;     // the window has it still
            shown.release();
            int plain = _wcsnicmp(said, LSDAT_00770ee4, 3) == 0;
            who->field_6c->FUN_006331e0(2);
            LSType_00715ff0 its;
            DAT_00a3e9e8.field_4[player].field_4.LS_00717dd0(&its);
            LSType_00715ff0 name;
            name.copy(&its);
            if (plain ? waits || DAT_00a3d170 : waits && DAT_00a3d170) {
                LSType_00715ff0 colour;
                colour.field_0 = 0;
                colour.make(DAT_00751f04);
                LSType_00715ff0 both;
                who->field_6c->FUN_006326d0(
                    2, LS_00716de0(&both, &colour, &name)->field_0->field_c, 0);
                both.release();
                colour.release();
            } else {
                who->field_6c->FUN_006326d0(2, name.field_0->field_c, 0);
            }
            name.release();
            its.release();
            who->FUN_006391b0(2);
            race->FUN_0062b3e0(show);
            race->FUN_0062b220(field_2cc[i] == DAT_00a3ea14 ? open : 0);
        } else {
            who->field_6c->FUN_006331e0(2);
            show_own(who, 0);
            who->FUN_006391b0(field_290[i] + 1);
            race->FUN_0062b3e0(show);
            race->FUN_0062b220(open);
        }
    }
    return 1;
}

void Class_0073b8b0::FUN_004090b0(int index, const WCHAR *text, int colour)
{
    insert(index, text, colour);
}

// --- the state the host sends -----------------------------------------------------

// What's sent, as a record on the stack
struct SessionGame : public Type_0063b7f0 {
    __forceinline SessionGame()
    {
        construct_ids(&field_10);
        field_c = 0;
        field_8 = 0;
        field_0 = 0;
        memset(field_24, 0, sizeof field_24);
        memset(field_60, 0, sizeof field_60);
        field_10.FUN_004741c0(0, -1, 1);
    }
    __forceinline ~SessionGame()
    {
        if (field_c) {
            FUN_0071e2bc(field_c);
            field_c = 0;
        }
        field_10.FUN_004741c0(0, -1, 1);
        destruct_ids(&field_10);
    }
};

// A stream over bytes in memory: read from them, or written to bytes of its own
struct __declspec(novtable) MemoryStream : public Class_0073cfb0 {
    __forceinline MemoryStream(unsigned char **bytes, int *size, unsigned mode)
    {
        Class_0073d0a0 *memory = (Class_0073d0a0 *)FUN_006f32e0(sizeof(Class_0073d0a0));
        if (memory)
            memory = memory->FUN_006f5250(bytes, size, mode, -1, 0);
        FUN_006eee00(memory);
    }
    __forceinline ~MemoryStream() { FUN_006eeed0(); }
};

enum { READ_BYTES = 0x6001, WRITE_BYTES = 0x6002 };

// A name, empty at first and let go of at the end
struct EmptyName : public Type_006fe590 {
    __forceinline EmptyName() { copy(&DAT_0075a028); }
    __forceinline ~EmptyName() { release(); }
};

static __forceinline void add_text(LSClass_0074facc *texts, const LSType_00715ff0 *text)
{
    LSType_00715ff0 held;
    held.copy(text);
    int index = texts->field_8;
    texts->FUN_004095a0(index + 1, -1, 1);
    texts->field_4[index].ref(&held);
    held.release();
}

static __forceinline void add_id(Class_007309d0 *ids, const GUID &id)
{
    int index = ids->field_8;
    ids->FUN_004741c0(index + 1, -1, 1);
    ids->field_4[index] = id;
}

static __forceinline void write_number(Class_0073cfb0 *stream, int value)
{
    stream->FUN_006f4990(&value, 4);
}

static __forceinline void write_text(Class_0073cfb0 *stream, const char *text)
{
    int length = text ? strlen(text) : 0;
    write_number(stream, length);
    if (length)
        stream->FUN_006f4990(text, length);
}

// A file's name, without its directory and what follows a point
static __forceinline void write_name(Class_0073cfb0 *stream, Type_006fe590 *name, const GUID *id)
{
    Type_006fe590 path;
    DAT_00759f58.FUN_006f7a70(&path, id);
    name->ref(&path);
    path.release();
    Type_006fe590 part;
    name->ref(name->FUN_006ff4c0(&part, name->field_0->field_8 - name->FUN_006ff580('\\', -1) - 1));
    part.release();
    Type_006fe590 first;
    name->ref(name->FUN_006ff440(&first, name->FUN_006ff540('.', -1)));
    first.release();
    write_text(stream, name->field_0->field_c);
}

__forceinline int Type_00644e90::receive()
{
    int size;
    while ((size = FUN_00696a70(field_310, field_314)) != 0) {
        if (size <= field_314)
            break;
        FUN_0071e2bc(field_310);
        if (size < field_314 + 0x104)
            size = field_314 + 0x104;
        field_314 = size;
        field_310 = (BYTE *)FUN_006f32e0(size);
    }
    return size;
}

// Where a player is among them, or how many there are
static __forceinline int player_index(int player)
{
    int i = 0;
    while (i < DAT_00a3e9e8.field_8 && DAT_00a3e9e8.field_4[i].field_0 != player)
        i++;
    return i;
}

void Type_00644e90::FUN_0064a8e0(Type_0063b7f0 *game, Class_0073b1bc *page)
{
    int i;
    if (field_e4 && (int)field_e4->field_8.field_0->field_c0 > 0) {
        int size = field_e4->field_8.field_0->field_c0;
        game->field_8 = size;
        game->field_c = (BYTE *)FUN_006f32e0(size);
        memcpy(game->field_c, field_e4->variables(), field_e4->field_8.field_0->field_c0);
    } else {
        game->field_c = 0;
        game->field_8 = 0;
    }
    game->field_0 = 0;
    if (((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d460())
        game->field_0 |= 1;
    for (i = 0; i < PLACES; i++)
        game->field_60[i] = box(page, RACES_ID + i)->field_6c->FUN_00409090();
    GUID kind = DAT_0073ded8;
    GUID map = DAT_0073ded8;
    GUID land = DAT_0073ded8;
    game->field_10.FUN_004741c0(0, -1, 1);
    int line = box(page, KINDS_ID)->field_6c->selection();
    if (line >= 0) {
        kind = field_fc.field_4[line];
        Class_0073b8b0 *maps = (Class_0073b8b0 *)page->FUN_0062a140(MAPS_ID);
        if (maps->selection() >= 0) {
            map = field_e8.field_4[maps->field_c8];
            land = field_20.field_0.field_4;
        }
    }
    add_id(&game->field_10, kind);
    add_id(&game->field_10, map);
    add_id(&game->field_10, land);
    game->field_4 = field_138.field_8;
    for (i = 0; i < field_138.field_8; i++)
        add_id(&game->field_10, field_138.field_4[i]);
    // And the files the players have that the host has now too
    for (i = 0; i < field_27c.field_8; i++) {
        if (!field_27c.field_4[i].field_4)
            continue;
        // looked for among those there were before this player's: two of its
        // own that are the same are both added
        int before = game->field_10.field_8;
        for (int j = 0; j < field_27c.field_4[i].field_8.field_8; j++) {
            const GUID *id = &field_27c.field_4[i].field_8.field_4[j];
            int k = 0;
            while (k < before && memcmp(&game->field_10.field_4[k], id, sizeof *id))
                k++;
            if (k >= before)
                add_id(&game->field_10, *id);
        }
    }
}

// The bits of what's sent
enum {
    SEND_NOW = 2,                       // or only made
    SEND_NO_NEW = 4                     // a player without a place is put out
};

int Type_00644e90::FUN_006423d0(Class_0073b1bc *page, DWORD what, int more)
{
    unsigned char *bytes = 0;
    int result = 0;
    int i, j;
    SessionGame game;
    int size = 0;
    MemoryStream stream(&bytes, &size, WRITE_BYTES);

    // Each player is in one place, and none but those there are
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        int found = 0;
        for (j = 0; j < PLACES; j++) {
            if (field_2cc[j] == DAT_00a3e9e8.field_4[i].field_0) {
                if (found) {
                    field_290[j] = 0;
                    field_2cc[j] = 0;
                } else {
                    found = 1;
                }
            }
        }
        if (found)
            continue;
        if (what & SEND_NO_NEW) {
            FUN_00696f40(i);
            i--;
            continue;
        }
        for (j = 0; j < PLACES; j++) {
            if (field_290[j] == 0) {
                field_290[j] = 0x100;
                field_2cc[j] = DAT_00a3e9e8.field_4[i].field_0;
                if (!field_e4 || FUN_006ce3a0(field_e4, 9))
                    box(page, RACES_ID + j)->FUN_006391b0(0);
                break;
            }
        }
    }
    for (j = 0; j < PLACES; j++) {
        if (field_2cc[j] == 0) {
            if (field_290[j] == 0x100)
                field_290[j] = 0;
        } else if (player_index(field_2cc[j]) >= DAT_00a3e9e8.field_8) {
            field_2cc[j] = 0;
            field_290[j] = 0;
        } else if (field_290[j] != 0x100) {
            field_290[j] = 0x100;
        }
    }
    // Those not heard of for 45 seconds
    for (i = 1; i < DAT_00a3e9e8.field_8; i++) {
        if (now() - DAT_00a3e9e8.field_4[i].field_10 > 450000000) {
            for (j = 0; j < PLACES; j++) {
                if (field_2cc[j] == DAT_00a3e9e8.field_4[i].field_0) {
                    field_2cc[j] = 0;
                    field_290[j] = 0;
                }
            }
            FUN_00696f40(i);
            i--;
        }
    }
    for (i = field_27c.field_8 - 1; i >= 0; i--) {
        if (player_index(field_27c.field_4[i].field_0) >= DAT_00a3e9e8.field_8) {
            int move = field_27c.field_8 - i - 1;
            field_27c.field_4[i].field_8.FUN_00496260();
            if (move)
                memcpy(&field_27c.field_4[i], &field_27c.field_4[i + 1],
                       move * sizeof *field_27c.field_4);
            field_27c.field_8--;
        }
    }

    // The state, its places by the order the players' names follow in
    FUN_0064a8e0(&game, page);
    game.field_0 |= more;
    int order[PLACES + 1];
    int count = 0;
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        for (j = 0; j < PLACES; j++) {
            if (field_290[j] == 0x100 && field_2cc[j] == DAT_00a3e9e8.field_4[i].field_0) {
                order[count++] = field_2cc[j];
                break;
            }
        }
    }
    order[count] = 0;
    for (j = 0; j < PLACES; j++) {
        int who = field_290[j];
        if (who == 0x100) {
            i = 0;
            while (i < count && order[i] != field_2cc[j])
                i++;
            if (i < count) {
                game.field_24[j] = i + 0x100;
            } else {
                field_290[j] = 0;
                field_2cc[j] = 0;
                game.field_24[j] = 0;
            }
        } else if (who > 0xff) {
            game.field_24[j] = 0;
        } else {
            game.field_24[j] = who;
        }
    }
    game.FUN_0063b7f0(&stream);
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        for (j = 0; j < PLACES; j++) {
            if (field_290[j] == 0x100 && DAT_00a3e9e8.field_4[i].field_0 == field_2cc[j]) {
                write_number(&stream, DAT_00a3e9e8.field_4[i].field_0);
                write_text(&stream, DAT_00a3e9e8.field_4[i].field_4.field_0->field_c);
                break;
            }
        }
    }
    write_number(&stream, 0);

    // What's said to each: first the transfers with those that left given up
    for (i = field_268.field_8 - 1; i >= 0; i--) {
        if (player_index(field_268.field_4[i].field_10) >= DAT_00a3e9e8.field_8) {
            FUN_00697ce0(field_268.field_4[i].field_14, taker(&field_268.field_4[i]));
            field_268.remove_at(i);
        }
    }
    int any = field_268.any(TRANSFER_SENT);
    if ((field_0 & 8) && !any)
        field_0 = field_0 & ~8 | 0x10;
    any = field_268.any(TRANSFER_COMES);
    if ((field_0 & 6) && !any)
        field_0 = field_0 & ~4 | 0x10;
    if (!(field_0 & 0x100))
        FUN_0064ae60();
    Type_006fe590 name;
    name.copy(&DAT_0075a028);
    for (i = 0; i < field_268.field_8; i++) {
        Type_0064d4c0 *transfer = &field_268.field_4[i];
        if (transfer->field_1c == 2)
            continue;
        if (transfer->field_18 & TRANSFER_SENT) {
            if (transfer->field_1c == 1) {
                write_number(&stream, transfer->field_10);
                write_number(&stream, SAY_COMES);
                write_number(&stream, field_268.field_4[i].field_14);
                write_number(&stream, (int)(field_268.field_4[i].field_18 & TRANSFER_KIND));
                write_name(&stream, &name, &field_268.field_4[i].field_0);
            } else if (transfer->field_1c == 3) {
                write_number(&stream, transfer->field_10);
                write_number(&stream, SAY_COMES_AGAIN);
                write_number(&stream, field_268.field_4[i].field_14);
                write_number(&stream, (int)(field_268.field_4[i].field_18 & TRANSFER_KIND));
                stream.FUN_006f4990(&field_268.field_4[i].field_0, sizeof(GUID));
                write_name(&stream, &name, &field_268.field_4[i].field_0);
            }
        } else if (transfer->field_18 & TRANSFER_COMES) {
            write_number(&stream, transfer->field_10);
            if (field_268.field_4[i].field_1c == 0) {
                write_number(&stream, SAY_SEND);
                stream.FUN_006f4990(&field_268.field_4[i].field_0, sizeof(GUID));
            } else if (field_268.field_4[i].field_1c == 1) {
                write_number(&stream, SAY_STOP);
                write_number(&stream, field_268.field_4[i].field_14);
                field_268.field_4[i].field_1c = 2;
            }
        }
    }
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        if (!(DAT_00a3e9e8.field_4[i].field_18 & 1)) {
            write_number(&stream, DAT_00a3e9e8.field_4[i].field_0);
            write_number(&stream, SAY_FILES);
        }
    }
    write_number(&stream, 0);
    stream.FUN_006eef90();
    if (bytes) {
        if (what & SEND_NOW) {
            result = FUN_00696a20(bytes, size);
            FUN_0071e2bc(bytes);
        } else {
            FUN_0071e2bc(bytes);
            result = 1;
        }
    }
    name.release();
    return result;
}

// --- what the host reads --------------------------------------------------------

int Type_00644e90::FUN_00643920(Class_0073b1bc *page)
{
    BYTE message[260];
    unsigned char *bytes = 0;
    int size = 0;
    int changed = 0;
    Type_006fe590 unused;
    unused.copy(&DAT_0075a028);
    if (field_0 & 0x40) {
        unused.release();
        return 0;
    }
    for (int i = 0; i < DAT_00a3e9e8.field_8; i++) {
        if (!DAT_00a3e9e8.field_4[i].field_8)
            continue;
        size = FUN_006969b0(i, message, sizeof message);
        if (!size) {
            changed = 1;
            DAT_00a3e9e8.field_4[i].field_8 = 0;
            continue;
        }
        bytes = message;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        int sender, kind;
        stream.FUN_006f4590(&sender, 4);
        stream.FUN_006f4590(&kind, 4);
        switch (kind) {
        case SETUP_CHOICE: {
            char place, race;
            stream.FUN_006f4590(&place, 1);
            stream.FUN_006f4590(&race, 1);
            FUN_00649d30(page, sender, place, race);
            changed = 1;
            break;
        }
        case SETUP_TRANSFER: {
            GUID id;
            DWORD bits;
            stream.FUN_006f4590(&id, sizeof id);
            stream.FUN_006f4590(&bits, 4);
            if (!(field_0 & 0x100) && memcmp(&id, &DAT_0073ded8, sizeof id)) {
                FUN_00649e60(page, sender, i, &id, bits);
                changed = 1;
            }
            break;
        }
        case SETUP_NUMBER:
            if (field_0 != 0x100) {
                FUN_0064a2b0(sender);
                changed = 1;
            }
            break;
        case SETUP_STOP:
            FUN_00649c70(sender);
            break;
        case SETUP_NUMBER_10: {
            int transfer;
            stream.FUN_006f4590(&transfer, 4);
            FUN_0064a1c0(sender, transfer);
            changed = 1;
            break;
        }
        case SETUP_ALIVE: {
            int missing;
            stream.FUN_006f4590(&missing, 4);
            DAT_00a3e9e8.field_4[i].field_18 |= 4;
            if (!missing)
                for (int j = 0; j < field_268.field_8; j++)
                    if (field_268.field_4[j].field_10 == sender
                        && (field_268.field_4[j].field_18 & TRANSFER_SENT))
                        FUN_00649c70(sender);
            // Ready: it lacks nothing, nor does the host of what it has
            int player = DAT_00a3e9e8.field_4[i].field_0;
            int ready = missing == 0;
            if (ready) {
                for (int j = 0; j < field_27c.field_8; j++) {
                    if (field_27c.field_4[j].field_0 == player) {
                        ready = field_27c.field_4[j].field_4;
                        break;
                    }
                }
            }
            DAT_00a3e9e8.field_4[i].field_18 &= ~2;
            if (ready)
                DAT_00a3e9e8.field_4[i].field_18 |= 2;
            break;
        }
        case SETUP_FILES: {
            DAT_00a3e9e8.field_4[i].field_18 |= 1;
            int count;
            stream.FUN_006f4590(&count, 4);
            if (count) {
                int j = 0;
                while (j < field_27c.field_8 && field_27c.field_4[j].field_0 != sender)
                    j++;
                if (j >= field_27c.field_8) {
                    Type_0064db90 its;
                    its.field_4 = 0;
                    its.field_0 = sender;
                    its.field_8.field_4 = (GUID *)FUN_006f32e0(count * sizeof(GUID));
                    memset(its.field_8.field_4, 0, count * sizeof(GUID));
                    its.field_8.field_c = count;
                    its.field_8.field_8 = count;
                    for (j = 0; j < count; j++)
                        stream.FUN_006f4590(&its.field_8.field_4[j], sizeof(GUID));
                    int index = field_27c.field_8;
                    field_27c.FUN_0064d630(index + 1, -1, 1);
                    Type_0064db90 *to = &field_27c.field_4[index];
                    to->field_0 = its.field_0;
                    to->field_8.FUN_004741c0(its.field_8.field_8, -1, 1);
                    for (j = 0; j < its.field_8.field_8; j++)
                        to->field_8.field_4[j] = its.field_8.field_4[j];
                }
            }
            changed = 1;
            break;
        }
        }
        DAT_00a3e9e8.field_4[i].field_8 = 0;
    }
    if (field_0 & 0x100) {
        // The seconds before the start, in the top byte
        int seconds = (char)(field_0 >> 24);
        DWORD start = GetTickCount();
        LSType_00715ff0 text;
        text.field_0 = 0;
        text.init();
        if (seconds == 0) {
            int started = FUN_0064a320(page);
            text.release();
            unused.release();
            return started;
        }
        LS_00408f00(&text, LSDAT_00764114, seconds);
        FUN_00698450(text.field_0->field_c, 0, 0xffff);
        while (GetTickCount() - start < 1500)
            ;
        GetTickCount();
        field_0 = field_0 & 0xffff | (seconds - 1) << 24;
        text.release();
    }
    if ((field_0 & 0x18) && (field_0 & 0x10))
        field_0 &= ~0x10;
    unused.release();
    return changed;
}

int Type_00644e90::FUN_0064a320(Class_0073b1bc *page)
{
    int i, j;
    unsigned __int64 since = now() - field_328;
    for (i = 1; i < DAT_00a3e9e8.field_8; i++)
        if (since < (unsigned __int64)(DAT_00a3e9e8.field_4[i].field_10 - field_328))
            DAT_00a3e9e8.field_4[i].field_10 = 0;
    FUN_006423d0(page, SEND_NO_NEW | 1, 0);
    int players = 0;
    for (i = 0; i < PLACES; i++)
        if (field_290[i] == 0x100)
            players++;
    LSType_00715ff0 text;
    if (DAT_00a3e9e8.field_8 < 2 || players < 2) {
        field_318 = -1;
        Class_0073c898 *look = DAT_00a3d2ec[72];
        text.field_0 = 0;
        look_up_text(&text, DAT_00751fd8);
        FUN_006279d0(text.field_0->field_c, 0, 0, &field_318, look, 0, 0);
        text.release();
        field_0 = 0x400;
        return 0;
    }
    text.field_0 = 0;
    look_up_text(&text, DAT_00751ff8);
    FUN_00698450(text.field_0->field_c, 0, 0xffff);
    text.release();
    int state = STATE_CANCELLED;
    field_0 = 0;
    for (i = 0; i < PLACES && field_290[i] >= 0; i++) {
        if (field_290[i] == 0x100) {
            j = player_index(field_2cc[i]);
            if (j < DAT_00a3e9e8.field_8) {
                field_290[i] = j + 0x100;
                continue;
            }
            field_290[i] = 0;
            field_2cc[i] = 0;
        } else if (field_2cc[i]) {
            field_2cc[i] = 0;
        }
    }
    LSClass_0074facc names;
    names.construct();
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        LSType_00715ff0 name;
        DAT_00a3e9e8.field_4[i].field_4.LS_00717dd0(&name);
        add_text(&names, &name);
        name.release();
    }
    GUID map;
    if (FUN_006405d0(page, 0x100, 1, 1, &map, &names)) {
        state = STATE_STARTS;
        field_0 = 0x40;
    }
    unsigned char *bytes = 0;
    int size = 0;
    {
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        SessionGame game;
        FUN_0064a8e0(&game, page);
        game.field_0 |= state;
        memcpy(game.field_24, field_290, sizeof field_290);
        game.FUN_0063b7f0(&stream);
        for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
            for (j = 0; j < PLACES; j++) {
                if (field_2cc[j] == DAT_00a3e9e8.field_4[i].field_0) {
                    write_number(&stream, DAT_00a3e9e8.field_4[i].field_0);
                    write_text(&stream, DAT_00a3e9e8.field_4[i].field_4.field_0->field_c);
                    break;
                }
            }
        }
        write_number(&stream, 0);
        write_number(&stream, DAT_00a3e9d0);
        write_number(&stream, DAT_00a3e9d4);
        write_number(&stream, DAT_00740f20);
        stream.FUN_006eef90();
        if (bytes) {
            FUN_00696a20(bytes, size);
            FUN_0071e2bc(bytes);
        }
        field_e4 = 0;
    }
    names.destruct();
    return 1;
}

// --- what a guest reads -----------------------------------------------------------

int Type_00644e90::FUN_006431d0(Class_0073b1bc *page)
{
    unsigned char *bytes = 0;
    int size = 0;
    SessionGame game;
    EmptyName name;
    if (DAT_00a3e9dc || (field_0 & 0x10)) {
        size = receive();
        if (!size) {
            lose(6);
            page->FUN_0062aff0(0, 0x85, 0);
            return 0;
        }
        bytes = field_310;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        game.FUN_0063b960(&stream);
        if (field_0 & 1) {
            int same = FUN_00649080(&game);
            return same;
        }
        DAT_00a3e9e8.FUN_0064c990(0, -1, 1);
        int player;
        stream.FUN_006f4590(&player, 4);
        while (player) {
            FUN_006ff0e0(&stream, &name);
            {
                Type_0064c990 none;
                int index = DAT_00a3e9e8.field_8;
                Type_0064c990 copy(none);
                if (index >= DAT_00a3e9e8.field_8)
                    DAT_00a3e9e8.FUN_0064c990(index + 1, -1, 1);
                DAT_00a3e9e8.field_4[index].LS_0065d8c0(copy);
            }
            DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_8 = 0;
            DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_0 = player;
            DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_4.ref(&name);
            stream.FUN_006f4590(&player, 4);
        }
        switch (game.field_0 & ~1) {
        case STATE_STARTS: {
            int a, b, rate;
            stream.FUN_006f4590(&a, 4);
            stream.FUN_006f4590(&b, 4);
            stream.FUN_006f4590(&rate, 4);
            return FUN_00647d70(page, &game, a, b, rate);
        }
        case STATE_CANCELLED:
            field_0 = 0;
            DAT_00a3e9dc = 0;
            field_330 = 6;
            page->FUN_0062aff0(0, 0x85, 0);
            close_transfer();
            return 0;
        case STATE_WAITS:
            FUN_00647c00(page, &game);
            break;
        }
        DAT_00a3e9dc = 0;
        int missing;
        unsigned changed;
        if (!FUN_00648050(page, &stream) || !FUN_00649500(page, &game, &missing, &changed))
            return 0;
        if (field_0 & 0x2000) {
            field_0 &= ~0x2000;
        } else {
            FUN_0063e7f0(page, &game, changed);
            if ((changed & 0x20) && (changed & 0x40) && field_e4)
                FUN_00648d80(page, missing);
        }
    }
    if (field_0 & 6) {
        FUN_00649b40(page);
    } else if ((field_0 & 0x1000)
               && ((Class_0073b264 *)page->FUN_0062a140(DOWNLOAD_ID))->FUN_0062d460()) {
        return FUN_00649800(page);
    }
    return 1;
}

int Type_00644e90::FUN_00649080(const Type_0063b7f0 *game)
{
    field_238 = DAT_0073ded8;
    field_248 = DAT_0073ded8;
    field_258 = DAT_0073ded8;
    field_318 = -1;
    field_334 = 0;
    field_338 = 1;
    field_33c = 1;
    field_0 &= ~1;
    field_268.FUN_0064d4c0(0, -1, 1);
    field_340 = 0;
    GUID own = file_id("LostSouls.exe", false);
    if (memcmp(&DAT_00a3d160, &own, sizeof own))
        return 0;
    Type_006fe590 path;
    path.copy(&DAT_0075a028);
    Type_006fe590 key;
    key.copy(&DAT_0075a028);
    LSType_00715ff0 name;
    name.field_0 = 0;
    name.init();
    for (int i = 0; i < game->field_4; i++) {
        GUID id = game->field_10.field_4[i + 3];
        Type_006fe590 its;
        DAT_00759f58.FUN_006f7a70(&its, &id);
        path.ref(&its);
        its.release();
        if (path.field_0->field_8 == 0)
            name.assign(LSDAT_0077ae2c);
        else
            show_name(&name, &key, &id, &path);
        add_id(&field_138, id);
        int index = field_224.field_8;
        const WCHAR *text = name.field_0->field_c;
        field_224.FUN_004095a0(index + 1, -1, 1);
        field_224.field_4[index].assign(text);
    }
    name.release();
    key.release();
    path.release();
    return 1;
}

int Type_00644e90::FUN_00649500(Class_0073b1bc *page, const Type_0063b7f0 *game, int *missing,
                                 unsigned *changed)
{
    int i;
    *changed = 0;
    for (i = 0; i < PLACES; i++)
        field_290[i] = game->field_24[i];
    GUID id;
    *missing = field_340 = FUN_0063ff70(game, changed, &id);
    id = game->field_10.field_4[0];
    if (memcmp(&field_238, &id, sizeof id)) {
        *changed |= 1;
        field_238 = game->field_10.field_4[0];
    }
    id = game->field_10.field_4[1];
    if (memcmp(&field_248, &id, sizeof id)) {
        *changed |= 2;
        field_248 = game->field_10.field_4[1];
    }
    id = game->field_10.field_4[2];
    if (memcmp(&field_258, &id, sizeof id)) {
        *changed |= 2;
        field_258 = game->field_10.field_4[2];
    }
    if (*changed & 3) {
        // A file that comes isn't of the game any more
        for (i = 0; i < field_268.field_8; i++) {
            DWORD bits = field_268.field_4[i].field_18;
            if ((bits & TRANSFER_COMES)
                && ((bits & 2) && (*changed & 2) || (bits & 1) && (*changed & 1)
                    || (bits & 4) && (*changed & 2))) {
                if (bits & 1) {
                    field_238 = DAT_0073ded8;
                } else {
                    field_258 = DAT_0073ded8;
                    field_248 = field_258;
                }
                FUN_00647900(page, 0);
                field_0 |= 0x2000;
                break;
            }
        }
    }
    if (!(*changed & 0x20) || !(*changed & 0x40))
        memset(field_290, -1, PLACES);      // (of its 60 bytes)
    if (*missing == 0)
        box(page, MISSING_ID)->FUN_0062b3e0(0);
    else if (((Class_0073b264 *)page->FUN_0062a140(DOWNLOAD_ID))->FUN_0062d460())
        return FUN_00649800(page);
    return 1;
}

int Type_00644e90::FUN_00649800(Class_0073b1bc *page)
{
    SessionGame game;
    unsigned found = 0;
    int size = 0;
    unsigned char *bytes = 0;
    if (field_268.field_8 == 0) {
        size = receive();
        if (!size) {
            field_0 = 0x200;
            close_transfer();
            field_330 = 6;
            page->FUN_0062aff0(0, 0x85, 0);
            return 0;
        }
        bytes = field_310;
        MemoryStream stream(&bytes, &size, READ_BYTES);
        game.FUN_0063b960(&stream);
        GUID id;
        int kind = FUN_0063ff70(&game, &found, &id);
        if (!kind) {
            if (field_0 & 0x1000)
                field_0 &= ~0x1000;
            field_0 |= 0x10;
        } else {
            Type_0064d4c0 transfer;
            transfer.field_18 = kind | TRANSFER_COMES;
            transfer.field_10 = DAT_00a3e9e8.field_4[0].field_0;
            transfer.field_0 = id;
            transfer.field_1c = 0;
            transfer.field_14 = 0;
            transfer.field_20 = 0;
            transfer.field_24 = 0;
            if (!FUN_0064b080(SETUP_TRANSFER, page, &transfer))
                return 0;
            field_268.add(transfer);
            field_0 = field_0 & ~0x1000 | 2;
        }
    }
    return 1;
}

void Type_00644e90::FUN_00647c00(Class_0073b1bc *page, const Type_0063b7f0 *game)
{
    for (int i = field_268.field_8 - 1; i >= 0; i--) {
        if (field_268.field_4[i].field_18 & TRANSFER_SENT)
            FUN_00697ce0(field_268.field_4[i].field_14, DAT_00a3ea14);
        field_268.remove_at(i);
    }
    field_0 &= ~0xc;
    unsigned found;                     // (not cleared: only its bits set are looked at)
    GUID id;
    if (!FUN_0063ff70(game, &found, &id)) {
        field_0 = 0x100;
        FUN_0064b080(SETUP_ALIVE, page, &field_340);
        return;
    }
    field_318 = -1;
    Class_0073c898 *look = DAT_00a3d2ec[72];
    LSType_00715ff0 text;
    text.field_0 = 0;
    look_up_text(&text, DAT_00751f90);
    FUN_006279d0(text.field_0->field_c, 0, 0, &field_318, look, 0, 0);
    text.release();
    close_transfer();
    field_0 = 0x400;
    ((Class_0073b8b0 *)page->FUN_0062a140(LINES_ID))->FUN_006350c0();
}

int Type_00644e90::FUN_00647d70(Class_0073b1bc *page, const Type_0063b7f0 *game, int a, int b,
                                 int rate)
{
    int i;
    for (i = 0; i < PLACES; i++) {
        field_290[i] = game->field_24[i];
        if ((char)game->field_60[i] >= 0)
            box(page, RACES_ID + i)->FUN_006391b0((char)game->field_60[i]);
    }
    int own = player_index(DAT_00a3ea14) + 0x100;
    i = 0;
    while (i < PLACES && field_290[i] >= 0 && field_290[i] != own)
        i++;
    if (i < PLACES && field_290[i] > 1) {
        WaitForSingleObject(DAT_00a3e9b4, INFINITE);
        ((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d470(game->field_0 & 1);
        for (i = 0; i < PLACES && field_290[i] != -1; i++)
            if (field_290[i] > 0xff)
                page->LS_00637670(PLAYERS_ID + i,
                                  &DAT_00a3e9e8.field_4[field_290[i] - 0x100].field_4);
        LSClass_0074facc names;
        names.construct();
        for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
            LSType_00715ff0 name;
            DAT_00a3e9e8.field_4[i].field_4.LS_00717dd0(&name);
            add_text(&names, &name);
            name.release();
        }
        GUID map = game->field_10.field_4[1];
        if (!FUN_006405d0(page, own, 1, 0, &map, &names)) {
            ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
            field_0 = 0x200;
        } else {
            field_0 = 0x40;
            DAT_00a3e9d0 = a;
            FUN_0069ed10(b);
            FUN_0040b260(rate);
        }
        names.destruct();
        if (field_0 == 0x40) {
            page->FUN_006278e0(-1);
            field_e4 = 0;
            DAT_00a3e9dc = 0;
            field_0 = 0x40;
            return 1;
        }
    } else {
        field_0 = 0x200;
    }
    field_330 = 6;
    page->FUN_0062aff0(0, 0x85, 0);
    close_transfer();
    return 0;
}

int Type_00644e90::FUN_00648050(Class_0073b1bc *page, Class_0073d078 *stream)
{
    int i, number;
    DWORD bits;
    Type_006fe590 name;
    name.copy(&DAT_0075a028);
    field_33c = 1;
    int player;
    stream->FUN_006f4590(&player, 4);
    while (player) {
        int said;
        stream->FUN_006f4590(&said, 4);
        int good = 1;
        switch (said) {
        case SAY_COMES:
            if (field_268.field_8 == 0) {
                name.release();
                return 1;
            }
            stream->FUN_006f4590(&number, 4);
            stream->FUN_006f4590(&bits, 4);
            FUN_006ff0e0(stream, &name);
            if (player == DAT_00a3ea14)
                good = FUN_0064b780(page, number, bits, &name);
            break;
        case SAY_SEND: {
            Type_0064d4c0 asked;
            stream->FUN_006f4590(&asked.field_0, sizeof(GUID));
            if (player != DAT_00a3ea14)
                break;
            if (field_268.field_8 == 0) {
                asked.field_18 = TRANSFER_SENT | 0x10;
                asked.field_14 = FUN_00697020(&asked.field_0, 0);
                asked.field_1c = 1;
                asked.field_20 = 0;
                asked.field_24 = 0;
                good = FUN_0064b080(SETUP_NUMBER_10, page, &asked.field_14);
                if (!good)
                    break;
                field_268.add(asked);
                field_0 |= 8;
            } else {
                for (i = 0; i < field_268.field_8 && good; i++) {
                    Type_0064d4c0 *transfer = &field_268.field_4[i];
                    if ((transfer->field_18 & TRANSFER_SENT) && transfer->field_1c == 1
                        && !memcmp(&transfer->field_0, &asked.field_0, sizeof(GUID))
                        && ++transfer->field_24 > 3) {
                        good = FUN_0064b080(SETUP_NUMBER_10, page,
                                            &field_268.field_4[i].field_14);
                        if (good)
                            field_268.field_4[i].field_24 = 0;
                    }
                }
            }
            break;
        }
        case SAY_STOP:
            stream->FUN_006f4590(&number, 4);
            if (player != DAT_00a3ea14)
                break;
            for (i = 0; i < field_268.field_8; i++) {
                Type_0064d4c0 *transfer = &field_268.field_4[i];
                if ((transfer->field_18 & TRANSFER_SENT) && transfer->field_14 == number) {
                    if (transfer->field_1c == 1) {
                        transfer->field_1c = 2;
                        FUN_006972a0(number);
                    } else if (transfer->field_1c == 2) {
                        transfer->field_20++;
                    }
                }
            }
            break;
        case SAY_COMES_AGAIN: {
            Type_0064d4c0 again;
            stream->FUN_006f4590(&number, 4);
            stream->FUN_006f4590(&bits, 4);
            stream->FUN_006f4590(&again.field_0, sizeof(GUID));
            FUN_006ff0e0(stream, &name);
            if (player != DAT_00a3ea14)
                break;
            if (field_268.field_8 == 0) {
                again.field_14 = 0;
                again.field_20 = 0;
                again.field_24 = 0;
                again.field_1c = 0;
                again.field_18 = bits | TRANSFER_COMES;
                field_268.add(again);
                good = FUN_0064b780(page, number, bits, &name);
                break;
            }
            for (i = 0; i < field_268.field_8; i++) {
                Type_0064d4c0 *transfer = &field_268.field_4[i];
                if (!memcmp(&transfer->field_0, &again.field_0, sizeof(GUID))
                    && (transfer->field_18 & TRANSFER_COMES)
                    && (transfer->field_1c == 1 || transfer->field_1c == 2)) {
                    FUN_00697ce0(transfer->field_14, transfer->field_10);
                    field_268.field_4[i].field_1c = 0;
                    field_268.field_4[i].field_14 = 0;
                    field_268.field_4[i].field_20 = 0;
                    field_268.field_4[i].field_24 = 0;
                    good = FUN_0064b780(page, number, bits, &name);
                    break;
                }
            }
            break;
        }
        case SAY_FILES:
            if (player == DAT_00a3ea14)
                good = FUN_0064b080(SETUP_FILES, page, 0);
            break;
        }
        if (!good) {
            name.release();
            return 0;
        }
        stream->FUN_006f4590(&player, 4);
    }
    // What isn't answered is said again after three times
    for (i = 0; i < field_268.field_8; i++) {
        Type_0064d4c0 *transfer = &field_268.field_4[i];
        int good = 1;
        if ((transfer->field_18 & TRANSFER_COMES) && transfer->field_1c == 0) {
            if (++transfer->field_24 > 3) {
                good = FUN_0064b080(SETUP_TRANSFER, page, transfer);
                if (good)
                    field_268.field_4[i].field_24 = 0;
            }
        } else if ((transfer->field_18 & TRANSFER_SENT) && transfer->field_1c == 1
                   && ++transfer->field_24 > 3) {
            good = FUN_0064b080(SETUP_NUMBER_10, page, &field_268.field_4[i].field_14);
            if (good)
                field_268.field_4[i].field_24 = 0;
        }
        if (!good) {
            name.release();
            return 0;
        }
    }
    name.release();
    return 1;
}

BYTE Type_00644e90::FUN_00647a20(Class_0073b1bc *page)
{
    unsigned i;
    if (field_31c && field_31c->FUN_00546c50_s3())
        field_31c->FUN_006278e0(-1);
    if (field_31c && --field_31c->field_4 == 0)
        field_31c->FUN_006ffca0(1);
    field_31c = 0;
    if (field_0 & 0x40) {
        field_0 = 0;
        FUN_0063cc90(&field_14c, (DAT_00a3ea10 & 0xf) == 4);
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    }
    if (field_310) {
        FUN_0071e2bc(field_310);
        field_310 = 0;
        field_314 = 0;
    }
    if (field_4.field_4)
        for (i = 0; i < field_4.field_8; i++)
            for (Class_0073c724::Entry *entry = field_4.field_4[i]; entry; entry = entry->field_0)
                entry->field_18.FUN_00645650();
    field_4.remove_all();
    field_fc.FUN_004741c0(0, -1, 1);
    field_110.FUN_004741c0(0, -1, 1);
    field_e8.FUN_004741c0(0, -1, 1);
    field_224.FUN_004095a0(0, -1, 1);
    field_138.FUN_004741c0(0, -1, 1);
    field_268.FUN_0064d4c0(0, -1, 1);
    if (field_27c.field_4) {
        for (int count = field_27c.field_8, j = 0; count; count--, j++)
            field_27c.field_4[j].field_8.FUN_00496260();
        FUN_0071e2bc(field_27c.field_4);
        field_27c.field_4 = 0;
    }
    field_27c.field_c = 0;
    field_27c.field_8 = 0;
    return 1;
}

// --- the session -----------------------------------------------------------------

BYTE Type_00644e90::FUN_00645940(Class_0073b1bc *page)
{
    LSClass_00751158 lines;
    lines.LS_00718670();
    LSType_00715ff0 text;
    text.field_0 = 0;
    text.init();
    LSType_00715ff0 unused;
    unused.field_0 = 0;
    unused.init();
    FUN_00696c90(field_310, field_314);
    if (field_310[0] != '1' && field_310[0] != 'B' && field_310[0] != 'b') {
        field_0 = 0x200;
        unused.release();
        text.release();
        ((LSClass_0074fc38 *)&lines)->LS_005265f0();
        return 0;
    }
    field_308 = 0;
    field_30c = 0;
    // The first lines of the places' names: free, closed and one's own
    look_up_text(&text, DAT_00751e50);
    int index = field_224.field_8;
    const WCHAR *line = text.field_0->field_c;
    field_224.FUN_004095a0(index + 1, -1, 1);
    field_224.field_4[index].assign(line);
    look_up_text(&text, DAT_00751e30);
    index = field_224.field_8;
    line = text.field_0->field_c;
    field_224.FUN_004095a0(index + 1, -1, 1);
    field_224.field_4[index].assign(line);
    LSType_00715ff0 own;
    if (DAT_00a3ea10 & 0x100000) {
        Type_006fe590 name;
        name.copy(&DAT_00789da8);
        name.LS_00717dd0(&own);
        name.release();
    } else {
        own.copy(&DAT_00789db4);
    }
    index = field_224.field_8;
    line = own.field_0->field_c;
    field_224.FUN_004095a0(index + 1, -1, 1);
    field_224.field_4[index].assign(line);
    own.release();
    {
        LSType_00715ff0 races;
        races.field_0 = 0;
        look_up_text(&races, DAT_00751e04);
        line = races.field_0->field_c;
        lines.FUN_004095a0(0, -1, 1);
        lines.LS_00718370(0, line, ';');
        races.release();
    }
    for (int i = 0; i < PLACES; i++) {
        box(page, RACES_ID + i)->field_6c->FUN_00635070((LSClass_00759cf0 *)&lines);
        box(page, PLAYERS_ID + i)->FUN_0062b3e0(0);
        box(page, RACES_ID + i)->FUN_0062b3e0(0);
    }
    memset(field_290, -1, sizeof field_290);
    field_0 = 1;
    FUN_0064bb60(0x1406);
    ((Class_0073b264 *)page->FUN_0062a140(DOWNLOAD_ID))->FUN_0062d470(1);
    DAT_00a3e9e0 = now();
    unused.release();
    text.release();
    lines.destruct();
    return 1;
}

// The matchmaker told of the session: its program, its name and its id
static __forceinline void tell_session(const char *format)
{
    Type_006fe590 line;
    line.copy(&DAT_0075a028);
    Type_006fe590 session;
    session.copy(&DAT_0075a028);
    Type_006fe590 id;
    session.ref(FUN_006fcb80(&id, &DAT_00a3e938));
    Type_006fe590 name;
    const char *its = FUN_00698820(&name, DAT_00a3e690.field_0->field_c, 4)->field_0->field_c;
    Type_006fe590 program;
    FUN_00408c50(&line, format,
                 FUN_006fcb80(&program, &file_id("LostSouls.exe", false))->field_0->field_c, its,
                 session.field_0->field_c);
    program.release();
    name.release();
    id.release();
    FUN_00685330(line.field_0->field_c);
    session.release();
    line.release();
}

BYTE Type_00644e90::FUN_00645dc0(Class_0073b1bc *page)
{
    if ((DAT_00a3ea10 & 0xf) == 4) {
        int size = FUN_00696c90(field_310, field_314);
        if (DAT_00a3ea10 & 0x100000) {
            field_310[0] = 'B';
            tell_session(DAT_00751f54);
        } else if (DAT_00a3ea10 & 0x400000) {
            field_310[0] = 'b';
        } else {
            field_310[0] = '1';
        }
        FUN_00696ad0(field_310, size);
        field_320 = 0;
    } else if ((DAT_00a3ea10 & 0xf) == 5) {
        field_0 |= 0x10;
        if (DAT_00a3ea10 & 0x100000)
            tell_session(DAT_00751f3c);
    }
    ((Class_0073b8b0 *)page->FUN_0062a140(LINES_ID))->FUN_006350c0();
    return 1;
}

BYTE Type_00644e90::FUN_006469f0(Class_0073b1bc *page, int place, int choice)
{
    int i;
    Class_0073b744 *who = box(page, PLAYERS_ID + place);
    int fixed = field_e4 && !FUN_006ce3a0(field_e4, 9);
    int show = 5;
    if (((Class_0073b264 *)page->FUN_0062a140(BY_MAP_ID))->FUN_0062d460() && fixed)
        show = 0;
    if (choice == 2) {
        // The host takes the place, and leaves the one it has
        i = 0;
        while (i < PLACES && field_290[i] != -1
               && (field_290[i] != 0x100 || field_2cc[i] != DAT_00a3ea14))
            i++;
        int race = 0;
        if (i < PLACES && field_290[i] != -1) {
            field_290[i] = 0;
            field_2cc[i] = 0;
            race = box(page, RACES_ID + i)->field_6c->selection();
            if (race < 0)
                race = -1;
            box(page, PLAYERS_ID + i)->FUN_006391b0(0);
            box(page, RACES_ID + i)->FUN_0062b3e0(0);
        }
        field_290[place] = 0x100;
        field_2cc[place] = DAT_00a3ea14;
        if (!fixed)
            box(page, RACES_ID + place)->FUN_006391b0(race);
        box(page, RACES_ID + place)->FUN_0062b3e0(show);
        int open = races_open();
        box(page, RACES_ID + place)->FUN_0062b220(open);
        return 1;
    }
    if (field_290[place] == 0x100) {
        if (field_2cc[place] == DAT_00a3ea14) {
            who->FUN_006391b0(2);
            return 1;
        }
        // The player that has it goes to the first that's free
        who->field_6c->FUN_006331e0(2);
        show_own(who, 0);
        who->FUN_006391b0(choice);
        for (i = 0; i < PLACES; i++) {
            if (field_290[i] == 0) {
                field_290[i] = 0x100;
                field_2cc[i] = field_2cc[place];
                if (!fixed) {
                    int race = box(page, RACES_ID + place)->field_6c->selection();
                    if (race < 0)
                        race = -1;
                    box(page, RACES_ID + i)->FUN_006391b0(race);
                }
                break;
            }
        }
        if (choice > 1)
            choice--;
        field_290[place] = choice;
        field_2cc[place] = 0;
        if (!fixed)
            box(page, RACES_ID + place)->FUN_006391b0(0);
        if (field_290[place] >= 2) {
            box(page, RACES_ID + place)->FUN_0062b220(1);
            box(page, RACES_ID + place)->FUN_0062b3e0(show);
            return 1;
        }
    } else {
        if (choice > 1)
            choice--;
        field_290[place] = choice;
        field_2cc[place] = 0;
        if (!fixed)
            box(page, RACES_ID + place)->FUN_006391b0(0);
        if (field_290[place] >= 2) {
            int open = races_open();
            box(page, RACES_ID + place)->FUN_0062b220(open);
            box(page, RACES_ID + place)->FUN_0062b3e0(show);
            return 1;
        }
    }
    box(page, RACES_ID + place)->FUN_0062b220(0);
    box(page, RACES_ID + place)->FUN_0062b3e0(0);
    return 1;
}

BYTE Type_00644e90::FUN_00646fb0(Class_0073b1bc *page)
{
    int i;
    int size = 0;
    unsigned char *bytes = 0;
    SessionGame game;                   // (neither it nor the stream below is used)
    int players = 0;
    for (i = 0; i < PLACES; i++)
        if (field_290[i] == 0x100 && field_2cc[i])
            players++;
    if (players < 2)
        return 0;
    WaitForSingleObject(DAT_00a3e9b4, INFINITE);
    for (i = 0; i < DAT_00a3e9e8.field_8; i++)
        if (DAT_00a3e9e8.field_4[i].field_18 != 7)
            players--;
    if (players < 2) {
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
        return 0;
    }
    for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
        if (DAT_00a3e9e8.field_4[i].field_18 != 7) {
            FUN_00696f40(i);
            i--;
        }
    }
    ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    for (i = field_268.field_8 - 1; i >= 0; i--) {
        FUN_00697ce0(field_268.field_4[i].field_14, taker(&field_268.field_4[i]));
        field_268.remove_at(i);
    }
    FUN_006423d0(page, SEND_NO_NEW | SEND_NOW | 1, STATE_WAITS);
    ((Class_0073b8b0 *)page->FUN_0062a140(LINES_ID))->FUN_006350c0();
    field_0 = 5 << 24 | 0x100;
    MemoryStream stream(&bytes, &size, WRITE_BYTES);
    int length = FUN_00696c90(field_310, field_314);
    if (DAT_00a3ea10 & 0x100000)
        field_310[0] = 'C';
    else if (DAT_00a3ea10 & 0x400000)
        field_310[0] = 'c';
    else
        field_310[0] = '2';
    FUN_006954b0(0);
    FUN_00696ad0(field_310, length);
    field_328 = now();
    field_320 = field_328;
    return 1;
}

BYTE Type_00644e90::FUN_006473b0(Class_0073b1bc *page)
{
    int i;
    int size = 0;
    unsigned char *bytes = 0;
    SessionGame game;
    if ((DAT_00a3ea10 & 0x400000) && field_330 == 7) {
        Class_0073c898 *look = DAT_00a3d2ec[58];
        LSType_00715ff0 text;
        text.field_0 = 0;
        look_up_text(&text, DAT_00751f24);
        Class_0073b1bc *window = FUN_006279d0(text.field_0->field_c, 4, 0, &field_330, look, 0, 0);
        Class_0073b1bc *old = field_31c;
        field_31c = window;
        if (window)
            window->field_4++;
        if (old)
            old->FUN_00462c20();
        text.release();
        return 0;
    }
    if ((DAT_00a3ea10 & 0xf) == 4) {
        for (i = field_268.field_8 - 1; i >= 0; i--) {
            FUN_00697ce0(field_268.field_4[i].field_14, taker(&field_268.field_4[i]));
            field_268.remove_at(i);
        }
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        game.field_0 = STATE_CANCELLED;
        game.FUN_0063b7f0(&stream);
        write_number(&stream, 0);
        write_number(&stream, 0);
        stream.FUN_006eef90();
        if (bytes) {
            FUN_00696a20(bytes, size);
            FUN_0071e2bc(bytes);
        }
        int length = FUN_00696c90(field_310, field_314);
        field_310[0] = '3';
        FUN_00696ad0(field_310, length);
        while (DAT_00a3e9e8.field_8 > 1)
            FUN_00696f40(DAT_00a3e9e8.field_8 - 1);
    } else if ((DAT_00a3ea10 & 0xf) == 5) {
        if ((field_0 & 0x100) || field_0 == 0x40)
            return 0;
        for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
            if (DAT_00a3e9e8.field_4[i].field_0 == DAT_00a3ea14) {
                FUN_00696f40(i);
                break;
            }
        }
    }
    if (DAT_00a3ea10 & 0x100000) {
        Type_006fe590 line;
        line.copy(&DAT_0075a028);
        Type_006fe590 room;
        FUN_00408c50(&line, DAT_00751f84,
                     FUN_00698820(&room, DAT_00a3e694.field_0->field_c, 4)->field_0->field_c);
        room.release();
        FUN_00685330(line.field_0->field_c);
        page->FUN_0062aff0(0, 0xc, 0);
        line.release();
    }
    if (DAT_00a3ea10 & 0x400000)
        FUN_00695d60();
    Type_006ce670 *copy = field_e4;
    if (copy) {
        copy->FUN_006ce200();
        FUN_0071e2bc(copy);
        field_e4 = 0;
    }
    if (field_e0.field_0)
        field_e0.field_0->FUN_006cef40();
    field_e0.field_0 = 0;
    field_0 = 0;
    return 1;
}

// What a session says of itself, in bytes
struct SessionText {
    __forceinline SessionText(const Type_0064cee0::Session *its)
    {
        wide.field_0 = 0;
        wide.make(its->name);
        wide.LS_00717cd0(&made);
        text.copy(&made);
    }
    __forceinline ~SessionText()
    {
        text.release();
        made.release();
        wide.release();
    }

    LSType_00715ff0 wide;
    Type_006fe590 made;
    Type_006fe590 text;
};

static __forceinline void add_session(Class_0073b8b0 *list, const char *text)
{
    Type_006fe590 name;
    name.field_0 = 0;
    name.make(text);
    LSType_00715ff0 wide;
    name.LS_00717dd0(&wide);
    LSType_00715ff0 held;
    held.copy(&wide);
    list->FUN_006326d0(list->field_78.field_8, held.field_0->field_c, 0);
    held.release();
    wide.release();
    name.release();
}

// Whether that's what the one in the list says
static __forceinline int renamed(int i, const Type_0064cee0::Session *its)
{
    SessionText said(its);
    return !same(DAT_00a3e988.field_4[i].field_50, said.text.field_0->field_c);
}

// A session the connection found, put in the list, or what it says of itself
// now. Its description's first character: '1' it's open, '3' or 8 it's over
extern "C" int __stdcall FUN_00641970(const Type_0064cee0::Session *its, DWORD *timeout,
                                      DWORD flags, Class_0073b8b0 *list)
{
    BYTE shown[0x104];
    Type_006fe590 text;
    text.copy(&DAT_0075a028);
    if (!its) {
        text.release();
        return 0;
    }
    int i = DAT_00a3e988.field_8 - 1;
    while (i >= 0 && memcmp(&DAT_00a3e988.field_4[i].field_0.instance, &its->instance, sizeof(GUID)))
        i--;
    if (i >= 0) {
        if (renamed(i, its) || DAT_00a3e988.field_4[i].field_0.players != its->players
            || DAT_00a3e988.field_4[i].field_0.most_players != its->most_players) {
            if (renamed(i, its)) {
                {
                    SessionText said(its);
                    shown[FUN_00696ea0(said.text.field_0->field_c, shown, 0x104)] = 0;
                }
                if (shown[0] == '1') {
                    add_session(list, (const char *)shown + 1);
                } else if (shown[0] == '3' || shown[0] == 8) {
                    int line = list->field_78.field_8 - 1;
                    for (int j = DAT_00a3e988.field_8 - 1; j > i; j--) {
                        shown[FUN_00696ea0(DAT_00a3e988.field_4[j].field_50.field_0->field_c,
                                           shown, 0x104)] = 0;
                        if (shown[0] == '1')
                            line--;
                    }
                    if (line >= 0)
                        list->FUN_006331e0(line);
                }
            }
            DAT_00a3e988.field_4[i].field_0 = *its;
            SessionText said(its);
            DAT_00a3e988.field_4[i].field_50.ref(&said.text);
        }
    } else {
        Type_0064cee0::Session session = *its;
        {
            SessionText said(its);
            text.ref(&said.text);
        }
        {
            SessionText said(its);
            shown[FUN_00696ea0(said.text.field_0->field_c, shown, 0x104)] = 0;
        }
        {
            Type_0064cee0 found(session, &text);
            i = DAT_00a3e988.field_8;
            Type_0064cee0 copy(found);
            if (i >= DAT_00a3e988.field_8)
                DAT_00a3e988.FUN_0064cee0(i + 1, -1, 1);
            DAT_00a3e988.field_4[i].LS_0065d920(copy);
        }
        if (shown[0] == '1')
            add_session(list, (const char *)shown + 1);
    }
    DAT_00a3e988.field_4[i].field_0.reserved[0] = DAT_00759f2c;
    text.release();
    return 1;
}

// --- a file that comes ---------------------------------------------------------

// A new string is never 0, so letting go of it asks nothing
static __forceinline void let_go(Type_006fe590 &text)
{
    Type_006fe590::Buffer *buffer = text.field_0;
    if (--buffer->field_0 == 0)
        FUN_0071e2bc(buffer);
}

static __forceinline void set_made(Type_006fe590 &to, const Type_006fe590 *made)
{
    let_go(to);
    to.copy(made);
}

// A string a function has made, let go of once it's been handed on
struct Made : public Type_006fe590 {
    __forceinline ~Made() { destroy(); }
    __forceinline Type_006fe590 *to() { return this; }
};

// A path no file has yet: a map's or its .lnd's name, with a number if there's
// one already
extern "C" Type_006fe590 *__stdcall FUN_0064b430(Type_006fe590 *out, const Type_006fe590 *name,
                                                 int land)
{
    int i = 1;
    Type_006fe590 path;
    path.init();
    Type_006fe590 numbered;
    numbered.init();
    Type_006fe590 number;
    number.init();
    if (land) {
        set_made(path, FUN_00462c40(Made().to(), 0x1301, DAT_00759e7c, name->field_0->field_c));
        while (DAT_00759f58.FUN_006f77c0(path.field_0->field_c)) {
            FUN_00408c50(&number, DAT_0075201c, i++);
            set_made(numbered, FUN_006ff5c0(Made().to(), name, &number));
            set_made(path, FUN_00462c40(Made().to(), 0x1301, DAT_00759e7c, numbered.field_0->field_c));
        }
    } else {
        set_made(path, FUN_00462c40(Made().to(), 0x1302, DAT_00759e7c, name->field_0->field_c));
        while (DAT_00759f58.FUN_006f77c0(path.field_0->field_c)) {
            FUN_00408c50(&number, DAT_0075201c, i++);
            set_made(numbered, FUN_006ff5c0(Made().to(), name, &number));
            set_made(path, FUN_00462c40(Made().to(), 0x1302, DAT_00759e7c, numbered.field_0->field_c));
        }
    }
    out->copy(&path);
    number.destroy();
    let_go(numbered);
    let_go(path);
    return out;
}

int Type_00644e90::FUN_0064b780(Class_0073b1bc *page, int number, DWORD bits,
                                const Type_006fe590 *name)
{
    Type_006fe590 path;
    path.copy(&DAT_0075a028);
    for (int i = 0; i < field_268.field_8; i++) {
        Type_0064d4c0 *transfer = &field_268.field_4[i];
        if (!(transfer->field_18 & TRANSFER_COMES))
            continue;
        if (transfer->field_1c == 0 && transfer->field_14 == 0) {
            transfer->field_14 = number;
            Type_006fe590 made;
            if ((char)bits < 0) {
                path.assign(DAT_00759e7c);      // an archive keeps its name
            } else {
                switch (field_268.field_4[i].field_18 & TRANSFER_KIND) {
                case 1:
                    path.ref(FUN_00462c40(&made, 0x1803, DAT_00759e7c, name->field_0->field_c));
                    made.release();
                    break;
                case 2:
                    path.ref(FUN_0064b430(&made, name, 0));
                    made.release();
                    break;
                case 4:
                    path.ref(FUN_0064b430(&made, name, 1));
                    made.release();
                    break;
                case 8:
                    path.ref(FUN_00462c40(&made, 0x1805, DAT_00759e7c, name->field_0->field_c));
                    made.release();
                    break;
                default:
                    path.assign(DAT_00759e7c);
                    break;
                }
            }
            FUN_006974e0(number, DAT_00a3e9e8.field_4[0].field_0, path.field_0->field_c);
            if (!FUN_0064b080(SETUP_NUMBER, page, &number)) {
                path.release();
                return 0;
            }
            field_268.field_4[i].field_1c = 1;
            field_268.field_4[i].field_20 = 0;
            field_0 = field_0 & ~2 | 4;
        } else if (transfer->field_1c == 1 && transfer->field_14 == number
                   && ++transfer->field_20 > 3) {
            if (!FUN_0064b080(SETUP_NUMBER, page, &field_268.field_4[i].field_14)) {
                path.release();
                return 0;
            }
            field_268.field_4[i].field_20 = 0;
        }
    }
    path.release();
    return 1;
}
