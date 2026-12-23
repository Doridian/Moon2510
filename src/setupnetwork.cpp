// The setup of a game between machines (src/gamesetup.h), the game's side:
// what its pages do as their time comes and things are chosen, and the
// messages the machines send each other. What carries them is behind
// src/network.h.
#include <windows.h>
#include <string.h>
#include "gamesetup.h"
#include "network.h"
#include "names.h"
#include "looks.h"
#include "stream.h"

extern "C" int DAT_00a3ea10;            // bits: 0-3 what the machine is, 4 the host, 5 a guest
extern "C" PlayersArray DAT_00a3e9e8;   // the session's players
extern "C" int DAT_00a3d158;            // how often the host told the others of the state
extern "C" Type_006fe590 DAT_0075a028;  // the empty one
extern "C" const char DAT_00751f6c[];   // the sound of a line come
extern "C" void __stdcall FUN_00494620(Class_007309d0 *ids);    // the ids of the game's files
extern "C" void __stdcall FUN_0069ec00(LSClass_00751158 *out);  // the lines come from others
extern "C" int __stdcall FUN_0068e270(Class_0073b8b0 *list, const WCHAR *text, int colour);

extern "C" Sound *__stdcall FUN_006762a0(const char *name);     // a reference held

enum {
    MAPS_ID = 0x511,                    // the page's: the maps' list,
    BY_MAP_ID = 0x553,                  // whether the races are the map's,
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
                    FUN_006756a0((Type_006756a0 *)sound);
                    sound->slot_4();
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
extern "C" int __stdcall FUN_00640f10(int event, int transfer, int player)
{
    switch (DAT_00a3ea10 & 0xf) {
    case 4:
        DAT_00a3ce10.FUN_006486f0(event, transfer, player);
        break;
    case 5:
        DAT_00a3ce10.FUN_00648950(event, transfer, player);
        break;
    }
    return 0;
}
