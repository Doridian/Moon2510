#include "sound.h"
#include <algorithm>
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
            channels[index] = {source, repeated ? owner : 0, left, right, 0,
                               repeated, true, true, source->length() <= 0};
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

void Mixer::advance(Channel &channel, int frames)
{
    channel.position += frames;
    if (channel.position < channel.end())
        return;
    if (channel.repeated && channel.heard && channel.source->go_on(&channel.position) && channel.position >= 0
        && channel.position < channel.end())
        return;
    // The tail of one that was repeated isn't played, as the original
    channel.ended = true;
}

// A channel's loudness of 127 as the factor its samples are summed up by, of 65536
static int factor_of(int loudness) { return (loudness < 0 ? -loudness : loudness) * 255 / 2; }

static void add_sound(int64_t *sums, const int16_t *from, int frames, int left, int right)
{
    for (int at = 0; at < frames; at++) {
        sums[at * 2] += from[at] * left;
        sums[at * 2 + 1] += from[at] * right;
    }
}

// (which is left and right already)
static void add_track(int64_t *sums, const int16_t *from, int frames, int volume)
{
    for (int at = 0; at < frames * 2; at++)
        sums[at] += from[at] * volume;
}

void Mixer::mix(int16_t *samples, int frames)
{
    std::lock_guard<std::mutex> held(lock);
    const int MOST = 1024;              // frames mixed at a time
    while (frames > 0) {
        // Up to where the next one ends
        int piece = std::min(frames, MOST);
        for (int i = 0; i < count; i++)
            if (!channels[i].ended)
                piece = std::min(piece, std::max(channels[i].end() - channels[i].position, 0));
        if (piece > 0) {
            int64_t sums[MOST * 2];     // 32 channels don't fit in 32 bits
            memset(sums, 0, sizeof *sums * 2 * piece);
            for (int i = 0; i < count; i++) {
                Channel &channel = channels[i];
                if (channel.ended)
                    continue;
                const int16_t *from = channel.source->samples(channel.position);
                if (channel.source->is_track())
                    add_track(sums, from, piece, loudness_of_track);
                else
                    add_sound(sums, from, piece, factor_of(channel.left), factor_of(channel.right));
            }
            for (int at = 0; at < piece * 2; at++)
                samples[at] = (int16_t)std::min<int64_t>(std::max<int64_t>(sums[at] >> 16, -32768), 32767);
            samples += piece * 2;
            frames -= piece;
        }
        for (int i = 0; i < count; i++)
            if (!channels[i].ended)
                advance(channels[i], piece);
    }
}

}
