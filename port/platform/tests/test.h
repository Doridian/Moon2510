// The platform layer's tests: `make platform-check` builds them headless
// and runs them. They need nothing of the game's.
#ifndef MOON_PLATFORM_TEST_H
#define MOON_PLATFORM_TEST_H

#include <string>

extern int failures;
extern std::string test_directory;      // empty, and deleted after

void failed(const char *file, int line, const char *what);

#define CHECK(what)                                                             \
    do {                                                                        \
        if (!(what))                                                            \
            failed(__FILE__, __LINE__, #what);                                  \
    } while (0)

// A number that has to be between two others, and is said if it isn't
#define CHECK_BETWEEN(what, least, most)                                        \
    do {                                                                        \
        long long got_ = (what);                                                \
        if (got_ < (least) || got_ > (most))                                    \
            failed(__FILE__, __LINE__, (std::string(#what " is ") + std::to_string(got_) + ", not " \
                   + std::to_string(least) + (std::to_string(least) == std::to_string(most) ? "" : " to " + std::to_string(most))).c_str()); \
    } while (0)

void test_clock();
void test_threads();
void test_files();
void test_fixedtext();
void test_settings();
void test_window();
void test_mixer();
void test_track();
void test_ownsounds();
void test_windows();
void test_game_input();
void test_resources();
void test_font();
void test_gdi();
void test_steam();
void test_png();

#endif
