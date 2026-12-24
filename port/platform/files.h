// The files (docs/PLATFORM.md, "The files"), by the paths the game makes:
// Windows', with a drive, "\" or "/" between the names, and case ignored.
//
// There are two drives and nothing else. G: is the player's install, which
// is never written; U: the user's own directory, where all the game writes
// goes. Lost Souls' settings for that are DataPath "G:\/>;U:\/>" and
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

// Where the drives are. The user's is made if it isn't there: false if it
// can't be, or the install isn't a directory
bool files_start(const std::string &install, const std::string &user);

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

class File {
public:
    enum Mode {
        Read,
        Write,                          // emptied, or made
        Change                          // kept as it is, or made
    };

    File() = default;
    ~File() { close(); }
    File(const File &) = delete;
    File &operator=(const File &) = delete;

    bool open(const char *path, Mode mode);
    bool is_open() const { return handle >= 0; }
    int64_t read(void *data, int64_t size);         // how much: less at the end, -1: failed
    bool write(const void *data, int64_t size);     // all of it
    int64_t seek(int64_t offset, int from);         // SEEK_SET..: where it's now, or -1
    int64_t size() const;
    bool flush();                       // onto the disk
    bool close();

private:
    int handle = -1;
};

}

#endif
