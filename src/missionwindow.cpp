// Where a mission is chosen: the button over the base's
// view that opens it, or ends the mission from its view, and the window: a
// globe that turns, with a mark for each mission, its list and what's said of
// each.
#include <windows.h>
#include <math.h>
#include "console.h"
#include "controls.h"
#include "dialog.h"
#include "game.h"
#include "levels.h"
#include "mesh.h"
#include "mission.h"
#include "pages.h"
#include "playerdir.h"
#include "view.h"
#include "views.h"
#include "widgets.h"
#include "port.h"
#include "windowmessages.h"

// g_mission_window_state's bits
enum {
    MISSION_WINDOW = 1,                 // the window is made
    MISSION_CHOOSE = 2,                 // the button opens the window
    MISSION_END = 4,                    // the button ends the mission
    MISSION_OPEN = 8,                   // the window is asked for
    MISSION_MARK_X = 0x10,              // the mark moves to the mission chosen, across
    MISSION_MARK_Y = 0x20,              // and up or down
    MISSION_GLOBE_X = 0x40,             // the globe turns to it, across
    MISSION_GLOBE_Y = 0x80,             // and up or down
    MISSION_PAUSED = 0x100,             // it paused the game, which goes on as it closes
    MISSION_CHANGED = 0x200,            // another mission was chosen
    MISSION_FLASH = 0x400               // the mark has arrived, and gets brighter
};

// The windows' controls
enum {
    BUTTON = 0x55e,
    SPACE = 0x55f,                      // what's behind the globe
    DESCRIPTION = 0x560,
    MISSIONS = 0x561,
    DIFFICULTY = 0x562,
    CHOOSE = 0x563,
    CANCEL = 0x564,
    GLOBE = 0x565,
    PICKED = 0x566                      // the globe again, before the other: a mark pressed
};

enum { MARK = 0x1000 };                 // the mesh that goes from mission to mission

extern "C" DWORD g_mission_window_state;  // the bits above
extern "C" BYTE g_ended_mission_button;  // bit 0: the button's window is let go of
extern "C" Dialog *g_mission_button_window;  // the button's window, or 0
static Dialog *const g_null_dialog_missions = 0;  // none
extern "C" int g_mission_sphere_command_added;  // whether the variables were registered
extern "C" int g_mission_earth_command_added;
extern "C" const char g_mission_dialog_earth_z_name[];  // MissionDialog.EarthZ
extern "C" const char g_mission_dialog_sphere_z_name[];  // MissionDialog.SphereZ
extern "C" float g_mission_dialog_earth_z;  // how far the globe is,
extern "C" float g_mission_dialog_sphere_z;  // and what's behind it
extern "C" int g_chosen_mission;        // the mission chosen, by its index in the table, or -1
extern "C" int g_last_chosen_mission;   // and the one before
extern "C" int g_mission_end_answer;    // the answer to whether the mission ends (6: yes), or -1
extern "C" int g_mission_flash_step;    // how far MISSION_FLASH is, 1 to 12
extern "C" DWORD g_flash_colour;        // its colour, the same in the four bytes
extern "C" int g_screen_width, g_screen_height;  // the screen's size
extern "C" RECT g_compass_place;        // the compass' place
extern "C" ScreenState g_panels_shown;
extern "C" int g_game_state;            // the game's state: 3 and up, no game is shown
extern "C" int g_controls_have_tips;    // whether the controls have tips
extern "C" int g_campaign_mesh_index;   // the meshes the campaign shows, by number: 8 and up the
                                        // others
extern "C" int g_can_choose_mission;    // whether a mission can be chosen
extern "C" int g_computer_level;        // the computer players' level chosen
extern "C" int g_ai_all_missions;       // whether every mission is shown
extern "C" const float g_pi;            // pi

extern "C" BYTE g_mouse_buttons;        // the mouse's buttons down: 2 the right one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int g_mouse_position_y;
extern "C" int g_last_drag_x;           // where it was the tick before, in pixels
extern "C" int g_last_drag_y;
// The globe's angles, across and up or down; where MISSION_GLOBE_X and Y turn
// it to, and by how much a tick
extern "C" float g_globe_angle_across;
extern "C" float g_globe_angle_up;
extern "C" float g_space_angle_across;  // the first again
extern "C" float g_wanted_globe_across;
extern "C" float g_wanted_globe_up;
extern "C" float g_globe_step_across;
extern "C" float g_globe_step_up;
// The mark's, the same way
extern "C" float g_globe_mark_across;
extern "C" float g_globe_mark_up;
extern "C" float g_wanted_mark_across;
extern "C" float g_wanted_mark_up;
extern "C" float g_mark_step_across;
extern "C" float g_mark_step_up;

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit
extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" int __stdcall save_at_mission_end(int mission);
extern "C" void __stdcall start_chosen_mission(int mission);  // the mission chosen started
extern "C" void end_mission_by_button();

