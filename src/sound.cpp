// The sounds played: up to 32 at once, each a channel (g_channels), mixed
// by our own code into one buffer of DirectSound's or, where the hardware
// can, each in a buffer of its own. A thread of its own (run_sound) does it
// every 5 ms; a semaphore keeps it and the game off each other's channels.
//
// From the top: the statics; the mixers, which add up samples; the channels,
// where play_on_channel and play_repeated put a sound; mixing them; what's heard
// of the level, by play_frame_sounds; the tracks (the music's files); DirectSound
// started and ended; and what the rest of the game calls. docs/PLATFORM.md,
// "The sound", has how the port does it (port/platform/game_sound.cpp).
//
// Volumes are of 255 where the player sets them, and of 127 for each side of a
// channel.
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <msacm.h>
#include <dsound.h>
#include <math.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "arrays.h"
#include "console.h"
#include "index.h"
#include "lists.h"
#include "player.h"
#include "settings.h"
#include "playing.h"
#include "string.h"
#include "game.h"
#include "state.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"
#include "gamestate.h"
#include "port.h"

// The libraries' functions, by the jumps the original has to them
extern "C" HRESULT WINAPI direct_sound_create(LPGUID, LPDIRECTSOUND *made, LPUNKNOWN);  // DirectSoundCreate
extern "C" MMRESULT WINAPI acm_stream_close(HACMSTREAM stream, DWORD);  // acmStreamClose
extern "C" MMRESULT WINAPI acm_stream_unprepare_header(HACMSTREAM stream, LPACMSTREAMHEADER header,
                                                       DWORD);  // acmStreamUnprepareHeader

// --- what holds one ------------------------------------------------------------

// DirectX' counted objects held. Out of line in the original where its
// compiler doesn't inline them: in a function that catches exceptions
template <class T>
struct ComHolder {
    __forceinline ComHolder() : object(0) {}
    __forceinline ~ComHolder()
    {
        if (object)
            object->Release();
    }
    // Another's object held in the place of its own
    __forceinline ComHolder &operator=(const ComHolder &other)
    {
        T *held = other.object;
        T *old = object;
        object = held;
        if (held)
            held->AddRef();
        if (old)
            old->Release();
        return *this;
    }
    __forceinline void clear()
    {
        if (object)
            object->Release();
        object = 0;
    }
    __forceinline T **out()
    {
        clear();
        return &object;
    }

    // The same out of line
    T *get();
    T **put();                          // where one is put, the old one let go of
    int holds_other_than(T *object);    // whether it holds another than this one
    ComHolder *assign(T *object);

    T *object;
};

struct BufferHolder : public ComHolder<IDirectSoundBuffer> {
    __forceinline BufferHolder() {}
    BufferHolder(const BufferHolder &other) { copy_construct(&other); }

    BufferHolder *copy_construct(const BufferHolder *other);  // the copy constructor
    BufferHolder *assign_holder(const BufferHolder *other);  // operator =
};

struct SoundHolder {
    __forceinline ~SoundHolder()
    {
        if (object)
            object->release_reference();
    }
    __forceinline SoundHolder(const SoundHolder &other) : object(other.object)
    {
        if (object)
            object->references++;
    }
    __forceinline SoundHolder() : object(0) {}
    __forceinline SoundHolder &operator=(const SoundHolder &other) { return *this = other.object; }
    __forceinline SoundHolder &operator=(Sound *sound)
    {
        Sound *old = object;
        object = sound;
        if (sound)
            sound->references++;
        if (old)
            old->release_reference();
        return *this;
    }
    __forceinline void clear()
    {
        if (object)
            object->release_reference();
        object = 0;
    }

    Sound *object;
};

// A handle of Windows'
struct HandleHolder {
    void wait(DWORD time);
    int is_open();                      // whether there is one
    void release_semaphore(LONG count);

    HANDLE handle;
};

// Channel::owner, but for objects, whose address it is
enum { OWNER_NOBODY = 0, OWNER_RAIN = 1, OWNER_WIND = 2 };

// A sound playing (0x3c bytes)
struct Channel {
    __forceinline Channel() {}
    Channel *copy_construct(const Channel *other);  // the copy constructor
    Channel *assign(const Channel *other);          // operator =
    void destruct();                    // the destructor

    // Where it's done, or goes on from its start
    __forceinline unsigned end() const
    {
        return sample.object->sample_count - (is_repeated == 1 ? sample.object->loop_margin : 0);
    }

    int right_volume;                   // how loud on the right, of 127,
    int left_volume;                    // and on the left
    // What set_volume makes of them for the mixer or the buffer, of 32767; -1 at first
    int scaled_left_volume;             // of the left,
    int scaled_right_volume;            // and of the right
    int is_repeated;                    // 1: played again and again
    SoundHolder sample;
    int sample_place;                   // the sample it's at
    BufferHolder buffer;                // its own buffer, in the hardware
    int field_20;                       // 0; nothing reads them
    int field_24;
    int owner;                          // whose it is, if it's repeated: OWNER_*, or an object's
    int is_heard;                       // whether it was heard in the last frame; if not it ends
    int is_in_frame;                    // and is in this one
    int next_half;                      // which half of a track's buffer is read next
    unsigned buffer_size;               // the bytes of a track's buffer
};

const int CHANNELS = 32;

// A track (0xb0 bytes; vtable 0x75a648): a sound read as it's played
class __declspec(novtable) StreamedTrack : public SoundSamples {
public:
    static const Vftable vftable;

    StreamedTrack *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int own_load_file();                // slot 1: its file opened
    int own_loop_position(int *position);  // slot 2: the next piece read
    short *own_samples_from(int position);  // slot 3: the samples from there on
    int own_release_reference();        // slot 4: a reference given up

    int open_with_direct_show(const char *file); // its file opened by DirectShow: 1 if it was
    void release_reader();              // all it reads with let go of

    // DirectShow's objects for reading it (amstream.h's), each got from the one before
    ComHolder<IUnknown> multimedia_stream;  // IAMMultiMediaStream,
    ComHolder<IUnknown> media_stream;   // its IMediaStream of audio,
    ComHolder<IUnknown> audio_stream;   // that as an IAudioMediaStream,
    ComHolder<IUnknown> stream_sample;  // the sample read into,
    ComHolder<IUnknown> audio_data;     // and its IAudioData
    BYTE unknown_40[0xc];
    int piece_size;                     // the bytes of a piece
    void *read_buffer;                  // where one is read to
    int is_converted;                   // whether it's converted to the speed all are played at,
    HACMSTREAM converter;               // and what with
    ACMSTREAMHEADER conversion;
};

// The volumes of a channel, twice over for the mixers
struct Volume {
    DWORD first_half;
    DWORD second_half;
};

extern "C" int g_mixed_sample_count;    // the mixers': how many samples,
extern "C" DWORD *g_mixed_samples;      // where to: left the low word, right the high,
extern "C" int g_mixed_sound_count;     // how many sounds,
extern "C" Volume g_mixed_track_volume;  // a track's volumes, the low word the left
extern "C" const short *g_mixed_track_samples;  // and its samples, or 0,
extern "C" const short *g_mixed_sound_samples[CHANNELS];  // the sounds' samples,
extern "C" Volume g_mixed_right_volumes[CHANNELS];  // and their volumes, right
extern "C" Volume g_mixed_left_volumes[CHANNELS];  // and left

// The mixers: by how many sounds, 33 more with a track
extern "C" void (__cdecl *g_mixers[66])();

