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
extern "C" int g_sound_frame;           // the frames
extern "C" int g_has_sound;             // whether there's sound
extern "C" int g_track_repeats;         // the track is played again when it ends
extern "C" int g_track_to_start;        // a track is to start
extern "C" int g_track_to_stop;         // the one playing is to stop,
extern "C" int g_track_to_stop_at_once;  // at once
extern "C" int g_track_plays;           // one plays
extern "C" int g_unseen_units_heard;    // units are heard that aren't seen
extern "C" int g_units_talk;            // whether units talk
extern "C" int g_unit_sounds_heard;     // whether the units' sounds are heard
extern "C" int g_track_volume;          // how loud, of 255: tracks,
extern "C" int g_playing_track_volume;  // the one playing, as it fades,
extern "C" int g_unit_volume;           // the units' sounds,
extern "C" int g_speech_volume;         // what they say,
extern "C" int g_effects_volume;        // what the parts do,
extern "C" int g_interface_volume;      // the interface
extern "C" int g_weather_volume;        // and the weather
extern "C" int g_game_state;            // the game's state: 4 and up, no level is shown
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];  // the clouds: how thick it falls

extern "C" void __stdcall FUN_005fb6c0(float x, float y, float z, float *left, float *right);
extern "C" int __stdcall play_track_next(const char *file);
extern "C" int __stdcall FUN_00675630(const char *name);
extern "C" int __stdcall stop_track_at_once();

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
        sound->references++;
        sound->playing_count++;
    }
    ~PlayedSound() override
    {
        if (--sound->playing_count == 0)
            sound->free_samples();
        sound->release_reference();
    }
    const int16_t *samples(int from) override { return sound->samples + from; }
    int length() override { return sound->sample_count; }
    int tail() override { return sound->loop_margin; }
    bool go_on(int *position) override
    {
        *position = sound->loop_start;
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
    set_vftable(this, &SoundSamples::vftable);
    if (samples)
        deallocate(samples);
    file_name.destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- its statics --------------------------------------------------------------------------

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
    ADDED(Command().set_int_text_function("Sound.test", FUN_00675630))
    ADDED(Command().add_int("Sound.AllUnitsAudible", g_unseen_units_heard)->limits(0, 1))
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
extern "C" int __stdcall play_on_channel(uintptr_t owner, Sound *sound, int left, int right, int again)
{
    if (!sound || !mixer)
        return 0;
    if (!sound->is_loaded && !sound->load_file())
        return 0;
    return mixer->play(new PlayedSound(sound), owner, left, right, again == 1);
}

// A sound played again and again; if it plays already, only how loud
extern "C" int __stdcall play_repeated(uintptr_t owner, Sound *sound, int left, int right)
{
    if (sound && mixer && mixer->keep(sound, owner, left, right))
        return 1;
    return play_on_channel(owner, sound, left, right, 1);
}

// --- what's heard of the level ---------------------------------------------------------

static __forceinline Sound *one_of(const MessageSoundArray *sounds, int which, unsigned *volume,
                                   int lot)
{
    SoundPack *pack = sounds->elements[which].pack;
    return pack ? pack->choose_sound(volume, lot) : 0;
}

// What an object does heard, by its bits: the first four once each, the
// others for as long as they're set
extern "C" void __stdcall play_object_sounds(MapObject *object, BYTE does, int left, int right)
{
    if (!g_unit_sounds_heard)
        return;
    MessageSoundArray *sounds = object->message_sounds;
    if (!sounds)
        return;
    unsigned volume = 100;
#define ONCE(bit, which)                                                        \
    if (does & bit) {                                                           \
        Sound *sound = one_of(sounds, which, &volume, 0);                       \
        play_on_channel(0, sound, g_unit_volume * volume * left / 51200,        \
                        g_unit_volume * volume * right / 51200, 0);             \
    }
#define ALL_ALONG(bit, which)                                                   \
    if (does & bit) {                                                           \
        Sound *sound = one_of(sounds, which, &volume, 0);                       \
        play_repeated((uintptr_t)object, sound, g_unit_volume * volume * left / 51200, \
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

// The track: the one asked for started once none plays, or the one that
// does made quieter, by 1 of 255 each 5 ms and each frame
static void change_track()
{
    if (mixer->track_plays()) {
        if (g_track_to_stop) {
            int64_t steps = (platform::clock_now() - faded) / (platform::CLOCK_RATE / 200);
            faded += steps * (platform::CLOCK_RATE / 200);
            g_playing_track_volume -= (int)min(steps, (int64_t)255) + 1;
            if (g_playing_track_volume <= 0 || g_track_to_stop_at_once) {
                g_playing_track_volume = 0;
                mixer->end_track();
            }
        } else {
            faded = platform::clock_now();
        }
    }
    if (!mixer->track_plays()) {
        g_track_plays = 0;
        g_track_to_stop = 0;
        g_track_to_stop_at_once = 0;
        if ((g_track_repeats || g_track_to_start) && !track_file.empty()) {
            g_track_to_start = 0;
            g_playing_track_volume = g_track_volume / 2;
            ByteText path;
            PlayedTrack *track = new PlayedTrack;
            if (track->open(find_file_path(&path, track_file.c_str())->chars(), g_sample_rate)) {
                g_track_plays = 1;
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
    mixer->track_volume(g_playing_track_volume * 32767 / 255);
}

// A frame's sounds: what's near where the current view looks, the rain and
// the wind
extern "C" void __stdcall play_frame_sounds(int start)
{
    if (!g_has_sound)
        return;
    g_sound_frame++;
    mixer->begin_frame(start != 0);
    change_track();
    if (g_game_state < 4 && g_view_index >= 0) {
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
                        BYTE does = unit->FUN_00477850();
                        float left, right;
                        FUN_005fb6c0(unit->position.x * (1.0f / 256),
                                     unit->position.y * (1.0f / 256),
                                     (unit->position.z & 0x1fff) * (1.0f / 256), &left,
                                     &right);
                        if (does)
                            play_object_sounds(unit, does, (int)(left * 127.0f), (int)(right * 127.0f));
                        for (int weapon = 0; weapon < 4; weapon++) {
                            MapObject *part = unit->child(weapon);
                            if (part) {
                                does = part->FUN_00477850();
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
        if (g_current_level->FUN_00568110() && g_weather_volume > 0) {
            float rain = (float)clouds / (int)((to_x * 255 * 16 - from_x * 255 * 16) * (to_y - from_y));
            if (rain > 0.0f) {
                int volume = (int)(g_weather_volume * rain);
                play_repeated(1, rain_sound, volume / 2, -(volume / 2));
            }
        }
        float wind = g_current_level->wind_strength * (1.0f / 15);
        if (wind != 0.0f && g_weather_volume > 0) {
            int volume = (int)(g_weather_volume * wind);
            play_repeated(2, wind_sound, volume / 2, volume / 2);
        }
    }
    mixer->end_frame();
    platform::update_sound();
}

// A track to be played next, by its file's name: 0 if there's none such
extern "C" int __stdcall play_track_next(const char *file)
{
    if (!g_has_sound)
        return 0;
    if (g_track_volume) {
        ByteText path;
        platform::FileInfo found;
        bool there = platform::file_info(find_file_path(&path, file)->chars(), &found);
        path.destroy();
        if (!there)
            return 0;
        track_file = file;
        g_track_to_stop = 1;
        g_track_to_start = 1;
    }
    return 1;
}

// --- started and ended ------------------------------------------------------------------------

// So many samples a second; how many sounds at once our mixer plays. The
// original's kinds and what the hardware can do are DirectSound's
extern "C" int __stdcall start_sound(int speed, int, unsigned, unsigned ours)
{
    if (speed != 44100 && speed != 22050) {
        g_sample_rate = 0;
        return 0;
    }
    g_sample_rate = speed;
    delete mixer;
    mixer = new platform::Mixer((int)ours);
    if (!platform::open_sound(speed, give_samples, 0)) {
        platform::log_line("no sound: %s", platform::last_error());
        delete mixer;
        mixer = 0;
        g_has_sound = 0;
        return 0;
    }
    g_has_sound = 1;
    rain_sound = load_sound("special\\rain.wav");
    wind_sound = load_sound("special\\wind.wav");
    return 1;
}

extern "C" void FUN_00672360()
{
    platform::close_sound();
    g_has_sound = 0;
    delete mixer;
    mixer = 0;
    if (rain_sound)
        rain_sound->release_reference();
    if (wind_sound)
        wind_sound->release_reference();
    rain_sound = 0;
    wind_sound = 0;
}

// --- what the rest of the game calls ---------------------------------------------------------

extern "C" int __stdcall say_unit_message(int, MessageSoundArray *voice, int message, int lot)
{
    if (!g_has_sound)
        return 0;
    if (!g_units_talk || !g_speech_volume)
        return 1;
    unsigned volume;
    Sound *sound = one_of(voice, message, &volume, lot);
    volume = g_speech_volume * volume / 200;
    return play_on_channel(0, sound, volume, volume, 0);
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
    return play_on_channel(0, sound, volume, volume, 0);
}

// A file played again and again, for a test
extern "C" int __stdcall FUN_00675630(const char *name)
{
    if (!g_has_sound)
        return 0;
    Sound *sound = load_sound(name);
    sound->loop_margin = 110248;
    sound->loop_start = 110248;
    int played = play_on_channel(0, sound, 127, 127, 1);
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
    return play_on_channel(0, sound, g_interface_volume / 2, g_interface_volume / 2, 0);
}

// A sound at one of the six volumes the player has set
extern "C" void __stdcall LS_00689fb0(Sound *sound, int kind)
{
    int volume = 0;
    switch (kind) {
    case 0:
        volume = g_track_volume / 2;
        break;
    case 1:
        volume = g_unit_volume / 2;
        break;
    case 2:
        volume = g_speech_volume / 2;
        break;
    case 3:
        volume = g_effects_volume / 2;
        break;
    case 4:
        volume = g_interface_volume / 2;
        break;
    case 5:
        volume = g_weather_volume / 2;
        break;
    }
    play_on_channel(0, sound, volume, volume, 0);
}
