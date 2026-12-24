// The videos' page, the main menu's and the one the game opens itself: the
// films there are in a list, the one that's shown, with a slider for where in
// it, and what's said in it as text (0x679470 to 0x67be00).
#include <windows.h>
#include <io.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "address.h"
#include "array.h"
#include "controls.h"
#include "dialog.h"
#include "looks.h"
#include "mission.h"
#include "names.h"
#include "pagetools.h"
#include "stream.h"
#include "views.h"
#include "widgets.h"

#pragma inline_depth(255)

enum {
    VIDEO_MOVIE = 0x488,                // the controls: the film,
    VIDEO_LIST = 0x2422,                // the films' names, as a combo box,
    VIDEO_PLAY = 0x2423,                // shown,
    VIDEO_STOP = 0x2424,                // and stopped,
    VIDEO_PLACE = 0x2425,               // the slider,
    VIDEO_CLOSE = 0x2426,
    VIDEO_LINES = 0x2429,               // ten lines of text,
    VIDEO_TIME = 0x2431,                // and where in the film it is
    LINES = 10
};

// How the page is
enum {
    LARGE = 1,                          // half as large again
    WITH_TEXT = 2,                      // with what's said
    WITH_TIME = 4,                      // and where in the film it is
    RUNNING = 8,                        // a film's shown
    AT_ONCE = 0x10,                     // shown as the page opens, and closed with it
    OPEN = 0x20,
    MISSING = 0x40,                     // opened without films
    MUSIC_OFF = 0x100,                  // the music and the game are to go on
    PAUSED = 0x200                      // with the page closed
};
extern "C" DWORD DAT_00a3e46c;

// What's said in the film: the text, from where in it (0 to 1), and how far
// down the film the text is
struct Subtitle {
    LSType_00715ff0 field_0;
    float field_4;
    float field_8;
};
// Their array: of the goals' class, by the same code
class Subtitles : public Class_0073ac34 {
public:
    Subtitle &at(int index) { return ((Subtitle *)field_4)[index]; }
};

extern "C" Class_0073b1bc *DAT_00a3e21c;    // what's behind the page, held, or 0
extern "C" Class_007309e0 DAT_00a3e220; // the films to show after this,
extern "C" Class_007309e0 DAT_00a3e238; // and those in the list
extern "C" Subtitles DAT_00a3e250;
extern "C" WCHAR *DAT_00a3e268;         // the line read last, from its first character
extern "C" WCHAR LSDAT_00a610a0[0x200];
extern "C" int DAT_007529a4;            // which film is shown, or -1,
extern "C" int DAT_007529a8;            // and which of its texts is next, or -1
extern "C" int LSDAT_007719c4;          // the page of the menu after this one, or -1
extern "C" int LSDAT_007719c8;          // whether a new film is shown: in a campaign,
extern "C" int LSDAT_007719cc;          // a skirmish,
extern "C" int LSDAT_00a614a4;          // and a network's game
extern "C" Class_007309e0 DAT_00789d50; // the videos seen

extern "C" int DAT_00745420;            // the game's state: 2 a network's, 4 the main menu
extern "C" Class_0073a940 *DAT_00767aac[4];     // the levels
extern "C" Type_006ce670 *DAT_009d0944; // the campaign's script
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
extern "C" int DAT_00746398;            // whether there's music
extern "C" Type_00752078 DAT_00752078;
extern "C" HINSTANCE DAT_00a6a104;      // the texts' module

extern "C" int __stdcall FUN_0064f300(int page);
extern "C" void __stdcall FUN_004b8930(int on);     // the music
extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" void __cdecl FUN_00408c50(Type_006fe590 *out, const char *format, ...);
extern "C" void __cdecl LS_00408f00(LSType_00715ff0 *out, const WCHAR *format, ...);
extern "C" int __stdcall FUN_00679ff0(Class_0073b1bc *window, unsigned message, int id, int param);

// Lost Souls' files are 8 bytes more than the first game's (src/stream.h)
class __declspec(novtable) TextFile : public Class_0073d0b4 {
public:
    BYTE unknown_38[8];
};

static __forceinline Type_00677620 &movie_of(Class_0073b1bc *window)
{
    return ((Class_0073b3c8 *)window->FUN_0062a140(VIDEO_MOVIE))->field_88;
}

