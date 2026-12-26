// src/sound.cpp and src/trackreader.cpp for the port: the game's functions
// over the platform's mixer, device and track reader. What the original does
// is kept function by function; how its 32 channels reach DirectSound isn't:
// the device asks the mixer for samples, and no thread of the game's plays.
#include <math.h>
#include <memory>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "clock.h"
#include "error.h"
#include "ownsounds.h"
#include "sound.h"
#include "track.h"
#include <windows.h>
#include "../../src/arrays.h"
#include "../../src/console.h"
#include "../../src/index.h"
#include "../../src/lists.h"
#include "../../src/params.h"
#include "../../src/player.h"
#include "../../src/sound.h"
#include "../../src/string.h"
#include "../../src/game.h"
#include "../../src/state.h"
#include "../../src/terrain.h"
#include "../../src/unit.h"
#include "../../src/view.h"

extern "C" int g_sound_settings_added;  // the console has its variables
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

extern "C" void loudness_in_ears(float x, float y, float z, float *left, float *right);
extern "C" int play_track_next(const char *file);
extern "C" int sound_test_command(const char *name);
extern "C" int stop_track_at_once();

namespace {

platform::Mixer *mixer;
Sound *wind_sound;
Sound *rain_sound;
std::string track_file;                 // the next one's
platform::OwnSounds *own_sounds;        // the player's in place of the game's
int64_t faded;                          // the clock as the track was last made quieter

// A sound playing, held as long as it does. Made and let go of only by the
// game's threads: the counts are its own. Its samples stay when it has played,
// until nobody holds it: the original lets go of them and reads the file again
// for the next time, which was a third of the game's thread among many units.
// If the player has another in its place, it's that one's samples that are heard,
// from its start to its end: chosen here, once
class PlayedSound : public platform::Source {
public:
    // object: the parameters' name of what makes it, or ""
    PlayedSound(Sound *sound, const char *object)
        : sound(sound), own(own_sounds ? own_sounds->choose(sound->file_name.chars(), object) : nullptr)
    {
        sound->references++;
        sound->playing_count++;
    }
    ~PlayedSound() override
    {
        sound->playing_count--;
        sound->release_reference();
    }
    void read(int from, int count, float *samples) override
    {
        if (own)
            memcpy(samples, &own->samples[(size_t)from], (size_t)count * sizeof *samples);
        else
            platform::from_16_bits(sound->samples + from, count, samples);
    }
    int length() override { return own ? (int)own->samples.size() : sound->sample_count; }
    int rate() override { return own ? own->rate : g_sample_rate; }
    int again_from() override { return place(sound->loop_start); }
    int tail() override { return place(sound->loop_margin); }
    bool go_on(int *position) override
    {
        *position = again_from();
        return true;
    }
    const void *identity() override { return sound; }

private:
    // A place in the game's sound, in the one that's heard: at the same time
    int place(int sample) { return own ? (int)((int64_t)sample * own->rate / g_sample_rate) : sample; }

