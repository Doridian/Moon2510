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
        done = Command().FUN_006f0090(name, variable)->FUN_006f1410(0, 1)->FUN_006f1480();  \
    }

struct Type_00a3e46c {
    unsigned : 2;
    unsigned shown : 1;                 // the place in a video is shown
};

extern "C" int DAT_00a3e218;
extern "C" Type_00a3e46c DAT_00a3e46c;
extern "C" void __stdcall FUN_00679440(int on);

extern "C" void FUN_006793b0()
{
    DAT_00a3e218 = Command().FUN_006f07c0("Video.ShowPos", FUN_00679440)
                         ->FUN_006f1410(0, 1)->FUN_006f1480();
}

extern "C" void __stdcall FUN_00679440(int on)
{
    if (on)
        DAT_00a3e46c.shown = 1;
    else
        DAT_00a3e46c.shown = 0;
}

VARIABLE(LS_0068cde0, LSDAT_00a61048, "Video.ShowNewVideoInCampaign", LSDAT_007719c8)
VARIABLE(LS_0068ce70, LSDAT_00a61044, "Video.ShowNewVideoInSkirmish", LSDAT_007719cc)
VARIABLE(LS_0068cf00, LSDAT_00a61040, "Video.ShowNewVideoInNetwork", LSDAT_00a614a4)

extern "C" int DAT_00a3e620;            // the console has the network's
extern "C" int DAT_00a3ea10;
extern "C" int DAT_00752e5c;
extern "C" int DAT_00752e60;
extern "C" int DAT_00752e64;
extern "C" int DAT_00752e68;
extern "C" int __stdcall FUN_0069f440(int on);

extern "C" void FUN_0067d160()
{
    DAT_00a3e620 = Command().FUN_006f0090("Network.Sync", DAT_00a3ea10)->FUN_006f1430(0x400)
                       ->FUN_006f1480()
        && Command().FUN_006f0090("Network.Up", DAT_00752e5c)->FUN_006f1480()
        && Command().FUN_006f0090("Network.Down", DAT_00752e60)->FUN_006f1480()
        && Command().FUN_006f0090("Network.Up1", DAT_00752e64)->FUN_006f1480()
        && Command().FUN_006f0090("Network.Down1", DAT_00752e68)->FUN_006f1480()
        && Command().FUN_006f0ec0("Network.Info", FUN_0069f440)->FUN_006f1480();
}

Type_00677620 *Type_00677620::FUN_00677620()
{
    field_0 = 0;
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    field_10 = 0;
    return this;
}
