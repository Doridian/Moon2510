// The screen drawn: what the game shows, by the backend that's running
// (src/renderer.h). Its start and end, with the pictures and the climates' light
// it draws with; a frame, view by view, with the cursor over it; and the
// players' banners.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "film.h"
#include "game.h"
#include "globals.h"
#include "array.h"
#include "levels.h"
#include "player.h"
#include "scene.h"
#include "screen.h"
#include "string.h"
#include "window.h"
#include "race.h"
#include "gamestate.h"
#include "port.h"
#ifdef PORT
#include "wide.h"
#endif

extern "C" int __stdcall FUN_005fdcf0(int device, HWND window);     // the backend started,
extern "C" void __stdcall FUN_005feb00(int window);                 // and let go of
extern "C" int __stdcall FUN_005fba90(int view);    // the current one
extern "C" void __stdcall FUN_005fcc10(int set);    // the view's level is drawn, or not
extern "C" void __stdcall FUN_005fee20(int how);    // how the vertices are lit
extern "C" void FUN_005fef40();                     // a picture taken, if one was asked for
extern "C" void FUN_005ff700();                     // the frames' times
extern "C" void FUN_005ed700();
extern "C" void FUN_005feb80();
extern "C" void FUN_00658430();                     // the current view, and the windows over it
extern "C" int mouse_over_map();                    // the windows' cursor,
extern "C" int __stdcall FUN_00658780(MapObject *object, int x, int y);         // and the view's
extern "C" int is_paused();                         // whether the game is paused
extern "C" void __stdcall FUN_00469a40(int a);
extern "C" void FUN_00546c50();
extern "C" void FUN_0060c280();
extern "C" void FUN_0060cab0();
extern "C" void FUN_0060d7a0();
extern "C" void FUN_005fa4d0();                     // the camera's matrix made again
extern "C" __int64 game_clock();                    // the clock
extern "C" int FUN_006f3070();                      // its rate measured

extern "C" HWND DAT_00759f34;           // the game's window
extern "C" int g_frame_count;           // the tick
extern "C" int g_game_state;            // the game's state: 4 and up, no game is shown
extern "C" HINSTANCE g_instance;        // the game's module, for its resources
extern "C" ByteText DAT_0075a028;       // the empty string
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" float DAT_009dc7f8;          // the mouse on the screen, y as the backend has it
extern "C" float DAT_009dc7f4;
extern "C" int DAT_009dcd8c;            // the tile it's over
extern "C" int DAT_009dcd90;
extern "C" MapObject *DAT_009dcd10;         // the object it's over
extern "C" Type_009dcd6c DAT_009dcd18;  // the current view's place, copied
extern "C" int DAT_009dcd70;            // how many views there are
extern "C" int DAT_009dd0a0;            // the frames drawn
extern "C" int DAT_009dcfc0;            // the pixels of the images drawn this frame
extern "C" int DAT_007518f0;            // whether the time goes on
extern "C" int DAT_009db8f0;            // only the interface is drawn
extern "C" int DAT_007501b4;            // the cursor is drawn
extern "C" int DAT_007501b0;            // the objects are
extern "C" int DAT_009db7fc;            // the player's colour
extern "C" int DAT_00751230;            // depth is compared by the smaller
extern "C" int DAT_009db3fc;            // the view and the setting 0x5d6480 changed
extern "C" int DAT_009db3f8;
extern "C" Level *g_current_level;          // the current level

// The console's commands' settings
extern "C" int DAT_009db8b0;            // the views tinted, a colour each
extern "C" int DAT_009db8b8;            // the cursor's size, in pixels
extern "C" int DAT_009db8cc;            // the banners shown
extern "C" int DAT_009db8d4;
extern "C" int DAT_009db8d8;            // the screen under the mouse shown so many times larger
extern "C" int DAT_009db8e4;            // so many textures made each frame
extern "C" ByteText DAT_009db874;       // a texture shown
extern "C" int DAT_007501cc;            // the cursor's number, or -1

extern "C" const char DAT_00750c24[];   // where the tile's place goes, on the console

// How long the last frames took, in seconds, for Graph.DrawDistance
extern "C" float DAT_009db3e0[4];
extern "C" int DAT_009db3f0;            // the index of the oldest,
extern "C" int DAT_009db3f4;            // and of the next

