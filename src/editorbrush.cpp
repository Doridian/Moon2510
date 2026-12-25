// The map editor's modes and its brush (MapEditor::change_brush_size, MapEditor::set_mode,
// MapEditor::choose_height_shape to 0x6a8180): what the mouse does, how large the brush is, and its shape.
// And the console's command that makes the ground from a picture (editor_load_bmp_command).
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "console.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"
#include "marks.h"
#include "objectkind.h"

extern "C" int g_resource_load;
extern "C" int g_money_per_load;
extern "C" const WCHAR g_wide_number_format[];  // %u
extern "C" const char DAT_00740c9c[];    // %s %d
extern "C" const char DAT_00754470[];    // .bmp
extern "C" const char DAT_00754468[];    // %s.bmp
extern "C" int __stdcall redraw_level(Level *level, int what);
extern "C" void __stdcall show_tunnels(int shown);

static __forceinline void set_mode(unsigned mode)
{
    g_editor_bits = g_editor_bits & ~MODE_ALL | mode;
}

// --- the size ---------------------------------------------------------------

void MapEditor::change_brush_size(int change)
{
    switch (change) {
    case 0:
        if (g_brush_size >= 4)
            return;
        g_brush_size++;
        break;
    case 1:
        if (g_brush_size == 0)
            return;
        g_brush_size--;
        break;
    }
    if (g_editor_bits & MODE_HEIGHTS) {
        switch (g_brush_size) {
        case 0: heights_brush_tiles = 2; break;
        case 1: heights_brush_tiles = 4; break;
        case 2: heights_brush_tiles = 8; break;
        case 3: heights_brush_tiles = 12; break;
        case 4: heights_brush_tiles = 24; break;
        }
        brush_tiles = heights_brush_tiles;
        if (change >= 0 && pages[1]) {
            ((Slider *)pages[1]->control(0x449))->set_value(g_brush_size);
            heights_brush = g_brush_size;
        }
        shape_brush();
        return;
    }
    if (g_editor_bits & MODE_TUNNELS) {
        switch (g_brush_size) {
        case 0: brush_tiles = 1; break;
        case 1: brush_tiles = 2; break;
        case 2: brush_tiles = 3; break;
        case 3:
            brush_tiles = 3;
            g_brush_size = 2;
            break;
        }
        for (int i = 0; i < 3; i++)
            ((Button *)pages[4]->control(0x4cd + i))
                ->set_checked(i == g_brush_size ? 1 : 0);
        shape_brush();
        return;
    }
    if (g_editor_bits & (MODE_KINDS | MODE_RESOURCES | 0x18000)) {
        switch (g_brush_size) {
        case 0:
            if (g_editor_bits & MODE_KINDS)
                g_brush_is_corner = 1;  // a tile's corner alone
            else
                g_brush_size++;
            kinds_brush_tiles = 1;
            break;
        case 1: kinds_brush_tiles = 1; g_brush_is_corner = 0; break;
        case 2: kinds_brush_tiles = 3; g_brush_is_corner = 0; break;
        case 3: kinds_brush_tiles = 5; g_brush_is_corner = 0; break;
        case 4: kinds_brush_tiles = 7; g_brush_is_corner = 0; break;
        }
        brush_tiles = kinds_brush_tiles;
        if (change >= 0) {
            if (g_editor_bits & MODE_KINDS && pages[0]) {
                ((Slider *)pages[0]->control(0x420))->set_value(g_brush_size);
                kinds_brush = g_brush_size;
                shape_brush();
                return;
            }
            if (pages[3]) {
                ((Slider *)pages[3]->control(0x48e))->set_value(g_brush_size);
                laid_brush = g_brush_size;
            }
        }
    }
    shape_brush();
}

// --- the mode ---------------------------------------------------------------

// The pointer's picture for the kind of building to put
static __forceinline int building_mark(int kind)
{
    switch (kind) {
    case 0: return 0x3b;
    case 1: return 0x38;
    case 2: return 0x39;
    case 3: return 0x3a;
    }
    return 0;
}

