// The sounds played: up to 32 at once, each a channel (DAT_00a3d9b0), mixed
// by our own code into one buffer of DirectSound's or, where the hardware
// can, each in a buffer of its own. A thread of its own (0x674a20) does it
// every 5 ms; a semaphore keeps it and the game off each other's channels.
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
#include "sound.h"
#include "string.h"
#include "game.h"
#include "state.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"

// The libraries' functions, by the jumps the original has to them
extern "C" HRESULT WINAPI FUN_0071e286(LPGUID, LPDIRECTSOUND *made, LPUNKNOWN);  // DirectSoundCreate
extern "C" MMRESULT WINAPI FUN_0071e29e(HACMSTREAM stream, DWORD);  // acmStreamClose
extern "C" MMRESULT WINAPI FUN_0071e2a4(HACMSTREAM stream, LPACMSTREAMHEADER header,
                                        DWORD);     // acmStreamUnprepareHeader

// --- what holds one ------------------------------------------------------------

// DirectX' counted objects held. Out of line in the original where its
// compiler doesn't inline them: in a function that catches exceptions
template <class T>
struct ComHolder {
    __forceinline ComHolder() : field_0(0) {}
    __forceinline ~ComHolder()
    {
        if (field_0)
            field_0->Release();
    }
    // Another's object held in the place of its own
    __forceinline ComHolder &operator=(const ComHolder &other)
    {
        T *held = other.field_0;
        T *old = field_0;
        field_0 = held;
        if (held)
            held->AddRef();
        if (old)
            old->Release();
        return *this;
    }
    __forceinline void clear()
    {
        if (field_0)
            field_0->Release();
        field_0 = 0;
    }
    __forceinline T **out()
    {
        clear();
        return &field_0;
    }

    T *FUN_004a5110();                  // the object
    T **FUN_00679150();                 // where one is put, the old one let go of
    int FUN_005375f0(T *object);        // whether it holds another than this one
    ComHolder *FUN_00671010(T *object); // another

    T *field_0;
};

struct BufferHolder : public ComHolder<IDirectSoundBuffer> {
    __forceinline BufferHolder() {}
    BufferHolder(const BufferHolder &other) { FUN_006757f0(&other); }

    BufferHolder *FUN_006757f0(const BufferHolder *other);  // the copy constructor
    BufferHolder *FUN_00675810(const BufferHolder *other);  // operator =
};

struct SoundHolder {
    __forceinline ~SoundHolder()
    {
        if (field_0)
            field_0->FUN_00676180();
    }
    __forceinline SoundHolder(const SoundHolder &other) : field_0(other.field_0)
    {
        if (field_0)
            field_0->field_4++;
    }
    __forceinline SoundHolder() : field_0(0) {}
    __forceinline SoundHolder &operator=(const SoundHolder &other) { return *this = other.field_0; }
    __forceinline SoundHolder &operator=(Sound *sound)
    {
        Sound *old = field_0;
        field_0 = sound;
        if (sound)
            sound->field_4++;
        if (old)
            old->FUN_00676180();
        return *this;
    }
    __forceinline void clear()
    {
        if (field_0)
            field_0->FUN_00676180();
        field_0 = 0;
    }

    Sound *field_0;
};

// A handle of Windows'
struct HandleHolder {
    void LS_00687440(DWORD time);       // waited for
    int LS_00687460();                  // whether it's there
    void LS_00689de0(LONG count);       // released (a semaphore)

    HANDLE field_0;
};

// A sound playing (0x3c bytes)
struct Channel {
    __forceinline Channel() {}
    Channel *FUN_006756d0(const Channel *other);    // the copy constructor
    Channel *FUN_00675750(const Channel *other);    // operator =
    void FUN_00673950();                // the destructor

    // Where it's done, or goes on from its start
    __forceinline unsigned end() const
    {
        return field_14.field_0->field_10 - (field_10 == 1 ? field_14.field_0->field_18 : 0);
    }

    int field_0;                        // how loud on the right, of 127
    int field_4;                        // and on the left
    int field_8;                        // the same as the mixer has them, of 32767; -1 at
    int field_c;                        // first: the left, the right
    int field_10;                       // 1: played again and again
    SoundHolder field_14;
    int field_18;                       // the sample it's at
    BufferHolder field_1c;       // its own buffer, in the hardware
    int field_20;
    int field_24;
    int field_28;                       // whose it is: 1 the rain's, 2 the wind's, 0 nobody's
    int field_2c;                       // whether it's still heard
    int field_30;                       // and is in this frame
    int field_34;                       // which half of a track's buffer is next
    unsigned field_38;                  // the bytes of a track's buffer
};

const int CHANNELS = 32;

// A track (0xb0 bytes; vtable 0x73cbc0): a sound read as it's played
class __declspec(novtable) Class_0073cbc0 : public Class_0073cbd4 {
public:
    static const Vftable vftable;

    Class_0073cbc0 *FUN_00670e20(unsigned flags);   // slot 0: the deleting destructor
    int FUN_00670f60();                 // slot 1: its file opened
    int FUN_006709d0(int *position);    // slot 2: the next piece read
    short *FUN_00670e10(int position);  // slot 3: the samples from there on
    int FUN_00670f80();                 // slot 4: a reference given up

    int FUN_0066f990(const char *file); // its file opened by DirectShow: 1 if it was
    void FUN_00670bd0();                // all it reads with let go of

    ComHolder<IUnknown> field_2c;       // what DirectShow reads it with
    ComHolder<IUnknown> field_30;
    ComHolder<IUnknown> field_34;
    ComHolder<IUnknown> field_38;
    ComHolder<IUnknown> field_3c;
    BYTE unknown_40[0xc];
    int field_4c;                       // the bytes of a piece
    void *field_50;                     // where one is read to
    int field_54;                       // whether it's converted
    HACMSTREAM field_58;                // what converts it
    ACMSTREAMHEADER field_5c;
};

// The volumes of a channel, twice over for the mixers
struct Volume {
    DWORD field_0;
    DWORD field_4;
};

extern "C" int DAT_00a3d664;            // the mixers': how many samples,
extern "C" DWORD *DAT_00a3d668;         // where to: left the low word, right the high,
extern "C" int DAT_00a3d66c;            // how many sounds,
extern "C" Volume DAT_00a3d670;         // a track's volumes, the low word the left
extern "C" const short *DAT_00a3d678;   // and its samples, or 0,
extern "C" const short *DAT_00a3d67c[CHANNELS];     // the sounds' samples,
extern "C" Volume DAT_00a3d700[CHANNELS];   // and their volumes, right
extern "C" Volume DAT_00a3d800[CHANNELS];   // and left

// The mixers: by how many sounds, 33 more with a track
extern "C" void (__cdecl *DAT_00a3d558[66])();

