// Message boxes and the choice of a folder, by SDL3
#include "../clock.h"
#include "../error.h"
#include "../system.h"
#include "../window.h"
#include <SDL3/SDL.h>
#include <atomic>

namespace platform {

// Characters. SDL's own box is as wide as its longest line; Windows' has a width of its
// own, and cuts off a path that's longer
#ifdef SDL_PLATFORM_WINDOWS
static const size_t LINE = 50;
#else
static const size_t LINE = 76;
#endif

static std::string wrapped(const char *text)
{
    std::string made = text;
    size_t start = 0, blank = 0, slash = 0;
    for (size_t i = 0; i < made.size(); i++) {
        if (made[i] == '\n')
            start = i + 1;
        else if (made[i] == ' ')
            blank = i;
        else if (made[i] == '/' || made[i] == '\\')
            slash = i;
        if (i - start < LINE || made[i] == '\n')
            continue;
        if (blank > start) {
            made[blank] = '\n';
            start = blank + 1;
        } else if (slash > start && slash < i) {    // a long path
            made.insert(slash + 1, 1, '\n');
            start = slash + 2;
        } else if ((made[i] & 0xc0) != 0x80) {  // a long name; not within a character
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
        {{Answer::Folder, "Open folder"}, {Answer::Continue, "Continue"}},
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

bool show_folder(const std::string &folder)
{
    std::string there = os::real_path(folder), address = os::shown_path(there.empty() ? folder : there);
    if (address[0] == '/') {            // (Windows takes a path of its own as it is)
        std::string made = "file://";
        for (unsigned char c : address) {
            char code[4];
            snprintf(code, sizeof code, SDL_isalnum(c) || strchr("/-._~", c) ? "%c" : "%%%02X", c);
            made += code;
        }
        address = made;
    }
    if (SDL_OpenURL(address.c_str()))
        return true;
    set_last_error(SDL_GetError());
    return false;
}

}
