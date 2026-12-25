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
#include "gamestate.h"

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
extern "C" DWORD g_talk_options;

// What's said in the film: the text, from where in it (0 to 1), and how far
// down the film the text is
struct Subtitle {
    WideText text;
    float shown_time;
    float text_height;
};
// Their array: of the goals' class, by the same code
class Subtitles : public GoalArray {
public:
    Subtitle &at(int index) { return ((Subtitle *)elements)[index]; }
};

extern "C" Dialog *g_window_behind_film;    // what's behind the page, held, or 0
extern "C" ByteTextArrayInUse g_films_after; // the films to show after this,
extern "C" ByteTextArrayInUse g_film_list_names; // and those in the list
extern "C" Subtitles g_subtitles;
extern "C" WCHAR *g_subtitle_line;      // the line read last, from its first character
extern "C" WCHAR g_subtitle_line_buffer[0x200];
extern "C" int g_shown_film;            // which film is shown, or -1,
extern "C" int g_next_subtitle;         // and which of its texts is next, or -1
extern "C" int g_page_after_film;       // the page of the menu after this one, or -1
extern "C" int g_campaign_films_shown;  // whether a new film is shown: in a campaign,
extern "C" int g_skirmish_films_shown;  // a skirmish,
extern "C" int g_network_films_shown;   // and a network's game
extern "C" ByteTextArrayInUse g_film_names; // the videos seen

extern "C" int g_game_state;            // the game's state: 2 a network's, 4 the main menu
extern "C" Level *g_levels[4];                  // the levels
extern "C" RunningScript *g_campaign_script; // the campaign's script
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int g_has_music;             // whether there's music
extern "C" ScreenState g_panels_shown;
extern "C" HINSTANCE g_instance;        // the texts' module

extern "C" int __stdcall show_menu_page(int page);
extern "C" void __stdcall play_music_command(int on);  // the music
extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...);
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);
extern "C" int __stdcall video_page_message(Dialog *window, unsigned message, int id, int param);

// Lost Souls' files are 8 bytes more than the first game's (src/stream.h)
class __declspec(novtable) TextFile : public IndexedFile {
public:
    BYTE unknown_38[8];
};

static __forceinline MoviePlayer &movie_of(Dialog *window)
{
    return ((MovieControl *)window->control(VIDEO_MOVIE))->movie_player;
}

// A film's file by its name: its path, empty if there's none
static __forceinline void find_film(ByteText *path, const char *name)
{
    ByteText file;
    find_file_path(path, resource_name(&file, 0x1701, g_empty_text, name)->buffer->text);
    file.release();
}

// One more name in an array of them
static __forceinline void add_name(ByteTextArrayInUse &names, const ByteText &name)
{
    int index = names.count;
    names.set_size(index + 1, -1, 1);
    names.elements[index].ref(&name);
}

static __forceinline void copy_names(ByteTextArrayInUse &names, const ByteTextArrayInUse &from)
{
    names.set_size(from.count, -1, 1);
    copy_strings_called(names.elements, from.elements, from.count);
}

static __forceinline void clear_names(ByteTextArrayInUse &names)
{
    if (names.count > 0) {
        destruct_strings(names.elements, names.count);
        names.count = 0;
    }
}

// One of the pieces of a look's first state, that let go of by a call
static __forceinline const RECT &found_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    const RECT &piece = found.held->pieces[index];
    found.let_go_called();
    return piece;
}

// The frame of a look around a place
static __forceinline void add_frame(RECT &place, Look *look)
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
static __forceinline int across(int x) { return (int)(g_screen_width * x * (1 / 640.0f)); }
static __forceinline int down(int y) { return (int)(g_screen_height * y * (1 / 480.0f)); }

// --- opened ----------------------------------------------------------------------------

