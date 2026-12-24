// The game's screen (src/views.h): its size and state, the views' place on
// it, the game's speed, and the level's map.
#include <windows.h>
#include "renderer.h"
#include "pages.h"
#include "game.h"
#include "view.h"
#include "views.h"

extern "C" int g_game_state;            // the game's state: 3 and up: no game is shown
extern "C" int g_ticks_a_second;        // ticks a second

extern "C" Type_00752078 g_panels_shown;
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int DAT_00a3d21c;            // how the views share it: 4 for one that leaves the panels
                                        // room
extern "C" Dialog *DAT_00a3d2c4;            // a window the panels keep, or 0
static Dialog *const DAT_0073c734 = 0;          // the null one
extern "C" int DAT_00a3d1e8;            // what a message's window was closed with: 6 for yes

extern "C" void __stdcall FUN_00668980(Window *window);             // taken off the screen
extern "C" void __stdcall set_tick_rate(int rate);  // the ticks a second set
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
extern "C" void __stdcall FUN_006681b0(Dialog *window, int a);          // the window with the keys

// The level's map
extern "C" int __stdcall FUN_00569ab0(MapScroller *map);        // it's gone



#include "mapview.h"
#include "port.h"
#include "gamestate.h"
extern "C" int __stdcall FUN_0056c0a0(int x, int y, int keys);

// A camera's record filled: the level, where it looks, the layer, and
// whether at once; -1 for what stays
extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);

extern "C" void __stdcall FUN_0064f0c0(int width, int height)
{
    g_panels_shown.field_2_21 = 0;
    g_panels_shown.field_3_30 = 0;
    g_screen_width = width;
    g_screen_height = height;
}

// A view shown or not
static __forceinline void show_view(View *view, int shown)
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
    if (g_game_state == GAME_EDITOR)
        g_interface->FUN_006c58d0();
    FUN_006536a0();
    FUN_00653c40();
    show_view(g_views[1], g_panels_shown.bits >> 7 & 1);
    show_view(g_views[2], g_panels_shown.bits >> 7 & 1);
    FUN_006681b0(0, 0);
    return 1;
}

extern "C" void __stdcall FUN_0064f0f0(int a, DWORD bits, int b)
{
    if (g_game_state < GAME_NONE) {
        g_panels_shown.bits ^= (((a ? 8 : 0) | (b ? 4 : 0) | bits) ^ g_panels_shown.bits) & 0xf;
        FUN_0064eb40(1);
        make_screen();
    } else
        g_panels_shown.bits ^= (((a ? 8 : 0) | (b ? 4 : 0) | bits) ^ g_panels_shown.bits) & 0xf;
}

extern "C" int __stdcall FUN_0064f220(DWORD bits)
{
    g_panels_shown.bits ^= (g_panels_shown.bits ^ bits) & 0xf;
    FUN_0064eb40(1);
    return make_screen();
}

// The money's panel made again
extern "C" int FUN_006501e0()
{
    if (g_top_bar) {
        g_top_bar->close(-1);
        Dialog *none = 0;
        if (g_top_bar)
            g_top_bar->give_up();
        g_top_bar = none;
    }
    int made = FUN_00650240();
    if (g_interface)
        g_interface->FUN_0048f360();
    return made;
}

extern "C" void FUN_00651fe0()
{
    Dialog *window = DAT_00a3d2c4;
    if (window && window->FUN_0049bd90_s32() && window->control(0x2120))
        FUN_00668980(window);
}