void MapEditor::set_mode(int mode)
{
    switch (g_editor_bits & MODE_ALL) {  // the mode before let go of
    case MODE_TUNNELS:
        show_tunnels(0);
        if (is_marking)
            order_marks.hide_place();
        is_marking = 0;
        break;
    case MODE_OBJECTS:
        if (!(g_editor_bits & 13) && race > 0 && object_line >= 0 && chosen
            && is_kind(chosen, OBJECT_BUILDING))
            order_marks.hide_place();
        break;
    case MODE_LAID:
        if (is_marking)
            order_marks.hide_place();
        is_marking = 0;
        break;
    }
    can_put = 1;
    switch (mode) {
    case 0:
        ::set_mode(0);
        brush_tiles = 1;
        break;
    case MODE_RESOURCES: {
        ::set_mode(MODE_RESOURCES);
        change_brush_size(2);
        WideText none;
        none.init();
        resources = 0;
        for (int y = g_current_level->edges.top; y < g_current_level->edges.bottom; y++)
            for (int x = g_current_level->edges.left; x < g_current_level->edges.right; x++)
                resources += g_resources[y][x];
        none.release();
        WideText text;
        text.init();
        format_wide(&text, g_wide_number_format, (unsigned)(resources * g_money_per_load) / g_resource_load);
        pages[3]->set_wide_text(0x52d, &text);
        show_resources();
        g_mark_pictures[0] = 0x37;
        text.release();
        break;
    }
    case MODE_TUNNELS:
        ::set_mode(MODE_TUNNELS);
        show_tunnels(((Button *)pages[4]->control(0x4d7))->is_checked());
        g_brush_size = tunnel_size;
        change_brush_size(2);
        g_mark_pictures[0] = 12;
        g_mark_pictures[1] = 13;
        g_mark_pictures[2] = 12;
        break;
    case MODE_KINDS:
        ::set_mode(MODE_KINDS);
        ground_kind = kind_button;
        g_brush_size = kinds_brush;
        change_brush_size(-1);
        choose_ground_kind(kind_button);
        break;
    case MODE_HEIGHTS:
        ::set_mode(MODE_HEIGHTS);
        ground_kind = height_shape;
        g_brush_size = heights_brush;
        change_brush_size(-1);
        shape_brush();
        choose_height_shape(height_shape);
        break;
    case MODE_OBJECTS: {
        ::set_mode(MODE_OBJECTS);
        int mark = building_mark(race);
        if (g_editor_bits & 5)
            mark = 0x3b;
        g_mark_pictures[0] = mark;
        g_mark_pictures[1] = 0x3c;
        can_put = 0;
        field_870 = 1;
        break;
    }
    case MODE_LAID:
        ::set_mode(MODE_LAID);
        brush_tiles = 0;
        if (laid_brush == 1)
            order_marks.begin_narrow_bridge(1);
        else
            order_marks.begin_wide_bridge(1);
        can_put = 0;
        is_marking = 1;
        break;
    case 0x1000:
        ::set_mode(0x1000);
        g_mark_pictures[0] = building_mark(race);
        g_mark_pictures[1] = 0x3c;
        can_put = 0;
        field_870 = 1;
        break;
    case 0x2000:
        ::set_mode(0x2000);
        can_put = 0;
        field_870 = 1;
        brush_tiles = 1;
        footprint = 0x3a000008;
        g_mark_pictures[0] = 0x3b;
        g_mark_pictures[1] = 0x3c;
        break;
    case 0x4000:
        ::set_mode(0x4000);
        brush_tiles = 1;
        g_mark_pictures[0] = 0x36;
        break;
    case 0x8000:
        g_mark_pictures[0] = 0x32;
        ::set_mode(0x8000);
        change_brush_size(2);
        group_a_pressed = 0;
        break;
    case 0x10000:
        ::set_mode(0x10000);
        change_brush_size(2);
        group_b_pressed = 0;
        g_mark_pictures[0] = 0x35;
        break;
    }
}

// The button of one of the ways to change the heights pressed or not
#define PRESS(id, pressed)                                                      \
    ((Button *)pages[1]->control(id))->set_checked(pressed)

void MapEditor::choose_height_shape(int shape)
{
    if (!(g_editor_bits & MODE_HEIGHTS)) {
        ((TabControl *)child(g_selection_panel, 0x210d))->show_page(1);
        if (g_editor_preview)
            g_editor_preview->set_shown(0);
        set_mode(MODE_HEIGHTS);
        g_brush_size = heights_brush;
        change_brush_size(-1);
    }
    switch (height_shape) {
    case 0: PRESS(0x430, 0); break;
    case 1: PRESS(0x431, 0); break;
    case 2: PRESS(0x432, 0); break;
    case 3: PRESS(0x433, 0); break;
    case 4: PRESS(0x434, 0); break;
    case 5: PRESS(0x435, 0); break;
    case 6: PRESS(0x436, 0); break;
    case 7: PRESS(0x437, 0); break;
    case 8: PRESS(0x438, 0); break;
    }
    int mark = 0;
    ground_kind = shape;
    height_shape = shape;
    switch (shape) {
    case 0: PRESS(0x430, 1); mark = 0x25; break;
    case 1: PRESS(0x431, 1); mark = 0x26; break;
    case 2: PRESS(0x432, 1); mark = 0x27; break;
    case 3: PRESS(0x433, 1); mark = 0x28; break;
    case 4: PRESS(0x434, 1); mark = 0x29; break;
    case 5: PRESS(0x435, 1); mark = 0x2a; break;
    case 6: PRESS(0x436, 1); mark = 0x2b; break;
    case 7: PRESS(0x437, 1); mark = 0x2c; break;
    case 8: PRESS(0x438, 1); mark = 0x2d; break;
    case 10: mark = 0x2f; break;
    }
    shape_brush();
    g_mark_pictures[0] = mark;
}

// --- its shape --------------------------------------------------------------

