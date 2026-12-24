// The game's own map editor (state 3 of src/state.h): the game object it
// plays with, Class_0073cd9c, and what its files share.
#ifndef E2150_EDITOR_H
#define E2150_EDITOR_H

#include <windows.h>
#include "game.h"
#include "views.h"
#include "menu.h"
#include "dialog.h"
#include "player.h"
#include "levels.h"
#include "array.h"
#include "index.h"
#include "view.h"
#include "unit.h"
#include "command.h"
#include "address.h"

// The null object its slots are cleared with
static Class_0073d150 *const DAT_0073cd98 = 0;

// What the editor does with the mouse, in its state's bits (DAT_00a66a1c)
enum {
    EDIT_KEEP = 4,                      // the list of objects isn't to be chosen from (0x6c3c90)
    EDIT_SMALL = 0x40000,               // the brush's force: 10 and 5,
    EDIT_LARGE = 0x100000,              // 20 and 15,
    EDIT_MIDDLE = 0x800000              // or 15 and 10 (0x6a76b0)
};
extern "C" unsigned DAT_00a66a1c;

// The modes, in the state's bits (DAT_00a66a1c)
enum {
    MODE_RESOURCES = 0x40,
    MODE_TUNNELS = 0x80,
    MODE_KINDS = 0x100,                 // the ground's kinds painted
    MODE_HEIGHTS = 0x200,
    MODE_OBJECTS = 0x400,               // an object put,
    MODE_LAID = 0x800,                  // or laid from one tile to another
    MODE_UNITS = 0x1000,
    MODE_SINGLE = 0x2000,               // one of three things put (field_e08's)
    MODE_WATER = 0x4000,                // the water raised and lowered
    MODE_GROUP_A = 0x8000,              // the things chosen of field_b80's put under the brush,
    MODE_GROUP_B = 0x10000,             // or field_8fc's
    MODE_ALL = 0x3ffc0
};

// What the objects' mode puts, when it isn't a race's buildings
enum {
    PUT_POINTS = 1,                     // the players' starting points
    PUT_MARKERS = 4,                    // the level's points
    PUT_ARTEFACTS = 8
};

extern "C" Class_0073d150 *DAT_00a669f0[5];     // the commands to do at the next tick, held
extern "C" Class_0073b1bc *DAT_00a469c4;        // the dialog it has open, held, or 0
extern "C" RECT DAT_00a469c8;                   // the tiles water has run over (0x6b1160)
extern "C" Type_006fe590 DAT_00a469dc;
extern "C" LSType_00715ff0 DAT_00a469e0;
extern "C" int DAT_00a469e4;
extern "C" int DAT_00a469e8;
extern "C" WORD DAT_00a469ec[256][256];         // by tile: heights kept, or the tiles seen
extern "C" int DAT_00a66a20;
extern "C" int DAT_00a66a24;
extern "C" int DAT_00a66a28;
extern "C" int DAT_00a66a2c;                    // the console's variable for a single player's map
extern "C" int DAT_00753b60[8];                 // by terrain kind: whether it's to be painted over
extern "C" int DAT_00753b80;                    // the brush's size, 0 to 4
extern "C" int DAT_00753b84;

extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2
extern "C" DWORD DAT_0091c8b8[256][256];        // the cells' tiles
extern "C" WORD DAT_0095c8b8[2][256][256];      // the heights of what stands, by layer
extern "C" WORD DAT_0099c8b8[256][256];         // and the ground's
extern "C" WORD DAT_008180a0[256][256];         // the water's, bits 0 to 12

extern "C" int __stdcall FUN_0056a730(unsigned what, unsigned x, unsigned y, unsigned layer);

extern "C" int DAT_0074119c;            // the resources to money: divided by it,
extern "C" int DAT_007411a0;            // and multiplied
extern "C" int DAT_0075713c;            // the editor's random numbers

extern "C" int __stdcall FUN_00562620(const int *corners, int second, WORD *tiles, int direction);
extern "C" int __stdcall FUN_006acc90(int kind, int second, int x, int y);

// A point's terrain kind
static __forceinline int kind_at(int x, int y)
{
    return DAT_008780a0[y][x] & 7;
}

static __forceinline int land_random()
{
    DAT_0075713c = DAT_0075713c * 0x343fd + 0x269ec3;
    return DAT_0075713c >> 16 & 0x7fff;
}

