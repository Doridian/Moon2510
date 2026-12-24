// No box to show: it goes to the log, and the answer is the one that gives up
#include "../error.h"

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
    default:
        return Answer::Cancel;
    }
}

}
