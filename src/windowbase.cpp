// What the window library's parts share in Lost Souls: the looks and what they
// name let go of and read again, a window put below the others, a text's size.
#include <windows.h>
#include "index.h"
#include "globals.h"
#include "looks.h"
#include "renderer.h"

extern "C" int __stdcall FUN_0065c660(const char *file);    // the looks read

// Rooms that are kept and only grow: one for a text's characters, one more
extern "C" WCHAR *LSDAT_00a6017c;
extern "C" int LSDAT_00a60180;
extern "C" void *LSDAT_00a60184;
extern "C" int LSDAT_00a60188;

// The looks, the sounds, the textures and the fonts let go of
extern "C" void LS_0066eab0()
{
    DAT_00a3d2e8.FUN_00668e80(0, -1, 1);
    DAT_00a3d318.FUN_00669010(0, -1, 1);
    DAT_00a3d330.FUN_0063b300(0, -1, 1);
    if (DAT_00a3d300.field_4) {
        Type_0065de70 **fonts = DAT_00a3d300.field_4;
        for (int i = DAT_00a3d300.field_8 - 1; i >= 0; i--) {
            Type_0065de70 *font = fonts[i];
            if (font) {
                font->field_52074.LS_0067dcf0();
                FUN_0071e2bc(font);
            }
        }
        FUN_0071e2bc(DAT_00a3d300.field_4);
        DAT_00a3d300.field_4 = 0;
    }
    DAT_00a3d300.field_c = 0;
    DAT_00a3d300.field_8 = 0;
}

// Another file of looks, if it is one (its value in the index): all windows
// closed, and what there was let go of
extern "C" int __stdcall FUN_00667dc0(const char *file)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        entry.release();
        return 0;
    }
    int kind = entry.field_10;
    entry.release();
    if (kind != 0x1004449)
        return 0;
    for (int i = DAT_00a3d2b0.field_8 - 1; i >= 0; i--)
        FUN_00668980(DAT_00a3d2b0.field_4[i]);
    DAT_00a3d2b0.FUN_0063b4f0(0, -1, 1);
    if (DAT_00a3d2c4)
        DAT_00a3d2c4->give_up();
    DAT_00a3d2c4 = 0;
    DAT_00a3d2e8.FUN_00668e80(0, -1, 1);
    DAT_00a3d318.FUN_00669010(0, -1, 1);
    DAT_00a3d330.FUN_0063b300(0, -1, 1);
    DAT_00a3d300.FUN_006696f0(0, -1, 1);
    if (LSDAT_00a60184) {
        FUN_0071e2bc(LSDAT_00a60184);
        LSDAT_00a60188 = 0;
    }
    LSDAT_00a60184 = 0;
    if (LSDAT_00a6017c) {
        FUN_0071e2bc(LSDAT_00a6017c);
        LSDAT_00a60180 = 0;
    }
    LSDAT_00a6017c = 0;
    return FUN_0065c660(file);
}

// Room for this many characters
extern "C" WCHAR *__stdcall LS_006711e0(int length)
{
    if (length && length > LSDAT_00a60180) {
        if (LSDAT_00a6017c) {
            FUN_0071e2bc(LSDAT_00a6017c);
            LSDAT_00a6017c = 0;
        }
        LSDAT_00a6017c = (WCHAR *)FUN_006f32e0(length * sizeof(WCHAR));
        LSDAT_00a60180 = length;
    }
    return LSDAT_00a6017c;
}

// The size a text of bytes takes
extern "C" SIZE __stdcall LS_00678500(const char *text, unsigned flags, Type_0065de70 *font,
                                      int width, int *at)
{
    Type_006fe590 bytes;
    bytes.make(text);
    LSType_00715ff0 wide;
    bytes.LS_00717dd0(&wide);
    LSType_00715ff0 held;
    held.copy(&wide);
    SIZE size = FUN_00665980(held.field_0->field_c, flags, font, width, at);
    held.release();
    wide.destroy();
    bytes.release();
    return size;
}

// A window put below all the others
extern "C" void __stdcall LS_0067c2f0(Class_0073c8d0 *window)
{
    DAT_00a3d2b0.insert_at_inline(0, window);
    for (int i = DAT_00a3d2b0.field_8 - 1; i > 0; i--)
        if (DAT_00a3d2b0.field_4[i] == window)
            DAT_00a3d2b0.remove_at(i);
}

// The place in the screen's middle for something of this size
extern "C" RECT *__stdcall LS_0067c6a0(RECT *out, const SIZE *size, int)
{
    int width = size->cx;
    int left = ((int)DAT_009dcfc8 - width) / 2;
    int height = size->cy;
    int top = ((int)DAT_009dcfc4 - height) / 2;
    out->left = left;
    out->top = top;
    out->right = width + left;
    out->bottom = height + top;
    return out;
}

// Put in a place without a look: its images let go of
int Class_0073c8d0::LS_00674530(const RECT *place)
{
    field_20 = *place;
    field_30 = 0x41;
    if (field_8.field_4) {
        Class_0073c8bc **image = field_8.field_4;
        for (int count = field_8.field_8; count; count--, image++)
            if (*image)
                (*image)->FUN_00462c20();
        FUN_0071e2bc(field_8.field_4);
        field_8.field_4 = 0;
    }
    field_8.field_c = 0;
    field_8.field_8 = 0;
    return 1;
}
