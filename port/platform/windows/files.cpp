// The files and directories for Windows
#include "../system.h"
#include "text.h"
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <windows.h>
#include <shlobj.h>

namespace platform::os {

// --- texts and paths --------------------------------------------------------------

std::wstring wide(const std::string &text)
{
    int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
    std::wstring made(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), made.data(), size);
    return made;
}

std::string narrow(const wchar_t *text)
{
    int length = (int)wcslen(text);
    int size = WideCharToMultiByte(CP_UTF8, 0, text, length, nullptr, 0, nullptr, nullptr);
    std::string made(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, text, length, made.data(), size, nullptr, nullptr);
    return made;
}

static bool is_separator(char c) { return c == '/' || c == '\\'; }

std::wstring wide_path(const std::string &path)
{
    std::wstring made = wide(path);
    for (wchar_t &c : made)
        if (c == L'/')
            c = L'\\';
    // (longer than MAX_PATH they're only taken whole and with this before them. A directory's
    // has to leave room for a name of 8.3 in it)
    if (made.size() >= MAX_PATH - 12 && is_absolute(path) && made.compare(0, 4, L"\\\\?\\") != 0)
        made = made[0] == L'\\' ? L"\\\\?\\UNC" + made.substr(1) : L"\\\\?\\" + made;
    return made;
}

std::string port_path(const wchar_t *path)
{
    std::string made = narrow(path);
    if (!made.compare(0, 8, "\\\\?\\UNC\\"))
        made.replace(0, 8, "\\\\");
    else if (!made.compare(0, 4, "\\\\?\\"))
        made.erase(0, 4);
    return as_path(made);
}

std::string as_path(const std::string &given)
{
    std::string path = given;
    for (char &c : path)
        if (c == '\\')
            c = '/';
    return path;
}

std::string shown_path(const std::string &path)
{
    std::string shown = path;
    for (char &c : shown)
        if (c == '/')
            c = '\\';
    return shown;
}

bool is_absolute(const std::string &path)
{
    return path.size() > 2 && ((path[1] == ':' && is_separator(path[2])) || (is_separator(path[0]) && is_separator(path[1])));
}

// --- errors -----------------------------------------------------------------------

static const struct { DWORD windows; int number; } ERRORS[] = {
    {ERROR_FILE_NOT_FOUND, ENOENT}, {ERROR_PATH_NOT_FOUND, ENOENT}, {ERROR_INVALID_DRIVE, ENOENT},
    {ERROR_BAD_NETPATH, ENOENT}, {ERROR_INVALID_NAME, ENOENT}, {ERROR_ALREADY_EXISTS, EEXIST},
    {ERROR_FILE_EXISTS, EEXIST}, {ERROR_DIR_NOT_EMPTY, ENOTEMPTY}, {ERROR_DISK_FULL, ENOSPC},
    {ERROR_HANDLE_DISK_FULL, ENOSPC}, {ERROR_NOT_ENOUGH_MEMORY, ENOMEM}, {ERROR_INVALID_HANDLE, EBADF},
    {ERROR_ACCESS_DENIED, EACCES}, {ERROR_SHARING_VIOLATION, EACCES}, {ERROR_LOCK_VIOLATION, EACCES},
    {ERROR_WRITE_PROTECT, EROFS},
};

bool keep_error(bool good)
{
    if (good)
        return true;
    errno = EIO;
    for (const auto &one : ERRORS)
        if (one.windows == GetLastError())
            errno = one.number;
    return false;
}

const char *error_text() { return strerror(errno); }

// --- files ------------------------------------------------------------------------

int open_file(const std::string &path, Open how)
{
    int flags = how == Open::Read ? _O_RDONLY : how == Open::New ? _O_RDWR | _O_CREAT | _O_TRUNC
                : how == Open::Change ? _O_RDWR | _O_CREAT : _O_WRONLY | _O_CREAT | _O_TRUNC | _O_APPEND;
    // (a log is only its owner's as all in the player's directory is, by that directory's rights)
    return _wopen(wide_path(path).c_str(), flags | _O_BINARY | _O_NOINHERIT, _S_IREAD | _S_IWRITE);
}

