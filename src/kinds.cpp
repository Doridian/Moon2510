// The classes a saved game holds, by kind: for each a record in a list
// (DAT_0075a030) that a static constructor puts there as the program
// starts, with a function that makes an empty object of the class. An object
// is saved as its kind (slot 0) and then its own fields (slot 2, 0x6ffe70);
// 0x6ffee0 reads a kind, finds its record and has it make the object, whose
// slot 1 reads the fields back. The kinds are bits: 0x101 is a unit or a
// building, 0xc00101 a vehicle, 0x10101 a building.
#include <windows.h>
#include "address.h"
#include "string.h"
#include "player.h"
#include "mission.h"
#ifdef PORT                             // for the classes' sizes
#include "ai.h"
#include "artefact.h"
#include "building.h"
#include "builder.h"
#include "carrier.h"
#include "command.h"
#include "effects.h"
#include "game.h"
#include "level.h"
#include "objects.h"
#include "repair.h"
#include "script.h"
#include "shot.h"
#include "site.h"
#include "transport.h"
#include "transporter.h"
#include "unit.h"
#include "unitbase.h"
#include "vehicle.h"
#include "vehicle731b44.h"
#include "weapon.h"
#endif

// Where the objects' room comes from: the heap (0x6f32e0), or a pool
// (src/pool.cpp)
#define HEAP(size) FUN_006f32e0(size)
#define FROM(pool) \
    extern "C" void *__stdcall pool(unsigned size)
FROM(FUN_0045fcf0);
FROM(FUN_0045ff50);
FROM(FUN_004601b0);
FROM(FUN_00460410);
FROM(FUN_00460670);
FROM(FUN_00460b30);
FROM(FUN_00460d90);
FROM(FUN_00460ff0);
FROM(FUN_004614b0);
FROM(FUN_00461700);

// A class: the function that makes one, its constructor (without arguments;
// a __thiscall, which __fastcall with one argument is) and its record
#define MADE(kind, size, room, constructor, make, add_, record)                 \
    extern "C" Class_0073d150 *__fastcall constructor(Class_0073d150 *object);  \
    extern "C" Type_0075a030 record;                                            \
    extern "C" Class_0073d150 *make()                                           \
    {                                                                           \
        Class_0073d150 *object = (Class_0073d150 *)room(size);                  \
        return object ? constructor(object) : 0;                                \
    }                                                                           \
    extern "C" void add_()                                                      \
    {                                                                           \
        record.add(kind, size, make);                                           \
    }

// The same with the class's slot 0, which returns its kind and reads nothing
// of the object
#define KIND(kind, size, room, constructor, make, getter, add_, record)         \
    extern "C" unsigned getter()                                                \
    {                                                                           \
        return kind;                                                            \
    }                                                                           \
    MADE(kind, size, room, constructor, make, add_, record)

// Class_00730aec
MADE(0x0, ROOM_OF(Class_00730aec, 0x3c), HEAP, FUN_004767c0, FUN_0045c570, FUN_0045c590,
     DAT_0075f670)
// Class_007372b8
MADE(0x1, ROOM_OF(Class_007372b8, 0x68), HEAP, FUN_00546520, FUN_0045c5d0, FUN_0045c5f0,
     DAT_0075f660)
// Class_0072f50c
KIND(0x2, ROOM_OF(Class_0072f50c, 0x68), HEAP, FUN_0045dac0, FUN_0045c630,
     FUN_0045c650, FUN_0045c660, DAT_0075f650)
// Class_0072b6fc
KIND(0x101, ROOM_OF(Class_0072b6fc, 0xf4), HEAP, FUN_0040bb80, FUN_0045c6a0,
     FUN_0045c6c0, FUN_0045c6d0, DAT_0075f640)
// Class_0072eabc
KIND(0x401, ROOM_OF(Class_0072eabc, 0x70), HEAP, FUN_0045c2d0, FUN_0045c710,
     FUN_0045c730, FUN_0045c740, DAT_0075f630)