// The page over the main menu, or with page -1 over the game: 0 in a
// network's game
extern "C" Dialog *__stdcall open_films_page(int page, BackgroundWindow *background)
{
    g_page_after_film = page;
    assign_window(g_window_behind_film, (Dialog *)background);
    clear_names(g_film_list_names);
    if (g_game_state == 2)
        return 0;
    int left, top;
    if (g_game_state == GAME_NONE) {
        left = 90;
        top = 40;
    } else {
        const RECT &side = g_looks[0]->freed_piece(0, 3);
        left = abs(side.right - side.left);
        const RECT &head = g_looks[0]->freed_piece(0, 1);
        top = abs(head.bottom - head.top);
    }
    int right, bottom;
    if (g_talk_options & LARGE) {
        right = (int)(left + 384.0f);
        bottom = (int)(top + 288.0f);
    } else {
        right = left + 256;
        bottom = top + 192;
    }
    bottom += 20 + g_looks[41]->width;
    WideText close;
    close.init();
    look_up_text(&close, "translateCloseVideo");
    SIZE size = measure_text(close.buffer->text, 0, g_looks[2]->found_font_first(0), -1, 0);
    bottom += size.cy * 2;
    RECT place;
    place.left = across(left);
    place.top = down(top);
    place.right = across(right);
    place.bottom = down(bottom);
    add_frame(place, g_looks[0]);
    copy_names(g_film_list_names, g_film_names);
    g_shown_film = -1;
    Dialog *window = (Dialog *)allocate_cleared(sizeof *window);
    window = window ? window->construct_made(0x400101, &place, 0) : 0;
    window->shown_place_called();
    window->move_to(place.left, place.top, 0);
    window->set_shown(SW_SHOW);
    window->set_procedure(video_page_message, ADDRESS_WORD(&g_film_list_names), 1, 0);
    close.destroy();
    return window;
}

// The page over the game for films that are new: all of a list, or the one of
// that number at once; another waits until the page that's open is done
extern "C" void __stdcall show_films(const ByteTextArrayInUse *films, int film)
{
    if (g_game_state <= 3) {
        int several = 0;
        int levels = 0;
        int i;
        for (i = 0; i < 4; i++)
            if (g_levels[i])
                levels++;
        if (levels >= 2) {
            several = 1;
        } else {
            for (i = 1; i < 4; i++)
                if (g_levels[i]) {
                    several = 1;
                    break;
                }
            if (g_campaign_script)
                several = 1;
        }
        int wanted = g_game_state == 2 ? g_network_films_shown : several
            ? g_campaign_films_shown : g_skirmish_films_shown;
        if (!wanted)
            return;
    }
    g_page_after_film = -1;
    copy_names(g_film_list_names, *films);
    if (g_talk_options & OPEN) {
        if (g_film_list_names.count == 1)
            add_name(g_films_after, g_film_list_names.elements[0]);
        else if (film >= 0 && film < g_film_list_names.count)
            add_name(g_films_after, g_film_list_names.elements[film]);
        return;
    }
    if (g_film_list_names.count == 1 || film >= 0)
        g_talk_options |= AT_ONCE;
    RECT place = {0, 0, 256, 192};
    if (g_talk_options & LARGE) {
        place.right = 384;
        place.bottom = 288;
    }
    if (g_film_list_names.count > 1 && film < 0) {
        WideText close;
        place.bottom += 20 + g_looks[41]->width;
        close.init();
        look_up_text(&close, "translateCloseVideo");
        SIZE size = measure_text(close.buffer->text, 0, g_looks[2]->found_font_first(0), -1, 0);
        place.bottom += size.cy;
        close.destroy();
    }
    place.right = across(place.right);
    place.bottom = down(place.bottom);
    Look *look = g_looks[0];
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
    g_shown_film = film;
    Dialog *window = (Dialog *)allocate_cleared(sizeof *window);
    window = window ? window->construct_made(0x10400101, &place, 0) : 0;
    window->set_procedure(video_page_message, ADDRESS_WORD(&g_film_list_names), 1, 0);
    window->give_up();
}

// --- what's said -------------------------------------------------------------------------

// The next line that isn't empty or a remark, without the spaces around it:
// 0 at the end
static __forceinline int is_over(const TextFile *file) { return file->status & STATUS_END; }

