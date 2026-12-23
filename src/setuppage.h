// What the setup's page is made of (src/setuppage.cpp, src/setuplists.cpp):
// its controls' numbers, and the choices the script of the game's kind has
#ifndef E2150_SETUPPAGE_H
#define E2150_SETUPPAGE_H

#include "gamesetup.h"

enum {
    CHOICES_ID = 0x45e,                 // the boxes of the kind's choices,
    CHOICE_TITLES_ID = 0x54d,           // and their titles
    CHOICES = 6,
    FIRST_CHOICE = 4,                   // the script's slot of the first
    TILES_ID = 0x485,                   // what's said of the map: its tile set,
    RESOURCES_ID = 0x486,               // its resources
    SIZE_ID = 0x53d,                    // and its size
    MAPS_ID = 0x511,
    KINDS_ID = 0x524,
    BY_MAP_ID = 0x553,                  // the box that has the races given by the map
    EVENT_RACES = 9                     // the script's event: whether they're the players' to choose
};

static __forceinline Class_0073b744 *box(Class_0073b1bc *page, int id)
{
    return (Class_0073b744 *)page->FUN_0062a140(id);
}

static __forceinline int has_slot(Type_006ce670 *copy, int slot)
{
    return copy->field_8.field_0->field_84.field_4[slot].field_0 != 0;
}

// A choice's text, title and states from the script, where it has the slot
static __forceinline const WCHAR *choice_text(Type_006ce670 *copy, int slot)
{
    if (has_slot(copy, slot))
        return copy->field_8.field_0->FUN_006cfa00(slot, copy->variables());
    return LSDAT_0077ae2c;
}

static __forceinline const WCHAR *choice_title(Type_006ce670 *copy, int slot)
{
    if (has_slot(copy, slot))
        return copy->field_8.field_0->FUN_006cfb20(slot);
    return LSDAT_0077ae2c;
}

static __forceinline const WCHAR *choice_state(Type_006ce670 *copy, int slot, int state)
{
    if (has_slot(copy, slot))
        return copy->field_8.field_0->FUN_006cfac0(slot, state);
    return 0;
}

static __forceinline int choice(Type_006ce670 *copy, int slot)
{
    if (has_slot(copy, slot))
        return copy->field_8.field_0->FUN_006cfa70(slot, copy->variables());
    return -1;
}

static __forceinline int has_choice(Type_006ce670 *copy, int slot)
{
    return has_slot(copy, slot)
           && copy->field_8.field_0->FUN_006cfa70(slot, copy->variables()) >= 0;
}

// A choice shown in the page's box: its title, its states, and the one
// that's set
static __forceinline void show_choice(Class_0073b1bc *page, Type_006ce670 *copy, int slot,
                                      int shown)
{
    page->FUN_0062af90(CHOICE_TITLES_ID + shown, choice_title(copy, slot));
    int state = 0;
    const WCHAR *line;
    while ((line = choice_state(copy, slot, state++)) != 0)
        box(page, CHOICES_ID + shown)->field_6c->add_last(line);
    int value = choice(copy, slot);
    box(page, CHOICES_ID + shown)->FUN_006391b0(value);
    FUN_006ce280(copy, slot, value);
}

#endif
