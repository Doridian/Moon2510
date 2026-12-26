// Where the program itself is (docs/PLATFORM.md)
#ifndef MOON_PLATFORM_PROGRAM_H
#define MOON_PLATFORM_PROGRAM_H

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

namespace platform {

// Its file's path, without links; empty if the system doesn't say
inline std::string program_path()
{
    char path[PATH_MAX];
#ifdef __APPLE__
    char given[PATH_MAX];
    uint32_t size = sizeof given;
    return !_NSGetExecutablePath(given, &size) && realpath(given, path) ? path : "";
#else
    ssize_t length = readlink("/proc/self/exe", path, sizeof path);
    return length > 0 && length < (ssize_t)sizeof path ? std::string(path, length) : std::string();
#endif
}

}

#endif
