#include "files.h"
#include "error.h"
#include <algorithm>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <mutex>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

namespace platform {

static const int64_t SECONDS_TO_1970 = 11644473600;     // from 1601

static std::string install_root;
static std::string user_root;

// Without the C library's locale
static int upper(char c) { return c >= 'a' && c <= 'z' ? c - 32 : (unsigned char)c; }

static int compare_names(const std::string &a, const std::string &b)
{
    size_t both = std::min(a.size(), b.size());
    for (size_t i = 0; i < both; i++)
        if (upper(a[i]) != upper(b[i]))
            return upper(a[i]) - upper(b[i]);
    return a.size() < b.size() ? -1 : a.size() > b.size();
}

// What a file being written is called until it takes its place: a name the
// game doesn't use, and that no list shows
static const char UNFINISHED[] = ".unfinished";

static bool is_unfinished(const std::string &name)
{
    size_t end = sizeof UNFINISHED - 1;
    return name.size() > end && !name.compare(name.size() - end, end, UNFINISHED);
}

// A file written beside its place and not put there yet
struct Written {
    int handle;                         // still open
    std::string named;                  // its path; place is a link's file
    std::string place, beside;
};

// What the player hasn't been told of yet
static std::mutex notes_lock;
static std::vector<GivenUp> notes;

// One for all that belong together
static void leave_note(const std::vector<Written> &files, bool half)
{
    const std::string &path = files.back().named;
    GivenUp note = {path.substr(path.rfind('/') + 1), GivenUp::NoneBefore};
    for (const Written &file : files)
        if (!access(file.place.c_str(), F_OK))
            note.left = GivenUp::OldOne;
    if (half)
        note.left = GivenUp::Half;
    std::lock_guard<std::mutex> held(notes_lock);
    notes.push_back(note);
}

bool take_given_up(GivenUp *note)
{
    std::lock_guard<std::mutex> held(notes_lock);
    if (notes.empty())
        return false;
    *note = notes.front();
    notes.erase(notes.begin());
    return true;
}

// What this thread writes between files_together and files_placed
static thread_local struct {
    bool open = false;                  // it's between the two now
    bool one_failed = false;            // so none of them takes its place
    std::vector<Written> waiting;       // closed and whole, for their places at the end
    std::vector<Written> given_up;      // what failed already, for one note at the end
} group;

// Where to read a file: one that waits is beside its place yet
static std::string as_it_is_now(const std::string &path)
{
    for (const Written &file : group.waiting)
        if (file.named == path)
            return file.beside;
    return path;
}

static bool is_directory(const std::string &path)
{
    struct stat info;
    return !stat(path.c_str(), &info) && S_ISDIR(info.st_mode);
}

static bool make_directories(const std::string &path)
{
    for (size_t at = 1; at < path.size(); at++)
        if (path[at] == '/')
            mkdir(path.substr(0, at).c_str(), 0777);
    mkdir(path.c_str(), 0777);
    return is_directory(path);
}

static std::string without_end(std::string path)
{
    while (path.size() > 1 && path.back() == '/')
        path.pop_back();
    return path;
}

bool files_start(const std::string &install, const std::string &user)
{
    install_root = without_end(install);
    user_root = without_end(user);
    return !user_root.empty() && is_directory(install_root) && make_directories(user_root);
}

std::string user_directory()
{
#ifdef __APPLE__
    const char *home = getenv("HOME");
    return home && home[0] == '/' ? std::string(home) + "/Library/Application Support/moon2510-player" : std::string();
#else
    const char *base = getenv("XDG_DATA_HOME");
    if (base && base[0] == '/')
        return std::string(base) + "/moon2510-player";
    base = getenv("HOME");
    return base && base[0] == '/' ? std::string(base) + "/.local/share/moon2510-player" : std::string();
#endif
}

// The name in a directory that is this one but for its case: itself if it's
// there or none is, else the first in order
static std::string found_name(const std::string &directory, const std::string &name)
{
    bool there = false;
#ifndef __APPLE__                       // (whose file system takes any case, and doesn't say which it is)
    struct stat info;
    there = !lstat((directory + "/" + name).c_str(), &info);
#endif
    std::string found;
    if (DIR *open = there ? nullptr : opendir(directory.c_str())) {
        while (dirent *entry = readdir(open)) {
            there = there || name == entry->d_name;
            if (!compare_names(entry->d_name, name) && (found.empty() || found > entry->d_name))
                found = entry->d_name;
        }
        closedir(open);
    }
    return there || found.empty() ? name : found;
}

static bool separates(char c) { return c == '\\' || c == '/'; }

std::string native_path(const char *path)
{
    std::string root;
    if (!path || !path[0] || path[1] != ':' || (path[2] && !separates(path[2])))
        return root;
    if (upper(path[0]) == INSTALL_DRIVE)
        root = install_root;
    else if (upper(path[0]) == USER_DRIVE)
        root = user_root;
    if (root.empty())
        return root;
    for (path += 2; *path;) {
        while (separates(*path))
            path++;
        const char *end = path;
        while (*end && !separates(*end))
            end++;
        std::string name(path, end);
        path = end;
        if (name.empty() || name == ".")
            continue;
        if (name == "..")
            return std::string();
        root += "/" + found_name(root, name);
    }
    return root;
}

// The same for what is to be changed: only on the user's drive, and not the
// drive itself
static std::string own_path(const char *path)
{
    if (!path || upper(path[0]) != USER_DRIVE)
        return std::string();
    std::string found = native_path(path);
    return found == user_root ? std::string() : found;
}

#ifdef __APPLE__                        // the same fields by other names
#define st_atim st_atimespec
#define st_mtim st_mtimespec
#endif

static bool info_of(const std::string &path, FileInfo *info)
{
    struct stat found;
    if (path.empty() || stat(as_it_is_now(path).c_str(), &found))
        return false;
    info->name = path.substr(path.rfind('/') + 1);
    info->directory = S_ISDIR(found.st_mode);
    info->size = info->directory ? 0 : (int64_t)found.st_size;
    info->written = (found.st_mtim.tv_sec + SECONDS_TO_1970) * 10000000
                    + found.st_mtim.tv_nsec / 100;
    return true;
}

bool file_info(const char *path, FileInfo *info) { return info_of(native_path(path), info); }

bool list_directory(const char *path, std::vector<FileInfo> *entries)
{
    entries->clear();
    std::string directory = native_path(path);
    DIR *open = directory.empty() ? nullptr : opendir(directory.c_str());
    if (!open)
        return false;
    while (dirent *entry = readdir(open)) {
        FileInfo info;
        struct stat own;
        std::string name = directory + "/" + entry->d_name;
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")
            || is_unfinished(entry->d_name) || !info_of(name, &info))
            continue;
        // A link to a directory may lead out of this one, or round and round:
        // the game's index goes into all there are
        if (info.directory && !lstat(name.c_str(), &own) && S_ISLNK(own.st_mode)) {
            log_line("skipped a link to another directory: %s", name.c_str());
            continue;
        }
        entries->push_back(info);
    }
    closedir(open);
    std::sort(entries->begin(), entries->end(), [](const FileInfo &a, const FileInfo &b) {
        int order = compare_names(a.name, b.name);
        return order ? order < 0 : a.name < b.name;
    });
    return true;
}

