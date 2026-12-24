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
extern "C" float DAT_009dd0ec[2];
extern "C" float DAT_009dd0f4[2];

// The part of the texture shown is colour's four numbers, from 0 to 1: from
// left to right, then from top to bottom
int Window::set_tiled_image(Texture *texture, const ImageColour *colour,
                            const ImageParts *parts, int filtered, int by_alpha)
{
    RECT place = {0, 0, 0, 0};
    images.set_size(0);
    float shown[4];
    shown[0] = colour->field_0;
    shown[1] = colour->field_4;
    shown[2] = colour->field_8;
    shown[3] = colour->field_c;
    WindowLook *made = (WindowLook *)allocate_cleared(sizeof(WindowLook));
    if (!made || !(made = made->construct()))
        return 0;
    // Tiles that are filtered have a seam of two around them
    int seam = (parts->field_0 > 1 || parts->field_4 > 1) && filtered ? 2 : 0;
    int kind = filtered != 0;
    int size = texture->texture_images.elements->field_c - seam * 2;
    float whole = (float)(parts->field_0 * size);
    int left = (int)(whole * shown[0] + 0.5f);
    int right = (int)(whole * shown[1] + 0.5f);
    whole = (float)(parts->field_4 * size);
    int top = (int)(whole * shown[2] + 0.5f);
    int bottom = (int)(whole * shown[3] + 0.5f);
    float across = (float)(screen_place.right - screen_place.left) / (right - left);
    float down = (float)(screen_place.bottom - screen_place.top) / (bottom - top);
    for (int layer = 0; layer < parts->field_8; layer++) {
        place.left = screen_place.left;
        int from_x = left + seam;
        int column = parts->field_0 > 1 ? left / size : 0;
        int next_x = (column + 1) * size - left;
        while (column < (parts->field_0 > 1 ? (right + size - 1) / size : 1)) {
            int to_x;
            if (parts->field_0 == 1) {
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
            int row = parts->field_4 > 1 ? top / size : 0;
            int next_y = (row + 1) * size - top;
            while (row < (parts->field_4 > 1 ? (bottom + size - 1) / size : 1)) {
                int to_y;
                if (parts->field_4 == 1) {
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
                shown[0] = (from_x + DAT_009dd0ec[kind] * 32.0f) / tile;
                shown[2] = (from_y + DAT_009dd0ec[kind] * 32.0f) / tile;
                if (width > 1)
                    shown[1] = ((width - to_x + from_x) / (width - 1) + to_x
                                + DAT_009dd0f4[kind] * 32.0f)
                        / (int)texture->texture_images.elements->field_c;
                else
                    shown[1] = (to_x + DAT_009dd0f4[kind] * 32.0f)
                        / (int)texture->texture_images.elements->field_c;
                if (height > 1)
                    shown[3] = ((height - to_y + from_y) / (height - 1) + to_y
                                + DAT_009dd0f4[kind] * 32.0f)
                        / (int)texture->texture_images.elements[texture->image(0, 0, 0)].field_10;
                else
                    shown[3] = (to_y + DAT_009dd0f4[kind] * 32.0f)
                        / (int)texture->texture_images.elements[texture->image(0, 0, 0)].field_10;
                ScreenPicture *tiled = new_rectangle(&place);
                if (!tiled)
                    return 0;
                int last = made->field_c.count;
                set_size(&made->field_c, last + 1, -1, 1, (NoSlot *)0);
                made->field_c.elements[last] = tiled;
                if (!tiled->LS_0066eda0(shown, texture,
                                        (WORD)((parts->field_4 * layer + row) * parts->field_0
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
    made->field_8 = (DWORD)-1;
    made->field_20 = (DWORD)-1;
    images.insert_at_inline(0, made);
    made->give_up();
    return 1;
}
