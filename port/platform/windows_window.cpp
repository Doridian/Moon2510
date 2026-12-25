// Windows' window, its messages and its clipboard, over window.h. There's
// one window, and it has no frame of its own to count: how large it is is
// how large it is inside.
#include "windows_objects.h"
#include "clock.h"
#include "error.h"
#include "window.h"
#include <random>
#include <stdlib.h>
#include <string.h>

int (*platform::ask_before_closing)();

using namespace platform;

static char the_window;                 // its handle is this one's address
static WNDPROC procedure;
static DWORD window_style;
static bool quitting;
static int quit_code;
static int cursor_count;                // shown from 0 up
static int16_t *copied;                 // what the clipboard gave last

static HWND window_handle() { return (HWND)&the_window; }

// What isn't UTF-8 is left out
static std::u16string utf16_of(const std::string &text)
{
    std::u16string made;
    for (size_t i = 0; i < text.size();) {
        unsigned char first = text[i++];
        int more = first < 0x80 ? 0 : first >= 0xf0 ? 3 : first >= 0xe0 ? 2 : first >= 0xc2 ? 1 : -1;
        if (more < 0 || i + more > text.size())
            continue;
        uint32_t c = more ? first & (0x3f >> more) : first;
        bool good = true;
        for (int j = 0; j < more; j++) {
            good = good && ((unsigned char)text[i + j] & 0xc0) == 0x80;
            c = c << 6 | ((unsigned char)text[i + j] & 0x3f);
        }
        if (!good)
            continue;
        i += more;
        if (c >= 0x10000 && c < 0x110000) {
            made += (char16_t)(0xd7c0 + (c >> 10));
            made += (char16_t)(0xdc00 | (c & 0x3ff));
        } else if (c < 0x10000) {
            made += (char16_t)c;
        }
    }
    return made;
}

extern "C" {

// --- the window ------------------------------------------------------------------

ATOM RegisterClassA(const WNDCLASSA *made)
{
    procedure = made->lpfnWndProc;
    return 1;
}

// (its name is the port's own, not the title the game gives)
HWND CreateWindowExA(DWORD, LPCSTR, LPCSTR, DWORD style, int, int, int width, int height,
                     HWND, HMENU, HINSTANCE, void *)
{
    if (!open_window("Moon2510", width, height))
        return 0;
    window_style = style;
    quitting = false;
    return window_handle();
}

BOOL DestroyWindow(HWND)
{
    close_window();
    return TRUE;
}

BOOL ShowWindow(HWND, int how)
{
    fill_screen(how == SW_SHOWMAXIMIZED && !(window_style & WS_BORDER));
    show_window(how != 0);
    return TRUE;
}

BOOL UpdateWindow(HWND) { return TRUE; }
// The game draws while this is its own
HWND GetForegroundWindow() { return window_focused() ? window_handle() : 0; }
// As it loses the focus the game would take it back; it can't
BOOL SetForegroundWindow(HWND) { return FALSE; }
BOOL AdjustWindowRect(RECT *, DWORD, BOOL) { return TRUE; }

BOOL MoveWindow(HWND, int x, int y, int width, int height, BOOL)
{
    size_window(width, height);
    move_window(x, y);
    return TRUE;
}

BOOL SetWindowPos(HWND window, HWND, int x, int y, int width, int height, UINT)
{
    return MoveWindow(window, x, y, width, height, TRUE);
}

LONG GetWindowLongA(HWND, int) { return (LONG)window_style; }

LONG SetWindowLongA(HWND, int, LONG style)
{
    LONG before = (LONG)window_style;
    window_style = (DWORD)style;
    return before;
}

// The game's own windows are drawn with these, so they're Windows' own; the
// caption is only added to the window's height, which has none here
int GetSystemMetrics(int which)
{
    switch (which) {
    case SM_CXBORDER:
    case SM_CYBORDER:
        return 1;
    case SM_CXFRAME:
    case SM_CYFRAME:
        return 4;
    }
    return 0;
}

int ShowCursor(BOOL shown)
{
    cursor_count += shown ? 1 : -1;
    show_cursor(cursor_count >= 0);
    return cursor_count;
}

BOOL SetCursorPos(int, int) { return TRUE; }
HICON LoadIconA(HINSTANCE, LPCSTR) { return 0; }
HCURSOR LoadCursorA(HINSTANCE, LPCSTR) { return 0; }

// --- the messages -------------------------------------------------------------------

BOOL PeekMessageA(MSG *message, HWND, UINT, UINT, UINT)
{
    *message = MSG();
    message->hwnd = window_handle();
    message->time = clock_milliseconds();
    Event event;
    while (next_window_event(&event)) {
        if (event.kind == Event::Close) {
            if (ask_before_closing && ask_before_closing())
                continue;
            // The original's window doesn't close; ours does, as the game's
            // own way out would have it
            PostQuitMessage(0);
        } else if (event.kind == Event::Focus) {
            message->message = WM_ACTIVATE;
            message->wParam = event.down ? WA_ACTIVE : WA_INACTIVE;
            message->time = event.time;
            return TRUE;
        }
    }
    if (!quitting)
        return FALSE;
    quitting = false;
    message->message = WM_QUIT;
    message->wParam = quit_code;
    return TRUE;
}

void PostQuitMessage(int code)
{
    quitting = true;
    quit_code = code;
}

LRESULT DispatchMessageA(const MSG *message)
{
    return procedure && message->message != WM_QUIT
               ? procedure(message->hwnd, message->message, message->wParam, message->lParam) : 0;
}

BOOL TranslateMessage(const MSG *) { return FALSE; }
LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM) { return 0; }

