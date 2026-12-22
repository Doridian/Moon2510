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
#include "view.h"
#include "views.h"
#include "widgets.h"

// DAT_00a3d388's bits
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

extern "C" DWORD DAT_00a3d388;          // the bits above
extern "C" BYTE DAT_00a3d358;           // bit 0: the button's window is let go of
extern "C" Class_0073b1bc *DAT_00a3d35c;    // the button's window, or 0
static Class_0073b1bc *const DAT_0073cb38 = 0;  // none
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
extern "C" int DAT_00a3d238, DAT_00a3d23c;      // the screen's size
extern "C" RECT DAT_00a3d240;           // the place of what's drawn
extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00745420;            // the game's state: 3 and up, no game is shown
extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" int DAT_00746584;            // whether the controls have tips
extern "C" int DAT_009d092c;            // the meshes the campaign shows, by number: 8 and up the
                                        // others
extern "C" int DAT_009d0914;            // whether a mission can be chosen
extern "C" int DAT_009d0910;            // the computer players' level chosen
extern "C" int DAT_009d0940;            // whether every mission is shown
extern "C" const float DAT_0073d12c;    // pi

extern "C" BYTE DAT_00a3d520;           // the mouse's buttons down: 2 the right one
extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel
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
extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" int __stdcall FUN_00465980(int mission);
extern "C" void __stdcall FUN_00572320(int mission);    // the mission chosen started
extern "C" void FUN_00572310();
extern "C" int __stdcall FUN_00629760(Class_0073b1bc *window, unsigned message, int id, int param);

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

extern "C" void __stdcall FUN_0066cc90(Class_0073b1bc *window);     // the window filled
extern "C" void __stdcall FUN_0066d2a0(Class_0073b1bc *window, int line);   // a mission chosen
extern "C" void __stdcall FUN_0066d960(Class_0073b1bc *window);     // the globe and the mark moved
extern "C" void __stdcall FUN_0066dfa0(Class_0073b1bc *window);     // where they go

// A mission's state: 0 it can be chosen, 1 to 3 it's shown only, else it isn't
static __forceinline int mission_state(const Type_005718c0 &mission)
{
    if (DAT_009d0940) return 0;
    if (!(mission.field_c & 0xf)) {
        if ((mission.field_c & 0x30) == 0x30) return 0;
        return -1;
    }
    return mission.field_c & 0xf;
}

// A mesh by its name, in place of the one in a slot
static __forceinline void take_mesh(Class_0073ae94 *&slot, const char *name)
{
    Class_0073ae94 *mesh = FUN_005ef7a0(name);
    if (slot)
        slot->FUN_005efa20();
    slot = mesh;
}

// A mesh held
struct HeldMesh {
    __forceinline HeldMesh() : field_0(0) {}
    __forceinline ~HeldMesh()
    {
        if (field_0)
            field_0->FUN_005efa20();
    }
    // Another, whose reference it takes over
    __forceinline void take(const char *name) { take_mesh(field_0, name); }

    Class_0073ae94 *field_0;
};

static __forceinline Class_0073bd58 *new_mesh_button()
{
    Class_0073bd58 *button = (Class_0073bd58 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062e270() : 0;
}

// A look by its number
static __forceinline Class_0073c898 *look_of(int look)
{
    return DAT_00a3d2ec[look];
}

// A window made, in the look of a number
#define NEW_WINDOW(window, style, rect, look)                                                      \
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);                       \
    window = window ? window->FUN_00626e10(style, rect, look_of(look)) : 0

static __forceinline Class_0073c668 *new_tip()
{
    Class_0073c668 *tip = (Class_0073c668 *)FUN_006f32e0(sizeof *tip);
    return tip ? tip->FUN_0063a730() : 0;
}

// A new window in a slot, which takes over its reference
static __forceinline void take_window(Class_0073b1bc *&slot, Class_0073b1bc *window)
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
    Class_0073b1bc *none = DAT_0073cb38;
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
    DAT_00a3d354 = command.FUN_006f0430(DAT_00752440, DAT_0075242c)
                       ->FUN_006f1410(0.0f, 50.0f)->FUN_006f1480();
}

extern "C" void FUN_0066b7e0()
{
    Command command;
    DAT_00a3d350 = command.FUN_006f0430(DAT_00752458, DAT_00752430)
                       ->FUN_006f1410(0.0f, 50.0f)->FUN_006f1480();
}

