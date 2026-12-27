// The readers of the game's files and of the player's own, given good files and changed ones
// (tools/files_check.py):
//
//   moon2510-readers KIND DIRECTORY [--seeds DIR] [--first N] [--runs N] [--seconds S] [--keep DIR]
//                    [--install DIR] [--parameters FILE] [--one FILE]
//
// Every file is changed by its number alone and by those kept before it, so that a run can be made again.
// Where the program is built with gcc's -fsanitize-coverage=trace-pc, a changed file
// that leads somewhere new in the code is kept, and changed further.
//
// The files are read in processes of their own, many in each. One that ends early leaves its
// file and what it said in DIRECTORY/faults, and the next goes on behind it.
#include "kinds.h"
#include <algorithm>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <vector>
#include <zlib.h>
#include "../../platform/files.h"
#include "../../runtime/filefaults.h"
#include "../../runtime/runtime.h"

#ifdef __clang__
#define UNSEEN __attribute__((no_sanitize("coverage", "address", "undefined")))
#else
#define UNSEEN __attribute__((no_sanitize_coverage, no_sanitize("address", "undefined")))
#endif

namespace {

const size_t LARGEST = 1 << 24;         // of a file: larger seeds are left out
const size_t GROWN = 1 << 19;           // and none grows further than this by its changes
const size_t ARENA = (size_t)4 << 30;   // (only what's used of it takes memory)
const size_t PLACES = 1 << 16;
const int MOST_KEPT = 20000;
const int A_PROCESS = 1000;             // files read by one
const int SECONDS_A_FILE = 10;          // longer is a fault

// What the processes share
struct Shared {
    uint8_t seen[PLACES];               // what has been anywhere, by how often in one file (a bit each)
    uint32_t next;                      // the next file's number
    uint32_t kept;
    size_t used;
    uint32_t taken;                     // how many weren't refused
    bool is_seed_taken[MOST_KEPT];
    struct { size_t at, size; } entries[MOST_KEPT];
    size_t size;                        // the file that's read now
    char file[LARGEST];
    char arena[ARENA];
};
Shared *shared;

uint8_t passed[PLACES];
bool counts;
uintptr_t before;

struct Chance {
    uint64_t state;
    explicit Chance(uint64_t seed) : state(seed * 0x9e3779b97f4a7c15u + 0x632be59bd9b4e019u) {}
    uint64_t next()
    {
        state += 0x9e3779b97f4a7c15u;
        uint64_t z = state;
        z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9u;
        z = (z ^ z >> 27) * 0x94d049bb133111ebu;
        return z ^ z >> 31;
    }
    size_t below(size_t count) { return count ? next() % count : 0; }
};

std::string kept_file(size_t index)
{
    return std::string(shared->arena + shared->entries[index].at, shared->entries[index].size);
}

bool keep(const std::string &file)
{
    if (shared->kept == MOST_KEPT || shared->used + file.size() > ARENA)
        return false;
    memcpy(shared->arena + shared->used, file.data(), file.size());
    shared->entries[shared->kept].at = shared->used;
    shared->entries[shared->kept].size = file.size();
    shared->used += file.size();
    shared->kept++;
    return true;
}

template<class T>
void put(std::string *file, size_t at, T value)
{
    if (at + sizeof value <= file->size())
        memcpy(&(*file)[at], &value, sizeof value);
}

void change_once(std::string *file, Chance *chance)
{
    static const uint32_t words[] = {0, 1, 2, 3, 4, 0x10, 0x20, 0x40, 0x7f, 0x80, 0xff, 0x100, 0x3ff, 0x400, 0x1000, 0x7fff, 0x8000,
                                     0xffff, 0x10000, 0x10001, 0x100000, 0x1000000, 0x10000000, 0x20000000, 0x3fffffff, 0x40000000,
                                     0x7fffffff, 0x80000000, 0x80000001, 0xfffffff0, 0xfffffffe, 0xffffffff,
                                     // as floats: not a number, without end, very large, very small
                                     0x7fc00000, 0x7f800000, 0xff800000, 0x7e967699, 0xfe967699, 0x00000001, 0x3f800000};
    size_t size = file->size();
    size_t at = chance->below(size);
    size_t part = 1 + chance->below(chance->below(4) ? 16 : size / 2 + 1);
    part = std::min(part, size - at);
    switch (chance->below(12)) {
    case 0:
        if (size)
            (*file)[at] = (char)((*file)[at] ^ 1 << chance->below(8));
        break;
    case 1:
        if (size)
            (*file)[at] = (char)chance->next();
        break;
    case 2:
    case 3:
    case 4:                             // a count or a size, most of all: they begin at 4 bytes, mostly
        put(file, chance->below(3) ? at & ~(size_t)3 : at, words[chance->below(sizeof words / sizeof *words)]);
        break;
    case 5:
        put(file, at, (uint16_t)words[chance->below(sizeof words / sizeof *words)]);
        break;
    case 6: {                           // a little more or less
        uint32_t value = 0;
        at &= ~(size_t)3;
        if (at + 4 <= size) {
            memcpy(&value, file->data() + at, 4);
            put(file, at, (uint32_t)(value + chance->below(33) - 16));
        }
        break;
    }
    case 7:
        file->resize(at);
        break;
    case 8:
        file->erase(at, part);
        break;
    case 9:
        if (size + part <= GROWN)
            file->insert(chance->below(size + 1), std::string(*file, at, part));
        break;
    case 10:
        if (part && size)
            file->replace(chance->below(size - part + 1), part, std::string(*file, at, part));
        break;
    default: {                          // a part of another
        std::string other = kept_file(chance->below(shared->kept));
        size_t from = chance->below(other.size());
        other = other.substr(from, 1 + chance->below(chance->below(3) ? 64 : other.size()));
        if (chance->below(2) && other.size() <= size)
            file->replace(chance->below(size - other.size() + 1), other.size(), other);
        else if (size + other.size() <= GROWN)
            file->insert(chance->below(size + 1), other);
    }
    }
}

std::string changed(uint32_t number, uint32_t seeds)
{
    if (number < seeds)
        return kept_file(number);
    Chance chance(number);
    size_t kept = shared->kept;
    // the newest are changed as often as all others
    size_t from = chance.below(2) && kept > 16 ? kept - 1 - chance.below(16) : chance.below(kept);
    std::string file = kept_file(from);
    for (size_t changes = (size_t)1 << chance.below(4); changes; changes--)
        change_once(&file, &chance);
    return file;
}

// Whether the last file was where none has been before
bool is_new()
{
    bool found = false;
    for (size_t i = 0; i < PLACES; i++)
        if (unsigned times = passed[i]) {
            unsigned bit = times < 4 ? 1u << (times - 1) : times < 8 ? 8 : times < 16 ? 16 : times < 32 ? 32 : times < 128 ? 64 : 128;
            if (!(shared->seen[i] & bit)) {
                shared->seen[i] |= (uint8_t)bit;
                found = true;
            }
        }
    return found;
}

double now()
{
    timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    return (double)time.tv_sec + (double)time.tv_nsec / 1e9;
}

void write_whole(const std::string &path, const char *data, size_t size)
{
    if (FILE *file = fopen(path.c_str(), "wb")) {
        fwrite(data, 1, size, file);
        fclose(file);
    }
}

std::vector<std::string> files_in(const std::string &directory)
{
    std::vector<std::string> found;
    if (DIR *open = opendir(directory.c_str())) {
        while (dirent *entry = readdir(open))
            if (entry->d_name[0] != '.')
                found.push_back(directory + "/" + entry->d_name);
        closedir(open);
    }
    std::sort(found.begin(), found.end());
    return found;
}

bool read_whole(const std::string &path, std::string *data)
{
    FILE *file = fopen(path.c_str(), "rb");
    if (!file)
        return false;
    data->clear();
    char part[65536];
    size_t size;
    do {
        size = fread(part, 1, sizeof part, file);
        data->append(part, size);
    } while (size == sizeof part);
    fclose(file);
    return true;
}

struct Asked {
    const Kind *kind = nullptr;
    std::string directory, seeds, keep, one, install;
    uint32_t first = 0, runs = UINT_MAX;
    double seconds = 0;
} asked;

// One process's part: files until it has had its number, or the time is over
void read_some(const Asked &all, uint32_t seeds, uint32_t end, double until, int said)
{
    for (int i = 0; i < A_PROCESS && shared->next < end && (until == 0 || now() < until); i++) {
        uint32_t number = shared->next++;
        std::string file = changed(number, seeds);
        shared->size = file.size();
        memcpy(shared->file, file.data(), file.size());
        fflush(stderr);
        if (ftruncate(said, 0))
            _exit(3);
        memset(passed, 0, sizeof passed);
        before = 0;
        itimerval limit = {{0, 0}, {SECONDS_A_FILE, 0}};
        setitimer(ITIMER_REAL, &limit, nullptr);
        counts = true;
        int refused = moon_files_refused();
        bool taken = all.kind->read(file) && moon_files_refused() == refused;
        counts = false;
        shared->taken += taken;
        if (number < seeds) {
            shared->is_seed_taken[number] = taken;
            std::string what;
            fflush(stderr);
            if (!taken && read_whole(all.directory + "/said", &what))
                write_whole(all.directory + "/refused-" + std::to_string(number), what.data(), what.size());
        }
        limit.it_value.tv_sec = 0;
        setitimer(ITIMER_REAL, &limit, nullptr);
        if (is_new() && number >= seeds && keep(file) && !all.keep.empty())
            write_whole(all.keep + "/" + all.kind->name + "-" + std::to_string(number), file.data(), file.size());
    }
}

int read_all()
{
    shared = (Shared *)mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (shared == MAP_FAILED) {
        perror("readers");
        return 2;
    }
    asked.kind->prepare();
    if (!asked.one.empty()) {
        std::string file;
        if (!read_whole(asked.one, &file))
            return 2;
        int refused = moon_files_refused();
        bool taken = asked.kind->read(file) && moon_files_refused() == refused;
        printf("%s\n", taken ? "taken" : "refused");
        return 0;
    }
    uint32_t left_out = 0;
    std::vector<std::string> names;
    for (const std::string &path : files_in(asked.seeds)) {
        std::string file;
        if (!read_whole(path, &file) || file.size() > LARGEST || !keep(file))
            left_out++;
        else
            names.push_back(path);
    }
    uint32_t seeds = shared->kept;
    if (!seeds) {
        fprintf(stderr, "readers: no files to begin with in %s\n", asked.seeds.c_str());
        return 2;
    }
    std::string faults = asked.directory + "/faults", log = asked.directory + "/said";
    mkdir(faults.c_str(), 0777);
    double start = now(), until = asked.seconds > 0 ? start + asked.seconds : 0;
    uint32_t end = asked.runs == UINT_MAX ? UINT_MAX : seeds + asked.first + asked.runs;
    uint32_t ended_early = 0;
    // (the seeds are read first, whichever number is the first of the changed ones)
    bool skipped = !asked.first;
    while (shared->next < end && (until == 0 || now() < until)) {
        if (!skipped && shared->next >= seeds) {
            shared->next += asked.first;
            skipped = true;
        }
        fflush(nullptr);
        pid_t child = fork();
        if (child < 0) {
            perror("readers");
            return 2;
        }
        if (!child) {
            int said = open(log.c_str(), O_CREAT | O_RDWR | O_APPEND | O_TRUNC, 0666);
            if (said < 0)
                _exit(3);
            dup2(said, STDERR_FILENO);
            dup2(said, STDOUT_FILENO);
            read_some(asked, seeds, skipped ? end : std::min(end, seeds), until, said);
            _exit(0);
        }
        int status = 0;
        while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
        if (WIFEXITED(status) && !WEXITSTATUS(status))
            continue;
        ended_early++;
        std::string name = faults + "/" + asked.kind->name;
        name += '-';
        name += std::to_string(shared->next - 1);
        write_whole(name, shared->file, shared->size);
        std::string what = WIFSIGNALED(status) ? "signal " : "exit ", said;
        what += std::to_string(WIFSIGNALED(status) ? WTERMSIG(status) : WEXITSTATUS(status));
        what += '\n';
        read_whole(log, &said);
        what += said;
        write_whole(name + ".txt", what.data(), std::min(what.size(), (size_t)65536));
    }
    size_t places = 0;
    for (uint8_t one : shared->seen)
        places += one != 0;
    printf("%s: files %u of them seeds %u left out %u taken %u kept %u places %zu ended early %u seconds %.1f\n", asked.kind->name, shared->next - asked.first,
           seeds, left_out, shared->taken, shared->kept - seeds, places, ended_early, now() - start);
    // What the check begins with are good files: all of them have to be taken
    bool all_taken = true;
    for (uint32_t seed = 0; seed < seeds && seed < shared->next; seed++)
        if (!shared->is_seed_taken[seed] && names[seed].find("/kept-") == std::string::npos) {
            all_taken = false;
            std::string what;
            read_whole(asked.directory + "/refused-" + std::to_string(seed), &what);
            what.resize(std::min(what.find('\n'), what.size()));
            printf("%s: a good file isn't taken: %s: %s\n", asked.kind->name, names[seed].c_str(), what.c_str());
        }
    return ended_early || !all_taken ? 1 : 0;
}

bool read_arguments(int count, char **arguments)
{
    if (count < 3)
        return false;
    for (const Kind *kind = kinds; kind->name; kind++)
        if (!strcmp(kind->name, arguments[1]))
            asked.kind = kind;
    asked.directory = arguments[2];
    for (int i = 3; i + 1 < count; i += 2) {
        std::string name = arguments[i], value = arguments[i + 1];
        if (name == "--seeds")
            asked.seeds = value;
        else if (name == "--keep")
            asked.keep = value;
        else if (name == "--one")
            asked.one = value;
        else if (name == "--install")
            asked.install = value;
        else if (name == "--parameters")
            read_whole(value, &parameters);
        else if (name == "--first")
            asked.first = (uint32_t)strtoul(value.c_str(), nullptr, 10);
        else if (name == "--runs")
            asked.runs = (uint32_t)strtoul(value.c_str(), nullptr, 10);
        else if (name == "--seconds")
            asked.seconds = strtod(value.c_str(), nullptr);
        else
            return false;
    }
    return asked.kind != nullptr && count % 2;
}

}