static unsigned at_once(int64_t size) { return size < 0x40000000 ? (unsigned)size : 0x40000000; }

int64_t read_file(int file, void *data, int64_t size) { return _read(file, data, at_once(size)); }
int64_t write_file(int file, const void *data, int64_t size) { return _write(file, data, at_once(size)); }

void say(int file, const char *text) { write_file(file, text, (int64_t)strlen(text)); }

int64_t seek_file(int file, int64_t offset, int from) { return _lseeki64(file, offset, from); }
int64_t file_size(int file) { return _filelengthi64(file); }

Flushed flush_file(int file) { return !_commit(file) ? Flushed::Done : Flushed::Failed; }

bool close_file(int file) { return !_close(file); }

FILE *open_stream(const std::string &path, const char *how)
{
    // (as on the other systems no line's end is changed on its way)
    std::wstring binary = wide(how);
    if (binary.find(L'b') == std::wstring::npos)
        binary += L'b';
    return _wfopen(wide_path(path).c_str(), binary.c_str());
}

// --- what is on the disk ----------------------------------------------------------

static int64_t number_of(DWORD high, DWORD low) { return (int64_t)high << 32 | low; }

// A file, a directory or what a link leads to; closed again with it
struct Handle {
    HANDLE handle;
    Handle(const std::string &path, DWORD rights)
        : handle(CreateFileW(wide_path(path).c_str(), rights, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr)) {}
    ~Handle()
    {
        if (is_open())
            CloseHandle(handle);
    }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
    bool is_open() const { return handle != INVALID_HANDLE_VALUE; }
};

bool path_info(const std::string &path, PathInfo *info)
{
    Handle file(path, FILE_READ_ATTRIBUTES);
    BY_HANDLE_FILE_INFORMATION found;
    if (!keep_error(file.is_open() && GetFileInformationByHandle(file.handle, &found)))
        return false;
    info->directory = found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY;
    info->file = !info->directory && GetFileType(file.handle) == FILE_TYPE_DISK;
    info->size = number_of(found.nFileSizeHigh, found.nFileSizeLow);
    info->written = number_of(found.ftLastWriteTime.dwHighDateTime, found.ftLastWriteTime.dwLowDateTime);
    return true;
}

bool exists(const std::string &path)
{
    PathInfo info;
    return path_info(path, &info);
}

bool can_write(const std::string &path) { return !_waccess(wide_path(path).c_str(), 2); }

// What a directory has about one name, not about what it leads to
static bool entry_of(const std::string &path, WIN32_FIND_DATAW *found)
{
    if (path.find_first_of("*?") != std::string::npos)
        return false;                   // (no name has them, and they'd find others)
    HANDLE search = FindFirstFileW(wide_path(path).c_str(), found);
    if (search == INVALID_HANDLE_VALUE)
        return false;
    FindClose(search);
    return true;
}

bool is_link(const std::string &path)
{
    WIN32_FIND_DATAW found;
    return entry_of(path, &found) && found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT
        && (found.dwReserved0 == IO_REPARSE_TAG_SYMLINK || found.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT);
}

bool has_name(const std::string &directory, const std::string &name)
{
    // (the system finds it whatever its case, and by its name of 8.3 too)
    WIN32_FIND_DATAW found;
    return entry_of(directory + "/" + name, &found) && narrow(found.cFileName) == name;
}

bool list_names(const std::string &directory, std::vector<std::string> *names)
{
    names->clear();
    WIN32_FIND_DATAW found;
    HANDLE search = FindFirstFileW(wide_path(directory + "/*").c_str(), &found);
    if (!keep_error(search != INVALID_HANDLE_VALUE))
        return false;
    do
        if (wcscmp(found.cFileName, L".") != 0 && wcscmp(found.cFileName, L"..") != 0)
            names->push_back(narrow(found.cFileName));
    while (FindNextFileW(search, &found));
    FindClose(search);
    return true;
}

