// The player's mods (mods.h)
#include <algorithm>
#include <map>
#include <string.h>
#include <strings.h>
#include "../platform/error.h"
#include "../platform/files.h"
#include "../platform/settings.h"
#include "../platform/windows_objects.h"
#include "mods.h"
#include <windows.h>
#include "runtime.h"
#include "../../src/index.h"
#undef min
#undef max

namespace {

const char DIRECTORY[] = "U:\\mods", ORIGINALS[] = "CustomWDFiles";
const char SETTINGS[] = "\\Moon2510", CHOSEN[] = "Mods";
const char BETWEEN = '/';                       // the names in the setting: no file's name has one
// Above a date (FILETIME, 100 ns since 1601; until 2057) a stamp has the mod's place among those
// that are on, from 1: so all of a mod's files are newer than the last one's, and among
// themselves their dates count as they do for the game's
const int DATE_BITS = 57, MODS_MOST = 63;
const char MARK[] = "\nMoon2510 mods\n";        // in a saved game, after its end
const size_t NOTE_MOST = 0x10000;
const size_t PATH_MOST = 240;                   // the index has places of 260 for them

uint64_t g_mods_place;                  // while a mod's files are put into the index: its place, else 0
std::vector<std::string> g_in_use;      // the mods the game was started with, in their order

std::string settings_key()
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    return std::string(root) + SETTINGS;
}

std::vector<std::string> chosen()
{
    std::vector<std::string> names;
    platform::Setting value;
    if (!platform::read_setting(platform::Root::Player, settings_key().c_str(), CHOSEN, &value) || !value.is_text)
        return names;
    for (size_t at = 0; at < value.text.size();) {
        size_t end = std::min(value.text.find(BETWEEN, at), value.text.size());
        if (end > at)
            names.push_back(value.text.substr(at, end - at));
        at = end + 1;
    }
    return names;
}

bool ends_in(const std::string &name, const char *ending)
{
    size_t length = strlen(ending);
    return name.size() > length && !strcasecmp(name.c_str() + name.size() - length, ending);
}

std::string lower(std::string name)
{
    for (char &c : name)
        c = (char)tolower((unsigned char)c);
    return name;
}

// A file of a folder that the game has a use for. Programs, their settings and read-me
// files that a mod came with aren't
bool is_games_file(const std::string &name)
{
    static const char *const endings[] = {
        ".wd", ".eco", ".ecomp", ".par", ".tex", ".msh", ".mis", ".lnd", ".atd", ".dat", ".lan", ".wpk", ".wav", ".mp2",
        ".mp3", ".wd1", ".fnt", ".int", ".tga", ".png", ".bmp"
    };
    for (const char *ending : endings)
        if (ends_in(name, ending))
            return true;
    return false;
}

unsigned kind_of(const std::string &name)
{
    static const struct { const char *ending; unsigned kind; } kinds[] = {
        {".eco", MOD_SCRIPTS}, {".ecomp", MOD_SCRIPTS}, {".par", MOD_UNITS}, {".msh", MOD_MODELS},
        {".mis", MOD_MAPS}, {".lnd", MOD_MAPS}, {".atd", MOD_MAPS}, {".dat", MOD_MAPS}, {".tex", MOD_PICTURES},
        {".tga", MOD_PICTURES}, {".png", MOD_PICTURES}, {".bmp", MOD_PICTURES}, {".int", MOD_PICTURES},
        {".wpk", MOD_SOUNDS}, {".wav", MOD_SOUNDS}, {".mp2", MOD_SOUNDS}, {".mp3", MOD_SOUNDS}, {".lan", MOD_TEXTS},
    };
    for (const auto &one : kinds)
        if (ends_in(name, one.ending))
            return one.kind;
    return 0;
}

struct OneFile {
    std::string directory, name;        // as NameIndex::add_file takes them: the name with what's below the directory
    platform::FileInfo info;
};

// A mod's files that the game has a use for, by name. A folder in it that has a data directory
// of the game's (an archive unpacked into one of its own) is not looked for: names count from the mod's folder.
// An empty file is none, but for an archive (fault_of). Folders that are too deep aren't gone into, but listed
void list_files(const std::string &directory, const std::string &below, std::vector<OneFile> *files)
{
    std::vector<platform::FileInfo> entries;
    if (!platform::list_directory((directory + "\\" + below).c_str(), &entries))
        return;
    for (const platform::FileInfo &entry : entries)
        if (entry.directory) {
            if (entry.name == "." || entry.name == "..")
                continue;
            if (moon_name_fault(below + entry.name))
                files->push_back({directory, below + entry.name, entry});
            else
                list_files(directory, below + entry.name + "\\", files);
        } else if (is_games_file(entry.name) && (entry.size || ends_in(entry.name, ".wd")))
            files->push_back({directory, below + entry.name, entry});
}