extern "C" LPUNKNOWN g_third_unused_sound_object;  // nothing puts an object into these two
extern "C" LPUNKNOWN g_second_unused_sound_object;
extern "C" ByteText g_track_file;       // the track's file
extern "C" HandleHolder g_sound_thread;  // the thread
extern "C" unsigned g_sound_thread_id;  // its id
extern "C" BYTE g_ended_sound_statics;  // the ends that have been, below
extern "C" HandleHolder g_channels_semaphore;  // the semaphore over the channels
extern "C" unsigned g_samples_in_4_seconds;  // set as the sound starts; nothing reads them
extern "C" unsigned g_samples_in_600_ms;
extern "C" unsigned g_samples_in_80_ms;
extern "C" int g_mixed_bytes_a_second;  // of two channels of 16 bits
extern "C" int g_mixes_in_hardware;     // whether each sound has a buffer in the hardware
extern "C" DSCAPS g_sound_capabilities;
extern "C" unsigned g_mix_buffer_size;  // the mixed buffer's bytes
extern "C" unsigned g_write_ahead_bytes;  // how far ahead of what's heard it's written
extern "C" int g_buffer_bytes_a_second;  // the same as g_mixed_bytes_a_second
extern "C" unsigned g_write_position;   // where the buffer may be written from,
extern "C" unsigned g_last_write_position;  // and the last time
extern "C" unsigned g_playing_channel_count;  // how many channels play
extern "C" unsigned g_most_playing_channels;  // how many channels may play
extern "C" Channel g_channels[CHANNELS];
extern "C" ComHolder<IDirectSoundBuffer> g_primary_sound_buffer;  // the primary buffer
extern "C" ComHolder<IDirectSoundBuffer> g_mixed_sound_buffer;  // the one mixed into
extern "C" SoundHolder g_wind_sound;    // the wind
extern "C" SoundHolder g_rain_sound;    // the rain
extern "C" ComHolder<IUnknown> g_unused_sound_object;  // nothing puts an object into it
extern "C" BYTE g_ended_sound_buffer_statics;  // the ends that have been, below
extern "C" ComHolder<IDirectSound> g_direct_sound;
extern "C" unsigned g_mixed_step_bytes;  // how much is mixed at a time, in bytes
extern "C" int g_sound_settings_added;  // the console has its variables
extern "C" int g_sound_frame;           // the frames
extern "C" int g_has_sound;             // whether there's sound
extern "C" int g_track_repeats;         // the track is played again when it ends
extern "C" int g_track_to_start;        // a track is to start
extern "C" int g_track_to_stop;         // the one playing is to stop,
extern "C" int g_track_to_stop_at_once;  // at once
extern "C" int g_track_plays;           // one plays
extern "C" int g_unseen_units_heard;    // units are heard that aren't seen
extern "C" int g_sound_thread_runs;     // the thread is to go on
extern "C" int g_tracks_can_play;       // whether tracks can be played
extern "C" int g_units_talk;            // whether units talk
extern "C" int g_unit_sounds_heard;     // whether the units' sounds are heard
extern "C" int g_track_volume;          // how loud, of 255: tracks,
extern "C" int g_playing_track_volume;  // the one playing, as it fades,
extern "C" int g_unit_volume;           // the units' sounds,
extern "C" int g_speech_volume;         // what they say,
extern "C" int g_effects_volume;        // what the parts do,
extern "C" int g_interface_volume;      // the interface
extern "C" int g_weather_volume;        // and the weather
extern "C" unsigned g_next_write_position;  // where the buffer is written next, or -1
extern "C" int DAT_00771888;            // set to 0 if it's -1, and
extern "C" int DAT_0077188c;            // set to 0: nothing else is done with these two
extern "C" int g_has_3dnow;             // whether the processor has 3DNow!,
extern "C" int g_has_mmx;               // and MMX
extern "C" HWND g_game_window;
extern "C" const char g_empty_text[];
extern "C" int g_game_state;            // src/gamestate.h: from GAME_NONE on no level is shown
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];  // the clouds: how thick it falls

// The C runtime's _beginthreadex
extern "C" unsigned long __cdecl begin_thread(void *, unsigned, unsigned (__stdcall *start)(void *),
                                              void *argument, unsigned, unsigned *id);
extern "C" void mix_without_mmx();
extern "C" int fill_mixed_buffer();
extern "C" void __stdcall mix_called(DWORD *out, unsigned count);
extern "C" int refill_track_buffer();
extern "C" int __cdecl compare_samples_left(const Channel *a, const Channel *b);
extern "C" void drop_silent_channels();
extern "C" void __stdcall set_volume(int volume);
extern "C" void __stdcall drop_ended_channels(int played);
extern "C" int __stdcall play_on_channel(int owner, Sound *sound, int left, int right, int again);
extern "C" int __stdcall play_repeated(int owner, Sound *sound, int left, int right);
extern "C" void __stdcall set_mixed_format(WAVEFORMATEX *format);
extern "C" void tick_track();
extern "C" unsigned __stdcall run_sound(void *);
extern "C" int __stdcall sound_test_command(const char *name);
extern "C" StreamedTrack *__stdcall make_track(const char *file);
extern "C" void __stdcall loudness_in_ears(float x, float y, float z, float *left, float *right);
extern "C" int create_direct_sound();
extern "C" void release_sound();
extern "C" int has_mmx();
extern "C" int has_3dnow();
extern "C" HWND game_window();

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

static __forceinline void lock_channels()
{
    WaitForSingleObject(g_channels_semaphore.handle, INFINITE);
}

static __forceinline void unlock_channels()
{
    ReleaseSemaphore(g_channels_semaphore.handle, 1, 0);
}

// --- its statics ---------------------------------------------------------------

#define ADDED(command)                                                          \
    if (!command->add())                                                        \
        return 0;

static __forceinline int add_settings()
{
    ADDED(Command().set_int_text_function("Sound.Track.Play", play_track_next))
    ADDED(Command().add_int_function("Sound.Track.Stop", stop_track_at_once))
    ADDED(Command().add_int("Sound.Track.Volume", g_track_volume)->limits(0, 255))
    ADDED(Command().add_int("Sound.Track.Loop", g_track_repeats)->limits(0, 1))
    ADDED(Command().add_int("Sound.Talks", g_units_talk)->limits(0, 1))
    ADDED(Command().add_int("Sound.FX", g_unit_sounds_heard)->limits(0, 1))
    ADDED(Command().set_int_text_function("Sound.test", sound_test_command))
    ADDED(Command().add_int("Sound.AllUnitsAudible", g_unseen_units_heard)->limits(0, 1))
    ADDED(Command().set_variable("Sound.CalcAhead", g_mixed_step_bytes)->limits(0, 0x1fffffff))
    return 1;
}

extern "C" void add_sound_settings()
{
    g_sound_settings_added = add_settings();
}

// One object empty at first, and let go of at the end, by its bit
#define HELD_STATIC(start, end, object_, ends, bit, let_go)                     \
    extern "C" void end();                                                      \
    extern "C" void start()                                                     \
    {                                                                           \
        object_.object = 0;                                                     \
        atexit(end);                                                            \
    }                                                                           \
    extern "C" void end()                                                       \
    {                                                                           \
        if (!(ends & bit)) {                                                    \
            ends |= bit;                                                        \
            if (object_.object)                                                 \
                object_.object->let_go();                                       \
        }                                                                       \
    }

HELD_STATIC(construct_direct_sound, destruct_direct_sound, g_direct_sound, g_ended_sound_buffer_statics, 1,
            Release)
HELD_STATIC(construct_mixed_sound_buffer, destruct_mixed_sound_buffer, g_mixed_sound_buffer,
            g_ended_sound_buffer_statics, 2, Release)
HELD_STATIC(construct_primary_sound_buffer, destruct_primary_sound_buffer, g_primary_sound_buffer,
            g_ended_sound_buffer_statics, 4, Release)
HELD_STATIC(construct_unused_sound_object, destruct_unused_sound_object, g_unused_sound_object,
            g_ended_sound_buffer_statics, 8, Release)
HELD_STATIC(construct_rain_sound, destruct_rain_sound, g_rain_sound, g_ended_sound_buffer_statics, 0x10,
            release_reference)
HELD_STATIC(construct_wind_sound, destruct_wind_sound, g_wind_sound, g_ended_sound_buffer_statics, 0x20,
            release_reference)

extern "C" void destruct_channels();

extern "C" void construct_channels()
{
    Channel *channel = g_channels;
    for (int i = CHANNELS; i; i--, channel++) {
        channel->sample.object = 0;
        channel->buffer.object = 0;
    }
    atexit(destruct_channels);
}

extern "C" void destruct_channels()
{
    if (!(g_ended_sound_buffer_statics & 0x40)) {
        g_ended_sound_buffer_statics |= 0x40;
        Channel *channel = &g_channels[CHANNELS];
        for (int i = CHANNELS; i; i--) {
            channel--;
            if (channel->buffer.object)
                channel->buffer.object->Release();
            if (channel->sample.object)
                channel->sample.object->release_reference();
        }
    }
}

extern "C" void destruct_channels_semaphore();

extern "C" void construct_channels_semaphore()
{
    g_channels_semaphore.handle = 0;
    atexit(destruct_channels_semaphore);
}

extern "C" void destruct_channels_semaphore()
{
    if (!(g_ended_sound_statics & 1)) {
        g_ended_sound_statics |= 1;
        HANDLE semaphore = g_channels_semaphore.handle;
        if (semaphore) {
            g_channels_semaphore.handle = 0;
            CloseHandle(semaphore);
        }
    }
}

extern "C" void construct_sound_thread()
{
    g_sound_thread.handle = 0;
    g_sound_thread_id = 0;
}

extern "C" void destruct_track_file();

extern "C" void construct_track_file()
{
    g_track_file.make(g_empty_text);
    atexit(destruct_track_file);
}

