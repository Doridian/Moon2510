// What the mouse and the keys do in the map editor (0x6a56b0 to 0x6a5fe0,
// 0x6b22c0 to 0x6b27e0).
#include <windows.h>
#include <stdio.h>
#include "editor.h"
#include "points.h"
#include "params.h"
#include "marks.h"
#include "string.h"
#include "mission.h"
#include "keys.h"
#include "window.h"

extern "C" const char DAT_00740cb0[];    // %d
extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down
extern "C" BYTE DAT_00a3d520;           // bits: the mouse's buttons down
extern "C" int __stdcall FUN_006544c0(int a, Class_0073c828 *view, int b);
extern "C" void __stdcall FUN_006b1260(int left, int top, int right, int bottom);
extern "C" void __stdcall FUN_006b1500(int x, int y);

extern "C" int __stdcall FUN_00443e00(WORD x, WORD y, WORD to_x, WORD to_y, int look);
extern "C" int __stdcall FUN_00444140(WORD x, WORD y, WORD to_x, WORD to_y, int look);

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

extern "C" int __stdcall FUN_004692a0(Class_0073a940 *level, int a);
extern "C" void __stdcall FUN_00652810(int shown);
extern "C" void __stdcall FUN_00652910(int shown);
extern "C" void __stdcall FUN_00652b50(int shown);

extern "C" unsigned DAT_00752078;       // bits: what of the interface is shown

const BYTE KEY_DOWN = 0x80;

// Whether the key held down with a command's is: none of the six if it has none
static __forceinline int held_with(int key)
{
    return key ? DAT_00a3d420[key] & KEY_DOWN : !FUN_00459290();
}

// The panel's page of a mode shown
__forceinline void Class_0073cd9c::show_page(int page)
{
    ((Class_0073b520 *)child(DAT_00a3d25c, 0x210d))->FUN_00639e80(page);
    FUN_006c1190(field_14d4[page], page);
}

// A key: Escape gives up what's held, the editor's others are commands
int Class_0073cd9c::FUN_006a56b0(unsigned key, BYTE state)
{
    if (state & KEY_DOWN)               // held down already
        return 1;
    key &= 0xff;
    if (key == 1) {
        FUN_006a5eb0();
        return 1;
    }
    int place;
    for (place = 0;; place++) {
        if (place == 210)
            return 0;
        DWORD bits = DAT_007422a8[place].field_4;
        if (DAT_0075eb70[place].field_4 == (int)key && bits & 0x40
            && (bits & 8 || held_with(DAT_0075eb70[place].field_8)) && DAT_007422a8[place].field_4 & 1)
            break;
    }
    Class_0072dd94 *command = new_command();
    int number = DAT_007422a8[place].field_0;
    int time;
    switch (number) {
    case 0x86:                          // what's chosen turned a quarter
        if (field_101c && is_kind(field_101c, 0xc00101)) {
            Class_00730aec *object = (Class_00730aec *)field_101c;
            Type_004127b0 at = object->field_24;
            int angle = ((object->field_2a >> 6) + 1 & 3) << 6;
            object->FUN_00476a20(0);
            object = (Class_00730aec *)field_101c;
            object->FUN_0049bd80(at.field_0 >> 8, at.field_2 >> 8, !shown_surface(), angle, 1);
        } else if (DAT_00a66a1c & 0x3400) {
            field_8c0 = field_8c0 + 1 & 3;
            if (DAT_00a66a1c & 0x400 && field_8b8 > 0) {
                if (field_8c4 >= 0)
                    field_3c.FUN_0053b390();
            } else
                FUN_006ae700();
        }
        break;
    case 0xa7:
        FUN_005fc1e0(-1, -1, -1, 0, -1, -1);
        break;
    case 0xd7:
        FUN_00652810(!(DAT_00752078 >> 6 & 1));
        break;
    case 0xd8:
        FUN_00652910(!(DAT_00752078 >> 4 & 1));
        break;
    case 0xd9: {                        // the other layer
        int surface_now = 0;
        if (current_view())
            surface_now = surface(camera(FUN_00403080(-1)));
        if (current_view())
            FUN_006544c0(!surface_now, FUN_00403080(-1), 0);
        break;
    }
    case 0xdf:
        FUN_00652b50(!(DAT_00752078 >> 7 & 1));
        break;
    case 0x16e: case 0x17a: case 0x17b: case 0x17c: case 0x17d:
        command->field_c = DAT_007422a8[place].field_0;
        queue_command(command);
        return 1;
    case 0x180:
        command->field_c = COMMAND_TOOL;
        command->field_18 = 8;
        queue_command(command);
        return 1;
    case 0x181:
        command->field_c = COMMAND_TOOL;
        command->field_18 = 2;
        queue_command(command);
        return 1;
    case 0x182:
        command->field_c = COMMAND_TOOL;
        command->field_18 = 1;
        queue_command(command);
        return 1;
    case 0x183: case 0x184: case 0x185: case 0x186:
        command->field_c = COMMAND_TOOL;
        command->field_18 = number - 0x180;
        queue_command(command);
        return 1;
    case 0x187:                         // the heights, the kinds and the noise, each with its page
        command->field_c = COMMAND_MODE;
        command->field_18 = 0x200;
        show_page(1);
        DAT_00753b80 = field_8a0;
        FUN_006a6e30(-1);
        queue_command(command);
        return 1;
    case 0x188:
        command->field_c = COMMAND_MODE;
        command->field_18 = 0x100;
        show_page(0);
        DAT_00753b80 = field_8b0;
        FUN_006a6e30(-1);
        queue_command(command);
        return 1;
    case 0x189:
        command->field_c = COMMAND_MODE;
        command->field_18 = 0x40;
        show_page(5);
        queue_command(command);
        return 1;
    case 0x18a:
        FUN_006c3d80(DAT_00767abc->field_8, 0, 0x200);
        break;
    case 0x18b:
        FUN_004692a0(DAT_00767abc, 0);
        break;
    case 0x18c:
        FUN_006ab5f0(0);
        break;
    case 0x18d: case 0x18e: case 0x18f: case 0x190:     // a time of the day
        time = number == 0x18d ? 0x80 : number == 0x18e ? 0xc1 : number == 0x18f ? 0 : 0x41;
        FUN_00469930(time);
        let_go(command);
        FUN_00490d60();
        return 1;
    case 0x191:                         // the menu's
        FUN_006c0e80(0x9da0);
        break;
    case 0x192:
        FUN_006c0e80(0x9d84);
        break;
    case 0x193:
        FUN_006c0e80(0x9da7);
        break;
    case 0x194:
        FUN_006c0e80(0x9da1);
        break;
    case 0x195:
        FUN_006c0e80(0x9da3);
        break;
    }
    let_go(command);
    return 1;
}

