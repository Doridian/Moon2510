// The picture and the window as the player wants them: read from moon2510.ini,
// put into force as the game starts and while it runs, and saved.
//
// The original only reads its size and its renderer as it starts, from what its
// setup left among the settings (Graphics\Default). The port writes that from
// its own settings (Moon2510), and starts the renderer again for a change.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <iterator>
#include <string>
#include <vector>
#include "display.h"
#include "../platform/clock.h"
#include "../platform/error.h"
#include "../platform/settings.h"
#include <windows.h>
#undef min
#undef max
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/renderer.h"
#include "../../src/dialog.h"
#include "../../src/looks.h"
#include "../../src/terrain.h"
#include "../../src/gamestate.h"
#include "runtime.h"

extern "C" HWND g_hMainWindow;
extern "C" int g_renderer_backend;      // what draws: 1 OpenGL, 2 the port's own, in Glide's place
extern "C" int g_screen_width, g_screen_height;
extern "C" int g_mouse_position, g_mouse_position_y;     // the pointer, in eighths
extern "C" int g_game_state;
extern "C" ByteText g_scheme_name;          // the scheme that the looks were read for
extern "C" LightColour g_sun_colour, g_ambient_light, g_scene_ambient_light;
extern "C" int device_in_settings();
extern "C" int __stdcall start_graphics_device(int index, HWND window);
extern "C" void __stdcall stop_graphics_device(int window);
extern "C" void find_glide_devices();
extern "C" void __stdcall find_opengl_devices(HWND window);
extern "C" int __stdcall make_game_screen(int width, int height, const char *scheme, int keep);
extern "C" int __stdcall message_box_procedure(Dialog *window, unsigned message, int id, int param);

using platform::Root;
using platform::Setting;
using platform::WindowSize;

static DisplaySettings g_in_force = {{0, 0}, false, 0, false, false, {}};

static bool same_size(WindowSize a, WindowSize b) { return a.width == b.width && a.height == b.height; }

static bool same_picture(const render::Options &a, const render::Options &b)
{
    return a.anti_aliasing == b.anti_aliasing && a.texture_filtering == b.texture_filtering
        && a.full_textures == b.full_textures;
}

bool operator==(const DisplaySettings &a, const DisplaySettings &b)
{
    return same_size(a.size, b.size) && a.whole_screen == b.whole_screen && a.frames == b.frames
        && a.vulkan == b.vulkan && same_picture(a.picture, b.picture);
}

// --- sizes -----------------------------------------------------------------------------------

bool moon_read_size(const char *text, WindowSize *size)
{
    if (!strcmp(text, "fit")) {
        *size = {0, 0};
        return true;
    }
    WindowSize read;
    char more;
    if (sscanf(text, "%dx%d%c", &read.width, &read.height, &more) != 2 || read.width < 640 || read.height < 480
        || read.width > 16384 || read.height > 16384)
        return false;
    *size = read;
    return true;
}

static std::string text_of_size(WindowSize size)
{
    return size.width ? std::to_string(size.width) + "x" + std::to_string(size.height) : "fit";
}

// A window of the monitor's shape that leaves the desktop some room, for its bar
// and the window's title
static WindowSize fitting(WindowSize screen)
{
    enum { TENTHS = 9, STEP = 8, LEAST_WIDTH = 800, LEAST_HEIGHT = 600 };
    auto part = [](int whole) { return whole * TENTHS / 10 / STEP * STEP; };
    return {std::max(part(screen.width), (int)LEAST_WIDTH), std::max(part(screen.height), (int)LEAST_HEIGHT)};
}

WindowSize moon_picture_size(const DisplaySettings &settings)
{
    if (settings.size.width)
        return settings.size;
    WindowSize screen = platform::screen_size();
    if (!screen.width)
        screen = {1280, 960};           // no display: the window will say so
    return settings.whole_screen ? screen : fitting(screen);
}

// --- the settings ----------------------------------------------------------------------------

