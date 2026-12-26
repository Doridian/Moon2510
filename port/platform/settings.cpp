#include "settings.h"
#include "system.h"
#include <mutex>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

namespace platform {

namespace {

struct Line {
    std::string name;                   // empty: a line kept as it is, in value.text
    Setting value;
};

struct Section {
    std::string key;                    // empty for the lines before the first
    std::vector<Line> lines;
};

struct Settings {
    std::vector<Section> sections;
};

std::mutex lock;
Settings roots[2];
std::string player_file;

Settings &of(Root root) { return roots[root == Root::Machine]; }

bool same(const std::string &a, const char *b) { return !strcasecmp(a.c_str(), b); }

// A key without separators at its ends, "/" as "\"
std::string plain(const char *key)
{
    std::string made;
    for (; key && *key; key++) {
        char c = *key == '/' ? '\\' : *key;
        if (c != '\\' || (!made.empty() && made.back() != '\\'))
            made += c;
    }
    if (!made.empty() && made.back() == '\\')
        made.pop_back();
    return made;
}

Section *find_section(Settings &settings, const std::string &key)
{
    for (Section &section : settings.sections)
        if (same(section.key, key.c_str()))
            return &section;
    return nullptr;
}

Line *find_line(Section *section, const char *name)
{
    if (section)
        for (Line &line : section->lines)
            if (!line.name.empty() && same(line.name, name))
                return &line;
    return nullptr;
}

std::string trimmed(const std::string &text)
{
    size_t from = text.find_first_not_of(" \t\r");
    return from == std::string::npos ? std::string()
                                     : text.substr(from, text.find_last_not_of(" \t\r") - from + 1);
}

// A line of the file: a setting, or one that's kept as it is (a comment, an
// empty one, one that isn't understood)
Line line_of(const std::string &text)
{
    Line kept;
    kept.value = Setting{true, 0, text};
    std::string bare = trimmed(text);
    size_t equals = bare.find('=');
    if (bare.empty() || bare[0] == ';' || bare[0] == '#' || equals == std::string::npos)
        return kept;
    std::string name = trimmed(bare.substr(0, equals));
    std::string value = trimmed(bare.substr(equals + 1));
    if (name.empty())
        return kept;
    Line line;
    if (value.size() >= 2 && value[0] == '"' && value.back() == '"') {
        line.value = Setting{true, 0, value.substr(1, value.size() - 2)};
    } else {
        char *end;
        unsigned long long number = strtoull(value.c_str(), &end, 0);
        if (value.empty() || value[0] == '-' || *end || number > 0xffffffff)
            return kept;
        line.value = Setting{false, (uint32_t)number, std::string()};
    }
    line.name = name;
    return line;
}

// The player's settings into their file
bool write_file()
{
    if (player_file.empty())
        return true;
    std::string text;
    for (const Section &section : of(Root::Player).sections) {
        if (!section.key.empty())
            text += "[" + section.key + "]\n";
        for (const Line &line : section.lines) {
            if (line.name.empty())
                text += line.value.text;
            else if (line.value.is_text)
                text += line.name + "=\"" + line.value.text + "\"";
            else
                text += line.name + "=" + std::to_string(line.value.number);
            text += "\n";
        }
    }
    // Whole or not at all: beside it, then in its place
    std::string beside = player_file + ".new";
    FILE *file = os::open_stream(beside, "wb");
    if (!file)
        return false;
    bool good = fwrite(text.data(), 1, text.size(), file) == text.size();
    good = !fflush(file) && os::flush_file(fileno(file)) == os::Flushed::Done && good;
    good = !fclose(file) && good;
    if (!good || !os::replace_file(beside, player_file)) {
        os::remove_file(beside);
        return false;
    }
    return true;
}

bool is_free_of(const char *refused, const std::string &text)
{
    return text.find_first_of(refused) == std::string::npos && text.find('\0') == std::string::npos;
}

bool good_key(const std::string &key) { return !key.empty() && is_free_of("\r\n]", key) && trimmed(key) == key; }

Section *section_for(Settings &settings, const std::string &key)
{
    Section *section = find_section(settings, key);
    if (!section) {
        settings.sections.push_back(Section{key, {}});
        section = &settings.sections.back();
    }
    return section;
}

// The file's text into sections, in its order
void read_sections(Settings &settings, const std::string &text)
{
    std::string key;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos)
            end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::string bare = trimmed(line);
        std::string section;
        if (bare.size() > 2 && bare[0] == '[' && bare.back() == ']')
            section = plain(trimmed(bare.substr(1, bare.size() - 2)).c_str());
        if (!section.empty()) {
            key = section;
            section_for(settings, key);
        } else {
            section_for(settings, key)->lines.push_back(line_of(line));
        }
    }
}

}

