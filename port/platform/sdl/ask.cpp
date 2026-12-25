// Message boxes by SDL3
#include "../error.h"
#include <SDL3/SDL.h>

namespace platform {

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
    SDL_MessageBoxData box = {};
    box.flags = SDL_MESSAGEBOX_INFORMATION | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
    box.title = title;
    box.message = text;
    box.numbuttons = count;
    box.buttons = buttons;
    int chosen = -1;
    log_line("%s: %s", title, text);
    if (!SDL_ShowMessageBox(&box, &chosen) || chosen < 0 || chosen >= count)
        chosen = out;
    return set[chosen].answer;
}

}
