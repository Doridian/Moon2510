// For tools/windows_check.py, on Windows itself or in Wine: what a program needs of Windows,
// and a program started as a player does, its windows answered.
//
//   starter has FILE...          whether Windows has every library and function that these ask for
//   starter run SECONDS OUTPUT ANSWERS PROGRAM [ARGUMENT...]
//                                OUTPUT: a file for what it writes; "-": it has nowhere to write, as from
//                                the desktop. ANSWERS: a button's name for each window with buttons that
//                                comes up, one after another: "OK,Cancel"; "-": none is to come.
//                                Ends as the program does, or with one of those below
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <windows.h>

static const int NOT_STARTED = 96, TOO_LONG = 97, WINDOW_UNASKED = 98, WINDOW_MISSED = 99;

// --- what a program needs ---------------------------------------------------------

static bool has_all(const wchar_t *file)
{
    // As it would be loaded, but nothing of it is run, nor what it needs looked for
    char *start = (char *)LoadLibraryExW(file, nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (!start) {
        printf("%ls can't be read: error %lu\n", file, GetLastError());
        return false;
    }
    const IMAGE_NT_HEADERS *headers = (const IMAGE_NT_HEADERS *)(start + ((const IMAGE_DOS_HEADER *)start)->e_lfanew);
    const IMAGE_DATA_DIRECTORY &place = headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int libraries = 0, functions = 0, missing = 0;
    for (auto *one = (const IMAGE_IMPORT_DESCRIPTOR *)(start + place.VirtualAddress); place.Size && one->Name; one++) {
        const char *name = start + one->Name;
        HMODULE library = LoadLibraryExA(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        libraries++;
        if (!library) {
            printf("  Windows has no %s\n", name);
            missing++;
            continue;
        }
        DWORD names = one->OriginalFirstThunk ? one->OriginalFirstThunk : one->FirstThunk;
        for (auto *at = (const IMAGE_THUNK_DATA *)(start + names); at->u1.AddressOfData; at++) {
            bool by_number = IMAGE_SNAP_BY_ORDINAL(at->u1.Ordinal);
            const char *function = by_number ? (const char *)IMAGE_ORDINAL(at->u1.Ordinal)
                                             : ((const IMAGE_IMPORT_BY_NAME *)(start + at->u1.AddressOfData))->Name;
            functions++;
            if (GetProcAddress(library, function))
                continue;
            printf(by_number ? "  Windows' %s has no function %zu\n" : "  Windows' %s has no %s\n", name, function);
            missing++;
        }
    }
    printf("%ls: %d functions of %d libraries, %d missing\n", file, functions, libraries, missing);
    return libraries && !missing;
}

// --- a program and its windows ----------------------------------------------------

struct Found {
    DWORD process;
    HWND window;
    std::vector<HWND> buttons;
};

static std::wstring text_of(HWND window)
{
    wchar_t text[200] = L"";
    DWORD_PTR length;                   // (it may not answer)
    SendMessageTimeoutW(window, WM_GETTEXT, 200, (LPARAM)text, SMTO_ABORTIFHUNG, 1000, &length);
    std::wstring name;
    for (const wchar_t *c = text; *c; c++)
        if (*c != L'&')                 // (before the letter that's its key)
            name += *c;
    return name;
}

static BOOL CALLBACK take_button(HWND window, LPARAM to)
{
    wchar_t kind[20] = L"";
    GetClassNameW(window, kind, 20);
    if (!lstrcmpiW(kind, L"Button") && IsWindowVisible(window) && !text_of(window).empty())
        ((Found *)to)->buttons.push_back(window);
    return TRUE;
}

// The window in front among the program's: one that has buttons, and takes input
static BOOL CALLBACK take_window(HWND window, LPARAM to)
{
    Found *found = (Found *)to;
    DWORD process;
    GetWindowThreadProcessId(window, &process);
    if (process != found->process || !IsWindowVisible(window) || !IsWindowEnabled(window))
        return TRUE;
    EnumChildWindows(window, take_button, to);
    if (found->buttons.empty())
        return TRUE;
    found->window = window;
    return FALSE;
}

static void press(HWND window, HWND button)
{
    SetForegroundWindow(window);
    PostMessageW(button, BM_CLICK, 0, 0);
}

static std::vector<std::wstring> parts(const std::wstring &all)
{
    std::vector<std::wstring> made;
    for (size_t at = 0; all != L"-" && at <= all.size();) {
        size_t end = std::min(all.find(L',', at), all.size());
        made.push_back(all.substr(at, end - at));
        at = end + 1;
    }
    return made;
}

// One argument so that the program gets it back as it was
static std::wstring quoted(const std::wstring &argument)
{
    std::wstring made = L"\"";
    size_t slashes = 0;
    for (wchar_t c : argument) {
        slashes = c == L'\\' ? slashes + 1 : 0;
        if (c == L'"')
            made += L'\\';
        made += c;
    }
    return made + std::wstring(slashes, L'\\') + L"\"";
}

static bool start(const wchar_t *output, wchar_t **words, PROCESS_INFORMATION *program)
{
    std::wstring line;
    for (wchar_t **word = words; *word; word++)
        line += (word == words ? L"" : L" ") + quoted(*word);
    STARTUPINFOW how = {};
    how.cb = sizeof how;
    bool has_output = lstrcmpW(output, L"-") != 0;
    if (has_output) {
        SECURITY_ATTRIBUTES given = {sizeof given, nullptr, TRUE};
        how.dwFlags = STARTF_USESTDHANDLES;
        how.hStdOutput = how.hStdError = CreateFileW(output, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &given, CREATE_ALWAYS,
                                                     FILE_ATTRIBUTE_NORMAL, nullptr);
        how.hStdInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &given, OPEN_EXISTING, 0, nullptr);
    }
    else
        FreeConsole();                  // (the desktop has none either: a program looks for its parent's)
    // (detached: it hasn't got this one's console, so without a file it has nowhere to write)
    return CreateProcessW(nullptr, line.data(), nullptr, nullptr, has_output, DETACHED_PROCESS | CREATE_SUSPENDED, nullptr, nullptr, &how, program);
}

static int run(int seconds, const wchar_t *output, const std::vector<std::wstring> &answers, wchar_t **words)
{
    PROCESS_INFORMATION program;
    if (!start(output, words, &program)) {
        printf("  %ls doesn't start: error %lu\n", words[0], GetLastError());
        return NOT_STARTED;
    }
    // Whatever comes of it, nothing is left behind
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
    AssignProcessToJobObject(job, program.hProcess);
    ResumeThread(program.hThread);

    ULONGLONG end = GetTickCount64() + seconds * 1000ULL;
    HWND answered = nullptr;
    size_t count = 0;                   // of the windows so far
    while (WaitForSingleObject(program.hProcess, 250) != WAIT_OBJECT_0) {
        if (GetTickCount64() > end) {
            printf("  not over after %d s, with %zu windows: ended\n", seconds, count);
            return TOO_LONG;
        }
        Found found = {program.dwProcessId, nullptr, {}};
        EnumWindows(take_window, (LPARAM)&found);
        if (!found.window)
            continue;
        if (found.window != answered) {
            answered = found.window;
            printf("  a window, \"%ls\", with", text_of(found.window).c_str());
            for (HWND button : found.buttons)
                printf(" [%ls]", text_of(button).c_str());
            printf(count < answers.size() ? ": %ls\n" : ": none was to come\n", count < answers.size() ? answers[count].c_str() : L"");
            fflush(stdout);
            if (count++ >= answers.size())
                return WINDOW_UNASKED;
            Sleep(500);                 // (it's still being put up)
        }
        for (HWND button : found.buttons)
            if (text_of(button) == answers[count - 1])
                press(found.window, button);
    }
    if (count < answers.size()) {
        printf("  %zu windows came up, not %zu\n", count, answers.size());
        return WINDOW_MISSED;
    }
    DWORD status = 0;
    GetExitCodeProcess(program.hProcess, &status);
    return (int)status;
}

int wmain(int count, wchar_t **words)
{
    if (count > 2 && !lstrcmpW(words[1], L"has")) {
        bool good = true;
        for (int i = 2; i < count; i++)
            good = has_all(words[i]) && good;
        return good ? 0 : 1;
    }
    if (count > 5 && !lstrcmpW(words[1], L"run"))
        return run(_wtoi(words[2]), words[3], parts(words[4]), words + 5);
    printf("starter has FILE...\nstarter run SECONDS OUTPUT ANSWERS PROGRAM [ARGUMENT...]\n");
    return 2;
}
