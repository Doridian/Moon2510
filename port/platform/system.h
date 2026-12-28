// What the port asks of the operating system (docs/PLATFORM.md, "The system"):
// all there is, with an implementation for each system in a directory of its own
// (linux/, mac/, windows/; posix/ is what the first two have in common). It only does what it's told. The rules, such as the three drives and
// that a file takes its place only when it's whole, are its callers'.
//
// Paths are UTF-8, with "/" between the names, those given back too.
#ifndef MOON_PLATFORM_SYSTEM_H
#define MOON_PLATFORM_SYSTEM_H

#include <functional>
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>

namespace platform::os {

// --- files ------------------------------------------------------------------------

enum class Open {
    Read,
    New,                                // made, or emptied; read and written
    Change,                             // as it is, or made; read and written
    Log                                 // made, or emptied: written at its end, and only its owner reads it
};
// A file's number, which programs started from this one don't get; -1: it can't be opened
int open_file(const std::string &path, Open how);
// How much was read or written, which may be less than asked for; 0: there's no
// more, or nothing was accepted; -1: failed
int64_t read_file(int file, void *data, int64_t size);
int64_t write_file(int file, const void *data, int64_t size);
// A text, if the file takes it. A fault's handler may
void say(int file, const char *text);
int64_t seek_file(int file, int64_t offset, int from);  // SEEK_SET..: where it's now, or -1
int64_t file_size(int file);                            // -1: unknown
enum class Flushed { Done, Failed, Unknown };           // Unknown: this file system can't
Flushed flush_file(int file);                           // onto the disk
bool close_file(int file);
// As fopen()
FILE *open_stream(const std::string &path, const char *how);

// Why the last call that failed did, in the system's words
const char *error_text();

// --- what is on the disk ----------------------------------------------------------

struct PathInfo {
    bool directory, file;               // neither: a device or the like
    int64_t size;
    int64_t written;                    // the last time: 100 ns since 1601, UTC
};
// What a path leads to, links gone after. False: nothing
bool path_info(const std::string &path, PathInfo *info);
bool exists(const std::string &path);
bool can_write(const std::string &path);                // the player may, if it's there
bool is_link(const std::string &path);
bool is_absolute(const std::string &path);
// A path that somebody else wrote, the player or another program, as they are here
std::string as_path(const std::string &given);
// And one of ours as the player knows them, for a message
std::string shown_path(const std::string &path);
// Whether a directory has this very name, its case too; what a link leads to may be gone
bool has_name(const std::string &directory, const std::string &name);
// All the names in a directory but "." and "..", in no order. False: it can't be read
bool list_names(const std::string &directory, std::vector<std::string> *names);
// The path without links; empty: there's nothing
std::string real_path(const std::string &path);

bool make_directory(const std::string &path);           // one: the one it's in must be there
bool remove_directory(const std::string &path);         // an empty one
bool remove_file(const std::string &path);
// Puts a file in another's place, or where there's none, in one step: whoever looks
// finds the old one or the new one
bool replace_file(const std::string &from, const std::string &to);

// Without a word if they can't
void copy_times(const std::string &from, const std::string &to);
void copy_rights(const std::string &from, int to);      // who may read and write it; to: an open file
void make_private(const std::string &path);             // only its owner may

// --- directories ------------------------------------------------------------------

std::string program_path();             // the program's file, without links; empty: unknown
std::string current_directory();        // empty: unknown
std::string home_directory();           // the player's; empty: unknown
std::string data_directory();           // where the player's programs keep their files; empty: unknown
extern const char PLAYER_DIRECTORY[];   // the port's own in it, as it's said to the player

struct FontDirectory {
    std::string path;
    int depth;                          // how far below it there are fonts
};
std::vector<FontDirectory> font_directories();          // the first ones' fonts are taken first
// Where Steam may be, for a player with this home. Not all are there
std::vector<std::string> steam_directories(const std::string &home);

// --- libraries --------------------------------------------------------------------

extern const char VULKAN_LIBRARY[];
extern const char NET_LIBRARY[];        // the port's own (port/net/hub), beside the program

// A file, or a name that the system knows. It stays until the program ends; null: library_error()
void *open_library(const char *name);
const char *library_error();            // why the last one couldn't be opened; null: no reason given
void *find_function(void *library, const char *name);   // null: it isn't in there

// Which signals the calling thread has blocked, as they were when this was made
class BlockedSignals {
    alignas(8) unsigned char kept[128];
public:
    BlockedSignals();
    void put_back() const;
};
// What a library puts in front of the program's own crash report as it's opened goes
// again: the first before it, the second after. By one thread at a time
void keep_crash_handlers();
void put_back_crash_handlers();

// --- the program ------------------------------------------------------------------

// main's arguments in UTF-8, which they needn't be as it gets them. To be called first:
// from then on stdout and stderr are where the program was started, if that's a terminal
void take_arguments(int *count, char ***arguments);
// A variable of the environment in UTF-8, or null: for paths and names. getenv does for the rest
const char *environment(const char *name);
void set_environment(const char *name, const char *value);      // null: it goes

// Where the program itself lies in memory, its constants with it: all of it can be read
struct MemoryRange {
    uintptr_t start, end;
};
MemoryRange program_in_memory();

bool is_terminal(FILE *stream);
bool says_to_somebody();                // whether what's written to stderr can be seen, or is kept
void no_standard_input();               // from here on it's empty
void sleep_milliseconds(int time);
[[noreturn]] void end_at_once(int status);              // nothing that waits for the end is done
void call_at_exit(void (*call)(int status));            // at exit(), with its number

// --- a crash's report -------------------------------------------------------------

// Has a fault, and what else ends the program by a mistake, call this with a line that
// says what it was and where the stack was (0: unknown); then the program ends. Where the
// system can tell a program that stands still to end, all its threads are written, too
void watch_crashes(void (*report)(const char *what, uintptr_t stack));
// The line for a program that was told to end: no mistake of its own
extern const char TOLD_TO_END[];
// All that a thread of the C++ library's does goes through this: on Windows that library
// ends the program at a fault in one, before the report is asked for
void run_watched(const std::function<void()> &body);
// The way back from the function that asks, that one first. How many
int find_callers(void **callers, int most);
// To a file by its number, a line for each
void write_callers(int file, void *const *callers, int count);
// The calls found on the stack from here on: more than the way back has, but some
// of them over already. Nothing where the system has no way to look
void write_stack(int file, uintptr_t stack);

}

#endif