extern "C" LPUNKNOWN DAT_00a3d550;
extern "C" LPUNKNOWN DAT_00a3d554;
extern "C" Type_006fe590 DAT_00a3d660;  // the track's file
extern "C" HandleHolder DAT_00a3d908;   // the thread
extern "C" unsigned DAT_00a3d90c;       // its id
extern "C" BYTE DAT_00a3d910;           // the ends that have been, below
extern "C" HandleHolder DAT_00a3d914;   // the semaphore over the channels
extern "C" unsigned DAT_00a3d918;
extern "C" unsigned DAT_00a3d91c;
extern "C" unsigned DAT_00a3d920;
extern "C" int DAT_00a3d924;            // bytes a second
extern "C" int DAT_00a3d928;            // whether each sound has a buffer in the hardware
extern "C" DSCAPS DAT_00a3d930;
extern "C" unsigned DAT_00a3d990;       // the mixed buffer's bytes
extern "C" unsigned DAT_00a3d994;       // how far ahead of what's heard it's written
extern "C" int DAT_00a3d998;            // bytes a second
extern "C" unsigned DAT_00a3d99c;       // where the buffer may be written from,
extern "C" unsigned DAT_00a3d9a0;       // and the last time
extern "C" unsigned DAT_00a3d9a4;       // how many channels play
extern "C" unsigned DAT_00a3d9a8;       // and how many may
extern "C" Channel DAT_00a3d9b0[CHANNELS];
extern "C" ComHolder<IDirectSoundBuffer> DAT_00a3e13c;  // the primary buffer
extern "C" ComHolder<IDirectSoundBuffer> DAT_00a3e140;  // the one mixed into
extern "C" SoundHolder DAT_00a3e130;    // the wind
extern "C" SoundHolder DAT_00a3e134;    // the rain
extern "C" ComHolder<IUnknown> DAT_00a3e138;
extern "C" BYTE DAT_00a3e144;           // the ends that have been, below
extern "C" ComHolder<IDirectSound> DAT_00a3e148;
extern "C" unsigned DAT_00a3e14c;       // how much is mixed at a time, in bytes
extern "C" int DAT_00a3e150;            // the console has its variables
extern "C" int DAT_00a3e154;            // the frames
extern "C" int DAT_00a3e15c;            // whether there's sound
extern "C" int DAT_00a3e160;            // the track is played again when it ends
extern "C" int DAT_00a3e164;            // a track is to start
extern "C" int DAT_00a3e168;            // the one playing is to stop,
extern "C" int DAT_00a3e16c;            // at once
extern "C" int DAT_00a3e170;            // one plays
extern "C" int DAT_00a3e174;            // units are heard that aren't seen
extern "C" int LSDAT_00a60740;          // the thread is to go on
extern "C" int DAT_0075266c;            // whether tracks can be played
extern "C" int DAT_00752670;            // whether units talk
extern "C" int DAT_00752674;            // whether the units' sounds are heard
extern "C" int DAT_00752678;            // how loud, of 255: tracks,
extern "C" int DAT_0075267c;            // the one playing, as it fades,
extern "C" int DAT_00752680;            // the units' sounds,
extern "C" int DAT_00752684;            // what they say,
extern "C" int DAT_00752688;            // what the parts do,
extern "C" int DAT_0075268c;            // the interface
extern "C" int DAT_00752690;            // and the weather
extern "C" unsigned DAT_00752694;       // where the buffer is written next, or -1
extern "C" int DAT_00752698;
extern "C" int DAT_0075269c;
extern "C" int DAT_00a66d94;            // whether the processor has SSE,
extern "C" int DAT_00a66d98;            // MMX
extern "C" HWND DAT_00759f34;           // the game's window
extern "C" const char DAT_00759e7c[];   // the empty text
extern "C" int DAT_00745420;            // the game's state: 4 and up, no level is shown
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];   // the clouds: how thick it falls

// The C runtime's _beginthreadex
extern "C" unsigned long __cdecl FUN_0071e60a(void *, unsigned, unsigned (__stdcall *start)(void *),
                                              void *argument, unsigned, unsigned *id);
extern "C" void FUN_006729b0();
extern "C" int FUN_00672b00();
extern "C" void __stdcall FUN_00672fb0(DWORD *out, unsigned count);
extern "C" int FUN_006732b0();
extern "C" int __cdecl FUN_006735b0(const Channel *a, const Channel *b);
extern "C" void FUN_00673630();
extern "C" void __stdcall FUN_00673970(int volume);
extern "C" void __stdcall FUN_00673bd0(int played);
extern "C" int __stdcall FUN_00672580(int owner, Sound *sound, int left, int right, int again);
extern "C" int __stdcall FUN_006724d0(int owner, Sound *sound, int left, int right);
extern "C" int __stdcall FUN_00674740(const char *file);
extern "C" void __stdcall FUN_00674880(WAVEFORMATEX *format);
extern "C" void FUN_006748c0();
extern "C" unsigned __stdcall FUN_00674a20(void *);
extern "C" int __stdcall FUN_00675630(const char *name);
extern "C" int __stdcall FUN_00675680();
extern "C" Class_0073cbc0 *__stdcall FUN_00670d10(const char *file);
extern "C" void __stdcall FUN_005fb6c0(float x, float y, float z, float *left, float *right);
extern "C" int LS_00686da0();
extern "C" void LS_00687470();
extern "C" int LS_00689dc0();
extern "C" int LS_00689dd0();
extern "C" HWND LS_00689e00();

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

static __forceinline void lock_channels()
{
    WaitForSingleObject(DAT_00a3d914.field_0, INFINITE);
}

static __forceinline void unlock_channels()
{
    ReleaseSemaphore(DAT_00a3d914.field_0, 1, 0);
}

// --- its statics ---------------------------------------------------------------

#define ADDED(command)                                                          \
    if (!command->FUN_006f1480())                                               \
        return 0;

static __forceinline int add_settings()
{
    ADDED(Command().FUN_006f1080("Sound.Track.Play", FUN_00674740))
    ADDED(Command().FUN_006f0d00("Sound.Track.Stop", FUN_00675680))
    ADDED(Command().FUN_006f0090("Sound.Track.Volume", DAT_00752678)->FUN_006f1410(0, 255))
    ADDED(Command().FUN_006f0090("Sound.Track.Loop", DAT_00a3e160)->FUN_006f1410(0, 1))
    ADDED(Command().FUN_006f0090("Sound.Talks", DAT_00752670)->FUN_006f1410(0, 1))
    ADDED(Command().FUN_006f0090("Sound.FX", DAT_00752674)->FUN_006f1410(0, 1))
    ADDED(Command().FUN_006f1080("Sound.test", FUN_00675630))
    ADDED(Command().FUN_006f0090("Sound.AllUnitsAudible", DAT_00a3e174)->FUN_006f1410(0, 1))
    ADDED(Command().FUN_006f0260("Sound.CalcAhead", DAT_00a3e14c)->FUN_006f1410(0, 0x1fffffff))
    return 1;
}

extern "C" void FUN_00671040()
{
    DAT_00a3e150 = add_settings();
}

// One object empty at first, and let go of at the end, by its bit
#define HELD_STATIC(start, end, object, ends, bit, let_go)                      \
    extern "C" void end();                                                      \
    extern "C" void start()                                                     \
    {                                                                           \
        object.field_0 = 0;                                                     \
        atexit(end);                                                            \
    }                                                                           \
    extern "C" void end()                                                       \
    {                                                                           \
        if (!(ends & bit)) {                                                    \
            ends |= bit;                                                        \
            if (object.field_0)                                                 \
                object.field_0->let_go();                                       \
        }                                                                       \
    }

HELD_STATIC(FUN_00671310, FUN_00671330, DAT_00a3e148, DAT_00a3e144, 1, Release)
HELD_STATIC(FUN_00671360, FUN_00671380, DAT_00a3e140, DAT_00a3e144, 2, Release)
HELD_STATIC(FUN_006713b0, FUN_006713d0, DAT_00a3e13c, DAT_00a3e144, 4, Release)
HELD_STATIC(FUN_00671400, FUN_00671420, DAT_00a3e138, DAT_00a3e144, 8, Release)
HELD_STATIC(FUN_00671450, FUN_00671470, DAT_00a3e134, DAT_00a3e144, 0x10, FUN_00676180)
HELD_STATIC(FUN_006714a0, FUN_006714c0, DAT_00a3e130, DAT_00a3e144, 0x20, FUN_00676180)

extern "C" void FUN_00671520();

extern "C" void FUN_006714f0()
{
    Channel *channel = DAT_00a3d9b0;
    for (int i = CHANNELS; i; i--, channel++) {
        channel->field_14.field_0 = 0;
        channel->field_1c.field_0 = 0;
    }
    atexit(FUN_00671520);
}

extern "C" void FUN_00671520()
{
    if (!(DAT_00a3e144 & 0x40)) {
        DAT_00a3e144 |= 0x40;
        Channel *channel = &DAT_00a3d9b0[CHANNELS];
        for (int i = CHANNELS; i; i--) {
            channel--;
            if (channel->field_1c.field_0)
                channel->field_1c.field_0->Release();
            if (channel->field_14.field_0)
                channel->field_14.field_0->FUN_00676180();
        }
    }
}

extern "C" void LS_00686740();

extern "C" void FUN_00671570()
{
    DAT_00a3d914.field_0 = 0;
    atexit(LS_00686740);
}

extern "C" void LS_00686740()
{
    if (!(DAT_00a3d910 & 1)) {
        DAT_00a3d910 |= 1;
        HANDLE semaphore = DAT_00a3d914.field_0;
        if (semaphore) {
            DAT_00a3d914.field_0 = 0;
            CloseHandle(semaphore);
        }
    }
}

extern "C" void FUN_006715d0()
{
    DAT_00a3d908.field_0 = 0;
    DAT_00a3d90c = 0;
}

extern "C" void FUN_00671640();

extern "C" void FUN_006715e0()
{
    DAT_00a3d660.make(DAT_00759e7c);
    atexit(FUN_00671640);
}

