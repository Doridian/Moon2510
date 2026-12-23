// The console's commands and variables of the game's own (0x401030 to
// 0x4048a0): each is registered by a static constructor as the program
// starts, by a name (in .rdata) and the function that does it, and says
// whether it was (its int at 0x759db0 on). The functions work only in a game
// with 0x759e68 set, which the first command sets, and never while 0x745420
// is 2.
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include "player.h"
#include "levels.h"
#include "mapview.h"
#include "game.h"
#include "view.h"
#include "array.h"
#include "string.h"
#include "console.h"
#include "building.h"
#include "lists.h"
#include "objects.h"
#include "production.h"
#include "params.h"
#include "spans.h"
#include "messages.h"

// --- the registrations ------------------------------------------------------

#define REGISTER(function, done, record, name, handler)                         \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)->FUN_006f1480();                 \
    }

extern "C" void __stdcall FUN_004018f0();
extern "C" void __stdcall FUN_00402420(int value);
extern "C" int __stdcall FUN_00402590();
extern "C" int __stdcall FUN_004027c0();
extern "C" int __stdcall FUN_00402820(const char *text);
extern "C" int __stdcall FUN_00402860(const char *text);
extern "C" int __stdcall FUN_00402ca0();
extern "C" int __stdcall FUN_00402e40();
extern "C" int __stdcall FUN_004030e0(int value);
extern "C" int __stdcall FUN_004031d0(const char *text);
extern "C" int __stdcall FUN_00403280(int value);
extern "C" int __stdcall FUN_004032c0(const char *text);
extern "C" int __stdcall FUN_00403350(const char *text);
extern "C" int __stdcall FUN_004033e0(const char *text);
extern "C" int __stdcall FUN_00403480(const char *text);
extern "C" int __stdcall FUN_00403530(const char *text);
extern "C" int __stdcall FUN_004035e0(const char *text);
extern "C" int __stdcall FUN_00403660(const char *text);
extern "C" int __stdcall FUN_004036d0(const char *text);
extern "C" int __stdcall FUN_00403780(const char *text);
extern "C" int __stdcall FUN_00403820(const char *text);
extern "C" int __stdcall FUN_00403890(const char *text);
extern "C" int __stdcall FUN_00403910(const char *text);
extern "C" int __stdcall FUN_00403990(const char *text);
extern "C" int __stdcall FUN_004039f0(const char *text);
extern "C" int __stdcall FUN_00403a50(int value);
extern "C" int __stdcall FUN_00403a90(int value);
extern "C" int __stdcall FUN_00403ad0();
extern "C" int __stdcall FUN_00403b90();
extern "C" int __stdcall FUN_00403c30();
extern "C" int __stdcall FUN_00403da0();
extern "C" int __stdcall FUN_00404200();
extern "C" int __stdcall FUN_004042c0();
extern "C" int __stdcall FUN_00404370();
extern "C" int __stdcall FUN_00404400();
extern "C" int __stdcall FUN_00404490();
extern "C" int __stdcall FUN_00404540();
extern "C" int __stdcall FUN_00404570();
extern "C" int __stdcall FUN_004045a0();
extern "C" void __stdcall FUN_00404910();
extern "C" void __stdcall FUN_004b8930(int value);
extern "C" void __stdcall LS_00607c80(int up);

