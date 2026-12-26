// The sound's device by SDL3.
// MOON_SOUND_COPY: a file that what's played is also written to, as it is
// (two channels at 48000 a second, floats of 32 bits), to compare with what comes out.
#include "../error.h"
#include "../sound.h"
#include "../system.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

namespace platform {

static SDL_AudioStream *stream;
static GiveSound give_sound;
static void *give_argument;
static FILE *copy;

static void close_copy()
{
    if (copy)
        fclose(copy);
    copy = nullptr;
}

static void SDLCALL give_more(void *, SDL_AudioStream *to, int wanted, int)
{
    float block[2 * 1024];
    const int size = 2 * (int)sizeof *block;    // a frame's
    for (int frames = (wanted + size - 1) / size; frames > 0;) {
        int piece = frames < 1024 ? frames : 1024;
        give_sound(give_argument, block, piece);
        if (copy)
            fwrite(block, (size_t)size, (size_t)piece, copy);
        if (!SDL_PutAudioStreamData(to, block, piece * size))
            return;
        frames -= piece;
    }
}

bool open_sound(int rate, GiveSound give, void *argument)
{
    close_sound();
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        set_last_error(SDL_GetError());
        return false;
    }
    give_sound = give;
    give_argument = argument;
    const char *name = os::environment("MOON_SOUND_COPY");
    copy = name ? os::open_stream(name, "ab") : nullptr;
    SDL_AudioSpec form = {SDL_AUDIO_F32, 2, rate};
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &form, give_more, nullptr);
    if (!stream || !SDL_ResumeAudioStreamDevice(stream)) {
        set_last_error(SDL_GetError());
        if (!stream) {
            SDL_QuitSubSystem(SDL_INIT_AUDIO);
            close_copy();
        }
        close_sound();
        return false;
    }
    return true;
}

void close_sound()
{
    if (!stream)
        return;
    SDL_DestroyAudioStream(stream);
    stream = nullptr;
    close_copy();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void update_sound() {}
void hear_sound(GiveSound, void *) {}

}
