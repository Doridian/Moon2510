// The pictures in place of the game's, found by their textures' names as those
// are read, and read themselves as they're uploaded.
#include "larger.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <ctype.h>
#include <deque>
#include <map>
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>
#include "options.h"
#include "../platform/error.h"
#include "../platform/files.h"
#include "../platform/png.h"
#include "../platform/system.h"
#include "../../src/renderer.h"

// The test program has it: there every picture is waited for, so that the same is drawn each time
extern "C" __attribute__((weak)) void moon_harness_start();

namespace render {

static const char DIRECTORY[] = "U:\\Pictures";       // the player's own, and those that come with the port
static const char OF_THE_PORT[] = "P:\\pictures";
static const char OF_MODELS[] = "P:\\models";       // those of the port's models (../runtime/models.h)
const int DEEPEST = 8;                  // directories in directories: one that a link leads back into ends there
const int64_t LARGEST_FILE = 64 << 20;

struct Found {
    std::string path;                   // the file
    uint64_t sum;                       // of the original's pixels as they were read
    bool wrong;                         // it can't be used, and the log has it
    int across, down;                   // so many of the image are in it
    bool beside;                        // it's unpacked beside the game
    struct Work *work;                  // it's being unpacked, or is and waits to be taken; or 0
};

// A picture unpacked beside the game, which takes longer than a frame has. One at a time per thread
struct Work {
    std::string path;
    int image_width, image_height, image_levels, across, down;
    Larger larger;
    std::string why;                    // it can't be used; empty: it can
    bool done;
};
static const int WORKERS = 3;
static const char IN_THE_WORLD[] = "textures\\";    // the interface's pictures are waited for: they'd be seen to change
// (never taken apart: a worker may still be at it as the program ends)
static std::deque<Work *> &waiting = *new std::deque<Work *>;
static std::mutex &work_lock = *new std::mutex;
static std::condition_variable &has_work = *new std::condition_variable;
static std::condition_variable &has_finished = *new std::condition_variable;
static int busy;                        // so many workers are at a picture
static std::atomic<int> &done_count = *new std::atomic<int>(0);     // how many wait to be taken

// (the ticks' thread reads textures too)
static std::mutex lock;
static bool looked;                     // whether there's anything at all is found once
static std::map<std::string, std::string> files;        // by "interface\dial32ucss_009"
static int wanted = -1;                 // whether they're to be used; -1: by the settings' file
static std::map<std::string, int> numbers;      // the same names' places in `found`, plus 1
static std::vector<Found> found;

static std::string lower(std::string text)
{
    for (char &c : text)
        c = c == '/' ? '\\' : (char)tolower((unsigned char)c);
    return text;
}

static void look_in(const std::string &directory, const std::string &within, int deep)
{
    std::vector<platform::FileInfo> entries;
    if (deep > DEEPEST || !platform::list_directory(directory.c_str(), &entries))
        return;
    for (const platform::FileInfo &entry : entries) {
        std::string name = within + lower(entry.name), path = directory + "\\" + entry.name;
        size_t ending = name.size() < 4 ? 0 : name.size() - 4;
        if (entry.directory)
            look_in(path, name + "\\", deep + 1);
        else if (!name.compare(ending, std::string::npos, ".png"))
            files.emplace(name.substr(0, ending), path);
    }
}

// The ones that lie there by the textures' paths, then each collection's, by
// name. A name that's taken stays
static void look(const char *directory)
{
    size_t before = files.size();
    look_in(directory, "", 0);
    size_t count = files.size() - before;       // (each is found once more below, by its shorter name)
    std::vector<platform::FileInfo> entries;
    platform::list_directory(directory, &entries);
    for (const platform::FileInfo &entry : entries)
        if (entry.directory)
            look_in(std::string(directory) + "\\" + entry.name, "", 1);
    if (count)
        platform::log_line("%d pictures to take the place of the game's, in %s", (int)count,
                           platform::native_path(directory).c_str());
}

static uint64_t sum_of(const TextureImage *image)
{
    uint64_t sum = 0xcbf29ce484222325;
    size_t count = (size_t)image->width * image->height;
    for (size_t i = 0; i < count; i++)
        sum = (sum ^ image->pixels[i]) * 0x100000001b3;
    return sum;
}

// The numbers after a name, as in "_32x4"; false: there are none, or the name goes on
static bool read_repeats(const char *text, int *across, int *down)
{
    int length = 0;
    return sscanf(text, "_%2dx%2d%n", across, down, &length) == 2 && !text[length] && *across > 0 && *down > 0;
}

static const std::string *file_for(const std::string &texture, int index, int count, int *across, int *down)
{
    char number[16];
    snprintf(number, sizeof number, "_%03d", index);
    auto file = files.find(texture + number);
    if (file == files.end() && count == 1)
        file = files.find(texture);
    *across = *down = 1;
    if (file != files.end())
        return &file->second;
    std::string start = texture + number + "_";
    for (file = files.lower_bound(start); file != files.end() && !file->first.compare(0, start.size(), start); ++file)
        if (read_repeats(file->first.c_str() + start.size() - 1, across, down))
            return &file->second;
    return nullptr;
}

static void note(TextureImage *image, const std::string &name, const std::string &path,
                 int across, int down)
{
    int &number = numbers[name];
    if (!number) {
        found.push_back({path, 0, false, across, down,
                         !moon_harness_start && !name.compare(0, sizeof IN_THE_WORLD - 1, IN_THE_WORLD), nullptr});
        number = (int)found.size();
    }
    found[number - 1].sum = sum_of(image);
    image->larger = number;
}

static bool cannot_use(Found *one, const char *why)
{
    platform::log_line("the picture %s isn't used: %s", one->path.c_str(), why);
    one->wrong = true;
    return false;
}

static bool read_file(const std::string &path, std::vector<uint8_t> *data)
{
    platform::File file;
    if (!file.open(path.c_str(), platform::File::Read) || file.size() > LARGEST_FILE)
        return false;
    data->resize((size_t)file.size());
    return file.read(data->data(), (int64_t)data->size()) == (int64_t)data->size();
}

void use_own_pictures(bool used)
{
    std::lock_guard<std::mutex> held(lock);
    wanted = used;
}

bool own_pictures_are_used()
{
    std::lock_guard<std::mutex> held(lock);
    return wanted < 0 ? read_options().own_pictures : wanted != 0;
}

Original taken_original;

void note_taken(const TextureImage *image)
{
    int across, down;
    moon_larger_repeats(image, &across, &down);
    taken_original = {0, 0, 1, 1};
    if (image->larger)
        taken_original = {image->width, image->height, (unsigned)across, (unsigned)down};
}

// The picture's file read, and its levels made
static void unpack(Work *work)
{
    std::vector<uint8_t> data;
    platform::Pixels picture;
    std::string why = "it can't be read";
    if (!read_file(work->path, &data) || !platform::read_png(data.data(), data.size(), &picture, &why)) {
        work->why = why.empty() ? "it can't be read" : why;
        return;
    }
    const int width = work->image_width * work->across, height = work->image_height * work->down;
    if ((int64_t)picture.width * height != (int64_t)picture.height * width) {
        work->why = "it's " + std::to_string(picture.width) + " by " + std::to_string(picture.height)
            + ", another shape than the original's " + std::to_string(width) + " by " + std::to_string(height);
        return;
    }
    work->larger = {picture.width, picture.height, 1, std::move(picture.pixels)};
    make_levels(&work->larger, width, work->image_levels);
}

static void work_on()
{
    for (;;) {
        Work *work;
        {
            std::unique_lock<std::mutex> held(work_lock);
            has_work.wait(held, [] { return !waiting.empty(); });
            work = waiting.front();
            waiting.pop_front();
            busy++;
        }
        unpack(work);
        std::lock_guard<std::mutex> held(work_lock);
        work->done = true;
        done_count++;
        busy--;
        has_finished.notify_all();
    }
}

// As the program ends, before what the workers use is taken apart: they get nothing more, and what they
// are at takes a moment
static void end_work()
{
    std::unique_lock<std::mutex> held(work_lock);
    waiting.clear();
    has_finished.wait_for(held, std::chrono::seconds(2), [] { return !busy; });
}

static void give_to_workers(Work *work)
{
    static int workers;
    if (!workers)
        atexit(end_work);
    if (workers < WORKERS) {
        workers++;
        std::thread([] { platform::os::run_watched(work_on); }).detach();
    }
    {
        std::lock_guard<std::mutex> held(work_lock);
        waiting.push_back(work);
    }
    has_work.notify_one();
}

static bool is_done(const Found &one)
{
    std::lock_guard<std::mutex> held(work_lock);
    return one.work && one.work->done;
}

bool read_larger(TextureImage *image, Larger *larger)
{
    std::lock_guard<std::mutex> held(lock);
    if (!image->larger)
        return false;
    Found *one = &found[image->larger - 1];
    if (one->wrong || one->sum != sum_of(image)) {
        image->larger = 0;
        return false;
    }
    if (!one->work) {
        one->work = new Work{one->path, (int)image->width, (int)image->height, (int)image->level_count,
                             one->across, one->down, {}, {}, false};
        if (one->beside) {
            give_to_workers(one->work);
            return false;
        }
        unpack(one->work);
    } else if (!is_done(*one)) {
        return false;                   // the original's till then
    } else {
        done_count--;
    }
    Work *work = one->work;
    one->work = nullptr;
    if (work->why.empty())
        *larger = std::move(work->larger);
    else
        cannot_use(one, work->why.c_str());
    delete work;
    if (one->wrong)
        image->larger = 0;
    return !one->wrong;
}

void find_part(float left, float right, float top, float bottom,
               float *u_left, float *u_right, float *v_top, float *v_bottom)
{
    if (!taken_original.width)
        return;
    mean_part(taken_original.width, left, right, u_left, u_right);
    mean_part(taken_original.height, top, bottom, v_top, v_bottom);
    *u_left /= (float)taken_original.across;
    *u_right /= (float)taken_original.across;
    *v_top /= (float)taken_original.down;
    *v_bottom /= (float)taken_original.down;
}

}

