// What's told to the player and to the log (docs/PLATFORM.md, "Errors").
// Texts are UTF-8.
#ifndef MOON_PLATFORM_ERROR_H
#define MOON_PLATFORM_ERROR_H

namespace platform {

enum class Choices { Ok, OkCancel, YesNo, YesNoCancel, RetryCancel, AbortRetryIgnore, FolderContinue };
enum class Answer { Ok, Cancel, Yes, No, Retry, Abort, Ignore, Folder, Continue };

// A box over the window, until it's answered. Headless there's none: it goes
// to the log, and the answer is the one that gives up (Cancel, No, Abort, Continue)
Answer ask(const char *title, const char *text, Choices choices = Choices::Ok);

// The log is the standard error output, and from here on this file too. True: the
// one of the last time is kept beside it, .old
bool log_start(const char *path);
int log_file();                         // its number, -1: there's none

// What was done last, for the log if the program ends by a mistake: a line,
// kept with its time until it's pushed out by newer ones. By any thread
void note(const char *format, ...) __attribute__((format(printf, 1, 2)));
void write_notes(int file);             // the oldest first; a fault's handler may

// A line to the log, as printf
void log_line(const char *format, ...) __attribute__((format(printf, 1, 2)));
// The text shown and the program ended, with 1
[[noreturn]] void fail(const char *text);

// Why the layer's last call that failed did, for the log
const char *last_error();
void set_last_error(const char *text);

}

#endif
