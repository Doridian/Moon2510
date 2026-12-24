// The menu's word, as it's first drawn, that two of the game's directories
// have no files, and its setting not to say it again. Lost Souls' own.
#include <windows.h>
#include <string.h>
#include "dialog.h"
#include "widgets.h"
#include "settings.h"
#include "index.h"

extern "C" HINSTANCE DAT_00a6a104;      // the texts' module
extern "C" int LSDAT_00a5e43c;          // 0 the menu isn't drawn yet, 1 it is, 2 it's asked
extern "C" const char LSDAT_007713b8[]; // every file of a directory
extern "C" int DAT_00a3d238;            // the screen's width
extern "C" int DAT_00a3d23c;            // and height
extern "C" Class_0073c898 **DAT_00a3d2ec;   // the looks

enum {
    DIRECTORY_1 = 0x1900,               // the texts in the program: the two directories,
    DIRECTORY_2 = 0x1700,
    SETTINGS_KEY = 0x1f37,              // the settings' key,
    SAY_IT = 0x1f3b,                    // and the setting
    DIALOG = 0x3cb3,
    NOT_AGAIN = 0x418
};

// A text the program has, by its number
static __forceinline void program_text(Type_006fe590 *text, unsigned id)
{
    char own[256];
    unsigned length = LoadStringA(DAT_00a6a104, id, own, 255);
    if (!text->field_0)
        text->FUN_006fe590(length);
    else if (text->field_0->field_0 > 1 || text->field_0->field_4 < length)
        text->FUN_006fe660(text->field_0->field_8 + length);
    memcpy(text->field_0->field_c, own, length);
    text->field_0->field_8 = length;
    text->field_0->field_c[length] = 0;
}

// Whether a directory of the two has no file
extern "C" int __stdcall LS_006671c0()
{
    Type_006fe590 one;
    one.field_0 = 0;
    one.init();
    Type_006fe590 two;
    two.field_0 = 0;
    two.init();
    Type_006fe590 found;
    found.field_0 = 0;
    found.init();
    program_text(&one, DIRECTORY_1);
    one.append(LSDAT_007713b8);
    program_text(&two, DIRECTORY_2);
    two.append(LSDAT_007713b8);
    int missing = 1;
    int search = DAT_00759f58.FUN_006fcd00(one.field_0->field_c, &found);
    if (search >= 0) {
        DAT_00759f58.FUN_006fd2d0(search);
        search = DAT_00759f58.FUN_006fcd00(two.field_0->field_c, &found);
        if (search >= 0) {
            DAT_00759f58.FUN_006fd2d0(search);
            missing = 0;
        }
    }
    found.release();
    two.release();
    one.release();
    return missing;
}

// The dialog's procedure
extern "C" int __stdcall LS_00666d10(Class_0073b1bc *dialog, unsigned message, int id, int param)
{
    if (message == 0 && id == 1) {
        if (((Class_0073b264 *)dialog->FUN_0062a140(NOT_AGAIN))->FUN_0062d460()) {
            Type_006fe590 key;
    key.field_0 = 0;
            program_text(&key, SETTINGS_KEY);
            Type_005f4bf0 settings(key.field_0->field_c);
            key.release();
            Type_006fe590 name;
    name.field_0 = 0;
            program_text(&name, SAY_IT);
            DWORD value = 0;
            RegSetValueExA(settings.field_0, name.field_0->field_c, 0, REG_DWORD,
                           (const BYTE *)&value, sizeof value);
            name.release();
        }
        dialog->FUN_006278e0(-1);
    }
    return FUN_00629760(dialog, message, id, param);
}

extern "C" void __stdcall LS_00666f00()
{
    if (LSDAT_00a5e43c == 0) {
        LSDAT_00a5e43c = 1;
        return;
    }
    if (LSDAT_00a5e43c != 1)
        return;
    LSDAT_00a5e43c = 2;
    Type_006fe590 key;
    key.field_0 = 0;
    program_text(&key, SETTINGS_KEY);
    Type_005f4bf0 settings(key.field_0->field_c);
    key.release();
    Type_006fe590 name;
    name.field_0 = 0;
    program_text(&name, SAY_IT);
    int say = settings.read_or(name.field_0->field_c, 1) && LS_006671c0();
    name.release();
    if (say) {
        Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof *dialog);
        if (dialog)
            dialog = dialog->FUN_00626d60();
        dialog->FUN_00627070((const char *)(size_t)DIALOG, DAT_00a3d2ec[58]);
        dialog->FUN_00629420(LS_00666d10, 0, 1, 0);
        dialog->FUN_00629d30((dialog->field_20.left - dialog->field_20.right + DAT_00a3d238) / 2,
                             (dialog->field_20.top - dialog->field_20.bottom + DAT_00a3d23c) / 2,
                             -1);
        dialog->FUN_00629520(5);
        if (--dialog->field_4 == 0)
            dialog->FUN_006ffca0(1);
    }
}
