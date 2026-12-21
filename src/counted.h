// The game's counted objects: the commands and the objects on the map
// derive from Class_0073d150. Only what our code reads is a field.
#ifndef E2150_COUNTED_H
#define E2150_COUNTED_H

// A vtable of the game's: only ever pointed at
struct Vftable;

class Class_0073d078;

// The vtable pointer, which the compiler keeps at +0 of an object with
// virtual functions. The game's constructors and destructors store their
// class's table there; ours store the same one, the original's, by its
// address (Class_<vtable>::vftable, which tools/hook.py binds).
inline void set_vftable(void *object, const Vftable *table)
{
    *(const Vftable **)object = table;
}

// The base (constructor 0x6ffbe0: the vtable, field_4 0, field_8 1). A
// class deriving from it declares only the slots after these: its own
// functions in these slots are called through the base's names.
class Class_0073d150 {
public:
    virtual unsigned FUN_00404110();    // the kind, bits: 0x101 a unit (the base's: 0)
    virtual int FUN_006ffc00(Class_0073d078 *stream);   // read: 1 if it worked
    virtual int FUN_006ffc40(Class_0073d078 *stream);   // written: the same
    virtual Class_0073d150 *FUN_006ef080(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();        // called on the last release while field_4's bit 0 is set

    // A reference given up: how many are left; and 0x40bb50, its copy out of
    // line. The game's holders call it as `if (slot) slot->give_up();`. The
    // slot has to be read as it is, not through a local copy: only then does
    // VC6 keep the second test, which `delete this` makes.
    __forceinline int give_up()
    {
        if (--field_8 == 0) {
            if (field_4 & 1)
                FUN_006ffb80();
            if (this)
                FUN_006ef080(1);
            return 0;
        }
        return field_8;
    }
    int FUN_0040bb50();

    DWORD field_4;                      // bits; 0: live (a map object without it is dropped
                                        // from its list)
    int field_8;                        // the references: 1 at first
};

// A reference given up; the last calls slot 5 while bit 0 is set, then the
// deleting destructor. The game has this inline wherever it lets go of an
// object (the script natives, 0x455b50, the commands' users).
inline void release(Class_0073d150 *object)
{
    if (object && --object->field_8 == 0) {
        if (object->field_4 & 1)
            object->FUN_006ffb80();
        object->FUN_006ef080(1);
    }
}

// The same with the object tested again before the deleting destructor,
// as `delete` on it would: the game's other inline form (GetUnit, 0x6d1e60)
__forceinline void release_deleting(Class_0073d150 *object)
{
    if (object && --object->field_8 == 0) {
        if (object->field_4 & 1)
            object->FUN_006ffb80();
        if (object)
            object->FUN_006ef080(1);
    }
}

// A slot that holds an object, as its constructor makes it
template <class T>
__forceinline void start(T *&slot, Class_0073d150 *object)
{
    slot = (T *)object;
    if (slot)
        ++((Class_0073d150 *)slot)->field_8;
}

// A slot that holds an object: let go of, and set to another whose reference
// it takes over (the null object, which each file has its own of)
template <class T>
__forceinline void let_go(T *&slot)
{
    if (slot)
        ((Class_0073d150 *)slot)->give_up();
}

template <class T>
__forceinline void clear(T *&slot, Class_0073d150 *none)
{
    let_go(slot);
    slot = (T *)none;
}

// A counted object's root with its references at +4 (vtable 0x73d168, one
// slot; constructor inline, 0x6ffc90 out of line): an archive's id, a
// camera
class Class_0073d168 {
public:
    virtual Class_0073d168 *FUN_006ffca0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073d168 *FUN_006ffc90();     // the constructor: 1 reference
    int FUN_00462c20();                 // a reference given up: the last deletes it; how many are left

    int field_4;                        // the references: 1 at first
};

#endif
