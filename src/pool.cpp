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
POOL(g_shot_pool, ROOM_OF(Shot, 0x138), ShotPool, 1, make_shot_pool, destruct_shot_pool,
     allocate_shot, free_shot, own_delete_pool)
// GroundMark (0x20401)
POOL(g_ground_mark_pool, ROOM_OF(GroundMark, 0x74), GroundMarkPool, 1, make_ground_mark_pool,
     destruct_ground_mark_pool,
     allocate_ground_mark, free_ground_mark, own_delete_pool)
// HeldGroundMark (0x1020401)
POOL(g_held_ground_mark_pool, ROOM_OF(HeldGroundMark, 0x8c), HeldGroundMarkPool, 1,
     make_held_ground_mark_pool, destruct_held_ground_mark_pool,
     allocate_held_ground_mark, free_held_ground_mark, own_delete_pool)
// Debris (0x40401)
POOL(g_debris_pool, ROOM_OF(Debris, 0x8c), DebrisPool, 1, make_debris_pool, destruct_debris_pool,
     allocate_debris, free_debris, own_delete_pool)
// PuffSource (0x80401)
POOL(g_puff_source_pool, ROOM_OF(PuffSource, 0xac), PuffSourcePool, 1, make_puff_source_pool,
     destruct_puff_source_pool,
     allocate_puff_source, free_effect, own_delete_pool)
// (not among the saved classes)
POOL(g_puff_pool, ROOM_OF(Puff, 0x14), PuffPool, 0, make_puff_pool, destruct_puff_pool,
     allocate_puff, free_puff, own_delete_pool)
// BuildingBeam (0x2100401)
POOL(g_building_beam_pool, ROOM_OF(BuildingBeam, 0x90), BuildingBeamPool, 1, make_building_beam_pool,
     destruct_building_beam_pool,
     allocate_building_beam, free_building_beam, own_delete_pool)
// LinkBeam (0x1100401)
POOL(g_link_beam_pool, ROOM_OF(LinkBeam, 0x80), LinkBeamPool, 1, make_link_beam_pool, destruct_link_beam_pool,
     allocate_link_beam, free_link_beam, own_delete_pool)
// TimedSteps (0x10004)
POOL(g_timed_steps_pool, ROOM_OF(TimedSteps, 0x2c), TimedStepsPool, 1, make_timed_steps_pool,
     destruct_timed_steps_pool,
     allocate_timed_steps, free_timed_steps, own_delete_pool)
// (not among the saved classes)
POOL(DAT_007614b0, ROOM_OF(BYTE[0x34 * sizeof(void *) / 4], 0x34), Class_00730424, 0, FUN_004611c0,
     FUN_004611f0, allocate_screen_picture, free_screen_picture, own_delete_pool)
// the commands, UnitCommand (0x8004, src/command.h)
POOL(g_unit_command_pool, ROOM_OF(UnitCommand, 0x28), UnitCommandPool, 0, make_unit_command_pool,
     destruct_unit_command_pool,
     allocate_command, free_command, own_delete_pool)
// Mine (0x801)
POOL(g_mine_pool, ROOM_OF(Mine, 0x74), MinePool, 1, make_mine_pool, destruct_mine_pool,
     allocate_mine, free_mine, own_delete_pool)
// (not among the saved classes)
POOL(g_map_region_pool, ROOM_OF(MapRegion, 0x50), MapRegionPool, 0, make_map_region_pool,
     destruct_map_region_pool,
     allocate_map_region, free_map_region, own_delete_pool)
