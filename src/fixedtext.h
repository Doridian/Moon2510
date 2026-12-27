// A text put together in a buffer of a fixed size, which it never writes past. What doesn't fit
// is left out, and is_whole says so: ask it before a path is used, as one cut short may be
// another file's
#ifndef E2150_FIXEDTEXT_H
#define E2150_FIXEDTEXT_H

#include <stddef.h>

template<size_t size>
class FixedText {
public:
    FixedText() { clear(); }

    void clear()
    {
        used = 0;
        text[0] = 0;
        whole = true;
    }

    FixedText &assign(const char *from)
    {
        clear();
        return add(from);
    }

    FixedText &add(const char *from)
    {
        return add(from, size);
    }

    FixedText &add(const char *from, size_t count)
    {
        while (count && *from) {
            if (used == size - 1) {
                whole = false;
                break;
            }
            text[used++] = *from++;
            count--;
        }
        text[used] = 0;
        return *this;
    }

    void cut(size_t at)
    {
        if (at < used) {
            used = at;
            text[used] = 0;
        }
    }

    const char *chars() const { return text; }
    size_t length() const { return used; }
    bool is_whole() const { return whole; }

private:
    static_assert(size > 0);
    char text[size];
    size_t used;
    bool whole;
};

#endif
