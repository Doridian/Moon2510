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

// A running copy's variables (RunningScript::script_variables), the block every
// function of the script gets as its first argument. The script's own
// variables follow these two words, to the script's size (the .eco header
// word, LinkedScriptImage's variables_size): its handler 1 saves and loads all of
// them, a word each.
struct ScriptVariables {
    int field_0;                        // the state: the index of the function the next
                                        // tick calls; the state functions set it
    int loop_budget;                    // the loop budget: each function with a loop copies
                                        // it to EDI and leaves when a loop's back edge has
                                        // counted it down to 0; 200
                                        // (start_script_copy), 0x10000 for the
                                        // missions and the campaign
                                        // (RunningScript::FUN_006ce660)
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
typedef DWORD ScriptFunction;
#define FUNCTION_AT(code, offset) ((offset) + 1)
class ScriptByteArray;
// A text's offset, at a place in the code, made what the scripts' machine
// takes for that text
void script_text_linked(ScriptByteArray *code, unsigned place);
int run_script(RunningScript *copy, ScriptFunction function, const int *arguments, int count);
// How many runs of a script's have ended before their return: where the
// original's would have faulted. That run's answer is 0
extern int g_scripts_stopped;
template <class... Words>
inline int call_script(RunningScript *copy, ScriptFunction function, Words... words)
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
typedef int (__stdcall *ScriptFunction)(ScriptVariables *variables);
typedef int (__stdcall *Type_006ce670_f1)(ScriptVariables *variables, int a);
typedef int (__stdcall *Type_006ce670_f2)(ScriptVariables *variables, int a, int b);
typedef int (__stdcall *Type_006ce670_f3)(ScriptVariables *variables, int a, int b, int c);
typedef int (__stdcall *Type_006ce670_f4)(ScriptVariables *variables, int a, int b, int c,
                                          int d);
typedef int (__stdcall *Type_006ce670_f5)(ScriptVariables *variables, int a, int b, int c,
                                          int d, int e);
typedef int (__stdcall *Type_006ce670_f6)(ScriptVariables *variables, int a, int b, int c,
                                          int d, int e, int f);
#define FUNCTION_AT(code, offset) ((ScriptFunction)((code) + (unsigned)(offset)))
#define CALL_0(copy, f) f(&copy->script_variables)
#define CALL_1(copy, f, a) ((Type_006ce670_f1)f)(&copy->script_variables, a)
#define CALL_2(copy, f, a, b) ((Type_006ce670_f2)f)(&copy->script_variables, a, b)
#define CALL_3(copy, f, a, b, c) ((Type_006ce670_f3)f)(&copy->script_variables, a, b, c)
#define CALL_4(copy, f, a, b, c, d) ((Type_006ce670_f4)f)(&copy->script_variables, a, b, c, d)
#define CALL_5(copy, f, a, b, c, d, e) ((Type_006ce670_f5)f)(&copy->script_variables, a, b, c, d, e)
#define CALL_6(copy, f, a, b, c, d, e, g) ((Type_006ce670_f6)f)(&copy->script_variables, a, b, c, d, e, g)
#endif

// A handler slot (20 bytes; the .eco's handlers block)
struct ScriptHandler {
    ScriptFunction function;            // its function, or 0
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
struct HandlerDescriptor {
    unsigned state_count;               // the states: how many texts
    unsigned state_variable;            // where the variable that says which is among the
                                        // script's; 0 with no states: always the first text
    int field_8;                        // what FUN_006cfba0 gives
    int field_c;                        // the slot's flags
    unsigned field_10;                  // a text's key: where it is after the block's first word
    unsigned text_keys[1];              // the texts' keys, one more after them
};

// The image's arrays: the shape of MFC's CArray (vtable, elements, size,
// room, step), one class for each element type
class ScriptByteArray {                 // bytes: the code, the data block
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    typedef BYTE Element;

    static const Vftable vftable;

    void destruct();                    // the destructor
    void set_size(int size, int step, int free);        // MFC's SetSize

    BYTE *elements;
    int count;
    int room;
    int grow_by;
};

class WordArray {                       // words: the string relocations
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual WordArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef unsigned Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct();                    // the destructor

