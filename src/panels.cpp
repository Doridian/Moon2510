// The main menu's pages, the bar of the game's screen with its buttons, and
// what they do (src/views.h).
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
#include "gamestate.h"
#include "windowmessages.h"
#include "commandnumbers.h"
#ifdef PORT
#include "../port/runtime/samegame.h"
#endif

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_greatest_frame_rate;   // ticks a second
extern "C" ScreenState g_panels_shown;
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int g_view_layout;           // how the views share it: 4 and up for the main menu
extern "C" int g_look_count;            // how many looks there are
extern "C" Dialog *g_main_menu_window;      // the main menu's page, held, or 0
extern "C" Dialog *g_main_menu_dialog;      // the dialog on it, held, or 0
static Dialog *const g_null_object_interface = 0;  // the null one
extern "C" int g_menu_music_ticks;      // the ticks until the menu's music starts, or 0
extern "C" int g_controls_have_tips;    // whether the controls have tips
extern "C" Dialog *g_second_view_line;      // the window the bar goes above
extern "C" HINSTANCE g_instance;        // the texts' module, and the dialogs'
extern "C" HINSTANCE g_program_instance;

// A text of the language table by its key, into out: 0 if there is none
extern "C" int __stdcall look_up_text_or_empty(WideText *out, const char *key);

// A file of a kind (0x1607: the menu's images) by its name or its number:
// its GUID's first half, 0 for none, and its path
extern "C" __int64 __cdecl find_file_stamp(int kind, const char *directory, const char *name);

extern "C" int __stdcall close_screen_windows(int keep);
extern "C" void __stdcall give_keys_to(Dialog *window, int mouse);      // the window with the keys
extern "C" void __stdcall put_window_above(Dialog *window, Dialog *above);
extern "C" void __stdcall play_race_music(int race);  // the music of a race, 1 to 3, or 0 for the
                                                    // menu's
extern "C" Dialog *__stdcall open_statistics(int paused);   // the page after a mission made
extern "C" Dialog *__stdcall open_files_dialog(int load, int page, BackgroundWindow *background);
extern "C" Dialog *__stdcall open_films_page(int page, BackgroundWindow *background);
extern "C" Dialog *__stdcall open_credits(BackgroundWindow *background);
extern "C" int __stdcall show_menu_page(int page);
extern "C" int __stdcall menu_page_procedure(Dialog *window, unsigned message, int id, int param);
// The keys of a place in the list of commands, as a text
extern "C" void __stdcall format_command_keys(int place, int key, int shift, WideText *out, int named);
extern "C" void show_level_name();      // the level's name on the bar

extern "C" int g_game_state;            // the game's state: 0 to 2 a game's, 3 the editor's
extern "C" int g_menu_question_answer;  // what the main menu's question was closed with: 6 for
extern "C" int g_message_answer;        // yes, -1 for nothing; and the game's
extern "C" ByteTextArrayBase g_film_names; // the video pages' items: they need one

// What the main menu's buttons choose besides its pages
enum {
    MENU_CAMPAIGNS = 0x101,             // a list of campaigns, up to MENU_CAMPAIGNS_LAST
    MENU_CAMPAIGNS_LAST = 0x106,
    MENU_EDITOR = 0x107,                // the map editor
    MENU_ASK_AND_QUIT = 0x10a,          // out, after a question
    MENU_QUIT = 0x10b,                  // and without one
    VERSION_ID = 0x123,                 // the text with the game's version
};

// The buttons of the game's bar and between the views
enum {
    BAR_MAP = 0x2100,                   // the map shown or not
    BAR_PANEL = 0x2101,                 // and the panel
    BAR_OTHER_VIEWS = 0x2102,           // the second and the third view
    BAR_NEXT_LEVEL = 0x2103,            // the view goes to the next level
    BAR_TUNNELS = 0x2105,               // the tunnels or the surface
    BAR_RESEARCH = 0x2106,              // COMMAND_RESEARCH given
    BAR_CONSTRUCTION = 0x2107,          // and COMMAND_CONSTRUCTION
    BAR_SWAP_1_2 = 0x2108,              // two views in each other's place
    BAR_SWAP_0_1 = 0x2109,
    BAR_SWAP_0_2 = 0x210a,
};