bool make_directory(const char *path)
{
    std::string made = own_path(path);
    return !made.empty() && !mkdir(made.c_str(), 0777);
}

bool remove_directory(const char *path)
{
    std::string gone = own_path(path);
    return !gone.empty() && !rmdir(gone.c_str());
}

bool delete_file(const char *path)
{
    std::string gone = own_path(path);
    return !gone.empty() && !unlink(gone.c_str());
}

bool copy_file(const char *from, const char *to)
{
    std::string source = native_path(from);
    std::string target = own_path(to);
    if (source.empty() || target.empty() || source == target)
        return false;
    File in, out;
    if (!in.open(from, File::Read) || !out.open(to, File::Write))
        return false;
    std::vector<char> block(0x10000);
    int64_t got;
    while ((got = in.read(block.data(), block.size())) > 0)
        if (!out.write(block.data(), got))
            break;
    if (got)
        out.give_up();
    if (!out.close())
        return false;
    struct stat info;
    if (!stat(source.c_str(), &info)) {
        timespec times[2] = {info.st_atim, info.st_mtim};
        utimensat(AT_FDCWD, target.c_str(), times, 0);
    }
    return true;
}

bool File::open(const char *path, Mode mode)
{
    close();
    std::string found = mode == Read ? native_path(path) : own_path(path);
    if (found.empty() || is_directory(found))
        return false;
    failed = false;
    place = found;
    named = found;
    if (mode == Read)
        found = as_it_is_now(found);
    if (mode == Write) {
        // Beside its place, so that the old one is there until this is whole
        // (a link's file is written, not the link replaced)
        char *whole = realpath(found.c_str(), nullptr);
        place = whole ? whole : found;
        free(whole);
        if (!access(place.c_str(), F_OK) && access(place.c_str(), W_OK))
            return false;               // one that's only to be read
        beside = place + UNFINISHED;
        // (written twice in a group: the first time is forgotten)
        std::vector<Written> &waiting = group.waiting;
        for (size_t i = waiting.size(); i-- > 0;)
            if (waiting[i].place == place) {
                ::close(waiting[i].handle);
                waiting.erase(waiting.begin() + i);
            }
        found = beside;
    }
    int how = mode == Read ? O_RDONLY : mode == Write ? O_RDWR | O_CREAT | O_TRUNC : O_RDWR | O_CREAT;
    handle = ::open(found.c_str(), how | O_CLOEXEC, 0666);
    if (handle < 0)
        beside.clear();
    return handle >= 0;
}

