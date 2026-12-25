// The page where a campaign or a tutorial is chosen from the files there are
// (src/dialog.h's CampaignsDialog).
#include "dialog.h"
#include "dialogtext.h"

struct Menu { BYTE field_0, page; };    // the menu's page, in the second byte
extern "C" Menu g_panels_shown;

extern "C" int __stdcall start_campaign_by_name(const char *file);  // a campaign started
extern "C" int __stdcall show_menu_page(int menu);
extern "C" int __stdcall campaign_page_procedure(Dialog *window, unsigned message, int a, int b);

CampaignsDialog *CampaignsDialog::construct()
{
    Dialog::construct();
    background = 0;
    file_names.construct();
    start_array(titles, &WideTextArrayInUse::vftable);
    start_array(descriptions, &WideTextArrayInUse::vftable);
    *(ByteText::Buffer *volatile *)&chosen_file.buffer = 0;
    chosen_file.init();
    set_vftable(this, &CampaignsDialog::vftable);
    return this;
}

CampaignsDialog *CampaignsDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &CampaignsDialog::vftable);
    chosen_file.release();
    chosen_file.buffer = 0;
    descriptions.destruct();
    titles.destruct();
    file_names.destruct();
    if (background)
        background->less();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The picture behind closed, if it's open, and let go of
static __forceinline void close_picture(CampaignsDialog *dialog)
{
    if (dialog->background && dialog->background->is_window_open())
        dialog->background->close(-1);
    Dialog *none = 0;
    if (dialog->background)
        dialog->background->less();
    dialog->background = (BackgroundWindow *)none;
}

// Strings copied (MFC's Copy)
template <class Strings>
static __forceinline void copy_strings(Strings &to, const Strings &from)
{
    ((ByteTextArrayInUse &)to).set_size(from.count, -1, 1);
    copy_strings_called((ByteText *)to.elements, (const ByteText *)from.elements, from.count);
}

// The page of these campaigns, over a picture
extern "C" Dialog *__stdcall open_campaigns_dialog(ByteTextArrayBase *files, WideTextList *titles,
                                                   WideTextList *descriptions, int campaigns,
                                                   BackgroundWindow *background)
{
    CampaignsDialog *dialog = (CampaignsDialog *)allocate_cleared(sizeof(CampaignsDialog));
    dialog = dialog ? dialog->construct() : 0;
    copy_strings(dialog->file_names, *files);
    copy_strings(dialog->titles, *titles);
    copy_strings(dialog->descriptions, *descriptions);
    dialog->shows_campaigns = campaigns;
    if (background) {
        BackgroundWindow *old = dialog->background;
        dialog->background = background;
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
    dialog->set_procedure(campaign_page_procedure, 0, 1, 0);
    return dialog;
}

int CampaignsDialog::own_class_bits()
{
    return 24;
}

// The line that's selected chosen, and the page closed
static __forceinline int choose(CampaignsDialog *dialog)
{
    int line = ((ListControl *)dialog->control(0x593))->selection();
    if (line == -1)
        return 0;
    dialog->chosen_file.ref(&dialog->file_names.elements[line]);
    dialog->close(-1);
    return 1;
}

extern "C" int __stdcall campaign_page_procedure(Dialog *window, unsigned message, int a, int b)
{
    CampaignsDialog *dialog = (CampaignsDialog *)window;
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
        if (!dialog->chosen_file.buffer->length || !start_campaign_by_name(dialog->chosen_file.buffer->text))
            show_menu_page(g_panels_shown.page);
        break;
    case 1:
        dialog->fill_campaigns();
        break;
    case 0x11: {
        int line = ((ListControl *)window->control(0x593))->selection();
        if (line >= 0 && line < dialog->descriptions.count
            && dialog->descriptions.elements[line].buffer->length) {
            Control *text = (Control *)window->control(0x594);
            if (text)
                text->set_text(&dialog->descriptions.elements[line]);
        } else {
            Control *text = (Control *)window->control(0x594);
            if (text)
                text->set_byte_text(LSNarrow(g_empty_text));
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

void CampaignsDialog::fill_campaigns()
{
    Control *title = (Control *)control(0x592);
    WideText text;
    text.init();
    if (!shows_campaigns)
        look_up_text(&text, "translateSelectCampaignTitleTutorial");
    else
        look_up_text(&text, "translateSelectCampaignTitleCampaign");
    title->set_text(&text);
    ListControl *list = (ListControl *)control(0x593);
    for (int i = 0; i < titles.count; i++)
        list->add_last(titles.elements[i].buffer->text);
    text.release();
}
