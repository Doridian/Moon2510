// A text with the characters that mean something where it goes written
// otherwise: "<" in what's shown, where it begins a colour, and "%" and the
// quote in what the lobby is told, as numbers. what: 2 the first, 4 the
// others, 5 those back.
#include <windows.h>
#include <string.h>
#include <ctype.h>
#include "string.h"

extern "C" const char LSDAT_0077ac84[];     // the empty line, in bytes
extern "C" const WCHAR LSDAT_0077ae2c[];    // and in UTF-16
extern "C" const char DAT_00753b0c[];       // what's written for "<",
extern "C" const char DAT_00753b08[];       // for "%"
extern "C" const char DAT_00753b04[];       // and for the quote
extern "C" const WCHAR LSDAT_00772cc8[];    // the same in UTF-16
extern "C" const WCHAR LSDAT_00772cc0[];
extern "C" const WCHAR LSDAT_00772cb8[];

extern "C" Type_006fe590 *__stdcall FUN_00698820(Type_006fe590 *out, const char *text, unsigned what)
{
    int at;
    Type_006fe590 left, made, one, joined, part, rest;
    left.make(text);
    made.init();
    one.init();
    if (what & 2) {
        made.assign(LSDAT_0077ac84);
        while ((at = left.FUN_006ff540('<', -1)) >= 0) {
            made.append(FUN_006ff6a0(&joined, left.FUN_006ff440(&part, at), DAT_00753b0c)->field_0->field_c);
            joined.destroy();
            part.destroy();
            left.ref(left.FUN_006ff4c0(&rest, left.field_0->field_8 - at - 1));
            rest.destroy();
        }
        made.append(left.field_0->field_c);
        left.ref(&made);
    }
    if (what & 4) {
        if (what & 1) {
            made.assign(LSDAT_0077ac84);
            while ((at = left.FUN_006ff540('%', -1)) >= 0) {
                // The second digit is taken for one by what the first is
                char high = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 1) - '0' : tolower(left.own_char(at + 1)) - ('a' - 10);
                char low = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 2) - '0' : tolower(left.own_char(at + 2)) - ('a' - 10);
                one.assign((char)(high * 16 + low));
                made.append(FUN_006ff5c0(&joined, left.FUN_006ff440(&part, at), &one)->field_0->field_c);
                joined.destroy();
                part.destroy();
                left.ref(left.FUN_006ff4c0(&rest, left.field_0->field_8 - at - 3));
                rest.destroy();
            }
            made.append(left.field_0->field_c);
            left.ref(&made);
        } else {
            made.assign(LSDAT_0077ac84);
            while ((at = left.FUN_006ff540('%', -1)) >= 0) {
                made.append(FUN_006ff6a0(&joined, left.FUN_006ff440(&part, at), DAT_00753b08)->field_0->field_c);
                joined.destroy();
                part.destroy();
                left.ref(left.FUN_006ff4c0(&rest, left.field_0->field_8 - at - 1));
                rest.destroy();
            }
            made.append(left.field_0->field_c);
            left.ref(&made);
            made.assign(LSDAT_0077ac84);
            while ((at = left.FUN_006ff540('"', -1)) >= 0) {
                made.append(FUN_006ff6a0(&joined, left.FUN_006ff440(&part, at), DAT_00753b04)->field_0->field_c);
                joined.destroy();
                part.destroy();
                left.ref(left.FUN_006ff4c0(&rest, left.field_0->field_8 - at - 1));
                rest.destroy();
            }
            made.append(left.field_0->field_c);
            left.ref(&made);
        }
    }
    out->copy(&left);
    one.release();
    made.release();
    left.release();
    return out;
}

extern "C" LSType_00715ff0 *__stdcall LS_006b0230(LSType_00715ff0 *out, const WCHAR *text, unsigned what)
{
    int at;
    LSType_00715ff0 left, made, one, joined, part, rest;
    left.make(text);
    made.init();
    one.init();
    if (what & 2) {
        made.assign(LSDAT_0077ae2c);
        while ((at = left.LS_00716da0(L'<', -1)) >= 0) {
            made.append(LS_00716ea0(&joined, left.LS_00716ca0(&part, at), LSDAT_00772cc8)->field_0->field_c);
            joined.destroy();
            part.destroy();
            left.ref(left.LS_00716d20(&rest, left.field_0->field_8 - at - 1));
            rest.destroy();
        }
        made.append(left.field_0->field_c);
        left.ref(&made);
    }
    if (what & 4) {
        if (what & 1) {
            made.assign(LSDAT_0077ae2c);
            while ((at = left.LS_00716da0(L'%', -1)) >= 0) {
                // The second digit is taken for one by what the first is
                WCHAR high = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 1) - '0' : tolower(left.own_char(at + 1)) - ('a' - 10);
                WCHAR low = tolower(left.own_char(at + 1)) < ':'
                    ? left.own_char(at + 2) - '0' : tolower(left.own_char(at + 2)) - ('a' - 10);
                one.assign((WCHAR)(high * 16 + low));
                made.append(LS_00716de0(&joined, left.LS_00716ca0(&part, at), &one)->field_0->field_c);
                joined.destroy();
                part.destroy();
                left.ref(left.LS_00716d20(&rest, left.field_0->field_8 - at - 3));
                rest.destroy();
            }
            made.append(left.field_0->field_c);
            left.ref(&made);
        } else {
            made.assign(LSDAT_0077ae2c);
            while ((at = left.LS_00716da0(L'%', -1)) >= 0) {
                made.append(LS_00716ea0(&joined, left.LS_00716ca0(&part, at), LSDAT_00772cc0)->field_0->field_c);
                joined.destroy();
                part.destroy();
                left.ref(left.LS_00716d20(&rest, left.field_0->field_8 - at - 1));
                rest.destroy();
            }
            made.append(left.field_0->field_c);
            left.ref(&made);
            made.assign(LSDAT_0077ae2c);
            while ((at = left.LS_00716da0(L'"', -1)) >= 0) {
                made.append(LS_00716ea0(&joined, left.LS_00716ca0(&part, at), LSDAT_00772cb8)->field_0->field_c);
                joined.destroy();
                part.destroy();
                left.ref(left.LS_00716d20(&rest, left.field_0->field_8 - at - 1));
                rest.destroy();
            }
            made.append(left.field_0->field_c);
            left.ref(&made);
        }
    }
    out->copy(&left);
    one.release();
    made.release();
    left.release();
    return out;
}
