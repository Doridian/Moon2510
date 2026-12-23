// The statistics after a game (src/dialog.h's Class_00734db4): the picture
// behind them, their tabs, and pages whose numbers and bars grow for two
// seconds when they're shown.
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "names.h"
#include "progress.h"
#include "port.h"

extern "C" int DAT_00745420;            // the game's state: 4 in the menus
extern "C" int DAT_00746398;            // the console's setting for 0x4b8930
extern "C" int DAT_007465b4;
extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" Type_006fe590 DAT_00789db0;  // the interface the game had before them
extern "C" int DAT_00a3d238, DAT_00a3d23c;      // the screen's size

// The level's part of them (0x767a3c): the parts', copied to the dialog
extern "C" Type_004c93a0 *DAT_00767a3c;
extern "C" int DAT_00767a40;
extern "C" int DAT_00767b2c, DAT_00767b30;      // the player's race, and whether it lost
extern "C" void FUN_0046a140();         // and let go of

extern "C" unsigned __int64 FUN_006f3060();     // the clock, and its rate measured
extern "C" int FUN_006f3070();

extern "C" void __stdcall FUN_004b8930(int value);
extern "C" void __stdcall FUN_004b8f50(int race, int lost);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *interface_name, int a);
extern "C" int __stdcall FUN_0064f300(int menu);
extern "C" void __stdcall FUN_00652db0(int paused);

// A file's hash in the archives, 0 if there's none, and its name, by its
// kind, a text and a number
extern "C" __int64 __cdecl FUN_00466910(int kind, const char *text, int number);

extern "C" Type_006fe590 *__cdecl FUN_0051b160(Type_006fe590 *out, const char *directory,
                                               const char *name, ...)
{
    TAKE_ARGUMENTS(name)
    FUN_006f5e50(out, directory, name, ARGUMENTS_AFTER(name));
    return out;
}

// --- the picture behind --------------------------------------------------------

__forceinline Class_00734d1c *Class_00734d1c::construct()
{
    FUN_00626d60();
    set_vftable(this, &Class_00734d1c::vftable);
    return this;
}

Class_00734d1c *Class_00734d1c::FUN_00519df0()
{
    return construct();
}

