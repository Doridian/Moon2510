#include "sound.h"
#include <algorithm>
#include <math.h>
#include <mutex>
#include <string.h>

namespace platform {

// One for all mixers: there's one but in the tests
static std::mutex lock;

bool Mixer::play(Source *source, uintptr_t owner, int left, int right, bool repeated)
{
    collect();
    Source *replaced = nullptr;
    {
        std::lock_guard<std::mutex> held(lock);
        int index = count < room ? count : -1;
        if (index < 0)
            for (int i = 0; i < count; i++)
                if (!channels[i].source->is_track() && channels[i].left + 5 < left
                    && channels[i].right + 5 < right)
                    index = i;
        if (index < 0) {
            replaced = source;
        } else {
            if (index == count)
                count++;
            else
                replaced = channels[index].source;
            channels[index] = {source, &rate_weights(source->rate(), rate), repeated ? owner : 0, left, right,
                               0, 0, repeated, true, true, source->length() <= 0, false};
        }
    }
    bool played = replaced != source;
    delete replaced;
    return played;
}

bool Mixer::keep(const void *identity, uintptr_t owner, int left, int right)
{
    std::lock_guard<std::mutex> held(lock);
    for (int i = 0; i < count; i++) {
        Channel &channel = channels[i];
        if (channel.ended || channel.source->identity() != identity)
            continue;
        if (channel.owner != owner && channel.in_frame) {
            left = std::max(channel.left, left);
            right = std::max(channel.right, right);
        }
        channel.left = left;
        channel.right = right;
        channel.in_frame = true;
        return true;
    }
    return false;
}

void Mixer::begin_frame(bool start)
{
    collect();
    std::lock_guard<std::mutex> held(lock);
    for (int i = 0; i < count; i++) {
        Channel &channel = channels[i];
        if (start) {
            channel.owner = 0;
            if (!channel.source->is_track())
                channel.repeated = false;
        }
        channel.in_frame = !channel.owner;
    }
}

void Mixer::end_frame()
{
    {
        std::lock_guard<std::mutex> held(lock);
        for (int i = 0; i < count; i++)
            channels[i].heard = channels[i].in_frame;
    }
    collect();
}

void Mixer::track_volume(int volume)
{
    std::lock_guard<std::mutex> held(lock);
    loudness_of_track = volume;
}

void Mixer::end_track()
{
    {
        std::lock_guard<std::mutex> held(lock);
        for (int i = 0; i < count; i++)
            if (channels[i].source->is_track())
                channels[i].ended = true;
    }
    collect();
}

bool Mixer::track_plays()
{
    std::lock_guard<std::mutex> held(lock);
    for (int i = 0; i < count; i++)
        if (channels[i].source->is_track() && !channels[i].ended)
            return true;
    return false;
}

void Mixer::collect()
{
    Source *gone[CHANNELS];
    int ended = 0;
    {
        std::lock_guard<std::mutex> held(lock);
        for (int i = 0; i < count;)
            if (channels[i].ended) {
                gone[ended++] = channels[i].source;
                channels[i] = channels[--count];
            } else {
                i++;
            }
    }
    // outside the lock: this may close files
    for (int i = 0; i < ended; i++)
        delete gone[i];
}

void Mixer::clear()
{
    {
        std::lock_guard<std::mutex> held(lock);
        for (int i = 0; i < count; i++)
            channels[i].ended = true;
    }
    collect();
}

int Mixer::playing()
{
    std::lock_guard<std::mutex> held(lock);
    int found = 0;
    for (int i = 0; i < count; i++)
        found += !channels[i].ended;
    return found;
}

// So many mixed: where it is then
void Mixer::advance(Channel &channel, int frames)
{
    int64_t places = channel.place + (int64_t)frames * channel.weights->down;
    channel.position += (int)(places / channel.weights->up);
    channel.place = (int)(places % channel.weights->up);
    int over = channel.position - channel.end();
    if (over < 0)
        return;
    if (channel.repeated && channel.heard && channel.source->go_on(&channel.position)) {
        channel.position += over;
        channel.gone_on = true;
        if (channel.position >= 0 && channel.position < channel.end())
            return;
    }
    // The tail of one that was repeated isn't played, as the original
    channel.ended = true;
}

// A sound's sample as it's heard: before its start and after its end there's
// nothing, or where it's played again, what is heard before and after there
float Mixer::sample_at(const Channel &channel, int index)
{
    int from = channel.source->again_from(), end = channel.end();
    int round = end - from;
    if (channel.gone_on && round > 0 && index < from)
        index = end - 1 - (from - 1 - index) % round;
    else if (channel.repeated && channel.heard && round > 0 && index >= end)
        index = from + (index - end) % round;
    float sample = 0;
    if (index >= 0 && index < channel.source->length())
        channel.source->read(index, 1, &sample);
    return sample;
}

// A sound's samples that so many of its next new ones are made of
const float *Mixer::samples_for(const Channel &channel, int frames)
{
    const RateWeights &weights = *channel.weights;
    int first = channel.position - weights.before;
    int needed = (int)((channel.place + (int64_t)(frames - 1) * weights.down) / weights.up) + weights.taps;
    if (old.size() < (size_t)needed)
        old.resize((size_t)needed);
    // Those that lie within it at once, the ones around its ends one by one
    int start = std::min(std::max(channel.gone_on ? channel.source->again_from() : 0, first), first + needed);
    int end = std::max(std::min(channel.end(), first + needed), start);
    for (int index = first; index < start; index++)
        old[(size_t)(index - first)] = sample_at(channel, index);
    if (start < end)
        channel.source->read(start, end - start, &old[(size_t)(start - first)]);
    for (int index = end; index < first + needed; index++)
        old[(size_t)(index - first)] = sample_at(channel, index);
    return old.data();
}

// The sum of samples times weights, in eight at once so that the compiler can
// have the processor do so (it mayn't change the order of a sum by itself)
static float weighted(const float *samples, const float *weights, int taps)
{
    float sums[8] = {};
    int at = 0;
    for (; at + 8 <= taps; at += 8)
        for (int i = 0; i < 8; i++)
            sums[i] += samples[at + i] * weights[at + i];
    float sum = 0;
    for (; at < taps; at++)
        sum += samples[at] * weights[at];
    for (float one : sums)
        sum += one;
    return sum;
}

// What a loudness of 127 makes of a sample, as the original reckons it
static float factor_of(int loudness)
{
    int factor = (loudness < 0 ? -loudness : loudness) * 255 / 2;       // (a whole number there)
    return (float)factor / 65536;
}

// So many of a channel's samples added, none of them past its end
void Mixer::add(const Channel &channel, float *sums, int frames)
{
    if (channel.source->is_track()) {   // which is left and right already
        float factor = (float)loudness_of_track / 65536;
        if (old.size() < (size_t)frames * 2)
            old.resize((size_t)frames * 2);
        channel.source->read(channel.position, frames, old.data());
        for (int at = 0; at < frames * 2; at++)
            sums[at] += old[(size_t)at] * factor;
        return;
    }
    float left = factor_of(channel.left), right = factor_of(channel.right);
    if (left == 0 && right == 0)
        return;
    const RateWeights &weights = *channel.weights;
    const float *from = samples_for(channel, frames);
    int place = channel.place;
    for (int at = 0; at < frames; at++) {
        float sample = weighted(from, weights.at(place), weights.taps);
        sums[at * 2] += sample * left;
        sums[at * 2 + 1] += sample * right;
        place += weights.down;
        from += place / weights.up;
        place %= weights.up;
    }
}

// As it is up to 0.8, and from there on ever flatter towards 1: many loud
// sounds together would be cut off flat, which crackles
static float rounded_off(float sum)
{
    const float STRAIGHT = 0.8f;
    float size = fabsf(sum);
    if (size <= STRAIGHT)
        return sum;
    return copysignf(STRAIGHT + (1 - STRAIGHT) * tanhf((size - STRAIGHT) / (1 - STRAIGHT)), sum);
}

void Mixer::mix(float *samples, int frames)
{
    std::lock_guard<std::mutex> held(lock);
    memset(samples, 0, sizeof *samples * 2 * (size_t)frames);
    for (int i = 0; i < count; i++) {
        Channel &channel = channels[i];
        for (int done = 0; done < frames && !channel.ended;) {
            // Up to its end, or a track's piece's
            int64_t left = (int64_t)(channel.end() - channel.position) * channel.weights->up - channel.place;
            int64_t until = std::max<int64_t>((left + channel.weights->down - 1) / channel.weights->down, 0);
            int piece = (int)std::min<int64_t>(until, frames - done);
            if (piece > 0)
                add(channel, samples + done * 2, piece);
            advance(channel, piece);
            done += piece;
        }
    }
    for (int at = 0; at < frames * 2; at++)
        samples[at] = rounded_off(samples[at]);
}

}
