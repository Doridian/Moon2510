// The game's pools: objects of one size, made 512 at a time and given back
// to the pool. The class's operator new and delete take them from it
// (0x4614b0 and 0x4615e0 are the commands'). There are 13, one a class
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
        field_a06 = 0;
        field_a04 = 0;
        field_a08 = clear;
    }

    __forceinline void destruct(const Vftable *table)
    {
        set_vftable(this, table);
        for (BYTE i = 0; i < field_a06; i++) {
            deallocate(field_4[i]);
            deallocate(field_404[i]);
        }
    }

    // A block more, all its objects free; the arrays' own addresses are
    // tested, not what was allocated
    __forceinline bool grow(BYTE block)
    {
        field_4[block] = (Room *)allocate_cleared(COUNT * sizeof(Room));
        field_404[block] = (WORD *)allocate_cleared(COUNT * sizeof(WORD));
        if (field_404 && field_4) {
            for (WORD i = 0; i < COUNT; i++)
                field_404[block][i] = COUNT - 1 - i;
            field_804[block] = COUNT;
        }
        return field_404 && field_4;
    }

    // A block with an object free, a new one if none has
    __forceinline bool find(BYTE *block)
    {
        for (BYTE i = 0; i < field_a06; i++)
            if (field_804[i] > 0) {
                *block = i;
                return true;
            }
        if (!grow(field_a06))
            return false;
        *block = field_a06++;
        return true;
    }

    __forceinline void *allocate()
    {
        BYTE block;
        if (!find(&block))
            return 0;
        WORD free = field_804[block];
        int index = field_404[block][free - 1];
        Room *room = &field_4[block][index];
        field_804[block] = free - 1;
        field_a04++;
        if (field_a08)
            memset(room, 0, sizeof(Room));
        return room;
    }

    __forceinline void give_back(void *object)
    {
        Room *room = (Room *)object;
        BYTE block;
        for (block = 0; block < field_a06; block++)
            if (room >= field_4[block] && room <= &field_4[block][COUNT - 1])
                break;
        field_404[block][field_804[block]] = room - field_4[block];
        field_a04--;
        field_804[block]++;
    }

    Room *field_4[256];                 // the blocks
    WORD *field_404[256];               // each block's free objects, by number: the last is
                                        // the next given
    WORD field_804[256];                // how many each has free
    WORD field_a04;                     // the objects in use
    BYTE field_a06;                     // the blocks
    int field_a08;                      // whether an object is cleared as it's given
};

#endif