// A film's file by its name: its path, empty if there's none
static __forceinline void find_film(Type_006fe590 *path, const char *name)
{
    Type_006fe590 file;
    FUN_006f5fb0(path, FUN_00462c40(&file, 0x1701, DAT_00759e7c, name)->field_0->field_c);
    file.release();
}

// One more name in an array of them
static __forceinline void add_name(Class_007309e0 &names, const Type_006fe590 &name)
{
    int index = names.field_8;
    names.FUN_004095a0(index + 1, -1, 1);
    names.field_4[index].ref(&name);
}

static __forceinline void copy_names(Class_007309e0 &names, const Class_007309e0 &from)
{
    names.FUN_004095a0(from.field_8, -1, 1);
    FUN_006ffd50(names.field_4, from.field_4, from.field_8);
}

static __forceinline void clear_names(Class_007309e0 &names)
{
    if (names.field_8 > 0) {
        FUN_006ffd10(names.field_4, names.field_8);
        names.field_8 = 0;
    }
}

// One of the pieces of a look's first state, that let go of by a call
static __forceinline const RECT &found_piece(Class_0073c898 *look, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(0, found);
    const RECT &piece = found.field_0->field_10[index];
    found.FUN_006cde90();
    return piece;
}

// The frame of a look around a place
static __forceinline void add_frame(RECT &place, Class_0073c898 *look)
{
    {
        RECT piece = found_piece(look, 3);
        place.left += piece.left - piece.right;
    }
    {
        RECT piece = found_piece(look, 4);
        place.right += piece.right - piece.left;
    }
    {
        RECT piece = found_piece(look, 1);
        place.top += piece.top - piece.bottom;
    }
    {
        RECT piece = found_piece(look, 2);
        place.bottom += piece.bottom - piece.top;
    }
}

// From a screen of 640 by 480
static __forceinline int across(int x) { return (int)(DAT_00a3d238 * x * (1 / 640.0f)); }
static __forceinline int down(int y) { return (int)(DAT_00a3d23c * y * (1 / 480.0f)); }

// --- opened ----------------------------------------------------------------------------

// The page over the main menu, or with page -1 over the game: 0 in a
// network's game
extern "C" Class_0073b1bc *__stdcall FUN_00679470(int page, Class_00734d1c *background)
{
    LSDAT_007719c4 = page;
    assign_window(DAT_00a3e21c, (Class_0073b1bc *)background);
    clear_names(DAT_00a3e238);
    if (DAT_00745420 == 2)
        return 0;
    int left, top;
    if (DAT_00745420 == 4) {
        left = 90;
        top = 40;
    } else {
        const RECT &side = DAT_00a3d2ec[0]->freed_piece(0, 3);
        left = abs(side.right - side.left);
        const RECT &head = DAT_00a3d2ec[0]->freed_piece(0, 1);
        top = abs(head.bottom - head.top);
    }
    int right, bottom;
    if (DAT_00a3e46c & LARGE) {
        right = (int)(left + 384.0f);
        bottom = (int)(top + 288.0f);
    } else {
        right = left + 256;
        bottom = top + 192;
    }
    bottom += 20 + DAT_00a3d2ec[41]->field_8;
    LSType_00715ff0 close;
    close.init();
    look_up_text(&close, "translateCloseVideo");
    SIZE size = FUN_00665980(close.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font_first(0), -1, 0);
    bottom += size.cy * 2;
    RECT place;
    place.left = across(left);
    place.top = down(top);
    place.right = across(right);
    place.bottom = down(bottom);
    add_frame(place, DAT_00a3d2ec[0]);
    copy_names(DAT_00a3e238, DAT_00789d50);
    DAT_007529a4 = -1;
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
    window = window ? window->FUN_00626e10(0x400101, &place, 0) : 0;
    window->FUN_00629fb0();
    window->FUN_00629d30(place.left, place.top, 0);
    window->FUN_00629520(SW_SHOW);
    window->FUN_00629420(FUN_00679ff0, ADDRESS_WORD(&DAT_00a3e238), 1, 0);
    close.destroy();
    return window;
}