REGISTER(FUN_00401030, DAT_00759e64, FUN_006f0d00, DAT_00740860, FUN_004027c0)
REGISTER(FUN_004010a0, DAT_00759e60, FUN_006f1080, DAT_00740870, FUN_00402820)
REGISTER(FUN_00401110, DAT_00759e5c, FUN_006f0d00, DAT_00740880, FUN_00402ca0)
REGISTER(FUN_00401180, DAT_00759e58, FUN_006f0d00, DAT_0074088c, FUN_00402e40)
REGISTER(FUN_004011f0, DAT_00759e54, FUN_006f0ec0, DAT_00740898, FUN_00403280)
REGISTER(FUN_00401260, DAT_00759e50, FUN_006f1080, DAT_007408ac, FUN_004039f0)
REGISTER(FUN_004012d0, DAT_00759e4c, FUN_006f0ec0, DAT_007408bc, FUN_00403a50)
REGISTER(FUN_00401340, DAT_00759e48, FUN_006f0ec0, DAT_007408c8, FUN_00403a90)
REGISTER(FUN_004013b0, DAT_00759e44, FUN_006f0d00, DAT_007408dc, FUN_00404540)
REGISTER(FUN_00401420, DAT_00759e40, FUN_006f0d00, DAT_007408f0, FUN_00404570)
REGISTER(FUN_00401490, DAT_00759e3c, FUN_006f0d00, DAT_00740904, FUN_00403ad0)
REGISTER(FUN_00401500, DAT_00759e38, FUN_006f0d00, DAT_00740918, FUN_00403b90)
REGISTER(FUN_00401570, DAT_00759e34, FUN_006f0d00, DAT_00740924, FUN_00403c30)
REGISTER(FUN_004015e0, DAT_00759e30, FUN_006f0d00, DAT_00740938, FUN_00403da0)
REGISTER(FUN_00401650, DAT_00759e2c, FUN_006f0d00, DAT_00740950, FUN_00404200)
REGISTER(FUN_004016c0, DAT_00759e28, FUN_006f0d00, DAT_00740964, FUN_004042c0)
REGISTER(FUN_00401730, DAT_00759e24, FUN_006f0d00, DAT_00740970, FUN_00404490)
REGISTER(FUN_004017a0, DAT_00759e20, FUN_006f0d00, DAT_00740980, FUN_004045a0)
REGISTER(FUN_00401810, DAT_00759e1c, FUN_006f0d00, DAT_00740990, FUN_00404400)
REGISTER(FUN_00401880, DAT_00759e18, FUN_006f0d00, DAT_007409a0, FUN_00404370)
REGISTER(FUN_00401940, DAT_00759e14, FUN_006f0600, DAT_007409ac, FUN_004018f0)
REGISTER(FUN_00401b60, DAT_00759e04, FUN_006f0d00, DAT_007409e0, FUN_00402590)
REGISTER(FUN_00401bd0, DAT_00759e00, FUN_006f0ec0, DAT_007409fc, FUN_004030e0)
REGISTER(FUN_00401c40, DAT_00759dfc, FUN_006f0ec0, DAT_00740a0c, FUN_004030e0)
REGISTER(FUN_00401cb0, DAT_00759df8, FUN_006f1080, DAT_00740a18, FUN_00402860)
REGISTER(FUN_00401d20, DAT_00759df4, FUN_006f1080, DAT_00740a24, FUN_004031d0)
REGISTER(FUN_00401d90, DAT_00759df0, FUN_006f1080, DAT_00740a30, FUN_004032c0)
REGISTER(FUN_00401e00, DAT_00759dec, FUN_006f1080, DAT_00740a40, FUN_00403350)
REGISTER(FUN_00401e70, DAT_00759de8, FUN_006f1080, DAT_00740a50, FUN_004033e0)
REGISTER(FUN_00401ee0, DAT_00759de4, FUN_006f1080, DAT_00740a64, FUN_00403480)
REGISTER(FUN_00401f50, DAT_00759de0, FUN_006f1080, DAT_00740a7c, FUN_00403530)
REGISTER(FUN_00401fc0, DAT_00759ddc, FUN_006f1080, DAT_00740a94, FUN_004035e0)
REGISTER(FUN_00402030, DAT_00759dd8, FUN_006f1080, DAT_00740aa4, FUN_00403660)
REGISTER(FUN_004020a0, DAT_00759dd4, FUN_006f1080, DAT_00740ab8, FUN_004036d0)
REGISTER(FUN_00402110, DAT_00759dd0, FUN_006f1080, DAT_00740ac8, FUN_00403780)
REGISTER(FUN_00402180, DAT_00759dcc, FUN_006f1080, DAT_00740ad8, FUN_00403820)
REGISTER(FUN_004021f0, DAT_00759dc8, FUN_006f1080, DAT_00740aec, FUN_00403890)
REGISTER(FUN_00402260, DAT_00759dc4, FUN_006f1080, DAT_00740afc, FUN_00403910)
REGISTER(FUN_004022d0, DAT_00759dc0, FUN_006f1080, DAT_00740b0c, FUN_00403990)
REGISTER(FUN_00402340, DAT_00759dbc, FUN_006f1080, DAT_00740b20, FUN_00402820)
REGISTER(FUN_004023b0, DAT_00759db8, FUN_006f07c0, DAT_00740b28, FUN_00402420)
REGISTER(FUN_00402520, DAT_00759db0, FUN_006f07c0, DAT_00740b7c, FUN_004b8930)
REGISTER(FUN_004048a0, DAT_00759e6c, FUN_006f0600, DAT_00740cb4, FUN_00404910)

// Three kept between 0 and 160
#define REGISTER_RATE(function, done, record, name, handler)                    \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)                                  \
                   ->FUN_006f1410(0, 160)->FUN_006f1480();        \
    }

extern "C" void __stdcall FUN_0040b260(int rate);
extern "C" int __stdcall FUN_00401900(int);
extern "C" int __stdcall FUN_00401920(int);
REGISTER_RATE(FUN_004019b0, DAT_00759e10, FUN_006f0980, DAT_007409b8,
              (void (__stdcall *)(unsigned))FUN_0040b260)
REGISTER_RATE(FUN_00401a40, DAT_00759e0c, FUN_006f0ec0, DAT_007409c4,
              FUN_00401900)
REGISTER_RATE(FUN_00401ad0, DAT_00759e08, FUN_006f0ec0, DAT_007409d0,
              FUN_00401920)

// Two variables, the second only if the first was taken
extern "C" int DAT_00759db4;
extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
extern "C" const char DAT_00740b5c[];
extern "C" const char DAT_00740b40[];
extern "C" void FUN_00402440()
{
    DAT_00759db4 = Command().FUN_006f0090(DAT_00740b5c, DAT_0074119c)->FUN_006f1480()
                   && Command().FUN_006f0090(DAT_00740b40, DAT_007411a0)->FUN_006f1480();
}

// And the map view's bits, 0 at least, with a variable
extern "C" int DAT_0078a090;
extern "C" int DAT_009d08b8;
extern "C" const char DAT_00749450[];
extern "C" const char DAT_0074943c[];
extern "C" int __stdcall FUN_0055b450(int bits);
extern "C" void FUN_0055b550()
{
    DAT_0078a090 = Command().FUN_006f0ec0(DAT_00749450, FUN_0055b450)
                       ->FUN_006f1460(-1)->FUN_006f1480()
                   && Command().FUN_006f0090(DAT_0074943c, DAT_009d08b8)->FUN_006f1480();
}

// What the hint to ask for the cheats does: the map drawn upside down
extern "C" int __stdcall LS_004029b0()
{
    LS_00607c80(1);
    return 1;
}

// The commands that cheat, which WinMain registers: their names are hidden
// in the program, each letter raised by 17 and 7 more for each before it
#define HIDDEN(letter, place) (char)((letter) + 0x11 + 7 * (place))

