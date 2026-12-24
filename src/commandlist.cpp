// The commands what's selected can be given (SelectionCommandArray, src/interface.h):
// one added, and the list sorted.
#include <windows.h>
#include "interface.h"
#include "command.h"
#include "string.h"
#include "array.h"

extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0

static __forceinline void share_text(WideText &to, const WideText &from)
{
    to.release();
    to.buffer = from.buffer;
    to.buffer->references++;
}

static __forceinline void copy(MenuCommand &to, const MenuCommand &from)
{
    to.command_type = from.command_type;
    to.field_4 = from.field_4;
    to.field_8 = from.field_8;
    to.field_c = from.field_c;
    to.field_10 = from.field_10;
    share_text(to.command_name, from.command_name);
    to.field_18 = from.field_18;
    share_text(to.field_1c, from.field_1c);
    to.field_20 = from.field_20;
    share_text(to.field_24, from.field_24);
}

// A command of its own, made as the copy of another
struct CommandCopy {
    __forceinline CommandCopy(const MenuCommand &from)
    {
        field_0.field_0 = from.command_type;
        field_0.field_4 = from.field_4;
        field_0.field_8 = from.field_8;
        field_0.field_c = from.field_c;
        field_0.field_10 = from.field_10;
        field_0.field_14.field_0 = from.command_name.buffer;
        field_0.field_14.field_0->references++;
        field_0.field_18 = from.field_18;
        field_0.field_1c.field_0 = from.field_1c.buffer;
        field_0.field_1c.field_0->references++;
        field_0.field_20 = from.field_20;
        field_0.field_24.field_0 = from.field_24.buffer;
        field_0.field_24.field_0->references++;
    }

    struct Raw {                        // MenuCommand's, with nothing in it at first
        int field_0, field_4, field_8, field_c, field_10;
        struct { WideText::Buffer *field_0; } field_14;
        int field_18;
        struct { WideText::Buffer *field_0; } field_1c;
        int field_20;
        struct { WideText::Buffer *field_0; } field_24;
    } field_0;

    __forceinline MenuCommand *command() { return (MenuCommand *)&field_0; }
};

// MFC's SetSize, inline: a new element is the command 2 with no texts
static __forceinline void construct_elements(MenuCommand *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++) {
        MenuCommand *made = ::new ((void *)elements) MenuCommand;
        if (made) {
            made->command_type = 2;
            made->field_4 = 0;
            made->field_8 = 0;
            made->field_c = 0;
            made->field_10 = 0;
            made->field_18 = 0;
            made->field_20 = -1;
        }
    }
}

static __forceinline void destruct_elements(MenuCommand *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

void SelectionCommandArray::add(const MenuCommand &command)
{
    for (int i = 0; i < count; i++)
        if (elements[i].command_type == command.command_type) {
            if (i == -1)
                break;
            if ((command.field_c == 0) != (elements[i].field_c == 0))
                elements[i].field_c = 0;
            if ((command.field_10 == 0) != (elements[i].field_10 == 0))
                elements[i].field_10 = 1;
            if (elements[i].field_4 && !elements[i].field_8) {
                // the two have different names: it goes by none of them
                const WCHAR *name = elements[i].command_name.buffer->text;
                if (lstrlenW(name) == (int)command.command_name.buffer->length
                    && !wcscmp(command.command_name.buffer->text, name))
                    return;
                elements[i].field_8 = 1;
                return;
            }
            if (command.field_18 == elements[i].field_18)
                return;
            CommandType *type = FUN_00458a60(command.command_type);
            if (!type || type->field_6 != 2)
                return;
            int index = count;
            array_set_size(this, index + 1);
            copy(elements[index], command);
            return;
        }
    int index = count;
    FUN_0047a580(index + 1, -1, 1);
    elements[index].FUN_0047ad60(&command);
}

static __forceinline void sort(SelectionCommandArray *list, int first, int last, int called)
{
    if (last == -1) {
        last = list->count - 1;
        if (list->count == 0)
            return;
    }
    int i = first;
    int j = last;
    CommandCopy middle(list->elements[(first + last) / 2]);
    while (i < j) {
        while (list->field_14(&list->elements[i], middle.command()))
            i++;
        while (list->field_14(middle.command(), &list->elements[j]))
            j--;
        if (i > j)
            break;
        CommandCopy kept(list->elements[i]);
        copy(list->elements[i], list->elements[j]);
        if (called)
            list->elements[j].FUN_0047ad60(kept.command());
        else
            copy(list->elements[j], *kept.command());
        i++;
        j--;
        kept.command()->field_24.release();
        kept.command()->field_1c.release();
        kept.command()->command_name.release();
    }
    if (first < j)
        list->FUN_0047a940(first, j);
    if (i < last)
        list->FUN_0047a940(i, last);
    middle.command()->destruct();
}

void SelectionCommandArray::FUN_004783d0()
{
    sort(this, 0, -1, 1);
}

void SelectionCommandArray::FUN_0047a940(int first, int last)
{
    sort(this, first, last, 0);
}

void SelectionCommandArray::FUN_00478340()
{
    if (count > 0) {
        MenuCommand *element = elements;
        for (int count = this->count; count; count--, element++)
            element->~MenuCommand();
        this->count = 0;
    }
}
