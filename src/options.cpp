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
#include "gamestate.h"

// An array of strings again, with a vtable of its own
class Class_0072b680 : public Class_0072b690 {
public:
    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_strings(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }
    Class_0072b680 *FUN_006fd800(unsigned flags);   // slot 3: the deleting destructor
    __forceinline void add(const ByteText &text)        // MFC's Add, of one given by value
    {
        ByteText given;
        given.copy(&text);
        int index = count;
        if (index >= count)
            FUN_004095a0(index + 1, -1, 1);
        elements[index].ref(&given);
        given.release();
    }
};

Class_0072b680 *Class_0072b680::FUN_006fd800(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The slider between the saves of its own: a press on it tells the options'
// window where
class Class_0072b5c4 : public ScrollBar {
public:
    __forceinline Class_0072b5c4() { construct(); }
    __forceinline void construct();
    Class_0072b5c4 *FUN_00408080(unsigned flags);   // slot 0: the deleting destructor
    int FUN_00404920(int x, int y, int keys);       // slot 21: a press

    static const Vftable vftable;
};

extern "C" void __stdcall FUN_00404960(Options *options);
extern "C" void __stdcall FUN_00404db0(Options *options);
extern "C" int __stdcall FUN_00405520(Dialog *window, unsigned message, int id, int param);
extern "C" void __cdecl FUN_00407fa0(WideText *out, const char *key, ...);
extern "C" void __stdcall FUN_00408150(Dialog *page, Class_0072b680 *schemes);
extern "C" void __stdcall FUN_00408730(Dialog *window, Options *options);
extern "C" void __stdcall FUN_004088b0(Dialog *window, Options *options);
extern "C" void __stdcall assign_pressed_key(Dialog *window, Options *options, int key);
extern "C" void __stdcall FUN_004090d0(ListControl *names, ListControl *keys, int line);
extern "C" void __stdcall FUN_00409190(ListControl *names, ListControl *keys,
                                       Options *options, int place, int line);

// --- the settings -----------------------------------------------------------

extern "C" int DAT_007501c0;            // the lamps' spots are drawn (Graph.Mesh.Spots)
extern "C" int g_shadows_on;
extern "C" int DAT_007501c8;
extern "C" int DAT_009db87c;            // which bars a unit has when it's selected: this, armour,
extern "C" int DAT_009db880;
extern "C" int DAT_009db884;            // ammunition,
extern "C" int DAT_009db888;
extern "C" int DAT_009db88c;
extern "C" int DAT_009db890;            // hit points
extern "C" int LSDAT_009fca4c;          // and one of Lost Souls' own
extern "C" int DAT_009db8dc;            // the sides' colours aren't lit:
extern "C" Texture *DAT_009db898;           // the second texture of them,
extern "C" Texture *DAT_009db89c;           // and the first
extern "C" float DAT_009dd078;          // the gamma: blue,
extern "C" float DAT_009dd07c;          // green,
extern "C" float DAT_009dd080;          // red
extern "C" float DAT_007518c4;          // the least distance drawn
extern "C" float DAT_007510ac;          // the camera's greatest distance
extern "C" float DAT_007510b4;          // and how it follows the slope
extern "C" float DAT_007510b8;
extern "C" float DAT_007510bc;
extern "C" int DAT_009dcd84;
extern "C" Type_00752078 g_panels_shown;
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
extern "C" int g_screen_width;          // the screen's width
extern "C" int g_screen_height;         // and height
extern "C" ByteText DAT_00789db0;       // the name of the player's race's scheme
extern "C" const char DAT_00740cdc[];   // the schemes' names: the old one,
extern "C" const char DAT_00740ccc[];   // and what takes its place
extern "C" HINSTANCE g_instance;        // the texts' module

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
extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);