extern "C" void destruct_track_file()
{
    if (!(g_ended_sound_statics & 2)) {
        g_ended_sound_statics |= 2;
        g_track_file.destroy();
    }
}

extern "C" void destruct_second_unused_sound_object();

extern "C" void construct_second_unused_sound_object()
{
    g_second_unused_sound_object = 0;
    atexit(destruct_second_unused_sound_object);
}

extern "C" void destruct_second_unused_sound_object()
{
    if (g_second_unused_sound_object)
        g_second_unused_sound_object->Release();
}

extern "C" void destruct_third_unused_sound_object();

extern "C" void construct_third_unused_sound_object()
{
    g_third_unused_sound_object = 0;
    atexit(destruct_third_unused_sound_object);
}

extern "C" void destruct_third_unused_sound_object()
{
    if (g_third_unused_sound_object)
        g_third_unused_sound_object->Release();
}

// --- the mixers ----------------------------------------------------------------

// A mixer puts the sum of all it's given, each sample times its volume, into
// g_mixed_samples. The original's are written in assembly, one for each number
// of sounds; from 33 on the same with a track. They stay in the original: the
// port has one of its own (mix_without_mmx)
#define MMX_MIXERS(X)                                                           \
    X(0, mix_0_sounds_mmx) X(1, mix_1_sound_mmx) X(2, mix_2_sounds_mmx) \
    X(3, mix_3_sounds_mmx) X(4, mix_4_sounds_mmx) X(5, mix_5_sounds_mmx) \
    X(6, mix_6_sounds_mmx) X(7, mix_7_sounds_mmx) X(8, mix_8_sounds_mmx) \
    X(9, mix_9_sounds_mmx) X(10, mix_10_sounds_mmx) X(11, mix_11_sounds_mmx) \
    X(12, mix_12_sounds_mmx) X(13, mix_13_sounds_mmx) X(14, mix_14_sounds_mmx) \
    X(15, mix_15_sounds_mmx) X(16, mix_16_sounds_mmx) X(17, mix_17_sounds_mmx) \
    X(18, mix_18_sounds_mmx) X(19, mix_19_sounds_mmx) X(20, mix_20_sounds_mmx) \
    X(21, mix_21_sounds_mmx) X(22, mix_22_sounds_mmx) X(23, mix_23_sounds_mmx) \
    X(24, mix_24_sounds_mmx) X(25, mix_25_sounds_mmx) X(26, mix_26_sounds_mmx) \
    X(27, mix_27_sounds_mmx) X(28, mix_28_sounds_mmx) X(29, mix_29_sounds_mmx) \
    X(30, mix_30_sounds_mmx) X(31, mix_31_sounds_mmx) X(32, mix_32_sounds_mmx) \
    X(33, mix_0_sounds_and_track_mmx) X(34, mix_1_sound_and_track_mmx) X(35, mix_2_sounds_and_track_mmx) \
    X(36, mix_3_sounds_and_track_mmx) X(37, mix_4_sounds_and_track_mmx) X(38, mix_5_sounds_and_track_mmx) \
    X(39, mix_6_sounds_and_track_mmx) X(40, mix_7_sounds_and_track_mmx) X(41, mix_8_sounds_and_track_mmx) \
    X(42, mix_9_sounds_and_track_mmx) X(43, mix_10_sounds_and_track_mmx) X(44, mix_11_sounds_and_track_mmx) \
    X(45, mix_12_sounds_and_track_mmx) X(46, mix_13_sounds_and_track_mmx) X(47, mix_14_sounds_and_track_mmx) \
    X(48, mix_15_sounds_and_track_mmx) X(49, mix_16_sounds_and_track_mmx) X(50, mix_17_sounds_and_track_mmx) \
    X(51, mix_18_sounds_and_track_mmx) X(52, mix_19_sounds_and_track_mmx) X(53, mix_20_sounds_and_track_mmx) \
    X(54, mix_21_sounds_and_track_mmx) X(55, mix_22_sounds_and_track_mmx) X(56, mix_23_sounds_and_track_mmx) \
    X(57, mix_24_sounds_and_track_mmx) X(58, mix_25_sounds_and_track_mmx) X(59, mix_26_sounds_and_track_mmx) \
    X(60, mix_27_sounds_and_track_mmx) X(61, mix_28_sounds_and_track_mmx) X(62, mix_29_sounds_and_track_mmx) \
    X(63, mix_30_sounds_and_track_mmx) X(64, mix_31_sounds_and_track_mmx) X(65, mix_32_sounds_and_track_mmx)

#define AMD_MIXERS(X)                                                           \
    X(0, mix_0_sounds_3dnow) X(1, mix_1_sound_3dnow) X(2, mix_2_sounds_3dnow) \
    X(3, mix_3_sounds_3dnow) X(4, mix_4_sounds_3dnow) X(5, mix_5_sounds_3dnow) \
    X(6, mix_6_sounds_3dnow) X(7, mix_7_sounds_3dnow) X(8, mix_8_sounds_3dnow) \
    X(9, mix_9_sounds_3dnow) X(10, mix_10_sounds_3dnow) X(11, mix_11_sounds_3dnow) \
    X(12, mix_12_sounds_3dnow) X(13, mix_13_sounds_3dnow) X(14, mix_14_sounds_3dnow) \
    X(15, mix_15_sounds_3dnow) X(16, mix_16_sounds_3dnow) X(17, mix_17_sounds_3dnow) \
    X(18, mix_18_sounds_3dnow) X(19, mix_19_sounds_3dnow) X(20, mix_20_sounds_3dnow) \
    X(21, mix_21_sounds_3dnow) X(22, mix_22_sounds_3dnow) X(23, mix_23_sounds_3dnow) \
    X(24, mix_24_sounds_3dnow) X(25, mix_25_sounds_3dnow) X(26, mix_26_sounds_3dnow) \
    X(27, mix_27_sounds_3dnow) X(28, mix_28_sounds_3dnow) X(29, mix_29_sounds_3dnow) \
    X(30, mix_30_sounds_3dnow) X(31, mix_31_sounds_3dnow) X(32, mix_32_sounds_3dnow) \
    X(33, mix_0_sounds_and_track_3dnow) X(34, mix_1_sound_and_track_3dnow) X(35, mix_2_sounds_and_track_3dnow) \
    X(36, mix_3_sounds_and_track_3dnow) X(37, mix_4_sounds_and_track_3dnow) X(38, mix_5_sounds_and_track_3dnow) \
    X(39, mix_6_sounds_and_track_3dnow) X(40, mix_7_sounds_and_track_3dnow) X(41, mix_8_sounds_and_track_3dnow) \
    X(42, mix_9_sounds_and_track_3dnow) X(43, mix_10_sounds_and_track_3dnow) X(44, mix_11_sounds_and_track_3dnow) \
    X(45, mix_12_sounds_and_track_3dnow) X(46, mix_13_sounds_and_track_3dnow) X(47, mix_14_sounds_and_track_3dnow) \
    X(48, mix_15_sounds_and_track_3dnow) X(49, mix_16_sounds_and_track_3dnow) X(50, mix_17_sounds_and_track_3dnow) \
    X(51, mix_18_sounds_and_track_3dnow) X(52, mix_19_sounds_and_track_3dnow) X(53, mix_20_sounds_and_track_3dnow) \
    X(54, mix_21_sounds_and_track_3dnow) X(55, mix_22_sounds_and_track_3dnow) X(56, mix_23_sounds_and_track_3dnow) \
    X(57, mix_24_sounds_and_track_3dnow) X(58, mix_25_sounds_and_track_3dnow) X(59, mix_26_sounds_and_track_3dnow) \
    X(60, mix_27_sounds_and_track_3dnow) X(61, mix_28_sounds_and_track_3dnow) X(62, mix_29_sounds_and_track_3dnow) \
    X(63, mix_30_sounds_and_track_3dnow) X(64, mix_31_sounds_and_track_3dnow) X(65, mix_32_sounds_and_track_3dnow)

#define DECLARE(index, mixer) extern "C" void mixer();
#define USE(index, mixer) g_mixers[index] = mixer;

MMX_MIXERS(DECLARE)
AMD_MIXERS(DECLARE)

// Which are used: MIXERS_PLAIN for any processor, those for MMX or for AMD's 3DNow!
enum { MIXERS_PLAIN = 0, MIXERS_MMX = 1, MIXERS_3DNOW = 2 };

extern "C" void __stdcall choose_mixers(int kind)
{
    int i;
    switch (kind) {
    case MIXERS_PLAIN:
        for (i = 0; i < 66; i++)
            g_mixers[i] = mix_without_mmx;
        break;
    case MIXERS_MMX:
        MMX_MIXERS(USE)
        break;
    case MIXERS_3DNOW:
        AMD_MIXERS(USE)
        break;
    }
}

