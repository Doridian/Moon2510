// The game's pools: objects of one size, made 512 at a time and given back
// to the pool. The class's operator new and delete take them from it
// (allocate_command and 0x4615e0 are the commands'). There are 13, one a class
// template with a vtable for each size (0x730400 to 0x730430).
#ifndef E2150_POOL_H
#define E2150_POOL_H

#include <windows.h>
#include <string.h>
#include "counted.h"
#include "string.h"

template <int ROOM>
class Pool {
public:
    enum { COUNT = 512 };               // the objects of a block

    virtual void *delete_pool(unsigned flags);  // the deleting destructor

    // An object's room, whatever it is
    struct Room {
        BYTE bytes[ROOM];
    };

    __forceinline void construct(const Vftable *table, int clear)
    {
        set_vftable(this, table);
        block_count = 0;
        used_count = 0;
        clears_objects = clear;
    }

    __forceinline void destruct(const Vftable *table)
    {
        set_vftable(this, table);
        for (BYTE i = 0; i < block_count; i++) {
            deallocate(blocks[i]);
            deallocate(free_numbers[i]);
        }
    }

    // A block more, all its objects free; the arrays' own addresses are
    // tested, not what was allocated
    __forceinline bool grow(BYTE block)
    {
        blocks[block] = (Room *)allocate_cleared(COUNT * sizeof(Room));
        free_numbers[block] = (WORD *)allocate_cleared(COUNT * sizeof(WORD));
        if (free_numbers && blocks) {
            for (WORD i = 0; i < COUNT; i++)
                free_numbers[block][i] = COUNT - 1 - i;
            free_counts[block] = COUNT;
        }
        return free_numbers && blocks;
    }

    // A block with an object free, a new one if none has
    __forceinline bool find(BYTE *block)
    {
        for (BYTE i = 0; i < block_count; i++)
            if (free_counts[i] > 0) {
                *block = i;
                return true;
            }
        if (!grow(block_count))
            return false;
        *block = block_count++;
        return true;
    }

    __forceinline void *allocate()
    {
        BYTE block;
        if (!find(&block))
            return 0;
        WORD free = free_counts[block];
        int index = free_numbers[block][free - 1];
        Room *room = &blocks[block][index];
        free_counts[block] = free - 1;
        used_count++;
        if (clears_objects)
            memset(room, 0, sizeof(Room));
        return room;
    }

    __forceinline void give_back(void *object)
    {
        Room *room = (Room *)object;
        BYTE block;
        for (block = 0; block < block_count; block++)
            if (room >= blocks[block] && room <= &blocks[block][COUNT - 1])
                break;
        free_numbers[block][free_counts[block]] = room - blocks[block];
        used_count--;
        free_counts[block]++;
    }

    Room *blocks[256];                  // the blocks
    WORD *free_numbers[256];            // each block's free objects, by number: the last is
                                        // the next given
    WORD free_counts[256];              // how many each has free
    WORD used_count;                    // the objects in use
    BYTE block_count;                   // the blocks
    int clears_objects;                 // whether an object is cleared as it's given
};

#endif