static std::string key_of(const char *part)
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    return std::string(root) + "\\" + part;
}

DisplaySettings moon_saved_display()
{
    DisplaySettings saved = {{0, 0}, false, 0, true, true, render::read_options()};
    std::string own = key_of("Moon2510");
    Setting value;
    auto there = [&](const char *name, bool text) {
        return platform::read_setting(Root::Player, own.c_str(), name, &value) && value.is_text == text;
    };
    WindowSize size, largest = platform::largest_screen_size();
    // Not one from a larger monitor that isn't there any more
    if (there("Size", true) && moon_read_size(value.text.c_str(), &size)
        && (!largest.width || (size.width <= largest.width && size.height <= largest.height)))
        saved.size = size;
    if (there("FullScreen", false))
        saved.whole_screen = value.number == 1;
    if (there("Frames", false) && (value.number >= LEAST_FRAMES || !value.number) && value.number <= MOST_FRAMES)
        saved.frames = (int)value.number;
    if (there("Renderer", true) && (value.text == "vulkan" || value.text == "opengl")) {
        saved.vulkan = value.text == "vulkan";
        saved.only_with_card = false;
    }
    return saved;
}

// Only what the player has changed: what else is in force may be for this run alone
static void save(const DisplaySettings &now, const DisplaySettings &before)
{
    std::string own = key_of("Moon2510");
    if (!same_size(now.size, before.size))
        platform::write_text(Root::Player, own.c_str(), "Size", text_of_size(now.size));
    if (now.whole_screen != before.whole_screen)
        platform::write_number(Root::Player, own.c_str(), "FullScreen", now.whole_screen);
    if (now.frames != before.frames)
        platform::write_number(Root::Player, own.c_str(), "Frames", (uint32_t)now.frames);
    if (now.vulkan != before.vulkan)
        platform::write_text(Root::Player, own.c_str(), "Renderer", now.vulkan ? "vulkan" : "opengl");
    render::write_options(now.picture, before.picture);
}

// What the original reads, where its setup would have left it
static void tell_original(const DisplaySettings &settings)
{
    std::string game = key_of("Graphics\\Default");
    WindowSize size = moon_picture_size(settings);
    platform::write_number(Root::Player, game.c_str(), "Width", (uint32_t)size.width);
    platform::write_number(Root::Player, game.c_str(), "Height", (uint32_t)size.height);
    platform::write_number(Root::Player, game.c_str(), "FullScreen", settings.whole_screen);
    // 1 is OpenGL. In Glide's place, 2, the port has its own renderer (port/render/)
    platform::write_number(Root::Player, game.c_str(), "RendererType", settings.vulkan ? 2 : 1);
}

void moon_start_display(const DisplaySettings &settings)
{
    g_in_force = settings;
    render::use_options(settings.picture);
    render::need_card(settings.only_with_card);
    tell_original(settings);
}

DisplaySettings moon_display()
{
    DisplaySettings now = g_in_force;
    if (platform::window_open())
        now.whole_screen = platform::fills_screen();
    // The renderer that was found, if the one asked for wasn't there
    if (g_renderer_backend)
        now.vulkan = g_renderer_backend == 2;
    return now;
}

// The frames between go by twentieths of a second (between.cpp): of the monitor's rate as many
// of those as it has, but not fewer than 60 a second
int moon_frame_limit(int frames)
{
    if (frames)
        return frames;
    int shown = (int)lround(platform::screen_rate()) / 20 * 20;
    return std::min(std::max(shown, 60), (int)MOST_FRAMES);
}

static bool g_by_monitor;               // the limit goes with the monitor that the window is on

// The one place that says how many frames there are
void moon_limit_frames(int frames)
{
    g_by_monitor = !frames;
    moon_frames = moon_frame_limit(frames);
}

static void follow_rate()
{
    static uint32_t asked;
    uint32_t now = platform::clock_milliseconds();
    if (!g_by_monitor || now - asked < 1000)
        return;
    asked = now;
    moon_frames = moon_frame_limit(0);
}