// The plain one, for any number of sounds: the track, if there's one, and the
// sounds. Products of 16 bits by 16 are added in 32, and the high half is kept
extern "C" void mix_without_mmx()
{
    if (g_mixed_track_samples) {
        for (int i = 0; i < g_mixed_sample_count; i++) {
            int left = g_mixed_track_samples[i * 2] * (short)g_mixed_track_volume.first_half;
            int right = g_mixed_track_samples[i * 2 + 1] * (short)g_mixed_track_volume.first_half;
            for (int j = 0; j < g_mixed_sound_count; j++) {
                left += (short)g_mixed_left_volumes[j].first_half * g_mixed_sound_samples[j][i];
                right += (short)g_mixed_right_volumes[j].first_half * g_mixed_sound_samples[j][i];
            }
            g_mixed_samples[i] = left >> 16 & 0xffff | right & 0xffff0000;
        }
    } else {
        for (int i = 0; i < g_mixed_sample_count; i++) {
            int left = 0;
            int right = 0;
            for (int j = 0; j < g_mixed_sound_count; j++) {
                left += (short)g_mixed_left_volumes[j].first_half * g_mixed_sound_samples[j][i];
                right += (short)g_mixed_right_volumes[j].first_half * g_mixed_sound_samples[j][i];
            }
            g_mixed_samples[i] = left >> 16 & 0xffff | right & 0xffff0000;
        }
    }
}

// --- the channels ----------------------------------------------------------------

BufferHolder *BufferHolder::copy_construct(const BufferHolder *other)
{
    object = other->object;
    if (object)
        object->AddRef();
    return this;
}

BufferHolder *BufferHolder::assign_holder(const BufferHolder *other)
{
    *this = *other;
    return this;
}

Channel *Channel::copy_construct(const Channel *other)
{
    right_volume = other->right_volume;
    left_volume = other->left_volume;
    scaled_left_volume = other->scaled_left_volume;
    scaled_right_volume = other->scaled_right_volume;
    is_repeated = other->is_repeated;
    sample.object = other->sample.object;
    if (sample.object)
        sample.object->references++;
    sample_place = other->sample_place;
    buffer.object = other->buffer.object;
    if (buffer.object)
        buffer.object->AddRef();
    field_20 = other->field_20;
    field_24 = other->field_24;
    owner = other->owner;
    is_heard = other->is_heard;
    is_in_frame = other->is_in_frame;
    next_half = other->next_half;
    buffer_size = other->buffer_size;
    return this;
}

Channel *Channel::assign(const Channel *other)
{
    *this = *other;
    return this;
}

void Channel::destruct()
{
    if (buffer.object)
        buffer.object->Release();
    if (sample.object)
        sample.object->release_reference();
}

// A channel's place given to the last one, which no longer counts
static __forceinline void take_out(unsigned index)
{
    if (index < g_playing_channel_count - 1) {
        Channel &last = g_channels[g_playing_channel_count - 1];
        Channel kept = g_channels[index];
        g_channels[index].assign(&last);
        last.assign(&kept);
    }
    g_playing_channel_count--;
}

// The first bytes of two pieces of a buffer's, silent
static __forceinline void silence(void *piece, DWORD size)
{
    if (piece && size)
        memset(piece, 0, size);
}

// A sound played again and again for an owner. If it plays already it isn't
// started twice: its volumes are set, and are the loudest of those of all who
// play it in this frame
extern "C" int __stdcall play_repeated(int owner, Sound *sound, int left, int right)
{
    lock_channels();
    for (int i = 0; i < (int)g_playing_channel_count; i++)
        if (g_channels[i].sample.object == sound) {
            Channel &channel = g_channels[i];
            if (channel.owner == owner) {
                channel.left_volume = left;
                channel.is_in_frame = 1;
                channel.right_volume = right;
                unlock_channels();
                return 1;
            }
            if (channel.is_in_frame) {
                channel.left_volume = channel.left_volume < left ? left : channel.left_volume;
                channel.right_volume = channel.right_volume < right ? right : channel.right_volume;
            } else {
                channel.left_volume = left;
                channel.right_volume = right;
            }
            channel.is_in_frame = 1;
            unlock_channels();
            return 1;
        }
    unlock_channels();
    return play_on_channel(owner, sound, left, right, 1);
}

// Two channels' samples into two pieces of a buffer, from one or from two
// (where it's put is left past the end: it's what the buffers' Unlock gets then)
static __forceinline const short *put_mono(const short *from, short *&to, DWORD size)
{
    for (unsigned i = 0; i < size / 4; i++) {
        to[0] = *from;
        to[1] = *from++;
        to += 2;
    }
    return from;
}

static __forceinline const short *put_stereo(const short *from, short *&to, DWORD size)
{
    for (unsigned i = 0; i < size / 4; i++) {
        to[0] = from[0];
        to[1] = from[1];
        from += 2;
        to += 2;
    }
    return from;
}

// A sound played, once or again and again (again is 1): on a channel that's free,
// or in the place of one that's quieter. 1 if it is. Where the hardware mixes, the
// samples are put into a buffer of its own
extern "C" int __stdcall play_on_channel(int owner, Sound *sound, int left, int right, int again)
{
    if (!sound)
        return 0;
    lock_channels();
    int index = -1;
    if (g_playing_channel_count < g_most_playing_channels)
        index = g_playing_channel_count;
    if (index < 0) {
        for (int i = 0; i < (int)g_playing_channel_count; i++)
            if (!g_channels[i].sample.object->is_track
                && g_channels[i].right_volume + 5 < right && g_channels[i].left_volume + 5 < left)
                index = i;
    }
    if (index != -1) {
        if (!sound->is_loaded && !sound->load_file()) {
            unlock_channels();
            return 0;
        }
        Channel &channel = g_channels[index];
        channel.sample = sound;
        channel.is_in_frame = 1;
        channel.is_heard = 1;
        if (again == 1)
            channel.owner = owner;
        else
            channel.owner = OWNER_NOBODY;
        channel.left_volume = left;
        channel.sample_place = 0;
        channel.right_volume = right;
        channel.scaled_left_volume = -1;
        channel.scaled_right_volume = -1;
        channel.is_repeated = again;
        Sound *played = channel.sample.object;
        if (!played->is_loaded)
            played->load_file();
        played->playing_count++;
        channel.field_24 = 0;
        channel.field_20 = 0;
        if (g_mixes_in_hardware) {
            WAVEFORMATEX format;
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = 2;
            format.nSamplesPerSec = g_sample_rate;
            format.nAvgBytesPerSec = g_mixed_bytes_a_second;
            format.nBlockAlign = 4;
            format.wBitsPerSample = 16;
            format.cbSize = 0;
            DSBUFFERDESC wanted;
            wanted.dwSize = sizeof wanted;
            wanted.dwReserved = 0;
            wanted.dwFlags = DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
            wanted.dwBufferBytes = sound->sample_count * 4;
            wanted.lpwfxFormat = &format;
            if (sound->is_track) {
                wanted.dwBufferBytes *= 2;
                channel.buffer_size = wanted.dwBufferBytes;
            }
            if (g_direct_sound.object->CreateSoundBuffer(&wanted, channel.buffer.out(), 0))
                return 0;
            if (!channel.buffer.object)
                return 0;
            const short *from = sound->samples_from(0);
            channel.next_half = 0;
            short *first, *second;
            DWORD first_size, second_size;
            if (!sound->is_track) {
                if (channel.buffer.object->Lock(0, sound->sample_count * 4, (void **)&first,
                                                &first_size, (void **)&second, &second_size,
                                                DSBLOCK_ENTIREBUFFER)) {
                    channel.buffer.object->Stop();
                    channel.buffer.clear();
                    return 0;
                }
                from = put_mono(from, first, first_size);
                if (second && second_size)
                    put_mono(from, second, second_size);
                channel.buffer.object->Unlock(first, first_size, second, second_size);
            } else {
                if (channel.buffer.object->Lock(0, sound->sample_count * 4, (void **)&first,
                                                &first_size, (void **)&second, &second_size,
                                                0)) {
                    channel.buffer.object->Stop();
                    channel.buffer.clear();
                    return 0;
                }
                from = put_stereo(from, first, first_size);
                if (second && second_size)
                    put_stereo(from, second, second_size);
                channel.buffer.object->Unlock(first, first_size, second, second_size);
                channel.buffer.object->Play(0, 0, DSBPLAY_LOOPING);
            }
        }
        if (g_playing_channel_count < g_most_playing_channels)
            g_playing_channel_count++;
        unlock_channels();
        return 1;
    }
    unlock_channels();
    return 0;
}

// --- mixing them -------------------------------------------------------------------

static __forceinline DWORD twice(int volume)
{
    return volume << 16 | volume & 0xffff;
}

