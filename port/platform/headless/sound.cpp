// Sound to nowhere, or to a test: as much as the clock has gone on
#include "../clock.h"
#include "../sound.h"
#include <algorithm>
#include <vector>

namespace platform {

static GiveSound give_sound;
static void *give_argument;
static GiveSound heard_sound;
static void *heard_argument;
static int sound_rate;
static int64_t sound_start;
static int64_t sound_done;              // frames since

bool open_sound(int rate, GiveSound give, void *argument)
{
    sound_rate = rate;
    give_sound = give;
    give_argument = argument;
    sound_start = clock_now();
    sound_done = 0;
    return true;
}

void close_sound() { give_sound = nullptr; }

void hear_sound(GiveSound heard, void *argument)
{
    heard_sound = heard;
    heard_argument = argument;
}

void update_sound()
{
    if (!give_sound)
        return;
    int64_t due = (clock_now() - sound_start) * sound_rate / CLOCK_RATE;
    sound_done = std::max(sound_done, due - sound_rate);
    std::vector<int16_t> block(2 * 1024);
    while (sound_done < due) {
        int frames = (int)std::min<int64_t>(due - sound_done, 1024);
        give_sound(give_argument, block.data(), frames);
        if (heard_sound)
            heard_sound(heard_argument, block.data(), frames);
        sound_done += frames;
    }
}

}
