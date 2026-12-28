// What's told of files that aren't used (filefaults.h)
#include "filefaults.h"
#include <atomic>
#include <string>
#include "../platform/error.h"
#include "mods.h"

static thread_local const char *fault;
static std::atomic<int> refused;

bool moon_fault(const char *why)
{
    if (!fault)
        fault = why;
    return false;
}

void moon_no_fault()
{
    fault = nullptr;
}

void moon_file_refused(const char *name)
{
    // (without one it ended before all of it was read, or its bytes don't inflate)
    const char *why = fault ? fault : "it isn't whole, or not such a file";
    fault = nullptr;
    if (refused++ < 50)
        platform::log_line("files: %s isn't used: %s", name ? name : "?", why);
    else
        platform::note("files: %s isn't used: %s", name ? name : "?", why);
}

void moon_file_odd(const char *name, const char *what)
{
    platform::log_line("files: %s is used, but %s", name, what);
}

int moon_files_refused()
{
    return refused;
}

[[noreturn]] void moon_end_without(const char *what)
{
    platform::fail((std::string(what) + " can't be read.\n\n"
                    "If you use mods, take the last one you added out of this folder and start "
                    "again:\n"
                    + moon_mods_directory()).c_str());
}
