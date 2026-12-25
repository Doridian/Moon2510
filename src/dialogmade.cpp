// Windows made as Windows makes dialogs (src/window.h): from a dialog's
// resource with its controls, and a question with its buttons.
#include <windows.h>
#include "controls.h"
#include "collection.h"
#include "globals.h"
#include "index.h"
#include "mission.h"
#include "views.h"
#include "dialogflags.h"

extern "C" int __stdcall message_box_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" void __stdcall pause_game(int pause);
extern "C" int is_paused();             // whether the game stands still
extern "C" HINSTANCE g_program_instance;  // where the resources are

// Button's parts, each made by a function
extern "C" void __stdcall call_for_elements(void *elements, unsigned size, int count,
                                            void (HeldCounted::*constructor)());

// A string the function's end lets go of
struct LocalText : public WideText {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { release(); }
};

// The same in bytes
struct LocalBytes : public ByteText {
    __forceinline LocalBytes() { init(); }
    __forceinline ~LocalBytes() { release(); }
};

// The controls' constructors, where the game calls their base's and has the
// rest inline
template <class T>
static __forceinline T *made(T * = 0)
{
    T *control = (T *)allocate_cleared(sizeof(T));
    if (control) {
        construct(control);
        return control;
    }
    return 0;
}

__forceinline void construct(LabelledControl *text)
{
    text->Control::construct();
    text->label.buffer = 0;
    text->label.init();
}

// The same with the parts cleared inline
__forceinline void construct_inline(Button *button)
{
    construct((LabelledControl *)button);
    button->inner_button = 0;
    button->button_parts[0] = 0;
    button->button_parts[1] = 0;
    button->button_parts[2] = 0;
    button->button_parts[3] = 0;
    set_vftable(button, &Button::vftable);
}

__forceinline void construct(TextControl *text)
{
    construct((LabelledControl *)text);
    set_vftable(text, &TextControl::vftable);
}

__forceinline void construct(Button *button)
{
    construct((LabelledControl *)button);
    set_vftable(button, &LabelledControl::vftable);
    button->inner_button = 0;
    call_for_elements(button->button_parts, sizeof *button->button_parts, 4,
                      &HeldCounted::construct);
    set_vftable(button, &Button::vftable);
}

__forceinline void construct(EditControl *edit)
{
    edit->ScrollControl::construct();
    edit->text.buffer = 0;
    edit->text.init();
    set_vftable(edit, &EditControl::vftable);
}

__forceinline void construct(ListControl *list)
{
    list->ScrollControl::construct();
    construct_window_array(&list->texts);
    construct_window_array(&list->text_sizes);
    construct_window_array(&list->selected_marks);
    construct_window_array(&list->line_data);
    list->selected_line = -1;
    construct_window_array(&list->shown_lines);
    list->first_line = 0;
    set_vftable(list, &ListControl::vftable);
}

__forceinline void construct(ScrollBar *bar)
{
    bar->Control::construct();
    bar->thumb = 0;
    set_vftable(bar, &ScrollBar::vftable);
    bar->value = 0;
    bar->lowest = 0;
    bar->highest = 100;
}

__forceinline void construct(ComboBox *box)
{
    box->Control::construct();
    box->edit = 0;
    box->list = 0;
    box->open_button = 0;
    box->focus_part = 0;
    set_vftable(box, &ComboBox::vftable);
}

__forceinline void construct(Slider *slider)
{
    slider->ScrollBar::construct();
    set_vftable(slider, &Slider::vftable);
    slider->slider_value = 0;
    slider->slider_lowest = 0;
    slider->slider_highest = 100;
}

__forceinline void construct(ProgressBar *bar)
{
    bar->Control::construct();
    bar->full_part = 0;
    set_vftable(bar, &ProgressBar::vftable);
    bar->value = 0;
    bar->lowest = 0;
    bar->highest = 100;
    bar->field_78 = 1;
}

__forceinline void construct(TabControl *tabs)
{
    tabs->Control::construct();
    construct_window_array(&tabs->pages);
    construct_window_array(&tabs->labels);
    tabs->page_index = -1;
    tabs->field_94 = 0;
    set_vftable(tabs, &TabControl::vftable);
}

__forceinline void construct(ImageControl *image)
{
    image->Control::construct();
    image->texture = 0;
    set_vftable(image, &ImageControl::vftable);
}

__forceinline void construct(MovieControl *movie)
{
    movie->ImageControl::construct();
    movie->movie_player.construct();
    set_vftable(movie, &MovieControl::vftable);
}

