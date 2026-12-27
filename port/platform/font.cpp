#include "font.h"
#include "error.h"
#include "system.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H

namespace platform {

namespace {

// The files of a face: regular, bold, italic, both. In the order they're
// looked for: the face itself, then what stands for it
struct Face {
    const char *name;
    const char *files[4];
};
const Face FACES[] = {
    {"Arial", {"arial.ttf", "arialbd.ttf", "ariali.ttf", "arialbi.ttf"}},
    {"Arial", {"arial.ttf", "arial bold.ttf", "arial italic.ttf", "arial bold italic.ttf"}},      // a Mac's
    {"Arial", {"LiberationSans-Regular.ttf", "LiberationSans-Bold.ttf", "LiberationSans-Italic.ttf",
               "LiberationSans-BoldItalic.ttf"}},
    // The console's
    {"FIXEDSYS", {"LiberationMono-Regular.ttf", "LiberationMono-Bold.ttf",
                  "LiberationMono-Italic.ttf", "LiberationMono-BoldItalic.ttf"}},
    {"FIXEDSYS", {"consola.ttf", "consolab.ttf", "consolai.ttf", "consolaz.ttf"}},     // Windows has it
    {"FIXEDSYS", {"courier new.ttf", "courier new bold.ttf", "courier new italic.ttf", "courier new bold italic.ttf"}},     // and a Mac this
};

std::mutex lock;                        // FreeType's library, and all that's below
FT_Library library;
std::vector<std::string> own_directories;
std::map<std::string, std::string> found_files;         // by name in small letters
std::map<std::string, std::vector<uint8_t>> contents;   // of those that were used, by path: the faces read them
bool searched;

std::string small(std::string text)
{
    for (char &c : text)
        if (c >= 'A' && c <= 'Z')
            c += 32;
    return text;
}

// The first file of a name stays: directories are looked at in their order
void search(const std::string &directory, int depth)
{
    std::vector<std::string> names;
    if (!os::list_names(directory, &names))
        return;
    std::sort(names.begin(), names.end());
    for (const std::string &name : names) {
        std::string path = directory + "/" + name;
        os::PathInfo info;
        if (name[0] == '.' || !os::path_info(path, &info))
            continue;
        if (info.directory && depth)
            search(path, depth - 1);
        else if (info.file)
            found_files.emplace(small(name), path);
    }
}

void search_all()
{
    if (searched)
        return;
    searched = true;
    found_files.clear();
    for (size_t i = own_directories.size(); i--;)
        search(own_directories[i], 1);
    for (const os::FontDirectory &one : os::font_directories())
        search(one.path, one.depth);
}

// A font's file as a whole: FreeType itself would open it by a name in Windows' old 8 bits
const std::vector<uint8_t> &content_of(const std::string &path)
{
    std::vector<uint8_t> &all = contents[path];
    FILE *file = all.empty() ? os::open_stream(path, "rb") : nullptr;
    if (!file)
        return all;
    uint8_t block[0x4000];
    while (size_t got = fread(block, 1, sizeof block, file))
        all.insert(all.end(), block, block + got);
    fclose(file);
    return all;
}

int rounded(FT_Pos value) { return (int)((value + 32) >> 6); }

class FreeTypeFont : public Font {
public:
    FreeTypeFont(FT_Face face, const std::string &path) : face(face), path(path) {}
    ~FreeTypeFont() override
    {
        std::lock_guard<std::mutex> held(lock);
        FT_Done_Face(face);
    }

    bool size(const FontWanted &wanted);
    const FontMetrics &metrics() const override { return sizes; }
    int advance(char16_t character) override;
    void draw(char16_t character, Picture *to, int x, int y) override;
    const std::string &file() const override { return path; }

private:
    int fixed_width(int pixels);
    bool read_vdmx(int height, int *pixels, int *ascent, int *descent);

