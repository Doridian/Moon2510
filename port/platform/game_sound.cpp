// src/sound.cpp and src/trackreader.cpp for the port: the game's functions
// over the platform's mixer, device and track reader. What the original does
// is kept function by function; how its 32 channels reach DirectSound isn't:
// the device asks the mixer for samples, and no thread of the game's plays.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "clock.h"
#include "error.h"
#include "sound.h"
#include "track.h"
#include <windows.h>
#include "../../src/arrays.h"
#include "../../src/console.h"
#include "../../src/index.h"
#include "../../src/lists.h"
#include "../../src/player.h"
#include "../../src/sound.h"
#include "../../src/string.h"
#include "../../src/game.h"
#include "../../src/state.h"
#include "../../src/terrain.h"
#include "../../src/unit.h"
#include "../../src/view.h"

extern "C" int DAT_00a3e150;            // the console has its variables
extern "C" int DAT_00a3e154;            // the frames
extern "C" int DAT_00a3e15c;            // whether there's sound
extern "C" int DAT_00a3e160;            // the track is played again when it ends
extern "C" int DAT_00a3e164;            // a track is to start
extern "C" int DAT_00a3e168;            // the one playing is to stop,
extern "C" int DAT_00a3e16c;            // at once
extern "C" int DAT_00a3e170;            // one plays
extern "C" int DAT_00a3e174;            // units are heard that aren't seen
extern "C" int DAT_00752670;            // whether units talk
extern "C" int DAT_00752674;            // whether the units' sounds are heard
extern "C" int DAT_00752678;            // how loud, of 255: tracks,
extern "C" int DAT_0075267c;            // the one playing, as it fades,
extern "C" int DAT_00752680;            // the units' sounds,
extern "C" int DAT_00752684;            // what they say,
extern "C" int DAT_00752688;            // what the parts do,
extern "C" int DAT_0075268c;            // the interface
extern "C" int DAT_00752690;            // and the weather
extern "C" int DAT_00745420;            // the game's state: 4 and up, no level is shown
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];   // the clouds: how thick it falls

extern "C" void __stdcall FUN_005fb6c0(float x, float y, float z, float *left, float *right);
extern "C" int __stdcall FUN_00674740(const char *file);
extern "C" int __stdcall FUN_00675630(const char *name);
extern "C" int __stdcall FUN_00675680();

namespace {

platform::Mixer *mixer;
Sound *wind_sound;
Sound *rain_sound;
std::string track_file;                 // the next one's
int64_t faded;                          // the clock as the track was last made quieter

// A sound playing, held as long as it does. Made and let go of only by the
// game's threads: the counts are its own
class PlayedSound : public platform::Source {
public:
    explicit PlayedSound(Sound *sound) : sound(sound)
    {
        sound->field_4++;
        sound->field_28++;
    }
    ~PlayedSound() override
    {
        if (--sound->field_28 == 0)
            sound->FUN_00676910();
        sound->FUN_00676180();
    }
    const int16_t *samples(int from) override { return sound->field_20 + from; }
    int length() override { return sound->field_10; }
    int tail() override { return sound->field_18; }
    bool go_on(int *position) override
    {
        *position = sound->field_14;
        return true;
    }
    const void *identity() override { return sound; }

private:
    Sound *sound;
};

// A track, read as it's played
class PlayedTrack : public platform::Source {
public:
    bool open(const char *path, int rate) { return reader.open(path, rate) && reader.read(&piece); }
    const int16_t *samples(int from) override { return &piece[from * 2]; }
    int length() override { return (int)piece.size() / 2; }
    bool is_track() override { return true; }
    bool go_on(int *position) override
    {
        *position = 0;
        return reader.read(&piece);
    }
    const void *identity() override { return this; }

private:
    platform::TrackReader reader;
    std::vector<int16_t> piece;
};

void give_samples(void *, int16_t *samples, int frames) { mixer->mix(samples, frames); }

}

// --- a sound's slots, but for those of src/soundfiles.cpp -----------------------------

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
    set_vftable(this, &Class_0073cbd4::vftable);
    if (field_20)
        FUN_0071e2bc(field_20);
    field_8.destroy();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- its statics --------------------------------------------------------------------------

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
    return 1;
}

extern "C" void FUN_00671040()
{
    DAT_00a3e150 = add_settings();
}

// The others make what this file has no use for
#define NOTHING(start) extern "C" void start() {}
NOTHING(FUN_00671310)
NOTHING(FUN_00671360)
NOTHING(FUN_006713b0)
NOTHING(FUN_00671400)
NOTHING(FUN_00671450)
NOTHING(FUN_006714a0)
NOTHING(FUN_006714f0)
NOTHING(FUN_00671570)
NOTHING(FUN_006715d0)
NOTHING(FUN_006715e0)
NOTHING(FUN_00671bf0)
NOTHING(FUN_00671c20)

// --- played ----------------------------------------------------------------------------------

