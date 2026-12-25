// What's told of a message that's refused (received.h)
#include <atomic>
#include <stdarg.h>
#include <stdio.h>
#include "received.h"
#include "../platform/error.h"

void moon_refused(const char *format, ...)
{
    static std::atomic<int> told;
    char text[200];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    if (told++ < 50)
        platform::log_line("the network: refused: %s", text);
    else
        platform::note("the network: refused: %s", text);
}