// The page over the game for films that are new: all of a list, or the one of
// that number at once; another waits until the page that's open is done
extern "C" void __stdcall FUN_00679930(const Class_007309e0 *films, int film)
{
    if (DAT_00745420 <= 3) {
        int several = 0;
        int levels = 0;
        int i;
        for (i = 0; i < 4; i++)
            if (DAT_00767aac[i])
                levels++;
        if (levels >= 2) {
            several = 1;
        } else {
            for (i = 1; i < 4; i++)
                if (DAT_00767aac[i]) {
                    several = 1;
                    break;
                }
            if (DAT_009d0944)
                several = 1;
        }
        int wanted = DAT_00745420 == 2 ? LSDAT_00a614a4 : several ? LSDAT_007719c8 : LSDAT_007719cc;
        if (!wanted)
            return;
    }
    LSDAT_007719c4 = -1;
    copy_names(DAT_00a3e238, *films);
    if (DAT_00a3e46c & OPEN) {
        if (DAT_00a3e238.field_8 == 1)
            add_name(DAT_00a3e220, DAT_00a3e238.field_4[0]);
        else if (film >= 0 && film < DAT_00a3e238.field_8)
            add_name(DAT_00a3e220, DAT_00a3e238.field_4[film]);
        return;
    }
    if (DAT_00a3e238.field_8 == 1 || film >= 0)
        DAT_00a3e46c |= AT_ONCE;
    RECT place = {0, 0, 256, 192};
    if (DAT_00a3e46c & LARGE) {
        place.right = 384;
        place.bottom = 288;
    }
    if (DAT_00a3e238.field_8 > 1 && film < 0) {
        LSType_00715ff0 close;
        place.bottom += 20 + DAT_00a3d2ec[41]->field_8;
        close.init();
        look_up_text(&close, "translateCloseVideo");
        SIZE size = FUN_00665980(close.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font_first(0), -1, 0);
        place.bottom += size.cy;
        close.destroy();
    }
    place.right = across(place.right);
    place.bottom = down(place.bottom);
    Class_0073c898 *look = DAT_00a3d2ec[0];
    {
        RECT piece = look->found_piece_freed(0, 3);
        place.right += piece.right - piece.left;
    }
    {
        RECT piece = look->found_piece_freed(0, 4);
        place.right += piece.right - piece.left;
    }
    {
        RECT piece = look->found_piece_freed(0, 1);
        place.bottom += piece.bottom - piece.top;
    }
    {
        RECT piece = look->found_piece_freed(0, 2);
        place.bottom += piece.bottom - piece.top;
    }
    DAT_007529a4 = film;
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
    window = window ? window->FUN_00626e10(0x10400101, &place, 0) : 0;
    window->FUN_00629420(FUN_00679ff0, ADDRESS_WORD(&DAT_00a3e238), 1, 0);
    window->give_up();
}

// --- what's said -------------------------------------------------------------------------

// The next line that isn't empty or a remark, without the spaces around it:
// 0 at the end
static __forceinline int is_over(const TextFile *file) { return file->field_8 & STATUS_END; }

extern "C" int __stdcall FUN_0067ae70(TextFile *file)
{
    do {
        if (is_over(file) || !file->LS_0070bc40(LSDAT_00a610a0, 0x200, '\n')->good())
            return 0;
        for (DAT_00a3e268 = LSDAT_00a610a0; *DAT_00a3e268 == ' ' || *DAT_00a3e268 == '\t';
             DAT_00a3e268++)
            ;
        for (int i = wcslen(LSDAT_00a610a0); i && LSDAT_00a610a0[i - 1] <= ' ' && LSDAT_00a610a0[i - 1]; i--)
            LSDAT_00a610a0[i - 1] = 0;
    } while (DAT_00a3e268[0] == '/' && DAT_00a3e268[1] == '/' || !DAT_00a3e268[0]);
    return 1;
}

