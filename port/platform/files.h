// The files (docs/PLATFORM.md, "The files"), by the paths the game makes:
// Windows', with a drive, "\" or "/" between the names, and case ignored.
//
// There are three drives and nothing else. G: is the player's install and P:
// what comes with the port, which are never written; U: the user's own directory,
// where all the game writes goes, and P: is unknown to it. The game's settings are DataPath "G:\/>;U:\/>" and
// OutputDir "U:\".
//
// Names are bytes, passed on as they are. Case is ignored for ASCII only.
#ifndef MOON_PLATFORM_FILES_H
#define MOON_PLATFORM_FILES_H

#include <stdint.h>
#include <string>
#include <vector>

namespace platform {

constexpr char INSTALL_DRIVE = 'G';
constexpr char USER_DRIVE = 'U';
constexpr char PORT_DRIVE = 'P';

// Where the drives are. The user's is made if it isn't there: false if it
// can't be, or the install isn't a directory
bool files_start(const std::string &install, const std::string &user);
// Where what comes with the port is; without it, or if there's no such directory, P: is empty
void files_of_port(const std::string &directory);

// The user's directory for the port's things, by the system's custom
// ($XDG_DATA_HOME/moon2510-player, or ~/.local/share/moon2510-player): empty if unknown
std::string user_directory();

// The system's path for one of the game's, with the names' case as the disk
// has it. What isn't there keeps the case given. Empty: not on a drive, or
// it leaves it by ".."
std::string native_path(const char *path);

struct FileInfo {
    std::string name;                   // without its directory
    bool directory;
    int64_t size;
    int64_t written;                    // the last time: 100 ns since 1601, UTC (Windows' FILETIME)
};

bool file_info(const char *path, FileInfo *info);
// What a directory has, sorted as Windows gives it: by name, case ignored.
// False: there's no such directory
bool list_directory(const char *path, std::vector<FileInfo> *entries);

// These change only the user's drive, and return whether they did
bool make_directory(const char *path);  // one: the one it's in must be there
bool remove_directory(const char *path);        // an empty one
bool delete_file(const char *path);
bool copy_file(const char *from, const char *to);       // with its time, as CopyFile does

// Files that are one thing for the player, a map's land and its mission: what
// this thread writes anew between the two calls takes its place at the end,
// all of it or, if one of them failed, none (false). Until then it's the
// new one that is read by its name.
void files_together();
bool files_placed();

// Files that couldn't be written whole and were given up, one for all that
// belong together. The oldest the player hasn't been told of; false: none
struct GivenUp {
    std::string name;                   // the last one's, without the directory
    enum { OldOne, NoneBefore, Half } left;     // what is there now (Half: of two only one is new)
};
bool take_given_up(GivenUp *note);

class File {
public:
    enum Mode {
        Read,
        Write,                          // made anew: in its place once it's closed, whole
        Change                          // kept as it is, or made
    };

    File() = default;
    ~File() { close(); }                // (a Write's program that ends before leaves the old one)
    File(const File &) = delete;
    File &operator=(const File &) = delete;

    bool open(const char *path, Mode mode);
    bool is_open() const { return handle >= 0; }
    int64_t read(void *data, int64_t size);         // how much: less at the end, -1: failed
    bool write(const void *data, int64_t size);     // all of it
    int64_t seek(int64_t offset, int from);         // SEEK_SET..: where it's now, or -1
    int64_t size() const;
    bool flush();                       // onto the disk
    // A Write's file takes its place here, if all of it was written. If not,
    // false: what was there before stays, and the new one goes
    bool close();
    void give_up() { failed = true; }   // a Write's isn't to take its place

private:
    int handle = -1;
    bool failed = false;
    // A Write's: its path, where that is with links gone after, where it's written
    std::string named, place, beside;
};

}

#endif