std::string real_path(const std::string &path)
{
    Handle file(path, FILE_READ_ATTRIBUTES);
    if (!keep_error(file.is_open()))
        return std::string();
    std::wstring found(GetFinalPathNameByHandleW(file.handle, nullptr, 0, FILE_NAME_NORMALIZED), 0);
    DWORD length = GetFinalPathNameByHandleW(file.handle, found.data(), (DWORD)found.size(), FILE_NAME_NORMALIZED);
    if (!keep_error(length && length < found.size()))
        return std::string();
    return port_path(found.c_str());
}

bool make_directory(const std::string &path) { return keep_error(CreateDirectoryW(wide_path(path).c_str(), nullptr)); }
bool remove_directory(const std::string &path) { return keep_error(RemoveDirectoryW(wide_path(path).c_str())); }
bool remove_file(const std::string &path) { return keep_error(DeleteFileW(wide_path(path).c_str())); }

bool replace_file(const std::string &from, const std::string &to)
{
    return keep_error(MoveFileExW(wide_path(from).c_str(), wide_path(to).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH));
}

void copy_times(const std::string &from, const std::string &to)
{
    Handle source(from, FILE_READ_ATTRIBUTES), target(to, FILE_WRITE_ATTRIBUTES);
    FILETIME read, written;
    if (source.is_open() && target.is_open() && GetFileTime(source.handle, nullptr, &read, &written))
        SetFileTime(target.handle, nullptr, &read, &written);
}

// (who may use a file goes by its directory here)
void copy_rights(const std::string &, int) {}
void make_private(const std::string &) {}

// --- directories ------------------------------------------------------------------

std::string program_path()
{
    std::wstring path(MAX_PATH, 0);
    DWORD length;
    while ((length = GetModuleFileNameW(nullptr, path.data(), (DWORD)path.size())) == path.size())
        path.resize(2 * path.size());
    return length ? real_path(port_path(path.c_str())) : std::string();
}

std::string current_directory()
{
    std::wstring path(GetCurrentDirectoryW(0, nullptr), 0);
    DWORD length = GetCurrentDirectoryW((DWORD)path.size(), path.data());
    return length && length < path.size() ? port_path(path.c_str()) : std::string();
}

static std::string known_directory(const KNOWNFOLDERID &which)
{
    wchar_t *path = nullptr;
    std::string found = SHGetKnownFolderPath(which, 0, nullptr, &path) == S_OK ? port_path(path) : std::string();
    CoTaskMemFree(path);
    return found;
}

std::string home_directory() { return known_directory(FOLDERID_Profile); }
std::string data_directory() { return known_directory(FOLDERID_LocalAppData); }
const char PLAYER_DIRECTORY[] = "%LOCALAPPDATA%\\moon2510-player";

std::vector<FontDirectory> font_directories()
{
    std::vector<FontDirectory> all;
    std::string own = data_directory(), system = known_directory(FOLDERID_Fonts);
    if (!own.empty())
        all.push_back({own + "/Microsoft/Windows/Fonts", 0});       // those the player installed without an administrator
    if (!system.empty())
        all.push_back({system, 0});
    return all;
}

static std::string registry_text(HKEY root, const wchar_t *key, const wchar_t *name)
{
    wchar_t text[1024];
    DWORD size = sizeof text;
    // (Steam is a program of 32 bits)
    return RegGetValueW(root, key, name, RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY, nullptr, text, &size) ? std::string() : port_path(text);
}

std::vector<std::string> steam_directories(const std::string &)
{
    std::vector<std::string> all;
    for (const std::string &one : {registry_text(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath"),
                                   registry_text(HKEY_LOCAL_MACHINE, L"Software\\Valve\\Steam", L"InstallPath"),
                                   known_directory(FOLDERID_ProgramFilesX86) + "/Steam"})
        if (is_absolute(one))
            all.push_back(one);
    return all;
}

}