    Sound *sound;
    std::shared_ptr<const platform::Wave> own;  // or null
};

// A track, read as it's played
class PlayedTrack : public platform::Source {
public:
    bool open(const char *path) { return reader.open(path, platform::OUTPUT_RATE) && reader.read(&piece); }
    void read(int from, int count, float *samples) override
    {
        platform::from_16_bits(&piece[from * 2], count * 2, samples);
    }
    int length() override { return (int)piece.size() / 2; }
    int rate() override { return platform::OUTPUT_RATE; }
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

void give_samples(void *, float *samples, int frames) { mixer->mix(samples, frames); }

// The player's own sounds looked for, unless they're switched off (--own-sounds, port/runtime/main.cpp)
void find_own_sounds()
{
    if (own_sounds || !platform::own_sounds_wanted())
        return;
    own_sounds = new platform::OwnSounds("U:\\Sounds");
    if (own_sounds->count())
        platform::log_line("sounds in place of the game's: %d, in %s", own_sounds->count(),
                           platform::native_path("U:\\Sounds").c_str());
}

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

static inline int add_settings()
{
    ADDED(Command().set_int_text_function("Sound.Track.Play", play_track_next))
    ADDED(Command().add_int_function("Sound.Track.Stop", stop_track_at_once))
    ADDED(Command().add_int("Sound.Track.Volume", g_track_volume)->limits(0, 255))
    ADDED(Command().add_int("Sound.Track.Loop", g_track_repeats)->limits(0, 1))
    ADDED(Command().add_int("Sound.Talks", g_units_talk)->limits(0, 1))
    ADDED(Command().add_int("Sound.FX", g_unit_sounds_heard)->limits(0, 1))
    ADDED(Command().set_int_text_function("Sound.test", sound_test_command))
    ADDED(Command().add_int("Sound.AllUnitsAudible", g_unseen_units_heard)->limits(0, 1))
    return 1;
}

extern "C" void add_sound_settings()
{
    g_sound_settings_added = add_settings();
}

// The others make what this file has no use for
#define NOTHING(start) extern "C" void start() {}
NOTHING(construct_direct_sound)
NOTHING(construct_mixed_sound_buffer)
NOTHING(construct_primary_sound_buffer)
NOTHING(construct_unused_sound_object)
NOTHING(construct_rain_sound)
NOTHING(construct_wind_sound)
NOTHING(construct_channels)
NOTHING(construct_channels_semaphore)
NOTHING(construct_sound_thread)
NOTHING(construct_track_file)
NOTHING(construct_second_unused_sound_object)
NOTHING(construct_third_unused_sound_object)

// --- played ----------------------------------------------------------------------------------

// A sound on a channel that's free, or in the place of a quieter one: 1 if it is.
// object: the parameters' name of what makes it, for the player's own sounds, or ""
static int play_as_made_by(const char *object, uintptr_t owner, Sound *sound, int left, int right, int again)
{
    if (!sound || !mixer)
        return 0;
    if (!sound->is_loaded && !sound->load_file())
        return 0;
    return mixer->play(new PlayedSound(sound, object), owner, left, right, again == 1);
}

extern "C" int play_on_channel(uintptr_t owner, Sound *sound, int left, int right, int again)
{
    return play_as_made_by("", owner, sound, left, right, again);
}

// A sound played again and again; if it plays already, only how loud
extern "C" int play_repeated(uintptr_t owner, Sound *sound, int left, int right)
{
    if (sound && mixer && mixer->keep(sound, owner, left, right))
        return 1;
    return play_on_channel(owner, sound, left, right, 1);
}

// --- what's heard of the level ---------------------------------------------------------

static inline Sound *one_of(const MessageSoundArray *sounds, int which, unsigned *volume,
                            int lot)
{
    SoundPack *pack = sounds->elements[which].pack;
    return pack ? pack->choose_sound(volume, lot) : 0;
}

// What the parameters call an object, "" for one that's none of theirs
static const char *name_of(const MapObject *object)
{
    if (object->entry_id >= 0x80000000)
        return "";
    const char *name = g_parameters.entry_by_id((int)object->entry_id)->name;
    return name ? name : "";
}

// What an object does heard, by its bits: the first four once each, the
// others for as long as they're set. Those play once for all objects that have
// the same, so they're nobody's in particular
extern "C" void play_object_sounds(MapObject *object, BYTE does, int left, int right)
{
    if (!g_unit_sounds_heard)
        return;
    MessageSoundArray *sounds = object->object_sounds;
    if (!sounds)
        return;
    unsigned volume = 100;
    for (int which = 0; which < 8; which++) {
        if (!(does & 1 << which))
            continue;
        Sound *sound = one_of(sounds, which, &volume, 0);
        int left_volume = g_unit_volume * volume * left / 51200;
        int right_volume = g_unit_volume * volume * right / 51200;
        if (which < 4)
            play_as_made_by(name_of(object), 0, sound, left_volume, right_volume, 0);
        else
            play_repeated((uintptr_t)object, sound, left_volume, right_volume);
    }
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
            if (track->open(find_file_path(&path, track_file.c_str())->chars())) {
                g_track_plays = 1;
                faded = platform::clock_now();
                mixer->play(track, 0, 64, 64, true);
            } else {
                // Not asked for again each frame, as the original does
                platform::log_line("could not play the music file %s", track_file.c_str());
                track_file.clear();
                delete track;
            }
            path.destroy();
        }
    }
    mixer->track_volume(g_playing_track_volume * 32767 / 255);
}

// What a unit and its weapons do heard, as loud as it's near
static void play_unit(CActive *unit)
{
    BYTE does = unit->take_sounds();
    float left, right;
    loudness_in_ears(unit->position.x * (1.0f / 256), unit->position.y * (1.0f / 256),
                     (unit->position.z & 0x1fff) * (1.0f / 256), &left, &right);
    if (does)
        play_object_sounds(unit, does, (int)(left * 127.0f), (int)(right * 127.0f));
    for (int weapon = 0; weapon < 4; weapon++) {
        MapObject *part = unit->child(weapon);
        if (!part)
            continue;
        does = part->take_sounds();
        if (does)
            play_object_sounds(part, does, (int)(left * 127.0f), (int)(right * 127.0f));
    }
}

