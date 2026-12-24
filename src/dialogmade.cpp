// Windows made as Windows makes dialogs (src/window.h): from a dialog's
// resource with its controls, and a question with its buttons.
#include <windows.h>
#include "controls.h"
#include "collection.h"
#include "globals.h"
#include "index.h"
#include "mission.h"
#include "views.h"

extern "C" int __stdcall FUN_006299b0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" void __stdcall FUN_00652db0(int pause);
extern "C" int FUN_0040b030();          // whether the game stands still
extern "C" HINSTANCE DAT_00759ee0;      // where the resources are

// Class_0073b264's parts, each made by a function
extern "C" void __stdcall FUN_00401000(void *elements, unsigned size, int count,
                                       void (Type_00537590::*constructor)());

// A string the function's end lets go of
struct LocalText : public LSType_00715ff0 {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { release(); }
};

// The same in bytes
struct LocalBytes : public Type_006fe590 {
    __forceinline LocalBytes() { init(); }
    __forceinline ~LocalBytes() { release(); }
};

// The controls' constructors, where the game calls their base's and has the
// rest inline
template <class T>
static __forceinline T *made(T * = 0)
{
    T *control = (T *)FUN_006f32e0(sizeof(T));
    if (control) {
        construct(control);
        return control;
    }
    return 0;
}

__forceinline void construct(Class_0073ba34 *text)
{
    text->FUN_0062b010();
    text->field_68.field_0 = 0;
    text->field_68.init();
}

// The same with the parts cleared inline
__forceinline void construct_inline(Class_0073b264 *button)
{
    construct((Class_0073ba34 *)button);
    button->field_6c = 0;
    button->field_70[0] = 0;
    button->field_70[1] = 0;
    button->field_70[2] = 0;
    button->field_70[3] = 0;
    set_vftable(button, &Class_0073b264::vftable);
}

__forceinline void construct(Class_0073b310 *text)
{
    construct((Class_0073ba34 *)text);
    set_vftable(text, &Class_0073b310::vftable);
}

__forceinline void construct(Class_0073b264 *button)
{
    construct((Class_0073ba34 *)button);
    set_vftable(button, &Class_0073ba34::vftable);
    button->field_6c = 0;
    FUN_00401000(button->field_70, sizeof *button->field_70, 4,
                 &Type_00537590::FUN_005fff60);
    set_vftable(button, &Class_0073b264::vftable);
}

__forceinline void construct(Class_0073b97c *edit)
{
    edit->FUN_00630e60();
    edit->field_8c.field_0 = 0;
    edit->field_8c.init();
    set_vftable(edit, &Class_0073b97c::vftable);
}

__forceinline void construct(Class_0073b8b0 *list)
{
    list->FUN_00630e60();
    construct_window_array(&list->field_78);
    construct_window_array(&list->field_8c);
    construct_window_array(&list->field_a0);
    construct_window_array(&list->field_b4);
    list->field_c8 = -1;
    construct_window_array(&list->field_cc);
    list->field_e0 = 0;
    set_vftable(list, &Class_0073b8b0::vftable);
}

__forceinline void construct(Class_0073b7fc *bar)
{
    bar->FUN_0062b010();
    bar->field_68 = 0;
    set_vftable(bar, &Class_0073b7fc::vftable);
    bar->field_7c = 0;
    bar->field_80 = 0;
    bar->field_84 = 100;
}

__forceinline void construct(Class_0073b744 *box)
{
    box->FUN_0062b010();
    box->field_68 = 0;
    box->field_6c = 0;
    box->field_70 = 0;
    box->field_74 = 0;
    set_vftable(box, &Class_0073b744::vftable);
}

__forceinline void construct(Class_0073b690 *slider)
{
    slider->FUN_006301c0();
    set_vftable(slider, &Class_0073b690::vftable);
    slider->field_98 = 0;
    slider->field_90 = 0;
    slider->field_94 = 100;
}

