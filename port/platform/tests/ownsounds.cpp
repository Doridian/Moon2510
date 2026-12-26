#include "test.h"
#include "../files.h"
#include "../ownsounds.h"
#include "../sound.h"
#include <math.h>
#include <set>
#include <string.h>
#include <sys/stat.h>
#include <vector>

using namespace platform;

namespace {

void put(std::vector<uint8_t> *file, uint32_t value, int bytes)
{
    for (int i = 0; i < bytes; i++)
        file->push_back((uint8_t)(value >> (8 * i)));
}

void put(std::vector<uint8_t> *file, const char *text) { file->insert(file->end(), text, text + 4); }

// A WAV file of these samples, each as its bits are
std::vector<uint8_t> wave_file(int rate, int coding, int channels, int bits, const std::vector<uint32_t> &samples)
{
    std::vector<uint8_t> file;
    uint32_t size = (uint32_t)samples.size() * (uint32_t)bits / 8;
    put(&file, "RIFF");
    put(&file, 4 + 8 + 16 + 8 + 3 + 1 + 8 + size, 4);
    put(&file, "WAVE");
    put(&file, "fmt ");
    put(&file, 16, 4);
    put(&file, (uint32_t)coding, 2);
    put(&file, (uint32_t)channels, 2);
    put(&file, (uint32_t)rate, 4);
    put(&file, (uint32_t)(rate * channels * bits / 8), 4);
    put(&file, (uint32_t)(channels * bits / 8), 2);
    put(&file, (uint32_t)bits, 2);
    put(&file, "note");                 // a part that's none of ours, of an odd size
    put(&file, 3, 4);
    put(&file, 0, 4);
    put(&file, "data");
    put(&file, size, 4);
    for (uint32_t sample : samples)
        put(&file, sample, bits / 8);
    return file;
}

uint32_t bits_of(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

bool reads(const std::vector<uint8_t> &file, int rate, const std::vector<float> &wanted)
{
    Wave wave;
    std::string why;
    if (!read_wave(file, &wave, &why) || wave.rate != rate || wave.samples.size() != wanted.size())
        return false;
    for (size_t i = 0; i < wanted.size(); i++)
        if (fabs(wave.samples[i] - wanted[i]) > 1e-6f)
            return false;
    return true;
}

bool refused(const std::vector<uint8_t> &file)
{
    Wave wave;
    std::string why;
    return !read_wave(file, &wave, &why) && !why.empty();
}

void write(const std::string &path, const std::vector<uint8_t> &data)
{
    for (size_t at = path.find('/', test_directory.size() + 1); at != std::string::npos; at = path.find('/', at + 1))
        mkdir(path.substr(0, at).c_str(), 0777);
    FILE *file = fopen(path.c_str(), "wb");
    CHECK(file);
    if (!file)
        return;
    fwrite(data.data(), 1, data.size(), file);
    fclose(file);
}

// The first sample of what's chosen, or 0 for the game's own
float first_of(OwnSounds *sounds, const char *name, const char *object = "")
{
    std::shared_ptr<const Wave> wave = sounds->choose(name, object);
    return wave ? wave->samples[0] : 0;
}

// Whether these are what's heard, and nothing else: each now and then, none twice
// in a row, and with more than two not in a round
bool take_turns(OwnSounds *sounds, const char *name, const char *object, const std::set<float> &wanted)
{
    std::set<float> heard;
    std::set<std::pair<float, float>> after;
    float last = -1;
    for (int i = 0; i < 200; i++) {
        float now = first_of(sounds, name, object);
        if (now == last)
            return false;
        after.insert({last, now});
        heard.insert(now);
        last = now;
    }
    size_t count = wanted.size();
    return heard == wanted && after.size() == 1 + count * (count - 1);      // each after each other
}

}

void test_ownsounds()
{
    CHECK(reads(wave_file(22050, 1, 1, 16, {0x4000, 0x8000, 0}), 22050, {0.5f, -1, 0}));
    CHECK(reads(wave_file(48000, 1, 1, 24, {0x400000, 0x800000}), 48000, {0.5f, -1}));
    CHECK(reads(wave_file(44100, 1, 1, 32, {0x40000000, 0x80000000}), 44100, {0.5f, -1}));
    CHECK(reads(wave_file(8000, 1, 1, 8, {192, 0, 128}), 8000, {0.5f, -1, 0}));
    CHECK(reads(wave_file(96000, 3, 1, 32, {bits_of(0.25f), bits_of(-1.5f)}), 96000, {0.25f, -1.5f}));
    CHECK(reads(wave_file(48000, 1, 2, 16, {0x4000, 0, 0x4000, 0x4000}), 48000, {0.25f, 0.5f}));       // two channels made one
    CHECK(refused(wave_file(48000, 1, 3, 16, {0, 0, 0})) && refused(wave_file(47999, 1, 1, 16, {0})));
    CHECK(refused(wave_file(48000, 2, 1, 16, {0})) && refused(wave_file(48000, 3, 1, 32, {bits_of(NAN)})));
    CHECK(refused(wave_file(48000, 1, 1, 16, {})) && refused({}));
    // Cut short anywhere, and each byte another: refused or read, never past its end
    std::vector<uint8_t> whole = wave_file(48000, 1, 1, 16, {1, 2, 3, 4});
    for (size_t size = 0; size < whole.size(); size++) {
        Wave wave;
        std::string why;
        bool read = read_wave(std::vector<uint8_t>(whole.begin(), whole.begin() + (long)size), &wave, &why);
        CHECK(!read || (wave.samples.size() < 4 && wave.samples[0] > 0));
        for (int value : {0, 1, 0x7f, 0xff}) {
            std::vector<uint8_t> other = whole;
            other[size] = (uint8_t)value;
            Wave another;
            read_wave(other, &another, &why);
        }
    }

    // Found by the game's names: what's in no collection first, then the first of those
    std::string user = test_directory + "/user", sounds = user + "/Sounds/";
    mkdir((test_directory + "/install").c_str(), 0777);
    auto made = [](uint32_t value) { return wave_file(48000, 1, 1, 16, {value}); };
    write(sounds + "Sht/One.WAV", made(0x1000));
    write(sounds + "Better/Sht/one.wav", made(0x2000));
    write(sounds + "Better/Sht/two.wav", made(0x3000));
    write(sounds + "Later/Sht/two.wav", made(0x4000));
    write(sounds + "Later/Sht/three.wav", {1, 2, 3});
    write(sounds + "Sht/four.txt", made(0x1000));
    CHECK(files_start(test_directory + "/install", user));
    OwnSounds own("U:\\Sounds"), none("U:\\Nothing");
    CHECK(own.count() == 5 && none.count() == 0 && !none.choose("Sht\\one.wav", "EDWEQ1"));
    CHECK(first_of(&own, "sht\\ONE.wav") == 0.125f && first_of(&own, "Sht/two.wav") == 0.375f);
    CHECK(!own.choose("Sht\\three.wav", "") && !own.choose("Sht\\three.wav", "") && !own.choose("Sht\\four.wav", "")
          && !own.choose("", ""));
    CHECK(own.choose("Sht\\one.wav", "") == own.choose("Sht\\one.wav", "EDWEQ1"));     // read once

    // Those of some objects: the longest name that fits, then the one for all, then the game's
    sounds = user + "/Whose/";
    write(sounds + "Sht/dz_d.wav", made(0x1000));
    write(sounds + "Sht/DZ_D@edweq.WAV", made(0x2000));
    write(sounds + "Better/Sht/dz_d@EDWEQ.wav", made(0x7000));
    write(sounds + "Better/Sht/dz_d@EDWEQ2.wav", made(0x3000));
    write(sounds + "Better/Sht/dz_d@UCS.wav", {1, 2, 3});
    write(sounds + "Sht/two@LC.wav", made(0x4000));
    write(sounds + "Sht/two@.wav", made(0x5000));
    write(sounds + "Of@LC/Sht/three.wav", made(0x6000));
    OwnSounds whose("U:\\Whose");
    CHECK(first_of(&whose, "Sht\\dz_d.wav", "EDWEQ1") == 0.25f && first_of(&whose, "SHT\\dz_d.wav", "edweq2") == 0.375f);
    CHECK(first_of(&whose, "Sht\\dz_d.wav", "LCWHS1") == 0.125f && first_of(&whose, "Sht\\dz_d.wav") == 0.125f);
    CHECK(first_of(&whose, "Sht\\dz_d.wav", "EDWE") == 0.125f && first_of(&whose, "Sht\\dz_d.wav", "XEDWEQ1") == 0.125f);
    CHECK(first_of(&whose, "Sht\\dz_d.wav", "UCSWEQ1") == 0.125f);     // one that can't be used
    CHECK(first_of(&whose, "Sht\\two.wav", "LCWEQ1") == 0.5f && !whose.choose("Sht\\two.wav", "EDWEQ1")
          && !whose.choose("Sht\\two.wav", ""));
    CHECK(first_of(&whose, "Sht\\three.wav", "EDWEQ1") == 0.75f);      // (a directory's name is no object's)

    // In turn, with the game's own (0 here) where there's no first
    sounds = user + "/Turns/";
    write(sounds + "Sht/ppm1.2.wav", made(0x1000));
    write(sounds + "Better/sht/PPM1.13.wav", made(0x2000));
    write(sounds + "Better/Sht/ppm1.4.wav", {1, 2, 3});
    write(sounds + "Better/Sht/ppm1.x.wav", made(0x7000));
    write(sounds + "Sht/two.wav", made(0x3000));
    write(sounds + "Sht/two.2.wav", made(0x4000));
    write(sounds + "Sht/three.wav", {1, 2, 3});
    write(sounds + "Sht/three.2.wav", made(0x1000));
    write(sounds + "Sht/four.2.wav", {1, 2, 3});
    write(sounds + "Sht/dz_d.wav", made(0x1000));
    write(sounds + "Sht/dz_d.2.wav", made(0x2000));
    write(sounds + "Sht/dz_d@EDWEQ.wav", made(0x3000));
    write(sounds + "Sht/dz_d@EDWEQ.2.wav", made(0x4000));
    write(sounds + "Sht/dz_d@LCWEQ.2.wav", made(0x5000));
    write(sounds + "Sht/dz_d@LCWEQ.3.wav", made(0x6000));
    OwnSounds turns("U:\\Turns");
    CHECK(take_turns(&turns, "Sht\\ppm1.wav", "EDWHC1", {0, 0.125f, 0.25f}));
    CHECK(take_turns(&turns, "Sht\\two.wav", "", {0.375f, 0.5f}));
    CHECK(take_turns(&turns, "Sht\\three.wav", "", {0, 0.125f}));
    CHECK(!turns.choose("Sht\\four.wav", "") && !turns.choose("Sht\\four.wav", ""));
    CHECK(take_turns(&turns, "Sht\\dz_d.wav", "LCWHS1", {0.125f, 0.25f}));
    CHECK(take_turns(&turns, "Sht\\dz_d.wav", "EDWEQ1", {0.375f, 0.5f}));
    CHECK(take_turns(&turns, "Sht\\dz_d.wav", "LCWEQ1", {0.125f, 0.625f, 0.75f}));     // its first is the one for all
}