    FT_Face face;
    std::string path;
    FontMetrics sizes = {};
    int missing = -1;                   // the width of what the font hasn't got
};

const FT_Int32 LOAD = FT_LOAD_TARGET_MONO | FT_LOAD_NO_BITMAP;

int FreeTypeFont::fixed_width(int pixels)
{
    return !FT_Set_Pixel_Sizes(face, 0, pixels) && !FT_Load_Char(face, '0', LOAD)
               ? rounded(face->glyph->metrics.horiAdvance) : 0;
}

// The table some fonts have of how high they are at each size, which Windows
// takes before their general numbers. A line's height (positive) gets the largest
// size that isn't higher
bool FreeTypeFont::read_vdmx(int height, int *pixels, int *ascent, int *descent)
{
    FT_ULong size = 0;
    if (FT_Load_Sfnt_Table(face, FT_MAKE_TAG('V', 'D', 'M', 'X'), 0, nullptr, &size) || size < 6
        || size > 0x100000)
        return false;
    std::vector<uint8_t> table(size);
    if (FT_Load_Sfnt_Table(face, FT_MAKE_TAG('V', 'D', 'M', 'X'), 0, table.data(), &size))
        return false;
    auto half = [&](size_t at) { return at + 2 <= size ? table[at] << 8 | table[at + 1] : 0; };
    int ratios = half(4);
    for (int i = 0; i < ratios; i++) {
        size_t at = 6 + i * 4;
        if (at + 4 > size)
            return false;
        // a set of characters, and for which proportions: for all, or 1 to 1
        int x = table[at + 1], first = table[at + 2], last = table[at + 3];
        if (!((!x && !first && !last) || (x == 1 && first <= 1 && last >= 1)))
            continue;
        size_t group = half(6 + ratios * 4 + i * 2);
        int count = half(group);
        bool found = false;
        for (int j = 0; j < count; j++) {
            size_t line = group + 4 + j * 6;
            if (line + 6 > size)
                return false;
            int above = (int16_t)half(line + 2), below = -(int16_t)half(line + 4);
            if (height < 0 ? half(line) != -height : above + below > height)
                continue;
            *pixels = half(line);
            *ascent = above;
            *descent = below;
            found = above > 0 && below >= 0;
        }
        return found;
    }
    return false;
}

bool FreeTypeFont::size(const FontWanted &wanted)
{
    const TT_OS2 *os2 = (const TT_OS2 *)FT_Get_Sfnt_Table(face, FT_SFNT_OS2);
    const TT_HoriHeader *header = (const TT_HoriHeader *)FT_Get_Sfnt_Table(face, FT_SFNT_HHEA);
    if (!os2 || !header || !FT_IS_SCALABLE(face) || !face->units_per_EM)
        return false;
    int line = os2->usWinAscent + os2->usWinDescent;
    int pixels = wanted.height < 0 ? -wanted.height
                 : line ? (wanted.height * face->units_per_EM + line / 2) / line : 0;
    // Nothing asked for: Windows' own choice
    if (!wanted.height)
        pixels = 12;
    pixels = std::min(std::max(pixels, 1), 1000);
    // A fixed font of a width: the largest size that isn't wider
    bool by_width = wanted.width && FT_IS_FIXED_WIDTH(face);
    if (by_width)
        while (pixels > 1 && fixed_width(pixels) > abs(wanted.width))
            pixels--;
    bool in_table = read_vdmx(wanted.height > 0 && !by_width ? wanted.height : -pixels, &pixels, &sizes.ascent, &sizes.descent);
    if (FT_Set_Pixel_Sizes(face, 0, pixels))
        return false;
    // (rounded once: FreeType's own scale goes by 64ths, which are rounded themselves)
    auto scaled = [pixels, em = (int)face->units_per_EM](int units) {
        return (int)std::floor((double)units * pixels / em + 0.5);
    };
    if (!in_table) {
        sizes.ascent = scaled(os2->usWinAscent);
        sizes.descent = scaled(os2->usWinDescent);
    }
    sizes.height = sizes.ascent + sizes.descent;
    sizes.internal_leading = sizes.height - pixels;
    int gap = header->Line_Gap - (line - (header->Ascender - header->Descender));
    sizes.external_leading = std::max(scaled(gap), 0);
    FT_Fixed across = face->size->metrics.x_scale;
    sizes.average_width = rounded(FT_MulFix(os2->xAvgCharWidth, across));
    sizes.widest = rounded(FT_MulFix(face->bbox.xMax - face->bbox.xMin, across));
    sizes.weight = os2->usWeightClass;
    return sizes.height > 0;
}

int FreeTypeFont::advance(char16_t character)
{
    std::lock_guard<std::mutex> held(lock);
    FT_UInt index = FT_Get_Char_Index(face, character);
    if (!index && missing >= 0)
        return missing;
    if (FT_Load_Glyph(face, index, LOAD))
        return 0;
    // Not what the hinting makes of it: what the outline has, in 64ths first
    int width = rounded((face->glyph->linearHoriAdvance + 0x200) >> 10);
    if (!index)
        missing = width;
    return width;
}

void FreeTypeFont::draw(char16_t character, Picture *to, int x, int y)
{
    std::lock_guard<std::mutex> held(lock);
    if (FT_Load_Char(face, character, LOAD) || face->glyph->format != FT_GLYPH_FORMAT_OUTLINE)
        return;
    // Into a picture of our own, whole pixels around the outline:
    // FT_Render_Glyph's is cut closer, by dots that lie on its edge
    FT_Outline *outline = &face->glyph->outline;
    FT_BBox box;
    FT_Outline_Get_CBox(outline, &box);
    int left = (int)(box.xMin >> 6), bottom = (int)(box.yMin >> 6);
    int width = (int)((box.xMax + 63) >> 6) - left, height = (int)((box.yMax + 63) >> 6) - bottom;
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096)
        return;
    Picture dots(width, height);
    FT_Bitmap bitmap = {};
    bitmap.width = width;
    bitmap.rows = height;
    bitmap.pitch = dots.across;
    bitmap.buffer = dots.bits.data();
    bitmap.pixel_mode = FT_PIXEL_MODE_MONO;
    FT_Outline_Translate(outline, -left * 64, -bottom * 64);
    if (FT_Outline_Get_Bitmap(library, outline, &bitmap))
        return;
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++)
            if (dots.get(column, row))
                to->set(x + left + column, y + sizes.ascent - bottom - height + row, true);
}

}

