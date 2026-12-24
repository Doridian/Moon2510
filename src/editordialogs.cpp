// The map editor's dialogs and its menu's commands (0x6c0e80, 0x6c5070).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"

extern "C" const char DAT_00754418[];   // teren%d
extern "C" const char DAT_00759e7c[];   // no text
extern "C" const char DAT_007544c0[];   // teren8
extern "C" const char DAT_007544c8[];   // "translateEditorNoname"
extern "C" Class_0072dd94 *DAT_00a40254;    // the command a dialog gives as it's closed: the
extern "C" Class_0072dd94 *DAT_00a40290;    // kinds' dialog, and the new map's
extern "C" const GUID DAT_0091c8a8;     // the level's tiles, in the index
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...);
extern "C" int __stdcall FUN_0056b430(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall FUN_006abd00(Class_0073a940 *level, RECT tiles, int layer);
extern "C" void FUN_006545c0();

extern "C" int DAT_00a3d238;            // the screen's width
extern "C" unsigned DAT_00752078;       // bit 4: its place is found again each time
extern "C" const char DAT_007544e4[];   // "translateEditorInvalidName"
extern "C" const GUID DAT_0073ded8;     // no id

typedef int(__stdcall *DialogProcedure)(Class_0073b1bc *dialog, unsigned message, int id, int param);

extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int a);
extern "C" int __stdcall FUN_0051a020(Class_0073b1bc *window, unsigned message, int a, int b);
extern "C" int __stdcall FUN_006b37e0(Class_0073b1bc *dialog, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006b5040(Class_0073b1bc *dialog, unsigned message, int id, int param);

// A dialog of the resources opened, for its procedure to keep
static __forceinline void open_dialog(int resource, DialogProcedure procedure)
{
    Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    dialog = dialog ? dialog->FUN_00626db0(MAKEINTRESOURCE(resource), 0) : 0;
    dialog->FUN_00629420(procedure, 0, 1, 0);
    dialog->give_up();
}

static __forceinline void press(Class_0073b1bc *dialog, int id, int pressed)
{
    ((Class_0073b264 *)dialog->FUN_0062a140(id))->FUN_0062d470(pressed);
}

static __forceinline int is_pressed(Class_0073b1bc *dialog, int id)
{
    return ((Class_0073b264 *)dialog->FUN_0062a140(id))->FUN_0062d460();
}

// Which of the eight sets of the ground's kinds is chosen: the first if none is
static __forceinline int chosen_kinds(Class_0073b1bc *dialog)
{
    int kinds;
    for (kinds = 0; kinds < 8; kinds++)
        if (is_pressed(dialog, kinds + 0x471))
            break;
    return kinds < 8 ? kinds : 0;
}

// The eighth set's button, shown only if the game's files have it
static __forceinline void show_eighth(Class_0073b1bc *dialog)
{
    GUID id = *FUN_00465e80(0x1104, DAT_00759e7c, DAT_007544c0);
    int there = memcmp(&id, &DAT_0073ded8, sizeof(GUID));
    ((Class_0073b264 *)dialog->FUN_0062a140(0x478))->FUN_0062b3e0(there ? 5 : 0);
}

// The dialog of a new map: its size, its ground's kinds and height, its kind
// and its names. The command that makes it is given as it closes
extern "C" int __stdcall FUN_006b32f0(Class_0073b1bc *dialog, unsigned message, int id, int param)
{
    switch (message) {
    case 0:
        switch ((unsigned)id) {
        case 1: {
            New_map *map = (New_map *)FUN_006f32e0(sizeof(New_map));
            int kinds = chosen_kinds(dialog);
            sprintf(map->tiles, DAT_00754418, kinds + 1);
            DAT_00a469e4 = kinds;
            if (is_pressed(dialog, 0x47d))
                map->kind = is_pressed(dialog, 0x55b) ? 1 : 0;
            else if (is_pressed(dialog, 0x47b))
                map->kind = 2;
            map->base = ((Class_0073b690 *)dialog->FUN_0062a140(0x492))->field_98;
            if (is_pressed(dialog, 0x46d)) {
                map->width = 0x60;
                map->height = 0x60;
            } else if (is_pressed(dialog, 0x418)) {
                map->width = 0xa0;
                map->height = 0xa0;
            } else if (is_pressed(dialog, 0x46e)) {
                map->width = 0xc0;
                map->height = 0x100;
            } else if (is_pressed(dialog, 0x46f)) {
                map->width = 0x100;
                map->height = 0x100;
            } else if (is_pressed(dialog, 0x479)) {
                map->width = 0x40;
                map->height = 0x50;
            } else {
                map->width = 0x40;
                map->height = 0x40;
            }
            dialog->FUN_0062aec0(0x47e, &DAT_00a469dc);
            dialog->LS_006374c0(0x46b, &DAT_00a469e0);
            if (!DAT_00a469e0.field_0->field_8) {
                LSType_00715ff0 name;
                DAT_00a469dc.LS_00717dd0(&name);
                DAT_00a469e0.ref(&name);
                name.release();
            }
            DAT_00a40290 = new_command();
            DAT_00a40290->field_c = COMMAND_NEW_MAP;
            DAT_00a40290->field_18 = ADDRESS_WORD(map);
            dialog->FUN_006278e0(-1);
            break;
        }
        case 2:
            dialog->FUN_006278e0(-1);
            break;
        case 0x55b:
            if (is_pressed(dialog, 0x47b))
                press(dialog, 0x55b, 0);
            break;
        case 0x47b:
            press(dialog, 0x55b, 0);
            break;
        }
        break;
    case 1: {
        Class_0073b690 *height = (Class_0073b690 *)dialog->FUN_0062a140(0x492);
        height->FUN_00630700(0, 0x3200, 0);
        height->field_88 = 0x100;
        height->field_8c = 0x100;
        height->FUN_006307c0(0x800);
        for (int i = 0; i < 8; i++)
            press(dialog, i + 0x471, 0);
        press(dialog, DAT_00a469e4 + 0x471, 1);
        press(dialog, 0x46d, 1);
        press(dialog, 0x47d, 1);
        press(dialog, 0x47b, 0);
        press(dialog, 0x55b, 1);
        LSType_00715ff0 name;
        name.init();
        look_up_text(&name, DAT_007544c8);
        dialog->FUN_0062afc0(0x46b, &name);
        show_eighth(dialog);
        DAT_00a40290 = 0;
        dialog->FUN_00629520(5);
        name.release();
        break;
    }
    case 2:
        if (DAT_00a40290)
            queue_command(DAT_00a40290);
        break;
    }
    return FUN_00629760(dialog, message, id, param);
}

// The dialog of the level's properties: its ground's kinds, its kind, its
// names and the height its colours on the map start from
extern "C" int __stdcall FUN_006b4ab0(Class_0073b1bc *dialog, unsigned message, int id, int param)
{
    switch (message) {
    case 0:
        switch ((unsigned)id) {
        case 1: {
            int kinds = chosen_kinds(dialog);
            DAT_00a40254 = new_command();
            DAT_00a40254->field_c = COMMAND_KINDS;
            DAT_00a40254->field_18 = kinds;
            int is_set = 1;
            if (is_pressed(dialog, 0x47d))
                DAT_00767abc->field_48.field_14 = is_pressed(dialog, 0x55b) ? 1 : 0;
            else if (is_pressed(dialog, 0x47b))
                DAT_00767abc->field_48.field_14 = 2;
            else
                is_set = 0;
            if (is_set && DAT_009d08c4 == DAT_00767abc)
                FUN_0056b430(-1, -1, -1, -1, -1, 1);
            dialog->LS_006374c0(0x46b, &DAT_00a469e0);
            dialog->FUN_0062aec0(0x46c, &DAT_00a469dc);
            if (!DAT_00a469e0.field_0->field_8) {
                LSType_00715ff0 name, copy;
                DAT_00a469dc.LS_00717dd0(&name);
                copy.copy(&name);
                DAT_00a469e0.ref(&copy);
                copy.release();
                name.release();
            }
            Type_006fe590 bytes, name;
            DAT_00a469e0.LS_00717cd0(&bytes);
            name.copy(&bytes);
            Class_0073a940 *level = DAT_00767abc;
            level->field_18.assign(name.field_0->field_c);
            look_up_text(&level->field_1c, level->field_18.field_0->field_c);
            name.release();
            bytes.release();
            FUN_006545c0();
            dialog->FUN_006278e0(-1);
            break;
        }
        case 2:
            dialog->FUN_006278e0(-1);
            break;
        case 0x55b:
            if (is_pressed(dialog, 0x47b))
                press(dialog, 0x55b, 0);
            break;
        case 0x47b:
            press(dialog, 0x55b, 0);
            break;
        }
        break;
    case 1: {
        Class_0073b690 *height = (Class_0073b690 *)dialog->FUN_0062a140(0x492);
        height->FUN_00630700(0, 0x1ffe, 0);
        height->field_88 = 0x1ff;
        height->field_8c = 0x1ff;
        height->FUN_006307c0(DAT_00767abc->field_2c);
        Type_006fe590 tiles;            // the set, by the number at the file's name's end
        DAT_00759f58.FUN_006f7a70(&tiles, &DAT_0091c8a8);
        int dot = tiles.FUN_006ff580('.', -1);
        DAT_00a469e4 = atoi(&tiles.own_char(dot - 1)) - 1;
        press(dialog, DAT_00a469e4 + 0x471, 1);
        switch (DAT_00767abc->field_48.field_14) {
        case 0:
            press(dialog, 0x47d, 1);
            press(dialog, 0x55b, 0);
            break;
        case 1:
            press(dialog, 0x47d, 1);
            press(dialog, 0x55b, 1);
            break;
        case 2:
            press(dialog, 0x47b, 1);
            press(dialog, 0x55b, 0);
            break;
        }
        dialog->FUN_0062afc0(0x46b, &DAT_00a469e0);
        dialog->LS_00637670(0x46c, &DAT_00a469dc);
        show_eighth(dialog);
        DAT_00a40254 = 0;
        dialog->FUN_00629520(5);
        tiles.release();
        break;
    }
    case 2:
        if (DAT_00a40254)
            queue_command(DAT_00a40254);
        else
            FUN_006abd00(DAT_00767abc, DAT_00767abc->field_8, 0);
        break;
    case 0x114:
        DAT_00767abc->field_2c = param;
        if (DAT_009d08c4 == DAT_00767abc)
            FUN_0056b430(-1, -1, -1, -1, -1, 1);
        return 1;
    }
    return FUN_00629760(dialog, message, id, param);
}

void Class_0073cd9c::FUN_006c0e80(int id)
{
    switch ((unsigned)id) {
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
