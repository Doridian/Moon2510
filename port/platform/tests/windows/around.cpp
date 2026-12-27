#include "../around.h"
#include "../../windows/text.h"
#include <process.h>
#include <stdlib.h>
#include <windows.h>

using namespace platform::os;

std::string new_directory(const std::string &in)
{
    std::string made = in + "/platform-" + std::to_string(GetCurrentProcessId());
    return CreateDirectoryW(wide_path(made).c_str(), nullptr) ? made : std::string();
}

// --- Steam, whose directories the registry says --------------------------------------

// The port reads a registry of the tests' own: the player's isn't touched, nor is what it
// says taken for theirs
struct Registry {
    HKEY all = nullptr, users = nullptr, machines = nullptr;
    const std::wstring name = L"Software\\Moon2510 tests " + std::to_wstring(GetCurrentProcessId());
    Registry()
    {
        RegCreateKeyW(HKEY_CURRENT_USER, name.c_str(), &all);
        RegCreateKeyW(all, L"user", &users);
        RegCreateKeyW(all, L"machine", &machines);
        RegOverridePredefKey(HKEY_CURRENT_USER, users);
        RegOverridePredefKey(HKEY_LOCAL_MACHINE, machines);
    }
    ~Registry()
    {
        RegOverridePredefKey(HKEY_CURRENT_USER, nullptr);
        RegOverridePredefKey(HKEY_LOCAL_MACHINE, nullptr);
        for (HKEY one : {users, machines, all})
            RegCloseKey(one);
        RegDeleteTreeW(HKEY_CURRENT_USER, name.c_str());
    }
};

static void say_steam(HKEY root, const wchar_t *name, const std::wstring &path)
{
    static Registry ours;
    HKEY key;
    // (Steam is a program of 32 bits)
    if (RegCreateKeyExW(root, L"Software\\Valve\\Steam", 0, nullptr, 0, KEY_SET_VALUE | KEY_WOW64_32KEY, nullptr, &key, nullptr))
        return;
    RegSetValueExW(key, name, 0, REG_SZ, (const BYTE *)path.c_str(), (DWORD)((path.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
}

bool make_link(const std::string &, const std::string &) { return false; }

std::string steam_place(const std::string &home, SteamPlace which)
{
    std::string place = home + (which == SteamPlace::Own ? "/Steam" : "/Other Steam");
    if (which == SteamPlace::Own)
        say_steam(HKEY_CURRENT_USER, L"SteamPath", wide(place));
    say_steam(HKEY_LOCAL_MACHINE, L"InstallPath", wide_path(place));
    return place;
}

// Windows takes a name in any case, and says how it's really written. Wine says what it was
// asked for, so there it's a detour
void name_steam_twice(const std::string &home)
{
    bool is_wine = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != nullptr;
    std::wstring place = wide_path(home + (is_wine ? "/Steam/../Steam" : "/Steam"));
    if (!is_wine)
        CharUpperW(place.data());
    say_steam(HKEY_LOCAL_MACHINE, L"InstallPath", place);
}

void change_home(const std::string &) {}        // (Steam isn't looked for there)

// --- fonts ------------------------------------------------------------------------

bool system_font(const platform::FontWanted &wanted, platform::FontMetrics *sizes, std::vector<int> *widths)
{
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(wanted.height, wanted.width, 0, 0, wanted.bold ? FW_BOLD : FW_NORMAL, wanted.italic, 0, 0,
                             DEFAULT_CHARSET, 0, 0, 0, 0, wide(wanted.face).c_str());
    HGDIOBJ before = SelectObject(dc, font);
    TEXTMETRICW metrics;
    bool good = GetTextMetricsW(dc, &metrics) && GetCharWidth32W(dc, 0, (UINT)widths->size() - 1, widths->data());
    if (good)
        *sizes = {metrics.tmHeight, metrics.tmAscent, metrics.tmDescent, metrics.tmInternalLeading, metrics.tmExternalLeading,
                  metrics.tmAveCharWidth, metrics.tmMaxCharWidth, metrics.tmWeight};
    SelectObject(dc, before);
    DeleteObject(font);
    DeleteDC(dc);
    return good;
}

// --- this program again ------------------------------------------------------------

Again::Again(const char *program, const char *what, size_t size)
{
    std::wstring quoted = L"\"" + wide(program) + L"\"";
    process = _wspawnl(_P_NOWAIT, wide(program).c_str(), quoted.c_str(), wide(what).c_str(), std::to_wstring(size).c_str(), nullptr);
}

bool Again::is_over(int *status)
{
    if (process == -1) {
        *status = 9;
        return true;
    }
    DWORD ended = 0;
    if (WaitForSingleObject((HANDLE)process, 0) != WAIT_OBJECT_0)
        return false;
    GetExitCodeProcess((HANDLE)process, &ended);
    *status = (int)ended;
    return true;
}