// Class_00736cf8
KIND(0x80101, ROOM_OF(Class_00736cf8, 0xf4), HEAP, FUN_00546280, FUN_0045c780,
     FUN_0045c7a0, FUN_0045c7b0, DAT_0075f620)
// Class_007387c8
KIND(0x40101, ROOM_OF(Class_007387c8, 0x108), HEAP, FUN_00553f00, FUN_0045c7f0,
     FUN_0045c810, FUN_0045c820, DAT_0075f610)
// Class_0073619c
KIND(0x400101, ROOM_OF(Class_0073619c, 0x11c), HEAP, FUN_00535190, FUN_0045c860,
     FUN_0045c880, FUN_0045c890, DAT_0075f600)
// Class_0072efe0
KIND(0x100401, ROOM_OF(Class_0072efe0, 0x78), HEAP, FUN_0045c450, FUN_0045c8d0,
     FUN_0045c8f0, FUN_0045c900, DAT_0075f5f0)
// Class_00730f90
KIND(0x104, ROOM_OF(Class_00730f90, 0x870), HEAP, FUN_0047b4b0, FUN_0045c940,
     FUN_0045c960, FUN_0045c970, DAT_0075f5e0)
// Class_0073ac24
int Class_0073ac24::FUN_0045c9d0()
{
    return 0x2004;
}
MADE(0x2004, ROOM_OF(Class_0073ac24, 0xb4), HEAP, FUN_00590150, FUN_0045c9b0, FUN_0045c9e0,
     DAT_0075f5d0)
// Class_0073a940
int Class_0073a940::FUN_0045ca40()
{
    return 0x4004;
}
// (its constructor, 0x55bae0, takes two arguments, both 0 here)
extern "C" Type_0075a030 DAT_0075f5c0;
extern "C" Class_0073d150 *FUN_0045ca20()
{
    Class_0073a940 *object = (Class_0073a940 *)HEAP(ROOM_OF(Class_0073a940, 0x1c4));
    return (Class_0073d150 *)(object ? object->FUN_0055bae0(0, 0) : 0);
}
extern "C" void FUN_0045ca50()
{
    DAT_0075f5c0.add(0x4004, ROOM_OF(Class_0073a940, 0x1c4), FUN_0045ca20);
}
// Class_0073aa64
int Class_0073aa64::FUN_0045cab0()
{
    return 0x1004;
}
MADE(0x1004, ROOM_OF(Class_0073aa64, 0xe0), HEAP, FUN_005735f0, FUN_0045ca90, FUN_0045cac0,
     DAT_0075f5b0)
// Class_00730a1c
int Class_00730a1c::FUN_0045cb20()
{
    return 0x404;
}
MADE(0x404, ROOM_OF(Class_00730a1c, 0x2f0), HEAP, FUN_0046b990, FUN_0045cb00, FUN_0045cb30,
     DAT_0075f5a0)
// Class_0073ab3c
int Class_0073ab3c::FUN_0045cb90()
{
    return 0x804;
}
MADE(0x804, ROOM_OF(Class_0073ab3c, 0x2cc), HEAP, FUN_00578b10, FUN_0045cb70, FUN_0045cba0,
     DAT_0075f590)
// Class_00733b90
int Class_00733b90::FUN_0045cc00()
{
    return 0x204;
}
MADE(0x204, ROOM_OF(Class_00733b90, 0x2cc), HEAP, FUN_004c73b0, FUN_0045cbe0, FUN_0045cc10,
     DAT_0075f580)
// Class_007398f0
KIND(0x4040101, ROOM_OF(Class_007398f0, 0x154), HEAP, FUN_00556e70, FUN_0045cc50,
     FUN_0045cc70, FUN_0045cc80, DAT_0075f570)
// Class_0073933c
KIND(0x2040101, ROOM_OF(Class_0073933c, 0x11c), HEAP, FUN_00556310, FUN_0045ccc0,
     FUN_0045cce0, FUN_0045ccf0, DAT_0075f560)
// Class_00738d7c
KIND(0x1040101, ROOM_OF(Class_00738d7c, 0x14c), HEAP, FUN_005546e0, FUN_0045cd30,
     FUN_0045cd50, FUN_0045cd60, DAT_0075f550)