extern "C" int __stdcall next_subtitle_line(TextFile *file)
{
    do {
        if (is_over(file) || !file->read_wide_line(g_subtitle_line_buffer, 0x200, '\n')->good())
            return 0;
        for (g_subtitle_line = g_subtitle_line_buffer; *g_subtitle_line == ' ' || *g_subtitle_line == '\t';
             g_subtitle_line++)
            ;
        for (int i = wcslen(g_subtitle_line_buffer); i && g_subtitle_line_buffer[i - 1] <= ' '
             && g_subtitle_line_buffer[i - 1]; i--)
            g_subtitle_line_buffer[i - 1] = 0;
    } while (g_subtitle_line[0] == '/' && g_subtitle_line[1] == '/' || !g_subtitle_line[0]);
    return 1;
}

// The block of a film's texts, from the line after its start on: a text's
// place in the film and the text in quotes, and how far down it and the ones
// after it are
static __forceinline int read_subtitles(TextFile *file)
{
    float at;
    float height = 0.95f;
    while (_wcsicmp(g_subtitle_line, L"}")) {
        if (!_wcsnicmp(g_subtitle_line, L"text", 4)) {
            if (swscanf(g_subtitle_line + 5, L"%f", &at) != 1)
                return 0;
            int start = 5;
            int end = wcslen(g_subtitle_line);
            while (start < end && g_subtitle_line[start] != '"')
                start++;
            while (start < end && g_subtitle_line[end] != '"')
                end--;
            Subtitle said;
            said.text.init();
            said.text.assign(g_subtitle_line + 1 + start);
            WideText part;
            said.text.left(&part, end - start - 1);
            said.text.release();
            said.text.copy(&part);
            part.destroy();
            said.shown_time = at;
            said.text_height = height;
            int index = g_subtitles.count;
            g_subtitles.FUN_005b5870(index + 1, -1, 1);
            Subtitle &added = g_subtitles.at(index);
            added.text.ref(&said.text);
            added.shown_time = said.shown_time;
            added.text_height = said.text_height;
            said.text.destroy();
        } else if (_wcsnicmp(g_subtitle_line, L"PosY", 4)
                   || swscanf(g_subtitle_line + 5, L"%f", &height) != 1) {
            return 0;
        }
        if (!next_subtitle_line(file))
            return 0;
    }
    return 1;
}

// What's said in a film, from the file that has it for all of them: 0 if
// there's nothing
extern "C" int __stdcall load_film_subtitles(const ByteText *film)
{
    WideText text;
    text.init();
    ByteText path;
    char name[256];
    unsigned length = LoadStringA(g_instance, 0x1a01, name, 255);
    path.make(name, length);
    TextFile file;
    g_subtitles.FUN_005b5870(0, -1, 1);
    if (file.open(path.buffer->text, 0x41)) {
        while (!is_over(&file) && next_subtitle_line(&file)) {
            if (_wcsnicmp(g_subtitle_line, L"cutscene", 8))
                continue;
            WideText found;
            found.make(g_subtitle_line + 9);
            ByteText bytes;
            found.to_bytes(&bytes);
            int same = film->is(bytes.buffer->text);
            bytes.destroy();
            found.destroy();
            if (!same)
                continue;
            if (next_subtitle_line(&file) && !_wcsicmp(g_subtitle_line, L"{") && next_subtitle_line(&file)) {
                if (read_subtitles(&file)) {
                    file.destruct_called();
                    path.destroy();
                    text.release();
                    return 1;
                }
                g_subtitles.FUN_005b5870(0, -1, 1);
            }
            break;
        }
    }
    file.destruct_called();
    path.destroy();
    text.release();
    return 0;
}

static __forceinline void close_line(Dialog *window, int id)
{
    Window *line = window->control(id);
    if (line)
        ((Control *)line)->close();
}

