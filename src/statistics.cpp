// The statistics after a game (src/dialog.h's Class_00734db4): the picture
// behind them, their tabs, and pages whose numbers and bars grow for two
// seconds when they're shown.
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "names.h"
#include "progress.h"
#include "port.h"
#include "race.h"
#include "gamestate.h"

extern "C" int g_game_state;            // the game's state: 4 in the menus
extern "C" int DAT_00746398;            // the console's setting for 0x4b8930
extern "C" int DAT_007465b4;
extern "C" int DAT_00781454;            // 1 while the statistics are open
extern "C" ByteText DAT_00789db0;       // the interface the game had before them
extern "C" int g_screen_width, g_screen_height;  // the screen's size

// The level's part of them (0x767a3c): the parts', copied to the dialog
extern "C" PartStatistics *DAT_00767a3c;
extern "C" int DAT_00767a40;
extern "C" int DAT_00767b2c, DAT_00767b30;      // the player's race, and whether it lost
extern "C" void FUN_0046a140();         // and let go of

extern "C" unsigned __int64 game_clock();       // the clock, and its rate measured
extern "C" int FUN_006f3070();

extern "C" void __stdcall FUN_004b8930(int value);
extern "C" void __stdcall FUN_004b8f50(int race, int lost);
extern "C" void __stdcall FUN_0050a480(int shown);
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *interface_name, int a);
extern "C" int __stdcall FUN_0064f300(int menu);
extern "C" void __stdcall pause_game(int paused);

// A file's hash in the archives, 0 if there's none, and its name, by its
// kind, a text and a number
extern "C" __int64 __cdecl FUN_00466910(int kind, const char *text, int number);

extern "C" ByteText *__cdecl FUN_0051b160(ByteText *out, const char *directory,
                                          const char *name, ...)
{
    TAKE_ARGUMENTS(name)
    FUN_006f5e50(out, directory, name, ARGUMENTS_AFTER(name));
    return out;
}

// --- the picture behind --------------------------------------------------------

__forceinline BackgroundWindow *BackgroundWindow::construct()
{
    FUN_00626d60();
    set_vftable(this, &BackgroundWindow::vftable);
    return this;
}

BackgroundWindow *BackgroundWindow::FUN_00519df0()
{
    return construct();
}

