// The .tex files read (docs/FORMATS.md): a file of one image, or of many with
// how many there are of each part of their number; and the images in the JPEG
// format, which Intel's library decodes.
#include <windows.h>

#include "array.h"
#include "renderer.h"
#include "stream.h"

const int TEX = 0x584554;               // "TEX"

// What Intel's library is told and tells (its JPEG_CORE_PROPERTIES, from the
// names its documentation gives them); the rest is its own
struct Type_0061ae50 {
    int UseJPEGPROPERTIES;
    BYTE *DIBBytes;
    DWORD DIBWidth;
    int DIBHeight;
    DWORD DIBPadBytes;
    DWORD DIBChannels;
    DWORD DIBColor;                     // 2: blue first
    DWORD DIBSubsampling;
    const char *JPGFile;
    BYTE *JPGBytes;
    DWORD JPGSizeBytes;
    DWORD JPGWidth;
    DWORD JPGHeight;
    DWORD JPGChannels;
    DWORD JPGColor;                     // 3: a luminance and two colours, 4: grey
    BYTE unknown_3c[0x4e30 - 0x3c];
};

// The library taken in, 0 without; its functions
extern "C" int FUN_005c2850();
extern "C" int (__stdcall *DAT_009db26c)(Type_0061ae50 *image);             // begun
extern "C" int (__stdcall *DAT_009db268)(Type_0061ae50 *image);             // ended
extern "C" int (__stdcall *DAT_009db264)(Type_0061ae50 *image, int what);   // read: 1 the sizes, 3
                                        // the pixels

// MFC's for the images' array
inline void construct_elements(Type_0061a5b0 *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_00619e20();
}

inline void destruct_elements(Type_0061a5b0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0061b350(0);
}

// Lost Souls' file is 8 bytes more than the first game's (src/stream.h)
class __declspec(novtable) File : public Class_0073d0b4 {
public:
    BYTE unknown_38[8];
};

// A file's or an image's start
struct Type_00619e40 {
    int field_0;                        // "TEX"
    int field_4;                        // 1
    DWORD field_8;                      // the flags
};

extern "C" int __stdcall FUN_00619e40(Class_0073ae50 *images, const char *name, int *sides, int *b,
                                      int *c)
{
    Type_00619e40 start;
    File file;
    file.FUN_006f5730(name, 1);
    if (!file.good()) {
        file.FUN_006f5910();
        return 0;
    }
    if (!file.FUN_006f4590(&start, sizeof start)->good()) {
        file.FUN_006f5910();
        return 0;
    }
    if (start.field_0 != TEX) {
        file.FUN_006f5910();
        return 0;
    }
    if (start.field_4 != 1) {
        file.FUN_006f5910();
        return 0;
    }
    *sides = 1;
    if (start.field_8 & 0x80000000 && !file.FUN_006f4590(sides, 4)->good()) {
        file.FUN_006f5910();
        return 0;
    }
    *c = 1;
    if (start.field_8 & 0x40000000 && !file.FUN_006f4590(c, 4)->good()) {
        file.FUN_006f5910();
        return 0;
    }
    *b = 1;
    if (start.field_8 & 0x10000000 && !file.FUN_006f4590(b, 4)->good()) {
        file.FUN_006f5910();
        return 0;
    }
    unsigned count = *sides * *b * *c;
    if (count <= 1) {
        images->FUN_0061b020(1, -1, 1);
        int result = images->field_4->FUN_0061a2b0(start.field_8, &file);
        file.FUN_006f5910();
        return result;
    }
    array_set_size(images, count);
    for (unsigned i = 0; i < count; i++) {
        Type_00619e40 one;
        if (!file.FUN_006f4590(&one, sizeof one)->good() || one.field_0 != TEX || one.field_4 != 1
            || !images->field_4[i].FUN_0061a2b0(one.field_8, &file)) {
            file.FUN_006f5910();
            return 0;
        }
    }
    file.FUN_006f5910();
    return 1;
}