__forceinline void construct(Class_0073b5e8 *bar)
{
    bar->FUN_0062b010();
    bar->field_68 = 0;
    set_vftable(bar, &Class_0073b5e8::vftable);
    bar->field_74 = 0;
    bar->field_6c = 0;
    bar->field_70 = 100;
    bar->field_78 = 1;
}

__forceinline void construct(Class_0073b520 *tabs)
{
    tabs->FUN_0062b010();
    construct_window_array(&tabs->field_68);
    construct_window_array(&tabs->field_7c);
    tabs->field_90 = -1;
    tabs->field_94 = 0;
    set_vftable(tabs, &Class_0073b520::vftable);
}

__forceinline void construct(Class_0073b474 *image)
{
    image->FUN_0062b010();
    image->field_84 = 0;
    set_vftable(image, &Class_0073b474::vftable);
}

__forceinline void construct(Class_0073b3c8 *movie)
{
    movie->FUN_0062be40();
    movie->field_88.FUN_00677620();
    set_vftable(movie, &Class_0073b3c8::vftable);
}

__forceinline void construct(Class_0073b1bc *window)
{
    window->FUN_0065efc0();
    window->field_58.field_0 = 0;
    window->field_58.init();
    window->field_5c = 0;
    window->field_60 = 0;
    window->field_6c = 0;
    window->field_74 = 0;
    construct_window_array(&window->field_78);
    window->field_8c = 0;
    set_vftable(window, &Class_0073b1bc::vftable);
}

// A text made in a place, as 0x62baf0 does it for the styles it knows
__forceinline int Class_0073b310::make(const WCHAR *text, unsigned style, const RECT *rect,
                                       Class_0073c8d0 *window, int id, Class_0073c898 *look)
{
    unsigned own = bits(style);
    unsigned kind = style & 0x1f;
    if (kind != SS_LEFT && kind != SS_CENTER && kind != SS_RIGHT && kind != SS_LEFTNOWORDWRAP)
        return 0;
    if (style & 0x800000)
        own |= 0x1000000;
    if (!look)
        look = DAT_00a3d2ec[2];
    return FUN_0062b940(text, FUN_0062bc60(style) | own, rect, look, window, id, in_pixels(style));
}

// --- from a resource ---------------------------------------------------------------------

// A dialog's resource, as Windows' DLGTEMPLATE and DLGTEMPLATEEX have it; the
// menu, the class, the title and the font follow, then the controls, each on
// a boundary of 4
#pragma pack(push, 1)
struct DialogTemplate {
    DWORD field_0;                      // the style
    DWORD field_4;                      // the extended one
    WORD field_8;                       // how many controls
    short field_a;                      // where it is: left, top,
    short field_c;
    short field_e;                      // width
    short field_10;                     // and height
};

struct DialogTemplateEx {
    WORD field_0;                       // 1
    WORD field_2;                       // 0xffff
    DWORD field_4;                      // the help's id
    DWORD field_8;                      // the extended style
    DWORD field_c;                      // the style
    WORD field_10;                      // how many controls
    short field_12;                     // where it is
    short field_14;
    short field_16;
    short field_18;
};

struct ControlTemplate {
    DWORD field_0;                      // the style
    DWORD field_4;                      // the extended one
    short field_8;                      // where it is
    short field_a;
    short field_c;
    short field_e;
    WORD field_10;                      // its id
};

struct ControlTemplateEx {
    DWORD field_0;                      // the help's id
    DWORD field_4;                      // the extended style
    DWORD field_8;                      // the style
    short field_c;                      // where it is
    short field_e;
    short field_10;
    short field_12;
    WORD field_14;                      // its id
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
        field_0 = LS_006711e0(strlen(text) + 1);
        MultiByteToWideChar(CP_ACP, 0, text, -1, field_0, strlen(text) + 1);
    }

    WCHAR *field_0;
};

