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
static __forceinline void close_tip(Class_0073c668 *&tip)
{
    if (tip && tip->FUN_00546c50_s3())
        tip->FUN_0063aa60();
    if (tip)
        tip->give_up();
    tip = 0;
}
static __forceinline void close_tip_called(Class_0073c668 *&tip)
{
    if (tip && tip->FUN_00546c50_s3())
        tip->FUN_0063aa60();
    if (tip)
        tip->FUN_00462c20();
    tip = 0;
}

// Every tip of an array closed and let go of, and the array emptied: a macro,
// as VC6 reads the array anew at each step only from the object itself
#define CLOSE_TIPS(tips)                                                       \
    {                                                                          \
        int count = tips.field_8;                                              \
        for (int i = 0; i < count; i++) {                                      \
            if (tips.field_4[i] && tips.field_4[i]->FUN_00546c50_s3())         \
                tips.field_4[i]->FUN_0063aa60();                               \
            set_window(tips.field_4[i], (Class_0073c668 *)0);                  \
        }                                                                      \
        if (tips.field_8 > 0) {                                                \
            Class_0073c668 **tip = tips.field_4;                               \
            for (int left = tips.field_8; left; left--, tip++)                 \
                if (*tip)                                                      \
                    (*tip)->give_up();                                         \
            tips.field_8 = 0;                                                  \
        }                                                                      \
    }

// The same by calls
#define CLOSE_TIPS_CALLED(tips)                                                \
    {                                                                          \
        int count = tips.field_8;                                              \
        for (int i = 0; i < count; i++) {                                      \
            if (tips.field_4[i] && tips.field_4[i]->FUN_00546c50_s3())         \
                tips.field_4[i]->FUN_0063aa60();                               \
            if (tips.field_4[i])                                               \
                tips.field_4[i]->FUN_00462c20();                               \
            tips.field_4[i] = 0;                                               \
        }                                                                      \
        if (tips.field_8 > 0) {                                                \
            Type_006cde90 *tip = (Type_006cde90 *)tips.field_4;                \
            for (int left = tips.field_8; left; left--, tip++)                 \
                tip->FUN_006cdeb0(0);                                          \
            tips.field_8 = 0;                                                  \
        }                                                                      \
    }

// MFC's Add of a tip, with its SetSize inline
static __forceinline void construct_elements(Class_0073c668 **tips, int count)
{
    WindowArray<Class_0073c668>::make_elements((WindowSlot *)tips, count);
}
static __forceinline void destruct_elements(Class_0073c668 **tips, int count)
{
    for (; count; count--, tips++)
        if (*tips)
            (*tips)->FUN_00462c20();
}
#define ADD_TIP(tips, tip)                                                     \
    {                                                                          \
        int index = tips.field_8;                                              \
        array_set_size(&tips, index + 1);                                      \
        assign_window(tips.field_4[index], tip);                               \
    }

static __forceinline Class_0073c668 *new_tip()
{
    Class_0073c668 *tip = (Class_0073c668 *)FUN_006f32e0(sizeof *tip);
    return tip ? tip->FUN_0063a730() : 0;
}

static __forceinline Class_0073b310 *new_label()
{
    Class_0073b310 *label = (Class_0073b310 *)FUN_006f32e0(sizeof *label);
    return label ? label->FUN_0062bab0() : 0;
}

// The keys of a command added to its tip's text
extern "C" void __stdcall FUN_00408990(int place, int key, int shift, LSType_00715ff0 *out, int a);

// A text shared with a new empty one
static __forceinline void empty_text(LSType_00715ff0 &text)
{
    LSType_00715ff0 empty;
    empty.init();
    text.release();
    text.copy(&empty);
    empty.release();
}

// An entry's name in the player's language, by its id, or an empty text
static __forceinline void name_of(int id, LSType_00715ff0 &name)
{
    if ((id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c) {
        Type_006fe590 key;
        key.make("translate");
        key.append(DAT_00767ac0.field_4.field_4[id >> 16].field_10[id & 0xffff].field_4);
        const char *text = key.field_0->field_c;
        if (!look_up_text(&name, text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

// An entry's values, by its id
static __forceinline Type_00550230 *values_of(int id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].entry((WORD)id)->field_18;
}

// A text looked up unless it's there already
static __forceinline void look_up_once(LSType_00715ff0 &text, const char *key)
{
    if (!text.field_0->field_8)
        look_up_text(&text, key);
}

// A static text made and looked up, both once
#define FORMAT(text, guard, bit, destroyed, key)                               \
    START_STATIC(text, guard, bit, destroyed)                                  \
    look_up_once(text, key);

// Whether an object is the player's
static __forceinline int own(Class_00730aec *object)
{
    if (!object->FUN_00477690())
        return 0;
    WORD bit = object->FUN_00477690()->field_8->field_30;
    return bit == DAT_00767a68->FUN_0047e0a0()->field_8->field_30;
}

// One of two texts, both looked up once: the long one if it's across
#define LONG_OR_SHORT(name, text, bit, destroyed, key, text_2, guard_2, bit_2, destroyed_2, key_2, guard) \
    {                                                                          \
        START_STATIC(text, guard, bit, destroyed)                              \
        START_STATIC(text_2, guard_2, bit_2, destroyed_2)                      \
        if (!text.field_0->field_8) {                                          \
            look_up_text(&text, key);                                          \
            look_up_text(&text_2, key_2);                                      \
        }                                                                      \
        name.ref(field_19c ? &text : &text_2);                                 \
    }

// The text shown at the end of its page, in place of the one there was
#define SHOW_TEXT(text)                                                        \
    {                                                                          \
        RECT all = { 0, 0, 0, 0 };                                             \
        RECT place = { 0, 0, 0, 0 };                                           \
        tabs()->FUN_00667850(&all);                                            \
        int margin = (int)(DAT_00a3d2e0 * -2.0f);                              \
        int left = field_214 - margin + all.left;                              \
        int right = field_204.right - (int)(DAT_00a3d2e0 * 2.0f) - field_204.left + left;       \
        int top = field_218 - margin + all.top;                                \
        int bottom = field_204.bottom - field_204.top + margin + top;          \
        int length = text.field_0->field_8;                                    \
        if (text.own_char(length - 1) == '\n')                                \
            text.own_char(text.field_0->field_8 - 1) = 0;                      \
        SIZE size = FUN_00665980(text.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font(0), -1, 0);      \
        place.left = left;                                                     \
        place.right = left + size.cx;                                          \
        place.top = top;                                                       \
        if (place.right > right) {                                             \
            place.right = right;                                               \
            place.bottom = bottom;                                             \
        } else {                                                               \
            place.bottom = top + size.cy;                                      \
            if (place.bottom > bottom)                                         \
                place.bottom = bottom;                                         \
        }                                                                      \
        Class_0073badc *old = (Class_0073badc *)FUN_0062a140(0x600f);                        \
        if (old)                                                               \
            old->FUN_0062b190();                                               \
        new_label()->FUN_0062baf0(text.field_0->field_c, 0x90000000, &place, this, 0x600f,      \
                                  DAT_00a3d2ec[2]);                            \
    }

#endif
