// The options: what the game is set to taken into a block (0x404960), put
// into force (0x404db0), written with a player and read again, and the
// window that shows them, a page for each kind (0x405520). The page of keys
// is src/optionkeys.cpp's.
#include <windows.h>
#include "widgets.h"
#include "string.h"
#include "collection.h"
#include "index.h"
#include "landfile.h"
#include "stream.h"
#include "keys.h"
#include "array.h"
#include "mesh.h"
#include "terrain.h"
#include "renderer.h"
#include "globals.h"
#include "state.h"
#include "game.h"
#include "view.h"
#include "views.h"
#include "dialog.h"
#include "messages.h"
#include "pages.h"
#include "pagetools.h"
#include "interface.h"
#include "port.h"
#include "address.h"

// An array of strings again, with a vtable of its own
class Class_0072b680 : public Class_0072b690 {
public:
    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_006ffd10(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }
    Class_0072b680 *FUN_006fd800(unsigned flags);   // slot 3: the deleting destructor
    __forceinline void add(const Type_006fe590 &text)   // MFC's Add, of one given by value
    {
        Type_006fe590 given;
        given.copy(&text);
        int index = field_8;
        if (index >= field_8)
            FUN_004095a0(index + 1, -1, 1);
        field_4[index].ref(&given);
        given.release();
    }
};

Class_0072b680 *Class_0072b680::FUN_006fd800(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The slider between the saves of its own: a press on it tells the options'
// window where
class Class_0072b5c4 : public Class_0073b7fc {
public:
    __forceinline Class_0072b5c4() { construct(); }
    __forceinline void construct();
    Class_0072b5c4 *FUN_00408080(unsigned flags);   // slot 0: the deleting destructor
    int FUN_00404920(int x, int y, int keys);       // slot 21: a press

    static const Vftable vftable;
};

extern "C" void __stdcall FUN_00404960(Type_00759ea8 *options);
extern "C" void __stdcall FUN_00404db0(Type_00759ea8 *options);
extern "C" int __stdcall FUN_00405520(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" void __cdecl FUN_00407fa0(LSType_00715ff0 *out, const char *key, ...);
extern "C" void __stdcall FUN_00408150(Class_0073b1bc *page, Class_0072b680 *schemes);
extern "C" void __stdcall FUN_00408730(Class_0073b1bc *window, Type_00759ea8 *options);
extern "C" void __stdcall FUN_004088b0(Class_0073b1bc *window, Type_00759ea8 *options);
extern "C" void __stdcall FUN_00408ca0(Class_0073b1bc *window, Type_00759ea8 *options, int key);
extern "C" void __stdcall FUN_004090d0(Class_0073b8b0 *names, Class_0073b8b0 *keys, int line);
extern "C" void __stdcall FUN_00409190(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int place, int line);

// --- the settings -----------------------------------------------------------

extern "C" int DAT_007501c0;            // the lamps' spots are drawn (Graph.Mesh.Spots)
extern "C" int DAT_007501c4;
extern "C" int DAT_007501c8;
extern "C" int DAT_009db87c;            // which bars a unit has when it's selected: this, armour,
extern "C" int DAT_009db880;
extern "C" int DAT_009db884;            // ammunition,
extern "C" int DAT_009db888;
extern "C" int DAT_009db88c;
extern "C" int DAT_009db890;            // hit points
extern "C" int LSDAT_009fca4c;          // and one of Lost Souls' own
extern "C" int DAT_009db8dc;            // the sides' colours aren't lit:
extern "C" Class_0073ae70 *DAT_009db898;    // the second texture of them,
extern "C" Class_0073ae70 *DAT_009db89c;    // and the first
extern "C" float DAT_009dd078;          // the gamma: blue,
extern "C" float DAT_009dd07c;          // green,
extern "C" float DAT_009dd080;          // red
extern "C" float DAT_007518c4;          // the least distance drawn
extern "C" float DAT_007510ac;          // the camera's greatest distance
extern "C" float DAT_007510b4;          // and how it follows the slope
extern "C" float DAT_007510b8;
extern "C" float DAT_007510bc;
extern "C" int DAT_009dcd84;
extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00752080;            // the ticks a message stays
extern "C" float DAT_00752088;          // how fast the mouse at an edge moves a view
extern "C" float LSDAT_00771060;        // how fast the commands' keys do
extern "C" float LSDAT_00771764;        // how fast the wheel zooms
extern "C" int LSDAT_00a6038c;          // the mouse is turned round (interface.ReverseMouse)
extern "C" int DAT_00746578;            // the commands' tips are shown
extern "C" int DAT_00745424;            // whether the game saves itself, and
extern "C" int DAT_00745428;            // after how many minutes
extern "C" int DAT_00752678;            // the volumes: the music's
extern "C" int DAT_0075267c;            // (and a quarter of it),
extern "C" int DAT_00752680;
extern "C" int DAT_00752684;
extern "C" int DAT_00752688;
extern "C" int DAT_0075268c;
extern "C" int DAT_00752690;
extern "C" int DAT_00746398;            // whether there's music
extern "C" int LSDAT_00a60fb0;          // while set, the messages 9 to 11 aren't spoken
extern "C" int LSDAT_00a60fb4;
extern "C" int DAT_00a3e9d4;            // what the command 0xac sets,
extern "C" int DAT_00a3e9d0;            // and 0xad
extern "C" DWORD DAT_00a3e46c;          // the talks' bits
extern "C" int DAT_00a3d238;            // the screen's width
extern "C" int DAT_00a3d23c;            // and height
extern "C" Type_006fe590 DAT_00789db0;  // the name of the player's race's scheme
extern "C" const char DAT_00740cdc[];   // the schemes' names: the old one,
extern "C" const char DAT_00740ccc[];   // and what takes its place
extern "C" HINSTANCE DAT_00a6a104;      // the texts' module

extern "C" void __stdcall FUN_004911d0(int value);
extern "C" int FUN_004911e0();
extern "C" void __stdcall FUN_004911f0(int value);
extern "C" int FUN_004912b0();
extern "C" void __stdcall FUN_004912c0(int value);
extern "C" int FUN_00491380();
extern "C" void __stdcall FUN_00491390(int value);
extern "C" int FUN_004913a0();
extern "C" void __stdcall FUN_004913b0(int value);
extern "C" int FUN_004913c0();
extern "C" void __stdcall FUN_004913d0(int value);
extern "C" int FUN_004913e0();
extern "C" void __stdcall FUN_004913f0(int value);
extern "C" int FUN_00491400();
extern "C" void __stdcall FUN_004b8930(int value);      // the music's
extern "C" int __stdcall FUN_005fb620(int setting);     // a renderer's setting: whether it's on,
extern "C" void __stdcall FUN_005fb650(int setting);    // on
extern "C" void __stdcall FUN_005fb680(int setting);    // and off
extern "C" void __stdcall FUN_0064f0f0(int a, DWORD bits, int b);
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *scheme, int keep);
extern "C" int __stdcall FUN_0065a8e0(int rate);
extern "C" void __stdcall FUN_0069ed10(int a);          // the command 0xac's
extern "C" int FUN_006501e0();
extern "C" void __stdcall FUN_0066c290(int first, int level);
extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);

