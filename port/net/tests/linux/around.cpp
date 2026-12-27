#include "../around.h"
#include <dirent.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>

void around_start() { prctl(PR_SET_DUMPABLE, 0); }

void block_a_signal()
{
    sigset_t blocked;
    sigemptyset(&blocked);
    sigaddset(&blocked, SIGUSR1);
    pthread_sigmask(SIG_BLOCK, &blocked, 0);
}

std::string handlers_now()
{
    std::string all;
    sigset_t blocked;
    pthread_sigmask(SIG_SETMASK, 0, &blocked);
    for (int number = 1; number < NSIG; number++) {
        struct sigaction one = {};
        if (number != SIGURG)           // (Go's own)
            sigaction(number, 0, &one);
        char line[100];                 // (0x04000000, SA_RESTORER: the C library's own)
        snprintf(line, sizeof line, "%d: %p, flags %#x%s\n", number, (void *)one.sa_sigaction, one.sa_flags & ~0x04000000,
                 sigismember(&blocked, number) ? ", blocked" : "");
        all += line;
    }
    return all;
}

int threads_now()
{
    int count = 0;
    DIR *tasks = opendir("/proc/self/task");
    if (!tasks)
        return -1;
    while (dirent *entry = readdir(tasks))
        count += entry->d_name[0] != '.';
    closedir(tasks);
    return count;
}

bool has_the_library()
{
    bool found = false;
    FILE *maps = fopen("/proc/self/maps", "r");
    if (!maps)
        return false;
    char line[1000];
    while (fgets(line, sizeof line, maps))
        found = found || strstr(line, "moon2510-net");
    fclose(maps);
    return found;
}

void tell_to_end() { raise(SIGQUIT); }