extern "C" char LSDAT_0077ab68[];       // a name as it's registered

static __forceinline char *shown(char *hidden)
{
    char *to = LSDAT_0077ab68;
    char raised = 0x11;
    do {
        *to++ = *hidden++ - raised;
        raised += 7;
    } while (*hidden);
    *to = 0;
    return LSDAT_0077ab68;
}

#define CHEAT(hidden, record, handler)                                          \
    shown(hidden);                                                              \
    Command().record(LSDAT_0077ab68, handler)->FUN_006f1480();

extern "C" void LS_00401030()
{
    char name_0[] = {HIDDEN('c', 0), HIDDEN('h', 1), HIDDEN('e', 2), HIDDEN('a', 3), HIDDEN('t', 4),
        HIDDEN('e', 5), HIDDEN('r', 6), 0};
    char name_1[] = {HIDDEN('I', 0), HIDDEN('_', 1), HIDDEN('w', 2), HIDDEN('a', 3), HIDDEN('n', 4),
        HIDDEN('n', 5), HIDDEN('a', 6), HIDDEN('_', 7), HIDDEN('c', 8), HIDDEN('h', 9),
        HIDDEN('e', 10), HIDDEN('a', 11), HIDDEN('t', 12), 0};
    char name_2[] = {HIDDEN('N', 0), HIDDEN('e', 1), HIDDEN('w', 2), HIDDEN('O', 3), HIDDEN('n', 4),
        HIDDEN('e', 5), 0};
    char name_3[] = {HIDDEN('I', 0), HIDDEN('D', 1), HIDDEN('K', 2), HIDDEN('F', 3), HIDDEN('A', 4),
        0};
    char name_4[] = {HIDDEN('H', 0), HIDDEN('o', 1), HIDDEN('t', 2), HIDDEN('G', 3), HIDDEN('r', 4),
        HIDDEN('o', 5), HIDDEN('u', 6), HIDDEN('n', 7), HIDDEN('d', 8), 0};
    char name_5[] = {HIDDEN('M', 0), HIDDEN('o', 1), HIDDEN('n', 2), HIDDEN('e', 3), HIDDEN('y', 4),
        HIDDEN('F', 5), HIDDEN('o', 6), HIDDEN('r', 7), HIDDEN('N', 8), HIDDEN('o', 9),
        HIDDEN('t', 10), HIDDEN('h', 11), HIDDEN('i', 12), HIDDEN('n', 13), HIDDEN('g', 14), 0};
    char name_6[] = {HIDDEN('L', 0), HIDDEN('i', 1), HIDDEN('m', 2), HIDDEN('i', 3), HIDDEN('t', 4),
        HIDDEN('_', 5), HIDDEN('u', 6), HIDDEN('p', 7), 0};
    char name_7[] = {HIDDEN('N', 0), HIDDEN('o', 1), HIDDEN('b', 2), HIDDEN('e', 3), HIDDEN('l', 4),
        HIDDEN('P', 5), HIDDEN('r', 6), HIDDEN('i', 7), HIDDEN('z', 8), HIDDEN('e', 9), 0};
    char name_8[] = {HIDDEN('M', 0), HIDDEN('y', 1), HIDDEN('B', 2), HIDDEN('r', 3), HIDDEN('a', 4),
        HIDDEN('i', 5), HIDDEN('n', 6), HIDDEN('I', 7), HIDDEN('s', 8), HIDDEN('F', 9),
        HIDDEN('a', 10), HIDDEN('s', 11), HIDDEN('t', 12), HIDDEN('e', 13), HIDDEN('r', 14), 0};
    char name_9[] = {HIDDEN('U', 0), HIDDEN('l', 1), HIDDEN('t', 2), HIDDEN('r', 3), HIDDEN('a', 4),
        HIDDEN('S', 5), HIDDEN('c', 6), HIDDEN('i', 7), HIDDEN('e', 8), HIDDEN('n', 9),
        HIDDEN('c', 10), HIDDEN('e', 11), 0};
    char name_10[] = {HIDDEN('S', 0), HIDDEN('c', 1), HIDDEN('i', 2), HIDDEN('e', 3),
        HIDDEN('n', 4), HIDDEN('c', 5), HIDDEN('e', 6), HIDDEN('F', 7), HIDDEN('o', 8),
        HIDDEN('r', 9), HIDDEN('N', 10), HIDDEN('o', 11), HIDDEN('t', 12), HIDDEN('h', 13),
        HIDDEN('i', 14), HIDDEN('n', 15), HIDDEN('g', 16), 0};
    char name_11[] = {HIDDEN('J', 0), HIDDEN('u', 1), HIDDEN('d', 2), HIDDEN('g', 3),
        HIDDEN('e', 4), HIDDEN('m', 5), HIDDEN('e', 6), HIDDEN('n', 7), HIDDEN('t', 8),
        HIDDEN('D', 9), HIDDEN('a', 10), HIDDEN('y', 11), 0};
    char name_12[] = {HIDDEN('S', 0), HIDDEN('m', 1), HIDDEN('a', 2), HIDDEN('s', 3),
        HIDDEN('h', 4), 0};
    char name_13[] = {HIDDEN('G', 0), HIDDEN('o', 1), HIDDEN('H', 2), HIDDEN('o', 3),
        HIDDEN('m', 4), HIDDEN('e', 5), HIDDEN('!', 6), 0};
    char name_14[] = {HIDDEN('B', 0), HIDDEN('y', 1), HIDDEN('e', 2), HIDDEN('B', 3),
        HIDDEN('y', 4), HIDDEN('e', 5), 0};
    char name_15[] = {HIDDEN('T', 0), HIDDEN('r', 1), HIDDEN('o', 2), HIDDEN('m', 3),
        HIDDEN('a', 4), HIDDEN('v', 5), HIDDEN('i', 6), HIDDEN('l', 7), HIDDEN('l', 8),
        HIDDEN('e', 9), 0};
    char name_16[] = {HIDDEN('M', 0), HIDDEN('o', 1), HIDDEN('o', 2), HIDDEN('n', 3),
        HIDDEN('l', 4), HIDDEN('i', 5), HIDDEN('g', 6), HIDDEN('h', 7), HIDDEN('t', 8), 0};
    char name_17[] = {HIDDEN('H', 0), HIDDEN('i', 1), HIDDEN('d', 2), HIDDEN('e', 3), 0};
    char name_18[] = {HIDDEN('H', 0), HIDDEN('e', 1), HIDDEN('r', 2), HIDDEN('e', 3),
        HIDDEN('Y', 4), HIDDEN('o', 5), HIDDEN('u', 6), HIDDEN('A', 7), HIDDEN('r', 8),
        HIDDEN('e', 9), HIDDEN('!', 10), 0};
    char name_19[] = {HIDDEN('B', 0), HIDDEN('e', 1), HIDDEN('a', 2), HIDDEN('u', 3),
        HIDDEN('t', 4), HIDDEN('i', 5), HIDDEN('f', 6), HIDDEN('u', 7), HIDDEN('l', 8),
        HIDDEN('M', 9), HIDDEN('o', 10), HIDDEN('o', 11), HIDDEN('n', 12), 0};
    char name_20[] = {HIDDEN('S', 0), HIDDEN('h', 1), HIDDEN('o', 2), HIDDEN('w', 3),
        HIDDEN('e', 4), HIDDEN('r', 5), 0};

    CHEAT(name_0, FUN_006f0d00, FUN_004027c0)
    CHEAT(name_1, FUN_006f0d00, LS_004029b0)
    CHEAT(name_2, FUN_006f1080, FUN_00402820)
    CHEAT(name_3, FUN_006f0d00, FUN_00402ca0)
    CHEAT(name_4, FUN_006f0d00, FUN_00402e40)
    CHEAT(name_5, FUN_006f0ec0, FUN_00403280)
    CHEAT(name_6, FUN_006f1080, FUN_004039f0)
    CHEAT(name_7, FUN_006f0ec0, FUN_00403a50)
    CHEAT(name_8, FUN_006f0ec0, FUN_00403a90)
    CHEAT(name_9, FUN_006f0d00, FUN_00404540)
    CHEAT(name_10, FUN_006f0d00, FUN_00404570)
    CHEAT(name_11, FUN_006f0d00, FUN_00403ad0)
    CHEAT(name_12, FUN_006f0d00, FUN_00403b90)
    CHEAT(name_13, FUN_006f0d00, FUN_00403c30)
    CHEAT(name_14, FUN_006f0d00, FUN_00403da0)
    CHEAT(name_15, FUN_006f0d00, FUN_00404200)
    CHEAT(name_16, FUN_006f0d00, FUN_004042c0)
    CHEAT(name_17, FUN_006f0d00, FUN_00404490)
    CHEAT(name_18, FUN_006f0d00, FUN_004045a0)
    CHEAT(name_19, FUN_006f0d00, FUN_00404400)
    CHEAT(name_20, FUN_006f0d00, FUN_00404370)
}