// What the settings are, taken
extern "C" void __stdcall FUN_00404960(Type_00759ea8 *options)
{
    memset(options, 0, sizeof *options);
    options->field_0 = 0;
    if (FUN_006189a0(7))
        options->field_0 |= 8;
    if (FUN_006189a0(8))
        options->field_0 |= 0x10;
    if (FUN_006189a0(0))
        options->field_0 |= 0x80;
    if (FUN_006189a0(1))
        options->field_0 |= 0x100;
    if (FUN_006189a0(9))
        options->field_0 |= 4;
    if (FUN_006189a0(10))
        options->field_0 |= 0x40;
    if (FUN_006189a0(13))
        options->field_0 |= 0x1000;
    if (DAT_009db8dc)
        options->field_0 |= 0x2000;
    if (DAT_007501c4)
        options->field_0 |= 0x20;
    if (DAT_007501c0)
        options->field_0 |= 0x400;
    if (DAT_007518cc == 1)
        options->field_0 |= 1;
    else if (DAT_007518cc == 2)
        options->field_0 |= 2;
    options->field_4 = DAT_009dd080;
    options->field_8 = DAT_009dd07c;
    options->field_c = DAT_009dd078;
    options->field_10 = DAT_00a30868.field_0[0];
    options->field_14 = (int)DAT_007518c4;
    options->field_18 = DAT_007510ac;
    options->field_1c = 0;
    strcpy(options->field_6c, DAT_00789db0.chars());
    if (!(DAT_00752078.bits & 8))
        options->field_1c |= 0x10;
    if (DAT_00752078.bits & 4)
        options->field_1c |= 0x20;
    options->field_24 = DAT_00752078.bits & 3;
    if (DAT_00752078.bits & 0x40000)
        options->field_1c |= 4;
    if (DAT_00752078.bits & 0x80000)
        options->field_1c |= 1;
    if (DAT_00746574)
        options->field_1c |= 0x80;
    if (DAT_009dcd84)
        options->field_1c |= 2;
    options->field_28 = DAT_0075207c;
    options->field_2c = DAT_00752080;
    options->field_30 = 0;
    if (DAT_009db890)
        options->field_30 |= 1;
    if (DAT_009db88c)
        options->field_30 |= 2;
    if (DAT_009db888)
        options->field_30 |= 4;
    if (DAT_009db884)
        options->field_30 |= 8;
    if (DAT_009db880)
        options->field_30 |= 0x10;
    if (DAT_009db87c)
        options->field_30 |= 0x20;
    if (LSDAT_009fca4c)
        options->field_30 |= 0x800000;
    if (FUN_004911e0() == 1)
        options->field_30 |= 0x100;
    if (DAT_007501c8)
        options->field_30 |= 0x40;
    if (DAT_00746578)
        options->field_30 |= 0x200;
    if (DAT_007466b4)
        options->field_30 |= 0x400;
    if (DAT_0078144c)
        options->field_30 |= 0x800;
    if (DAT_00781450)
        options->field_30 |= 0x1000;
    if (FUN_004912b0())
        options->field_30 |= 0x40000;
    else if (FUN_00491380())
        options->field_30 |= 0x20000;
    else
        options->field_30 &= ~0x60000;
    if (FUN_004913a0())
        options->field_30 |= 0x4000;
    if (FUN_004913c0())
        options->field_30 |= 0x8000;
    if (FUN_004913e0())
        options->field_30 |= 0x10000;
    if (DAT_00745424)
        options->field_30 |= 0x80000;
    options->field_a8 = DAT_00745428;
    if (DAT_00746588)
        options->field_30 |= 0x100000;
    if (DAT_0074658c)
        options->field_30 |= 0x200000;
    if (FUN_00491400())
        options->field_30 |= 0x400000;
    options->field_34 = DAT_00752088;
    options->field_38 = LSDAT_00771060;
    options->field_3c = DAT_00740f20;
    options->field_64 = LSDAT_00771764;
    if (LSDAT_00a6038c)
        options->field_1c |= 0x100;
    options->field_40 = 0;
    options->field_44 = DAT_00752678;
    options->field_48 = DAT_00752680;
    options->field_4c = DAT_00752684;
    options->field_50 = DAT_00752688;
    options->field_54 = DAT_0075268c;
    options->field_58 = DAT_00752690;
    if (DAT_00746398)
        options->field_40 |= 2;
    if (FUN_005fb620(0))
        options->field_40 |= 4;
    if (LSDAT_00a60fb0)
        options->field_40 |= 8;
    options->field_5c = DAT_00a3e9d4;
    options->field_60 = DAT_00a3e9d0;
    options->field_68 = DAT_00a3e46c & 3;
    for (int i = 0; i < 210; i++) {
        options->field_ac[i].field_0 = 1;
        if (!DAT_0075eb70[i].field_0) {
            options->field_ac[i].field_4 = DAT_007422a8[i].field_c;
            options->field_ac[i].field_8 = DAT_007422a8[i].field_10;
        } else {
            options->field_ac[i].field_4 = DAT_0075eb70[i].field_4;
            options->field_ac[i].field_8 = DAT_0075eb70[i].field_8;
        }
    }
}

// A setting of the terrain on or off
static __forceinline void set_terrain(int setting, unsigned on)
{
    if (on)
        FUN_00618870(setting);
    else
        FUN_00618a60(setting);
}

// The gamma set, and given to the renderer if it takes one
static __forceinline void set_gamma(float red, float green, float blue)
{
    DAT_009dd078 = blue;
    DAT_009dd07c = green;
    DAT_009dd080 = red;
    if (DAT_009dd0d8)
        DAT_009dd074(DAT_009dd080, DAT_009dd07c, DAT_009dd078);
}

static __forceinline void set_options_gamma(Type_00759ea8 *options)
{
    if (options->field_4 >= 0.1f && options->field_8 >= 0.1f && options->field_c >= 0.1f)
        set_gamma(options->field_4, options->field_8, options->field_c);
}

static __forceinline void set_tunnels(float light)
{
    DAT_00a30868.field_0[0] = light;
    DAT_00a30868.field_0[1] = light;
    DAT_00a30868.field_0[2] = light;
}

static __forceinline void set_music(int volume)
{
    DAT_00752678 = volume;
    DAT_0075267c = DAT_00752678 / 4;
}

