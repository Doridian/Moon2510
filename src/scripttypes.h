// What the scripts' language knows (docs/SCRIPTS.md, "Registration"): its
// types, and the natives, events and state functions each type has. Made once
// as the game starts (src/scriptregister.cpp).
#ifndef E2150_SCRIPTTYPES_H
#define E2150_SCRIPTTYPES_H

#include <windows.h>
#ifdef PORT
#include "../port/runtime/natives.h"
#endif
#include "array.h"
#include "counted.h"
#include "string.h"

class Class_0073cf38;

// A counted object held: what the arrays below have for elements, and a
// local's type
template <class T>
struct HeldObject {
    HeldObject() : field_0(0) {}
    HeldObject(T *object) : field_0(object) {}
    ~HeldObject() { FUN_006cde90(); }
    void FUN_006cde90();                // the destructor, out of line: let go of

    T *operator->() const { return field_0; }
    operator T *() const { return field_0; }

    // Inline: let go of, and 0; another held; another, held already, taken
    // over
    __forceinline void destroy()
    {
        if (field_0)
            field_0->less();
    }
    __forceinline void let_go()
    {
        destroy();
        field_0 = 0;
    }
    __forceinline void hold(T *object)
    {
        T *old = field_0;
        field_0 = object;
        if (object)
            object->more();
        if (old)
            old->less();
    }
    __forceinline void take(T *object)
    {
        destroy();
        field_0 = object;
    }

    T *field_0;
};

class Class_0073cecc;

// MFC's DestructElements for them: overloads, as VC6 can't choose between
// two templates
template <class T>
__forceinline void destroy_held(HeldObject<T> *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}
__forceinline void destruct_elements(HeldObject<Class_0073cf38> *elements, int count)
{
    destroy_held(elements, count);
}
__forceinline void destruct_elements(HeldObject<Class_0073cecc> *elements, int count)
{
    destroy_held(elements, count);
}

// An array of them (0x14 bytes, MFC's CArray); T has its table's name
template <class T, class Table>
class __declspec(novtable) HeldObjects {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual HeldObjects *deleting(unsigned flags);        // the deleting destructor

    void FUN_0063b4f0(int size, int grow, int release); // MFC's SetSize

    typedef HeldObject<T> Element;

    __forceinline void construct()
    {
        set_vftable(this, &Table::vftable);
        field_4 = 0;
        field_8 = field_c = field_10 = 0;
    }
    __forceinline void destroy()
    {
        set_vftable(this, &Table::vftable);
        if (field_4) {
            destruct_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }
    // MFC's Add: SetAtGrow past the end
    __forceinline void add(T *object)
    {
        int index = field_8;
        FUN_0063b4f0(index + 1, -1, 1);
        field_4[index].hold(object);
    }

    Element *field_4;
    int field_8;
    int field_c;
    int field_10;
};

class LSClass_0075aa00 {
public:
    static const Vftable vftable;

    LSClass_0075aa00 *FUN_006d18c0(unsigned flags);     // the deleting destructor of such an array
};
class LSClass_00770c30 {
public:
    static const Vftable vftable;

    LSClass_00770c30 *FUN_0061b480(unsigned flags);     // the deleting destructor of such an array
};

// A value with a name, and a name with a value; an array of either
struct Type_006e7da0 {
    Type_006e7da0() { field_4.field_0 = 0; field_4.init(); }

    int field_0;
    Type_006fe590 field_4;
};
struct Type_0075a9d0_50 {
    Type_006fe590 field_0;
    int field_4;
};

__forceinline void destruct_elements(Type_006e7da0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_4.destroy();
}
__forceinline void destruct_elements(Type_0075a9d0_50 *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0.destroy();
}

template <class E, class Table>
class __declspec(novtable) NamedArray {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual NamedArray *deleting(unsigned flags);       // the deleting destructor

    typedef E Element;