extern "C" void FUN_00671640()
{
    if (!(DAT_00a3d910 & 2)) {
        DAT_00a3d910 |= 2;
        DAT_00a3d660.destroy();
    }
}

extern "C" void FUN_00671c10();

extern "C" void FUN_00671bf0()
{
    DAT_00a3d554 = 0;
    atexit(FUN_00671c10);
}

extern "C" void FUN_00671c10()
{
    if (DAT_00a3d554)
        DAT_00a3d554->Release();
}

extern "C" void FUN_00671c40();

extern "C" void FUN_00671c20()
{
    DAT_00a3d550 = 0;
    atexit(FUN_00671c40);
}

extern "C" void FUN_00671c40()
{
    if (DAT_00a3d550)
        DAT_00a3d550->Release();
}

// --- the mixers ----------------------------------------------------------------

// The original's own, written in assembly (0x706bd0 on, 0x711aa9 on)
#define MMX_MIXERS(X)                                                           \
    X(0, FUN_00706bd0) X(1, FUN_00706c24) X(2, FUN_00706c9c) \
    X(3, FUN_00706d38) X(4, FUN_00706dfc) X(5, FUN_00706ee4) \
    X(6, FUN_00706ff0) X(7, FUN_00707120) X(8, FUN_00707274) \
    X(9, FUN_007073ec) X(10, FUN_00707588) X(11, FUN_00707748) \
    X(12, FUN_0070792c) X(13, FUN_00707b34) X(14, FUN_00707d60) \
    X(15, FUN_00707fb0) X(16, FUN_00708224) X(17, FUN_007084bc) \
    X(18, FUN_00708778) X(19, FUN_00708a58) X(20, FUN_00708d5c) \
    X(21, FUN_00709084) X(22, FUN_007093d0) X(23, FUN_00709740) \
    X(24, FUN_00709ad4) X(25, FUN_00709e8c) X(26, FUN_0070a268) \
    X(27, FUN_0070a668) X(28, FUN_0070aa8c) X(29, FUN_0070aed4) \
    X(30, FUN_0070b340) X(31, FUN_0070b7d0) X(32, FUN_0070bc84) \
    X(33, FUN_0070c15c) X(34, FUN_0070c1cd) X(35, FUN_0070c262) \
    X(36, FUN_0070c31f) X(37, FUN_0070c400) X(38, FUN_0070c505) \
    X(39, FUN_0070c62e) X(40, FUN_0070c77b) X(41, FUN_0070c8ec) \
    X(42, FUN_0070ca81) X(43, FUN_0070cc3a) X(44, FUN_0070ce17) \
    X(45, FUN_0070d018) X(46, FUN_0070d23d) X(47, FUN_0070d486) \
    X(48, FUN_0070d6f3) X(49, FUN_0070d984) X(50, FUN_0070dc39) \
    X(51, FUN_0070df12) X(52, FUN_0070e20f) X(53, FUN_0070e530) \
    X(54, FUN_0070e875) X(55, FUN_0070ebde) X(56, FUN_0070ef6b) \
    X(57, FUN_0070f31c) X(58, FUN_0070f6f1) X(59, FUN_0070faea) \
    X(60, FUN_0070ff07) X(61, FUN_00710348) X(62, FUN_007107ad) \
    X(63, FUN_00710c36) X(64, FUN_007110e3) X(65, FUN_007115b4)

#define SSE_MIXERS(X)                                                           \
    X(0, FUN_00711aa9) X(1, FUN_00711afd) X(2, FUN_00711b77) \
    X(3, FUN_00711c17) X(4, FUN_00711ce1) X(5, FUN_00711dd1) \
    X(6, FUN_00711ee7) X(7, FUN_00712023) X(8, FUN_00712185) \
    X(9, FUN_0071230d) X(10, FUN_007124bb) X(11, FUN_0071268f) \
    X(12, FUN_00712889) X(13, FUN_00712aa9) X(14, FUN_00712cef) \
    X(15, FUN_00712f5b) X(16, FUN_007131ed) X(17, FUN_007134a5) \
    X(18, FUN_00713783) X(19, FUN_00713a87) X(20, FUN_00713db1) \
    X(21, FUN_00714101) X(22, FUN_00714477) X(23, FUN_00714813) \
    X(24, FUN_00714bd5) X(25, FUN_00714fbd) X(26, FUN_007153cb) \
    X(27, FUN_007157ff) X(28, FUN_00715c59) X(29, FUN_007160d9) \
    X(30, FUN_0071657f) X(31, FUN_00716a4b) X(32, FUN_00716f3d) \
    X(33, FUN_00717455) X(34, FUN_007174c8) X(35, FUN_00717561) \
    X(36, FUN_00717624) X(37, FUN_0071770d) X(38, FUN_0071781c) \
    X(39, FUN_00717951) X(40, FUN_00717aac) X(41, FUN_00717c2d) \
    X(42, FUN_00717dd4) X(43, FUN_00717fa1) X(44, FUN_00718194) \
    X(45, FUN_007183ad) X(46, FUN_007185ec) X(47, FUN_00718851) \
    X(48, FUN_00718adc) X(49, FUN_00718d8d) X(50, FUN_00719064) \
    X(51, FUN_00719361) X(52, FUN_00719684) X(53, FUN_007199cd) \
    X(54, FUN_00719d3c) X(55, FUN_0071a0d1) X(56, FUN_0071a48c) \
    X(57, FUN_0071a86d) X(58, FUN_0071ac74) X(59, FUN_0071b0a1) \
    X(60, FUN_0071b4f4) X(61, FUN_0071b96d) X(62, FUN_0071be0c) \
    X(63, FUN_0071c2d1) X(64, FUN_0071c7bc) X(65, FUN_0071cccd)

#define DECLARE(index, mixer) extern "C" void mixer();
#define USE(index, mixer) DAT_00a3d558[index] = mixer;

MMX_MIXERS(DECLARE)
SSE_MIXERS(DECLARE)

// Which are used: 0 our own, 1 those for MMX, 2 those for SSE
extern "C" void __stdcall FUN_00671680(int kind)
{
    int i;
    switch (kind) {
    case 0:
        for (i = 0; i < 66; i++)
            DAT_00a3d558[i] = FUN_006729b0;
        break;
    case 1:
        MMX_MIXERS(USE)
        break;
    case 2:
        SSE_MIXERS(USE)
        break;
    }
}

// Our own: the track, if there's one, and the sounds
extern "C" void FUN_006729b0()
{
    if (DAT_00a3d678) {
        for (int i = 0; i < DAT_00a3d664; i++) {
            int left = DAT_00a3d678[i * 2] * (short)DAT_00a3d670.field_0;
            int right = DAT_00a3d678[i * 2 + 1] * (short)DAT_00a3d670.field_0;
            for (int j = 0; j < DAT_00a3d66c; j++) {
                left += (short)DAT_00a3d800[j].field_0 * DAT_00a3d67c[j][i];
                right += (short)DAT_00a3d700[j].field_0 * DAT_00a3d67c[j][i];
            }
            DAT_00a3d668[i] = left >> 16 & 0xffff | right & 0xffff0000;
        }
    } else {
        for (int i = 0; i < DAT_00a3d664; i++) {
            int left = 0;
            int right = 0;
            for (int j = 0; j < DAT_00a3d66c; j++) {
                left += (short)DAT_00a3d800[j].field_0 * DAT_00a3d67c[j][i];
                right += (short)DAT_00a3d700[j].field_0 * DAT_00a3d67c[j][i];
            }
            DAT_00a3d668[i] = left >> 16 & 0xffff | right & 0xffff0000;
        }
    }
}

// --- the channels ----------------------------------------------------------------

BufferHolder *BufferHolder::FUN_006757f0(const BufferHolder *other)
{
    field_0 = other->field_0;
    if (field_0)
        field_0->AddRef();
    return this;
}

BufferHolder *BufferHolder::FUN_00675810(const BufferHolder *other)
{
    *this = *other;
    return this;
}

Channel *Channel::FUN_006756d0(const Channel *other)
{
    field_0 = other->field_0;
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c = other->field_c;
    field_10 = other->field_10;
    field_14.field_0 = other->field_14.field_0;
    if (field_14.field_0)
        field_14.field_0->field_4++;
    field_18 = other->field_18;
    field_1c.field_0 = other->field_1c.field_0;
    if (field_1c.field_0)
        field_1c.field_0->AddRef();
    field_20 = other->field_20;
    field_24 = other->field_24;
    field_28 = other->field_28;
    field_2c = other->field_2c;
    field_30 = other->field_30;
    field_34 = other->field_34;
    field_38 = other->field_38;
    return this;
}

