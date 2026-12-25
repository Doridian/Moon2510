// The console's variables over the videos and the network, and what plays a
// movie as it's made.
#include <windows.h>
#include "console.h"
#include "widgets.h"

// A setting between 0 and 1
#define VARIABLE(function, done, name, variable)                                \
    extern "C" int done;                                                        \
    extern "C" int variable;                                                    \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().add_int(name, variable)->limits(0, 1)->add();                      \
    }

struct TalkOptions {
    unsigned : 2;
    unsigned shown : 1;                 // the place in a video is shown
};

extern "C" int g_show_place_command_added;
extern "C" TalkOptions g_talk_options;
extern "C" void __stdcall show_film_place(int on);

extern "C" void add_show_place_command()
{
    g_show_place_command_added = Command().set_int_function("Video.ShowPos", show_film_place)
                         ->limits(0, 1)->add();
}

extern "C" void __stdcall show_film_place(int on)
{
    if (on)
        g_talk_options.shown = 1;
    else
        g_talk_options.shown = 0;
}

VARIABLE(add_campaign_films_setting, LSDAT_00a61048, "Video.ShowNewVideoInCampaign", g_campaign_films_shown)
VARIABLE(add_skirmish_films_setting, LSDAT_00a61044, "Video.ShowNewVideoInSkirmish", g_skirmish_films_shown)
VARIABLE(add_network_films_setting, LSDAT_00a61040, "Video.ShowNewVideoInNetwork", g_network_films_shown)

extern "C" int g_network_commands_added;  // the console has the network's
extern "C" int g_turn_flags;
extern "C" int g_network_up;
extern "C" int g_network_down;
extern "C" int g_network_up_1;
extern "C" int g_network_down_1;
extern "C" int __stdcall network_info_command(int on);

extern "C" void add_network_commands()
{
    g_network_commands_added = Command().add_int("Network.Sync", g_turn_flags)->set_bits(0x400)
                       ->add()
        && Command().add_int("Network.Up", g_network_up)->add()
        && Command().add_int("Network.Down", g_network_down)->add()
        && Command().add_int("Network.Up1", g_network_up_1)->add()
        && Command().add_int("Network.Down1", g_network_down_1)->add()
        && Command().set_int_int_function("Network.Info", network_info_command)->add();
}

MoviePlayer *MoviePlayer::construct()
{
    field_0 = 0;
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    field_10 = 0;
    return this;
}
