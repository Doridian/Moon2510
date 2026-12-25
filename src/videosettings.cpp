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

struct Type_00a3e46c {
    unsigned : 2;
    unsigned shown : 1;                 // the place in a video is shown
};

extern "C" int DAT_00a3e218;
extern "C" Type_00a3e46c g_talk_options;
extern "C" void __stdcall FUN_00679440(int on);

extern "C" void FUN_006793b0()
{
    DAT_00a3e218 = Command().set_int_function("Video.ShowPos", FUN_00679440)
                         ->limits(0, 1)->add();
}

extern "C" void __stdcall FUN_00679440(int on)
{
    if (on)
        g_talk_options.shown = 1;
    else
        g_talk_options.shown = 0;
}

VARIABLE(LS_0068cde0, LSDAT_00a61048, "Video.ShowNewVideoInCampaign", g_campaign_films_shown)
VARIABLE(LS_0068ce70, LSDAT_00a61044, "Video.ShowNewVideoInSkirmish", g_skirmish_films_shown)
VARIABLE(LS_0068cf00, LSDAT_00a61040, "Video.ShowNewVideoInNetwork", g_network_films_shown)

extern "C" int DAT_00a3e620;            // the console has the network's
extern "C" int g_turn_flags;
extern "C" int DAT_00752e5c;
extern "C" int DAT_00752e60;
extern "C" int DAT_00752e64;
extern "C" int DAT_00752e68;
extern "C" int __stdcall FUN_0069f440(int on);

extern "C" void FUN_0067d160()
{
    DAT_00a3e620 = Command().add_int("Network.Sync", g_turn_flags)->FUN_006f1430(0x400)
                       ->add()
        && Command().add_int("Network.Up", DAT_00752e5c)->add()
        && Command().add_int("Network.Down", DAT_00752e60)->add()
        && Command().add_int("Network.Up1", DAT_00752e64)->add()
        && Command().add_int("Network.Down1", DAT_00752e68)->add()
        && Command().set_int_int_function("Network.Info", FUN_0069f440)->add();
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
