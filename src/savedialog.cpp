// The dialog where a game is saved or loaded (src/dialog.h's
// Class_00734f14): its files by their titles, and the questions it asks
// before it replaces, deletes or loads one.
#include "dialog.h"
#include "dialogtext.h"
#include "index.h"

extern "C" int DAT_00745420;            // the game's state: 4 in the menus
extern "C" Class_0073d150 *const DAT_00733cb0;  // 0, in .rdata

extern "C" int DAT_00780970;            // the answer to the question: -1 none yet, 6 yes
extern "C" Class_0072b6a0 DAT_00780900; // the saves' numbers
extern "C" BYTE DAT_00780914, DAT_00780924, DAT_0076d050, DAT_0076d068, DAT_0076d078;
extern "C" int DAT_0076d07c[20001];     // the numbers seen

// The saves (__stdcall): one loaded, saved with a title, deleted; its time;
// what's wrong with one (0 nothing, 1 the land has changed, its name in
// land; 2 another version, 3 and 4 a file missing); a title for a new one;
// the number in a file's name, or -1
extern "C" int __stdcall FUN_00464da0(const char *file, int a);
extern "C" int __stdcall FUN_004655d0(const char *file, const char *title, int a);
extern "C" int __stdcall FUN_004672a0(const char *file);
extern "C" int __stdcall FUN_00466d30(const char *file, SYSTEMTIME *out);
extern "C" BYTE __stdcall FUN_00466bc0(const char *file, Type_006fe590 *land);
extern "C" void __stdcall FUN_004674a0(Type_006fe590 *out);

// A string passed by value: a copy, which who gets it lets go of
struct Passed_text : public Type_006fe590 {
    __forceinline Passed_text(const Type_006fe590 &text)
    {
        *(Buffer *volatile *)&field_0 = 0;
        field_0 = text.field_0;
        field_0->field_0++;
    }
};
extern "C" int __stdcall FUN_00467620(Passed_text file);

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" int __stdcall FUN_0064f300(int menu);
extern "C" int __stdcall FUN_006595b0(const char *text);    // a text to the console

// A message's window: its text, its buttons, where its answer goes
extern "C" Class_0073b1bc *__stdcall FUN_006279d0(const char *text, unsigned buttons, int a,
                                                  int *answer, Class_0073c898 *look, int b, int c);

// The window behind closed, if it's open, and let go of
static __forceinline void close_behind(Class_00734f14 *dialog)
{
    if (dialog->field_68 && dialog->field_68->FUN_00546c50_s3())
        dialog->field_68->FUN_006278e0(-1);
    Class_0073b1bc *none = *(Class_0073b1bc *const *)&DAT_00733cb0;
    if (dialog->field_68)
        dialog->field_68->give_up();
    dialog->field_68 = none;
}

// A string's constructor: 0, then the empty string
static __forceinline void construct(Type_006fe590 &text)
{
    *(Type_006fe590::Buffer *volatile *)&text.field_0 = 0;
    text.init();
}

// And its destructor
static __forceinline void destruct(Type_006fe590 &text)
{
    text.release();
    text.field_0 = 0;
}

Class_00734f14 *Class_00734f14::FUN_00520750()
{
    FUN_00626d60();
    field_68 = 0;
    start_array(field_80);
    start_array(field_94);
    construct(field_ac);
    construct(field_b0);
    field_78 = 0;
    field_6c = 0;
    set_vftable(this, &Class_00734f14::vftable);
    field_7c = 1;
    return this;
}

// The destructor of an array of strings, inline
static __forceinline void destroy_strings(Class_00734fac &array)
{
    set_vftable(&array, &Class_0072b690::vftable);
    if (array.field_4) {
        FUN_006ffd10(array.field_4, array.field_8);
        FUN_0071e2bc(array.field_4);
        array.field_4 = 0;
    }
    set_vftable(&array, &Class_0072b394::vftable);
}

