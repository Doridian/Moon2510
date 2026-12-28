// The .tex files read (docs/FORMATS.md): a file of one image, or of many with
// how many there are of each part of their number; and the images in the JPEG
// format, which Intel's library decodes.
#include <windows.h>

#include "array.h"
#include "renderer.h"
#include "stream.h"
#include "../port/runtime/filefaults.h"
#include "../port/runtime/models.h"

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
extern "C" int (*g_begin_image_library)(JpegProperties *image);             // begun
extern "C" int (*g_end_image_library)(JpegProperties *image);               // ended
extern "C" int (*g_read_with_image_library)(JpegProperties *image, int what);            // read: 1 the sizes, 3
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

// The player's pictures in place of the images', noted in them (port/render/larger.h)
extern "C" void moon_find_larger(TextureImageArray *images, const char *name);

static int read_images(TextureImageArray *images, Stream *file, int *sides, int *second_count, int *first_count);

extern "C" int read_texture_file(TextureImageArray *images, const char *name, int *sides,
                                 int *second_count, int *first_count)
{
    IndexedFile file;
    file.construct_opened(name, 1);
    if (!file.good())
        if (const char *own = moon_model_file(name)) {
            file.own_finish();
            file.FileStream::open(own, 1, 0, -1);
        }
    int result = 0;
    if (file.good()) {
        moon_no_fault();
        result = read_images(images, &file, sides, second_count, first_count);
        if (!result)
            moon_file_refused(name);
    }
    file.destruct_called();
    if (result)
        moon_find_larger(images, name);
    return result;
}

static bool read_start(Stream *file, TextureStart *start)
{
    return file->read(start, sizeof *start)->good()
        && (start->magic == TEX && start->version == 1 || moon_fault("it isn't a texture"));
}

static int read_images(TextureImageArray *images, Stream *file, int *sides, int *second_count, int *first_count)
{
    TextureStart start;
    if (!read_start(file, &start))
        return 0;
    *sides = 1;
    if (start.flags & 0x80000000 && !file->read(sides, 4)->good())
        return 0;
    *first_count = 1;
    if (start.flags & 0x40000000 && !file->read(first_count, 4)->good())
        return 0;
    *second_count = 1;
    if (start.flags & 0x10000000 && !file->read(second_count, 4)->good())
        return 0;
    // A number's bits have room for so many (Texture::image_index)
    if (*sides < 0 || *sides > 0x1000 || *second_count < 0 || *second_count > 0x1000
        || *first_count < 0 || *first_count > 16)
        return moon_fault("it has too many images");
    unsigned count = *sides * *second_count * *first_count;
    if (count <= 1) {
        images->set_size(1, -1, 1);
        return images->elements->read(start.flags, file);
    }
    if (!file->holds(count, sizeof(TextureStart)))
        return moon_fault("it has fewer images than it says");
    array_set_size(images, count);
    for (unsigned i = 0; i < count; i++) {
        TextureStart one;
        if (!read_start(file, &one) || !images->elements[i].read(one.flags, file))
            return 0;
    }
    return 1;
}

// Its pixels' memory, instead of what it had
static inline void *room(TextureImage *image, unsigned size)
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
    const unsigned LARGEST = 0x4000;    // a side
    if (!width || width > LARGEST || !height || height > LARGEST || level_count > 32)
        return moon_fault("an image of no size that there can be");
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
        if (!stream->holds(pixels, 1))
            return moon_fault("an image is larger than what's there of it");
        room(this, pixels * 4);         // (what draws it takes 4 bytes a pixel)
        result = stream->read(this->pixels, pixels)->good();
        break;
    case 0x8888:
        if (!stream->holds(pixels, 4))
            return moon_fault("an image is larger than what's there of it");
        room(this, pixels * 4);
        result = stream->read(this->pixels, pixels * 4)->good();
        break;
    case 0x20000888: {
        int size;
        if (!load_image_library())
            return moon_fault("an image is a JPEG picture");
        room(this, pixels * 4);
        if (!stream->read(&size, 4)->good() || !stream->holds((unsigned)size, 1))
            return 0;
        BYTE *data = (BYTE *)allocate_cleared(size + 1);
        result = stream->read(data, size)->good() && read_jpeg(data, size);
        deallocate(data);
        break;
    }
    default:
        return moon_fault("an image of an unknown format");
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
    if (image.JPGWidth < width || image.JPGHeight < height || image.JPGWidth > 0x4000 || image.JPGHeight > 0x4000) {
        g_end_image_library(&image);
        return moon_fault("a JPEG picture is of another size than its image");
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
