// The game's counted objects: the commands and the objects on the map
// derive from CountedObject. Only what our code reads is a field.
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

class Stream;

// The base (constructor 0x6ffbe0: the vtable, field_4 0, field_8 1). A
// class deriving from it declares only the slots after these: its own
// functions in these slots are called through the base's names.
class CountedObject {
public:
    virtual unsigned class_bits();      // the kind, bits: 0x101 a unit (the base's: 0)
    virtual int read(Stream *stream);                   // read from a stream: field_4 and field_8
    virtual int write(Stream *stream);                  // written to one
    virtual CountedObject *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();        // field_4's bit 0 set
    virtual void FUN_006ffb80();        // called on the last release while field_4's bit 0 is set:
                                        // clears it

    static const Vftable vftable;

    CountedObject *construct();         // the constructor
    void destruct();                    // the destructor

    int add_reference();                // a reference taken: how many there are
    // A reference given up: how many are left; and 0x40bb50, its copy out of
    // line. The game's holders call it as `if (slot) slot->give_up();`. The
    // second null test, which `delete this` makes, isn't in Lost Souls' code:
    // its compiler knows the answer.
    __forceinline int give_up()
    {
        if (--references == 0) {
            if (flags & 1)
                FUN_006ffb80();
            deleting_destructor(1);
            return 0;
        }
        return references;
    }
    int release_reference();

    DWORD flags;                        // bits; 0: live (a map object without it is dropped
                                        // from its list)
    int references;                     // the references: 1 at first
};

// A reference given up; the last calls slot 5 while bit 0 is set, then the
// deleting destructor. The game has this inline wherever it lets go of an
// object (the script natives, 0x455b50, the commands' users).
inline void release(CountedObject *object)
{
    if (object && --object->references == 0) {
        if (object->flags & 1)
            object->FUN_006ffb80();
        object->deleting_destructor(1);
    }
}

// A slot that holds an object, as its constructor makes it
template <class T>
static __forceinline void start(T *&slot, CountedObject *object)
{
    slot = (T *)object;
    if (slot)
        ++((CountedObject *)slot)->references;
}

// A slot that holds an object: let go of, and set to another whose reference
// it takes over (the null object, which each file has its own of)
template <class T>
static __forceinline void let_go(T *&slot)
{
    if (slot)
        ((CountedObject *)slot)->give_up();
}

// An array of them, from the last, as its destructor does
template <class T>
__forceinline void let_go_all(T **slots, int count)
{
    slots += count;
    do {
        let_go(*--slots);
    } while (--count);
}

template <class T>
static __forceinline void clear(T *&slot, CountedObject *none)
{
    let_go(slot);
    slot = (T *)none;
}

// A counted object held: its constructor (0x5fff60) clears it, its
// destructor (0x497010) releases it as the game does inline
struct Type_00537590 {
    void construct();                   // the constructor: none
    CountedObject *get();               // the object
    Type_00537590 *take_over(CountedObject *object);      // the old one released
                                        // (0x40bb50), the new one stored, not held
    Type_00537590 *hold(CountedObject *object);           // the new one stored, held, then the
                                        // old one released
    int FUN_005375f0(CountedObject *object);    // whether it's another object
    void destruct();                    // the destructor: released
    // The two inline, where the game has them so
    void assign(CountedObject *object)
    {
        CountedObject *old = this->object;
        this->object = object;
        if (object)
            object->add_reference();
        if (old)
            old->release_reference();
    }
    void take(CountedObject *object)
    {
        if (this->object)
            this->object->release_reference();
        this->object = object;
    }
    CountedObject **FUN_00537680();     // emptied, to read one into

    CountedObject *object;
};

// A plain slot that holds an object, as the holder it is in the game
inline Type_00537590 *holder(CountedObject *&slot)
{
    return (Type_00537590 *)&slot;
}

// The root of the AI's and the missions' classes, counted at +4 (vtable
// 0x73d16c, four slots; constructor 0x6ffce0)
class Class_0073d16c {
public:
    virtual unsigned class_bits();      // the kind
    virtual int FUN_00404120(Stream *stream);            // read: 1
    virtual int FUN_00404120_s2(Stream *stream); // written: 1
    virtual Class_0073d16c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073d16c *construct();        // the constructor: one reference
    void destruct();                    // the destructor: back to its root's vtable
    int release_reference();            // a reference given up: how many are left
    // The same, inline: the last deletes it
    __forceinline void give_up()
    {
        if (--references == 0)
            deleting_destructor(1);
    }

    int references;                     // the references
};

// A counted object's root with its references at +4 (vtable 0x73d168, one
// slot; constructor inline, 0x6ffc90 out of line): an archive's id, a
// camera
class Counted {
public:
    virtual Counted *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Counted *construct();               // the constructor: 1 reference
    void destruct();                    // the destructor
    int release_reference();            // a reference given up: the last deletes it; how many are left
    __forceinline int more() { return ++references; }  // a reference taken
    __forceinline int less()            // the same as 0x462c20, inline
    {
        int left = --references;
        if (left == 0)
            deleting_destructor(1);
        return left;
    }

    int references;                     // the references: 1 at first
};

// A class of objects a stream can make (0x10 bytes; each a static that a
// constructor of its own adds to the list as the program starts,
// src/kinds.cpp)
struct Type_0075a030 {
    __forceinline void add(unsigned kind, int size, CountedObject *(__cdecl *make)());

    Type_0075a030 *field_0;             // the next
    unsigned field_4;                   // the kind (what slot 0 gives)
    int field_8;                        // the object's size, which nothing here reads
    CountedObject *(__cdecl *field_c)();    // makes one, empty
};

// The list, the last added first
extern "C" Type_0075a030 *DAT_0075a030;

__forceinline void Type_0075a030::add(unsigned kind, int size, CountedObject *(__cdecl *make)())
{
    field_4 = kind;
    field_0 = DAT_0075a030;
    field_8 = size;
    field_c = make;
    DAT_0075a030 = this;
}

class Class_0073c894;

// A reference held by a local: the game's counted pointer
struct HeldReference {
    void FUN_006cde90();                // given up
    HeldReference *deleting_destructor(unsigned flags);  // the deleting destructor
    void let_go();                      // given up, inline (src/window.h)

    Class_0073c894 *held;
};

#endif