bool settings_start(const std::string &file)
{
    std::lock_guard<std::mutex> held(lock);
    Settings &player = of(Root::Player);
    player.sections.assign(1, Section());
    player_file = file;
    FILE *open = os::open_stream(file, "rb");
    if (!open)
        return !os::exists(file);
    std::string text;
    char block[4096];
    size_t got;
    while ((got = fread(block, 1, sizeof block, open)) > 0)
        text.append(block, got);
    bool good = !ferror(open);
    fclose(open);
    read_sections(player, text);
    return good;
}

bool read_setting(Root root, const char *key, const char *name, Setting *value)
{
    std::lock_guard<std::mutex> held(lock);
    Line *line = find_line(find_section(of(root), plain(key)), name);
    if (!line)
        return false;
    *value = line->value;
    return true;
}

bool write_setting(Root root, const char *key, const char *name, const Setting &value)
{
    std::string path = plain(key);
    std::string called = trimmed(name);
    if (!good_key(path) || called.empty() || called != name || !is_free_of("\r\n=", called)
        || strchr(";#[", called[0]) || (value.is_text && !is_free_of("\r\n", value.text)))
        return false;
    std::lock_guard<std::mutex> held(lock);
    Section *section = section_for(of(root), path);
    Line *line = find_line(section, name);
    if (line && line->value.is_text == value.is_text && line->value.text == value.text
        && line->value.number == value.number)
        return true;
    if (line) {
        line->value = value;
    } else {
        // before the empty lines at its end
        size_t at = section->lines.size();
        while (at && section->lines[at - 1].name.empty()
               && trimmed(section->lines[at - 1].value.text).empty())
            at--;
        section->lines.insert(section->lines.begin() + at, Line{called, value});
    }
    return root == Root::Machine || write_file();
}

bool write_number(Root root, const char *key, const char *name, uint32_t number)
{
    return write_setting(root, key, name, Setting{false, number, std::string()});
}

bool write_text(Root root, const char *key, const char *name, const std::string &text)
{
    return write_setting(root, key, name, Setting{true, 0, text});
}

// What of a key is below another: 0 if it isn't
static const char *below(const std::string &key, const std::string &above)
{
    if (above.empty())
        return key.empty() ? nullptr : key.c_str();
    if (key.size() <= above.size() || key[above.size()] != '\\'
        || strncasecmp(key.c_str(), above.c_str(), above.size()))
        return nullptr;
    return key.c_str() + above.size() + 1;
}

bool has_key(Root root, const char *key)
{
    std::string path = plain(key);
    if (path.empty())
        return true;
    std::lock_guard<std::mutex> held(lock);
    for (const Section &section : of(root).sections)
        if (same(section.key, path.c_str()) || below(section.key, path))
            return true;
    return false;
}

bool make_key(Root root, const char *key)
{
    std::string path = plain(key);
    if (path.empty() || has_key(root, key))
        return true;
    if (!good_key(path))
        return false;
    std::lock_guard<std::mutex> held(lock);
    section_for(of(root), path);
    return root == Root::Machine || write_file();
}

std::vector<std::string> setting_names(Root root, const char *key)
{
    std::lock_guard<std::mutex> held(lock);
    std::vector<std::string> names;
    if (Section *section = find_section(of(root), plain(key)))
        for (const Line &line : section->lines)
            if (!line.name.empty())
                names.push_back(line.name);
    return names;
}

std::vector<std::string> keys_below(Root root, const char *key)
{
    std::string path = plain(key);
    std::lock_guard<std::mutex> held(lock);
    std::vector<std::string> names;
    for (const Section &section : of(root).sections)
        if (const char *rest = below(section.key, path)) {
            std::string name(rest, strcspn(rest, "\\"));
            bool there = false;
            for (const std::string &other : names)
                there = there || same(other, name.c_str());
            if (!there)
                names.push_back(name);
        }
    return names;
}

}