// One of the bits set in a word, by its number, at random: the set ones
// counted round, the first after so many
static __forceinline int random_bit(unsigned bits)
{
    int left = (land_random() & 15) + 1;
    unsigned bit = 1;
    int number = 0;
    for (;;) {
        if (bits & bit && --left == 0)
            return number;
        if (bit == 0x8000) {
            number = 0;
            bit = 1;
        } else {
            bit += bit;
            number++;
        }
    }
}

// The map view told of a tile's change, while it shows the current level
static __forceinline void tell_map(unsigned what, int x, int y, int layer)
{
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(what, x, y, layer);
}

// A view's camera, and whether it shows the surface
static __forceinline Class_0073c824 *camera(const Class_0073c828 *view)
{
    return view->field_20[view->field_1c];
}

static __forceinline int surface(const Class_0073c824 *camera)
{
    return DAT_009dc7e0.field_4[camera->field_8].field_84 == 0;
}

// Whether the current view shows the surface: 0 without one
static __forceinline int shown_surface()
{
    Class_0073c828 *view = current_view();
    return view ? surface(camera(view)) : 0;
}

// Whether an object is of a kind (0x101 a unit's or a building's, 0x10101 a
// building's, 0x80101 a starting point's)
static __forceinline int is_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

const DWORD TUNNEL = 0x80000;           // a tile's bit: a tunnel

static __forceinline void set_kind(int x, int y, int kind)
{
    DAT_008780a0[y][x] = DAT_008780a0[y][x] & ~7 | (BYTE)kind;
    tell_map(8, x, y, 0);
}

// A point of the ground at another height, and what stands on it with it
static __forceinline void set_ground(int x, int y, int height)
{
    int old = DAT_0099c8b8[y][x];
    DAT_0099c8b8[y][x] = height;
    tell_map(2, x, y, 0);
    DAT_0095c8b8[0][y][x] += height - old;
}

const int LOWEST = 0x300;               // the ground's bounds: below, the water's floor,
const int HIGHEST = 0x1a3f;             // and above, what 13 bits leave

// A player's starting point, from the level's edges: -1 without one
static __forceinline int starting_x(Class_0073a940 *level, int player)
{
    const Type_00568a30::Start &start = level->field_48.field_24[player];
    int x = !(start.field_4 & 1) ? -1 : start.field_0;
    if (x >= 0)
        x += level->field_8.left;
    return x;
}

static __forceinline int starting_y(Class_0073a940 *level, int player)
{
    const Type_00568a30::Start &start = level->field_48.field_24[player];
    int y = !(start.field_4 & 1) ? -1 : start.field_1;
    if (y >= 0)
        y += level->field_8.top;
    return y;
}

// What the editor's commands are, by their type (a Class_0072dd94's +0xc);
// one of another type is as the game's
enum {
    COMMAND_NEW_MAP = 0x1001,           // the parameter is a New_map
    COMMAND_KINDS = 0x1004,             // the parameter: which set of the ground's kinds
    COMMAND_MODE = 0x172,               // the parameter: the mode's bit
    COMMAND_TOOL = 0x173
};

// What the dialog for a new map chose
struct New_map {
    int width;                          // in tiles
    int height;
    int base;                           // the ground's height
    int kind;                           // 0 or 1 water, 2 lava, as the level's header has it
    char tiles[0xc];                    // the ground's textures: teren1 to teren8
};

static __forceinline Class_0072dd94 *new_command()
{
    Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(ROOM_OF(Class_0072dd94, 0x28));
    return command ? command->FUN_00455a60() : 0;
}

// A command given over for the next tick: forgotten if five wait already
static __forceinline void queue_command(Class_0072dd94 *command)
{
    int i;
    for (i = 0; i < 5; i++)
        if (!DAT_00a669f0[i])
            break;
    if (i < 5) {
        clear(DAT_00a669f0[i], 0);
        DAT_00a669f0[i] = command;
    }
}

// The names of a button's entries
struct Names {
    char field_0[10][12];
};

// The game object while the map is edited (0x1504 bytes; constructor
// 0x6a18d0)
class Class_0073cd9c : public Class_00730f90 {
public:
    virtual int FUN_006a1f80(int width, int height, int a);   // its windows made
    virtual int FUN_00547ac0(int a);

    static const Vftable vftable;

