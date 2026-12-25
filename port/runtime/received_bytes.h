// How what other machines sent is taken apart to be looked through
// (turncheck.cpp, ordercheck.cpp, setupcheck.cpp).
#ifndef MOON_RECEIVED_BYTES_H
#define MOON_RECEIVED_BYTES_H

#include <string.h>
#include <windows.h>

// A message's bytes, taken from the front
class Bytes {
public:
    Bytes(const BYTE *bytes, int size) : at(bytes), left(size) {}

    // An int; whether there was one
    bool take(int *value)
    {
        if (left < 4)
            return false;
        memcpy(value, at, 4);
        skip(4);
        return true;
    }
    // Something with its own size before it, which counts `counted` bytes besides
    bool take_sized(int counted, Bytes *what)
    {
        int size;
        if (!take(&size) || size < counted || size - 4 > left)
            return false;
        *what = Bytes(at, size - 4);
        skip(size - 4);
        return true;
    }
    // Anything of a fixed size
    template <class T>
    bool take_whole(T *what)
    {
        if (left < (int)sizeof *what)
            return false;
        memcpy(what, at, sizeof *what);
        skip(sizeof *what);
        return true;
    }
    void skip(int count) { at += count; left -= count; }

    const BYTE *at;
    int left;
};

#endif
