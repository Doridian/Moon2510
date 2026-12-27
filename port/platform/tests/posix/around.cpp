#include "../around.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

std::string new_directory(const std::string &in)
{
    std::string made = in + "/platform-XXXXXX";
    return mkdtemp(&made[0]) ? made : std::string();
}

bool make_link(const std::string &to, const std::string &at) { return !symlink(to.c_str(), at.c_str()); }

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
