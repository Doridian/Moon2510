// The game's music: MPEG-1 audio, layer II, read by our own decoder
// (written from ISO/IEC 11172-3), and turned to the rate it's played at.
#ifndef MOON_PLATFORM_TRACK_H
#define MOON_PLATFORM_TRACK_H

#include <stdint.h>
#include <vector>
#include "files.h"

namespace platform {

const int LAYER2_FRAMES = 1152;         // samples of each channel in a frame

struct Layer2Header {
    int rate;                           // 44100, 48000 or 32000 a second
    int channels;                       // 1 or 2
    int bitrate;                        // bits a second
    int size;                           // the frame's bytes
};

// Whether a frame starts with these 4 bytes: layer II of MPEG-1 with a
// bitrate that's told (the "free" one isn't read)
bool layer2_header(const uint8_t *data, Layer2Header *header);

class Layer2Decoder {
public:
    Layer2Decoder() { reset(); }
    void reset();                       // as before the first frame
    // A frame's samples, 1 for each channel by turns, 1.0 the loudest;
    // LAYER2_FRAMES * channels of them. False: it isn't one, or is damaged
    bool decode(const uint8_t *frame, int size, float *samples);

private:
    void synthesize(int channel, const float *bands, float *samples, int step);

    float past[2][1024];
    int start[2];
};

// From one rate to another, in stereo: a windowed sinc
class Resampler {
public:
    Resampler(int from, int to);
    // As many samples as there are now, added to out
    void convert(const float *samples, int frames, std::vector<int16_t> *out);

private:
    int up, down;                       // the rates without what they share
    int taps;                           // the samples each one is made of
    std::vector<float> weights;         // for each of the up places between two
    std::vector<float> kept;            // those that later ones need, stereo
    int64_t next;                       // the next one's place: in 1/up of a sample, in kept
};

class TrackReader {
public:
    // A file of the game's (files.h), to be read at a rate. False: it isn't
    // there or isn't layer II
    bool open(const char *path, int rate);
    // The next piece, stereo, in the place of what out has: false at the end
    bool read(std::vector<int16_t> *out);

private:
    int next_frame();                   // its size, at the start of buffer; 0: none left

    File file;
    std::vector<uint8_t> buffer;
    bool at_end = false;
    Layer2Header header;
    Layer2Decoder decoder;
    std::vector<Resampler> resampler;   // one, made once the rate is known
};

}

#endif
