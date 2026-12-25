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

class ScriptType;

// A counted object held: what the arrays below have for elements, and a
// local's type
template <class T>
struct HeldObject {
    HeldObject() : object(0) {}
    HeldObject(T *object) : object(object) {}
    ~HeldObject() { destruct(); }
    void destruct();                    // the destructor, out of line: let go of

    T *operator->() const { return object; }
    operator T *() const { return object; }

    // Inline: let go of, and 0; another held; another, held already, taken
    // over
    __forceinline void destroy()
    {
        if (object)
            object->less();
    }
    __forceinline void let_go()
    {
        destroy();
        object = 0;
    }
    __forceinline void hold(T *object)
    {
        T *old = this->object;
        this->object = object;
        if (object)
            object->more();
        if (old)
            old->less();
    }
    __forceinline void take(T *object)
    {
        destroy();
        this->object = object;
    }

    T *object;
};

class ScriptFunctionType;

// MFC's DestructElements for them: overloads, as VC6 can't choose between
// two templates
template <class T>
__forceinline void destroy_held(HeldObject<T> *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}
__forceinline void destruct_elements(HeldObject<ScriptType> *elements, int count)
{
    destroy_held(elements, count);
}
__forceinline void destruct_elements(HeldObject<ScriptFunctionType> *elements, int count)
{
    destroy_held(elements, count);
}

// An array of them (0x14 bytes, MFC's CArray); T has its table's name
template <class T, class Table>
class __declspec(novtable) HeldObjects {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual HeldObjects *deleting(unsigned flags);        // the deleting destructor

    void set_size(int size, int grow, int release); // MFC's SetSize

    typedef HeldObject<T> Element;

    __forceinline void construct()
    {
        set_vftable(this, &Table::vftable);
        elements = 0;
        count = room = grow_by = 0;
    }
    __forceinline void destroy()
    {
        set_vftable(this, &Table::vftable);
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }
    // MFC's Add: SetAtGrow past the end
    __forceinline void add(T *object)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index].hold(object);
    }

    Element *elements;
    int count;
    int room;
    int grow_by;
};

class LSClass_0075aa00 {
public:
    static const Vftable vftable;

    LSClass_0075aa00 *deleting_destructor(unsigned flags);  // the deleting destructor of such an
                                                            // array
};
class LSClass_00770c30 {
public:
    static const Vftable vftable;

    void deleting_destructor(unsigned flags);  // the deleting destructor of such an array
};

// A value with a name, and a name with a value; an array of either
struct NumberedName {
    NumberedName() { name.buffer = 0; name.init(); }

    int field_0;
    ByteText name;
};
struct Type_0075a9d0_50 {
    ByteText field_0;
    int field_4;
};

__forceinline void destruct_elements(NumberedName *elements, int count)
{
    for (; count; count--, elements++)
        elements->name.destroy();
}
__forceinline void destruct_elements(Type_0075a9d0_50 *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0.destroy();
}

template <class E, class Table>
class __declspec(novtable) NamedArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual NamedArray *deleting(unsigned flags);       // the deleting destructor

    typedef E Element;

    __forceinline void construct()
    {
        set_vftable(this, &Table::vftable);
        elements = 0;
        count = room = grow_by = 0;
    }
    __forceinline void destroy()
    {
        set_vftable(this, &Table::vftable);
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    Element *elements;
    int count;
    int room;
    int grow_by;
};

class LSClass_00770c10 : public NamedArray<NumberedName, LSClass_00770c10> {
public:
    static const Vftable vftable;

    void set_size(int size, int grow, int release);      // MFC's SetSize
    void own_deleting(unsigned flags);     // slot 3: the deleting destructor
};
class LSClass_00770c20 : public NamedArray<Type_0075a9d0_50, LSClass_00770c20> {
public:
    static const Vftable vftable;

    void own_deleting(unsigned flags);     // slot 3: the deleting destructor
};

// The types of what a function takes, up to a 0: arguments of the
// constructors', found on the stack. The port gives them as an array, the
// 0 a pointer too.
#ifdef PORT
#define TYPES ScriptType **types
inline ScriptType *type_or_end(ScriptType *type) { return type; }
inline ScriptType *type_or_end(int) { return 0; }
#else
#define TYPES ...
#endif

// A function a script's text can name: a state function, or an
// event, 0x3c bytes. The base of the natives
class __declspec(novtable) ScriptFunctionType : public Counted {
public:
    static const Vftable vftable;

    // The constructors, whose own argument is on the stack for the types at
    // their end: what it gives and takes, then 0
    ScriptFunctionType *__cdecl construct_event(const char *name, ScriptType *result, TYPES);
    ScriptFunctionType *__cdecl construct_state_function(const char *name, ScriptType *result, TYPES);
#ifdef PORT
    template <class... Types>
    ScriptFunctionType *construct_event(const char *name, ScriptType *result, Types... types)
    {
        ScriptType *list[] = {type_or_end(types)...};
        return construct_event(name, result, list);
    }
    template <class... Types>
    ScriptFunctionType *construct_state_function(const char *name, ScriptType *result, Types... types)
    {
        ScriptType *list[] = {type_or_end(types)...};
        return construct_state_function(name, result, list);
    }
#endif
    ScriptFunctionType *own_deleting_destructor(unsigned flags);  // the deleting destructor