// The pictures and meshes drawn with
extern "C" Texture *DAT_009db860;           // the cursors
extern "C" Texture *DAT_009db89c;           // the marks in the players' colours, by their
extern "C" Texture *DAT_009db898;           // two looks (src/options.cpp)
extern "C" Texture *DAT_009db7e8;
extern "C" Texture *DAT_009db448;
extern "C" Texture *DAT_009db850;
extern "C" Texture *DAT_009db848;           // the players' banners, an image each
extern "C" Texture *DAT_009db85c;           // the logo's three parts
extern "C" Texture *DAT_009db858;
extern "C" Texture *DAT_009db854;
extern "C" Mesh *DAT_009db86c;
extern "C" Mesh *DAT_009db868;
extern "C" Mesh *DAT_009db864;
extern "C" Mesh *LSDAT_009fca30;
extern "C" Mesh *LSDAT_009fca2c;
extern "C" const char DAT_00750b30[];       // their files
extern "C" const char DAT_00750b44[];
extern "C" const char DAT_00750b60[];
extern "C" const char DAT_00750b74[];
extern "C" const char DAT_00750b88[];
extern "C" const char DAT_00750ba0[];
extern "C" const char LSDAT_0076fb28[];
extern "C" const char LSDAT_0076fb30[];
extern "C" const char DAT_00750bb8[];
extern "C" const char DAT_00750bc0[];
extern "C" const char DAT_00750bc8[];
extern "C" const char DAT_00750bd0[];
extern "C" const char DAT_00750c58[];
extern "C" const char DAT_00750c44[];
extern "C" const char DAT_00750c30[];
extern "C" int DAT_009db904;            // how much longer the logo is shown

extern "C" ByteText DAT_009db7e4;       // the name of a movie to show

extern "C" int g_moving_shadows_on;
extern "C" int DAT_009db8a0;
extern "C" int DAT_009db8a4;
extern "C" int LSDAT_009fc73c;
extern "C" int DAT_009db87c;            // which bars a unit has when it's selected
extern "C" int DAT_009db880;            // (src/options.cpp)
extern "C" int DAT_009db884;
extern "C" int DAT_009db888;
extern "C" int DAT_009db88c;
extern "C" int DAT_009db890;
extern "C" int LSDAT_009fca4c;

#define CLOSE 0.001f
#define WHITE 0xffffffff

#define COUNT(array) (sizeof(array) / sizeof(*(array)))

__forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    if (slot)
        slot->release_reference();
    slot = mesh;
}

#define BANNER 32                       // a banner's width and height
#define BANNERS 16
#define BANNER_NUMBER(colour) ((colour) << 12)

// --- the start and the end ---------------------------------------------------------------

static __forceinline void set_climates()
{
    static const float light[PARTS][3] = {
        { 0.05f, 0.05f, 0.05f }, { 0.05f, 0.05f, 0.05f }, { 0.25f, 0.25f, 0.25f },
        { 0.35f, 0.35f, 0.35f }, { 0.35f, 0.35f, 0.35f }, { 0.3f, 0.2f, 0.15f },
    };
    static const float sun[PARTS][3] = {
        { 0.25f, 0.25f, 0.25f }, { 0.25f, 0.25f, 0.25f }, { 0.4f, 0.4f, 0.4f },
        { 0.75f, 0.75f, 0.6f }, { 0.75f, 0.75f, 0.6f }, { 0.65f, 0.4f, 0.35f },
    };
    static const float fog[PARTS][3] = {
        { 0, 0, 0 }, { 0, 0, 0 }, { 0.5f, 0.5f, 0.5f },
        { 0.7f, 0.7f, 0.7f }, { 0.7f, 0.7f, 0.7f }, { 0.6f, 0.4f, 0.3f },
    };
    static const float direction[PARTS][3] = {
        { -0.707f, -0.707f, 0 }, { 0.707f, -0.707f, 0 }, { 0.707f, 0, 0.577f },
        { 0.707f, 0.707f, 1.7f }, { -0.707f, 0.707f, 1.7f }, { -0.707f, 0, 0.577f },
    };
    static const float grey[PARTS] = { 0.5f, 0.5f, 0.8f, 1.0f, 1.0f, 0.8f };
    static const float alpha[PARTS] = { 48.0f, 48.0f, 48.0f, 56.0f, 56.0f, 48.0f };
    static const float a[PARTS] = { 2.0f, 2.0f, 4.0f, 4.0f, 4.0f, 2.0f };
    static const float b[PARTS] = { 1.0f, 1.0f, 1.3f, 1.0f, 1.0f, 1.0f };
    static const float c[PARTS] = { 0, 0, 0, -100.0f, -100.0f, 0 };

    for (int i = 0; i < PARTS; i++) {
        for (int j = 0; j < 3; j++) {
            DAT_009db4e0[i][j] = 0;
            DAT_009db498[i][j] = 0;
            DAT_009db740[i][j] = light[i][j];
            DAT_009db6f8[i][j] = sun[i][j];
            DAT_009db528[i][j] = fog[i][j];
            DAT_009db450[i][j] = direction[i][j];
            DAT_009db698[i][j] = grey[i];
            DAT_009db638[i][j] = grey[i];
            DAT_009db5d8[i][j] = grey[i];
            DAT_009db578[i][j] = grey[i];
        }
        DAT_009db698[i][3] = alpha[i];
        DAT_009db638[i][3] = 0;
        DAT_009db5d8[i][3] = 255.0f;
        DAT_009db578[i][3] = 0;
        DAT_009db7c0[i] = a[i];
        DAT_009db7a8[i] = b[i];
        DAT_009db790[i] = c[i];
    }
    DAT_009db7f0[0] = 0;
    DAT_009db7f0[1] = 0;
    DAT_009db7f0[2] = 0;
}

