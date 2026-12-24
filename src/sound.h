// The sounds: a file's samples, the tracks played as they're read, the packs
// that choose one sound of several, and the messages units say with packs.
// src/sound.cpp plays them, src/soundfiles.cpp finds and reads them.
#ifndef E2150_SOUND_H
#define E2150_SOUND_H

#include "counted.h"
#include "string.h"

// A sound (0x2c bytes; vtable 0x73cbd4): 16 bits, one channel, at the speed
// they're all played at
class __declspec(novtable) Class_0073cbd4 {
public:
    virtual Class_0073cbd4 *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual int FUN_006765b0();         // its file read: 1 if it was
    virtual int FUN_00670ed0(int *position);    // played to its end: from where it goes on
                                        // (0: it doesn't)
    virtual short *FUN_00670ef0(int position);  // the samples from there on
    virtual int release_reference();    // a reference given up: how many are left

    static const Vftable vftable;

    void FUN_00676910();                // its samples let go of

    int field_4;                        // the references
    ByteText field_8;                   // the file's name
    unsigned field_c;                   // the samples' bytes
    int field_10;                       // how many samples
    int field_14;                       // where it goes on when it's played again and again
    int field_18;                       // how many samples before its end that is due
    int field_1c;                       // a track: two channels, read as it's played
    short *field_20;                    // the samples
    int field_24;                       // whether they've been read
    int field_28;                       // how many times it's playing
};

typedef Class_0073cbd4 Sound;

// A sound of a pack, held
struct Type_006775f0 {
    Type_006775f0 *deleting_destructor(unsigned flags);  // the deleting destructor
    void construct();                   // the constructor

    Sound *field_0;
    int field_4;                        // how loud, of 100
};

// A pack's sounds (0x14 bytes; vtable 0x73cc7c, MFC's CArray)
class __declspec(novtable) Class_0073cc7c {
public:
    typedef Type_006775f0 Element;

    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073cc7c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_006775f0 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A pack (0x28 bytes): the sounds one of which is played, in three lots
class Type_00676bd0 {
public:
    int FUN_00676bd0();                 // a reference given up: how many are left
    int FUN_00677000(const char *name); // read from its file: 1 if it was
    Sound *FUN_006773b0(unsigned *volume, int lot);     // one of a lot's, by chance

    int field_0;                        // the references
    ByteText field_4;                   // its name
    Class_0073cc7c field_8;             // the sounds
    int field_1c;                       // how many are in the first lot,
    int field_20;                       // the second
    int field_24;                       // and the third
};

// A pack held
struct Type_00675f70 {
    Type_00675f70 *deleting_destructor(unsigned flags);  // the deleting destructor

    Type_00676bd0 *field_0;
};

// What a part's messages are said with (0x1c bytes; vtable 0x73cc3c, the
// array's it is): a pack for each message, by its entry of the parameters
class __declspec(novtable) MessageSoundArray {
public:
    typedef Type_00675f70 Element;

    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual MessageSoundArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    int release_reference();            // a reference given up: how many are left
    int FUN_00675c20(int entry);        // the packs the entry names found

    Type_00675f70 *elements;            // the packs, by message
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int field_14;                       // the references
    int field_18;                       // the entry
};

extern "C" MessageSoundArray *__stdcall FUN_00675a30(int entry);
extern "C" Type_00676bd0 *__stdcall FUN_00676d50(const char *name);  // a pack, a reference held
extern "C" Sound *__stdcall FUN_006762a0(const char *name);     // a sound, a reference held

// The message said by a unit's voice, and by a part's
extern "C" int __stdcall FUN_00675530(int a, MessageSoundArray *voice, int message, int b);
extern "C" int __stdcall FUN_006755b0(MessageSoundArray *voice, int message);

extern "C" int DAT_00a3e158;            // samples a second: 22050 or 44100

#endif
