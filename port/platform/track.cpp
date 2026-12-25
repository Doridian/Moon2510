#include "track.h"
#include <algorithm>
#include <math.h>
#include <numeric>
#include <string.h>

namespace platform {

namespace {

const double PI = 3.14159265358979323846;

// The first half of the synthesis window (ISO/IEC 11172-3, table 3-B.3), in
// 1/65536; the second is the first mirrored
const int WINDOW[257] = {
    0, -1, -1, -1, -1, -1, -1, -2, -2, -2, -2, -3, -3, -4, -4, -5,
    -5, -6, -7, -7, -8, -9, -10, -11, -13, -14, -16, -17, -19, -21, -24, -26,
    -29, -31, -35, -38, -41, -45, -49, -53, -58, -63, -68, -73, -79, -85, -91, -97,
    -104, -111, -117, -125, -132, -139, -147, -154, -161, -169, -176, -183, -190, -196, -202, -208,
    213, 218, 222, 225, 227, 228, 228, 227, 224, 221, 215, 208, 200, 189, 177, 163,
    146, 127, 106, 83, 57, 29, -2, -36, -72, -111, -153, -197, -244, -294, -347, -401,
    -459, -519, -581, -645, -711, -779, -848, -919, -991, -1064, -1137, -1210, -1283, -1356, -1428, -1498,
    -1567, -1634, -1698, -1759, -1817, -1870, -1919, -1962, -2001, -2032, -2057, -2075, -2085, -2087, -2080, -2063,
    2037, 2000, 1952, 1893, 1822, 1739, 1644, 1535, 1414, 1280, 1131, 970, 794, 605, 402, 185,
    -45, -288, -545, -814, -1095, -1388, -1692, -2006, -2330, -2663, -3004, -3351, -3705, -4063, -4425, -4788,
    -5153, -5517, -5879, -6237, -6589, -6935, -7271, -7597, -7910, -8209, -8491, -8755, -8998, -9219, -9416, -9585,
    -9727, -9838, -9916, -9959, -9966, -9935, -9863, -9750, -9592, -9389, -9139, -8840, -8492, -8092, -7640, -7134,
    6574, 5959, 5288, 4561, 3776, 2935, 2037, 1082, 70, -998, -2122, -3300, -4533, -5818, -7154, -8540,
    -9975, -11455, -12980, -14548, -16155, -17799, -19478, -21189, -22929, -24694, -26482, -28289, -30112, -31947, -33791, -35640,
    -37489, -39336, -41176, -43006, -44821, -46617, -48390, -50137, -51853, -53534, -55178, -56778, -58333, -59838, -61289, -62684,
    -64019, -65290, -66494, -67629, -68692, -69679, -70590, -71420, -72169, -72835, -73415, -73908, -74313, -74630, -74856, -74992,
    75038,
};

// How many steps a band's samples can have, by what its allocation says
// (tables 3-B.2): 3, 5 and 9 go three samples to a code
const int STEPS_FIRST[16] = {0, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 8191, 16383, 32767, 65535};
const int STEPS_MIDDLE[16] = {0, 3, 5, 7, 9, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 8191, 65535};
const int STEPS_HIGH[8] = {0, 3, 5, 7, 9, 15, 31, 65535};
const int STEPS_LAST[4] = {0, 3, 5, 65535};
const int STEPS_LOW[16] = {0, 3, 5, 9, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 8191, 16383, 32767};

struct Tables {
    float turn[64][32];                 // the matrix of the synthesis
    float window[512];
    float scale[64];

    Tables()
    {
        for (int i = 0; i < 64; i++)
            for (int k = 0; k < 32; k++)
                turn[i][k] = (float)cos((16 + i) * (2 * k + 1) * PI / 64);
        for (int i = 0; i <= 256; i++) {
            window[i] = WINDOW[i] / 65536.0f;
            if (i)
                window[512 - i] = (i & 63 ? -WINDOW[i] : WINDOW[i]) / 65536.0f;
        }
        for (int i = 0; i < 64; i++)
            scale[i] = i == 63 ? 0 : (float)pow(2, 1 - i / 3.0);
    }
};

const Tables &tables()
{
    static const Tables made;
    return made;
}

class Bits {
public:
    Bits(const uint8_t *data, int size) : data(data), end(size * 8) {}

    unsigned take(int count)
    {
        unsigned value = 0;
        for (; count > 0; count--, at++)
            value = value << 1 | (at < end ? data[at >> 3] >> (7 - (at & 7)) & 1 : 0);
        return value;
    }
    bool over() const { return at > end; }

private:
    const uint8_t *data;
    int at = 0;
    int end;
};

int bits_for(int steps)
{
    int bits = 0;
    while (steps >> bits)
        bits++;
    return bits;
}

// A frame's bands, as its header has them, and what comes before their samples
struct Bands {
    int channels;
    int count;                          // how many there are
    int bound;                          // from this one on the two channels share their samples
    bool low;                           // the tables for few bits
    int steps[2][32];                   // by channel and band: 0, nothing of it is there
    float scales[2][32][3];             // for each third of the frame