// Options put into force
extern "C" void __stdcall FUN_00404db0(Type_00759ea8 *options)
{
    if (options->field_0 & 1)
        FUN_00618840(1);
    else if (options->field_0 & 2)
        FUN_00618840(2);
    set_terrain(7, options->field_0 & 8);
    set_terrain(8, options->field_0 & 0x10);
    set_terrain(0, options->field_0 & 0x80);
    set_terrain(1, options->field_0 & 0x100);
    set_terrain(9, options->field_0 & 4);
    set_terrain(13, options->field_0 & 0x1000);
    DAT_009db8dc = options->field_0 & 0x2000;
    if (DAT_009db8dc) {
        DAT_009db89c->field_44 |= 0x40;
        DAT_009db898->field_44 |= 0x40;
    } else {
        DAT_009db89c->field_44 &= ~0x40;
        DAT_009db898->field_44 &= ~0x40;
    }
    set_terrain(10, options->field_0 & 0x40);
    DAT_007501c4 = (options->field_0 & 0x20) != 0;
    DAT_007501c0 = (options->field_0 & 0x400) != 0;
    set_options_gamma(options);
    set_tunnels(options->field_10);
    DAT_007518bc = 0.5f;
    DAT_007518c4 = (float)options->field_14;
    DAT_007510ac = options->field_18;
    if (DAT_00745420 != 3 && options->field_1c & 0x40) {
        FUN_0064f0f0(!(options->field_1c & 0x10), options->field_24, options->field_1c & 0x20);
        options->field_1c &= ~0x40;
    }
    DAT_0075207c = options->field_28;
    DAT_00752080 = options->field_2c;
    if (options->field_1c & 4)
        DAT_00752078.bits |= 0x40000;
    else
        DAT_00752078.bits &= ~0x40000;
    if (options->field_1c & 1)
        DAT_00752078.bits |= 0x80000;
    else
        DAT_00752078.bits &= ~0x80000;
    DAT_00746574 = options->field_1c & 0x80;
    if (options->field_1c & 2) {
        DAT_009dcd84 = 1;
        DAT_007510b4 = 1.0f;
        DAT_007510b8 = 20.0f;
        DAT_007510bc = 25.0f;
    } else {
        DAT_009dcd84 = 0;
        DAT_007510b4 = 0.0001f;
        DAT_007510b8 = 0.0001f;
        DAT_007510bc = 10.0f;
    }
    if (options->field_1c & 0x10000) {
        DAT_00789db0.assign(options->field_6c);
        if (DAT_00789db0.is(DAT_00740cdc) || DAT_00789db0.is(DAT_00759e7c))
            DAT_00789db0.assign(DAT_00740ccc);
        if (DAT_00745420 < 4)
            FUN_0064edb0(DAT_00a3d238, DAT_00a3d23c, DAT_00789db0.chars(), 0);
        options->field_1c &= ~0x10000;
    }
    DAT_009db890 = options->field_30 & 1;
    DAT_009db88c = options->field_30 & 2;
    DAT_009db888 = options->field_30 & 4;
    DAT_009db884 = options->field_30 & 8;
    DAT_009db880 = options->field_30 & 0x10;
    DAT_009db87c = options->field_30 & 0x20;
    LSDAT_009fca4c = options->field_30 & 0x800000;
    FUN_004911d0((options->field_30 & 0x100) != 0);
    DAT_007501c8 = (options->field_30 & 0x40) != 0;
    DAT_00746578 = options->field_30 & 0x200;
    DAT_007466b4 = options->field_30 & 0x400;
    DAT_0078144c = options->field_30 & 0x800;
    DAT_00781450 = options->field_30 & 0x1000;
    FUN_00491390(options->field_30 & 0x4000);
    FUN_004913b0(options->field_30 & 0x8000);
    FUN_004913d0(options->field_30 & 0x10000);
    if (options->field_30 & 0x40000) {
        FUN_004911f0(1);
        FUN_004912c0(0);
    } else if (options->field_30 & 0x20000) {
        FUN_004911f0(0);
        FUN_004912c0(1);
    } else {
        FUN_004911f0(0);
        FUN_004912c0(0);
    }
    DAT_00745424 = options->field_30 & 0x80000;
    DAT_00745428 = options->field_a8;
    if (DAT_00745428 <= 0)
        DAT_00745428 = 5;
    DAT_00746588 = options->field_30 & 0x100000;
    DAT_0074658c = options->field_30 & 0x200000;
    FUN_004913f0(options->field_30 & 0x400000);
    FUN_0065a8e0(options->field_3c);
    DAT_00752088 = options->field_34;
    LSDAT_00771060 = options->field_38;
    LSDAT_00771764 = options->field_64;
    LSDAT_00a6038c = options->field_1c & 0x100;
    set_music(options->field_44);
    DAT_00752680 = options->field_48;
    DAT_00752684 = options->field_4c;
    DAT_00752688 = options->field_50;
    DAT_0075268c = options->field_54;
    DAT_00752690 = options->field_58;
    LSDAT_00a60fb4 = (options->field_40 & 0x40) != 0;
    FUN_004b8930(options->field_40 & 2);
    if (options->field_40 & 4)
        FUN_005fb650(0);
    else
        FUN_005fb680(0);
    LSDAT_00a60fb0 = options->field_40 & 8;
    if (DAT_00a3e9d4 != options->field_5c) {
        if (DAT_00745420 < 4 && DAT_00767a68)
            DAT_00767a68->FUN_004865d0(options->field_5c);
        else
            FUN_0069ed10(options->field_5c);
    }
    if (DAT_00a3e9d0 != options->field_60) {
        if (DAT_00745420 < 4 && DAT_00767a68)
            DAT_00767a68->FUN_00486640(options->field_60);
        else
            DAT_00a3e9d0 = options->field_60;
    }
    DAT_00a3e46c = options->field_68;
    for (int i = 0; i < 210; i++)
        DAT_0075eb70[i] = options->field_ac[i];
}

// Read with a player, and put into force: the panels are placed anew and the
// scheme is loaded
extern "C" void __stdcall FUN_004080b0(Class_0073d078 *stream)
{
    Type_00759ea8 options;
    stream->FUN_006f4590(&options, sizeof options);
    if (stream->good()) {
        options.field_1c |= 0x10040;
        if (options.field_5c > 50)
            options.field_5c = 50;
        FUN_00404db0(&options);
    }
}

// Written with one
extern "C" void __stdcall FUN_00408120(Class_0073d078 *stream)
{
    Type_00759ea8 options;
    FUN_00404960(&options);
    stream->FUN_006f4990(&options, sizeof options);
}

// --- the window -------------------------------------------------------------

extern "C" const char DAT_00740ce8[];   // the pages' names: network,
extern "C" const char DAT_00740d04[];   // sound,
extern "C" const char DAT_00740d20[];   // speed,
extern "C" const char DAT_00740d3c[];   // keys,
extern "C" const char DAT_00740dbc[];   // selection,
extern "C" const char DAT_00740ddc[];   // interface,
extern "C" const char DAT_00740dfc[];   // graphics
extern "C" const char DAT_00740d9c[];   // the minutes between the saves
extern "C" const char LSDAT_0075eb08[]; // the warning about the camera's distance

