// The game's screen (src/views.h): its size and state, the views' place on
// it, the game's speed, and the level's map.
#include <windows.h>
#include "renderer.h"
#include "pages.h"
#include "game.h"
#include "view.h"
#include "views.h"

extern "C" int DAT_00745420;            // the game's state: 3 and up: no game is shown
extern "C" int DAT_00740f20;            // ticks a second

extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
extern "C" int DAT_00a3d21c;            // how the views share it: 4 for one that leaves the panels
                                        // room
extern "C" Class_0073b1bc *DAT_00a3d2c4;    // a window the panels keep, or 0
static Class_0073b1bc *const DAT_0073c734 = 0;  // the null one
extern "C" int DAT_00a3d1e8;            // what a message's window was closed with: 6 for yes

extern "C" void __stdcall FUN_00668980(Class_0073c8d0 *window);     // taken off the screen
extern "C" void __stdcall FUN_0040b260(int rate);   // the ticks a second set
extern "C" int __stdcall FUN_0040afc0(int pause);   // the game stopped, or on again
extern "C" int __stdcall FUN_00699880(int pause);   // the same in a network game
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told a view's shown or not
extern "C" int __stdcall FUN_005fba90(int view);    // the current one
extern "C" void FUN_006536a0();         // the views' and the panels' places
extern "C" void FUN_00653c40();
extern "C" int FUN_00650240();          // the panels made
extern "C" int FUN_00651900();
extern "C" int FUN_00651a10();
extern "C" int FUN_006515f0();
extern "C" int FUN_006517c0();
extern "C" int FUN_00652020();
extern "C" int __stdcall FUN_0064eb40(int keep);
extern "C" void __stdcall FUN_006681b0(Class_0073b1bc *window, int a);  // the window with the keys

// The level's map
extern "C" int __stdcall FUN_00569ab0(Class_0073c760 *map);     // it's gone
extern "C" int __stdcall FUN_00569650(Class_0073c760 *map);     // it's this one: its surfaces made
extern "C" int __stdcall FUN_0056b430(int left, int top, int right, int bottom, int a, int b);
extern "C" int __stdcall FUN_0056bce0(int x, int y);            // scrolled there
extern "C" int __stdcall FUN_0056c000(int x, int y, int keys);  // its buttons released
extern "C" int __stdcall FUN_0056c0a0(int x, int y, int keys);

// A camera's record filled: the level, where it looks, the layer, and
// whether at once; -1 for what stays
extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);

extern "C" void __stdcall FUN_0064f0c0(int width, int height)
{
    DAT_00752078.field_2_21 = 0;
    DAT_00752078.field_3_30 = 0;
    DAT_00a3d238 = width;
    DAT_00a3d23c = height;
}

// A view shown or not
static __forceinline void show_view(Class_0073c828 *view, int shown)
{
    view->field_18 = shown;
    FUN_005fbd40(view->field_4, shown);
}

// The screen made, for the bits below 4
static __forceinline int make_screen()
{
    if (!FUN_00651a10() || !FUN_00650240() || !FUN_006515f0() || !FUN_006517c0() || !FUN_00651900()
        || !FUN_00652020())
        return 0;
    if (DAT_00745420 == 3)
        DAT_00767a68->FUN_006c58d0();
    FUN_006536a0();
    FUN_00653c40();
    show_view(DAT_00a3d22c[1], DAT_00752078.bits >> 7 & 1);
    show_view(DAT_00a3d22c[2], DAT_00752078.bits >> 7 & 1);
    FUN_006681b0(0, 0);
    return 1;
}

extern "C" void __stdcall FUN_0064f0f0(int a, DWORD bits, int b)
{
    if (DAT_00745420 < 4) {
        DAT_00752078.bits ^= (((a ? 8 : 0) | (b ? 4 : 0) | bits) ^ DAT_00752078.bits) & 0xf;
        FUN_0064eb40(1);
        make_screen();
    } else
        DAT_00752078.bits ^= (((a ? 8 : 0) | (b ? 4 : 0) | bits) ^ DAT_00752078.bits) & 0xf;
}

extern "C" int __stdcall FUN_0064f220(DWORD bits)
{
    DAT_00752078.bits ^= (DAT_00752078.bits ^ bits) & 0xf;
    FUN_0064eb40(1);
    return make_screen();
}

// The money's panel made again
extern "C" int FUN_006501e0()
{
    if (DAT_00a3d254) {
        DAT_00a3d254->FUN_006278e0(-1);
        Class_0073b1bc *none = DAT_0073c734;
        if (DAT_00a3d254)
            DAT_00a3d254->give_up();
        DAT_00a3d254 = none;
    }
    int made = FUN_00650240();
    if (DAT_00767a68)
        DAT_00767a68->FUN_0048f360();
    return made;
}

extern "C" void FUN_00651fe0()
{
    Class_0073b1bc *window = DAT_00a3d2c4;
    if (window && window->FUN_0049bd90_s32() && window->FUN_0062a140(0x2120))
        FUN_00668980(window);
}

