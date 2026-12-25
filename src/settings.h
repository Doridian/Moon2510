// The settings in the registry: a key of the game's, open under both roots. What
// the player has there goes before what the machine has, and only the player's is
// written. (The port has a registry of its own: port/platform.)
#ifndef E2150_SETTINGS_H
#define E2150_SETTINGS_H

#include <string.h>
#include "globals.h"

// A key of the settings, the player's and the machine's
struct SettingsKey {
    // The names of the keys under both, each once, into names (src/versiontext.cpp)
    int FUN_007005c0(class ByteTextList *names);

    __forceinline SettingsKey(const char *name, DWORD *disposition)
    {
        player_key = 0;
        machine_key = 0;
        RegCreateKeyExA(g_registry_read_root, name, 0, 0, 0, KEY_READ, 0, &machine_key, disposition);
        RegCreateKeyExA(g_registry_root, name, 0, 0, 0, KEY_ALL_ACCESS, 0, &player_key, disposition);
    }

    // The same, not asking whether they were made
    __forceinline SettingsKey(const char *name)
    {
        DWORD disposition;
        player_key = 0;
        machine_key = 0;
        RegCreateKeyExA(g_registry_read_root, name, 0, 0, 0, KEY_READ, 0, &machine_key, &disposition);
        RegCreateKeyExA(g_registry_root, name, 0, 0, 0, KEY_ALL_ACCESS, 0, &player_key, &disposition);
    }

    // A key in another
    __forceinline SettingsKey(const SettingsKey &in, const char *name)
    {
        DWORD disposition;
        player_key = 0;
        machine_key = 0;
        RegCreateKeyExA(in.machine_key, name, 0, 0, 0, KEY_READ, 0, &machine_key, &disposition);
        RegCreateKeyExA(in.player_key, name, 0, 0, 0, KEY_ALL_ACCESS, 0, &player_key, &disposition);
    }

    // (a root that is one of them is forgotten)
    __forceinline ~SettingsKey()
    {
        if (g_registry_root == player_key)
            g_registry_root = 0;
        if (g_registry_read_root == machine_key)
            g_registry_read_root = 0;
        if (player_key)
            RegCloseKey(player_key);
        player_key = 0;
        if (machine_key)
            RegCloseKey(machine_key);
        machine_key = 0;
    }

    // Whether either has the value, the player's before the machine's
    __forceinline BOOL read(const char *name, DWORD *value) const
    {
        DWORD type;
        DWORD size = sizeof(*value);
        return !RegQueryValueExA(player_key, name, 0, &type, (BYTE *)value, &size)
            || !RegQueryValueExA(machine_key, name, 0, &type, (BYTE *)value, &size);
    }

    // The value; with none, the one given, written for the player
    __forceinline int read_or(const char *name, int otherwise) const
    {
        DWORD type;
        DWORD value;
        DWORD size = sizeof(value);
        if (!RegQueryValueExA(player_key, name, 0, &type, (BYTE *)&value, &size))
            return value;
        if (!RegQueryValueExA(machine_key, name, 0, &type, (BYTE *)&value, &size))
            return value;
        DWORD given = otherwise;
        RegSetValueExA(player_key, name, 0, REG_DWORD, (const BYTE *)&given, sizeof(given));
        return otherwise;
    }

    // Whether there's such a value, whatever case it's in
    __forceinline BOOL has(const char *name) const
    {
        for (int i = 0;; i++) {
            char value[0x104];
            DWORD size = sizeof(value);
            if (RegEnumValueA(player_key, i, value, &size, 0, 0, 0, 0)
                && RegEnumValueA(machine_key, i, value, &size, 0, 0, 0, 0))
                return FALSE;
            if (!_stricmp(value, name))
                return TRUE;
        }
    }

    // A text
    __forceinline void read(const char *name, char *value, DWORD size) const
    {
        DWORD type;
        if (RegQueryValueExA(player_key, name, 0, &type, (BYTE *)value, &size))
            RegQueryValueExA(machine_key, name, 0, &type, (BYTE *)value, &size);
        value[size] = 0;
    }

    HKEY player_key;                    // may be written
    HKEY machine_key;                   // is only read
};

#endif
