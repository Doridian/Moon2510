// A window drawn from its image, whose text can be longer than its place
// (src/textscroll.cpp moves it). Only in Lost Souls.
#include <windows.h>
#include "looks.h"
#include "renderer.h"

// A window's image, and one of its lines
__forceinline const Class_0073c8bc *image(const Class_0073c8d0 *window)
{
    return window->field_8.field_4[0];
}

__forceinline Class_0073c8ac *character(const Class_0073c8bc *image, int line, int index)
{
    return image->field_70.field_4[image->field_5c.field_4[line].field_4[index]];
}

void Class_0073c8d0::LS_0063bc80(int how)
{
    int i;
    if (field_3c)
        LS_0067db50(DAT_009dd0c8, field_4c);
    DAT_009dd154(1);
    for (i = 0; i < image(this)->field_c.field_8; i++)
        image(this)->field_c.field_4[i]->LS_0066ee90(how);
    for (i = 0; i < image(this)->field_44.field_8; i++)
        image(this)->field_44.field_4[i]->LS_0066ee90(how);
    __try {
        DAT_009dd154(0);
        if (field_34) {
            if (field_38)
                LS_0063bf40();
            int below = 0;
            for (int line = field_40; line < field_44 && !below; line++)
                for (int i = 0; i < image(this)->field_5c.field_4[line].field_8; i++)
                    if (!character(image(this), line, i)->LS_0066f130(field_48, how)) {
                        Class_0073c8ac *next = LS_0063be90(line, i);
                        if (next)
                            LS_0063bef0(next);
                        field_38 = 1;
                        below = 1;
                        break;
                    }
        } else {
            for (int i = 0; i < image(this)->field_70.field_8; i++)
                image(this)->field_70.field_4[i]->LS_0066ee90(how);
        }
    } __except (1) {
    }
    if (image(this)->field_58)
        image(this)->field_58->LS_0066ee90(how);
    DAT_009dd154(1);
}

void Class_0073c8d0::LS_0063be50(int how)
{
    int i = 0;
    Class_0073c8d0 *child;
    while ((child = FUN_005463a0(i)) != 0) {
        child->FUN_00667640(how & ~2);
        i++;
    }
}

Class_0073c8ac *Class_0073c8d0::LS_0063be90(int line, int index)
{
    const Class_0073c8bc *shown = image(this);
    index++;
    for (; line < shown->field_5c.field_8; line++) {
        if (index < shown->field_5c.field_4[line].field_8)
            return character(shown, line, index);
        index = 0;
    }
    return 0;
}

int Class_0073c8d0::LS_0063bef0(Class_0073c8ac *character)
{
    const RECT &place = FUN_006676d0();
    if ((DWORD)place.bottom < (DWORD)(field_48 + character->field_8.bottom)) {
        field_48 = place.bottom - character->field_8.bottom;
        LS_00404440();
    }
    return (DWORD)place.bottom < (DWORD)(field_48 + character->field_8.bottom);
}

// How much of a texture's part is cut off with this much of its place
__forceinline float cut(const Class_0073c8ac *character, int off)
{
    float part = (float)off / (character->field_8.bottom - character->field_8.top);
    if (part != 0.0f && part < 1.0f)
        return (character->field_18[3] - character->field_18[2]) * part;
    return 0;
}

void Class_0073c8d0::LS_0063bf40()
{
    Class_0073c8bc *shown = field_8.field_4[0];
    if (!shown->field_5c.field_8)
        return;
    const RECT &place = FUN_006676d0();
    field_40 = 0;
    field_44 = shown->field_5c.field_8;
    for (int line = 0; line < shown->field_5c.field_8; line++) {
        if (shown->field_5c.field_4[line].field_8) {
            if (character(shown, line, 0)->field_8.bottom + field_48 >= place.top) {
                for (int i = 0; i < shown->field_5c.field_4[line].field_8; i++) {
                    Class_0073c8ac *whole = character(shown, line, i);
                    whole->field_54 = whole->field_8.top;
                    whole->field_58 = whole->field_8.bottom;
                    whole->field_28 = whole->field_2c = 0;
                }
            } else
                field_40 = line + 1;
            if (character(shown, line, 0)->field_8.bottom + field_48 > place.bottom) {
                field_44 = line + 1;
                break;
            }
        }
    }
    for (; field_40 < shown->field_5c.field_8; field_40++)
        if (shown->field_5c.field_4[field_40].field_8)
            break;
    if (field_40 < shown->field_5c.field_8) {
        int i;
        for (i = 0; i < shown->field_5c.field_4[field_40].field_8; i++) {
            Class_0073c8ac *first = character(shown, field_40, i);
            int top = first->field_8.top;
            first->field_54 = place.top > top + field_48 ? place.top - field_48 : top;
            first->field_28 = cut(first, first->field_54 - top);
            first->field_2c = 0;
            first->field_58 = first->field_8.bottom;
        }
        if (field_44 >= 0 && field_44 <= shown->field_5c.field_8)
            for (i = 0; i < shown->field_5c.field_4[field_44 - 1].field_8; i++) {
                Class_0073c8ac *last = character(shown, field_44 - 1, i);
                int bottom = last->field_8.bottom;
                last->field_58 = place.bottom < bottom + field_48 ? place.bottom - field_48 : bottom;
                last->field_2c = cut(last, bottom - last->field_58);
            }
    }
    field_38 = 0;
}