// The left button on a tile: what water has run over drawn again, and then
// what the mode puts there
void Class_0073cd9c::FUN_006a5fe0(int x, int y)
{
    field_110c = x;
    field_1110 = y;
    if (DAT_00a469c8.left < DAT_00a469c8.right && DAT_00a469c8.top < DAT_00a469c8.bottom) {
        FUN_006ab5f0(0);
        if (DAT_00a66a1c & 0x200) {
            if (!FUN_006c3d80(DAT_00a469c8, 1, 0x200))
                FUN_006bc570(DAT_00a469c8, 0xffff);
            field_8a4 = 0;
        } else
            FUN_006bc570(DAT_00a469c8, 0xffff);
        RECT none = {1000, 1000, 0, 0};
        DAT_00a469c8 = none;
    }
    int keys = field_1114;
    if (!keys || keys == 2 || DAT_00a66a24 || x < 0 || y < 0)
        return;
    if (field_8d8 && DAT_00a66a1c & 0x3400) {
        unsigned put = DAT_00a66a1c & 0x400;
        Type_004127b0 tile(x, y, !shown_surface());
        if (put && field_8b8 > 0 && field_8ec && is_kind(field_8ec, 0x10101)) {
            field_3c.FUN_0053ae20(x, y, !shown_surface());
            int entry;
            field_3c.FUN_0053b9d0(&entry, &tile, &field_8c0);
            field_3c.FUN_00539510(entry, 3);
        }
        FUN_006ad5f0(tile);
        return;
    }
    if (DAT_00a66a1c & 0x100 && DAT_00a66a1c & 0x10) {
        Class_0073a940 *level = DAT_00767abc;
        RECT tiles;
        tiles.left = x - (field_87c >> 1);
        tiles.top = y - (field_87c >> 1);
        tiles.right = tiles.left + field_87c;
        tiles.bottom = tiles.top + field_87c;
        if (tiles.left <= level->field_8.left)
            tiles.left = level->field_8.left;
        if (tiles.right >= level->field_8.right)
            tiles.right = level->field_8.right;
        if (tiles.top <= level->field_8.top)
            tiles.top = level->field_8.top;
        if (tiles.bottom >= level->field_8.bottom)
            tiles.bottom = level->field_8.bottom;
        FUN_006a9ee0(tiles, keys);
        FUN_006bc570(tiles, 2);
        return;
    }
    if (DAT_00a66a1c & 0x800 && field_8d8) {
        if (field_3c.FUN_0053ae20(x, y, !shown_surface())) {
            Type_004127b0 from(0, 0, 0), to(0, 0, 0);
            field_3c.FUN_0053ba90(&from, &to);
            const char *name = field_f98[field_1018];
            if (field_8b4 == 1)
                FUN_004432b0((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, DAT_00767ac0.FUN_004ba660(name));
            else
                FUN_004421a0((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, DAT_00767ac0.FUN_004ba660(name));
            if (field_8b4 == 1)
                field_3c.FUN_005393b0(1);
            else
                field_3c.FUN_00539310(1);
            field_874 = 1;
            field_8d8 = 0;
        }
        return;
    }
    if (DAT_00a66a1c & 0x80 && field_874) {
        if (field_3c.FUN_0053ae20(x, y, !shown_surface())) {
            // A tunnel dug from one tile to the other
            Type_004127b0 from(0, 0, 0), to(0, 0, 0);
            field_3c.FUN_0053ba90(&from, &to);
            if (!field_f84) {
                land_random();
                return;
            }
            int look = random_bit(field_f84) + field_f80 * 16;
            if (field_f88 <= 1)
                FUN_00444140((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, look);
            else
                FUN_00443e00((BYTE)from.field_0, (BYTE)from.field_2, (BYTE)to.field_0,
                             (BYTE)to.field_2, look);
            if (field_f88 > 1)
                field_3c.FUN_00539450(2);
            else
                field_3c.FUN_00539490(2);
            field_874 = 1;
            field_8d8 = 0;
        }
    }
}

// --- its windows' procedure -------------------------------------------------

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

int Class_0073cd9c::FUN_006b22c0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    char text[8];
    switch (message) {
    case 0:                             // a button
        FUN_006c16e0(window, id);
        break;
    case 5:
        FUN_006c0620(window, id);
        break;
    case 0x11:                          // a line of a list
        if (id != 0x528)
            break;
        if (DAT_00a66a1c & 0x400) {
            Class_0073c828 *view = DAT_00a3d22c[0];
            if (DAT_00a66a1c & 1) {     // the starting points: the view goes to one
                Class_0073a940 *level = DAT_00767abc;
                int left = param + 1, number;
                for (number = 0; number < 16; number++) {
                    if (starting_x(level, number) >= 0)
                        left--;
                    if (!left)
                        break;
                }
                field_8e0 = number;
                sprintf(text, DAT_00740cb0, number);
                window->LS_00637590(0x500, text);
                if (view) {
                    level = DAT_00767abc;
                    int y = starting_y(level, number);
                    camera(view)->FUN_0065b060(starting_x(level, number), y, 1);
                }
            } else if (DAT_00a66a1c & 4) {  // or the level's points
                int left = param + 1, number;
                int x = -1, y = -1;
                unsigned z = -1;
                WORD w;
                for (number = 0; number < 0x400; number++) {
                    if (DAT_00767abc->FUN_00562890(number, &x, &y, &z, &w))
                        left--;
                    if (!left)
                        break;
                }
                field_1108 = number;
                sprintf(text, DAT_00740cb0, number);
                window->LS_00637590(0x500, text);
                if (view) {
                    if (current_view())
                        FUN_006544c0(z == 0, current_view(), 0);
                    camera(view)->FUN_0065b060(x, y, 1);
                }
            } else {
                if (field_8c4 >= 0 && field_8b8 > 0 && field_8ec && is_kind(field_8ec, 0x10101))
                    field_3c.FUN_0053b500();
                field_8c4 = param;
                FUN_006afac0();
                FUN_006ae700();
            }
        } else if (DAT_00a66a1c & 0x1000) {
            field_87c = 1;
            field_8c8 = param;
            FUN_006ae700();
        }
        break;
    case 0x110:
        if (param == 1)
            FUN_006b2c40();
        break;
    case 0x111:                         // the menu
        FUN_006c0e80(id);
        break;
    case 0x114:                         // a slider: a brush's size or force
    case 0x115: {
        RECT none = {0, 0, 0, 0};
        FUN_006aa750(none);
        switch (id) {
        case 0x420:
            field_8b0 = param;
            DAT_00753b80 = param;
            FUN_006a6e30(-1);
            break;
        case 0x421:
            field_89c = param;
            FUN_006a8180();
            break;
        case 0x449:
            field_8a0 = param;
            DAT_00753b80 = param;
            FUN_006a6e30(-1);
            break;
        case 0x48e:
            DAT_00753b80 = param;
            field_8b4 = param;
            FUN_006a6e30(-1);
            if (DAT_00a66a1c & 0x800)
                FUN_006a5eb0();
            break;
        }
        break;
    }
    case (unsigned)-0x228:              // the panel's tabs
        if (id == 0x210d)
            FUN_006c1190(window, param);
        break;
    }
    return 1;
}

// --- the mouse over a tile --------------------------------------------------

// Tiles brought within the level's edges
static __forceinline void keep_within(RECT &tiles)
{
    Class_0073a940 *level = DAT_00767abc;
    if (tiles.left <= level->field_8.left)
        tiles.left = level->field_8.left;
    if (tiles.right >= level->field_8.right)
        tiles.right = level->field_8.right;
    if (tiles.top <= level->field_8.top)
        tiles.top = level->field_8.top;
    if (tiles.bottom >= level->field_8.bottom)
        tiles.bottom = level->field_8.bottom;
}

int Class_0073cd9c::FUN_006b27e0(const Type_004127b0 *position, BYTE keys)
{
    int x = position->tile_x(), y = position->tile_y();
    int pressed = 0;                    // 1 the left button, 2 the right, or shift and the left
    if (DAT_00a3d520 & 2)
        pressed = 0;
    else if (DAT_00a3d520 & 1)
        pressed = (DAT_00a3d44a & 0x80 ? 1 : 0) + 1;
    int changed = 0;
    if (x < 0 || y < 0) {
        DAT_00a66a24 = 1;
        return 1;
    }
    DAT_00a66a24 = 0;
    if (pressed == 2)
        FUN_006b1500(x, y);
    if (field_110c != x || field_1110 != y)
        field_870 = 1;
    int beside = DAT_00a66a1c & 0x200 ? (field_87c - 1) >> 1 : field_87c >> 1;
    RECT tiles;
    tiles.left = x - beside;
    tiles.top = y - beside;
    tiles.right = tiles.left + field_87c;
    tiles.bottom = tiles.top + field_87c;
    if (shown_surface()) {
        unsigned bits = DAT_00a66a1c;
        if (bits & 0x100 && (!(bits & 0x10) || pressed != 1)) {
            keep_within(tiles);
            FUN_006a9ee0(tiles, pressed);
            changed = 1;
        } else if (bits & 0x4000) {
            tiles = FUN_006b0710(x, y, pressed);
            changed = 1;
        } else if (bits & 0x40)
            FUN_006b0480(tiles.left, tiles.top, tiles.right, tiles.bottom, pressed);
        else if (bits & 0x200) {
            FUN_006a8820(tiles, pressed);
            field_8a4 += field_880;
            if (field_8a4 > 0x200) {
                FUN_006c3d80(DAT_00a469c8, 1, 0x200);
                field_8a4 = 0;
            }
            tiles.left--;
            changed = 1;
        } else if (bits & 0x18000) {
            if (pressed & 1) {
                keep_within(tiles);
                FUN_006b1670(tiles);
                changed = 1;
            } else if (pressed & 2) {
                keep_within(tiles);
                FUN_006b1260(tiles.left, tiles.top, tiles.right, tiles.bottom);
                changed = 1;
            }
        }
    }
    if (DAT_00a66a1c & 0x80 && !field_874)
        FUN_006b9480(tiles, pressed);
    if (changed) {
        if (DAT_00a469c8.left >= tiles.left - 1)
            DAT_00a469c8.left = tiles.left - 1;
        if (DAT_00a469c8.top >= tiles.top - 1)
            DAT_00a469c8.top = tiles.top - 1;
        if (DAT_00a469c8.right <= tiles.right)
            DAT_00a469c8.right = tiles.right;
        if (DAT_00a469c8.bottom <= tiles.bottom)
            DAT_00a469c8.bottom = tiles.bottom;
        keep_within(DAT_00a469c8);
    }
    field_1114 = pressed;
    field_870 = 1;
    field_110c = x;
    field_1110 = y;
    return 1;
}
