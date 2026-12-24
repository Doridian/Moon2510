// What's asked before the game starts: whether it's installed, and whether
// its last archive is the one this executable came with.
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "names.h"

// The archives' ids, in their names' order (the last one's is the one asked for)
extern "C" const GUID g_archive_ids[14];

struct Type_00700870 {
    Type_00700870 *construct(int what);     // the constructor
};

// The strings of the resources
#define TEXT_KEY 0x1f00         // the machine's key: the game's part,
#define TEXT_FILES 0x1f03       // the archives' beside it,
#define TEXT_PATH 0x1f10        // and the value looked at
#define TEXT_COMPLAINT 0x1f40
#define TEXT_TITLE 0x1f41
#define TEXT_DIRECTORY 0x2000   // the archives' directory, their names after it

// 0: whether the machine's settings have the archives' path; 1: whether the
// archives there are have their ids. If not it says so and ends the program.
Type_00700870 *Type_00700870::construct(int what)
{
    BOOL good = FALSE;
    char value[MAX_PATH];                   // and the archives' directory, and the title
    switch (what) {
    case 0: {
        char key[0x200];
        char part[0x200];
        DWORD size = MAX_PATH;
        DWORD type;
        HKEY open;
        value[0] = 0;
        LoadStringA(0, TEXT_KEY, key, 0x200);
        LoadStringA(0, TEXT_FILES, part, 0x200);
        strcat(key, "\\");
        strcat(key, part);
        LoadStringA(0, TEXT_PATH, part, 0x200);
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, key, 0, KEY_READ, &open) == 0) {
            if (RegQueryValueExA(open, part, 0, &type, (BYTE *)value, &size) == 0 && type == REG_SZ
                && value[0])
                good = TRUE;
            RegCloseKey(open);
            if (good)
                return this;
        }
        break;
    }
    case 1: {
        char name[MAX_PATH];
        char path[MAX_PATH];
        LoadStringA(0, TEXT_DIRECTORY, value, MAX_PATH);
        strcat(value, "\\");
        UINT file = TEXT_DIRECTORY + 1;
        for (const GUID *id = g_archive_ids; id <= &g_archive_ids[13]; id++, file++) {
            name[0] = 0;
            if (LoadStringA(0, file, name, MAX_PATH) <= 0)
                continue;
            strcpy(path, value);
            strcat(path, name);
            if (g_index.stamp_of(path) == 0 && g_index.stamp_of(name) == 0)
                goto bad;
            if (id == &g_archive_ids[13] && memcmp(&file_id(path, false), id, sizeof(GUID)) != 0
                && memcmp(&file_id(name, true), id, sizeof(GUID)) != 0)
                goto bad;
        }
        return this;
    }
    }
bad:
    char text[MAX_PATH];
    LoadStringA(0, TEXT_COMPLAINT, text, MAX_PATH);
    LoadStringA(0, TEXT_TITLE, value, MAX_PATH);
    MessageBoxA(0, text, value, MB_ICONERROR);
    exit(0);
    return this;
}