    Class_0073cd9c *FUN_006a18d0();     // the constructor
    Class_0073ca8c *FUN_006a1bf0();     // slot 32: the menu on the bar
    void FUN_006a3b80();                // slot 5: its windows let go of
    int FUN_006a56b0(unsigned key, BYTE state);     // slot 13: a key
    void FUN_006a5eb0();                // what's held or shown at the mouse given up
    void FUN_006a6e30(int change);      // the brush larger (0), smaller (1) or shown (2)
    void FUN_006a7110(int mode);        // another mode
    void FUN_006a76b0(int change);      // the brush's force greater (0), less (1) or shown (2)
    __forceinline void set_force(unsigned bit, int heights, int resources);
    void FUN_006a77c0(int key);         // the terrain's kind before (0x17b) or after (0x17a)
    void FUN_006a7970(int shape);       // the way the heights are changed: 0 to 8, or 9 and 10
    void FUN_006a7890(int kind);        // a terrain's kind to paint with
    void FUN_006a8180();                // the brush shown
    int FUN_006b2770(int a, int b);     // slot 21: what's put with the mouse let go of
    int FUN_006b2760(int a, int b, int c);     // slot 16
    void FUN_006b0480(int left, int top, int right, int bottom, int keys);  // the resources in
                                        // the tiles more or less
    RECT FUN_006b0710(int x, int y, int keys);  // a tile's water raised or lowered: the tiles
                                        // that changed
    void FUN_006b51c0();                // the kinds chosen painted over, all of the level
    void FUN_006b5470(Class_0073a940 *level, int a);    // slot 9: what it holds given up
    void FUN_006be6f0();                // the resources beside the mouse's tile counted and shown
    void FUN_006c16e0(Class_0073b1bc *window, int id);  // a button pressed, and
    void FUN_006c0620(Class_0073b1bc *window, int id);  // a line of one of its two combo boxes chosen
    void FUN_006c2270(Class_0073b1bc *window, int id);  // a button that does something at once
    __forceinline void drop_chosen();
    __forceinline void hide_building();
    __forceinline void settle_ground();
    __forceinline void change_number(Class_0073b1bc *window, int more);
    void FUN_006c0e80(int id);          // a command of the menu
    void FUN_006c1190(Class_0073b1bc *window, int page);    // a page of the panel shown
    int FUN_006b22c0(Class_0073b1bc *window, unsigned message, int id, int param);
                                        // slot 24: its windows' procedure
    int FUN_006b27e0(const Type_004127b0 *position, BYTE keys);    // slot 15: the mouse over a tile
    int FUN_006b6ca0(Class_0073b1bc **windows);    // the panel's pages made
    SIZE FUN_006b8bf0(Class_0073c8d0 *window, RECT area, int count, unsigned flags, int own_ids,
                      int first_id, int named, int first, int by_rows, int fewer,
                      const WCHAR *caption, const WCHAR *format, int gap);     // rows of buttons made
    SIZE FUN_006bb600(Class_0073c8d0 *window, RECT area);   // and those of what's put at random
    void FUN_006b2c40();                // and what they show set
    void FUN_006aa750(RECT tiles);
    void FUN_006a8820(RECT tiles, int keys);    // the heights changed by the brush
    void FUN_006b1670(RECT tiles);      // things put at random under the brush, one kind for another
    void FUN_006b9480(RECT tiles, int keys);    // tunnels dug and filled
    __forceinline void put_start(Class_0073a940 *level, Class_00730a1c *player, int number, int x, int y);
    __forceinline void count_resources();
    __forceinline void drop_held();
    __forceinline void show_page(int page);
    void FUN_006af330(RECT *tiles);     // what stands on tiles whose ground has changed put at its height
    void FUN_006c33d0(Type_004127b0 at);       // what an entry is put with, at a tile
    int FUN_006c5360(int player);
    void FUN_006b5ca0(int times, float amount, float factor, int flat);    // heights by noise
    void FUN_006ba4c0(RECT tiles);      // kinds by height, in the whole level
    void FUN_006ba8f0(float smooth);    // the kinds of the ground made uneven, at random
    void FUN_006b5610(Class_0073a940 *level);  // slot 8: a level shown
    int FUN_006bf630(int a);
    int FUN_006c4cb0(int a);
    void FUN_006c5070(int a);
    void FUN_006c5970(int a);           // the dialog it has open slid, or its screen made again
    void FUN_006c4b20();                // told before a view changes its level or its layer
    void FUN_006a1c30();                // the destructor
    Class_0073cd9c *FUN_006a1c00(unsigned flags);   // slot 3: the deleting destructor
    void FUN_006a6680(Held<Class_00730aec> clicked);    // slot 27: the left button on an object
    void FUN_006bfc50(int player);      // a player and what it has in the level gone
    void FUN_006bfee0(Class_0072c744 *building);    // a building gone, and those it carries
    int FUN_006ab5f0(int how);          // the heights brought within their bounds: 2 each
                                        // alone, 1 all of them moved, 0 if any is out
    void FUN_006a9ee0(RECT tiles, int keys);    // the ground's kind painted
    void FUN_006a5fe0(int x, int y);    // slot 28: the left button on a tile
    void FUN_006ad5f0(Type_004127b0 tile);  // what's chosen put on a tile
    int FUN_006c3d80(RECT tiles, int a, unsigned mode);
    void FUN_006c0250(Class_00733b90 *part);    // a player's buildings brought up to date
    void FUN_006c3c90();                // the points of the level shown as objects
    void FUN_006bd650(int line, int entry);
    void FUN_006bc570(RECT tiles, unsigned what);   // tiles changed: what's drawn of them again
    void mark_at(int x, int y);         // inline: what's held at the mouse marked at a tile
    void FUN_006ae700();                // what's chosen shown in the window beside the panel
    int FUN_006afac0();                 // what's held to put made again: whether there is such a thing