// --- what they do -----------------------------------------------------------

extern "C" int DAT_00745420;            // the game's state: in 2 they do nothing
extern "C" int DAT_00759e68;            // set by the first command: the others work

static __forceinline bool allowed()
{
    return DAT_00745420 != 2 && DAT_00759e68 && DAT_00767a68;
}

extern "C" int DAT_00740f18;
extern "C" int DAT_00740f1c;
extern "C" int DAT_00740f20;            // ticks a second
extern "C" void __stdcall FUN_0040b260(int rate);
extern "C" void __stdcall FUN_0040b2c0(int a, int b);

extern "C" void __stdcall FUN_004018f0()
{
    FUN_0040b260(DAT_00740f20);
}

extern "C" int __stdcall FUN_00401900(int value)
{
    FUN_0040b2c0(value, DAT_00740f1c);
    return 1;
}

extern "C" int __stdcall FUN_00401920(int value)
{
    FUN_0040b2c0(DAT_00740f18, value);
    return 1;
}

extern "C" int DAT_0074112c;            // artefactRespawnDivide

extern "C" void __stdcall FUN_00402420(int value)
{
    if (value == 0)
        value = 1;
    DAT_0074112c = value;
}

extern "C" Class_00730f90 *FUN_004027b0()
{
    return DAT_00767a68;
}

extern "C" int __stdcall FUN_004027c0()
{
    DAT_00759e68 = 1;
    return 1;
}

// What the commands changed set back, as a game starts or ends
extern "C" int DAT_007518cc;
extern "C" int DAT_0076bf70;            // research done at once (src/research.cpp)
extern "C" int DAT_0076bf74;
extern "C" int DAT_00748e98;
extern "C" int DAT_00748e9c;
extern "C" int DAT_009db8c4;
extern "C" int DAT_009d08b8;
extern "C" int DAT_00a30898;

extern "C" void __stdcall LS_00607c80(int up);     // src/camera.cpp

extern "C" void FUN_004027d0()
{
    DAT_00759e68 = 0;
    DAT_0076bf70 = 0;
    DAT_0076bf74 = 0;
    DAT_00748e98 = 1;
    DAT_00748e9c = 1;
    if (DAT_007518cc == 0)
        DAT_007518cc = 1;
    DAT_009db8c4 = 0;
    DAT_009d08b8 = 0;
    DAT_00a30898 = 0;
    LS_00607c80(0);
}