int64_t File::read(void *data, int64_t size)
{
    int64_t done = 0;
    while (done < size) {
        ssize_t got = ::read(handle, (char *)data + done, size - done);
        if (got < 0 && errno == EINTR)
            continue;
        if (got < 0)
            return -1;
        if (!got)
            break;
        done += got;
    }
    return done;
}

bool File::write(const void *data, int64_t size)
{
    int64_t done = 0;
    while (done < size) {
        ssize_t put = ::write(handle, (const char *)data + done, size - done);
        if (put < 0 && errno == EINTR)
            continue;
        if (put <= 0) {
            log_line("could not write %s: %s", place.c_str(), put ? strerror(errno) : "no data was accepted");
            failed = true;
            return false;
        }
        done += put;
    }
    return true;
}

int64_t File::seek(int64_t offset, int from) { return lseek(handle, offset, from); }

int64_t File::size() const
{
    struct stat info;
    return fstat(handle, &info) ? -1 : (int64_t)info.st_size;
}

bool File::flush() { return !fsync(handle); }

// Closes written files, all that was written on the disk: false if one isn't
// good, or wasn't before
static bool finish(const std::vector<Written> &files, bool good)
{
    for (const Written &file : files) {
        struct stat old;
        if (good && !stat(file.place.c_str(), &old))
            fchmod(file.handle, old.st_mode & 07777);
        if (good && fsync(file.handle) && errno != EINVAL) {        // (a file system without it)
            log_line("could not write %s: %s", file.place.c_str(), strerror(errno));
            good = false;
        }
        if (::close(file.handle) && good) {
            log_line("could not close %s: %s", file.place.c_str(), strerror(errno));
            good = false;
        }
    }
    return good;
}

// Written files into their places: all of them, or none if one isn't good.
// What was there before then stays, and the new ones go. A program that ends
// in here leaves whole files, old or new.
static bool put_in_place(const std::vector<Written> &files, bool good)
{
    good = finish(files, good);
    const Written *placed = nullptr;
    for (const Written &file : files) {
        if (good && rename(file.beside.c_str(), file.place.c_str())) {
            log_line("could not replace %s: %s", file.place.c_str(), strerror(errno));
            good = false;
        }
        if (good) {
            placed = &file;
            continue;
        }
        unlink(file.beside.c_str());
        log_line(access(file.place.c_str(), F_OK) ? "not saved: %s (there is no earlier version)"
                                                  : "not saved: %s (the earlier version was kept)",
                 file.place.c_str());
    }
    if (!good && placed)
        log_line("only partly saved: %s was replaced, the files that belong to it were not", placed->place.c_str());
    if (!good && !files.empty()) {
        if (group.open)
            group.given_up.insert(group.given_up.end(), files.begin(), files.end());
        else
            leave_note(files, placed != nullptr);
    }
    return good;
}

void files_together()
{
    group.open = true;
    group.one_failed = false;
    group.given_up.clear();
}

bool files_placed()
{
    std::vector<Written> files;
    files.swap(group.waiting);
    group.open = false;
    if (files.empty() && !group.given_up.empty())
        leave_note(group.given_up, false);
    return put_in_place(files, !group.one_failed);
}

bool File::close()
{
    if (handle < 0)
        return true;
    Written file = {handle, named, place, beside};
    handle = -1;
    if (beside.empty())
        return !::close(file.handle);
    beside.clear();
    if (failed)
        group.one_failed = true;        // (what it belongs to goes with it)
    if (group.open && !failed) {
        group.waiting.push_back(file);
        return true;
    }
    return put_in_place({file}, !failed);
}

}