const char *fault_of(const OneFile &file)
{
    const char *fault = moon_name_fault(file.name);
    std::string path = file.directory + "\\" + file.name;
    if (!fault && path.size() > PATH_MOST)
        fault = "its name is too long";
    return fault ? fault : moon_file_fault(path.c_str(), ends_in(file.name, ".wd"));
}

std::vector<OneFile> files_of(const std::string &mod)
{
    std::vector<OneFile> files;
    platform::FileInfo info;
    std::string path = std::string(DIRECTORY) + "\\" + mod;
    // (a name in the setting is a player's text: no way out of the directory)
    if (mod.find_first_of("\\/:") != std::string::npos || mod == "." || mod == ".."
        || !platform::file_info(path.c_str(), &info))
        return files;
    if (info.directory)
        list_files(path, "", &files);
    else if (ends_in(mod, ".wd"))
        files.push_back({DIRECTORY, mod, info});
    return files;
}

// The names in an archive, as the game's own index reads them
std::vector<std::string> names_in(const OneFile &archive)
{
    std::vector<std::string> names;
    NameIndex index;
    index.names.construct();
    index.ids.construct();
    index.files.construct();
    index.searches.construct();
    index.data_directory.buffer = 0;
    index.data_directory.init();
    index.unused_numbers.construct();
    index.names.init_table(503);
    index.ids.init_table(199);
    index.add_file(archive.directory.c_str(), archive.name.c_str());
    NameEntry *position = index.names.count ? (NameEntry *)-1 : 0;
    while (position)
        names.push_back(index.names.next(&position)->name.buffer->text);
    index.destruct();
    return names;
}

std::string content_of(const std::string &path)
{
    std::string content;
    platform::File file;
    if (!file.open(path.c_str(), platform::File::Read))
        return content;
    content.resize((size_t)std::max<int64_t>(file.size(), 0));
    if (file.read(&content[0], (int64_t)content.size()) != (int64_t)content.size())
        content.clear();
    return content;
}

std::string sum_of(const std::string &bytes)
{
    char digits[41];
    moon_sha1(bytes.data(), bytes.size(), digits);
    return digits;
}

std::string sum_of(const std::vector<OneFile> &files)
{
    if (files.size() == 1 && files[0].name.find('\\') == std::string::npos)
        return sum_of(content_of(files[0].directory + "\\" + files[0].name));
    std::map<std::string, std::string> sums;
    for (const OneFile &file : files)
        sums[lower(file.name)] = sum_of(content_of(file.directory + "\\" + file.name));
    std::string all;
    for (const auto &one : sums)
        all += one.first + ' ' + one.second + '\n';
    return sum_of(all);
}

// What a mod has, looked at once while it stays as it is
const Mod &look_at(const std::string &name, const std::vector<OneFile> &files)
{
    static std::map<std::string, std::pair<std::string, Mod>> known;
    std::string state;
    for (const OneFile &file : files)
        state += file.name + ' ' + std::to_string(file.info.size) + ' ' + std::to_string(file.info.written) + '\n';
    auto &kept = known[files.empty() ? name : files[0].directory + "\\" + name];
    if (!kept.first.empty() && kept.first == state)
        return kept.second;
    Mod mod = {name, false, false, 0, 0, 0, {}};
    if (moon_name_fault(name))
        mod.fault = "its name is too long or has characters that can't be used";
    for (const OneFile &file : files) {
        mod.size += file.info.size;
        if (!mod.fault)
            mod.fault = fault_of(file);
        if (mod.fault)
            continue;                   // (its archives aren't to be read)
        for (const std::string &one : ends_in(file.name, ".wd") ? names_in(file) : std::vector<std::string>(1, file.name)) {
            unsigned kind = kind_of(one);
            mod.files |= kind;
            if (kind == MOD_UNITS)
                mod.units.push_back(lower(one));
        }
    }
    kept = {state, mod};
    return kept.second;
}