std::string deflated(const std::string &plain)
{
    uLongf size = compressBound((uLong)plain.size());
    std::string made(size, 0);
    compress2((Bytef *)&made[0], &size, (const Bytef *)plain.data(), (uLong)plain.size(), 6);
    made.resize(size);
    return made;
}

uint32_t sum_of(const std::string &data)
{
    return (uint32_t)crc32(0, (const Bytef *)data.data(), (uInt)data.size());
}

// (what the game does as it ends isn't wanted: here it hasn't begun)
[[noreturn]] static void end(int code)
{
    fflush(stdout);
    fflush(stderr);
    _exit(code);
}

// gcc calls it in every block of the code
extern "C" UNSEEN void __sanitizer_cov_trace_pc()
{
    if (!counts)
        return;
    uintptr_t here = (uintptr_t)__builtin_return_address(0);
    here = (here ^ here >> 16) * 0x9e3779b1u;
    uint8_t *place = &passed[(here ^ before) >> 8 & (PLACES - 1)];
    if (*place != 0xff)
        ++*place;
    before = here >> 1;
}

// With the game its own start comes first, up to where the game would begin
extern "C" void moon_harness_start()
{
    moon_go_on = true;
    end(read_all());
}

extern "C" int __real_main(int count, char **arguments);

extern "C" int __wrap_main(int count, char **arguments)
{
    if (!read_arguments(count, arguments)) {
        fprintf(stderr, "usage: readers KIND DIRECTORY --seeds DIR ...: tools/files_check.py runs it\n");
        return 2;
    }
    user_directory = asked.directory + "/user";
    has_game = !asked.install.empty();
    if (has_game) {
        setenv("MOON_USER", user_directory.c_str(), 1);
        std::string program = arguments[0], option = "--install", install = asked.install;
        char *game[] = {&program[0], &option[0], &install[0], nullptr};
        return __real_main(3, game);
    }
    std::string install = asked.directory + "/install";
    mkdir(install.c_str(), 0777);
    if (!platform::files_start(install, user_directory)) {
        fprintf(stderr, "readers: can't use %s\n", asked.directory.c_str());
        return 2;
    }
    moon_go_on = true;
    moon_start_fpu();
    moon_run_starts();
    set_texts();
    end(read_all());
}
