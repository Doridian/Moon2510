// What Windows gives of the running program: its resources, read from the
// player's executable as it's loaded (data.cpp), and its version.
#include <windows.h>
#include "runtime.h"
#include "../net/pages.h"

// --- the resources --------------------------------------------------------------

static const unsigned char *image;      // the executable as the file has it
static const unsigned char *resources;  // the section's start
static uint32_t resources_address;      // and where the program finds it
static uint32_t resources_size;

// What's in it is only believed as far as it reaches: a place outside is
// none, or 0
static uint16_t half(const unsigned char *at) { return at[0] | at[1] << 8; }
static uint32_t word(const unsigned char *at) { return half(at) | (uint32_t)half(at + 2) << 16; }

void moon_keep_executable(const void *file, size_t size)
{
    const uint32_t HEADERS = 24 + 96 + 3 * 8;   // up to the resources' directory
    image = (const unsigned char *)file;
    resources = 0;
    resources_size = 0;
    if (size < 0x40 || size < HEADERS || word(image + 0x3c) > size - HEADERS)
        return;
    const unsigned char *header = image + word(image + 0x3c);
    int sections = half(header + 6);
    const unsigned char *section = header + 24 + half(header + 20);
    uint32_t directory = word(header + 24 + 96 + 2 * 8);
    for (int i = 0; i < sections && section + 40 <= image + size; i++, section += 40)
        if (word(section + 12) == directory && word(section + 16) <= size
            && word(section + 20) <= size - word(section + 16)) {
            resources = image + word(section + 20);
            resources_address = directory;
            resources_size = word(section + 16);
        }
}

// Whether an entry's name is the one asked for: a number, or a text in
// either case
static int named(uint32_t entry, LPCSTR name)
{
    if ((uintptr_t)name < 0x10000)
        return entry == (uint32_t)(uintptr_t)name;
    if (!(entry & 0x80000000))
        return 0;
    uint32_t at = entry & 0x7fffffff;
    if (at + 2 > resources_size)
        return 0;
    const unsigned char *text = resources + at;
    size_t length = half(text);
    if (length != strlen(name) || at + 2 + 2 * length > resources_size)
        return 0;
    for (size_t i = 0; i < length; i++)
        if (toupper(half(text + 2 + 2 * i)) != toupper((unsigned char)name[i]))
            return 0;
    return 1;
}

// A directory's entry by its name (0: the first): what's at it, or 0
static uint32_t entry_of(uint32_t directory, LPCSTR name)
{
    if (directory + 16 > resources_size)
        return 0;
    const unsigned char *at = resources + directory;
    int count = half(at + 12) + half(at + 14);
    for (at += 16; count && at + 8 <= resources + resources_size; count--, at += 8)
        if (!name || named(word(at), name))
            return word(at + 4);
    return 0;
}

// A resource's bytes, in the first language there is
static const unsigned char *resource(LPCSTR type, LPCSTR name, uint32_t *size)
{
    if (!resources)
        return 0;
    uint32_t names = entry_of(0, type);
    uint32_t languages = names ? entry_of(names & 0x7fffffff, name) : 0;
    uint32_t place = languages ? entry_of(languages & 0x7fffffff, 0) : 0;
    if (!place || place >= resources_size || resources_size - place < 16)
        return 0;
    uint32_t offset = word(resources + place) - resources_address;
    *size = word(resources + place + 4);
    return !(offset & 1) && offset <= resources_size && *size <= resources_size - offset
        ? resources + offset : 0;
}

HRSRC FindResourceA(HMODULE, LPCSTR name, LPCSTR type)
{
    uint32_t size = 0;
    const void *found = resource(type, name, &size);
    if (type == RT_DIALOG)              // (some are only the port's)
        found = moon_page_template(name, found, size);
    return (HRSRC)found;
}

HGLOBAL LoadResource(HMODULE, HRSRC found) { return (HGLOBAL)found; }
void *LockResource(HGLOBAL loaded) { return (void *)loaded; }

// Sixteen texts to a resource, each after its length
int LoadStringA(HINSTANCE, UINT id, LPSTR text, int size)
{
    uint32_t length;
    const unsigned char *at = resource(MAKEINTRESOURCE(6), MAKEINTRESOURCE((id >> 4) + 1), &length);
    if (!at || size <= 0)
        return 0;
    const unsigned char *end = at + length;
    for (UINT i = id & 15; i && end - at >= 2; i--)
        at += 2 + 2 * half(at);
    if (end - at < 2 || (end - at - 2) / 2 < half(at))
        return 0;
    int count = half(at);
    if (count > size - 1)
        count = size - 1;
    int made = WideCharToMultiByte(CP_ACP, 0, (LPCWSTR)(at + 2), count, text, size - 1, 0, 0);
    text[made] = 0;
    return made;
}

// --- menus ------------------------------------------------------------------------

struct Item {
    UINT flags;
    UINT id;
    HMENU below;
    char *text;
};
struct Menu {
    int count;
    Item items[64];
};

// A menu that wasn't read to its end, given back with those below it
static void give_back(Menu *menu)
{
    for (int i = 0; i < menu->count; i++) {
        free(menu->items[i].text);
        if (menu->items[i].below)
            give_back((Menu *)menu->items[i].below);
    }
    free(menu);
}