// The archives that the original finds, too, in the player's directory
std::vector<OneFile> original_ones()
{
    std::vector<OneFile> files;
    list_files(std::string("U:\\") + ORIGINALS, "", &files);
    files.erase(std::remove_if(files.begin(), files.end(), [](const OneFile &file) { return !ends_in(file.name, ".wd"); }),
                files.end());
    return files;
}

typedef std::vector<std::pair<std::string, std::string>> Noted;        // names and sums

Noted read_noted(const std::string &text)
{
    Noted mods;
    for (size_t at = 0; at < text.size();) {
        size_t end = std::min(text.find('\n', at), text.size()), tab = text.find('\t', at);
        if (tab < end)
            mods.push_back({text.substr(at, tab - at), text.substr(tab + 1, end - tab - 1)});
        at = end + 1;
    }
    return mods;
}

// Where the game puts a file it writes by a name, or has one
std::string path_of(const char *file)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(file, &entry);
    std::string found = path ? path : std::string(g_data_directory.buffer->text) + file;
    entry.release();
    return found;
}

}

// --- the choice --------------------------------------------------------------------------

std::vector<Mod> moon_mods()
{
    std::vector<Mod> mods;
    std::vector<std::string> on = chosen();
    std::vector<platform::FileInfo> entries;
    platform::list_directory(DIRECTORY, &entries);
    for (const std::string &name : on)
        for (const platform::FileInfo &entry : entries)
            if (!strcasecmp(entry.name.c_str(), name.c_str())) {
                const Mod &mod = look_at(entry.name, files_of(entry.name));
                if (mod.fault)
                    continue;           // (among the others, below)
                mods.push_back(mod);
                mods.back().is_on = true;
            }
    for (const platform::FileInfo &entry : entries) {
        bool is_there = std::any_of(mods.begin(), mods.end(), [&](const Mod &mod) { return mod.name == entry.name; });
        if (is_there || entry.name == "." || entry.name == "..")
            continue;
        std::vector<OneFile> files = files_of(entry.name);
        if (!files.empty())
            mods.push_back(look_at(entry.name, files));
    }
    for (const OneFile &file : original_ones()) {
        mods.push_back(look_at(file.name, {file}));
        mods.back().is_fixed = true;
        mods.back().is_on = !mods.back().fault;
    }
    return mods;
}

bool moon_choose_mods(const std::vector<std::string> &on)
{
    std::string names;
    for (const std::string &name : on)
        names += (names.empty() ? "" : std::string(1, BETWEEN)) + name;
    return platform::write_text(platform::Root::Player, settings_key().c_str(), CHOSEN, names);
}

bool moon_mods_are_as_chosen()
{
    std::vector<std::string> now;
    for (const Mod &mod : moon_mods())
        if (mod.is_on && !mod.is_fixed)
            now.push_back(mod.name);
    return now == g_in_use;
}

std::string moon_mods_directory()
{
    platform::make_directory(DIRECTORY);
    return platform::native_path(DIRECTORY);
}

// --- the index -----------------------------------------------------------------------------

bool moon_is_left_out(const char *directory, const char *below, const char *name)
{
    if (strncasecmp(directory, "U:\\", 3))
        return false;                   // the game's own
    if (!directory[3] && !*below && !strcasecmp(name, DIRECTORY + 3))
        return true;
    std::string path = std::string(directory) + (ends_in(directory, "\\") ? "" : "\\") + below + name;
    platform::FileInfo info;
    const char *fault = path.size() > PATH_MOST ? "its name is too long" : 0;
    if (!fault && platform::file_info(path.c_str(), &info) && !info.directory)
        fault = moon_file_fault(path.c_str(), ends_in(name, ".wd"));
    if (fault)
        platform::log_line("%s can't be used: %s", platform::utf8_of_bytes(path.c_str()).c_str(), fault);
    return fault;
}

uint64_t moon_stamp(uint64_t stamp)
{
    if (!g_mods_place)
        return stamp;
    return g_mods_place << DATE_BITS | std::min(stamp, ((uint64_t)1 << DATE_BITS) - 1);
}

