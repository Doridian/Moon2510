// Ours, for src/ built natively (docs/PORT.md)
#ifndef MOON_IO_H
#define MOON_IO_H

#include "windows.h"

// Files looked for, by the C runtime's names: all that src/ takes of one is
// whether it's there
struct _finddata_t {
    char name[260];
};

inline long _findfirst(const char *pattern, _finddata_t *data)
{
    WIN32_FIND_DATAA found;
    HANDLE search = FindFirstFileA(pattern, &found);
    if (search == INVALID_HANDLE_VALUE)
        return -1;
    strcpy(data->name, found.cFileName);
    return (long)search;
}

inline int _findclose(long search) { return FindClose((HANDLE)search) ? 0 : -1; }

#endif