// One of the texts shown on the film, in as many lines as it needs, or none
// (-1)
extern "C" void __stdcall show_subtitle(Dialog *window, int index)
{
    RECT place = {0, 0, 0, 0};
    WideText part;
    part.init();
    int i;
    if (index < 0) {
        for (i = 0; i < LINES; i++)
            close_line(window, VIDEO_LINES + i);
        part.release();
        return;
    }
    Subtitle *said = &g_subtitles.at(index);
    place = window->control(VIDEO_MOVIE)->screen_place;
    SIZE size = measure_text(g_subtitles.at(index).text.buffer->text, 0,
                             g_looks[2]->found_font_first(0), -1, 0);
    int width = place.right - place.left;
    int lines = (int)ceil((double)size.cx / width);
    // (the original goes on past the ten there's room for)
    if (lines > LINES)
        lines = LINES;
    int starts[LINES + 1];
    starts[0] = 0;
    int each = said->text.buffer->length / (unsigned)lines;
    for (i = 1; i <= lines; i++) {
        int end = starts[i - 1] + each;
        if (end < (int)said->text.buffer->length) {
            // As many words as fit, from about there
            while (said->text.own_char(end) != ' ' && ++end < (int)said->text.buffer->length)
                ;
            WideText line;
            said->text.middle(&line, starts[i - 1], end - starts[i - 1]);
            part.release();
            part.copy(&line);
            line.destroy();
            SIZE taken = measure_text(part.buffer->text, 0, g_looks[2]->found_font(0), -1, 0);
            if (taken.cx >= place.right - place.left)
                for (end--; end > starts[i - 1] && said->text.own_char(end) != ' '; end--)
                    ;
            starts[i] = end + 1;
            if (i == lines && lines < LINES && (int)said->text.buffer->length != end + 1)
                lines++;
        } else {
            starts[i] = said->text.buffer->length;
            if (i < lines)
                lines = i;
        }
    }
    int bottom = place.bottom;
    place.top += (int)((bottom - place.top) * g_subtitles.at(index).text_height);
    if (size.cy * lines + place.top > bottom)
        place.top = bottom - size.cy * lines;
    place.bottom = size.cy + place.top;
    for (i = 0; i < lines; i++) {
        Window *line = window->control(VIDEO_LINES + i);
        if (!line)
            new_label()->make_byte_text(g_empty_text, 0x90000001, &place, window, VIDEO_LINES + i,
                                        g_looks[51]);
        else
            line->move_by(place.left - line->screen_place.left, place.top - line->screen_place.top);
        WideText words;
        said->text.middle(&words, starts[i], starts[i + 1] - starts[i]);
        part.release();
        part.copy(&words);
        words.destroy();
        window->set_wide_text(VIDEO_LINES + i, &part);
        place.top = place.bottom;
        place.bottom += size.cy;
    }
    for (; i < LINES; i++)
        close_line(window, VIDEO_LINES + i);
    part.release();
}

// Where in the film it is, as a number over it
extern "C" void __stdcall FUN_0067bc80(Dialog *window, float at)
{
    WideText text;
    text.init();
    if (!window->control(VIDEO_TIME)) {
        RECT place = window->control(VIDEO_MOVIE)->screen_place;
        TextControl *label = new_label();
        SIZE size = measure_byte_text("WWW", 0, g_looks[2]->found_font_freed(0), -1, 0);
        place.bottom = size.cy + place.top;
        place.left += (place.right - place.left) / 2;
        label->make_byte_text(g_empty_text, 0x90000002, &place, window, VIDEO_TIME, g_looks[51]);
    }
    format_wide(&text, L"%f", (double)at);
    window->set_wide_text(VIDEO_TIME, &text);
    text.release();
}

// --- the page ------------------------------------------------------------------------------

