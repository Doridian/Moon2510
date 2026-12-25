// An image control's picture made of its texture's images, which lie beside
// each other as tiles, one layer over the other (src/widgets.h).
#include <windows.h>
#include <string.h>
#include "globals.h"
#include "lookarrays.h"
#include "looks.h"
#include "mesh.h"
#include "renderer.h"
#include "widgets.h"

// Added to the edges of a rectangle's part of a texture, as src/text.cpp
// does: without a filter and with one
extern "C" float g_texture_edge_offset[2];
extern "C" float g_texture_far_edge_offset[2];

// The part of the texture shown is four numbers, from 0 to 1: from left to
// right, then from top to bottom
int Window::set_tiled_image(Texture *texture, const ShownPart *part,
                            const ImageParts *parts, int filtered, int by_alpha)
{
    RECT place = {0, 0, 0, 0};
    images.set_size(0);
    float shown[4];
    shown[0] = part->left;
    shown[1] = part->right;
    shown[2] = part->top;
    shown[3] = part->bottom;
    WindowLook *made = (WindowLook *)allocate_cleared(sizeof(WindowLook));
    if (!made || !(made = made->construct()))
        return 0;
    // Tiles that are filtered have a seam of two around them
    int seam = (parts->columns > 1 || parts->rows > 1) && filtered ? 2 : 0;
    int kind = filtered != 0;
    int size = texture->texture_images.elements->width - seam * 2;
    float whole = (float)(parts->columns * size);
    int left = (int)(whole * shown[0] + 0.5f);
    int right = (int)(whole * shown[1] + 0.5f);
    whole = (float)(parts->rows * size);
    int top = (int)(whole * shown[2] + 0.5f);
    int bottom = (int)(whole * shown[3] + 0.5f);
    float across = (float)(screen_place.right - screen_place.left) / (right - left);
    float down = (float)(screen_place.bottom - screen_place.top) / (bottom - top);
    for (int layer = 0; layer < parts->layers; layer++) {
        place.left = screen_place.left;
        int from_x = left + seam;
        int column = parts->columns > 1 ? left / size : 0;
        int next_x = (column + 1) * size - left;
        while (column < (parts->columns > 1 ? (right + size - 1) / size : 1)) {
            int to_x;
            if (parts->columns == 1) {
                place.right = screen_place.right;
                to_x = right;
            } else if (next_x > right) {
                place.right = screen_place.right;
                to_x = right % size + seam;
            } else {
                place.right = (int)(next_x * across) + screen_place.left;
                to_x = size + seam;
            }
            place.top = screen_place.top;
            int from_y = top + seam;
            int row = parts->rows > 1 ? top / size : 0;
            int next_y = (row + 1) * size - top;
            while (row < (parts->rows > 1 ? (bottom + size - 1) / size : 1)) {
                int to_y;
                if (parts->rows == 1) {
                    place.bottom = screen_place.bottom;
                    to_y = bottom;
                } else if (next_y > bottom) {
                    place.bottom = screen_place.bottom;
                    to_y = bottom % size + seam;
                } else {
                    place.bottom = (int)(next_y * down) + screen_place.top;
                    to_y = size + seam;
                }
                int width = place.right - place.left;
                int height = place.bottom - place.top;
                float tile = (float)(size + seam * 2);
                shown[0] = (from_x + g_texture_edge_offset[kind] * 32.0f) / tile;
                shown[2] = (from_y + g_texture_edge_offset[kind] * 32.0f) / tile;
                if (width > 1)
                    shown[1] = ((width - to_x + from_x) / (width - 1) + to_x
                                + g_texture_far_edge_offset[kind] * 32.0f)
                        / (int)texture->texture_images.elements->width;
                else
                    shown[1] = (to_x + g_texture_far_edge_offset[kind] * 32.0f)
                        / (int)texture->texture_images.elements->width;
                if (height > 1)
                    shown[3] = ((height - to_y + from_y) / (height - 1) + to_y
                                + g_texture_far_edge_offset[kind] * 32.0f)
                        / (int)texture->texture_images.elements[texture->image(0, 0, 0)].height;
                else
                    shown[3] = (to_y + g_texture_far_edge_offset[kind] * 32.0f)
                        / (int)texture->texture_images.elements[texture->image(0, 0, 0)].height;
                ScreenPicture *tiled = new_rectangle(&place);
                if (!tiled)
                    return 0;
                int last = made->pieces.count;
                set_size(&made->pieces, last + 1, -1, 1, (NoSlot *)0);
                made->pieces.elements[last] = tiled;
                if (!tiled->make_picture(shown, texture,
                                         (WORD)((parts->rows * layer + row) * parts->columns
                                                + column),
                                         0xffffffff, 0, filtered, by_alpha, 0, 0, 0))
                    return 0;
                place.top = place.bottom;
                from_y = seam;
                row++;
                next_y += size;
            }
            place.left = place.right;
            from_x = seam;
            column++;
            next_x += size;
        }
    }
    made->state = (DWORD)-1;
    made->text_flags = (DWORD)-1;
    images.insert_at_inline(0, made);
    made->give_up();
    return 1;
}