// The block of a film's texts, from the line after its start on: a text's
// place in the film and the text in quotes, and how far down it and the ones
// after it are
static __forceinline int read_subtitles(TextFile *file)
{
    float at;
    float height = 0.95f;
    while (_wcsicmp(DAT_00a3e268, L"}")) {
        if (!_wcsnicmp(DAT_00a3e268, L"text", 4)) {
            if (swscanf(DAT_00a3e268 + 5, L"%f", &at) != 1)
                return 0;
            int start = 5;
            int end = wcslen(DAT_00a3e268);
            while (start < end && DAT_00a3e268[start] != '"')
                start++;
            while (start < end && DAT_00a3e268[end] != '"')
                end--;
            Subtitle said;
            said.field_0.init();
            said.field_0.assign(DAT_00a3e268 + 1 + start);
            LSType_00715ff0 part;
            said.field_0.LS_00716ca0(&part, end - start - 1);
            said.field_0.release();
            said.field_0.copy(&part);
            part.destroy();
            said.field_4 = at;
            said.field_8 = height;
            int index = DAT_00a3e250.field_8;
            DAT_00a3e250.FUN_005b5870(index + 1, -1, 1);
            Subtitle &added = DAT_00a3e250.at(index);
            added.field_0.ref(&said.field_0);
            added.field_4 = said.field_4;
            added.field_8 = said.field_8;
            said.field_0.destroy();
        } else if (_wcsnicmp(DAT_00a3e268, L"PosY", 4)
                   || swscanf(DAT_00a3e268 + 5, L"%f", &height) != 1) {
            return 0;
        }
        if (!FUN_0067ae70(file))
            return 0;
    }
    return 1;
}

// What's said in a film, from the file that has it for all of them: 0 if
// there's nothing
extern "C" int __stdcall FUN_0067a810(const Type_006fe590 *film)
{
    LSType_00715ff0 text;
    text.init();
    Type_006fe590 path;
    char name[256];
    unsigned length = LoadStringA(DAT_00a6a104, 0x1a01, name, 255);
    path.make(name, length);
    TextFile file;
    DAT_00a3e250.FUN_005b5870(0, -1, 1);
    if (file.FUN_006f59d0(path.field_0->field_c, 0x41)) {
        while (!is_over(&file) && FUN_0067ae70(&file)) {
            if (_wcsnicmp(DAT_00a3e268, L"cutscene", 8))
                continue;
            LSType_00715ff0 found;
            found.make(DAT_00a3e268 + 9);
            Type_006fe590 bytes;
            found.LS_00717cd0(&bytes);
            int same = film->is(bytes.field_0->field_c);
            bytes.destroy();
            found.destroy();
            if (!same)
                continue;
            if (FUN_0067ae70(&file) && !_wcsicmp(DAT_00a3e268, L"{") && FUN_0067ae70(&file)) {
                if (read_subtitles(&file)) {
                    file.FUN_006f5910();
                    path.destroy();
                    text.release();
                    return 1;
                }
                DAT_00a3e250.FUN_005b5870(0, -1, 1);
            }
            break;
        }
    }
    file.FUN_006f5910();
    path.destroy();
    text.release();
    return 0;
}

static __forceinline void close_line(Class_0073b1bc *window, int id)
{
    Class_0073c8d0 *line = window->FUN_0062a140(id);
    if (line)
        ((Class_0073badc *)line)->FUN_0062b190();
}

// One of the texts shown on the film, in as many lines as it needs, or none
// (-1)
extern "C" void __stdcall FUN_0067b780(Class_0073b1bc *window, int index)
{
    RECT place = {0, 0, 0, 0};
    LSType_00715ff0 part;
    part.init();
    int i;
    if (index < 0) {
        for (i = 0; i < LINES; i++)
            close_line(window, VIDEO_LINES + i);
        part.release();
        return;
    }
    Subtitle *said = &DAT_00a3e250.at(index);
    place = window->FUN_0062a140(VIDEO_MOVIE)->field_20;
    SIZE size = FUN_00665980(DAT_00a3e250.at(index).field_0.field_0->field_c, 0,
                             DAT_00a3d2ec[2]->found_font_first(0), -1, 0);
    int width = place.right - place.left;
    int lines = (int)ceil((double)size.cx / width);
    // (the original goes on past the ten there's room for)
    if (lines > LINES)
        lines = LINES;
    int starts[LINES + 1];
    starts[0] = 0;
    int each = said->field_0.field_0->field_8 / (unsigned)lines;
    for (i = 1; i <= lines; i++) {
        int end = starts[i - 1] + each;
        if (end < (int)said->field_0.field_0->field_8) {
            // As many words as fit, from about there
            while (said->field_0.own_char(end) != ' ' && ++end < (int)said->field_0.field_0->field_8)
                ;
            LSType_00715ff0 line;
            said->field_0.LS_00716c10(&line, starts[i - 1], end - starts[i - 1]);
            part.release();
            part.copy(&line);
            line.destroy();
            SIZE taken = FUN_00665980(part.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font(0), -1, 0);
            if (taken.cx >= place.right - place.left)
                for (end--; end > starts[i - 1] && said->field_0.own_char(end) != ' '; end--)
                    ;
            starts[i] = end + 1;
            if (i == lines && lines < LINES && (int)said->field_0.field_0->field_8 != end + 1)
                lines++;
        } else {
            starts[i] = said->field_0.field_0->field_8;
            if (i < lines)
                lines = i;
        }
    }
    int bottom = place.bottom;
    place.top += (int)((bottom - place.top) * DAT_00a3e250.at(index).field_8);
    if (size.cy * lines + place.top > bottom)
        place.top = bottom - size.cy * lines;
    place.bottom = size.cy + place.top;
    for (i = 0; i < lines; i++) {
        Class_0073c8d0 *line = window->FUN_0062a140(VIDEO_LINES + i);
        if (!line)
            new_label()->LS_00638770(DAT_00759e7c, 0x90000001, &place, window, VIDEO_LINES + i,
                                     DAT_00a3d2ec[51]);
        else
            line->FUN_00667b20(place.left - line->field_20.left, place.top - line->field_20.top);
        LSType_00715ff0 words;
        said->field_0.LS_00716c10(&words, starts[i], starts[i + 1] - starts[i]);
        part.release();
        part.copy(&words);
        words.destroy();
        window->FUN_0062afc0(VIDEO_LINES + i, &part);
        place.top = place.bottom;
        place.bottom += size.cy;
    }
    for (; i < LINES; i++)
        close_line(window, VIDEO_LINES + i);
    part.release();
}