extern "C" int __stdcall FUN_00478740(const char *text);

extern "C" int __stdcall FUN_00402820(const char *text)
{
    if (allowed()) {
        return FUN_00478740(text);
    }
    return 0;
}

// --- the views (src/view.h) -------------------------------------------------

// A view by its index, -1 for the current one, or 0
static __forceinline Class_0073c828 *view_of(int index)
{
    if (index == -1) {
        if (DAT_009dc90c < 0 || DAT_009dc90c > 2)
            return 0;
    } else if (index >= 0) {
        return DAT_00a3d22c[index];
    }
    return DAT_00a3d22c[DAT_009dc90c];
}

extern "C" Class_0073c828 *__stdcall FUN_00403080(int index)
{
    return view_of(index);
}

Class_0073c824 *Class_0073c828::FUN_004030c0(int index)
{
    if (index < 0)
        index = field_1c;
    return field_20[index];
}

// A camera's record, of a view's current camera
static __forceinline Type_005fb9b0 *camera(Class_0073c828 *view)
{
    return &DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8];
}

// Whether a view's camera looks at the surface; -1 for the current view
extern "C" int __stdcall FUN_00404130(int index)
{
    if (index < -1 || index >= 3 || !view_of(index))
        return 0;
    return camera(view_of(index))->field_84 == 0;
}

// --- the game ---------------------------------------------------------------

// The game's own player shown as another's part in the view's level, and
// the interface told

extern "C" int __stdcall FUN_004030e0(int number)
{
    if (allowed() && number >= 0 && number <= 15) {
        Class_00730a1c *player = DAT_00767a6c[number];
        if (player) {
            int index = camera(view_of(-1))->field_88;
            Class_00733b90 *part = player->FUN_0046ded0(index);
            if (part) {
                DAT_00767a68->FUN_0047fe00(0);
                DAT_00767a68->FUN_0047d650(part);
                if (DAT_009d08c8)
                    FUN_00569c70(DAT_009d08c8);
                FUN_00569bb0(player);
                FUN_0056b430(-1, -1, -1, -1, -1, 1);
                return 1;
            }
        }
    }
    return 0;
}

// Money, to a player by number and to the game's own
extern "C" const char DAT_00740be4[];

