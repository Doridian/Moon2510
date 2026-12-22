// A window whose text scrolls by itself (its field_3c: 1 about to start, 2 on
// its way), and a window drawn from its image. Only in Lost Souls.
#include <windows.h>
#include "looks.h"

// The top of the first line with any characters, as its image has them: the
// least of theirs; none: no line has any
static __forceinline int first_top(const Class_0073c8bc *image, int &top)
{
    int line = 0;
    for (; line < image->field_5c.field_8; line++)
        if (image->field_5c.field_4[line].field_8)
            break;
    if (line == image->field_5c.field_8)
        return 0;
    const LineCharacters &characters = image->field_5c.field_4[line];
    for (int i = 0; i < characters.field_8; i++)
        if (top > image->field_70.field_4[characters.field_4[i]]->field_8.top)
            top = image->field_70.field_4[characters.field_4[i]]->field_8.top;
    return 1;
}

// And the bottom of the last with any: the most of theirs
static __forceinline int last_bottom(const Class_0073c8bc *image, int &bottom)
{
    int line = image->field_5c.field_8 - 1;
    for (; line >= 0; line--)
        if (image->field_5c.field_4[line].field_8)
            break;
    if (line == -1)
        return 0;
    const LineCharacters &characters = image->field_5c.field_4[line];
    for (int i = 0; i < characters.field_8; i++)
        if (bottom < image->field_70.field_4[characters.field_4[i]]->field_8.bottom)
            bottom = image->field_70.field_4[characters.field_4[i]]->field_8.bottom;
    return 1;
}

// Drawn from its image, unless it's hidden or has none, and its children
void Class_0073c8d0::FUN_00667640(int how)
{
    if (field_30 >> 7 & 1 || !field_8.field_8)
        return;
    LS_0063bc80(how);
    Class_0073c8d0 *child;
    for (int i = 0; (child = FUN_005463a0(i)) != 0; i++)
        child->FUN_00667640(how & ~2);
}

void Class_0073c8d0::LS_0067a900()
{
    int bottom = 0x80000000;
    if (last_bottom(field_8.field_4[0], bottom))
        field_48 = FUN_006676d0().top - bottom;
}

void Class_0073c8d0::LS_0067a980()
{
    int top = 0x7fffffff;
    if (first_top(field_8.field_4[0], top))
        field_48 = FUN_006676d0().bottom - top;
}

void Class_0073c8d0::LS_0067db50(DWORD now, int from)
{
    if (field_3c == 1) {
        switch (from) {
        case 0: {
            int top = 0x7fffffff;
            if (first_top(field_8.field_4[0], top))
                field_48 = FUN_006676d0().top - top;
            break;
        }
        case 1:
            LS_0067a900();
            break;
        case 2: {
            int bottom = 0x80000000;
            if (last_bottom(field_8.field_4[0], bottom))
                field_48 = FUN_006676d0().bottom - bottom;
            break;
        }
        case 3:
            LS_0067a980();
            break;
        }
        field_3c = 2;
        field_50 = now;
    }
    int before = field_48;
    field_54(now - field_50, &field_48);
    field_38 = field_38 || before != field_48;
}