    explicit Bands(const Layer2Header &header, unsigned mode, unsigned mode_extension);
    void read_steps(Bits &bits);
    void read_scales(Bits &bits);
    void read_samples(Bits &bits, int third, float samples[2][3][32]) const;
};

Bands::Bands(const Layer2Header &header, unsigned mode, unsigned mode_extension)
    : channels(header.channels), steps(), scales()
{
    int each = header.bitrate / channels;
    low = each <= 48000;
    if (low)
        count = header.rate == 32000 ? 12 : 8;
    else
        count = each <= 80000 || header.rate == 48000 ? 27 : 30;
    const unsigned JOINT_STEREO = 1;
    bound = mode == JOINT_STEREO ? std::min(((int)mode_extension + 1) * 4, count) : channels == 2 ? count : 0;
}

void Bands::read_steps(Bits &bits)
{
    for (int band = 0; band < count; band++) {
        const int *table;
        int wide;
        if (low) {
            table = STEPS_LOW;
            wide = band < 2 ? 4 : 3;
        } else if (band < 11) {
            table = band < 3 ? STEPS_FIRST : STEPS_MIDDLE;
            wide = 4;
        } else {
            table = band < 23 ? STEPS_HIGH : STEPS_LAST;
            wide = band < 23 ? 3 : 2;
        }
        steps[0][band] = table[bits.take(wide)];
        steps[1][band] = band < bound ? table[bits.take(wide)] : steps[0][band];
    }
}

void Bands::read_scales(Bits &bits)
{
    int shared[2][32] = {};             // which of the three parts share a scale
    for (int band = 0; band < count; band++)
        for (int c = 0; c < channels; c++)
            if (steps[c][band])
                shared[c][band] = (int)bits.take(2);
    const float *scale = tables().scale;
    for (int band = 0; band < count; band++)
        for (int c = 0; c < channels; c++) {
            if (!steps[c][band])
                continue;
            float *into = scales[c][band];
            into[0] = scale[bits.take(6)];
            switch (shared[c][band]) {
            case 0:
                into[1] = scale[bits.take(6)];
                into[2] = scale[bits.take(6)];
                break;
            case 1:
                into[1] = into[0];
                into[2] = scale[bits.take(6)];
                break;
            case 2:
                into[1] = into[2] = into[0];
                break;
            case 3:
                into[1] = into[2] = scale[bits.take(6)];
                break;
            }
        }
}

// The next three samples of each band
void Bands::read_samples(Bits &bits, int third, float samples[2][3][32]) const
{
    for (int band = 0; band < count; band++)
        for (int c = 0; c < (band < bound ? channels : 1); c++) {
            int each = steps[c][band];
            if (!each)
                continue;
            int codes[3];
            if (each == 3 || each == 5 || each == 9) {
                int code = (int)bits.take(each == 3 ? 5 : each == 5 ? 7 : 10);
                for (int i = 0; i < 3; i++) {
                    codes[i] = code % each;
                    code /= each;
                }
            } else {
                for (int i = 0; i < 3; i++)
                    codes[i] = (int)bits.take(bits_for(each));
            }
            for (int i = 0; i < 3; i++) {
                float value = (float)(2 * codes[i] - (each - 1)) / each;
                samples[c][i][band] = value * scales[c][band][third];
                if (band >= bound && channels == 2)
                    samples[1][i][band] = value * scales[1][band][third];
            }
        }
}

}

bool layer2_header(const uint8_t *data, Layer2Header *header)
{
    static const int bitrates[16] = {0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0};
    static const int rates[4] = {44100, 48000, 32000, 0};
    // the sync, MPEG-1, layer II, and with or without a checksum
    if (data[0] != 0xff || (data[1] & 0xfe) != 0xfc)
        return false;
    header->bitrate = bitrates[data[2] >> 4] * 1000;
    header->rate = rates[data[2] >> 2 & 3];
    header->channels = data[3] >> 6 == 3 ? 1 : 2;
    if (!header->bitrate || !header->rate)
        return false;
    header->size = 144 * header->bitrate / header->rate + (data[2] >> 1 & 1);
    return true;
}

void Layer2Decoder::reset()
{
    memset(past, 0, sizeof past);
    start[0] = start[1] = 0;
}

// 32 bands' samples into 32 of a channel's, as the standard's flow chart has it
void Layer2Decoder::synthesize(int channel, const float *bands, float *samples, int step)
{
    const Tables &table = tables();
    float *v = past[channel];
    int &at = start[channel];
    at = (at - 64) & 1023;
    for (int i = 0; i < 64; i++) {
        float sum = 0;
        for (int k = 0; k < 32; k++)
            sum += table.turn[i][k] * bands[k];
        v[at + i] = sum;
    }
    for (int j = 0; j < 32; j++) {
        float sum = 0;
        for (int i = 0; i < 8; i++) {
            sum += v[(at + i * 128 + j) & 1023] * table.window[i * 64 + j];
            sum += v[(at + i * 128 + 96 + j) & 1023] * table.window[i * 64 + 32 + j];
        }
        samples[j * step] = sum;
    }
}

bool Layer2Decoder::decode(const uint8_t *frame, int size, float *samples)
{
    Layer2Header header;
    if (size < 4 || !layer2_header(frame, &header) || header.size > size)
        return false;
    Bits bits(frame + 4, header.size - 4);
    if (!(frame[1] & 1))
        bits.take(16);                  // the checksum, not looked at
    Bands bands(header, frame[3] >> 6, frame[3] >> 4 & 3);
    bands.read_steps(bits);
    bands.read_scales(bits);
    int channels = header.channels;
    for (int group = 0; group < 12; group++) {
        float values[2][3][32] = {};
        bands.read_samples(bits, group / 4, values);
        for (int i = 0; i < 3; i++)
            for (int c = 0; c < channels; c++)
                synthesize(c, values[c][i], samples + (group * 3 + i) * 32 * channels + c, channels);
    }
    return !bits.over();
}

// --- the rates ---------------------------------------------------------------------

Resampler::Resampler(int from, int to)
{
    int common = std::gcd(from, to);
    up = to / common;
    down = from / common;
    // Cut off a little below half of the lower rate
    double cut = up < down ? (double)up / down : 1;
    cut *= up == down ? 1 : 0.95;
    int half = up == down ? 0 : (int)ceil(16 / cut);
    taps = up == down ? 1 : 2 * half;
    weights.resize((size_t)up * taps);
    for (int place = 0; place < up; place++) {
        double sum = 0;
        std::vector<double> row(taps);
        for (int i = 0; i < taps; i++) {
            if (up == down) {           // as they are
                row[i] = sum = 1;
                break;
            }
            double x = i - (half - 1) - (double)place / up;
            double window = 0.42 + 0.5 * cos(PI * x / half) + 0.08 * cos(2 * PI * x / half);
            row[i] = (x == 0 ? 1 : sin(PI * x * cut) / (PI * x * cut)) * (fabs(x) < half ? window : 0);
            sum += row[i];
        }
        for (int i = 0; i < taps; i++)
            weights[(size_t)place * taps + i] = (float)(row[i] / sum);
    }
    kept.assign(half ? 2 * (half - 1) : 0, 0);     // silence before the first
    next = 0;
}

static int16_t in_16_bits(float value)
{
    return (int16_t)lrintf(std::min<float>(std::max<float>(value * 32768, -32768.0f), 32767.0f));
}

void Resampler::convert(const float *samples, int frames, std::vector<int16_t> *out)
{
    kept.insert(kept.end(), samples, samples + 2 * frames);
    int64_t have = (int64_t)kept.size() / 2;
    for (; next / up + taps <= have; next += down) {
        const float *row = &weights[(size_t)(next % up) * taps];
        const float *from = &kept[(size_t)(next / up) * 2];
        float left = 0, right = 0;
        for (int i = 0; i < taps; i++) {
            left += row[i] * from[i * 2];
            right += row[i] * from[i * 2 + 1];
        }
        out->push_back(in_16_bits(left));
        out->push_back(in_16_bits(right));
    }
    int64_t done = std::min(next / up, have);
    kept.erase(kept.begin(), kept.begin() + done * 2);
    next -= done * up;
}

// --- a file --------------------------------------------------------------------------

bool TrackReader::open(const char *path, int rate)
{
    buffer.clear();
    at_end = false;
    resampler.clear();
    decoder.reset();
    if (!file.open(path, File::Read) || !next_frame())
        return false;
    resampler.push_back(Resampler(header.rate, rate));
    return true;
}

int TrackReader::next_frame()
{
    for (size_t at = 0;; at++) {
        if (buffer.size() < at + 0x1000 && !at_end) {
            size_t had = buffer.size();
            buffer.resize(had + 0x4000);
            int64_t got = file.read(&buffer[had], 0x4000);
            buffer.resize(had + (got > 0 ? got : 0));
            at_end = got < 0x4000;
        }
        if (buffer.size() < at + 4) {
            buffer.clear();
            return 0;
        }
        // A frame, and what follows it one as well, or the end
        Layer2Header found, after;
        if (!layer2_header(&buffer[at], &found) || at + found.size > buffer.size())
            continue;
        size_t next = at + found.size;
        if (next + 4 <= buffer.size() && !layer2_header(&buffer[next], &after) && at)
            continue;
        buffer.erase(buffer.begin(), buffer.begin() + at);
        header = found;
        return found.size;
    }
}

bool TrackReader::read(std::vector<int16_t> *out)
{
    out->clear();
    while (out->empty()) {
        int size = file.is_open() && !resampler.empty() ? next_frame() : 0;
        if (!size)
            return false;
        float samples[LAYER2_FRAMES * 2];
        if (decoder.decode(buffer.data(), size, samples)) {
            if (header.channels == 1)
                for (int i = LAYER2_FRAMES - 1; i >= 0; i--)
                    samples[i * 2] = samples[i * 2 + 1] = samples[i];
            resampler[0].convert(samples, LAYER2_FRAMES, out);
        }
        buffer.erase(buffer.begin(), buffer.begin() + size);
    }
    return true;
}

}