// So many samples of all that plays mixed, piece by piece: each up to where the
// next sound ends, which is the last of those still playing as the channels are
// sorted
static __forceinline void mix(DWORD *out, unsigned count)
{
    unsigned done = 0;
    g_mixed_track_samples = 0;
    qsort(g_channels, g_playing_channel_count, sizeof *g_channels,
          (int (__cdecl *)(const void *, const void *))compare_samples_left);
    for (int last = g_playing_channel_count - 1; last >= 0; last--) {
        unsigned end = g_channels[last].end();
        if ((unsigned)g_channels[last].sample_place < end) {
            unsigned piece = end - g_channels[last].sample_place;
            if (piece + done >= count)
                piece = count - done;
            int sounds = 0;
            int mixer = 0;
            for (int i = 0; i <= last; i++) {
                Channel &channel = g_channels[i];
                if (!channel.sample.object->is_track) {
                    DWORD left = twice(channel.scaled_left_volume);
                    DWORD right = twice(channel.scaled_right_volume);
                    g_mixed_left_volumes[sounds].first_half = left;
                    g_mixed_left_volumes[sounds].second_half = left;
                    g_mixed_right_volumes[sounds].first_half = right;
                    g_mixed_right_volumes[sounds].second_half = right;
                    g_mixed_sound_samples[sounds] = channel.sample.object->samples_from(channel.sample_place);
                    sounds++;
                    mixer++;
                } else {
                    g_mixed_track_samples = channel.sample.object->samples_from(channel.sample_place);
                    g_mixed_track_volume.second_half = channel.scaled_right_volume << 16
                        | channel.scaled_left_volume & 0xffff;
                    g_mixed_track_volume.first_half = channel.scaled_right_volume << 16
                        | channel.scaled_left_volume & 0xffff;
                    mixer += 33;
                }
            }
            g_mixed_samples = out;
            g_mixed_sample_count = piece;
            g_mixed_sound_count = sounds;
            g_mixers[mixer]();
            out += piece;
            done += piece;
            for (int j = 0; j < (int)g_playing_channel_count; j++) {
                Channel &channel = g_channels[j];
                channel.sample_place += piece;
                if (channel.sample_place >= (int)channel.end() && channel.is_repeated == 1) {
                    if (!channel.sample.object->loop_position(&channel.sample_place))
                        channel.is_repeated = 0;
                    if (last == j)
                        last++;
                }
            }
            if (done >= count)
                break;
            qsort(g_channels, g_playing_channel_count, sizeof *g_channels,
                  (int (__cdecl *)(const void *, const void *))compare_samples_left);
        }
    }
    g_mixed_samples = out;
    g_mixed_sound_count = 0;
    g_mixed_track_samples = 0;
    if (count - done) {
        g_mixed_sample_count = count - done;
        g_mixers[0]();
    }
}

// A size up to a whole number of 16 bytes, as the mixers write
static __forceinline unsigned whole(unsigned size)
{
    return size & 15 ? size + 15 & ~15 : size;
}

// The mixed buffer, which DirectSound plays round and round, written as far ahead
// of what's heard as it's to be: g_write_ahead_bytes and a step more
extern "C" int fill_mixed_buffer()
{
    void *first = 0;
    void *second = 0;
    DWORD first_size = 0;
    DWORD second_size = 0;
    g_last_write_position = g_write_position;
    DWORD played;
    g_mixed_sound_buffer.object->GetCurrentPosition(&played, (DWORD *)&g_write_position);
    unsigned moved = g_write_position < g_last_write_position ? g_mix_buffer_size - g_last_write_position
        + g_write_position
                                                 : g_write_position - g_last_write_position;
    unsigned size;
    if (g_next_write_position == (unsigned)-1) {
        moved = 0;
        size = whole(g_mixed_step_bytes);
        g_next_write_position = whole(g_write_ahead_bytes + g_write_position);
    } else {
        size = whole(g_mixed_step_bytes + g_write_ahead_bytes + g_write_position);
        if (size >= g_mix_buffer_size)
            size -= g_mix_buffer_size;
        size = whole(size - g_next_write_position);
        if ((int)size >= (int)g_mix_buffer_size)
            size -= g_mix_buffer_size;
        if ((int)size < 0)
            size += g_mix_buffer_size;
    }
    drop_ended_channels(moved >> 2);
    if (g_next_write_position >= g_mix_buffer_size)
        g_next_write_position -= g_mix_buffer_size;
    if (!size)
        return 1;
    if (g_mixed_sound_buffer.object->Lock(g_next_write_position, size, &first, &first_size, &second,
                                          &second_size, 0))
        return 0;
    if (first && first_size)
        mix((DWORD *)first, first_size >> 2);
    if (second && second_size)
        mix_called((DWORD *)second, second_size >> 2);
    g_mixed_sound_buffer.object->Unlock(first, first_size, second, second_size);
    g_next_write_position += size;
    if (g_next_write_position >= g_mix_buffer_size)
        g_next_write_position -= g_mix_buffer_size;
    return 1;
}

extern "C" void __stdcall mix_called(DWORD *out, unsigned count)
{
    mix(out, count);
}

// With a buffer for each sound: the track's half that's been heard read anew
extern "C" int refill_track_buffer()
{
    for (unsigned i = 0; i < g_playing_channel_count; i++)
        if (g_channels[i].sample.object->is_track) {
            if (DAT_00771888 == -1)
                DAT_00771888 = 0;
            Channel &channel = g_channels[i];
            short *first = 0;
            short *second = 0;
            DWORD first_size = 0;
            DWORD second_size = 0;
            DWORD played, written;
            channel.buffer.object->GetCurrentPosition(&played, &written);
            if (channel.next_half) {
                if (played > channel.buffer_size * 7 / 8 || played < channel.buffer_size * 5 / 8)
                    return 0;
            } else {
                if (played >= channel.buffer_size * 3 / 8 || played < channel.buffer_size / 8)
                    return 0;
            }
            int position;
            channel.sample.object->loop_position(&position);
            unsigned from = channel.next_half ? 0 : channel.buffer_size / 2;
            unsigned size = channel.sample.object->sample_count * 4;
            if (!size) {
                if (--channel.sample.object->playing_count == 0)
                    channel.sample.object->free_samples();
                channel.sample.clear();
                channel.buffer.clear();
                take_out(i);
                return 0;
            }
            const short *samples = channel.sample.object->samples_from(0);
            if (!channel.buffer.object->Lock(from, size, (void **)&first, &first_size,
                                             (void **)&second, &second_size, 0)) {
                samples = put_stereo(samples, first, first_size);
                if (second && second_size)
                    put_stereo(samples, second, second_size);
                channel.buffer.object->Unlock(first, first_size, second, second_size);
            }
            channel.next_half = !channel.next_half;
            return 1;
        }
    return 1;
}

// By how much is left of them, the most first
extern "C" int __cdecl compare_samples_left(const Channel *a, const Channel *b)
{
    if (!a->sample.object)
        return b->sample.object != 0;
    if (!b->sample.object)
        return -1;
    int left = a->sample.object->sample_count - a->sample_place
        - (a->is_repeated == 1 ? a->sample.object->loop_margin : 0);
    return b->sample.object->sample_count - b->sample_place
        - (b->is_repeated == 1 ? b->sample.object->loop_margin : 0) - left;
}

// With a buffer for each: those that have ended, or aren't heard now, let go
extern "C" void drop_silent_channels()
{
    for (unsigned i = 0; i < g_playing_channel_count; i++) {
        if (g_channels[i].scaled_left_volume != -1) {
            DWORD status = 0;
            if (!g_channels[i].buffer.object) {
                take_out(i);
                i--;
            }
            g_channels[i].buffer.object->GetStatus(&status);
            if (!(status & DSBSTATUS_PLAYING) || !g_channels[i].is_heard) {
                if (status & DSBSTATUS_PLAYING)
                    g_channels[i].buffer.object->Stop();
                g_channels[i].buffer.clear();
                take_out(i);
                i--;
            }
        }
    }
    set_volume(255);
}

// A volume or a balance as DirectSound counts them, hundredths of decibels
static __forceinline int hundredths(double share, int highest)
{
    int value = (int)(log10(share) * 2000.0f);
    return value < -10000 ? -10000 : value > highest ? highest : value;
}