// --- the clipboard, only for texts of 16 bits -----------------------------------------

HGLOBAL GlobalAlloc(UINT, SIZE_T size) { return calloc(1, size); }
void *GlobalLock(HGLOBAL block) { return block; }
BOOL GlobalUnlock(HGLOBAL) { return TRUE; }
BOOL OpenClipboard(HWND) { return TRUE; }
BOOL CloseClipboard() { return TRUE; }
BOOL EmptyClipboard() { return TRUE; }

BOOL IsClipboardFormatAvailable(UINT format)
{
    return format == CF_UNICODETEXT && !clipboard_text().empty();
}

HANDLE GetClipboardData(UINT format)
{
    if (format != CF_UNICODETEXT)
        return 0;
    std::u16string text = utf16_of(clipboard_text());
    free(copied);
    copied = (int16_t *)malloc((text.size() + 1) * 2);
    memcpy(copied, text.c_str(), (text.size() + 1) * 2);
    return copied;
}

// The block is the clipboard's from here on
HANDLE SetClipboardData(UINT format, HANDLE block)
{
    if (format != CF_UNICODETEXT || !block || !set_clipboard_text(utf8_of((const WCHAR *)block)))
        return 0;
    free(block);
    return window_handle();
}

// --- the rest ---------------------------------------------------------------------------

UINT SetErrorMode(UINT) { return 0; }
HRESULT CoInitialize(void *) { return S_OK; }
void CoUninitialize() {}

HRESULT CoCreateGuid(GUID *made)
{
    std::random_device chance;
    unsigned parts[4] = {chance(), chance(), chance(), chance()};
    memcpy(made, parts, sizeof *made);
    // A random one, as RFC 4122 marks them
    made->Data3 = (WORD)((made->Data3 & 0x0fff) | 0x4000);
    made->Data4[0] = (BYTE)((made->Data4[0] & 0x3f) | 0x80);
    return S_OK;
}

int MessageBoxA(HWND, LPCSTR text, LPCSTR title, UINT kind)
{
    // (by MB_OK, MB_OKCANCEL, MB_ABORTRETRYIGNORE and so on)
    static const Choices choices[] = {Choices::Ok, Choices::OkCancel, Choices::AbortRetryIgnore,
                                      Choices::YesNoCancel, Choices::YesNo, Choices::RetryCancel};
    UINT which = kind & MB_TYPEMASK;
    switch (ask(utf8_of_bytes(title).c_str(), utf8_of_bytes(text).c_str(),
                which < 6 ? choices[which] : Choices::Ok)) {
    case Answer::Ok:
        return IDOK;
    case Answer::Yes:
        return IDYES;
    case Answer::No:
        return IDNO;
    case Answer::Retry:
        return IDRETRY;
    case Answer::Abort:
        return IDABORT;
    case Answer::Ignore:
        return IDIGNORE;
    default:
        return IDCANCEL;
    }
}

}