BackgroundWindow *BackgroundWindow::FUN_00519e10(unsigned flags)
{
    set_vftable(this, &BackgroundWindow::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int BackgroundWindow::FUN_0051a010()
{
    return 19;
}

extern "C" int __stdcall FUN_0051a020(Dialog *window, unsigned message, int a, int b)
{
    return default_dialog_procedure(window, message, a, b);
}

int BackgroundWindow::FUN_00519e40(const RECT *where, int picture, int other, int a)
{
    FUN_00626f20(0x10400001, where, 0);
    set_procedure(FUN_0051a020, 0, 1, a);
    ImageControl *shown = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    if (shown)
        shown = shown->construct();
    else
        shown = 0;
    if (!FUN_00466910(0x1607, g_empty_text, picture)) {
        if (other != -1 && FUN_00466910(0x1607, g_empty_text, other)) {
            picture = other;
        } else {
            picture &= ~0xe0;
            if (!FUN_00466910(0x1607, g_empty_text, picture))
                picture = 0;
        }
    }
    ByteText file;
    shown->LS_00638c90(resource_name(&file, 0x1607, g_empty_text, picture), 0x90000032, 0xd8f3, where,
                       this, 0xffff);
    file.release();
    return 1;
}

// --- the dialog ------------------------------------------------------------------

// A part's destructor: its name let go of
struct Type_0051a310 : public WideText {
    void FUN_0051a310();
};

void Type_0051a310::FUN_0051a310()
{
    release();
    buffer = 0;
}

Class_00734db4 *Class_00734db4::FUN_0051a270(unsigned flags)
{
    set_vftable(this, &Class_00734db4::vftable);
    set_vftable(&field_98, &Class_00730980::vftable);
    if (field_98.elements) {
        PartStatistics *part = field_98.elements;
        for (int n = field_98.count; n; n--, part++)
            ((Type_0051a310 *)&part->field_11c)->FUN_0051a310();
        deallocate(field_98.elements);
        field_98.elements = 0;
    }
    set_vftable(&field_98, &ArrayRoot::vftable);
    if (field_90)
        field_90->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_00734db4::FUN_0051a340()
{
    return 20;
}

// A page left, or come to
static __forceinline void leave(StatisticsPage *page)
{
    page->FUN_005206d0();
    page->FUN_005204b0(0);
    page->restart(0);
}

static __forceinline void enter(StatisticsPage *page)
{
    page->FUN_005206d0();
    page->restart(1);
}

// A slot set to another window, held before the old one is let go of
static __forceinline void set_held(BackgroundWindow *&slot, BackgroundWindow *window)
{
    BackgroundWindow *old = slot;
    slot = window;
    if (window)
        window->references++;
    if (old)
        old->give_up();
}

// The picture behind, kept once the dialog is gone if another is to follow it
// (LSDAT_00788cbc); set up at the start, let go of at the end
extern "C" BackgroundWindow *LSDAT_007a1ba4;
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

extern "C" int __stdcall FUN_00524b20(const PartStatistics *a, const PartStatistics *b);
extern "C" int __stdcall FUN_0051a350(Dialog *window, unsigned message, int a, int b);

// The constructor: the level's parts copied, and sorted
__forceinline Class_00734db4 *Class_00734db4::construct()
{
    FUN_00626d60();
    field_90 = 0;
    field_98.construct(FUN_00524b20);
    set_vftable(&field_98, &SortedStatistics::vftable);
    set_vftable(this, &Class_00734db4::vftable);
    field_94 = 0;
    if (LSDAT_007a1ba4)
        LSDAT_007a1ba4->give_up();
    LSDAT_007a1ba4 = 0;
    field_98.FUN_0046abb0(DAT_00767a40, -1, 1);
    PartStatistics *to = field_98.elements;
    const PartStatistics *from = DAT_00767a3c;
    for (int count = DAT_00767a40; count; count--, to++, from++)
        to->FUN_0046b270(from);
    field_98.sort_range(0, -1);
    return this;
}

// Opened: over a level that goes on (paused) or after one
extern "C" Class_00734db4 *__stdcall FUN_0051a040(int paused)
{
    if (paused) {
        pause_game(1);
        FUN_0064edb0(g_screen_width, g_screen_height, "Interface", 1);
    }
    int lost = DAT_00767b30;
    int race = DAT_00767b2c;
    RECT all = { 0, 0, g_screen_width, g_screen_height };
    int picture;
    switch (race) {
    case RACE_UCS:
        picture = lost ? 0x29 : 0x2f;
        break;
    case RACE_LC:
        picture = lost ? 0x69 : 0x6f;
        break;
    default:
        picture = lost ? 0x49 : 0x4f;
        break;
    }
    BackgroundWindow *behind = (BackgroundWindow *)allocate_cleared(sizeof(BackgroundWindow));
    behind = behind ? behind->construct() : 0;
    behind->FUN_00519e40(&all, picture, -1, paused);
    Class_00734db4 *dialog = (Class_00734db4 *)allocate_cleared(sizeof(Class_00734db4));
    dialog = dialog ? dialog->construct() : 0;
    RECT where = all;
    set_held(dialog->field_90, behind);
    DAT_00781454 = 1;
    FUN_0050a480(0);
    dialog->FUN_00626f20(0x10000001, &where, g_looks[68]);
    dialog->set_procedure(FUN_0051a350, 0, 1, 0);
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
        LSDAT_007a1ba4->close(-1);
        if (LSDAT_007a1ba4)
            LSDAT_007a1ba4->give_up();
        LSDAT_007a1ba4 = 0;
        DAT_00781454 = 0;
        FUN_0050a480(1);
        FUN_0064edb0(g_screen_width, g_screen_height, DAT_00789db0.buffer->text, 0);
    }
}

// The dialog closed, and the picture behind with it, or kept
static __forceinline void close_with_picture(Class_00734db4 *dialog)
{
    if (LS_0046b540())
        set_held(LSDAT_007a1ba4, dialog->field_90);
    else if (dialog->field_90)
        dialog->field_90->close(-1);
    dialog->close(-1);
}

extern "C" int __stdcall FUN_0051a350(Dialog *window, unsigned message, int a, int b)
{
    Class_00734db4 *dialog = (Class_00734db4 *)window;
    switch (message) {
    case 1:
        return 1;
    case 2:
        if (dialog->field_94) {
            for (int i = 0;; i++) {
                StatisticsPage *page = (StatisticsPage *)dialog->field_94->page(i);
                if (!page)
                    break;
                page->FUN_0051ef20(2, a, b);
            }
        }
        if (g_game_state >= GAME_NONE) {
            FUN_0064f300(-2);
            DAT_00781454 = 0;
            FUN_0050a480(1);
            return 1;
        }
        FUN_004b8930(DAT_00746398);
        pause_game(0);
        if (!LS_0046b540()) {
            DAT_00781454 = 0;
            FUN_0050a480(1);
            FUN_0064edb0(g_screen_width, g_screen_height, DAT_00789db0.buffer->text, 0);
        }
        return 1;
    case 0:
        if (a != 0x6041) {
            if (!((StatisticsPage *)dialog->field_94->current())->FUN_0051ef20(0, a, b))
                return default_dialog_procedure(dialog, 0, a, b);
            return 1;
        }
        close_with_picture(dialog);
        return 1;
    case 0x101:
        if ((BYTE)b == 0x1b)
            close_with_picture(dialog);
        else
            default_dialog_procedure(dialog, 0x101, a, b);
        return 1;
    case 0xfffffdd8:
        if (dialog->field_94->page_index != b) {
            leave((StatisticsPage *)dialog->field_94->current());
            if (b < dialog->field_94->pages.count && dialog->field_94->pages.elements[b])
                enter((StatisticsPage *)dialog->field_94->page(b));
        }
        return 1;
    case 0x113:
        ((StatisticsPage *)dialog->field_94->current())->FUN_0051f080();
        return 1;
    default:
        // Nothing before the tabs are there
        if (dialog->field_94 && dialog->field_94->page_index >= 0
            && dialog->field_94->pages.elements[dialog->field_94->page_index]
            && !((StatisticsPage *)dialog->field_94->current())->FUN_0051ef20(message, a, b))
            return default_dialog_procedure(dialog, message, a, b);
        return 1;
    }
}

static __forceinline StatisticsPage *new_page(SortedStatistics *parts)
{
    StatisticsPage *page = (StatisticsPage *)allocate_cleared(sizeof(StatisticsPage));
    return page ? page->construct(parts) : 0;
}

void Class_00734db4::FUN_0051a5e0()
{
    RECT inside = { 0, 0, 0, 0 };
    inside = inner_place();
    inside.left += (inside.right - inside.left) / 5;
    Look *look = g_looks[45];
    RECT close;
    close.top = inside.top;
    close.bottom = inside.top + look->height;
    close.right = inside.right;
    close.left = inside.right - look->width;
    Button *button = (Button *)allocate_cleared(sizeof(Button));
    button = button ? button->construct() : 0;
    button->make_button(g_empty_text, 0x90000000, &close, this, 0x6041, g_looks[45]);
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof(TabControl));
    field_94 = tabs ? tabs->construct() : 0;
    field_94->FUN_00639560(0x90000000, &inside, this, 0x6040, 0);
    StatisticsPage *first = new_page(&field_98);
    first->FUN_0051b3c0(field_94, 0, 0);
    StatisticsPage *second = new_page(&field_98);
    if (first)
        first->give_up();
    second->FUN_0051b3c0(field_94, 1, 1);
    StatisticsPage *third = new_page(&field_98);
    if (second)
        second->give_up();
    third->FUN_0051b3c0(field_94, 2, 2);
    StatisticsPage *fourth = new_page(&field_98);
    if (third)
        third->give_up();
    fourth->FUN_0051b3c0(field_94, 3, 3);
    StatisticsPage *fifth = new_page(&field_98);
    if (fourth)
        fourth->give_up();
    fifth->FUN_0051b3c0(field_94, 4, 4);
    field_94->FUN_00639e80(0);
    enter((StatisticsPage *)field_94->page(0));
    FUN_0051a880();
    if (fifth)
        fifth->give_up();
}

// --- a page ------------------------------------------------------------------------

StatisticsPage *StatisticsPage::construct(SortedStatistics *parts)
{
    FUN_0063a450();
    start_empty(graph_lines, &Class_00734f00::vftable);
    start_empty(field_b0, &Class_0072b6b0::vftable);
    start_empty(field_c4, &Class_0072b6b0::vftable);
    start_empty(field_dc, &WordArray::vftable);
    start_empty(field_f0, &WordArray::vftable);
    field_98 = parts;
    set_vftable(this, &StatisticsPage::vftable);
    return this;
}

__forceinline void Type_00734f00::destruct()
{
    destroy_array(field_44, &Class_0072b6b0::vftable);
    destroy_array(field_30, &Class_0072b6b0::vftable);
    destroy_array(field_1c, &Class_0072b6b0::vftable);
    field_0.release();
    field_0.buffer = 0;
}

void Type_00734f00::FUN_0051ee80()
{
    destruct();
}

StatisticsPage *StatisticsPage::FUN_0051b2a0(unsigned flags)
{
    set_vftable(this, &StatisticsPage::vftable);
    destroy_array(field_f0, &WordArray::vftable);
    destroy_array(field_dc, &WordArray::vftable);
    destroy_array(field_c4, &Class_0072b6b0::vftable);
    destroy_array(field_b0, &Class_0072b6b0::vftable);
    set_vftable(&graph_lines, &Class_00734f00::vftable);
    if (graph_lines.elements) {
        Type_00734f00 *line = graph_lines.elements;
        for (int n = graph_lines.count; n; n--, line++)
            line->FUN_0051ee80();
        deallocate(graph_lines.elements);
        graph_lines.elements = 0;
    }
    set_vftable(&graph_lines, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int StatisticsPage::FUN_0051ef10()
{
    return 21;
}

// The page after the one shown, the first after the last; -1 if there's none
static __forceinline int next_page(StatisticsPage *page)
{
    int now = page->tabs()->page_index;
    if (now < page->tabs()->labels.count - 1)
        return page->tabs()->page_index + 1;
    if (page->tabs()->labels.count > 0)
        return 0;
    return -1;
}

int StatisticsPage::FUN_0051ef20(unsigned message, int a, int b)
{
    switch (message) {
    case 0:
        return 1;
    case 0x205:
        if (DAT_007465b4) {
            // The next page, or the first after the last
            int next = next_page(this);
            if (next != -1) {
            if (tabs()->page_index != -1 && tabs()->page_index != next) {
                leave((StatisticsPage *)tabs()->current());
                TabControl *shown = tabs();
                if (next < shown->pages.count && shown->pages.elements[next]) {
                    enter((StatisticsPage *)tabs()->page(next));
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

void StatisticsPage::FUN_0051f080()
{
    if (!field_104)
        return;
    __int64 now = game_clock();
    if (!field_108)
        field_108 = now;
    if (!DAT_00a66d74)
        FUN_006f3070();
    KeptFloat seconds = (KeptFloat)(now - field_108) / ((KeptFloat)(unsigned)DAT_00a66d74 * 1000.0f);
    if (seconds >= 2.0f) {
        int percent = 100;
        field_104 = 0;
        FUN_005204b0(percent);
    } else
        FUN_005204b0((int)(seconds * 50.0f));
}

int StatisticsPage::FUN_0051f140(int part, int what)
{
    if (what >= 14 && what <= 22)
        return field_98->elements[part].field_ec[what - 14];
    if (what >= 23 && what <= 38)
        return field_98->elements[part].field_6c[field_98->elements[what - 23].field_12c];
    if (what >= 40 && what <= 55)
        return field_98->elements[part].field_ac[field_98->elements[what - 40].field_12c];
    switch (what) {
    case 0:
        return field_98->elements[part].money_by_reason[14] + field_98->elements[part].money_by_reason[1];
    case 1:
        return field_98->elements[part].field_3c;
    case 2:
        return field_98->elements[part].field_54;
    case 3:
        return field_98->elements[part].field_50;
    case 4:
        return field_98->elements[part].field_110;
    case 5:
        return field_98->elements[part].money_by_reason[0];
    case 6:
        return field_98->elements[part].money_by_reason[4];
    case 7:
        return field_98->elements[part].money_by_reason[10] + field_98->elements[part].money_by_reason[9]
            + field_98->elements[part].money_by_reason[7] + field_98->elements[part].money_by_reason[5];
    case 8:
        return field_98->elements[part].money_by_reason[11] + field_98->elements[part].money_by_reason[6];
    case 9:
        return field_98->elements[part].money_by_reason[8];
    case 10:
        return field_98->elements[part].money_by_reason[12];
    case 11:
        return field_98->elements[part].money_by_reason[13];
    case 12:
        return field_98->elements[part].money_by_reason[14];
    case 13:
        return field_98->elements[part].field_60;
    case 39:
        return field_98->elements[part].field_114;
    case 56:
        return field_98->elements[part].field_118;
    default:
        return 0;
    }
}

STATIC_TEXT(DAT_00780974, FUN_005206a0)
extern "C" BYTE DAT_00780978;

void StatisticsPage::FUN_005204b0(int percent)
{
    START_STATIC(DAT_00780974, DAT_00780978, 1, FUN_005206a0)
    int control = 0;                    // the line's and the player's texts and bars
    int shown = 0;                      // the line, of those shown
    int lines = graph_lines.count;
    for (int i = 0; i < lines; i++) {
        if (!graph_lines.elements[i].field_4)
            continue;
        int parts = field_98->count;
        for (int j = 0; j < parts; j++, control++) {
            if (!(graph_lines.elements[i].field_8 & 6))
                continue;
            int all = graph_lines.elements[i].field_1c.elements[j];
            if (graph_lines.elements[i].field_30.elements[j] >= all)
                continue;
            int most;
            if (graph_lines.elements[i].field_8 & 0x10)
                most = graph_lines.elements[graph_lines.elements[i].field_14].field_1c.elements[j];
            else
                most = field_c4.elements[shown];
            int now = field_c4.elements[shown] * percent / 100;
            if (now > all)
                now = all;
            graph_lines.elements[i].field_30.elements[j] = now;
            if (most > 0 && graph_lines.elements[i].field_1c.elements[j] > 0)
                graph_lines.elements[i].field_44.elements[j] =
                    now * 100 / graph_lines.elements[i].field_1c.elements[j] * now / most;
            else
                graph_lines.elements[i].field_44.elements[j] = 0;
            if (graph_lines.elements[i].field_8 & 1 && graph_lines.elements[i].field_8 & 2) {
                ProgressBar *bar = (ProgressBar *)field_f0.elements[control];
                if (bar)
                    bar->set_value(graph_lines.elements[i].field_44.elements[j]);
            }
            if (graph_lines.elements[i].field_8 & 4) {
                Control *text = field_dc.elements[control];
                format_wide(&DAT_00780974, L"%d", now);
                if (text)
                    text->set_text(&DAT_00780974);
            }
        }
        shown++;
    }
}

void StatisticsPage::FUN_005206d0()
{
    int control = 0;
    int lines = graph_lines.count;
    for (int i = 0; i < lines; i++) {
        if (!graph_lines.elements[i].field_4)
            continue;
        int parts = field_98->count;
        for (int j = 0; j < parts; j++, control++) {
            if (graph_lines.elements[i].field_8 & 4)
                graph_lines.elements[i].field_30.elements[j] = 0;
            if (graph_lines.elements[i].field_8 & 2)
                graph_lines.elements[i].field_44.elements[j] = 0;
        }
    }
}
