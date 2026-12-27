// What Windows' handles are here: the platform layer's own, not for the game.
#ifndef MOON_PLATFORM_WINDOWS_OBJECTS_H
#define MOON_PLATFORM_WINDOWS_OBJECTS_H

#include <windows.h>
#undef min
#undef max
#include <string>
#include "threads.h"

namespace platform {

struct Object {
    virtual ~Object() {}                // by CloseHandle
    virtual Waitable *waited() { return nullptr; }
    virtual bool set(bool) { return false; }            // an event's
    virtual bool release(int) { return false; }         // a semaphore's
    virtual bool close() { return true; }               // CloseHandle's answer
    virtual class File *file() { return nullptr; }
};

// 0 for a handle that's none
inline Object *object_of(HANDLE handle)
{
    return handle && handle != INVALID_HANDLE_VALUE ? (Object *)handle : nullptr;
}

void set_windows_error(DWORD error);    // for GetLastError

// The code page of the game's texts in bytes: 1250, 1251 or 1252, which it
// is at first
void set_code_page(int page);
int byte_of(char16_t c);                // -1: the page hasn't got it
char16_t wide_of(unsigned char c, int page = 0);      // 0: the one set
std::string utf8_of(const WCHAR *text);
// Asked when the player closes the window, if it's set: 1, and it stays open for now
extern int (*ask_before_closing)();
std::string utf8_of_bytes(const char *text);
// A file's name or path, which the system has in UTF-8, for a text of the game's ('?' for what the
// page hasn't got), and for the log. One that isn't UTF-8 is taken to be in bytes of the page
std::string bytes_of_utf8(const std::string &text);
std::string utf8_of_name(const std::string &name);

}

#endif