// Where in the film it is, as a number over it
extern "C" void __stdcall FUN_0067bc80(Class_0073b1bc *window, float at)
{
    LSType_00715ff0 text;
    text.init();
    if (!window->FUN_0062a140(VIDEO_TIME)) {
        RECT place = window->FUN_0062a140(VIDEO_MOVIE)->field_20;
        Class_0073b310 *label = new_label();
        SIZE size = LS_00678500("WWW", 0, DAT_00a3d2ec[2]->found_font_freed(0), -1, 0);
        place.bottom = size.cy + place.top;
        place.left += (place.right - place.left) / 2;
        label->LS_00638770(DAT_00759e7c, 0x90000002, &place, window, VIDEO_TIME, DAT_00a3d2ec[51]);
    }
    LS_00408f00(&text, L"%f", (double)at);
    window->FUN_0062afc0(VIDEO_TIME, &text);
    text.release();
}

// --- the page ------------------------------------------------------------------------------

// The film that's chosen in the list shown, from where the slider is: 0 if
// there's none, or it can't be
extern "C" int __stdcall FUN_00679d90(Class_0073b1bc *window)
{
    if (DAT_007529a4 >= 0)
        movie_of(window).FUN_00678800();
    Class_0073b744 *box = (Class_0073b744 *)window->FUN_0062a140(VIDEO_LIST);
    int film = box->field_6c->selection();
    Type_006fe590 name;
    name.init();
    if (film >= 0 && film < DAT_00a3e238.field_8) {
        name.ref(&DAT_00a3e238.field_4[film]);
        Type_00677620 &movie = movie_of(window);
        Type_006fe590 file, path;
        FUN_006f5fb0(&path, FUN_00462c40(&file, 0x1701, DAT_00759e7c, name.field_0->field_c)
                                ->field_0->field_c);
        int opened = movie.FUN_00677800(path.field_0->field_c);
        path.destroy();
        file.destroy();
        if (opened) {
            DAT_007529a8 = 0;
            if (DAT_007529a4 != film && !FUN_0067a810(&name))
                DAT_007529a8 = -1;
            DAT_007529a4 = film;
            int at = ((Class_0073b690 *)window->FUN_0062a140(VIDEO_PLACE))->field_98;
            movie_of(window).FUN_006787b0(at * 0.01f);
            movie_of(window).FUN_00678720(1);
            DAT_00a3e46c |= RUNNING;
            name.destroy();
            return 1;
        }
    }
    DAT_007529a4 = -1;
    name.destroy();
    return 0;
}

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

