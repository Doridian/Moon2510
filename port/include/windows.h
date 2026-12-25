// The part of windows.h's names that src/ uses, declared by us for the
// native build (docs/PORT.md): the types with the widths the original's
// code relies on, the constants by their documented values. The functions
// are declared, not defined: what each becomes is the platform layer's.
#ifndef MOON_WINDOWS_H
#define MOON_WINDOWS_H

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

typedef int BOOL;
typedef unsigned char BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;                 // 32 bits, where Linux's long has 64
typedef int32_t LONG;
typedef unsigned UINT;
typedef int16_t SHORT;
typedef char CHAR;
typedef wchar_t WCHAR;                  // 16 bits: -fshort-wchar
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef int32_t HRESULT;
typedef WORD ATOM;
typedef DWORD COLORREF;
typedef size_t SIZE_T;
typedef void *LPVOID;
typedef const char *LPCSTR;
typedef char *LPSTR;
typedef const WCHAR *LPCWSTR;
typedef WCHAR *LPWSTR;
typedef DWORD *LPDWORD;
typedef uintptr_t UINT_PTR;
typedef intptr_t INT_PTR;

typedef void *HANDLE;
#define MOON_HANDLE(name) typedef struct name##_opaque *name
MOON_HANDLE(HWND);
MOON_HANDLE(HDC);
MOON_HANDLE(HGLRC);
MOON_HANDLE(HINSTANCE);
MOON_HANDLE(HMENU);
MOON_HANDLE(HICON);
MOON_HANDLE(HBRUSH);
MOON_HANDLE(HKEY);
MOON_HANDLE(HRSRC);
typedef int (*FARPROC)();
typedef HINSTANCE HMODULE;
typedef HICON HCURSOR;
typedef void *HGDIOBJ;
typedef void *HGLOBAL;
MOON_HANDLE(HFONT);
MOON_HANDLE(HBITMAP);

#define WINAPI
#define APIENTRY
#define CALLBACK

// The larger or smaller of two, macros as VC6's code expects them: the
// arguments can be of two types
#define max(a, b) ((a) > (b) ? (a) : (b))
#define min(a, b) ((a) < (b) ? (a) : (b))

// The object whose field this is the address of
#define CONTAINING_RECORD(address, type, field) \
    ((type *)((char *)(address) - offsetof(type, field)))

#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define INFINITE 0xffffffffu
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)

#define LOWORD(value) ((WORD)((uintptr_t)(value) & 0xffff))
#define HIWORD(value) ((WORD)(((uintptr_t)(value) >> 16) & 0xffff))
#define LOBYTE(value) ((BYTE)((uintptr_t)(value) & 0xff))
#define HIBYTE(value) ((BYTE)(((uintptr_t)(value) >> 8) & 0xff))
#define MAKELONG(low, high) ((LONG)((WORD)(low) | ((DWORD)(WORD)(high) << 16)))
#define MAKELPARAM(low, high) ((LPARAM)MAKELONG(low, high))

struct RECT { LONG left, top, right, bottom; };
struct POINT { LONG x, y; };
struct SIZE { LONG cx, cy; };
struct GUID { DWORD Data1; WORD Data2, Data3; BYTE Data4[8]; };
typedef const GUID &REFGUID;
inline bool operator==(const GUID &a, const GUID &b) { return !__builtin_memcmp(&a, &b, sizeof a); }
inline bool operator!=(const GUID &a, const GUID &b) { return !(a == b); }
struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};
struct MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; };


// Window messages
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_PAINT 0x000f
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_DEADCHAR 0x0103
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_SYSDEADCHAR 0x0107
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_HSCROLL 0x0114
#define WM_VSCROLL 0x0115
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_RBUTTONDBLCLK 0x0206
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MBUTTONDBLCLK 0x0209
#define WM_PARENTNOTIFY 0x0210
#define WM_POWERBROADCAST 0x0218
#define WM_DEVICECHANGE 0x0219
#define WM_USER 0x0400
#define WA_INACTIVE 0
#define WA_ACTIVE 1
#define WA_CLICKACTIVE 2
#define SC_SCREENSAVE 0xf140
#define PBT_APMQUERYSUSPEND 0x0000
#define BROADCAST_QUERY_DENY 0x424d5144
#define PM_REMOVE 0x0001
#define PM_NOYIELD 0x0002