    unsigned *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751cb0 {                  // pairs of a word and a counted object
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00751cb0 Element;

    void set_size(int size, int step, int free);         // MFC's SetSize

    Type_00751cb0 *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751d00 {                  // the native calls
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00751d00 Element;

    void destruct();                    // the destructor
    void set_size(int size, int step, int free);        // MFC's SetSize

    Type_00751d00 *elements;
    int count;
    int room;
    int grow_by;
};

class ScriptHandlerArray {              // the handler slots
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef ScriptHandler Element;

    void destruct();                    // the destructor
    void set_size(int size, int step, int free);        // MFC's SetSize

    ScriptHandler *FUN_005376a0(int index);     // an element (out of line)

    ScriptHandler *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751ce0 {                  // the events: functions, or 0
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef ScriptFunction Element;

    void destruct();                    // the destructor
    void set_size(int size, int step, int free);        // MFC's SetSize (one's code for both)

    ScriptFunction *FUN_004961d0(int index);    // an element (out of line)

    ScriptFunction *elements;
    int count;
    int room;
    int grow_by;
};

class Class_00751cd0 {                  // the states: functions
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual void deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef ScriptFunction Element;

    void destruct();                    // the destructor
    void set_size(int size, int step, int free);        // MFC's SetSize (one's code for both)

    ScriptFunction *FUN_004961d0(int index);    // as the events' (the same code)

    ScriptFunction *elements;
    int count;
    int room;
    int grow_by;
};

// A script's image: its blocks, as the .eco has them (LinkedScriptImage::FUN_006d0520 reads one,
// LinkedScriptImage::FUN_006d0310 writes one). The slots are written by tools/vtable.py
// (0073ceec 0073d138): none past the root's.
class __declspec(novtable) ScriptImage : public SavedObject {
public:
    static const Vftable vftable;

    ScriptImage *construct_called();    // the constructor
    void destruct_called();             // the destructor
    ScriptImage *own_deleting_destructor(unsigned flags);  // the deleting destructor
    __forceinline void construct();
    __forceinline void destruct();

    ScriptByteArray code;               // the code
    WordArray field_1c;                 // not read by the loaders
    Class_00751cb0 field_30;            // not read by the loaders
};

extern "C" const WCHAR g_empty_wide_text[];  // no text, in UTF-16

class __declspec(novtable) LinkedScriptImage : public ScriptImage {
public:
    static const Vftable vftable;

    LinkedScriptImage *construct_called();  // the constructor
    LinkedScriptImage *own_deleting_destructor(unsigned flags);  // the deleting destructor
    __forceinline void construct();
    __forceinline void destruct();

    // Read from a script's file, by its id (1 if there's one) or from the
    // stream; written; another's taken over
    int FUN_006d04c0(const GUID &id);
    int FUN_006d0520(Stream *stream);
    int FUN_006d0310(Stream *stream);
    LinkedScriptImage *FUN_006d0920(const LinkedScriptImage *other);

    // A handler slot's function, an event's, a state's: 0 for none
    ScriptFunction handler_function(int slot);
    ScriptFunction event_function(int event);
    ScriptFunction FUN_006ce530(int state);
    unsigned get_variables_size();      // the variables' size

    // Whether the script has a function in a handler slot, inline
    int has(int slot)
    {
        return handlers.FUN_005376a0(slot)->function != 0;
    }

    // A handler slot's texts, a value and flags, from the descriptors
    const WCHAR *present_state_text(int slot, ScriptVariables *variables);
    const WCHAR *FUN_006cfb20(int slot);
    const WCHAR *FUN_006cfb60(int slot);
    int state_number(int slot, ScriptVariables *variables);     // the state's number, or -1
    const WCHAR *state_text(int slot, unsigned state);          // the text of a state, or 0
    int FUN_006cfba0(int slot);
    int get_handler_flags(int slot);

    // The links: the native calls (to the natives' table), the events', the
    // states'
    void FUN_006d02d0(void *const *natives);
    void FUN_006cf540();
    void FUN_006cf580();

    // A slot's descriptor, and the text whose key is in the data block, inline
    __forceinline const HandlerDescriptor *descriptor(const ScriptHandler *slot) const
    {
        return (const HandlerDescriptor *)(slot->field_4 + data.elements);
    }
    __forceinline const WCHAR *text(unsigned key) const;

    BYTE unknown_44[4];
    ScriptByteArray data;               // the data block: the strings, the descriptors
    Class_00751d00 native_calls;        // the native calls
    WordArray string_relocations;       // the string relocations
    ScriptHandlerArray handlers;        // the handler slots
    Class_00751ce0 events;              // the events (the .eco's table)
    Class_00751cd0 states;              // the states (the .eco's entries)
    unsigned variables_size;            // the variables' size: the .eco's header word
};

// A loaded script (0x19c bytes; load_script_by_path and load_script_by_id make one; config/
// classes.tsv): its image, linked, then as it was read, which a save keeps
class LoadedScript : public LinkedScriptImage {
public:
    static const Vftable vftable;

    int own_read(Stream *stream);                       // slots 1 and 2: read from a save, with
    int own_write(Stream *stream);                      // the image; written to one
    LoadedScript *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    LoadedScript *construct();                          // the constructor
    __forceinline void link();                          // the image as read kept, this one linked

    int release_reference();            // a reference given up (the last unloads it)
    int FUN_006ce760();                 // one taken

    int references;                     // the references
    GUID script_id;                     // the file's id, its key in the loaded scripts
    LinkedScriptImage unlinked_image;   // the image as read, unlinked
};

// An entry of the loaded scripts (0x1c bytes)
struct LoadedScriptEntry {
    LoadedScriptEntry *next;            // the next in its bucket, or in the free list
    unsigned field_4;                   // its hash
    GUID field_8;                       // the key: a file's id
    LoadedScript *script;               // the script
};

// The loaded scripts by their file's id (the shape of MFC's CMap; the
// a static, made by FUN_006ce7d0 with 17 buckets and blocks of 10)
class Class_0073cedc {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual Class_0073cedc *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // A script's entry taken out (inline in LoadedScript::release_reference, as MFC's RemoveKey)
    void remove(const GUID &key)
    {
        if (!buckets)
            return;
        LoadedScriptEntry **previous = &buckets[hash_guid(key) % bucket_count];
        for (LoadedScriptEntry *entry = *previous; entry; entry = entry->next) {
            if (!memcmp(&entry->field_8, &key, sizeof key)) {
                *previous = entry->next;
                entry->next = free_entries;
                free_entries = entry;
                if (--field_c == 0)
                    remove_all();
                return;
            }
            previous = &entry->next;
        }
    }

    // The key's entry, or 0; the key's script, its entry made if it isn't
    // there (MFC's Lookup and operator [])
    __forceinline LoadedScriptEntry *find(const GUID &key, unsigned &hash)
    {
        hash = hash_guid(key) % bucket_count;
        if (buckets)
            for (LoadedScriptEntry *entry = buckets[hash]; entry; entry = entry->next)
                if (!memcmp(&entry->field_8, &key, sizeof key))
                    return entry;
        return 0;
    }
    __forceinline LoadedScript *&at(const GUID &key)
    {
        unsigned hash;
        LoadedScriptEntry *entry = find(key, hash);
        if (!entry) {
            if (!buckets) {
                unsigned size = bucket_count;
                buckets = (LoadedScriptEntry **)allocate_cleared(size * sizeof(LoadedScriptEntry *));
                memset(buckets, 0, size * sizeof(LoadedScriptEntry *));
                bucket_count = size;
            }
            if (!free_entries) {
                LoadedScriptEntry *free = (LoadedScriptEntry *)(add_pool_block(&field_14, field_18,
                                                                               sizeof(LoadedScriptEntry)) + 1);
                free += field_18 - 1;
                for (int i = field_18 - 1; i >= 0; i--, free--) {
                    free->next = free_entries;
                    free_entries = free;
                }
            }
            entry = free_entries;
            free_entries = entry->next;
            field_c++;
            memset(&entry->field_8, 0, sizeof entry->field_8);
            entry->script = 0;
            entry->field_4 = hash;
            entry->field_8 = key;
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return entry->script;
    }

    // Every entry given back, and the buckets (MFC's RemoveAll)
    void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (LoadedScriptEntry *entry = buckets[i]; entry; entry = entry->next)
                    ;
            deallocate(buckets);
        }
        buckets = 0;
        field_c = 0;
        free_entries = 0;
        field_14->free_chain();
        field_14 = 0;
    }

    LoadedScriptEntry **buckets;        // the buckets
    unsigned bucket_count;              // how many
    int field_c;                        // the entries
    LoadedScriptEntry *free_entries;    // the free entries
    BlockLink *field_14;                // the blocks
    int field_18;                       // entries to a block
};
extern "C" Class_0073cedc g_loaded_scripts;

// A reference to a loaded script, held (4 bytes; the same template as the
// counted references, out of line)
class ScriptReference {
public:
    LoadedScript *get_script();         // the script
    ScriptReference *FUN_006ce730(LoadedScript *script);   // another held
    ScriptReference *FUN_006ce7b0();    // let go of
    ScriptReference *FUN_00537560(LoadedScript *script);   // another, its reference taken over
    void construct();                   // the constructor: none
    int FUN_005375f0(LoadedScript *script);     // whether it's another
    void destruct();                    // the destructor: let go of

    LoadedScript *loaded;
};

// What a running copy belongs to: the hidden first argument of its natives
// (registration flag 0), by the kind of script, or none (the campaign's,
// the game types')
union ScriptOwner {
    Mission *mission;                   // a mission's script
    PlayerPart *player;                 // an AI player's: the player's part
    CActive *unit;                      // a unit's
};

// A running copy of a script (0xc bytes and its variables; start_script_copy makes
// one, FUN_006ce6e0 one to load into)
class RunningScript {
public:
    void end();                         // done with: handler 0, the script let go of
    RunningScript *FUN_00535280(unsigned flags);    // the same, and with bit 0 the block given
                                                    // back
    GUID get_script_id();               // its script's id
    const WCHAR *FUN_00536230(int slot); // a handler slot's text and more, or none if the
    const WCHAR *FUN_00536270(int slot); // script has no function in it
    const WCHAR *FUN_00536370(int slot);
    int FUN_005362b0(int slot);
    int FUN_005362f0(int slot);         // the slot's flags: bit 0, bit 1
    int FUN_00536330(int slot);
    void FUN_006ce660(int budget);      // the loop budget set

    ScriptVariables *variables()        // inline
    {
        return &script_variables;
    }

    ScriptOwner owner;                  // what it belongs to
    int wait_ticks;                     // the ticks still to wait
    ScriptReference script;             // the script
    ScriptVariables script_variables;   // the variables, to the script's size
};

// A script's running copy read and written, with its owner (ScriptReference's
// reference written alone by FUN_006ce790)
extern "C" int __stdcall read_running_script(Stream *stream, RunningScript **copy,
                                             ScriptOwner owner);
extern "C" int __stdcall write_running_script(Stream *stream, RunningScript *copy);

// A script by its file's id, loaded once, held
extern "C" LoadedScript *__stdcall load_script_by_id(const GUID &id);

// A script by its path, loaded and linked once (FORMATS.md), or 0
extern "C" LoadedScript *__stdcall load_script_by_path(const char *path);
// A running copy of the script, for its owner, its variables cleared
extern "C" RunningScript *__stdcall start_script_copy(LoadedScript *script, ScriptOwner owner);
// One tick of a running copy: its state's function called, unless it's
// still waiting
extern "C" void __stdcall tick_script(RunningScript *copy);
// A handler slot's function called, if the script has one, with 0, 1, 3,
// 5 or 6 arguments: what it returns, or 0
extern "C" int __stdcall call_script_handler(RunningScript *copy, int slot);
extern "C" int __stdcall FUN_006ce280(RunningScript *copy, int slot, int value);
extern "C" int __stdcall FUN_006ce2c0(RunningScript *copy, int slot, int value_1, int value_2,
                                      int value_3);
extern "C" int __stdcall FUN_006ce300(RunningScript *copy, int slot, int value_1, int value_2,
                                      int value_3, int value_4, int value_5);
extern "C" int __stdcall FUN_006ce350(RunningScript *copy, int slot, int value_1, int value_2,
                                      int value_3, int value_4, int value_5, int value_6);
// An event's function called, if the script has one, with 0 to 4
// arguments: what it returns, or 0
extern "C" int __stdcall call_script_event(RunningScript *copy, int event);
extern "C" int __stdcall FUN_006ce4b0(RunningScript *copy, int event, int value);
extern "C" int __stdcall FUN_006ce470(RunningScript *copy, int event, int value_1, int value_2);
extern "C" int __stdcall FUN_006ce3f0(RunningScript *copy, int event, int value_1, int value_2,
                                      int value_3);
extern "C" int __stdcall FUN_006ce430(RunningScript *copy, int event, int value_1, int value_2,
                                      int value_3, int value_4);

#endif
