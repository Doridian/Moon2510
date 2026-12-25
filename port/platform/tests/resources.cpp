// What's read of an executable (port/runtime/executable.cpp), on a file made up here, whole and
// broken in every way that one byte can be
#include "test.h"
#include "../windows_objects.h"
#include "../../runtime/runtime.h"
#include <memory>
#include <string.h>
#include <vector>

// port/net/'s: which of the game's pages it gives another form. None here
const void *moon_page_template(const char *, const void *original, unsigned) { return original; }

using namespace platform;

extern "C" const char moon_executable[] = "Made.exe";

namespace {

enum { RESOURCE_MENU = 4, RESOURCE_DIALOG = 5, RESOURCE_TEXTS = 6, RESOURCE_VERSION = 16 };

struct Bytes : std::vector<uint8_t> {
    void half(unsigned value)
    {
        push_back((uint8_t)value);
        push_back((uint8_t)(value >> 8));
    }
    void word(uint32_t value)
    {
        half(value);
        half(value >> 16);
    }
    void text(const char *text)
    {
        for (; *text; text++)
            half((unsigned char)*text);
        half(0);
    }
    void align()
    {
        while (size() % 4)
            push_back(0);
    }
    void put(size_t at, uint32_t value)
    {
        for (int i = 0; i < 4; i++)
            (*this)[at + i] = (uint8_t)(value >> 8 * i);
    }
};

struct Made {
    unsigned type;
    unsigned number;
    const char *name;                   // or null: the number
    Bytes data;
};

const uint32_t ADDRESS = 0x2000, HEADERS = 0x200, DIRECTORY = 0x80000000;

// Each resource a type of its own, in one language, in one section
Bytes make_file(const std::vector<Made> &all)
{
    Bytes part;
    auto directory = [&part](unsigned named, unsigned numbered) {
        part.word(0);
        part.word(0);
        part.word(0);
        part.half(named);
        part.half(numbered);
    };
    directory(0, (unsigned)all.size());
    size_t first = part.size();
    part.resize(first + 8 * all.size());
    for (size_t i = 0; i < all.size(); i++) {
        const Made &one = all[i];
        part.put(first + 8 * i, one.type);
        part.put(first + 8 * i + 4, DIRECTORY | (uint32_t)part.size());
        directory(one.name != 0, one.name == 0);
        size_t names = part.size();
        part.word(one.number);
        part.word(DIRECTORY | (uint32_t)(names + 8));
        directory(0, 1);
        part.word(1033);
        part.word((uint32_t)part.size() + 4);
        size_t place = part.size();
        part.word(0);
        part.word((uint32_t)one.data.size());
        part.word(0);
        part.word(0);
        if (one.name) {
            part.put(names, DIRECTORY | (uint32_t)part.size());
            part.half((unsigned)strlen(one.name));
            for (const char *c = one.name; *c; c++)
                part.half((unsigned char)*c);
        }
        part.align();
        part.put(place, ADDRESS + (uint32_t)part.size());
        part.insert(part.end(), one.data.begin(), one.data.end());
        part.align();
    }
    Bytes file;
    file.resize(HEADERS);
    file[0] = 'M';
    file[1] = 'Z';
    file.put(0x3c, 0x40);
    file.put(0x40, 0x4550);
    file.put(0x44, 0x1014c);            // i386, one section
    file.put(0x54, 0xe0);               // the optional header's size
    file.put(0x58, 0x10b);
    file.put(0x58 + 92, 16);
    file.put(0x58 + 96 + 16, ADDRESS);
    file.put(0x58 + 96 + 20, (uint32_t)part.size());
    size_t section = 0x58 + 0xe0;
    file.put(section + 8, (uint32_t)part.size());
    file.put(section + 12, ADDRESS);
    file.put(section + 16, (uint32_t)part.size());
    file.put(section + 20, HEADERS);
    file.insert(file.end(), part.begin(), part.end());
    return file;
}

Bytes make_all()
{
    Bytes texts, menu, dialog, version;
    for (int i = 0; i < 16; i++) {      // the numbers 32 to 47
        std::string text = i == 1 ? "one" : i == 15 ? "last\x9c" : "";
        texts.half((unsigned)text.size());
        for (unsigned char c : text)
            texts.half(c == 0x9c ? 0x153 : c);
    }
    menu.word(0);
    menu.half(MF_POPUP);
    menu.text("Under");
    menu.half(MF_CHECKED);
    menu.half(7);
    menu.text("Seven");
    menu.half(0x80);
    menu.half(0);
    menu.text("");
    menu.half(0x80 | MF_GRAYED);
    menu.half(9);
    menu.text("Nine");

    dialog.word(0x40);                  // with a font
    dialog.word(0);
    dialog.half(2);
    for (int i = 0; i < 4; i++)
        dialog.half(i);
    dialog.half(0);
    dialog.half(0);
    dialog.text("Title");
    dialog.half(8);
    dialog.text("Some");
    for (int i = 0; i < 2; i++) {
        dialog.align();
        for (int j = 0; j < 9; j++)
            dialog.half(j);
        dialog.half(0xffff);
        dialog.half(0x80);
        dialog.text("OK");
        dialog.half(0);
    }

    version.half(92);
    version.half(52);
    version.half(0);
    version.text("VS_VERSION_INFO");
    version.half(0);
    version.word(0xfeef04bd);
    version.word(0x10000);
    version.word(0x20003);
    for (int i = 0; i < 10; i++)
        version.word(0);
    return make_file({{RESOURCE_MENU, 101, 0, menu}, {RESOURCE_DIALOG, 0, "MADE_UP", dialog},
                      {RESOURCE_TEXTS, 3, 0, texts}, {RESOURCE_VERSION, 1, 0, version}});
}

// Everything asked for, whatever comes of it. The bytes are where a reader
// past their end is caught (the tests under a sanitizer)
void read_all(const uint8_t *data, size_t size)
{
    std::unique_ptr<uint8_t[]> file(new uint8_t[size]);
    memcpy(file.get(), data, size);
    moon_keep_executable(file.get(), size);
    char text[32];
    for (UINT i = 30; i < 50; i++)
        LoadStringA(0, i, text, sizeof text);
    LoadMenuA(0, MAKEINTRESOURCE(101));
    FindResourceA(0, "made_up", RT_DIALOG);
    std::vector<uint8_t> version(GetFileVersionInfoSizeA("", 0));
    void *numbers;
    UINT length;
    if (!version.empty() && GetFileVersionInfoA("", 0, (DWORD)version.size(), version.data()))
        VerQueryValueA(version.data(), "\\", &numbers, &length);
}

}

