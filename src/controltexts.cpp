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

int Dialog::copy_text(int id, char *out, int size)
{
    WCHAR text[MAX_PATH];
    int length = 0;
    Control *control = (Control *)this->control(id);
    text[0] = 0;
    if (control) {
        wcsncpy(text, control->get_shown_text(), MAX_PATH);
        length = lstrlenW(text);
    }
    wide_to_bytes(out, text, size);
    return length;
}

int Dialog::get_byte_text(int id, ByteText *out)
{
    char bytes[MAX_PATH];
    WCHAR text[MAX_PATH];
    int length;
    Control *control = (Control *)this->control(id);
    text[0] = 0;
    if (control) {
        wcsncpy(text, control->get_shown_text(), MAX_PATH);
        length = lstrlenW(text);
    } else
        length = 0;
    wide_to_bytes(bytes, text, MAX_PATH);
    out->assign(bytes);
    return length;
}

void Dialog::set_byte_characters(int id, const char *text)
{
    ByteText bytes;
    bytes.make(text);
    IN_UTF16(bytes, Control *control = (Control *)this->control(id);
             if (control) control->set_shown_text(wide.buffer->text))
}

void Dialog::set_byte_text(int id, const ByteText *text)
{
    ByteText bytes;
    bytes.copy(text);
    IN_UTF16(bytes, Control *control = (Control *)this->control(id);
             if (control) control->set_shown_text(wide.buffer->text))
}

// --- a control ---------------------------------------------------------------------------

void Control::destruct()
{
    destroy_control(this);
}

int Control::own_close_window()
{
    control_flags &= ~0x8000;
    return 1;
}

// The key a text has: the letter after its '&', small, or -1
extern "C" int __stdcall key_of_text(const WCHAR *text)
{
    for (int i = 0; i < lstrlenW(text) - 1; i++)
        if (text[i] == '&')
            return towlower(text[i + 1]);
    return -1;
}

void Control::get_byte_text(ByteText *out)
{
    char bytes[MAX_PATH];
    wide_to_bytes(bytes, get_shown_text(), MAX_PATH);
    out->assign(bytes);
}

void Control::set_byte_text(ByteText text)
{
    ByteText bytes;
    bytes.copy(&text);
    IN_UTF16(bytes, set_shown_text(wide.buffer->text))
    text.buffer->less();
    if (text.buffer->unused())
        deallocate(text.buffer);
}

LabelledControl *LabelledControl::construct()
{
    construct_control(this);
    keep_vftable(this, &Control::vftable);
    label.buffer = 0;
    label.init();
    set_vftable(this, &vftable);
    return this;
}

// A slider's and a scroll bar's
RangeControl *RangeControl::construct()
{
    construct_control(this);
    thumb = 0;
    keep_vftable(this, &vftable);
    return this;
}

// --- made --------------------------------------------------------------------------------

int TextControl::make_byte_text(const char *text, unsigned flags, const RECT *rect,
                                Window *window, int id, Look *look)
{
    int made_it;
    ByteText bytes;
    bytes.make(text);
    IN_UTF16(bytes, made_it = make_text(wide.buffer->text, flags, rect, window, id, look))
    return made_it;
}

int ImageControl::make_image_by_byte_name(const ByteText *file, unsigned flags, int a, const RECT *rect,
                                          Window *window, int id)
{
    int made_it;
    ByteText bytes;
    bytes.copy(file);
    IN_UTF16(bytes, made_it = make_image_by_name(wide.buffer->text, flags, a, rect, window, id))
    return made_it;
}

int Button::make_button(const char *text, unsigned flags, const RECT *rect,
                                Window *window, int id, Look *look)
{
    int made_it;
    ByteText bytes;
    bytes.make(text);
    IN_UTF16(bytes, made_it = make_extended(wide.buffer->text, flags, 0, rect, window, id, look))
    return made_it;
}

int Button::make_by_text(const WCHAR *text, unsigned flags, const RECT *rect,
                         Window *window, int id, Look *look)
{
    return make_extended(text, flags, 0, rect, window, id, look);
}
