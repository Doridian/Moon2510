#include "test.h"
#include "../track.h"
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

using namespace platform;

namespace {

const double PI = 3.14159265358979323846;

class BitWriter {
public:
    void put(unsigned value, int count)
    {
        while (count--) {
            if (!(at & 7))
                data.push_back(0);
            data.back() |= (value >> count & 1) << (7 - (at & 7));
            at++;
        }
    }
    std::vector<uint8_t> data;

private:
    int at = 0;
};

// Enough of an encoder to try the decoder with: each band's samples at the
// frame's best scale. The window is found from the decoder itself, by what
// it makes of a single value: the bank's analysis is its synthesis reversed.
std::vector<uint8_t> frame_of(int mode, int bitrate_index, const std::vector<int> steps_code[2],
                              const float values[2][36][32], int scale, int bands, int bound)
{
    BitWriter out;
    out.put(0xfffd, 16);
    out.put(bitrate_index << 4, 8);
    out.put(mode << 6 | (bound / 4 - 1) << 4, 8);
    int channels = mode == 3 ? 1 : 2;
    static const int bits_of_code[16] = {0, 5, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    for (int band = 0; band < bands; band++)
        for (int c = 0; c < (band < bound ? channels : 1); c++)
            out.put(steps_code[c][band], band < 11 ? 4 : band < 23 ? 3 : 2);
    for (int band = 0; band < bands; band++)
        for (int c = 0; c < channels; c++)
            if (steps_code[band < bound ? c : 0][band])
                out.put(2, 2);          // one scale for the three parts
    for (int band = 0; band < bands; band++)
        for (int c = 0; c < channels; c++)
            if (steps_code[band < bound ? c : 0][band])
                out.put(scale, 6);
    double loudest = pow(2, 1 - scale / 3.0);
    for (int group = 0; group < 12; group++)
        for (int band = 0; band < bands; band++)
            for (int c = 0; c < (band < bound ? channels : 1); c++) {
                int code = steps_code[c][band];
                if (!code)
                    continue;
                // the last code of every table is 16 bits; the others used
                // here are of the first bands
                int bits = band >= 3 ? 16 : bits_of_code[code];
                int steps = code == 1 && band < 3 ? 3 : (1 << bits) - 1;
                int codes[3];
                for (int i = 0; i < 3; i++) {
                    double value = values[c][group * 3 + i][band] / loudest;
                    codes[i] = (int)floor((value * steps + steps - 1) / 2 + 0.5);
                    codes[i] = std::min(std::max(codes[i], 0), steps - 1);
                }
                if (steps == 3)
                    out.put(codes[0] + 3 * codes[1] + 9 * codes[2], 5);
                else
                    for (int one : codes)
                        out.put(one, bits);
            }
    Layer2Header header;
    CHECK(layer2_header(out.data.data(), &header));
    CHECK((int)out.data.size() <= header.size);
    out.data.resize(header.size);
    return out.data;
}

// Every band there is, 16 bits each: more than any bitrate has room for, so
// only so many bands are used
std::vector<int> all_fine(int bands, int used)
{
    std::vector<int> codes(bands, 0);
    for (int band = 0; band < used; band++)
        codes[band] = band < 11 ? 15 : band < 23 ? 7 : 3;
    return codes;
}

}

void test_track()
{
    Layer2Header header;
    const uint8_t stereo[4] = {0xff, 0xfd, 0x90, 0x04}, layer3[4] = {0xff, 0xfb, 0x90, 0x04};
    CHECK(layer2_header(stereo, &header) && header.rate == 44100 && header.channels == 2);
    CHECK(header.bitrate == 160000 && header.size == 522);
    CHECK(!layer2_header(layer3, &header));

    // What the bank makes of one value of one band
    static float response[32][LAYER2_FRAMES];
    static float values[2][36][32];
    Layer2Decoder decoder;
    std::vector<float> samples(LAYER2_FRAMES * 2);
    const int USED = 8;                 // 384 kbit/s in one channel has room for them
    for (int band = 0; band < USED; band++) {
        memset(values, 0, sizeof values);
        values[0][0][band] = 0.5f;
        std::vector<int> codes[2] = {all_fine(30, USED), {}};
        std::vector<uint8_t> frame = frame_of(3, 14, codes, values, 3, 30, 4);
        decoder.reset();
        CHECK(decoder.decode(frame.data(), (int)frame.size(), samples.data()));
        for (int i = 0; i < LAYER2_FRAMES; i++)
            response[band][i] = samples[i] * 2;
    }

    // A signal of those bands taken apart by the same bank backwards, and
    // put together again: the same, 481 samples later
    const int FRAMES = 4;
    std::vector<double> signal(LAYER2_FRAMES * (FRAMES + 1));
    for (size_t i = 0; i < signal.size(); i++)
        signal[i] = 0.2 * sin(i * 0.031) + 0.15 * sin(i * 0.4 + 1);
    decoder.reset();
    std::vector<float> made;
    for (int f = 0; f < FRAMES; f++) {
        for (int slot = 0; slot < 36; slot++)
            for (int band = 0; band < USED; band++) {
                double sum = 0;
                for (int i = 0; i < 512; i++)
                    sum += response[band][i] * signal[f * LAYER2_FRAMES + slot * 32 + i];
                values[0][slot][band] = (float)(sum / 32);
            }
        std::vector<int> codes[2] = {all_fine(30, USED), {}};
        std::vector<uint8_t> frame = frame_of(3, 14, codes, values, 3, 30, 4);
        CHECK(decoder.decode(frame.data(), (int)frame.size(), samples.data()));
        made.insert(made.end(), samples.begin(), samples.begin() + LAYER2_FRAMES);
    }
    double worst = 0;
    for (int i = 512; i < LAYER2_FRAMES * FRAMES; i++)
        worst = std::max(worst, fabs(made[i] - signal[i]));
    if (worst >= 0.0005)
        printf("the bank's worst error: %g\n", worst);
    CHECK(worst < 0.0005);

    // Joint: the bands from the 4th on are both channels'; three samples in
    // a code in the first
    memset(values, 0, sizeof values);
    for (int slot = 0; slot < 36; slot++) {
        values[0][slot][0] = slot & 1 ? 0.6666f : -0.6666f;
        values[1][slot][0] = 0;
        values[0][slot][4] = 0.25f;
    }
    std::vector<int> codes[2] = {std::vector<int>(30, 0), std::vector<int>(30, 0)};
    codes[0][0] = codes[1][0] = 1;
    codes[0][4] = 15;
    std::vector<uint8_t> joint = frame_of(1, 10, codes, values, 3, 30, 4);
    decoder.reset();
    CHECK(decoder.decode(joint.data(), (int)joint.size(), samples.data()));
    double shared = 0, own = 0;
    for (int i = 0; i < LAYER2_FRAMES; i++) {
        shared += fabs(samples[i * 2 + 1]);
        own += fabs(samples[i * 2] - samples[i * 2 + 1]);
    }
    CHECK(shared > 10 && own > 10);
    CHECK(!decoder.decode(joint.data(), (int)joint.size() - 1, samples.data()));

    // A file, with something before its first frame, at another rate
    std::string install = test_directory;
    mkdir((install + "/Music").c_str(), 0777);
    CHECK(files_start(install, test_directory + "/user"));
    FILE *file = fopen((install + "/Music/a.track").c_str(), "wb");
    fwrite("xyz\xff\xfd", 1, 5, file);
    for (int i = 0; i < 20; i++)
        fwrite(joint.data(), 1, joint.size(), file);
    fclose(file);
    TrackReader track;
    std::vector<int16_t> piece;
    size_t total = 0;
    CHECK(!track.open("G:\\music\\none", 44100));
    CHECK(track.open("G:\\MUSIC\\A.TRACK", 44100));
    while (track.read(&piece))
        total += piece.size();
    CHECK(total == 20 * LAYER2_FRAMES * 2);
    total = 0;
    CHECK(track.open("G:\\MUSIC\\A.TRACK", 22050));
    while (track.read(&piece))
        total += piece.size();
    CHECK(total > 20 * LAYER2_FRAMES - 100 && total <= 20 * LAYER2_FRAMES);

    // The rates: a tone keeps its height and loudness, in pieces of any size;
    // one that the lower rate can't hold is gone
    static const int rates[][2] = {{44100, 22050}, {48000, 44100}, {32000, 44100}, {44100, 44100}};
    for (const auto &pair : rates)
        for (int height : {1000, 15000}) {
            if (height == 15000 && pair[1] != 22050)
                continue;
            Resampler resampler(pair[0], pair[1]);
            std::vector<int16_t> out;
            for (int at = 0, size = 1; at < pair[0] / 4; at += size, size = size % 700 + 97) {
                std::vector<float> in;
                for (int i = at; i < at + size; i++) {
                    in.push_back((float)(0.5 * sin(2 * PI * height * i / pair[0])));
                    in.push_back(0.25f);
                }
                resampler.convert(in.data(), size, &out);
            }
            double off = 0;
            for (size_t i = 200; i < out.size() / 2; i++) {
                double wanted = height < 11025 ? 16384 * sin(2 * PI * height * i / pair[1]) : 0;
                off = std::max(off, fabs(out[i * 2] - wanted));
                off = std::max(off, fabs(out[i * 2 + 1] - 8192.0));
            }
            if (off >= 20)
                printf("%d to %d, %d Hz: %g off\n", pair[0], pair[1], height, off);
            CHECK(off < 20);
        }
}