extern "C" const char g_end_mission_key[];  // translateEndMission
extern "C" const char g_choose_mission_key[];  // translateChooseMission
extern "C" const char g_mission_mark_mesh[];  // NEXMISSION1
extern "C" const char g_choosing_mark_mesh[];  // NEXMISSIONS
extern "C" const char g_chosen_mission_mark_mesh[];  // NEXMISSION2
extern "C" const char g_later_end_mission_mesh[];  // NEXEND8
extern "C" const char g_end_mission_mesh[];  // NEXEND
extern "C" const char g_later_choose_mission_mesh[];  // NEXSTARTG8
extern "C" const char g_choose_mission_mesh[];  // NEXSTARTG
extern "C" const char g_later_mission_button_mesh[];  // NEXSTART8
extern "C" const char g_mission_button_mesh[];  // NEXSTART

extern "C" void __stdcall fill_mission_window(Dialog *window);      // the window filled
extern "C" void __stdcall choose_mission(Dialog *window, int line);         // a mission chosen
extern "C" void __stdcall move_globe(Dialog *window);               // the globe and the mark moved
extern "C" void __stdcall choose_mission_on_globe(Dialog *window);  // where they go

// A mission's state: 0 it can be chosen, 1 to 3 it's shown only, else it isn't
static __forceinline int mission_state(const MissionTableEntry &mission)
{
    if (g_ai_all_missions) return 0;
    if (!(mission.state_bits & 0xf)) {
        if ((mission.state_bits & 0x30) == 0x30) return 0;
        return -1;
    }
    return mission.state_bits & 0xf;
}

// A mesh by its name, in place of the one in a slot
static __forceinline void take_mesh(Mesh *&slot, const char *name)
{
    Mesh *mesh = load_mesh(name);
    if (slot)
        slot->release_reference();
    slot = mesh;
}

// A mesh held
struct HeldMesh {
    __forceinline HeldMesh() : mesh(0) {}
    __forceinline ~HeldMesh()
    {
        if (mesh)
            mesh->release_reference();
    }
    // Another, whose reference it takes over
    __forceinline void take(const char *name) { take_mesh(mesh, name); }

    Mesh *mesh;
};

