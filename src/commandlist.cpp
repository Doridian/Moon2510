// The commands what's selected can be given (Class_00731024, src/interface.h):
// one added, and the list sorted.
#include <windows.h>
#include "interface.h"
#include "command.h"
#include "string.h"
#include "array.h"

extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's type, or 0

static __forceinline void share_text(LSType_00715ff0 &to, const LSType_00715ff0 &from)
{
    to.release();
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

static __forceinline void copy(Type_0047ae00 &to, const Type_0047ae00 &from)
{
    to.field_0 = from.field_0;
    to.field_4 = from.field_4;
    to.field_8 = from.field_8;
    to.field_c = from.field_c;
    to.field_10 = from.field_10;
    share_text(to.field_14, from.field_14);
    to.field_18 = from.field_18;
    share_text(to.field_1c, from.field_1c);
    to.field_20 = from.field_20;
    share_text(to.field_24, from.field_24);
}

// A command of its own, made as the copy of another
struct CommandCopy {
    __forceinline CommandCopy(const Type_0047ae00 &from)
    {
        field_0.field_0 = from.field_0;
        field_0.field_4 = from.field_4;
        field_0.field_8 = from.field_8;
        field_0.field_c = from.field_c;
        field_0.field_10 = from.field_10;
        field_0.field_14.field_0 = from.field_14.field_0;
        field_0.field_14.field_0->field_0++;
        field_0.field_18 = from.field_18;
        field_0.field_1c.field_0 = from.field_1c.field_0;
        field_0.field_1c.field_0->field_0++;
        field_0.field_20 = from.field_20;
        field_0.field_24.field_0 = from.field_24.field_0;
        field_0.field_24.field_0->field_0++;
    }

    struct Raw {                        // Type_0047ae00's, with nothing in it at first
        int field_0, field_4, field_8, field_c, field_10;
        struct { LSType_00715ff0::Buffer *field_0; } field_14;
        int field_18;
        struct { LSType_00715ff0::Buffer *field_0; } field_1c;
        int field_20;
        struct { LSType_00715ff0::Buffer *field_0; } field_24;
    } field_0;

    __forceinline Type_0047ae00 *command() { return (Type_0047ae00 *)&field_0; }
};

// MFC's SetSize, inline: a new element is the command 2 with no texts
static __forceinline void construct_elements(Type_0047ae00 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++) {
        Type_0047ae00 *made = ::new ((void *)elements) Type_0047ae00;
        if (made) {
            made->field_0 = 2;
            made->field_4 = 0;
            made->field_8 = 0;
            made->field_c = 0;
            made->field_10 = 0;
            made->field_18 = 0;
            made->field_20 = -1;
        }
    }
}

static __forceinline void destruct_elements(Type_0047ae00 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0047ae00(0);
}

void Class_00731024::FUN_00477e30(const Type_0047ae00 &command)
{
    for (int i = 0; i < field_8; i++)
        if (field_4[i].field_0 == command.field_0) {
            if (i == -1)
                break;
            if ((command.field_c == 0) != (field_4[i].field_c == 0))
                field_4[i].field_c = 0;
            if ((command.field_10 == 0) != (field_4[i].field_10 == 0))
                field_4[i].field_10 = 1;
            if (field_4[i].field_4 && !field_4[i].field_8) {
                // the two have different names: it goes by none of them
                const WCHAR *name = field_4[i].field_14.field_0->field_c;
                if (lstrlenW(name) == (int)command.field_14.field_0->field_8
                    && !wcscmp(command.field_14.field_0->field_c, name))
                    return;
                field_4[i].field_8 = 1;
                return;
            }
            if (command.field_18 == field_4[i].field_18)
                return;
            Type_004589d0 *type = FUN_00458a60(command.field_0);
            if (!type || type->field_6 != 2)
                return;
            int index = field_8;
            array_set_size(this, index + 1);
            copy(field_4[index], command);
            return;
        }
    int index = field_8;
    FUN_0047a580(index + 1, -1, 1);
    field_4[index].FUN_0047ad60(&command);
}

static __forceinline void sort(Class_00731024 *list, int first, int last, int called)
{
    if (last == -1) {
        last = list->field_8 - 1;
        if (list->field_8 == 0)
            return;
    }
    int i = first;
    int j = last;
    CommandCopy middle(list->field_4[(first + last) / 2]);
    while (i < j) {
        while (list->field_14(&list->field_4[i], middle.command()))
            i++;
        while (list->field_14(middle.command(), &list->field_4[j]))
            j--;
        if (i > j)
            break;
        CommandCopy kept(list->field_4[i]);
        copy(list->field_4[i], list->field_4[j]);
        if (called)
            list->field_4[j].FUN_0047ad60(kept.command());
        else
            copy(list->field_4[j], *kept.command());
        i++;
        j--;
        kept.command()->field_24.release();
        kept.command()->field_1c.release();
        kept.command()->field_14.release();
    }
    if (first < j)
        list->FUN_0047a940(first, j);
    if (i < last)
        list->FUN_0047a940(i, last);
    middle.command()->FUN_0047ad00();
}

void Class_00731024::FUN_004783d0()
{
    sort(this, 0, -1, 1);
}

void Class_00731024::FUN_0047a940(int first, int last)
{
    sort(this, first, last, 0);
}

void Class_00731024::FUN_00478340()
{
    if (field_8 > 0) {
        Type_0047ae00 *element = field_4;
        for (int count = field_8; count; count--, element++)
            element->~Type_0047ae00();
        field_8 = 0;
    }
}
