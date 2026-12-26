// The C runtime's functions over 16-bit characters (port/include/msvc.h),
// which the system's, of 32 bits, can't stand in for. The locale is C's.
#include <windows.h>
#undef min
#undef max
#include <string>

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

// A copy for the C library to read numbers from, whose characters are all ASCII
static std::string ascii_of(const wchar_t *text)
{
    std::string copy;
    for (; *text; text++)
        copy += (unsigned)*text < 128 ? (char)*text : '?';
    return copy;
}

int32_t moon_wcstol(const wchar_t *text, wchar_t **end, int base)
{
    std::string copy = ascii_of(text);
    char *after;
    long long value = strtoll(copy.c_str(), &after, base);
    if (end)
        *end = (wchar_t *)text + (after - copy.c_str());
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

// The game reads only numbers with it
int moon_swscanf(const wchar_t *text, const wchar_t *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int read = vsscanf(ascii_of(text).c_str(), ascii_of(format).c_str(), arguments);
    va_end(arguments);
    return read;
}

// --- formatted texts ---------------------------------------------------------------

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
    void pad(char with, size_t from, int to)
    {
        for (size_t i = from; i < (size_t)to; i++)
            add(with);
    }
};

// (in a struct, a function can take from a caller's list: va_list is an array)
struct Arguments {
    va_list list;
};

// What a % and the characters after it ask for
struct Field {
    char plain[64] = "%";               // the same for the C library's printf, as far as it's read
    size_t plain_length = 1;
    bool left = false;
    bool zero = false;
    int width = 0;
    int precision = -1;                 // -1: none is given
    bool narrow = false;                // h
    bool wide = false;                  // l
    bool longer = false;                // I64
    char kind = 0;                      // the letter; 0: the format ends before it
};

static int read_digits(const wchar_t *&format)
{
    int value = 0;
    for (; *format >= '0' && *format <= '9'; format++)
        value = value * 10 + *format - '0';
    return value;
}

// From behind the %, to behind the letter
static Field read_field(const wchar_t *&format, Arguments &arguments)
{
    Field field;
    for (; *format && strchr("-+ #0", (char)*format) && *format < 128; format++) {
        field.left |= *format == '-';
        field.zero |= *format == '0';
        if (field.plain_length < 8)
            field.plain[field.plain_length++] = (char)*format;
    }
    if (*format == '*') {
        format++;
        field.width = va_arg(arguments.list, int);
        if (field.width < 0) {
            field.left = true;
            field.plain[field.plain_length++] = '-';
            field.width = -field.width;
        }
    } else {
        field.width = read_digits(format);
    }
    if (*format == '.') {
        format++;
        if (*format == '*') {
            format++;
            field.precision = va_arg(arguments.list, int);
        } else {
            field.precision = read_digits(format);
        }
    }
    for (;; format++) {
        if (*format == 'h') {
            field.narrow = true;
        } else if (*format == 'l') {
            field.wide = true;
        } else if (*format == 'I' && format[1] == '6' && format[2] == '4') {
            field.longer = true;
            format += 2;
        } else {
            break;
        }
    }
    field.kind = (char)*format;
    if (*format)
        format++;
    return field;
}

// %s and %c are wide, %S and %hs, %C and %hc narrow
static void add_characters(Text &out, const Field &field, Arguments &arguments)
{
    bool bytes = !field.wide && (field.narrow || field.kind == 'S' || field.kind == 'C');
    const wchar_t *from = 0;
    const char *from_bytes = 0;
    wchar_t single = 0;
    size_t count = 1;
    if (field.kind == 'c' || field.kind == 'C') {
        single = (wchar_t)va_arg(arguments.list, int);
        if (bytes)
            single &= 0xff;
        from = &single;
    } else if (bytes) {
        from_bytes = va_arg(arguments.list, const char *);
        if (!from_bytes)
            from_bytes = "(null)";
        count = strnlen(from_bytes, (size_t)field.precision);
    } else {
        from = va_arg(arguments.list, const wchar_t *);
        if (!from)
            from = L"(null)";
        for (count = 0; count < (size_t)field.precision && from[count];)
            count++;
    }
    if (!field.left)
        out.pad(field.zero ? '0' : ' ', count, field.width);
    for (size_t i = 0; i < count; i++)
        out.add(from ? from[i] : (wchar_t)(unsigned char)from_bytes[i]);
    if (field.left)
        out.pad(' ', count, field.width);
}

// Numbers, as the C library writes them; a letter that's none as it is
static void add_number(Text &out, Field &field, Arguments &arguments)
{
    char *plain = field.plain;
    size_t length = field.plain_length;
    char kind = field.kind;
    if (field.width)
        length += snprintf(plain + length, 16, "%d", field.width);
    if (field.precision >= 0)
        length += snprintf(plain + length, 16, ".%d", field.precision);
    snprintf(plain + length, 8, field.longer && strchr("diouxX", kind) ? "ll%c" : "%c", kind);
    char made[512];
    if (strchr("diouxX", kind)) {
        if (field.longer) {
            snprintf(made, sizeof made, plain, va_arg(arguments.list, long long));
        } else {
            int value = va_arg(arguments.list, int);
            if (field.narrow)
                value = kind == 'd' || kind == 'i' ? (int)(short)value : (int)(unsigned short)value;
            snprintf(made, sizeof made, plain, value);
        }
    } else if (strchr("eEfgG", kind)) {
        snprintf(made, sizeof made, plain, va_arg(arguments.list, double));
    } else if (kind == 'p') {
        snprintf(made, sizeof made, "%08X", (unsigned)(uintptr_t)va_arg(arguments.list, void *));
    } else {
        made[0] = kind;
        made[1] = 0;
    }
    for (const char *at = made; *at; at++)
        out.add((unsigned char)*at);
}

// -1 where the text doesn't fit, then without an end
int moon_vsnwprintf(wchar_t *text, size_t size, const wchar_t *format, va_list given)
{
    Arguments arguments;
    va_copy(arguments.list, given);
    Text out = {text, size, 0};
    while (*format) {
        if (*format != '%') {
            out.add(*format++);
            continue;
        }
        format++;
        Field field = read_field(format, arguments);
        if (!field.kind)
            break;
        if (strchr("sScC", field.kind))
            add_characters(out, field, arguments);
        else
            add_number(out, field, arguments);
    }
    va_end(arguments.list);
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