static __forceinline MeshButton *new_mesh_button()
{
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// A look by its number
static __forceinline Look *look_of(int look)
{
    return g_looks[look];
}

// A window made, in the look of a number
#define NEW_WINDOW(window, style, rect, look)                                                      \
    Dialog *window = (Dialog *)allocate_cleared(sizeof *window);                                   \
    window = window ? window->construct_made(style, rect, look_of(look)) : 0

static __forceinline ControlTip *new_tip()
{
    ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
    return tip ? tip->construct() : 0;
}

// A new window in a slot, which takes over its reference
static __forceinline void take_window(Dialog *&slot, Dialog *window)
{
    let_go_window(slot);
    slot = window;
}

// Where the button is, but for the panel
static __forceinline RECT button_place()
{
    return g_compass_place;
}

// The button's window forgotten
static __forceinline void clear_button_window()
{
    Dialog *none = g_null_dialog_missions;
    if (g_mission_button_window)
        g_mission_button_window->give_up();
    g_mission_button_window = none;
}

// --- the statics ------------------------------------------------------------

extern "C" void release_mission_button_window()
{
    if (!(g_ended_mission_button & 1)) {
        g_ended_mission_button |= 1;
        if (g_mission_button_window)
            g_mission_button_window->give_up();
    }
}

extern "C" void clear_mission_button_window()
{
    g_mission_button_window = g_null_dialog_missions;
    register_exit(release_mission_button_window);
}

extern "C" void add_mission_earth_command()
{
    Command command;
    g_mission_earth_command_added = command.add_float(g_mission_dialog_earth_z_name, g_mission_dialog_earth_z)
                       ->limits(0.0f, 50.0f)->add();
}

extern "C" void add_mission_sphere_command()
{
    Command command;
    g_mission_sphere_command_added = command.add_float(g_mission_dialog_sphere_z_name,
                                                       g_mission_dialog_sphere_z)
                       ->limits(0.0f, 50.0f)->add();
}

// --- the button -------------------------------------------------------------

extern "C" int __stdcall mission_window_message(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall mission_window_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" void show_mission_button();

// Every tick: the window opened once it's asked for, or the button shown.
// Whether the window is open
#ifdef PORT
bool moon_mission_window_ticks() { return !g_game_state && g_mission_window_state & MISSION_OPEN; }
#endif

extern "C" int tick_mission_window()
{
    if (g_game_state)
        return 0;
    if (g_mission_window_state & MISSION_OPEN) {
        if (!(g_mission_window_state & MISSION_WINDOW)) {
            RECT screen = { 0, 0, g_screen_width, g_screen_height };
            NEW_WINDOW(window, 0x10400801, &screen, 2);
            window->set_procedure(mission_window_procedure, 0, 1, 1);
            window->give_up();
            g_mission_window_state |= MISSION_WINDOW;
        }
        if (g_mission_window_state & MISSION_FLASH) {
            if (++g_mission_flash_step > 12) {
                g_mission_flash_step = 0;
                g_mission_window_state &= ~MISSION_FLASH;
            }
            g_flash_colour = ((g_mission_flash_step << 8 | g_mission_flash_step) << 8 | g_mission_flash_step)
                << 8
                | g_mission_flash_step;
        }
        return 1;
    }
    show_mission_button();
    return 0;
}

extern "C" int __stdcall mission_window_message(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case TOLD_OPENED: {
        RECT rect = { 0, 0, 0, 0 };
        Text text;
        rect = window->shown_place_called();
        // Square, without the borders of the look
        RECT piece = g_looks[0]->freed_piece(0, 1);
        rect.top += piece.bottom - piece.top;
        piece = g_looks[0]->freed_piece(0, 2);
        rect.bottom += piece.top - piece.bottom;
        piece = g_looks[0]->freed_piece(0, 4);
        rect.right += piece.left - piece.right;
        rect.left = rect.right - rect.bottom + rect.top;
        MeshButton *button = new_mesh_button();
        Mesh *meshes[9];
        memset(meshes, 0, sizeof meshes);
        button->make_mesh_button(0x90000000, &rect, window, 0, g_looks[62]);
        take_mesh(meshes[0], g_campaign_mesh_index <= 7u
                  ? g_mission_button_mesh : g_later_mission_button_mesh);
        button->set_meshes(meshes, 0, 3.2f, 0.0f, 0.0f, 0.0f, g_pi * 0.5f);
        button->set_turning(-0.1f, 0.0f, 0.0f);
        button = new_mesh_button();
        button->make_mesh_button(0x90006000, &rect, window, BUTTON, g_looks[62]);
        take_mesh(meshes[0], g_mission_window_state & MISSION_CHOOSE
                           ? g_campaign_mesh_index <= 7u ? g_choose_mission_mesh : g_later_choose_mission_mesh
                           : g_campaign_mesh_index <= 7u ? g_end_mission_mesh : g_later_end_mission_mesh);
        button->set_meshes(meshes, 0, 3.2f, 0.0f, 0.0f, 0.0f, g_pi * 0.5f);
        if (g_controls_have_tips) {
            ControlTip *tip = new_tip();
            look_up_text(&text, g_mission_window_state & MISSION_CHOOSE
                         ? g_choose_mission_key : g_end_mission_key);
            tip->make_tip(text.chars(), &rect, 1, 0, 0, 0);
            tip->control = button;
            button->set_tip(tip);
        }
        Mesh **mesh = &meshes[9];
        for (int i = 9; i; i--) {         // the array's destructor
            --mesh;
            if (*mesh)
                (*mesh)->release_reference();
        }
        break;
    }
    case TOLD_USED:
        if (id == BUTTON) {
            if (g_mission_window_state & MISSION_CHOOSE) {
                window->close(-1);
            } else if (g_mission_window_state & MISSION_END) {
                Text text;
                g_interface->get_end_question(&text);
                g_mission_end_answer = -1;
                show_message_box(text.chars(), 4, 0, &g_mission_end_answer, 0, 0, 0);
            }
        }
        break;
    case TOLD_CLOSED: {
        if (g_mission_window_state & MISSION_CHOOSE) {
            g_mission_window_state = g_mission_window_state & ~MISSION_CHOOSE | MISSION_OPEN;
        } else if (g_mission_window_state & MISSION_END) {
            g_mission_window_state &= ~MISSION_END;
            if (g_mission_of_level[0] != -1)
                save_at_mission_end(g_mission_of_level[0]);
            end_mission_by_button();
        }
        g_mission_flash_step = 0;
        g_flash_colour = 0;
        Control *button = (Control *)window->control(BUTTON);
        if (button && button->tip)
            button->tip->close_tip();
        clear_button_window();
        break;
    }
    case WM_TIMER:
        if (g_mission_end_answer == IDYES && g_mission_window_state & MISSION_END) {
            window->close(-1);
            g_mission_end_answer = -1;
        } else if (!(g_mission_window_state & (MISSION_CHOOSE | MISSION_END))) {
            window->close(-1);
        }
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}

extern "C" int __stdcall mission_window_procedure(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case TOLD_CLOSED:
        g_mission_window_state &= ~(MISSION_WINDOW | MISSION_OPEN);
        if (g_chosen_mission >= 0) {
            start_chosen_mission(g_chosen_mission);
            g_chosen_mission = -1;
        }
        if (g_mission_window_state & MISSION_PAUSED) {
            pause_game(!is_paused());
            g_mission_window_state &= ~MISSION_PAUSED;
        }
        g_chosen_mission = -1;
        break;
    case TOLD_OPENED:
        fill_mission_window(window);
        if (!is_paused()) {
            g_mission_window_state |= MISSION_PAUSED;
            pause_game(!is_paused());
        }
        g_mission_window_state |= MISSION_OPEN;
        break;
    case TOLD_USED:
        switch (id) {
        case PICKED: {
            MeshButton *globe = (MeshButton *)window->control(GLOBE);
            int line = 0;
            for (int i = 0; i < g_mission_count; i++) {
                if (globe->is_mouse_on_mesh(i)) {
                    if (mission_state(g_mission_entries[i]) == 0) {
                        ((ListControl *)window->control(MISSIONS))->select_line(line);
                        choose_mission(window, line);
                    }
                    break;
                }
                if (mission_state(g_mission_entries[i]) == 0)
                    line++;
            }
            break;
        }
        case CHOOSE: {
            int chosen = ((ListControl *)window->control(MISSIONS))->chosen();
            if (chosen < 0)
                break;
            int line = chosen;
            int i;
            for (i = 0; i < g_mission_count; i++)
                if (mission_state(g_mission_entries[i]) == 0 && --line < 0)
                    break;
            int level = ((ComboBox *)window->control(DIFFICULTY))->list->selection();
            g_computer_level = level;
            g_chosen_mission = i;
            window->close(-1);
            break;
        }
        case CANCEL:
            g_chosen_mission = -1;
            window->close(-1);
            break;
        }
        break;
    case TOLD_LINE_CHOSEN:              // a line of a list chosen
        if (id == MISSIONS)
            choose_mission(window, param);
        break;
    case WM_TIMER:
        if (g_mission_window_state & MISSION_OPEN) {
            if (g_mission_window_state & MISSION_CHANGED)
                choose_mission_on_globe(window);
            move_globe(window);
        } else {
            window->close(-1);
        }
        break;
    case WM_KEYDOWN:
        if (id == 0 && (BYTE)param == VK_ESCAPE) {
            g_chosen_mission = -1;
            window->close(-1);
        }
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}

extern "C" void close_mission_window_state()
{
    g_mission_window_state &= ~(MISSION_CHOOSE | MISSION_END);
}

// The button shown over the first view, once there's something to choose or
// to end
extern "C" void show_mission_button()
{
    int shown = 0;
    DWORD bits = 0;
    if (g_can_choose_mission) {
        if (!(g_mission_window_state & MISSION_CHOOSE) && (!g_interface || !g_statistics_open)) {
            bits = MISSION_CHOOSE;
            shown = 1;
        }
    } else if (g_mission_window_state & MISSION_CHOOSE) {
        g_mission_window_state &= ~MISSION_CHOOSE;
    }
    if (g_current_level->mission->mission_flags & 1) {
        if (!(g_mission_window_state & MISSION_END) && (!g_interface || !g_statistics_open)) {
            bits = MISSION_END;
            shown = 1;
        }
    } else if (g_mission_window_state & MISSION_END) {
        g_mission_window_state &= ~MISSION_END;
    }
    if (shown && current_view() == g_views[0]) {
        g_mission_window_state |= bits;
        RECT rect = button_place();
        if (g_panels_shown.bits & 0x80000) {
            int tall = rect.bottom - rect.top;
            rect.top = rect.bottom;
            rect.bottom += tall;
        }
        NEW_WINDOW(window, 0x10400101, &rect, 62);
        take_window(g_mission_button_window, window);
        g_mission_button_window->set_procedure(mission_window_message, 0, 0, 0);
        put_window_lowest(g_mission_button_window);
    }
}

// The button moved as the views change: hidden, or made again when it's
// another size. Whether it's shown, and whether it's the base that is
extern "C" void __stdcall move_mission_button(int shown, int base)
{
    if (!g_mission_button_window || !g_mission_button_window->is_window_open())
        return;
    if (shown && !(g_mission_window_state & MISSION_END && base) && !(g_mission_window_state & MISSION_CHOOSE && !base)) {
        RECT rect = button_place();
        if (width(g_mission_button_window->shown_place_called()) != width(rect)) {
            DWORD bits = g_mission_window_state;
            g_mission_window_state &= ~(MISSION_CHOOSE | MISSION_END);
            g_mission_button_window->close(-1);
            clear_button_window();
            g_mission_window_state = bits;
            if (g_panels_shown.bits & 0x80000) {
                int tall = rect.bottom - rect.top;
                rect.top = rect.bottom;
                rect.bottom += tall;
            }
            NEW_WINDOW(window, 0x10400101, &rect, 62);
            take_window(g_mission_button_window, window);
            g_mission_button_window->set_procedure(mission_window_message, 0, 0, 0);
            put_window_lowest(g_mission_button_window);
        } else {
            if (g_panels_shown.bits & 0x80000) {
                rect.top = rect.bottom;
                rect.bottom += width(rect);
            }
            g_mission_button_window->move_to(rect.left, rect.top, 0);
        }
        return;
    }
    g_mission_window_state &= ~(MISSION_CHOOSE | MISSION_END);
    g_mission_button_window->close(-1);
    Dialog *none = g_null_dialog_missions;
    if (g_mission_button_window)
        g_mission_button_window->release_reference();
    g_mission_button_window = none;
}

// --- the globe --------------------------------------------------------------

// How the globe and what's behind it are turned, and looked at from
#define TURN(id, far, up)                                                                          \
    globe = (MeshButton *)window->control(id);                                                     \
    globe->set_mesh_view(0, far, 0.0f, up, g_globe_angle_across, g_pi * 0.5f - g_globe_angle_up)
#define TURN_SPACE() TURN(SPACE, g_mission_dialog_sphere_z, -0.3f)
#define TURN_GLOBE() TURN(GLOBE, g_mission_dialog_earth_z, 0.0f)

// An angle between 0 and a whole turn
static __forceinline void wrap(float &angle)
{
    if (angle >= g_pi * 2)
        angle -= g_pi * 2;
    else if (angle < 0.0f)
        angle += g_pi * 2;
}

extern "C" void __stdcall move_globe(Dialog *window)
{
    MeshButton *globe = (MeshButton *)window->control(GLOBE);
    float a, b, c;
    globe->get_turn(&a, &b, &c);
    a -= 0.005f;
    if (a < 0.0f)
        a += g_pi * 2;
    globe->set_turn(a, b, c);
    if (g_mouse_buttons & 2) {          // turned with the right button
        RECT rect = { 0, 0, 0, 0 };
        rect = window->control(GLOBE)->screen_place;
        int x = g_mouse_position / 8;
        int y = g_mouse_position_y / 8;
        POINT mouse = { x, y };
        if (PtInRect(&rect, mouse)) {
            x -= g_last_drag_x;
            y -= g_last_drag_y;
            KeptFloat turn = x * g_pi * (1.0f / 600);
            g_globe_angle_across += turn;
            g_space_angle_across += turn;
            g_globe_angle_up += y * g_pi * (1.0f / 600);
            if (g_globe_angle_up < g_pi * -0.25f)
                g_globe_angle_up = g_pi * -0.25f;
            else if (g_globe_angle_up > g_pi * 0.25f)
                g_globe_angle_up = g_pi * 0.25f;
            wrap(g_space_angle_across);
            wrap(g_globe_angle_across);
            TURN_SPACE();
            TURN_GLOBE();
            g_mouse_position = g_last_drag_x * 8;
            g_mouse_position_y = g_last_drag_y * 8;
        }
    }
    if (g_mission_window_state & MISSION_MARK_X) {
        KeptFloat across = g_globe_mark_across;
        across += g_mark_step_across;
        g_globe_mark_across = across;
        wrap(g_globe_mark_across);
        if (fabs(g_wanted_mark_across - g_globe_mark_across) < 0.2f + 0.05f) {
            g_globe_mark_across = g_wanted_mark_across;
            g_mission_window_state &= ~MISSION_MARK_X;
        }
        globe = (MeshButton *)window->control(GLOBE);
        globe->move_mesh(MARK, g_globe_mark_across, g_globe_mark_up, 0.0f);
        if (!(g_mission_window_state & (MISSION_MARK_X | MISSION_MARK_Y)))
            g_mission_window_state |= MISSION_FLASH;
    }
    if (g_mission_window_state & MISSION_MARK_Y) {
        g_globe_mark_up += g_mark_step_up;
        if (fabs(g_wanted_mark_up - g_globe_mark_up) < 0.2f + 0.05f) {
            g_globe_mark_up = g_wanted_mark_up;
            g_mission_window_state &= ~MISSION_MARK_Y;
        }
        globe = (MeshButton *)window->control(GLOBE);
        globe->move_mesh(MARK, g_globe_mark_across, g_globe_mark_up, 0.0f);
        if (!(g_mission_window_state & (MISSION_MARK_X | MISSION_MARK_Y)))
            g_mission_window_state |= MISSION_FLASH;
    }
    if (g_mission_window_state & MISSION_GLOBE_X) {
        g_globe_angle_across += g_globe_step_across;
        g_space_angle_across += g_globe_step_across;
        wrap(g_globe_angle_across);
        if (fabs(g_globe_angle_across - g_wanted_globe_across) < 0.2f + 0.05f) {
            g_globe_angle_across = g_wanted_globe_across;
            g_space_angle_across = g_globe_angle_across;
            g_mission_window_state &= ~MISSION_GLOBE_X;
        }
        TURN_GLOBE();
        TURN_SPACE();
    }
    if (g_mission_window_state & MISSION_GLOBE_Y) {
        g_globe_angle_up += g_globe_step_up;
        if (fabs(g_globe_angle_up - g_wanted_globe_up) < 0.2f + 0.05f) {
            g_globe_angle_up = g_wanted_globe_up;
            g_mission_window_state &= ~MISSION_GLOBE_Y;
        }
        TURN_SPACE();
        TURN_GLOBE();
    }
    g_last_drag_x = g_mouse_position / 8;
    g_last_drag_y = g_mouse_position_y / 8;
}

extern "C" void __stdcall choose_mission_on_globe(Dialog *window)
{
    KeptFloat x = g_pi * 2 - g_mission_entries[g_chosen_mission].longitude * g_pi * (1.0f / 180);
    float y = g_mission_entries[g_chosen_mission].latitude * g_pi * (1.0f / 180);
    if (x >= g_pi * 2)
        x -= g_pi * 2;
    else if (x < 0.0f)
        x += g_pi * 2;
    g_mark_step_across = g_wanted_mark_across = x;
    g_mark_step_up = g_wanted_mark_up = y;
    MeshButton *globe = (MeshButton *)window->control(GLOBE);
    HeldMesh old;
    HeldMesh chosen;
    chosen.take(g_chosen_mission_mark_mesh);
    globe->remove_mesh(g_chosen_mission);
    globe->add_mesh(g_chosen_mission, chosen.mesh, x, y, 0.0f, 0.0f, 0.0f, 0.0f);
    if (g_last_chosen_mission < 0) {
        HeldMesh mark;
        mark.take(g_choosing_mark_mesh);
        globe->add_mesh(MARK, mark.mesh, x, y, 0.0f, 0.0f, 0.0f, 0.0f);
        g_globe_mark_across = x;
        g_globe_mark_up = y;
        g_mission_window_state |= MISSION_FLASH;
        g_flash_colour = 0x1010101;
        g_mission_flash_step = 1;
    } else {
        globe->remove_mesh(g_last_chosen_mission);
        old.take(g_mission_mark_mesh);
        globe->add_mesh(g_last_chosen_mission, old.mesh,
                        g_pi * 2
                                - g_mission_entries[g_last_chosen_mission].longitude * g_pi * (1.0f / 180),
                        g_mission_entries[g_last_chosen_mission].latitude * g_pi * (1.0f / 180), 0.0f,
                        0.0f, 0.0f, 0.0f);
        // Ten steps, the shorter way round
        double across = g_mark_step_across - g_globe_mark_across;
        double down = g_mark_step_up - g_globe_mark_up;
        if (across > g_pi)
            across -= g_pi * 2;
        else if (across < -g_pi)
            across += g_pi * 2;
        g_mark_step_across = (float)(across * 0.1f);
        g_mark_step_up = (float)(down * 0.1f);
        g_mission_window_state = g_mission_window_state & ~MISSION_FLASH | MISSION_MARK_X | MISSION_MARK_Y;
        g_flash_colour = 0x1010101;
        g_mission_flash_step = 1;
    }

    // Where the globe turns to
    float a, b, c;
    globe->get_turn(&a, &b, &c);
    a = g_wanted_mark_across + a;
    b = g_wanted_mark_up + b;
    if (a > g_pi * 2)
        a -= g_pi * 2;
    else if (a < 0.0f)
        a += g_pi * 2;
    a += g_pi;
    g_wanted_globe_across = a;
    a -= g_globe_angle_across;
    if (b < g_pi * -0.25f)
        b = g_pi * -0.25f;
    else if (b > g_pi * 0.25f)
        b = g_pi * 0.25f;
    g_wanted_globe_up = b;
    b -= g_globe_angle_up;
    if (a > g_pi)
        a -= g_pi * 2;
    else if (a < -g_pi)
        a += g_pi * 2;
    g_globe_step_up = 0.0f;
    g_globe_step_across = 0.0f;
    if (a > g_pi * 0.25f || a < g_pi * -0.25f) {
        g_globe_step_across = 0.2f;
        g_mission_window_state |= MISSION_GLOBE_X;
        if (a <= 0.0f)
            g_globe_step_across = -0.2f;
        if (g_wanted_globe_across > g_pi * 2)
            g_wanted_globe_across -= g_pi * 2;
        else if (g_wanted_globe_across < g_pi * -2.0f)
            g_wanted_globe_across += g_pi * 2;
    } else {
        g_wanted_globe_across = g_globe_angle_across;
    }
    if (b > g_pi * 0.125f || b < g_pi * -0.125f) {
        g_globe_step_up = 0.2f;
        g_mission_window_state |= MISSION_GLOBE_Y;
        if (b <= 0.0f)
            g_globe_step_up = -0.2f;
    } else {
        g_wanted_globe_up = g_globe_angle_up;
    }
    g_mission_window_state &= ~MISSION_CHANGED;
}

// --- the window filled ------------------------------------------------------

extern "C" HINSTANCE g_instance;        // the program's texts
extern "C" int g_missions_to_choose;    // how many missions can be chosen
extern "C" const char g_aip_layer_easy_key[];  // translateAIPlayerEasy
extern "C" const char g_ai_player_medium_key[];  // translateAIPlayerMedium
extern "C" const char g_ai_player_hard_key[];  // translateAIPlayerHard
extern "C" const char g_dialog_button_cancel_key[];  // translateDialogButtonCancel
extern "C" const char g_space_mesh[];   // NEXSPACE1
extern "C" const char g_later_space_mesh[];  // NEXSPACE2
extern "C" const char g_mission_mark_mesh_2[];  // NEXMISSION3
extern "C" const char g_mission_mark_mesh_3[];  // NEXMISSION4
extern "C" const char g_mission_mark_mesh_1[];  // NEXMISSION5

// Widths and heights of the screen's, by those they have at 640 by 480
#define ACROSS(width) ((int)(g_screen_width * (width) * (1.0f / 640)))
#define DOWN(height) ((int)(g_screen_height * (height) * (1.0f / 480)))

// A text of the program's
static __forceinline void load_text(ByteText &text, unsigned id, char *buffer)
{
    unsigned length = LoadStringA(g_instance, id, buffer, 255);
    assign(text, buffer, length);
}

static __forceinline void set_name(ByteText &name, const char *text)
{
    if (text) {
        name.assign(text);
    } else {
        ByteText empty;
        empty.init();
        name.ref(&empty);
        empty.release();
    }
}

static __forceinline ListControl *new_list()
{
    ListControl *list = (ListControl *)allocate_cleared(sizeof *list);
    return list ? list->construct() : 0;
}

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

// The lists and the buttons under the globe
extern "C" void __stdcall make_mission_lists(Dialog *window)
{
    RECT rect = { 0, 0, 0, 0 };
    RECT place = { 0, 0, 0, 0 };
    WideText words;
    WideText title;
    ByteText name;
    words.init();
    title.init();
    name.init();
    WideTextArray levels;
    levels.construct_empty();
    look_up_text(&words, g_aip_layer_easy_key);
    levels.add(words.chars());
    look_up_text(&words, g_ai_player_medium_key);
    levels.add(words.chars());
    look_up_text(&words, g_ai_player_hard_key);
    levels.add(words.chars());

    // The frame, in the middle and as far from the bottom as from the sides
    rect = window->shown_place_called();
    int width = ACROSS(600);
    int height = DOWN(120);
    rect.left = (rect.right - width) / 2;
    rect.top = rect.bottom - height - rect.left;
    rect.right = width + rect.left;
    rect.bottom = rect.top + height;
    TextControl *frame = (TextControl *)allocate_cleared(sizeof *frame);
    frame = frame ? frame->construct() : 0;
    frame->make_byte_text(g_empty_text, 0x90000000, &rect, window, 0, g_looks[0]);
    RECT piece = g_looks[0]->freed_piece(0, 3);
    rect.left += piece.right - piece.left;
    piece = g_looks[0]->freed_piece(0, 4);
    rect.right += piece.left - piece.right;
    piece = g_looks[0]->freed_piece(0, 1);
    rect.top += piece.bottom - piece.top;
    piece = g_looks[0]->freed_piece(0, 2);
    rect.bottom += piece.top - piece.bottom;

    place = rect;
    place.right = rect.right - (rect.right - rect.left) / 2 - 3;
    SIZE size = measure_text(words.chars(), 0, g_looks[3]->found_font_called(0), -1, 0);
    int line = g_looks[3]->height;
    if (line < 0)
        line = size.cy - line;
    place.bottom += -3 - line;
    new_list()->make_list(0x90004c44, &place, window, DESCRIPTION, 0);
    place.left = place.right + 3;
    place.right = rect.right;
    look_up_text(&words, g_choose_mission_key);
    ListControl *missions = new_list();
    missions->make_list(0x90000400, &place, window, MISSIONS, 0);

    place.top = place.bottom + 3;
    place.bottom = rect.bottom + line * 3;
    int third = (place.right - place.left) / 3;
    place.left = third + rect.left;
    place.right = third + place.left;
    ComboBox *difficulty = (ComboBox *)allocate_cleared(sizeof *difficulty);
    difficulty = difficulty ? difficulty->construct() : 0;
    difficulty->make_combo_box(0x90000003, &place, window, DIFFICULTY, 0);
    difficulty->list->add_lines((ListTextArray *)&levels);
    difficulty->select_line(g_computer_level > 2 ? 2 : g_computer_level);

    place.bottom = rect.bottom;
    place.left = place.right + 3;
    place.right = rect.right - third * 2 - 3;
    new_button()->make_by_text(words.chars(), 0x90000000, &place, window, CHOOSE, 0);
    place.left = place.right + 3;
    place.right = rect.right - third;
    Button *cancel = new_button();
    look_up_text(&words, g_dialog_button_cancel_key);
    cancel->make_by_text(words.chars(), 0x90000000, &place, window, CANCEL, 0);

    int count = 0;
    for (int i = 0; i < g_mission_count; i++)
        if (mission_state(g_mission_entries[i]) == 0) {
            set_name(name, g_mission_entries[i].script_title());
            look_up_text(&title, name.buffer->text);
            missions->add_last(title.chars());
            count++;
        }
    g_mission_window_state &= ~(MISSION_MARK_X | MISSION_MARK_Y | MISSION_GLOBE_X | MISSION_GLOBE_Y);
    g_missions_to_choose = count;
    levels.destruct();
    name.destroy();
    title.destroy();
    words.release();
}

extern "C" void __stdcall fill_mission_window(Dialog *window)
{
    RECT rect = { 0, 0, 0, 0 };
    RECT place = { 0, 0, 0, 0 };
    char buffer[256];
    ByteText name;
    ByteText format;
    HeldMesh meshes[9];
    name.init();
    format.init();

    // What's behind it all
    rect = window->shown_place_called();
    MeshButton *button = new_mesh_button();
    button->make_mesh_button(0x90004000, &rect, window, SPACE, g_looks[62]);
    meshes[0].take(g_campaign_mesh_index <= 7u ? g_space_mesh : g_later_space_mesh);
    button->set_meshes(&meshes[0].mesh, 0, g_mission_dialog_sphere_z, 0.0f, -0.3f, g_globe_angle_across,
                       g_pi * 0.5f - g_globe_angle_up);
    button->set_turn(0.0f, 0.0f, 0.0f);

    // The globe, square, in what the lists leave
    int width = ACROSS(600);
    int height = DOWN(120);
    place.left = rect.left;
    place.right = rect.right;
    rect.left = (rect.right - (int)(width * 1.2f) - rect.left) / 2;
    rect.right = rect.left - (int)(width * -1.2);
    place.top = 0;
    rect.top = rect.bottom - (place.right - width - place.left) / 2 - rect.top - height;
    place.bottom = rect.top;
    rect.bottom = rect.top + height;
    place.left = (rect.right - place.bottom - rect.left) / 2 + rect.left;
    place.right = place.bottom + place.left;
    int number = g_campaign_mesh_index;
    if (number < 1 || number > 8)
        number = 1;
    load_text(format, 0x1203, buffer);
    format_bytes(&name, format.buffer->text, number);
    button = new_mesh_button();
    button->make_mesh_button(0x90004000, &place, window, GLOBE, g_looks[62]);
    meshes[0].take(name.buffer->text);
    button->set_meshes(&meshes[0].mesh, 0, g_mission_dialog_earth_z, 0.0f, 0.0f, g_globe_angle_across,
                       g_pi * 0.5f - g_globe_angle_up);
    button->set_turn(0.0f, 0.0f, 0.0f);
    load_text(format, 0x1204, buffer);
    format_bytes(&name, format.buffer->text, number);
    button = new_mesh_button();
    button->make_mesh_button(0x90006000, &place, window, PICKED, g_looks[62]);
    meshes[0].take(name.buffer->text);
    button->set_meshes(&meshes[0].mesh, 0, g_mission_dialog_earth_z - 0.2f, 0.0f, 0.0f, 0.0f,
                       g_pi * 0.5f);

    // A mark for each mission
    {
        HeldMesh marks[4];
        marks[0].take(g_mission_mark_mesh);
        marks[1].take(g_mission_mark_mesh_2);
        marks[2].take(g_mission_mark_mesh_3);
        marks[3].take(g_mission_mark_mesh_1);
        MeshButton *globe = (MeshButton *)window->control(GLOBE);
        for (int i = 0; i < g_mission_count; i++) {
            int mark;
            switch (mission_state(g_mission_entries[i])) {
            case 0: mark = 0; break;
            case 1: mark = 3; break;
            case 2: mark = 1; break;
            case 3: mark = 2; break;
            default: continue;
            }
            globe->add_mesh(i, marks[mark].mesh,
                            g_pi * 2
                                    - g_mission_entries[i].longitude * g_pi * (1.0f / 180),
                            g_mission_entries[i].latitude * g_pi * (1.0f / 180), 0.0f,
                            0.0f, 0.0f, 0.0f);
        }
        make_mission_lists(window);
        format.destroy();
        name.destroy();
    }
}

// --- a mission chosen -------------------------------------------------------

// Set to a part made for it
static __forceinline void move(WideText &to, const WideText *made,
                               WideText &part)
{
    to.ref(made);
    part.destroy();
}

// How wide some characters of a text are
static __forceinline int width_of(WideText &text, int start, int count, GameFont *font)
{
    WideText part;
    SIZE size = measure_text(text.middle(&part, start, count)->chars(), 0, font, -1, 0);
    part.destroy();
    return size.cx;
}

// Back to the space before
static __forceinline void one_word_less(WideText &text, int start, int &end)
{
    for (end--; end > start; end--)
        if (text.own_char(end) == ' ')
            break;
}

// What's said of the mission of a line of the list shown, broken into lines
extern "C" void __stdcall choose_mission(Dialog *window, int line)
{
    WideText text;
    WideText rest;
    WideText part;
    text.init();
    rest.init();
    RECT rect = window->control(DESCRIPTION)->screen_place;
    int mission;
    for (mission = 0; mission < g_mission_count; mission++)
        if (mission_state(g_mission_entries[mission]) == 0 && --line < 0)
            break;
    if (mission == g_chosen_mission) {
        rest.destroy();
        text.release();
        return;
    }
    ListControl *list = (ListControl *)window->control(DESCRIPTION);
    list->clear();
    rest.ref(&g_mission_entries[mission].text);
    int width = rect.right - g_looks[10]->width * 2 - rect.left;
    for (;;) {
        int end;
        while ((end = rest.find('\n', -1)) == 0) {
            ByteText none;
            WideText wide;
            WideText shown;
            none.make(g_empty_text);
            none.to_wide(&wide);
            shown.copy(&wide);
            list->add_last(shown.chars());
            shown.release();
            wide.destroy();
            none.destroy();
            move(rest, rest.middle(&part, 1, rest.buffer->length - 1), part);
        }
        if (end < 0)
            end = rest.buffer->length;
        if (!end)
            break;
        move(text, rest.left(&part, end), part);
        if (end < (int)rest.buffer->length)
            move(rest, rest.middle(&part, end + 1, rest.buffer->length - end - 1), part);
        else
            rest.assign(g_empty_wide_text);
        if (!text.buffer->length)
            continue;
        // About how many characters there are to a line (0 if they have no width)
        SIZE size = measure_text(text.chars(), 0, g_looks[2]->found_font_first(0), -1, 0);
        int most = (int)(__int64)((double)text.buffer->length * width / size.cx);
        for (unsigned start = 0; start < text.buffer->length; start = end + 1) {
            end = start + most;
            if (end < (int)text.buffer->length) {
                do {
                    if (text.own_char(end) == ' ')
                        break;
                    end++;
                } while (end < (int)text.buffer->length);
                while (width_of(text, start, end - start, g_looks[2]->found_font_first(0))
                       >= width)
                    one_word_less(text, start, end);
            } else {
                end = text.buffer->length;
                while (width_of(text, start, end - start, g_looks[2]->found_font(0)) >= width)
                    one_word_less(text, start, end);
            }
            list->add_last(text.middle(&part, start, end - start)->chars());
            part.destroy();
        }
    }
    g_mission_window_state |= MISSION_CHANGED;
    g_last_chosen_mission = g_chosen_mission;
    g_chosen_mission = mission;
    rest.destroy();
    text.release();
}
