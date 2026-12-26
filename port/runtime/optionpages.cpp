// The options' page for the display, after the original's pages. In a game it's in
// the original's window (src/options.cpp); the main menu, which has no options in
// the original, opens the same window with this page alone: the others are a
// player's, and there may be none yet.
#include <algorithm>
#include <string>
#include <vector>
#include "display.h"
#include <windows.h>
#undef min
#undef max
#include "../../src/port.h"
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/windowmessages.h"
#include "../../src/looks.h"
#include "optionpages.h"
#include "template.h"

extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);

extern "C" Dialog *g_main_menu_dialog;

enum { OPTIONS_WINDOW = 0x3ca0, OPTIONS_TABS = 0x4ee };     // the original's

using platform::WindowSize;

static void make_display_page(Template &page)
{
    enum { WIDTH = 434, LEFT = 16, BOX = 190, BOX_WIDTH = 224, DROPPED = 110, DROPS = 0x210003 };
    static const struct { int id, top; const char *label; } choices[] = {
        {TEXTURE_DETAIL, 191, "Texture detail"},
        {TEXTURE_FILTERING, 168, "Texture filtering"},
        {ANTI_ALIASING, 145, "Anti-aliasing"},
        {RENDERER, 122, "translateDialogRenderer"},
        {FRAME_LIMIT, 68, "Frame rate limit"},
        {RESOLUTION, 24, "Resolution"},
    };
    page.start_page(WIDTH, 290);
    page.put(BUTTON, FRAME, -1, 7, 7, WIDTH - 14, 87, "translateDialogVideoMode");
    page.put(BUTTON, FRAME, -1, 7, 105, WIDTH - 14, 141, "translateSetupGraphics");
    page.put(LABEL, 0, DISPLAY_SAID, LEFT, 216, 398, 26, "");
    page.put(BUTTON, REACHED_BY_KEYS | CHECK_BOX, WHOLE_SCREEN, LEFT, 47, 398, 14, "translateDialogFullScreen");
    for (auto &one : choices)
        page.put(LABEL, 0, -1, LEFT, one.top + 2, BOX - LEFT - 8, 12, one.label);
    // What comes later is above: a list drops down over the boxes below it
    for (auto &one : choices)
        page.put(COMBO, DROPS, one.id, BOX, one.top, BOX_WIDTH, DROPPED, "");
}

const void *moon_option_template(int number, const void *original)
{
    static Template display, keys;
    if (number == DISPLAY_PAGE) {
        if (display.words.empty())
            make_display_page(display);
        return display.words.data();
    }
    if (number == KEYS_PAGE && original && !original_pixels()) {
        if (keys.words.empty())
            moon_make_keys_page(keys);
        return keys.words.data();
    }
    return original;
}

// --- what can be chosen ------------------------------------------------------------------------

static std::vector<WindowSize> g_sizes;     // by the box's lines; the first is 0 by 0
static std::vector<int> g_frame_limits;
static const int SAMPLES[] = {0, 4, 8};
static const int FILTERING[] = {0, 2, 4, 8, 16};

static DisplaySettings g_shown;             // as the page was opened,
static DisplaySettings g_taken;             // and as OK has taken them

static std::string text_of(WindowSize size)
{
    return std::to_string(size.width) + " x " + std::to_string(size.height);
}

// The usual ones that the monitor has room for, its own, those of its shape, and the one there is
static void find_sizes(const DisplaySettings &now)
{
    static const WindowSize usual[] = {
        {800, 600}, {1024, 768}, {1280, 720}, {1280, 800}, {1280, 960}, {1280, 1024}, {1366, 768}, {1440, 900},
        {1600, 900}, {1600, 1200}, {1680, 1050}, {1920, 1080}, {1920, 1200}, {2048, 1536}, {2560, 1080},
        {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 1600}, {3840, 2160}, {5120, 1440}, {5120, 2160},
        {7680, 4320},
    };
    WindowSize screen = platform::screen_size();
    std::vector<WindowSize> all = platform::screen_sizes();
    all.insert(all.end(), std::begin(usual), std::end(usual));
    // A wide monitor has few others as wide as itself among them
    if (screen.width * 9 > screen.height * 16)
        for (int height : {720, 900, 1080, 1200, 1440, 1600, 2160})
            all.push_back({(screen.width * height / screen.height + 4) / 8 * 8, height});
    g_sizes.clear();
    for (const WindowSize &size : all)
        if (size.width >= 800 && size.height >= 600 && size.width <= screen.width && size.height <= screen.height)
            g_sizes.push_back(size);
    g_sizes.push_back(screen);
    g_sizes.push_back(now.size);
    std::sort(g_sizes.begin(), g_sizes.end(), [](const WindowSize &a, const WindowSize &b) {
        return a.width != b.width ? a.width < b.width : a.height < b.height;
    });
    auto same = [](const WindowSize &a, const WindowSize &b) { return a.width == b.width && a.height == b.height; };
    g_sizes.erase(std::unique(g_sizes.begin(), g_sizes.end(), same), g_sizes.end());
    if (g_sizes[0].width)
        g_sizes.insert(g_sizes.begin(), WindowSize{0, 0});
}