// How loud each channel is now, for the mixer or its buffer: its own volume times
// this one, of 255
extern "C" void __stdcall set_volume(int volume)
{
    for (unsigned i = 0; i < g_playing_channel_count; i++) {
        Channel &channel = g_channels[i];
        int left = magnitude(channel.left_volume) * volume / 2;
        int right = magnitude(channel.right_volume) * volume / 2;
        if (channel.sample.object->is_track) {
            right = g_playing_track_volume * 32767 / 255;
            left = right;
        }
        if (channel.scaled_left_volume != left || channel.scaled_right_volume != right) {
            if (g_mixes_in_hardware) {
                int both = right + left;
                channel.buffer.object->SetVolume(
                    both == 0 ? -10000 : hundredths(both * (1.0f / 32768), 0));
                if (both > 0)
                    channel.buffer.object->SetPan(
                        right == 0 ? -10000
                        : left == 0 ? 10000 : hundredths((double)right / left, 10000));
                if (channel.scaled_left_volume == -1)
                    channel.buffer.object->Play(0, 0, channel.is_repeated == 1);
            }
            channel.scaled_left_volume = left;
            channel.scaled_right_volume = right;
        }
    }
}

// Those let go whose last samples, so many, have been heard
extern "C" void __stdcall drop_ended_channels(int played)
{
    for (unsigned i = 0; i < g_playing_channel_count; i++) {
        Channel &channel = g_channels[i];
        if (channel.end() <= (unsigned)(channel.sample_place + played)
            && (channel.is_repeated != 1 || !channel.is_heard)) {
            Sound *sound = channel.sample.object;
            if (--sound->playing_count == 0)
                sound->free_samples();
            channel.sample.clear();
            take_out(i);
            i--;
        }
    }
    set_volume(255);
}

// --- what's heard of the level ---------------------------------------------------------

static __forceinline Sound *one_of(const MessageSoundArray *sounds, int which, unsigned *volume,
                                   int lot)
{
    SoundPack *pack = sounds->elements[which].pack;
    return pack ? pack->choose_sound(volume, lot) : 0;
}

// What an object does heard, by its bits (MapObject's take_sounds): the first
// four once each, the others for as long as they're set. left and right: of 127
extern "C" void __stdcall play_object_sounds(MapObject *object, BYTE does, int left, int right)
{
    if (!g_unit_sounds_heard)
        return;
    MessageSoundArray *sounds = object->object_sounds;
    if (!sounds)
        return;
    unsigned volume = 100;
#define ONCE(bit, which)                                                        \
    if (does & bit) {                                                           \
        Sound *sound = one_of(sounds, which, &volume, 0);                       \
        play_on_channel(OWNER_NOBODY, sound, g_unit_volume * volume * left / 51200,        \
                        g_unit_volume * volume * right / 51200, 0);             \
    }
#define ALL_ALONG(bit, which)                                                   \
    if (does & bit) {                                                           \
        Sound *sound = one_of(sounds, which, &volume, 0);                       \
        play_repeated((int)object, sound, g_unit_volume * volume * left / 51200, \
                      g_unit_volume * volume * right / 51200);                  \
    }
    ONCE(1, 0)
    ONCE(2, 1)
    ONCE(4, 2)
    ONCE(8, 3)
    ALL_ALONG(0x10, 4)
    ALL_ALONG(0x20, 5)
    ALL_ALONG(0x40, 6)
    ALL_ALONG(0x80, 7)
#undef ONCE
#undef ALL_ALONG
}

// A frame's sounds: what's near where the current view looks, the rain and the
// wind. What's repeated and wasn't asked for again in this frame ends. With
// start all of those are let end, and the frame's own are put anew
extern "C" void __stdcall play_frame_sounds(int start)
{
    if (!g_has_sound)
        return;
    if (DAT_0077188c)
        DAT_0077188c = 0;
    g_sound_frame++;
    int track = 0;
    int which = 0;
    lock_channels();
    int i;
    for (i = 0; i < (int)g_playing_channel_count; i++) {
        Channel &channel = g_channels[i];
        if (start) {
            channel.owner = OWNER_NOBODY;
            if (channel.is_repeated == 1 && !channel.sample.object->is_track)
                channel.is_repeated = 0;
        }
        channel.is_in_frame = channel.owner == OWNER_NOBODY;
        if (channel.sample.object->is_track) {
            which = i;
            track = 1;
        }
    }
    if (track && g_track_to_stop) {
        if (g_playing_track_volume > 0 && !g_track_to_stop_at_once) {
            g_playing_track_volume--;
        } else {
            g_channels[which].is_in_frame = 0;
            g_channels[which].is_heard = 0;
        }
    }
    unlock_channels();
    if (g_game_state < GAME_NONE && g_view_index >= 0) {
        const RECT &edges = g_current_level->edges;
        int x = (int)g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].look_at[0];
        unsigned from_x = max(x - 20, edges.left) >> 2;
        unsigned to_x = min(x + 24, edges.right) >> 2;
        int y = (int)g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].look_at[1];
        unsigned from_y = max(y - 20, edges.top) >> 2;
        unsigned to_y = min(y + 24, edges.bottom) >> 2;
        WORD player = (WORD)g_interface->get_part()->player->player_bit;
        unsigned layer = g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer != 0;
        int clouds = 0;
        for (unsigned column = from_x; column < to_x; column++)
            for (unsigned row = from_y; row < to_y; row++) {
                int index = -1;
                while (List<ByDestructor>::next_live(g_cells[row * GRID_WIDTH + column],
                                                     index)) {
                    CActive *unit = (CActive *)((MapObject *)
                        g_cells[row * GRID_WIDTH + column]->elements[index])->visit_once(1);
                    if (unit && unit->position.z >> 13 == layer
                        && (unit->is_seen_by(player) || g_unseen_units_heard)) {
                        BYTE does = unit->take_sounds();
                        float left, right;
                        loudness_in_ears(unit->position.x * (1.0f / 256),
                                         unit->position.y * (1.0f / 256),
                                         (unit->position.z & 0x1fff) * (1.0f / 256), &left,
                                         &right);
                        if (does)
                            play_object_sounds(unit, does, (int)(left * 127.0f), (int)(right * 127.0f));
                        for (int weapon = 0; weapon < 4; weapon++) {
                            MapObject *part = unit->child(weapon);
                            if (part) {
                                does = part->take_sounds();
                                if (does)
                                    play_object_sounds(part, does, (int)(left * 127.0f),
                                                       (int)(right * 127.0f));
                            }
                        }
                    }
                }
                for (int a = 0; a < 4; a++)
                    for (int b = 0; b < 4; b++)
                        clouds += g_cell_darkness[(int)(row * 4 + b) >> 2][(int)(column * 4 + a) >> 2];
            }
        if (g_current_level->is_raining() && g_weather_volume > 0) {
            KeptFloat rain = (float)clouds / (int)((to_x * 255 * 16 - from_x * 255 * 16) * (to_y - from_y));
            if (rain > 0.0f) {
                int volume = (int)(g_weather_volume * rain);
                play_repeated(OWNER_RAIN, g_rain_sound.object, volume / 2, -(volume / 2));
            }
        }
        float wind = g_current_level->wind_strength * (float)(1.0f / 15);
        if (wind != 0.0f && g_weather_volume > 0) {
            int volume = (int)(g_weather_volume * wind);
            play_repeated(OWNER_WIND, g_wind_sound.object, volume / 2, volume / 2);
        }
    }
    lock_channels();
    for (i = 0; i < (int)g_playing_channel_count; i++)
        g_channels[i].is_heard = g_channels[i].is_in_frame;
    unlock_channels();
    if (g_mixes_in_hardware)
        drop_silent_channels();
}

// --- the tracks -------------------------------------------------------------------------

// A track to be played next, by its file's name, once the one that plays has
// faded: 0 if there's no such file
extern "C" int __stdcall play_track_next(const char *file)
{
    if (!g_has_sound)
        return 0;
    if (g_track_volume) {
        ByteText path;
        find_file_path(&path, file);
        _finddata_t found;
        long search = _findfirst((char *)path.chars(), &found);
        if (search == -1) {
            path.release();
            return 0;
        }
        _findclose(search);
        lock_channels();
        g_track_file.assign(file);
        g_track_to_stop = 1;
        g_track_to_start = 1;
        unlock_channels();
        path.release();
    }
    return 1;
}

// The format of the mixed buffer
extern "C" void __stdcall set_mixed_format(WAVEFORMATEX *format)
{
    format->wFormatTag = WAVE_FORMAT_PCM;
    format->nChannels = 2;
    format->nSamplesPerSec = g_sample_rate;
    format->nAvgBytesPerSec = g_buffer_bytes_a_second;
    format->nBlockAlign = 4;
    format->wBitsPerSample = 16;
    format->cbSize = 0;
}

