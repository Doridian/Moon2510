#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "fixes.h"
#include "../platform/error.h"

unsigned moon_mends;

static const char *const NAMES[] = {"held-research", "second-weapon", "shorter-way", "formation",
                                    "builder-way", "hero-at-home", "first-target", "shadow-units"};
static_assert(sizeof NAMES / sizeof *NAMES == MENDS, "a name for each");
static const unsigned ALL = (1u << MENDS) - 1;

static std::string names_of(unsigned mends)
{
    std::string names;
    for (int i = 0; i < MENDS; i++)
        if (mends >> i & 1)
            names += (names.empty() ? "" : ", ") + std::string(NAMES[i]);
    return names;
}

// One name's bits, or 0
static unsigned named(const std::string &name)
{
    for (int i = 0; i < MENDS; i++)
        if (name == NAMES[i])
            return 1u << i;
    return name == "all" ? ALL : 0;
}

bool moon_choose_mends(bool all)
{
    const unsigned usual = all ? ALL : 0;
    moon_mends = usual;
    const char *asked = getenv("MOON_MENDS");
    if (!asked || !*asked)
        return true;
    std::string left = asked;
    unsigned chosen = 0;
    while (!left.empty()) {
        size_t end = left.find(',');
        std::string name = left.substr(0, end);
        left.erase(0, end == std::string::npos ? end : end + 1);
        bool is_without = name[0] == '-';
        unsigned bits = named(name.substr(is_without));
        if (!bits && name != "none") {
            fprintf(stderr, "moon2510: MOON_MENDS has no \"%s\"; there are: all, none, %s\n", name.c_str(), names_of(ALL).c_str());
            return false;
        }
        chosen = is_without ? chosen & ~bits : chosen | bits;
    }
    moon_mends = chosen;
    if (moon_mends != usual)
        platform::log_line("the original's faults that are mended: %s", moon_mends ? names_of(moon_mends).c_str() : "none");
    return true;
}

const char *moon_mends_that_differ(unsigned others)
{
    static std::string names;
    names = names_of((moon_mends ^ others) & ALL);
    return names.c_str();
}
