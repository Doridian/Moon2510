// The scripts (docs/FORMATS.md, "The compiled scripts"; docs/SCRIPTS.md,
// "Entering a script"): a loaded script, its blocks, and a running copy of
// one with its variables, through which the game calls the script's code.
#ifndef E2150_SCRIPT_H
#define E2150_SCRIPT_H

#include <string.h>
#include <windows.h>
#include "counted.h"
#include "game.h"
#include "string.h"
#include "collection.h"
#include "counted.h"

struct Vftable;
class Mission;
class Stream;
class PlayerPart;
class CActive;
class LoadedScript;

// A running copy's variables (RunningScript's +0xc), the block every
// function of the script gets as its first argument. The script's own
// variables follow these two words, to the script's size (the .eco header
// word, LinkedScriptImage's field_c0): its handler 1 saves and loads all of
// them, a word each.
struct Type_006ce670_c {
    int field_0;                        // the state: the index of the function the next
                                        // tick calls; the state functions set it
    int field_4;                        // the loop budget: each function with a loop copies
                                        // it to EDI and leaves when a loop's back edge has
                                        // counted it down to 0; 200 (0x6ce670), 0x10000 for
                                        // the missions and the campaign (0x6ce660)
};

// A function of a script's, linked: __stdcall, the variables first, then
// the arguments the call site gives. A state function returns the ticks to
// wait; what the others return is whatever the code left in EAX.
//
// The port runs the scripts' code its own way, so there it's a place: the
// offset in the code + 1. FUNCTION_AT makes either of a file's offset, and
// CALL_n calls one with a running copy's variables and n arguments, words
// (an object goes in as ADDRESS_WORD, src/address.h).
#ifdef PORT
class RunningScript;
typedef DWORD Type_006ce670_f;
#define FUNCTION_AT(code, offset) ((offset) + 1)
class Class_00751cc0;
// A text's offset, at a place in the code, made what the scripts' machine
// takes for that text
void script_text_linked(Class_00751cc0 *code, unsigned place);
int run_script(RunningScript *copy, Type_006ce670_f function, const int *arguments, int count);
// How many runs of a script's have ended before their return: where the
// original's would have faulted. That run's answer is 0
extern int g_scripts_stopped;
template <class... Words>
inline int call_script(RunningScript *copy, Type_006ce670_f function, Words... words)
{
    const int arguments[] = {words..., 0};
    return run_script(copy, function, arguments, sizeof...(words));
}
#define CALL_0(copy, f) call_script(copy, f)
#define CALL_1(copy, f, a) call_script(copy, f, a)
#define CALL_2(copy, f, a, b) call_script(copy, f, a, b)
#define CALL_3(copy, f, a, b, c) call_script(copy, f, a, b, c)
#define CALL_4(copy, f, a, b, c, d) call_script(copy, f, a, b, c, d)
#define CALL_5(copy, f, a, b, c, d, e) call_script(copy, f, a, b, c, d, e)
#define CALL_6(copy, f, a, b, c, d, e, g) call_script(copy, f, a, b, c, d, e, g)
#else
typedef int (__stdcall *Type_006ce670_f)(Type_006ce670_c *variables);
typedef int (__stdcall *Type_006ce670_f1)(Type_006ce670_c *variables, int a);
typedef int (__stdcall *Type_006ce670_f2)(Type_006ce670_c *variables, int a, int b);
typedef int (__stdcall *Type_006ce670_f3)(Type_006ce670_c *variables, int a, int b, int c);
typedef int (__stdcall *Type_006ce670_f4)(Type_006ce670_c *variables, int a, int b, int c,
                                          int d);
typedef int (__stdcall *Type_006ce670_f5)(Type_006ce670_c *variables, int a, int b, int c,
                                          int d, int e);
typedef int (__stdcall *Type_006ce670_f6)(Type_006ce670_c *variables, int a, int b, int c,
                                          int d, int e, int f);