// --- the button -------------------------------------------------------------

extern "C" int __stdcall FUN_0066b970(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_0066be30(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" void FUN_0066c130();

// Every tick: the window opened once it's asked for, or the button shown.
// Whether the window is open
extern "C" int FUN_0066b870()
{
    if (DAT_00745420)
        return 0;
    if (DAT_00a3d388 & MISSION_OPEN) {
        if (!(DAT_00a3d388 & MISSION_WINDOW)) {
            RECT screen = { 0, 0, DAT_00a3d238, DAT_00a3d23c };
            NEW_WINDOW(window, 0x10400801, &screen, 2);
            window->FUN_00629420(FUN_0066be30, 0, 1, 1);
            window->give_up();
            DAT_00a3d388 |= MISSION_WINDOW;
        }
        if (DAT_00a3d388 & MISSION_FLASH) {
            if (++DAT_00a3d39c > 12) {
                DAT_00a3d39c = 0;
                DAT_00a3d388 &= ~MISSION_FLASH;
            }
            DAT_00a3d344 = ((DAT_00a3d39c << 8 | DAT_00a3d39c) << 8 | DAT_00a3d39c) << 8
                | DAT_00a3d39c;
        }
        return 1;
    }
    FUN_0066c130();
    return 0;
}

extern "C" int __stdcall FUN_0066b970(Class_0073b1bc *window, unsigned message, int id, int param)
{
    switch (message) {
    case 1: {
        RECT rect = { 0, 0, 0, 0 };
        Text text;
        rect = window->FUN_00629fb0();
        // Square, without the borders of the look
        RECT piece = DAT_00a3d2ec[0]->freed_piece(0, 1);
        rect.top += piece.bottom - piece.top;
        piece = DAT_00a3d2ec[0]->freed_piece(0, 2);
        rect.bottom += piece.top - piece.bottom;
        piece = DAT_00a3d2ec[0]->freed_piece(0, 4);
        rect.right += piece.left - piece.right;
        rect.left = rect.right - rect.bottom + rect.top;
        Class_0073bd58 *button = new_mesh_button();
        Class_0073ae94 *meshes[9];
        memset(meshes, 0, sizeof meshes);
        button->FUN_0062e490(0x90000000, &rect, window, 0, DAT_00a3d2ec[62]);
        take_mesh(meshes[0], DAT_009d092c <= 7u ? DAT_007524d0 : DAT_007524c4);
        button->FUN_0062ec80(meshes, 0, 3.2f, 0.0f, 0.0f, 0.0f, DAT_0073d12c * 0.5f);
        button->FUN_0062ed00(-0.1f, 0.0f, 0.0f);
        button = new_mesh_button();
        button->FUN_0062e490(0x90006000, &rect, window, BUTTON, DAT_00a3d2ec[62]);
        take_mesh(meshes[0], DAT_00a3d388 & MISSION_CHOOSE
                           ? DAT_009d092c <= 7u ? DAT_007524b8 : DAT_007524ac
                           : DAT_009d092c <= 7u ? DAT_007524a4 : DAT_0075249c);
        button->FUN_0062ec80(meshes, 0, 3.2f, 0.0f, 0.0f, 0.0f, DAT_0073d12c * 0.5f);
        if (DAT_00746584) {
            Class_0073c668 *tip = new_tip();
            look_up_text(&text, DAT_00a3d388 & MISSION_CHOOSE ? DAT_00752484 : DAT_00752470);
            tip->FUN_0063a850(text.chars(), &rect, 1, 0, 0, 0);
            tip->field_70 = button;
            button->FUN_0062b4b0(tip);
        }
        Class_0073ae94 **mesh = &meshes[9];
        for (int i = 9; i; i--) {         // the array's destructor
            --mesh;
            if (*mesh)
                (*mesh)->FUN_005efa20();
        }
        break;
    }
    case 0:
        if (id == BUTTON) {
            if (DAT_00a3d388 & MISSION_CHOOSE) {
                window->FUN_006278e0(-1);
            } else if (DAT_00a3d388 & MISSION_END) {
                Text text;
                DAT_00767a68->FUN_004900c0(&text);
                DAT_0075243c = -1;
                FUN_006279d0(text.chars(), 4, 0, &DAT_0075243c, 0, 0, 0);
            }
        }
        break;
    case 2: {
        if (DAT_00a3d388 & MISSION_CHOOSE) {
            DAT_00a3d388 = DAT_00a3d388 & ~MISSION_CHOOSE | MISSION_OPEN;
        } else if (DAT_00a3d388 & MISSION_END) {
            DAT_00a3d388 &= ~MISSION_END;
            if (DAT_009d0930[0] != -1)
                FUN_00465980(DAT_009d0930[0]);
            FUN_00572310();
        }
        DAT_00a3d39c = 0;
        DAT_00a3d344 = 0;
        Class_0073badc *button = (Class_0073badc *)window->FUN_0062a140(BUTTON);
        if (button && button->field_5c)
            button->field_5c->FUN_0063aa60();
        clear_button_window();
        break;
    }
    case WM_TIMER:
        if (DAT_0075243c == IDYES && DAT_00a3d388 & MISSION_END) {
            window->FUN_006278e0(-1);
            DAT_0075243c = -1;
        } else if (!(DAT_00a3d388 & (MISSION_CHOOSE | MISSION_END))) {
            window->FUN_006278e0(-1);
        }
        break;
    }
    return FUN_00629760(window, message, id, param);
}

extern "C" int __stdcall FUN_0066be30(Class_0073b1bc *window, unsigned message, int id, int param)
{
    switch (message) {
    case 2:
        DAT_00a3d388 &= ~(MISSION_WINDOW | MISSION_OPEN);
        if (DAT_00752434 >= 0) {
            FUN_00572320(DAT_00752434);
            DAT_00752434 = -1;
        }
        if (DAT_00a3d388 & MISSION_PAUSED) {
            FUN_00652db0(!FUN_0040b030());
            DAT_00a3d388 &= ~MISSION_PAUSED;
        }
        DAT_00752434 = -1;
        break;
    case 1:
        FUN_0066cc90(window);
        if (!FUN_0040b030()) {
            DAT_00a3d388 |= MISSION_PAUSED;
            FUN_00652db0(!FUN_0040b030());
        }
        DAT_00a3d388 |= MISSION_OPEN;
        break;
    case 0:
        switch (id) {
        case PICKED: {
            Class_0073bd58 *globe = (Class_0073bd58 *)window->FUN_0062a140(GLOBE);
            int line = 0;
            for (int i = 0; i < DAT_009d0920; i++) {
                if (globe->FUN_0062f1c0(i)) {
                    if (mission_state(DAT_009d091c[i]) == 0) {
                        ((Class_0073b8b0 *)window->FUN_0062a140(MISSIONS))->FUN_00634dc0(line);
                        FUN_0066d2a0(window, line);
                    }
                    break;
                }
                if (mission_state(DAT_009d091c[i]) == 0)
                    line++;
            }
            break;
        }
        case CHOOSE: {
            int chosen = ((Class_0073b8b0 *)window->FUN_0062a140(MISSIONS))->chosen();
            if (chosen < 0)
                break;
            int line = chosen;
            int i;
            for (i = 0; i < DAT_009d0920; i++)
                if (mission_state(DAT_009d091c[i]) == 0 && --line < 0)
                    break;
            int level = ((Class_0073b744 *)window->FUN_0062a140(DIFFICULTY))->field_6c->selection();
            DAT_009d0910 = level;
            DAT_00752434 = i;
            window->FUN_006278e0(-1);
            break;
        }
        case CANCEL:
            DAT_00752434 = -1;
            window->FUN_006278e0(-1);
            break;
        }
        break;
    case 0x11:                          // a line of a list chosen
        if (id == MISSIONS)
            FUN_0066d2a0(window, param);
        break;
    case WM_TIMER:
        if (DAT_00a3d388 & MISSION_OPEN) {
            if (DAT_00a3d388 & MISSION_CHANGED)
                FUN_0066dfa0(window);
            FUN_0066d960(window);
        } else {
            window->FUN_006278e0(-1);
        }
        break;
    case WM_KEYDOWN:
        if (id == 0 && (BYTE)param == VK_ESCAPE) {
            DAT_00752434 = -1;
            window->FUN_006278e0(-1);
        }
        break;
    }
    return FUN_00629760(window, message, id, param);
}

extern "C" void FUN_0066c120()
{
    DAT_00a3d388 &= ~(MISSION_CHOOSE | MISSION_END);
}

// The button shown over the first view, once there's something to choose or
// to end
extern "C" void FUN_0066c130()
{
    int shown = 0;
    DWORD bits = 0;
    if (DAT_009d0914) {
        if (!(DAT_00a3d388 & MISSION_CHOOSE) && (!DAT_00767a68 || !DAT_00781454)) {
            bits = MISSION_CHOOSE;
            shown = 1;
        }
    } else if (DAT_00a3d388 & MISSION_CHOOSE) {
        DAT_00a3d388 &= ~MISSION_CHOOSE;
    }
    if (DAT_00767abc->field_20->field_7c & 1) {
        if (!(DAT_00a3d388 & MISSION_END) && (!DAT_00767a68 || !DAT_00781454)) {
            bits = MISSION_END;
            shown = 1;
        }
    } else if (DAT_00a3d388 & MISSION_END) {
        DAT_00a3d388 &= ~MISSION_END;
    }
    if (shown && current_view() == DAT_00a3d22c[0]) {
        DAT_00a3d388 |= bits;
        RECT rect = button_place();
        if (DAT_00752078.bits & 0x80000) {
            int tall = rect.bottom - rect.top;
            rect.top = rect.bottom;
            rect.bottom += tall;
        }
        NEW_WINDOW(window, 0x10400101, &rect, 62);
        take_window(DAT_00a3d35c, window);
        DAT_00a3d35c->FUN_00629420(FUN_0066b970, 0, 0, 0);
        LS_0067c2f0(DAT_00a3d35c);
    }
}

// The button moved as the views change: hidden, or made again when it's
// another size. Whether it's shown, and whether it's the base that is
extern "C" void __stdcall FUN_0066c290(int shown, int base)
{
    if (!DAT_00a3d35c || !DAT_00a3d35c->FUN_00546c50_s3())
        return;
    if (shown && !(DAT_00a3d388 & MISSION_END && base) && !(DAT_00a3d388 & MISSION_CHOOSE && !base)) {
        RECT rect = button_place();
        if (width(DAT_00a3d35c->FUN_00629fb0()) != width(rect)) {
            DWORD bits = DAT_00a3d388;
            DAT_00a3d388 &= ~(MISSION_CHOOSE | MISSION_END);
            DAT_00a3d35c->FUN_006278e0(-1);
            clear_button_window();
            DAT_00a3d388 = bits;
            if (DAT_00752078.bits & 0x80000) {
                int tall = rect.bottom - rect.top;
                rect.top = rect.bottom;
                rect.bottom += tall;
            }
            NEW_WINDOW(window, 0x10400101, &rect, 62);
            take_window(DAT_00a3d35c, window);
            DAT_00a3d35c->FUN_00629420(FUN_0066b970, 0, 0, 0);
            LS_0067c2f0(DAT_00a3d35c);
        } else {
            if (DAT_00752078.bits & 0x80000) {
                rect.top = rect.bottom;
                rect.bottom += width(rect);
            }
            DAT_00a3d35c->FUN_00629d30(rect.left, rect.top, 0);
        }
        return;
    }
    DAT_00a3d388 &= ~(MISSION_CHOOSE | MISSION_END);
    DAT_00a3d35c->FUN_006278e0(-1);
    Class_0073b1bc *none = DAT_0073cb38;
    if (DAT_00a3d35c)
        DAT_00a3d35c->FUN_00462c20();
    DAT_00a3d35c = none;
}

// --- the globe --------------------------------------------------------------

// How the globe and what's behind it are turned, and looked at from
#define TURN(id, far, up)                                                                          \
    globe = (Class_0073bd58 *)window->FUN_0062a140(id);                                            \
    globe->FUN_0062ed50(0, far, 0.0f, up, DAT_00a3d390, DAT_0073d12c * 0.5f - DAT_00a3d38c)
#define TURN_SPACE() TURN(SPACE, DAT_00752430, -0.3f)
#define TURN_GLOBE() TURN(GLOBE, DAT_0075242c, 0.0f)

// An angle between 0 and a whole turn
static __forceinline void wrap(float &angle)
{
    if (angle >= DAT_0073d12c * 2)
        angle -= DAT_0073d12c * 2;
    else if (angle < 0.0f)
        angle += DAT_0073d12c * 2;
}

extern "C" void __stdcall FUN_0066d960(Class_0073b1bc *window)
{
    Class_0073bd58 *globe = (Class_0073bd58 *)window->FUN_0062a140(GLOBE);
    float a, b, c;
    globe->FUN_0062edc0(&a, &b, &c);
    a -= 0.005f;
    if (a < 0.0f)
        a += DAT_0073d12c * 2;
    globe->FUN_0062ed90(a, b, c);
    if (DAT_00a3d520 & 2) {             // turned with the right button
        RECT rect = { 0, 0, 0, 0 };
        rect = window->FUN_0062a140(GLOBE)->field_20;
        int x = DAT_00a3d530 / 8;
        int y = DAT_00a3d534 / 8;
        POINT mouse = { x, y };
        if (PtInRect(&rect, mouse)) {
            x -= DAT_00a3d348;
            y -= DAT_00a3d34c;
            float turn = x * DAT_0073d12c * (1.0f / 600);
            DAT_00a3d390 += turn;
            DAT_00a3d394 += turn;
            DAT_00a3d38c += y * DAT_0073d12c * (1.0f / 600);
            if (DAT_00a3d38c < DAT_0073d12c * -0.25f)
                DAT_00a3d38c = DAT_0073d12c * -0.25f;
            else if (DAT_00a3d38c > DAT_0073d12c * 0.25f)
                DAT_00a3d38c = DAT_0073d12c * 0.25f;
            wrap(DAT_00a3d394);
            wrap(DAT_00a3d390);
            TURN_SPACE();
            TURN_GLOBE();
            DAT_00a3d530 = DAT_00a3d348 * 8;
            DAT_00a3d534 = DAT_00a3d34c * 8;
        }
    }
    if (DAT_00a3d388 & MISSION_MARK_X) {
        float across = DAT_00a3d370;
        across += DAT_00a3d378;
        DAT_00a3d370 = across;
        wrap(DAT_00a3d370);
        if (fabs(DAT_00a3d380 - DAT_00a3d370) < 0.2f + 0.05f) {
            DAT_00a3d370 = DAT_00a3d380;
            DAT_00a3d388 &= ~MISSION_MARK_X;
        }
        globe = (Class_0073bd58 *)window->FUN_0062a140(GLOBE);
        globe->FUN_0062f230(MARK, DAT_00a3d370, DAT_00a3d374, 0.0f);
        if (!(DAT_00a3d388 & (MISSION_MARK_X | MISSION_MARK_Y)))
            DAT_00a3d388 |= MISSION_FLASH;
    }
    if (DAT_00a3d388 & MISSION_MARK_Y) {
        DAT_00a3d374 += DAT_00a3d37c;
        if (fabs(DAT_00a3d384 - DAT_00a3d374) < 0.2f + 0.05f) {
            DAT_00a3d374 = DAT_00a3d384;
            DAT_00a3d388 &= ~MISSION_MARK_Y;
        }
        globe = (Class_0073bd58 *)window->FUN_0062a140(GLOBE);
        globe->FUN_0062f230(MARK, DAT_00a3d370, DAT_00a3d374, 0.0f);
        if (!(DAT_00a3d388 & (MISSION_MARK_X | MISSION_MARK_Y)))
            DAT_00a3d388 |= MISSION_FLASH;
    }
    if (DAT_00a3d388 & MISSION_GLOBE_X) {
        DAT_00a3d390 += DAT_00a3d360;
        DAT_00a3d394 += DAT_00a3d360;
        wrap(DAT_00a3d390);
        if (fabs(DAT_00a3d390 - DAT_00a3d364) < 0.2f + 0.05f) {
            DAT_00a3d390 = DAT_00a3d364;
            DAT_00a3d394 = DAT_00a3d390;
            DAT_00a3d388 &= ~MISSION_GLOBE_X;
        }
        TURN_GLOBE();
        TURN_SPACE();
    }
    if (DAT_00a3d388 & MISSION_GLOBE_Y) {
        DAT_00a3d38c += DAT_00a3d368;
        if (fabs(DAT_00a3d38c - DAT_00a3d36c) < 0.2f + 0.05f) {
            DAT_00a3d38c = DAT_00a3d36c;
            DAT_00a3d388 &= ~MISSION_GLOBE_Y;
        }
        TURN_SPACE();
        TURN_GLOBE();
    }
    DAT_00a3d348 = DAT_00a3d530 / 8;
    DAT_00a3d34c = DAT_00a3d534 / 8;
}

extern "C" void __stdcall FUN_0066dfa0(Class_0073b1bc *window)
{
    float x = DAT_0073d12c * 2 - DAT_009d091c[DAT_00752434].field_14 * DAT_0073d12c * (1.0f / 180);
    float y = DAT_009d091c[DAT_00752434].field_18 * DAT_0073d12c * (1.0f / 180);
    if (x >= DAT_0073d12c * 2)
        x -= DAT_0073d12c * 2;
    else if (x < 0.0f)
        x += DAT_0073d12c * 2;
    DAT_00a3d378 = DAT_00a3d380 = x;
    DAT_00a3d37c = DAT_00a3d384 = y;
    Class_0073bd58 *globe = (Class_0073bd58 *)window->FUN_0062a140(GLOBE);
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
        DAT_00a3d388 |= MISSION_FLASH;
        DAT_00a3d344 = 0x1010101;
        DAT_00a3d39c = 1;
    } else {
        globe->FUN_0062f060(DAT_00752438);
        old.take(DAT_00752564);
        globe->FUN_0062ee60(DAT_00752438, old.field_0,
                            DAT_0073d12c * 2
                                - DAT_009d091c[DAT_00752438].field_14 * DAT_0073d12c * (1.0f / 180),
                            DAT_009d091c[DAT_00752438].field_18 * DAT_0073d12c * (1.0f / 180), 0.0f,
                            0.0f, 0.0f, 0.0f);
        // Ten steps, the shorter way round
        DAT_00a3d378 -= DAT_00a3d370;
        DAT_00a3d37c -= DAT_00a3d374;
        if (DAT_00a3d378 > DAT_0073d12c)
            DAT_00a3d378 -= DAT_0073d12c * 2;
        else if (DAT_00a3d378 < -DAT_0073d12c)
            DAT_00a3d378 += DAT_0073d12c * 2;
        DAT_00a3d378 *= 0.1f;
        DAT_00a3d37c *= 0.1f;
        DAT_00a3d388 = DAT_00a3d388 & ~MISSION_FLASH | MISSION_MARK_X | MISSION_MARK_Y;
        DAT_00a3d344 = 0x1010101;
        DAT_00a3d39c = 1;
    }

    // Where the globe turns to
    float a, b, c;
    globe->FUN_0062edc0(&a, &b, &c);
    a = DAT_00a3d380 + a;
    b = DAT_00a3d384 + b;
    if (a > DAT_0073d12c * 2)
        a -= DAT_0073d12c * 2;
    else if (a < 0.0f)
        a += DAT_0073d12c * 2;
    a += DAT_0073d12c;
    DAT_00a3d364 = a;
    a -= DAT_00a3d390;
    if (b < DAT_0073d12c * -0.25f)
        b = DAT_0073d12c * -0.25f;
    else if (b > DAT_0073d12c * 0.25f)
        b = DAT_0073d12c * 0.25f;
    DAT_00a3d36c = b;
    b -= DAT_00a3d38c;
    if (a > DAT_0073d12c)
        a -= DAT_0073d12c * 2;
    else if (a < -DAT_0073d12c)
        a += DAT_0073d12c * 2;
    DAT_00a3d368 = 0.0f;
    DAT_00a3d360 = 0.0f;
    if (a > DAT_0073d12c * 0.25f || a < DAT_0073d12c * -0.25f) {
        DAT_00a3d360 = 0.2f;
        DAT_00a3d388 |= MISSION_GLOBE_X;
        if (a <= 0.0f)
            DAT_00a3d360 = -0.2f;
        if (DAT_00a3d364 > DAT_0073d12c * 2)
            DAT_00a3d364 -= DAT_0073d12c * 2;
        else if (DAT_00a3d364 < DAT_0073d12c * -2.0f)
            DAT_00a3d364 += DAT_0073d12c * 2;
    } else {
        DAT_00a3d364 = DAT_00a3d390;
    }
    if (b > DAT_0073d12c * 0.125f || b < DAT_0073d12c * -0.125f) {
        DAT_00a3d368 = 0.2f;
        DAT_00a3d388 |= MISSION_GLOBE_Y;
        if (b <= 0.0f)
            DAT_00a3d368 = -0.2f;
    } else {
        DAT_00a3d36c = DAT_00a3d38c;
    }
    DAT_00a3d388 &= ~MISSION_CHANGED;
}
