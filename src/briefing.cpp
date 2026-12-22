// The briefing's window (0x624250 to 0x624590; docs/HOOK.md, "The windows
// and the simple controls"): the console's ShowBriefing opens it, over the
// current mission's briefings and goals, and the credits' window (0x625580 to
// 0x625a00), of which only what ends it is here.
#include <windows.h>
#include <stdlib.h>
#include "console.h"
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "levels.h"
#include "mission.h"
#include "stream.h"
#include "string.h"
#include "view.h"
#include "window.h"

// --- the briefing -----------------------------------------------------------

enum {
    BRIEFING_OPEN = 1,
    BRIEFING_CHANGED = 2,               // asked for again while it's open
    BRIEFING_PAUSED = 4                 // it paused the game, which goes on as it closes
};

extern "C" int DAT_00a3c950;            // whether the command was registered
extern "C" int DAT_00a3c954;            // the briefing shown, by number
extern "C" int DAT_00a3c958;            // the bits above
extern "C" const char DAT_00751d20[];   // ShowBriefing
extern "C" const char DAT_00747eac[];   // the format of a number out of a count

// A string passed by value: a copy, which who gets it lets go of
struct Passed_briefing : public Type_006fe590 {
    __forceinline Passed_briefing(const Type_006fe590 &text)
    {
        *(Buffer *volatile *)&field_0 = 0;
        field_0 = text.field_0;
        field_0->field_0++;
    }
};

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
// The window filled, for a text of its own or (0 and 1) the mission's
extern "C" int __stdcall FUN_00624590(Class_0073b1bc *dialog, int text);
extern "C" void __stdcall FUN_00624ad0(Class_0073b1bc *dialog, Passed_briefing text);
extern "C" void __stdcall FUN_006253a0(Class_0073b1bc *dialog);     // the goals shown again
extern "C" int __stdcall FUN_006242c0(const char *text);
extern "C" int __stdcall FUN_00624360(Class_0073b1bc *dialog, unsigned message, int a, int b);

extern "C" void FUN_00624250()
{
    DAT_00a3c950 = Command().FUN_006f1080(DAT_00751d20, FUN_006242c0)->FUN_006f1480();
}

// The briefing opened. The natives that add one pass 0, the panel 1
extern "C" int __stdcall FUN_006242c0(const char *text)
{
    if (DAT_00a3c958 & BRIEFING_OPEN) {
        DAT_00a3c958 |= BRIEFING_CHANGED;
        return 1;
    }
    DAT_00a3c954 = -1;
    Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    dialog = dialog ? dialog->FUN_00626db0(MAKEINTRESOURCE(0x88), 0) : 0;
    dialog->FUN_00629420(FUN_00624360, (int)text, 1, 0);
    dialog->give_up();
    return 1;
}

extern "C" void FUN_00624350()
{
    DAT_00a3c958 = 0;
}

// Which briefing of how many
static __forceinline void show_number(Class_0073b1bc *dialog, Type_006fe590 &text, int count)
{
    FUN_00408c50(&text, DAT_00747eac, DAT_00a3c954 + 1, count);
    dialog->FUN_0062afc0(0x55b, &text);
}

extern "C" int __stdcall FUN_00624360(Class_0073b1bc *dialog, unsigned message, int a, int b)
{
    Type_006fe590 text;
    text.init();
    switch (message) {
    case 1:
        FUN_00624590(dialog, b);
        DAT_00a3c958 |= BRIEFING_OPEN;
        if (!FUN_0040b030()) {
            DAT_00a3c958 |= BRIEFING_PAUSED;
            FUN_00652db0(!FUN_0040b030());
        }
        break;
    case 0:
        switch (a) {
        case IDOK:
            dialog->FUN_006278e0(-1);
            DAT_00a3c958 &= ~BRIEFING_OPEN;
            break;
        case 0x558: {
            Class_0073ac24 *mission = DAT_00767abc->field_1c;
            if (DAT_00a3c954 < mission->field_64.field_8 - 1) {
                DAT_00a3c954++;
                show_number(dialog, text, mission->field_64.field_8);
            }
            if (DAT_00a3c954 >= 0)
                FUN_00624ad0(dialog, *mission->FUN_00624580(DAT_00a3c954));
            break;
        }
        case 0x559: {
            Class_0073ac24 *mission = DAT_00767abc->field_1c;
            if (DAT_00a3c954 > 0) {
                DAT_00a3c954--;
                show_number(dialog, text, mission->field_64.field_8);
            }
            if (DAT_00a3c954 >= 0)
                FUN_00624ad0(dialog, *mission->FUN_00624580(DAT_00a3c954));
            break;
        }
        }
        // and what a timer does
    case WM_TIMER:
        if (DAT_00a3c958 & BRIEFING_CHANGED) {
            DAT_00a3c958 &= ~BRIEFING_CHANGED;
            show_number(dialog, text, DAT_00767abc->field_1c->field_64.field_8);
            FUN_006253a0(dialog);
        }
        break;
    case 2:
        DAT_00a3c958 &= ~BRIEFING_OPEN;
        if (DAT_00a3c958 & BRIEFING_PAUSED) {
            FUN_00652db0(!FUN_0040b030());
            DAT_00a3c958 &= ~BRIEFING_PAUSED;
        }
        break;
    case WM_KEYDOWN:
        switch (b & 0xff) {
        case VK_RETURN:
        case VK_ESCAPE:
            dialog->FUN_006278e0(-1);
            DAT_00a3c958 &= ~BRIEFING_OPEN;
        }
        break;
    }
    int result = FUN_00629760(dialog, message, a, b);
    text.release();
    return result;
}