// The next track started once none plays, or the one that does made quieter
extern "C" void tick_track()
{
    int playing = 0;
    int which = 0;
    for (int i = 0; i < (int)g_playing_channel_count; i++)
        if (g_channels[i].sample.object->is_track) {
            which = i;
            playing = 1;
        }
    if (playing) {
        if (!g_track_to_stop)
            return;
        if (g_playing_track_volume > 0 && !g_track_to_stop_at_once) {
            g_playing_track_volume--;
            return;
        }
        g_channels[which].is_in_frame = 0;
        g_channels[which].is_heard = 0;
        return;
    }
    g_track_plays = 0;
    g_track_to_stop = 0;
    g_track_to_stop_at_once = 0;
    if ((g_track_repeats || g_track_to_start) && *g_track_file.chars()) {
        g_track_to_start = 0;
        g_playing_track_volume = g_track_volume / 2;
        ByteText path;
        StreamedTrack *track = make_track(
            find_file_path(&path, g_track_file.chars())->chars());
        path.destroy();
        if (track) {
            g_track_plays = 1;
            unlock_channels();
            play_repeated(OWNER_NOBODY, track, 64, 64);
            lock_channels();
            ((Sound *)track)->release_reference();
        }
    }
}

// A track of a file, which is opened as it starts to play
extern "C" StreamedTrack *__stdcall make_track(const char *file)
{
    if (!g_tracks_can_play)
        return 0;
    StreamedTrack *track = (StreamedTrack *)allocate_cleared(sizeof(StreamedTrack));
    if (track) {
        track->references = 1;
        track->file_name.buffer = 0;
        track->file_name.init();
        track->samples = 0;
        track->byte_count = 0;
        track->sample_count = 0;
        track->playing_count = 0;
        track->multimedia_stream.object = 0;
        track->media_stream.object = 0;
        track->audio_stream.object = 0;
        track->stream_sample.object = 0;
        track->audio_data.object = 0;
        track->read_buffer = 0;
        set_vftable(track, &StreamedTrack::vftable);
        track->piece_size = 0;
        track->is_track = 1;
        track->loop_margin = 0;
        track->loop_start = 0;
        track->converter = 0;
    }
    track->file_name.assign(file);
    track->is_loaded = 0;
    return track;
}

short *StreamedTrack::own_samples_from(int position)
{
    return samples + position * 2;
}

// SoundSamples' destructor
static __forceinline void end_sound(Sound *sound)
{
    set_vftable(sound, &SoundSamples::vftable);
    if (sound->samples)
        deallocate(sound->samples);
    sound->file_name.destroy();
}

