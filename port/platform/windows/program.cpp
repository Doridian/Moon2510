// The libraries and the program itself for Windows
#include "../system.h"
#include "text.h"
#include <io.h>
#include <map>
#include <memory>
#include <mutex>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>

namespace platform::os {

// --- libraries --------------------------------------------------------------------

const char VULKAN_LIBRARY[] = "vulkan-1.dll";
const char NET_LIBRARY[] = "moon2510-net.dll";

static thread_local DWORD library_fault;

void *open_library(const char *name)
{
    // The system's own by its name alone, and never one that lies in the current directory
    std::wstring path = is_absolute(name) ? wide_path(name) : wide(name);
    DWORD from = is_absolute(name) ? LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS
                                   : LOAD_LIBRARY_SEARCH_SYSTEM32;
    HMODULE library = LoadLibraryExW(path.c_str(), nullptr, from);
    library_fault = library ? 0 : GetLastError();
    return (void *)library;
}

const char *library_error()
{
    static thread_local std::string said;
    if (!library_fault)
        return nullptr;
    wchar_t text[512] = L"";
    DWORD length = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, library_fault, 0, text, 512, nullptr);
    while (length && (text[length - 1] == L'\n' || text[length - 1] == L'\r'))
        text[--length] = 0;
    said = length ? narrow(text) : "error " + std::to_string(library_fault);
    library_fault = 0;
    return said.c_str();
}

void *find_function(void *library, const char *name) { return (void *)GetProcAddress((HMODULE)library, name); }

// No signals here that a thread could block, and no library puts itself before the
// crash report: Go has a handler of its own, but passes on what isn't its fault
BlockedSignals::BlockedSignals() : kept() {}
void BlockedSignals::put_back() const {}
void keep_crash_handlers() {}
void put_back_crash_handlers() {}

// --- the program ------------------------------------------------------------------

// The player's program has no console of its own (tools/windows.py), so nothing it writes
// would be seen. Started from one, it writes there; into a file or a pipe it does by itself
static bool somewhere_to_write;

static void find_console()
{
    somewhere_to_write = _fileno(stderr) >= 0 && _get_osfhandle(_fileno(stderr)) >= 0;
    if (somewhere_to_write)
        return;
    somewhere_to_write = AttachConsole(ATTACH_PARENT_PROCESS);
    const char *output = somewhere_to_write ? "CONOUT$" : "NUL";
    if (_fileno(stdout) < 0)
        freopen(output, "w", stdout);
    if (freopen(output, "w", stderr) && _fileno(stderr) != 2)
        _dup2(_fileno(stderr), 2);      // (which a crash's report writes to by its number)
    setvbuf(stderr, nullptr, _IONBF, 0);
}

void take_arguments(int *count, char ***arguments)
{
    find_console();
    int found = 0;
    wchar_t **given = CommandLineToArgvW(GetCommandLineW(), &found);
    if (!given)
        return;
    char **made = (char **)calloc((size_t)found + 1, sizeof *made);      // there as long as the program
    for (int i = 0; i < found; i++)
        made[i] = _strdup(narrow(given[i]).c_str());
    LocalFree((HLOCAL)given);
    *count = found;
    *arguments = made;
}

const char *environment(const char *name)
{
    // Every value that was ever given is kept: whoever has one may go on using it
    static std::mutex lock;
    static auto &given = *new std::map<std::string, std::vector<std::unique_ptr<std::string>>>;
    DWORD size = GetEnvironmentVariableW(wide(name).c_str(), nullptr, 0);
    if (!size)
        return nullptr;
    std::wstring value(size, 0);
    GetEnvironmentVariableW(wide(name).c_str(), value.data(), size);
    std::string now = narrow(value.c_str());
    std::lock_guard<std::mutex> held(lock);
    auto &all = given[name];
    for (const auto &one : all)
        if (*one == now)
            return one->c_str();
    all.push_back(std::make_unique<std::string>(now));
    return all.back()->c_str();
}

void set_environment(const char *name, const char *value)
{
    // (the C library's, which getenv reads, and Windows' own. An empty value is none there)
    _wputenv_s(wide(name).c_str(), value ? wide(value).c_str() : L"");
}

MemoryRange program_in_memory()
{
    const char *start = (const char *)GetModuleHandleW(nullptr);
    const IMAGE_NT_HEADERS *headers = (const IMAGE_NT_HEADERS *)(start + ((const IMAGE_DOS_HEADER *)start)->e_lfanew);
    return {(uintptr_t)start, (uintptr_t)start + headers->OptionalHeader.SizeOfImage};
}

bool is_terminal(FILE *stream)
{
    DWORD mode;
    return _isatty(_fileno(stream)) && GetConsoleMode((HANDLE)_get_osfhandle(_fileno(stream)), &mode);
}

bool says_to_somebody() { return somewhere_to_write; }

void no_standard_input()
{
    if (!freopen("NUL", "r", stdin))
        fclose(stdin);
}

void sleep_milliseconds(int time) { Sleep((DWORD)time); }

void end_at_once(int status)
{
    TerminateProcess(GetCurrentProcess(), (UINT)status);
    abort();                            // (it doesn't come back)
}

// exit() doesn't tell its number here. The one that matters is a fault's: whoever ends
// the program in the middle does so for one
static void (*called_at_exit)(int status);

void call_at_exit(void (*call)(int status))
{
    called_at_exit = call;
    atexit([] { called_at_exit(EXIT_FAILURE); });
}

}
