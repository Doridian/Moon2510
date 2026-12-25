// Where a mission is chosen (0x66b6f0 to 0x66e430): the button over the base's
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
extern "C" BYTE DAT_00a3d358;           // bit 0: the button's window is let go of
extern "C" Dialog *DAT_00a3d35c;            // the button's window, or 0
static Dialog *const DAT_0073cb38 = 0;          // none
extern "C" int DAT_00a3d350;            // whether the variables were registered
extern "C" int DAT_00a3d354;
extern "C" const char DAT_00752440[];   // MissionDialog.EarthZ
extern "C" const char DAT_00752458[];   // MissionDialog.SphereZ
extern "C" float DAT_0075242c;          // how far the globe is,
extern "C" float DAT_00752430;          // and what's behind it
extern "C" int DAT_00752434;            // the mission chosen, by its index in the table, or -1
extern "C" int DAT_00752438;            // and the one before
extern "C" int DAT_0075243c;            // the answer to whether the mission ends (6: yes), or -1
extern "C" int DAT_00a3d39c;            // how far MISSION_FLASH is, 1 to 12
extern "C" DWORD DAT_00a3d344;          // its colour, the same in the four bytes
extern "C" int g_screen_width, g_screen_height;  // the screen's size
extern "C" RECT DAT_00a3d240;           // the compass' place
extern "C" Type_00752078 g_panels_shown;
extern "C" int g_game_state;            // the game's state: 3 and up, no game is shown
extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" int DAT_00746584;            // whether the controls have tips
extern "C" int DAT_009d092c;            // the meshes the campaign shows, by number: 8 and up the
                                        // others
extern "C" int DAT_009d0914;            // whether a mission can be chosen
extern "C" int g_computer_level;        // the computer players' level chosen
extern "C" int DAT_009d0940;            // whether every mission is shown
extern "C" const float g_pi;            // pi

extern "C" BYTE g_mouse_buttons;        // the mouse's buttons down: 2 the right one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" int DAT_00a3d348;            // where it was the tick before, in pixels
extern "C" int DAT_00a3d34c;
// The globe's angles, across and up or down; where MISSION_GLOBE_X and Y turn
// it to, and by how much a tick
extern "C" float DAT_00a3d390;
extern "C" float DAT_00a3d38c;
extern "C" float DAT_00a3d394;          // the first again
extern "C" float DAT_00a3d364;
extern "C" float DAT_00a3d36c;
extern "C" float DAT_00a3d360;
extern "C" float DAT_00a3d368;
// The mark's, the same way
extern "C" float DAT_00a3d370;
extern "C" float DAT_00a3d374;
extern "C" float DAT_00a3d380;
extern "C" float DAT_00a3d384;
extern "C" float DAT_00a3d378;
extern "C" float DAT_00a3d37c;

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit
extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" int __stdcall FUN_00465980(int mission);
extern "C" void __stdcall FUN_00572320(int mission);    // the mission chosen started
extern "C" void FUN_00572310();
extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);

extern "C" const char DAT_00752470[];   // translateEndMission
extern "C" const char DAT_00752484[];   // translateChooseMission
extern "C" const char DAT_00752564[];   // NEXMISSION1
extern "C" const char DAT_00752588[];   // NEXMISSIONS
extern "C" const char DAT_00752594[];   // NEXMISSION2
extern "C" const char DAT_0075249c[];   // NEXEND8
extern "C" const char DAT_007524a4[];   // NEXEND
extern "C" const char DAT_007524ac[];   // NEXSTARTG8
extern "C" const char DAT_007524b8[];   // NEXSTARTG
extern "C" const char DAT_007524c4[];   // NEXSTART8
extern "C" const char DAT_007524d0[];   // NEXSTART

extern "C" void __stdcall FUN_0066cc90(Dialog *window);             // the window filled
extern "C" void __stdcall choose_mission(Dialog *window, int line);         // a mission chosen
extern "C" void __stdcall move_globe(Dialog *window);               // the globe and the mark moved
extern "C" void __stdcall choose_mission_on_globe(Dialog *window);  // where they go