__forceinline void construct(Dialog *window)
{
    window->Window::construct();
    window->title.buffer = 0;
    window->title.init();
    window->style = 0;
    window->procedure = 0;
    window->dialog_flags = 0;
    window->focus = 0;
    construct_window_array(&window->children);
    window->input_method_text = 0;
    set_vftable(window, &Dialog::vftable);
}

// A text made in a place, as make_text does it for the styles it knows
__forceinline int TextControl::make(const WCHAR *text, unsigned style, const RECT *rect,
                                    Window *window, int id, Look *look)
{
    unsigned own = bits(style);
    unsigned kind = style & 0x1f;
    if (kind != SS_LEFT && kind != SS_CENTER && kind != SS_RIGHT && kind != SS_LEFTNOWORDWRAP)
        return 0;
    if (style & 0x800000)
        own |= 0x1000000;
    if (!look)
        look = g_looks[2];
    return make_labelled(text, text_bits_of_style(style) | own, rect, look, window, id, in_pixels(style));
}

// --- from a resource ---------------------------------------------------------------------

// A dialog's resource, as Windows' DLGTEMPLATE and DLGTEMPLATEEX have it; the
// menu, the class, the title and the font follow, then the controls, each on
// a boundary of 4
#pragma pack(push, 1)
struct DialogTemplate {
    DWORD style;                        // the style
    DWORD extended_style;               // the extended one
    WORD control_count;                 // how many controls
    short left;                         // where it is: left, top,
    short top;
    short width;                        // width
    short height;                       // and height
};

struct DialogTemplateEx {
    WORD version;                       // 1
    WORD signature;                     // 0xffff
    DWORD help_id;                      // the help's id
    DWORD extended_style;               // the extended style
    DWORD style;                        // the style
    WORD control_count;                 // how many controls
    short left;                         // where it is
    short top;
    short width;
    short height;
};

struct ControlTemplate {
    DWORD style;                        // the style
    DWORD extended_style;               // the extended one
    short left;                         // where it is
    short top;
    short width;
    short height;
    WORD id;                            // its id
};

struct ControlTemplateEx {
    DWORD help_id;                      // the help's id
    DWORD extended_style;               // the extended style
    DWORD style;                        // the style
    short left;                         // where it is
    short top;
    short width;
    short height;
    WORD id;                            // its id
};
#pragma pack(pop)

// One of these where the text is, and what follows it. The compiler is told of
// T by an argument it doesn't use (VC6 joins the functions of a template that
// differ in nothing else)
template <class T>
__forceinline const T *in(const WCHAR *at, const T * = 0)
{
    return (const T *)at;
}

template <class T>
__forceinline const WCHAR *after(const WCHAR *at, const T * = 0)
{
    return (const WCHAR *)((const T *)at + 1);
}

// The next boundary of 4
__forceinline const WCHAR *aligned(const WCHAR *at)
{
    return (const WCHAR *)(((UINT_PTR)at + 3) & ~3);
}

__forceinline void to_text(const WCHAR *from, char *to)
{
    WideCharToMultiByte(CP_ACP, 0, from, -1, to, MAX_PATH, 0, 0);
}

// Bytes as UTF-16, in the one buffer for that
struct CopiedText {
    __forceinline CopiedText(const char *text)
    {
        characters = character_buffer(strlen(text) + 1);
        MultiByteToWideChar(CP_ACP, 0, text, -1, characters, strlen(text) + 1);
    }

    WCHAR *characters;
};

// A control of an extended template, before it's made: they're made once all
// are read
struct TemplateControl {
    __forceinline TemplateControl()
    {
        place.left = place.top = place.right = place.bottom = 0;
        text.buffer = 0;
        text.init();
    }
    __forceinline ~TemplateControl() { text.release(); }

    int control_class;                  // its class, as make_control takes them all
    RECT place;
    DWORD style;                        // the style
    DWORD extended_style;               // the extended one
    int id;                             // its id
    int image;                          // its image
    WideText text;
};

