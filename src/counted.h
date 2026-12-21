// The game's counted objects: the commands and the objects on the map
// derive from Class_0073d150. Only what our code reads is a field.
#ifndef E2150_COUNTED_H
#define E2150_COUNTED_H

// A vtable of the game's: only ever pointed at
struct Vftable;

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
    virtual int FUN_006ffc00(int a);
    virtual int FUN_006ffc40(int a);
    virtual Class_0073d150 *FUN_006ef080(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();        // called on the last release while field_4's bit 0 is set

    DWORD field_4;                      // bits; 0: live (a map object without it is dropped
                                        // from its list)
    int field_8;                        // the references: 1 at first

    // A reference given up, as `delete this` on the last tests it again: the
    // inline form where a slot holds the object (0x41ea40)
    __forceinline void give_up()
    {
        if (--field_8 == 0) {
            if (field_4 & 1)
                FUN_006ffb80();
            if (this)
                FUN_006ef080(1);
        }
    }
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