// Keys and buttons
#define VK_BACK 0x08
#define VK_RETURN 0x0d
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1b
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2d
#define VK_DELETE 0x2e
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define KF_ALTDOWN 0x2000
#define KF_REPEAT 0x4000
#define KF_UP 0x8000
#define MK_LBUTTON 0x0001
#define MK_RBUTTON 0x0002
#define MK_SHIFT 0x0004
#define MK_CONTROL 0x0008
#define MK_MBUTTON 0x0010

// Windows' and controls' styles, which the game's own windows use too
#define WS_POPUP 0x80000000u
#define WS_VISIBLE 0x10000000
#define WS_CLIPSIBLINGS 0x04000000
#define WS_CLIPCHILDREN 0x02000000
#define WS_CAPTION 0x00c00000
#define WS_BORDER 0x00800000
#define WS_DLGFRAME 0x00400000
#define WS_THICKFRAME 0x00040000
#define GWL_STYLE (-16)
#define DS_SETFONT 0x40
#define BS_PUSHBUTTON 0
#define BS_DEFPUSHBUTTON 1
#define BS_CHECKBOX 2
#define BS_AUTOCHECKBOX 3
#define BS_RADIOBUTTON 4
#define BS_AUTORADIOBUTTON 9
#define BS_LEFTTEXT 0x20
#define BS_ICON 0x40
#define BS_PUSHLIKE 0x1000
#define SS_LEFT 0
#define SS_CENTER 1
#define SS_RIGHT 2
#define SS_LEFTNOWORDWRAP 12
#define EN_CHANGE 0x0300
#define EN_UPDATE 0x0400
#define TCN_SELCHANGING (0u - 552u)
#define SW_SHOWNORMAL 1
#define SW_SHOWMAXIMIZED 3
#define SW_SHOW 5
#define SM_CYCAPTION 4
#define SM_CXBORDER 5
#define SM_CYBORDER 6
#define SM_CXFRAME 32
#define SM_CYFRAME 33

// Message boxes and menus
#define MB_OK 0
#define MB_OKCANCEL 1
#define MB_ABORTRETRYIGNORE 2
#define MB_YESNOCANCEL 3
#define MB_YESNO 4
#define MB_RETRYCANCEL 5
#define MB_ICONERROR 0x10
#define MB_DEFBUTTON2 0x100
#define REG_SZ 1
#define MB_TYPEMASK 0xf
#define IDOK 1
#define IDCANCEL 2
#define IDABORT 3
#define IDRETRY 4
#define IDIGNORE 5
#define IDYES 6
#define IDNO 7
#define MF_GRAYED 1
#define MF_DISABLED 2
#define MF_CHECKED 8
#define MF_POPUP 0x10
#define MF_MENUBARBREAK 0x20
#define MF_BYPOSITION 0x400
#define MF_SEPARATOR 0x800
#define MFS_GRAYED 3
#define MFS_CHECKED 8
#define MFT_MENUBARBREAK 0x20
#define MFT_SEPARATOR 0x800
#define MIIM_STATE 1
#define MIIM_ID 2
#define MIIM_SUBMENU 4
#define MIIM_TYPE 0x10

// Files, the registry, memory, threads
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_READ 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define SEM_FAILCRITICALERRORS 1
#define KEY_READ 0x20019
#define KEY_ALL_ACCESS 0xf003f
#define REG_DWORD 4
#define HKEY_CURRENT_USER ((HKEY)(uintptr_t)0x80000001u)
#define HKEY_LOCAL_MACHINE ((HKEY)(uintptr_t)0x80000002u)
#define GMEM_MOVEABLE 0x0002
#define GMEM_DDESHARE 0x2000
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 0x102
#define WAIT_FAILED 0xffffffffu
#define THREAD_PRIORITY_HIGHEST 2
#define S_OK 0
#define EXCEPTION_EXECUTE_HANDLER 1
#define CP_ACP 0
#define CF_UNICODETEXT 13