// The renderer started on a device, over the window. 0 if it can't be
extern "C" int __stdcall start_renderer(int device, HWND window)
{
    if (!FUN_005fdcf0(device, window))
        return 0;
    array_set_size_step(&g_seen_objects, 200, -1, 1);
    array_set_size_step(&g_seen_effects, 200, -1, 1);
    array_set_size_step(&g_seen_first_effects, 200, -1, 1);
    set_texture(DAT_009db860, FUN_005ece90(DAT_00750bd0));
    DAT_009db8a0 = 0;
    DAT_009db8a4 = 0;
    set_mesh(DAT_009db86c, load_mesh(DAT_00750bc8));
    set_mesh(DAT_009db868, load_mesh(DAT_00750bc0));
    set_mesh(DAT_009db864, load_mesh(DAT_00750bb8));
    set_mesh(LSDAT_009fca30, load_mesh(LSDAT_0076fb30));
    set_mesh(LSDAT_009fca2c, load_mesh(LSDAT_0076fb28));
    set_texture(DAT_009db89c, FUN_005ece90(DAT_00750ba0));
    set_texture(DAT_009db898, FUN_005ece90(DAT_00750b88));
    set_texture(DAT_009db7e8, FUN_005ece90(DAT_00750b74));
    set_texture(DAT_009db448, FUN_005ece90(DAT_00750b60));
    set_texture(DAT_009db850, FUN_005ece90(DAT_00750b44));
    set_texture(DAT_009db848, FUN_005ecb00(BANNER, BANNER, BANNERS, 0, DAT_00750b30));
    DAT_009db848->FUN_005ed670(1, BANNERS, 1);
    for (int i = 0; i < BANNERS; i++) {
        HeldImage banner(DAT_009db848, BANNER_NUMBER(i));
        memset(banner.pixels, 0, BANNER * BANNER * sizeof(DWORD));
    }
    DAT_009db904 = 0;
    DAT_007501a8 = 35;
    DAT_009db88c = 1;
    DAT_009db890 = 1;
    DAT_009db888 = 0;
    DAT_009db880 = 1;
    DAT_009db884 = 1;
    DAT_009db87c = 0;
    LSDAT_009fca4c = 1;
    LSDAT_009fc73c = 60;
    DAT_009db570 = 1;
    g_moving_shadows_on = 1;
    set_climates();
    return 1;
}

// Let go of, the window too if asked
extern "C" void __stdcall stop_renderer(int window)
{
    set_texture(DAT_009db860, 0);
    FUN_005feb00(window);
    set_texture(DAT_009db448, 0);
    set_texture(DAT_009db850, 0);
    set_texture(DAT_009db848, 0);
    set_texture(DAT_009db85c, 0);
    set_texture(DAT_009db858, 0);
    set_texture(DAT_009db854, 0);
    set_mesh(DAT_009db86c, 0);
    set_mesh(DAT_009db868, 0);
    set_mesh(DAT_009db864, 0);
    set_mesh(LSDAT_009fca30, 0);
    set_mesh(LSDAT_009fca2c, 0);
    set_texture(DAT_009db89c, 0);
    set_texture(DAT_009db898, 0);
    set_texture(DAT_009db7e8, 0);
    DAT_009db808.FUN_006790b0();
}

template <class T>
__forceinline void release(T *&slot)
{
    if (slot)
        slot->Release();
    slot = 0;
}

void Type_006790b0::FUN_006790b0()
{
    release(field_10);
    release(field_c);
    release(field_8);
    release(field_4);
    release(field_0);
    set_texture(field_14, 0);
    set_texture(field_18, 0);
}

