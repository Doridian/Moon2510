#include "test.h"
#include "../windows_objects.h"
#include "../clock.h"
#include "../files.h"
#include "../settings.h"
#include "../window.h"
#include <string.h>

using namespace platform;

extern "C" HANDLE moon_make_thread(void *(*start)(void *), void *argument, unsigned *id);

static void *set_event(void *event)
{
    SetEvent((HANDLE)event);
    return 0;
}

static int activated = -1;

static LRESULT procedure(HWND, UINT message, WPARAM a, LPARAM)
{
    if (message == WM_ACTIVATE)
        activated = (int)a;
    return 0;
}

void test_windows()
{
    // Threads and what they wait for
    HANDLE event = CreateEventA(0, TRUE, FALSE, 0), once = CreateSemaphoreA(0, 1, 1, 0);
    CHECK(WaitForSingleObject(event, 0) == 0x102 && WaitForSingleObject(once, 0) == WAIT_OBJECT_0);
    unsigned id = 0;
    HANDLE thread = moon_make_thread(set_event, event, &id);
    HANDLE both[] = {once, event};
    CHECK(id && WaitForMultipleObjects(2, both, FALSE, INFINITE) == WAIT_OBJECT_0 + 1);
    CHECK(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    CHECK(ReleaseSemaphore(once, 1, 0) && !ReleaseSemaphore(once, 1, 0) && !SetEvent(once));
    CHECK(CloseHandle(thread) && CloseHandle(event) && CloseHandle(once) && !CloseHandle(0));
    CHECK(WaitForSingleObject(0, 0) == 0xffffffff);

    SYSTEMTIME time = {2000, 1, 0, 1, 0, 0, 0, 0};
    FILETIME stamp;
    CHECK(SystemTimeToFileTime(&time, &stamp) && stamp.dwHighDateTime == 0x01bf53eb);
    LARGE_INTEGER rate;
    CHECK(QueryPerformanceFrequency(&rate) && rate.QuadPart / 1000 == 10000);

    // Files
    CHECK(files_start(test_directory, test_directory + "/user"));
    DWORD done;
    HANDLE file = CreateFileA("U:\\Save.One", GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    CHECK(file != INVALID_HANDLE_VALUE && WriteFile(file, "abcdef", 6, &done, 0) && done == 6);
    CHECK(CloseHandle(file));
    CHECK(CreateFileA("U:\\none", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0) == INVALID_HANDLE_VALUE);
    file = CreateFileA("u:\\save.one", GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    char text[16] = {};
    CHECK(SetFilePointer(file, 0, 0, FILE_END) == 6 && SetFilePointer(file, 2, 0, FILE_BEGIN) == 2);
    CHECK(ReadFile(file, text, 10, &done, 0) && done == 4 && !strcmp(text, "cdef"));
    CHECK(SetFilePointer(file, -100, 0, FILE_CURRENT) == 0xffffffff);
    CloseHandle(file);
    CHECK(CopyFileA("U:\\save.one", "U:\\Save.Two", FALSE) && !CopyFileA("U:\\save.one", "U:\\save.two", TRUE));
    CHECK(CreateDirectoryA("U:\\Dir", 0) && !CreateDirectoryA("U:\\dir", 0));
    WIN32_FIND_DATAA found;
    HANDLE find = FindFirstFileA("U:\\s*.*", &found);
    CHECK(find != INVALID_HANDLE_VALUE && !strcmp(found.cFileName, "Save.One") && found.nFileSizeLow == 6);
    CHECK(FindNextFileA(find, &found) && !strcmp(found.cFileName, "Save.Two"));
    CHECK(!FindNextFileA(find, &found) && FindClose(find));
    find = FindFirstFileA("U:\\*", &found);
    CHECK(!strcmp(found.cFileName, "Dir") && found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
    FindClose(find);
    CHECK(FindFirstFileA("U:\\*.x", &found) == INVALID_HANDLE_VALUE);
    find = FindFirstFileA("U:\\SAVE.two", &found);
    CHECK(find != INVALID_HANDLE_VALUE && !strcmp(found.cFileName, "Save.Two"));
    FindClose(find);

    // The registry
    CHECK(settings_start(test_directory + "/registry.ini"));
    HKEY key = 0, below = 0;
    DWORD how, type, size = 4, number = 77;
    CHECK(!RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\X", 0, 0, 0, KEY_ALL_ACCESS, 0, &key, &how));
    CHECK(how == 1 && !RegCreateKeyExA(key, "Sound", 0, 0, 0, KEY_ALL_ACCESS, 0, &below, &how));
    CHECK(RegQueryValueExA(below, "Rate", 0, &type, (BYTE *)&number, &size) == 2 && number == 77);
    CHECK(!RegSetValueExA(below, "Rate", 0, REG_DWORD, (const BYTE *)&number, 4));
    CHECK(!RegSetValueExA(below, "Name", 0, 1, (const BYTE *)"abc", 4));
    number = 0;
    CHECK(!RegQueryValueExA(below, "rate", 0, &type, (BYTE *)&number, &size));
    CHECK(number == 77 && type == REG_DWORD && size == 4);
    size = 3;
    CHECK(RegQueryValueExA(below, "name", 0, &type, (BYTE *)text, &size) == 234 && size == 4);
    CHECK(!RegQueryValueExA(below, "name", 0, &type, (BYTE *)text, &size) && !strcmp(text, "abc"));
    DWORD keys, longest;
    CHECK(!RegQueryInfoKeyA(key, 0, 0, 0, &keys, &longest, 0, 0, 0, 0, 0, 0) && keys == 1 && longest == 5);
    size = 6;
    CHECK(!RegEnumKeyExA(key, 0, text, &size, 0, 0, 0, 0) && !strcmp(text, "Sound") && size == 5);
    CHECK(RegEnumKeyExA(key, 1, text, &size, 0, 0, 0, 0) == 259);
    size = sizeof text;
    CHECK(!RegEnumValueA(below, 1, text, &size, 0, 0, 0, 0) && !strcmp(text, "Name"));
    CHECK(!RegCloseKey(below) && !RegCloseKey(key) && !RegCloseKey(HKEY_CURRENT_USER));

    // The window and its messages
    WNDCLASSA kind = {};
    kind.lpfnWndProc = procedure;
    RegisterClassA(&kind);
    HWND window = CreateWindowExA(0, "x", "x", WS_CAPTION, 0, 0, 640, 480, 0, 0, 0, 0);
    CHECK(window && GetWindowLongA(window, GWL_STYLE) == WS_CAPTION);
    MSG message;
    CHECK(!PeekMessageA(&message, 0, 0, 0, PM_REMOVE));
    ShowWindow(window, SW_SHOWNORMAL);
    CHECK(PeekMessageA(&message, 0, 0, 0, PM_REMOVE) && message.message == WM_ACTIVATE);
    DispatchMessageA(&message);
    CHECK(activated == WA_ACTIVE);
    Event close = {};
    close.kind = Event::Close;
    push_event(close);
    CHECK(PeekMessageA(&message, 0, 0, 0, PM_REMOVE) && message.message == WM_QUIT);
    CHECK(!PeekMessageA(&message, 0, 0, 0, PM_REMOVE));
    CHECK(DestroyWindow(window));

    // Texts
    set_code_page(1250);
    CHECK(wide_of(0xb3) == 0x142 && byte_of(0x142) == 0xb3 && byte_of(0x410) == -1);
    CHECK(bytes_of_utf8("łü") == "\xb3\xfc");
    set_code_page(1251);
    CHECK(bytes_of_utf8("Аü") == "\xc0?");
    set_code_page(1252);
    CHECK(bytes_of_utf8("Mods/test.wd") == "Mods/test.wd");
    CHECK(bytes_of_utf8("łü") == "?\xfc");
    CHECK(bytes_of_utf8("a\U0001f600b") == "a?b");
    for (const char *bad : {"\xfc", "ü\xe2\x82", "\xc0\xaf", "\xe0\x80\xaf", "\xf0\x80\x80\xaf",
                            "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xc3x"})
        CHECK(bytes_of_utf8(bad) == bad);
    CHECK(utf8_of_name("ü.wd") == "ü.wd" && utf8_of_name("\xfc.wd") == "ü.wd");
    WCHAR wide[8];
    CHECK(MultiByteToWideChar(CP_ACP, 0, "a\x80", -1, 0, 0) == 3);
    CHECK(MultiByteToWideChar(CP_ACP, 0, "a\x80", -1, wide, 8) == 3 && wide[1] == 0x20ac && !wide[2]);
    CHECK(MultiByteToWideChar(CP_ACP, 0, "abc", -1, wide, 2) == 0);
    BOOL missing;
    wide[0] = 0x410;
    wide[1] = 'b';
    CHECK(WideCharToMultiByte(CP_ACP, 0, wide, -1, text, 16, "_", &missing) == 3 && missing);
    CHECK(!strcmp(text, "_b") && lstrlenW(wide) == 2 && lstrlenA(0) == 0);

    WCHAR *block = (WCHAR *)GlobalAlloc(GMEM_MOVEABLE, 8);
    block[0] = 0x142;
    block[1] = (WCHAR)0xd83d;
    block[2] = (WCHAR)0xde00;
    CHECK(SetClipboardData(CF_UNICODETEXT, block) && clipboard_text() == "\xc5\x82\xf0\x9f\x98\x80");
    CHECK(IsClipboardFormatAvailable(CF_UNICODETEXT));
    const WCHAR *back = (const WCHAR *)GetClipboardData(CF_UNICODETEXT);
    CHECK(back[0] == 0x142 && (char16_t)back[2] == 0xde00 && !back[3]);

    RECT rect = {1, 2, 3, 4};
    OffsetRect(&rect, 10, 0);
    CHECK(PtInRect(&rect, {11, 2}) && !PtInRect(&rect, {13, 2}) && !PtInRect(&rect, {11, 4}));
    GUID a, b;
    CoCreateGuid(&a);
    CoCreateGuid(&b);
    CHECK(a != b);
}
