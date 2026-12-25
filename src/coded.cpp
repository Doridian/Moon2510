// A text with the characters that mean something where it goes written
// otherwise: "<" in what's shown, where it begins a colour, and "%" and the
// quote in what the lobby is told, as numbers. what: 2 the first, 4 the
// others, 5 those back.
#include <windows.h>
#include <string.h>
#include <ctype.h>
#include "string.h"

extern "C" const char g_empty_line[];       // the empty line, in bytes
extern "C" const WCHAR g_empty_wide_text[];  // and in UTF-16
extern "C" const char DAT_00753b0c[];       // what's written for "<",
extern "C" const char DAT_00753b08[];       // for "%"
extern "C" const char DAT_00753b04[];       // and for the quote
extern "C" const WCHAR LSDAT_00772cc8[];    // the same in UTF-16
extern "C" const WCHAR LSDAT_00772cc0[];
extern "C" const WCHAR LSDAT_00772cb8[];

extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, unsigned what)
{
    int at;
    ByteText left, made, one, joined, part, rest;
    left.make(text);
    made.init();
    one.init();
    if (what & 2) {
        made.assign(g_empty_line);
        while ((at = left.find('<', -1)) >= 0) {
            made.append(join_byte_texts(&joined, left.left(&part, at), DAT_00753b0c)->buffer->text);
            joined.destroy();
            part.destroy();
            left.ref(left.right(&rest, left.buffer->length - at - 1));
            rest.destroy();
        }
        made.append(left.buffer->text);
        left.ref(&made);
    }
    if (what & 4) {
        if (what & 1) {
            made.assign(g_empty_line);
            while ((at = left.find('%', -1)) >= 0) {
                // The second digit is taken for one by what the first is
                char high = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 1) - '0' : tolower(left.own_char(at + 1)) - ('a' - 10);
                char low = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 2) - '0' : tolower(left.own_char(at + 2)) - ('a' - 10);
                one.assign((char)(high * 16 + low));
                made.append(join_strings(&joined, left.left(&part, at), &one)->buffer->text);
                joined.destroy();
                part.destroy();
                left.ref(left.right(&rest, left.buffer->length - at - 3));
                rest.destroy();
            }
            made.append(left.buffer->text);
            left.ref(&made);
        } else {
            made.assign(g_empty_line);
            while ((at = left.find('%', -1)) >= 0) {
                made.append(join_byte_texts(&joined, left.left(&part, at), DAT_00753b08)->buffer->text);
                joined.destroy();
                part.destroy();
                left.ref(left.right(&rest, left.buffer->length - at - 1));
                rest.destroy();
            }
            made.append(left.buffer->text);
            left.ref(&made);
            made.assign(g_empty_line);
            while ((at = left.find('"', -1)) >= 0) {
                made.append(join_byte_texts(&joined, left.left(&part, at), DAT_00753b04)->buffer->text);
                joined.destroy();
                part.destroy();
                left.ref(left.right(&rest, left.buffer->length - at - 1));
                rest.destroy();
            }
            made.append(left.buffer->text);
            left.ref(&made);
        }
    }
    out->copy(&left);
    one.release();
    made.release();
    left.release();
    return out;
}

extern "C" WideText *__stdcall LS_006b0230(WideText *out, const WCHAR *text, unsigned what)
{
    int at;
    WideText left, made, one, joined, part, rest;
    left.make(text);
    made.init();
    one.init();
    if (what & 2) {
        made.assign(g_empty_wide_text);
        while ((at = left.find(L'<', -1)) >= 0) {
            made.append(join_wide_text_and_characters(&joined, left.left(&part, at),
                                                      LSDAT_00772cc8)->buffer->text);
            joined.destroy();
            part.destroy();
            left.ref(left.right(&rest, left.buffer->length - at - 1));
            rest.destroy();
        }
        made.append(left.buffer->text);
        left.ref(&made);
    }
    if (what & 4) {
        if (what & 1) {
            made.assign(g_empty_wide_text);
            while ((at = left.find(L'%', -1)) >= 0) {
                // The second digit is taken for one by what the first is
                WCHAR high = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 1) - '0' : tolower(left.own_char(at + 1)) - ('a' - 10);
                WCHAR low = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 2) - '0' : tolower(left.own_char(at + 2)) - ('a' - 10);
                one.assign((WCHAR)(high * 16 + low));
                made.append(join_wide_texts(&joined, left.left(&part, at), &one)->buffer->text);
                joined.destroy();
                part.destroy();
                left.ref(left.right(&rest, left.buffer->length - at - 3));
                rest.destroy();
            }
            made.append(left.buffer->text);
            left.ref(&made);
        } else {
            made.assign(g_empty_wide_text);
            while ((at = left.find(L'%', -1)) >= 0) {
                made.append(join_wide_text_and_characters(&joined, left.left(&part, at),
                                                          LSDAT_00772cc0)->buffer->text);
                joined.destroy();
                part.destroy();
                left.ref(left.right(&rest, left.buffer->length - at - 1));
                rest.destroy();
            }
            made.append(left.buffer->text);
            left.ref(&made);
            made.assign(g_empty_wide_text);
            while ((at = left.find(L'"', -1)) >= 0) {
                made.append(join_wide_text_and_characters(&joined, left.left(&part, at),
                                                          LSDAT_00772cb8)->buffer->text);
                joined.destroy();
                part.destroy();
                left.ref(left.right(&rest, left.buffer->length - at - 1));
                rest.destroy();
            }
            made.append(left.buffer->text);
            left.ref(&made);
        }
    }
    out->copy(&left);
    one.release();
    made.release();
    left.release();
    return out;
}