// What the settings are, taken
extern "C" void __stdcall FUN_00404960(Options *options)
{
    memset(options, 0, sizeof *options);
    options->graphics_bits = 0;
    if (FUN_006189a0(7))
        options->graphics_bits |= 8;
    if (FUN_006189a0(8))
        options->graphics_bits |= 0x10;
    if (FUN_006189a0(0))
        options->graphics_bits |= 0x80;
    if (FUN_006189a0(1))
        options->graphics_bits |= 0x100;
    if (FUN_006189a0(9))
        options->graphics_bits |= 4;
    if (FUN_006189a0(10))
        options->graphics_bits |= 0x40;
    if (FUN_006189a0(13))
        options->graphics_bits |= 0x1000;
    if (DAT_009db8dc)
        options->graphics_bits |= 0x2000;
    if (g_shadows_on)
        options->graphics_bits |= 0x20;
    if (DAT_007501c0)
        options->graphics_bits |= 0x400;
    if (DAT_007518cc == 1)
        options->graphics_bits |= 1;
    else if (DAT_007518cc == 2)
        options->graphics_bits |= 2;
    options->field_4 = DAT_009dd080;
    options->field_8 = DAT_009dd07c;
    options->field_c = DAT_009dd078;
    options->field_10 = DAT_00a30868.parts[0];
    options->field_14 = (int)DAT_007518c4;
    options->field_18 = DAT_007510ac;
    options->interface_bits = 0;
    strcpy(options->field_6c, DAT_00789db0.chars());
    if (!(g_panels_shown.bits & 8))
        options->interface_bits |= 0x10;
    if (g_panels_shown.bits & 4)
        options->interface_bits |= 0x20;
    options->field_24 = g_panels_shown.bits & 3;
    if (g_panels_shown.bits & 0x40000)
        options->interface_bits |= 4;
    if (g_panels_shown.bits & 0x80000)
        options->interface_bits |= 1;
    if (DAT_00746574)
        options->interface_bits |= 0x80;
    if (DAT_009dcd84)
        options->interface_bits |= 2;
    options->field_28 = DAT_0075207c;
    options->field_2c = DAT_00752080;
    options->shown_in_game = 0;
    if (DAT_009db890)
        options->shown_in_game |= 1;
    if (DAT_009db88c)
        options->shown_in_game |= 2;
    if (DAT_009db888)
        options->shown_in_game |= 4;
    if (DAT_009db884)
        options->shown_in_game |= 8;
    if (DAT_009db880)
        options->shown_in_game |= 0x10;
    if (DAT_009db87c)
        options->shown_in_game |= 0x20;
    if (LSDAT_009fca4c)
        options->shown_in_game |= 0x800000;
    if (FUN_004911e0() == 1)
        options->shown_in_game |= 0x100;
    if (DAT_007501c8)
        options->shown_in_game |= 0x40;
    if (DAT_00746578)
        options->shown_in_game |= 0x200;
    if (DAT_007466b4)
        options->shown_in_game |= 0x400;
    if (DAT_0078144c)
        options->shown_in_game |= 0x800;
    if (g_items_have_tips)
        options->shown_in_game |= 0x1000;
    if (FUN_004912b0())
        options->shown_in_game |= 0x40000;
    else if (FUN_00491380())
        options->shown_in_game |= 0x20000;
    else
        options->shown_in_game &= ~0x60000;
    if (FUN_004913a0())
        options->shown_in_game |= 0x4000;
    if (FUN_004913c0())
        options->shown_in_game |= 0x8000;
    if (FUN_004913e0())
        options->shown_in_game |= 0x10000;
    if (DAT_00745424)
        options->shown_in_game |= 0x80000;
    options->field_a8 = DAT_00745428;
    if (DAT_00746588)
        options->shown_in_game |= 0x100000;
    if (DAT_0074658c)
        options->shown_in_game |= 0x200000;
    if (FUN_00491400())
        options->shown_in_game |= 0x400000;
    options->field_34 = DAT_00752088;
    options->field_38 = LSDAT_00771060;
    options->field_3c = g_ticks_a_second;
    options->field_64 = LSDAT_00771764;
    if (LSDAT_00a6038c)
        options->interface_bits |= 0x100;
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
        options->keys[i].field_0 = 1;
        if (!DAT_0075eb70[i].field_0) {
            options->keys[i].field_4 = DAT_007422a8[i].field_c;
            options->keys[i].field_8 = DAT_007422a8[i].field_10;
        } else {
            options->keys[i].field_4 = DAT_0075eb70[i].field_4;
            options->keys[i].field_8 = DAT_0075eb70[i].field_8;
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

static __forceinline void set_options_gamma(Options *options)
{
    if (options->field_4 >= 0.1f && options->field_8 >= 0.1f && options->field_c >= 0.1f)
        set_gamma(options->field_4, options->field_8, options->field_c);
}

static __forceinline void set_tunnels(float light)
{
    DAT_00a30868.parts[0] = light;
    DAT_00a30868.parts[1] = light;
    DAT_00a30868.parts[2] = light;
}

static __forceinline void set_music(int volume)
{
    DAT_00752678 = volume;
    DAT_0075267c = DAT_00752678 / 4;
}

// Options put into force
extern "C" void __stdcall FUN_00404db0(Options *options)
{
    if (options->graphics_bits & 1)
        FUN_00618840(1);
    else if (options->graphics_bits & 2)
        FUN_00618840(2);
    set_terrain(7, options->graphics_bits & 8);
    set_terrain(8, options->graphics_bits & 0x10);
    set_terrain(0, options->graphics_bits & 0x80);
    set_terrain(1, options->graphics_bits & 0x100);
    set_terrain(9, options->graphics_bits & 4);
    set_terrain(13, options->graphics_bits & 0x1000);
    DAT_009db8dc = options->graphics_bits & 0x2000;
    if (DAT_009db8dc) {
        DAT_009db89c->texture_flags |= 0x40;
        DAT_009db898->texture_flags |= 0x40;
    } else {
        DAT_009db89c->texture_flags &= ~0x40;
        DAT_009db898->texture_flags &= ~0x40;
    }
    set_terrain(10, options->graphics_bits & 0x40);
    g_shadows_on = (options->graphics_bits & 0x20) != 0;
    DAT_007501c0 = (options->graphics_bits & 0x400) != 0;
    set_options_gamma(options);
    set_tunnels(options->field_10);
    DAT_007518bc = 0.5f;
    DAT_007518c4 = (float)options->field_14;
    DAT_007510ac = options->field_18;
    if (g_game_state != GAME_EDITOR && options->interface_bits & 0x40) {
        FUN_0064f0f0(!(options->interface_bits & 0x10), options->field_24, options->interface_bits & 0x20);
        options->interface_bits &= ~0x40;
    }
    DAT_0075207c = options->field_28;
    DAT_00752080 = options->field_2c;
    if (options->interface_bits & 4)
        g_panels_shown.bits |= 0x40000;
    else
        g_panels_shown.bits &= ~0x40000;
    if (options->interface_bits & 1)
        g_panels_shown.bits |= 0x80000;
    else
        g_panels_shown.bits &= ~0x80000;
    DAT_00746574 = options->interface_bits & 0x80;
    if (options->interface_bits & 2) {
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
    if (options->interface_bits & 0x10000) {
        DAT_00789db0.assign(options->field_6c);
        if (DAT_00789db0.is(DAT_00740cdc) || DAT_00789db0.is(g_empty_text))
            DAT_00789db0.assign(DAT_00740ccc);
        if (g_game_state < GAME_NONE)
            FUN_0064edb0(g_screen_width, g_screen_height, DAT_00789db0.chars(), 0);
        options->interface_bits &= ~0x10000;
    }
    DAT_009db890 = options->shown_in_game & 1;
    DAT_009db88c = options->shown_in_game & 2;
    DAT_009db888 = options->shown_in_game & 4;
    DAT_009db884 = options->shown_in_game & 8;
    DAT_009db880 = options->shown_in_game & 0x10;
    DAT_009db87c = options->shown_in_game & 0x20;
    LSDAT_009fca4c = options->shown_in_game & 0x800000;
    FUN_004911d0((options->shown_in_game & 0x100) != 0);
    DAT_007501c8 = (options->shown_in_game & 0x40) != 0;
    DAT_00746578 = options->shown_in_game & 0x200;
    DAT_007466b4 = options->shown_in_game & 0x400;
    DAT_0078144c = options->shown_in_game & 0x800;
    g_items_have_tips = options->shown_in_game & 0x1000;
    FUN_00491390(options->shown_in_game & 0x4000);
    FUN_004913b0(options->shown_in_game & 0x8000);
    FUN_004913d0(options->shown_in_game & 0x10000);
    if (options->shown_in_game & 0x40000) {
        FUN_004911f0(1);
        FUN_004912c0(0);
    } else if (options->shown_in_game & 0x20000) {
        FUN_004911f0(0);
        FUN_004912c0(1);
    } else {
        FUN_004911f0(0);
        FUN_004912c0(0);
    }
    DAT_00745424 = options->shown_in_game & 0x80000;
    DAT_00745428 = options->field_a8;
    if (DAT_00745428 <= 0)
        DAT_00745428 = 5;
    DAT_00746588 = options->shown_in_game & 0x100000;
    DAT_0074658c = options->shown_in_game & 0x200000;
    FUN_004913f0(options->shown_in_game & 0x400000);
    FUN_0065a8e0(options->field_3c);
    DAT_00752088 = options->field_34;
    LSDAT_00771060 = options->field_38;
    LSDAT_00771764 = options->field_64;
    LSDAT_00a6038c = options->interface_bits & 0x100;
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
        if (g_game_state < GAME_NONE && g_interface)
            g_interface->FUN_004865d0(options->field_5c);
        else
            FUN_0069ed10(options->field_5c);
    }
    if (DAT_00a3e9d0 != options->field_60) {
        if (g_game_state < GAME_NONE && g_interface)
            g_interface->FUN_00486640(options->field_60);
        else
            DAT_00a3e9d0 = options->field_60;
    }
    DAT_00a3e46c = options->field_68;
    for (int i = 0; i < 210; i++)
        DAT_0075eb70[i] = options->keys[i];
}

// Read with a player, and put into force: the panels are placed anew and the
// scheme is loaded
extern "C" void __stdcall FUN_004080b0(Stream *stream)
{
    Options options;
    stream->read(&options, sizeof options);
    if (stream->good()) {
        options.interface_bits |= 0x10040;
        if (options.field_5c > 50)
            options.field_5c = 50;
        FUN_00404db0(&options);
    }
}

// Written with one
extern "C" void __stdcall FUN_00408120(Stream *stream)
{
    Options options;
    FUN_00404960(&options);
    stream->write(&options, sizeof options);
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
extern "C" Options *g_options; // the options the window has
extern "C" Class_0072b680 DAT_00759eb0; // the interface's schemes, by the box's lines
extern "C" BYTE DAT_00759ec4;           // whether it has been made
extern "C" int DAT_00759ec8;            // the window has paused the game
extern "C" int DAT_00759ecc;            // it was closed by its button to accept
extern "C" int DAT_00759ed0;            // the gamma has been moved
extern "C" int DAT_00759ed4;            // a line's key is waited for
extern "C" int DAT_00759ed8;            // the keys have been changed
extern "C" NumberArray DAT_00759e88; // the keys' page's commands
extern "C" int DAT_00740cc4;            // the place of the command it's for, or -1
extern "C" int DAT_00740cc8;            // and its line
extern "C" int LSDAT_0075eae0;          // 0: the warning is to be given

// The outermost window of one, by its parents
Window *Window::FUN_00408000()
{
    Window *window = this;
    while (window->parent())
        window = window->parent();
    return window;
}

// A text of the language table formatted (printf's)
extern "C" void __cdecl FUN_00407fa0(WideText *out, const char *key, ...)
{
    TAKE_ARGUMENTS(key)
    WideText format;
    format.init();
    look_up_text(&format, key);
    out->format_list(format.chars(), ARGUMENTS_AFTER(key));
    format.destroy();
}

extern "C" void __cdecl FUN_00408030()
{
    DAT_00759eb0.destruct();
}

__forceinline void Class_0072b5c4::construct()
{
    ScrollBar::construct();
    set_vftable(this, &vftable);
}

Class_0072b5c4 *Class_0072b5c4::FUN_00408080(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0072b5c4::FUN_00404920(int x, int y, int)
{
    return FUN_00405520((Dialog *)parent(), WM_LBUTTONUP, FUN_0062b320(),
                        MAKELONG(x, y));
}

// The window opened
extern "C" void FUN_004054b0()
{
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    if (window)
        window = window->FUN_00626db0(MAKEINTRESOURCE(0x3ca0), 0);
    Options *options = (Options *)allocate_cleared(sizeof(Options));
    FUN_00404960(options);
    window->set_procedure(FUN_00405520, ADDRESS_WORD(options), 1, 0);
    window->give_up();
}

// The controls of a page by their ids. Macros: what a control's given is
// worked out before the page is asked for it, as the original has it
#define button(page, id) ((Button *)(page)->control(id))
#define slider(page, id) ((Class_0073b690 *)(page)->control(id))

static __forceinline ListControl *list(Dialog *page, int id)
{
    return (ListControl *)page->control(id);
}

static __forceinline void hide(Dialog *page, int id)
{
    ((Control *)page->control(id))->set_shown(0);
}

static __forceinline Class_0073c5d0 *new_page(int resource)
{
    Class_0073c5d0 *page = (Class_0073c5d0 *)allocate_cleared(sizeof(Class_0073c5d0));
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
    if (button(window, 0x4fd)->is_checked()) {                                  \
        other += param - moved;                                                 \
        limit(other);                                                           \
        slider(window, other_id)->set_value(other);                             \
        third += param - moved;                                                 \
        limit(third);                                                           \
        slider(window, third_id)->set_value(third);                             \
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
static __forceinline void give_up_key(ListControl *names, ListControl *keys,
                                      Options *options)
{
    if (DAT_00759ed4) {
        FUN_00409190(names, keys, options, DAT_00740cc4, DAT_00740cc8);
        stop_waiting();
    }
}

// The window's messages
#pragma inline_depth(255)
// The pages' controls as the options are, and further down the options as the
// controls are
static __forceinline void fill_graphics_page(Dialog *page)
{
    button(page, 0x2418)->set_checked(g_options->graphics_bits & 0x80);
    button(page, 0x2419)->set_checked(g_options->graphics_bits & 0x100);
    button(page, 0x2414)->set_checked(g_options->graphics_bits & 8);
    button(page, 0x4ec)->set_checked(g_options->graphics_bits & 0x10);
    button(page, 0x4ed)->set_checked(g_options->graphics_bits & 1);
    button(page, 0x4ee)->set_checked(g_options->graphics_bits & 2);
    button(page, 0x4eb)->set_checked(g_options->graphics_bits & 4);
    button(page, 0x2417)->set_checked(g_options->graphics_bits & 0x400);
    button(page, 0x2415)->set_checked(g_options->graphics_bits & 0x20);
    button(page, 0x2416)->set_checked(g_options->graphics_bits & 0x40);
    button(page, 0x241b)->set_checked(g_options->graphics_bits & 0x1000);
    button(page, 0x241a)->set_checked(g_options->graphics_bits & 0x2000);
    slider(page, 0x4fa)->set_range(0, 255, 0);
    slider(page, 0x4fa)->set_value(g_options->field_14 > 255 ? 255
                                                                   : g_options->field_14);
    slider(page, 0x4fe)->set_range(10, 30, 0);
    slider(page, 0x4fe)->set_value((int)g_options->field_18);
    slider(page, 0x4fb)->set_range(0, 100, 0);
    slider(page, 0x4fb)->set_value((int)(g_options->field_10 * 100.0f));
}

// The gamma's three sliders, tied to begin with; hidden if the renderer has none
static __forceinline void fill_gamma(Dialog *window, Dialog *page)
{
    if (DAT_009dd0d8) {
        button(window, 0x4fd)->set_checked(1);
        slider(page, 0x4fc)->set_range(5, 100, 0);
        slider(page, 0x4fc)->set_value((int)(g_options->field_4 * 25.0f));
        slider(page, 0x495)->set_range(5, 100, 0);
        slider(page, 0x495)->set_value((int)(g_options->field_8 * 25.0f));
        slider(page, 0x496)->set_range(5, 100, 0);
        slider(page, 0x496)->set_value((int)(g_options->field_c * 25.0f));
        DAT_00759ea4 = (int)(g_options->field_4 * 25.0f);
        DAT_00759ea0 = (int)(g_options->field_8 * 25.0f);
        DAT_00759e9c = (int)(g_options->field_c * 25.0f);
    } else {
        hide(window, 0x598);
        hide(window, 0x4fc);
        hide(window, 0x495);
        hide(window, 0x496);
        hide(window, 0x4fd);
        hide(window, 0x4ff);
    }
}

static __forceinline void fill_interface_page(Dialog *page)
{
    if (g_options->interface_bits & 0x10)
        button(page, 0x2407)->set_checked(1);
    else
        button(page, 0x2408)->set_checked(1);
    if (g_options->interface_bits & 0x20)
        button(page, 0x2405)->set_checked(1);
    else
        button(page, 0x2406)->set_checked(1);
    switch (g_options->field_24) {
    case 0:
        button(page, 0x2401)->set_checked(1);
        break;
    case 1:
        button(page, 0x2402)->set_checked(1);
        break;
    case 2:
        button(page, 0x2403)->set_checked(1);
        break;
    case 3:
        button(page, 0x2404)->set_checked(1);
        break;
    }
    if (g_options->interface_bits & 4)
        button(page, 0x241e)->set_checked(1);
    if (g_options->interface_bits & 1)
        button(page, 0x241c)->set_checked(1);
    if (g_options->interface_bits & 2)
        button(page, 0x241d)->set_checked(1);
    slider(page, 0x4ec)->set_range(1, 16, 0);
    slider(page, 0x4ec)->set_value(g_options->field_28);
    slider(page, 0x4ea)->set_range(1, 600, 0);
    slider(page, 0x4ea)->set_value(g_options->field_2c);
}

static __forceinline void fill_game_page(Dialog *page)
{
    button(page, 0x240c)->set_checked(g_options->shown_in_game & 1);
    button(page, 0x240d)->set_checked(g_options->shown_in_game & 2);
    button(page, 0x240f)->set_checked(g_options->shown_in_game & 4);
    button(page, 0x2410)->set_checked(g_options->shown_in_game & 8);
    button(page, 0x2411)->set_checked(g_options->shown_in_game & 0x10);
    button(page, 0x240e)->set_checked(g_options->shown_in_game & 0x20);
    button(page, 0x2413)->set_checked(g_options->shown_in_game & 0x40);
    button(page, 0x59a)->set_checked(g_options->shown_in_game & 0x800000);
    if (g_options->shown_in_game & 0x100)
        button(page, 0x2415)->set_checked(1);
    else
        button(page, 0x2409)->set_checked(1);
    button(page, 0x2414)->set_checked(g_options->shown_in_game & 0x200);
    button(page, 0x2416)->set_checked(g_options->shown_in_game & 0x400);
    button(page, 0x2417)->set_checked(g_options->shown_in_game & 0x800);
    if (g_options->interface_bits & 0x80)
        button(page, 0x241f)->set_checked(1);
    if (g_options->shown_in_game & 0x1000)
        button(page, 0x2418)->set_checked(1);
    else
        button(page, 0x240a)->set_checked(1);
    if (g_options->shown_in_game & 0x40000)
        button(page, 0x570)->set_checked(1);
    else if (g_options->shown_in_game & 0x20000)
        button(page, 0x56f)->set_checked(1);
    else
        button(page, 0x56e)->set_checked(1);
    if (g_options->shown_in_game & 0x4000)
        button(page, 0x56d)->set_checked(1);
    if (g_options->shown_in_game & 0x8000)
        button(page, 0x419)->set_checked(1);
    if (g_options->shown_in_game & 0x10000)
        button(page, 0x41a)->set_checked(1);
}

static __forceinline void fill_controls_page(Dialog *page)
{
    slider(page, 0x2409)->set_range(5, 50, 0);
    slider(page, 0x2409)->set_value(g_options->field_3c);
    slider(page, 0x2409)->field_8c = 5;
    slider(page, 0x2409)->field_88 = 5;
    slider(page, 0x240a)->set_range(58, 240, 0);
    slider(page, 0x240a)->set_value((int)(g_options->field_34 * 100.0f + 0.5f));
    slider(page, 0x240b)->set_range(1, 16, 0);
    slider(page, 0x240b)->set_value((int)(g_options->field_38 * 4.0f + 0.5f));
    slider(page, 0x240c)->set_range(1, 100, 0);
    slider(page, 0x240c)->set_value((int)(g_options->field_64 * 26.6f - 5.6f));
    button(page, 0x240d)->set_checked(g_options->interface_bits & 0x100);
}

static __forceinline void fill_sound_page(Dialog *page)
{
    slider(page, 0x4f4)->set_range(0, 255, 0);
    slider(page, 0x4f4)->set_value(g_options->field_44);
    slider(page, 0x4f5)->set_range(0, 255, 0);
    slider(page, 0x4f5)->set_value(g_options->field_48);
    slider(page, 0x4f6)->set_range(0, 255, 0);
    slider(page, 0x4f6)->set_value(g_options->field_4c);
    slider(page, 0x4f7)->set_range(0, 255, 0);
    slider(page, 0x4f7)->set_value(g_options->field_50);
    slider(page, 0x4fa)->set_range(0, 255, 0);
    slider(page, 0x4fa)->set_value(g_options->field_54);
    slider(page, 0x4fd)->set_range(0, 255, 0);
    slider(page, 0x4fd)->set_value(g_options->field_58);
    button(page, 0x4f9)->set_checked(g_options->field_40 & 2);
    button(page, 0x4fc)->set_checked(g_options->field_40 & 4);
    button(page, 0x4fe)->set_checked(g_options->field_40 & 8);
    button(page, 0x555)->set_checked(g_options->field_68 & 1);
    button(page, 0x4fb)->set_checked(g_options->field_68 & 2);
}

static __forceinline void take_graphics_page(Dialog *window, Dialog *page)
{
    g_options->graphics_bits = 0;
    if (button(page, 0x2418)->is_checked())
        g_options->graphics_bits |= 0x80;
    if (button(page, 0x2419)->is_checked())
        g_options->graphics_bits |= 0x100;
    if (button(page, 0x2414)->is_checked())
        g_options->graphics_bits |= 8;
    if (button(page, 0x4ec)->is_checked())
        g_options->graphics_bits |= 0x10;
    if (button(page, 0x4ed)->is_checked())
        g_options->graphics_bits |= 1;
    if (button(page, 0x4ee)->is_checked())
        g_options->graphics_bits |= 2;
    if (button(page, 0x4eb)->is_checked())
        g_options->graphics_bits |= 4;
    if (button(page, 0x2417)->is_checked())
        g_options->graphics_bits |= 0x400;
    if (button(page, 0x2415)->is_checked())
        g_options->graphics_bits |= 0x20;
    if (button(page, 0x2416)->is_checked())
        g_options->graphics_bits |= 0x40;
    if (button(page, 0x241b)->is_checked())
        g_options->graphics_bits |= 0x1000;
    if (button(page, 0x241a)->is_checked())
        g_options->graphics_bits |= 0x2000;
    g_options->field_14 = slider(window, 0x4fa)->field_98;
    g_options->field_18 = (float)slider(window, 0x4fe)->field_98;
    g_options->field_10 = slider(window, 0x4fb)->field_98 * 0.01f;
}

static __forceinline void take_controls_page(Dialog *page)
{
    g_options->field_3c = slider(page, 0x2409)->field_98;
    g_options->field_34 = slider(page, 0x240a)->field_98 * 0.01f;
    g_options->field_38 = slider(page, 0x240b)->field_98 * 0.25f;
    g_options->field_64 = slider(page, 0x240c)->field_98 * 0.0375f + 0.2125f;
    if (button(page, 0x240d)->is_checked())
        g_options->interface_bits |= 0x100;
}

// The options in force; what was shown with the old ones made anew
static __forceinline void put_into_force()
{
    FUN_00404db0(g_options);
    if (DAT_00759ed8 && !(g_options->interface_bits & 0x40)
        && !(g_options->interface_bits & 0x10000) && g_game_state < GAME_NONE)
        FUN_006501e0();
    View *view = view_by_index(-1);
    int level = view && view->cameras[view->camera_index]
        ? g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_88
        : 0;
    FUN_0066c290(view_by_index(-1) == g_views[0], level);
}

static __forceinline void set_first_gamma(Dialog *window)
{
    DAT_00759ea4 = DAT_00759ea0 = DAT_00759e9c = 25;
    slider(window, 0x4fc)->set_value(DAT_00759ea4);
    slider(window, 0x495)->set_value(DAT_00759ea0);
    slider(window, 0x496)->set_value(DAT_00759e9c);
    set_gamma(1.0f, 1.0f, 1.0f);
}

// The interface's scheme chosen
static __forceinline void take_scheme(Dialog *page)
{
    int line = ((ComboBox *)page->control(0x4eb))->list->selection();
    if (line != -1 && line < DAT_00759eb0.count) {
        strcpy(g_options->field_6c, DAT_00759eb0.elements[line].chars());
        if (strcmp(g_options->field_6c, DAT_00789db0.chars()))
            g_options->interface_bits |= 0x10000;
    }
}

// Cancelled: what was set while the window was open as it was
static __forceinline void put_back()
{
    set_options_gamma(g_options);
    LSDAT_00771764 = g_options->field_64;
    set_tunnels(g_options->field_10);
    set_music(g_options->field_44);
}

// A line selected in one of the keys' lists: the same in the other
static __forceinline void select_same_line(Dialog *window, int id)
{
    if (id == 0x51b) {
        Options *options = g_options;
        ListControl *names = list(window, 0x537);
        ListControl *keys = list(window, 0x51b);
        names->select_line(keys->selection());
        give_up_key(names, keys, options);
    } else if (id == 0x537) {
        Options *options = g_options;
        ListControl *names = list(window, 0x537);
        ListControl *keys = list(window, 0x51b);
        keys->select_line(names->selection());
        give_up_key(names, keys, options);
    }
}

// The sliders' gamma, once in a while
static __forceinline void apply_moved_gamma()
{
    if (DAT_00759ed0) {
        set_gamma(DAT_00759ea4 * 0.04f, DAT_00759ea0 * 0.04f, DAT_00759e9c * 0.04f);
        DAT_00759ed0 = 0;
    }
}

// The message for a camera set further away than 16, once
static __forceinline void warn_of_camera()
{
    if (!LSDAT_0075eae0) {
        LSDAT_0075eae0 = -1;
        Text text;
        look_up_text(&text, LSDAT_0075eb08);
        show_message_box(text.chars(), 0, 0, 0, 0, 0, 0);
    }
}

// A command's line: the next key pressed is given to it
static __forceinline void wait_for_key(Dialog *window, int id)
{
    if (id == 0x537 || id == 0x51b) {
        ListControl *names = list(window, 0x537);
        ListControl *keys = list(window, 0x51b);
        int line = names->selection();
        if (line != -1 && !DAT_00759ed4)
            FUN_004090d0(names, keys, line);
    }
}

extern "C" int __stdcall FUN_00405520(Dialog *window, unsigned message, int id, int param)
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
        g_options = WORD_ADDRESS(Options *, param);
        TabControl *tabs = (TabControl *)window->control(0x4ee);
        Text name;
        look_up_text(&name, DAT_00740dfc);
        Class_0073c5d0 *page = new_page(0x454);
        if (!tabs->insert_page(0, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_graphics_page(page);
        fill_gamma(window, page);

        look_up_text(&name, DAT_00740ddc);
        page = new_page(0x3ca1);
        if (!tabs->insert_page(1, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_interface_page(page);
        FUN_00408150(page, &DAT_00759eb0);

        int index = 2;
        if (g_game_state != GAME_EDITOR) {
            look_up_text(&name, DAT_00740dbc);
            page = new_page(0x3c9f);
            index = 3;
            if (!tabs->insert_page(2, page, name.chars(), 0))
                return 0;
            page->give_up();
            fill_game_page(page);
            Button *saves = button(page, 0x574);
            if (saves) {
                if (g_options->shown_in_game & 0x80000)
                    saves->set_checked(1);
                Text text;
                FUN_00407fa0(&text, DAT_00740d9c, g_options->field_a8);
                saves->set_text(&text);
                // The minutes' slider after the longest text
                FUN_00407fa0(&text, DAT_00740d9c, 88);
                RECT rect = saves->screen_place;
                SIZE size = measure_text(text.chars(), 0, g_looks[2]->found_font_let_go(0),
                                         -1, 0);
                int wide = abs(g_looks[10]->width);
                int high = abs(g_looks[10]->height);
                rect.left += size.cx + 10;
                rect.right = rect.left + wide;
                rect.top += (rect.bottom - rect.top - high) / 2;
                rect.bottom = rect.top + high;
                Class_0072b5c4 *minutes = (Class_0072b5c4 *)allocate_cleared(sizeof(Class_0072b5c4));
                if (minutes)
                    minutes->construct();
                minutes->FUN_006301f0(0x90000001, &rect, page, 0x95c, 0);
                minutes->enable(0);
            }
            button(page, 0x575)->set_checked(g_options->shown_in_game & 0x100000);
            button(page, 0x577)->set_checked(g_options->shown_in_game & 0x200000);
            button(page, 0x2419)->set_checked(g_options->shown_in_game & 0x400000);
        }

        DAT_00740cc4 = -1;
        DAT_00740cc8 = -1;
        DAT_00759ed4 = 0;
        DAT_00759ed8 = 0;
        if (DAT_00759e88.count > 0)
            DAT_00759e88.count = 0;
        look_up_text(&name, DAT_00740d3c);
        page = new_page(0x3ca9);
        if (!tabs->insert_page(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        FUN_00408730(page, g_options);

        look_up_text(&name, DAT_00740d20);
        page = new_page(0x3ca2);
        if (!tabs->insert_page(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_controls_page(page);

        if (g_game_state != GAME_EDITOR) {
            look_up_text(&name, DAT_00740d04);
            page = new_page(0x3ca4);
            if (!tabs->insert_page(index++, page, name.chars(), 0))
                return 0;
            page->give_up();
            fill_sound_page(page);
        }
        if (g_game_state == 2) {
            look_up_text(&name, DAT_00740ce8);
            page = new_page(0x3ca3);
            if (!tabs->insert_page(index++, page, name.chars(), 0))
                return 0;
            page->give_up();
            slider(page, 0x4f9)->set_range(2, 50, 0);
            slider(page, 0x4f9)->set_value(g_options->field_5c);
            hide(page, 0x414);
        }
        tabs->FUN_00639e80(0);
        if (!is_paused()) {
            DAT_00759ec8 = 1;
            pause_game(1);
        } else {
            DAT_00759ec8 = 0;
        }
        break;
    }
    case 2:                             // closed
        if (DAT_00759ecc) {
            put_into_force();
        }
        deallocate(g_options);
        FUN_00553750();
        stop_waiting();
        DAT_00759ed8 = 0;
        if (DAT_00759e88.count > 0)
            DAT_00759e88.count = 0;
        if (DAT_00759ec8) {
            DAT_00759ec8 = 0;
            pause_game(0);
        }
        break;
    case 0:                             // a button
        switch (id) {
        case 0x4ff:                     // the gamma as it was at first
            set_first_gamma(window);
            break;
        case 0x538:
            FUN_004088b0(window, g_options);
            break;
        case IDOK: {
            DAT_00759ecc = 1;
            TabControl *tabs = (TabControl *)window->control(0x4ee);
            Dialog *page = tabs->page(0);
            take_graphics_page(window, page);
            if (DAT_009dd0d8) {
                g_options->field_4 = slider(window, 0x4fc)->field_98 * 0.04f;
                g_options->field_8 = slider(window, 0x495)->field_98 * 0.04f;
                g_options->field_c = slider(window, 0x496)->field_98 * 0.04f;
            }

            int index = 2;
            page = tabs->page(1);
            DWORD before = g_options->interface_bits;
            g_options->interface_bits = 0;
            if (button(page, 0x2407)->is_checked())
                g_options->interface_bits |= 0x10;
            if (button(page, 0x2405)->is_checked())
                g_options->interface_bits |= 0x20;
            if ((before ^ g_options->interface_bits) & 0x30)
                g_options->interface_bits |= 0x40;
            int place = g_options->field_24;
            if (button(page, 0x2401)->is_checked())
                g_options->field_24 = 0;
            else if (button(page, 0x2402)->is_checked())
                g_options->field_24 = 1;
            else if (button(page, 0x2403)->is_checked())
                g_options->field_24 = 2;
            else
                g_options->field_24 = 3;
            if (place != g_options->field_24)
                g_options->interface_bits |= 0x40;
            if (button(page, 0x241e)->is_checked())
                g_options->interface_bits |= 4;
            if (button(page, 0x241c)->is_checked())
                g_options->interface_bits |= 1;
            if (button(page, 0x241d)->is_checked())
                g_options->interface_bits |= 2;
            g_options->field_28 = slider(page, 0x4ec)->field_98;
            g_options->field_2c = slider(page, 0x4ea)->field_98;
            take_scheme(page);

            if (g_game_state != GAME_EDITOR) {
                page = tabs->page(index++);
                g_options->shown_in_game = 0;
                if (button(page, 0x240c)->is_checked())
                    g_options->shown_in_game |= 1;
                if (button(page, 0x240d)->is_checked())
                    g_options->shown_in_game |= 2;
                if (button(page, 0x240f)->is_checked())
                    g_options->shown_in_game |= 4;
                if (button(page, 0x2410)->is_checked())
                    g_options->shown_in_game |= 8;
                if (button(page, 0x2411)->is_checked())
                    g_options->shown_in_game |= 0x10;
                if (button(page, 0x240e)->is_checked())
                    g_options->shown_in_game |= 0x20;
                if (button(page, 0x2413)->is_checked())
                    g_options->shown_in_game |= 0x40;
                if (button(page, 0x59a)->is_checked())
                    g_options->shown_in_game |= 0x800000;
                if (button(page, 0x2415)->is_checked())
                    g_options->shown_in_game |= 0x100;
                if (button(page, 0x2414)->is_checked())
                    g_options->shown_in_game |= 0x200;
                if (button(page, 0x2416)->is_checked())
                    g_options->shown_in_game |= 0x400;
                if (button(page, 0x2417)->is_checked())
                    g_options->shown_in_game |= 0x800;
                if (button(page, 0x2418)->is_checked())
                    g_options->shown_in_game |= 0x1000;
                if (button(page, 0x241f)->is_checked())
                    g_options->interface_bits |= 0x80;
                if (button(page, 0x570)->is_checked())
                    g_options->shown_in_game |= 0x40000;
                else if (button(page, 0x56f)->is_checked())
                    g_options->shown_in_game |= 0x20000;
                else
                    g_options->shown_in_game &= ~0x60000;
                if (button(page, 0x56d)->is_checked())
                    g_options->shown_in_game |= 0x4000;
                if (button(page, 0x419)->is_checked())
                    g_options->shown_in_game |= 0x8000;
                if (button(page, 0x41a)->is_checked())
                    g_options->shown_in_game |= 0x10000;
                if (button(page, 0x574)->is_checked())
                    g_options->shown_in_game |= 0x80000;
                if (button(page, 0x575)->is_checked())
                    g_options->shown_in_game |= 0x100000;
                if (button(page, 0x577)->is_checked())
                    g_options->shown_in_game |= 0x200000;
                if (button(page, 0x2419)->is_checked())
                    g_options->shown_in_game |= 0x400000;
            }

            index++;                    // the page of keys, whose changes are in already
            page = tabs->page(index++);
            take_controls_page(page);

            if (g_game_state != GAME_EDITOR) {
                page = tabs->page(index++);
                g_options->field_40 = 0;
                g_options->field_44 = slider(page, 0x4f4)->field_98;
                g_options->field_48 = slider(page, 0x4f5)->field_98;
                g_options->field_4c = slider(page, 0x4f6)->field_98;
                g_options->field_50 = slider(page, 0x4f7)->field_98;
                g_options->field_54 = slider(page, 0x4fa)->field_98;
                g_options->field_58 = slider(page, 0x4fd)->field_98;
                if (button(page, 0x4f9)->is_checked())
                    g_options->field_40 |= 2;
                if (button(page, 0x4fc)->is_checked())
                    g_options->field_40 |= 4;
                if (button(page, 0x4fe)->is_checked())
                    g_options->field_40 |= 8;
                g_options->field_68 = 0;
                if (button(page, 0x555)->is_checked())
                    g_options->field_68 |= 1;
                if (button(page, 0x4fb)->is_checked())
                    g_options->field_68 |= 2;
            }
            if (g_game_state == 2) {
                page = tabs->page(index);
                g_options->field_5c = slider(page, 0x4f9)->field_98;
            }
            window->close(-1);
            break;
        }
        case IDCANCEL:                  // what was set while it was open as it was
            DAT_00759ecc = 0;
            put_back();
            window->close(-1);
            break;
        }
        break;
    case 0x11:                          // a line of the keys' lists selected: the other's too
        select_same_line(window, id);
        break;
    case WM_KEYUP: {
        int page = 3;
        if (g_game_state == GAME_EDITOR)
            page = 2;
        if (((TabControl *)window->outermost()->control(0x4ee))->page_index == page)
            assign_pressed_key(window, g_options, param & 0xff);
        break;
    }
    case WM_TIMER:
        apply_moved_gamma();
        warn_of_camera();
        break;
    case WM_VSCROLL:                    // the keys' lists scrolled: the other too
        if (id == 0x537) {
            Options *options = g_options;
            ListControl *names = list(window, 0x537);
            ListControl *keys = list(window, 0x51b);
            if (names->first_line != -1)
                keys->scroll_to(names->first_line);
            give_up_key(names, keys, options);
            break;
        }
        if (id == 0x51b) {
            Options *options = g_options;
            ListControl *names = list(window, 0x537);
            ListControl *keys = list(window, 0x51b);
            if (keys->first_line != -1)
                names->scroll_to(keys->first_line);
            give_up_key(names, keys, options);
            break;
        }
        if (id == 0x4fe) {
            if (slider(window, 0x4fe)->field_98 > 16 && !(g_options->interface_bits & 0x20000)) {
                g_options->interface_bits |= 0x20000;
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
        if (g_game_state == GAME_EDITOR)
            break;
        TabControl *tabs = (TabControl *)window->outermost()->control(0x4ee);
        if (!g_options || !tabs || tabs->page_index != 2)
            break;
        Dialog *page = tabs->page(2);
        Window *minutes = page->control(0x95c);
        if (!minutes)
            break;
        POINT point = { LOWORD(param), HIWORD(param) };
        RECT less = minutes->screen_place;
        RECT more = minutes->screen_place;
        less.top = more.top + (more.bottom - more.top) / 2;
        more.bottom = less.top;
        if (PtInRect(&less, point)) {
            if (g_options->field_a8 > 1)
                g_options->field_a8--;
        } else if (PtInRect(&more, point)) {
            if (g_options->field_a8 < 20)
                g_options->field_a8++;
        }
        Button *saves = button(page, 0x574);
        if (saves) {
            Text text;
            FUN_00407fa0(&text, DAT_00740d9c, g_options->field_a8);
            saves->set_text(&text);
        }
        break;
    }
    case WM_LBUTTONDBLCLK:              // a command's line: its key is waited for
        wait_for_key(window, id);
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}

// The name the index has for a file, or 0 without one
static __forceinline const char *title_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        ((HeldReference &)entry.archive_id).FUN_006cde90();
        entry.entry_name.destroy();
        return 0;
    }
    const char *title = entry.entry_name.chars();
    entry.destruct();
    return title;
}

// The box of the interface's schemes filled, by the files there are; the one
// in use selected
extern "C" void __stdcall FUN_00408150(Dialog *page, Class_0072b680 *schemes)
{
    char text[256];
    ByteText file;
    file.init();
    ByteText pattern;
    pattern.init();
    ByteText key;
    key.init();
    ComboBox *box = (ComboBox *)page->control(0x4eb);
    WideText title;
    title.init();
    int current = 0;
    ByteTextArray files;
    files.FUN_006fff60();
    unsigned length = LoadStringA(g_instance, 0x160d, text, 255);
    assign_text(pattern, text, length);
    int start = pattern.find('\\', -1) + 1;
    if (schemes->count > 0) {
        destruct_strings(schemes->elements, schemes->count);
        schemes->count = 0;
    }
    int search = g_index.find_first(pattern.chars(), &file);
    if (search < 0) {
        files.FUN_00409700();
    } else {
        do {
            if (!value_of(file.chars()))
                files.add(file.chars());
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
        files.FUN_007003d0(1);
        for (int i = 0; i < files.count; i++) {
            const char *its_title = title_of(files.elements[i].chars());
            key.assign(its_title);
            look_up_text(&title, key.chars());
            box->list->add_last(title.chars());
            ByteText part;
            ByteText *found = &files.elements[i];
            file.ref(found->middle(&part, start, found->find('.', -1) - start));
            part.release();
            ByteText scheme;
            scheme.copy(&file);
            schemes->add(scheme);
            scheme.release();
            if (!strcmp(file.chars(), DAT_00789db0.chars()))
                current = i;
        }
        box->select_line(current);
        files.destruct();
    }
    title.destroy();
    key.destroy();
    pattern.destroy();
    file.release();
}