// The frames between go by twentieths of a second (between.cpp)
static void find_frame_limits(const DisplaySettings &now)
{
    g_frame_limits = {0, 20, 40, 60, 80, 100, 120, 140, 160, 200, 240};
    g_frame_limits.push_back(now.frames);
    std::sort(g_frame_limits.begin(), g_frame_limits.end());
    g_frame_limits.erase(std::unique(g_frame_limits.begin(), g_frame_limits.end()), g_frame_limits.end());
}

// --- the page ----------------------------------------------------------------------------------

static ComboBox *box(Dialog *window, int id) { return (ComboBox *)window->control(id); }
static int line_of(Dialog *window, int id) { return box(window, id)->list->selection(); }

static void add_line(Dialog *window, int id, const char *text)
{
    WideText line;
    line.init();
    look_up_text(&line, text);
    box(window, id)->list->add_last(line.chars());
    line.release();
}

template <class Values>
static int place_of(const Values &values, int value)
{
    auto found = std::find(std::begin(values), std::end(values), value);
    return found == std::end(values) ? 0 : (int)(found - std::begin(values));
}

static DisplaySettings chosen_on(Dialog *window)
{
    DisplaySettings chosen = g_shown;
    // A box without a line chosen stays as it was
    auto take = [&](int id, auto set) {
        int line = line_of(window, id);
        if (line >= 0)
            set(line);
    };
    take(RESOLUTION, [&](int line) { chosen.size = g_sizes[line]; });
    chosen.whole_screen = ((Button *)window->control(WHOLE_SCREEN))->is_checked() != 0;
    take(FRAME_LIMIT, [&](int line) { chosen.frames = g_frame_limits[line]; });
    take(RENDERER, [&](int line) { chosen.vulkan = line == 0; });
    take(ANTI_ALIASING, [&](int line) { chosen.picture.anti_aliasing = SAMPLES[line]; });
    take(TEXTURE_FILTERING, [&](int line) { chosen.picture.texture_filtering = FILTERING[line]; });
    take(TEXTURE_DETAIL, [&](int line) { chosen.picture.full_textures = line == 1; });
    return chosen;
}

// What only Vulkan has can't be chosen without it, and the page says why
static void follow_renderer(Dialog *window)
{
    DisplaySettings chosen = chosen_on(window);
    for (int id : {ANTI_ALIASING, TEXTURE_FILTERING, TEXTURE_DETAIL})
        box(window, id)->enable(chosen.vulkan);
    std::string said;
    int most = render::most_samples();
    if (!chosen.vulkan)
        said = "Anti-aliasing, texture filtering and texture detail are only available with Vulkan.";
    else if (most && chosen.picture.anti_aliasing > most)
        said = most > 1 ? "Your graphics card supports " + std::to_string(most) + "x anti-aliasing at most."
                        : "Your graphics card does not support anti-aliasing.";
    SAYS_AS_MESSAGES(window, DISPLAY_SAID);
    put_text(window, DISPLAY_SAID, said.c_str());
}

// How large the picture is if that's left to the port
static void show_automatic_size(Dialog *window)
{
    DisplaySettings chosen = chosen_on(window);
    chosen.size = {0, 0};
    ComboBox *sizes = box(window, RESOLUTION);
    int line = sizes->list->selection();
    std::string text = "Automatic (" + text_of(moon_picture_size(chosen)) + ")";
    sizes->list->remove_line(0);
    sizes->list->insert(0, moon_wide(text.c_str()).data(), 0);
    sizes->select_line(line);
}