extern "C" void __stdcall FUN_00652a70(int show)
{
    if (DAT_00752078.bits & 0x20 && show)
        return;
    if (!(DAT_00752078.bits & 0x20) && !show)
        return;
    if (DAT_00a3d258->field_5c & 0x20 && !(DAT_00a3d25c->field_6c & 0xff000000)) {
        // The panels placed for the one that takes the width, if it has changed
        if (!(DAT_00a3d258->field_6c & 0xff000000) && !(DAT_00a3d258->field_5c & 0x10000000)) {
            if ((DAT_00a3d25c->field_5c & 0x10000000 && !(DAT_00752078.bits & 0x20000))
                || (!(DAT_00a3d25c->field_5c & 0x10000000) && DAT_00752078.bits & 0x20000)) {
                DWORD bits;
                if (DAT_00a3d25c->field_5c & 0x10000000)
                    bits = DAT_00752078.bits | 0x20000;
                else
                    bits = DAT_00752078.bits & ~0x20000;
                DAT_00752078.bits = bits & ~0x20;
                FUN_00651900();
                DAT_00752078.bits = bits;
            }
        }
        DAT_00a3d258->FUN_00629520(show ? 5 : 0);
    }
    if (show)
        DAT_00752078.bits |= 0x20;
    else
        DAT_00752078.bits &= ~0x20;
}

// The views hidden, for a page of the whole screen, or shown again
extern "C" void __stdcall FUN_00652cd0(int hide)
{
    if ((hide && DAT_00752078.bits & 0xc0000000) || (!hide && !(DAT_00752078.bits & 0xc0000000)))
        return;
    if (hide)
        DAT_00752078.bits |= (DAT_009dc90c + 1) << 30;
    show_view(DAT_00a3d22c[0], !hide);
    show_view(DAT_00a3d22c[1], DAT_00752078.bits & 0x80 && !hide ? 1 : 0);
    show_view(DAT_00a3d22c[2], DAT_00752078.bits & 0x80 && !hide ? 1 : 0);
    if (!hide) {
        FUN_005fba90(DAT_00a3d22c[(DAT_00752078.bits >> 30) - 1]->field_4);
        DAT_00752078.bits &= 0x3fffffff;
        FUN_006536a0();
        FUN_00653c40();
    }
}

extern "C" void __stdcall FUN_00652db0(int pause)
{
    if (DAT_00745420 == 0 || DAT_00745420 == 1) {
        FUN_0040afc0(pause);
        if (DAT_00767a68)
            DAT_00767a68->FUN_0048f560(pause, 0);
    }
}

extern "C" void __stdcall FUN_00652df0(int pause)
{
    FUN_00699880(pause);
    if (DAT_00767a68)
        DAT_00767a68->FUN_0048f560(pause, 0);
}

// The middle of the view, or of the screen
extern "C" RECT __stdcall FUN_006547e0(const SIZE *size, int screen)
{
    RECT rect;
    if (!screen && DAT_00a3d21c == 4) {
        rect.left = (DAT_00a3d22c[0]->field_10 + DAT_00a3d22c[0]->field_8 - size->cx) / 2;
        rect.top = (DAT_00a3d22c[0]->field_14 + DAT_00a3d22c[0]->field_c - size->cy) / 2;
    } else {
        rect.left = (DAT_00a3d238 - size->cx) / 2;
        rect.top = (DAT_00a3d23c - size->cy) / 2;
    }
    rect.right = size->cx + rect.left;
    rect.bottom = size->cy + rect.top;
    return rect;
}

extern "C" int __stdcall FUN_00657b80(const WCHAR *text)
{
    if (!text) {
        DAT_00a3d1e8 = 6;
        return 1;
    }
    if (DAT_00767a68) {
        if (DAT_00767a68->field_334)
            return 1;
        DAT_00767a68->field_334 = 1;
    }
    FUN_006279d0((const char *)text, 0, 0, &DAT_00a3d1e8, 0, DAT_00a3d2ec[61], 0);
    return 1;
}

extern "C" void __stdcall FUN_00657bf0(int second)
{
    if (!second)
        DAT_00752078.bits |= 0x200000;
    else
        DAT_00752078.bits |= 0x400000;
}

// --- the speed --------------------------------------------------------------------------------

// Up by 5 ticks a second, to 50; down to 5; and as it was at first, 20. The
// first four do nothing in a network game's client (state 2), the others
// are the network's
static __forceinline int faster()
{
    DWORD rate = DAT_00740f20 + 5;
    if (rate > 50)
        rate = 50;
    FUN_0040b260(rate);
    return DAT_00740f20;
}

static __forceinline int slower()
{
    DWORD rate = DAT_00740f20 - 5;
    if (rate < 5)
        rate = 5;
    FUN_0040b260(rate);
    return DAT_00740f20;
}

extern "C" int FUN_0065a860()
{
    if (DAT_00745420 != 2)
        return faster();
    return DAT_00740f20;
}

extern "C" int FUN_0065a890()
{
    if (DAT_00745420 != 2)
        return slower();
    return DAT_00740f20;
}