Type_006fe590 *Class_0073ac24::FUN_00624580(int index)
{
    return &field_64.field_4[index];
}

// The copy constructor, out of line
Type_006fe590 *Type_006fe590::FUN_00624a90(const Type_006fe590 *other)
{
    const Type_006fe590 *text = *(const Type_006fe590 *volatile *)&other;
    *(Buffer *volatile *)&field_0 = 0;
    field_0 = text->field_0;
    field_0->field_0++;
    return this;
}

// --- the credits ------------------------------------------------------------

extern "C" BYTE DAT_00a3c960;           // bit 0: the window behind is let go of
extern "C" Class_0073b1bc *DAT_00a3c964;    // the window
extern "C" Class_0073b1bc *DAT_00a3c968;    // the one behind it
extern "C" int DAT_00a3c96c;            // bit 0: they're shown
extern "C" Type_006fe590 *DAT_00a3c97c; // the text left to show
extern "C" Class_0073b1bc *const DAT_0073b0e4;  // none

extern "C" void FUN_006255a0()
{
    if (DAT_00a3c968)
        DAT_00a3c968->give_up();
}

extern "C" void FUN_00625580()
{
    DAT_00a3c968 = 0;
    atexit(FUN_006255a0);
}

extern "C" void FUN_006255e0()
{
    if (!(DAT_00a3c960 & 1)) {
        DAT_00a3c960 |= 1;
        if (DAT_00a3c964)
            DAT_00a3c964->give_up();
    }
}

extern "C" void FUN_006255c0()
{
    DAT_00a3c964 = 0;
    atexit(FUN_006255e0);
}

// The credits' window's procedure: Escape or a click ends them
extern "C" int __stdcall FUN_00625900(Class_0073b1bc *dialog, unsigned message, int a, int b)
{
    if ((message == WM_KEYDOWN || message == WM_LBUTTONUP)
        && ((BYTE)b == VK_ESCAPE || message == WM_LBUTTONUP) && DAT_00a3c96c & 1) {
        dialog->FUN_006278e0(-1);
        if (DAT_00a3c968 && DAT_00a3c968->FUN_00546c50_s3())
            DAT_00a3c968->FUN_006278e0(-1);
        Class_0073b1bc *none = DAT_0073b0e4;
        if (DAT_00a3c968)
            DAT_00a3c968->give_up();
        DAT_00a3c968 = none;
        DAT_00a3c96c &= ~1;
        Type_006fe590 *text = DAT_00a3c97c;
        if (text) {
            text->destroy();
            FUN_0071e2bc(text);
            DAT_00a3c97c = 0;
        }
    }
    return FUN_00629760(dialog, message, a, b);
}

// The next line of the credits' file that says something: without the spaces
// before it and the control characters after it, "//" comments passed over;
// 0 at the end
extern "C" char *__stdcall FUN_00626cd0(Class_0073d078 *file, char *line)
{
    while (!(file->field_8 & 1)) {
        Class_0073d078 *read = file->FUN_006f4200(line, 0x104, '\n');
        if (!(read->field_4 & 3) || read->field_8)
            break;
        char *start = line;
        while (*start == ' ' || *start == '\t')
            start++;
        for (int length = strlen(line); length; length--) {
            if (line[length - 1] >= ' ' || line[length - 1] <= 0)
                break;
            line[length - 1] = 0;
        }
        if ((*start != '/' || start[1] != '/') && *start)
            return start;
    }
    return 0;
}
