// The controls' texts from strings of bytes and into them, for what Lost Souls
// doesn't keep in UTF-16: each as its sibling in src/windows.cpp,
// src/controls.cpp or src/widgets.cpp, with the conversion.
#include <windows.h>
#include <string.h>
#include "controls.h"

// Done with a string of bytes in UTF-16, which is let go of after it
#define IN_UTF16(bytes, what)                                                   \
    {                                                                           \
        WideText made, wide;                                                    \
        bytes.to_wide(&made);                                                   \
        wide.copy(&made);                                                       \
        what;                                                                   \
        wide.buffer->less();                                                    \
        if (wide.buffer->unused())                                              \
            deallocate(wide.buffer);                                            \
        made.destroy();                                                         \
        bytes.destroy();                                                        \
    }

// --- a window's controls -----------------------------------------------------------------

int Dialog::FUN_0062ae70(int id, char *out, int size)
{
    WCHAR text[MAX_PATH];
    int length = 0;
    Control *control = (Control *)this->control(id);
    text[0] = 0;
    if (control) {
        wcsncpy(text, control->FUN_0062b510(), MAX_PATH);
        length = lstrlenW(text);
    }
    LS_00715ee0(out, text, size);
    return length;
}

int Dialog::FUN_0062aec0(int id, ByteText *out)
{
    char bytes[MAX_PATH];
    WCHAR text[MAX_PATH];
    int length;
    Control *control = (Control *)this->control(id);
    text[0] = 0;
    if (control) {
        wcsncpy(text, control->FUN_0062b510(), MAX_PATH);
        length = lstrlenW(text);
    } else
        length = 0;
    LS_00715ee0(bytes, text, MAX_PATH);
    out->assign(bytes);
    return length;
}

void Dialog::LS_00637590(int id, const char *text)
{
    ByteText bytes;
    bytes.make(text);
    IN_UTF16(bytes, Control *control = (Control *)this->control(id);
             if (control) control->FUN_005463a0_s37(wide.buffer->text))
}

void Dialog::LS_00637670(int id, const ByteText *text)
{
    ByteText bytes;
    bytes.copy(text);
    IN_UTF16(bytes, Control *control = (Control *)this->control(id);
             if (control) control->FUN_005463a0_s37(wide.buffer->text))
}

// --- a control ---------------------------------------------------------------------------

void Control::destruct()
{
    destroy_control(this);
}

int Control::LS_006379a0()
{
    control_flags &= ~0x8000;
    return 1;
}

// The key a text has: the letter after its '&', small, or -1
extern "C" int __stdcall FUN_0062b2c0(const WCHAR *text)
{
    for (int i = 0; i < lstrlenW(text) - 1; i++)
        if (text[i] == '&')
            return towlower(text[i + 1]);
    return -1;
}

void Control::LS_00638340(ByteText *out)
{
    char bytes[MAX_PATH];
    LS_00715ee0(bytes, FUN_0062b510(), MAX_PATH);
    out->assign(bytes);
}

void Control::LS_006383f0(ByteText text)
{
    ByteText bytes;
    bytes.copy(&text);
    IN_UTF16(bytes, FUN_005463a0_s37(wide.buffer->text))
    text.buffer->less();
    if (text.buffer->unused())
        deallocate(text.buffer);
}

Class_0073ba34 *Class_0073ba34::construct()
{
    construct_control(this);
    keep_vftable(this, &Control::vftable);
    field_68.buffer = 0;
    field_68.init();
    set_vftable(this, &vftable);
    return this;
}

// A slider's and a scroll bar's
Class_0073bf7c *Class_0073bf7c::LS_0063ca50()
{
    construct_control(this);
    thumb = 0;
    keep_vftable(this, &vftable);
    return this;
}

// --- made --------------------------------------------------------------------------------

int TextControl::LS_00638770(const char *text, unsigned flags, const RECT *rect,
                             Window *window, int id, Look *look)
{
    int made_it;
    ByteText bytes;
    bytes.make(text);
    IN_UTF16(bytes, made_it = make_text(wide.buffer->text, flags, rect, window, id, look))
    return made_it;
}

int ImageControl::LS_00638c90(const ByteText *file, unsigned flags, int a, const RECT *rect,
                              Window *window, int id)
{
    int made_it;
    ByteText bytes;
    bytes.copy(file);
    IN_UTF16(bytes, made_it = FUN_0062bec0(wide.buffer->text, flags, a, rect, window, id))
    return made_it;
}

int Button::make_button(const char *text, unsigned flags, const RECT *rect,
                                Window *window, int id, Look *look)
{
    int made_it;
    ByteText bytes;
    bytes.make(text);
    IN_UTF16(bytes, made_it = LS_00639840(wide.buffer->text, flags, 0, rect, window, id, look))
    return made_it;
}

int Button::LS_00639810(const WCHAR *text, unsigned flags, const RECT *rect,
                        Window *window, int id, Look *look)
{
    return LS_00639840(text, flags, 0, rect, window, id, look);
}
