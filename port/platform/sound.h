// Where the sound goes, and the mixer of the game's channels
// (docs/PLATFORM.md, "The sound").
#ifndef MOON_PLATFORM_SOUND_H
#define MOON_PLATFORM_SOUND_H

#include <stdint.h>
#include <vector>
#include "rates.h"

namespace platform {

// --- the device ----------------------------------------------------------------

// What everything is mixed at, whatever the sounds' own rates: most devices'
const int OUTPUT_RATE = 48000;

// Gives the next samples: left, right, 1.0 the loudest. SDL calls it from a
// thread of its own
typedef void (*GiveSound)(void *argument, float *samples, int frames);

// One at a time. False: there's no device (last_error says why)
bool open_sound(int rate, GiveSound give, void *argument);
void close_sound();                     // and give isn't called any more
// To be called each frame. Headless, nothing else calls give: it's asked here
// for as much as the clock has gone on (a second at most), and what it
// gives goes to where hear_sound says, or nowhere
void update_sound();
void hear_sound(GiveSound heard, void *argument);       // headless only

// --- the mixer --------------------------------------------------------------------

// What a channel plays: samples of one channel or, a track, two
class Source {
public:
    virtual ~Source() = default;
    // So many from this one on, 1.0 the loudest of 16 bits
    virtual void read(int from, int count, float *samples) = 0;
    virtual int length() = 0;           // how many: in this piece of it, for a track
    virtual int rate() = 0;             // how many a second. A track's is the mixer's
    virtual int tail() { return 0; }    // how many of its last aren't played when it goes on
    virtual int again_from() { return 0; }      // where that is, but for a track
    virtual bool is_track() { return false; }
    // Played to its end: from where it goes on. False: it doesn't. A track
    // has its next piece then. Called by the mixer, under its lock
    virtual bool go_on(int *position) = 0;
    virtual const void *identity() = 0; // what it's a playing of
};

// Samples of 16 bits, as the game's files have them
inline void from_16_bits(const int16_t *samples, int count, float *to)
{
    for (int i = 0; i < count; i++)
        to[i] = (float)samples[i] / 32768;
}

const int CHANNELS = 32;

// What the game's channels do, as loud as its own mixer (its 0x687b50) makes
// them. That adds 16 bits up at the sounds' rate, wraps sums that are too large and
// leaves the rest to the device. Here each sound is brought to the mixer's rate
// by itself (rates.h), across the seam as well where it's repeated, and what's
// too loud together is rounded off.
// Each function takes the lock; sources are deleted only by the functions the
// game calls, never by mix.
class Mixer {
public:
    explicit Mixer(int channels = CHANNELS, int rate = OUTPUT_RATE)
        : room(channels < CHANNELS ? channels : CHANNELS), rate(rate) {}
    ~Mixer() { clear(); }

    // A source on a free channel, or in the place of one quieter on both
    // sides: false if there's neither. It's the mixer's either way. Loudness
    // is of 127; of a negative one, only how large it is counts. repeated: until
    // its owner no longer wants it (keep)
    bool play(Source *source, uintptr_t owner, int left, int right, bool repeated);
    // Whether this one plays already: then only its loudness is changed, to
    // the louder of what it's told in a frame unless it's its owner's
    bool keep(const void *identity, uintptr_t owner, int left, int right);

    // A frame's: what's repeated and isn't kept between the two ends. start:
    // what plays from the level before is nobody's and isn't repeated
    void begin_frame(bool start);
    void end_frame();

    // The track: its loudness of 32767, and whether one plays
    void track_volume(int volume);
    void end_track();
    bool track_plays();

    void collect();                     // what has ended deleted
    void clear();
    int playing();

    void mix(float *samples, int frames);

private:
    struct Channel {
        Source *source;
        const RateWeights *weights;     // from its rate to the mixer's
        uintptr_t owner;                // 0: nobody's
        int left, right;
        int position;
        int place;                      // and how far to the next sample: of weights->up
        bool repeated;
        bool heard;                     // still wanted
        bool in_frame;                  // and in this frame
        bool ended;
        bool gone_on;                   // it has been at its end, and is played again

        int end() const { return source->length() - (repeated ? source->tail() : 0); }
    };

    static void advance(Channel &channel, int frames);
    static float sample_at(const Channel &channel, int index);
    const float *samples_for(const Channel &channel, int frames);
    void add(const Channel &channel, float *sums, int frames);

    Channel channels[CHANNELS];
    int count = 0;
    int room;
    int rate;
    std::vector<float> old;             // a channel's samples at its own rate, for those being mixed
    int loudness_of_track = 0;
};

}

#endif