extern "C" int FUN_0065a8c0()
{
    if (DAT_00745420 != 2)
        FUN_0040b260(20);
    return DAT_00740f20;
}

extern "C" int __stdcall FUN_0065a8e0(int rate)
{
    if (DAT_00745420 != 2)
        FUN_0040b260(rate);
    return DAT_00740f20;
}

extern "C" int FUN_0065a900()
{
    return faster();
}

extern "C" int FUN_0065a920()
{
    return slower();
}

extern "C" int FUN_0065a940()
{
    FUN_0040b260(20);
    return DAT_00740f20;
}

// --- the level's map ----------------------------------------------------------------------------

Class_0073c760 *Class_0073c760::FUN_0065a950(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_00569ab0(this);
    if (field_78)
        field_78->give_up();
    FUN_00630f50();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The image made over all of it
__forceinline void Class_0073c760::cover(Class_0073b474 *image)
{
    image->FUN_0062bec0(0, 0x90080000, 0, &FUN_006676d0(), FUN_0049bd90(), -1);
}

// Made, and the image on it: another reference to it is the window's, which has
// it among its children
int Class_0073c760::FUN_0065a9a0(const RECT *rect, Class_0073b1bc *window)
{
    Class_0073c898 *look = DAT_00a3d2ec[63];
    if (!FUN_00630ff0(0x90000000, rect, look, window, 0x210f, 0x10))
        return 0;
    Class_0073b474 *image = (Class_0073b474 *)FUN_006f32e0(sizeof(Class_0073b474));
    set_window(field_78, image ? image->FUN_0062be40() : 0);
    cover(field_78);
    ++field_78->field_4;
    FUN_00569650(this);
    FUN_0056b430(-1, -1, -1, -1, -1, 1);
    return 1;
}

// Its image made again, to show a texture scale times as big
void Class_0073c760::FUN_0065aa70(Class_0073ae70 *texture, int scale)
{
    ImageParts parts = { scale, scale, 2 };
    ImageColour colour = { 0, 0, 0, 0 };
    ++field_78->field_4;
    Class_0073b474 *old = field_78;
    ((Class_0073b1bc *)FUN_0049bd90())->FUN_00629300(old);
    cover(field_78);
    Class_0073b474 *image = field_78;
    colour.field_4 = (float)(image->field_20.right - image->field_20.left)
                     / (texture->field_1c.field_4->field_c * scale);
    colour.field_c = (float)(image->field_20.bottom - image->field_20.top)
                     / (texture->field_1c.field_4[texture->image(0, 0, 0)].field_10 * scale);
    image->FUN_0062c1b0(texture, &colour, &parts);
}

int Class_0073c760::FUN_0065ab80(int value, int last)
{
    if (last)
        return FUN_0056bce0(value, field_6c ? field_6c->field_7c : 0);
    return 0;
}

int Class_0073c760::FUN_0065abc0(int value, int last)
{
    if (last)
        return FUN_0056bce0(field_68 ? field_68->field_7c : 0, value);
    return 0;
}

int Class_0073c760::FUN_0065ac00(int x, int y, int keys)
{
    if (!field_78)
        return 0;
    FUN_0049bd90()->FUN_005e4480(this, 1);
    return 1;
}

__forceinline int Class_0073c760::captured()
{
    int kept;
    return FUN_0049bd90()->FUN_005463a0_s28(&kept) == this && kept;
}

int Class_0073c760::FUN_0065ac30(int x, int y, int keys)
{
    if (captured()) {
        if (field_74) {
            Class_0073badc::FUN_0062b640(x, y, keys);
            FUN_0049bd90()->FUN_005e4480(0, 0);
            return 1;
        }
        FUN_0049bd90()->FUN_005e4480(0, 0);
        if (field_78 && FUN_00667a00(x, y))
            return FUN_0056c000(x - field_78->field_20.left, y - field_78->field_20.top, keys);
    }
    return 0;
}

int Class_0073c760::FUN_0065acf0(int x, int y, int keys)
{
    if (captured()) {
        if (field_74) {
            FUN_00631ee0(x, y, keys);
            FUN_0049bd90()->FUN_005e4480(0, 0);
            return 1;
        }
        FUN_0049bd90()->FUN_005e4480(0, 0);
        if (field_78 && FUN_00667a00(x, y))
            return FUN_0056c0a0(x - field_78->field_20.left, y - field_78->field_20.top, keys);
    }
    return 0;
}

// --- the cameras ----------------------------------------------------------------------------------

void Class_0073c824::FUN_0065aff0(Class_0073a940 *level)
{
    int left = level->field_8.left;
    int top = level->field_8.top;
    int right = level->field_8.right;
    int bottom = level->field_8.bottom;
    FUN_005fb9b0(field_8, level_index(level), (left + right) / 2, (top + bottom) / 2, -1, 1);
}

void Class_0073c824::FUN_0065b060(int x, int y, int at_once)
{
    FUN_005fb9b0(field_8, -1, x, y, -1, at_once);
}