// Class_0073ceec
KIND(0x20004, ROOM_OF(Class_0073ceec, 0x19c), HEAP, FUN_006ce8a0, FUN_0045cda0,
     FUN_0045cdc0, FUN_0045cdd0, DAT_0075f540)
// Class_0072bcf8
KIND(0x1020201, ROOM_OF(Class_0072bcf8, 0x80), HEAP, FUN_004163d0, FUN_0045ce10,
     FUN_0045ce30, FUN_0045ce40, DAT_0075f530)
// Class_0073832c
KIND(0x1002, ROOM_OF(Class_0073832c, 0x80), HEAP, FUN_005507a0, FUN_0045ce80,
     FUN_0045cea0, FUN_0045ceb0, DAT_0075f520)
// Class_00735148
KIND(0x202, ROOM_OF(Class_00735148, 0x70), HEAP, FUN_0052e2e0, FUN_0045cef0,
     FUN_0045cf10, FUN_0045cf20, DAT_0075f510)
// Class_0072e3d8
KIND(0x402, ROOM_OF(Class_0072e3d8, 0x6c), HEAP, FUN_0045bef0, FUN_0045cf60,
     FUN_0045cf80, FUN_0045cf90, DAT_0075f500)
// Class_0073118c
KIND(0x802, ROOM_OF(Class_0073118c, 0x74), HEAP, FUN_00497880, FUN_0045cfd0,
     FUN_0045cff0, FUN_0045d000, DAT_0075f4f0)
// Class_0072c21c
KIND(0x2100401, ROOM_OF(Class_0072c21c, 0x90), FUN_00460b30, FUN_00416b80, FUN_0045d040,
     FUN_0045d060, FUN_0045d070, DAT_0075f4e0)
// Class_0072cdc4
KIND(0x10201, ROOM_OF(Class_0072cdc4, 0x9c), HEAP, FUN_00439470, FUN_0045d0b0,
     FUN_0045d0d0, FUN_0045d0e0, DAT_0075f4d0)
// Class_0072dd94
KIND(0x8004, ROOM_OF(Class_0072dd94, 0x28), FUN_004614b0, FUN_00455a60, FUN_0045d120,
     FUN_0045d140, FUN_0045d150, DAT_0075f4c0)
// Class_00731624
KIND(0x801, ROOM_OF(Class_00731624, 0x74), FUN_00461700, FUN_00497ec0, FUN_0045d190,
     FUN_0045d1b0, FUN_0045d1c0, DAT_0075f4b0)
// Class_0072d2e4
KIND(0x2c00101, ROOM_OF(Class_0072d2e4, 0x238), HEAP, FUN_0043a0d0, FUN_0045d200,
     FUN_0045d220, FUN_0045d230, DAT_0075f4a0)
// Class_007355e0
KIND(0x20c00101, ROOM_OF(Class_007355e0, 0x1c0), HEAP, FUN_0052e880, FUN_0045d270,
     FUN_0045d290, FUN_0045d2a0, DAT_0075f490)
// Class_00735bc4
KIND(0x8c00101, ROOM_OF(Class_00735bc4, 0x1d8), HEAP, FUN_00531f70, FUN_0045d2e0,
     FUN_0045d300, FUN_0045d310, DAT_0075f480)
// Class_00731b44
KIND(0x4c00101, ROOM_OF(Class_00731b44, 0x1d0), HEAP, FUN_00498c60, FUN_0045d350,
     FUN_0045d370, FUN_0045d380, DAT_0075f470)
// Class_0072de08
KIND(0x10c00101, ROOM_OF(Class_0072de08, 0x1c8), HEAP, FUN_00459380, FUN_0045d3c0,
     FUN_0045d3e0, FUN_0045d3f0, DAT_0075f460)
// Class_007377f4
KIND(0x1c00101, ROOM_OF(Class_007377f4, 0x1e0), HEAP, FUN_0054c4f0, FUN_0045d430,
     FUN_0045d450, FUN_0045d460, DAT_0075f450)
