// What Windows' side of the layer has in common: its texts are of 16 bits
#ifndef MOON_PLATFORM_WINDOWS_TEXT_H
#define MOON_PLATFORM_WINDOWS_TEXT_H

#include <string>

namespace platform::os {

std::wstring wide(const std::string &text);             // from UTF-8
std::string narrow(const wchar_t *text);                // to UTF-8
// A path for Windows' functions: with "\", and the long ones as they take them
std::wstring wide_path(const std::string &path);
// One that Windows gave, for the port: with "/", and nothing before the drive or the server
std::string port_path(const wchar_t *path);

// The last error of Windows' own, as errno, which error_text() goes by
bool keep_error(bool good);

}

#endif
