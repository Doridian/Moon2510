// The live objects by their number (src/objectmap.h): put there as they're
// made (PlacedObject::join_numbered_objects), taken out as they go, found by the multiplayer game.
#include <windows.h>
#include <stdlib.h>
#include "player.h"                     // for VC6: destruct_objects_by_number matches with it read here
#include "unit.h"
#include "lists.h"
#include "objectmap.h"
#include "game.h"
#include "turnflags.h"

// The number the next object without one gets
extern "C" int g_next_object_number;
extern "C" DWORD g_turn_flags;          // the game's kind: bit 2 a multiplayer game
extern "C" BYTE g_objects_by_number_statics;  // bit 0: the map has been destroyed

extern "C" void destruct_objects_by_number()
{
    if (g_objects_by_number_statics & 1)
        return;
    g_objects_by_number_statics |= 1;
    set_vftable(&g_objects_by_number, &ObjectNumberTable::vftable);
    g_objects_by_number.remove_all((Inline *)0);
    set_vftable(&g_objects_by_number, &ArrayRoot::vftable);
}

extern "C" void construct_objects_by_number()
{
    set_vftable(&g_objects_by_number, &ObjectNumberTable::vftable);
    g_objects_by_number.buckets = 0;
    g_objects_by_number.bucket_count = 17;
    g_objects_by_number.entry_count = 0;
    g_objects_by_number.free_entries = 0;
    g_objects_by_number.blocks = 0;
    g_objects_by_number.block_entries = 10;
    atexit(destruct_objects_by_number);
}

extern "C" void restart_object_numbers()
{
    g_next_object_number = 1;
}

extern "C" void forget_objects_by_number()
{
    g_objects_by_number.remove_all((Inline *)0);
}

// In a multiplayer game, an object given a number, if it has none, and put in
void PlacedObject::join_numbered_objects()
{
    if ((g_turn_flags & TURNS_NETWORK) && is_numbered()) {
        if (object_number == -1)
            object_number = g_next_object_number++;
        hold(g_objects_by_number.at(object_number), (CountedObject *)this);
    }
}

// And taken out
void PlacedObject::leave_numbered_objects()
{
    if ((g_turn_flags & TURNS_NETWORK) && is_numbered())
        g_objects_by_number.remove(object_number, (ByDestructor *)0, (Inline *)0);
}

extern "C" CountedObject *__stdcall object_by_number(unsigned number)
{
    CountedObject *object;
    if (!g_objects_by_number.find(number, object))
        return 0;
    CountedObject *held;
    start(held, object);
    let_go(held);
    return held;
}

ObjectNumberTable *ObjectNumberTable::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all((Inline *)0);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

ObjectNumberEntry *ObjectNumberTable::new_entry()
{
    if (!free_entries) {
        ObjectNumberEntry *entry = (ObjectNumberEntry *)(add_pool_block(&blocks, block_entries,
                                                             sizeof(ObjectNumberEntry)) + 1);
        entry += block_entries - 1;
        for (int i = block_entries - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    ObjectNumberEntry *entry = free_entries;
    free_entries = entry->next;
    entry_count++;
    entry->object_number = 0;
    construct_elements((EmptySlot *)&entry->object, 1);
    return entry;
}
