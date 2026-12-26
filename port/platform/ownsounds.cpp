#include "ownsounds.h"
#include <ctype.h>
#include <math.h>
#include <numeric>
#include <string.h>
#include "error.h"
#include "files.h"
#include "sound.h"

namespace platform {

const int DEEPEST = 8;                  // directories in directories: one that a link leads back into ends there
const int64_t LARGEST_FILE = 64 << 20;
const size_t MOST_KEPT = 96 << 20;      // bytes of samples: all effects at 48000 are some 50 MB

// --- a file -------------------------------------------------------------------------

static uint32_t number_at(const std::vector<uint8_t> &file, size_t at, int bytes)
{
    uint32_t value = 0;
    for (int i = bytes - 1; i >= 0; i--)
        value = value << 8 | file[at + (size_t)i];
    return value;
}

enum { PLAIN = 1, FLOATS = 3, EXTENSIBLE = 0xfffe };

static float sample_at(const std::vector<uint8_t> &file, size_t at, int coding, int bits)
{
    uint32_t value = number_at(file, at, bits / 8);
    if (coding == FLOATS) {
        float read;
        memcpy(&read, &value, sizeof read);
        return read;
    }
    if (bits == 8)                      // these are from 0 to 255
        return ((float)value - 128) / 128;
    return (float)((double)(int32_t)(value << (32 - bits)) / 2147483648.0);
}

bool read_wave(const std::vector<uint8_t> &file, Wave *wave, std::string *why)
{
    *why = "it's not a WAV file";
    if (file.size() < 12 || memcmp(file.data(), "RIFF", 4) || memcmp(&file[8], "WAVE", 4))
        return false;
    int coding = 0, channels = 0, bits = 0;
    int64_t rate = 0;
    for (size_t at = 12; at + 8 <= file.size();) {
        size_t size = number_at(file, at + 4, 4), rest = file.size() - at - 8;
        bool format = !memcmp(&file[at], "fmt ", 4), data = !memcmp(&file[at], "data", 4);
        at += 8;
        if (format && size >= 16 && rest >= size) {
            coding = (int)number_at(file, at, 2);
            channels = (int)number_at(file, at + 2, 2);
            rate = number_at(file, at + 4, 4);
            bits = (int)number_at(file, at + 14, 2);
            if (coding == EXTENSIBLE && size >= 40)
                coding = (int)number_at(file, at + 24, 2);
        } else if (data) {
            bool plain = coding == PLAIN && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
            if (!plain && !(coding == FLOATS && bits == 32)) {
                *why = "its samples are neither plain ones of 8, 16, 24 or 32 bits nor floats of 32";
                return false;
            }
            if (channels < 1 || channels > 2) {
                *why = "it has " + std::to_string(channels) + " channels, not one or two";
                return false;
            }
            // (an odd rate would need a weight for each of thousands of places, rates.h)
            if (rate < 8000 || rate > 192000 || std::gcd(rate, (int64_t)OUTPUT_RATE) < 75) {
                *why = "it has " + std::to_string(rate) + " samples a second, which isn't a usual number";
                return false;
            }
            size_t step = (size_t)(channels * bits / 8), count = std::min(size, rest) / step;
            wave->rate = (int)rate;
            wave->samples.resize(count);
            for (size_t i = 0; i < count; i++) {
                float sample = 0;
                for (int c = 0; c < channels; c++)
                    sample += sample_at(file, at + i * step + (size_t)(c * bits / 8), coding, bits);
                if (!isfinite(sample)) {
                    *why = "it's damaged";
                    return false;
                }
                wave->samples[i] = sample / (float)channels;
            }
            *why = "it's empty";
            return count > 0;
        }
        if (size > rest)
            return false;
        at += size + (size & 1);
    }
    return false;
}

static bool wanted_at_all = true;

void use_own_sounds(bool wanted) { wanted_at_all = wanted; }

bool own_sounds_wanted() { return wanted_at_all; }

// --- those there are ---------------------------------------------------------------------

static std::string lower(std::string text)
{
    for (char &c : text)
        c = c == '/' ? '\\' : (char)tolower((unsigned char)c);
    return text;
}

static bool is_wave(const std::string &name)
{
    return name.size() > 4 && !name.compare(name.size() - 4, 4, ".wav");
}

void OwnSounds::look_in(const std::string &directory, const std::string &within, int deep)
{
    std::vector<FileInfo> entries;
    if (deep > DEEPEST || !list_directory(directory.c_str(), &entries))
        return;
    for (const FileInfo &entry : entries) {
        std::string name = within + lower(entry.name), path = directory + "\\" + entry.name;
        if (entry.directory)
            look_in(path, name + "\\", deep + 1);
        else if (is_wave(name))
            files.emplace(name.substr(0, name.size() - 4), Found{path, nullptr});
    }
}

OwnSounds::OwnSounds(const char *directory)
{
    look_in(directory, "", 0);
    files_found = (int)files.size();    // (each is found once more below, by its shorter name)
    std::vector<FileInfo> entries;
    list_directory(directory, &entries);
    for (const FileInfo &entry : entries)
        if (entry.directory)
            look_in(std::string(directory) + "\\" + entry.name, "", 1);

    for (auto &[name, file] : files) {
        add(name, "", &file, false);    // by its whole name, whatever that looks like
        std::string sound = name;
        size_t start = sound.rfind('\\') + 1, dot = sound.rfind('.');  // (npos + 1 is 0)
        bool further = dot != std::string::npos && dot > start && dot + 1 < sound.size()
                       && sound.find_first_not_of("0123456789", dot + 1) == std::string::npos;
        if (further)
            sound.resize(dot);
        std::string object;
        size_t at = sound.find('@', start);
        if (at != std::string::npos) {
            object = sound.substr(at + 1);
            sound.resize(at);
        }
        if (further || !object.empty())
            add(sound, object, &file, further);
    }
}

void OwnSounds::add(const std::string &sound, const std::string &object, Found *file, bool further)
{
    std::vector<Turns> &all = sounds[sound];
    auto place = all.begin();
    while (place != all.end() && place->object != object && place->object.size() >= object.size())
        ++place;
    if (place == all.end() || place->object != object)
        place = all.insert(place, Turns{object});
    if (further)
        place->further.push_back(file);
    else
        place->first = file;
}

static bool read_file(const std::string &path, std::vector<uint8_t> *data)
{
    File file;
    if (!file.open(path.c_str(), File::Read) || file.size() > LARGEST_FILE)
        return false;
    data->resize((size_t)file.size());
    return file.read(data->data(), (int64_t)data->size()) == (int64_t)data->size();
}

// By chance, but not the last one again
int OwnSounds::next_turn(const Turns &turns)
{
    uint32_t further = (uint32_t)turns.further.size();
    chance = chance * 1664525 + 1013904223;
    if (turns.last < 0)
        return (int)((chance >> 16) % (further + 1));
    int turn = (int)((chance >> 16) % further);
    return turn < turns.last ? turn : turn + 1;
}

std::shared_ptr<const Wave> OwnSounds::choose(const char *name, const char *object)
{
    if (files.empty())
        return nullptr;
    std::string key = lower(name);
    if (is_wave(key))
        key.resize(key.size() - 4);
    std::lock_guard<std::mutex> held(lock);
    auto there = sounds.find(key);
    if (there == sounds.end())
        return nullptr;
    std::string whose = lower(object);
    bool first_only = false;            // it's the first's turn, of those for these objects or for more
    for (Turns &turns : there->second) {
        if (whose.compare(0, turns.object.size(), turns.object))
            continue;
        while (!first_only && !turns.further.empty()) {
            int turn = next_turn(turns);
            if (turn > 0) {
                auto file = turns.further.begin() + (turn - 1);
                if (std::shared_ptr<const Wave> wave = wave_of(*file)) {
                    turns.last = turn;
                    return wave;
                }
                turns.further.erase(file);      // as if it weren't there
                if (turns.last > turn)
                    turns.last--;
            } else {
                turns.last = 0;
                first_only = true;
            }
        }
        if (turns.first)
            if (std::shared_ptr<const Wave> wave = wave_of(turns.first))
                return wave;
    }
    return nullptr;
}

// A file's samples, read if they aren't here; null if it can't be used. Under the lock
std::shared_ptr<const Wave> OwnSounds::wave_of(Found *file)
{
    Found &one = *file;
    if (one.wrong)
        return nullptr;
    if (one.wave)
        return one.wave;
    std::vector<uint8_t> data;
    std::string why = "it can't be read";
    auto wave = std::make_shared<Wave>();
    if (!read_file(one.path, &data) || !read_wave(data, wave.get(), &why)) {
        log_line("the sound %s isn't used: %s", one.path.c_str(), why.c_str());
        one.wrong = true;
        return nullptr;
    }
    kept += wave->samples.size() * sizeof(float);
    if (kept > MOST_KEPT) {             // those that aren't playing let go of
        kept = wave->samples.size() * sizeof(float);
        for (auto &other : files) {
            if (other.second.wave.use_count() == 1)
                other.second.wave = nullptr;
            else if (other.second.wave)
                kept += other.second.wave->samples.size() * sizeof(float);
        }
    }
    one.wave = wave;
    return wave;
}

}