// A control of an extended template, before it's made: they're made once all
// are read
struct LSType_00632a80 {
    __forceinline LSType_00632a80()
    {
        field_4.left = field_4.top = field_4.right = field_4.bottom = 0;
        field_24.field_0 = 0;
        field_24.init();
    }
    __forceinline ~LSType_00632a80() { field_24.release(); }

    int field_0;                        // its class, as FUN_00628b20 takes them all
    RECT field_4;
    DWORD field_14;                     // the style
    DWORD field_18;                     // the extended one
    int field_1c;                       // its id
    int field_20;                       // its image
    LSType_00715ff0 field_24;
};

// Those read so far. Its functions are those of the class of words
struct LSClass_00a5db34 {
    __forceinline void make_empty()
    {
        set_vftable(this, &Class_00731084::vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline void add(LSType_00632a80 *control)
    {
        int index = field_8;
        SET_SIZE_BY(Class_00731084, this, index + 1, -1, 1);
        field_4[index] = control;
    }

    typedef LSType_00632a80 *Element;

    Vftable *field_0;                   // the vtable
    LSType_00632a80 **field_4;
    int field_8;
    int field_c;
    int field_10;
};
extern "C" LSClass_00a5db34 LSDAT_00a5db34;
extern "C" BYTE LSDAT_00a5db48;

extern "C" void LS_00633400()
{
    set_vftable(&LSDAT_00a5db34, &Class_00731084::vftable);
    if (LSDAT_00a5db34.field_4) {
        FUN_0071e2bc(LSDAT_00a5db34.field_4);
        LSDAT_00a5db34.field_4 = 0;
    }
    set_vftable(&LSDAT_00a5db34, &Class_0072b394::vftable);
}

static __forceinline LSType_00632a80 *new_control()
{
    void *memory = FUN_006f32e0(sizeof(LSType_00632a80));
    return memory ? new (memory) LSType_00632a80 : 0;
}

int Class_0073b1bc::FUN_00627070(const char *resource, Class_0073c898 *look)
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
        LSDAT_00a5db34.make_empty();
        atexit(LS_00633400);
    }
    if (LSDAT_00a5db34.field_8 > 0)
        LSDAT_00a5db34.field_8 = 0;
    if (field_5c || field_78.field_8)
        return 0;
    if (!look)
        look = DAT_00a3d2ec[0];
    HRSRC found = FindResourceA(DAT_00759ee0, resource, RT_DIALOG);
    if (!found)
        return 0;
    HGLOBAL loaded = LoadResource(DAT_00759ee0, found);
    if (!loaded)
        return 0;
    const WCHAR *at = (const WCHAR *)LockResource(loaded);
    if (!at)
        return 0;
    if (in<DialogTemplateEx>(at)->field_2 == 0xffff) {
        field_5c = in<DialogTemplateEx>(at)->field_c;
        extended = in<DialogTemplateEx>(at)->field_8;
        place.left = in<DialogTemplateEx>(at)->field_12;
        place.top = in<DialogTemplateEx>(at)->field_14;
        place.right = in<DialogTemplateEx>(at)->field_16 + place.left;
        place.bottom = in<DialogTemplateEx>(at)->field_18 + place.top;
        int count = in<DialogTemplateEx>(at)->field_10;
        at = after<DialogTemplateEx>(at);
        field_5c &= ~0x20;
        // No menu and no class of its own
        if (*(const DWORD *)at) {
            field_5c = 0;
            return 0;
        }
        at += 2;
        if (*at) {
            field_58.assign(at);
            at += wcslen(at) + 1;
        }
        if (field_5c & DS_SETFONT) {
            to_text(at + 3, text);
            at += wcslen(at + 3) + 4;
        }
        place = FUN_00628840(&place, look, field_5c);
        if (!Class_0073c8d0::FUN_0065f100(&place, look)) {
            field_5c = 0;
            return 0;
        }
        for (int i = 0; i < count; i++) {
            at = aligned(at);
            DWORD style = in<ControlTemplateEx>(at)->field_8;
            DWORD shown = in<ControlTemplateEx>(at)->field_4;
            WORD id = in<ControlTemplateEx>(at)->field_14;
            place.left = in<ControlTemplateEx>(at)->field_c;
            place.top = in<ControlTemplateEx>(at)->field_e;
            place.right = in<ControlTemplateEx>(at)->field_10 + place.left;
            place.bottom = in<ControlTemplateEx>(at)->field_12 + place.top;
            at = aligned(after<ControlTemplateEx>(at));
            int kind;
            if (*at != 0xffff) {
                to_text(at, text);
                at += wcslen(at) + 1;
                int number;
                for (number = 5; number >= 0; number--)
                    if (!_stricmp(text, classes[number]))
                        break;
                if (number < 0) {
                    field_5c = 0;
                    return 0;
                }
                kind = number;
            } else {
                at++;
                kind = *at++;
            }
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
            // What follows of its own
            int more = *at++;
            at = (const WCHAR *)((const BYTE *)aligned(at) + more);
            CopiedText wide(text);
            LSType_00632a80 *control = new_control();
            control->field_0 = kind;
            control->field_4 = place;
            control->field_14 = style;
            control->field_18 = shown;
            control->field_1c = id;
            control->field_20 = image;
            control->field_24.assign(wide.field_0);
            LSDAT_00a5db34.add(control);
        }
        for (int n = 0; n < LSDAT_00a5db34.field_8; n++) {
            LSType_00632a80 *control = LSDAT_00a5db34.field_4[n];
            FUN_00628b20(control->field_0, &control->field_4, control->field_14, control->field_18,
                         control->field_1c, control->field_20, control->field_24.chars());
            control = LSDAT_00a5db34.field_4[n];
            if (control) {
                control->~LSType_00632a80();
                FUN_0071e2bc(control);
            }
        }
    } else {
        field_5c = in<DialogTemplate>(at)->field_0;
        place.left = in<DialogTemplate>(at)->field_a;
        place.top = in<DialogTemplate>(at)->field_c;
        place.right = in<DialogTemplate>(at)->field_e + place.left;
        place.bottom = in<DialogTemplate>(at)->field_10 + place.top;
        int count = in<DialogTemplate>(at)->field_8;
        at = after<DialogTemplate>(at);
        field_5c &= ~0x20;
        if (*(const DWORD *)at) {
            field_5c = 0;
            return 0;
        }
        at += 2;
        if (*at) {
            field_58.assign(at);
            at += wcslen(at) + 1;
        }
        if (field_5c & DS_SETFONT) {
            // The font's size is taken for its name's first letter, which
            // nothing reads
            to_text(at, text);
            at += wcslen(at + 1) + 2;
        }
        place = FUN_00628840(&place, look, field_5c);
        if (!Class_0073c8d0::FUN_0065f100(&place, look)) {
            field_5c = 0;
            return 0;
        }
        for (int i = 0; i < count; i++) {
            at = aligned(at);
            DWORD style = in<ControlTemplate>(at)->field_0;
            WORD id = in<ControlTemplate>(at)->field_10;
            place.left = in<ControlTemplate>(at)->field_8;
            place.top = in<ControlTemplate>(at)->field_a;
            place.right = in<ControlTemplate>(at)->field_c + place.left;
            place.bottom = in<ControlTemplate>(at)->field_e + place.top;
            at = after<ControlTemplate>(at);
            int kind;
            if (*at != 0xffff) {
                to_text(at, text);
                at += wcslen(at) + 1;
                int number;
                for (number = 5; number >= 0; number--)
                    if (!_stricmp(text, classes[number]))
                        break;
                if (number < 0) {
                    field_5c = 0;
                    return 0;
                }
                kind = number;
            } else {
                at++;
                kind = *at++;
            }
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
            int more = *at++;
            at = (const WCHAR *)((const BYTE *)at + more);
            FUN_00628b20(kind, &place, style, 0, id, image, CopiedText(text).field_0);
        }
    }
    field_6c |= (field_5c & 0x100 && look->values(0, 3) ? 0x40000 : 0) | 0xc000;
    if (field_5c & WS_VISIBLE) {
        field_5c &= ~WS_VISIBLE;
        if (field_6c & 0x40000) {
            // From which side, when the extended style says it
            int from;
            if (extended & 0x2000) {
                from = 0;
                if (extended & 0x10)
                    from = 1;
                if (extended & 0x10000)
                    from |= 2;
            } else
                from = -1;
            FUN_00629d30(field_20.left, field_20.top, from);
        }
        FUN_00629520(5);
    }
    take(field_8c, LS_0066c0f0(this));
    if (LSDAT_00a5db34.field_8 > 0)
        LSDAT_00a5db34.field_8 = 0;
    return field_6c & 0x8000;
}

