// The page where a campaign or a tutorial is chosen from the files there are
// (src/dialog.h's Class_00735054).
#include "dialog.h"
#include "dialogtext.h"

struct Menu { BYTE field_0, page; };    // the menu's page, in the second byte
extern "C" Menu g_panels_shown;

extern "C" int __stdcall FUN_00463580(const char *file);    // a campaign started
extern "C" int __stdcall FUN_0064f300(int menu);
extern "C" int __stdcall FUN_00524370(Dialog *window, unsigned message, int a, int b);

Class_00735054 *Class_00735054::construct()
{
    FUN_00626d60();
    field_90 = 0;
    field_98.construct();
    start_array(field_ac, &LSClass_0074facc::vftable);
    start_array(field_c0, &LSClass_0074facc::vftable);
    *(ByteText::Buffer *volatile *)&field_d4.buffer = 0;
    field_d4.init();
    set_vftable(this, &Class_00735054::vftable);
    return this;
}

Class_00735054 *Class_00735054::FUN_005240d0(unsigned flags)
{
    set_vftable(this, &Class_00735054::vftable);
    field_d4.release();
    field_d4.buffer = 0;
    field_c0.destruct();
    field_ac.destruct();
    field_98.destruct();
    if (field_90)
        field_90->less();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The picture behind closed, if it's open, and let go of
static __forceinline void close_picture(Class_00735054 *dialog)
{
    if (dialog->field_90 && dialog->field_90->FUN_00546c50_s3())
        dialog->field_90->close(-1);
    Dialog *none = 0;
    if (dialog->field_90)
        dialog->field_90->less();
    dialog->field_90 = (BackgroundWindow *)none;
}

// Strings copied (MFC's Copy)
template <class Strings>
static __forceinline void copy_strings(Strings &to, const Strings &from)
{
    ((Class_007309e0 &)to).set_size(from.count, -1, 1);
    FUN_006ffd50((ByteText *)to.elements, (const ByteText *)from.elements, from.count);
}

// The page of these campaigns, over a picture
extern "C" Dialog *__stdcall FUN_005241f0(Class_00730a00 *files, LSClass_0074faa4 *titles,
                                          LSClass_0074faa4 *descriptions, int campaigns,
                                          BackgroundWindow *background)
{
    Class_00735054 *dialog = (Class_00735054 *)allocate_cleared(sizeof(Class_00735054));
    dialog = dialog ? dialog->construct() : 0;
    copy_strings(dialog->field_98, *files);
    copy_strings(dialog->field_ac, *titles);
    copy_strings(dialog->field_c0, *descriptions);
    dialog->field_94 = campaigns;
    if (background) {
        BackgroundWindow *old = dialog->field_90;
        dialog->field_90 = background;
        background->more();
        if (old)
            old->less();
    } else
        close_picture(dialog);
    // A wider one if any has a description
    WORD described = 0;
    for (int i = 0; i < descriptions->count; i++) {
        if (descriptions->elements[i].buffer->length > 0) {
            described = 1;
            break;
        }
    }
    dialog->make_from_resource((const char *)(size_t)(described ? 0x3cae : 0xa5), 0);
    dialog->set_procedure(FUN_00524370, 0, 1, 0);
    return dialog;
}

int Class_00735054::FUN_00524360()
{
    return 24;
}

// The line that's selected chosen, and the page closed
static __forceinline int choose(Class_00735054 *dialog)
{
    int line = ((ListControl *)dialog->control(0x593))->selection();
    if (line == -1)
        return 0;
    dialog->field_d4.ref(&dialog->field_98.elements[line]);
    dialog->close(-1);
    return 1;
}

extern "C" int __stdcall FUN_00524370(Dialog *window, unsigned message, int a, int b)
{
    Class_00735054 *dialog = (Class_00735054 *)window;
    switch (message) {
    case 0:
        switch (a) {
        case 1:
            choose(dialog);
            break;
        case 2:
            window->close(-1);
            break;
        }
        break;
    case 2:
        close_picture(dialog);
        if (!dialog->field_d4.buffer->length || !FUN_00463580(dialog->field_d4.buffer->text))
            FUN_0064f300(g_panels_shown.page);
        break;
    case 1:
        dialog->FUN_005245e0();
        break;
    case 0x11: {
        int line = ((ListControl *)window->control(0x593))->selection();
        if (line >= 0 && line < dialog->field_c0.count
            && dialog->field_c0.elements[line].buffer->length) {
            Control *text = (Control *)window->control(0x594);
            if (text)
                text->set_text(&dialog->field_c0.elements[line]);
        } else {
            Control *text = (Control *)window->control(0x594);
            if (text)
                text->LS_006383f0(LSNarrow(g_empty_text));
        }
        break;
    }
    case 0x203:                         // WM_LBUTTONDBLCLK
        if (a == 0x593)
            choose(dialog);
        break;
    default:
        default_dialog_procedure(window, message, a, b);
        break;
    }
    return 1;
}

void Class_00735054::FUN_005245e0()
{
    Control *title = (Control *)control(0x592);
    WideText text;
    text.init();
    if (!field_94)
        look_up_text(&text, "translateSelectCampaignTitleTutorial");
    else
        look_up_text(&text, "translateSelectCampaignTitleCampaign");
    title->set_text(&text);
    ListControl *list = (ListControl *)control(0x593);
    for (int i = 0; i < field_ac.count; i++)
        list->add_last(field_ac.elements[i].buffer->text);
    text.release();
}