extern "C" int DAT_00759e9c;            // the gamma's sliders: blue,
extern "C" int DAT_00759ea0;            // green,
extern "C" int DAT_00759ea4;            // red
extern "C" Type_00759ea8 *DAT_00759ea8; // the options the window has
extern "C" Class_0072b680 DAT_00759eb0; // the interface's schemes, by the box's lines
extern "C" BYTE DAT_00759ec4;           // whether it has been made
extern "C" int DAT_00759ec8;            // the window has paused the game
extern "C" int DAT_00759ecc;            // it was closed by its button to accept
extern "C" int DAT_00759ed0;            // the gamma has been moved
extern "C" int DAT_00759ed4;            // a line's key is waited for
extern "C" int DAT_00759ed8;            // the keys have been changed
extern "C" Class_0072b6a0 DAT_00759e88; // the keys' page's commands
extern "C" int DAT_00740cc4;            // the place of the command it's for, or -1
extern "C" int DAT_00740cc8;            // and its line
extern "C" int LSDAT_0075eae0;          // 0: the warning is to be given

// The outermost window of one, by its parents
Class_0073c8d0 *Class_0073c8d0::FUN_00408000()
{
    Class_0073c8d0 *window = this;
    while (window->FUN_0049bd90())
        window = window->FUN_0049bd90();
    return window;
}

// A text of the language table formatted (printf's)
extern "C" void __cdecl FUN_00407fa0(LSType_00715ff0 *out, const char *key, ...)
{
    TAKE_ARGUMENTS(key)
    LSType_00715ff0 format;
    format.init();
    look_up_text(&format, key);
    out->LS_00716140(format.chars(), ARGUMENTS_AFTER(key));
    format.destroy();
}

extern "C" void __cdecl FUN_00408030()
{
    DAT_00759eb0.destruct();
}

__forceinline void Class_0072b5c4::construct()
{
    FUN_006301c0();
    set_vftable(this, &vftable);
}