// Its pixels' memory, instead of what it had
static __forceinline void *room(Type_0061a5b0 *image, unsigned size)
{
    DWORD *made = (DWORD *)FUN_006f32e0(size);
    if (image->field_2c)
        FUN_0071e2bc(image->field_2c);
    image->field_2c = made;
    return made;
}

int Type_0061a5b0::FUN_0061a2b0(DWORD flags, Class_0073d078 *stream)
{
    if (!(flags & 2))
        return 0;
    field_4 = flags;
    field_c = 1;
    field_10 = 1;
    if (!stream->FUN_006f4590(&field_8, 4)->good())
        return 0;
    if (flags & 0x1000000 && !stream->FUN_006f4590(&field_c, 4)->good())
        return 0;
    if (flags & 0x2000000 && !stream->FUN_006f4590(&field_10, 4)->good())
        return 0;
    field_14 = 1;
    if (flags & 4 && !stream->FUN_006f4590(&field_14, 4)->good())
        return 0;
    if (flags & 0x10000 && !stream->FUN_006f4590(&field_18[0], 4)->good())
        return 0;
    if (flags & 0x20000 && !stream->FUN_006f4590(&field_18[1], 4)->good())
        return 0;
    if (flags & 0x40000 && !stream->FUN_006f4590(&field_18[2], 4)->good())
        return 0;
    if (flags & 0x80000 && !stream->FUN_006f4590(&field_18[3], 4)->good())
        return 0;
    unsigned level = field_10 * field_c;
    unsigned pixels = level;
    for (unsigned i = 1; i < field_14; i++) {
        level >>= 2;
        pixels += level;
    }
    field_28 = pixels;
    int result = 0;
    switch (field_8) {
    case 8:
        room(this, pixels);
        result = stream->FUN_006f4590(field_2c, pixels)->good();
        break;
    case 0x8888:
        room(this, pixels * 4);
        result = stream->FUN_006f4590(field_2c, pixels * 4)->good();
        break;
    case 0x20000888: {
        int size;
        room(this, pixels * 4);
        if (!stream->FUN_006f4590(&size, 4)->good())
            return 0;
        BYTE *data = (BYTE *)FUN_006f32e0(size + 1);
        if (!stream->FUN_006f4590(data, size)->good())
            return 0;
        result = FUN_0061ae50(data, size);
        FUN_0071e2bc(data);
        break;
    }
    }
    field_54 = 0;
    return result;
}

int Type_0061a5b0::FUN_0061ae50(BYTE *data, int size)
{
    Type_0061ae50 image;
    if (!FUN_005c2850())
        return 0;
    if (DAT_009db26c(&image)) {
        DAT_009db268(&image);
        return 0;
    }
    image.JPGBytes = data;
    image.JPGSizeBytes = size;
    if (DAT_009db264(&image, 1)) {
        DAT_009db268(&image);
        return 0;
    }
    BYTE *pixels = (BYTE *)FUN_006f32e0(image.JPGWidth * image.JPGHeight * 3);
    if (!pixels) {
        DAT_009db268(&image);
        return 0;
    }
    image.DIBWidth = image.JPGWidth;
    image.DIBHeight = image.JPGHeight;
    image.DIBChannels = 3;
    image.DIBColor = 2;
    image.DIBPadBytes = 0;
    image.DIBBytes = pixels;
    switch (image.JPGChannels) {
    case 3:
        image.JPGColor = 3;
        break;
    case 1:
        image.JPGColor = 4;
        break;
    default:
        image.DIBColor = 0xff;
        image.JPGColor = 0xff;
        break;
    }
    if (DAT_009db264(&image, 3)) {
        DAT_009db268(&image);
        return 0;
    }
    if (DAT_009db268(&image))
        return 0;
    // The original never frees pixels
    for (unsigned i = 0; i < field_c * field_10; i++)
        field_2c[i] = ((pixels[i * 3 + 2] | 0xffffff00) << 8 | pixels[i * 3 + 1]) << 8
                      | pixels[i * 3];
    return 1;
}