extern "C" void __stdcall FUN_00652a70(int show)
{
    if (g_panels_shown.bits & 0x20 && show)
        return;
    if (!(g_panels_shown.bits & 0x20) && !show)
        return;
    if (g_production_panel->style & 0x20 && !(g_selection_panel->dialog_flags & 0xff000000)) {
        // The panels placed for the one that takes the width, if it has changed
        if (!(g_production_panel->dialog_flags & 0xff000000) && !(g_production_panel->style & 0x10000000)) {
            if ((g_selection_panel->style & 0x10000000 && !(g_panels_shown.bits & 0x20000))
                || (!(g_selection_panel->style & 0x10000000) && g_panels_shown.bits & 0x20000)) {
                DWORD bits;
                if (g_selection_panel->style & 0x10000000)
                    bits = g_panels_shown.bits | 0x20000;
                else
                    bits = g_panels_shown.bits & ~0x20000;
                g_panels_shown.bits = bits & ~0x20;
                FUN_00651900();
                g_panels_shown.bits = bits;
            }
        }
        g_production_panel->set_shown(show ? 5 : 0);
    }
    if (show)
        g_panels_shown.bits |= 0x20;
    else
        g_panels_shown.bits &= ~0x20;
}

// The views hidden, for a page of the whole screen, or shown again
extern "C" void __stdcall FUN_00652cd0(int hide)
{
    if ((hide && g_panels_shown.bits & 0xc0000000) || (!hide && !(g_panels_shown.bits & 0xc0000000)))
        return;
    if (hide)
        g_panels_shown.bits |= (g_view_index + 1) << 30;
    show_view(g_views[0], !hide);
    show_view(g_views[1], g_panels_shown.bits & 0x80 && !hide ? 1 : 0);
    show_view(g_views[2], g_panels_shown.bits & 0x80 && !hide ? 1 : 0);
    if (!hide) {
        FUN_005fba90(g_views[(g_panels_shown.bits >> 30) - 1]->field_4);
        g_panels_shown.bits &= 0x3fffffff;
        FUN_006536a0();
        FUN_00653c40();
    }
}

extern "C" void __stdcall pause_game(int pause)
{
    if (g_game_state == GAME_CAMPAIGN || g_game_state == 1) {
        FUN_0040afc0(pause);
        if (g_interface)
            g_interface->FUN_0048f560(pause, 0);
    }
}

extern "C" void __stdcall FUN_00652df0(int pause)
{
    FUN_00699880(pause);
    if (g_interface)
        g_interface->FUN_0048f560(pause, 0);
}

