// What's told to the player and to the log (docs/PLATFORM.md, "Errors").
// Texts are UTF-8.
#ifndef MOON_PLATFORM_ERROR_H
#define MOON_PLATFORM_ERROR_H

namespace platform {

enum class Choices { Ok, OkCancel, YesNo, YesNoCancel, RetryCancel, AbortRetryIgnore };
enum class Answer { Ok, Cancel, Yes, No, Retry, Abort, Ignore };

// A box over the window, until it's answered. Headless there's none: it goes
// to the log, and the answer is the one that gives up (Cancel, No, Abort)
Answer ask(const char *title, const char *text, Choices choices = Choices::Ok);

// A line to the standard error output, as printf
void log_line(const char *format, ...) __attribute__((format(printf, 1, 2)));
// The text shown and the program ended, with 1
[[noreturn]] void fail(const char *text);

// Why the layer's last call that failed did, for the log
const char *last_error();
void set_last_error(const char *text);

}

#endif