extern "C" int __stdcall FUN_004031d0(const char *text)
{
    if (allowed()) {
        int amount;
        int number;
        if (sscanf(text, DAT_00740be4, &amount, &number) == 2 && number >= 0 && number <= 15) {
            Class_00730a1c *player = DAT_00767a6c[number];
            if (player) {
                Class_00733b90 *part = player->FUN_0046ded0(level_index(DAT_00767abc));
                if (part) {
                    part->FUN_004c9090(amount, 1);
                    return 1;
                }
            }
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403280(int amount)
{
    if (allowed()) {
        DAT_00767a68->FUN_0047e0a0()->FUN_004c9090(amount, 1);
        return 1;
    }
    return 0;
}

// --- the weather (the natives' of src/natives_mission.cpp) ------------------

extern "C" const char DAT_00740bec[];
extern "C" const char DAT_00740c08[];
extern "C" const char DAT_00740c28[];
extern "C" const char DAT_00740c4c[];
extern "C" const char DAT_00740c74[];
extern "C" const char DAT_00740c88[];
extern "C" const char DAT_00740c90[];
extern "C" const char DAT_00740c9c[];
extern "C" const char DAT_00740ca4[];
extern "C" const char DAT_00740cb0[];

extern "C" int __stdcall FUN_004032c0(const char *text)
{
    if (allowed()) {
        int a, b, c, d, e, f, g;
        if (sscanf(text, DAT_00740bec, &a, &b, &c, &d, &e, &f, &g) == 7) {
            DAT_00767abc->FUN_00567ee0(a, b, c, d, e, f, g);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403350(const char *text)
{
    if (allowed()) {
        int a, b, c, d, e, f, g;
        if (sscanf(text, DAT_00740bec, &a, &b, &c, &d, &e, &f, &g) == 7) {
            DAT_00767abc->FUN_00567f10(a, b, c, d, e, f, g);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_004033e0(const char *text)
{
    if (allowed()) {
        int a, b, c, d, e, f, g, h;
        if (sscanf(text, DAT_00740c08, &a, &b, &c, &d, &e, &f, &g, &h) == 8) {
            DAT_00767abc->FUN_00567f40(a, b, c, d, e, f, g, h);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403480(const char *text)
{
    if (allowed()) {
        int a, b, c, d, e, f, g, h, i;
        if (sscanf(text, DAT_00740c28, &a, &b, &c, &d, &e, &f, &g, &h, &i) == 9) {
            DAT_00767abc->FUN_00567f80(a, b, c, d, e, f, g, h, i);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403530(const char *text)
{
    if (allowed()) {
        int a, b, c, d, e, f, g, h, i, j;
        if (sscanf(text, DAT_00740c4c, &a, &b, &c, &d, &e, &f, &g, &h, &i, &j) == 10) {
            DAT_00767abc->FUN_00567fc0(a, b, c, d, e, f, g, h, i, j);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_004035e0(const char *text)
{
    if (allowed()) {
        int a, b, c, d, e;
        if (sscanf(text, DAT_00740c74, &a, &b, &c, &d, &e) == 5) {
            DAT_00767abc->FUN_00568000(a, b, c, d, e);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403660(const char *text)
{
    if (allowed()) {
        int a, b;
        if (sscanf(text, DAT_00740c88, &a, &b) == 2) {
            DAT_00767abc->FUN_00568030(a, b);
            return 1;
        }
    }
    return 0;
}

// The wind set, and changed from what it was
extern "C" int __stdcall FUN_004036d0(const char *text)
{
    if (allowed()) {
        int x, y;
        if (sscanf(text, DAT_00740c88, &x, &y) == 2) {
            DAT_00767abc->set_wind(x, y);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403780(const char *text)
{
    if (allowed()) {
        int x, y;
        if (sscanf(text, DAT_00740c88, &x, &y) == 2) {
            DAT_00767abc->change_wind(x, y);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403820(const char *text)
{
    if (allowed()) {
        int a, b, c;
        if (sscanf(text, DAT_00740c90, &a, &b, &c) == 3) {
            DAT_00767abc->FUN_00568070(a, b, c);
            return 1;
        }
    }
    return 0;
}

// --- the player -------------------------------------------------------------

extern "C" int __stdcall FUN_00403890(const char *text)
{
    if (allowed()) {
        char name[256];
        int enabled;
        if (sscanf(text, DAT_00740c9c, name, &enabled) == 2) {
            Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
            part->field_8->FUN_00473380(name, enabled);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403910(const char *text)
{
    if (allowed()) {
        int level;
        char name[256];
        int enabled;
        if (sscanf(text, DAT_00740ca4, &level, name, &enabled) == 3) {
            Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
            part->field_8->FUN_004733d0(level, name, enabled);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403990(const char *text)
{
    if (allowed()) {
        int enabled;
        if (sscanf(text, DAT_00740cb0, &enabled) == 1) {
            Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
            part->field_8->FUN_00473510(enabled);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_004039f0(const char *text)
{
    if (allowed()) {
        int limit;
        if (sscanf(text, DAT_00740cb0, &limit) == 1) {
            Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
            part->field_8->FUN_00473520(limit);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403a50(int value)
{
    if (allowed()) {
        DAT_0076bf70 = value;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00403a90(int value)
{
    if (allowed()) {
        DAT_0076bf74 = value;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00404540()
{
    if (allowed()) {
        DAT_00748e98 = 10;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00404570()
{
    if (allowed()) {
        DAT_00748e9c = 10;
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_004045a0()
{
    if (allowed()) {
        DAT_009db8c4 = 1;
        return 1;
    }
    return 0;
}

// --- at the point the camera looks at ---------------------------------------

// The level a point is in, or 0

// KillArea's, ShowArea's (src/natives_mission.cpp), and two more: with the
// players' bits, a point, a layer and a radius
extern "C" void __stdcall FUN_004d0920(Class_0073a940 *level, WORD players, int x, int y,
                                       int layer, int radius);
extern "C" void __stdcall FUN_004d0ef0(Class_0073a940 *level, WORD players, int x, int y,
                                       int layer, int radius, int a);
extern "C" void __stdcall FUN_004d1560(Class_0073a940 *level, WORD players, int x, int y,
                                       int layer, int radius, int kinds);
extern "C" void __stdcall FUN_004d1800(Class_0073a940 *level, WORD players, int x, int y,
                                       int layer, int radius);

extern "C" float DAT_009dc854;          // the point
extern "C" float DAT_009dc858;

static __forceinline int within(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

extern "C" int __stdcall FUN_00403ad0()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int at_x = within(x, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int at_y = within(y, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        Class_0073a940 *level = FUN_00469320(at_x, at_y);
        if (level) {
            WORD players = DAT_00767a68->FUN_0047e0a0()->field_20 | 0x8000;
            FUN_004d0920(level, ~players, at_x, at_y, 0, 8);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00403b90()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int at_x = within(x, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int at_y = within(y, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        Class_0073a940 *level = FUN_00469320(at_x, at_y);
        if (level) {
            FUN_004d0920(level, 0xffff, at_x, at_y, 0, 8);
            return 1;
        }
    }
    return 0;
}

// What's selected made whole again: its points, temperature, electronics,
// shield and ammunition, and a shield if its values name one
extern "C" int __stdcall FUN_00402ca0()
{
    if (!allowed())
        return 0;
    Held<Class_0072b6fc> unit(0, 0);
    Type_00455890 *selected = DAT_00767a68->FUN_0047edc0();
    int i = -1;
    while (List<ByDestructor>::next_live(selected->field_0, i)) {
        hold(unit.field_0, (Class_0072b6fc *)selected->field_0->field_4[i]);
        unit.field_0->FUN_004152f0();
        unit.field_0->FUN_00415310();
        unit.field_0->FUN_00415340();
        unit.field_0->FUN_00415370();
        unit.field_0->FUN_004153b0();
        unit.field_0->FUN_004154f0();
        unit.field_0->FUN_00415640();
        if (unit.field_0->field_10[0x64 / 4] != -1)
            unit.field_0->FUN_00415750(unit.field_0->field_10[0x68 / 4]);
    }
    return 1;
}

// What's selected destroyed, of a list its units one by one
extern "C" int __stdcall FUN_00403c30()
{
    if (!allowed())
        return 0;
    int i = -1;
    Type_00455890 *selected = DAT_00767a68->FUN_0047edc0();
    while (List<ByDestructor>::next_live(selected->field_0, i)) {
        if ((selected->field_0->field_4[i]->FUN_00404110() & 0x20101) == 0x20101) {
            while (((Class_00733594 *)selected->field_0->field_4[i])->FUN_004c2f70())
                ((Class_00733594 *)selected->field_0->field_4[i])->FUN_004c2f70()
                    ->FUN_004778d0(0, 0);
        } else
            ((Class_00730aec *)selected->field_0->field_4[i])->FUN_004778d0(0, 0);
    }
    DAT_00767a68->FUN_0047fe00(0);
    return 1;
}

extern "C" int __stdcall FUN_00404200()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int at_x = within(x, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int at_y = within(y, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        Class_0073a940 *level = FUN_00469320(at_x, at_y);
        if (level) {
            WORD players = DAT_00767a68->FUN_0047e0a0()->field_20 | 0x8000;
            FUN_004d0ef0(level, ~players, at_x, at_y, 0, 8, 50);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_004042c0()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int at_x = within(x, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int at_y = within(y, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        Class_0073a940 *level = FUN_00469320(at_x, at_y);
        if (level) {
            WORD players = DAT_00767a68->FUN_0047e0a0()->field_20;
            FUN_004d1560(level, players, at_x, at_y, 0, 8, 0);
            return 1;
        }
    }
    return 0;
}

extern "C" int __stdcall FUN_00404370()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int at_x = within(x, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int at_y = within(y, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        DAT_00767abc->FUN_00567fc0(at_x, at_y, 12, 100, 500, 100, 10, 10, 32, 53);
        return 1;
    }
    return 0;
}

// The cells the current view shows, forgotten by the player's friends
extern "C" int __stdcall FUN_00404400()
{
    if (allowed()) {
        int surface;
        Class_0073c828 *view = current_view();
        if (view)
            surface = camera(view)->field_84 == 0;
        else
            surface = 0;
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        part->field_8->FUN_0046fbc0(part->field_c, !surface);
        return 1;
    }
    return 0;
}

extern "C" int __stdcall FUN_00404490()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int at_x = within(x, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int at_y = within(y, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        Class_0073a940 *level = FUN_00469320(at_x, at_y);
        if (level) {
            WORD players = DAT_00767a68->FUN_0047e0a0()->field_20;
            FUN_004d1800(level, players, at_x, at_y, 0, 8);
            return 1;
        }
    }
    return 0;
}

// --- things looked for and made ----------------------------------------------

extern "C" const WCHAR LSDAT_0075e994[];    // what's said when there's none

// The first of some buildings that isn't joined to its other half shown and
// selected
extern "C" int __stdcall FUN_00402590()
{
    if (!DAT_00767abc)
        return 0;
    int left = DAT_00767abc->field_8.left >> 2;
    int right = (DAT_00767abc->field_8.right - 1) >> 2;
    int top = DAT_00767abc->field_8.top >> 2;
    int bottom = (DAT_00767abc->field_8.bottom - 1) >> 2;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                if ((cell->field_4[i]->FUN_00404110() & 0x10101) != 0x10101)
                    continue;
                Class_0072c744 *building = (Class_0072c744 *)cell->field_4[i];
                int kind = building->values()->field_7c;
                if (kind != 0x17 && kind != 0x14 && kind != 0x15 && kind != 0x16)
                    continue;
                Class_0072c744 *other = building->field_154;
                if (other) {
                    int found;
                    for (found = 0; found < other->field_158.field_8; found++)
                        if (other->field_158.field_4[found] == building)
                            break;
                    if (found != other->field_158.field_8)
                        continue;
                }
                DAT_00767a68->FUN_0048b4b0(building->field_24.tile_x(), building->field_24.tile_y(),
                                           building->field_24.layer());
                FUN_004027b0()->FUN_00488d60(Held<Class_00730aec>(building));
                return 1;
            }
        }
    LSType_00715ff0 text;
    text.make(LSDAT_0075e994);
    FUN_006595b0(text.chars());
    text.release();
    return 1;
}

extern "C" const char DAT_00740bbc[];
extern "C" const char DAT_00740ba0[];
extern "C" const char DAT_00740bdc[];

// An object made of a record, held; its part given unless that's 0
extern "C" Class_00730aec *__stdcall FUN_00474d90(const Class_00732cc0 *record,
                                                  Class_00733b90 *part);

// Whether an entry has a place for equipment of its own there already
static __forceinline bool has_own(int id, int place)
{
    const Type_00550230 *values = DAT_00767ac0.values(id);
    if ((values[0].word & 0x10101) != 0x10101)
        return false;
    switch (place) {
    case 0:
        return values[0x8c / 4].word != -1;
    case 1:
        return values[0x94 / 4].word != -1;
    case 2:
        return values[0x9c / 4].word != -1;
    case 3:
        return values[0xa4 / 4].word != -1;
    }
    return true;
}

// Whether the current view's camera looks at the surface
static __forceinline int surface_shown()
{
    Class_0073c828 *view = current_view();
    if (view)
        return camera(view)->field_84 == 0;
    return 0;
}

// An object made at a tile for a player: its facing if it's given, its entry
// and up to four of equipment, each with what goes in it after an @
extern "C" int __stdcall FUN_00402860(const char *text)
{
    if (allowed()) {
        int facing = 0;
        Class_00732cc0 record;
        record.FUN_004b9140();
        char names[5][256];
        for (int n = 0; n < 5; n++)
            names[n][0] = 0;
        int x;
        int y;
        int number;
        if (sscanf(text, DAT_00740bbc, &x, &y, &number, &facing, names[0], names[1], names[2],
                   names[3], names[4]) >= 5
            || sscanf(text, DAT_00740ba0, &x, &y, &number, names[0], names[1], names[2], names[3],
                      names[4]) >= 4) {
            int id;
            if (names[0][0] && (id = DAT_00767ac0.FUN_004ba660(names[0])) != -1 && number >= 0
                && number <= 15) {
                record.field_8 = id;
                int owned = DAT_00767ac0.field_4.field_4[id >> 16].field_4;
                record.field_18 = DAT_00767ac0.values(id)[0x68 / 4].word;
                for (int i = 0; i + 1 < 5; i++) {
                    char *name = names[i + 1];
                    if (!*name)
                        continue;
                    char *second = strchr(name, '@');
                    if (second) {
                        *second++ = 0;
                        int entry = DAT_00767ac0.FUN_004ba660(name);
                        if (entry == -1 || has_own(record.field_8, i))
                            break;
                        record.field_2c[i].field_0 = entry;
                        entry = DAT_00767ac0.FUN_004ba660(second);
                        if (entry == -1)
                            break;
                        record.field_2c[i].field_4 = entry;
                    } else {
                        int entry = DAT_00767ac0.FUN_004ba660(name);
                        if (entry == -1)
                            break;
                        if (!has_own(record.field_8, i))
                            record.field_2c[i].field_0 = entry;
                    }
                }
                Class_00730a1c *player = DAT_00767a6c[number];
                if (player) {
                    Class_00733b90 *part = player->FUN_0046ded0(level_index(DAT_00767abc));
                    if (part && x >= DAT_00767abc->field_8.left && x < DAT_00767abc->field_8.right
                        && y >= DAT_00767abc->field_8.top && y < DAT_00767abc->field_8.bottom) {
                        Class_00730aec *object = FUN_00474d90(&record, owned ? part : 0);
                        object->FUN_0049bd80(x, y, !surface_shown(), facing, 1);
                        object->give_up();
                        record.FUN_004b9460();
                        return 1;
                    }
                }
            }
        }
        record.FUN_004b9460();
    }
    return 0;
}

extern "C" BYTE DAT_008080a0[256][256];     // what's laid on the tiles, by layer

// Mines laid all round the point
extern "C" int __stdcall FUN_00402e40()
{
    if (allowed()) {
        int x = (int)DAT_009dc854;
        int y = (int)DAT_009dc858;
        int left = within(x - 12, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int right = within(x + 12, DAT_00767abc->field_8.left, DAT_00767abc->field_8.right - 1);
        int top = within(y - 12, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        int bottom = within(y + 12, DAT_00767abc->field_8.top, DAT_00767abc->field_8.bottom - 1);
        int entry = DAT_00767ac0.FUN_004ba660(DAT_00740bdc);
        if (entry != -1) {
            Class_00731624 *mine = 0;
            int surface;
            if (FUN_00403080(-1))
                surface = camera(FUN_00403080(-1))->field_84 == 0;
            else
                surface = 0;
            for (int at_y = top; at_y <= bottom; at_y++)
                for (int at_x = left; at_x <= right; at_x++) {
                    if (DAT_008080a0[at_y][at_x] & 8 << !surface)
                        continue;
                    Class_00731624 *made = (Class_00731624 *)FUN_00461700(sizeof(Class_00731624));
                    made = made ? made->FUN_00497ec0() : 0;
                    Class_00731624 *old = mine;
                    mine = made;
                    if (old)
                        old->give_up();
                    mine->FUN_004768f0(entry);
                    mine->FUN_00498110(DAT_00767a68->FUN_0047e0a0());
                    mine->FUN_0049bd80(at_x, at_y, !surface, 0, 1);
                }
            if (mine)
                mine->give_up();
            return 1;
        }
    }
    return 0;
}

// The enemies' units the view shows destroyed
extern "C" int __stdcall FUN_00403da0()
{
    if (!allowed())
        return 0;
    Class_0072b384 found;
    found.construct();
    RECT cells;
    int layer = FUN_00404130(-1) == 0;
    DAT_00767a68->FUN_004814b0(&cells);
    for (int y = cells.top; y <= cells.bottom; y++)
        for (int x = cells.left; x <= cells.right; x++) {
            if (!FUN_004819a0(x, y))
                continue;
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                Class_0072b6fc *unit = ((Class_00730aec *)cell->field_4[i])->FUN_004775a0();
                if ((unit->FUN_00404110() & 0x101) != 0x101)
                    continue;
                if (!unit->FUN_0054b6c0(DAT_00767a68->FUN_0047e0a0()->field_8->field_30))
                    continue;
                Class_00730f90 *game = DAT_00767a68;
                Class_00733b90 *part = unit->FUN_00477690();
                Class_00733b90 *own = game->FUN_0047e0a0();
                if (!part || !(own->field_8->field_48 & part->field_8->field_30))
                    continue;
                Type_004127b0 at = unit->field_24;
                if (!corners(at.tile_x(), at.tile_y()) || at.layer() != layer)
                    continue;
                add(&found, unit);
            }
        }
    for (int i = 0; i < found.field_8; i++)
        if (found.field_4[i]->field_4 & 2)
            ((Class_00730aec *)found.field_4[i])->FUN_004778d0(0, 0);
    set_vftable(&found, &Class_0072b374::vftable);
    if (found.field_4) {
        destruct_held(found.field_4, found.field_8, (Inline *)0);
        FUN_0071e2bc(found.field_4);
    }
    return 1;
}

extern "C" void __stdcall FUN_00404910()
{
    PostQuitMessage(0);
}

// An array of elements destroyed or made, by a function of theirs (the
// compiler's vector iterators)
extern "C" void __stdcall FUN_00401000(BYTE *elements, unsigned size, int count,
                                       void (__fastcall *function)(BYTE *element))
{
    while (--count >= 0) {
        function(elements);
        elements += size;
    }
}
