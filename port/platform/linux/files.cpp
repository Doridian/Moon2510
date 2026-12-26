// The files and directories for Linux
#include "../system.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace platform::os {

static const int64_t SECONDS_TO_1970 = 11644473600;     // from 1601

int open_file(const std::string &path, Open how)
{
    int flags = how == Open::Read ? O_RDONLY : how == Open::New ? O_RDWR | O_CREAT | O_TRUNC
                : how == Open::Change ? O_RDWR | O_CREAT : O_WRONLY | O_CREAT | O_TRUNC | O_APPEND;
    return open(path.c_str(), flags | O_CLOEXEC, how == Open::Log ? 0600 : 0666);
}

int64_t read_file(int file, void *data, int64_t size)
{
    ssize_t got;
    do
        got = read(file, data, size);
    while (got < 0 && errno == EINTR);
    return got;
}

int64_t write_file(int file, const void *data, int64_t size)
{
    ssize_t put;
    do
        put = write(file, data, size);
    while (put < 0 && errno == EINTR);
    return put;
}

void say(int file, const char *text) { write_file(file, text, (int64_t)strlen(text)); }

int64_t seek_file(int file, int64_t offset, int from) { return lseek(file, offset, from); }

int64_t file_size(int file)
{
    struct stat info;
    return fstat(file, &info) ? -1 : (int64_t)info.st_size;
}

Flushed flush_file(int file)
{
    return !fsync(file) ? Flushed::Done : errno == EINVAL ? Flushed::Unknown : Flushed::Failed;
}

bool close_file(int file) { return !close(file); }

FILE *open_stream(const std::string &path, const char *how) { return fopen(path.c_str(), how); }

const char *error_text() { return strerror(errno); }

bool path_info(const std::string &path, PathInfo *info)
{
    struct stat found;
    if (stat(path.c_str(), &found))
        return false;
    info->directory = S_ISDIR(found.st_mode);
    info->file = S_ISREG(found.st_mode);
    info->size = found.st_size;
    info->written = (found.st_mtim.tv_sec + SECONDS_TO_1970) * 10000000 + found.st_mtim.tv_nsec / 100;
    return true;
}

bool exists(const std::string &path) { return !access(path.c_str(), F_OK); }
bool can_write(const std::string &path) { return !access(path.c_str(), W_OK); }

bool is_link(const std::string &path)
{
    struct stat own;
    return !lstat(path.c_str(), &own) && S_ISLNK(own.st_mode);
}

bool is_absolute(const std::string &path) { return path[0] == '/'; }
std::string as_path(const std::string &given) { return given; }
std::string shown_path(const std::string &path) { return path; }

bool has_name(const std::string &directory, const std::string &name)
{
    struct stat own;
    return !lstat((directory + "/" + name).c_str(), &own);
}

bool list_names(const std::string &directory, std::vector<std::string> *names)
{
    names->clear();
    DIR *open = opendir(directory.c_str());
    if (!open)
        return false;
    while (dirent *entry = readdir(open))
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            names->push_back(entry->d_name);
    closedir(open);
    return true;
}

std::string real_path(const std::string &path)
{
    char *found = realpath(path.c_str(), nullptr);
    std::string real = found ? found : "";
    free(found);
    return real;
}

bool make_directory(const std::string &path) { return !mkdir(path.c_str(), 0777); }
bool remove_directory(const std::string &path) { return !rmdir(path.c_str()); }
bool remove_file(const std::string &path) { return !unlink(path.c_str()); }
bool replace_file(const std::string &from, const std::string &to) { return !rename(from.c_str(), to.c_str()); }

void copy_times(const std::string &from, const std::string &to)
{
    struct stat info;
    if (stat(from.c_str(), &info))
        return;
    timespec times[2] = {info.st_atim, info.st_mtim};
    utimensat(AT_FDCWD, to.c_str(), times, 0);
}

void copy_rights(const std::string &from, int to)
{
    struct stat info;
    if (!stat(from.c_str(), &info))
        fchmod(to, info.st_mode & 07777);
}

void make_private(const std::string &path) { chmod(path.c_str(), 0600); }

// --- directories ------------------------------------------------------------------

std::string program_path()
{
    char path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof path);
    return length > 0 && length < (ssize_t)sizeof path ? std::string(path, length) : std::string();
}

std::string current_directory()
{
    char *directory = get_current_dir_name();
    std::string path = directory ? directory : "";
    free(directory);
    return path;
}

std::string home_directory()
{
    const char *home = getenv("HOME");
    return home ? home : "";
}

std::string data_directory()
{
    const char *base = getenv("XDG_DATA_HOME");
    if (base && base[0] == '/')
        return base;
    std::string home = home_directory();
    return is_absolute(home) ? home + "/.local/share" : std::string();
}

const char PLAYER_DIRECTORY[] = "$XDG_DATA_HOME/moon2510-player (~/.local/share/moon2510-player)";

std::vector<FontDirectory> font_directories()
{
    std::vector<FontDirectory> all;
    std::string home = home_directory();
    if (!home.empty()) {
        all.push_back({home + "/.local/share/fonts", 4});
        all.push_back({home + "/.fonts", 4});
    }
    all.push_back({"/usr/local/share/fonts", 4});
    all.push_back({"/usr/share/fonts", 4});
    all.push_back({"/run/current-system/sw/share/X11/fonts", 4});       // NixOS (fonts.fontDir.enable)
    return all;
}

// The usual one, the links to it, Debian's and Ubuntu's package, the Flatpak and the snap
static const char *const STEAMS[] = {
    ".local/share/Steam",
    ".steam/steam",
    ".steam/root",
    ".steam/debian-installation",
    ".var/app/com.valvesoftware.Steam/.local/share/Steam",
    ".var/app/com.valvesoftware.Steam/data/Steam",
    "snap/steam/common/.local/share/Steam",
};

std::vector<std::string> steam_directories(const std::string &home)
{
    std::vector<std::string> all;
    for (const char *steam : STEAMS)
        all.push_back(home + "/" + steam);
    return all;
}

}
