// The page where a campaign or a tutorial is chosen from the files there are
// (src/dialog.h's Class_00735054).
#include "dialog.h"
#include "dialogtext.h"

struct Menu { BYTE field_0, page; };    // the menu's page, in the second byte
extern "C" Menu DAT_00752078;

extern "C" int __stdcall FUN_00463580(const char *file);    // a campaign started
extern "C" int __stdcall FUN_0064f300(int menu);
extern "C" int __stdcall FUN_00524370(Class_0073b1bc *window, unsigned message, int a, int b);

Class_00735054 *Class_00735054::FUN_00524050()
{
    FUN_00626d60();
    field_90 = 0;
    field_98.construct();
    start_array(field_ac, &LSClass_0074facc::vftable);
    start_array(field_c0, &LSClass_0074facc::vftable);
    *(Type_006fe590::Buffer *volatile *)&field_d4.field_0 = 0;
    field_d4.init();
    set_vftable(this, &Class_00735054::vftable);
    return this;
}

Class_00735054 *Class_00735054::FUN_005240d0(unsigned flags)
{
    set_vftable(this, &Class_00735054::vftable);
    field_d4.release();
    field_d4.field_0 = 0;
    field_c0.destruct();
    field_ac.destruct();
    field_98.destruct();
    if (field_90)
        field_90->less();
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The picture behind closed, if it's open, and let go of
static __forceinline void close_picture(Class_00735054 *dialog)
{
    if (dialog->field_90 && dialog->field_90->FUN_00546c50_s3())
        dialog->field_90->FUN_006278e0(-1);
    Class_0073b1bc *none = 0;
    if (dialog->field_90)
        dialog->field_90->less();
    dialog->field_90 = (Class_00734d1c *)none;
}

// Strings copied (MFC's Copy)
template <class Strings>
static __forceinline void copy_strings(Strings &to, const Strings &from)
{
    ((Class_007309e0 &)to).FUN_004095a0(from.field_8, -1, 1);
    FUN_006ffd50((Type_006fe590 *)to.field_4, (const Type_006fe590 *)from.field_4, from.field_8);
}

// The page of these campaigns, over a picture
extern "C" Class_0073b1bc *__stdcall FUN_005241f0(Class_00730a00 *files, LSClass_0074faa4 *titles,
                                                  LSClass_0074faa4 *descriptions, int campaigns,
                                                  Class_00734d1c *background)
{
    Class_00735054 *dialog = (Class_00735054 *)FUN_006f32e0(sizeof(Class_00735054));
    dialog = dialog ? dialog->FUN_00524050() : 0;
    copy_strings(dialog->field_98, *files);
    copy_strings(dialog->field_ac, *titles);
    copy_strings(dialog->field_c0, *descriptions);
    dialog->field_94 = campaigns;
    if (background) {
        Class_00734d1c *old = dialog->field_90;
        dialog->field_90 = background;
        background->more();
        if (old)
            old->less();
    } else
        close_picture(dialog);
    // A wider one if any has a description
    WORD described = 0;
    for (int i = 0; i < descriptions->field_8; i++) {
        if (descriptions->field_4[i].field_0->field_8 > 0) {
            described = 1;
            break;
        }
    }
    dialog->FUN_00627070((const char *)(size_t)(described ? 0x3cae : 0xa5), 0);
    dialog->FUN_00629420(FUN_00524370, 0, 1, 0);
    return dialog;
}

int Class_00735054::FUN_00524360()
{
    return 24;
}

// The line that's selected chosen, and the page closed
static __forceinline int choose(Class_00735054 *dialog)
{
    int line = ((Class_0073b8b0 *)dialog->FUN_0062a140(0x593))->selection();
    if (line == -1)
        return 0;
    dialog->field_d4.ref(&dialog->field_98.field_4[line]);
    dialog->FUN_006278e0(-1);
    return 1;
}

extern "C" int __stdcall FUN_00524370(Class_0073b1bc *window, unsigned message, int a, int b)
{
    Class_00735054 *dialog = (Class_00735054 *)window;
    switch (message) {
    case 0:
        switch (a) {
        case 1:
            choose(dialog);
            break;
        case 2:
            window->FUN_006278e0(-1);
            break;
        }
        break;
    case 2:
        close_picture(dialog);
        if (!dialog->field_d4.field_0->field_8 || !FUN_00463580(dialog->field_d4.field_0->field_c))
            FUN_0064f300(DAT_00752078.page);
        break;
    case 1:
        dialog->FUN_005245e0();
        break;
    case 0x11: {
        int line = ((Class_0073b8b0 *)window->FUN_0062a140(0x593))->selection();
        if (line >= 0 && line < dialog->field_c0.field_8
            && dialog->field_c0.field_4[line].field_0->field_8) {
            Class_0073badc *text = (Class_0073badc *)window->FUN_0062a140(0x594);
            if (text)
                text->FUN_0062b8c0(&dialog->field_c0.field_4[line]);
        } else {
            Class_0073badc *text = (Class_0073badc *)window->FUN_0062a140(0x594);
            if (text)
                text->LS_006383f0(LSNarrow(DAT_00759e7c));
        }
        break;
    }
    case 0x203:                         // WM_LBUTTONDBLCLK
        if (a == 0x593)
            choose(dialog);
        break;
    default:
        FUN_00629760(window, message, a, b);
        break;
    }
    return 1;
}

void Class_00735054::FUN_005245e0()
{
    Class_0073badc *title = (Class_0073badc *)FUN_0062a140(0x592);
    LSType_00715ff0 text;
    text.init();
    if (!field_94)
        look_up_text(&text, "translateSelectCampaignTitleTutorial");
    else
        look_up_text(&text, "translateSelectCampaignTitleCampaign");
    title->FUN_0062b8c0(&text);
    Class_0073b8b0 *list = (Class_0073b8b0 *)FUN_0062a140(0x593);
    for (int i = 0; i < field_ac.field_8; i++)
        list->add_last(field_ac.field_4[i].field_0->field_c);
    text.release();
}
