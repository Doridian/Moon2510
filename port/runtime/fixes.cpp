#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <string>
#include "fixes.h"
#include "../platform/error.h"

unsigned moon_mends;
static unsigned g_own;                  // while a game is played by others
static bool g_are_adopted;

static const char *const NAMES[] = {"held-research", "second-weapon", "formation",
                                    "builder-way", "first-target", "hero-at-home", "shadow-units"};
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
    names = names_of((moon_own_mends() ^ others) & ALL);
    return names.c_str();
}

unsigned moon_own_mends() { return g_are_adopted ? g_own : moon_mends; }

void moon_adopt_mends(unsigned mends)
{
    g_own = moon_own_mends();
    g_are_adopted = true;
    moon_mends = mends;
    if (mends != g_own)
        platform::log_line("this game is played with the faults mended that it was begun with: %s",
                           moon_names_of_mends(mends));
}

void moon_own_mends_again()
{
    moon_mends = moon_own_mends();
    g_are_adopted = false;
}

const char *moon_names_of_mends(unsigned mends)
{
    static std::string names;
    names = mends & ALL ? names_of(mends) : "none";
    return names.c_str();
}

bool moon_mends_named(const char *text, unsigned *mends)
{
    const std::string names = text;
    *mends = 0;
    if (names == "none")
        return true;
    for (size_t at = 0, end; at <= names.size(); at = end + 2) {
        end = std::min(names.find(", ", at), names.size());
        const std::string name = names.substr(at, end - at);
        const unsigned bit = name == "all" ? 0 : named(name);
        if (!bit)
            return false;
        *mends |= bit;
    }
    return true;
}