// Drawing and resources
#define BI_RGB 0
#define DIB_RGB_COLORS 0
#define BLACKNESS 0x00000042
#define TRANSPARENT 1
#define OPAQUE 2
#define MM_TEXT 1
#define FIXED_PITCH 1
#define EASTEUROPE_CHARSET 238
#define MAKEINTRESOURCE(id) ((LPSTR)(uintptr_t)(WORD)(id))
#define IDC_ARROW MAKEINTRESOURCE(32512)
#define IDI_WINLOGO MAKEINTRESOURCE(32517)
#define RT_DIALOG MAKEINTRESOURCE(5)
#define PFD_DOUBLEBUFFER 0x1
#define PFD_DRAW_TO_WINDOW 0x4
#define PFD_SUPPORT_OPENGL 0x20
#define PFD_GENERIC_FORMAT 0x40
#define PFD_NEED_SYSTEM_PALETTE 0x100
#define PFD_GENERIC_ACCELERATED 0x1000
#define PFD_TYPE_RGBA 0
#define PFD_MAIN_PLANE 0

struct TEXTMETRICA {
    LONG tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading, tmAveCharWidth,
        tmMaxCharWidth, tmWeight, tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY;
    BYTE tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar, tmItalic, tmUnderlined,
        tmStruckOut, tmPitchAndFamily, tmCharSet;
};
struct STARTUPINFOA {
    DWORD cb;
    LPSTR lpReserved, lpDesktop, lpTitle;
    DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags;
    WORD wShowWindow, cbReserved2;
    BYTE *lpReserved2;
    HANDLE hStdInput, hStdOutput, hStdError;
};
struct PROCESS_INFORMATION { HANDLE hProcess, hThread; DWORD dwProcessId, dwThreadId; };
struct WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    CHAR cFileName[MAX_PATH], cAlternateFileName[14];
};
struct VS_FIXEDFILEINFO {
    DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS, dwProductVersionMS,
        dwProductVersionLS, dwFileFlagsMask, dwFileFlags, dwFileOS, dwFileType, dwFileSubtype,
        dwFileDateMS, dwFileDateLS;
};
struct __attribute__((packed)) BITMAPFILEHEADER {   // a file's: 14 bytes
    WORD bfType; DWORD bfSize; WORD bfReserved1, bfReserved2; DWORD bfOffBits;
};
struct BITMAPINFOHEADER {
    DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage; LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
};
struct RGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; };
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; };
union LARGE_INTEGER { struct { DWORD LowPart; LONG HighPart; }; long long QuadPart; };
struct PIXELFORMATDESCRIPTOR {
    WORD nSize, nVersion; DWORD dwFlags;
    BYTE iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift, cBlueBits,
        cBlueShift, cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits,
        cAccumBlueBits, cAccumAlphaBits, cDepthBits, cStencilBits, cAuxBuffers, iLayerType,
        bReserved;
    DWORD dwLayerMask, dwVisibleMask, dwDamageMask;
};
struct OSVERSIONINFO {
    DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId;
    CHAR szCSDVersion[128];
};
struct MENUITEMINFO {
    UINT cbSize, fMask, fType, fState, wID; HMENU hSubMenu; HBITMAP hbmpChecked, hbmpUnchecked;
    UINT_PTR dwItemData; LPSTR dwTypeData; UINT cch;
};
typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
struct WNDCLASSA {
    UINT style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance;
    HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName;
};

// COM: an image holds one of Direct3D's, which the port never makes
struct IUnknown {
    virtual HRESULT QueryInterface(const GUID &wanted, void **made) = 0;
    virtual DWORD AddRef() = 0;
    virtual DWORD Release() = 0;
};