// A text by its key, the key in UTF-16
static __forceinline void look_up_wide(LSType_00715ff0 &words, const WCHAR *text)
{
    LSType_00715ff0 wide;
    Type_006fe590 key;
    wide.make(text);
    wide.LS_00717cd0(&key);
    Type_006fe590 passed;
    passed.copy(&key);
    look_up_text(&words, passed.chars());
    passed.release();
    key.release();
    wide.release();
}

int Class_0073b1bc::FUN_00628b20(int kind, const RECT *rect, DWORD style, DWORD extended, int id,
                                 int image, const WCHAR *text)
{
    LocalText words;
    switch (kind) {
    case 0x80: {
        Class_0073b264 *button = made<Class_0073b264>();
        look_up_wide(words, text);
        button->LS_00639840(words.chars(), style, extended, rect, this, id, 0);
        break;
    }
    case 0x81:
        made<Class_0073b97c>()->FUN_006357c0(style, rect, this, id, 0);
        break;
    case 0x82: {
        Class_0073b310 *label = made<Class_0073b310>();
        look_up_wide(words, text);
        label->make(words.chars(), style, rect, this, id, 0);
        break;
    }
    case 0x83:
        made<Class_0073b8b0>()->FUN_006323a0(style, rect, this, id, 0);
        break;
    case 0x84:
        made<Class_0073b7fc>()->FUN_006301f0(style, rect, this, id, 0);
        break;
    case 0x85:
        made<Class_0073b744>()->FUN_00638060(style, rect, this, id, 0);
        break;
    case 0: {
        Class_0073b690 *slider = made<Class_0073b690>();
        Class_0073c898 *look = DAT_00a3d2ec[15];
        int parts = *look->FUN_00629170(0, 2);
        Class_0073c898 *thumb = DAT_00a3d2ec[parts];
        unsigned where = in_pixels(style);
        slider->FUN_0062f720(bits(style), rect, this, id, look, thumb, where);
        break;
    }
    case 1:
        made<Class_0073b5e8>()->FUN_00630a10(style, rect, this, id, 0);
        break;
    case 2:
        made<Class_0073b520>()->FUN_00639560(style, rect, this, id, 0);
        break;
    case 3:
        made<Class_0073b474>()->FUN_0062bec0(text, style, extended, rect, this, id);
        break;
    case 4:
    {
        Class_0073b3c8 *movie = made<Class_0073b3c8>();
        if (text) {
            LSType_00715ff0 file;
            Type_006fe590 bytes;
            file.make(text);
            file.LS_00717cd0(&bytes);
            Type_006fe590 passed;
            passed.copy(&bytes);
            movie->FUN_0062c320(passed.chars(), style, extended, rect, this, id);
            passed.release();
            bytes.release();
            file.release();
        } else
            movie->FUN_0062c320(0, style, extended, rect, this, id);
    }
        break;
    case 5: {
        Class_0073bd58 *button = (Class_0073bd58 *)FUN_006f32e0(sizeof(Class_0073bd58));
        button = button ? button->FUN_0062e270() : 0;
        button->FUN_0062e490(style, rect, this, id, 0);
        break;
    }
    default:
        return 0;
    }
    return 1;
}