StreamedTrack *StreamedTrack::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    release_reader();
    if (read_buffer)
        deallocate(read_buffer);
    if (audio_data.object)
        audio_data.object->Release();
    if (stream_sample.object)
        stream_sample.object->Release();
    if (audio_stream.object)
        audio_stream.object->Release();
    if (media_stream.object)
        media_stream.object->Release();
    if (multimedia_stream.object)
        multimedia_stream.object->Release();
    end_sound(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int SoundSamples::loop_position(int *position)
{
    *position = loop_start;
    return 1;
}

short *SoundSamples::samples_from(int position)
{
    return samples + position;
}

SoundSamples *SoundSamples::deleting_destructor(unsigned flags)
{
    end_sound(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int StreamedTrack::own_load_file()
{
    if (!is_loaded)
        return is_loaded = open_with_direct_show(file_name.chars());
    return 0;
}

int StreamedTrack::own_release_reference()
{
    if (--references == 0) {
        release_reader();
        deleting_destructor(1);
        return 0;
    }
    return references;
}

void StreamedTrack::release_reader()
{
    __try {
        __try {
            if (converter) {
                acm_stream_unprepare_header(converter, &conversion, 0);
                if (converter)
                    acm_stream_close(converter, 0);
                converter = 0;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        stream_sample.assign(0);
        audio_data.assign(0);
        audio_stream.assign(0);
        media_stream.assign(0);
        multimedia_stream.assign(0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    is_loaded = 0;
}

// --- DirectSound -------------------------------------------------------------------------

extern "C" int create_direct_sound()
{
    return direct_sound_create(0, g_direct_sound.out(), 0) == 0;
}

void HandleHolder::wait(DWORD time)
{
    WaitForSingleObject(handle, time);
}

int HandleHolder::is_open()
{
    return handle != 0;
}

void HandleHolder::release_semaphore(LONG count)
{
    ReleaseSemaphore(handle, count, 0);
}

extern "C" int has_mmx()
{
    return g_has_mmx;
}

extern "C" int has_3dnow()
{
    return g_has_3dnow;
}

extern "C" HWND game_window()
{
    return g_game_window;
}

extern "C" void release_sound()
{
    g_has_sound = 0;
    g_mixed_sound_buffer.clear();
    g_primary_sound_buffer.clear();
    g_direct_sound.clear();
    g_unused_sound_object.clear();
}

// Sound started, and the thread: so many samples a second (22050 or 44100); kind
// 0 to have the hardware mix if it can, 1 us, 2 only the hardware; how many
// sounds at once the hardware plays, and how many we do. 1 if there's sound
extern "C" int __stdcall start_sound(int speed, int kind, unsigned hardware, unsigned ours)
{
    if (speed != 44100 && speed != 22050) {
        g_sample_rate = 0;
        return 0;
    }
    if (!g_has_mmx)
        ours = 8;
    g_sample_rate = speed;
    g_mixed_bytes_a_second = speed * 4;
    g_buffer_bytes_a_second = g_mixed_bytes_a_second;
    g_mix_buffer_size = (unsigned)(speed << 18) / 22050;
    g_mixed_step_bytes = (unsigned)(speed << 14) / 22050;
    g_write_ahead_bytes = (unsigned)(speed << 13) / 22050;
    g_write_position = 0;
    g_last_write_position = 0;
    g_playing_channel_count = 0;
    g_samples_in_4_seconds = (unsigned)speed * 4000 / 1000;
    g_samples_in_600_ms = (unsigned)speed * 600 / 1000;
    g_samples_in_80_ms = (unsigned)speed * 80 / 1000;
    if (direct_sound_create(0, g_direct_sound.put(), 0))
        return 0;
    g_sound_capabilities.dwSize = sizeof g_sound_capabilities;
    if (g_direct_sound.object->GetCaps(&g_sound_capabilities)) {
        g_has_sound = 0;
        g_mixed_sound_buffer.assign(0);
        g_primary_sound_buffer.assign(0);
        g_direct_sound.assign(0);
        g_unused_sound_object.assign(0);
        return 0;
    }
    if ((g_sound_capabilities.dwFlags & (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        != (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        return 0;
    g_mixes_in_hardware = 0;
    if ((g_sound_capabilities.dwFlags & (DSCAPS_SECONDARY16BIT | DSCAPS_SECONDARYMONO))
            == (DSCAPS_SECONDARY16BIT | DSCAPS_SECONDARYMONO)
        && g_sound_capabilities.dwMinSecondarySampleRate <= (DWORD)speed
        && (DWORD)speed <= g_sound_capabilities.dwMaxSecondarySampleRate
        && hardware <= g_sound_capabilities.dwFreeHwMixingStaticBuffers
        && g_sound_capabilities.dwFreeHwMixingStreamingBuffers
        && !g_sound_capabilities.dwPlayCpuOverheadSwBuffers)
        g_mixes_in_hardware = 1;
    DSBUFFERDESC wanted;
    SettingsKey settings("Sound");
    int emulated = settings.read_or("EnumerateEmulatedDrivers", 1);
    if (!emulated && g_sound_capabilities.dwFlags & DSCAPS_EMULDRIVER)
        goto failed;
    if (kind == 1)
        g_mixes_in_hardware = 0;
    else if (kind == 2 && !g_mixes_in_hardware)
        return 0;
    g_most_playing_channels = g_mixes_in_hardware ? hardware : ours;
    if (!g_direct_sound.object->SetCooperativeLevel(g_game_window, DSSCL_PRIORITY)) {
        wanted.dwFlags = DSBCAPS_PRIMARYBUFFER;
        wanted.dwBufferBytes = 0;
        wanted.dwReserved = 0;
        wanted.lpwfxFormat = 0;
        wanted.dwSize = sizeof wanted;
        if (!g_direct_sound.object->CreateSoundBuffer(&wanted, g_primary_sound_buffer.out(), 0)) {
            WAVEFORMATEX format;
            format.nAvgBytesPerSec = g_buffer_bytes_a_second;
            format.nSamplesPerSec = g_sample_rate;
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = 2;
            format.nBlockAlign = 4;
            format.wBitsPerSample = 16;
            format.cbSize = 0;
            g_primary_sound_buffer.object->SetFormat(&format);
            g_primary_sound_buffer.clear();
            g_direct_sound.clear();
            g_unused_sound_object.clear();
            g_channels_semaphore.handle = CreateSemaphoreA(0, 1, 1, 0);
            g_sound_thread.handle = (HANDLE)begin_thread(0, 0, run_sound, 0, 0, &g_sound_thread_id);
            g_sound_thread_runs = 1;
            SetThreadPriority(g_sound_thread.handle, THREAD_PRIORITY_HIGHEST);
            do {
                if (g_has_sound) {
                    g_has_sound = 1;
                    Sound *rain = load_sound("special\\rain.wav");
                    if (g_rain_sound.object)
                        g_rain_sound.object->release_reference();
                    g_rain_sound.object = rain;
                    Sound *wind = load_sound("special\\wind.wav");
                    if (g_wind_sound.object)
                        g_wind_sound.object->release_reference();
                    g_wind_sound.object = wind;
                    return 1;
                }
            } while (WaitForSingleObject(g_sound_thread.handle, 0));
            return 0;
        }
    }
failed:
    g_has_sound = 0;
    g_mixed_sound_buffer.clear();
    g_primary_sound_buffer.assign(0);
    g_direct_sound.assign(0);
    g_unused_sound_object.assign(0);
    return 0;
}

// DirectSound opened by the thread, and the buffer that's mixed into playing,
// silent yet: whether that worked
static __forceinline int start_buffers()
{
    if (!create_direct_sound()) {
        return 0;
    }
    g_sound_capabilities.dwSize = sizeof g_sound_capabilities;
    if (g_direct_sound.get()->GetCaps(&g_sound_capabilities)) {
        release_sound();
        return 0;
    }
    if ((g_sound_capabilities.dwFlags & (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        != (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        return 0;
    if (g_direct_sound.get()->SetCooperativeLevel(game_window(), DSSCL_PRIORITY)) {
        release_sound();
        return 0;
    }
    DSBUFFERDESC wanted;
    wanted.dwFlags = DSBCAPS_PRIMARYBUFFER;
    wanted.dwBufferBytes = 0;
    wanted.dwReserved = 0;
    wanted.lpwfxFormat = 0;
    wanted.dwSize = sizeof wanted;
    if (g_direct_sound.get()->CreateSoundBuffer(&wanted, g_primary_sound_buffer.put(), 0))
        release_sound();
    WAVEFORMATEX format;
    set_mixed_format(&format);
    g_primary_sound_buffer.get()->SetFormat(&format);
    if (g_mixes_in_hardware)
        return 1;
    set_mixed_format(&format);
    wanted.dwSize = sizeof wanted;
    wanted.dwReserved = 0;
    wanted.lpwfxFormat = &format;
    wanted.dwFlags = DSBCAPS_GETCURRENTPOSITION2;
    wanted.dwBufferBytes = g_mix_buffer_size;
    if (g_direct_sound.get()->CreateSoundBuffer(&wanted, g_mixed_sound_buffer.put(), 0)) {
        release_sound();
        return 0;
    }
    void *first, *second;
    DWORD first_size, second_size;
    if (g_mixed_sound_buffer.get()->Lock(0, g_mix_buffer_size, &first, &first_size, &second,
                                         &second_size, 0)) {
        release_sound();
        return 0;
    }
    silence(first, first_size);
    silence(second, second_size);
    g_mixed_sound_buffer.get()->Unlock(first, first_size, second, second_size);
    if (g_mixed_sound_buffer.get()->Play(0, 0, DSBPLAY_LOOPING)) {
        release_sound();
        return 0;
    }
    return 1;
}

// The thread: DirectSound opened, the mixers chosen by the settings and the
// processor, then all that plays kept going until the game ends it
extern "C" unsigned __stdcall run_sound(void *)
{
    CoInitialize(0);
    __try {
        SettingsKey settings("Sound");
        // MixerType: 0 or 3 the best there are, 2 those for MMX, 1 the plain one
        switch (settings.read_or("MixerType", 0)) {
        case 0:
        case 3:
            if (has_3dnow()) {
                choose_mixers(MIXERS_3DNOW);
                break;
            }
        case 2:
            if (has_mmx()) {
                choose_mixers(MIXERS_MMX);
                break;
            }
        case 1:
            choose_mixers(MIXERS_PLAIN);
            break;
        }
        if (!start_buffers())
            return 0;
        g_has_sound = 1;
        while (g_sound_thread_runs) {
            g_channels_semaphore.wait(INFINITE);
            tick_track();
            if (g_mixes_in_hardware)
                refill_track_buffer();
            else
                fill_mixed_buffer();
            g_channels_semaphore.release_semaphore(1);
            Sleep(5);
        }
        g_channels_semaphore.wait(INFINITE);
        if (g_mixes_in_hardware) {
            for (int i = 0; i < CHANNELS; i++) {
                if (g_channels[i].buffer.holds_other_than(0)) {
                    __try {
                        g_channels[i].buffer.get()->Stop();
                        for (int tries = 0; tries < 1000; tries++) {
                            DWORD status;
                            g_channels[i].buffer.get()->GetStatus(&status);
                            if (status != DSBSTATUS_PLAYING)
                                break;
                            Sleep(1);
                        }
                    } __except (EXCEPTION_EXECUTE_HANDLER) {
                        g_channels[i].buffer.object = 0;
                    }
                    g_channels[i].buffer.assign(0);
                }
                g_channels[i].sample.clear();
            }
        }
        g_channels_semaphore.release_semaphore(1);
        release_sound();
        g_has_sound = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ReleaseSemaphore(g_channels_semaphore.handle, 1, 0);
        g_has_sound = 0;
    }
    CoUninitialize();
    return 1;
}

// The thread ended, and all the sounds let go of
extern "C" void shut_down_sound()
{
    __try {
        g_sound_thread_runs = 0;
        if (g_sound_thread.is_open())
            g_sound_thread.wait(INFINITE);
        __try {
            for (int i = 0; i < CHANNELS; i++)
                g_channels[i].sample.clear();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        g_rain_sound.clear();
        g_wind_sound.clear();
        release_sound();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

// --- what the rest of the game calls ---------------------------------------------------------

// What a unit says (lot: which of the pack's three lots), and what a part does
extern "C" int __stdcall say_unit_message(int, MessageSoundArray *voice, int message, int lot)
{
    if (!g_has_sound)
        return 0;
    if (!g_units_talk || !g_speech_volume)
        return 1;
    unsigned volume;
    Sound *sound = one_of(voice, message, &volume, lot);
    volume = g_speech_volume * volume / 200;
    return play_on_channel(OWNER_NOBODY, sound, volume, volume, 0);
}

extern "C" int __stdcall say_part_message(MessageSoundArray *voice, int message)
{
    if (!g_has_sound)
        return 0;
    if (!g_units_talk || !g_effects_volume)
        return 1;
    unsigned volume;
    Sound *sound = one_of(voice, message, &volume, 0);
    volume = g_effects_volume * volume / 200;
    return play_on_channel(OWNER_NOBODY, sound, volume, volume, 0);
}

// A file played again and again, for a test
extern "C" int __stdcall sound_test_command(const char *name)
{
    if (!g_has_sound)
        return 0;
    Sound *sound = load_sound(name);
    sound->loop_margin = 110248;
    sound->loop_start = 110248;
    int played = play_on_channel(OWNER_NOBODY, sound, 127, 127, 1);
    sound->release_reference();
    return played;
}

// The track ended at once
extern "C" int __stdcall stop_track_at_once()
{
    g_track_to_stop = 1;
    g_track_to_stop_at_once = 1;
    g_track_to_start = 0;
    return 1;
}

// A sound of the interface's
extern "C" int __stdcall play_sound(Sound *sound)
{
    if (!g_has_sound)
        return 0;
    return play_on_channel(OWNER_NOBODY, sound, g_interface_volume / 2, g_interface_volume / 2, 0);
}

// The volumes the player has set
enum {
    VOLUME_TRACK = 0,
    VOLUME_UNITS = 1,
    VOLUME_SPEECH = 2,
    VOLUME_EFFECTS = 3,
    VOLUME_INTERFACE = 4,
    VOLUME_WEATHER = 5
};

// A sound played once, as loud as those of a kind are (VOLUME_*)
extern "C" void __stdcall play_sound_of_kind(Sound *sound, int kind)
{
    int volume = 0;
    switch (kind) {
    case VOLUME_TRACK:
        volume = g_track_volume / 2;
        break;
    case VOLUME_UNITS:
        volume = g_unit_volume / 2;
        break;
    case VOLUME_SPEECH:
        volume = g_speech_volume / 2;
        break;
    case VOLUME_EFFECTS:
        volume = g_effects_volume / 2;
        break;
    case VOLUME_INTERFACE:
        volume = g_interface_volume / 2;
        break;
    case VOLUME_WEATHER:
        volume = g_weather_volume / 2;
        break;
    }
    play_on_channel(OWNER_NOBODY, sound, volume, volume, 0);
}
