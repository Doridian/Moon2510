// Which models of the port's own there are (models.h)
#include "models.h"
#include <ctype.h>
#include <map>
#include <string.h>
#include <string>
#include <vector>
#include <windows.h>
#include "../platform/error.h"
#include "../platform/files.h"
#include "../render/larger.h"
#include "../../src/names.h"
#include "../../src/index.h"

static const char DIRECTORY[] = "P:\\models";

static std::string lower(std::string text)
{
    for (char &c : text)
        c = (char)tolower((unsigned char)c);
    return text;
}

// The files by the game's names for them, in small letters
static std::map<std::string, std::string> look()
{
    std::map<std::string, std::string> files;
    if (!render::own_pictures_are_used())
        return files;
    for (const char *kind : {"\\meshes", "\\textures"}) {
        std::vector<platform::FileInfo> entries;
        platform::list_directory((std::string(DIRECTORY) + kind).c_str(), &entries);
        for (const platform::FileInfo &entry : entries) {
            std::string name = lower(entry.name), ending = name.size() < 4 ? "" : name.substr(name.size() - 4);
            if (!entry.directory && (ending == ".msh" || ending == ".tex"))
                files.emplace(kind + 1 + ("\\" + name), std::string(DIRECTORY) + kind + "\\" + entry.name);
        }
    }
    if (!files.empty())
        platform::log_line("%d models and textures to take the place of the game's, in %s", (int)files.size(),
                           platform::native_path(DIRECTORY).c_str());
    return files;
}

const char *moon_model_file(const char *name)
{
    // (once: the ticks' thread reads meshes too)
    static const std::map<std::string, std::string> files = look();
    if (files.empty() || !name)
        return nullptr;
    auto file = files.find(lower(name));
    if (file == files.end())
        return nullptr;
    // Mods and CustomWDFiles are in the player's directory, the game's own files aren't
    IndexRecord entry;
    entry.init();
    const char *found = g_index.find_file(name, &entry);
    bool players = found && !strncasecmp(found, "U:", 2);
    entry.release();
    return players ? nullptr : file->second.c_str();
}
