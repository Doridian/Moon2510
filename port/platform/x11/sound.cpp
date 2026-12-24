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
static const int PLAYBACK = 0, S16_LITTLE_ENDIAN = 2, INTERLEAVED = 3;

static struct {
    int (*open)(Pcm **pcm, const char *name, int stream, int mode);
    int (*set_params)(Pcm *pcm, int format, int access, unsigned channels, unsigned rate, int resample,
                      unsigned latency);
    long (*write)(Pcm *pcm, const void *samples, unsigned long frames);
    int (*recover)(Pcm *pcm, int error, int silent);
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
        || !find(found, "snd_pcm_drop", alsa.drop) || !find(found, "snd_pcm_close", alsa.close)
        || !find(found, "snd_strerror", alsa.text_of)) {
        set_last_error(dlerror());
        dlclose(found);
        return false;
    }
    library = found;
    return true;
}

static void play(GiveSound give, void *argument, int rate)
{
    int16_t block[2 * BLOCK];
    const char *name = getenv("MOON_SOUND_COPY");
    FILE *copy = name ? fopen(name, "ab") : nullptr;
    int64_t start = clock_now(), given = 0;
    int late = 0;
    while (playing) {
        give(argument, block, BLOCK);
        if (copy)
            fwrite(block, sizeof block, 1, copy);
        // A device that takes all at once (ALSA's null) isn't one to wait for
        given += BLOCK;
        int64_t ahead = given * CLOCK_RATE / rate - (clock_now() - start);
        if (ahead > CLOCK_RATE)
            clock_sleep((uint32_t)((ahead - CLOCK_RATE / 2) / (CLOCK_RATE / 1000)));
        for (int done = 0; done < BLOCK && playing;) {
            long written = alsa.write(pcm, block + 2 * done, BLOCK - done);
            if (written < 0) {
                // Behind, or the machine slept; anything else is the device gone
                if (late++ < 5)
                    log_line("the sound: %s", alsa.text_of((int)written));
                if (alsa.recover(pcm, (int)written, 1) < 0) {
                    log_line("the sound stops: %s", alsa.text_of((int)written));
                    if (copy)
                        fclose(copy);
                    return;
                }
            } else {
                done += (int)written;
            }
        }
    }
    if (copy)
        fclose(copy);
}

bool open_sound(int rate, GiveSound give, void *argument)
{
    close_sound();
    if (!load())
        return false;
    const char *name = getenv("MOON_SOUND");
    int error = alsa.open(&pcm, name ? name : "default", PLAYBACK, 0);
    if (error < 0)
        pcm = nullptr;
    else
        error = alsa.set_params(pcm, S16_LITTLE_ENDIAN, INTERLEAVED, 2, (unsigned)rate, 1, LATENCY);
    if (error < 0) {
        set_last_error(alsa.text_of(error));
        close_sound();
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
    if (!pcm)
        return;
    alsa.drop(pcm);
    alsa.close(pcm);
    pcm = nullptr;
}

void update_sound() {}
void hear_sound(GiveSound, void *) {}

}