void moon_add_mods(NameIndex *index)
{
    g_in_use.clear();
    std::vector<Mod> mods = moon_mods();
    for (const Mod &mod : mods) {
        if (mod.fault)
            platform::log_line("the mod %s can't be used: %s", platform::utf8_of_bytes(mod.name.c_str()).c_str(), mod.fault);
        if (!mod.is_on)
            continue;
        platform::log_line("the mod %s is on%s", platform::utf8_of_bytes(mod.name.c_str()).c_str(),
                           mod.is_fixed ? ", in CustomWDFiles" : "");
        if (mod.is_fixed)
            continue;                   // (it's in the index already)
        if (g_in_use.size() == MODS_MOST) {
            platform::log_line("it isn't used: there are too many");
            break;
        }
        g_in_use.push_back(mod.name);
        g_mods_place = g_in_use.size();
        for (const OneFile &file : files_of(mod.name))
            index->add_file(file.directory.c_str(), file.name.c_str());
        g_mods_place = 0;
    }
    for (const std::string &name : chosen())
        if (std::none_of(mods.begin(), mods.end(), [&](const Mod &mod) { return !strcasecmp(mod.name.c_str(), name.c_str()); }))
            platform::log_line("the mod %s is on, but isn't there", platform::utf8_of_bytes(name.c_str()).c_str());
}

std::vector<std::string> moon_mod_directories()
{
    std::vector<std::string> directories;
    platform::FileInfo info;
    for (const std::string &name : g_in_use)
        if (platform::file_info((std::string(DIRECTORY) + "\\" + name).c_str(), &info) && info.directory)
            directories.push_back(std::string(DIRECTORY) + "\\" + name);
    return directories;
}

// --- which there are, for saved games and others ------------------------------------------------

const std::string &moon_mods_in_use()
{
    static std::string all;
    static bool is_known;
    if (is_known)
        return all;
    is_known = true;
    for (const OneFile &file : original_ones())
        if (!look_at(file.name, {file}).fault && look_at(file.name, {file}).files & MOD_CHANGES_GAME)
            all += file.name + '\t' + sum_of({file}) + '\n';
    for (const std::string &name : g_in_use) {
        std::vector<OneFile> files = files_of(name);
        if (look_at(name, files).files & MOD_CHANGES_GAME)
            all += name + '\t' + sum_of(files) + '\n';
    }
    return all;
}

std::string moon_names_of_mods(const std::string &mods)
{
    std::string names;
    for (const auto &mod : read_noted(mods))
        names += (names.empty() ? "" : ", ") + (ends_in(mod.first, ".wd") ? mod.first.substr(0, mod.first.size() - 3) : mod.first);
    return names;
}

// A saved game's own data say where they end, so what's after them is read by nobody else
void moon_note_mods(const char *name)
{
    const std::string &mods = moon_mods_in_use();
    platform::File file;
    if (mods.empty() || !file.open(path_of(name).c_str(), platform::File::Change))
        return;
    std::string note = MARK + mods;
    uint32_t size = (uint32_t)note.size();
    file.seek(0, SEEK_END);
    if (!file.write(note.data(), size) || !file.write(&size, sizeof size))
        platform::log_line("the mods couldn't be noted in %s", name);
}

ModsOfSave moon_mods_of_save(const char *name, std::string *said)
{
    std::string content;
    platform::File file;
    uint32_t size = 0;
    if (file.open(path_of(name).c_str(), platform::File::Read) && file.seek(-(int64_t)sizeof size, SEEK_END) > 0
        && file.read(&size, sizeof size) == sizeof size && size < NOTE_MOST
        && file.seek(-(int64_t)(sizeof size + size), SEEK_END) >= 0) {
        content.resize(size);
        if (file.read(&content[0], size) != size || content.compare(0, strlen(MARK), MARK))
            content.clear();
        content.erase(0, strlen(MARK));
    }
    const std::string &now = moon_mods_in_use();
    if (content == now)
        return MODS_SAME;
    Noted there = read_noted(now);
    std::string missing;
    for (const auto &mod : read_noted(content))
        if (std::none_of(there.begin(), there.end(),
                         [&](const std::pair<std::string, std::string> &one) { return !strcasecmp(one.first.c_str(), mod.first.c_str()); }))
            missing += mod.first + '\t' + mod.second + '\n';
    if (!missing.empty()) {
        *said = "This game was saved with: " + moon_names_of_mods(missing) + ". Turn "
            + (read_noted(missing).size() > 1 ? "them" : "it") + " on in Mods to load it.";
        return MODS_MISSING;
    }
    *said = content.empty() ? "This game was saved without mods. It may not work correctly now. Load it anyway?"
                            : "This game was saved with other mods or versions of them: " + moon_names_of_mods(content)
                                  + ". It may not work correctly now. Load it anyway?";
    return MODS_OTHER;
}
