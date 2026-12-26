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
struct JpegProperties {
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
extern "C" int load_image_library();
extern "C" int (__stdcall *g_begin_image_library)(JpegProperties *image);   // begun
extern "C" int (__stdcall *g_end_image_library)(JpegProperties *image);     // ended
extern "C" int (__stdcall *g_read_with_image_library)(JpegProperties *image, int what);  // read: 1 the sizes, 3
                                        // the pixels

// MFC's for the images' array
inline void construct_elements(TextureImage *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

inline void destruct_elements(TextureImage *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// A file's or an image's start
struct TextureStart {
    int magic;                          // "TEX"
    int version;                        // 1
    DWORD flags;                        // the flags
};

#ifdef PORT
// The player's pictures in place of the images', noted in them (port/render/larger.h)
extern "C" void moon_find_larger(TextureImageArray *images, const char *name);

static int read_images(TextureImageArray *images, const char *name, int *sides, int *second_count, int *first_count);

extern "C" int __stdcall read_texture_file(TextureImageArray *images, const char *name, int *sides,
                                           int *second_count, int *first_count)
{
    if (!read_images(images, name, sides, second_count, first_count))
        return 0;
    moon_find_larger(images, name);
    return 1;
}

static int read_images(TextureImageArray *images, const char *name, int *sides, int *second_count, int *first_count)
#else
extern "C" int __stdcall read_texture_file(TextureImageArray *images, const char *name, int *sides,
                                           int *second_count,
                                           int *first_count)
#endif
{
    TextureStart start;
    IndexedFile file;
    file.construct_opened(name, 1);
    if (!file.good()) {
        file.destruct_called();
        return 0;
    }
    if (!file.read(&start, sizeof start)->good()) {
        file.destruct_called();
        return 0;
    }
    if (start.magic != TEX) {
        file.destruct_called();
        return 0;
    }
    if (start.version != 1) {
        file.destruct_called();
        return 0;
    }
    *sides = 1;
    if (start.flags & 0x80000000 && !file.read(sides, 4)->good()) {
        file.destruct_called();
        return 0;
    }
    *first_count = 1;
    if (start.flags & 0x40000000 && !file.read(first_count, 4)->good()) {
        file.destruct_called();
        return 0;
    }
    *second_count = 1;
    if (start.flags & 0x10000000 && !file.read(second_count, 4)->good()) {
        file.destruct_called();
        return 0;
    }
    unsigned count = *sides * *second_count * *first_count;
    if (count <= 1) {
        images->set_size(1, -1, 1);
        int result = images->elements->read(start.flags, &file);
        file.destruct_called();
        return result;
    }
    array_set_size(images, count);
    for (unsigned i = 0; i < count; i++) {
        TextureStart one;
        TextureImage *image = &images->elements[i];
        if (!file.read(&one, sizeof one)->good() || one.magic != TEX || one.version != 1
            || !image->read(one.flags, &file)) {
            file.destruct_called();
            return 0;
        }
    }
    file.destruct_called();
    return 1;
}

// Its pixels' memory, instead of what it had
static __forceinline void *room(TextureImage *image, unsigned size)
{
    DWORD *made = (DWORD *)allocate_cleared(size);
    if (image->pixels)
        deallocate(image->pixels);
    image->pixels = made;
    return made;
}

int TextureImage::read(DWORD flags, Stream *stream)
{
    if (!(flags & 2))
        return 0;
    image_flags = flags;
    width = 1;
    height = 1;
    if (!stream->read(&file_format, 4)->good())
        return 0;
    if (flags & 0x1000000 && !stream->read(&width, 4)->good())
        return 0;
    if (flags & 0x2000000 && !stream->read(&height, 4)->good())
        return 0;
    level_count = 1;
    if (flags & 4 && !stream->read(&level_count, 4)->good())
        return 0;
    if (flags & 0x10000 && !stream->read(&extra_numbers[0], 4)->good())
        return 0;
    if (flags & 0x20000 && !stream->read(&extra_numbers[1], 4)->good())
        return 0;
    if (flags & 0x40000 && !stream->read(&extra_numbers[2], 4)->good())
        return 0;
    if (flags & 0x80000 && !stream->read(&extra_numbers[3], 4)->good())
        return 0;
    unsigned level = height * width;
    unsigned pixels = level;
    for (unsigned i = 1; i < level_count; i++) {
        level >>= 2;
        pixels += level;
    }
    pixel_count = pixels;
    int result = 0;
    switch (file_format) {
    case 8:
        room(this, pixels);
        result = stream->read(this->pixels, pixels)->good();
        break;
    case 0x8888:
        room(this, pixels * 4);
        result = stream->read(this->pixels, pixels * 4)->good();
        break;
    case 0x20000888: {
        int size;
        room(this, pixels * 4);
        if (!stream->read(&size, 4)->good())
            return 0;
        BYTE *data = (BYTE *)allocate_cleared(size + 1);
        if (!stream->read(data, size)->good())
            return 0;
        result = read_jpeg(data, size);
        deallocate(data);
        break;
    }
    }
    detail_to_upload = 0;
    return result;
}

int TextureImage::read_jpeg(BYTE *data, int size)
{
    JpegProperties image;
    if (!load_image_library())
        return 0;
    if (g_begin_image_library(&image)) {
        g_end_image_library(&image);
        return 0;
    }
    image.JPGBytes = data;
    image.JPGSizeBytes = size;
    if (g_read_with_image_library(&image, 1)) {
        g_end_image_library(&image);
        return 0;
    }
    BYTE *pixels = (BYTE *)allocate_cleared(image.JPGWidth * image.JPGHeight * 3);
    if (!pixels) {
        g_end_image_library(&image);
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
    if (g_read_with_image_library(&image, 3)) {
        g_end_image_library(&image);
        return 0;
    }
    if (g_end_image_library(&image))
        return 0;
    // The original never frees pixels
    for (unsigned i = 0; i < width * height; i++)
        this->pixels[i] = ((pixels[i * 3 + 2] | 0xffffff00) << 8 | pixels[i * 3 + 1]) << 8
                      | pixels[i * 3];
    return 1;
}
