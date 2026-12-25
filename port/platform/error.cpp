#include "error.h"
#include "clock.h"
#include <atomic>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <mutex>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>

namespace platform {

static std::mutex log_lock;
static int file = -1;
static const int NOTES = 100;
static struct { char text[140]; } notes[NOTES];
static std::atomic<unsigned> noted{0};

bool log_start(const char *path)
{
    // (for the user's eyes: it says what the player's files are called)
    std::string old = std::string(path) + ".old";
    if (!rename(path, old.c_str()))
        chmod(old.c_str(), 0600);
    file = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC, 0600);
    return file >= 0;
}

int log_file() { return file; }

void note(const char *format, ...)
{
    char *text = notes[noted++ % NOTES].text;
    uint32_t now = clock_milliseconds();
    int length = snprintf(text, sizeof notes->text, "  %u.%03u ", now / 1000, now % 1000);
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text + length, sizeof notes->text - length, format, arguments);
    va_end(arguments);
}

static void write_all(int to, const char *text)
{
    if (write(to, text, strlen(text)) < 0) {
        // nobody left to tell
    }
}

void write_notes(int to)
{
    unsigned end = noted;
    for (unsigned i = end > NOTES ? end - NOTES : 0; i != end; i++) {
        write_all(to, notes[i % NOTES].text);
        write_all(to, "\n");
    }
}
static thread_local std::string last;

void log_line(const char *format, ...)
{
    char text[2000];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    std::lock_guard<std::mutex> held(log_lock);
    fprintf(stderr, "moon2510: %s\n", text);
    if (file >= 0)
        dprintf(file, "%s\n", text);
}

void fail(const char *text)
{
    log_line("%s", text);
    ask("Moon2510", text);
    exit(1);
}

const char *last_error() { return last.c_str(); }
void set_last_error(const char *text) { last = text; }

}
