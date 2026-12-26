// For the build for Windows: the functions that we have by a name of Windows' own
// (windows.h, port/harness/windows_more.h; a script's native, SetTimer) are called moon_... in the objects. Else the
// linker would take ours for what the system's libraries mean, or the other way round.
// tools/port.py link says which one is missing here.
#ifndef MOON_WINDOWS_NAMES_H
#define MOON_WINDOWS_NAMES_H

#define MOON_PRAGMA(text) _Pragma(#text)
#define MOON_RENAMED(name, to) MOON_PRAGMA(redefine_extname name to)
#define MOON_OWN(name) MOON_RENAMED(name, moon_##name)

MOON_OWN(AdjustWindowRect) MOON_OWN(BitBlt) MOON_OWN(CloseClipboard) MOON_OWN(CloseHandle) MOON_OWN(CoCreateGuid)
MOON_OWN(CoInitialize) MOON_OWN(CopyFileA) MOON_OWN(CoUninitialize) MOON_OWN(CreateBitmap)
MOON_OWN(CreateCompatibleDC) MOON_OWN(CreateDirectoryA) MOON_OWN(CreateEventA) MOON_OWN(CreateFileA)
MOON_OWN(CreateFontA) MOON_OWN(CreateProcessA) MOON_OWN(CreateSemaphoreA) MOON_OWN(CreateSolidBrush)
MOON_OWN(CreateWindowExA) MOON_OWN(DefWindowProcA) MOON_OWN(DeleteDC) MOON_OWN(DeleteFileA) MOON_OWN(DestroyWindow)
MOON_OWN(DispatchMessageA) MOON_OWN(EmptyClipboard) MOON_OWN(EnterCriticalSection) MOON_OWN(FillRect)
MOON_OWN(FindClose) MOON_OWN(FindFirstFileA) MOON_OWN(FindNextFileA) MOON_OWN(FindResourceA)
MOON_OWN(FlushFileBuffers) MOON_OWN(FreeLibrary) MOON_OWN(GetBitmapBits) MOON_OWN(GetCharWidthW)
MOON_OWN(GetClipboardData) MOON_OWN(GetCurrentThreadId) MOON_OWN(GetDIBits) MOON_OWN(GetEnvironmentVariableA)
MOON_OWN(GetFileSize) MOON_OWN(GetFileVersionInfoA) MOON_OWN(GetFileVersionInfoSizeA) MOON_OWN(GetForegroundWindow)
MOON_OWN(GetKeyboardState) MOON_OWN(GetLastError) MOON_OWN(GetLocalTime) MOON_OWN(GetMenuItemCount)
MOON_OWN(GetMenuItemInfoA) MOON_OWN(GetModuleFileNameA) MOON_OWN(GetModuleHandleA) MOON_OWN(GetProcAddress)
MOON_OWN(GetSystemMetrics) MOON_OWN(GetSystemTime) MOON_OWN(GetTempFileNameA) MOON_OWN(GetTempPathA)
MOON_OWN(GetTextCharacterExtra) MOON_OWN(GetTextMetricsA) MOON_OWN(GetTickCount) MOON_OWN(GetVersionExA)
MOON_OWN(GetWindowLongA) MOON_OWN(GlobalAlloc) MOON_OWN(GlobalLock) MOON_OWN(GlobalUnlock)
MOON_OWN(InitializeCriticalSection) MOON_OWN(IsClipboardFormatAvailable) MOON_OWN(LeaveCriticalSection)
MOON_OWN(LoadCursorA) MOON_OWN(LoadIconA) MOON_OWN(LoadLibraryA) MOON_OWN(LoadLibraryExA) MOON_OWN(LoadMenuA)
MOON_OWN(LoadResource) MOON_OWN(LoadStringA) MOON_OWN(LockResource) MOON_OWN(lstrlenA) MOON_OWN(lstrlenW)
MOON_OWN(MessageBoxA) MOON_OWN(MoveWindow) MOON_OWN(MultiByteToWideChar) MOON_OWN(OffsetRect)
MOON_OWN(OpenClipboard) MOON_OWN(OutputDebugStringA) MOON_OWN(PeekMessageA) MOON_OWN(PostQuitMessage)
MOON_OWN(PtInRect) MOON_OWN(QueryPerformanceCounter) MOON_OWN(QueryPerformanceFrequency) MOON_OWN(ReadFile)
MOON_OWN(RegCloseKey) MOON_OWN(RegCreateKeyExA) MOON_OWN(RegEnumKeyExA) MOON_OWN(RegEnumValueA)
MOON_OWN(RegisterClassA) MOON_OWN(RegOpenKeyExA) MOON_OWN(RegQueryInfoKeyA) MOON_OWN(RegQueryValueExA)
MOON_OWN(RegSetValueExA) MOON_OWN(ReleaseSemaphore) MOON_OWN(RemoveDirectoryA) MOON_OWN(ResetEvent)
MOON_OWN(SelectObject) MOON_OWN(SetBkColor) MOON_OWN(SetBkMode) MOON_OWN(SetClipboardData) MOON_OWN(SetCursorPos)
MOON_OWN(SetErrorMode) MOON_OWN(SetEvent) MOON_OWN(SetFilePointer) MOON_OWN(SetForegroundWindow)
MOON_OWN(SetMapMode) MOON_OWN(SetPixelV) MOON_OWN(SetTextAlign) MOON_OWN(SetTextColor) MOON_OWN(SetThreadPriority)
MOON_OWN(SetTimer) MOON_OWN(SetWindowLongA) MOON_OWN(SetWindowPos) MOON_OWN(ShowCursor) MOON_OWN(ShowWindow)
MOON_OWN(Sleep) MOON_OWN(SystemTimeToFileTime) MOON_OWN(TextOutA) MOON_OWN(TextOutW) MOON_OWN(TranslateMessage)
MOON_OWN(UpdateWindow) MOON_OWN(VerQueryValueA) MOON_OWN(WaitForMultipleObjects) MOON_OWN(WaitForSingleObject)
MOON_OWN(WideCharToMultiByte) MOON_OWN(WriteFile)

#undef MOON_OWN
#undef MOON_RENAMED
#undef MOON_PRAGMA

#endif