extern "C" void moon_larger_repeats(const TextureImage *image, int *across, int *down)
{
    using namespace render;
    *across = *down = 1;
    if (!image->larger)
        return;
    std::lock_guard<std::mutex> held(lock);
    *across = found[image->larger - 1].across;
    *down = found[image->larger - 1].down;
}

extern "C" int moon_larger_has_come(const TextureImage *image)
{
    using namespace render;
    if (!done_count || !image->larger)
        return 0;
    std::lock_guard<std::mutex> held(lock);
    return is_done(found[image->larger - 1]);
}

extern "C" void moon_find_larger(TextureImageArray *images, const char *name)
{
    using namespace render;
    std::lock_guard<std::mutex> held(lock);
    if (!looked) {
        looked = true;
        if (wanted < 0 ? read_options().own_pictures : wanted != 0) {
            look(DIRECTORY);
            look(OF_THE_PORT);
            look(OF_MODELS);
        }
    }
    if (files.empty())
        return;
    std::string texture = lower(name);
    size_t dot = texture.rfind('.');
    if (dot != std::string::npos)
        texture.resize(dot);
    for (int i = 0; i < images->count; i++) {
        TextureImage *image = &images->elements[i];
        image->larger = 0;
        int across, down;
        const std::string *path = file_for(texture, i, images->count, &across, &down);
        if (path && image->pixels && image->file_format != 8)
            note(image, texture + "_" + std::to_string(i), *path, across, down);
    }
}