// The procedures of the main menu's pages
extern "C" int __stdcall choose_player_message(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall skirmish_setup_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_4_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_5_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall network_setup_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_10_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_11_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_12_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall video_page_message(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_14_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall menu_page_15_procedure(Dialog *window, unsigned message, int id, int param);
// The usual procedure, and what the game's does before it: whether it was for that
extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall panel_message(Dialog *window, unsigned message, int id, int param);

// The campaigns of a directory, by the names in their files: three lists
extern "C" void __stdcall list_campaign_scripts(const char *directory, const char *name,
                                                ByteTextArrayBase *names, WideTextList *titles,
                                                WideTextList *descriptions);
extern "C" int __stdcall start_campaign_by_name(const char *file);  // a campaign started
extern "C" int __stdcall version_text(ByteText *out);       // the version, as text
extern "C" void __stdcall warn_of_missing_files();  // told once that files are missing (src/missingfiles.cpp)
extern "C" Dialog *__stdcall open_campaigns_dialog(ByteTextArrayBase *files, WideTextList *titles,
                                                   WideTextList *descriptions, int campaigns,
                                                   BackgroundWindow *background);  // their page
extern "C" int start_editor();          // the editor started

extern "C" void __stdcall take_other_lines(WideTextArray *out);   // the lines come from others
extern "C" int __stdcall show_message(const WCHAR *text);        // a line shown
extern "C" void close_mission_window_state();
extern "C" void __stdcall send_game_line(int result);
extern "C" void __stdcall take_mission_records(int lost, int number);  // the mission ended
extern "C" void __stdcall set_game_state(int state);            // the game's state set
extern "C" void open_options_window();
extern "C" void __stdcall open_briefing(int text);
extern "C" void __stdcall show_map(int shown);      // the map, shown or not
extern "C" void __stdcall show_selection_panel(int shown);  // the panel
extern "C" void __stdcall show_other_views(int shown);  // the second and the third view
extern "C" int __stdcall open_level_bits();         // the levels there are, a bit each
extern "C" int commands_are_blocked();
extern "C" void __stdcall swap_views(int one, int other);

// A page of the menu's background, the image of its number, made
static __forceinline BackgroundWindow *new_background()
{
    BackgroundWindow *background = 0;
    void *room = allocate_cleared(sizeof *background);
    if (room)
        background = ((BackgroundWindow *)room)->construct_called();
    return background;
}

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline TextControl *new_label()
{
    TextControl *label = (TextControl *)allocate_cleared(sizeof *label);
    return label ? label->construct() : 0;
}

static __forceinline ControlTip *new_tip()
{
    ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
    return tip ? tip->construct() : 0;
}

// The music of a page's race
static __forceinline void play_page_music(int page)
{
    int race = page & 0xe0;
    if (race) {
        play_race_music(race >= 0x20 && race <= 0x60 ? page >> 5 & 7 : 0);
        g_menu_music_ticks = 0;
    } else {
        g_menu_music_ticks = g_greatest_frame_rate * 4;
    }
}

// The image of a page there
static __forceinline void show_image(ImageControl *image, const RECT *rect, int number)
{
    ByteText path;
    image->make_image_by_byte_name(resource_name(&path, 0x1607, g_empty_text, (const char *)(size_t)number),
                                   0x90000032, SHOWN_PART(0xd8f3, rect), rect, g_main_menu_window, 0xffff);
    path.release();
}

static __forceinline int has_image(int number)
{
    return find_file_stamp(0x1607, g_empty_text, (const char *)(size_t)number) != 0;
}

// A text of the program's resources, made a string
static __forceinline void load_text(ByteText &out, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(g_instance, id, text, 255);
    out.make(text, length);
}

static __forceinline int has_dialog(const char *name)
{
    HRSRC found = FindResourceA(g_program_instance, name, RT_DIALOG);
    return found && LoadResource(g_program_instance, found);
}

// The slide show's texts measured
STATIC_TEXT(g_menu_page_name_text, destruct_menu_page_name_text)
extern "C" BYTE g_show_menu_page_statics;

// A slide's texts: each a place, a look's number or a star, and the text on the lines
// below
static __forceinline void add_slide_texts(int page)
{
    RECT rect;
    int number = 1;
    ByteText key;
    key.init();
    WideText text;
    text.init();
    for (;;) {
        format_bytes(&key, "translateSlideShow_%X_%X", page, number);
        if (!look_up_text_or_empty(&text, key.buffer->text))
            break;
        WCHAR *rest = wcschr(text.buffer->text, '\n');
        if (!rest)
            break;
        int x, y;
#ifdef PORT                                 // no longer than there's room for, and of chars, as the port's swscanf reads it
        char look_text[16];
        if (swscanf(text.buffer->text, L"%d,%d,%15s\n", &x, &y, look_text) != 3)
            break;
        int look;
        if (look_text[0] == '*' || sscanf(look_text, "%d", &look) != 1 || look < 0
#else
        WCHAR look_text[16];     // the game's bug: a longer one goes past it
        if (swscanf(text.buffer->text, L"%d,%d,%s\n", &x, &y, look_text) != 3)
            break;
        int look;
        if (look_text[0] == '*' || swscanf(look_text, L"%d", &look) != 1 || look < 0
#endif
            || look >= g_look_count || !g_looks[look])
            look = 2;
        WideText shown;
        shown.make(rest + 1);
        text.ref(&shown);
        shown.release();
        SIZE size = measure_text(text.buffer->text, 0,
                                 g_looks[look]->found_font_freed(0), -1, 0);
        TextControl *label = new_label();
        rect.left = (int)(x * g_screen_scale);
        rect.top = (int)(y * g_dialog_unit_scale);
        rect.right = size.cx + rect.left;
        rect.bottom = size.cy + rect.top;
        label->make_text(text.buffer->text, 0x90800000, &rect, g_main_menu_window, 0,
                         g_looks[look]);
        number++;
    }
    g_main_menu_window->set_procedure(menu_page_procedure, 0, 1, 0);
    text.release();
    text.buffer = 0;
    key.release();
}

// A page of its own making over the picture (menu_page_4_procedure's)
static __forceinline void show_empty_page()
{
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof *dialog);
    dialog = dialog ? dialog->construct() : 0;
    RECT whole;
    whole.left = 0;
    whole.top = 0;
    whole.right = g_screen_width;
    whole.bottom = g_screen_height;
    dialog->make_dialog(0x10000001, &whole, 0);
    g_main_menu_window->set_procedure(menu_page_procedure, 0, 1, 0);
    assign_window(g_main_menu_dialog, dialog);
    g_main_menu_dialog->set_procedure(menu_page_procedure, 0, 1, 0);
    dialog->give_up();
}

// The page's picture, or the one of all races, or the first page's
static __forceinline void show_page_image(int page, RECT &rect, ImageControl *image)
{
    if (has_image(page))
        show_image(image, &rect, page);
    else if (has_image(page & ~0xe0))
        show_image(image, &rect, page & ~0xe0);
    else
        show_image(image, &rect, 0);
}

// The missions there are to play
static __forceinline void show_missions_page(int page, RECT &rect)
{
    play_page_music(page);
    BackgroundWindow *background = new_background();
    background->make_background(&rect, page, page - 1, 0);
    take_called(g_main_menu_window, open_files_dialog(1, page - 1, background));
    if (background)
        background->release_reference();
}

// The films
static __forceinline void show_films_page(int page, RECT &rect)
{
    BackgroundWindow *background = new_background();
    background->make_background(&rect, page, page - 2, 0);
    take_called(g_main_menu_window, open_films_page(page - 2, background));
    if (background)
        background->release_reference();
}

// Who made the game; the first page again if there's nothing to show of it
static __forceinline void show_credits_page(RECT &rect)
{
    BackgroundWindow *background = new_background();
    background->make_background(&rect, 0x99, 0, 0);
    take_called(g_main_menu_window, open_credits(background));
    if (!g_main_menu_window) {
        background->close(-1);
        BackgroundWindow *none = 0;
        if (background)
            background->release_reference();
        background = none;
        show_menu_page(0);
    }
    if (background)
        background->release_reference();
}

// The page's dialog from the resources over its picture, its own or the one of all
// races. Some have none
static __forceinline void show_resource_page(int page, ByteText &name)
{
    ByteText format;
    load_text(format, 0x1601);
    format_bytes(&name, format.buffer->text, page);
    format.release();
    if (!has_dialog(name.buffer->text)) {
        ByteText format;
        load_text(format, 0x1601);
        format_bytes(&name, format.buffer->text, page & ~0xe0);
        format.release();
    }
    if (has_dialog(name.buffer->text)) {
        Dialog *dialog = (Dialog *)allocate_cleared(sizeof *dialog);
        dialog = dialog ? dialog->construct_from_resource(name.buffer->text, 0) : 0;
        if (dialog->style & 0x200) {
            g_main_menu_window->take_children(dialog);
            g_main_menu_window->set_procedure(menu_page_procedure, 0, 1, 0);
        } else {
            g_main_menu_window->set_procedure(menu_page_procedure, 0, 1, 0);
            assign_window(g_main_menu_dialog, dialog);
            g_main_menu_dialog->set_procedure(menu_page_procedure, 0, 1, 0);
        }
        dialog->give_up();
    } else {
        g_main_menu_window->set_procedure(menu_page_procedure, 0, 1, 0);
    }
}

// A slide's button to another
static __forceinline void put_slide_button(Button *button, const char *key, int page,
                                           const RECT &rect)
{
    WideText text;
    text.buffer = 0;
    look_up_text(&text, key);
    button->make_by_text(text.buffer->text, 0x90000000, &rect, g_main_menu_window, page, 0);
    text.release();
}

// A slide: at the bottom the button that ends the game, the ones to the slides before
// and after it, where there are any; its texts
static __forceinline void show_slide(int page, RECT &rect)
{
    int gap = (int)(g_screen_scale * 7.0f);
    SIZE size;
    START_STATIC(g_menu_page_name_text, g_show_menu_page_statics, 1, destruct_menu_page_name_text)
    look_up_text(&g_menu_page_name_text, "translateSlideShowPrev");
    size = measure_text(g_menu_page_name_text.buffer->text, 0, g_looks[3]->found_font(0), -1,
                        0);
    int back = size.cx * 2;
    look_up_text(&g_menu_page_name_text, "translateSlideShowNext");
    size = measure_text(g_menu_page_name_text.buffer->text, 0, g_looks[3]->found_font(0), -1,
                        0);
    look_up_text(&g_menu_page_name_text, "translateSlideShowExit");
    SIZE last = measure_text(g_menu_page_name_text.buffer->text, 0,
                             g_looks[3]->found_font(0), -1, 0);
    int out = last.cx + size.cx * 2;
    int previous = has_image(page - 1);
    int next = has_image(page + 1);
    if (page == 0xe0)
        previous = 0;
    else if (page == 0xfe)
        next = 0;
    rect.bottom -= last.cy;
    rect.top = rect.bottom - last.cy;
    Button *button = new_button();
    rect.left = gap;
    rect.right = gap + out;
    button->make_by_text(g_menu_page_name_text.buffer->text, 0x90000000, &rect, g_main_menu_window,
                         MENU_QUIT, 0);
    if (previous) {
        Button *button = new_button();
        rect.left = out + gap * 2;
        rect.right = back + rect.left;
        put_slide_button(button, "translateSlideShowPrev", page - 1, rect);
    }
    if (next) {
        Button *button = new_button();
        rect.left = gap + (out + gap * 2) + back;
        rect.right = rect.left + size.cx * 2;
        put_slide_button(button, "translateSlideShowNext", page + 1, rect);
    }
    add_slide_texts(page);
}

// A page of the main menu shown: its low five bits are which one, the three
// above its race's, from 1, with some pages' own beyond (0x84, 0x99, 0xa4).
// 0xe0 to 0xfe are the slides, an image each with texts on it. -1: the page
// after a mission; -2: the current one again
extern "C" int __stdcall show_menu_page(int page)
{
    ByteText name;
    name.init();
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = g_screen_width;
    rect.bottom = g_screen_height;
    close_screen_windows(2);
    if (page == -2) {
        if (g_panels_shown.bits & 0x200000) {
            PostQuitMessage(0);
            name.release();
            return 1;
        }
        page = g_panels_shown.bits >> 8 & 0xff;
    }
    if (page == -1) {
        take_called(g_main_menu_window, open_statistics(0));
        give_keys_to(0, 0);
        g_panels_shown.bits &= ~0x100000;
        name.release();
        return 1;
    }
    if (page == 0x84 && g_turn_flags & 0x400000) {
        PostQuitMessage(0);
        name.release();
        return 1;
    }
    g_panels_shown.bits = (g_panels_shown.bits & 0xffff00ff) | page << 8;
    if (page == 0x23 || page == 0x43 || page == 0x63 || page == 0xa4) {
        show_missions_page(page, rect);
    } else if (page == 0x24 || page == 0x44 || page == 0x64) {
        show_films_page(page, rect);
    } else if (page == 0x99) {
        show_credits_page(rect);
    } else {
        Dialog *made = (Dialog *)allocate_cleared(sizeof *made);
        made = made ? made->construct_made(0x10400001, &rect, g_looks[2]) : 0;
        take_called(g_main_menu_window, made);
        ImageControl *image = (ImageControl *)allocate_cleared(sizeof *image);
        image = image ? image->construct() : 0;
        show_page_image(page, rect, image);
        if ((page & ~0xe0) == 12) {
            play_page_music(page);
            show_empty_page();
        } else if (page < 0xe0) {
            play_page_music(page);
            show_resource_page(page, name);
        } else {
            show_slide(page, rect);
        }
    }
    give_keys_to(*(g_main_menu_dialog ? &g_main_menu_dialog : &g_main_menu_window), 0);
    name.release();
    return 1;
}

// A button of the bar's with its tip: its text, and its command's keys on a
// line of their own
static __forceinline Button *new_bar_button(const RECT *place, unsigned style, int id, Look *look)
{
    Button *button = new_button();
    button->make_button(g_empty_text, style, place, g_top_bar, id, look);
    return button;
}

static __forceinline void add_bar_tip(WideText &text, const char *key, int command, Control *button)
{
    look_up_text(&text, key);
    int place = g_command_places[command];
    if (place != -1 && g_command_keys[place].command_number && g_command_keys[place].key) {
        WideText keys;
        keys.init();
        format_command_keys(place, g_command_keys[place].key, g_command_keys[place].held_key, &keys, 1);
        text.append(L"\n");
        text.append(keys.buffer->text);
        keys.release();
    }
    new_tip()->make_for_control(text.buffer->text, button, 1, 0, 0);
}

// The next button's place, at the side that has room, and what's free then
static __forceinline void take_side(RECT &part, RECT &free, int right, Look *look, int gap)
{
    if (!right) {
        part.left = free.left;
        part.right = part.left + look->width;
        free.left = part.right + gap;
    } else {
        part.right = free.right;
        part.left = part.right - look->width;
        free.right = part.left - gap;
    }
}

// The bar made, across the top of the screen or the bottom (g_panels_shown's
// bit 3): the buttons of the map, the panel, the next level, the tunnels, the
// view, the research and the constructor, from its left, the level's name
// among them; the energy and the money from its right; the menu between. The
// map's and the panel's go to the right when the panel is there
extern "C" int make_top_bar()
{
    RECT part = { 0, 0, 0, 0 };
    RECT free = { 0, 0, g_screen_width, g_screen_height };
    WideText text;
    text.init();
    int right = 0;
    Look *look = g_looks[23];
    if (!(g_panels_shown.bits & 8))
        free.bottom = look->height;
    else
        free.top = g_screen_height - look->height;
    Dialog *made = (Dialog *)allocate_cleared(sizeof *made);
    made = made ? made->construct_made(0x10400001, &free, look) : 0;
    take_called(g_top_bar, made);
    g_top_bar->set_procedure(menu_page_procedure, 0, 0, 0);
    part = g_top_bar->inner_place();
    free = part;
    int gap = (free.bottom - free.top) / 2;
    free.left += gap;
    free.right -= gap;

    look = g_looks[27];
    if (((g_panels_shown.bits & 3) == 0 || (g_panels_shown.bits & 3) == 1) && g_panels_shown.bits & 4
        || (g_panels_shown.bits & 3) == 3) {
        right = 1;
        part.right = free.right;
        part.left = part.right - look->width;
        free.right = part.left - gap;
    } else {
        part.left = free.left;
        part.right = part.left + look->width;
        free.left = part.right + gap;
    }
    Button *button = new_bar_button(&part, 0x90000003, BAR_MAP, look);
    button->set_checked(g_panels_shown.bits & 0x40);
    if (g_controls_have_tips)
        add_bar_tip(text, "translateInterfaceBarMap", 214, button);

    look = g_looks[28];
    take_side(part, free, right, look, gap);
    button = new_bar_button(&part, 0x90000003, BAR_PANEL, look);
    button->set_checked(g_panels_shown.bits & 0x10);
    if (g_controls_have_tips)
        add_bar_tip(text, "translateInterfaceBarPanel", 215, button);

    int levels = 0;
    for (int i = 0; i < 4; i++)
        if (g_levels[i])
            levels++;
    if (levels > 1 || !g_levels[0]) {
        look = g_looks[25];
        part.left = free.left;
        part.right = part.left + look->width;
        free.left = part.right + gap;
        button = new_bar_button(&part, 0x90000000, BAR_NEXT_LEVEL, look);
        if (g_controls_have_tips)
            add_bar_tip(text, "translateInterfaceBarNextLand", 217, button);
    }

    look = g_looks[24];
    part.left = free.left;
    part.right = part.left + look->found_font_first(0)->glyphs['W'].glyph_width * 10;
    free.left = part.right + gap;
    new_label()->make_byte_text(g_empty_text, 0x90000201, &part, g_top_bar, 0x2104, look);
    show_level_name();

    look = g_looks[26];
    part.left = free.left;
    part.right = part.left + look->width;
    free.left = part.right + gap;
    button = new_bar_button(&part, 0x90000003, BAR_TUNNELS, look);
    if (g_controls_have_tips)
        add_bar_tip(text, "translateInterfaceBarTunnels", 216, button);

    look = g_looks[29];
    part.left = free.left;
    part.right = part.left + look->width;
    free.left = part.right + gap;
    button = new_bar_button(&part, 0x90000003, BAR_OTHER_VIEWS, look);
    button->set_checked(g_panels_shown.bits & 0x80);
    if (g_controls_have_tips)
        add_bar_tip(text, "translateInterfaceBarView", 222, button);

    if (g_view_layout == 0 || g_view_layout == 1 || g_view_layout == 2) {
        look = g_looks[57];
        part.left = free.left;
        part.right = part.left + look->width;
        free.left = part.right + gap;
        button = new_bar_button(&part, 0x90000000, BAR_RESEARCH, look);
        if (g_controls_have_tips)
            add_bar_tip(text, "translateInterfaceBarResearch", 153, button);

        look = g_looks[58];
        part.left = free.left;
        part.right = part.left + look->width;
        free.left = part.right + gap;
        button = new_bar_button(&part, 0x90000000, BAR_CONSTRUCTION, look);
        if (g_controls_have_tips)
            add_bar_tip(text, "translateInterfaceBarConstructor", 152, button);
    }

    part.right = free.right;
    if (g_view_layout == 0 || g_view_layout == 1 || g_view_layout == 2) {
        look = g_looks[24];
        part.left = part.right - look->found_font_freed(0)->glyphs['W'].glyph_width * 7;
        free.right = part.left - gap;
        TextControl *label = new_label();
        label->make_byte_text(g_empty_text, 0x90000201, &part, g_top_bar, 0x2111, look);
        if (g_controls_have_tips) {
            ControlTip *tip = new_tip();
            WideText text;
            text.buffer = 0;
            look_up_text(&text, "translateInterfaceBarEnergy");
            tip->make_for_control(text.buffer->text, label, 1, 0, 0);
            text.release();
            tip->control = g_top_bar;
        }
        part.right = free.right;
        part.left = part.right - look->found_font_let_go(0)->glyphs['W'].glyph_width * 7;
        free.right = part.left - gap;
        label = new_label();
        label->make_byte_text(g_empty_text, 0x90000201, &part, g_top_bar, 0x2110, look);
        if (g_controls_have_tips) {
            ControlTip *tip = new_tip();
            WideText text;
            text.buffer = 0;
            look_up_text(&text, "translateInterfaceBarMoney");
            tip->make_for_control(text.buffer->text, label, 1, 0, 0);
            text.release();
            tip->control = g_top_bar;
        }
        part.right = free.right;
    }
    MenuWindow *menu = g_interface->get_menu_window();
    if (menu) {
        menu->show_menu(&part, menu_page_procedure, (g_panels_shown.bits & 8 | 4) >> 2, 0);
        free.right = part.left - gap;
    }
    put_window_above(g_top_bar, g_second_view_line);
    text.release();
    return 1;
}

// A text of the program's resources split at its semicolons
static __forceinline void load_list(ByteTextArray &list, unsigned id, char *text)
{
    ByteText line;
    unsigned length = LoadStringA(g_instance, id, text, 255);
    line.make(text, length);
    const char *chars = line.buffer->text;
    list.set_size(0, -1, 1);
    list.insert_parts(0, chars, ';');
    line.release();
}

// The campaigns of one of the directories the resources name, as
// list_campaign_scripts gives them
struct Campaigns {
    __forceinline Campaigns(ByteTextArray &directories, unsigned number) : directories(directories)
    {
        char buffer[256];
        load_list(directories, 0x1807, buffer);
        own.construct_called();
        load_list(own, 0x1808, buffer);
        titles.construct();
        set_vftable(&titles, &WideTextArrayInUse::vftable);
        descriptions.construct();
        set_vftable(&descriptions, &WideTextArrayInUse::vftable);
        names.construct();
        find(number);
    }
    __forceinline void find(unsigned number)
    {
        list_campaign_scripts(directories.elements[number].buffer->text, own.elements[number].buffer->text,
                              &names, &titles, &descriptions);
    }
    __forceinline ~Campaigns()
    {
        descriptions.destruct();
        titles.destruct();
        names.destruct();
        own.destruct();
    }

    ByteTextArray &directories;
    ByteTextArray own;                  // what a directory's own begin with
    ByteTextArrayBase names;
    WideTextList titles;
    WideTextList descriptions;
};

// Whether a side has no campaign: neither of its two directories
static __forceinline int no_campaign(ByteTextArray &directories, unsigned first, unsigned second)
{
    Campaigns found(directories, first);
    if (found.names.count)
        return 0;
    found.find(second);
    return found.names.count <= 0;
}

// Whether there's no mission of one's own: the game's have a "!" in their names
static __forceinline int no_mission()
{
    int none = 1;
    ByteText pattern;
    pattern.init();
    ByteText file;
    file.init();
    int search;
    {
        ByteText made;
        pattern.ref(resource_name(&made, 0x1302, g_empty_text, "*"));
        search = g_index.find_first(pattern.buffer->text, &file);
        made.release();
    }
    if (search >= 0) {
        do {
            if (file.find('!', -1) < 0) {
                none = 0;
                break;
            }
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
    }
    file.release();
    pattern.release();
    return none;
}

static __forceinline void say_locked()
{
    WideText text;
    text.init();
    look_up_text(&text, "translateLockedOption");
    show_message_box(text.buffer->text, 0, 0, 0, g_looks[58], 0, 0);
    text.release();
}

static __forceinline int has_video(const char *name)
{
    return find_file_stamp(0x1701, g_empty_text, name) != 0;
}

// Bytes made a string of UTF-16
static __forceinline void convert(WideText &out, const char *text)
{
    ByteText bytes;
    WideText wide;
    bytes.make(text);
    out.ref(bytes.to_wide(&wide));
    wide.release();
    bytes.release();
}

// The version's label, at the bottom left of the main menu's first page
static __forceinline void show_version()
{
    ByteText version;
    version.init();
    if (version_text(&version) && !g_main_menu_window->control(VERSION_ID)) {
        WideText text;
        text.init();
        WideText type;
        type.init();
        if (!look_up_text_or_empty(&text, "translateVersionPrefix"))
            convert(text, "ver ");
        {
            WideText wide;
            text.append(version.to_wide(&wide)->buffer->text);
            wide.release();
        }
        if (look_up_text_or_empty(&type, "translateVersionTypeInternal"))
            text.append(type.buffer->text);
#ifdef PORT
        text.append(moon_version_shown(text.buffer->text));
#endif
        SIZE size = measure_text(text.buffer->text, 0, g_looks[2]->found_font_called(0),
                                 -1, 0);
        RECT rect;
        rect.left = 0;
        rect.top = g_screen_height - size.cy;
        rect.right = size.cx;
        rect.bottom = g_screen_height;
        new_label()->make_text(text.buffer->text, 0x9000000c, &rect, g_main_menu_window, VERSION_ID,
                               g_looks[2]);
        type.release();
        type.buffer = 0;
        text.release();
    }
    version.release();
}

// The record of the current view's camera
static __forceinline CameraRecord &view_camera(View *view)
{
    return g_camera_records.elements[view->cameras[view->camera_index]->record_index];
}

// Leaving the procedure below: its strings and its array let go of
#define LEAVE()                                                                                    \
    other.release();                                                                               \
    text.release();                                                                                \
    text.buffer = 0;                                                                               \
    lines.destruct_called()
#define LEAVE_INLINE()                                                                             \
    other.release();                                                                               \
    text.release();                                                                                \
    text.buffer = 0;                                                                               \
    lines.destruct()
// A page's own procedure: when it returns 0, that's all
#define PAGE_PROCEDURE(number, procedure)                                                          \
    if (kind == number && window == g_main_menu_dialog && !procedure(window, message, id, param)) { \
        LEAVE();                                                                                   \
        return 0;                                                                                  \
    }

// The main menu left for what was chosen; out of the game after a question
static __forceinline void close_menu(Dialog *window, int id)
{
    if (id == MENU_ASK_AND_QUIT || id == MENU_QUIT) {
        if (g_menu_question_answer == -1 && id != MENU_QUIT) {
            WideText question;
            question.init();
            look_up_text(&question, "translateExitQuestion");
            show_message_box(question.buffer->text, 4, 0, &g_menu_question_answer, g_looks[58],
                             0, 0);
            question.release();
        } else {
            window->close(id);
        }
    } else if ((unsigned)id <= 0x1ff) {
        window->close(id);
    }
}

// Whether what the main menu's choice needs isn't there: a video, the films, or
// missions to play, which is said
static __forceinline int is_refused(int id, ByteTextArray &lines)
{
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
            return 1;
        }
        if (!has_video(name))
            return 1;
    } else if (id == 0x99) {
        if (!has_video("credits"))
            return 1;
    } else if (id == 0x24 || id == 0x44 || id == 0x64) {
        if (!g_film_names.count)
            return 1;
    }
    if (id == 0x21 || id == 0x41 || id == 0x61 || id == 0xa1) {
        int locked;
        if (id == 0xa1)
            locked = no_mission();
        else
            locked = no_campaign(lines, (id >> 5) - 1, (id >> 5) + 2);
        if (locked) {
            say_locked();
            return 1;
        }
    } else if (id >= MENU_CAMPAIGNS && id <= MENU_CAMPAIGNS_LAST) {
        Campaigns found(lines, id - MENU_CAMPAIGNS);
        if (!found.names.count) {
            say_locked();
            return 1;
        }
    }
    return 0;
}

// The campaigns of a list found: with one it begins, with more they're shown to choose
// from, with none it's the first page again
static __forceinline void open_campaigns(ByteTextArray &lines, int param)
{
    char buffer[256];
    load_list(lines, 0x1807, buffer);
    ByteTextArray names;
    names.construct_called();
    load_list(names, 0x1808, buffer);
    ByteTextArrayBase a;
    WideTextList b, c;
    a.construct();
    b.construct();
    set_vftable(&b, &WideTextArrayInUse::vftable);
    c.construct();
    set_vftable(&c, &WideTextArrayInUse::vftable);
    list_campaign_scripts(lines.elements[param - MENU_CAMPAIGNS].buffer->text,
                          names.elements[param - MENU_CAMPAIGNS].buffer->text, &a, &b, &c);
    if (a.count <= 1) {
        if (!a.count || !start_campaign_by_name(a.elements[0].buffer->text)) {
            g_panels_shown.bits &= 0xffff00ff;
            show_menu_page(0);
        }
    } else {
        BackgroundWindow *background =
            (BackgroundWindow *)allocate_cleared(sizeof *background);
        background = background ? background->construct_called() : 0;
        RECT rect;
        rect.left = 0;
        rect.top = 0;
        rect.right = g_screen_width;
        rect.bottom = g_screen_height;
        int page = (BYTE)(g_panels_shown.bits >> 8);
        background->make_background(&rect, page + 3, page, 0);
        Dialog *made = open_campaigns_dialog(&a, &b, &c, (unsigned)param - MENU_CAMPAIGNS < 3,
                                             background);
        if (g_main_menu_window)
            g_main_menu_window->give_up();
        g_main_menu_window = made;
        if (background)
            background->give_up();
    }
    c.destruct();
    b.destruct();
    a.destruct();
    names.destruct();
}

// The next level there is, shown where the last one was
static __forceinline void view_next_level()
{
    Level *level =
        g_levels[view_camera(g_views[g_view_index]).level_index];
    do {
        int next = level_index(level) + 1;
        while (next <= level_index(level) + 4 && !g_levels[next % 4])
            next++;
        level = g_levels[next % 4];
    } while (!(1 << level_index(level) & open_level_bits()));
    if (level != g_levels[view_camera(g_views[g_view_index]).level_index])
        bring_view_to(level, current_view(), 0);
}

// What the players wrote, shown
static __forceinline void show_told_lines()
{
    WideTextArray told;
    told.construct_empty();
    take_other_lines(&told);
    for (int i = 0; i < told.count; i++)
        show_message(told.elements[i].buffer->text);
    told.destruct();
}

// The game's result: given up, or as its mission says
static __forceinline void leave_game(int answer)
{
    if (g_game_state == 1 && !g_campaign_script || g_game_state == 2) {
        int result = 0;
        int number;
        if (answer == 6) {
            send_game_line(0);
            number = g_interface->get_part()->player_number;
        } else {
            if (g_levels[0] && g_levels[0]->mission)
                result = g_levels[0]->mission->result;
            number = -1;
        }
        take_mission_records(result, number);
    }
}

// A button of the game's bar
static __forceinline void take_bar_button(int id)
{
    if (id == BAR_MAP) {
        show_map(~g_panels_shown.bits >> 6 & 1);
    } else if (id == BAR_PANEL) {
        show_selection_panel(~g_panels_shown.bits >> 4 & 1);
    } else if (id == BAR_OTHER_VIEWS) {
        show_other_views(~g_panels_shown.bits >> 7 & 1);
    } else if (id == BAR_NEXT_LEVEL) {
        view_next_level();
    } else if (id == BAR_TUNNELS) {
        int surface = current_view() ? view_camera(current_view()).layer == 0 : 0;
        if (current_view())
            show_surface_or_tunnels(surface == 0, current_view(), 0);
    } else if (id == BAR_RESEARCH) {
        if (!commands_are_blocked())
            g_interface->do_interface_command(COMMAND_RESEARCH, 0, 0);
    } else if (id == BAR_CONSTRUCTION) {
        if (!commands_are_blocked())
            g_interface->do_interface_command(COMMAND_CONSTRUCTION, 0, 0);
    } else if (id == BAR_SWAP_1_2) {
        swap_views(1, 2);
    } else if (id == BAR_SWAP_0_1) {
        swap_views(1, 0);
    } else if (id == BAR_SWAP_0_2) {
        swap_views(2, 0);
    }
}

#ifdef PORT
int moon_menu_button(int id);           // a button of the port's in the main menu (port/runtime/optionpages.cpp)
#endif

// The procedure of the main menu's pages and of the game's bar. As a page
// closes, param is the choice
//
// The main menu's choices: below 0x100 a page (show_menu_page's), of the same race
// if it names none; the others are the MENU_ ones
extern "C" int __stdcall menu_page_procedure(Dialog *window, unsigned message, int id, int param)
{
    ByteTextArray lines;
    lines.construct_called();
    WideText text;
    text.init();
    WideText other;                       // nothing's put in it
    other.init();
    if (g_view_layout >= 4) {
        int page = g_panels_shown.bits >> 8 & 0xff;
        if ((page & 0xe0) != 0xe0) {
            int kind = page & ~0xe0;
            PAGE_PROCEDURE(1, choose_player_message)
            PAGE_PROCEDURE(3, skirmish_setup_procedure)
            PAGE_PROCEDURE(4, menu_page_4_procedure)
            PAGE_PROCEDURE(5, menu_page_5_procedure)
            PAGE_PROCEDURE(6, network_setup_procedure)
            PAGE_PROCEDURE(7, network_setup_procedure)
            PAGE_PROCEDURE(10, menu_page_10_procedure)
            PAGE_PROCEDURE(11, menu_page_11_procedure)
            PAGE_PROCEDURE(12, menu_page_12_procedure)
            PAGE_PROCEDURE(8, video_page_message)
            PAGE_PROCEDURE(14, menu_page_14_procedure)
            PAGE_PROCEDURE(15, menu_page_15_procedure)
        }
        if (g_main_menu_window && message == TOLD_OPENED && !(page & ~0xe0))
            show_version();
        if (g_main_menu_window && message == TOLD_CLOSED && !(page & ~0xe0)) {
            Window *version = g_main_menu_window->control(VERSION_ID);
            if (version)
                g_main_menu_window->remove_child(version);
        }
        if (g_main_menu_window && message == TOLD_SLID) {
            if (!(page & ~0xe0))
                warn_of_missing_files();
        } else if (message == TOLD_USED) {
#ifdef PORT
            if (moon_menu_button(id)) {
                LEAVE();
                return 1;
            }
#endif
            if (is_refused(id, lines)) {
                LEAVE();
                return 1;
            }
            close_menu(window, id);
        } else if (message == TOLD_CLOSED) {
            if (g_panels_shown.bits & 0x400000)
                PostQuitMessage(0);
            if ((unsigned)param <= 0xff) {
                if (!(param & 0xe0))
                    param = g_panels_shown.bits >> 8 & 0xe0 | param & ~0xe0;
                g_panels_shown.bits = g_panels_shown.bits & 0xffff00ff | param << 8;
                show_menu_page(param);
            }
            if (param == MENU_ASK_AND_QUIT || param == MENU_QUIT)
                PostQuitMessage(0);
            if ((unsigned)param >= MENU_CAMPAIGNS && (unsigned)param <= MENU_CAMPAIGNS_LAST)
                open_campaigns(lines, param);
            if (param == MENU_EDITOR && !start_editor()) {
                g_panels_shown.bits &= 0xffff00ff;
                show_menu_page(0);
            }
        } else if (message == WM_TIMER) {
            if (g_menu_question_answer != -1) {
                if (g_menu_question_answer == 6 && g_main_menu_dialog)
                    menu_page_procedure(g_main_menu_dialog, TOLD_USED, MENU_ASK_AND_QUIT, 0);
                g_menu_question_answer = -1;
            }
        }
        int result = default_dialog_procedure(window, message, id, param);
        LEAVE_INLINE();
        return result;
    }
    if (message == WM_TIMER) {
        if (g_message_answer != -1) {
            if (g_message_answer == 6 || g_message_answer == 1) {
                // The mission given up, or ended
                int answer = g_message_answer;
                g_message_answer = -1;
                close_mission_window_state();
                leave_game(answer);
                set_game_state(4);
                LEAVE_INLINE();
                return 1;
            }
            g_message_answer = -1;
        }
        if (g_game_state == 2 && g_text_panel) {
            show_told_lines();
        }
    }
    if (panel_message(window, message, id, param)) {
        LEAVE_INLINE();
        return 1;
    }
    switch (message) {
    case WM_COMMAND:
        if (id == 0x200a) {
            look_up_text(&text, g_game_state != GAME_EDITOR ? "translateMenuEndMissionQuestion"
                                                  : "translateMenuEndEditorQuestion");
            show_message_box(text.buffer->text, 4, 0, &g_message_answer, 0, 0, 0);
        } else if (id == 0x2009) {
            open_options_window();
            LEAVE_INLINE();
            return 1;
        } else if (id == 0x9da8) {
            if (g_film_names.count > 0) {
                Dialog *made = open_films_page(-1, 0);
                if (made)
                    made->give_up();
            }
        } else if (id == 0x2008) {
            open_briefing(1);
        }
        break;
    case TOLD_USED:
        take_bar_button(id);
        break;
    }
    int result = g_interface->interface_message(window, message, id, param);
    LEAVE_INLINE();
    return result;
}
