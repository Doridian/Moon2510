#include "test.h"
#include "../clock.h"
#include "../sound.h"
#include <vector>

using namespace platform;

namespace {

int alive;

struct Tone : Source {
    Tone(const void *name, int count, int value, int back = -1, int last = 0)
        : name(name), data(count, (int16_t)value), back(back), last(last) { alive++; }
    ~Tone() override { alive--; }
    const int16_t *samples(int from) override { return &data[from]; }
    int length() override { return (int)data.size(); }
    int tail() override { return last; }
    bool go_on(int *position) override
    {
        *position = back;
        return back >= 0;
    }
    const void *identity() override { return name; }

    const void *name;
    std::vector<int16_t> data;
    int back, last;
};

// Pieces of 10, 20, 30 stereo samples of 1, 2, 3 thousand
struct Track : Source {
    Track() { alive++; go_on(nullptr); }
    ~Track() override { alive--; }
    const int16_t *samples(int from) override { return &data[from * 2]; }
    int length() override { return (int)data.size() / 2; }
    bool is_track() override { return true; }
    bool go_on(int *position) override
    {
        if (++piece == 4)
            return false;
        data.assign(piece * 20, (int16_t)(piece * 1000));
        if (position)
            *position = 0;
        return true;
    }
    const void *identity() override { return this; }

    std::vector<int16_t> data;
    int piece = 0;
};

// What 127 makes of a sample, as the original's mixer reckons it
int loud(int value, int of = 127) { return value * (of * 255 / 2) >> 16; }

void count_frames(void *argument, int16_t *, int frames) { *(int *)argument += frames; }
void mix_from(void *argument, int16_t *samples, int frames) { ((Mixer *)argument)->mix(samples, frames); }

}

void test_mixer()
{
    int a, b, c;
    int16_t out[200 * 2];
    {
        Mixer mixer(2);
        mixer.mix(out, 200);
        CHECK(!out[0] && !out[399]);
        CHECK(mixer.play(new Tone(&a, 50, 10000), 0, 127, 60, false));
        CHECK(mixer.play(new Tone(&b, 100, -8000), 0, 20, -20, false));
        // full: one takes a place only if it's louder on both sides
        CHECK(!mixer.play(new Tone(&c, 100, 1), 0, 100, -16, false) && alive == 2);
        mixer.mix(out, 200);
        CHECK(out[0] == ((10000 * (127 * 255 / 2) - 8000 * (20 * 255 / 2)) >> 16));
        CHECK(out[99] == ((10000 * (60 * 255 / 2) - 8000 * (20 * 255 / 2)) >> 16));
        CHECK(out[100] == loud(-8000, 20) && out[199] == loud(-8000, 20) && !out[200]);
        CHECK(!mixer.playing());
        CHECK(alive == 2);              // until the game asks for something
        CHECK(mixer.play(new Tone(&a, 10, 1), 0, 10, 10, false) && alive == 1);
        CHECK(mixer.play(new Tone(&b, 10, 1), 0, 50, 50, false));
        CHECK(mixer.play(new Tone(&c, 10, 1), 0, 16, 16, false) && alive == 2);
        CHECK(!mixer.keep(&a, 0, 1, 1) && mixer.keep(&c, 0, 1, 1));
    }
    CHECK(!alive);
    {
        // Again and again from its 20th to its 80th, for as long as it's kept
        Mixer mixer;
        mixer.begin_frame(false);
        CHECK(!mixer.keep(&a, 7, 127, 127));
        CHECK(mixer.play(new Tone(&a, 100, 4000, 20, 20), 7, 127, 127, true));
        mixer.end_frame();
        mixer.mix(out, 200);
        CHECK(out[399] == loud(4000) && mixer.playing() == 1);
        mixer.begin_frame(false);
        CHECK(mixer.keep(&a, 8, 30, 50));       // another's: the louder of the two,
        CHECK(mixer.keep(&a, 7, 40, 40));       // and its owner's word
        CHECK(mixer.keep(&a, 8, 30, 50));
        mixer.end_frame();
        mixer.mix(out, 1);
        CHECK(out[0] == loud(4000, 40) && out[1] == loud(4000, 50));
        mixer.begin_frame(false);
        mixer.end_frame();              // not kept: it ends where it would go back
        mixer.mix(out, 200);
        CHECK(out[0] && !out[399] && !mixer.playing());
        // a level's start lets go of what's repeated
        mixer.play(new Tone(&a, 100, 4000, 0, 0), 7, 127, 127, true);
        mixer.begin_frame(true);
        mixer.end_frame();
        mixer.mix(out, 200);
        CHECK(out[199] && !out[200] && !mixer.playing());
    }
    CHECK(!alive);
    {
        Mixer mixer;
        mixer.track_volume(16384);
        CHECK(!mixer.track_plays());
        mixer.play(new Track, 0, 64, 64, true);
        CHECK(mixer.track_plays());
        mixer.mix(out, 200);
        CHECK(out[0] == 250 && out[19] == 250 && out[20] == 500 && out[59] == 500);
        CHECK(out[60] == 750 && out[119] == 750 && !out[120] && !mixer.track_plays());
        mixer.play(new Track, 0, 64, 64, true);
        mixer.end_track();
        CHECK(!alive);
        // Too loud together: limited
        for (int i = 0; i < 40; i++)
            mixer.play(new Tone(&a, 100, 32767), 0, 127, 127, false);
        CHECK(mixer.playing() == 32);
        mixer.mix(out, 10);
        CHECK(out[0] == 32767);
    }
    CHECK(!alive);

    // The device that's none: as much as the clock has gone on
    clock_mode(ClockMode::Stepped);
    Mixer mixer;
    int heard = 0;
    hear_sound(count_frames, &heard);
    CHECK(open_sound(22050, mix_from, &mixer));
    clock_step(CLOCK_RATE / 2);
    update_sound();
    CHECK(heard == 11025);
    clock_step(CLOCK_RATE * 60);
    update_sound();
    CHECK(heard == 11025 + 22050);
    close_sound();
    clock_step(CLOCK_RATE);
    update_sound();
    CHECK(heard == 11025 + 22050);
    hear_sound(nullptr, nullptr);
}
