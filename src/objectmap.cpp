// The live objects by their number (src/objectmap.h): put there as they're
// made (PlacedObject::join_numbered_objects), taken out as they go, found by the multiplayer game.
#include <windows.h>
#include <stdlib.h>
#include "player.h"                     // for VC6: FUN_00546400 matches with it read here
#include "unit.h"
#include "lists.h"
#include "objectmap.h"
#include "game.h"
#include "turnflags.h"

// The number the next object without one gets
extern "C" int DAT_00748ed8;
extern "C" DWORD g_turn_flags;          // the game's kind: bit 2 a multiplayer game
extern "C" BYTE DAT_00789cc0;           // bit 0: the map has been destroyed

extern "C" void FUN_00546400()
{
    if (DAT_00789cc0 & 1)
        return;
    DAT_00789cc0 |= 1;
    set_vftable(&g_objects_by_number, &ObjectNumberTable::vftable);
    g_objects_by_number.remove_all((Inline *)0);
    set_vftable(&g_objects_by_number, &ArrayRoot::vftable);
}

extern "C" void FUN_005463c0()
{
    set_vftable(&g_objects_by_number, &ObjectNumberTable::vftable);
    g_objects_by_number.buckets = 0;
    g_objects_by_number.bucket_count = 17;
    g_objects_by_number.field_c = 0;
    g_objects_by_number.free_entries = 0;
    g_objects_by_number.field_14 = 0;
    g_objects_by_number.field_18 = 10;
    atexit(FUN_00546400);
}

extern "C" void FUN_0054bf40()
{
    DAT_00748ed8 = 1;
}

extern "C" void FUN_0054bf50()
{
    g_objects_by_number.remove_all((Inline *)0);
}

// In a multiplayer game, an object given a number, if it has none, and put in
void PlacedObject::join_numbered_objects()
{
    if ((g_turn_flags & TURNS_NETWORK) && is_numbered()) {
        if (object_number == -1)
            object_number = DAT_00748ed8++;
        hold(g_objects_by_number.at(object_number), (CountedObject *)this);
    }
}

// And taken out
void PlacedObject::FUN_0054c140()
{
    if ((g_turn_flags & TURNS_NETWORK) && is_numbered())
        g_objects_by_number.remove(object_number, (ByDestructor *)0, (Inline *)0);
}

extern "C" CountedObject *__stdcall FUN_0054c2a0(unsigned number)
{
    CountedObject *object;
    if (!g_objects_by_number.find(number, object))
        return 0;
    CountedObject *held;
    start(held, object);
    let_go(held);
    return held;
}

ObjectNumberTable *ObjectNumberTable::FUN_0054c310(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all((Inline *)0);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

ObjectNumberEntry *ObjectNumberTable::FUN_0054c3f0()
{
    if (!free_entries) {
        ObjectNumberEntry *entry = (ObjectNumberEntry *)(add_pool_block(&field_14, field_18,
                                                             sizeof(ObjectNumberEntry)) + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    ObjectNumberEntry *entry = free_entries;
    free_entries = entry->next;
    field_c++;
    entry->field_8 = 0;
    construct_elements((EmptySlot *)&entry->field_c, 1);
    return entry;
}