// The cursors' file; 0 if there's none
extern "C" int __stdcall load_cursors(const char *file)
{
    Texture *texture = FUN_005ece90(file);
    set_texture(DAT_009db860, texture);
    return texture != 0;
}

// The name of a movie to show, set, and given
extern "C" void __stdcall set_movie(const char *name)
{
    DAT_009db7e4.assign(name);
}

extern "C" ByteText *next_movie()
{
    return &DAT_009db7e4;
}

// --- the players' banners ----------------------------------------------------------------

// A player's banner made black
extern "C" void __stdcall clear_banner(Player *player)
{
    int colour = player->colour;
    if (DAT_009db848) {
        HeldImage banner(DAT_009db848, BANNER_NUMBER(colour));
        memset(banner.pixels, 0, BANNER * BANNER * sizeof(DWORD));
    }
}

// A colour's banner from a texture's file
extern "C" void __stdcall load_banner(ByteText *name, int colour)
{
    Texture *texture = FUN_005ece90(name->chars());
    if (texture) {
        {
            HeldImage banner(DAT_009db848, BANNER_NUMBER(colour));
            HeldImage from(texture, 0);
            for (int i = 0; i < BANNER * BANNER; i++)
                banner.pixels[i] = from.pixels[i];
        }
        texture->release_reference();
    }
}

// The texts of the resources with the banners' directory and files
#define TEXT_BANNERS 0x1000

static __forceinline void load_text(ByteText &out, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(g_instance, id, text, 255);
    out.make(text, length);
}

static __forceinline void banner_file(ByteText &file, unsigned id)
{
    ByteText directory, name, path;
    load_text(directory, TEXT_BANNERS);
    load_text(name, id);
    FUN_0051b160(&path, directory.chars(), name.chars());
    name.destroy();
    directory.destroy();
    file.ref(&path);
    path.destroy();
}

// A player's banner its race's
extern "C" void __stdcall set_race_banner(Player *player)
{
    int colour = player->colour;
    ByteText file;
    file.init();
    switch (player->race) {
    case RACE_UCS:
        banner_file(file, 0x1003);
        break;
    case RACE_ED:
        banner_file(file, 0x1002);
        break;
    case RACE_LC:
        banner_file(file, 0x1004);
        break;
    default:
        file.release();
        return;
    }
    load_banner(&file, colour);
    file.release();
}

// --- the cursor --------------------------------------------------------------------------

#define ZOOMED 32                       // pixels of the screen, across and down

// The screen under the mouse shown large, at the top; right, below: of which
// pixels, from the mouse; at: where. Its texture is the caller's to let go of
static __forceinline Texture *draw_zoomed(int below, int lines, float at)
{
    int x = (int)DAT_009dc7f8;
    int y = (int)DAT_009dc7f4 + below;
    int last_x = DAT_009dcf40 - (ZOOMED - 1);
    int last_y = DAT_009dcf3c - lines;
    x = x < 0 ? 0 : x > last_x ? last_x : x;
    y = y < 0 ? 0 : y > last_y ? last_y : y;
    Texture *texture = FUN_005ecb00(ZOOMED, ZOOMED, 1, 0, 0);
    {
        HeldImage image(texture, 0);
        DAT_009dd084(x, y, x + ZOOMED - 1, y + ZOOMED - 1, image.pixels);
    }
    texture->use(0, 0x1000);
    DAT_009dd150(0, 0);
    int size = DAT_009db8d8 * ZOOMED;
    double part = 1.0f / DAT_009db8d8;
    float to = part * DAT_009dd0f4[0] + 1.0f;
    float from = (double)rounded(part) * DAT_009dd0ec[0];
    DAT_009dd064(DAT_009dd0dc[0] + at, (float)(size + (int)at) + DAT_009dd0e4[0],
                 DAT_009dd0dc[0] + 100.0f, (float)(size + 100) + DAT_009dd0dc[0],
                 from, to, from, to, WHITE, NEAREST);
    DAT_009dd150(1, 0);
    return texture;
}