// A mission's state: 0 it can be chosen, 1 to 3 it's shown only, else it isn't
static __forceinline int mission_state(const MissionTableEntry &mission)
{
    if (DAT_009d0940) return 0;
    if (!(mission.field_c & 0xf)) {
        if ((mission.field_c & 0x30) == 0x30) return 0;
        return -1;
    }
    return mission.field_c & 0xf;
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
    __forceinline HeldMesh() : field_0(0) {}
    __forceinline ~HeldMesh()
    {
        if (field_0)
            field_0->release_reference();
    }
    // Another, whose reference it takes over
    __forceinline void take(const char *name) { take_mesh(field_0, name); }

    Mesh *field_0;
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
    window = window ? window->FUN_00626e10(style, rect, look_of(look)) : 0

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
    return DAT_00a3d240;
}

// The button's window forgotten
static __forceinline void clear_button_window()
{
    Dialog *none = DAT_0073cb38;
    if (DAT_00a3d35c)
        DAT_00a3d35c->give_up();
    DAT_00a3d35c = none;
}

// --- the statics ------------------------------------------------------------

extern "C" void FUN_0066b710()
{
    if (!(DAT_00a3d358 & 1)) {
        DAT_00a3d358 |= 1;
        if (DAT_00a3d35c)
            DAT_00a3d35c->give_up();
    }
}

extern "C" void FUN_0066b6f0()
{
    DAT_00a3d35c = DAT_0073cb38;
    FUN_0071e4c5(FUN_0066b710);
}

extern "C" void FUN_0066b750()
{
    Command command;
    DAT_00a3d354 = command.add_float(DAT_00752440, DAT_0075242c)
                       ->limits(0.0f, 50.0f)->add();
}

extern "C" void FUN_0066b7e0()
{
    Command command;
    DAT_00a3d350 = command.add_float(DAT_00752458, DAT_00752430)
                       ->limits(0.0f, 50.0f)->add();
}

// --- the button -------------------------------------------------------------

