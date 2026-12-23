// What the hook DLL's files take from Windows that src/ doesn't
// (tools/port.py puts it before each of them).
#ifndef MOON_WINDOWS_MORE_H
#define MOON_WINDOWS_MORE_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

struct CRITICAL_SECTION {
    pthread_mutex_t mutex;
};

extern "C" {
void InitializeCriticalSection(CRITICAL_SECTION *section);
void EnterCriticalSection(CRITICAL_SECTION *section);
void LeaveCriticalSection(CRITICAL_SECTION *section);
DWORD GetEnvironmentVariableA(const char *name, char *text, DWORD size);
}

// A timer calls once a frame here, on the main thread, until it's killed
typedef void (CALLBACK *TIMERPROC)(HWND, UINT, UINT, DWORD);
UINT SetTimer(HWND window, UINT id, UINT milliseconds, TIMERPROC call);
BOOL KillTimer(HWND window, UINT id);

inline LONG InterlockedIncrement(LONG *number) { return __sync_add_and_fetch(number, 1); }
#define wsprintfA sprintf

inline DWORD GetFileSize(HANDLE file, DWORD *)
{
    DWORD size = SetFilePointer(file, 0, 0, FILE_END);
    SetFilePointer(file, 0, 0, FILE_BEGIN);
    return size;
}
#define FILE_SHARE_WRITE 2
#define VK_SHIFT 0x10
// Whoever tells a key here says what it gives (port/harness/input.cpp)
inline BOOL SetKeyboardState(BYTE *) { return TRUE; }
#define MEM_RELEASE 0x8000
#define MOVEFILE_REPLACE_EXISTING 1
inline BOOL VirtualFree(void *memory, size_t, DWORD) { free(memory); return TRUE; }
inline BOOL MoveFileExA(const char *from, const char *to, DWORD) 
{
    return CopyFileA(from, to, FALSE) && DeleteFileA(from);
}
inline int lstrcmpA(const char *a, const char *b) { return strcmp(a, b); }
#define ZeroMemory(memory, size) memset(memory, 0, size)
#define MEM_COMMIT 0x1000
#define PAGE_READWRITE 4
inline void *VirtualAlloc(void *, size_t size, DWORD, DWORD) { return calloc(size, 1); }

#endif