// The brush's tiles within half its size of its middle set to an expression
// of their distance (distance, half), the others to 0; and 0 one tile beyond
#define ROUND(value)                                                            \
    {                                                                           \
        int x, y;                                                               \
        for (y = 0; y < brush_tiles; y++) {                                     \
            for (x = 0; x < brush_tiles; x++) {                                 \
                int half = brush_tiles / 2;                                     \
                double distance = sqrt((centre - y) * (centre - y)              \
                                       + (centre - x) * (centre - x));          \
                if (distance < half)                                            \
                    brush_shape[y][x] = (BYTE)(int)(value);                     \
                else                                                            \
                    brush_shape[y][x] = 0;                                      \
            }                                                                   \
            brush_shape[y][x] = 0;                                              \
        }                                                                       \
        for (x = 0; x <= brush_tiles; x++)                                      \
            brush_shape[y][x] = 0;                                              \
    }

void MapEditor::shape_brush()
{
    int force = noise_force;
    if (g_editor_bits & MODE_KINDS)
        return;
    float centre = (brush_tiles - 1) * 0.5f;
    switch (ground_kind) {
    case 0: {                           // a hill,
        float step = 3.1415925f / (brush_tiles + 1);
        ROUND(cos(distance * step) * force)
        break;
    }
    case 1:                             // a cone,
        ROUND((1.0f - distance / half) * force)
        break;
    case 2:
    case 7: {                           // a hill of random heights
        float step = 3.1415925f / (brush_tiles + 1);
        ROUND((land_random() - 0x3fff) * 6.1038882e-05f * (cos(distance * step) * force) + 100.0f)
        break;
    }
    case 3:
    case 6:                             // or a flat one
        ROUND(force)
        break;
    case 4:
        ROUND(1)
        break;
    case 5:
    case 8:
    case 10:
        ROUND(1)
        break;
    case 9: {                           // three tiles each way
        memset(brush_shape, 0, sizeof brush_shape);
        int middle = brush_tiles / 2;
        for (int y = middle - 1; y <= middle + 1; y++)
            for (int x = middle - 1; x <= middle + 1; x++)
                brush_shape[y][x] = 1;
        break;
    }
    }
}

// --- the ground from a picture ----------------------------------------------

// The console's command: a picture's name (.bmp, 8 bits a pixel, not packed)
// and how much the ground rises for each step of its grey, 16 without. What
// the picture doesn't cover is as high as its edge
extern "C" int __stdcall editor_load_bmp_command(const char *text)
{
    RECT edges = g_current_level->edges;
    int most = -1000, least = 1000;
    char name[64];
    int scale;
    int count = sscanf(text, DAT_00740c9c, name, &scale);
    if (!count)
        return 0;
    if (count == 1)
        scale = 16;
    if (!strstr(name, DAT_00754470))
        sprintf(name, DAT_00754468, name);
    HANDLE file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
        return 0;
    DWORD size = GetFileSize(file, 0);
    BYTE *picture = (BYTE *)allocate_cleared(size);
    if (!picture)
        return 0;
    DWORD read;
    if (!ReadFile(file, picture, size, &read, 0) || read != size) {
        CloseHandle(file);
        return 0;
    }
    CloseHandle(file);
    const BITMAPFILEHEADER *header = (const BITMAPFILEHEADER *)picture;
    const BITMAPINFOHEADER *info = (const BITMAPINFOHEADER *)(picture + sizeof(BITMAPFILEHEADER));
    if (header->bfType != 0x4d42 || info->biBitCount != 8 || info->biCompression != 0) {
        deallocate(picture);
        return 0;
    }
    int x, y, i;
    for (y = edges.top; y < edges.bottom; y++)
        for (x = edges.left; x < edges.right; x++) {
            g_ground_height[y][x] = 0x800;
            tell_map(2, x, y, 0);
            g_heights_reached[0][y][x] = 0x800;
        }
    const BYTE *pixels = picture + header->bfOffBits;
    int width = info->biWidth, height = info->biHeight;
    int beside = edges.right - width - 1;
    int below = edges.bottom - height - 1;
    int right = edges.left + width;
    if (right >= edges.right)
        right = edges.right;
    int bottom = edges.top + height;
    if (bottom >= edges.bottom)
        bottom = edges.bottom;
    int rest = ((width + 3) & ~3) - right + edges.left;
    const BYTE *pixel = pixels;
    for (y = edges.top; y < bottom; y++) {
        for (x = edges.left + 1; x < right; x++) {
            int grey = *pixel++;
            if (grey > most)
                most = grey;
            if (grey < least)
                least = grey;
        }
        pixel += rest + 1;
    }
    // (the edge's top is counted twice, as the original does)
    pixel = pixels;
    bottom += edges.top;
    for (y = bottom - 1; y >= edges.top; y--) {
        for (x = edges.left + 1; x < right; x++)
            set_ground(x, y, (*pixel++ - least) * scale + g_ground_height[y][x]);
        pixel += rest + 1;
        for (i = 0; i <= beside; i++)
            set_ground(x + i, y, g_ground_height[y][x - 1]);
    }
    for (i = 0; i <= below; i++)
        for (x = edges.left + 1; x < edges.right; x++)
            set_ground(x, bottom + i, g_ground_height[bottom - 1][x]);
    deallocate(picture);
    redraw_level(g_current_level, 0);
    return 1;
}