// One of the cursors' images drawn, its point at x and y: the .tex says
// where that is in it, how many ticks each of its four quarters is shown for,
// and whether they go back and forth. once: only once, by the game's own count
extern "C" void __stdcall draw_cursor_image(float x, float y, float width, float height, int cursor, int once)
{
    DAT_009db860->use(cursor, 0x1000);
    const TextureImage *image = &DAT_009db860->texture_images.elements[cursor];
    int ticks = image->field_18[3];
    int back = image->field_18[2];
    if (!ticks)
        ticks = 1;
    double left = (double)image->field_18[0] * width * (1 / 32.0f);
    float right = rounded(width - left);
    float below = rounded((double)(32 - image->field_18[1]) * height * (1 / 32.0f));
    float above = rounded((double)height - below);

    ScreenPoint a, b, c, d;
    a.parts[0] = c.parts[0] = (float)(int)(x - left);
    a.parts[1] = b.parts[1] = (float)(int)((double)below + y);
    b.parts[0] = d.parts[0] = (float)(int)((double)right + x);
    c.parts[1] = d.parts[1] = (float)(int)((double)y - above);
    a.parts[2] = b.parts[2] = c.parts[2] = d.parts[2] = NEAREST;
    Colour white;
    white.set(g_colour_scale, g_colour_scale, g_colour_scale);

    int step;
    if (once) {
        step = g_interface->FUN_004834b0() / ticks;
        if (step > (back ? 6 : 3))
            return;
    } else
        step = (unsigned)g_frame_count / (unsigned)ticks;
    if (back) {
        step %= 6;
        if (step == 4)
            step = 2;
        else if (step == 5)
            step = 1;
    } else
        step &= 3;

    float half = g_texture_scale * 0.5f;
    double u = (step & 1) * half;
    float v = rounded((step >> 1 & 1) * half);
    double far_side = (double)DAT_009dd0f4[1] - 1 / 64.0f;
    float u_left = DAT_009dd0ec[1] + u + 1 / 64.0f;
    float u_right = ((step & 1) + 1.0f) * half + far_side;
    float v_top = DAT_009dd0ec[1] + v + 1 / 64.0f;
    float v_bottom = ((step >> 1 & 1) + 1.0f) * half + far_side;
    DAT_009dd160(&a, &white, u_left, v_bottom, 255.0f, &b, &white, u_right, v_bottom, 255.0f,
                 &c, &white, u_left, v_top, 255.0f);
    DAT_009dd160(&b, &white, u_right, v_bottom, 255.0f, &d, &white, u_right, v_top, 255.0f,
                 &c, &white, u_left, v_top, 255.0f);
}

#define VIEW_CURSORS 0x24               // the numbers from here on: the view's to choose

// The cursor drawn: up to four images over each other, a byte each
extern "C" void __stdcall draw_cursor(MapObject *object)
{
    int x = DAT_009dcd8c;
    int y = DAT_009dcd90;
    unsigned cursor = mouse_over_map();
    if ((int)cursor >= VIEW_CURSORS)
        cursor = FUN_00658780(object, x, y);
    else if (g_game_state < GAME_NONE && g_interface)
        g_interface->FUN_00483400();
    float width = DAT_009dd038 * 0.1f;
    float height = DAT_009dd034 * -0.1f;
#ifdef PORT
    // A tenth of half the screen's width: on a wide one as on 4:3 of its height
    float most = interface_width((float)DAT_009dcfc8, (float)DAT_009dcfc4) * 0.05f;
    width = most;
    height = height < 0 ? -most : most;
#endif
    if (DAT_009db8b8)
        width = height = (float)DAT_009db8b8;
    DAT_009dc7f8 = (float)(g_mouse_position / 8);
    double down = DAT_00a3d534 / 8;
    if (DAT_009dd034 > 0)
        down = DAT_009dcfc4 - down;
    DAT_009dc7f4 = (float)down;
    if (DAT_009db8d8 > 0 && DAT_009db8d8 < 5) {
        Texture *first = draw_zoomed(0, 0, 200.0f);
        Texture *second = draw_zoomed(1, ZOOMED - 1, 400.0f);
        second->release_reference();
        first->release_reference();
    }
    if (DAT_007501cc >= 0)
        cursor = DAT_007501cc;
    draw_cursor_image(DAT_009dc7f8, DAT_009dc7f4, width, height, cursor & 0xff, 0);
    if (cursor >> 8 & 0xff)
        draw_cursor_image(DAT_009dc7f8, DAT_009dc7f4, width, height, cursor >> 8 & 0xff, 0);
    if (cursor >> 16 & 0xff)
        draw_cursor_image(DAT_009dc7f8, DAT_009dc7f4, width, height, cursor >> 16 & 0xff, 0);
    if (cursor >> 24)
        draw_cursor_image(DAT_009dc7f8, DAT_009dc7f4, width, height, cursor >> 24, 1);
}

// --- a frame -----------------------------------------------------------------------------

#define LOGO_PART 192                   // the logo: three of these across, one down

__forceinline void load_texture(Texture *&slot, const char *file)
{
    if (!slot)
        set_texture(slot, FUN_005ece90(file));
}