// Those read so far. Its functions are those of the class of words
struct LSClass_00a5db34 {
    __forceinline void make_empty()
    {
        set_vftable(this, &WordArray::vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline void add(TemplateControl *control)
    {
        int index = count;
        SET_SIZE_BY(WordArray, this, index + 1, -1, 1);
        elements[index] = control;
    }

    typedef TemplateControl *Element;

    Vftable *field_0;                   // the vtable
    TemplateControl **elements;
    int count;
    int room;
    int grow_by;
};
extern "C" LSClass_00a5db34 g_template_controls;
extern "C" BYTE LSDAT_00a5db48;

extern "C" void destruct_template_controls()
{
    set_vftable(&g_template_controls, &WordArray::vftable);
    if (g_template_controls.elements) {
        deallocate(g_template_controls.elements);
        g_template_controls.elements = 0;
    }
    set_vftable(&g_template_controls, &ArrayRoot::vftable);
}

static __forceinline TemplateControl *new_control()
{
    void *memory = allocate_cleared(sizeof(TemplateControl));
    return memory ? new (memory) TemplateControl : 0;
}

// A control kept, to be made once all of them are read
static __forceinline void keep_control(const RECT &place, DWORD style, DWORD shown, WORD id,
                                       int kind, int image, const CopiedText &wide)
{
    TemplateControl *control = new_control();
    control->control_class = kind;
    control->place = place;
    control->style = style;
    control->extended_style = shown;
    control->id = id;
    control->image = image;
    control->text.assign(wide.characters);
    g_template_controls.add(control);
}

// The controls kept made
static __forceinline void make_kept_controls(Dialog *dialog)
{
    for (int n = 0; n < g_template_controls.count; n++) {
        TemplateControl *control = g_template_controls.elements[n];
        dialog->make_control(control->control_class, &control->place, control->style,
            control->extended_style, control->id, control->image, control->text.chars());
        control = g_template_controls.elements[n];
        if (control) {
            control->~TemplateControl();
            deallocate(control);
        }
    }
}

// Slid in from a side, when the extended style says from which
static __forceinline void slide_in(Dialog *dialog, DWORD extended)
{
    int from;
    if (extended & 0x2000) {
        from = 0;
        if (extended & 0x10)
            from = 1;
        if (extended & 0x10000)
            from |= 2;
    } else
        from = -1;
    dialog->move_to(dialog->screen_place.left, dialog->screen_place.top, from);
}

// A control's kind: a number, or the class of its name, -1 if it's none of ours
static __forceinline int read_kind(const WCHAR *&at, char *text, const char *const *classes)
{
    int kind;
    if (*at != 0xffff) {
        to_text(at, text);
        at += wcslen(at) + 1;
        int number;
        for (number = 5; number >= 0; number--)
            if (!_stricmp(text, classes[number]))
                break;
        kind = number;
    } else {
        at++;
        kind = *at++;
    }
    return kind;
}

// A control's picture by its number, or its text
static __forceinline int read_image(char text[MAX_PATH], const WCHAR *&at)
{
    int image;
    if (*at == 0xffff) {
        at++;
        image = *at++;
        text[0] = 0;
    } else {
        image = -1;
        to_text(at, text);
        at += wcslen(at) + 1;
    }
    return image;
}

int Dialog::make_from_resource(const char *resource, Look *look)
{
    RECT place = { 0, 0, 0, 0 };
    LocalBytes unused;
    // The controls that have no number of their own, by their class
    const char *classes[6] = { "msctls_trackbar32", "msctls_progress32", "SysTabControl32", "Tex",
                               "Video", "AnimButton" };
    DWORD extended = 0;
    char text[MAX_PATH];
    if (!(LSDAT_00a5db48 & 1)) {
        LSDAT_00a5db48 |= 1;
        g_template_controls.make_empty();
        atexit(destruct_template_controls);
    }
    if (g_template_controls.count > 0)
        g_template_controls.count = 0;
    if (style || children.count)
        return 0;
    if (!look)
        look = g_looks[0];
    HRSRC found = FindResourceA(g_program_instance, resource, RT_DIALOG);
    if (!found)
        return 0;
    HGLOBAL loaded = LoadResource(g_program_instance, found);
    if (!loaded)
        return 0;
    const WCHAR *at = (const WCHAR *)LockResource(loaded);
    if (!at)
        return 0;
    if (in<DialogTemplateEx>(at)->signature == 0xffff) {
        style = in<DialogTemplateEx>(at)->style;
        extended = in<DialogTemplateEx>(at)->extended_style;
        place.left = in<DialogTemplateEx>(at)->left;
        place.top = in<DialogTemplateEx>(at)->top;
        place.right = in<DialogTemplateEx>(at)->width + place.left;
        place.bottom = in<DialogTemplateEx>(at)->height + place.top;
        int count = in<DialogTemplateEx>(at)->control_count;
        at = after<DialogTemplateEx>(at);
        style &= ~0x20;
        // No menu and no class of its own
        if (*(const DWORD *)at) {
            style = 0;
            return 0;
        }
        at += 2;
        if (*at) {
            title.assign(at);
            at += wcslen(at) + 1;
        }
        if (style & DS_SETFONT) {
            to_text(at + 3, text);
            at += wcslen(at + 3) + 4;
        }
        place = screen_rect(&place, look, style);
        if (!Window::open_window(&place, look)) {
            style = 0;
            return 0;
        }
        for (int i = 0; i < count; i++) {
            at = aligned(at);
            DWORD style = in<ControlTemplateEx>(at)->style;
            DWORD shown = in<ControlTemplateEx>(at)->extended_style;
            WORD id = in<ControlTemplateEx>(at)->id;
            place.left = in<ControlTemplateEx>(at)->left;
            place.top = in<ControlTemplateEx>(at)->top;
            place.right = in<ControlTemplateEx>(at)->width + place.left;
            place.bottom = in<ControlTemplateEx>(at)->height + place.top;
            at = aligned(after<ControlTemplateEx>(at));
            int kind = read_kind(at, text, classes);
            if (kind < 0) {
                this->style = 0;
                return 0;
            }
            int image = read_image(text, at);
            // What follows of its own
            int more = *at++;
            at = (const WCHAR *)((const BYTE *)aligned(at) + more);
            CopiedText wide(text);
            keep_control(place, style, shown, id, kind, image, wide);
        }
        make_kept_controls(this);
    } else {
        style = in<DialogTemplate>(at)->style;
        place.left = in<DialogTemplate>(at)->left;
        place.top = in<DialogTemplate>(at)->top;
        place.right = in<DialogTemplate>(at)->width + place.left;
        place.bottom = in<DialogTemplate>(at)->height + place.top;
        int count = in<DialogTemplate>(at)->control_count;
        at = after<DialogTemplate>(at);
        style &= ~0x20;
        if (*(const DWORD *)at) {
            style = 0;
            return 0;
        }
        at += 2;
        if (*at) {
            title.assign(at);
            at += wcslen(at) + 1;
        }
        if (style & DS_SETFONT) {
            // The font's size is taken for its name's first letter, which
            // nothing reads
            to_text(at, text);
            at += wcslen(at + 1) + 2;
        }
        place = screen_rect(&place, look, style);
        if (!Window::open_window(&place, look)) {
            style = 0;
            return 0;
        }
        for (int i = 0; i < count; i++) {
            at = aligned(at);
            DWORD style = in<ControlTemplate>(at)->style;
            WORD id = in<ControlTemplate>(at)->id;
            place.left = in<ControlTemplate>(at)->left;
            place.top = in<ControlTemplate>(at)->top;
            place.right = in<ControlTemplate>(at)->width + place.left;
            place.bottom = in<ControlTemplate>(at)->height + place.top;
            at = after<ControlTemplate>(at);
            int kind = read_kind(at, text, classes);
            if (kind < 0) {
                this->style = 0;
                return 0;
            }
            int image = read_image(text, at);
            int more = *at++;
            at = (const WCHAR *)((const BYTE *)at + more);
            make_control(kind, &place, style, 0, id, image, CopiedText(text).characters);
        }
    }
    dialog_flags |= (style & 0x100 && look->values(0, 3) ? DIALOG_SLIDES : 0)
                    | DIALOG_HIDDEN | DIALOG_OPEN;
    if (style & WS_VISIBLE) {
        style &= ~WS_VISIBLE;
        if (dialog_flags & DIALOG_SLIDES) {
            // From which side, when the extended style says it
            slide_in(this, extended);
        }
        set_shown(5);
    }
    take(input_method_text, make_input_method_text(this));
    if (g_template_controls.count > 0)
        g_template_controls.count = 0;
    return dialog_flags & DIALOG_OPEN;
}

// A text by its key, the key in UTF-16
static __forceinline void look_up_wide(WideText &words, const WCHAR *text)
{
    WideText wide;
    ByteText key;
    wide.make(text);
    wide.to_bytes(&key);
    ByteText passed;
    passed.copy(&key);
    look_up_text(&words, passed.chars());
    passed.release();
    key.release();
    wide.release();
}

int Dialog::make_control(int kind, const RECT *rect, DWORD style, DWORD extended, int id,
                         int image, const WCHAR *text)
{
    LocalText words;
    switch (kind) {
    case 0x80: {
        Button *button = made<Button>();
        look_up_wide(words, text);
        button->make_extended(words.chars(), style, extended, rect, this, id, 0);
        break;
    }
    case 0x81:
        made<EditControl>()->make_edit(style, rect, this, id, 0);
        break;
    case 0x82: {
        TextControl *label = made<TextControl>();
        look_up_wide(words, text);
        label->make(words.chars(), style, rect, this, id, 0);
        break;
    }
    case 0x83:
        made<ListControl>()->make_list(style, rect, this, id, 0);
        break;
    case 0x84:
        made<ScrollBar>()->make_scroll_bar(style, rect, this, id, 0);
        break;
    case 0x85:
        made<ComboBox>()->make_combo_box(style, rect, this, id, 0);
        break;
    case 0: {
        Slider *slider = made<Slider>();
        Look *look = g_looks[15];
        int parts = *look->state_values(0, 2);
        Look *thumb = g_looks[parts];
        unsigned where = in_pixels(style);
        slider->make_range_control(bits(style), rect, this, id, look, thumb, where);
        break;
    }
    case 1:
        made<ProgressBar>()->make_progress_bar(style, rect, this, id, 0);
        break;
    case 2:
        made<TabControl>()->make_tabs(style, rect, this, id, 0);
        break;
    case 3:
        made<ImageControl>()->make_image_by_name(text, style, extended, rect, this, id);
        break;
    case 4:
    {
        MovieControl *movie = made<MovieControl>();
        if (text) {
            WideText file;
            ByteText bytes;
            file.make(text);
            file.to_bytes(&bytes);
            ByteText passed;
            passed.copy(&bytes);
            movie->make_movie(passed.chars(), style, extended, rect, this, id);
            passed.release();
            bytes.release();
            file.release();
        } else
            movie->make_movie(0, style, extended, rect, this, id);
    }
        break;
    case 5: {
        MeshButton *button = (MeshButton *)allocate_cleared(sizeof(MeshButton));
        button = button ? button->construct() : 0;
        button->make_mesh_button(style, rect, this, id, 0);
        break;
    }
    default:
        return 0;
    }
    return 1;
}

// --- a question --------------------------------------------------------------------------

// The buttons' ids: an array of numbers (0x14 bytes)
class ButtonIdArray {
public:
    static const Vftable vftable;

    __forceinline ButtonIdArray()
    {
        set_vftable(this, &vftable);
        elements = 0;
        count = field_c = field_10 = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    // MFC's Add and InsertAt
    __forceinline void add(int number)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = number;
    }
    __forceinline void insert_at(int index, int number, int count = 1)
    {
        if (index >= this->count) {
            set_size(index + count, -1, 1);
        } else {
            int size = this->count;
            set_size(this->count + count, -1, 1);
            move_bytes(&elements[index + count], &elements[index], (size - index) * sizeof *elements);
            memset(&elements[index], 0, count * sizeof *elements);
        }
        for (; count; count--)
            elements[index++] = number;
    }
    void set_size(int size, int grow, int release);         // SetSize
    ButtonIdArray *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor

    Vftable *field_0;                   // the vtable
    int *elements;                      // the elements
    int count;                          // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

ButtonIdArray *ButtonIdArray::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

__forceinline void destruct(WideTextArray &strings)
{
    set_vftable(&strings, &WideTextArrayBase::vftable);
    if (strings.elements) {
        destruct_strings(strings.elements, strings.count);
        deallocate(strings.elements);
        strings.elements = 0;
    }
    set_vftable(&strings, &ArrayRoot::vftable);
}

// The buttons' texts, in their order in the language table's string
enum { OK, CANCEL, YES, NO, RETRY, ABORT, IGNORE_ };

extern "C" Dialog *__stdcall show_message_box(
    const WCHAR *text, unsigned kind,
    int (__stdcall *procedure)(Dialog *window, unsigned message, int id, int param),
    int *out, Look *look, Look *text_look, int slides)
{
    WideTextArray names;
    names.construct_empty();
    WideTextArray labels;
    labels.construct_empty();
    ButtonIdArray ids;
    RECT place = { 0, 0, 0, 0 };
    if (!look)
        look = g_looks[0];
    if (!text_look)
        text_look = g_looks[2];
    Look *button_look = g_looks[3];
    {
        WideText all;
        all.buffer = 0;
        look_up_text(&all, "translateInterfaceStandardButtons");
        const WCHAR *chars = all.chars();
        names.set_size(0, -1, 1);
        names.insert_split(0, chars, ';');
        all.release();
    }
    // As Windows' MessageBox has them
    switch (kind & MB_TYPEMASK) {
    case MB_OKCANCEL:
        labels.add(names.elements[CANCEL].chars());
        ids.add(IDCANCEL);
    case MB_OK:
        labels.insert_at(0, names.elements[OK].chars(), 1);
        ids.insert_at(0, IDOK);
        break;
    case MB_YESNOCANCEL:
        labels.add(names.elements[CANCEL].chars());
        ids.add(IDCANCEL);
    case MB_YESNO:
        labels.insert_at(0, names.elements[NO].chars(), 1);
        ids.insert_at(0, IDNO);
        labels.insert_at(0, names.elements[YES].chars(), 1);
        ids.insert_at(0, IDYES);
        break;
    case MB_RETRYCANCEL:
        labels.add(names.elements[RETRY].chars());
        ids.add(IDRETRY);
    case 7:
        labels.add(names.elements[CANCEL].chars());
        ids.add(IDCANCEL);
        break;
    case MB_ABORTRETRYIGNORE:
        labels.add(names.elements[ABORT].chars());
        ids.add(IDABORT);
        labels.add(names.elements[RETRY].chars());
        ids.add(IDRETRY);
        labels.add(names.elements[IGNORE_].chars());
        ids.add(IDIGNORE);
        break;
    }
    // As wide as the widest button's text, with its sides
    SIZE size;
    int widest = 0;
    for (int i = 0; i < labels.count; i++) {
        size = measure_text(labels.elements[i].chars(), 0, button_look->found_font_first(0), -1, 0);
        size.cx += width(button_look->freed_piece(0, 3)) + width(button_look->freed_piece(0, 4));
        size.cy += height(button_look->freed_piece(0, 1)) + height(button_look->freed_piece(0, 2));
        if (size.cx > widest)
            widest = size.cx;
    }
    int width = (widest - button_look->width) * labels.count
        + (labels.count + 1) * button_look->height;
    size = measure_text(text, 0, text_look->found_font_first(0), -1, 0);
    if (width < size.cx)
        width = size.cx;
    if (width < widest * 3)
        width = widest * 3;
    // With its borders
    size.cx = button_look->height * 2 - look->width + width;
    size.cy += button_look->height * 5 / 2 - look->height;
    Dialog *window = made<Dialog>();
    RECT whole = { 0, 0, size.cx, size.cy };
    if (!window->make_dialog(0x10400801, &whole, look)) {
        ids.destruct();
        labels.destruct();
        names.destruct();
        return 0;
    }
    place = window->inner_place();
    place.top += button_look->height / 2;
    size = measure_text(text, 0, text_look->found_font_first(0), -1, 0);
    place.bottom = size.cy + place.top;
    place.left = (place.right - size.cx + place.left) / 2;
    place.right = size.cx + place.left;
    made<TextControl>()->make(text, WS_POPUP | WS_VISIBLE | SS_CENTER, &place, window, -1,
                              text_look);
    place = window->inner_place();
    place.left = (place.right - (widest - button_look->width) * labels.count
                  - (labels.count - 1) * button_look->height + place.left) / 2;
    place.top = place.bottom - button_look->height * 3 / 2;
    place.bottom = button_look->height + place.top;
    for (int n = 0; n < labels.count; n++) {
        place.right = widest - button_look->width + place.left;
        Button *button = (Button *)allocate_cleared(sizeof(Button));
        if (button)
            construct_inline(button);
        else
            button = 0;
        button->make_extended(labels.elements[n].chars(),
                             (n == (int)(kind >> 8 & 7) ? 1 : 0) | WS_POPUP | WS_VISIBLE, 0,
                             &place, window, ids.elements[n], 0);
        place.left = button_look->height + place.right;
    }
    if (slides)
        window->move_to(window->screen_place.left, window->screen_place.top * 2 - place.top, -1);
    if (kind & 0x1000 && !is_paused()) {
        window->dialog_flags |= DIALOG_PAUSED_GAME;
        pause_game(!is_paused());
    }
    if (!procedure)
        procedure = message_box_procedure;
    window->set_procedure(procedure, ~kind >> 13 & 1, 1, 0);
    if (out)
        *out = -1;
    window->result_place = out;
    window->give_up();
    ids.destruct();
    destruct(labels);
    destruct(names);
    return window;
}
