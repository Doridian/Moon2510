// The commands what's selected can be given (SelectionCommandArray, src/interface.h):
// one added, and the list sorted.
#include <windows.h>
#include "interface.h"
#include "command.h"
#include "string.h"
#include "array.h"

extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0

static __forceinline void share_text(WideText &to, const WideText &from)
{
    to.release();
    to.buffer = from.buffer;
    to.buffer->references++;
}

static __forceinline void copy(MenuCommand &to, const MenuCommand &from)
{
    to.command_type = from.command_type;
    to.has_second_name = from.has_second_name;
    to.field_8 = from.field_8;
    to.field_c = from.field_c;
    to.field_10 = from.field_10;
    share_text(to.command_name, from.command_name);
    to.parameter = from.parameter;
    share_text(to.second_name, from.second_name);
    to.key = from.key;
    share_text(to.description, from.description);
}

// A command of its own, made as the copy of another
struct CommandCopy {
    __forceinline CommandCopy(const MenuCommand &from)
    {
        raw.field_0 = from.command_type;
        raw.field_4 = from.has_second_name;
        raw.field_8 = from.field_8;
        raw.field_c = from.field_c;
        raw.field_10 = from.field_10;
        raw.field_14.field_0 = from.command_name.buffer;
        raw.field_14.field_0->references++;
        raw.field_18 = from.parameter;
        raw.field_1c.field_0 = from.second_name.buffer;
        raw.field_1c.field_0->references++;
        raw.field_20 = from.key;
        raw.field_24.field_0 = from.description.buffer;
        raw.field_24.field_0->references++;
    }

    struct Raw {                        // MenuCommand's, with nothing in it at first
        int field_0, field_4, field_8, field_c, field_10;
        struct { WideText::Buffer *field_0; } field_14;
        int field_18;
        struct { WideText::Buffer *field_0; } field_1c;
        int field_20;
        struct { WideText::Buffer *field_0; } field_24;
    } raw;

    __forceinline MenuCommand *command() { return (MenuCommand *)&raw; }
};

// MFC's SetSize, inline: a new element is the command 2 with no texts
static __forceinline void construct_elements(MenuCommand *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++) {
        MenuCommand *made = ::new ((void *)elements) MenuCommand;
        if (made) {
            made->command_type = 2;
            made->has_second_name = 0;
            made->field_8 = 0;
            made->field_c = 0;
            made->field_10 = 0;
            made->parameter = 0;
            made->key = -1;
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
            if (elements[i].has_second_name && !elements[i].field_8) {
                // the two have different names: it goes by none of them
                const WCHAR *name = elements[i].command_name.buffer->text;
                if (lstrlenW(name) == (int)command.command_name.buffer->length
                    && !wcscmp(command.command_name.buffer->text, name))
                    return;
                elements[i].field_8 = 1;
                return;
            }
            if (command.parameter == elements[i].parameter)
                return;
            CommandType *type = command_type_of(command.command_type);
            if (!type || type->target_kind != 2)
                return;
            int index = count;
            array_set_size(this, index + 1);
            copy(elements[index], command);
            return;
        }
    int index = count;
    set_size(index + 1, -1, 1);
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
        while (list->order(&list->elements[i], middle.command()))
            i++;
        while (list->order(middle.command(), &list->elements[j]))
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
        kept.command()->description.release();
        kept.command()->second_name.release();
        kept.command()->command_name.release();
    }
    if (first < j)
        list->sort_part(first, j);
    if (i < last)
        list->sort_part(i, last);
    middle.command()->destruct();
}

void SelectionCommandArray::sort()
{
    ::sort(this, 0, -1, 1);
}

void SelectionCommandArray::sort_part(int first, int last)
{
    ::sort(this, first, last, 0);
}

void SelectionCommandArray::remove_all()
{
    if (count > 0) {
        MenuCommand *element = elements;
        for (int count = this->count; count; count--, element++)
            element->~MenuCommand();
        this->count = 0;
    }
}