// Its controls made, with the films' names; or without any the film about the
// player's race: 0 if there isn't one either
extern "C" int __stdcall FUN_0067af20(Class_0073b1bc *window, const Class_007309e0 *films)
{
    RECT place = {0, 0, 0, 0};
    LSType_00715ff0 title;
    title.init();
    Type_006fe590 key;
    key.init();
    int alone = !films;
    if (DAT_007529a4 >= 0)
        alone = 1;
    if (!films)
        DAT_00a3e46c |= MISSING;
    else
        DAT_00a3e46c &= ~MISSING;
    if (alone)
        DAT_00a3e46c |= AT_ONCE;
    else
        DAT_00a3e46c &= ~AT_ONCE;

    RECT whole = window->FUN_00629fb0();
    int left = whole.left, top = whole.top;
    int side;
    {
        RECT piece = DAT_00a3d2ec[0]->freed_piece(0, 3);
        side = (piece.right - piece.left) / 2;
    }
    left += side;
    {
        RECT piece = DAT_00a3d2ec[0]->freed_piece(0, 1);
        top += piece.bottom - piece.top;
    }
    float larger = DAT_00a3e46c & (LARGE | MISSING) ? 1.5f : 1.0f;
    int width = (int)(256.0f * larger);
    int height = (int)(192.0f * larger);
    width = across(width);
    height = down(height);
    int inside = (whole.right - side - width - left) / 2;
    int start = inside + left;
    place.left = start;
    place.top = top;
    place.right = width + start;
    place.bottom = height + top;
    Class_0073b3c8 *movie = (Class_0073b3c8 *)FUN_006f32e0(sizeof *movie);
    movie = movie ? movie->FUN_0062c280() : 0;
    movie->FUN_0062c320(DAT_00759e7c, 0x90000000, 0, &place, window, VIDEO_MOVIE);

    int button = DAT_00a3d2ec[41]->field_8;
    place.right = button + place.left;
    if (!alone)
        place.top = place.bottom + 5;
    place.bottom = button + place.top;
    if (!alone)
        new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, window, VIDEO_PLAY,
                                   DAT_00a3d2ec[53]);
    int step = button + button / 2;
    place.left += step;
    place.right += step;
    if (!alone)
        new_button()->FUN_0062c660(DAT_00759e7c, 0x90000000, &place, window, VIDEO_STOP,
                                   DAT_00a3d2ec[38]);
    place.left += step;
    place.right = inside + left + width;
    Class_0073b690 *slider = (Class_0073b690 *)FUN_006f32e0(sizeof *slider);
    slider = slider ? slider->FUN_006305e0() : 0;
    slider->FUN_00630620(alone ? 0x80000008 : 0x90000008, &place, window, VIDEO_PLACE, 0);
    slider->FUN_00630700(0, 100, 0);
    slider->FUN_006307c0(0);

    LSType_00715ff0 close;
    close.init();
    look_up_text(&close, "translateCloseVideo");
    SIZE size = FUN_00665980(close.field_0->field_c, 0, DAT_00a3d2ec[2]->found_font_first(0), -1, 0);
    place.top = place.bottom + 5;
    place.bottom = whole.bottom + size.cx * 2;
    place.right = width - (size.cx * 2 + 10) + start;
    place.left = start;
    Class_0073b744 *box = (Class_0073b744 *)FUN_006f32e0(sizeof *box);
    box = box ? box->FUN_00637f70() : 0;
    box->FUN_00638060(alone ? 0x80000003 : 0x90000003, &place, window, VIDEO_LIST, 0);
    if (films) {
        for (int i = 0; i < films->field_8; i++) {
            {
                Type_006fe590 name;
                name.field_0 = films->field_4[i].field_0;
                name.field_0->field_0++;
                FUN_00408c50(&key, "translate%s", name.field_0->field_c);
                name.release();
            }
            look_up_text(&title, key.field_0->field_c);
            box->field_6c->add_last(title.field_0->field_c);
        }
        box->FUN_006391b0(DAT_007529a4 >= 0 ? DAT_007529a4 : 0);
    } else {
        const char *name;
        switch (DAT_00752078.bits >> 13 & 7) {
        default:
            name = "VideoUCS";
            break;
        case 2:
            name = "VideoED";
            break;
        case 3:
            name = "VideoLC";
            break;
        }
        Type_006fe590 path;
        find_film(&path, name);
        int found = 0;
        if (path.field_0 && path.field_0->field_8) {
            _finddata_t data;
            long search = _findfirst(path.field_0->field_c, &data);
            if (search != -1) {
                _findclose(search);
                found = 1;
            }
        }
        if (!found) {
            path.release();
            close.destroy();
            key.destroy();
            title.destroy();
            return 0;
        }
        clear_names(DAT_00a3e238);
        {
            Type_006fe590 added;
            added.make(name);
            add_name(DAT_00a3e238, added);
            added.release();
        }
        FUN_00408c50(&key, "translate%s", name);
        look_up_text(&title, key.field_0->field_c);
        {
            Type_006fe590 bytes;
            bytes.make(name);
            LSType_00715ff0 wide;
            bytes.LS_00717dd0(&wide);
            LSType_00715ff0 shown;      // passed by its value in the original
            shown.copy(&wide);
            box->field_6c->add_last(shown.field_0->field_c);
            shown.release();
            wide.destroy();
            bytes.destroy();
        }
        box->FUN_006391b0(0);
        path.destroy();
    }
    place.left = place.right + 5;
    place.right = place.left + size.cx * 2;
    place.bottom = size.cy + place.top;
    if (!alone)
        new_button()->LS_00639810(close.field_0->field_c, 0x90000000, &place, window, VIDEO_CLOSE, 0);
    DAT_007529a4 = -1;
    close.destroy();
    key.destroy();
    title.destroy();
    return 1;
}