// --- a change while the game runs ------------------------------------------------------------

// What the start of a renderer sets as for a new game, though one is going on
struct Light {
    LightColour sun, ambient, scene;
    decltype(g_sun_vector) direction;
};

static Light light_now() { return {g_sun_colour, g_ambient_light, g_scene_ambient_light, g_sun_vector}; }

static void light_again(const Light &light)
{
    g_sun_colour = light.sun;
    g_ambient_light = light.ambient;
    g_scene_ambient_light = light.scene;
    g_sun_vector = light.direction;
}

// The renderer started again, another one or in another size
static bool start_renderer_again(const DisplaySettings &wanted)
{
    Light light = light_now();
    bool other = wanted.vulkan != (g_renderer_backend == 2);
    if (other)
        render::need_card(false);       // the player has chosen
    tell_original(wanted);
    if (other || !g_graphics_devices.count) {
        stop_graphics_device(0);
        g_graphics_devices.set_size_called(0, -1, 1);
        if (wanted.vulkan) {
            find_glide_devices();       // (OpenGL's, if there's no Vulkan)
        } else {
            platform::draw_natively(false);
            find_opengl_devices(g_hMainWindow);
        }
    }
    int device = device_in_settings();
    bool started = device >= 0 && start_graphics_device(device, g_hMainWindow);
    light_again(light);
    return started;
}

// The interface laid out for another size, its fonts and looks made for it
static void make_interface_again(WindowSize size)
{
    g_mouse_position = (int)((int64_t)g_mouse_position * size.width / g_screen_width);
    g_mouse_position_y = (int)((int64_t)g_mouse_position_y * size.height / g_screen_height);
    std::string scheme = g_scheme_name.chars();
    g_scheme_name.assign("");           // (they're read again for another scheme only)
    make_game_screen(size.width, size.height, scheme.c_str(), 0);
}

// All of it in force: false if the renderer can't be started so
static bool put_in_force(const DisplaySettings &wanted)
{
    DisplaySettings now = moon_display();
    WindowSize size = moon_picture_size(wanted);
    bool resized = size.width != g_screen_width || size.height != g_screen_height;
    if (!same_picture(wanted.picture, now.picture))
        render::use_options(wanted.picture);
    if (wanted.frames != now.frames)
        moon_limit_frames(wanted.frames);
    bool started = true;
    // First, so that the desktop remembers the window's place before it has another size; and
    // back from there, the window has its new size at once
    if (wanted.whole_screen != now.whole_screen) {
        if (!wanted.whole_screen)
            platform::size_window(size.width, size.height);
        platform::fill_screen(wanted.whole_screen);
    }
    platform::hold_window(true);
    if (resized || wanted.vulkan != now.vulkan || !g_renderer_backend)
        started = start_renderer_again(wanted);
    platform::hold_window(false);
    platform::fill_screen(wanted.whole_screen);     // (another renderer may have made another window)
    if (started && resized)
        make_interface_again(size);
    g_in_force = wanted;
    platform::log_line("the display: %dx%d%s, %s, at most %d frames a second%s", size.width, size.height,
                       wanted.whole_screen ? " over the whole screen" : "", wanted.vulkan ? "Vulkan" : "OpenGL",
                       moon_frame_limit(wanted.frames), started ? "" : ": it can't be started");
    return started;
}

// --- whether to keep it -----------------------------------------------------------------------

enum { SECONDS_TO_ANSWER = 15, NOT_ANSWERED = -1, PAUSES = 0x1000 };

static bool g_chosen;                   // by the player, to be put in force
static DisplaySettings g_wanted;
static bool g_asks;                     // whether to keep it
static DisplaySettings g_before;        // and what there was
static Dialog *g_box;                   // the question
static int g_answer = NOT_ANSWERED;
static uint32_t g_asked_at;