    int field_870;                      // 1 at first
    int field_874;                      // whether something is shown at the mouse
    int field_878;                      // the terrain's kind to paint
    int field_87c;                      // the brush's size in tiles
    int field_880;                      // its force, for the heights
    RECT field_884;                     // where the dialog it opens goes
    int field_894;
    int field_898;                      // 8 at first
    int field_89c;                      // the brush's force, for the noise and the slopes
    int field_8a0;                      // the brush's size in the heights' mode (0x200)
    int field_8a4;                      // 0 at first, and after the heights changed (0x6a5fe0)
    int field_8a8;                      // the terrain's kind whose button is pressed
    int field_8ac;                      // the brush's size in tiles, of the other modes,
    int field_8b0;                      // and its index in the kinds' mode (0x100)
    int field_8b4;                      // which of two things is shown at the mouse
    int field_8b8;
    int field_8bc;                      // 0 at first
    int field_8c0;
    int field_8c4;                      // -1 at first
    int field_8c8;                      // -1 at first
    BYTE unknown_8cc[0xc];
    int field_8d8;                      // whether what's at the mouse may be put there
    BYTE unknown_8dc[4];
    int field_8e0;
    int field_8e4;                      // the health to put with: 25, 50, 100 or another
    int field_8e8;
    Class_0073d150 *field_8ec;          // held
    int field_8f0;                      // the brush's force, for the resources
    int field_8f4;                      // the resources in the level
    BYTE unknown_8f8[4];
    Names field_8fc[5];                 // what the mode 0x10000 puts: for each of its five
    int field_b54[5];                   // buttons the entries' names, how many there are,
    int field_b68[5];
    int field_b7c;                      // and by bit the buttons pressed
    Names field_b80[5];                 // the same for the mode 0x8000
    int field_dd8[5];
    int field_dec[5];
    int field_e00;
    Class_0073d150 *field_e04;          // held
    Names field_e08[3];                 // and for the mode 0x2000, but one button at a time:
    int field_f70[3];
    int field_f7c;                      // its number
    int field_f80;                      // the tunnels' looks: which sixteen,
    unsigned field_f84;                 // and which of those, by bit: one of them at random
    int field_f88;
    int field_f8c;                      // whether the tunnels under the brush are marked
    BYTE unknown_f90[4];
    int field_f94;                      // whether the button 0x52c is pressed
    char field_f98[4][0x20];            // the entries' names of what's laid from tile to tile
    int field_1018;                     // and which of them is chosen
    Class_0073d150 *field_101c;         // the object put with the mouse, held
    Class_0073d17c field_1020;          // names: eight lists
    Class_0073d17c field_1034;
    Class_0073d17c field_1048;
    Class_0073d17c field_105c;
    Class_0073d17c field_1070;
    Class_0073d17c field_1084;
    Class_0073d17c field_1098;
    Class_0073d17c field_10ac;
    Class_0073d150 *field_10c0[16];     // the starting points' objects, by player, held
    int field_1100;
    int field_1104;                     // the entry of the points' objects
    int field_1108;
    int field_110c;                     // the tile of the last step,
    int field_1110;
    int field_1114;                     // and the mouse's buttons
    RECT field_1118;                    // tiles, empty at first,
    RECT field_1128;                    // those marked under the brush,
    RECT field_1138;
    BYTE field_1148[30][30];            // the brush's shape (0x6a8180), one more each way
    BYTE unknown_14cc[8];
    Class_0073b1bc *field_14d4[9];      // its windows, held
    int field_14f8;                     // the panel's state
    Class_0073ca8c *field_14fc;         // the menu on the bar
    int field_1500;
};

#endif
