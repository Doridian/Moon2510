// The C runtime's functions over 16-bit characters (port/include/msvc.h),
// which the system's, of 32 bits, can't stand in for. The locale is C's.
#include <windows.h>

extern "C" {

size_t moon_wcslen(const wchar_t *text)
{
    size_t length = 0;
    while (text[length])
        length++;
    return length;
}

wchar_t moon_towlower(wchar_t c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

int moon_iswspace(wchar_t c) { return c == ' ' || c >= 9 && c <= 13; }

int moon_wcsncmp(const wchar_t *a, const wchar_t *b, size_t count)
{
    for (; count; count--, a++, b++)
        if (*a != *b || !*a)
            return *a < *b ? -1 : *a > *b;
    return 0;
}

int moon_wcscmp(const wchar_t *a, const wchar_t *b) { return moon_wcsncmp(a, b, (size_t)-1); }

int moon_wcsnicmp(const wchar_t *a, const wchar_t *b, size_t count)
{
    for (; count; count--, a++, b++) {
        int difference = moon_towlower(*a) - moon_towlower(*b);
        if (difference || !*a)
            return difference;
    }
    return 0;
}

int moon_wcsicmp(const wchar_t *a, const wchar_t *b) { return moon_wcsnicmp(a, b, (size_t)-1); }

wchar_t *moon_wcscpy(wchar_t *to, const wchar_t *from)
{
    wchar_t *at = to;
    while ((*at++ = *from++) != 0) {}
    return to;
}

wchar_t *moon_wcsncpy(wchar_t *to, const wchar_t *from, size_t count)
{
    size_t i = 0;
    for (; i < count && from[i]; i++)
        to[i] = from[i];
    for (; i < count; i++)
        to[i] = 0;
    return to;
}

wchar_t *moon_wcscat(wchar_t *to, const wchar_t *from)
{
    moon_wcscpy(to + moon_wcslen(to), from);
    return to;
}

wchar_t *moon_wcsnset(wchar_t *text, wchar_t value, size_t count)
{
    for (size_t i = 0; i < count && text[i]; i++)
        text[i] = value;
    return text;
}

int32_t moon_wcstol(const wchar_t *text, wchar_t **end, int base)
{
    // A number's characters are all ASCII: the C library reads it from a copy
    size_t length = moon_wcslen(text);
    char *copy = (char *)malloc(length + 1);
    for (size_t i = 0; i <= length; i++)
        copy[i] = (unsigned)text[i] < 128 ? (char)text[i] : '?';
    char *after;
    long long value = strtoll(copy, &after, base);
    if (end)
        *end = (wchar_t *)text + (after - copy);
    free(copy);
    return value > INT32_MAX ? INT32_MAX : value < INT32_MIN ? INT32_MIN : (int32_t)value;
}

int moon_wtoi(const wchar_t *text)
{
    while (moon_iswspace(*text))
        text++;
    int negative = *text == '-';
    if (*text == '-' || *text == '+')
        text++;
    unsigned value = 0;
    for (; *text >= '0' && *text <= '9'; text++)
        value = value * 10 + (*text - '0');
    return negative ? -(int)value : (int)value;
}

// _itow: a base of ten is the only one with a sign
wchar_t *int_to_text(int value, wchar_t *text, int base)
{
    char made[36];
    char *at = made + sizeof made;
    *--at = 0;
    unsigned rest = base == 10 && value < 0 ? 0u - (unsigned)value : (unsigned)value;
    do
        *--at = "0123456789abcdefghijklmnopqrstuvwxyz"[rest % base];
    while (rest /= base);
    if (base == 10 && value < 0)
        *--at = '-';
    wchar_t *to = text;
    while ((*to++ = *at++) != 0) {}
    return text;
}

// The game reads only numbers with it: a copy in ASCII does
int moon_swscanf(const wchar_t *text, const wchar_t *format, ...)
{
    size_t length = moon_wcslen(text), format_length = moon_wcslen(format);
    char *copy = (char *)malloc(length + format_length + 2);
    for (size_t i = 0; i <= length; i++)
        copy[i] = (unsigned)text[i] < 128 ? (char)text[i] : '?';
    char *plain = copy + length + 1;
    for (size_t i = 0; i <= format_length; i++)
        plain[i] = (char)format[i];
    va_list arguments;
    va_start(arguments, format);
    int read = vsscanf(copy, plain, arguments);
    va_end(arguments);
    free(copy);
    return read;
}

// A formatted text's characters, as many as fit, all counted
struct Text {
    wchar_t *text;
    size_t size;
    size_t length;
    void add(wchar_t c)
    {
        if (length < size)
            text[length] = c;
        length++;
    }
};

// -1 where the text doesn't fit, then without an end; %s and %c are wide,
// %S and %hs, %C and %hc narrow
int moon_vsnwprintf(wchar_t *text, size_t size, const wchar_t *format, va_list given)
{
    va_list arguments;
    va_copy(arguments, given);
    Text out = {text, size, 0};
    while (*format) {
        if (*format != '%') {
            out.add(*format++);
            continue;
        }
        char one[64] = "%";
        size_t length = 1;
        int left = 0, zero = 0, width = 0, precision = -1, narrow = 0, wide = 0, longer = 0;
        for (format++; *format && strchr("-+ #0", (char)*format) && *format < 128; format++) {
            left |= *format == '-';
            zero |= *format == '0';
            if (length < 8)
                one[length++] = (char)*format;
        }
        if (*format == '*') {
            width = va_arg(arguments, int);
            format++;
            if (width < 0) {
                left = 1;
                one[length++] = '-';
                width = -width;
            }
        } else
            for (; *format >= '0' && *format <= '9'; format++)
                width = width * 10 + *format - '0';
        if (*format == '.') {
            precision = 0;
            if (*++format == '*') {
                precision = va_arg(arguments, int);
                format++;
            } else
                for (; *format >= '0' && *format <= '9'; format++)
                    precision = precision * 10 + *format - '0';
        }
        for (;; format++) {
            if (*format == 'h')
                narrow = 1;
            else if (*format == 'l')
                wide = 1;
            else if (*format == 'I' && format[1] == '6' && format[2] == '4') {
                longer = 1;
                format += 2;
            } else
                break;
        }
        char kind = (char)*format;
        if (!*format)
            break;
        format++;
        if (kind == 's' || kind == 'S' || kind == 'c' || kind == 'C') {
            int bytes = !wide && (narrow || kind == 'S' || kind == 'C');
            const wchar_t *from = 0;
            const char *from_bytes = 0;
            wchar_t single[2] = {0, 0};
            size_t count = 1;
            if (kind == 'c' || kind == 'C') {
                single[0] = (wchar_t)va_arg(arguments, int);
                if (bytes)
                    single[0] &= 0xff;
                from = single;
            } else if (bytes) {
                from_bytes = va_arg(arguments, const char *);
                if (!from_bytes)
                    from_bytes = "(null)";
                count = strnlen(from_bytes, (size_t)precision);
            } else {
                from = va_arg(arguments, const wchar_t *);
                if (!from)
                    from = L"(null)";
                for (count = 0; count < (size_t)precision && from[count];)
                    count++;
            }
            for (size_t i = count; !left && i < (size_t)width; i++)
                out.add(zero ? '0' : ' ');
            for (size_t i = 0; i < count; i++)
                out.add(from ? from[i] : (wchar_t)(unsigned char)from_bytes[i]);
            for (size_t i = count; left && i < (size_t)width; i++)
                out.add(' ');
            continue;
        }
        if (width)
            length += snprintf(one + length, 16, "%d", width);
        if (precision >= 0)
            length += snprintf(one + length, 16, ".%d", precision);
        char made[512];
        if (strchr("diouxX", kind)) {
            snprintf(one + length, 8, longer ? "ll%c" : "%c", kind);
            if (longer)
                snprintf(made, sizeof made, one, va_arg(arguments, long long));
            else {
                int value = va_arg(arguments, int);
                snprintf(made, sizeof made, one, narrow ? kind == 'd' || kind == 'i' ? (int)(short)value
                         : (int)(unsigned short)value : value);
            }
        } else if (strchr("eEfgG", kind)) {
            snprintf(one + length, 8, "%c", kind);
            snprintf(made, sizeof made, one, va_arg(arguments, double));
        } else if (kind == 'p') {
            snprintf(made, sizeof made, "%08X", (unsigned)(uintptr_t)va_arg(arguments, void *));
        } else {
            made[0] = kind;
            made[1] = 0;
        }
        for (const char *at = made; *at; at++)
            out.add((unsigned char)*at);
    }
    va_end(arguments);
    if (out.length < size)
        text[out.length] = 0;
    return out.length > size ? -1 : (int)out.length;
}

}

const wchar_t *moon_wcschr(const wchar_t *text, wchar_t wanted)
{
    for (;; text++) {
        if (*text == wanted)
            return text;
        if (!*text)
            return 0;
    }
}

wchar_t *moon_wcschr(wchar_t *text, wchar_t wanted)
{
    return (wchar_t *)moon_wcschr((const wchar_t *)text, wanted);
}

const wchar_t *moon_wcsstr(const wchar_t *text, const wchar_t *wanted)
{
    size_t length = moon_wcslen(wanted);
    for (;; text++) {
        if (!moon_wcsncmp(text, wanted, length))
            return text;
        if (!*text)
            return 0;
    }
}

wchar_t *moon_wcsstr(wchar_t *text, const wchar_t *wanted)
{
    return (wchar_t *)moon_wcsstr((const wchar_t *)text, wanted);
}