static std::vector<WCHAR> question(int seconds)
{
    std::string text = "Keep these display settings?\nThey will be reset in " + std::to_string(seconds)
        + (seconds == 1 ? " second." : " seconds.");
    return std::vector<WCHAR>(text.c_str(), text.c_str() + text.size() + 1);
}

// (a game's scheme has no look for the menu's boxes: the usual one is meant by none)
static Look *look_of_box() { return g_game_state == GAME_NONE ? g_looks[58] : 0; }

static void tell(const char *text)
{
    std::vector<WCHAR> wide(text, text + strlen(text) + 1);
    show_message_box(wide.data(), MB_OK | PAUSES, 0, 0, look_of_box(), 0, 0);
}

static bool is_shown(const Dialog *window)
{
    for (int i = 0; i < g_shown_windows.count; i++)
        if (g_shown_windows.elements[i] == window)
            return true;
    return false;
}

// The time runs while the box is there, however long a frame takes
static int seconds_left()
{
    int gone = (int)((platform::clock_milliseconds() - g_asked_at) / 1000);
    return gone < SECONDS_TO_ANSWER ? SECONDS_TO_ANSWER - gone : 0;
}

static void ask_whether_to_keep()
{
    g_asks = true;
    g_answer = NOT_ANSWERED;
    g_asked_at = platform::clock_milliseconds();
    // The second button is the one that Return presses
    g_box = show_message_box(question(SECONDS_TO_ANSWER).data(), MB_YESNO | MB_DEFBUTTON2 | PAUSES, 0, &g_answer,
                             look_of_box(), 0, 0);
}

static void go_back()
{
    if (!put_in_force(g_before))
        platform::fail("The previous display settings can't be used any more.");
}

static void look_at_answer()
{
    if (g_answer == NOT_ANSWERED) {
        static int shown;
        int left = seconds_left();
        if (left && left != shown && is_shown(g_box))
            g_box->set_text(-1, question(left).data());
        shown = left;
        if (left)
            return;
        if (is_shown(g_box))
            g_box->message(0, IDNO, 0);
    }
    bool kept = g_answer == IDYES;
    g_asks = false;
    g_box = 0;
    g_answer = NOT_ANSWERED;
    if (kept)
        save(g_in_force, g_before);
    else
        go_back();
}

void moon_choose_display(const DisplaySettings &settings)
{
    g_wanted = settings;
    g_chosen = true;
}

// The size is chosen before there's a window. Once the desktop has put that on a
// monitor, it may turn out to be another than was thought: the size is that one's then
static void follow_monitor()
{
    static bool followed;
    if (followed || !platform::window_placed())
        return;
    followed = true;
    WindowSize wanted = moon_picture_size(g_in_force);
    if (!g_in_force.size.width && (wanted.width != g_screen_width || wanted.height != g_screen_height)
        && !put_in_force(g_in_force))
        platform::fail("The game can't draw in the size of this monitor.");
}

void moon_display_frame()
{
    if (g_game_state >= GAME_NONE)
        follow_monitor();
    follow_rate();
    if (g_asks) {
        look_at_answer();
        return;
    }
    if (!g_chosen)
        return;
    g_chosen = false;
    g_before = moon_display();
    if (g_wanted == g_before)
        return;
    // What can't hide the picture is kept without a question
    DisplaySettings harmless = g_before;
    harmless.frames = g_wanted.frames;
    harmless.picture = g_wanted.picture;
    save(harmless, g_before);
    bool started = put_in_force(g_wanted);
    g_before = harmless;
    if (!started) {
        go_back();
        tell("These display settings can't be used on this computer.");
        return;
    }
    if (g_wanted.vulkan && !moon_display().vulkan) {
        // Found out only by trying
        g_in_force.vulkan = g_wanted.vulkan = false;
        tell("Vulkan is not available on this computer.\nOpenGL is used instead.");
    }
    if (!(g_wanted == harmless))
        ask_whether_to_keep();
}
