// Windows' events, semaphores, threads and time, over threads.h and clock.h
#include "windows_objects.h"
#include "clock.h"
#include <limits.h>
#include <stdio.h>

using namespace platform;

namespace {

struct EventObject : Object {
    EventObject(bool on, bool resets_itself) : event(on, resets_itself) {}
    Waitable *waited() override { return &event; }
    bool set(bool on) override
    {
        on ? event.set() : event.reset();
        return true;
    }
    Signal event;
};

struct SemaphoreObject : Object {
    SemaphoreObject(int count, int most) : semaphore(count, most) {}
    Waitable *waited() override { return &semaphore; }
    bool release(int count) override { return semaphore.release(count); }
    Semaphore semaphore;
};

struct ThreadObject : Object {
    Waitable *waited() override { return &thread; }
    struct Start {
        void *(*function)(void *);
        void *argument;
    };
    Thread thread;
};

thread_local DWORD windows_error;

FILETIME file_time(int64_t stamp) { return {(DWORD)stamp, (DWORD)(stamp >> 32)}; }

void put_date(SYSTEMTIME *time, const Date &date)
{
    *time = {(WORD)date.year, (WORD)date.month, (WORD)date.weekday, (WORD)date.day,
             (WORD)date.hour, (WORD)date.minute, (WORD)date.second, (WORD)date.millisecond};
}

}

void platform::set_windows_error(DWORD error) { windows_error = error; }

extern "C" {

DWORD GetLastError() { return windows_error; }

void OutputDebugStringA(LPCSTR text) { fputs(text, stderr); }

HANDLE CreateEventA(void *, BOOL manual, BOOL on, LPCSTR) { return new EventObject(on, !manual); }

HANDLE CreateSemaphoreA(void *, LONG count, LONG most, LPCSTR)
{
    return count < 0 || most <= 0 || count > most ? 0 : new SemaphoreObject(count, most);
}

// A thread as a handle, for the C runtime's _beginthreadex (port/runtime/crt.cpp)
HANDLE moon_make_thread(void *(*start)(void *), void *argument, unsigned *id)
{
    ThreadObject *made = new ThreadObject;
    made->thread.start([](void *object) {
        // its own object: the handle may be closed before it has begun
        ThreadObject::Start begin = *(ThreadObject::Start *)object;
        delete (ThreadObject::Start *)object;
        begin.function(begin.argument);
        return 0u;
    }, new ThreadObject::Start{start, argument});
    if (id)
        *id = made->thread.id();
    return static_cast<Object *>(made);
}

BOOL CloseHandle(HANDLE handle)
{
    Object *object = object_of(handle);
    bool good = object && object->close();
    delete object;
    return good;
}

BOOL SetEvent(HANDLE handle)
{
    Object *object = object_of(handle);
    return object && object->set(true);
}

BOOL ResetEvent(HANDLE handle)
{
    Object *object = object_of(handle);
    return object && object->set(false);
}

BOOL ReleaseSemaphore(HANDLE handle, LONG count, LONG *)
{
    Object *object = object_of(handle);
    return object && object->release(count);
}

// Any of them: nothing in src/ waits for all
DWORD WaitForMultipleObjects(DWORD count, const HANDLE *handles, BOOL, DWORD milliseconds)
{
    const DWORD FAILED = 0xffffffff, TIMEOUT = 0x102;
    Waitable *list[64];
    if (!count || count > 64)
        return FAILED;
    for (DWORD i = 0; i < count; i++) {
        Object *object = object_of(handles[i]);
        list[i] = object ? object->waited() : 0;
        if (!list[i])
            return FAILED;
    }
    int found = wait_any(list, (int)count, milliseconds);
    return found < 0 ? TIMEOUT : WAIT_OBJECT_0 + (DWORD)found;
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds)
{
    return WaitForMultipleObjects(1, &handle, FALSE, milliseconds);
}

DWORD GetCurrentThreadId() { return current_thread(); }
BOOL SetThreadPriority(HANDLE, int) { return TRUE; }
void Sleep(DWORD milliseconds) { clock_sleep(milliseconds); }
DWORD GetTickCount() { return clock_milliseconds(); }

BOOL QueryPerformanceFrequency(LARGE_INTEGER *rate)
{
    rate->QuadPart = CLOCK_RATE;
    return TRUE;
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *count)
{
    count->QuadPart = clock_now();
    return TRUE;
}

void GetLocalTime(SYSTEMTIME *time) { put_date(time, date_of(date_now(), true)); }
void GetSystemTime(SYSTEMTIME *time) { put_date(time, date_of(date_now(), false)); }

BOOL SystemTimeToFileTime(const SYSTEMTIME *time, FILETIME *made)
{
    Date date = {time->wYear, time->wMonth, time->wDay, 0, time->wHour, time->wMinute,
                 time->wSecond, time->wMilliseconds};
    if (date.month < 1 || date.month > 12 || date.day < 1 || date.day > 31 || date.year < 1601)
        return FALSE;
    *made = file_time(stamp_of(date));
    return TRUE;
}

}