void add_font_directory(const std::string &directory)
{
    std::lock_guard<std::mutex> held(lock);
    own_directories.push_back(directory);
    searched = false;
}

Font *make_font(const FontWanted &wanted)
{
    std::unique_lock<std::mutex> held(lock);
    if (!library && FT_Init_FreeType(&library)) {
        set_last_error("FreeType could not be started");
        return nullptr;
    }
    search_all();
    int kind = wanted.bold + 2 * wanted.italic;
    for (const Face &one : FACES) {
        if (strcasecmp(one.name, wanted.face.c_str()))
            continue;
        auto there = found_files.find(small(one.files[kind]));
        FT_Face face;
        if (there == found_files.end())
            continue;
        const std::vector<uint8_t> &content = content_of(there->second);
        if (FT_New_Memory_Face(library, content.data(), (FT_Long)content.size(), 0, &face))
            continue;
        FreeTypeFont *made = new FreeTypeFont(face, there->second);
        if (made->size(wanted))
            return made;
        held.unlock();                  // which its end takes
        delete made;
        held.lock();
    }
    // A face nobody has named here: as the game's only other one
    if (strcasecmp(wanted.face.c_str(), "Arial") && strcasecmp(wanted.face.c_str(), "FIXEDSYS")) {
        held.unlock();
        FontWanted other = wanted;
        other.face = "Arial";
        return make_font(other);
    }
    set_last_error("neither Arial nor Liberation Sans was found");
    return nullptr;
}

}
