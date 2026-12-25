// The sound's device by ALSA, for the build with Xlib's window. Its library is
// loaded as the program runs: without it there's no sound, and the game plays.
// MOON_SOUND: the device's name, instead of the system's default.
// MOON_SOUND_COPY: a file that what's played is also written to, as it is
// (two channels of 16 bits), to compare with what comes out.
#include "../clock.h"
#include "../error.h"
#include "../sound.h"
#include <atomic>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <thread>

namespace platform {

// Of <alsa/asoundlib.h>
struct Pcm;
static const int NOT_WAITING = 1, TRY_AGAIN = -11;   // SND_PCM_NONBLOCK, -EAGAIN
static const int PLAYBACK = 0, S16_LITTLE_ENDIAN = 2, INTERLEAVED = 3;

static struct {
    int (*open)(Pcm **pcm, const char *name, int stream, int mode);
    int (*set_params)(Pcm *pcm, int format, int access, unsigned channels, unsigned rate, int resample,
                      unsigned latency);
    long (*write)(Pcm *pcm, const void *samples, unsigned long frames);
    int (*recover)(Pcm *pcm, int error, int silent);
    int (*wait)(Pcm *pcm, int milliseconds);
    int (*drop)(Pcm *pcm);
    int (*close)(Pcm *pcm);
    const char *(*text_of)(int error);
} alsa;

static const unsigned LATENCY = 60000;  // microseconds
static const int BLOCK = 256;           // frames given at a time

static Pcm *pcm;
static std::thread player;
static std::atomic<bool> playing;

template <class Function>
static bool find(void *library, const char *name, Function *&to)
{
    to = (Function *)dlsym(library, name);
    return to != nullptr;
}

static bool load()
{
    static void *library;
    if (library)
        return true;
    void *found = dlopen("libasound.so.2", RTLD_NOW);
    if (!found) {
        set_last_error(dlerror());
        return false;
    }
    if (!find(found, "snd_pcm_open", alsa.open) || !find(found, "snd_pcm_set_params", alsa.set_params)
        || !find(found, "snd_pcm_writei", alsa.write) || !find(found, "snd_pcm_recover", alsa.recover)
        || !find(found, "snd_pcm_wait", alsa.wait) || !find(found, "snd_pcm_drop", alsa.drop)
        || !find(found, "snd_pcm_close", alsa.close) || !find(found, "snd_strerror", alsa.text_of)) {
        set_last_error(dlerror());
        dlclose(found);
        return false;
    }
    library = found;
    return true;
}

static void close_device()
{
    if (!pcm)
        return;
    alsa.drop(pcm);
    alsa.close(pcm);
    pcm = nullptr;
}

// Never waiting: a device that another program has to itself would keep the
// game until that lets go of it
static int open_device(int rate)
{
    const char *name = getenv("MOON_SOUND");
    int error = alsa.open(&pcm, name ? name : "default", PLAYBACK, NOT_WAITING);
    if (error < 0) {
        pcm = nullptr;
        return error;
    }
    error = alsa.set_params(pcm, S16_LITTLE_ENDIAN, INTERLEAVED, 2, (unsigned)rate, 1, LATENCY);
    if (error < 0)
        close_device();
    return error;
}

// A block to the device: 0, or why it's lost
static int write_block(const int16_t *block)
{
    int still = 0;                      // how long it hasn't taken any, in milliseconds
    for (int done = 0; playing && done < BLOCK;) {
        long written = alsa.write(pcm, block + 2 * done, (unsigned long)(BLOCK - done));
        if (written == TRY_AGAIN || !written) {
            if (still >= 2000)
                return TRY_AGAIN;
            int64_t before = clock_now();
            if (alsa.wait(pcm, 100) != 0)
                clock_sleep(1);         // (there's room, or it says why not at the next write)
            still += (int)((clock_now() - before) / (CLOCK_RATE / 1000));
        } else if (written < 0) {
            // Behind, or the machine slept; anything else is the device gone
            static int said;            // (the first five say enough)
            if (said++ < 5)
                log_line("sound: %s", alsa.text_of((int)written));
            if (alsa.recover(pcm, (int)written, 1) < 0)
                return (int)written;
        } else {
            done += (int)written;
            still = 0;
        }
    }
    return 0;
}

// The sound's thread: what the mixer gives, to the device. Without one, as it's
// unplugged or the sound's server starts anew, the game's sounds go on unheard
// at their own pace, and it's looked for again every three seconds
static void play(GiveSound give, void *argument, int rate)
{
    int16_t block[2 * BLOCK];
    const char *name = getenv("MOON_SOUND_COPY");
    FILE *copy = name ? fopen(name, "ab") : nullptr;
    const int64_t AGAIN = 3 * CLOCK_RATE;
    int64_t start = clock_now(), given = 0;     // frames since then
    int64_t looked = 0;                 // when the device was lost, or looked for last
    while (playing) {
        give(argument, block, BLOCK);
        if (copy)
            fwrite(block, sizeof block, 1, copy);
        if (pcm) {
            if (int error = write_block(block)) {
                log_line("sound device lost: %s", alsa.text_of(error));
                close_device();
                looked = clock_now();
            }
        } else if (clock_now() - looked > AGAIN) {
            looked = clock_now();
            if (open_device(rate) >= 0)
                log_line("sound device available again");
        }
        // write_block waits until the device has room. One that takes all at once
        // (ALSA's null) never makes it wait, nor does none: then it's by the clock
        given += BLOCK;
        int64_t ahead = given * CLOCK_RATE / rate - (clock_now() - start);
        if (ahead < -CLOCK_RATE)
            start -= ahead;
        else if (ahead > (pcm ? CLOCK_RATE : CLOCK_RATE / 50))
            clock_sleep((uint32_t)(ahead / 2 / (CLOCK_RATE / 1000)));
    }
    if (copy)
        fclose(copy);
}

bool open_sound(int rate, GiveSound give, void *argument)
{
    close_sound();
    if (!load())
        return false;
    int error = open_device(rate);
    if (error < 0) {
        set_last_error(alsa.text_of(error));
        return false;
    }
    playing = true;
    player = std::thread(play, give, argument, rate);
    return true;
}

void close_sound()
{
    playing = false;
    if (player.joinable())
        player.join();
    close_device();
}

void update_sound() {}
void hear_sound(GiveSound, void *) {}

}
