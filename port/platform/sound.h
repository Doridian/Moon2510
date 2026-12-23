// Where the sound goes, and the mixer of the game's channels
// (docs/PLATFORM.md, "The sound").
#ifndef MOON_PLATFORM_SOUND_H
#define MOON_PLATFORM_SOUND_H

#include <stdint.h>

namespace platform {

// --- the device ----------------------------------------------------------------

// Gives the next samples: left, right, 16 bits each. SDL calls it from a
// thread of its own
typedef void (*GiveSound)(void *argument, int16_t *samples, int frames);

// One at a time. False: there's no device (last_error says why)
bool open_sound(int rate, GiveSound give, void *argument);
void close_sound();                     // and give isn't called any more
// To be called each frame. Headless, nothing else calls give: it's asked here
// for as much as the clock has gone on (a second at most), and what it
// gives goes to where hear_sound says, or nowhere
void update_sound();
void hear_sound(GiveSound heard, void *argument);       // headless only

// --- the mixer --------------------------------------------------------------------

// What a channel plays: samples of 16 bits, one channel or, a track, two
class Source {
public:
    virtual ~Source() = default;
    virtual const int16_t *samples(int from) = 0;       // from this one on
    virtual int length() = 0;           // how many: in this piece of it, for a track
    virtual int tail() { return 0; }    // how many of its last aren't played when it goes on
    virtual bool is_track() { return false; }
    // Played to its end: from where it goes on. False: it doesn't. A track
    // has its next piece then. Called by the mixer, under its lock
    virtual bool go_on(int *position) = 0;
    virtual const void *identity() = 0; // what it's a playing of
};

const int CHANNELS = 32;

// What the game's channels do, sample for sample as its own mixer (its
// 0x672b00) but for sums too large, which are limited here and wrapped there.
// Each function takes the lock; sources are deleted only by the functions the
// game calls, never by mix.
class Mixer {
public:
    explicit Mixer(int channels = CHANNELS) : room(channels < CHANNELS ? channels : CHANNELS) {}
    ~Mixer() { clear(); }

    // A source on a free channel, or in the place of one quieter on both
    // sides: false if there's neither. It's the mixer's either way. Loudness
    // is of 127, negative with its side's samples turned over. repeated: until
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

    void mix(int16_t *samples, int frames);

private:
    struct Channel {
        Source *source;
        uintptr_t owner;                // 0: nobody's
        int left, right;
        int position;
        bool repeated;
        bool heard;                     // still wanted
        bool in_frame;                  // and in this frame
        bool ended;

        int end() const { return source->length() - (repeated ? source->tail() : 0); }
    };

    void advance(Channel &channel, int frames);

    Channel channels[CHANNELS];
    int count = 0;
    int room;
    int loudness_of_track = 0;
};

}

#endif