// The page closed: over the menu or the game
static __forceinline void close_page(Class_0073b1bc *window, DWORD bits)
{
    if (DAT_00a3e46c & MISSING) {
        DAT_00a3e46c &= ~(MISSING | bits);
        window->FUN_006278e0(0);
    } else {
        DAT_00a3e46c &= ~bits;
        window->FUN_006278e0(-1);
    }
}

// The slider's place taken: the film goes on from there, and its texts from
// the last one before it
static __forceinline void go_to(Class_0073b1bc *window, unsigned place)
{
    int before = DAT_007529a8;
    float at = place * 0.01f;
    movie_of(window).FUN_006787b0(at);
    int count = DAT_00a3e250.field_8;
    if (!count || before < 0)
        return;
    int text = before;
    if (text >= count)
        text = count - 1;
    if (DAT_00a3e250.at(text).field_4 < at) {
        while (text + 1 < DAT_00a3e250.field_8 && DAT_00a3e250.at(text + 1).field_4 < at)
            text++;
    } else {
        while (DAT_00a3e250.at(text).field_4 > at) {
            if (--text < 0) {
                text = 0;
                DAT_007529a8 = 0;
                FUN_0067b780(window, -1);
                break;
            }
        }
    }
    if (text != DAT_007529a8) {
        DAT_007529a8 = text + 1;
        if (DAT_007529a8 >= DAT_00a3e250.field_8 - 1)
            DAT_007529a8 = DAT_00a3e250.field_8 - 1;
        if (DAT_00a3e46c & WITH_TEXT)
            FUN_0067b780(window, text);
    }
}

// The film is over: the next that waits is shown, or the page is closed if
// it was only for this one
static __forceinline void end_film(Class_0073b1bc *window)
{
    Class_0073b690 *slider;
    movie_of(window).FUN_00678800();
    slider = (Class_0073b690 *)window->FUN_0062a140(VIDEO_PLACE);
    slider->FUN_006307c0(0);
    if (DAT_007529a4 >= 0)
        DAT_00a3e46c &= ~RUNNING;
    DAT_007529a8 = -1;
    FUN_0067b780(window, -1);
    if (DAT_007529a4 < 0)
        return;
    if (DAT_00a3e220.field_8) {
        Class_0073b744 *box = (Class_0073b744 *)window->FUN_0062a140(VIDEO_LIST);
        if (box->field_6c->field_78.field_8 == 1)
            box->field_6c->FUN_006331e0(DAT_007529a4);
        Type_006fe590 key;
        key.init();
        LSType_00715ff0 title;
        title.init();
        FUN_00408c50(&key, "translate%s", DAT_00a3e220.field_4[0].field_0->field_c);
        look_up_text(&title, key.field_0->field_c);
        box->field_6c->add_last(title.field_0->field_c);
        DAT_007529a4 = box->field_6c->field_78.field_8 - 1;
        box->FUN_006391b0(DAT_007529a4);
        int left = DAT_00a3e220.field_8 - 1;
        FUN_006ffd10(DAT_00a3e220.field_4, 1);
        for (int i = 0; i < left; i++)
            DAT_00a3e220.field_4[i].field_0 = DAT_00a3e220.field_4[i + 1].field_0;
        DAT_00a3e220.field_8--;
        DAT_007529a4 = -1;
        FUN_00679d90(window);
        title.destroy();
        key.destroy();
    } else if (DAT_00a3e46c & AT_ONCE) {
        DAT_007529a4 = -1;
        close_page(window, AT_ONCE);
    }
}