// The middle of the view, or of the screen
extern "C" RECT __stdcall FUN_006547e0(const SIZE *size, int screen)
{
    RECT rect;
    if (!screen && DAT_00a3d21c == 4) {
        rect.left = (g_views[0]->field_10 + g_views[0]->field_8 - size->cx) / 2;
        rect.top = (g_views[0]->field_14 + g_views[0]->field_c - size->cy) / 2;
    } else {
        rect.left = (g_screen_width - size->cx) / 2;
        rect.top = (g_screen_height - size->cy) / 2;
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
    if (g_interface) {
        if (g_interface->field_334)
            return 1;
        g_interface->field_334 = 1;
    }
    show_message_box(text, 0, 0, &DAT_00a3d1e8, 0, g_looks[61], 0);
    return 1;
}

extern "C" void __stdcall FUN_00657bf0(int second)
{
    if (!second)
        g_panels_shown.bits |= 0x200000;
    else
        g_panels_shown.bits |= 0x400000;
}

// --- the speed --------------------------------------------------------------------------------

// Up by 5 ticks a second, to 50; down to 5; and as it was at first, 20. The
// first four do nothing in a network game's client (state 2), the others
// are the network's
static __forceinline int faster()
{
    DWORD rate = g_ticks_a_second + 5;
    if (rate > 50)
        rate = 50;
    set_tick_rate(rate);
    return g_ticks_a_second;
}

static __forceinline int slower()
{
    DWORD rate = g_ticks_a_second - 5;
    if (rate < 5)
        rate = 5;
    set_tick_rate(rate);
    return g_ticks_a_second;
}

extern "C" int FUN_0065a860()
{
    if (g_game_state != 2)
        return faster();
    return g_ticks_a_second;
}

extern "C" int FUN_0065a890()
{
    if (g_game_state != 2)
        return slower();
    return g_ticks_a_second;
}

extern "C" int FUN_0065a8c0()
{
    if (g_game_state != 2)
        set_tick_rate(20);
    return g_ticks_a_second;
}

extern "C" int __stdcall FUN_0065a8e0(int rate)
{
    if (g_game_state != 2)
        set_tick_rate(rate);
    return g_ticks_a_second;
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
    set_tick_rate(20);
    return g_ticks_a_second;
}

// --- the level's map ----------------------------------------------------------------------------

MapScroller *MapScroller::FUN_0065a950(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_00569ab0(this);
    if (field_78)
        field_78->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The image made over all of it
__forceinline void MapScroller::cover(ImageControl *image)
{
    image->FUN_0062bec0(g_empty_wide_text, 0x90080000, 0, TEMPORARY(inner_place()), parent(), -1);
}

// Made, and the image on it: another reference to it is the window's, which has
// it among its children
int MapScroller::FUN_0065a9a0(const RECT *rect, Dialog *window)
{
    Look *look = g_looks[63];
    if (!FUN_00630ff0(0x90000000, rect, look, window, 0x210f, 0x10))
        return 0;
    ImageControl *image = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    set_window(field_78, image ? image->construct() : 0);
    cover(field_78);
    ++field_78->references;
    FUN_00569650(this);
    FUN_0056b430(-1, -1, -1, -1, -1, 1);
    return 1;
}

// Its image made again, to show a texture scale times as big
void MapScroller::FUN_0065aa70(Texture *texture, int scale)
{
    ImageParts parts = { scale, scale, 2 };
    ImageColour colour = { 0, 0, 0, 0 };
    ++field_78->references;
    ImageControl *old = field_78;
    ((Dialog *)parent())->FUN_00629300(old);
    cover(field_78);
    ImageControl *image = field_78;
    colour.field_4 = (float)(image->screen_place.right - image->screen_place.left)
                     / (texture->texture_images.elements->field_c * scale);
    colour.field_c = (float)(image->screen_place.bottom - image->screen_place.top)
                     / (texture->texture_images.elements[texture->image(0, 0, 0)].field_10 * scale);
    image->FUN_0062c1b0(texture, &colour, &parts);
}

int MapScroller::FUN_0065ab80(int value, int last)
{
    if (last)
        return FUN_0056bce0(value, bar_upright ? bar_upright->field_7c : 0);
    return 0;
}

int MapScroller::FUN_0065abc0(int value, int last)
{
    if (last)
        return FUN_0056bce0(bar_across ? bar_across->field_7c : 0, value);
    return 0;
}

int MapScroller::FUN_0065ac00(int x, int y, int keys)
{
    if (!field_78)
        return 0;
    parent()->FUN_005e4480(this, 1);
    return 1;
}

__forceinline int MapScroller::captured()
{
    int kept;
    return parent()->FUN_005463a0_s28(&kept) == this && kept;
}

int MapScroller::FUN_0065ac30(int x, int y, int keys)
{
    if (captured()) {
        if (focus) {
            Control::FUN_0062b640(x, y, keys);
            parent()->FUN_005e4480(0, 0);
            return 1;
        }
        parent()->FUN_005e4480(0, 0);
        if (field_78 && contains(x, y))
            return FUN_0056c000(x - field_78->screen_place.left, y - field_78->screen_place.top, keys);
    }
    return 0;
}

int MapScroller::FUN_0065acf0(int x, int y, int keys)
{
    if (captured()) {
        if (focus) {
            FUN_00631ee0(x, y, keys);
            parent()->FUN_005e4480(0, 0);
            return 1;
        }
        parent()->FUN_005e4480(0, 0);
        if (field_78 && contains(x, y))
            return FUN_0056c0a0(x - field_78->screen_place.left, y - field_78->screen_place.top, keys);
    }
    return 0;
}

// --- the cameras ----------------------------------------------------------------------------------

void Camera::FUN_0065aff0(Level *level)
{
    int left = level->edges.left;
    int top = level->edges.top;
    int right = level->edges.right;
    int bottom = level->edges.bottom;
    FUN_005fb9b0(record_index, level_index(level), (left + right) / 2, (top + bottom) / 2, -1, 1);
}

void Camera::FUN_0065b060(int x, int y, int at_once)
{
    FUN_005fb9b0(record_index, -1, x, y, -1, at_once);
}
