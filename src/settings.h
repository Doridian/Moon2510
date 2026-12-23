// The settings in the registry: a key of the game's, open under both roots.
#ifndef E2150_SETTINGS_H
#define E2150_SETTINGS_H

#include <string.h>
#include "globals.h"

// A key of the settings, the player's and the machine's
struct Type_005f4bf0 {
    // The names of the keys under both, each once, into names (src/versiontext.cpp)
    int FUN_007005c0(class Class_0072b690 *names);

    __forceinline Type_005f4bf0(const char *name, DWORD *disposition)
    {
        field_0 = 0;
        field_4 = 0;
        RegCreateKeyExA(DAT_00a6a254, name, 0, 0, 0, KEY_READ, 0, &field_4, disposition);
        RegCreateKeyExA(DAT_00a6a250, name, 0, 0, 0, KEY_ALL_ACCESS, 0, &field_0, disposition);
    }

    // The same, not asking whether they were made
    __forceinline Type_005f4bf0(const char *name)
    {
        DWORD disposition;
        field_0 = 0;
        field_4 = 0;
        RegCreateKeyExA(DAT_00a6a254, name, 0, 0, 0, KEY_READ, 0, &field_4, &disposition);
        RegCreateKeyExA(DAT_00a6a250, name, 0, 0, 0, KEY_ALL_ACCESS, 0, &field_0, &disposition);
    }

    // A key in another
    __forceinline Type_005f4bf0(const Type_005f4bf0 &in, const char *name)
    {
        DWORD disposition;
        field_0 = 0;
        field_4 = 0;
        RegCreateKeyExA(in.field_4, name, 0, 0, 0, KEY_READ, 0, &field_4, &disposition);
        RegCreateKeyExA(in.field_0, name, 0, 0, 0, KEY_ALL_ACCESS, 0, &field_0, &disposition);
    }

    // (a root that is one of them is forgotten)
    __forceinline ~Type_005f4bf0()
    {
        if (DAT_00a6a250 == field_0)
            DAT_00a6a250 = 0;
        if (DAT_00a6a254 == field_4)
            DAT_00a6a254 = 0;
        if (field_0)
            RegCloseKey(field_0);
        field_0 = 0;
        if (field_4)
            RegCloseKey(field_4);
        field_4 = 0;
    }

    // Whether either has the value, the player's before the machine's
    __forceinline BOOL read(const char *name, DWORD *value) const
    {
        DWORD type;
        DWORD size = sizeof(*value);
        return !RegQueryValueExA(field_0, name, 0, &type, (BYTE *)value, &size)
            || !RegQueryValueExA(field_4, name, 0, &type, (BYTE *)value, &size);
    }

    // The value; with none, the one given, written for the player
    __forceinline int read_or(const char *name, int otherwise) const
    {
        DWORD type;
        DWORD value;
        DWORD size = sizeof(value);
        if (!RegQueryValueExA(field_0, name, 0, &type, (BYTE *)&value, &size))
            return value;
        if (!RegQueryValueExA(field_4, name, 0, &type, (BYTE *)&value, &size))
            return value;
        DWORD given = otherwise;
        RegSetValueExA(field_0, name, 0, REG_DWORD, (const BYTE *)&given, sizeof(given));
        return otherwise;
    }

    // Whether there's such a value, whatever case it's in
    __forceinline BOOL has(const char *name) const
    {
        for (int i = 0;; i++) {
            char value[0x104];
            DWORD size = sizeof(value);
            if (RegEnumValueA(field_0, i, value, &size, 0, 0, 0, 0)
                && RegEnumValueA(field_4, i, value, &size, 0, 0, 0, 0))
                return FALSE;
            if (!_stricmp(value, name))
                return TRUE;
        }
    }

    // A text
    __forceinline void read(const char *name, char *value, DWORD size) const
    {
        DWORD type;
        if (RegQueryValueExA(field_0, name, 0, &type, (BYTE *)value, &size))
            RegQueryValueExA(field_4, name, 0, &type, (BYTE *)value, &size);
        value[size] = 0;
    }

    HKEY field_0;                       // the player's
    HKEY field_4;                       // the machine's
};

#endif