    __forceinline void construct()
    {
        set_vftable(this, &Table::vftable);
        field_4 = 0;
        field_8 = field_c = field_10 = 0;
    }
    __forceinline void destroy()
    {
        set_vftable(this, &Table::vftable);
        if (field_4) {
            destruct_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    Element *field_4;
    int field_8;
    int field_c;
    int field_10;
};

class LSClass_00770c10 : public NamedArray<Type_006e7da0, LSClass_00770c10> {
public:
    static const Vftable vftable;

    void FUN_006d1b10(int size, int grow, int release);  // MFC's SetSize
    LSClass_00770c10 *FUN_0061b400(unsigned flags);     // slot 3: the deleting destructor
};
class LSClass_00770c20 : public NamedArray<Type_0075a9d0_50, LSClass_00770c20> {
public:
    static const Vftable vftable;

    LSClass_00770c20 *FUN_0061b440(unsigned flags);     // slot 3: the deleting destructor
};

// The types of what a function takes, up to a 0: arguments of the
// constructors', found on the stack. The port gives them as an array, the
// 0 a pointer too.
#ifdef PORT
#define TYPES Class_0073cf38 **types
inline Class_0073cf38 *type_or_end(Class_0073cf38 *type) { return type; }
inline Class_0073cf38 *type_or_end(int) { return 0; }
#else
#define TYPES ...
#endif

// A function a script's text can name: a state function, or (0x75a964) an
// event, 0x3c bytes. The base of the natives
class __declspec(novtable) Class_0073cecc : public Class_0073d168 {
public:
    static const Vftable vftable;

    // The constructors, whose own argument is on the stack for the types at
    // their end: what it gives and takes, then 0
    Class_0073cecc *__cdecl FUN_006cdba0(const char *name, Class_0073cf38 *result, TYPES);
    Class_0073cecc *__cdecl FUN_006d1010(const char *name, Class_0073cf38 *result, TYPES);
#ifdef PORT
    template <class... Types>
    Class_0073cecc *FUN_006cdba0(const char *name, Class_0073cf38 *result, Types... types)
    {
        Class_0073cf38 *list[] = {type_or_end(types)...};
        return FUN_006cdba0(name, result, list);
    }
    template <class... Types>
    Class_0073cecc *FUN_006d1010(const char *name, Class_0073cf38 *result, Types... types)
    {
        Class_0073cf38 *list[] = {type_or_end(types)...};
        return FUN_006d1010(name, result, list);
    }
#endif
    Class_0073cecc *LS_006e4490(unsigned flags);      // the deleting destructor

    __forceinline void construct();
    __forceinline void take_types(Class_0073cf38 *result, Class_0073cf38 **types);

    Type_006fe590 field_8;              // its name: none has one
    HeldObject<Class_0073cf38> field_c;       // the type of what it gives
    HeldObjects<Class_0073cf38, LSClass_00770c30> field_10;   // its arguments'
    int field_24;                       // a native's index, -1 for the others
    int field_28;
    int field_2c;                       // a native's flag, 0 for the others
    int field_30;                       // set by 0x7051d0 for some natives
    int field_34;
    HeldObject<Class_0073d168> field_38;
};

// The state functions (vtable 0x75a9d8)
class Class_0073cf40 { public: static const Vftable vftable; };

// A native: the C++ function a script calls (docs/SCRIPTS.md)
class __declspec(novtable) Class_0073cf5c : public Class_0073cecc {
public:
    static const Vftable vftable;

    // flag: 0 when the function takes the script's owner before its arguments
    Class_0073cf5c *__cdecl FUN_006d13b0(const void *native, int flag, const char *name,
                                         Class_0073cf38 *result, TYPES);
#ifdef PORT
    template <class Result, class... Arguments, class... Types>
    Class_0073cf5c *FUN_006d13b0(Result (*native)(Arguments...), int flag, const char *name,
                                 Class_0073cf38 *result, Types... types)
    {
        Class_0073cf38 *list[] = {type_or_end(types)...};
        Class_0073cf5c *made = FUN_006d13b0((const void *)native, flag, name, result, list);
        moon_native(made->field_24, native);
        return made;
    }
#endif
    Class_0073cf5c *FUN_006d1640(unsigned flags);       // the deleting destructor
    void FUN_006d1710();                                // the destructor
    Class_0073cf5c *LS_007051d0();                      // field_30 set
};

class LSClass_0075a9e4 { public: static const Vftable vftable; };

// The natives' functions, by their index: what a script's calls are linked to
struct NativeTable {
    typedef const void *Element;

    NativeTable *FUN_006d17c0(unsigned flags);          // the deleting destructor

    Vftable *field_0;
    const void **field_4;
    int field_8;
    int field_c;
    int field_10;
};
extern "C" NativeTable DAT_00a66ce0;

// A list of a type's functions (0x1c bytes)
class __declspec(novtable) Class_0073cf64 : public Class_0073d168 {
public:
    static const Vftable vftable;

    Class_0073cf64 *FUN_006d1800();                     // the constructor
    Class_0073cf64 *FUN_006d1830(unsigned flags);       // the deleting destructor

    HeldObjects<Class_0073cecc, LSClass_0075aa00> field_8;
};

// A type (0x60 bytes): what its values are, and what a script can call on one
class __declspec(novtable) Class_0073cf38 : public Class_0073d168 {
public:
    static const Vftable vftable;

    Class_0073cf38 *FUN_006d0250(int kind);             // the constructors
    Class_0073cf38 *FUN_006ed670(const char *name, int kind);
    Class_0073cf38 *FUN_006ee9c0(int, Class_0073cf38 *of);     // an array; the kind it's given isn't read
    Class_0073cf38 *FUN_006d0220(unsigned flags);       // the deleting destructor
    void FUN_006ee4a0();                                // the destructor
    void FUN_006ed880();                                // everything it holds let go of

    // Told what it is when made; each gives the type back, for the next
    Class_0073cf38 *LS_007050b0(Class_0073cf38 *base);
    Class_0073cf38 *FUN_006ee6e0(Class_0073cecc *state);
    Class_0073cf38 *FUN_006ee790(Class_0073cecc *event);
    Class_0073cf38 *FUN_006ee630(Class_0073cecc *native);
    void LS_007051c0(int index);

    int LS_007051e0();                                  // a reference taken

    __forceinline void construct();

    int field_8;                        // 1 an integer, 2 a string, 3 nothing, 5 an array of
                                        // another type; 0 the others
    int field_c;                        // the size of a value: 4
    Type_006fe590 field_10;             // its name: none has one
    HeldObject<Class_0073d168> field_14;
    HeldObject<Class_0073cf64> field_18;      // its natives
    HeldObject<Class_0073cf64> field_1c;      // its state functions
    HeldObject<Class_0073cf64> field_20;      // its events
    HeldObject<Class_0073cf38> field_24;      // the type it has the functions of too
    HeldObject<Class_0073cf38> field_28;      // an array's elements' type
    int field_2c;                       // its place in the scripts' types, or -1
    LSClass_00770c10 field_30;
    int field_44;
    int field_48;
    LSClass_00770c20 field_4c;
};

extern "C" HeldObject<Class_0073cf38> DAT_00a66d18;           // an integer
extern "C" HeldObject<Class_0073cf38> DAT_00a66d0c;           // a string
extern "C" HeldObject<Class_0073cf38> DAT_00a66d10;           // an array of integers
// The types a script can be of, and be about, by the number in the .eco
extern "C" HeldObjects<Class_0073cf38, LSClass_00770c30> DAT_00a66cf8;

// The types and natives made; let go of
extern "C" void ScriptNatives_RegisterAll();
extern "C" void FUN_006ed750();

#endif