// The logo over a black screen that goes away
extern "C" void draw_logo()
{
    if (DAT_009db904 <= 0) {
        DAT_009db904 = 0;
        return;
    }
    load_texture(DAT_009db85c, DAT_00750c58);
    load_texture(DAT_009db858, DAT_00750c44);
    load_texture(DAT_009db854, DAT_00750c30);
    float x = (float)((DAT_009dcf40 - 3 * LOGO_PART) >> 1);
    float y = (float)((DAT_009dcf3c - LOGO_PART) >> 1);
    int gone = abs((DAT_009db904 & 0xff) - 0x80);
    if (gone < 0x40)
        gone = 0x40;
    int alpha = (int)((1.0f - (gone - 0x40) * (1 / 64.0f)) * 255.0f);
    DWORD colour = alpha << 24 | 0xffffff;
    DAT_009db85c->use(0, 0x1000);
    g_blend_alpha();
    DAT_009dd064(0, x, 0, (float)DAT_009dcf3c, 0, 0, 0, 0, colour, CLOSE);
    DAT_009dd064(x + 3 * LOGO_PART, (float)DAT_009dcf40, 0, (float)DAT_009dcf3c, 0, 0, 0, 0, colour, CLOSE);
    DAT_009dd064(x, x + 3 * LOGO_PART, 0, y, 0, 0, 0, 0, colour, CLOSE);
    DAT_009dd064(x, x + 3 * LOGO_PART, y + LOGO_PART, (float)DAT_009dcf3c, 0, 0, 0, 0, colour, CLOSE);
    Texture *parts[3] = { DAT_009db85c, DAT_009db858, DAT_009db854 };
    for (int i = 0; i < 3; i++) {
        parts[i]->use(0, 0x1000);
        g_blend_alpha();
        DAT_009dd064(x, x + LOGO_PART, y, y + LOGO_PART, 0, 1.0f, 0, 1.0f, colour, CLOSE);
        x += LOGO_PART;
    }
    DAT_009db904 -= 4;
}

// A colour the fog has now, or black, as the backend takes it
static __forceinline void fog_colour(Colour &colour, int fog)
{
    colour.set(0, 0, 0);
    if (fog)
        colour.set(DAT_009db7f0[0], DAT_009db7f0[1], DAT_009db7f0[2]);
}

static __forceinline void fill(const RECT &place, DWORD colour, float z)
{
    DAT_009dd064((float)(unsigned)place.left, (float)(unsigned)place.right,
                 (float)(unsigned)place.top, (float)(unsigned)place.bottom, 0, 0, 0, 0, colour, z);
}

static __forceinline float shaken(float place, float by)
{
    return (0x80 - rand() % 0x100) * by * (1 / 2304.0f) + place;
}

