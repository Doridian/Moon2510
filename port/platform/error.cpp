#include "error.h"
#include <mutex>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>

namespace platform {

static std::mutex log_lock;
static thread_local std::string last;

void log_line(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    std::lock_guard<std::mutex> held(log_lock);
    fputs("moon2510: ", stderr);
    vfprintf(stderr, format, arguments);
    fputc('\n', stderr);
    va_end(arguments);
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
