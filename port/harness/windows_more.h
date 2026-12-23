// What the hook DLL's files take from Windows that src/ doesn't
// (tools/port.py puts it before each of them).
#ifndef MOON_WINDOWS_MORE_H
#define MOON_WINDOWS_MORE_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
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

inline LONG InterlockedIncrement(LONG *number) { return __sync_add_and_fetch(number, 1); }
#define wsprintfA sprintf

inline DWORD GetFileSize(HANDLE file, DWORD *)
{
    DWORD size = SetFilePointer(file, 0, 0, FILE_END);
    SetFilePointer(file, 0, 0, FILE_BEGIN);
    return size;
}
#define MEM_COMMIT 0x1000
#define PAGE_READWRITE 4
inline void *VirtualAlloc(void *, size_t size, DWORD, DWORD) { return calloc(size, 1); }

#endif