// A view of the game drawn; object: what's under the mouse
static __forceinline void draw_view(int view, int first, int current, MapObject **object)
{
    DAT_009dcdb8 = 0;
    g_frame_number++;
    set_day_light();
    FUN_00546c50();
    RECT place = DAT_009dcd18.field_c;
    POINT mouse;
    mouse.y = (int)(DAT_009dd034 > 0 ? DAT_009dcfc4 - DAT_009dc7f4 : DAT_009dc7f4);
    mouse.x = (int)DAT_009dc7f8;
    if (PtInRect(&place, mouse)) {
        FUN_0060a5f0();
        DAT_009db8d0 = 1;
    } else {
        DAT_009db8d0 = 0;
        FUN_0060a620();
    }
    FUN_006187d0();
    Colour fog;
    fog.parts[0] = DAT_009db7f0[0] * g_colour_scale;
    fog.parts[1] = DAT_009db7f0[1] * g_colour_scale;
    fog.parts[2] = DAT_009db7f0[2] * g_colour_scale;
    fog.parts[3] = 1.0f;
    g_set_fog_colour(&fog);
    g_drawn_right = -2;
    g_drawn_bottom = -2;
    g_drawn_left = -1;
    g_drawn_top = -1;
    if (view_camera().field_bc > 0 && !is_paused() && !view_camera().field_b4) {
        FUN_005fca20(g_view_index);
        float by = view_camera().field_bc;
        float y = shaken(g_camera_record.look_at[1], by);
        float x = shaken(g_camera_record.look_at[0], by);
        FUN_005fc1e0(x, y, -1.0f, -1.0f, -1.0f, -1);
    }
    FUN_005fa4d0();
    if (!first) {
        // The first is cleared with the screen
        Colour clear;
        fog_colour(clear, FUN_006187d0() == 2);
        DAT_009dd130(0);
        g_test_depth(0);
        DWORD colour = ((int)(clear.blue() * g_colour_scale) * 0x100
                        + (int)(clear.green() * g_colour_scale)) * 0x100
                       + (int)(clear.red() * g_colour_scale);
        fill(DAT_009dcd18.field_c, colour | 0xff000000, DAT_009dcfbc - 0.001f);
        g_test_depth(1);
    }
    FUN_00546c50();
    if (FUN_0060a630()) {
        FUN_00617cc0();
        if (view_camera().field_84) {
            gather_objects(g_game_state == GAME_EDITOR, 1);
            FUN_0060d7a0();
        } else {
            gather_objects(g_game_state == GAME_EDITOR, 0);
            FUN_00612c80();
        }
        FUN_00615a90();
        if (DAT_007501b0)
            draw_objects(object);
        if (!view_camera().field_84)
            FUN_00612f30();
        draw_shadows();
        g_set_fog(0);
        draw_lamp_beams();
        g_set_fog(1);
        g_write_depth(0);
        DAT_009dd070(0);
        g_write_depth(1);
        DAT_009dcdb8 = 0;
        if (DAT_007501b0)
            draw_effects();
        g_write_depth(0);
        DAT_009dd070(0);
        g_write_depth(1);
        DAT_009dcdb8 = 0;
        FUN_00615020();
        if (view_camera().field_84)
            FUN_006111e0();
        else {
            FUN_0060c280();
            FUN_0060cab0();
        }
        draw_bars(*object);
    }
    if (view != DAT_009dcd70) {
        // The place's depth cleared for the one in it
        DAT_009dd130(0);
        g_blend_alpha();
        g_test_depth(0);
        g_write_depth(1);
        fill(DAT_009dcd18.field_c, 0, CLOSE);
        g_test_depth(1);
        g_blend_off();
    }
    if (DAT_009db8b0) {
        DAT_009dd130(0);
        g_blend_alpha();
        switch (view) {
        case 0:
            fill(place, 0x400000ff, NEAREST);
            break;
        case 1:
            fill(place, 0x4000ff00, NEAREST);
            break;
        case 2:
            fill(place, 0x40ff0000, NEAREST);
            break;
        case 3:
            fill(place, 0x40404040, NEAREST);
            break;
        }
    }
}

// A frame's time kept, and how far the land is drawn made less or more by
// the last three
static __forceinline void keep_time(__int64 time)
{
    if (!DAT_00a66d74)
        FUN_006f3070();
    int now = DAT_009db3f4;
    DAT_009db3f4 = (now + 1) % 4;
    DAT_009db3e0[now] = (KeptFloat)time / ((KeptFloat)(DWORD)DAT_00a66d74 * 1000.0f);
    if ((DAT_009db3f4 - DAT_009db3f0 + 4) % 4 == 3) {
        float longest = 0;
        for (int i = 0; i < 3; i++)
            if (DAT_009db3e0[(DAT_009db3f0 + i) % 4] >= longest)
                longest = DAT_009db3e0[(DAT_009db3f0 + i) % 4];
        DAT_009db3f0 = (DAT_009db3f0 + 1) % 4;
        if (longest > 1 / 12.0f) {
            DAT_007518bc -= 0.25f;
            return;
        }
        if (longest >= 1 / 18.0f)
            return;
    }
    DAT_007518bc += 0.25f;
}

// The screen drawn. still: the time doesn't go on in it
#ifdef PORT
// port/platform/: whether OpenGL is this thread's. The ticks' draws too, for the
// progress of a level a script loads, and nothing is seen of it in the original
bool moon_draws_here();
#endif

