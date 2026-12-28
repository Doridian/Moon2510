// No box to show: it goes to the log, and the answer is the one that gives up
#include "../error.h"
#include "../window.h"

namespace platform {

Answer ask(const char *title, const char *text, Choices choices)
{
    log_line("%s: %s", title, text);
    switch (choices) {
    case Choices::Ok:
        return Answer::Ok;
    case Choices::YesNo:
        return Answer::No;
    case Choices::AbortRetryIgnore:
        return Answer::Abort;
    case Choices::FolderContinue:
        return Answer::Continue;
    default:
        return Answer::Cancel;
    }
}

bool choose_folder(std::string *)
{
    set_last_error("nobody is there to choose a folder");
    return false;
}

bool show_folder(const std::string &)
{
    set_last_error("nobody is there to look at a folder");
    return false;
}

}
