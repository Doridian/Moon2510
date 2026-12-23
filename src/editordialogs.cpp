// The map editor's dialogs and its menu's commands (0x6c0e80, 0x6c5070).
#include <windows.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"

extern "C" int DAT_00a3d238;            // the screen's width
extern "C" unsigned DAT_00752078;       // bit 4: its place is found again each time
extern "C" const char DAT_007544e4[];   // "translateEditorInvalidName"
extern "C" const GUID DAT_0073ded8;     // no id

typedef int(__stdcall *DialogProcedure)(Class_0073b1bc *dialog, unsigned message, int id, int param);

extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int a);
extern "C" int __stdcall FUN_0051a020(Class_0073b1bc *window, unsigned message, int a, int b);
extern "C" int __stdcall FUN_006b32f0(Class_0073b1bc *dialog, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006b37e0(Class_0073b1bc *dialog, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006b4ab0(Class_0073b1bc *dialog, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006b5040(Class_0073b1bc *dialog, unsigned message, int id, int param);

// A dialog of the resources opened, for its procedure to keep
static __forceinline void open_dialog(int resource, DialogProcedure procedure)
{
    Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    dialog = dialog ? dialog->FUN_00626db0(MAKEINTRESOURCEA(resource), 0) : 0;
    dialog->FUN_00629420(procedure, 0, 1, 0);
    dialog->give_up();
}

void Class_0073cd9c::FUN_006c0e80(int id)
{
    switch (id) {
    case 0x9d84:                        // saved, under the name it has
        FUN_006ab5f0(0);
        if (!FUN_006bf630(1) || !FUN_006c4cb0(0))
            break;
        if (DAT_00a469dc.field_0->field_8) {
            if (!DAT_00a66a2c && DAT_00a469dc.own_char(0) == '!') {
                LSType_00715ff0 text;
                text.init();
                look_up_text(&text, DAT_007544e4);
                FUN_006279d0(text.field_0->field_c, 0, 0, 0, 0, 0, 0);
                text.release();
                break;
            }
            DAT_00767abc->SaveLnd(DAT_00a469dc.field_0->field_c, &DAT_0073ded8, 0);
            SaveMisAndLnd(DAT_00a469dc.field_0->field_c, &DAT_0073ded8, 0);
            break;
        }
        open_dialog(0x3c9d, FUN_006b5040);
        break;
    case 0x9da0:
        open_dialog(0x80, FUN_006b32f0);
        break;
    case 0x9da1:
        open_dialog(0x7f, FUN_006b37e0);
        break;
    case 0x9da3:
        open_dialog(0x81, FUN_006b4ab0);
        break;
    case 0x9da7:                        // saved under another
        if (FUN_006bf630(1) && FUN_006c4cb0(0))
            open_dialog(0x3c9d, FUN_006b5040);
        break;
    }
}

// The window beside the panel opened, with a list in it (its child 0x3e8), in
// the place of the one before. Its place is right of the panel's, a square of
// 0.171875 of the screen's width
void Class_0073cd9c::FUN_006c5070(int style)
{
    int width = (int)(DAT_00a3d238 * 0.171875f);
    RECT place = {0, 0, 0, 0};
    if (DAT_00752078 & 0x10
        || field_884.left == field_884.right && field_884.top == field_884.bottom) {
        field_884 = DAT_00a3d25c->field_20;
        field_884.right = DAT_00a3d238;
        field_884.left = DAT_00a3d238 - width;
        field_884.top -= width;
        field_884.bottom = field_884.top + width;
    }
    if (DAT_00a469c4) {
        DAT_00a469c4->FUN_006278e0(-1);
        set_window(DAT_00a469c4, (Class_0073b1bc *)DAT_0073cd98);
    }
    Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    dialog = dialog ? dialog->FUN_00626e10(style | 0x400101, &field_884, 0) : 0;
    if (DAT_00a469c4)
        DAT_00a469c4->give_up();
    DAT_00a469c4 = dialog;
    dialog->FUN_00629420(FUN_0051a020, 0, 0, 0);
    place = DAT_00a469c4->FUN_00629fb0();
    RECT edge = (*DAT_00a3d2ec)->found_piece_freed(0, 1);   // the frame's sides left out
    place.top += edge.bottom - edge.top;
    edge = (*DAT_00a3d2ec)->found_piece_freed(0, 2);
    place.bottom += edge.top - edge.bottom;
    edge = (*DAT_00a3d2ec)->found_piece_freed(0, 4);
    place.right += edge.left - edge.right;
    place.left = place.right - place.bottom + place.top;
    Class_0073bd58 *view = (Class_0073bd58 *)FUN_006f32e0(sizeof(Class_0073bd58));
    view = view ? view->FUN_0062e270() : 0;
    view->FUN_0062e490(0x90000000, &place, DAT_00a469c4, 0x3e8, DAT_00a3d2ec[20]);
}