extern "C" int __stdcall FUN_0066b970(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_0066be30(Dialog *window, unsigned message, int id, int param);
extern "C" void FUN_0066c130();

// Every tick: the window opened once it's asked for, or the button shown.
// Whether the window is open
extern "C" int FUN_0066b870()
{
    if (g_game_state)
        return 0;
    if (g_mission_window_state & MISSION_OPEN) {
        if (!(g_mission_window_state & MISSION_WINDOW)) {
            RECT screen = { 0, 0, g_screen_width, g_screen_height };
            NEW_WINDOW(window, 0x10400801, &screen, 2);
            window->set_procedure(FUN_0066be30, 0, 1, 1);
            window->give_up();
            g_mission_window_state |= MISSION_WINDOW;
        }
        if (g_mission_window_state & MISSION_FLASH) {
            if (++DAT_00a3d39c > 12) {
                DAT_00a3d39c = 0;
                g_mission_window_state &= ~MISSION_FLASH;
            }
            DAT_00a3d344 = ((DAT_00a3d39c << 8 | DAT_00a3d39c) << 8 | DAT_00a3d39c) << 8
                | DAT_00a3d39c;
        }
        return 1;
    }
    FUN_0066c130();
    return 0;
}

extern "C" int __stdcall FUN_0066b970(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case 1: {
        RECT rect = { 0, 0, 0, 0 };
        Text text;
        rect = window->FUN_00629fb0();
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
        button->FUN_0062e490(0x90000000, &rect, window, 0, g_looks[62]);
        take_mesh(meshes[0], DAT_009d092c <= 7u ? DAT_007524d0 : DAT_007524c4);
        button->FUN_0062ec80(meshes, 0, 3.2f, 0.0f, 0.0f, 0.0f, g_pi * 0.5f);
        button->FUN_0062ed00(-0.1f, 0.0f, 0.0f);
        button = new_mesh_button();
        button->FUN_0062e490(0x90006000, &rect, window, BUTTON, g_looks[62]);
        take_mesh(meshes[0], g_mission_window_state & MISSION_CHOOSE
                           ? DAT_009d092c <= 7u ? DAT_007524b8 : DAT_007524ac
                           : DAT_009d092c <= 7u ? DAT_007524a4 : DAT_0075249c);
        button->FUN_0062ec80(meshes, 0, 3.2f, 0.0f, 0.0f, 0.0f, g_pi * 0.5f);
        if (DAT_00746584) {
            ControlTip *tip = new_tip();
            look_up_text(&text, g_mission_window_state & MISSION_CHOOSE ? DAT_00752484 : DAT_00752470);
            tip->FUN_0063a850(text.chars(), &rect, 1, 0, 0, 0);
            tip->field_70 = button;
            button->FUN_0062b4b0(tip);
        }
        Mesh **mesh = &meshes[9];
        for (int i = 9; i; i--) {         // the array's destructor
            --mesh;
            if (*mesh)
                (*mesh)->release_reference();
        }
        break;
    }
    case 0:
        if (id == BUTTON) {
            if (g_mission_window_state & MISSION_CHOOSE) {
                window->close(-1);
            } else if (g_mission_window_state & MISSION_END) {
                Text text;
                g_interface->FUN_004900c0(&text);
                DAT_0075243c = -1;
                show_message_box(text.chars(), 4, 0, &DAT_0075243c, 0, 0, 0);
            }
        }
        break;
    case 2: {
        if (g_mission_window_state & MISSION_CHOOSE) {
            g_mission_window_state = g_mission_window_state & ~MISSION_CHOOSE | MISSION_OPEN;
        } else if (g_mission_window_state & MISSION_END) {
            g_mission_window_state &= ~MISSION_END;
            if (DAT_009d0930[0] != -1)
                FUN_00465980(DAT_009d0930[0]);
            FUN_00572310();
        }
        DAT_00a3d39c = 0;
        DAT_00a3d344 = 0;
        Control *button = (Control *)window->control(BUTTON);
        if (button && button->field_5c)
            button->field_5c->FUN_0063aa60();
        clear_button_window();
        break;
    }
    case WM_TIMER:
        if (DAT_0075243c == IDYES && g_mission_window_state & MISSION_END) {
            window->close(-1);
            DAT_0075243c = -1;
        } else if (!(g_mission_window_state & (MISSION_CHOOSE | MISSION_END))) {
            window->close(-1);
        }
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}

extern "C" int __stdcall FUN_0066be30(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case 2:
        g_mission_window_state &= ~(MISSION_WINDOW | MISSION_OPEN);
        if (DAT_00752434 >= 0) {
            FUN_00572320(DAT_00752434);
            DAT_00752434 = -1;
        }
        if (g_mission_window_state & MISSION_PAUSED) {
            pause_game(!is_paused());
            g_mission_window_state &= ~MISSION_PAUSED;
        }
        DAT_00752434 = -1;
        break;
    case 1:
        FUN_0066cc90(window);
        if (!is_paused()) {
            g_mission_window_state |= MISSION_PAUSED;
            pause_game(!is_paused());
        }
        g_mission_window_state |= MISSION_OPEN;
        break;
    case 0:
        switch (id) {
        case PICKED: {
            MeshButton *globe = (MeshButton *)window->control(GLOBE);
            int line = 0;
            for (int i = 0; i < DAT_009d0920; i++) {
                if (globe->FUN_0062f1c0(i)) {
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
            for (i = 0; i < DAT_009d0920; i++)
                if (mission_state(g_mission_entries[i]) == 0 && --line < 0)
                    break;
            int level = ((ComboBox *)window->control(DIFFICULTY))->list->selection();
            g_computer_level = level;
            DAT_00752434 = i;
            window->close(-1);
            break;
        }
        case CANCEL:
            DAT_00752434 = -1;
            window->close(-1);
            break;
        }
        break;
    case 0x11:                          // a line of a list chosen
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
            DAT_00752434 = -1;
            window->close(-1);
        }
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}

extern "C" void FUN_0066c120()
{
    g_mission_window_state &= ~(MISSION_CHOOSE | MISSION_END);
}

// The button shown over the first view, once there's something to choose or
// to end
extern "C" void FUN_0066c130()
{
    int shown = 0;
    DWORD bits = 0;
    if (DAT_009d0914) {
        if (!(g_mission_window_state & MISSION_CHOOSE) && (!g_interface || !DAT_00781454)) {
            bits = MISSION_CHOOSE;
            shown = 1;
        }
    } else if (g_mission_window_state & MISSION_CHOOSE) {
        g_mission_window_state &= ~MISSION_CHOOSE;
    }
    if (g_current_level->mission->field_7c & 1) {
        if (!(g_mission_window_state & MISSION_END) && (!g_interface || !DAT_00781454)) {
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
        take_window(DAT_00a3d35c, window);
        DAT_00a3d35c->set_procedure(FUN_0066b970, 0, 0, 0);
        LS_0067c2f0(DAT_00a3d35c);
    }
}

// The button moved as the views change: hidden, or made again when it's
// another size. Whether it's shown, and whether it's the base that is
extern "C" void __stdcall FUN_0066c290(int shown, int base)
{
    if (!DAT_00a3d35c || !DAT_00a3d35c->FUN_00546c50_s3())
        return;
    if (shown && !(g_mission_window_state & MISSION_END && base) && !(g_mission_window_state & MISSION_CHOOSE && !base)) {
        RECT rect = button_place();
        if (width(DAT_00a3d35c->FUN_00629fb0()) != width(rect)) {
            DWORD bits = g_mission_window_state;
            g_mission_window_state &= ~(MISSION_CHOOSE | MISSION_END);
            DAT_00a3d35c->close(-1);
            clear_button_window();
            g_mission_window_state = bits;
            if (g_panels_shown.bits & 0x80000) {
                int tall = rect.bottom - rect.top;
                rect.top = rect.bottom;
                rect.bottom += tall;
            }
            NEW_WINDOW(window, 0x10400101, &rect, 62);
            take_window(DAT_00a3d35c, window);
            DAT_00a3d35c->set_procedure(FUN_0066b970, 0, 0, 0);
            LS_0067c2f0(DAT_00a3d35c);
        } else {
            if (g_panels_shown.bits & 0x80000) {
                rect.top = rect.bottom;
                rect.bottom += width(rect);
            }
            DAT_00a3d35c->FUN_00629d30(rect.left, rect.top, 0);
        }
        return;
    }
    g_mission_window_state &= ~(MISSION_CHOOSE | MISSION_END);
    DAT_00a3d35c->close(-1);
    Dialog *none = DAT_0073cb38;
    if (DAT_00a3d35c)
        DAT_00a3d35c->release_reference();
    DAT_00a3d35c = none;
}

// --- the globe --------------------------------------------------------------

// How the globe and what's behind it are turned, and looked at from
#define TURN(id, far, up)                                                                          \
    globe = (MeshButton *)window->control(id);                                                     \
    globe->FUN_0062ed50(0, far, 0.0f, up, DAT_00a3d390, g_pi * 0.5f - DAT_00a3d38c)
#define TURN_SPACE() TURN(SPACE, DAT_00752430, -0.3f)
#define TURN_GLOBE() TURN(GLOBE, DAT_0075242c, 0.0f)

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
    globe->FUN_0062edc0(&a, &b, &c);
    a -= 0.005f;
    if (a < 0.0f)
        a += g_pi * 2;
    globe->FUN_0062ed90(a, b, c);
    if (g_mouse_buttons & 2) {          // turned with the right button
        RECT rect = { 0, 0, 0, 0 };
        rect = window->control(GLOBE)->screen_place;
        int x = g_mouse_position / 8;
        int y = DAT_00a3d534 / 8;
        POINT mouse = { x, y };
        if (PtInRect(&rect, mouse)) {
            x -= DAT_00a3d348;
            y -= DAT_00a3d34c;
            KeptFloat turn = x * g_pi * (1.0f / 600);
            DAT_00a3d390 += turn;
            DAT_00a3d394 += turn;
            DAT_00a3d38c += y * g_pi * (1.0f / 600);
            if (DAT_00a3d38c < g_pi * -0.25f)
                DAT_00a3d38c = g_pi * -0.25f;
            else if (DAT_00a3d38c > g_pi * 0.25f)
                DAT_00a3d38c = g_pi * 0.25f;
            wrap(DAT_00a3d394);
            wrap(DAT_00a3d390);
            TURN_SPACE();
            TURN_GLOBE();
            g_mouse_position = DAT_00a3d348 * 8;
            DAT_00a3d534 = DAT_00a3d34c * 8;
        }
    }
    if (g_mission_window_state & MISSION_MARK_X) {
        KeptFloat across = DAT_00a3d370;
        across += DAT_00a3d378;
        DAT_00a3d370 = across;
        wrap(DAT_00a3d370);
        if (fabs(DAT_00a3d380 - DAT_00a3d370) < 0.2f + 0.05f) {
            DAT_00a3d370 = DAT_00a3d380;
            g_mission_window_state &= ~MISSION_MARK_X;
        }
        globe = (MeshButton *)window->control(GLOBE);
        globe->FUN_0062f230(MARK, DAT_00a3d370, DAT_00a3d374, 0.0f);
        if (!(g_mission_window_state & (MISSION_MARK_X | MISSION_MARK_Y)))
            g_mission_window_state |= MISSION_FLASH;
    }
    if (g_mission_window_state & MISSION_MARK_Y) {
        DAT_00a3d374 += DAT_00a3d37c;
        if (fabs(DAT_00a3d384 - DAT_00a3d374) < 0.2f + 0.05f) {
            DAT_00a3d374 = DAT_00a3d384;
            g_mission_window_state &= ~MISSION_MARK_Y;
        }
        globe = (MeshButton *)window->control(GLOBE);
        globe->FUN_0062f230(MARK, DAT_00a3d370, DAT_00a3d374, 0.0f);
        if (!(g_mission_window_state & (MISSION_MARK_X | MISSION_MARK_Y)))
            g_mission_window_state |= MISSION_FLASH;
    }
    if (g_mission_window_state & MISSION_GLOBE_X) {
        DAT_00a3d390 += DAT_00a3d360;
        DAT_00a3d394 += DAT_00a3d360;
        wrap(DAT_00a3d390);
        if (fabs(DAT_00a3d390 - DAT_00a3d364) < 0.2f + 0.05f) {
            DAT_00a3d390 = DAT_00a3d364;
            DAT_00a3d394 = DAT_00a3d390;
            g_mission_window_state &= ~MISSION_GLOBE_X;
        }
        TURN_GLOBE();
        TURN_SPACE();
    }
    if (g_mission_window_state & MISSION_GLOBE_Y) {
        DAT_00a3d38c += DAT_00a3d368;
        if (fabs(DAT_00a3d38c - DAT_00a3d36c) < 0.2f + 0.05f) {
            DAT_00a3d38c = DAT_00a3d36c;
            g_mission_window_state &= ~MISSION_GLOBE_Y;
        }
        TURN_SPACE();
        TURN_GLOBE();
    }
    DAT_00a3d348 = g_mouse_position / 8;
    DAT_00a3d34c = DAT_00a3d534 / 8;
}

extern "C" void __stdcall choose_mission_on_globe(Dialog *window)
{
    KeptFloat x = g_pi * 2 - g_mission_entries[DAT_00752434].field_14 * g_pi * (1.0f / 180);
    float y = g_mission_entries[DAT_00752434].field_18 * g_pi * (1.0f / 180);
    if (x >= g_pi * 2)
        x -= g_pi * 2;
    else if (x < 0.0f)
        x += g_pi * 2;
    DAT_00a3d378 = DAT_00a3d380 = x;
    DAT_00a3d37c = DAT_00a3d384 = y;
    MeshButton *globe = (MeshButton *)window->control(GLOBE);
    HeldMesh old;
    HeldMesh chosen;
    chosen.take(DAT_00752594);
    globe->FUN_0062f060(DAT_00752434);
    globe->FUN_0062ee60(DAT_00752434, chosen.field_0, x, y, 0.0f, 0.0f, 0.0f, 0.0f);
    if (DAT_00752438 < 0) {
        HeldMesh mark;
        mark.take(DAT_00752588);
        globe->FUN_0062ee60(MARK, mark.field_0, x, y, 0.0f, 0.0f, 0.0f, 0.0f);
        DAT_00a3d370 = x;
        DAT_00a3d374 = y;
        g_mission_window_state |= MISSION_FLASH;
        DAT_00a3d344 = 0x1010101;
        DAT_00a3d39c = 1;
    } else {
        globe->FUN_0062f060(DAT_00752438);
        old.take(DAT_00752564);
        globe->FUN_0062ee60(DAT_00752438, old.field_0,
                            g_pi * 2
                                - g_mission_entries[DAT_00752438].field_14 * g_pi * (1.0f / 180),
                            g_mission_entries[DAT_00752438].field_18 * g_pi * (1.0f / 180), 0.0f,
                            0.0f, 0.0f, 0.0f);
        // Ten steps, the shorter way round
        double across = DAT_00a3d378 - DAT_00a3d370;
        double down = DAT_00a3d37c - DAT_00a3d374;
        if (across > g_pi)
            across -= g_pi * 2;
        else if (across < -g_pi)
            across += g_pi * 2;
        DAT_00a3d378 = (float)(across * 0.1f);
        DAT_00a3d37c = (float)(down * 0.1f);
        g_mission_window_state = g_mission_window_state & ~MISSION_FLASH | MISSION_MARK_X | MISSION_MARK_Y;
        DAT_00a3d344 = 0x1010101;
        DAT_00a3d39c = 1;
    }

    // Where the globe turns to
    float a, b, c;
    globe->FUN_0062edc0(&a, &b, &c);
    a = DAT_00a3d380 + a;
    b = DAT_00a3d384 + b;
    if (a > g_pi * 2)
        a -= g_pi * 2;
    else if (a < 0.0f)
        a += g_pi * 2;
    a += g_pi;
    DAT_00a3d364 = a;
    a -= DAT_00a3d390;
    if (b < g_pi * -0.25f)
        b = g_pi * -0.25f;
    else if (b > g_pi * 0.25f)
        b = g_pi * 0.25f;
    DAT_00a3d36c = b;
    b -= DAT_00a3d38c;
    if (a > g_pi)
        a -= g_pi * 2;
    else if (a < -g_pi)
        a += g_pi * 2;
    DAT_00a3d368 = 0.0f;
    DAT_00a3d360 = 0.0f;
    if (a > g_pi * 0.25f || a < g_pi * -0.25f) {
        DAT_00a3d360 = 0.2f;
        g_mission_window_state |= MISSION_GLOBE_X;
        if (a <= 0.0f)
            DAT_00a3d360 = -0.2f;
        if (DAT_00a3d364 > g_pi * 2)
            DAT_00a3d364 -= g_pi * 2;
        else if (DAT_00a3d364 < g_pi * -2.0f)
            DAT_00a3d364 += g_pi * 2;
    } else {
        DAT_00a3d364 = DAT_00a3d390;
    }
    if (b > g_pi * 0.125f || b < g_pi * -0.125f) {
        DAT_00a3d368 = 0.2f;
        g_mission_window_state |= MISSION_GLOBE_Y;
        if (b <= 0.0f)
            DAT_00a3d368 = -0.2f;
    } else {
        DAT_00a3d36c = DAT_00a3d38c;
    }
    g_mission_window_state &= ~MISSION_CHANGED;
}

// --- the window filled ------------------------------------------------------

extern "C" HINSTANCE g_instance;        // the program's texts
extern "C" int g_missions_to_choose;    // how many missions can be chosen
extern "C" const char DAT_00752528[];   // translateAIPlayerEasy
extern "C" const char DAT_00752510[];   // translateAIPlayerMedium
extern "C" const char DAT_007524f8[];   // translateAIPlayerHard
extern "C" const char DAT_007524dc[];   // translateDialogButtonCancel
extern "C" const char DAT_0075257c[];   // NEXSPACE1
extern "C" const char DAT_00752570[];   // NEXSPACE2
extern "C" const char DAT_00752558[];   // NEXMISSION3
extern "C" const char DAT_0075254c[];   // NEXMISSION4
extern "C" const char DAT_00752540[];   // NEXMISSION5
extern "C" const char g_empty_text[];   // ""
extern "C" const WCHAR g_empty_wide_text[];  // ""
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...);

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
    levels.LS_00718670();
    look_up_text(&words, DAT_00752528);
    levels.add(words.chars());
    look_up_text(&words, DAT_00752510);
    levels.add(words.chars());
    look_up_text(&words, DAT_007524f8);
    levels.add(words.chars());

    // The frame, in the middle and as far from the bottom as from the sides
    rect = window->FUN_00629fb0();
    int width = ACROSS(600);
    int height = DOWN(120);
    rect.left = (rect.right - width) / 2;
    rect.top = rect.bottom - height - rect.left;
    rect.right = width + rect.left;
    rect.bottom = rect.top + height;
    TextControl *frame = (TextControl *)allocate_cleared(sizeof *frame);
    frame = frame ? frame->construct() : 0;
    frame->LS_00638770(g_empty_text, 0x90000000, &rect, window, 0, g_looks[0]);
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
    new_list()->FUN_006323a0(0x90004c44, &place, window, DESCRIPTION, 0);
    place.left = place.right + 3;
    place.right = rect.right;
    look_up_text(&words, DAT_00752484);
    ListControl *missions = new_list();
    missions->FUN_006323a0(0x90000400, &place, window, MISSIONS, 0);

    place.top = place.bottom + 3;
    place.bottom = rect.bottom + line * 3;
    int third = (place.right - place.left) / 3;
    place.left = third + rect.left;
    place.right = third + place.left;
    ComboBox *difficulty = (ComboBox *)allocate_cleared(sizeof *difficulty);
    difficulty = difficulty ? difficulty->construct() : 0;
    difficulty->FUN_00638060(0x90000003, &place, window, DIFFICULTY, 0);
    difficulty->list->FUN_00635070((LSClass_00759cf0 *)&levels);
    difficulty->select_line(g_computer_level > 2 ? 2 : g_computer_level);

    place.bottom = rect.bottom;
    place.left = place.right + 3;
    place.right = rect.right - third * 2 - 3;
    new_button()->LS_00639810(words.chars(), 0x90000000, &place, window, CHOOSE, 0);
    place.left = place.right + 3;
    place.right = rect.right - third;
    Button *cancel = new_button();
    look_up_text(&words, DAT_007524dc);
    cancel->LS_00639810(words.chars(), 0x90000000, &place, window, CANCEL, 0);

    int count = 0;
    for (int i = 0; i < DAT_009d0920; i++)
        if (mission_state(g_mission_entries[i]) == 0) {
            set_name(name, g_mission_entries[i].FUN_00570e80());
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

extern "C" void __stdcall FUN_0066cc90(Dialog *window)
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
    rect = window->FUN_00629fb0();
    MeshButton *button = new_mesh_button();
    button->FUN_0062e490(0x90004000, &rect, window, SPACE, g_looks[62]);
    meshes[0].take(DAT_009d092c <= 7u ? DAT_0075257c : DAT_00752570);
    button->FUN_0062ec80(&meshes[0].field_0, 0, DAT_00752430, 0.0f, -0.3f, DAT_00a3d390,
                         g_pi * 0.5f - DAT_00a3d38c);
    button->FUN_0062ed90(0.0f, 0.0f, 0.0f);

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
    int number = DAT_009d092c;
    if (number < 1 || number > 8)
        number = 1;
    load_text(format, 0x1203, buffer);
    format_bytes(&name, format.buffer->text, number);
    button = new_mesh_button();
    button->FUN_0062e490(0x90004000, &place, window, GLOBE, g_looks[62]);
    meshes[0].take(name.buffer->text);
    button->FUN_0062ec80(&meshes[0].field_0, 0, DAT_0075242c, 0.0f, 0.0f, DAT_00a3d390,
                         g_pi * 0.5f - DAT_00a3d38c);
    button->FUN_0062ed90(0.0f, 0.0f, 0.0f);
    load_text(format, 0x1204, buffer);
    format_bytes(&name, format.buffer->text, number);
    button = new_mesh_button();
    button->FUN_0062e490(0x90006000, &place, window, PICKED, g_looks[62]);
    meshes[0].take(name.buffer->text);
    button->FUN_0062ec80(&meshes[0].field_0, 0, DAT_0075242c - 0.2f, 0.0f, 0.0f, 0.0f,
                         g_pi * 0.5f);

    // A mark for each mission
    {
        HeldMesh marks[4];
        marks[0].take(DAT_00752564);
        marks[1].take(DAT_00752558);
        marks[2].take(DAT_0075254c);
        marks[3].take(DAT_00752540);
        MeshButton *globe = (MeshButton *)window->control(GLOBE);
        for (int i = 0; i < DAT_009d0920; i++) {
            int mark;
            switch (mission_state(g_mission_entries[i])) {
            case 0: mark = 0; break;
            case 1: mark = 3; break;
            case 2: mark = 1; break;
            case 3: mark = 2; break;
            default: continue;
            }
            globe->FUN_0062ee60(i, marks[mark].field_0,
                                g_pi * 2
                                    - g_mission_entries[i].field_14 * g_pi * (1.0f / 180),
                                g_mission_entries[i].field_18 * g_pi * (1.0f / 180), 0.0f,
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
    for (mission = 0; mission < DAT_009d0920; mission++)
        if (mission_state(g_mission_entries[mission]) == 0 && --line < 0)
            break;
    if (mission == DAT_00752434) {
        rest.destroy();
        text.release();
        return;
    }
    ListControl *list = (ListControl *)window->control(DESCRIPTION);
    list->clear();
    rest.ref(&g_mission_entries[mission].field_8);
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
    DAT_00752438 = DAT_00752434;
    DAT_00752434 = mission;
    rest.destroy();
    text.release();
}