// Class_00739ec0
KIND(0x80000000, ROOM_OF(Class_00739ec0, 0x3c), HEAP, FUN_0055ae50, FUN_0045d4a0,
     FUN_0045d4c0, FUN_0045d4d0, DAT_0075f440)
// Class_0072c744
KIND(0x10101, ROOM_OF(Class_0072c744, 0x2f4), HEAP, FUN_004172e0, FUN_0045d510,
     FUN_0045d530, FUN_0045d540, DAT_0075f430)
// Class_00733594
KIND(0x20101, ROOM_OF(Class_00733594, 0x160), HEAP, FUN_004c12d0, FUN_0045d580,
     FUN_0045d5a0, FUN_0045d5b0, DAT_0075f420)
// Class_00732688
KIND(0xc00101, ROOM_OF(Class_00732688, 0x198), HEAP, FUN_004a59b0, FUN_0045d5f0,
     FUN_0045d610, FUN_0045d620, DAT_0075f410)
// Class_0073a350
KIND(0x1100401, ROOM_OF(Class_0073a350, 0x80), FUN_00460d90, FUN_0055b000, FUN_0045d660,
     FUN_0045d680, FUN_0045d690, DAT_0075f400)
// Class_00730438
KIND(0x40401, ROOM_OF(Class_00730438, 0x8c), FUN_00460410, FUN_004620e0, FUN_0045d6d0,
     FUN_0045d6f0, FUN_0045d700, DAT_0075f3f0)
// Class_0072fed8
KIND(0x1020401, ROOM_OF(Class_0072fed8, 0x8c), FUN_004601b0, FUN_0045f5a0, FUN_0045d740,
     FUN_0045d760, FUN_0045d770, DAT_0075f3e0)
// Class_00732114
KIND(0x10401, ROOM_OF(Class_00732114, 0x138), FUN_0045fcf0, FUN_0049ba30, FUN_0045d7b0,
     FUN_0045d7d0, FUN_0045d7e0, DAT_0075f3d0)
// Class_00737df8
KIND(0x20201, ROOM_OF(Class_00737df8, 0x70), HEAP, FUN_0054faf0, FUN_0045d820,
     FUN_0045d840, FUN_0045d850, DAT_0075f3c0)
// Class_00732c88
KIND(0x10004, ROOM_OF(Class_00732c88, 0x2c), FUN_00460ff0, FUN_004b7cd0, FUN_0045d890,
     FUN_0045d8b0, FUN_0045d8c0, DAT_0075f3b0)
// Class_0072f9b0
KIND(0x20401, ROOM_OF(Class_0072f9b0, 0x74), FUN_0045ff50, FUN_0045eaf0, FUN_0045d900,
     FUN_0045d920, FUN_0045d930, DAT_0075f3a0)
// Class_0072d8d4
KIND(0x102, ROOM_OF(Class_0072d8d4, 0x104), HEAP, FUN_0044c760, FUN_0045d970,
     FUN_0045d990, FUN_0045d9a0, DAT_0075f390)
// Class_007367d0
KIND(0x80401, ROOM_OF(Class_007367d0, 0xac), FUN_00460670, FUN_00544f50, FUN_0045d9e0,
     FUN_0045da00, FUN_0045da10, DAT_0075f380)
// Class_00733060
KIND(0x201, ROOM_OF(Class_00733060, 0x6c), HEAP, FUN_004bdae0, FUN_0045da50,
     FUN_0045da70, FUN_0045da80, DAT_0075f370)
// LSClass_007549f8
KIND(0x2002, ROOM_OF(LSClass_007549f8, 0x6c), HEAP, LS_00550020, LS_0045f290,
     LS_0045f2b0, LS_0045f2c0, LSDAT_007805c8)
// LSClass_00754f10
KIND(0x40c00101, ROOM_OF(LSClass_00754f10, 0x1c0), HEAP, LS_00550240, LS_0045f300,
     LS_0045f320, LS_0045f330, LSDAT_007805b8)