#define FUNCTION_AT(code, offset) ((Type_006ce670_f)((code) + (unsigned)(offset)))
#define CALL_0(copy, f) f(&copy->field_c)
#define CALL_1(copy, f, a) ((Type_006ce670_f1)f)(&copy->field_c, a)
#define CALL_2(copy, f, a, b) ((Type_006ce670_f2)f)(&copy->field_c, a, b)
#define CALL_3(copy, f, a, b, c) ((Type_006ce670_f3)f)(&copy->field_c, a, b, c)
#define CALL_4(copy, f, a, b, c, d) ((Type_006ce670_f4)f)(&copy->field_c, a, b, c, d)
#define CALL_5(copy, f, a, b, c, d, e) ((Type_006ce670_f5)f)(&copy->field_c, a, b, c, d, e)
#define CALL_6(copy, f, a, b, c, d, e, g) ((Type_006ce670_f6)f)(&copy->field_c, a, b, c, d, e, g)
#endif

// A handler slot (20 bytes; the .eco's handlers block)
struct Type_00751cf0 {
    Type_006ce670_f field_0;            // its function, or 0
    unsigned field_4;                   // its descriptor's offset in the data block, or 0
                                        // (docs/FORMATS.md)
    unsigned field_8[3];                // 0 in every script
};

// A native call to link: where its rel32 is in the code, and the native's
// registration index
struct Type_00751d00 {
    unsigned field_0;
    unsigned field_4;
};

// A word and a counted object
struct Type_00751cb0 {
    Type_00751cb0() : field_4(0) {}
    Type_00751cb0 *deleting_destructor(unsigned flags);  // the deleting destructor

    unsigned field_0;
    Counted *field_4;
};

// A handler slot's descriptor, in the data block: which text shows its
// state, and more
struct Type_00751cf0_4 {
    unsigned field_0;                   // the states: how many texts
    unsigned field_4;                   // where the variable that says which is among the
                                        // script's; 0 with no states: always the first text
    int field_8;                        // what FUN_006cfba0 gives
    int field_c;                        // the slot's flags
    unsigned field_10;                  // a text's key: where it is after the block's first word
    unsigned field_14[1];               // the texts' keys, one more after them
};

// The image's arrays: the shape of MFC's CArray (vtable, elements, size,
// room, step), one class for each element type
class Class_00751cc0 {                  // bytes: the code, the data block
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    typedef BYTE Element;

    static const Vftable vftable;

    void destruct();                    // the destructor
    void FUN_0063acb0(int size, int step, int free);    // MFC's SetSize

    BYTE *elements;
    int count;
    int room;
    int grow_by;
};

class WordArray {                       // words: the string relocations
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual WordArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef unsigned Element;

    void FUN_00496090(int size, int grow, int release);     // MFC's SetSize
    void destruct();                    // the destructor

