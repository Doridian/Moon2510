// Message boxes and the choice of a folder, by SDL3
#include "../clock.h"
#include "../error.h"
#include "../window.h"
#include <SDL3/SDL.h>
#include <atomic>

namespace platform {

static const size_t LINE = 76;          // characters

// SDL's own box is as wide as its longest line
static std::string wrapped(const char *text)
{
    std::string made = text;
    size_t start = 0, blank = 0;
    for (size_t i = 0; i < made.size(); i++) {
        if (made[i] == '\n')
            start = i + 1;
        else if (made[i] == ' ')
            blank = i;
        if (i - start < LINE || made[i] == '\n')
            continue;
        if (blank > start) {
            made[blank] = '\n';
            start = blank + 1;
        } else if ((made[i] & 0xc0) != 0x80) {  // a long path; not within a character
            made.insert(i, 1, '\n');
            start = i + 1;
        }
    }
    return made;
}

// The game's, which a box is to be in front of
static SDL_Window *window_there()
{
    int count = 0;
    SDL_Window **all = SDL_GetWindows(&count), *first = count ? all[0] : nullptr;
    SDL_free(all);
    return first;
}

Answer ask(const char *title, const char *text, Choices choices)
{
    struct Named { Answer answer; const char *name; };
    static const Named sets[][3] = {
        {{Answer::Ok, "OK"}},
        {{Answer::Ok, "OK"}, {Answer::Cancel, "Cancel"}},
        {{Answer::Yes, "Yes"}, {Answer::No, "No"}},
        {{Answer::Yes, "Yes"}, {Answer::No, "No"}, {Answer::Cancel, "Cancel"}},
        {{Answer::Retry, "Retry"}, {Answer::Cancel, "Cancel"}},
        {{Answer::Abort, "Abort"}, {Answer::Retry, "Retry"}, {Answer::Ignore, "Ignore"}},
    };
    const Named *set = sets[(int)choices];
    int count = 0;
    while (count < 3 && set[count].name)
        count++;
    // What escape and the box's close give: the one that gives up
    int out = choices == Choices::AbortRetryIgnore ? 0 : count - 1;
    SDL_MessageBoxButtonData buttons[3];
    for (int i = 0; i < count; i++) {
        SDL_MessageBoxButtonFlags flags = 0;
        if (i == 0)
            flags |= SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
        if (i == out)
            flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
        buttons[i] = {flags, i, set[i].name};
    }
    std::string lines = wrapped(text);
    SDL_MessageBoxData box = {};
    box.flags = SDL_MESSAGEBOX_INFORMATION | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
    box.window = window_there();
    box.title = title;
    box.message = lines.c_str();
    box.numbuttons = count;
    box.buttons = buttons;
    int chosen = -1;
    log_line("%s: %s", title, text);
    if (!SDL_ShowMessageBox(&box, &chosen) || chosen < 0 || chosen >= count)
        chosen = out;
    return set[chosen].answer;
}

struct Choice {
    std::atomic<bool> told{false};
    bool failed = false;
    std::string folder;
};

// (it may come from a thread of SDL's)
static void SDLCALL take_choice(void *to, const char *const *folders, int)
{
    Choice *choice = (Choice *)to;
    if (!folders) {
        set_last_error(SDL_GetError());
        choice->failed = true;
    } else if (folders[0]) {
        choice->folder = folders[0];
    }
    choice->told = true;
}

bool choose_folder(std::string *folder)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {       // the desktop's answer comes with its events
        set_last_error(SDL_GetError());
        return false;
    }
    Choice choice;
    SDL_ShowOpenFolderDialog(take_choice, &choice, nullptr, nullptr, false);
    while (!choice.told) {
        SDL_PumpEvents();
        clock_sleep(10);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    *folder = choice.folder;
    return !choice.failed;
}

}
