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

extern "C" void __stdcall FUN_006ffcf0(Type_006fe590 *elements, int count); // strings made
extern "C" void *__cdecl FUN_0071eb10(void *to, const void *from, unsigned size); // memmove

// A text of the language's, by its key: whether there is one
extern "C" int __stdcall FUN_006ee020(LSType_00715ff0 *out, const char *key);

extern "C" const char DAT_007454a0[19]; // the scripts' directory
extern "C" const char DAT_007454bc[12]; // what a description's key ends in
extern "C" const char DAT_007454b4[];   // the scripts' names

// The title the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static __forceinline const char *title_of(const char *file)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        ((Type_006cde90 &)entry.field_14).FUN_006cde90();
        entry.field_c.destroy();
        return 0;
    }
    const char *title = entry.field_c.field_0->field_c;
    entry.FUN_00408670();
    return title;
}

// What the index has for a file
static __forceinline __int64 value_of(const char *file)
{
    return DAT_00759f58.FUN_006f77c0(file);
}

// An element set to a string
template <class S>
static __forceinline void set(S &element, const S &string)
{
    typename S::Buffer *old = element.field_0;
    if (old) {
        old->less();
        if (old->unused())
            FUN_0071e2bc(old);
    }
    element.field_0 = string.field_0;
    string.field_0->field_0++;
}

static __forceinline void empty_array(LSClass_00751158 &array)
{
    if (array.field_8 > 0) {
        FUN_006ffd10((Type_006fe590 *)array.field_4, array.field_8);
        array.field_8 = 0;
    }
}

// MFC's InsertAt
template <class A, class S>
static __forceinline void insert_at(A *array, int index, const S &string, int count)
{
    if (index >= array->field_8) {
        array->FUN_004095a0(index + count, -1, 1);
    } else {
        int size = array->field_8;
        array->FUN_004095a0(size + count, -1, 1);
        FUN_006ffd10((Type_006fe590 *)&array->field_4[size], count);
        FUN_0071eb10(&array->field_4[index + count], &array->field_4[index],
                     (size - index) * sizeof *array->field_4);
        FUN_006ffcf0((Type_006fe590 *)&array->field_4[index], count);
    }
    for (; count; count--)
        set(array->field_4[index++], string);
}
static __forceinline void insert_at(Class_00730990 &array, int index, const __int64 &value,
                                    int count)
{
    if (index >= array.field_8) {
        array.FUN_0046ae60(index + count, -1, 1);
    } else {
        int size = array.field_8;
        array.FUN_0046ae60(size + count, -1, 1);
        FUN_0071eb10(&array.field_4[index + count], &array.field_4[index],
                     (size - index) * sizeof *array.field_4);
        memset(&array.field_4[index], 0, count * sizeof *array.field_4);
    }
    for (; count; count--)
        (__int64 &)array.field_4[index++] = value;
}

// The scripts of a directory of campaigns, into three lists: their names
// without the directory and the extension, their titles in the game's
// language, and their descriptions. With a name, those whose own start with
// it are left out, unless it's the directory's.
extern "C" void __stdcall FUN_004639f0(const char *directory, const char *name,
                                       Class_007309e0 *names, LSClass_00751158 *titles,
                                       LSClass_00751158 *descriptions)
{
    Type_006fe590 path;
    path.init();
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 title;
    title.init();
    Type_006fe590 bare;
    bare.init();
    LSType_00715ff0 description;
    description.init();
    Type_006fe590 key;
    key.init();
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
    int search = DAT_00759f58.FUN_006fcd00(path.field_0->field_c, &file);
    if (search < 0) {
        key.destroy();
        description.destroy();
        bare.destroy();
        title.destroy();
        file.destroy();
        path.destroy();
        return;
    }
    do {
        {
            Type_006fe590 part;
            bare.ref(file.FUN_006ff390(&part, strlen(scripts.text)));
            part.destroy();
        }
        {
            Type_006fe590 part;
            bare.ref(bare.FUN_006ff440(&part, bare.FUN_006ff580('.', -1)));
            part.destroy();
        }
        const char *known = title_of(file.field_0->field_c);
        if (known) {
            look_up_text(&title, known);
            key.assign(known);
            key.append(suffix.text);
            if (!FUN_006ee020(&description, key.field_0->field_c)) {
                LSType_00715ff0 none;
                none.init();
                description.ref(&none);
                none.release();
            }
        } else {
            if (bare.FUN_006ff540('\\', -1) != -1) {
                LSType_00715ff0 wide;
                Type_006fe590 part;
                title.ref(bare.FUN_006ff440(&part, bare.FUN_006ff540('\\', -1))->LS_00717dd0(&wide));
                wide.destroy();
                part.destroy();
            } else {
                LSType_00715ff0 wide;
                title.ref(bare.LS_00717dd0(&wide));
                wide.destroy();
            }
            LSType_00715ff0 none;
            none.init();
            description.ref(&none);
            none.release();
        }
        if (name && strlen(name) && _stricmp(name, directory)
            && !_strnicmp(bare.chars(), name, strlen(name)))
            continue;
        // The place, by the files' values, then by their names
        unsigned __int64 value = DAT_00759f58.FUN_006f77c0(file.field_0->field_c);
        int index;
        for (index = 0; index < DAT_007679d8.field_8; index++) {
            unsigned __int64 other = (unsigned __int64 &)DAT_007679d8.field_4[index];
            if (value < other)
                break;
            if (value == other && _stricmp(bare.chars(), names->field_4[index].chars()) < 0)
                break;
        }
        insert_at(names, index, bare, 1);
        insert_at(titles, index, title, 1);
        insert_at(descriptions, index, description, 1);
        insert_at(DAT_007679d8, index, (const __int64 &)value, 1);
    } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
    DAT_00759f58.FUN_006fd2d0(search);
    empty_array(DAT_007679d8);
    key.destroy();
    description.destroy();
    bare.destroy();
    title.destroy();
    file.destroy();
    path.destroy();
}