Channel *Channel::FUN_00675750(const Channel *other)
{
    *this = *other;
    return this;
}

void Channel::FUN_00673950()
{
    if (field_1c.field_0)
        field_1c.field_0->Release();
    if (field_14.field_0)
        field_14.field_0->FUN_00676180();
}

// A channel's place given to the last one, which no longer counts
static __forceinline void take_out(unsigned index)
{
    if (index < DAT_00a3d9a4 - 1) {
        Channel kept = DAT_00a3d9b0[index];
        Channel &last = DAT_00a3d9b0[DAT_00a3d9a4 - 1];
        DAT_00a3d9b0[index].FUN_00675750(&last);
        last.FUN_00675750(&kept);
    }
    DAT_00a3d9a4--;
}

// The first bytes of two pieces of a buffer's, silent
static __forceinline void silence(void *piece, DWORD size)
{
    if (piece && size)
        memset(piece, 0, size);
}

// A sound played, again and again or once, on the side; if it plays already
// for this owner or another, only how loud
extern "C" int __stdcall FUN_006724d0(int owner, Sound *sound, int left, int right)
{
    lock_channels();
    for (int i = 0; i < (int)DAT_00a3d9a4; i++)
        if (DAT_00a3d9b0[i].field_14.field_0 == sound) {
            Channel &channel = DAT_00a3d9b0[i];
            if (channel.field_28 == owner) {
                channel.field_4 = left;
                channel.field_30 = 1;
                channel.field_0 = right;
                unlock_channels();
                return 1;
            }
            if (channel.field_30) {
                channel.field_4 = channel.field_4 < left ? left : channel.field_4;
                channel.field_0 = channel.field_0 < right ? right : channel.field_0;
            } else {
                channel.field_4 = left;
                channel.field_0 = right;
            }
            channel.field_30 = 1;
            unlock_channels();
            return 1;
        }
    unlock_channels();
    return FUN_00672580(owner, sound, left, right, 1);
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

// A sound played: on a channel that's free, or in the place of one that's
// quieter. 1 if it is
extern "C" int __stdcall FUN_00672580(int owner, Sound *sound, int left, int right, int again)
{
    if (!sound)
        return 0;
    lock_channels();
    int index = -1;
    if (DAT_00a3d9a4 < DAT_00a3d9a8)
        index = DAT_00a3d9a4;
    if (index < 0) {
        for (int i = 0; i < (int)DAT_00a3d9a4; i++)
            if (!DAT_00a3d9b0[i].field_14.field_0->field_1c
                && DAT_00a3d9b0[i].field_0 + 5 < right && DAT_00a3d9b0[i].field_4 + 5 < left)
                index = i;
    }
    if (index != -1) {
        if (!sound->field_24 && !sound->FUN_006765b0()) {
            unlock_channels();
            return 0;
        }
        Channel &channel = DAT_00a3d9b0[index];
        channel.field_14 = sound;
        channel.field_30 = 1;
        channel.field_2c = 1;
        if (again == 1)
            channel.field_28 = owner;
        else
            channel.field_28 = 0;
        channel.field_4 = left;
        channel.field_18 = 0;
        channel.field_0 = right;
        channel.field_8 = -1;
        channel.field_c = -1;
        channel.field_10 = again;
        Sound *played = channel.field_14.field_0;
        if (!played->field_24)
            played->FUN_006765b0();
        played->field_28++;
        channel.field_24 = 0;
        channel.field_20 = 0;
        if (DAT_00a3d928) {
            WAVEFORMATEX format;
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = 2;
            format.nSamplesPerSec = DAT_00a3e158;
            format.nAvgBytesPerSec = DAT_00a3d924;
            format.nBlockAlign = 4;
            format.wBitsPerSample = 16;
            format.cbSize = 0;
            DSBUFFERDESC wanted;
            wanted.dwSize = sizeof wanted;
            wanted.dwReserved = 0;
            wanted.dwFlags = DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME;
            wanted.dwBufferBytes = sound->field_10 * 4;
            wanted.lpwfxFormat = &format;
            if (sound->field_1c) {
                wanted.dwBufferBytes *= 2;
                channel.field_38 = wanted.dwBufferBytes;
            }
            if (DAT_00a3e148.field_0->CreateSoundBuffer(&wanted, channel.field_1c.out(), 0))
                return 0;
            if (!channel.field_1c.field_0)
                return 0;
            const short *from = sound->FUN_00670ef0(0);
            channel.field_34 = 0;
            short *first, *second;
            DWORD first_size, second_size;
            if (!sound->field_1c) {
                if (channel.field_1c.field_0->Lock(0, sound->field_10 * 4, (void **)&first,
                                                   &first_size, (void **)&second, &second_size,
                                                   DSBLOCK_ENTIREBUFFER)) {
                    channel.field_1c.field_0->Stop();
                    channel.field_1c.clear();
                    return 0;
                }
                from = put_mono(from, first, first_size);
                if (second && second_size)
                    put_mono(from, second, second_size);
                channel.field_1c.field_0->Unlock(first, first_size, second, second_size);
            } else {
                if (channel.field_1c.field_0->Lock(0, sound->field_10 * 4, (void **)&first,
                                                   &first_size, (void **)&second, &second_size,
                                                   0)) {
                    channel.field_1c.field_0->Stop();
                    channel.field_1c.clear();
                    return 0;
                }
                from = put_stereo(from, first, first_size);
                if (second && second_size)
                    put_stereo(from, second, second_size);
                channel.field_1c.field_0->Unlock(first, first_size, second, second_size);
                channel.field_1c.field_0->Play(0, 0, DSBPLAY_LOOPING);
            }
        }
        if (DAT_00a3d9a4 < DAT_00a3d9a8)
            DAT_00a3d9a4++;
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

// So many samples of all that plays, piece by piece: each up to where the
// next sound ends
static __forceinline void mix(DWORD *out, unsigned count)
{
    unsigned done = 0;
    DAT_00a3d678 = 0;
    qsort(DAT_00a3d9b0, DAT_00a3d9a4, sizeof *DAT_00a3d9b0,
          (int (__cdecl *)(const void *, const void *))FUN_006735b0);
    for (int last = DAT_00a3d9a4 - 1; last >= 0; last--) {
        unsigned end = DAT_00a3d9b0[last].end();
        if ((unsigned)DAT_00a3d9b0[last].field_18 < end) {
            unsigned piece = end - DAT_00a3d9b0[last].field_18;
            if (piece + done >= count)
                piece = count - done;
            int sounds = 0;
            int mixer = 0;
            for (int i = 0; i <= last; i++) {
                Channel &channel = DAT_00a3d9b0[i];
                if (!channel.field_14.field_0->field_1c) {
                    DWORD left = twice(channel.field_8);
                    DWORD right = twice(channel.field_c);
                    DAT_00a3d800[sounds].field_0 = left;
                    DAT_00a3d800[sounds].field_4 = left;
                    DAT_00a3d700[sounds].field_0 = right;
                    DAT_00a3d700[sounds].field_4 = right;
                    DAT_00a3d67c[sounds] = channel.field_14.field_0->FUN_00670ef0(channel.field_18);
                    sounds++;
                    mixer++;
                } else {
                    DAT_00a3d678 = channel.field_14.field_0->FUN_00670ef0(channel.field_18);
                    DAT_00a3d670.field_4 = channel.field_c << 16 | channel.field_8 & 0xffff;
                    DAT_00a3d670.field_0 = channel.field_c << 16 | channel.field_8 & 0xffff;
                    mixer += 33;
                }
            }
            DAT_00a3d668 = out;
            DAT_00a3d664 = piece;
            DAT_00a3d66c = sounds;
            DAT_00a3d558[mixer]();
            out += piece;
            done += piece;
            for (int j = 0; j < (int)DAT_00a3d9a4; j++) {
                Channel &channel = DAT_00a3d9b0[j];
                channel.field_18 += piece;
                if (channel.field_18 >= (int)channel.end() && channel.field_10 == 1) {
                    if (!channel.field_14.field_0->FUN_00670ed0(&channel.field_18))
                        channel.field_10 = 0;
                    if (last == j)
                        last++;
                }
            }
            if (done >= count)
                break;
            qsort(DAT_00a3d9b0, DAT_00a3d9a4, sizeof *DAT_00a3d9b0,
                  (int (__cdecl *)(const void *, const void *))FUN_006735b0);
        }
    }
    DAT_00a3d668 = out;
    DAT_00a3d66c = 0;
    DAT_00a3d678 = 0;
    if (count - done) {
        DAT_00a3d664 = count - done;
        DAT_00a3d558[0]();
    }
}

static __forceinline unsigned whole(unsigned size)
{
    return size & 15 ? size + 15 & ~15 : size;
}

// The mixed buffer written as far ahead as it's to be
extern "C" int FUN_00672b00()
{
    void *first = 0;
    void *second = 0;
    DWORD first_size = 0;
    DWORD second_size = 0;
    DAT_00a3d9a0 = DAT_00a3d99c;
    DWORD played;
    DAT_00a3e140.field_0->GetCurrentPosition(&played, (DWORD *)&DAT_00a3d99c);
    unsigned moved = DAT_00a3d99c < DAT_00a3d9a0 ? DAT_00a3d990 - DAT_00a3d9a0 + DAT_00a3d99c
                                                 : DAT_00a3d99c - DAT_00a3d9a0;
    unsigned size;
    if (DAT_00752694 == (unsigned)-1) {
        moved = 0;
        size = whole(DAT_00a3e14c);
        DAT_00752694 = whole(DAT_00a3d994 + DAT_00a3d99c);
    } else {
        size = whole(DAT_00a3e14c + DAT_00a3d994 + DAT_00a3d99c);
        if (size >= DAT_00a3d990)
            size -= DAT_00a3d990;
        size = whole(size - DAT_00752694);
        if ((int)size >= (int)DAT_00a3d990)
            size -= DAT_00a3d990;
        if ((int)size < 0)
            size += DAT_00a3d990;
    }
    FUN_00673bd0(moved >> 2);
    if (DAT_00752694 >= DAT_00a3d990)
        DAT_00752694 -= DAT_00a3d990;
    if (!size)
        return 1;
    if (DAT_00a3e140.field_0->Lock(DAT_00752694, size, &first, &first_size, &second, &second_size, 0))
        return 0;
    if (first && first_size)
        mix((DWORD *)first, first_size >> 2);
    if (second && second_size)
        FUN_00672fb0((DWORD *)second, second_size >> 2);
    DAT_00a3e140.field_0->Unlock(first, first_size, second, second_size);
    DAT_00752694 += size;
    if (DAT_00752694 >= DAT_00a3d990)
        DAT_00752694 -= DAT_00a3d990;
    return 1;
}

extern "C" void __stdcall FUN_00672fb0(DWORD *out, unsigned count)
{
    mix(out, count);
}

// With a buffer for each sound: the track's half that's been heard read anew
extern "C" int FUN_006732b0()
{
    for (unsigned i = 0; i < DAT_00a3d9a4; i++)
        if (DAT_00a3d9b0[i].field_14.field_0->field_1c) {
            if (DAT_00752698 == -1)
                DAT_00752698 = 0;
            Channel &channel = DAT_00a3d9b0[i];
            short *first = 0;
            short *second = 0;
            DWORD first_size = 0;
            DWORD second_size = 0;
            DWORD played, written;
            channel.field_1c.field_0->GetCurrentPosition(&played, &written);
            if (channel.field_34) {
                if (played > channel.field_38 * 7 / 8 || played < channel.field_38 * 5 / 8)
                    return 0;
            } else {
                if (played >= channel.field_38 * 3 / 8 || played < channel.field_38 / 8)
                    return 0;
            }
            int position;
            channel.field_14.field_0->FUN_00670ed0(&position);
            unsigned from = channel.field_34 ? 0 : channel.field_38 / 2;
            unsigned size = channel.field_14.field_0->field_10 * 4;
            if (!size) {
                if (--channel.field_14.field_0->field_28 == 0)
                    channel.field_14.field_0->FUN_00676910();
                channel.field_14.clear();
                channel.field_1c.clear();
                take_out(i);
                return 0;
            }
            const short *samples = channel.field_14.field_0->FUN_00670ef0(0);
            if (!channel.field_1c.field_0->Lock(from, size, (void **)&first, &first_size,
                                                (void **)&second, &second_size, 0)) {
                samples = put_stereo(samples, first, first_size);
                if (second && second_size)
                    put_stereo(samples, second, second_size);
                channel.field_1c.field_0->Unlock(first, first_size, second, second_size);
            }
            channel.field_34 = !channel.field_34;
            return 1;
        }
    return 1;
}

// By how much is left of them, the most first
extern "C" int __cdecl FUN_006735b0(const Channel *a, const Channel *b)
{
    if (!a->field_14.field_0)
        return b->field_14.field_0 != 0;
    if (!b->field_14.field_0)
        return -1;
    int left = a->field_14.field_0->field_10 - a->field_18
        - (a->field_10 == 1 ? a->field_14.field_0->field_18 : 0);
    return b->field_14.field_0->field_10 - b->field_18
        - (b->field_10 == 1 ? b->field_14.field_0->field_18 : 0) - left;
}

// With a buffer for each: those that have ended, or aren't heard now, let go
extern "C" void FUN_00673630()
{
    for (unsigned i = 0; i < DAT_00a3d9a4; i++) {
        if (DAT_00a3d9b0[i].field_8 != -1) {
            DWORD status = 0;
            if (!DAT_00a3d9b0[i].field_1c.field_0) {
                take_out(i);
                i--;
            }
            DAT_00a3d9b0[i].field_1c.field_0->GetStatus(&status);
            if (!(status & DSBSTATUS_PLAYING) || !DAT_00a3d9b0[i].field_2c) {
                if (status & DSBSTATUS_PLAYING)
                    DAT_00a3d9b0[i].field_1c.field_0->Stop();
                DAT_00a3d9b0[i].field_1c.clear();
                take_out(i);
                i--;
            }
        }
    }
    FUN_00673970(255);
}

// A volume or a balance as DirectSound counts them, hundredths of decibels
static __forceinline int hundredths(double share, int highest)
{
    int value = (int)(log10(share) * 2000.0f);
    return value < -10000 ? -10000 : value > highest ? highest : value;
}

// How loud each is now
extern "C" void __stdcall FUN_00673970(int volume)
{
    for (unsigned i = 0; i < DAT_00a3d9a4; i++) {
        Channel &channel = DAT_00a3d9b0[i];
        int left = magnitude(channel.field_4) * volume / 2;
        int right = magnitude(channel.field_0) * volume / 2;
        if (channel.field_14.field_0->field_1c) {
            right = DAT_0075267c * 32767 / 255;
            left = right;
        }
        if (channel.field_8 != left || channel.field_c != right) {
            if (DAT_00a3d928) {
                int both = right + left;
                channel.field_1c.field_0->SetVolume(
                    both == 0 ? -10000 : hundredths(both * (1.0f / 32768), 0));
                if (both > 0)
                    channel.field_1c.field_0->SetPan(
                        right == 0 ? -10000
                        : left == 0 ? 10000 : hundredths((double)right / left, 10000));
                if (channel.field_8 == -1)
                    channel.field_1c.field_0->Play(0, 0, channel.field_10 == 1);
            }
            channel.field_8 = left;
            channel.field_c = right;
        }
    }
}

// Those let go whose last samples, so many, have been heard
extern "C" void __stdcall FUN_00673bd0(int played)
{
    for (unsigned i = 0; i < DAT_00a3d9a4; i++) {
        Channel &channel = DAT_00a3d9b0[i];
        if (channel.end() <= (unsigned)(channel.field_18 + played)
            && (channel.field_10 != 1 || !channel.field_2c)) {
            Sound *sound = channel.field_14.field_0;
            if (--sound->field_28 == 0)
                sound->FUN_00676910();
            channel.field_14.clear();
            take_out(i);
            i--;
        }
    }
    FUN_00673970(255);
}

// --- what's heard of the level ---------------------------------------------------------

static __forceinline Sound *one_of(const Class_0073cc3c *sounds, int which, unsigned *volume,
                                   int lot)
{
    Type_00676bd0 *pack = sounds->field_4[which].field_0;
    return pack ? pack->FUN_006773b0(volume, lot) : 0;
}

// What an object does heard, by its bits: the first four once each, the
// others for as long as they're set
extern "C" void __stdcall FUN_00673ea0(Class_00730aec *object, BYTE does, int left, int right)
{
    if (!DAT_00752674)
        return;
    Class_0073cc3c *sounds = object->field_18;
    if (!sounds)
        return;
    unsigned volume = 100;
#define ONCE(bit, which)                                                        \
    if (does & bit) {                                                           \
        Sound *sound = one_of(sounds, which, &volume, 0);                       \
        FUN_00672580(0, sound, DAT_00752680 * volume * left / 51200,            \
                     DAT_00752680 * volume * right / 51200, 0);                 \
    }
#define ALL_ALONG(bit, which)                                                   \
    if (does & bit) {                                                           \
        Sound *sound = one_of(sounds, which, &volume, 0);                       \
        FUN_006724d0((int)object, sound, DAT_00752680 * volume * left / 51200,  \
                     DAT_00752680 * volume * right / 51200);                    \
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

// A frame's sounds: what's near where the current view looks, the rain and
// the wind
extern "C" void __stdcall FUN_00674190(int start)
{
    if (!DAT_00a3e15c)
        return;
    if (DAT_0075269c)
        DAT_0075269c = 0;
    DAT_00a3e154++;
    int track = 0;
    int which = 0;
    lock_channels();
    int i;
    for (i = 0; i < (int)DAT_00a3d9a4; i++) {
        Channel &channel = DAT_00a3d9b0[i];
        if (start) {
            channel.field_28 = 0;
            if (channel.field_10 == 1 && !channel.field_14.field_0->field_1c)
                channel.field_10 = 0;
        }
        channel.field_30 = channel.field_28 == 0;
        if (channel.field_14.field_0->field_1c) {
            which = i;
            track = 1;
        }
    }
    if (track && DAT_00a3e168) {
        if (DAT_0075267c > 0 && !DAT_00a3e16c) {
            DAT_0075267c--;
        } else {
            DAT_00a3d9b0[which].field_30 = 0;
            DAT_00a3d9b0[which].field_2c = 0;
        }
    }
    unlock_channels();
    if (DAT_00745420 < 4 && DAT_009dc90c >= 0) {
        const RECT &edges = DAT_00767abc->field_8;
        int x = (int)DAT_009dc7e0.field_4[DAT_009dcd6c[DAT_009dc90c].field_30].field_14[0];
        unsigned from_x = max(x - 20, edges.left) >> 2;
        unsigned to_x = min(x + 24, edges.right) >> 2;
        int y = (int)DAT_009dc7e0.field_4[DAT_009dcd6c[DAT_009dc90c].field_30].field_14[1];
        unsigned from_y = max(y - 20, edges.top) >> 2;
        unsigned to_y = min(y + 24, edges.bottom) >> 2;
        WORD player = (WORD)DAT_00767a68->FUN_0047e0a0()->field_8->field_30;
        unsigned layer = DAT_009dc7e0.field_4[DAT_009dcd6c[DAT_009dc90c].field_30].field_84 != 0;
        int clouds = 0;
        for (unsigned column = from_x; column < to_x; column++)
            for (unsigned row = from_y; row < to_y; row++) {
                int index = -1;
                while (List<ByDestructor>::next_live(DAT_009cc8b8[row * GRID_WIDTH + column],
                                                     index)) {
                    Class_0072b6fc *unit = (Class_0072b6fc *)((Class_00730aec *)
                        DAT_009cc8b8[row * GRID_WIDTH + column]->field_4[index])->FUN_004775b0(1);
                    if (unit && unit->field_24.field_4 >> 13 == layer
                        && (unit->FUN_0054b6c0(player) || DAT_00a3e174)) {
                        BYTE does = unit->FUN_00477850();
                        float left, right;
                        FUN_005fb6c0(unit->field_24.field_0 * (1.0f / 256),
                                     unit->field_24.field_2 * (1.0f / 256),
                                     (unit->field_24.field_4 & 0x1fff) * (1.0f / 256), &left,
                                     &right);
                        if (does)
                            FUN_00673ea0(unit, does, (int)(left * 127.0f), (int)(right * 127.0f));
                        for (int weapon = 0; weapon < 4; weapon++) {
                            Class_00730aec *part = unit->FUN_005463a0(weapon);
                            if (part) {
                                does = part->FUN_00477850();
                                if (does)
                                    FUN_00673ea0(part, does, (int)(left * 127.0f),
                                                 (int)(right * 127.0f));
                            }
                        }
                    }
                }
                for (int a = 0; a < 4; a++)
                    for (int b = 0; b < 4; b++)
                        clouds += DAT_0078b09c[(int)(row * 4 + b) >> 2][(int)(column * 4 + a) >> 2];
            }
        if (DAT_00767abc->FUN_00568110() && DAT_00752690 > 0) {
            float rain = (float)clouds / (int)((to_x * 255 * 16 - from_x * 255 * 16) * (to_y - from_y));
            if (rain > 0.0f) {
                int volume = (int)(DAT_00752690 * rain);
                FUN_006724d0(1, DAT_00a3e134.field_0, volume / 2, -(volume / 2));
            }
        }
        float wind = DAT_00767abc->field_f8 * (1.0f / 15);
        if (wind != 0.0f && DAT_00752690 > 0) {
            int volume = (int)(DAT_00752690 * wind);
            FUN_006724d0(2, DAT_00a3e130.field_0, volume / 2, volume / 2);
        }
    }
    lock_channels();
    for (i = 0; i < (int)DAT_00a3d9a4; i++)
        DAT_00a3d9b0[i].field_2c = DAT_00a3d9b0[i].field_30;
    unlock_channels();
    if (DAT_00a3d928)
        FUN_00673630();
}

// --- the tracks -------------------------------------------------------------------------

// A track to be played next, by its file's name: 0 if there's none such
extern "C" int __stdcall FUN_00674740(const char *file)
{
    if (!DAT_00a3e15c)
        return 0;
    if (DAT_00752678) {
        Type_006fe590 path;
        FUN_006f5fb0(&path, file);
        _finddata_t found;
        long search = _findfirst((char *)path.chars(), &found);
        if (search == -1) {
            path.release();
            return 0;
        }
        _findclose(search);
        lock_channels();
        DAT_00a3d660.assign(file);
        DAT_00a3e168 = 1;
        DAT_00a3e164 = 1;
        unlock_channels();
        path.release();
    }
    return 1;
}

extern "C" void __stdcall FUN_00674880(WAVEFORMATEX *format)
{
    format->wFormatTag = WAVE_FORMAT_PCM;
    format->nChannels = 2;
    format->nSamplesPerSec = DAT_00a3e158;
    format->nAvgBytesPerSec = DAT_00a3d998;
    format->nBlockAlign = 4;
    format->wBitsPerSample = 16;
    format->cbSize = 0;
}

// The next track started once none plays, or the one that does made quieter
extern "C" void FUN_006748c0()
{
    int playing = 0;
    int which = 0;
    for (int i = 0; i < (int)DAT_00a3d9a4; i++)
        if (DAT_00a3d9b0[i].field_14.field_0->field_1c) {
            which = i;
            playing = 1;
        }
    if (playing) {
        if (!DAT_00a3e168)
            return;
        if (DAT_0075267c > 0 && !DAT_00a3e16c) {
            DAT_0075267c--;
            return;
        }
        DAT_00a3d9b0[which].field_30 = 0;
        DAT_00a3d9b0[which].field_2c = 0;
        return;
    }
    DAT_00a3e170 = 0;
    DAT_00a3e168 = 0;
    DAT_00a3e16c = 0;
    if ((DAT_00a3e160 || DAT_00a3e164) && *DAT_00a3d660.chars()) {
        DAT_00a3e164 = 0;
        DAT_0075267c = DAT_00752678 / 2;
        Type_006fe590 path;
        Class_0073cbc0 *track = FUN_00670d10(
            FUN_006f5fb0(&path, DAT_00a3d660.chars())->chars());
        path.destroy();
        if (track) {
            DAT_00a3e170 = 1;
            unlock_channels();
            FUN_006724d0(0, track, 64, 64);
            lock_channels();
            ((Sound *)track)->FUN_00676180();
        }
    }
}

extern "C" Class_0073cbc0 *__stdcall FUN_00670d10(const char *file)
{
    if (!DAT_0075266c)
        return 0;
    Class_0073cbc0 *track = (Class_0073cbc0 *)FUN_006f32e0(sizeof(Class_0073cbc0));
    if (track) {
        track->field_4 = 1;
        track->field_8.field_0 = 0;
        track->field_8.init();
        track->field_20 = 0;
        track->field_c = 0;
        track->field_10 = 0;
        track->field_28 = 0;
        track->field_2c.field_0 = 0;
        track->field_30.field_0 = 0;
        track->field_34.field_0 = 0;
        track->field_38.field_0 = 0;
        track->field_3c.field_0 = 0;
        track->field_50 = 0;
        set_vftable(track, &Class_0073cbc0::vftable);
        track->field_4c = 0;
        track->field_1c = 1;
        track->field_18 = 0;
        track->field_14 = 0;
        track->field_58 = 0;
    }
    track->field_8.assign(file);
    track->field_24 = 0;
    return track;
}

short *Class_0073cbc0::FUN_00670e10(int position)
{
    return field_20 + position * 2;
}

static __forceinline void end_sound(Sound *sound)
{
    set_vftable(sound, &Class_0073cbd4::vftable);
    if (sound->field_20)
        FUN_0071e2bc(sound->field_20);
    sound->field_8.destroy();
}

Class_0073cbc0 *Class_0073cbc0::FUN_00670e20(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_00670bd0();
    if (field_50)
        FUN_0071e2bc(field_50);
    if (field_3c.field_0)
        field_3c.field_0->Release();
    if (field_38.field_0)
        field_38.field_0->Release();
    if (field_34.field_0)
        field_34.field_0->Release();
    if (field_30.field_0)
        field_30.field_0->Release();
    if (field_2c.field_0)
        field_2c.field_0->Release();
    end_sound(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073cbd4::FUN_00670ed0(int *position)
{
    *position = field_14;
    return 1;
}

short *Class_0073cbd4::FUN_00670ef0(int position)
{
    return field_20 + position;
}

Class_0073cbd4 *Class_0073cbd4::FUN_00670f00(unsigned flags)
{
    end_sound(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073cbc0::FUN_00670f60()
{
    if (!field_24)
        return field_24 = FUN_0066f990(field_8.chars());
    return 0;
}

int Class_0073cbc0::FUN_00670f80()
{
    if (--field_4 == 0) {
        FUN_00670bd0();
        FUN_00670f00(1);
        return 0;
    }
    return field_4;
}

void Class_0073cbc0::FUN_00670bd0()
{
    __try {
        __try {
            if (field_58) {
                FUN_0071e2a4(field_58, &field_5c, 0);
                if (field_58)
                    FUN_0071e29e(field_58, 0);
                field_58 = 0;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        field_38.FUN_00671010(0);
        field_3c.FUN_00671010(0);
        field_34.FUN_00671010(0);
        field_30.FUN_00671010(0);
        field_2c.FUN_00671010(0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    field_24 = 0;
}

// --- DirectSound -------------------------------------------------------------------------

extern "C" int LS_00686da0()
{
    return FUN_0071e286(0, DAT_00a3e148.out(), 0) == 0;
}

void HandleHolder::LS_00687440(DWORD time)
{
    WaitForSingleObject(field_0, time);
}

int HandleHolder::LS_00687460()
{
    return field_0 != 0;
}

void HandleHolder::LS_00689de0(LONG count)
{
    ReleaseSemaphore(field_0, count, 0);
}

extern "C" int LS_00689dc0()
{
    return DAT_00a66d98;
}

extern "C" int LS_00689dd0()
{
    return DAT_00a66d94;
}

extern "C" HWND LS_00689e00()
{
    return DAT_00759f34;
}

extern "C" void LS_00687470()
{
    DAT_00a3e15c = 0;
    DAT_00a3e140.clear();
    DAT_00a3e13c.clear();
    DAT_00a3e148.clear();
    DAT_00a3e138.clear();
}

// Sound started: so many samples a second; 1 to have it mixed by us, 2 only
// by the hardware; how many sounds at once the hardware plays, and we do
extern "C" int __stdcall FUN_00671c50(int speed, int kind, unsigned hardware, unsigned ours)
{
    if (speed != 44100 && speed != 22050) {
        DAT_00a3e158 = 0;
        return 0;
    }
    if (!DAT_00a66d98)
        ours = 8;
    DAT_00a3e158 = speed;
    DAT_00a3d924 = speed * 4;
    DAT_00a3d998 = DAT_00a3d924;
    DAT_00a3d990 = (unsigned)(speed << 18) / 22050;
    DAT_00a3e14c = (unsigned)(speed << 14) / 22050;
    DAT_00a3d994 = (unsigned)(speed << 13) / 22050;
    DAT_00a3d99c = 0;
    DAT_00a3d9a0 = 0;
    DAT_00a3d9a4 = 0;
    DAT_00a3d918 = (unsigned)speed * 4000 / 1000;
    DAT_00a3d91c = (unsigned)speed * 600 / 1000;
    DAT_00a3d920 = (unsigned)speed * 80 / 1000;
    if (FUN_0071e286(0, DAT_00a3e148.FUN_00679150(), 0))
        return 0;
    DAT_00a3d930.dwSize = sizeof DAT_00a3d930;
    if (DAT_00a3e148.field_0->GetCaps(&DAT_00a3d930)) {
        DAT_00a3e15c = 0;
        DAT_00a3e140.FUN_00671010(0);
        DAT_00a3e13c.FUN_00671010(0);
        DAT_00a3e148.FUN_00671010(0);
        DAT_00a3e138.FUN_00671010(0);
        return 0;
    }
    if ((DAT_00a3d930.dwFlags & (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        != (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        return 0;
    DAT_00a3d928 = 0;
    if ((DAT_00a3d930.dwFlags & (DSCAPS_SECONDARY16BIT | DSCAPS_SECONDARYMONO))
            == (DSCAPS_SECONDARY16BIT | DSCAPS_SECONDARYMONO)
        && DAT_00a3d930.dwMinSecondarySampleRate <= (DWORD)speed
        && (DWORD)speed <= DAT_00a3d930.dwMaxSecondarySampleRate
        && hardware <= DAT_00a3d930.dwFreeHwMixingStaticBuffers
        && DAT_00a3d930.dwFreeHwMixingStreamingBuffers
        && !DAT_00a3d930.dwPlayCpuOverheadSwBuffers)
        DAT_00a3d928 = 1;
    DSBUFFERDESC wanted;
    Type_005f4bf0 settings("Sound");
    int emulated = settings.read_or("EnumerateEmulatedDrivers", 1);
    if (!emulated && DAT_00a3d930.dwFlags & DSCAPS_EMULDRIVER)
        goto failed;
    if (kind == 1)
        DAT_00a3d928 = 0;
    else if (kind == 2 && !DAT_00a3d928)
        return 0;
    DAT_00a3d9a8 = DAT_00a3d928 ? hardware : ours;
    if (!DAT_00a3e148.field_0->SetCooperativeLevel(DAT_00759f34, DSSCL_PRIORITY)) {
        wanted.dwFlags = DSBCAPS_PRIMARYBUFFER;
        wanted.dwBufferBytes = 0;
        wanted.dwReserved = 0;
        wanted.lpwfxFormat = 0;
        wanted.dwSize = sizeof wanted;
        if (!DAT_00a3e148.field_0->CreateSoundBuffer(&wanted, DAT_00a3e13c.out(), 0)) {
            WAVEFORMATEX format;
            format.nAvgBytesPerSec = DAT_00a3d998;
            format.nSamplesPerSec = DAT_00a3e158;
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = 2;
            format.nBlockAlign = 4;
            format.wBitsPerSample = 16;
            format.cbSize = 0;
            DAT_00a3e13c.field_0->SetFormat(&format);
            DAT_00a3e13c.clear();
            DAT_00a3e148.clear();
            DAT_00a3e138.clear();
            DAT_00a3d914.field_0 = CreateSemaphoreA(0, 1, 1, 0);
            DAT_00a3d908.field_0 = (HANDLE)FUN_0071e60a(0, 0, FUN_00674a20, 0, 0, &DAT_00a3d90c);
            LSDAT_00a60740 = 1;
            SetThreadPriority(DAT_00a3d908.field_0, THREAD_PRIORITY_HIGHEST);
            do {
                if (DAT_00a3e15c) {
                    DAT_00a3e15c = 1;
                    Sound *rain = FUN_006762a0("special\\rain.wav");
                    if (DAT_00a3e134.field_0)
                        DAT_00a3e134.field_0->FUN_00676180();
                    DAT_00a3e134.field_0 = rain;
                    Sound *wind = FUN_006762a0("special\\wind.wav");
                    if (DAT_00a3e130.field_0)
                        DAT_00a3e130.field_0->FUN_00676180();
                    DAT_00a3e130.field_0 = wind;
                    return 1;
                }
            } while (WaitForSingleObject(DAT_00a3d908.field_0, 0));
            return 0;
        }
    }
failed:
    DAT_00a3e15c = 0;
    DAT_00a3e140.clear();
    DAT_00a3e13c.FUN_00671010(0);
    DAT_00a3e148.FUN_00671010(0);
    DAT_00a3e138.FUN_00671010(0);
    return 0;
}

static __forceinline int start_buffers()
{
    if (!LS_00686da0()) {
        return 0;
    }
    DAT_00a3d930.dwSize = sizeof DAT_00a3d930;
    if (DAT_00a3e148.FUN_004a5110()->GetCaps(&DAT_00a3d930)) {
        LS_00687470();
        return 0;
    }
    if ((DAT_00a3d930.dwFlags & (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        != (DSCAPS_PRIMARY16BIT | DSCAPS_PRIMARYSTEREO))
        return 0;
    if (DAT_00a3e148.FUN_004a5110()->SetCooperativeLevel(LS_00689e00(), DSSCL_PRIORITY)) {
        LS_00687470();
        return 0;
    }
    DSBUFFERDESC wanted;
    wanted.dwFlags = DSBCAPS_PRIMARYBUFFER;
    wanted.dwBufferBytes = 0;
    wanted.dwReserved = 0;
    wanted.lpwfxFormat = 0;
    wanted.dwSize = sizeof wanted;
    if (DAT_00a3e148.FUN_004a5110()->CreateSoundBuffer(&wanted, DAT_00a3e13c.FUN_00679150(), 0))
        LS_00687470();
    WAVEFORMATEX format;
    FUN_00674880(&format);
    DAT_00a3e13c.FUN_004a5110()->SetFormat(&format);
    if (DAT_00a3d928)
        return 1;
    FUN_00674880(&format);
    wanted.dwSize = sizeof wanted;
    wanted.dwReserved = 0;
    wanted.lpwfxFormat = &format;
    wanted.dwFlags = DSBCAPS_GETCURRENTPOSITION2;
    wanted.dwBufferBytes = DAT_00a3d990;
    if (DAT_00a3e148.FUN_004a5110()->CreateSoundBuffer(&wanted, DAT_00a3e140.FUN_00679150(), 0)) {
        LS_00687470();
        return 0;
    }
    void *first, *second;
    DWORD first_size, second_size;
    if (DAT_00a3e140.FUN_004a5110()->Lock(0, DAT_00a3d990, &first, &first_size, &second,
                                          &second_size, 0)) {
        LS_00687470();
        return 0;
    }
    silence(first, first_size);
    silence(second, second_size);
    DAT_00a3e140.FUN_004a5110()->Unlock(first, first_size, second, second_size);
    if (DAT_00a3e140.FUN_004a5110()->Play(0, 0, DSBPLAY_LOOPING)) {
        LS_00687470();
        return 0;
    }
    return 1;
}

// The thread: DirectSound opened, the mixers chosen by the settings and the
// processor, then all that plays kept going until the game ends it
extern "C" unsigned __stdcall FUN_00674a20(void *)
{
    CoInitialize(0);
    __try {
        Type_005f4bf0 settings("Sound");
        switch (settings.read_or("MixerType", 0)) {
        case 0:
        case 3:
            if (LS_00689dd0()) {
                FUN_00671680(2);
                break;
            }
        case 2:
            if (LS_00689dc0()) {
                FUN_00671680(1);
                break;
            }
        case 1:
            FUN_00671680(0);
            break;
        }
        if (!start_buffers())
            return 0;
        DAT_00a3e15c = 1;
        while (LSDAT_00a60740) {
            DAT_00a3d914.LS_00687440(INFINITE);
            FUN_006748c0();
            if (DAT_00a3d928)
                FUN_006732b0();
            else
                FUN_00672b00();
            DAT_00a3d914.LS_00689de0(1);
            Sleep(5);
        }
        DAT_00a3d914.LS_00687440(INFINITE);
        if (DAT_00a3d928) {
            for (int i = 0; i < CHANNELS; i++) {
                if (DAT_00a3d9b0[i].field_1c.FUN_005375f0(0)) {
                    __try {
                        DAT_00a3d9b0[i].field_1c.FUN_004a5110()->Stop();
                        for (int tries = 0; tries < 1000; tries++) {
                            DWORD status;
                            DAT_00a3d9b0[i].field_1c.FUN_004a5110()->GetStatus(&status);
                            if (status != DSBSTATUS_PLAYING)
                                break;
                            Sleep(1);
                        }
                    } __except (EXCEPTION_EXECUTE_HANDLER) {
                        DAT_00a3d9b0[i].field_1c.field_0 = 0;
                    }
                    DAT_00a3d9b0[i].field_1c.FUN_00671010(0);
                }
                DAT_00a3d9b0[i].field_14.clear();
            }
        }
        DAT_00a3d914.LS_00689de0(1);
        LS_00687470();
        DAT_00a3e15c = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ReleaseSemaphore(DAT_00a3d914.field_0, 1, 0);
        DAT_00a3e15c = 0;
    }
    CoUninitialize();
    return 1;
}

// Sound ended
extern "C" void FUN_00672360()
{
    __try {
        LSDAT_00a60740 = 0;
        if (DAT_00a3d908.LS_00687460())
            DAT_00a3d908.LS_00687440(INFINITE);
        __try {
            for (int i = 0; i < CHANNELS; i++)
                DAT_00a3d9b0[i].field_14.clear();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        DAT_00a3e134.clear();
        DAT_00a3e130.clear();
        LS_00687470();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

// --- what the rest of the game calls ---------------------------------------------------------

extern "C" int __stdcall FUN_00675530(int, Class_0073cc3c *voice, int message, int lot)
{
    if (!DAT_00a3e15c)
        return 0;
    if (!DAT_00752670 || !DAT_00752684)
        return 1;
    unsigned volume;
    Sound *sound = one_of(voice, message, &volume, lot);
    volume = DAT_00752684 * volume / 200;
    return FUN_00672580(0, sound, volume, volume, 0);
}

extern "C" int __stdcall FUN_006755b0(Class_0073cc3c *voice, int message)
{
    if (!DAT_00a3e15c)
        return 0;
    if (!DAT_00752670 || !DAT_00752688)
        return 1;
    unsigned volume;
    Sound *sound = one_of(voice, message, &volume, 0);
    volume = DAT_00752688 * volume / 200;
    return FUN_00672580(0, sound, volume, volume, 0);
}

// A file played again and again, for a test
extern "C" int __stdcall FUN_00675630(const char *name)
{
    if (!DAT_00a3e15c)
        return 0;
    Sound *sound = FUN_006762a0(name);
    sound->field_18 = 110248;
    sound->field_14 = 110248;
    int played = FUN_00672580(0, sound, 127, 127, 1);
    sound->FUN_00676180();
    return played;
}

// The track ended at once
extern "C" int __stdcall FUN_00675680()
{
    DAT_00a3e168 = 1;
    DAT_00a3e16c = 1;
    DAT_00a3e164 = 0;
    return 1;
}

// A sound of the interface's
extern "C" int __stdcall FUN_006756a0(Sound *sound)
{
    if (!DAT_00a3e15c)
        return 0;
    return FUN_00672580(0, sound, DAT_0075268c / 2, DAT_0075268c / 2, 0);
}

// A sound at one of the six volumes the player has set
extern "C" void __stdcall LS_00689fb0(Sound *sound, int kind)
{
    int volume = 0;
    switch (kind) {
    case 0:
        volume = DAT_00752678 / 2;
        break;
    case 1:
        volume = DAT_00752680 / 2;
        break;
    case 2:
        volume = DAT_00752684 / 2;
        break;
    case 3:
        volume = DAT_00752688 / 2;
        break;
    case 4:
        volume = DAT_0075268c / 2;
        break;
    case 5:
        volume = DAT_00752690 / 2;
        break;
    }
    FUN_00672580(0, sound, volume, volume, 0);
}