    __forceinline void construct();
    __forceinline void take_types(ScriptType *result, ScriptType **types);

    ByteText name;                      // its name: none has one
    HeldObject<ScriptType> result_type;       // the type of what it gives
    HeldObjects<ScriptType, LSClass_00770c30> argument_types;  // its arguments'
    int native_index;                   // a native's index, -1 for the others
    int field_28;                       // not understood
    int native_flag;                    // a native's flag, 0 for the others
    int field_30;                       // set by NativeFunction::LS_007051d0 for some natives
    int field_34;
    HeldObject<Counted> field_38;
};

// The state functions
class StateFunctionVtable { public: static const Vftable vftable; };

// A native: the C++ function a script calls (docs/SCRIPTS.md)
class __declspec(novtable) NativeFunction : public ScriptFunctionType {
public:
    static const Vftable vftable;

    // flag: 0 when the function takes the script's owner before its arguments
    NativeFunction *__cdecl construct_native(const void *native, int flag, const char *name,
                                             ScriptType *result, TYPES);
#ifdef PORT
    template <class Result, class... Arguments, class... Types>
    NativeFunction *construct_native(Result (*native)(Arguments...), int flag, const char *name,
                                     ScriptType *result, Types... types)
    {
        ScriptType *list[] = {type_or_end(types)...};
        NativeFunction *made = construct_native((const void *)native, flag, name, result, list);
        moon_native(made->native_index, native);
        return made;
    }
#endif
    NativeFunction *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void destruct();                                    // the destructor
    NativeFunction *LS_007051d0();                      // field_30 set
};

class LSClass_0075a9e4 { public: static const Vftable vftable; };

// The natives' functions, by their index: what a script's calls are linked to
struct NativeTable {
    typedef const void *Element;

    NativeTable *deleting_destructor(unsigned flags);   // the deleting destructor

    Vftable *field_0;
    const void **elements;
    int count;
    int room;
    int grow_by;
};
extern "C" NativeTable g_natives;

// A list of a type's functions (0x1c bytes)
class __declspec(novtable) FunctionList : public Counted {
public:
    static const Vftable vftable;

    FunctionList *construct();                          // the constructor
    FunctionList *own_deleting_destructor(unsigned flags);  // the deleting destructor

    HeldObjects<ScriptFunctionType, LSClass_0075aa00> functions;
};

// A type (0x60 bytes): what its values are, and what a script can call on one
class __declspec(novtable) ScriptType : public Counted {
public:
    static const Vftable vftable;

    ScriptType *construct_unnamed(int kind);            // the constructors
    ScriptType *construct_named(const char *name, int kind);
    ScriptType *construct_array(int, ScriptType *of);  // an array; the kind it's given isn't read
    ScriptType *own_deleting_destructor(unsigned flags);  // the deleting destructor
    void destruct();                                    // the destructor
    void let_go_of_all();                               // everything it holds let go of

    // Told what it is when made; each gives the type back, for the next
    ScriptType *set_base(ScriptType *base);
    ScriptType *add_state(ScriptFunctionType *state);
    ScriptType *add_event(ScriptFunctionType *event);
    ScriptType *add_native(ScriptFunctionType *native);
    void set_type_index(int index);

    int add_reference();                                // a reference taken

    __forceinline void construct();

    int value_kind;                     // 1 an integer, 2 a string, 3 nothing, 5 an array of
                                        // another type; 0 the others
    int value_size;                     // the size of a value: 4
    ByteText name;                      // its name: none has one
    HeldObject<Counted> field_14;
    HeldObject<FunctionList> natives;         // its natives
    HeldObject<FunctionList> state_functions;  // its state functions
    HeldObject<FunctionList> events;          // its events
    HeldObject<ScriptType> base_type;         // the type it has the functions of too
    HeldObject<ScriptType> element_type;      // an array's elements' type
    int type_index;                     // its place in the scripts' types, or -1
    LSClass_00770c10 field_30;
    int field_44;
    int field_48;
    LSClass_00770c20 field_4c;
};

extern "C" HeldObject<ScriptType> g_integer_type;             // an integer
extern "C" HeldObject<ScriptType> g_string_type;              // a string
extern "C" HeldObject<ScriptType> g_integer_array_type;       // an array of integers
// The types a script can be of, and be about, by the number in the .eco
extern "C" HeldObjects<ScriptType, LSClass_00770c30> g_script_types;

// The types and natives made; let go of
extern "C" void ScriptNatives_RegisterAll();
extern "C" void let_go_of_script_types();

#endif
