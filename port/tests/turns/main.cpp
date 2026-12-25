// A network game's turns played by several machines over a made-up network
// (docs/NETPLAY.md): `tools/turns_check.py` builds this and runs it.
//
//   turns [--rough | --hostile | --drifting | --made] [--lines | --story] FIRST COUNT
//
// Each game is a process of its own, so that one that crashes or never ends
// is told of as well.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
#include "games.h"

static const int SECONDS = 3;               // of the processor's: a game takes a few hundredths

static std::string play(unsigned seed, Game::Kind kind, bool lines, bool story)
{
    int ends[2];
    if (pipe(ends))
        abort();
    pid_t child = fork();
    if (child == 0) {
        close(ends[0]);
        if (!story)
            dup2(ends[1], 2);
        itimerval limit = {};
        limit.it_value.tv_sec = SECONDS;
        setitimer(ITIMER_VIRTUAL, &limit, 0);
        Game game(seed, kind, story);
        game.play();
        std::string answer = game.wrong();
        if (lines)
            answer += game.line();
        write(ends[1], answer.data(), answer.size());
        _exit(0);
    }
    close(ends[1]);
    std::string answer;
    char bytes[4096];
    for (ssize_t size; (size = read(ends[0], bytes, sizeof bytes)) > 0;)
        answer.append(bytes, size);
    close(ends[0]);
    int status;
    waitpid(child, &status, 0);
    if (WIFSIGNALED(status) && WTERMSIG(status) == SIGVTALRM)
        return "never ends";
    if (status) {
        // A sanitizer's: the kind, and the first line of src/ on the way there
        size_t error = answer.find("ERROR: ");
        if (error != std::string::npos) {
            size_t end = answer.find(" on ", error), place = answer.find("/src/", error);
            answer = answer.substr(error + 7, end - error - 7)
                + (place == std::string::npos ? "" : " at " + answer.substr(place + 1, answer.find('\n', place) - place - 1));
        }
        return "breaks: " + (answer.empty() ? std::string(strsignal(WTERMSIG(status))) : answer);
    }
    return answer;
}

int main(int count, char **arguments)
{
    Game::Kind kind = Game::AS_ORIGINAL;
    bool lines = false, story = false;
    int numbers[2] = {0, 100}, given = 0;
    for (int i = 1; i < count; i++) {
        if (!strcmp(arguments[i], "--rough"))
            kind = Game::ROUGH;
        else if (!strcmp(arguments[i], "--hostile"))
            kind = Game::HOSTILE;
        else if (!strcmp(arguments[i], "--drifting"))
            kind = Game::DRIFTING;
        else if (!strcmp(arguments[i], "--made"))
            kind = Game::MADE;
        else if (!strcmp(arguments[i], "--lines"))
            lines = true;
        else if (!strcmp(arguments[i], "--story"))
            story = true;
        else if (given < 2)
            numbers[given++] = atoi(arguments[i]);
    }
    setvbuf(stdout, 0, _IOLBF, 0);
    int bad = 0;
    for (int i = 0; i < numbers[1]; i++) {
        const char *name = kind == Game::MADE ? Game::made_name(numbers[0] + i) : "";
        if (!name)
            break;
        std::string answer = play(numbers[0] + i, kind, lines, story);
        if (!answer.empty()) {
            printf("game %d: %s%s%s\n", numbers[0] + i, name, *name ? ": " : "", answer.c_str());
            bad++;
        }
    }
    return bad && !lines;
}
