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

static std::string key()
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    return std::string(root) + "\\Moon2510";
}

static int number(const char *name)
{
    platform::Setting value;
    return platform::read_setting(Root::Player, key().c_str(), name, &value) && !value.is_text ? (int)value.number : 0;
}

Options read_options()
{
    return {number(ANTI_ALIASING), number(TEXTURE_FILTERING), !number(NO_OWN_PICTURES), number(TEXTURE_DETAIL) != 0};
}

void write_options(const Options &options)
{
    platform::write_number(Root::Player, key().c_str(), ANTI_ALIASING, (uint32_t)options.anti_aliasing);
    platform::write_number(Root::Player, key().c_str(), TEXTURE_FILTERING, (uint32_t)options.texture_filtering);
    platform::write_number(Root::Player, key().c_str(), NO_OWN_PICTURES, !options.own_pictures);
    platform::write_number(Root::Player, key().c_str(), TEXTURE_DETAIL, options.full_textures);
}

bool set_option(Options *options, const char *name, const char *value)
{
    int number = atoi(value);
    if (!strcmp(name, "anti-aliasing") && (!strcmp(value, "off") || number == 4 || number == 8))
        options->anti_aliasing = number;
    else if (!strcmp(name, "texture-filtering")
             && (!strcmp(value, "standard") || number == 2 || number == 4 || number == 8 || number == 16))
        options->texture_filtering = number;
    else if (!strcmp(name, "own-pictures") && (!strcmp(value, "on") || !strcmp(value, "off")))
        options->own_pictures = !strcmp(value, "on");
    else if (!strcmp(name, "texture-detail") && (!strcmp(value, "standard") || !strcmp(value, "full")))
        options->full_textures = !strcmp(value, "full");
    else
        return false;
    return true;
}

}