// A sound on a channel that's free, or in the place of a quieter one: 1 if it is
extern "C" int __stdcall FUN_00672580(uintptr_t owner, Sound *sound, int left, int right, int again)
{
    if (!sound || !mixer)
        return 0;
    if (!sound->field_24 && !sound->FUN_006765b0())
        return 0;
    return mixer->play(new PlayedSound(sound), owner, left, right, again == 1);
}

// A sound played again and again; if it plays already, only how loud
extern "C" int __stdcall FUN_006724d0(uintptr_t owner, Sound *sound, int left, int right)
{
    if (sound && mixer && mixer->keep(sound, owner, left, right))
        return 1;
    return FUN_00672580(owner, sound, left, right, 1);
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
        FUN_006724d0((uintptr_t)object, sound, DAT_00752680 * volume * left / 51200,  \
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

// The track: the one asked for started once none plays, or the one that
// does made quieter, by 1 of 255 each 5 ms and each frame
static void change_track()
{
    if (mixer->track_plays()) {
        if (DAT_00a3e168) {
            int64_t steps = (platform::clock_now() - faded) / (platform::CLOCK_RATE / 200);
            faded += steps * (platform::CLOCK_RATE / 200);
            DAT_0075267c -= (int)min(steps, (int64_t)255) + 1;
            if (DAT_0075267c <= 0 || DAT_00a3e16c) {
                DAT_0075267c = 0;
                mixer->end_track();
            }
        } else {
            faded = platform::clock_now();
        }
    }
    if (!mixer->track_plays()) {
        DAT_00a3e170 = 0;
        DAT_00a3e168 = 0;
        DAT_00a3e16c = 0;
        if ((DAT_00a3e160 || DAT_00a3e164) && !track_file.empty()) {
            DAT_00a3e164 = 0;
            DAT_0075267c = DAT_00752678 / 2;
            Type_006fe590 path;
            PlayedTrack *track = new PlayedTrack;
            if (track->open(FUN_006f5fb0(&path, track_file.c_str())->chars(), DAT_00a3e158)) {
                DAT_00a3e170 = 1;
                faded = platform::clock_now();
                mixer->play(track, 0, 64, 64, true);
            } else {
                // Not asked for again each frame, as the original does
                platform::log_line("no track %s", track_file.c_str());
                track_file.clear();
                delete track;
            }
            path.destroy();
        }
    }
    mixer->track_volume(DAT_0075267c * 32767 / 255);
}

// A frame's sounds: what's near where the current view looks, the rain and
// the wind
extern "C" void __stdcall FUN_00674190(int start)
{
    if (!DAT_00a3e15c)
        return;
    DAT_00a3e154++;
    mixer->begin_frame(start != 0);
    change_track();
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
                FUN_006724d0(1, rain_sound, volume / 2, -(volume / 2));
            }
        }
        float wind = DAT_00767abc->field_f8 * (1.0f / 15);
        if (wind != 0.0f && DAT_00752690 > 0) {
            int volume = (int)(DAT_00752690 * wind);
            FUN_006724d0(2, wind_sound, volume / 2, volume / 2);
        }
    }
    mixer->end_frame();
    platform::update_sound();
}

// A track to be played next, by its file's name: 0 if there's none such
extern "C" int __stdcall FUN_00674740(const char *file)
{
    if (!DAT_00a3e15c)
        return 0;
    if (DAT_00752678) {
        Type_006fe590 path;
        platform::FileInfo found;
        bool there = platform::file_info(FUN_006f5fb0(&path, file)->chars(), &found);
        path.destroy();
        if (!there)
            return 0;
        track_file = file;
        DAT_00a3e168 = 1;
        DAT_00a3e164 = 1;
    }
    return 1;
}

// --- started and ended ------------------------------------------------------------------------

// So many samples a second; how many sounds at once our mixer plays. The
// original's kinds and what the hardware can do are DirectSound's
extern "C" int __stdcall FUN_00671c50(int speed, int, unsigned, unsigned ours)
{
    if (speed != 44100 && speed != 22050) {
        DAT_00a3e158 = 0;
        return 0;
    }
    DAT_00a3e158 = speed;
    delete mixer;
    mixer = new platform::Mixer((int)ours);
    if (!platform::open_sound(speed, give_samples, 0)) {
        platform::log_line("no sound: %s", platform::last_error());
        delete mixer;
        mixer = 0;
        DAT_00a3e15c = 0;
        return 0;
    }
    DAT_00a3e15c = 1;
    rain_sound = FUN_006762a0("special\\rain.wav");
    wind_sound = FUN_006762a0("special\\wind.wav");
    return 1;
}

extern "C" void FUN_00672360()
{
    platform::close_sound();
    DAT_00a3e15c = 0;
    delete mixer;
    mixer = 0;
    if (rain_sound)
        rain_sound->FUN_00676180();
    if (wind_sound)
        wind_sound->FUN_00676180();
    rain_sound = 0;
    wind_sound = 0;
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
