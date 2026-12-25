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

static __forceinline ComboBox *box(Dialog *page, int id)
{
    return (ComboBox *)page->control(id);
}

static __forceinline int has_slot(RunningScript *copy, int slot)
{
    return copy->script.loaded->handlers.elements[slot].function != 0;
}

// A choice's text, title and states from the script, where it has the slot
static __forceinline const WCHAR *choice_text(RunningScript *copy, int slot)
{
    if (has_slot(copy, slot))
        return copy->script.loaded->present_state_text(slot, copy->variables());
    return g_empty_wide_text;
}

static __forceinline const WCHAR *choice_title(RunningScript *copy, int slot)
{
    if (has_slot(copy, slot))
        return copy->script.loaded->handler_second_name(slot);
    return g_empty_wide_text;
}

static __forceinline const WCHAR *choice_state(RunningScript *copy, int slot, int state)
{
    if (has_slot(copy, slot))
        return copy->script.loaded->state_text(slot, state);
    return 0;
}

static __forceinline int choice(RunningScript *copy, int slot)
{
    if (has_slot(copy, slot))
        return copy->script.loaded->state_number(slot, copy->variables());
    return -1;
}

static __forceinline int has_choice(RunningScript *copy, int slot)
{
    return has_slot(copy, slot)
           && copy->script.loaded->state_number(slot, copy->variables()) >= 0;
}

// A choice shown in the page's box: its title, its states, and the one
// that's set
static __forceinline void show_choice(Dialog *page, RunningScript *copy, int slot,
                                      int shown)
{
    page->set_text(CHOICE_TITLES_ID + shown, choice_title(copy, slot));
    int state = 0;
    const WCHAR *line;
    while ((line = choice_state(copy, slot, state++)) != 0)
        box(page, CHOICES_ID + shown)->list->add_last(line);
    int value = choice(copy, slot);
    box(page, CHOICES_ID + shown)->select_line(value);
    call_script_handler_with(copy, slot, value);
}

#endif
