// What the pages' functions have inline (src/selectedpage.cpp,
// src/itempages.cpp): tips closed and let go of, texts shared.
#ifndef E2150_PAGETOOLS_H
#define E2150_PAGETOOLS_H

#include <stdlib.h>
#include "pages.h"
#include "params.h"
#include "game.h"
#include "unit.h"
#include "player.h"
#include "dialogtext.h"

// A tip closed, let go of and its slot emptied, inline and by calls
static __forceinline void close_tip(ControlTip *&tip)
{
    if (tip && tip->FUN_00546c50_s3())
        tip->FUN_0063aa60();
    if (tip)
        tip->give_up();
    tip = 0;
}
static __forceinline void close_tip_called(ControlTip *&tip)
{
    if (tip && tip->FUN_00546c50_s3())
        tip->FUN_0063aa60();
    if (tip)
        tip->release_reference();
    tip = 0;
}

// A tip let go of and its slot emptied: the slot is looked up once, before
static __forceinline void let_go(ControlTip *&tip)
{
    HeldReference &slot = (HeldReference &)tip;
    if (slot.held)
        slot.held->release_reference();
    slot.held = 0;
}

// Every tip of an array closed and let go of, and the array emptied: a macro,
// as VC6 reads the array anew at each step only from the object itself
#define CLOSE_TIPS(tips)                                                       \
    {                                                                          \
        int count = tips.count;                                                \
        for (int i = 0; i < count; i++) {                                      \
            if (tips.elements[i] && tips.elements[i]->FUN_00546c50_s3())       \
                tips.elements[i]->FUN_0063aa60();                              \
            set_window(tips.elements[i], (ControlTip *)0);                     \
        }                                                                      \
        if (tips.count > 0) {                                                  \
            ControlTip **tip = tips.elements;                                  \
            for (int left = tips.count; left; left--, tip++)                   \
                if (*tip)                                                      \
                    (*tip)->give_up();                                         \
            tips.count = 0;                                                    \
        }                                                                      \
    }

// The same by calls, DESTROY of each slot at the end
#define CLOSE_TIPS_CALLED(tips) CLOSE_TIPS_BY(tips, deleting_destructor(0))
#define CLOSE_TIPS_BY(tips, DESTROY)                                           \
    {                                                                          \
        int count = tips.count;                                                \
        for (int i = 0; i < count; i++) {                                      \
            if (tips.elements[i] && tips.elements[i]->FUN_00546c50_s3())       \
                tips.elements[i]->FUN_0063aa60();                              \
            HeldReference *tip = (HeldReference *)&tips.elements[i];           \
            if (tip->held)                                                     \
                tip->held->release_reference();                                \
            tip->held = 0;                                                     \
        }                                                                      \
        if (tips.count > 0) {                                                  \
            HeldReference *tip = (HeldReference *)tips.elements;               \
            for (int left = tips.count; left; left--, tip++)                   \
                tip->DESTROY;                                                  \
            tips.count = 0;                                                    \
        }                                                                      \
    }

// MFC's Add of a tip, with its SetSize inline
static __forceinline void construct_elements(ControlTip **tips, int count)
{
    WindowArray<ControlTip>::make_elements((WindowSlot *)tips, count);
}
static __forceinline void destruct_elements(ControlTip **tips, int count)
{
    for (; count; count--, tips++)
        if (*tips)
            (*tips)->release_reference();
}
#define ADD_TIP(tips, tip)                                                     \
    {                                                                          \
        int index = tips.count;                                                \
        array_set_size(&tips, index + 1);                                      \
        assign_window(tips.elements[index], tip);                              \
    }

static __forceinline ControlTip *new_tip()
{
    ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
    return tip ? tip->construct() : 0;
}

static __forceinline TextControl *new_label()
{
    TextControl *label = (TextControl *)allocate_cleared(sizeof *label);
    return label ? label->construct() : 0;
}

// The keys of a command added to its tip's text
extern "C" void __stdcall FUN_00408990(int place, int key, int shift, WideText *out, int a);

// A text shared with a new empty one
static __forceinline void empty_text(WideText &text)
{
    WideText empty;
    empty.init();
    text.release();
    text.copy(&empty);
    empty.release();
}

// An entry's name in the player's language, by its id, or an empty text
static __forceinline void name_of(int id, WideText &name)
{
    if ((id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
        ByteText key;
        key.make("translate");
        key.append(g_parameters.groups.elements[id >> 16].entries[id & 0xffff].field_4);
        const char *text = key.buffer->text;
        if (!look_up_text(&name, text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

// An entry's values, by its id
static __forceinline ParameterValue *values_of(int id)
{
    return g_parameters.groups.elements[id >> 16].entry((WORD)id)->values;
}

// A text looked up unless it's there already
static __forceinline void look_up_once(WideText &text, const char *key)
{
    if (!text.buffer->length)
        look_up_text(&text, key);
}

// A static text made and looked up, both once
#define FORMAT(text, guard, bit, destroyed, key)                               \
    START_STATIC(text, guard, bit, destroyed)                                  \
    look_up_once(text, key);

// Whether an object is the player's
static __forceinline int own(MapObject *object)
{
    if (!object->player_part())
        return 0;
    WORD bit = object->player_part()->player->player_bit;
    return bit == g_interface->get_part()->player->player_bit;
}

// One of two texts, both looked up once: the long one if it's across
#define LONG_OR_SHORT_OF(is_long, name, text, bit, destroyed, key, text_2, guard_2, bit_2,       \
                         destroyed_2, key_2, guard)                                              \
    {                                                                          \
        START_STATIC(text, guard, bit, destroyed)                              \
        START_STATIC(text_2, guard_2, bit_2, destroyed_2)                      \
        if (!text.buffer->length) {                                            \
            look_up_text(&text, key);                                          \
            look_up_text(&text_2, key_2);                                      \
        }                                                                      \
        name.ref(is_long ? &text : &text_2);                                   \
    }
// the same in a method of the page's
#define LONG_OR_SHORT(name, text, bit, destroyed, key, text_2, guard_2, bit_2, destroyed_2, key_2, guard) \
    LONG_OR_SHORT_OF(field_19c, name, text, bit, destroyed, key, text_2, guard_2, bit_2, destroyed_2,     \
                     key_2, guard)

#endif