extern "C" void __stdcall draw_screen(int still)
{
    HWND window = DAT_00759f34;
    if (!DAT_009dd09c || GetForegroundWindow() != window)
        return;
#ifdef PORT
    if (!moon_draws_here())
        return;
#endif
    __int64 time = game_clock();
    if (DAT_009db8f0) {
        g_frame_number++;
        Colour none = { { 0, 0, 0, 0 } };
        if (DAT_009dd120(&none, 0)) {
            FUN_00658430();
            time = game_clock() - time;
            DAT_009dd124(1);
            FUN_005ff700();
        }
        keep_time(time);
        return;
    }
    if (!still)
        DAT_007518f0 = !is_paused();

    int current = g_view_index;
    Colour clear;
    fog_colour(clear, 0);
    if (current >= 0) {
        for (int i = 0; i <= DAT_009dcd70; i++) {
            if (i != current && FUN_005fba90(i == DAT_009dcd70 ? current : i)) {
                set_day_light();
                fog_colour(clear, g_game_state < GAME_NONE && g_view_index >= 0
                    && FUN_006187d0() == 2);
                FUN_005fba90(current);
                break;
            }
        }
    }
    FUN_005fef40();
    g_frame_number++;
    clear.parts[0] *= g_colour_scale;
    clear.parts[1] *= g_colour_scale;
    clear.parts[2] *= g_colour_scale;
    clear.parts[3] = 1.0f;
    if (DAT_009dd120(&clear, 1)) {
        FUN_005fee20(0);
        if (g_game_state == GAME_NOT_YET)
            FUN_00469a40(4);
        FUN_005ed700();
        FUN_005feb80();
        DAT_009dcfc0 = 0;
        DAT_009dd0a0++;
        MapObject *object = 0;
        DAT_009dc7f8 = (float)(g_mouse_position / 8);
        DAT_009dc7f4 = (float)(DAT_00a3d534 / 8);
        if (DAT_009dd034 > 0)
            DAT_009dc7f4 = DAT_009dcfc4 - DAT_009dc7f4;
        if (g_game_state < GAME_NONE && g_view_index >= 0) {
            DAT_009db7fc = g_interface->get_part()->player->colour;
            int first = 1;
            current = g_view_index;
            for (int i = 0; i <= DAT_009dcd70; i++) {
                if (i != current && FUN_005fba90(i == DAT_009dcd70 ? current : i)) {
                    draw_view(i, first, current, &object);
                    first = 0;
                }
            }
            g_test_depth(1);
            g_blend_off();
            FUN_005fba90(current);
        }
        for (int i = 0; i < DAT_009db8e4; i++) {
            Texture *texture = FUN_005ecb00(64, 64, 1, 0, 0);
            texture->use(0, 0x1000);
            if (texture)
                texture->release_reference();
        }
        DAT_009dcdb8 = 0;
        FUN_00658430();
        if (DAT_009db808.FUN_00678880())
            DAT_009db808.show_frame();
        char text[256];
        sprintf(text, DAT_00750c24, DAT_009dcd8c, DAT_009dcd90);
        print_console_at(3, 8, text);
        FUN_006193f0();
        if (DAT_007501b4)
            draw_cursor(object);
        MapObject *old = DAT_009dcd10;
        DAT_009dcd10 = object;
        if (object)
            object->references++;
        if (old)
            old->give_up();
        draw_logo();
        if (DAT_009db874.buffer && DAT_009db874.buffer->length) {
            Texture *texture = FUN_005ece90(DAT_009db874.chars());
            texture->use(0, 0x1000);
            DAT_009dd150(0, 0);
            DAT_009dd064(0, 256.0f, 0, 256.0f, 0, 1.0f, 0, 1.0f, WHITE, CLOSE);
            DAT_009dd150(1, 0);
            if (texture)
                texture->release_reference();
        }
        if (DAT_009db8d4)
            draw_test_pictures();
        if (DAT_009db8cc) {
            for (int i = 0; i < BANNERS; i++) {
                DAT_009db848->use(BANNER_NUMBER(i), 0x1000);
                int x = i % 4 * 64 + 100;
                int y = i / 4 * 64 + 100;
                DAT_009dd064((float)x + DAT_009dd0dc[1], (float)(x + BANNER) + DAT_009dd0e4[1],
                             (float)y + DAT_009dd0dc[1], (float)(y + BANNER) + DAT_009dd0e4[1],
                             DAT_009dd0ec[1], DAT_009dd0f4[1] + 1.0f,
                             DAT_009dd0ec[1], DAT_009dd0f4[1] + 1.0f,
                             WHITE, DAT_00751230 ? CLOSE : 0.5f);
            }
        }
        time = game_clock() - time;
        DAT_009dd124(1);
        FUN_005ff700();
        if (object)
            object->give_up();
    }
    keep_time(time);
}

// Only the interface drawn from now on, as a game is loaded, over a last
// picture of it; progress: its window, drawn with it. Or the game again
extern "C" void __stdcall show_only_interface(int shown, Dialog *progress)
{
    if (!shown) {
        DAT_007501b4 = 1;
        DAT_009db8f0 = 0;
        return;
    }
    DAT_007501b4 = 0;
    if (!DAT_009db8f0) {
        DAT_007518f0 = 0;
        draw_screen(1);
        draw_screen(1);
        draw_screen(1);
    }
    DAT_009db8f0 = 1;
    if (progress)
        progress->set_procedure(0, 0, 1, 0);
    draw_screen(0);
}

void Type_005d6b60::FUN_005d6b60()
{
    left = 0;
    top = 0;
    right = 0;
    bottom = 0;
}
