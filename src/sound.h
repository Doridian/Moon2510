// The sounds: a file's samples, the tracks played as they're read, the packs
// that choose one sound of several, and the messages units say with packs.
// src/sound.cpp plays them, src/soundfiles.cpp finds and reads them.
#ifndef E2150_SOUND_H
#define E2150_SOUND_H

#include "counted.h"
#include "string.h"

// A sound (0x2c bytes; vtable 0x73cbd4): 16 bits, one channel, at the speed
// they're all played at
class __declspec(novtable) SoundSamples {
public:
    virtual SoundSamples *deleting_destructor(unsigned flags);    // the deleting destructor
    virtual int load_file();            // its file read: 1 if it was
    virtual int loop_position(int *position);   // played to its end: from where it goes on
                                        // (0: it doesn't)
    virtual short *samples_from(int position);  // the samples from there on
    virtual int release_reference();    // a reference given up: how many are left

    static const Vftable vftable;

    void free_samples();                // its samples let go of

    int references;                     // the references
    ByteText file_name;                 // the file's name
    unsigned byte_count;                // the samples' bytes
    int sample_count;                   // how many samples
    int loop_start;                     // where it goes on when it's played again and again
    int loop_margin;                    // how many samples before its end that is due
    int is_track;                       // a track: two channels, read as it's played
    short *samples;                     // the samples
    int is_loaded;                      // whether they've been read
    int playing_count;                  // how many times it's playing
};

typedef SoundSamples Sound;

// A sound of a pack, held
struct PackSound {
    PackSound *deleting_destructor(unsigned flags);      // the deleting destructor
    void construct();                   // the constructor

    Sound *sound;
    int volume;                         // how loud, of 100
};

// A pack's sounds (0x14 bytes; vtable 0x73cc7c, MFC's CArray)
class __declspec(novtable) PackSoundArray {
public:
    typedef PackSound Element;

    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual PackSoundArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    PackSound *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A pack (0x28 bytes): the sounds one of which is played, in three lots
class SoundPack {
public:
    int release_reference();            // a reference given up: how many are left
    int read_pack(const char *name); // read from its file: 1 if it was
    Sound *choose_sound(unsigned *volume, int lot);     // one of a lot's, by chance

    int references;                     // the references
    ByteText name;                      // its name
    PackSoundArray sounds;              // the sounds
    int first_lot_count;                // how many are in the first lot,
    int second_lot_count;               // the second
    int third_lot_count;                // and the third
};

// A pack held
struct HeldSoundPack {
    HeldSoundPack *deleting_destructor(unsigned flags);  // the deleting destructor

    SoundPack *pack;
};

// What a part's messages are said with (0x1c bytes; vtable 0x73cc3c, the
// array's it is): a pack for each message, by its entry of the parameters
class __declspec(novtable) MessageSoundArray {
public:
    typedef HeldSoundPack Element;

    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual MessageSoundArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    int release_reference();            // a reference given up: how many are left
    int find_packs(int entry);          // the packs the entry names found

    HeldSoundPack *elements;            // the packs, by message
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int references;                     // the references
    int entry;                          // the entry
};

extern "C" MessageSoundArray *__stdcall load_message_sounds(int entry);
extern "C" SoundPack *__stdcall load_sound_pack(const char *name);   // a pack, a reference held
extern "C" Sound *__stdcall load_sound(const char *name);       // a sound, a reference held

// The message said by a unit's voice, and by a part's
extern "C" int __stdcall say_unit_message(int a, MessageSoundArray *voice, int message, int b);
extern "C" int __stdcall say_part_message(MessageSoundArray *voice, int message);

extern "C" int g_sample_rate;           // samples a second: 22050 or 44100

#endif
