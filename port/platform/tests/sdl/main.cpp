// The SDL3 side tried without a screen or a loudspeaker (SDL's own drivers
// that are none): the window made, events sent through SDL's queue, samples
// asked for.
#include "../../clock.h"
#include "../../error.h"
#include "../../sound.h"
#include "../../window.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <stdio.h>
#include "clipboard.h"

using namespace platform;

static int failures;
static std::atomic<int> given;

#define CHECK(what)                                                             \
    do {                                                                        \
        if (!(what)) {                                                          \
            printf("sdl:%d: %s (%s)\n", __LINE__, #what, last_error());         \
            failures++;                                                         \
        }                                                                       \
    } while (0)

static void give(void *, float *samples, int frames)
{
    for (int i = 0; i < frames * 2; i++)
        samples[i] = 0;
    given += frames;
}

static void send_key(SDL_Scancode code, SDL_Keycode made, bool down, bool repeat, const char *text)
{
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.scancode = code;
    event.key.key = made;
    event.key.down = down;
    event.key.repeat = repeat;
    SDL_PushEvent(&event);
    if (!text)
        return;
    event = {};
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.text = text;
    SDL_PushEvent(&event);
}

int main(int count, char **arguments)
{
    if (count > 1)
        return test_clipboard(count, arguments);
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    CHECK(open_window("test", 640, 480));
    show_window(true);
    CHECK(window_size().width == 640 && window_size().height == 480 && screen_size().width > 0);
    Event event;
    while (next_window_event(&event)) {
    }
    drop_input();

    send_key(SDL_SCANCODE_Q, SDLK_A, true, false, "a");         // a French keyboard
    send_key(SDL_SCANCODE_Q, SDLK_A, true, true, "a");
    send_key(SDL_SCANCODE_Q, SDLK_A, false, false, nullptr);
    send_key(SDL_SCANCODE_UP, SDLK_UP, true, false, nullptr);
    SDL_Event sent = {};
    sent.type = SDL_EVENT_MOUSE_WHEEL;
    sent.wheel.y = 0.5f;
    SDL_PushEvent(&sent);
    sent = {};
    sent.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    sent.button.button = SDL_BUTTON_RIGHT;
    sent.button.down = true;
    SDL_PushEvent(&sent);
    sent = {};
    sent.type = SDL_EVENT_QUIT;
    SDL_PushEvent(&sent);
    CHECK(next_window_event(&event) && event.kind == Event::Close);
    CHECK(next_input_event(&event) && event.kind == Event::Key && event.down && event.key == 0x10
          && event.windows_key == 'A' && event.text[0] == 'a' && !event.text[1]);
    CHECK(next_input_event(&event) && event.kind == Event::Key && !event.down && event.key == 0x10);
    CHECK(next_input_event(&event) && event.key == 0xc8 && event.windows_key == 0x26 && !event.text[0]);
    CHECK(next_input_event(&event) && event.kind == Event::Wheel && event.x == 60);
    CHECK(next_input_event(&event) && event.kind == Event::Button && event.key == 1);
    CHECK(!next_input_event(&event) && key_down(0xc8) && !key_down(0x10) && button_down(1));

    CHECK(open_sound(OUTPUT_RATE, give, nullptr));
    for (int i = 0; i < 200 && !given; i++)
        clock_sleep(10);
    CHECK(given > 0);
    close_sound();
    int before = given;
    clock_sleep(50);
    CHECK(given == before);
    close_window();
    CHECK(!window_open());
    printf("sdl      %s\n", failures ? "FAILED" : "ok");
    return failures != 0;
}