// The film that's chosen in the list shown, from where the slider is: 0 if
// there's none, or it can't be
extern "C" int __stdcall show_chosen_film(Dialog *window)
{
    if (g_shown_film >= 0)
        movie_of(window).close();
    ComboBox *box = (ComboBox *)window->control(VIDEO_LIST);
    int film = box->list->selection();
    ByteText name;
    name.init();
    if (film >= 0 && film < g_film_list_names.count) {
        name.ref(&g_film_list_names.elements[film]);
        MoviePlayer &movie = movie_of(window);
        ByteText file, path;
        find_file_path(&path, resource_name(&file, 0x1701, g_empty_text, name.buffer->text)
                                ->buffer->text);
        int opened = movie.open(path.buffer->text);
        path.destroy();
        file.destroy();
        if (opened) {
            g_next_subtitle = 0;
            if (g_shown_film != film && !load_film_subtitles(&name))
                g_next_subtitle = -1;
            g_shown_film = film;
            int at = ((Slider *)window->control(VIDEO_PLACE))->slider_value;
            movie_of(window).set_place(at * 0.01f);
            movie_of(window).set_running(1);
            g_talk_options |= RUNNING;
            name.destroy();
            return 1;
        }
    }
    g_shown_film = -1;
    name.destroy();
    return 0;
}

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline void list_films(const ByteTextArrayInUse *films, WideText &title, ByteText &key,
                                     ComboBox *box)
{
    for (int i = 0; i < films->count; i++) {
        {
            ByteText name;
            name.buffer = films->elements[i].buffer;
            name.buffer->references++;
            format_bytes(&key, "translate%s", name.buffer->text);
            name.release();
        }
        look_up_text(&title, key.buffer->text);
        box->list->add_last(title.buffer->text);
    }
}