extern "C" {
BOOL PtInRect(const RECT *rect, POINT point);
BOOL OffsetRect(RECT *rect, int x, int y);
BOOL CloseHandle(HANDLE);
HANDLE CreateEventA(void *, BOOL manual, BOOL set, LPCSTR name);
BOOL SetEvent(HANDLE);
BOOL ResetEvent(HANDLE);
HANDLE CreateSemaphoreA(void *, LONG count, LONG most, LPCSTR name);
BOOL ReleaseSemaphore(HANDLE, LONG count, LONG *before);
DWORD WaitForSingleObject(HANDLE, DWORD milliseconds);
DWORD WaitForMultipleObjects(DWORD count, const HANDLE *, BOOL all, DWORD milliseconds);
DWORD GetCurrentThreadId();
void Sleep(DWORD milliseconds);
DWORD GetTickCount();
DWORD GetLastError();
void WINAPI OutputDebugStringA(LPCSTR text);
void GetLocalTime(SYSTEMTIME *);
void GetSystemTime(SYSTEMTIME *);
BOOL SystemTimeToFileTime(const SYSTEMTIME *, FILETIME *);
HANDLE CreateFileA(LPCSTR path, DWORD access, DWORD share, void *, DWORD how, DWORD flags,
    HANDLE);
BOOL ReadFile(HANDLE, void *data, DWORD size, DWORD *done, void *);
BOOL WriteFile(HANDLE, const void *data, DWORD size, DWORD *done, void *);
BOOL FlushFileBuffers(HANDLE);
BOOL DeleteFileA(LPCSTR path);
DWORD GetTempPathA(DWORD size, LPSTR directory);
UINT GetTempFileNameA(LPCSTR directory, LPCSTR prefix, UINT number, LPSTR path);
BOOL CopyFileA(LPCSTR from, LPCSTR to, BOOL keep);
BOOL CreateDirectoryA(LPCSTR path, void *);
BOOL RemoveDirectoryA(LPCSTR path);
BOOL FindClose(HANDLE);
HMODULE LoadLibraryA(LPCSTR);
HMODULE LoadLibraryExA(LPCSTR, HANDLE, DWORD);
BOOL FreeLibrary(HMODULE);
FARPROC GetProcAddress(HMODULE, LPCSTR);
HMODULE GetModuleHandleA(LPCSTR);
DWORD GetModuleFileNameA(HMODULE, LPSTR path, DWORD size);
int LoadStringA(HINSTANCE, UINT id, LPSTR text, int size);
void *LockResource(HGLOBAL);
DWORD GetFileVersionInfoSizeA(LPCSTR path, DWORD *);
BOOL GetFileVersionInfoA(LPCSTR path, DWORD, DWORD size, void *data);
BOOL VerQueryValueA(const void *data, LPCSTR what, void **value, UINT *size);
int MessageBoxA(HWND, LPCSTR text, LPCSTR title, UINT kind);
LONG RegOpenKeyExA(HKEY, LPCSTR name, DWORD, DWORD access, HKEY *);
LONG RegCloseKey(HKEY);
LONG RegQueryValueExA(HKEY, LPCSTR name, DWORD *, DWORD *type, BYTE *data, DWORD *size);
LONG RegQueryInfoKeyA(HKEY, LPSTR, DWORD *, DWORD *, DWORD *keys, DWORD *longest_key, DWORD *,
    DWORD *values, DWORD *longest_name, DWORD *longest_value, DWORD *, FILETIME *);
LONG RegEnumKeyExA(HKEY, DWORD index, LPSTR name, DWORD *size, DWORD *, LPSTR, DWORD *, FILETIME
    *);
LONG RegEnumValueA(HKEY, DWORD index, LPSTR name, DWORD *size, DWORD *, DWORD *type, BYTE *data,
    DWORD *data_size);
int MultiByteToWideChar(UINT page, DWORD flags, LPCSTR from, int length, LPWSTR to, int size);
void *GlobalLock(HGLOBAL);
BOOL GlobalUnlock(HGLOBAL);
BOOL OpenClipboard(HWND);
BOOL CloseClipboard();
BOOL EmptyClipboard();
BOOL DestroyWindow(HWND);
BOOL ShowWindow(HWND, int how);
BOOL UpdateWindow(HWND);
BOOL AdjustWindowRect(RECT *, DWORD style, BOOL menu);
BOOL SetWindowPos(HWND, HWND after, int x, int y, int width, int height, UINT flags);
BOOL MoveWindow(HWND, int x, int y, int width, int height, BOOL draw);
HWND GetForegroundWindow(void);        // ours, or none: which other it is, nobody asks
BOOL SetForegroundWindow(HWND);
LRESULT DefWindowProcA(HWND, UINT, WPARAM, LPARAM);
LRESULT DispatchMessageA(const MSG *);
BOOL TranslateMessage(const MSG *);
void PostQuitMessage(int code);
int ShowCursor(BOOL);
BOOL SetCursorPos(int x, int y);
BOOL GetKeyboardState(BYTE *keys);
UINT MapVirtualKeyA(UINT code, UINT how);
int GetMenuItemCount(HMENU);
BOOL GetVersionExA(OSVERSIONINFO *);
#define GetVersionEx GetVersionExA
HDC GetDC(HWND);
int ReleaseDC(HWND, HDC);
HDC CreateCompatibleDC(HDC);
BOOL DeleteDC(HDC);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
HBITMAP CreateBitmap(int width, int height, UINT planes, UINT bits, const void *data);
HFONT CreateFontA(int height, int width, int slant, int turn, int weight, DWORD italic, DWORD
    underline, DWORD strike, DWORD charset, DWORD precision, DWORD clip, DWORD quality, DWORD
    pitch, LPCSTR face);
HBRUSH CreateSolidBrush(COLORREF);
COLORREF SetTextColor(HDC, COLORREF);
COLORREF SetBkColor(HDC, COLORREF);
UINT SetTextAlign(HDC, UINT);
BOOL SetPixelV(HDC, int x, int y, COLORREF);
BOOL TextOutA(HDC, int x, int y, LPCSTR text, int length);
BOOL GetCharWidthW(HDC, UINT first, UINT last, int *widths);
int GetTextCharacterExtra(HDC);
BOOL SetDeviceGammaRamp(HDC, void *);
HRESULT CoInitialize(void *);
void CoUninitialize();
HRESULT CoCreateGuid(GUID *);
int lstrlenA(LPCSTR);
int lstrlenW(LPCWSTR);
LONG RegCreateKeyExA(HKEY, LPCSTR name, DWORD, LPSTR, DWORD options, DWORD access, void *, HKEY
    *made, DWORD *how);
LONG RegSetValueExA(HKEY, LPCSTR name, DWORD, DWORD type, const BYTE *data, DWORD size);
DWORD SetFilePointer(HANDLE, LONG by, LONG *high, DWORD from);
inline DWORD GetFileSize(HANDLE file, DWORD *)
{
    DWORD size = SetFilePointer(file, 0, 0, FILE_END);
    SetFilePointer(file, 0, 0, FILE_BEGIN);
    return size;
}
HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATAA *);
BOOL FindNextFileA(HANDLE, WIN32_FIND_DATAA *);
UINT SetErrorMode(UINT);
BOOL SetThreadPriority(HANDLE, int);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *);
BOOL QueryPerformanceCounter(LARGE_INTEGER *);
BOOL CreateProcessA(LPCSTR file, LPSTR command, void *, void *, BOOL, DWORD flags, void *, LPCSTR
    directory, STARTUPINFOA *, PROCESS_INFORMATION *);