Class_00734d1c *Class_00734d1c::FUN_00519e10(unsigned flags)
{
    set_vftable(this, &Class_00734d1c::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00734d1c::FUN_0051a010()
{
    return 19;
}

extern "C" int __stdcall FUN_0051a020(Class_0073b1bc *window, unsigned message, int a, int b)
{
    return FUN_00629760(window, message, a, b);
}

int Class_00734d1c::FUN_00519e40(const RECT *where, int picture, int other, int a)
{
    FUN_00626f20(0x10400001, where, 0);
    FUN_00629420(FUN_0051a020, 0, 1, a);
    Class_0073b474 *shown = (Class_0073b474 *)FUN_006f32e0(sizeof(Class_0073b474));
    if (shown)
        shown = shown->FUN_0062be40();
    else
        shown = 0;
    if (!FUN_00466910(0x1607, DAT_00759e7c, picture)) {
        if (other != -1 && FUN_00466910(0x1607, DAT_00759e7c, other)) {
            picture = other;
        } else {
            picture &= ~0xe0;
            if (!FUN_00466910(0x1607, DAT_00759e7c, picture))
                picture = 0;
        }
    }
    Type_006fe590 file;
    shown->LS_00638c90(FUN_00462c40(&file, 0x1607, DAT_00759e7c, picture), 0x90000032, 0xd8f3, where,
                       this, 0xffff);
    file.release();
    return 1;
}

// --- the dialog ------------------------------------------------------------------

// A part's destructor: its name let go of
struct Type_0051a310 : public LSType_00715ff0 {
    void FUN_0051a310();
};

void Type_0051a310::FUN_0051a310()
{
    release();
    field_0 = 0;
}

Class_00734db4 *Class_00734db4::FUN_0051a270(unsigned flags)
{
    set_vftable(this, &Class_00734db4::vftable);
    set_vftable(&field_98, &Class_00730980::vftable);
    if (field_98.field_4) {
        Type_004c93a0 *part = field_98.field_4;
        for (int n = field_98.field_8; n; n--, part++)
            ((Type_0051a310 *)&part->field_11c)->FUN_0051a310();
        FUN_0071e2bc(field_98.field_4);
        field_98.field_4 = 0;
    }
    set_vftable(&field_98, &Class_0072b394::vftable);
    if (field_90)
        field_90->give_up();
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00734db4::FUN_0051a340()
{
    return 20;
}

// A page left, or come to
static __forceinline void leave(Class_00734e68 *page)
{
    page->FUN_005206d0();
    page->FUN_005204b0(0);
    page->restart(0);
}

static __forceinline void enter(Class_00734e68 *page)
{
    page->FUN_005206d0();
    page->restart(1);
}

// A slot set to another window, held before the old one is let go of
static __forceinline void set_held(Class_00734d1c *&slot, Class_00734d1c *window)
{
    Class_00734d1c *old = slot;
    slot = window;
    if (window)
        window->field_4++;
    if (old)
        old->give_up();
}

// The picture behind, kept once the dialog is gone if another is to follow it
// (LSDAT_00788cbc); set up at the start, let go of at the end
extern "C" Class_00734d1c *LSDAT_007a1ba4;
extern "C" BYTE LSDAT_007a1ba1;

extern "C" void LS_0051b350()
{
    if (!(LSDAT_007a1ba1 & 1)) {
        LSDAT_007a1ba1 |= 1;
        if (LSDAT_007a1ba4)
            LSDAT_007a1ba4->give_up();
    }
}

extern "C" void LS_0051b330()
{
    LSDAT_007a1ba4 = 0;
    atexit(LS_0051b350);
}

extern "C" int __stdcall FUN_00524b20(const Type_004c93a0 *a, const Type_004c93a0 *b);
extern "C" int __stdcall FUN_0051a350(Class_0073b1bc *window, unsigned message, int a, int b);

// The constructor: the level's parts copied, and sorted
__forceinline Class_00734db4 *Class_00734db4::construct()
{
    FUN_00626d60();
    field_90 = 0;
    field_98.FUN_00524b50(FUN_00524b20);
    set_vftable(&field_98, &Class_00734e4c::vftable);
    set_vftable(this, &Class_00734db4::vftable);
    field_94 = 0;
    if (LSDAT_007a1ba4)
        LSDAT_007a1ba4->give_up();
    LSDAT_007a1ba4 = 0;
    field_98.FUN_0046abb0(DAT_00767a40, -1, 1);
    Type_004c93a0 *to = field_98.field_4;
    const Type_004c93a0 *from = DAT_00767a3c;
    for (int count = DAT_00767a40; count; count--, to++, from++)
        to->FUN_0046b270(from);
    field_98.FUN_00525070(0, -1);
    return this;
}

// Opened: over a level that goes on (paused) or after one
extern "C" Class_00734db4 *__stdcall FUN_0051a040(int paused)
{
    if (paused) {
        FUN_00652db0(1);
        FUN_0064edb0(DAT_00a3d238, DAT_00a3d23c, "Interface", 1);
    }
    int lost = DAT_00767b30;
    int race = DAT_00767b2c;
    RECT all = { 0, 0, DAT_00a3d238, DAT_00a3d23c };
    int picture;
    switch (race) {
    case 1:
        picture = lost ? 0x29 : 0x2f;
        break;
    case 3:
        picture = lost ? 0x69 : 0x6f;
        break;
    default:
        picture = lost ? 0x49 : 0x4f;
        break;
    }
    Class_00734d1c *behind = (Class_00734d1c *)FUN_006f32e0(sizeof(Class_00734d1c));
    behind = behind ? behind->construct() : 0;
    behind->FUN_00519e40(&all, picture, -1, paused);
    Class_00734db4 *dialog = (Class_00734db4 *)FUN_006f32e0(sizeof(Class_00734db4));
    dialog = dialog ? dialog->construct() : 0;
    RECT where = all;
    set_held(dialog->field_90, behind);
    DAT_00781454 = 1;
    FUN_0050a480(0);
    dialog->FUN_00626f20(0x10000001, &where, DAT_00a3d2ec[68]);
    dialog->FUN_00629420(FUN_0051a350, 0, 1, 0);
    dialog->FUN_0051a5e0();
    FUN_004b8f50(race, lost);
    FUN_0046a140();
    if (behind)
        behind->give_up();
    return dialog;
}

// The picture kept let go of, and the interface back
extern "C" void LS_0051ba10()
{
    if (LSDAT_007a1ba4) {
        LSDAT_007a1ba4->FUN_006278e0(-1);
        if (LSDAT_007a1ba4)
            LSDAT_007a1ba4->give_up();
        LSDAT_007a1ba4 = 0;
        DAT_00781454 = 0;
        FUN_0050a480(1);
        FUN_0064edb0(DAT_00a3d238, DAT_00a3d23c, DAT_00789db0.field_0->field_c, 0);
    }
}

// The dialog closed, and the picture behind with it, or kept
static __forceinline void close_with_picture(Class_00734db4 *dialog)
{
    if (LS_0046b540())
        set_held(LSDAT_007a1ba4, dialog->field_90);
    else if (dialog->field_90)
        dialog->field_90->FUN_006278e0(-1);
    dialog->FUN_006278e0(-1);
}

extern "C" int __stdcall FUN_0051a350(Class_0073b1bc *window, unsigned message, int a, int b)
{
    Class_00734db4 *dialog = (Class_00734db4 *)window;
    switch (message) {
    case 1:
        return 1;
    case 2:
        if (dialog->field_94) {
            for (int i = 0;; i++) {
                Class_00734e68 *page = (Class_00734e68 *)dialog->field_94->page(i);
                if (!page)
                    break;
                page->FUN_0051ef20(2, a, b);
            }
        }
        if (DAT_00745420 >= 4) {
            FUN_0064f300(-2);
            DAT_00781454 = 0;
            FUN_0050a480(1);
            return 1;
        }
        FUN_004b8930(DAT_00746398);
        FUN_00652db0(0);
        if (!LS_0046b540()) {
            DAT_00781454 = 0;
            FUN_0050a480(1);
            FUN_0064edb0(DAT_00a3d238, DAT_00a3d23c, DAT_00789db0.field_0->field_c, 0);
        }
        return 1;
    case 0:
        if (a != 0x6041) {
            if (!((Class_00734e68 *)dialog->field_94->current())->FUN_0051ef20(0, a, b))
                return FUN_00629760(dialog, 0, a, b);
            return 1;
        }
        close_with_picture(dialog);
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b)
            close_with_picture(dialog);
        else
            FUN_00629760(dialog, 0x101, a, b);
        return 1;
    case 0xfffffdd8:
        if (dialog->field_94->field_90 != b) {
            leave((Class_00734e68 *)dialog->field_94->current());
            if (b < dialog->field_94->field_68.field_8 && dialog->field_94->field_68.field_4[b])
                enter((Class_00734e68 *)dialog->field_94->page(b));
        }
        return 1;
    case 0x113:
        ((Class_00734e68 *)dialog->field_94->current())->FUN_0051f080();
        return 1;
    default:
        // Nothing before the tabs are there
        if (dialog->field_94 && dialog->field_94->field_90 >= 0
            && dialog->field_94->field_68.field_4[dialog->field_94->field_90]
            && !((Class_00734e68 *)dialog->field_94->current())->FUN_0051ef20(message, a, b))
            return FUN_00629760(dialog, message, a, b);
        return 1;
    }
}

static __forceinline Class_00734e68 *new_page(Class_00734e4c *parts)
{
    Class_00734e68 *page = (Class_00734e68 *)FUN_006f32e0(sizeof(Class_00734e68));
    return page ? page->FUN_0051b1e0(parts) : 0;
}

void Class_00734db4::FUN_0051a5e0()
{
    RECT inside = { 0, 0, 0, 0 };
    inside = FUN_006676d0();
    inside.left += (inside.right - inside.left) / 5;
    Class_0073c898 *look = DAT_00a3d2ec[45];
    RECT close;
    close.top = inside.top;
    close.bottom = inside.top + look->field_c;
    close.right = inside.right;
    close.left = inside.right - look->field_8;
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof(Class_0073b264));
    button = button ? button->FUN_0062c570() : 0;
    button->FUN_0062c660(DAT_00759e7c, 0x90000000, &close, this, 0x6041, DAT_00a3d2ec[45]);
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_006f32e0(sizeof(Class_0073b520));
    field_94 = tabs ? tabs->FUN_00639410() : 0;
    field_94->FUN_00639560(0x90000000, &inside, this, 0x6040, 0);
    Class_00734e68 *first = new_page(&field_98);
    first->FUN_0051b3c0(field_94, 0, 0);
    Class_00734e68 *second = new_page(&field_98);
    if (first)
        first->give_up();
    second->FUN_0051b3c0(field_94, 1, 1);
    Class_00734e68 *third = new_page(&field_98);
    if (second)
        second->give_up();
    third->FUN_0051b3c0(field_94, 2, 2);
    Class_00734e68 *fourth = new_page(&field_98);
    if (third)
        third->give_up();
    fourth->FUN_0051b3c0(field_94, 3, 3);
    Class_00734e68 *fifth = new_page(&field_98);
    if (fourth)
        fourth->give_up();
    fifth->FUN_0051b3c0(field_94, 4, 4);
    field_94->FUN_00639e80(0);
    enter((Class_00734e68 *)field_94->page(0));
    FUN_0051a880();
    if (fifth)
        fifth->give_up();
}

// --- a page ------------------------------------------------------------------------

Class_00734e68 *Class_00734e68::FUN_0051b1e0(Class_00734e4c *parts)
{
    FUN_0063a450();
    start_empty(field_9c, &Class_00734f00::vftable);
    start_empty(field_b0, &Class_0072b6b0::vftable);
    start_empty(field_c4, &Class_0072b6b0::vftable);
    start_empty(field_dc, &Class_00731084::vftable);
    start_empty(field_f0, &Class_00731084::vftable);
    field_98 = parts;
    set_vftable(this, &Class_00734e68::vftable);
    return this;
}

__forceinline void Type_00734f00::destruct()
{
    destroy_array(field_44, &Class_0072b6b0::vftable);
    destroy_array(field_30, &Class_0072b6b0::vftable);
    destroy_array(field_1c, &Class_0072b6b0::vftable);
    field_0.release();
    field_0.field_0 = 0;
}

void Type_00734f00::FUN_0051ee80()
{
    destruct();
}

Class_00734e68 *Class_00734e68::FUN_0051b2a0(unsigned flags)
{
    set_vftable(this, &Class_00734e68::vftable);
    destroy_array(field_f0, &Class_00731084::vftable);
    destroy_array(field_dc, &Class_00731084::vftable);
    destroy_array(field_c4, &Class_0072b6b0::vftable);
    destroy_array(field_b0, &Class_0072b6b0::vftable);
    set_vftable(&field_9c, &Class_00734f00::vftable);
    if (field_9c.field_4) {
        Type_00734f00 *line = field_9c.field_4;
        for (int n = field_9c.field_8; n; n--, line++)
            line->FUN_0051ee80();
        FUN_0071e2bc(field_9c.field_4);
        field_9c.field_4 = 0;
    }
    set_vftable(&field_9c, &Class_0072b394::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00734e68::FUN_0051ef10()
{
    return 21;
}

// The page after the one shown, the first after the last; -1 if there's none
static __forceinline int next_page(Class_00734e68 *page)
{
    int now = page->tabs()->field_90;
    if (now < page->tabs()->field_7c.field_8 - 1)
        return page->tabs()->field_90 + 1;
    if (page->tabs()->field_7c.field_8 > 0)
        return 0;
    return -1;
}

int Class_00734e68::FUN_0051ef20(unsigned message, int a, int b)
{
    switch (message) {
    case 0:
        return 1;
    case 0x205:
        if (DAT_007465b4) {
            // The next page, or the first after the last
            int next = next_page(this);
            if (next != -1) {
            if (tabs()->field_90 != -1 && tabs()->field_90 != next) {
                leave((Class_00734e68 *)tabs()->current());
                Class_0073b520 *shown = tabs();
                if (next < shown->field_68.field_8 && shown->field_68.field_4[next]) {
                    enter((Class_00734e68 *)tabs()->page(next));
                    if (tabs())
                        tabs()->FUN_00408000();
                }
            }
            tabs()->FUN_00639e80(next);
            }
        }
        return 0;
    default:
        return 0;
    }
}

void Class_00734e68::FUN_0051f080()
{
    if (!field_104)
        return;
    __int64 now = FUN_006f3060();
    if (!field_108)
        field_108 = now;
    if (!DAT_00a66d74)
        FUN_006f3070();
    float seconds = (float)(now - field_108) / ((float)(unsigned)DAT_00a66d74 * 1000.0f);
    if (seconds >= 2.0f) {
        int percent = 100;
        field_104 = 0;
        FUN_005204b0(percent);
    } else
        FUN_005204b0((int)(seconds * 50.0f));
}

int Class_00734e68::FUN_0051f140(int part, int what)
{
    if (what >= 14 && what <= 22)
        return field_98->field_4[part].field_ec[what - 14];
    if (what >= 23 && what <= 38)
        return field_98->field_4[part].field_6c[field_98->field_4[what - 23].field_12c];
    if (what >= 40 && what <= 55)
        return field_98->field_4[part].field_ac[field_98->field_4[what - 40].field_12c];
    switch (what) {
    case 0:
        return field_98->field_4[part].field_0[14] + field_98->field_4[part].field_0[1];
    case 1:
        return field_98->field_4[part].field_3c;
    case 2:
        return field_98->field_4[part].field_54;
    case 3:
        return field_98->field_4[part].field_50;
    case 4:
        return field_98->field_4[part].field_110;
    case 5:
        return field_98->field_4[part].field_0[0];
    case 6:
        return field_98->field_4[part].field_0[4];
    case 7:
        return field_98->field_4[part].field_0[10] + field_98->field_4[part].field_0[9]
            + field_98->field_4[part].field_0[7] + field_98->field_4[part].field_0[5];
    case 8:
        return field_98->field_4[part].field_0[11] + field_98->field_4[part].field_0[6];
    case 9:
        return field_98->field_4[part].field_0[8];
    case 10:
        return field_98->field_4[part].field_0[12];
    case 11:
        return field_98->field_4[part].field_0[13];
    case 12:
        return field_98->field_4[part].field_0[14];
    case 13:
        return field_98->field_4[part].field_60;
    case 39:
        return field_98->field_4[part].field_114;
    case 56:
        return field_98->field_4[part].field_118;
    default:
        return 0;
    }
}

STATIC_TEXT(DAT_00780974, FUN_005206a0)
extern "C" BYTE DAT_00780978;

void Class_00734e68::FUN_005204b0(int percent)
{
    START_STATIC(DAT_00780974, DAT_00780978, 1, FUN_005206a0)
    int control = 0;                    // the line's and the player's texts and bars
    int shown = 0;                      // the line, of those shown
    int lines = field_9c.field_8;
    for (int i = 0; i < lines; i++) {
        if (!field_9c.field_4[i].field_4)
            continue;
        int parts = field_98->field_8;
        for (int j = 0; j < parts; j++, control++) {
            if (!(field_9c.field_4[i].field_8 & 6))
                continue;
            int all = field_9c.field_4[i].field_1c.field_4[j];
            if (field_9c.field_4[i].field_30.field_4[j] >= all)
                continue;
            int most;
            if (field_9c.field_4[i].field_8 & 0x10)
                most = field_9c.field_4[field_9c.field_4[i].field_14].field_1c.field_4[j];
            else
                most = field_c4.field_4[shown];
            int now = field_c4.field_4[shown] * percent / 100;
            if (now > all)
                now = all;
            field_9c.field_4[i].field_30.field_4[j] = now;
            if (most > 0 && field_9c.field_4[i].field_1c.field_4[j] > 0)
                field_9c.field_4[i].field_44.field_4[j] =
                    now * 100 / field_9c.field_4[i].field_1c.field_4[j] * now / most;
            else
                field_9c.field_4[i].field_44.field_4[j] = 0;
            if (field_9c.field_4[i].field_8 & 1 && field_9c.field_4[i].field_8 & 2) {
                Class_0073b5e8 *bar = (Class_0073b5e8 *)field_f0.field_4[control];
                if (bar)
                    bar->FUN_00630d40(field_9c.field_4[i].field_44.field_4[j]);
            }
            if (field_9c.field_4[i].field_8 & 4) {
                Class_0073badc *text = field_dc.field_4[control];
                LS_00408f00(&DAT_00780974, L"%d", now);
                if (text)
                    text->FUN_0062b8c0(&DAT_00780974);
            }
        }
        shown++;
    }
}

void Class_00734e68::FUN_005206d0()
{
    int control = 0;
    int lines = field_9c.field_8;
    for (int i = 0; i < lines; i++) {
        if (!field_9c.field_4[i].field_4)
            continue;
        int parts = field_98->field_8;
        for (int j = 0; j < parts; j++, control++) {
            if (field_9c.field_4[i].field_8 & 4)
                field_9c.field_4[i].field_30.field_4[j] = 0;
            if (field_9c.field_4[i].field_8 & 2)
                field_9c.field_4[i].field_44.field_4[j] = 0;
        }
    }
}
