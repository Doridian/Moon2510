#include "test.h"
#include "../clock.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ftw.h>
#include <sys/stat.h>
#include <unistd.h>

int failures;
std::string test_directory;

void failed(const char *file, int line, const char *what)
{
    const char *name = strrchr(file, '/');
    printf("%s:%d: %s\n", name ? name + 1 : file, line, what);
    failures++;
}

static int remove_one(const char *path, const struct stat *, int, struct FTW *)
{
    return remove(path);
}

// main DIRECTORY: where the tests make a directory of their own
int main(int count, char **arguments)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);        // (what's been said is seen if a test stands still)
    std::string made = std::string(count > 1 ? arguments[1] : ".") + "/platform-XXXXXX";
    if (!mkdtemp(&made[0])) {
        perror(made.c_str());
        return 2;
    }
    static const struct { const char *name; void (*test)(); } tests[] = {
        {"clock", test_clock}, {"threads", test_threads}, {"files", test_files},
        {"settings", test_settings}, {"window", test_window}, {"mixer", test_mixer},
        {"track", test_track}, {"windows", test_windows}, {"input", test_game_input},
        {"resources", test_resources}, {"font", test_font}, {"gdi", test_gdi}, {"steam", test_steam},
    };
    for (const auto &one : tests) {
        int before = failures;
        test_directory = made + "/" + one.name;
        mkdir(test_directory.c_str(), 0777);
        platform::clock_mode(platform::ClockMode::Real);
        one.test();
        printf("%-9s %s\n", one.name, failures == before ? "ok" : "FAILED");
    }
    nftw(made.c_str(), remove_one, 16, FTW_DEPTH | FTW_PHYS);
    return failures != 0;
}