// The wind, and the rain: by how thick it falls where the view looks, 1 at most
static void play_weather(float rain)
{
    if (g_weather_volume <= 0)
        return;
    if (g_current_level->is_raining() && rain > 0.0f) {
        int volume = (int)(g_weather_volume * rain);
        play_repeated(1, rain_sound, volume / 2, -(volume / 2));
    }
    float wind = g_current_level->wind_strength * (1.0f / 15);
    if (wind != 0.0f) {
        int volume = (int)(g_weather_volume * wind);
        play_repeated(2, wind_sound, volume / 2, volume / 2);
    }
}

// What's heard of the level where the current view looks: some 20 tiles
// around that, by cells of 4 by 4
static void play_level()
{
    const RECT &edges = g_current_level->edges;
    const CameraRecord &camera = g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index];
    int x = (int)camera.look_at[0];
    unsigned from_x = max(x - 20, edges.left) >> 2;
    unsigned to_x = min(x + 24, edges.right) >> 2;
    int y = (int)camera.look_at[1];
    unsigned from_y = max(y - 20, edges.top) >> 2;
    unsigned to_y = min(y + 24, edges.bottom) >> 2;
    WORD player = (WORD)g_interface->get_part()->player->player_bit;
    unsigned layer = camera.layer != 0;
    int clouds = 0;
    for (unsigned column = from_x; column < to_x; column++)
        for (unsigned row = from_y; row < to_y; row++) {
            int index = -1;
            while (List<ByDestructor>::next_live(g_cells[row * GRID_WIDTH + column], index)) {
                MapObject *object = (MapObject *)g_cells[row * GRID_WIDTH + column]->elements[index];
                CActive *unit = (CActive *)object->visit_once(1);
                if (unit && unit->position.z >> 13 == layer
                    && (unit->is_seen_by(player) || g_unseen_units_heard))
                    play_unit(unit);
            }
            for (int a = 0; a < 4; a++)
                for (int b = 0; b < 4; b++)
                    clouds += g_cell_darkness[(int)(row * 4 + b) >> 2][(int)(column * 4 + a) >> 2];
        }
    play_weather((float)clouds / (int)((to_x * 255 * 16 - from_x * 255 * 16) * (to_y - from_y)));
}

// A frame's sounds: the level's, if one is shown, and the track
extern "C" void play_frame_sounds(int start)
{
    if (!g_has_sound)
        return;
    g_sound_frame++;
    mixer->begin_frame(start != 0);
    change_track();
    if (g_game_state < 4 && g_view_index >= 0)
        play_level();
    mixer->end_frame();
    platform::update_sound();
}

// A track to be played next, by its file's name: 0 if there's none such
extern "C" int play_track_next(const char *file)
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

// The sounds' files' samples a second, not what's put out (platform::OUTPUT_RATE);
// how many sounds at once our mixer plays. The original's kinds and what the hardware can do are DirectSound's
extern "C" int start_sound(int speed, int, unsigned, unsigned ours)
{
    if (speed != 44100 && speed != 22050) {
        g_sample_rate = 0;
        return 0;
    }
    g_sample_rate = speed;
    delete mixer;
    mixer = new platform::Mixer((int)ours);
    if (!platform::open_sound(platform::OUTPUT_RATE, give_samples, 0)) {
        platform::log_line("could not open a sound device: %s", platform::last_error());
        delete mixer;
        mixer = 0;
        g_has_sound = 0;
        return 0;
    }
    g_has_sound = 1;
    find_own_sounds();
    rain_sound = load_sound("special\\rain.wav");
    wind_sound = load_sound("special\\wind.wav");
    return 1;
}

extern "C" void shut_down_sound()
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

// One of a voice's sounds for a message, at a volume of 255 the player has set
static int say(MessageSoundArray *voice, int message, int lot, int setting)
{
    if (!g_has_sound)
        return 0;
    if (!g_units_talk || !setting)
        return 1;
    unsigned volume = 0;
    Sound *sound = one_of(voice, message, &volume, lot);
    volume = setting * volume / 200;
    return play_on_channel(0, sound, volume, volume, 0);
}

extern "C" int say_unit_message(int, MessageSoundArray *voice, int message, int lot)
{
    return say(voice, message, lot, g_speech_volume);
}

extern "C" int say_part_message(MessageSoundArray *voice, int message)
{
    return say(voice, message, 0, g_effects_volume);
}

// A file played again and again, for a test
extern "C" int sound_test_command(const char *name)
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
extern "C" int stop_track_at_once()
{
    g_track_to_stop = 1;
    g_track_to_stop_at_once = 1;
    g_track_to_start = 0;
    return 1;
}

// A sound of the interface's
extern "C" int play_sound(Sound *sound)
{
    if (!g_has_sound)
        return 0;
    return play_on_channel(0, sound, g_interface_volume / 2, g_interface_volume / 2, 0);
}

// A sound at one of the six volumes the player has set
extern "C" void play_sound_of_kind(Sound *sound, int kind)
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
