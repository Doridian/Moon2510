// The game's 13 pools (src/pool.h): for each its constructor and its
// destructor, which run as the program starts and ends, its operator new and
// delete, and its deleting destructor.
#include <stdlib.h>
#include "address.h"
#include "pool.h"
#ifdef PORT                             // for the classes' sizes
#include "command.h"
#include "effects.h"
#include "level.h"
#include "objects.h"
#include "region.h"
#include "shot.h"
#endif


#define POOL(pool, size, Class, clear, construct_, destruct_, new_, delete_, deleting) \
    class Class : public Pool<size> {                                                  \
    public:                                                                            \
        static const Vftable vftable;                                                  \
                                                                                       \
        Class *deleting(unsigned flags);                                               \
    };                                                                                 \
    extern "C" Class pool;                                                             \
    extern "C" void destruct_()                                                        \
    {                                                                                  \
        pool.destruct(&Class::vftable);                                                \
    }                                                                                  \
    extern "C" void construct_()                                                       \
    {                                                                                  \
        pool.construct(&Class::vftable, clear);                                        \
        atexit(destruct_);                                                       \
    }                                                                                  \
    extern "C" void *__stdcall new_(unsigned)                                          \
    {                                                                                  \
        return pool.allocate();                                                        \
    }                                                                                  \
    extern "C" void __stdcall delete_(void *object)                                    \
    {                                                                                  \
        pool.give_back(object);                                                        \
    }                                                                                  \
    Class *Class::deleting(unsigned flags)                                             \
    {                                                                                  \
        destruct(&Class::vftable);                                                     \
        if (flags & 1)                                                                 \
            deallocate(this);                                                          \
        return this;                                                                   \
    }

// Shot (kind 0x10401, src/kinds.cpp)
POOL(DAT_00766f40, ROOM_OF(Shot, 0x138), Class_00730400, 1, FUN_0045fc60, FUN_0045fc90,
     allocate_shot, FUN_0045fe30, own_delete_pool)
// GroundMark (0x20401)
POOL(DAT_00766530, ROOM_OF(GroundMark, 0x74), Class_00730404, 1, FUN_0045fec0, FUN_0045fef0,
     allocate_flash, FUN_00460090, own_delete_pool)
// HeldGroundMark (0x1020401)
POOL(DAT_00765b20, ROOM_OF(HeldGroundMark, 0x8c), Class_00730408, 1, FUN_00460120, FUN_00460150,
     FUN_004601b0, FUN_004602f0, own_delete_pool)
// Debris (0x40401)
POOL(DAT_00765110, ROOM_OF(Debris, 0x8c), Class_0073040c, 1, FUN_00460380, FUN_004603b0,
     FUN_00460410, FUN_00460550, own_delete_pool)
// PuffSource (0x80401)
POOL(DAT_00764700, ROOM_OF(PuffSource, 0xac), Class_00730410, 1, FUN_004605e0, FUN_00460610,
     allocate_effect, FUN_004607b0, own_delete_pool)
// (not among the saved classes)
POOL(DAT_00763cf0, ROOM_OF(Puff, 0x14), Class_00730414, 0, FUN_00460840, FUN_00460870,
     FUN_004608d0, FUN_00460a10, own_delete_pool)
// BuildingBeam (0x2100401)
POOL(DAT_007632e0, ROOM_OF(BuildingBeam, 0x90), Class_00730418, 1, FUN_00460aa0, FUN_00460ad0,
     FUN_00460b30, FUN_00460c70, own_delete_pool)
// LinkBeam (0x1100401)
POOL(DAT_007628d0, ROOM_OF(LinkBeam, 0x80), Class_0073041c, 1, FUN_00460d00, FUN_00460d30,
     FUN_00460d90, FUN_00460ed0, own_delete_pool)
// TimedSteps (0x10004)
POOL(DAT_00761ec0, ROOM_OF(TimedSteps, 0x2c), Class_00730420, 1, FUN_00460f60, FUN_00460f90,
     FUN_00460ff0, FUN_00461130, own_delete_pool)
// (not among the saved classes)
POOL(DAT_007614b0, ROOM_OF(BYTE[0x34 * sizeof(void *) / 4], 0x34), Class_00730424, 0, FUN_004611c0,
     FUN_004611f0, FUN_00461250, FUN_00461390, own_delete_pool)
// the commands, UnitCommand (0x8004, src/command.h)
POOL(DAT_00760aa0, ROOM_OF(UnitCommand, 0x28), Class_00730428, 0, FUN_00461420, FUN_00461450,
     allocate_command, FUN_004615e0, own_delete_pool)
// Mine (0x801)
POOL(DAT_00760090, ROOM_OF(Mine, 0x74), Class_0073042c, 1, FUN_00461670, FUN_004616a0,
     allocate_object, FUN_00461840, own_delete_pool)
// (not among the saved classes)
POOL(DAT_0075f680, ROOM_OF(MapRegion, 0x50), Class_00730430, 0, FUN_004618d0, FUN_00461900,
     FUN_00461960, FUN_00461aa0, own_delete_pool)