Class_0072b5c4 *Class_0072b5c4::FUN_00408080(unsigned flags)
{
    FUN_0062f6d0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072b5c4::FUN_00404920(int x, int y, int)
{
    return FUN_00405520((Class_0073b1bc *)FUN_0049bd90(), WM_LBUTTONUP, FUN_0062b320(),
                        MAKELONG(x, y));
}

// The window opened
extern "C" void FUN_004054b0()
{
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    if (window)
        window = window->FUN_00626db0(MAKEINTRESOURCE(0x3ca0), 0);
    Type_00759ea8 *options = (Type_00759ea8 *)FUN_006f32e0(sizeof(Type_00759ea8));
    FUN_00404960(options);
    window->FUN_00629420(FUN_00405520, ADDRESS_WORD(options), 1, 0);
    window->give_up();
}

// The controls of a page by their ids. Macros: what a control's given is
// worked out before the page is asked for it, as the original has it
#define button(page, id) ((Class_0073b264 *)(page)->FUN_0062a140(id))
#define slider(page, id) ((Class_0073b690 *)(page)->FUN_0062a140(id))

static __forceinline Class_0073b8b0 *list(Class_0073b1bc *page, int id)
{
    return (Class_0073b8b0 *)page->FUN_0062a140(id);
}

static __forceinline void hide(Class_0073b1bc *page, int id)
{
    ((Class_0073badc *)page->FUN_0062a140(id))->FUN_0062b3e0(0);
}

static __forceinline Class_0073c5d0 *new_page(int resource)
{
    Class_0073c5d0 *page = (Class_0073c5d0 *)FUN_006f32e0(sizeof(Class_0073c5d0));
    if (page)
        page = page->FUN_0063a4a0(resource, 0);
    return page;
}

// Between 5 and 100
static __forceinline void limit(int &value)
{
    if (value < 5)
        value = 5;
    else if (value > 100)
        value = 100;
}

// A slider of the gamma moved: the two others with it, if they're tied
#define MOVED(window, moved, other, other_id, third, third_id)                  \
    if (button(window, 0x4fd)->FUN_0062d460()) {                                \
        other += param - moved;                                                 \
        limit(other);                                                           \
        slider(window, other_id)->FUN_006307c0(other);                          \
        third += param - moved;                                                 \
        limit(third);                                                           \
        slider(window, third_id)->FUN_006307c0(third);                          \
    }                                                                           \
    moved = param;                                                              \
    DAT_00759ed0 = 1;

static __forceinline void stop_waiting()
{
    DAT_00759ed4 = 0;
    DAT_00740cc4 = -1;
    DAT_00740cc8 = -1;
}

// A key that's waited for given up: its line as it was
static __forceinline void give_up_key(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                      Type_00759ea8 *options)
{
    if (DAT_00759ed4) {
        FUN_00409190(names, keys, options, DAT_00740cc4, DAT_00740cc8);
        stop_waiting();
    }
}

// The window's messages
extern "C" int __stdcall FUN_00405520(Class_0073b1bc *window, unsigned message, int id, int param)
{
    if (!(DAT_00759ec4 & 1)) {
        DAT_00759ec4 |= 1;
        DAT_00759eb0.construct();
        atexit(FUN_00408030);
    }
    switch (message) {
    case 1: {                           // made
        LSDAT_0075eae0 = -1;
        DAT_00759ecc = 0;
        DAT_00759ea8 = WORD_ADDRESS(Type_00759ea8 *, param);
        Class_0073b520 *tabs = (Class_0073b520 *)window->FUN_0062a140(0x4ee);
        Text name;
        look_up_text(&name, DAT_00740dfc);
        Class_0073c5d0 *page = new_page(0x454);
        if (!tabs->FUN_00639730(0, page, name.chars(), 0))
            return 0;
        page->give_up();
        button(page, 0x2418)->FUN_0062d470(DAT_00759ea8->field_0 & 0x80);
        button(page, 0x2419)->FUN_0062d470(DAT_00759ea8->field_0 & 0x100);
        button(page, 0x2414)->FUN_0062d470(DAT_00759ea8->field_0 & 8);
        button(page, 0x4ec)->FUN_0062d470(DAT_00759ea8->field_0 & 0x10);
        button(page, 0x4ed)->FUN_0062d470(DAT_00759ea8->field_0 & 1);
        button(page, 0x4ee)->FUN_0062d470(DAT_00759ea8->field_0 & 2);
        button(page, 0x4eb)->FUN_0062d470(DAT_00759ea8->field_0 & 4);
        button(page, 0x2417)->FUN_0062d470(DAT_00759ea8->field_0 & 0x400);
        button(page, 0x2415)->FUN_0062d470(DAT_00759ea8->field_0 & 0x20);
        button(page, 0x2416)->FUN_0062d470(DAT_00759ea8->field_0 & 0x40);
        button(page, 0x241b)->FUN_0062d470(DAT_00759ea8->field_0 & 0x1000);
        button(page, 0x241a)->FUN_0062d470(DAT_00759ea8->field_0 & 0x2000);
        slider(page, 0x4fa)->FUN_00630700(0, 255, 0);
        slider(page, 0x4fa)->FUN_006307c0(DAT_00759ea8->field_14 > 255 ? 255
                                                                       : DAT_00759ea8->field_14);
        slider(page, 0x4fe)->FUN_00630700(10, 30, 0);
        slider(page, 0x4fe)->FUN_006307c0((int)DAT_00759ea8->field_18);
        slider(page, 0x4fb)->FUN_00630700(0, 100, 0);
        slider(page, 0x4fb)->FUN_006307c0((int)(DAT_00759ea8->field_10 * 100.0f));
        if (DAT_009dd0d8) {
            button(window, 0x4fd)->FUN_0062d470(1);
            slider(page, 0x4fc)->FUN_00630700(5, 100, 0);
            slider(page, 0x4fc)->FUN_006307c0((int)(DAT_00759ea8->field_4 * 25.0f));
            slider(page, 0x495)->FUN_00630700(5, 100, 0);
            slider(page, 0x495)->FUN_006307c0((int)(DAT_00759ea8->field_8 * 25.0f));
            slider(page, 0x496)->FUN_00630700(5, 100, 0);
            slider(page, 0x496)->FUN_006307c0((int)(DAT_00759ea8->field_c * 25.0f));
            DAT_00759ea4 = (int)(DAT_00759ea8->field_4 * 25.0f);
            DAT_00759ea0 = (int)(DAT_00759ea8->field_8 * 25.0f);
            DAT_00759e9c = (int)(DAT_00759ea8->field_c * 25.0f);
        } else {
            hide(window, 0x598);
            hide(window, 0x4fc);
            hide(window, 0x495);
            hide(window, 0x496);
            hide(window, 0x4fd);
            hide(window, 0x4ff);
        }

        look_up_text(&name, DAT_00740ddc);
        page = new_page(0x3ca1);
        if (!tabs->FUN_00639730(1, page, name.chars(), 0))
            return 0;
        page->give_up();
        if (DAT_00759ea8->field_1c & 0x10)
            button(page, 0x2407)->FUN_0062d470(1);
        else
            button(page, 0x2408)->FUN_0062d470(1);
        if (DAT_00759ea8->field_1c & 0x20)
            button(page, 0x2405)->FUN_0062d470(1);
        else
            button(page, 0x2406)->FUN_0062d470(1);
        switch (DAT_00759ea8->field_24) {
        case 0:
            button(page, 0x2401)->FUN_0062d470(1);
            break;
        case 1:
            button(page, 0x2402)->FUN_0062d470(1);
            break;
        case 2:
            button(page, 0x2403)->FUN_0062d470(1);
            break;
        case 3:
            button(page, 0x2404)->FUN_0062d470(1);
            break;
        }
        if (DAT_00759ea8->field_1c & 4)
            button(page, 0x241e)->FUN_0062d470(1);
        if (DAT_00759ea8->field_1c & 1)
            button(page, 0x241c)->FUN_0062d470(1);
        if (DAT_00759ea8->field_1c & 2)
            button(page, 0x241d)->FUN_0062d470(1);
        slider(page, 0x4ec)->FUN_00630700(1, 16, 0);
        slider(page, 0x4ec)->FUN_006307c0(DAT_00759ea8->field_28);
        slider(page, 0x4ea)->FUN_00630700(1, 600, 0);
        slider(page, 0x4ea)->FUN_006307c0(DAT_00759ea8->field_2c);
        FUN_00408150(page, &DAT_00759eb0);

        int index = 2;
        if (DAT_00745420 != 3) {
            look_up_text(&name, DAT_00740dbc);
            page = new_page(0x3c9f);
            index = 3;
            if (!tabs->FUN_00639730(2, page, name.chars(), 0))
                return 0;
            page->give_up();
            button(page, 0x240c)->FUN_0062d470(DAT_00759ea8->field_30 & 1);
            button(page, 0x240d)->FUN_0062d470(DAT_00759ea8->field_30 & 2);
            button(page, 0x240f)->FUN_0062d470(DAT_00759ea8->field_30 & 4);
            button(page, 0x2410)->FUN_0062d470(DAT_00759ea8->field_30 & 8);
            button(page, 0x2411)->FUN_0062d470(DAT_00759ea8->field_30 & 0x10);
            button(page, 0x240e)->FUN_0062d470(DAT_00759ea8->field_30 & 0x20);
            button(page, 0x2413)->FUN_0062d470(DAT_00759ea8->field_30 & 0x40);
            button(page, 0x59a)->FUN_0062d470(DAT_00759ea8->field_30 & 0x800000);
            if (DAT_00759ea8->field_30 & 0x100)
                button(page, 0x2415)->FUN_0062d470(1);
            else
                button(page, 0x2409)->FUN_0062d470(1);
            button(page, 0x2414)->FUN_0062d470(DAT_00759ea8->field_30 & 0x200);
            button(page, 0x2416)->FUN_0062d470(DAT_00759ea8->field_30 & 0x400);
            button(page, 0x2417)->FUN_0062d470(DAT_00759ea8->field_30 & 0x800);
            if (DAT_00759ea8->field_1c & 0x80)
                button(page, 0x241f)->FUN_0062d470(1);
            if (DAT_00759ea8->field_30 & 0x1000)
                button(page, 0x2418)->FUN_0062d470(1);
            else
                button(page, 0x240a)->FUN_0062d470(1);
            if (DAT_00759ea8->field_30 & 0x40000)
                button(page, 0x570)->FUN_0062d470(1);
            else if (DAT_00759ea8->field_30 & 0x20000)
                button(page, 0x56f)->FUN_0062d470(1);
            else
                button(page, 0x56e)->FUN_0062d470(1);
            if (DAT_00759ea8->field_30 & 0x4000)
                button(page, 0x56d)->FUN_0062d470(1);
            if (DAT_00759ea8->field_30 & 0x8000)
                button(page, 0x419)->FUN_0062d470(1);
            if (DAT_00759ea8->field_30 & 0x10000)
                button(page, 0x41a)->FUN_0062d470(1);
            Class_0073b264 *saves = button(page, 0x574);
            if (saves) {
                if (DAT_00759ea8->field_30 & 0x80000)
                    saves->FUN_0062d470(1);
                Text text;
                FUN_00407fa0(&text, DAT_00740d9c, DAT_00759ea8->field_a8);
                saves->FUN_0062b8c0(&text);
                // The minutes' slider after the longest text
                FUN_00407fa0(&text, DAT_00740d9c, 88);
                RECT rect = saves->field_20;
                SIZE size = FUN_00665980(text.chars(), 0, DAT_00a3d2ec[2]->found_font_let_go(0),
                                         -1, 0);
                int wide = abs(DAT_00a3d2ec[10]->field_8);
                int high = abs(DAT_00a3d2ec[10]->field_c);
                rect.left += size.cx + 10;
                rect.right = rect.left + wide;
                rect.top += (rect.bottom - rect.top - high) / 2;
                rect.bottom = rect.top + high;
                Class_0072b5c4 *minutes = (Class_0072b5c4 *)FUN_006f32e0(sizeof(Class_0072b5c4));
                if (minutes)
                    minutes->construct();
                minutes->FUN_006301f0(0x90000001, &rect, page, 0x95c, 0);
                minutes->FUN_0062b220(0);
            }
            button(page, 0x575)->FUN_0062d470(DAT_00759ea8->field_30 & 0x100000);
            button(page, 0x577)->FUN_0062d470(DAT_00759ea8->field_30 & 0x200000);
            button(page, 0x2419)->FUN_0062d470(DAT_00759ea8->field_30 & 0x400000);
        }

        DAT_00740cc4 = -1;
        DAT_00740cc8 = -1;
        DAT_00759ed4 = 0;
        DAT_00759ed8 = 0;
        if (DAT_00759e88.field_8 > 0)
            DAT_00759e88.field_8 = 0;
        look_up_text(&name, DAT_00740d3c);
        page = new_page(0x3ca9);
        if (!tabs->FUN_00639730(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        FUN_00408730(page, DAT_00759ea8);

        look_up_text(&name, DAT_00740d20);
        page = new_page(0x3ca2);
        if (!tabs->FUN_00639730(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        slider(page, 0x2409)->FUN_00630700(5, 50, 0);
        slider(page, 0x2409)->FUN_006307c0(DAT_00759ea8->field_3c);
        slider(page, 0x2409)->field_8c = 5;
        slider(page, 0x2409)->field_88 = 5;
        slider(page, 0x240a)->FUN_00630700(58, 240, 0);
        slider(page, 0x240a)->FUN_006307c0((int)(DAT_00759ea8->field_34 * 100.0f + 0.5f));
        slider(page, 0x240b)->FUN_00630700(1, 16, 0);
        slider(page, 0x240b)->FUN_006307c0((int)(DAT_00759ea8->field_38 * 4.0f + 0.5f));
        slider(page, 0x240c)->FUN_00630700(1, 100, 0);
        slider(page, 0x240c)->FUN_006307c0((int)(DAT_00759ea8->field_64 * 26.6f - 5.6f));
        button(page, 0x240d)->FUN_0062d470(DAT_00759ea8->field_1c & 0x100);

        if (DAT_00745420 != 3) {
            look_up_text(&name, DAT_00740d04);
            page = new_page(0x3ca4);
            if (!tabs->FUN_00639730(index++, page, name.chars(), 0))
                return 0;
            page->give_up();
            slider(page, 0x4f4)->FUN_00630700(0, 255, 0);
            slider(page, 0x4f4)->FUN_006307c0(DAT_00759ea8->field_44);
            slider(page, 0x4f5)->FUN_00630700(0, 255, 0);
            slider(page, 0x4f5)->FUN_006307c0(DAT_00759ea8->field_48);
            slider(page, 0x4f6)->FUN_00630700(0, 255, 0);
            slider(page, 0x4f6)->FUN_006307c0(DAT_00759ea8->field_4c);
            slider(page, 0x4f7)->FUN_00630700(0, 255, 0);
            slider(page, 0x4f7)->FUN_006307c0(DAT_00759ea8->field_50);
            slider(page, 0x4fa)->FUN_00630700(0, 255, 0);
            slider(page, 0x4fa)->FUN_006307c0(DAT_00759ea8->field_54);
            slider(page, 0x4fd)->FUN_00630700(0, 255, 0);
            slider(page, 0x4fd)->FUN_006307c0(DAT_00759ea8->field_58);
            button(page, 0x4f9)->FUN_0062d470(DAT_00759ea8->field_40 & 2);
            button(page, 0x4fc)->FUN_0062d470(DAT_00759ea8->field_40 & 4);
            button(page, 0x4fe)->FUN_0062d470(DAT_00759ea8->field_40 & 8);
            button(page, 0x555)->FUN_0062d470(DAT_00759ea8->field_68 & 1);
            button(page, 0x4fb)->FUN_0062d470(DAT_00759ea8->field_68 & 2);
        }
        if (DAT_00745420 == 2) {
            look_up_text(&name, DAT_00740ce8);
            page = new_page(0x3ca3);
            if (!tabs->FUN_00639730(index++, page, name.chars(), 0))
                return 0;
            page->give_up();
            slider(page, 0x4f9)->FUN_00630700(2, 50, 0);
            slider(page, 0x4f9)->FUN_006307c0(DAT_00759ea8->field_5c);
            hide(page, 0x414);
        }
        tabs->FUN_00639e80(0);
        if (!FUN_0040b030()) {
            DAT_00759ec8 = 1;
            FUN_00652db0(1);
        } else {
            DAT_00759ec8 = 0;
        }
        break;
    }
    case 2:                             // closed
        if (DAT_00759ecc) {
            FUN_00404db0(DAT_00759ea8);
            if (DAT_00759ed8 && !(DAT_00759ea8->field_1c & 0x40)
                && !(DAT_00759ea8->field_1c & 0x10000) && DAT_00745420 < 4)
                FUN_006501e0();
            Class_0073c828 *view = view_by_index(-1);
            int level = view && view->field_20[view->field_1c]
                ? DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_88
                : 0;
            FUN_0066c290(view_by_index(-1) == DAT_00a3d22c[0], level);
        }
        FUN_0071e2bc(DAT_00759ea8);
        FUN_00553750();
        stop_waiting();
        DAT_00759ed8 = 0;
        if (DAT_00759e88.field_8 > 0)
            DAT_00759e88.field_8 = 0;
        if (DAT_00759ec8) {
            DAT_00759ec8 = 0;
            FUN_00652db0(0);
        }
        break;
    case 0:                             // a button
        switch (id) {
        case 0x4ff:                     // the gamma as it was at first
            DAT_00759ea4 = DAT_00759ea0 = DAT_00759e9c = 25;
            slider(window, 0x4fc)->FUN_006307c0(DAT_00759ea4);
            slider(window, 0x495)->FUN_006307c0(DAT_00759ea0);
            slider(window, 0x496)->FUN_006307c0(DAT_00759e9c);
            set_gamma(1.0f, 1.0f, 1.0f);
            break;
        case 0x538:
            FUN_004088b0(window, DAT_00759ea8);
            break;
        case IDOK: {
            DAT_00759ecc = 1;
            Class_0073b520 *tabs = (Class_0073b520 *)window->FUN_0062a140(0x4ee);
            Class_0073b1bc *page = tabs->page(0);
            DAT_00759ea8->field_0 = 0;
            if (button(page, 0x2418)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x80;
            if (button(page, 0x2419)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x100;
            if (button(page, 0x2414)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 8;
            if (button(page, 0x4ec)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x10;
            if (button(page, 0x4ed)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 1;
            if (button(page, 0x4ee)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 2;
            if (button(page, 0x4eb)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 4;
            if (button(page, 0x2417)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x400;
            if (button(page, 0x2415)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x20;
            if (button(page, 0x2416)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x40;
            if (button(page, 0x241b)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x1000;
            if (button(page, 0x241a)->FUN_0062d460())
                DAT_00759ea8->field_0 |= 0x2000;
            DAT_00759ea8->field_14 = slider(window, 0x4fa)->field_98;
            DAT_00759ea8->field_18 = (float)slider(window, 0x4fe)->field_98;
            DAT_00759ea8->field_10 = slider(window, 0x4fb)->field_98 * 0.01f;
            if (DAT_009dd0d8) {
                DAT_00759ea8->field_4 = slider(window, 0x4fc)->field_98 * 0.04f;
                DAT_00759ea8->field_8 = slider(window, 0x495)->field_98 * 0.04f;
                DAT_00759ea8->field_c = slider(window, 0x496)->field_98 * 0.04f;
            }

            int index = 2;
            page = tabs->page(1);
            DWORD before = DAT_00759ea8->field_1c;
            DAT_00759ea8->field_1c = 0;
            if (button(page, 0x2407)->FUN_0062d460())
                DAT_00759ea8->field_1c |= 0x10;
            if (button(page, 0x2405)->FUN_0062d460())
                DAT_00759ea8->field_1c |= 0x20;
            if ((before ^ DAT_00759ea8->field_1c) & 0x30)
                DAT_00759ea8->field_1c |= 0x40;
            int place = DAT_00759ea8->field_24;
            if (button(page, 0x2401)->FUN_0062d460())
                DAT_00759ea8->field_24 = 0;
            else if (button(page, 0x2402)->FUN_0062d460())
                DAT_00759ea8->field_24 = 1;
            else if (button(page, 0x2403)->FUN_0062d460())
                DAT_00759ea8->field_24 = 2;
            else
                DAT_00759ea8->field_24 = 3;
            if (place != DAT_00759ea8->field_24)
                DAT_00759ea8->field_1c |= 0x40;
            if (button(page, 0x241e)->FUN_0062d460())
                DAT_00759ea8->field_1c |= 4;
            if (button(page, 0x241c)->FUN_0062d460())
                DAT_00759ea8->field_1c |= 1;
            if (button(page, 0x241d)->FUN_0062d460())
                DAT_00759ea8->field_1c |= 2;
            DAT_00759ea8->field_28 = slider(page, 0x4ec)->field_98;
            DAT_00759ea8->field_2c = slider(page, 0x4ea)->field_98;
            int line = ((Class_0073b744 *)page->FUN_0062a140(0x4eb))->field_6c->selection();
            if (line != -1 && line < DAT_00759eb0.field_8) {
                strcpy(DAT_00759ea8->field_6c, DAT_00759eb0.field_4[line].chars());
                if (strcmp(DAT_00759ea8->field_6c, DAT_00789db0.chars()))
                    DAT_00759ea8->field_1c |= 0x10000;
            }

            if (DAT_00745420 != 3) {
                page = tabs->page(index++);
                DAT_00759ea8->field_30 = 0;
                if (button(page, 0x240c)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 1;
                if (button(page, 0x240d)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 2;
                if (button(page, 0x240f)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 4;
                if (button(page, 0x2410)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 8;
                if (button(page, 0x2411)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x10;
                if (button(page, 0x240e)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x20;
                if (button(page, 0x2413)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x40;
                if (button(page, 0x59a)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x800000;
                if (button(page, 0x2415)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x100;
                if (button(page, 0x2414)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x200;
                if (button(page, 0x2416)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x400;
                if (button(page, 0x2417)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x800;
                if (button(page, 0x2418)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x1000;
                if (button(page, 0x241f)->FUN_0062d460())
                    DAT_00759ea8->field_1c |= 0x80;
                if (button(page, 0x570)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x40000;
                else if (button(page, 0x56f)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x20000;
                else
                    DAT_00759ea8->field_30 &= ~0x60000;
                if (button(page, 0x56d)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x4000;
                if (button(page, 0x419)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x8000;
                if (button(page, 0x41a)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x10000;
                if (button(page, 0x574)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x80000;
                if (button(page, 0x575)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x100000;
                if (button(page, 0x577)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x200000;
                if (button(page, 0x2419)->FUN_0062d460())
                    DAT_00759ea8->field_30 |= 0x400000;
            }

            index++;                    // the page of keys, whose changes are in already
            page = tabs->page(index++);
            DAT_00759ea8->field_3c = slider(page, 0x2409)->field_98;
            DAT_00759ea8->field_34 = slider(page, 0x240a)->field_98 * 0.01f;
            DAT_00759ea8->field_38 = slider(page, 0x240b)->field_98 * 0.25f;
            DAT_00759ea8->field_64 = slider(page, 0x240c)->field_98 * 0.0375f + 0.2125f;
            if (button(page, 0x240d)->FUN_0062d460())
                DAT_00759ea8->field_1c |= 0x100;

            if (DAT_00745420 != 3) {
                page = tabs->page(index++);
                DAT_00759ea8->field_40 = 0;
                DAT_00759ea8->field_44 = slider(page, 0x4f4)->field_98;
                DAT_00759ea8->field_48 = slider(page, 0x4f5)->field_98;
                DAT_00759ea8->field_4c = slider(page, 0x4f6)->field_98;
                DAT_00759ea8->field_50 = slider(page, 0x4f7)->field_98;
                DAT_00759ea8->field_54 = slider(page, 0x4fa)->field_98;
                DAT_00759ea8->field_58 = slider(page, 0x4fd)->field_98;
                if (button(page, 0x4f9)->FUN_0062d460())
                    DAT_00759ea8->field_40 |= 2;
                if (button(page, 0x4fc)->FUN_0062d460())
                    DAT_00759ea8->field_40 |= 4;
                if (button(page, 0x4fe)->FUN_0062d460())
                    DAT_00759ea8->field_40 |= 8;
                DAT_00759ea8->field_68 = 0;
                if (button(page, 0x555)->FUN_0062d460())
                    DAT_00759ea8->field_68 |= 1;
                if (button(page, 0x4fb)->FUN_0062d460())
                    DAT_00759ea8->field_68 |= 2;
            }
            if (DAT_00745420 == 2) {
                page = tabs->page(index);
                DAT_00759ea8->field_5c = slider(page, 0x4f9)->field_98;
            }
            window->FUN_006278e0(-1);
            break;
        }
        case IDCANCEL:                  // what was set while it was open as it was
            DAT_00759ecc = 0;
            set_options_gamma(DAT_00759ea8);
            LSDAT_00771764 = DAT_00759ea8->field_64;
            set_tunnels(DAT_00759ea8->field_10);
            set_music(DAT_00759ea8->field_44);
            window->FUN_006278e0(-1);
            break;
        }
        break;
    case 0x11:                          // a line of the keys' lists selected: the other's too
        if (id == 0x51b) {
            Type_00759ea8 *options = DAT_00759ea8;
            Class_0073b8b0 *names = list(window, 0x537);
            Class_0073b8b0 *keys = list(window, 0x51b);
            names->FUN_00634dc0(keys->selection());
            give_up_key(names, keys, options);
        } else if (id == 0x537) {
            Type_00759ea8 *options = DAT_00759ea8;
            Class_0073b8b0 *names = list(window, 0x537);
            Class_0073b8b0 *keys = list(window, 0x51b);
            keys->FUN_00634dc0(names->selection());
            give_up_key(names, keys, options);
        }
        break;
    case WM_KEYUP: {
        int page = 3;
        if (DAT_00745420 == 3)
            page = 2;
        if (((Class_0073b520 *)window->outermost()->FUN_0062a140(0x4ee))->field_90 == page)
            FUN_00408ca0(window, DAT_00759ea8, param & 0xff);
        break;
    }
    case WM_TIMER:
        if (DAT_00759ed0) {
            set_gamma(DAT_00759ea4 * 0.04f, DAT_00759ea0 * 0.04f, DAT_00759e9c * 0.04f);
            DAT_00759ed0 = 0;
        }
        if (!LSDAT_0075eae0) {
            LSDAT_0075eae0 = -1;
            Text text;
            look_up_text(&text, LSDAT_0075eb08);
            FUN_006279d0(text.chars(), 0, 0, 0, 0, 0, 0);
        }
        break;
    case WM_VSCROLL:                    // the keys' lists scrolled: the other too
        if (id == 0x537) {
            Type_00759ea8 *options = DAT_00759ea8;
            Class_0073b8b0 *names = list(window, 0x537);
            Class_0073b8b0 *keys = list(window, 0x51b);
            if (names->field_e0 != -1)
                keys->FUN_00635320(names->field_e0);
            give_up_key(names, keys, options);
            break;
        }
        if (id == 0x51b) {
            Type_00759ea8 *options = DAT_00759ea8;
            Class_0073b8b0 *names = list(window, 0x537);
            Class_0073b8b0 *keys = list(window, 0x51b);
            if (keys->field_e0 != -1)
                names->FUN_00635320(keys->field_e0);
            give_up_key(names, keys, options);
            break;
        }
        if (id == 0x4fe) {
            if (slider(window, 0x4fe)->field_98 > 16 && !(DAT_00759ea8->field_1c & 0x20000)) {
                DAT_00759ea8->field_1c |= 0x20000;
                LSDAT_0075eae0 = 0;
            }
            break;
        }
    case WM_HSCROLL:
        switch (id) {
        case 0x4fb:
            set_tunnels((unsigned)param * 0.01f);
            break;
        case 0x495:
            MOVED(window, DAT_00759ea0, DAT_00759ea4, 0x4fc, DAT_00759e9c, 0x496)
            break;
        case 0x496:
            MOVED(window, DAT_00759e9c, DAT_00759ea4, 0x4fc, DAT_00759ea0, 0x495)
            break;
        case 0x4f4:
            set_music(param);
            break;
        case 0x4fc:
            MOVED(window, DAT_00759ea4, DAT_00759ea0, 0x495, DAT_00759e9c, 0x496)
            break;
        case 0x240c:
            LSDAT_00771764 = (unsigned)param * 0.0375f + 0.2125f;
            break;
        }
        break;
    case WM_LBUTTONUP: {                // the minutes' slider pressed: its halves
        if (DAT_00745420 == 3)
            break;
        Class_0073b520 *tabs = (Class_0073b520 *)window->outermost()->FUN_0062a140(0x4ee);
        if (!DAT_00759ea8 || !tabs || tabs->field_90 != 2)
            break;
        Class_0073b1bc *page = tabs->page(2);
        Class_0073c8d0 *minutes = page->FUN_0062a140(0x95c);
        if (!minutes)
            break;
        POINT point = { LOWORD(param), HIWORD(param) };
        RECT less = minutes->field_20;
        RECT more = minutes->field_20;
        less.top = more.top + (more.bottom - more.top) / 2;
        more.bottom = less.top;
        if (PtInRect(&less, point)) {
            if (DAT_00759ea8->field_a8 > 1)
                DAT_00759ea8->field_a8--;
        } else if (PtInRect(&more, point)) {
            if (DAT_00759ea8->field_a8 < 20)
                DAT_00759ea8->field_a8++;
        }
        Class_0073b264 *saves = button(page, 0x574);
        if (saves) {
            Text text;
            FUN_00407fa0(&text, DAT_00740d9c, DAT_00759ea8->field_a8);
            saves->FUN_0062b8c0(&text);
        }
        break;
    }
    case WM_LBUTTONDBLCLK:              // a command's line: its key is waited for
        if (id == 0x537 || id == 0x51b) {
            Class_0073b8b0 *names = list(window, 0x537);
            Class_0073b8b0 *keys = list(window, 0x51b);
            int line = names->selection();
            if (line != -1 && !DAT_00759ed4)
                FUN_004090d0(names, keys, line);
        }
        break;
    }
    return FUN_00629760(window, message, id, param);
}

// The name the index has for a file, or 0 without one
static __forceinline const char *title_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        ((Type_006cde90 &)entry.field_14).FUN_006cde90();
        entry.field_c.destroy();
        return 0;
    }
    const char *title = entry.field_c.chars();
    entry.FUN_00408670();
    return title;
}

// The box of the interface's schemes filled, by the files there are; the one
// in use selected
extern "C" void __stdcall FUN_00408150(Class_0073b1bc *page, Class_0072b680 *schemes)
{
    char text[256];
    Type_006fe590 file;
    file.init();
    Type_006fe590 pattern;
    pattern.init();
    Type_006fe590 key;
    key.init();
    Class_0073b744 *box = (Class_0073b744 *)page->FUN_0062a140(0x4eb);
    LSType_00715ff0 title;
    title.init();
    int current = 0;
    Class_0073d17c files;
    files.FUN_006fff60();
    unsigned length = LoadStringA(DAT_00a6a104, 0x160d, text, 255);
    assign_text(pattern, text, length);
    int start = pattern.FUN_006ff540('\\', -1) + 1;
    if (schemes->field_8 > 0) {
        FUN_006ffd10(schemes->field_4, schemes->field_8);
        schemes->field_8 = 0;
    }
    int search = DAT_00759f58.FUN_006fcd00(pattern.chars(), &file);
    if (search < 0) {
        files.FUN_00409700();
    } else {
        do {
            if (!value_of(file.chars()))
                files.add(file.chars());
        } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
        DAT_00759f58.FUN_006fd2d0(search);
        files.FUN_007003d0(1);
        for (int i = 0; i < files.field_8; i++) {
            const char *its_title = title_of(files.field_4[i].chars());
            key.assign(its_title);
            look_up_text(&title, key.chars());
            box->field_6c->add_last(title.chars());
            Type_006fe590 part;
            Type_006fe590 *found = &files.field_4[i];
            file.ref(found->FUN_006ff3b0(&part, start, found->FUN_006ff540('.', -1) - start));
            part.release();
            Type_006fe590 scheme;
            scheme.copy(&file);
            schemes->add(scheme);
            scheme.release();
            if (!strcmp(file.chars(), DAT_00789db0.chars()))
                current = i;
        }
        box->FUN_006391b0(current);
        files.destruct();
    }
    title.destroy();
    key.destroy();
    pattern.destroy();
    file.release();
}
