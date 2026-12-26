#include "files.h"
#include "error.h"
#include "system.h"
#include <algorithm>
#include <mutex>

namespace platform {

static std::string install_root;
static std::string user_root;
static std::string port_root;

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
        if (os::exists(file.place))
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
    os::PathInfo info;
    return os::path_info(path, &info) && info.directory;
}

static bool make_directories(const std::string &path)
{
    for (size_t at = 1; at < path.size(); at++)
        if (path[at] == '/')
            os::make_directory(path.substr(0, at));
    os::make_directory(path);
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

void files_of_port(const std::string &directory)
{
    port_root = is_directory(directory) ? without_end(directory) : std::string();
}

std::string user_directory()
{
    std::string base = os::data_directory();
    return base.empty() ? base : base + "/moon2510-player";
}

// The name in a directory that is this one but for its case: itself if it's
// there or none is, else the first in order
static std::string found_name(const std::string &directory, const std::string &name)
{
    if (os::has_name(directory, name))
        return name;
    std::string found;
    std::vector<std::string> names;
    os::list_names(directory, &names);
    for (const std::string &one : names)
        if (!compare_names(one, name) && (found.empty() || found > one))
            found = one;
    return found.empty() ? name : found;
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
    else if (upper(path[0]) == PORT_DRIVE)
        root = port_root;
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

static bool info_of(const std::string &path, FileInfo *info)
{
    os::PathInfo found;
    if (path.empty() || !os::path_info(as_it_is_now(path), &found))
        return false;
    info->name = path.substr(path.rfind('/') + 1);
    info->directory = found.directory;
    info->size = info->directory ? 0 : found.size;
    info->written = found.written;
    return true;
}

bool file_info(const char *path, FileInfo *info) { return info_of(native_path(path), info); }

bool list_directory(const char *path, std::vector<FileInfo> *entries)
{
    entries->clear();
    std::string directory = native_path(path);
    std::vector<std::string> names;
    if (directory.empty() || !os::list_names(directory, &names))
        return false;
    directory += '/';
    for (const std::string &one : names) {
        FileInfo info;
        std::string name = directory + one;
        if (is_unfinished(one) || !info_of(name, &info))
            continue;
        // A link to a directory may lead out of this one, or round and round:
        // the game's index goes into all there are
        if (info.directory && os::is_link(name)) {
            log_line("skipped a link to another directory: %s", name.c_str());
            continue;
        }
        entries->push_back(info);
    }
    std::sort(entries->begin(), entries->end(), [](const FileInfo &a, const FileInfo &b) {
        int order = compare_names(a.name, b.name);
        return order ? order < 0 : a.name < b.name;
    });
    return true;
}

bool make_directory(const char *path)
{
    std::string made = own_path(path);
    return !made.empty() && os::make_directory(made);
}

bool remove_directory(const char *path)
{
    std::string gone = own_path(path);
    return !gone.empty() && os::remove_directory(gone);
}

bool delete_file(const char *path)
{
    std::string gone = own_path(path);
    return !gone.empty() && os::remove_file(gone);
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
    os::copy_times(source, target);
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
        std::string whole = os::real_path(found);
        place = whole.empty() ? found : whole;
        if (os::exists(place) && !os::can_write(place))
            return false;               // one that's only to be read
        beside = place + UNFINISHED;
        // (written twice in a group: the first time is forgotten)
        std::vector<Written> &waiting = group.waiting;
        for (size_t i = waiting.size(); i-- > 0;)
            if (waiting[i].place == place) {
                os::close_file(waiting[i].handle);
                waiting.erase(waiting.begin() + i);
            }
        found = beside;
    }
    handle = os::open_file(found, mode == Read ? os::Open::Read : mode == Write ? os::Open::New : os::Open::Change);
    if (handle < 0)
        beside.clear();
    return handle >= 0;
}

int64_t File::read(void *data, int64_t size)
{
    int64_t done = 0;
    while (done < size) {
        int64_t got = os::read_file(handle, (char *)data + done, size - done);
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
        int64_t put = os::write_file(handle, (const char *)data + done, size - done);
        if (put <= 0) {
            log_line("could not write %s: %s", place.c_str(), put ? os::error_text() : "no data was accepted");
            failed = true;
            return false;
        }
        done += put;
    }
    return true;
}

int64_t File::seek(int64_t offset, int from) { return os::seek_file(handle, offset, from); }

int64_t File::size() const { return os::file_size(handle); }

bool File::flush() { return os::flush_file(handle) == os::Flushed::Done; }

// Closes written files, all that was written on the disk: false if one isn't
// good, or wasn't before
static bool finish(const std::vector<Written> &files, bool good)
{
    for (const Written &file : files) {
        if (good)
            os::copy_rights(file.place, file.handle);
        if (good && os::flush_file(file.handle) == os::Flushed::Failed) {
            log_line("could not write %s: %s", file.place.c_str(), os::error_text());
            good = false;
        }
        if (!os::close_file(file.handle) && good) {
            log_line("could not close %s: %s", file.place.c_str(), os::error_text());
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
        if (good && !os::replace_file(file.beside, file.place)) {
            log_line("could not replace %s: %s", file.place.c_str(), os::error_text());
            good = false;
        }
        if (good) {
            placed = &file;
            continue;
        }
        os::remove_file(file.beside);
        log_line(os::exists(file.place) ? "not saved: %s (the earlier version was kept)"
                                        : "not saved: %s (there is no earlier version)",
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
        return os::close_file(file.handle);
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
