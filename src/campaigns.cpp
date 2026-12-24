// The campaigns to choose from: the scripts of a directory, by the names
// they have in the index.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "string.h"
#include "array.h"
#include "arrays.h"
#include "index.h"
#include "mission.h"

extern "C" Class_00730990 DAT_007679d8; // the values of the campaigns found
extern "C" BYTE DAT_007679ec;           // bit 0: it's made
extern "C" void FUN_004644b0();

extern "C" void __stdcall construct_strings(ByteText *elements, int count); // strings made
extern "C" void *__cdecl FUN_0071eb10(void *to, const void *from, unsigned size); // memmove

// A text of the language's, by its key: whether there is one
extern "C" int __stdcall FUN_006ee020(WideText *out, const char *key);

extern "C" const char DAT_007454a0[19]; // the scripts' directory
extern "C" const char DAT_007454bc[12]; // what a description's key ends in
extern "C" const char DAT_007454b4[];   // the scripts' names

// The title the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static __forceinline const char *title_of(const char *file)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(file, &entry)) {
        ((HeldReference &)entry.archive_id).FUN_006cde90();
        entry.entry_name.destroy();
        return 0;
    }
    const char *title = entry.entry_name.buffer->text;
    entry.destruct();
    return title;
}

// What the index has for a file
static __forceinline __int64 value_of(const char *file)
{
    return g_index.stamp_of(file);
}

// An element set to a string
template <class S>
static __forceinline void set(S &element, const S &string)
{
    typename S::Buffer *old = element.buffer;
    if (old) {
        old->less();
        if (old->unused())
            deallocate(old);
    }
    element.buffer = string.buffer;
    string.buffer->references++;
}

static __forceinline void empty_array(WideTextArray &array)
{
    if (array.count > 0) {
        destruct_strings((ByteText *)array.elements, array.count);
        array.count = 0;
    }
}

// MFC's InsertAt
template <class A, class S>
static __forceinline void insert_at(A *array, int index, const S &string, int count)
{
    if (index >= array->count) {
        array->set_size(index + count, -1, 1);
    } else {
        int size = array->count;
        array->set_size(size + count, -1, 1);
        destruct_strings((ByteText *)&array->elements[size], count);
        FUN_0071eb10(&array->elements[index + count], &array->elements[index],
                     (size - index) * sizeof *array->elements);
        construct_strings((ByteText *)&array->elements[index], count);
    }
    for (; count; count--)
        set(array->elements[index++], string);
}
static __forceinline void insert_at(Class_00730990 &array, int index, const __int64 &value,
                                    int count)
{
    if (index >= array.count) {
        array.FUN_0046ae60(index + count, -1, 1);
    } else {
        int size = array.count;
        array.FUN_0046ae60(size + count, -1, 1);
        FUN_0071eb10(&array.elements[index + count], &array.elements[index],
                     (size - index) * sizeof *array.elements);
        memset(&array.elements[index], 0, count * sizeof *array.elements);
    }
    for (; count; count--)
        (__int64 &)array.elements[index++] = value;
}

// The scripts of a directory of campaigns, into three lists: their names
// without the directory and the extension, their titles in the game's
// language, and their descriptions. With a name, those whose own start with
// it are left out, unless it's the directory's.
extern "C" void __stdcall FUN_004639f0(const char *directory, const char *name,
                                       Class_007309e0 *names, WideTextArray *titles,
                                       WideTextArray *descriptions)
{
    ByteText path;
    path.init();
    ByteText file;
    file.init();
    ByteText bare;
    bare.init();
    ByteText key;
    key.init();
    WideText title;
    title.init();
    WideText description;
    description.init();
    struct Text19 { char text[19]; };
    struct Text12 { char text[12]; };
    Text19 scripts = *(const Text19 *)DAT_007454a0;
    Text12 suffix = *(const Text12 *)DAT_007454bc;
    make_once(DAT_007679d8, DAT_007679ec, 1, FUN_004644b0);
    empty_array(DAT_007679d8);
    empty_array(*names);
    empty_array(*titles);
    empty_array(*descriptions);
    path.assign(scripts.text);
    path.append(directory);
    path.append(DAT_007454b4);
    int search = g_index.find_first(path.buffer->text, &file);
    if (search < 0) {
        description.destroy();
        title.destroy();
        key.destroy();
        bare.destroy();
        file.destroy();
        path.destroy();
        return;
    }
    do {
        {
            ByteText part;
            bare.ref(file.from(&part, strlen(scripts.text)));
            part.destroy();
        }
        {
            ByteText part;
            bare.ref(bare.left(&part, bare.find_last('.', -1)));
            part.destroy();
        }
        const char *known = title_of(file.buffer->text);
        if (known) {
            look_up_text(&title, known);
            key.assign(known);
            key.append(suffix.text);
            if (!FUN_006ee020(&description, key.buffer->text)) {
                WideText none;
                none.init();
                description.ref(&none);
                none.release();
            }
        } else {
            if (bare.find('\\', -1) != -1) {
                WideText wide;
                ByteText part;
                title.ref(bare.left(&part, bare.find('\\', -1))->to_wide(&wide));
                wide.destroy();
                part.destroy();
            } else {
                WideText wide;
                title.ref(bare.to_wide(&wide));
                wide.destroy();
            }
            WideText none;
            none.init();
            description.ref(&none);
            none.release();
        }
        if (name && strlen(name) && _stricmp(name, directory)
            && !_strnicmp(bare.chars(), name, strlen(name)))
            continue;
        // The place, by the files' values, then by their names
        unsigned __int64 value = g_index.stamp_of(file.buffer->text);
        int index;
        for (index = 0; index < DAT_007679d8.count; index++) {
            unsigned __int64 other = (unsigned __int64 &)DAT_007679d8.elements[index];
            if (value < other)
                break;
            if (value == other && _stricmp(bare.chars(), names->elements[index].chars()) < 0)
                break;
        }
        insert_at(names, index, bare, 1);
        insert_at(titles, index, title, 1);
        insert_at(descriptions, index, description, 1);
        insert_at(DAT_007679d8, index, (const __int64 &)value, 1);
    } while (!g_index.find_next(search, &file));
    g_index.find_close(search);
    empty_array(DAT_007679d8);
    description.destroy();
    title.destroy();
    key.destroy();
    bare.destroy();
    file.destroy();
    path.destroy();
}