// Its controls made, with the films' names; or without any the film about the
// player's race: 0 if there isn't one either
extern "C" int __stdcall fill_films_page(Dialog *window, const ByteTextArrayInUse *films)
{
    RECT place = {0, 0, 0, 0};
    WideText title;
    title.init();
    ByteText key;
    key.init();
    int alone = !films;
    if (g_shown_film >= 0)
        alone = 1;
    if (!films)
        g_talk_options |= MISSING;
    else
        g_talk_options &= ~MISSING;
    if (alone)
        g_talk_options |= AT_ONCE;
    else
        g_talk_options &= ~AT_ONCE;

    RECT whole = window->shown_place_called();
    int left = whole.left, top = whole.top;
    int side;
    {
        RECT piece = g_looks[0]->freed_piece(0, 3);
        side = (piece.right - piece.left) / 2;
    }
    left += side;
    {
        RECT piece = g_looks[0]->freed_piece(0, 1);
        top += piece.bottom - piece.top;
    }
    float larger = g_talk_options & (LARGE | MISSING) ? 1.5f : 1.0f;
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
    MovieControl *movie = (MovieControl *)allocate_cleared(sizeof *movie);
    movie = movie ? movie->construct() : 0;
    movie->make_movie(g_empty_text, 0x90000000, 0, &place, window, VIDEO_MOVIE);

    int button = g_looks[41]->width;
    place.right = button + place.left;
    if (!alone)
        place.top = place.bottom + 5;
    place.bottom = button + place.top;
    if (!alone)
        new_button()->make_button(g_empty_text, 0x90000000, &place, window, VIDEO_PLAY,
                                  g_looks[53]);
    int step = button + button / 2;
    place.left += step;
    place.right += step;
    if (!alone)
        new_button()->make_button(g_empty_text, 0x90000000, &place, window, VIDEO_STOP,
                                  g_looks[38]);
    place.left += step;
    place.right = inside + left + width;
    Slider *slider = (Slider *)allocate_cleared(sizeof *slider);
    slider = slider ? slider->construct() : 0;
    slider->make_slider(alone ? 0x80000008 : 0x90000008, &place, window, VIDEO_PLACE, 0);
    slider->set_range(0, 100, 0);
    slider->set_value(0);

    WideText close;
    close.init();
    look_up_text(&close, "translateCloseVideo");
    SIZE size = measure_text(close.buffer->text, 0, g_looks[2]->found_font_first(0), -1, 0);
    place.top = place.bottom + 5;
    place.bottom = whole.bottom + size.cx * 2;
    place.right = width - (size.cx * 2 + 10) + start;
    place.left = start;
    ComboBox *box = (ComboBox *)allocate_cleared(sizeof *box);
    box = box ? box->construct() : 0;
    box->make_combo_box(alone ? 0x80000003 : 0x90000003, &place, window, VIDEO_LIST, 0);
    if (films) {
        list_films(films, title, key, box);
        box->select_line(g_shown_film >= 0 ? g_shown_film : 0);
    } else {
        const char *name;
        switch (g_panels_shown.bits >> 13 & 7) {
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
        ByteText path;
        find_film(&path, name);
        int found = 0;
        if (path.buffer && path.buffer->length) {
            _finddata_t data;
            long search = _findfirst(path.buffer->text, &data);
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
        clear_names(g_film_list_names);
        {
            ByteText added;
            added.make(name);
            add_name(g_film_list_names, added);
            added.release();
        }
        format_bytes(&key, "translate%s", name);
        look_up_text(&title, key.buffer->text);
        {
            ByteText bytes;
            bytes.make(name);
            WideText wide;
            bytes.to_wide(&wide);
            WideText shown;             // passed by its value in the original
            shown.copy(&wide);
            box->list->add_last(shown.buffer->text);
            shown.release();
            wide.destroy();
            bytes.destroy();
        }
        box->select_line(0);
        path.destroy();
    }
    place.left = place.right + 5;
    place.right = place.left + size.cx * 2;
    place.bottom = size.cy + place.top;
    if (!alone)
        new_button()->make_by_text(close.buffer->text, 0x90000000, &place, window, VIDEO_CLOSE, 0);
    g_shown_film = -1;
    close.destroy();
    key.destroy();
    title.destroy();
    return 1;
}

// The page closed: over the menu or the game
static __forceinline void close_page(Dialog *window, DWORD bits)
{
    if (g_talk_options & MISSING) {
        g_talk_options &= ~(MISSING | bits);
        window->close(0);
    } else {
        g_talk_options &= ~bits;
        window->close(-1);
    }
}

// The slider's place taken: the film goes on from there, and its texts from
// the last one before it
static __forceinline void go_to(Dialog *window, unsigned place)
{
    int before = g_next_subtitle;
    float at = place * 0.01f;
    movie_of(window).set_place(at);
    int count = g_subtitles.count;
    if (!count || before < 0)
        return;
    int text = before;
    if (text >= count)
        text = count - 1;
    if (at > g_subtitles.at(text).shown_time) {
        while (text + 1 < g_subtitles.count && at > g_subtitles.at(text + 1).shown_time)
            text++;
    } else {
        // (This way round a NaN ends it, as in the original: 8168's own `at <` doesn't)
        while (g_subtitles.at(text).shown_time > at) {
            if (--text < 0) {
                text = 0;
                g_next_subtitle = 0;
                show_subtitle(window, -1);
                break;
            }
        }
    }
    if (text != g_next_subtitle) {
        g_next_subtitle = text + 1;
        if (g_next_subtitle >= g_subtitles.count - 1)
            g_next_subtitle = g_subtitles.count - 1;
        if (g_talk_options & WITH_TEXT)
            show_subtitle(window, text);
    }
}

// The film is over: the next that waits is shown, or the page is closed if
// it was only for this one
static __forceinline void end_film(Dialog *window)
{
    Slider *slider;
    movie_of(window).close();
    slider = (Slider *)window->control(VIDEO_PLACE);
    slider->set_value(0);
    if (g_shown_film >= 0)
        g_talk_options &= ~RUNNING;
    g_next_subtitle = -1;
    show_subtitle(window, -1);
    if (g_shown_film < 0)
        return;
    if (g_films_after.count) {
        ComboBox *box = (ComboBox *)window->control(VIDEO_LIST);
        if (box->list->texts.count == 1)
            box->list->remove_line(g_shown_film);
        ByteText key;
        key.init();
        WideText title;
        title.init();
        format_bytes(&key, "translate%s", g_films_after.elements[0].buffer->text);
        look_up_text(&title, key.buffer->text);
        box->list->add_last(title.buffer->text);
        g_shown_film = box->list->texts.count - 1;
        box->select_line(g_shown_film);
        int left = g_films_after.count - 1;
        destruct_strings(g_films_after.elements, 1);
        for (int i = 0; i < left; i++)
            g_films_after.elements[i].buffer = g_films_after.elements[i + 1].buffer;
        g_films_after.count--;
        g_shown_film = -1;
        show_chosen_film(window);
        title.destroy();
        key.destroy();
    } else if (g_talk_options & AT_ONCE) {
        g_shown_film = -1;
        close_page(window, AT_ONCE);
    }
}

extern "C" int __stdcall video_page_message(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case WM_TIMER:
        if (g_shown_film >= 0 && g_talk_options & RUNNING) {
            float at = movie_of(window).get_place();
            if (g_next_subtitle >= 0 && g_next_subtitle < g_subtitles.count
                && at >= g_subtitles.at(g_next_subtitle).shown_time) {
                if (g_talk_options & WITH_TEXT)
                    show_subtitle(window, g_next_subtitle);
                g_next_subtitle++;
            }
            int place = (int)(at * 100.0f);
            ((Slider *)window->control(VIDEO_PLACE))->set_value(place);
            if (g_talk_options & WITH_TIME)
                FUN_0067bc80(window, at);
        }
        break;
    case WM_HSCROLL:
        if (id == VIDEO_PLACE && g_shown_film >= 0 && g_talk_options & RUNNING)
            go_to(window, param);
        break;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
        if (g_talk_options & AT_ONCE && g_game_state == GAME_NONE)
            video_page_message(window, WM_KEYDOWN, 0, VK_ESCAPE);
        break;
    case WM_CREATE:
        if (!fill_films_page(window, WORD_ADDRESS(const ByteTextArrayInUse *, param))) {
            if (g_game_state == GAME_NONE)
                show_menu_page(0);
            return 0;
        }
        g_talk_options |= OPEN;
        if (g_has_music) {
            g_talk_options |= MUSIC_OFF;
            play_music_command(0);
        }
        if (!is_paused()) {
            g_talk_options |= PAUSED;
            pause_game(!is_paused());
        }
        break;
    case WM_DESTROY: {
        DWORD bits = g_talk_options;
        g_talk_options = bits & ~OPEN;
        if (bits & MUSIC_OFF) {
            play_music_command(1);
            g_talk_options &= ~MUSIC_OFF;
        }
        if (g_talk_options & PAUSED) {
            pause_game(!is_paused());
            g_talk_options &= ~PAUSED;
        }
        if (g_window_behind_film) {
            if (g_window_behind_film->is_window_open())
                g_window_behind_film->close(-1);
            if (g_window_behind_film)
                g_window_behind_film->give_up();
        }
        g_window_behind_film = 0;
        if (g_game_state == GAME_NONE && g_page_after_film != -1) {
            show_menu_page(g_page_after_film);
            g_page_after_film = -1;
        }
        break;
    }
    case 0x13:
        end_film(window);
        break;
    case WM_ERASEBKGND:
        if (g_talk_options & AT_ONCE && !show_chosen_film(window)) {
            g_shown_film = -1;
            if (g_game_state == GAME_NONE)
                window->close(0);
            else
                window->close(-1);
        }
        break;
    case 0:
    case WM_KEYDOWN:
        if (id == VIDEO_STOP) {
            if (g_shown_film >= 0) {
                movie_of(window).close();
                g_shown_film = -1;
                g_next_subtitle = -1;
            }
        } else if (id == VIDEO_PLAY) {
            show_chosen_film(window);
        } else if (id == VIDEO_CLOSE || id == 0 && (BYTE)param == VK_ESCAPE) {
            if (!(window->dialog_flags & 0xff000000) && ~window->dialog_flags & 0x4000) {
                if (g_shown_film >= 0) {
                    movie_of(window).close();
                    g_shown_film = -1;
                }
                close_page(window, RUNNING);
            }
        }
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}
