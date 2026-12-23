// The main menu's pages, the bar of the game's screen with its buttons, and
// what they do (src/views.h; 0x64f300 to 0x656190).
#include <windows.h>
#include <stdio.h>
#include "views.h"
#include "view.h"
#include "game.h"
#include "pages.h"
#include "keys.h"
#include "array.h"
#include "index.h"
#include "mission.h"
#include "names.h"

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_00740f18;            // ticks a second
extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
extern "C" int DAT_00a3d21c;            // how the views share it: 4 and up for the main menu
extern "C" float DAT_00a3d2e0;          // the interface's scale, across
extern "C" float DAT_00a3d2dc;          // and down
extern "C" int DAT_00a3d2f0;            // how many looks there are
extern "C" Class_0073b1bc *DAT_00a3d208;    // the main menu's page, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d228;    // the dialog on it, held, or 0
static Class_0073b1bc *const DAT_0073c734 = 0;  // the null one
extern "C" int DAT_00a3d1b8;            // the ticks until the menu's music starts, or 0
extern "C" int DAT_00746584;            // whether the controls have tips
extern "C" Class_0073b1bc *DAT_00a3d210;    // the window the bar goes above
extern "C" HINSTANCE DAT_00a6a104;      // the texts' module, and the dialogs'
extern "C" HINSTANCE DAT_00759ee0;

// A text of the language table by its key, into out: 0 if there is none
extern "C" int __stdcall FUN_006ee020(LSType_00715ff0 *out, const char *key);

// A file of a kind (0x1607: the menu's images) by its name or its number:
// its GUID's first half, 0 for none, and its path
extern "C" __int64 __cdecl FUN_00466910(int kind, const char *directory, const char *name);

extern "C" int __stdcall FUN_0064eb40(int keep);
extern "C" void __stdcall FUN_006681b0(Class_0073b1bc *window, int a);  // the window with the keys
extern "C" void __stdcall FUN_00668b20(Class_0073b1bc *window, Class_0073b1bc *above);
extern "C" void __stdcall FUN_004b8d40(int race);   // the music of a race, 1 to 3, or 0 for the
                                                    // menu's
extern "C" Class_0073b1bc *__stdcall FUN_0051a040(int a);   // the page after a mission made
extern "C" Class_0073b1bc *__stdcall FUN_00520950(int a, int page, Class_00734d1c *background);
extern "C" Class_0073b1bc *__stdcall FUN_00679470(int page, Class_00734d1c *background);
extern "C" Class_0073b1bc *__stdcall FUN_00625620(Class_00734d1c *background);
extern "C" int __stdcall FUN_0064f300(int page);
extern "C" int __stdcall FUN_00654da0(Class_0073b1bc *window, unsigned message, int id, int param);
// The keys of a place in the list of commands, as a text
extern "C" void __stdcall FUN_00408990(int place, int key, int shift, LSType_00715ff0 *out, int a);
extern "C" void FUN_006545c0();         // the level's name on the bar

extern "C" int DAT_00745420;            // the game's state: 0 to 2 a game's, 3 the editor's
extern "C" int DAT_00a3d1e4;            // what the main menu's question was closed with: 6 for
extern "C" int DAT_00a3d1e8;            // yes, -1 for nothing; and the game's
// Set to 1, 0 and 1 by 0x46ce10's initialiser and nowhere else: a choice of
// the main menu closes its page only while they're so
extern "C" int DAT_00a6a1c8;
extern "C" int DAT_00757618;
extern "C" int DAT_00a6a1c4;
extern "C" Class_00730a00 DAT_00789d50; // the video pages' items: they need one

