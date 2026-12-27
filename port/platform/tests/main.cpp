#include "test.h"
#include "around.h"
#include "../clock.h"
#include "../system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

int failures;
std::string test_directory;

void failed(const char *file, int line, const char *what)
{
    const char *name = strrchr(file, '/');
    printf("%s:%d: %s\n", name ? name + 1 : file, line, what);
    failures++;
}

static void remove_all(const std::string &path)
{
    namespace os = platform::os;
    std::vector<std::string> names;
    os::PathInfo info;
    if (!os::is_link(path) && os::path_info(path, &info) && info.directory && os::list_names(path, &names)) {
        for (const std::string &name : names)
            remove_all(std::string(path).append("/").append(name));
        os::remove_directory(path);
    } else {
        os::remove_file(path);
    }
}

// main DIRECTORY: where the tests make a directory of their own
int main(int count, char **arguments)
{
    setvbuf(stdout, nullptr, _IOLBF, BUFSIZ);   // (what's been said is seen if a test stands still)
    platform::os::take_arguments(&count, &arguments);
    std::string made = new_directory(count > 1 ? platform::os::as_path(arguments[1]) : platform::os::current_directory());
    if (made.empty()) {
        perror(count > 1 ? arguments[1] : ".");
        return 2;
    }
    static const struct { const char *name; void (*test)(); } tests[] = {
        {"clock", test_clock}, {"threads", test_threads}, {"files", test_files},
        {"settings", test_settings}, {"window", test_window}, {"mixer", test_mixer},
        {"track", test_track}, {"ownsounds", test_ownsounds}, {"windows", test_windows}, {"input", test_game_input},
        {"resources", test_resources}, {"font", test_font}, {"gdi", test_gdi}, {"steam", test_steam},
        {"png", test_png}, {"fixedtext", test_fixedtext},
    };
    for (const auto &one : tests) {
        int before = failures;
        test_directory = made + "/" + one.name;
        platform::os::make_directory(test_directory);
        platform::clock_mode(platform::ClockMode::Real);
        one.test();
        printf("%-9s %s\n", one.name, failures == before ? "ok" : "FAILED");
    }
    remove_all(made);
    return failures != 0;
}
