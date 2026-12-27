#include "../around.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

std::string new_directory(const std::string &in)
{
    std::string made = in + "/platform-XXXXXX";
    return mkdtemp(&made[0]) ? made : std::string();
}

std::string steam_place(const std::string &home, SteamPlace which)
{
    return home + (which == SteamPlace::Own ? "" : "/.var/app/com.valvesoftware.Steam") + "/.local/share/Steam";
}

// By the link that Steam makes
void name_steam_twice(const std::string &home)
{
    std::string directory = home + "/.steam";
    if (mkdir(directory.c_str(), 0777) || symlink(steam_place(home, SteamPlace::Own).c_str(), (directory + "/steam").c_str()))
        perror(directory.c_str());
}

void change_home(const std::string &home)
{
    static const char *was = getenv("HOME");
    static const std::string kept = was ? was : "";
    setenv("HOME", home.empty() ? kept.c_str() : home.c_str(), 1);
}

bool system_font(const platform::FontWanted &, platform::FontMetrics *, std::vector<int> *) { return false; }

Again::Again(const char *program, const char *what, size_t size) : process(fork())
{
    if (!process) {
        execl(program, program, what, std::to_string(size).c_str(), nullptr);
        _exit(9);
    }
}

bool Again::is_over(int *status) { return waitpid((pid_t)process, status, WNOHANG) != 0; }