// The procedures of the main menu's pages
extern "C" int __stdcall FUN_00551530(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_0063bc30(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_0067d8a0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00640f60(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_0063c550(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00683f50(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006840a0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_0068fbc0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00679ff0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00693470(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00644a00(Class_0073b1bc *window, unsigned message, int id, int param);
// The usual one, and what the game's does first: whether it was for it
extern "C" int __stdcall FUN_00629760(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_00654860(Class_0073b1bc *window, unsigned message, int id, int param);

// The campaigns of a directory, by the names in their files: three lists
extern "C" void __stdcall FUN_004639f0(const char *directory, const char *name,
                                       Class_00730a00 *a, LSClass_0074faa4 *b,
                                       LSClass_0074faa4 *c);
extern "C" int __stdcall FUN_00463580(const char *file);    // a campaign started
extern "C" int __stdcall LS_00718e40(Type_006fe590 *out);   // the version, as text
extern "C" void __stdcall LS_00666f00();    // told once that files are missing (src/missingfiles.cpp)
extern "C" Class_0073b1bc *__stdcall FUN_005241f0(Class_00730a00 *a, LSClass_0074faa4 *b,
                                                  LSClass_0074faa4 *c, int campaigns,
                                                  Class_00734d1c *background);  // their page
extern "C" int FUN_004648e0();          // the editor started

extern "C" void __stdcall FUN_0069ec00(LSClass_00751158 *out);    // the lines come from others
extern "C" int __stdcall FUN_006595b0(const WCHAR *text);        // a line shown
extern "C" void FUN_0066c120();
extern "C" void __stdcall FUN_006958c0(int a);
extern "C" void __stdcall FUN_0046a1c0(int a, int number);      // the mission ended
extern "C" void __stdcall FUN_00469a40(int state);              // the game's state set
extern "C" void FUN_004054b0();
extern "C" void __stdcall FUN_006242c0(int a);
extern "C" void __stdcall FUN_00652810(int shown);  // the map, shown or not
extern "C" void __stdcall FUN_00652910(int shown);  // the panel
extern "C" void __stdcall FUN_00652b50(int shown);  // the second and the third view
extern "C" int __stdcall FUN_005729d0();            // the levels there are, a bit each
extern "C" int FUN_004902e0();
extern "C" void __stdcall FUN_00654070(int a, int b);

// A page of the menu's background, the image of its number, made
static __forceinline Class_00734d1c *new_background()
{
    Class_00734d1c *background = 0;
    void *room = FUN_006f32e0(sizeof *background);
    if (room)
        background = ((Class_00734d1c *)room)->FUN_00519df0();
    return background;
}

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

static __forceinline Class_0073b310 *new_label()
{
    Class_0073b310 *label = (Class_0073b310 *)FUN_006f32e0(sizeof *label);
    return label ? label->FUN_0062bab0() : 0;
}

static __forceinline Class_0073c668 *new_tip()
{
    Class_0073c668 *tip = (Class_0073c668 *)FUN_006f32e0(sizeof *tip);
    return tip ? tip->FUN_0063a730() : 0;
}

// The music of a page's race
static __forceinline void play_page_music(int page)
{
    int race = page & 0xe0;
    if (race) {
        FUN_004b8d40(race >= 0x20 && race <= 0x60 ? page >> 5 & 7 : 0);
        DAT_00a3d1b8 = 0;
    } else {
        DAT_00a3d1b8 = DAT_00740f18 * 4;
    }
}

// The image of a page there
static __forceinline void show_image(Class_0073b474 *image, const RECT *rect, int number)
{
    Type_006fe590 path;
    LSType_00715ff0 wide;
    FUN_00462c40(&path, 0x1607, DAT_00759e7c, (const char *)(size_t)number)->LS_00717dd0(&wide);
    image->FUN_0062bec0(wide.field_0->field_c, 0x90000032, 0xd8f3, rect, DAT_00a3d208, 0xffff);
    wide.release();
    path.release();
}

static __forceinline int has_image(int number)
{
    return FUN_00466910(0x1607, DAT_00759e7c, (const char *)(size_t)number) != 0;
}

// A text of the program's resources, made a string
static __forceinline void load_text(Type_006fe590 &out, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    out.make(text, length);
}

static __forceinline int has_dialog(const char *name)
{
    HRSRC found = FindResourceA(DAT_00759ee0, name, RT_DIALOG);
    return found && LoadResource(DAT_00759ee0, found);
}

// A page of the main menu shown: its low five bits are which one, the three
// above its race's, from 1, with some pages' own beyond (0x84, 0x99, 0xa4).
// 0xe0 to 0xfe are the slides, an image each with texts on it. -1: the page
// after a mission; -2: the current one again
// The slide show's texts measured
STATIC_TEXT(LSDAT_00a5e374, LS_00660170)
extern "C" BYTE LSDAT_00a5e378;

extern "C" int __stdcall FUN_0064f300(int page)
{
    Type_006fe590 name;
    name.init();
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    FUN_0064eb40(2);
    if (page == -2) {
        if (DAT_00752078.bits & 0x200000) {
            PostQuitMessage(0);
            name.release();
            return 1;
        }
        page = DAT_00752078.bits >> 8 & 0xff;
    }
    if (page == -1) {
        take_called(DAT_00a3d208, FUN_0051a040(0));
        FUN_006681b0(0, 0);
        DAT_00752078.bits &= ~0x100000;
        name.release();
        return 1;
    }
    if (page == 0x84 && DAT_00a3ea10 & 0x400000) {
        PostQuitMessage(0);
        name.release();
        return 1;
    }
    DAT_00752078.bits = (DAT_00752078.bits & 0xffff00ff) | page << 8;
    if (page == 0x23 || page == 0x43 || page == 0x63 || page == 0xa4) {
        play_page_music(page);
        Class_00734d1c *background = new_background();
        background->FUN_00519e40(&rect, page, page - 1, 0);
        take_called(DAT_00a3d208, FUN_00520950(1, page - 1, background));
        if (background)
            background->FUN_00462c20();
    } else if (page == 0x24 || page == 0x44 || page == 0x64) {
        Class_00734d1c *background = new_background();
        background->FUN_00519e40(&rect, page, page - 2, 0);
        take_called(DAT_00a3d208, FUN_00679470(page - 2, background));
        if (background)
            background->FUN_00462c20();
    } else if (page == 0x99) {
        Class_00734d1c *background = new_background();
        background->FUN_00519e40(&rect, 0x99, 0, 0);
        take_called(DAT_00a3d208, FUN_00625620(background));
        if (!DAT_00a3d208) {
            background->FUN_006278e0(-1);
            Class_00734d1c *none = 0;
            if (background)
                background->FUN_00462c20();
            background = none;
            FUN_0064f300(0);
        }
        if (background)
            background->FUN_00462c20();
    } else {
        Class_0073b1bc *made = (Class_0073b1bc *)FUN_006f32e0(sizeof *made);
        made = made ? made->FUN_00626e10(0x10400001, &rect, DAT_00a3d2ec[2]) : 0;
        take_called(DAT_00a3d208, made);
        Class_0073b474 *image = (Class_0073b474 *)FUN_006f32e0(sizeof *image);
        image = image ? image->FUN_0062be40() : 0;
        if (has_image(page))
            show_image(image, &rect, page);
        else if (has_image(page & ~0xe0))
            show_image(image, &rect, page & ~0xe0);
        else
            show_image(image, &rect, 0);
        int kind = page & ~0xe0;
        if (kind == 12) {
            play_page_music(page);
            Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof *dialog);
            dialog = dialog ? dialog->FUN_00626d60() : 0;
            RECT whole;
            whole.left = 0;
            whole.top = 0;
            whole.right = DAT_00a3d238;
            whole.bottom = DAT_00a3d23c;
            dialog->FUN_00626f20(0x10000001, &whole, 0);
            DAT_00a3d208->FUN_00629420(FUN_00654da0, 0, 1, 0);
            assign_window(DAT_00a3d228, dialog);
            DAT_00a3d228->FUN_00629420(FUN_00654da0, 0, 1, 0);
            dialog->give_up();
        } else if (page < 0xe0) {
            play_page_music(page);
            Type_006fe590 format;
            load_text(format, 0x1601);
            FUN_00408c50(&name, format.field_0->field_c, page);
            format.release();
            if (!has_dialog(name.field_0->field_c)) {
                Type_006fe590 format;
                load_text(format, 0x1601);
                FUN_00408c50(&name, format.field_0->field_c, kind);
                format.release();
            }
            if (has_dialog(name.field_0->field_c)) {
                Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof *dialog);
                dialog = dialog ? dialog->FUN_00626db0(name.field_0->field_c, 0) : 0;
                if (dialog->field_5c & 0x200) {
                    DAT_00a3d208->FUN_0062a030(dialog);
                    DAT_00a3d208->FUN_00629420(FUN_00654da0, 0, 1, 0);
                } else {
                    DAT_00a3d208->FUN_00629420(FUN_00654da0, 0, 1, 0);
                    assign_window(DAT_00a3d228, dialog);
                    DAT_00a3d228->FUN_00629420(FUN_00654da0, 0, 1, 0);
                }
                dialog->give_up();
            } else {
                DAT_00a3d208->FUN_00629420(FUN_00654da0, 0, 1, 0);
            }
        } else {
            int gap = (int)(DAT_00a3d2e0 * 7.0f);
            SIZE size;
            START_STATIC(LSDAT_00a5e374, LSDAT_00a5e378, 1, LS_00660170)
            look_up_text(&LSDAT_00a5e374, "translateSlideShowPrev");
            size = FUN_00665980(LSDAT_00a5e374.field_0->field_c, 0, DAT_00a3d2ec[3]->found_font(0), -1,
                                0);
            int back = size.cx * 2;
            look_up_text(&LSDAT_00a5e374, "translateSlideShowNext");
            size = FUN_00665980(LSDAT_00a5e374.field_0->field_c, 0, DAT_00a3d2ec[3]->found_font(0), -1,
                                0);
            look_up_text(&LSDAT_00a5e374, "translateSlideShowExit");
            SIZE last = FUN_00665980(LSDAT_00a5e374.field_0->field_c, 0,
                                     DAT_00a3d2ec[3]->found_font(0), -1, 0);
            int out = last.cx + size.cx * 2;
            int previous = has_image(page - 1);
            int next = has_image(page + 1);
            if (page == 0xe0)
                previous = 0;
            else if (page == 0xfe)
                next = 0;
            rect.bottom -= last.cy;
            rect.top = rect.bottom - last.cy;
            Class_0073b264 *button = new_button();
            rect.left = gap;
            rect.right = gap + out;
            button->LS_00639810(LSDAT_00a5e374.field_0->field_c, 0x90000000, &rect, DAT_00a3d208, 0x10b, 0);
            if (previous) {
                Class_0073b264 *button = new_button();
                rect.left = out + gap * 2;
                rect.right = back + rect.left;
                LSType_00715ff0 text;
                text.field_0 = 0;
                look_up_text(&text, "translateSlideShowPrev");
                button->LS_00639810(text.field_0->field_c, 0x90000000, &rect, DAT_00a3d208,
                                     page - 1, 0);
                text.release();
            }
            if (next) {
                Class_0073b264 *button = new_button();
                rect.left = gap + (out + gap * 2) + back;
                rect.right = rect.left + size.cx * 2;
                LSType_00715ff0 text;
                text.field_0 = 0;
                look_up_text(&text, "translateSlideShowNext");
                button->LS_00639810(text.field_0->field_c, 0x90000000, &rect, DAT_00a3d208,
                                     page + 1, 0);
                text.release();
            }
            // Its texts: each a place, a look's number or a star, and the
            // text on the lines below
            int number = 1;
            Type_006fe590 key;
            key.init();
            LSType_00715ff0 text;
            text.init();
            for (;;) {
                FUN_00408c50(&key, "translateSlideShow_%X_%X", page, number);
                if (!FUN_006ee020(&text, key.field_0->field_c))
                    break;
                WCHAR *rest = wcschr(text.field_0->field_c, '\n');
                if (!rest)
                    break;
                int x, y;
                WCHAR look_text[16];     // the game's bug: a longer one goes past it
                if (swscanf(text.field_0->field_c, L"%d,%d,%s\n", &x, &y, look_text) != 3)
                    break;
                int look;
                if (look_text[0] == '*' || swscanf(look_text, L"%d", &look) != 1 || look < 0
                    || look >= DAT_00a3d2f0 || !DAT_00a3d2ec[look])
                    look = 2;
                LSType_00715ff0 shown;
                shown.make(rest + 1);
                text.ref(&shown);
                shown.release();
                SIZE size = FUN_00665980(text.field_0->field_c, 0,
                                         DAT_00a3d2ec[look]->found_font_freed(0), -1, 0);
                Class_0073b310 *label = new_label();
                rect.left = (int)(x * DAT_00a3d2e0);
                rect.top = (int)(y * DAT_00a3d2dc);
                rect.right = size.cx + rect.left;
                rect.bottom = size.cy + rect.top;
                label->FUN_0062baf0(text.field_0->field_c, 0x90800000, &rect, DAT_00a3d208, 0,
                                    DAT_00a3d2ec[look]);
                number++;
            }
            DAT_00a3d208->FUN_00629420(FUN_00654da0, 0, 1, 0);
            text.release();
            text.field_0 = 0;
            key.release();
        }
    }
    FUN_006681b0(*(DAT_00a3d228 ? &DAT_00a3d228 : &DAT_00a3d208), 0);
    name.release();
    return 1;
}

// A button of the bar's with its tip: its text, and its command's keys on a
// line of their own
static __forceinline Class_0073b264 *new_bar_button(const RECT *place, unsigned style, int id,
                                                    Class_0073c898 *look)
{
    Class_0073b264 *button = new_button();
    button->LS_00639810(LSDAT_0077ae2c, style, place, DAT_00a3d254, id, look);
    return button;
}

static __forceinline void add_bar_tip(LSType_00715ff0 &text, const char *key, int command,
                                      Class_0073badc *button)
{
    look_up_text(&text, key);
    int place = DAT_0075e3c8[command];
    if (place != -1 && DAT_0075eb70[place].field_0 && DAT_0075eb70[place].field_4) {
        LSType_00715ff0 keys;
        keys.init();
        FUN_00408990(place, DAT_0075eb70[place].field_4, DAT_0075eb70[place].field_8, &keys, 1);
        text.append(L"\n");
        text.append(keys.field_0->field_c);
        keys.release();
    }
    new_tip()->FUN_0063a7c0(text.field_0->field_c, button, 1, 0, 0);
}

// The bar made, across the top of the screen or the bottom (DAT_00752078's
// bit 3): the buttons of the map, the panel, the next level, the tunnels, the
// view, the research and the constructor, from its left, the level's name
// among them; the energy and the money from its right; the menu between. The
// map's and the panel's go to the right when the panel is there
extern "C" int FUN_00650240()
{
    RECT part;
    part.left = 0;
    part.top = 0;
    part.right = 0;
    part.bottom = 0;
    RECT free;
    free.left = 0;
    free.top = 0;
    free.right = DAT_00a3d238;
    free.bottom = DAT_00a3d23c;
    LSType_00715ff0 text;
    text.init();
    int right = 0;
    Class_0073c898 *look = DAT_00a3d2ec[23];
    if (!(DAT_00752078.bits & 8))
        free.bottom = look->field_c;
    else
        free.top = DAT_00a3d23c - look->field_c;
    Class_0073b1bc *made = (Class_0073b1bc *)FUN_006f32e0(sizeof *made);
    made = made ? made->FUN_00626e10(0x10400001, &free, look) : 0;
    take_called(DAT_00a3d254, made);
    DAT_00a3d254->FUN_00629420(FUN_00654da0, 0, 0, 0);
    part = DAT_00a3d254->FUN_006676d0();
    free = part;
    int gap = (free.bottom - free.top) / 2;
    free.left += gap;
    free.right -= gap;

    look = DAT_00a3d2ec[27];
    if (((DAT_00752078.bits & 3) == 0 || (DAT_00752078.bits & 3) == 1) && DAT_00752078.bits & 4
        || (DAT_00752078.bits & 3) == 3) {
        right = 1;
        part.right = free.right;
        part.left = part.right - look->field_8;
        free.right = part.left - gap;
    } else {
        part.left = free.left;
        part.right = part.left + look->field_8;
        free.left = part.right + gap;
    }
    Class_0073b264 *button = new_bar_button(&part, 0x90000003, 0x2100, look);
    button->FUN_0062d470(DAT_00752078.bits & 0x40);
    if (DAT_00746584)
        add_bar_tip(text, "translateInterfaceBarMap", 214, button);

    look = DAT_00a3d2ec[28];
    if (!right) {
        part.left = free.left;
        part.right = part.left + look->field_8;
        free.left = part.right + gap;
    } else {
        part.right = free.right;
        part.left = part.right - look->field_8;
        free.right = part.left - gap;
    }
    button = new_bar_button(&part, 0x90000003, 0x2101, look);
    button->FUN_0062d470(DAT_00752078.bits & 0x10);
    if (DAT_00746584)
        add_bar_tip(text, "translateInterfaceBarPanel", 215, button);

    int levels = 0;
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            levels++;
    if (levels > 1 || !DAT_00767aac[0]) {
        look = DAT_00a3d2ec[25];
        part.left = free.left;
        part.right = part.left + look->field_8;
        free.left = part.right + gap;
        button = new_bar_button(&part, 0x90000000, 0x2103, look);
        if (DAT_00746584)
            add_bar_tip(text, "translateInterfaceBarNextLand", 217, button);
    }

    look = DAT_00a3d2ec[24];
    part.left = free.left;
    part.right = part.left + look->found_font_first(0)->field_5c['W'].field_2 * 10;
    free.left = part.right + gap;
    new_label()->FUN_0062baf0(LSDAT_0077ae2c, 0x90000201, &part, DAT_00a3d254, 0x2104, look);
    FUN_006545c0();

    look = DAT_00a3d2ec[26];
    part.left = free.left;
    part.right = part.left + look->field_8;
    free.left = part.right + gap;
    button = new_bar_button(&part, 0x90000003, 0x2105, look);
    if (DAT_00746584)
        add_bar_tip(text, "translateInterfaceBarTunnels", 216, button);

    look = DAT_00a3d2ec[29];
    part.left = free.left;
    part.right = part.left + look->field_8;
    free.left = part.right + gap;
    button = new_bar_button(&part, 0x90000003, 0x2102, look);
    button->FUN_0062d470(DAT_00752078.bits & 0x80);
    if (DAT_00746584)
        add_bar_tip(text, "translateInterfaceBarView", 222, button);

    if (DAT_00a3d21c == 0 || DAT_00a3d21c == 1 || DAT_00a3d21c == 2) {
        look = DAT_00a3d2ec[57];
        part.left = free.left;
        part.right = part.left + look->field_8;
        free.left = part.right + gap;
        button = new_bar_button(&part, 0x90000000, 0x2106, look);
        if (DAT_00746584)
            add_bar_tip(text, "translateInterfaceBarResearch", 153, button);

        look = DAT_00a3d2ec[58];
        part.left = free.left;
        part.right = part.left + look->field_8;
        free.left = part.right + gap;
        button = new_bar_button(&part, 0x90000000, 0x2107, look);
        if (DAT_00746584)
            add_bar_tip(text, "translateInterfaceBarConstructor", 152, button);
    }

    part.right = free.right;
    if (DAT_00a3d21c == 0 || DAT_00a3d21c == 1 || DAT_00a3d21c == 2) {
        look = DAT_00a3d2ec[24];
        part.left = part.right - look->found_font_freed(0)->field_5c['W'].field_2 * 7;
        free.right = part.left - gap;
        Class_0073b310 *label = new_label();
        label->FUN_0062baf0(LSDAT_0077ae2c, 0x90000201, &part, DAT_00a3d254, 0x2111, look);
        if (DAT_00746584) {
            Class_0073c668 *tip = new_tip();
            LSType_00715ff0 text;
            text.field_0 = 0;
            look_up_text(&text, "translateInterfaceBarEnergy");
            tip->FUN_0063a7c0(text.field_0->field_c, label, 1, 0, 0);
            text.release();
            tip->field_70 = DAT_00a3d254;
        }
        part.right = free.right;
        part.left = part.right - look->found_font_let_go(0)->field_5c['W'].field_2 * 7;
        free.right = part.left - gap;
        label = new_label();
        label->FUN_0062baf0(LSDAT_0077ae2c, 0x90000201, &part, DAT_00a3d254, 0x2110, look);
        if (DAT_00746584) {
            Class_0073c668 *tip = new_tip();
            LSType_00715ff0 text;
            text.field_0 = 0;
            look_up_text(&text, "translateInterfaceBarMoney");
            tip->FUN_0063a7c0(text.field_0->field_c, label, 1, 0, 0);
            text.release();
            tip->field_70 = DAT_00a3d254;
        }
        part.right = free.right;
    }
    Class_0073ca8c *menu = DAT_00767a68->FUN_0048a390();
    if (menu) {
        menu->FUN_0066aa70(&part, FUN_00654da0, (DAT_00752078.bits & 8 | 4) >> 2, 0);
        free.right = part.left - gap;
    }
    FUN_00668b20(DAT_00a3d254, DAT_00a3d210);
    text.release();
    return 1;
}

// A text of the program's resources split at its semicolons
static __forceinline void load_list(Class_0073d17c &list, unsigned id, char *text)
{
    Type_006fe590 line;
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    line.make(text, length);
    const char *chars = line.field_0->field_c;
    list.FUN_004095a0(0, -1, 1);
    list.FUN_00700030(0, chars, ';');
    line.release();
}

// The campaigns of one of the directories the resources name, as
// FUN_004639f0 gives them
struct Campaigns {
    __forceinline Campaigns(Class_0073d17c &directories, unsigned number) : directories(directories)
    {
        char buffer[256];
        load_list(directories, 0x1807, buffer);
        own.FUN_006fff60();
        load_list(own, 0x1808, buffer);
        titles.construct();
        set_vftable(&titles, &LSClass_0074facc::vftable);
        descriptions.construct();
        set_vftable(&descriptions, &LSClass_0074facc::vftable);
        names.construct();
        find(number);
    }
    __forceinline void find(unsigned number)
    {
        FUN_004639f0(directories.field_4[number].field_0->field_c, own.field_4[number].field_0->field_c,
                     &names, &titles, &descriptions);
    }
    __forceinline ~Campaigns()
    {
        descriptions.destruct();
        titles.destruct();
        names.destruct();
        own.destruct();
    }

    Class_0073d17c &directories;
    Class_0073d17c own;                 // what a directory's own begin with
    Class_00730a00 names;
    LSClass_0074faa4 titles;
    LSClass_0074faa4 descriptions;
};

// Whether a side has no campaign: neither of its two directories
static __forceinline int no_campaign(Class_0073d17c &directories, unsigned first, unsigned second)
{
    Campaigns found(directories, first);
    if (found.names.field_8)
        return 0;
    found.find(second);
    return found.names.field_8 <= 0;
}

// Whether there's no mission of one's own: the game's have a "!" in their names
static __forceinline int no_mission()
{
    int none = 1;
    Type_006fe590 pattern;
    pattern.init();
    Type_006fe590 file;
    file.init();
    int search;
    {
        Type_006fe590 made;
        pattern.ref(FUN_00462c40(&made, 0x1302, DAT_00759e7c, "*"));
        search = DAT_00759f58.FUN_006fcd00(pattern.field_0->field_c, &file);
        made.release();
    }
    if (search >= 0) {
        do {
            if (file.FUN_006ff540('!', -1) < 0) {
                none = 0;
                break;
            }
        } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
        DAT_00759f58.FUN_006fd2d0(search);
    }
    file.release();
    pattern.release();
    return none;
}

static __forceinline void say_locked()
{
    LSType_00715ff0 text;
    text.init();
    look_up_text(&text, "translateLockedOption");
    FUN_006279d0(text.field_0->field_c, 0, 0, 0, DAT_00a3d2ec[58], 0, 0);
    text.release();
}

static __forceinline int has_video(const char *name)
{
    return FUN_00466910(0x1701, DAT_00759e7c, name) != 0;
}

// Bytes made a string of UTF-16
static __forceinline void convert(LSType_00715ff0 &out, const char *text)
{
    Type_006fe590 bytes;
    LSType_00715ff0 wide;
    bytes.make(text);
    out.ref(bytes.LS_00717dd0(&wide));
    wide.release();
    bytes.release();
}

// The version's label, at the bottom left of the main menu's first page
static __forceinline void show_version()
{
    Type_006fe590 version;
    version.init();
    if (LS_00718e40(&version) && !DAT_00a3d208->FUN_0062a140(0x123)) {
        LSType_00715ff0 text;
        text.init();
        LSType_00715ff0 type;
        type.init();
        if (!FUN_006ee020(&text, "translateVersionPrefix"))
            convert(text, "ver ");
        {
            LSType_00715ff0 wide;
            text.append(version.LS_00717dd0(&wide)->field_0->field_c);
            wide.release();
        }
        if (FUN_006ee020(&type, "translateVersionTypeInternal"))
            text.append(type.field_0->field_c);
        SIZE size = FUN_00665980(text.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font_called(0),
                                 -1, 0);
        RECT rect;
        rect.left = 0;
        rect.top = DAT_00a3d23c - size.cy;
        rect.right = size.cx;
        rect.bottom = DAT_00a3d23c;
        new_label()->FUN_0062baf0(text.field_0->field_c, 0x9000000c, &rect, DAT_00a3d208, 0x123,
                                  DAT_00a3d2ec[2]);
        type.release();
        type.field_0 = 0;
        text.release();
    }
    version.release();
}

// The record of the current view's camera
static __forceinline Type_005fb9b0 &view_camera(Class_0073c828 *view)
{
    return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8];
}

// Leaving the procedure below: its strings and its array let go of
#define LEAVE()                                                                                    \
    other.release();                                                                               \
    text.release();                                                                                \
    text.field_0 = 0;                                                                              \
    lines.FUN_00409700()
#define LEAVE_INLINE()                                                                             \
    other.release();                                                                               \
    text.release();                                                                                \
    text.field_0 = 0;                                                                              \
    lines.destruct()
// A page's own procedure: when it returns 0, that's all
#define PAGE_PROCEDURE(number, procedure)                                                          \
    if (kind == number && window == DAT_00a3d228 && !procedure(window, message, id, param)) {      \
        LEAVE();                                                                                   \
        return 0;                                                                                  \
    }

// The procedure of the main menu's pages and of the game's bar. Messages: 0 a
// control's chosen, by its id; 1 it's made; 2 it's closed, param the choice;
// 0x111 a menu's entry; 0x113 the time, or a question answered
//
// The main menu's choices: below 0x100 a page (0x64f300's), of the same race
// if it names none; 0x101 to 0x106 a list of campaigns, 0x107 the editor,
// 0x10a and 0x10b out, the first after a question
extern "C" int __stdcall FUN_00654da0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    Class_0073d17c lines;
    lines.FUN_006fff60();
    LSType_00715ff0 text;
    text.init();
    LSType_00715ff0 other;                // nothing's put in it
    other.init();
    if (DAT_00a3d21c >= 4) {
        int page = DAT_00752078.bits >> 8 & 0xff;
        if ((page & 0xe0) != 0xe0) {
            int kind = page & ~0xe0;
            PAGE_PROCEDURE(1, FUN_00551530)
            PAGE_PROCEDURE(3, FUN_0063bc30)
            PAGE_PROCEDURE(4, FUN_0067d8a0)
            PAGE_PROCEDURE(5, FUN_00640f60)
            PAGE_PROCEDURE(6, FUN_0063c550)
            PAGE_PROCEDURE(7, FUN_0063c550)
            PAGE_PROCEDURE(10, FUN_00683f50)
            PAGE_PROCEDURE(11, FUN_006840a0)
            PAGE_PROCEDURE(12, FUN_0068fbc0)
            PAGE_PROCEDURE(8, FUN_00679ff0)
            PAGE_PROCEDURE(14, FUN_00693470)
            PAGE_PROCEDURE(15, FUN_00644a00)
        }
        if (DAT_00a3d208 && message == 1 && !(page & ~0xe0))
            show_version();
        if (DAT_00a3d208 && message == 2 && !(page & ~0xe0)) {
            Class_0073c8d0 *version = DAT_00a3d208->FUN_0062a140(0x123);
            if (version)
                DAT_00a3d208->FUN_00629300(version);
        }
        if (DAT_00a3d208 && message == 0x14) {
            if (!(page & ~0xe0))
                LS_00666f00();
        } else if (message == 0) {
            if ((id & ~0xe0) == 8) {
                const char *name;
                switch ((unsigned)id >> 5 & 7) {
                case 1:
                    name = "VideoUCS";
                    break;
                case 2:
                    name = "VideoED";
                    break;
                case 3:
                    name = "VideoLC";
                    break;
                default:
                    LEAVE();
                    return 1;
                }
                if (!has_video(name)) {
                    LEAVE();
                    return 1;
                }
            } else if (id == 0x99) {
                if (!has_video("credits")) {
                    LEAVE();
                    return 1;
                }
            } else if (id == 0x24 || id == 0x44 || id == 0x64) {
                if (!DAT_00789d50.field_8) {
                    LEAVE();
                    return 1;
                }
            }
            if (id == 0x21 || id == 0x41 || id == 0x61 || id == 0xa1) {
                int locked;
                if (id == 0xa1)
                    locked = no_mission();
                else
                    locked = no_campaign(lines, (id >> 5) - 1, (id >> 5) + 2);
                if (locked) {
                    say_locked();
                    LEAVE();
                    return 1;
                }
            } else if (id >= 0x101 && id <= 0x106) {
                int none;
                {
                    Campaigns found(lines, id - 0x101);
                    none = !found.names.field_8;
                    if (none)
                        say_locked();
                }
                if (none) {
                    LEAVE();
                    return 1;
                }
            }
            if (id == 0x10a || id == 0x10b) {
                if (DAT_00a3d1e4 == -1 && id != 0x10b) {
                    LSType_00715ff0 question;
                    question.init();
                    look_up_text(&question, "translateExitQuestion");
                    FUN_006279d0(question.field_0->field_c, 4, 0, &DAT_00a3d1e4, DAT_00a3d2ec[58],
                                 0, 0);
                    question.release();
                } else {
                    window->FUN_006278e0(id);
                }
            } else if ((unsigned)id <= 0x1ff) {
                window->FUN_006278e0(id);
            }
        } else if (message == 2) {
            if (DAT_00752078.bits & 0x400000)
                PostQuitMessage(0);
            if ((unsigned)param <= 0xff) {
                if (!(param & 0xe0))
                    param = DAT_00752078.bits >> 8 & 0xe0 | param & ~0xe0;
                DAT_00752078.bits = DAT_00752078.bits & 0xffff00ff | param << 8;
                FUN_0064f300(param);
            }
            if (param == 0x10a || param == 0x10b)
                PostQuitMessage(0);
            if ((unsigned)param >= 0x101 && (unsigned)param <= 0x106) {
                char buffer[256];
                load_list(lines, 0x1807, buffer);
                Class_0073d17c names;
                names.FUN_006fff60();
                load_list(names, 0x1808, buffer);
                Class_00730a00 a;
                LSClass_0074faa4 b, c;
                a.construct();
                b.construct();
                set_vftable(&b, &LSClass_0074facc::vftable);
                c.construct();
                set_vftable(&c, &LSClass_0074facc::vftable);
                FUN_004639f0(lines.field_4[param - 0x101].field_0->field_c,
                             names.field_4[param - 0x101].field_0->field_c, &a, &b, &c);
                if (a.field_8 <= 1) {
                    if (!a.field_8 || !FUN_00463580(a.field_4[0].field_0->field_c)) {
                        DAT_00752078.bits &= 0xffff00ff;
                        FUN_0064f300(0);
                    }
                } else {
                    Class_00734d1c *background =
                        (Class_00734d1c *)FUN_006f32e0(sizeof *background);
                    background = background ? background->FUN_00519df0() : 0;
                    RECT rect;
                    rect.left = 0;
                    rect.top = 0;
                    rect.right = DAT_00a3d238;
                    rect.bottom = DAT_00a3d23c;
                    int page = (BYTE)(DAT_00752078.bits >> 8);
                    background->FUN_00519e40(&rect, page + 3, page, 0);
                    Class_0073b1bc *made = FUN_005241f0(&a, &b, &c, (unsigned)param - 0x101 < 3,
                                                        background);
                    if (DAT_00a3d208)
                        DAT_00a3d208->give_up();
                    DAT_00a3d208 = made;
                    if (background)
                        background->give_up();
                }
                c.destruct();
                b.destruct();
                a.destruct();
                names.destruct();
            }
            if (param == 0x107 && !FUN_004648e0()) {
                DAT_00752078.bits &= 0xffff00ff;
                FUN_0064f300(0);
            }
        } else if (message == 0x113) {
            if (DAT_00a3d1e4 != -1) {
                if (DAT_00a3d1e4 == 6 && DAT_00a3d228)
                    FUN_00654da0(DAT_00a3d228, 0, 0x10a, 0);
                DAT_00a3d1e4 = -1;
            }
        }
        int result = FUN_00629760(window, message, id, param);
        LEAVE_INLINE();
        return result;
    }
    if (message == 0x113) {
        if (DAT_00a3d1e8 != -1) {
            if (DAT_00a3d1e8 == 6 || DAT_00a3d1e8 == 1) {
                // The mission given up, or ended
                int answer = DAT_00a3d1e8;
                DAT_00a3d1e8 = -1;
                FUN_0066c120();
                if (DAT_00745420 == 1 && !DAT_009d0944 || DAT_00745420 == 2) {
                    int result = 0;
                    int number;
                    if (answer == 6) {
                        FUN_006958c0(0);
                        number = DAT_00767a68->FUN_0047e0a0()->field_1c;
                    } else {
                        if (DAT_00767aac[0] && DAT_00767aac[0]->field_20)
                            result = DAT_00767aac[0]->field_20->field_78;
                        number = -1;
                    }
                    FUN_0046a1c0(result, number);
                }
                FUN_00469a40(4);
                LEAVE_INLINE();
                return 1;
            }
            DAT_00a3d1e8 = -1;
        }
        if (DAT_00745420 == 2 && DAT_00a3d224) {
            LSClass_00751158 told;
            told.LS_00718670();
            FUN_0069ec00(&told);
            for (int i = 0; i < told.field_8; i++)
                FUN_006595b0(told.field_4[i].field_0->field_c);
            told.destruct();
        }
    }
    if (FUN_00654860(window, message, id, param)) {
        LEAVE_INLINE();
        return 1;
    }
    switch (message) {
    case 0x111:
        if (id == 0x200a) {
            look_up_text(&text, DAT_00745420 != 3 ? "translateMenuEndMissionQuestion"
                                                  : "translateMenuEndEditorQuestion");
            FUN_006279d0(text.field_0->field_c, 4, 0, &DAT_00a3d1e8, 0, 0, 0);
        } else if (id == 0x2009) {
            FUN_004054b0();
            LEAVE_INLINE();
            return 1;
        } else if (id == 0x9da8) {
            if (DAT_00789d50.field_8 > 0) {
                Class_0073b1bc *made = FUN_00679470(-1, 0);
                if (made)
                    made->give_up();
            }
        } else if (id == 0x2008) {
            FUN_006242c0(1);
        }
        break;
    case 0:
        if (id == 0x2100) {
            FUN_00652810(~DAT_00752078.bits >> 6 & 1);
        } else if (id == 0x2101) {
            FUN_00652910(~DAT_00752078.bits >> 4 & 1);
        } else if (id == 0x2102) {
            FUN_00652b50(~DAT_00752078.bits >> 7 & 1);
        } else if (id == 0x2103) {
            // The next level there is
            Class_0073a940 *level =
                DAT_00767aac[view_camera(DAT_00a3d22c[DAT_009dc90c]).field_88];
            do {
                int next = level_index(level) + 1;
                while (next <= level_index(level) + 4 && !DAT_00767aac[next % 4])
                    next++;
                level = DAT_00767aac[next % 4];
            } while (!(1 << level_index(level) & FUN_005729d0()));
            if (level != DAT_00767aac[view_camera(DAT_00a3d22c[DAT_009dc90c]).field_88])
                FUN_00654380(level, current_view(), 0);
        } else if (id == 0x2105) {
            int surface = current_view() ? view_camera(current_view()).field_84 == 0 : 0;
            if (current_view())
                FUN_006544c0(surface == 0, current_view(), 0);
        } else if (id == 0x2106) {
            if (!FUN_004902e0())
                DAT_00767a68->FUN_00483e00(0x99, 0, 0);
        } else if (id == 0x2107) {
            if (!FUN_004902e0())
                DAT_00767a68->FUN_00483e00(0x98, 0, 0);
        } else if (id == 0x2108) {
            FUN_00654070(1, 2);
        } else if (id == 0x2109) {
            FUN_00654070(1, 0);
        } else if (id == 0x210a) {
            FUN_00654070(2, 0);
        }
        break;
    }
    int result = DAT_00767a68->FUN_0048a3a0(window, message, id, param);
    LEAVE_INLINE();
    return result;
}