static void fill_display_page(Dialog *window)
{
    g_shown = g_taken = moon_display();
    find_sizes(g_shown);
    find_frame_limits(g_shown);
    int line = 0;
    for (size_t i = 0; i < g_sizes.size(); i++) {
        add_line(window, RESOLUTION, i ? text_of(g_sizes[i]).c_str() : "-");
        if (g_sizes[i].width == g_shown.size.width && g_sizes[i].height == g_shown.size.height)
            line = (int)i;
    }
    box(window, RESOLUTION)->select_line(line);
    ((Button *)window->control(WHOLE_SCREEN))->set_checked(g_shown.whole_screen);
    for (int frames : g_frame_limits)
        add_line(window, FRAME_LIMIT, ((frames ? "" : "Same as the display (") + std::to_string(moon_frame_limit(frames))
                                       + (frames ? " fps" : " fps)")).c_str());
    box(window, FRAME_LIMIT)->select_line(place_of(g_frame_limits, g_shown.frames));
    add_line(window, RENDERER, "Vulkan");
    add_line(window, RENDERER, "OpenGL");
    box(window, RENDERER)->select_line(g_shown.vulkan ? 0 : 1);
    for (int samples : SAMPLES)
        add_line(window, ANTI_ALIASING, samples ? (std::to_string(samples) + "x").c_str() : "Off");
    box(window, ANTI_ALIASING)->select_line(place_of(SAMPLES, g_shown.picture.anti_aliasing));
    for (int most : FILTERING)
        add_line(window, TEXTURE_FILTERING, most ? (std::to_string(most) + "x").c_str() : "translateOptionsSelectionNormal");
    box(window, TEXTURE_FILTERING)->select_line(place_of(FILTERING, g_shown.picture.texture_filtering));
    add_line(window, TEXTURE_DETAIL, "translateOptionsSelectionNormal");
    add_line(window, TEXTURE_DETAIL, "translateGameMenuResourcesHigh");
    box(window, TEXTURE_DETAIL)->select_line(g_shown.picture.full_textures);
    show_automatic_size(window);
    follow_renderer(window);
}

static bool add_display_page(Dialog *window, int index)
{
    TabControl *tabs = (TabControl *)window->control(OPTIONS_TABS);
    InnerDialog *page = (InnerDialog *)allocate_cleared(sizeof(InnerDialog));
    page = page->construct_made(DISPLAY_PAGE, 0);
    WideText name;
    name.init();
    look_up_text(&name, "translateOptionsVideo");
    bool added = tabs->insert_page(index, page, name.chars(), 0) != 0;
    name.release();
    page->give_up();
    if (added)
        fill_display_page(window);
    return added;
}

// Only what the player has changed since the page was opened. It's for once the
// window is closed, which a game waits for
static void take_display_page(Dialog *window) { g_taken = chosen_on(window); }

static void give_display_page()
{
    if (!(g_taken == g_shown))
        moon_choose_display(g_taken);
}

static void display_message(Dialog *window, unsigned message, int id)
{
    if (message == TOLD_USED && id == WHOLE_SCREEN)
        show_automatic_size(window);
    else if (message == TOLD_USED && id == IDOK)
        take_display_page(window);
    else if (message == TOLD_CLOSED)
        give_display_page();
    else if (message == TOLD_COMBO_CHOSEN && (id == RENDERER || id == ANTI_ALIASING))
        follow_renderer(window);
}

// --- the windows ---------------------------------------------------------------------------------

static bool g_has_page;                     // the original's window has it

void moon_options_opened(Dialog *window)
{
    if (original_pixels())                  // (compared with the original's windows)
        return;
    TabControl *tabs = (TabControl *)window->control(OPTIONS_TABS);
    g_has_page = add_display_page(window, tabs->labels.count);
    tabs->show_page(0);
}

int moon_options_message(Dialog *window, unsigned message, int id, int param)
{
    if (g_has_page)
        display_message(window, message, id);
    if (message == TOLD_CLOSED) {
        g_has_page = false;
        moon_forget_key_search();
    }
    return original_pixels() ? 0 : moon_keys_message(window, message, id, param);
}

// The windows are clear, and the menu's buttons would show through this one
static void show_menu(int shown)
{
    if (g_main_menu_dialog)
        g_main_menu_dialog->show_window(shown);
}

static int __stdcall menu_options_message(Dialog *window, unsigned message, int id, int param)
{
    if (message == TOLD_CLOSED)
        show_menu(1);
    if (message == TOLD_OPENED) {
        if (!add_display_page(window, 0))
            return 0;
        ((TabControl *)window->control(OPTIONS_TABS))->show_page(0);
    } else {
        display_message(window, message, id);
        if ((message == TOLD_USED && (id == IDOK || id == IDCANCEL))
            || (message == WM_KEYUP && (BYTE)param == VK_ESCAPE))
            window->close(-1);
    }
    return default_dialog_procedure(window, message, id, param);
}

int moon_menu_button(int id)
{
    if (id != MENU_OPTIONS)
        return 0;
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    window = window->construct_from_resource(MAKEINTRESOURCE(OPTIONS_WINDOW), 0);
    show_menu(0);
    window->set_procedure(menu_options_message, 0, 1, 0);
    window->give_up();
    return 1;
}
