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

// A text shared with a new empty one
static __forceinline void empty_text(LSType_00715ff0 &text)
{
    LSType_00715ff0 empty;
    empty.init();
    text.release();
    text.copy(&empty);
    empty.release();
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

// Whether an object is the player's
static __forceinline int own(Class_00730aec *object)
{
    if (!object->FUN_00477690())
        return 0;
    WORD bit = object->FUN_00477690()->field_8->field_30;
    return bit == DAT_00767a68->FUN_0047e0a0()->field_8->field_30;
}

#endif