// A menu's items up to its last one; each menu below another follows its
// item, eight deep at most. 0: they go on past the end
static const unsigned char *read_menu(const unsigned char *at, const unsigned char *end,
                                      Menu *menu, int depth)
{
    for (int last = 0; !last;) {
        if (end - at < 4)
            return 0;
        Item item = {half(at), 0, 0, 0};
        at += 2;
        last = item.flags & 0x80;
        if (!(item.flags & MF_POPUP)) {
            item.id = half(at);
            at += 2;
        }
        const WCHAR *text = (const WCHAR *)at;
        size_t length = 0;
        while ((size_t)(end - at) / 2 > length && half(at + 2 * length))
            length++;
        if ((size_t)(end - at) / 2 <= length)
            return 0;
        at += 2 * (length + 1);
        item.text = (char *)calloc(2 * length + 1, 1);
        WideCharToMultiByte(CP_ACP, 0, text, (int)length, item.text, (int)(2 * length), 0, 0);
        if (item.flags & MF_POPUP) {
            Menu *below = (Menu *)calloc(1, sizeof(Menu));
            at = depth ? read_menu(at, end, below, depth - 1) : 0;
            item.below = (HMENU)below;
        }
        if (menu->count < 64) {
            menu->items[menu->count++] = item;
        } else {
            free(item.text);
            if (item.below)
                give_back((Menu *)item.below);
        }
        if (!at)
            return 0;
    }
    return at;
}

// Those read are never given back: the game loads one as a mission starts, of a few hundred bytes
HMENU LoadMenuA(HINSTANCE, LPCSTR name)
{
    uint32_t size;
    const unsigned char *at = resource(MAKEINTRESOURCE(4), name, &size);
    if (!at || size < 4 || half(at) || half(at + 2) > size - 4 || half(at + 2) & 1)   // (1 is the extended kind)
        return 0;
    Menu *menu = (Menu *)calloc(1, sizeof(Menu));
    if (read_menu(at + 4 + half(at + 2), at + size, menu, 8))
        return (HMENU)menu;
    give_back(menu);
    return 0;
}

int GetMenuItemCount(HMENU menu) { return menu ? ((Menu *)menu)->count : -1; }

BOOL GetMenuItemInfoA(HMENU handle, UINT index, BOOL by_position, MENUITEMINFO *info)
{
    Menu *menu = (Menu *)handle;
    if (!menu || !by_position || index >= (UINT)menu->count)
        return FALSE;
    const Item *item = &menu->items[index];
    int separator = !item->id && !item->below && !*item->text;
    if (info->fMask & MIIM_STATE)
        info->fState = item->flags & MF_CHECKED
            | (item->flags & (MF_GRAYED | MF_DISABLED) ? MFS_GRAYED : 0);
    if (info->fMask & MIIM_ID)
        info->wID = item->id;
    if (info->fMask & MIIM_SUBMENU)
        info->hSubMenu = item->below;
    if (info->fMask & MIIM_TYPE) {
        info->fType = item->flags & MF_MENUBARBREAK | (separator ? MFT_SEPARATOR : 0);
        if (info->dwTypeData && info->cch) {
            snprintf(info->dwTypeData, info->cch, "%s", item->text);
            info->cch = (UINT)strlen(info->dwTypeData);
        }
    }
    return TRUE;
}

// --- the program and its version ----------------------------------------------------

HMODULE GetModuleHandleA(LPCSTR name) { return name ? 0 : (HMODULE)image; }

// G: is the player's install (port/platform/files.h)
DWORD GetModuleFileNameA(HMODULE, LPSTR path, DWORD size)
{
    int length = snprintf(path, size, "G:\\%s", moon_executable);
    return length < (int)size ? length : size;
}

DWORD GetFileVersionInfoSizeA(LPCSTR, DWORD *handle)
{
    uint32_t size = 0;
    if (handle)
        *handle = 0;
    // (with room for what VerQueryValueA gives)
    return resource(MAKEINTRESOURCE(16), MAKEINTRESOURCE(1), &size)
            && size >= 40 + sizeof(VS_FIXEDFILEINFO) ? size : 0;
}

BOOL GetFileVersionInfoA(LPCSTR, DWORD, DWORD room, void *data)
{
    uint32_t size;
    const unsigned char *from = resource(MAKEINTRESOURCE(16), MAKEINTRESOURCE(1), &size);
    if (!from)
        return FALSE;
    memcpy(data, from, size < room ? size : room);
    return TRUE;
}

// Only the root is asked for: after its header (three halves, a name of
// 16 characters), its size in the second
BOOL VerQueryValueA(const void *data, LPCSTR, void **value, UINT *length)
{
    const unsigned char *at = (const unsigned char *)data;
    *value = (void *)(at + 40);
    *length = half(at + 2);
    return word(at + 40) == 0xfeef04bd;
}

// The one the game was last made for
BOOL GetVersionExA(OSVERSIONINFO *info)
{
    memset(&info->dwMajorVersion, 0, sizeof *info - sizeof info->dwOSVersionInfoSize);
    info->dwMajorVersion = 5;
    info->dwMinorVersion = 1;
    info->dwBuildNumber = 2600;
    info->dwPlatformId = 2;
    return TRUE;
}

// The machine's keys are the port's own (main.cpp): one asked for is there
LONG RegOpenKeyExA(HKEY key, LPCSTR name, DWORD, DWORD access, HKEY *open)
{
    DWORD made;
    return RegCreateKeyExA(key, name, 0, 0, 0, access, 0, open, &made);
}