int WideCharToMultiByte(UINT page, DWORD flags, LPCWSTR from, int length, LPSTR to, int size,
    LPCSTR unknown, BOOL *used);
HRSRC FindResourceA(HMODULE, LPCSTR name, LPCSTR type);
HGLOBAL LoadResource(HMODULE, HRSRC);
HGLOBAL GlobalAlloc(UINT flags, SIZE_T size);
BOOL IsClipboardFormatAvailable(UINT);
HANDLE GetClipboardData(UINT);
HANDLE SetClipboardData(UINT, HANDLE);
int GetSystemMetrics(int);
LONG GetWindowLongA(HWND, int);
LONG SetWindowLongA(HWND, int, LONG);
BOOL PeekMessageA(MSG *, HWND, UINT first, UINT last, UINT how);
void keybd_event(BYTE key, BYTE scan, DWORD flags, uintptr_t extra);
ATOM RegisterClassA(const WNDCLASSA *);
HWND CreateWindowExA(DWORD more, LPCSTR kind, LPCSTR title, DWORD style, int x, int y, int width,
    int height, HWND, HMENU, HINSTANCE, void *);
HICON LoadIconA(HINSTANCE, LPCSTR);
HCURSOR LoadCursorA(HINSTANCE, LPCSTR);
HMENU LoadMenuA(HINSTANCE, LPCSTR);
BOOL GetMenuItemInfoA(HMENU, UINT item, BOOL by_position, MENUITEMINFO *);
int SetBkMode(HDC, int);
int SetMapMode(HDC, int);
BOOL SetPixelFormat(HDC, int, const PIXELFORMATDESCRIPTOR *);
BOOL TextOutW(HDC, int x, int y, LPCWSTR text, int length);
BOOL GetTextMetricsA(HDC, TEXTMETRICA *);
int GetDIBits(HDC, HBITMAP, UINT first, UINT lines, void *bits, BITMAPINFO *, UINT);
LONG GetBitmapBits(HBITMAP, LONG size, void *bits);
int FillRect(HDC, const RECT *, HBRUSH);
BOOL BitBlt(HDC, int x, int y, int width, int height, HDC, int from_x, int from_y, DWORD);
}
#define GetMenuItemInfo GetMenuItemInfoA

#endif