void test_resources()
{
    static const Bytes file = make_all();
    moon_keep_executable(file.data(), file.size());
    char bytes[32];
    CHECK(LoadStringA(0, 47, bytes, sizeof bytes) == 5 && !strcmp(bytes, "last\x9c"));
    CHECK(LoadStringA(0, 33, bytes, 3) == 2 && !strcmp(bytes, "on"));
    CHECK(LoadStringA(0, 34, bytes, sizeof bytes) == 0 && !bytes[0]);
    HRSRC dialog = FindResourceA(0, "Made_up", RT_DIALOG);
    CHECK(dialog && ((const DWORD *)LockResource(LoadResource(0, dialog)))[0] == 0x40);
    CHECK(!FindResourceA(0, MAKEINTRESOURCE(5), RT_DIALOG) && !FindResourceA(0, "Made", RT_DIALOG));

    HMENU menu = LoadMenuA(0, MAKEINTRESOURCE(101));
    MENUITEMINFO info = {};
    info.cbSize = sizeof info;
    info.fMask = MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_TYPE;
    info.dwTypeData = bytes;
    info.cch = sizeof bytes;
    CHECK(!LoadMenuA(0, MAKEINTRESOURCE(5)) && GetMenuItemCount(menu) == 2);
    CHECK(GetMenuItemInfoA(menu, 0, TRUE, &info) && info.hSubMenu && !strcmp(bytes, "Under"));
    HMENU below = info.hSubMenu;
    info.cch = 4;
    CHECK(GetMenuItemInfoA(below, 0, TRUE, &info) && info.wID == 7 && info.fState == MFS_CHECKED
          && !strcmp(bytes, "Sev") && !info.hSubMenu);
    CHECK(GetMenuItemInfoA(below, 1, TRUE, &info) && info.fType == MFT_SEPARATOR);
    info.cch = sizeof bytes;
    CHECK(GetMenuItemInfoA(menu, 1, TRUE, &info) && info.fState == MFS_GRAYED && info.wID == 9);
    CHECK(!GetMenuItemInfoA(menu, 2, TRUE, &info));

    DWORD none;
    DWORD size = GetFileVersionInfoSizeA("", &none);
    std::vector<uint8_t> version(size);
    void *numbers = 0;
    UINT length;
    CHECK(size && GetFileVersionInfoA("", 0, size, version.data())
          && VerQueryValueA(version.data(), "\\", &numbers, &length)
          && ((VS_FIXEDFILEINFO *)numbers)->dwFileVersionMS == 0x20003);
    char path[32];
    CHECK(GetModuleFileNameA(0, path, sizeof path) == 11 && !strcmp(path, "G:\\Made.exe"));

    // Cut short, and each byte another
    for (size_t cut = 0; cut < file.size(); cut++)
        read_all(file.data(), cut);
    Bytes broken = file;
    for (size_t at = 0; at < file.size(); at++) {
        for (unsigned value : {0u, 1u, 0x7fu, 0x80u, 0xffu, file[at] ^ 0x10u}) {
            broken[at] = (uint8_t)value;
            read_all(broken.data(), broken.size());
        }
        broken[at] = file[at];
    }
    moon_keep_executable(file.data(), file.size());
}