extern "C" int __stdcall FUN_00679ff0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    switch (message) {
    case WM_TIMER:
        if (DAT_007529a4 >= 0 && DAT_00a3e46c & RUNNING) {
            float at = movie_of(window).FUN_00678770();
            if (DAT_007529a8 >= 0 && DAT_007529a8 < DAT_00a3e250.field_8
                && DAT_00a3e250.at(DAT_007529a8).field_4 <= at) {
                if (DAT_00a3e46c & WITH_TEXT)
                    FUN_0067b780(window, DAT_007529a8);
                DAT_007529a8++;
            }
            int place = (int)(at * 100.0f);
            ((Class_0073b690 *)window->FUN_0062a140(VIDEO_PLACE))->FUN_006307c0(place);
            if (DAT_00a3e46c & WITH_TIME)
                FUN_0067bc80(window, at);
        }
        break;
    case WM_HSCROLL:
        if (id == VIDEO_PLACE && DAT_007529a4 >= 0 && DAT_00a3e46c & RUNNING)
            go_to(window, param);
        break;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if (DAT_00a3e46c & AT_ONCE && DAT_00745420 == 4)
            FUN_00679ff0(window, WM_KEYDOWN, 0, VK_ESCAPE);
        break;
    case WM_CREATE:
        if (!FUN_0067af20(window, WORD_ADDRESS(const Class_007309e0 *, param))) {
            if (DAT_00745420 == 4)
                FUN_0064f300(0);
            return 0;
        }
        DAT_00a3e46c |= OPEN;
        if (DAT_00746398) {
            DAT_00a3e46c |= MUSIC_OFF;
            FUN_004b8930(0);
        }
        if (!FUN_0040b030()) {
            DAT_00a3e46c |= PAUSED;
            FUN_00652db0(!FUN_0040b030());
        }
        break;
    case WM_DESTROY: {
        DWORD bits = DAT_00a3e46c;
        DAT_00a3e46c = bits & ~OPEN;
        if (bits & MUSIC_OFF) {
            FUN_004b8930(1);
            DAT_00a3e46c &= ~MUSIC_OFF;
        }
        if (DAT_00a3e46c & PAUSED) {
            FUN_00652db0(!FUN_0040b030());
            DAT_00a3e46c &= ~PAUSED;
        }
        if (DAT_00a3e21c) {
            if (DAT_00a3e21c->FUN_00546c50_s3())
                DAT_00a3e21c->FUN_006278e0(-1);
            if (DAT_00a3e21c)
                DAT_00a3e21c->give_up();
        }
        DAT_00a3e21c = 0;
        if (DAT_00745420 == 4 && LSDAT_007719c4 != -1) {
            FUN_0064f300(LSDAT_007719c4);
            LSDAT_007719c4 = -1;
        }
        break;
    }
    case 0x13:
        end_film(window);
        break;
    case WM_ERASEBKGND:
        if (DAT_00a3e46c & AT_ONCE && !FUN_00679d90(window)) {
            DAT_007529a4 = -1;
            if (DAT_00745420 == 4)
                window->FUN_006278e0(0);
            else
                window->FUN_006278e0(-1);
        }
        break;
    case 0:
    case WM_KEYDOWN:
        if (id == VIDEO_STOP) {
            if (DAT_007529a4 >= 0) {
                movie_of(window).FUN_00678800();
                DAT_007529a4 = -1;
                DAT_007529a8 = -1;
            }
        } else if (id == VIDEO_PLAY) {
            FUN_00679d90(window);
        } else if (id == VIDEO_CLOSE || id == 0 && (BYTE)param == VK_ESCAPE) {
            if (!(window->field_6c & 0xff000000) && ~window->field_6c & 0x4000) {
                if (DAT_007529a4 >= 0) {
                    movie_of(window).FUN_00678800();
                    DAT_007529a4 = -1;
                }
                close_page(window, RUNNING);
            }
        }
        break;
    }
    return FUN_00629760(window, message, id, param);
}