Class_00734f14 *Class_00734f14::FUN_005207f0(unsigned flags)
{
    set_vftable(this, &Class_00734f14::vftable);
    destruct(field_b0);
    destruct(field_ac);
    destroy_strings(field_94);
    destroy_strings(field_80);
    if (field_68)
        field_68->give_up();
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00734fac *Class_00734fac::FUN_00520900(unsigned flags)
{
    destroy_strings(*this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_005221d0(Class_0073b1bc *window, unsigned message, int a, int b);

extern "C" Class_00734f14 *__stdcall FUN_00520950(int load, int number, Class_0073b1bc *over)
{
    Class_00734f14 *dialog = (Class_00734f14 *)FUN_006f32e0(sizeof(Class_00734f14));
    if (dialog)
        dialog = dialog->FUN_00520750();
    else
        dialog = 0;
    dialog->field_70 = load;
    dialog->field_74 = number;
    if (over) {
        Class_0073b1bc *behind = dialog->field_68;
        dialog->field_68 = over;
        over->field_4++;
        if (behind && --behind->field_4 == 0)
            behind->FUN_006ffca0(1);
    } else
        close_behind(dialog);
    if (!dialog->field_70)
        dialog->FUN_00627070(0x9d, 0);
    else
        dialog->FUN_00627070(0x3caa, 0);
    dialog->FUN_00629420(FUN_005221d0, 0, 1, 0);
    if (number == -1) {
        POINT place;
        FUN_004f7600(dialog->field_20.right - dialog->field_20.left,
                     dialog->field_20.bottom - dialog->field_20.top, &place);
        dialog->FUN_00629d30(place.x, place.y, -1);
        dialog->FUN_00629520(5);
    }
    return dialog;
}

int Class_00734f14::FUN_00520a60()
{
    return 22;
}

extern "C" int __stdcall FUN_005221d0(Class_0073b1bc *window, unsigned message, int a, int b)
{
    Class_00734f14 *dialog = (Class_00734f14 *)window;
    switch (message) {
    case 1:
        dialog->FUN_00522980();
        return 1;
    case 2:
        if (dialog->field_6c && FUN_0040b030()) {
            dialog->field_6c = 0;
            FUN_00652db0(0);
        }
        if (dialog->field_70 == 1) {
            if (!dialog->field_7c && dialog->field_b0.field_0->field_8 > 0
                && FUN_00464da0(dialog->field_b0.field_0->field_c, 1)) {
                close_behind(dialog);
                return 1;
            }
            close_behind(dialog);
            if (DAT_00745420 == 4) {
                if (dialog->field_74 == -1)
                    dialog->field_74 = 0;
                FUN_0064f300(dialog->field_74);
                return 1;
            }
        }
        return 1;
    case 0:
        switch ((unsigned)a) {
        case 2:
            dialog->field_7c = 1;
            dialog->FUN_006278e0(-1);
            return 1;
        case 0x55a:
            dialog->FUN_00522e10();
            return 1;
        case 0x9d84:
            dialog->FUN_00522bb0();
            return 1;
        case 0x9d95: {
            int index = dialog->field_a8->selection();
            if (index != -1) {
                dialog->field_b4 = index;
                dialog->FUN_005231e0(2, &dialog->field_94.at(index));
                return 1;
            }
            break;
        }
        }
        return 1;
    case 0x203:
        if (a == 0x559 && dialog->field_a8->selection() != -1) {
            if (!dialog->field_70)
                dialog->FUN_00522bb0();
            else
                dialog->FUN_00522e10();
        }
        return 1;
    case 0x113:
        if (!dialog->FUN_00522610())
            FUN_00629760(dialog, 0x113, a, b);
        return 1;
    case 0x101: {
        unsigned key = b & 0xff;
        if (key == 8) {
            int index = dialog->field_a8->selection();
            int focus;
            if (index != -1 && dialog->FUN_005463a0_s28(&focus) == dialog->field_a8) {
                dialog->field_b4 = index;
                dialog->FUN_005231e0(2, &dialog->field_94.at(index));
            }
        } else if (key == 0x1b) {
            if (!dialog->field_70 && dialog->field_a8->selection() != -1) {
                dialog->field_a8->FUN_00634dc0(-1);
                return 1;
            }
            dialog->field_7c = 1;
            dialog->FUN_006278e0(-1);
        } else if (key == 13) {
            if (!dialog->field_70)
                dialog->FUN_00522bb0();
        } else
            FUN_00629760(dialog, 0x101, a, b);
        return 1;
    }
    case 0x11:
        if (a == 0x559 && !dialog->field_70) {
            int index = dialog->field_a8->selection();
            if (index != -1) {
                Class_0073badc *title = (Class_0073badc *)dialog->FUN_0062a140(0x499);
                if (title)
                    title->FUN_0062b8c0(&dialog->field_94.at(index));
            }
        }
    default:
        FUN_00629760(window, message, a, b);
        return 1;
    }
}

STATIC_STRING(DAT_00780920, FUN_00522950)
STATIC_STRING(DAT_0078091c, FUN_00522920)
STATIC_STRING(DAT_00780918, FUN_005228f0)

// Whether a string is a text
static __forceinline int is_text(const Type_006fe590 &string, const char *text)
{
    if (strlen(text) != string.field_0->field_8)
        return 0;
    return strcmp(string.field_0->field_c, text) == 0;
}

// MFC's RemoveAt, inline
static __forceinline void remove_string(Class_00734fac &array, int index)
{
    int move = array.field_8 - (index + 1);
    FUN_006ffd10(array.field_4 + index, 1);
    if (move)
        memcpy(&array.field_4[index], &array.field_4[index + 1], move * sizeof *array.field_4);
    array.field_8--;
}

int Class_00734f14::FUN_00522610()
{
    if (field_78) {
    if (DAT_00780970 != -1) {
    if (DAT_00780970 == 6) {
        int index = field_a8->selection();
        if (index == field_b4) {
            if (field_78 == 1) {
                START_STATIC(DAT_00780920, DAT_00780924, 1, FUN_00522950)
                Class_0073badc *title = (Class_0073badc *)FUN_0062a140(0x499);
                title->FUN_0062b830(&DAT_00780920);
                if (FUN_004655d0(field_80.at(index).field_0->field_c,
                                 DAT_00780920.field_0->field_c, 1)) {
                    START_STATIC(DAT_0078091c, DAT_00780924, 2, FUN_00522920)
                    look_up(DAT_0078091c, "translateConsoleSaveMessage");
                    FUN_006595b0(DAT_0078091c.field_0->field_c);
                }
            } else if (field_78 == 2) {
                if (FUN_004672a0(field_80.at(index).field_0->field_c)) {
                    if (!field_70) {
                        Class_0073badc *title = (Class_0073badc *)FUN_0062a140(0x499);
                        if (title) {
                            START_STATIC(DAT_00780918, DAT_00780924, 4, FUN_005228f0)
                            title->FUN_0062b830(&DAT_00780918);
                            if (is_text(DAT_00780918, field_94.at(index).field_0->field_c))
                                title->FUN_0062b8c0(&field_ac);
                        }
                    }
                    field_a8->FUN_006331e0(index);
                    remove_string(field_80, index);
                    remove_string(field_94, index);
                }
                field_78 = 0;
                return 1;
            }
            field_7c = 0;
            FUN_006278e0(-1);
        }
    }
    field_78 = 0;
    }
    return 1;
    }
    return 0;
}

extern "C" void __cdecl FUN_00522b70()
{
    destroy_array(DAT_00780900, &Class_0072b6b0::vftable);
}

void Class_00734f14::FUN_00522980()
{
    if (!(DAT_00780914 & 1)) {
        DAT_00780914 |= 1;
        start_array(DAT_00780900);
        atexit(FUN_00522b70);
    }
    if (DAT_00780900.field_8 > 0)
        DAT_00780900.field_8 = 0;
    memset(DAT_0076d07c, 0, sizeof DAT_0076d07c);
    field_a8 = (Class_0073b8b0 *)FUN_0062a140(0x559);
    FUN_00520a70(&field_80, &field_94, &DAT_00780900, DAT_0076d07c);
    FUN_005210b0(&field_80, &field_94, &DAT_00780900, DAT_0076d07c);
    // The last saved is the one chosen to load
    int count = field_94.field_8;
    int last = -1;
    FILETIME latest;
    latest.dwLowDateTime = 0;
    latest.dwHighDateTime = 0;
    for (int i = 0; i < count; i++) {
        field_a8->add_last(field_94.at(i).field_0->field_c);
        SYSTEMTIME time;
        FILETIME saved;
        FUN_00466d30(field_80.at(i).field_0->field_c, &time);
        SystemTimeToFileTime(&time, &saved);
        if (saved.dwHighDateTime > latest.dwHighDateTime
            || (saved.dwHighDateTime == latest.dwHighDateTime
                && saved.dwLowDateTime > latest.dwLowDateTime)) {
            latest = saved;
            last = i;
        }
    }
    if (!field_70) {
        FUN_004674a0(&field_ac);
        Class_0073badc *title = (Class_0073badc *)FUN_0062a140(0x499);
        if (title)
            title->FUN_0062b8c0(&field_ac);
    } else {
        FUN_00521530(&field_80, &field_94, &DAT_00780900);
        if (last != -1 && last < field_a8->field_54.field_8) {
            field_a8->FUN_00634dc0(last);
            field_a8->FUN_00633b60(last);
        }
    }
    FUN_005e4480(field_a8, 0);
    if (!FUN_0040b030()) {
        FUN_00652db0(1);
        field_6c = 1;
    }
    if (DAT_00780900.field_8 > 0)
        DAT_00780900.field_8 = 0;
}

STATIC_STRING(DAT_0076d074, FUN_00522de0)
STATIC_STRING(DAT_0076d070, FUN_00522db0)
STATIC_STRING(DAT_0076d06c, FUN_00522d80)

void Class_00734f14::FUN_00522bb0()
{
    if (field_70)
        return;
    START_STATIC(DAT_0076d074, DAT_0076d078, 1, FUN_00522de0)
    int index = field_a8->selection();
    Class_0073badc *title = (Class_0073badc *)FUN_0062a140(0x499);
    title->FUN_0062b830(&DAT_0076d074);
    if (!DAT_0076d074.field_0->field_8)
        return;
    if (index != -1) {
        field_b4 = index;
        FUN_005231e0(1, &field_94.at(index));
        return;
    }
    // A new file, its number after the greatest
    START_STATIC(DAT_0076d070, DAT_0076d078, 2, FUN_00522db0)
    int number = 0;
    Class_00734fac &files = field_80;
    int count = files.field_8;
    for (int i = 0; i < count; i++) {
        int found = FUN_00467620(*files.FUN_004961d0(i));
        if (found >= number)
            number = found + 1;
    }
    FUN_00521ea0(&DAT_0076d070, number);
    if (DAT_0076d070.field_0->field_8 > 0) {
        if (FUN_004655d0(DAT_0076d070.field_0->field_c, DAT_0076d074.field_0->field_c, 1)) {
            START_STATIC(DAT_0076d06c, DAT_0076d078, 4, FUN_00522d80)
            look_up(DAT_0076d06c, "translateConsoleSaveMessage");
            FUN_006595b0(DAT_0076d06c.field_0->field_c);
        }
        field_7c = 0;
        FUN_006278e0(-1);
    }
}

STATIC_STRING(DAT_0076d064, FUN_005231b0)
STATIC_STRING(DAT_0076d060, FUN_00523180)
STATIC_STRING(DAT_0076d05c, FUN_00523150)
STATIC_STRING(DAT_0076d058, FUN_00523120)
STATIC_STRING(DAT_0076d054, FUN_005230f0)

void Class_00734f14::FUN_00522e10()
{
    if (field_70 != 1)
        return;
    int index = field_a8->selection();
    if (index == -1)
        return;
    START_STATIC(DAT_0076d064, DAT_0076d068, 1, FUN_005231b0)
    BYTE wrong = FUN_00466bc0(field_80.at(index).field_0->field_c, &DAT_0076d064);
    if (!wrong) {
        field_7c = 0;
        field_b0.release();
        field_b0.field_0 = field_80.at(index).field_0;
        field_b0.field_0->field_0++;
        FUN_006278e0(-1);
        return;
    }
    START_STATIC(DAT_0076d060, DAT_0076d068, 2, FUN_00523180)
    if (wrong == 1) {
        field_7c = 1;
        field_b0.release();
        field_b0.field_0 = field_80.at(index).field_0;
        field_b0.field_0->field_0++;
        field_b4 = index;
        FUN_005231e0(3, &DAT_0076d064);
        return;
    }
    switch (wrong) {
    case 3:
    case 4:
        START_STATIC(DAT_0076d058, DAT_0076d068, 8, FUN_00523120)
        look_up(DAT_0076d058, "translateSaveLoadErrorMissingFileMessage");
        FUN_00408c50(&DAT_0076d060, DAT_0076d058.field_0->field_c, DAT_0076d064.field_0->field_c);
        break;
    default:
        START_STATIC(DAT_0076d054, DAT_0076d068, 0x10, FUN_005230f0)
        look_up(DAT_0076d054, "translateSaveLoadErrorVersionMessage");
        share_text(DAT_0076d060, DAT_0076d054);
        break;
    case 2:
        START_STATIC(DAT_0076d05c, DAT_0076d068, 4, FUN_00523150)
        look_up(DAT_0076d05c, "translateSaveLoadErrorVersionMessage");
        share_text(DAT_0076d060, DAT_0076d05c);
        break;
    }
    FUN_006279d0(DAT_0076d060.field_0->field_c, 0, 0, 0,
                 DAT_00745420 == 4 ? DAT_00a3d2ec[58] : 0, 0, 0);
}

STATIC_STRING(DAT_0076d04c, FUN_005234a0)
STATIC_STRING(DAT_0076d048, FUN_00523470)
STATIC_STRING(DAT_0076d044, FUN_00523440)
STATIC_STRING(DAT_0076d040, FUN_00523410)

void Class_00734f14::FUN_005231e0(int question, const Type_006fe590 *text)
{
    START_STATIC(DAT_0076d04c, DAT_0076d050, 1, FUN_005234a0)
    if (question == 1) {
        START_STATIC(DAT_0076d048, DAT_0076d050, 2, FUN_00523470)
        look_up(DAT_0076d048, "translateSaveLoadOverwriteMessage");
        FUN_00408c50(&DAT_0076d04c, DAT_0076d048.field_0->field_c, text->field_0->field_c);
    } else if (question == 2) {
        START_STATIC(DAT_0076d044, DAT_0076d050, 4, FUN_00523440)
        look_up(DAT_0076d044, "translateSaveLoadDeleteMessage");
        FUN_00408c50(&DAT_0076d04c, DAT_0076d044.field_0->field_c, text->field_0->field_c);
    } else {
        START_STATIC(DAT_0076d040, DAT_0076d050, 8, FUN_00523410)
        look_up(DAT_0076d040, "translateSaveLoadWarningLandChanged");
        FUN_00408c50(&DAT_0076d04c, DAT_0076d040.field_0->field_c, text->field_0->field_c);
    }
    Class_0073b1bc *message = FUN_006279d0(DAT_0076d04c.field_0->field_c, 4, 0, &DAT_00780970,
                                           DAT_00745420 == 4 ? DAT_00a3d2ec[58] : 0, 0, 0);
    if (message) {
        field_78 = question;
        RECT own = field_20;
        RECT box = message->field_20;
        message->FUN_00629d30(
            (own.right - own.left) / 2 - (box.right - box.left) / 2 + own.left,
            (own.bottom - own.top) / 2 - (box.bottom - box.top) / 2 + own.top, -1);
        message->FUN_00629520(5);
    } else
        field_78 = 0;
}