    unsigned *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751cb0 {                  // pairs of a word and a counted object
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00751cb0 Element;

    void FUN_006cff00(int size, int step, int free);     // MFC's SetSize

    Type_00751cb0 *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751d00 {                  // the native calls
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00751d00 Element;

    void destruct();                    // the destructor
    void FUN_0046ae60(int size, int step, int free);    // MFC's SetSize

    Type_00751d00 *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751cf0 {                  // the handler slots
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00751cf0 Element;

    void destruct();                    // the destructor
    void FUN_006d0af0(int size, int step, int free);    // MFC's SetSize

    Type_00751cf0 *FUN_005376a0(int index);     // an element (out of line)

    Type_00751cf0 *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751ce0 {                  // the events: functions, or 0
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_006ce670_f Element;

    void destruct();                    // the destructor
    void LS_006e71b0(int size, int step, int free);     // MFC's SetSize (one's code for both)

    Type_006ce670_f *FUN_004961d0(int index);   // an element (out of line)

    Type_006ce670_f *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751cd0 {                  // the states: functions
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_006ce670_f Element;

    void destruct();                    // the destructor
    void LS_006e71b0(int size, int step, int free);     // MFC's SetSize (one's code for both)

    Type_006ce670_f *FUN_004961d0(int index);   // as the events' (the same code)

    Type_006ce670_f *elements;
    int count;
    int room;
    int grow_by;
};

// A script's image: its blocks, as the .eco has them (0x6d0520 reads one,
// 0x6d0310 writes one). The slots are written by tools/vtable.py
// (0073ceec 0073d138): none past the root's.
class __declspec(novtable) ScriptImage : public SavedObject {
public:
    static const Vftable vftable;

    ScriptImage *FUN_006cf970();        // the constructor
    void FUN_006ceeb0();                // the destructor
    ScriptImage *FUN_006ceb30(unsigned flags);          // the deleting destructor
    __forceinline void construct();
    __forceinline void destruct();

    Class_00751cc0 field_8;             // the code
    WordArray field_1c;                 // not read by the loaders
    Class_00751cb0 field_30;            // not read by the loaders
};

extern "C" const WCHAR g_empty_wide_text[];  // no text, in UTF-16

class __declspec(novtable) LinkedScriptImage : public ScriptImage {
public:
    static const Vftable vftable;

    LinkedScriptImage *FUN_006cf3f0();  // the constructor
    LinkedScriptImage *FUN_006cebe0(unsigned flags);    // the deleting destructor
    __forceinline void construct();
    __forceinline void destruct();

    // Read from a script's file, by its id (1 if there's one) or from the
    // stream; written; another's taken over
    int FUN_006d04c0(const GUID &id);
    int FUN_006d0520(Stream *stream);
    int FUN_006d0310(Stream *stream);
    LinkedScriptImage *FUN_006d0920(const LinkedScriptImage *other);

    // A handler slot's function, an event's, a state's: 0 for none
    Type_006ce670_f FUN_006ce260(int slot);
    Type_006ce670_f FUN_006ce3d0(int event);
    Type_006ce670_f FUN_006ce530(int state);
    unsigned FUN_006ce650();            // the variables' size

    // Whether the script has a function in a handler slot, inline
    int has(int slot)
    {
        return handlers.FUN_005376a0(slot)->field_0 != 0;
    }

    // A handler slot's texts, a value and flags, from the descriptors
    const WCHAR *FUN_006cfa00(int slot, Type_006ce670_c *variables);
    const WCHAR *FUN_006cfb20(int slot);
    const WCHAR *FUN_006cfb60(int slot);
    int FUN_006cfa70(int slot, Type_006ce670_c *variables);     // the state's number, or -1
    const WCHAR *FUN_006cfac0(int slot, unsigned state);        // the text of a state, or 0
    int FUN_006cfba0(int slot);
    int FUN_006cfbd0(int slot);

    // The links: the native calls (to the natives' table), the events', the
    // states'
    void FUN_006d02d0(void *const *natives);
    void FUN_006cf540();
    void FUN_006cf580();

    // A slot's descriptor, and the text whose key is in the data block, inline
    __forceinline const Type_00751cf0_4 *descriptor(const Type_00751cf0 *slot) const
    {
        return (const Type_00751cf0_4 *)(slot->field_4 + field_48.elements);
    }
    __forceinline const WCHAR *text(unsigned key) const;

    BYTE unknown_44[4];
    Class_00751cc0 field_48;            // the data block: the strings, the descriptors
    Class_00751d00 field_5c;            // the native calls
    WordArray field_70;                 // the string relocations
    Class_00751cf0 handlers;            // the handler slots
    Class_00751ce0 field_98;            // the events (the .eco's table)
    Class_00751cd0 field_ac;            // the states (the .eco's entries)
    unsigned field_c0;                  // the variables' size: the .eco's header word
};

// A loaded script (0x19c bytes; 0x6cf060 and 0x6cf5b0 make one; config/
// classes.tsv): its image, linked, then as it was read, which a save keeps
class LoadedScript : public LinkedScriptImage {
public:
    static const Vftable vftable;

    int FUN_006cfc00(Stream *stream);                   // slots 1 and 2: read from a save, with
    int FUN_006cfea0(Stream *stream);                   // the image; written to one
    LoadedScript *FUN_006ced40(unsigned flags);         // slot 3: the deleting destructor
    LoadedScript *construct();                          // the constructor
    __forceinline void link();                          // the image as read kept, this one linked

    int release_reference();            // a reference given up (the last unloads it)
    int FUN_006ce760();                 // one taken

    int field_c4;                       // the references
    GUID field_c8;                      // the file's id, its key in the loaded scripts
    LinkedScriptImage field_d8;         // the image as read, unlinked
};

// An entry of the loaded scripts (0x1c bytes)
struct Type_0073cedc {
    Type_0073cedc *field_0;             // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    GUID field_8;                       // the key: a file's id
    LoadedScript *field_18;             // the script
};

// The loaded scripts by their file's id (the shape of MFC's CMap; the
// static at 0x00a66cb8, made by 0x6ce7d0 with 17 buckets and blocks of 10)
class Class_0073cedc {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073cedc *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // A script's entry taken out (inline in 0x6cef40, as MFC's RemoveKey)
    void remove(const GUID &key)
    {
        if (!field_4)
            return;
        Type_0073cedc **previous = &field_4[FUN_00700500(key) % field_8];
        for (Type_0073cedc *entry = *previous; entry; entry = entry->field_0) {
            if (!memcmp(&entry->field_8, &key, sizeof key)) {
                *previous = entry->field_0;
                entry->field_0 = field_10;
                field_10 = entry;
                if (--field_c == 0)
                    remove_all();
                return;
            }
            previous = &entry->field_0;
        }
    }

    // The key's entry, or 0; the key's script, its entry made if it isn't
    // there (MFC's Lookup and operator [])
    __forceinline Type_0073cedc *find(const GUID &key, unsigned &hash)
    {
        hash = FUN_00700500(key) % field_8;
        if (field_4)
            for (Type_0073cedc *entry = field_4[hash]; entry; entry = entry->field_0)
                if (!memcmp(&entry->field_8, &key, sizeof key))
                    return entry;
        return 0;
    }
    __forceinline LoadedScript *&at(const GUID &key)
    {
        unsigned hash;
        Type_0073cedc *entry = find(key, hash);
        if (!entry) {
            if (!field_4) {
                unsigned size = field_8;
                field_4 = (Type_0073cedc **)allocate_cleared(size * sizeof(Type_0073cedc *));
                memset(field_4, 0, size * sizeof(Type_0073cedc *));
                field_8 = size;
            }
            if (!field_10) {
                Type_0073cedc *free = (Type_0073cedc *)(add_pool_block(&field_14, field_18,
                                                                       sizeof(Type_0073cedc)) + 1);
                free += field_18 - 1;
                for (int i = field_18 - 1; i >= 0; i--, free--) {
                    free->field_0 = field_10;
                    field_10 = free;
                }
            }
            entry = field_10;
            field_10 = entry->field_0;
            field_c++;
            memset(&entry->field_8, 0, sizeof entry->field_8);
            entry->field_18 = 0;
            entry->field_4 = hash;
            entry->field_8 = key;
            entry->field_0 = field_4[hash];
            field_4[hash] = entry;
        }
        return entry->field_18;
    }

    // Every entry given back, and the buckets (MFC's RemoveAll)
    void remove_all()
    {
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Type_0073cedc *entry = field_4[i]; entry; entry = entry->field_0)
                    ;
            deallocate(field_4);
        }
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->free_chain();
        field_14 = 0;
    }

    Type_0073cedc **field_4;            // the buckets
    unsigned field_8;                   // how many
    int field_c;                        // the entries
    Type_0073cedc *field_10;            // the free entries
    BlockLink *field_14;                // the blocks
    int field_18;                       // entries to a block
};
extern "C" Class_0073cedc DAT_00a66cb8;

// A reference to a loaded script, held (4 bytes; the same template as the
// counted references, out of line)
class Type_006ce730 {
public:
    LoadedScript *FUN_004a5110();       // the script
    Type_006ce730 *FUN_006ce730(LoadedScript *script);     // another held
    Type_006ce730 *FUN_006ce7b0();      // let go of
    Type_006ce730 *FUN_00537560(LoadedScript *script);     // another, its reference taken over
    void construct();                   // the constructor: none
    int FUN_005375f0(LoadedScript *script);     // whether it's another
    void destruct();                    // the destructor: let go of

    LoadedScript *loaded;
};

// What a running copy belongs to: the hidden first argument of its natives
// (registration flag 0), by the kind of script, or none (the campaign's,
// the game types')
union Type_006ce670_0 {
    Mission *mission;                   // a mission's script
    PlayerPart *player;                 // an AI player's: the player's part
    CActive *unit;                      // a unit's
};

// A running copy of a script (0xc bytes and its variables; 0x6ce670 makes
// one, 0x6ce6e0 one to load into)
class RunningScript {
public:
    void FUN_006ce200();                // done with: handler 0, the script let go of
    RunningScript *FUN_00535280(unsigned flags);    // the same, and with bit 0 the block given back
    GUID FUN_005360e0();                // its script's id
    const WCHAR *FUN_00536230(int slot); // a handler slot's text and more, or none if the
    const WCHAR *FUN_00536270(int slot); // script has no function in it
    const WCHAR *FUN_00536370(int slot);
    int FUN_005362b0(int slot);
    int FUN_005362f0(int slot);         // the slot's flags: bit 0, bit 1
    int FUN_00536330(int slot);
    void FUN_006ce660(int budget);      // the loop budget set

    Type_006ce670_c *variables()        // inline
    {
        return &field_c;
    }

    Type_006ce670_0 field_0;            // what it belongs to
    int field_4;                        // the ticks still to wait
    Type_006ce730 script;               // the script
    Type_006ce670_c field_c;            // the variables, to the script's size
};

// A script's running copy read and written, with its owner (Type_006ce730's
// reference written alone by 0x6ce790)
extern "C" int __stdcall FUN_006ce550(Stream *stream, RunningScript **copy,
                                      Type_006ce670_0 owner);
extern "C" int __stdcall FUN_006ce5e0(Stream *stream, RunningScript *copy);

// A script by its file's id, loaded once, held
extern "C" LoadedScript *__stdcall load_script_by_id(const GUID &id);

// A script by its path, loaded and linked once (FORMATS.md), or 0
extern "C" LoadedScript *__stdcall load_script_by_path(const char *path);
// A running copy of the script, for its owner, its variables cleared
extern "C" RunningScript *__stdcall start_script_copy(LoadedScript *script, Type_006ce670_0 owner);
// One tick of a running copy: its state's function called, unless it's
// still waiting
extern "C" void __stdcall FUN_006ce4f0(RunningScript *copy);
// A handler slot's function called, if the script has one, with 0, 1, 3,
// 5 or 6 arguments: what it returns, or 0
extern "C" int __stdcall call_script_handler(RunningScript *copy, int slot);
extern "C" int __stdcall FUN_006ce280(RunningScript *copy, int slot, int a);
extern "C" int __stdcall FUN_006ce2c0(RunningScript *copy, int slot, int a, int b, int c);
extern "C" int __stdcall FUN_006ce300(RunningScript *copy, int slot, int a, int b, int c, int d,
                                      int e);
extern "C" int __stdcall FUN_006ce350(RunningScript *copy, int slot, int a, int b, int c, int d,
                                      int e, int f);
// An event's function called, if the script has one, with 0 to 4
// arguments: what it returns, or 0
extern "C" int __stdcall call_script_event(RunningScript *copy, int event);
extern "C" int __stdcall FUN_006ce4b0(RunningScript *copy, int event, int a);
extern "C" int __stdcall FUN_006ce470(RunningScript *copy, int event, int a, int b);
extern "C" int __stdcall FUN_006ce3f0(RunningScript *copy, int event, int a, int b, int c);
extern "C" int __stdcall FUN_006ce430(RunningScript *copy, int event, int a, int b, int c, int d);

#endif