// --- a question --------------------------------------------------------------------------

// The buttons' ids: an array of numbers (0x14 bytes)
class Class_0073b3b8 {
public:
    static const Vftable vftable;

    __forceinline Class_0073b3b8()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_8 = field_c = field_10 = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    // MFC's Add and InsertAt
    __forceinline void add(int number)
    {
        int index = field_8;
        FUN_006c5cd0(index + 1, -1, 1);
        field_4[index] = number;
    }
    __forceinline void insert_at(int index, int number, int count = 1)
    {
        if (index >= field_8) {
            FUN_006c5cd0(index + count, -1, 1);
        } else {
            int size = field_8;
            FUN_006c5cd0(field_8 + count, -1, 1);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (size - index) * sizeof *field_4);
            memset(&field_4[index], 0, count * sizeof *field_4);
        }
        for (; count; count--)
            field_4[index++] = number;
    }
    void FUN_006c5cd0(int size, int grow, int release);     // SetSize
    Class_0073b3b8 *FUN_0063b2c0(unsigned flags);   // slot 3: the deleting destructor

    Vftable *field_0;                   // the vtable
    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

Class_0073b3b8 *Class_0073b3b8::FUN_0063b2c0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

__forceinline void destruct(LSClass_00751158 &strings)
{
    set_vftable(&strings, &LSClass_0074fc38::vftable);
    if (strings.field_4) {
        FUN_006ffd10(strings.field_4, strings.field_8);
        FUN_0071e2bc(strings.field_4);
        strings.field_4 = 0;
    }
    set_vftable(&strings, &Class_0072b394::vftable);
}

