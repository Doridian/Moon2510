// The picture's options, in moon2510.ini and by name.
#include "options.h"
#include "../platform/settings.h"
#include <stdlib.h>
#include <string.h>
#include <string>
#include <windows.h>

namespace render {

using platform::Root;

static const char ANTI_ALIASING[] = "AntiAliasing";
static const char TEXTURE_FILTERING[] = "TextureFiltering";
static const char NO_OWN_PICTURES[] = "NoOwnPictures";
static const char TEXTURE_DETAIL[] = "TextureDetail";      // 1: full
static const char NO_UNDERGROUND[] = "NoUnderground";
static const char NO_BETTER_WATER[] = "NoBetterWater";

static std::string key()
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    return std::string(root) + "\\Moon2510";
}

static bool is_anti_aliasing(int samples) { return samples == 0 || samples == 2 || samples == 4 || samples == 8; }
static bool is_filtering(int most) { return most == 0 || most == 2 || most == 4 || most == 8 || most == 16; }

static int number(const char *name)
{
    platform::Setting value;
    return platform::read_setting(Root::Player, key().c_str(), name, &value) && !value.is_text ? (int)value.number : 0;
}

Options read_options()
{
    Options read = {number(ANTI_ALIASING), number(TEXTURE_FILTERING), !number(NO_OWN_PICTURES),
                    number(TEXTURE_DETAIL) == 1, !number(NO_UNDERGROUND), !number(NO_BETTER_WATER)};
    if (!is_anti_aliasing(read.anti_aliasing))
        read.anti_aliasing = 0;
    if (!is_filtering(read.texture_filtering))
        read.texture_filtering = 0;
    return read;
}

void write_options(const Options &now, const Options &before)
{
    auto write = [](const char *name, int number) {
        platform::write_number(Root::Player, key().c_str(), name, (uint32_t)number);
    };
    if (now.anti_aliasing != before.anti_aliasing)
        write(ANTI_ALIASING, now.anti_aliasing);
    if (now.texture_filtering != before.texture_filtering)
        write(TEXTURE_FILTERING, now.texture_filtering);
    if (now.own_pictures != before.own_pictures)
        write(NO_OWN_PICTURES, !now.own_pictures);
    if (now.full_textures != before.full_textures)
        write(TEXTURE_DETAIL, now.full_textures);
    if (now.shows_underground != before.shows_underground)
        write(NO_UNDERGROUND, !now.shows_underground);
    if (now.better_water != before.better_water)
        write(NO_BETTER_WATER, !now.better_water);
}

bool set_option(Options *options, const char *name, const char *value)
{
    int number = atoi(value);
    if (!strcmp(name, "anti-aliasing") && (!strcmp(value, "off") || (number && is_anti_aliasing(number))))
        options->anti_aliasing = number;
    else if (!strcmp(name, "texture-filtering")
             && (!strcmp(value, "standard") || (number && is_filtering(number))))
        options->texture_filtering = number;
    else if (!strcmp(name, "own-pictures") && (!strcmp(value, "on") || !strcmp(value, "off")))
        options->own_pictures = !strcmp(value, "on");
    else if (!strcmp(name, "texture-detail") && (!strcmp(value, "standard") || !strcmp(value, "full")))
        options->full_textures = !strcmp(value, "full");
    else if (!strcmp(name, "show-underground") && (!strcmp(value, "on") || !strcmp(value, "off")))
        options->shows_underground = !strcmp(value, "on");
    else if (!strcmp(name, "better-water") && (!strcmp(value, "on") || !strcmp(value, "off")))
        options->better_water = !strcmp(value, "on");
    else
        return false;
    return true;
}

}
