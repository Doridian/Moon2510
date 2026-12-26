#include "test.h"
#include "../clock.h"
#include "../sound.h"
#include <math.h>
#include <stdio.h>
#include <vector>

using namespace platform;

namespace {

int alive;

struct Tone : Source {
    Tone(const void *name, int count, int value, int back = -1, int last = 0)
        : name(name), data(count, (int16_t)value), back(back), last(last) { alive++; }
    ~Tone() override { alive--; }
    void read(int from, int count, float *samples) override { from_16_bits(&data[from], count, samples); }
    int length() override { return (int)data.size(); }
    int rate() override { return speed; }
    int again_from() override { return back; }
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
    int speed = OUTPUT_RATE;
};

// Pieces of 10, 20, 30 stereo samples of 1, 2, 3 thousand
struct Track : Source {
    Track() { alive++; go_on(nullptr); }
    ~Track() override { alive--; }
    void read(int from, int count, float *samples) override { from_16_bits(&data[from * 2], count * 2, samples); }
    int length() override { return (int)data.size() / 2; }
    int rate() override { return OUTPUT_RATE; }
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

// What 127 makes of a sample of 16 bits, as the original's mixer reckons it
double loud(int value, int of = 127)
{
    int factor = of * 255 / 2;
    return (double)value * factor / 65536 / 32768;
}

bool is(float sample, double wanted) { return fabs(sample - wanted) < 1e-6; }

void count_frames(void *argument, float *, int frames) { *(int *)argument += frames; }
void mix_from(void *argument, float *samples, int frames) { ((Mixer *)argument)->mix(samples, frames); }

const double PI = 3.14159265358979323846;

// How far what's mixed is from a tone, or from nothing if the tone isn't to
// be heard, of the loudness it should have: in pieces of any size
double off_by(Tone *sound, bool repeated, int height, bool heard, int frames)
{
    double loudest = loud(16384);
    Mixer mixer;
    mixer.begin_frame(false);
    mixer.play(sound, 7, 127, 127, repeated);
    mixer.end_frame();
    std::vector<float> made((size_t)frames * 2);
    for (int at = 0, size = 1; at < frames; at += size, size = std::min(size % 700 + 97, frames - at))
        mixer.mix(&made[(size_t)at * 2], size);
    double off = 0;
    // (before its start there's nothing, which isn't the tone)
    for (int at = 200; at < frames; at++) {
        double wanted = heard ? loudest * sin(2 * PI * height * at / OUTPUT_RATE) : 0;
        off = std::max(off, fabs(made[(size_t)at * 2] - wanted) / loudest);
    }
    return off;
}

Tone *tone(int rate, int height, int count, int back = -1)
{
    Tone *made = new Tone(nullptr, count, 0, back);
    made->speed = rate;
    for (int i = 0; i < count; i++)
        made->data[(size_t)i] = (int16_t)lrint(16384 * sin(2 * PI * height * i / rate));
    return made;
}

void test_rates()
{
    // Another rate's sound keeps its tones and their loudness; from a higher
    // one, what's too high for the mixer's is gone
    static const struct { int rate, height; bool heard; } tones[] = {
        {22050, 440, true}, {22050, 9900, true}, {44100, 10000, true}, {11025, 3000, true}, {48000, 15000, true},
        {96000, 15000, true}, {96000, 30000, false}, {192000, 40000, false},
    };
    for (const auto &one : tones) {
        double off = off_by(tone(one.rate, one.height, one.rate), false, one.height, one.heard, OUTPUT_RATE - 200);
        if (off > 0.002)
            printf("%d a second, %d Hz: off by %g\n", one.rate, one.height, off);
        CHECK(off <= 0.002);
    }
    // Played again and again, whole waves of it, the seam isn't to be heard:
    // a tenth of a second 40 times over, and one shorter than the filter
    CHECK(off_by(tone(22050, 1000, 2205, 0), true, 1000, true, 4 * OUTPUT_RATE) <= 0.002);
    CHECK(off_by(tone(22050, 2205, 20, 0), true, 2205, true, OUTPUT_RATE) <= 0.002);
    // And it's as long as before: a second's sound ends within a sample of a second
    Mixer mixer;
    std::vector<float> second((size_t)OUTPUT_RATE * 2);
    mixer.play(tone(22050, 440, 22050), 0, 127, 127, false);
    mixer.mix(second.data(), OUTPUT_RATE - 1);
    CHECK(mixer.playing() == 1);
    mixer.mix(second.data(), 1);
    CHECK(!mixer.playing());
}

}

void test_mixer()
{
    int a, b, c;
    float out[200 * 2];
    {
        Mixer mixer(2);
        mixer.mix(out, 200);
        CHECK(!out[0] && !out[399]);
        CHECK(mixer.play(new Tone(&a, 50, 10000), 0, 127, 60, false));
        CHECK(mixer.play(new Tone(&b, 100, -8000), 0, 20, -20, false));
        // full: one takes a place only if it's louder on both sides
        CHECK(!mixer.play(new Tone(&c, 100, 1), 0, 100, -16, false) && alive == 2);
        mixer.mix(out, 200);
        CHECK(is(out[0], loud(10000) + loud(-8000, 20)));
        CHECK(is(out[99], loud(10000, 60) + loud(-8000, 20)));
        CHECK(is(out[100], loud(-8000, 20)) && is(out[199], loud(-8000, 20)) && !out[200]);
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
        CHECK(is(out[399], loud(4000)) && mixer.playing() == 1);
        mixer.begin_frame(false);
        CHECK(mixer.keep(&a, 8, 30, 50));       // another's: the louder of the two,
        CHECK(mixer.keep(&a, 7, 40, 40));       // and its owner's word
        CHECK(mixer.keep(&a, 8, 30, 50));
        mixer.end_frame();
        mixer.mix(out, 1);
        CHECK(is(out[0], loud(4000, 40)) && is(out[1], loud(4000, 50)));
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
        const double quarter = 0.25 / 32768;
        CHECK(is(out[0], 1000 * quarter) && is(out[19], 1000 * quarter) && is(out[20], 2000 * quarter)
              && is(out[59], 2000 * quarter));
        CHECK(is(out[60], 3000 * quarter) && is(out[119], 3000 * quarter) && !out[120] && !mixer.track_plays());
        mixer.play(new Track, 0, 64, 64, true);
        mixer.end_track();
        CHECK(!alive);
        // Two of the loudest are added up as they are, many are kept within 1
        for (int i = 0; i < 2; i++)
            mixer.play(new Tone(&a, 1, -32767), 0, 127, 127, false);
        mixer.mix(out, 1);
        CHECK(is(out[0], 2 * loud(-32767)));
        for (int i = 0; i < 40; i++)
            mixer.play(new Tone(&a, 100, 32767), 0, 127, 127, false);
        CHECK(mixer.playing() == 32);
        mixer.mix(out, 10);
        CHECK(out[0] <= 1 && out[0] > 0.999);
    }
    CHECK(!alive);
    test_rates();
    CHECK(!alive);

    // The device that's none: as much as the clock has gone on
    clock_mode(ClockMode::Stepped);
    Mixer mixer;
    int heard = 0;
    hear_sound(count_frames, &heard);
    CHECK(open_sound(OUTPUT_RATE, mix_from, &mixer));
    clock_step(CLOCK_RATE / 2);
    update_sound();
    CHECK(heard == OUTPUT_RATE / 2);
    clock_step(CLOCK_RATE * 60);
    update_sound();
    CHECK(heard == OUTPUT_RATE * 3 / 2);
    close_sound();
    clock_step(CLOCK_RATE);
    update_sound();
    CHECK(heard == OUTPUT_RATE * 3 / 2);
    hear_sound(nullptr, nullptr);
}