// The buttons' texts, in their order in the language table's string
enum { OK, CANCEL, YES, NO, RETRY, ABORT, IGNORE_ };

extern "C" Class_0073b1bc *__stdcall FUN_006279d0(
    const WCHAR *text, unsigned kind,
    int (__stdcall *procedure)(Class_0073b1bc *window, unsigned message, int id, int param),
    int *out, Class_0073c898 *look, Class_0073c898 *text_look, int slides)
{
    LSClass_00751158 names;
    names.LS_00718670();
    LSClass_00751158 labels;
    labels.LS_00718670();
    Class_0073b3b8 ids;
    RECT place = { 0, 0, 0, 0 };
    if (!look)
        look = DAT_00a3d2ec[0];
    if (!text_look)
        text_look = DAT_00a3d2ec[2];
    Class_0073c898 *button_look = DAT_00a3d2ec[3];
    {
        LSType_00715ff0 all;
        all.field_0 = 0;
        look_up_text(&all, "translateInterfaceStandardButtons");
        const WCHAR *chars = all.chars();
        names.FUN_004095a0(0, -1, 1);
        names.LS_00718370(0, chars, ';');
        all.release();
    }
    // As Windows' MessageBox has them
    switch (kind & MB_TYPEMASK) {
    case MB_OKCANCEL:
        labels.add(names.field_4[CANCEL].chars());
        ids.add(IDCANCEL);
    case MB_OK:
        labels.insert_at(0, names.field_4[OK].chars(), 1);
        ids.insert_at(0, IDOK);
        break;
    case MB_YESNOCANCEL:
        labels.add(names.field_4[CANCEL].chars());
        ids.add(IDCANCEL);
    case MB_YESNO:
        labels.insert_at(0, names.field_4[NO].chars(), 1);
        ids.insert_at(0, IDNO);
        labels.insert_at(0, names.field_4[YES].chars(), 1);
        ids.insert_at(0, IDYES);
        break;
    case MB_RETRYCANCEL:
        labels.add(names.field_4[RETRY].chars());
        ids.add(IDRETRY);
    case 7:
        labels.add(names.field_4[CANCEL].chars());
        ids.add(IDCANCEL);
        break;
    case MB_ABORTRETRYIGNORE:
        labels.add(names.field_4[ABORT].chars());
        ids.add(IDABORT);
        labels.add(names.field_4[RETRY].chars());
        ids.add(IDRETRY);
        labels.add(names.field_4[IGNORE_].chars());
        ids.add(IDIGNORE);
        break;
    }
    // As wide as the widest button's text, with its sides
    SIZE size;
    int widest = 0;
    for (int i = 0; i < labels.field_8; i++) {
        size = FUN_00665980(labels.field_4[i].chars(), 0, button_look->found_font_first(0), -1, 0);
        size.cx += width(button_look->freed_piece(0, 3)) + width(button_look->freed_piece(0, 4));
        size.cy += height(button_look->freed_piece(0, 1)) + height(button_look->freed_piece(0, 2));
        if (size.cx > widest)
            widest = size.cx;
    }
    int width = (widest - button_look->field_8) * labels.field_8
        + (labels.field_8 + 1) * button_look->field_c;
    size = FUN_00665980(text, 0, text_look->found_font_first(0), -1, 0);
    if (width < size.cx)
        width = size.cx;
    if (width < widest * 3)
        width = widest * 3;
    // With its borders
    size.cx = button_look->field_c * 2 - look->field_8 + width;
    size.cy += button_look->field_c * 5 / 2 - look->field_c;
    Class_0073b1bc *window = made<Class_0073b1bc>();
    RECT whole = { 0, 0, size.cx, size.cy };
    if (!window->FUN_00626f20(0x10400801, &whole, look)) {
        ids.destruct();
        labels.destruct();
        names.destruct();
        return 0;
    }
    place = window->FUN_006676d0();
    place.top += button_look->field_c / 2;
    size = FUN_00665980(text, 0, text_look->found_font_first(0), -1, 0);
    place.bottom = size.cy + place.top;
    place.left = (place.right - size.cx + place.left) / 2;
    place.right = size.cx + place.left;
    made<Class_0073b310>()->make(text, WS_POPUP | WS_VISIBLE | SS_CENTER, &place, window, -1,
                                 text_look);
    place = window->FUN_006676d0();
    place.left = (place.right - (widest - button_look->field_8) * labels.field_8
                  - (labels.field_8 - 1) * button_look->field_c + place.left) / 2;
    place.top = place.bottom - button_look->field_c * 3 / 2;
    place.bottom = button_look->field_c + place.top;
    for (int n = 0; n < labels.field_8; n++) {
        place.right = widest - button_look->field_8 + place.left;
        Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof(Class_0073b264));
        if (button)
            construct_inline(button);
        else
            button = 0;
        button->LS_00639840(labels.field_4[n].chars(),
                             (n == (int)(kind >> 8 & 7) ? 1 : 0) | WS_POPUP | WS_VISIBLE, 0,
                             &place, window, ids.field_4[n], 0);
        place.left = button_look->field_c + place.right;
    }
    if (slides)
        window->FUN_00629d30(window->field_20.left, window->field_20.top * 2 - place.top, -1);
    if (kind & 0x1000 && !FUN_0040b030()) {
        window->field_6c |= 0x20000;
        FUN_00652db0(!FUN_0040b030());
    }
    if (!procedure)
        procedure = FUN_006299b0;
    window->FUN_00629420(procedure, ~kind >> 13 & 1, 1, 0);
    if (out)
        *out = -1;
    window->field_4c = out;
    window->give_up();
    ids.destruct();
    destruct(labels);
    destruct(names);
    return window;
}
