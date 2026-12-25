// The controls' base and the simple ones (src/window.h, src/widgets.h): what
// every control does with the mouse and the keys, texts, images, movies and
// buttons.
#include <windows.h>
#include <ctype.h>
#include "controls.h"
#include "globals.h"
#include "interface.h"
#include "names.h"
#include "renderer.h"
#include "keeptextures.h"

extern "C" ByteText *__stdcall find_file_path(ByteText *out, const char *name);

// --- controls ----------------------------------------------------------------------------

Window *Control::construct()
{
    construct_control(this);
    keep_vftable(this, &vftable);
    return this;
}

Control *Control::own_deleting_destructor(unsigned flags)
{
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int Control::make(unsigned flags, const RECT *rect, Look *look,
                  Window *window, int id, unsigned where)
{
    this->id = id;
    this->window = window;
    control_flags = flags;
    RECT place = *rect;
    if (!(where & 0x10)) {
        to_pixels(place);
        OffsetRect(&place, window->inner_place().left, window->inner_place().top);
    }
    cut_to_look_size(&place, look, where & 0x1f);
    Window::open_window(&place, look);
    control_flags |= 0x8000;
    ((Dialog *)window)->add_child(this);
    if (!(flags & 0x4000))
        update();
    return 1;
}

__forceinline void close_control(Control *control)
{
    int captured;
    control->control_flags &= ~0x8000;
    if (control->tip) {
        if (control->tip->is_window_open())
            control->tip->close_tip();
        clear_slot(control->tip);
    }
    if (control->parent()->focus_child(&captured) == control)
        control->parent()->set_focus_child(0, 0);
    ((Dialog *)control->window)->remove_child(control);
}

void Control::close()
{
    close_control(this);
}

int Control::own_is_window_open()
{
    return control_flags & 0x8000;
}

unsigned Control::enable(int enable)
{
    unsigned was = control_flags & 1;
    set_bits(!enable ? control_flags | 1 : control_flags & ~1);
    return was;
}

__forceinline int key_of(const WCHAR *text)
{
    for (int i = 0; i < (int)lstrlenW(text) - 1; i++)
        if (text[i] == '&')
            return towlower(text[i + 1]);
    return -1;
}

int Control::get_id()
{
    return id;
}

int Control::own_state()
{
    return control_flags & 0x4000 ? -1 : control_flags & 0x3fff;
}

void Control::change_flags(unsigned bits, int set)
{
    set_bits(set ? bits | control_flags : ~bits & control_flags);
}

unsigned Control::set_shown(int show)
{
    if (window_flags == -1)
        return 0;
    DWORD bits = control_flags;
    if (!show) {
        if (bits & 0x4000)
            goto same;
        control_flags = bits | 0x4000;
        if (tip)
            tip->turn(0);
    } else {
        if (!(bits & 0x4000))
            goto same;
        control_flags = bits & ~0x4000;
        if (tip)
            tip->turn(1);
    }
    update();
    return control_flags & 0x4000;
same:
    return ~bits >> 14 & 1;
}

void Control::set_tip(ControlTip *tip)
{
    if (tip)
        assign_window(this->tip, tip);
    else
        clear_slot(this->tip);
}

const WCHAR *Control::get_shown_text()
{
    return g_empty_wide_text;
}

int Control::own_left_pressed(int x, int y, int keys)
{
    return send(WM_LBUTTONDOWN, MAKELPARAM(x, y));
}

int Control::own_left_released(int x, int y, int keys)
{
    return send(WM_LBUTTONUP, MAKELPARAM(x, y));
}

int Control::own_right_pressed(int x, int y, int keys)
{
    return send(WM_RBUTTONDOWN, MAKELPARAM(x, y));
}

int Control::own_right_released(int x, int y, int keys)
{
    return send(WM_RBUTTONUP, MAKELPARAM(x, y));
}

int Control::own_pressed_anywhere(int x, int y, int keys)
{
    return send(0x210, MAKELPARAM(x, y));
}

int Control::own_double_clicked(int x, int y, int keys)
{
    return send(WM_LBUTTONDBLCLK, MAKELPARAM(x, y));
}

int Control::own_key_pressed(int key, int b)
{
    return send(WM_KEYDOWN, key);
}

int Control::own_key_released(int key, int b)
{
    return send(WM_KEYUP, key);
}

int Control::FUN_0062b7e0(int a)
{
    parent()->set_focus_child(this, a);
    return 1;
}

Control *Control::with_id(int id)
{
    return this->id == id ? this : 0;
}

void Control::get_text(WideText *out)
{
    out->assign(get_shown_text());
}

void Control::set_text_called(const WCHAR *text)
{
    set_shown_text(text);
}

void Control::set_text(const WideText *text)
{
    set_shown_text(text->buffer->text);
}


Window *Control::own_window_at(int x, int y)
{
    if (contains(x, y) && !(control_flags & 0x4000))
        return this;
    return 0;
}

ButtonPart *ButtonPart::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- texts -------------------------------------------------------------------------------

__forceinline void LabelledControl::construct_text()
{
    construct_control(this);
    keep_vftable(this, &Control::vftable);
    label.buffer = 0;
    label.init();
}

// make_labelled, inline
__forceinline int LabelledControl::set_and_make(const WCHAR *text, unsigned flags, const RECT *rect,
                                                Look *look, Window *window,
                                                int id, unsigned where)
{
    label.assign(text);
    return make(flags, rect, look, window, id, where);
}

int LabelledControl::make_labelled(const WCHAR *text, unsigned flags, const RECT *rect,
                                   Look *look, Window *window, int id,
                                   unsigned where)
{
    label.assign(text);
    return make(flags, rect, look, window, id, where);
}

// How a text is set, of slot 12's bits: 4 and 8 where across, 1 and 2 where
// down, 0x10 and 0x40 as field_64's bits 25 and 24 have it
__forceinline unsigned set_as(DWORD bits)
{
    unsigned as = 0;
    if (!(bits & 0x40000000))
        as = bits & 0x20000000 ? 8 : 4;
    if (bits & 0x10000000)
        as |= 2;
    else if (!(bits & 0x8000000))
        as |= 1;
    if (bits & 0x2000000)
        as |= 0x10;
    return as;
}

unsigned LabelledControl::own_text_flags()
{
    return control_flags >> 18 & 0x40 | set_as(control_flags);
}

int LabelledControl::own_set_shown_text(const WCHAR *text)
{
    label.assign(text);
    update();
    return 1;
}

const WCHAR *LabelledControl::FUN_0062baa0()
{
    return label.buffer->text;
}

LabelledControl *LabelledControl::own_deleting_destructor(unsigned flags)
{
    keep_vftable(this, &vftable);
    label.release();
    label.buffer = 0;
    destroy_control(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

TextControl *TextControl::construct()
{
    construct_text();
    set_vftable(this, &vftable);
    return this;
}

__forceinline unsigned text_bits(unsigned style)
{
    unsigned bits = style & 0x200 ? 0x8000000 : 0x4000000;
    if ((style & 0xc) != 0xc) {
        if ((style & 2) == 2)
            bits |= 0x20000000;
        else if ((style & 1) == 1)
            bits |= 0x40000000;
        else
            bits |= 0x2000000;
    }
    return bits;
}

int TextControl::make_text(const WCHAR *text, unsigned flags, const RECT *rect,
                           Window *window, int id, Look *look)
{
    unsigned own = bits(flags);
    unsigned kind = flags & 0x1f;
    if (kind != SS_LEFT && kind != SS_CENTER && kind != SS_RIGHT && kind != SS_LEFTNOWORDWRAP)
        return 0;
    if (flags & 0x800000)
        own |= 0x1000000;
    if (!look)
        look = g_looks[2];
    unsigned where = in_pixels(flags);
    own |= text_bits(flags);
    label.assign(text);
    return Control::make(own, rect, look, window, id, where);
}

unsigned LabelledControl::text_bits_of_style(unsigned style)
{
    return text_bits(style);
}

Class_0073bc08 *Class_0073bc08::construct()
{
    construct_text();
    set_vftable(this, &vftable);
    return this;
}

int Class_0073bc08::FUN_0062bda0(int x, int y, int keys)
{
    return 0x10f;
}

MessageText *MessageText::construct()
{
    construct_text();
    set_vftable(this, &vftable);
    return this;
}

unsigned MessageText::FUN_0062bdf0()
{
    return (control_flags & 0x1000000 | 0x800000) >> 18 | set_as(control_flags);
}

// --- images ------------------------------------------------------------------------------

__forceinline void destroy_image(ImageControl *image)
{
    keep_vftable(image, &ImageControl::vftable);
    if (image->texture)
        image->texture->release_reference();
    destroy_control(image);
}

ImageControl *ImageControl::construct()
{
    construct_control(this);
    texture = 0;
    keep_vftable(this, &vftable);
    return this;
}

ImageControl *ImageControl::own_deleting_destructor(unsigned flags)
{
    destroy_image(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int ImageControl::make_image_by_name(const WCHAR *file, unsigned flags, int a, const RECT *rect,
                                     Window *window, int id)
{
    HeldTexture texture;
    if (file && *file) {
        if (!wcschr(file, '\\') && !wcschr(file, '.')) {
            ByteText path;
            WideText name;
            ByteText bytes;
            name.make(file);
            name.to_bytes(&bytes);
            {
                ByteText held;
                held.copy(&bytes);
                set_texture(texture.texture,
                            find_texture(resource_name(&path, 0x1606, g_empty_text, held.buffer)->chars()));
                path.release();
                held.release();
            }
            bytes.release();
            name.release();
        } else {
            WideText name;
            ByteText bytes;
            name.make(file);
            name.to_bytes(&bytes);
            {
                ByteText held;
                held.copy(&bytes);
                set_texture(texture.texture, find_texture(held.chars()));
                held.release();
            }
            bytes.release();
            name.release();
        }
        if (texture.texture)
            keep_texture(texture.texture);
    }
    return make_image(texture, flags, a, rect, window, id);
}

int ImageControl::make_image(HeldTexture texture, unsigned flags, unsigned colour,
                             const RECT *rect, Window *window, int id)
{
    hold_texture(this->texture, texture.texture);
    if (this->texture != 0 && this->texture->texture_images.count != 1) {
        image_parts.columns = flags >> 4 & 0xf;
        image_parts.rows = flags & 0xf;
        image_parts.layers = flags >> 8 & 0xf;
        if (image_parts.layers == 0)
            image_parts.layers = 1;
    } else {
        image_parts.columns = image_parts.rows = image_parts.layers = 1;
    }
    float whole = (float)(flags & 0x8000000 ? 0x10 : 0xff);
    shown_part.left = (float)(colour >> 24) / whole;
    shown_part.right = (float)(colour >> 8 & 0xff) / whole;
    shown_part.top = (float)(colour >> 16 & 0xff) / whole;
    shown_part.bottom = (float)(colour & 0xff) / whole;
    if (!make(flags >> 3 & 0x10000 | bits(flags), rect, 0, window, id, in_pixels(flags)))
        return 0;
    if (this->texture)
        return remake_image();
    return 1;
}

void ImageControl::change_image(Texture *texture, const ShownPart *part, const ImageParts *parts)
{
    if (texture)
        hold_texture(this->texture, texture);
    else {
        Texture *none = 0;
        set_texture(this->texture, none);
    }
    if (part) {
        shown_part = *part;
    }
    if (this->texture->texture_images.count != 1) {
        if (parts)
            image_parts = *parts;
        else
            image_parts.columns = image_parts.rows = image_parts.layers = 1;
    }
    remake_image();
}

int ImageControl::remake_image()
{
    return set_tiled_image(texture, &shown_part, &image_parts, ~control_flags >> 16 & 1, 0);
}

// --- movies ------------------------------------------------------------------------------

MovieControl *MovieControl::construct()
{
    construct_control(this);
    texture = 0;
    set_vftable(this, &ImageControl::vftable);
    movie_player.construct();
    keep_vftable(this, &vftable);
    return this;
}

MovieControl *MovieControl::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    movie_player.destruct();
    destroy_image(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

int MovieControl::make_movie(const char *file, unsigned flags, unsigned colour,
                             const RECT *rect, Window *window, int id)
{
    ByteText bytes;
    WideText none;
    bytes.make(g_empty_text);
    bytes.to_wide(&none);
    int made;
    {
        WideText held;
        held.copy(&none);
        made = make_image_by_name(held.chars(), flags & ~0x8010000, colour ? colour : 0xffbf, rect, window,
                                  id);
        held.release();
    }
    none.release();
    bytes.release();
    if (!made)
        return 0;
    change_image(make_texture(256, 256, 1, 0, 0), 0, 0);
    texture->texture_images.elements[texture->image(0, 0, 0)].fill(0);
    if (flags & 0x10000)
        control_flags |= 0x20000;
    if (file && *file) {
        ByteText name;
        ByteText path;
        int opened = movie_player.open(
            find_file_path(&path, resource_name(&name, 0x1701, g_empty_text, file)->chars())->chars());
        path.release();
        path.buffer = 0;
        name.release();
        if (!opened || !movie_player.set_running(flags & 0x8000000 ? 0 : 1))
            return 0;
    }
    return 1;
}

void MovieControl::own_draw_window(int a)
{
    if (!movie_player.show_picture(texture)) {
        if (control_flags & 0x20000) {
            if (!movie_player.set_running(1))
                send(0x13, 0);
            else
                movie_player.set_place(0);
        }
        if (!(control_flags & 0x20000) || !movie_player.show_picture(texture))
            send(0x13, 0);
    }
    Window::draw_window(a);
}

// --- buttons -----------------------------------------------------------------------------

Button *Button::construct()
{
    construct_text();
    inner_button = 0;
    button_parts[0] = 0;
    button_parts[1] = 0;
    button_parts[2] = 0;
    button_parts[3] = 0;
    set_vftable(this, &vftable);
    return this;
}

// The place a dialog's resource has, in the window: in pixels
__forceinline void place_in(RECT &place, unsigned style, Window *window)
{
    if (!(style & 0x80000000)) {
        to_pixels(place);
        OffsetRect(&place, window->inner_place().left, window->inner_place().top);
    }
}

// A part of the button's made and placed
__forceinline void place_part(Button *button, int index, const RECT &place,
                              Look *look)
{
    ButtonPart *part = new_part<ButtonPart>();
    if (button->button_parts[index])
        button->button_parts[index]->release_reference();
    button->button_parts[index] = part;
    part->control = button;
    part->Window::open_window(&place, look);
}

int Button::make_extended(const WCHAR *text, unsigned style, unsigned extended,
                                 const RECT *rect, Window *window, int id,
                                 Look *look)
{
    unsigned own = bits(style);
    int apart = 0;                      // whether its text is a control of its own
    Look *text_look = 0;
    RECT place = { 0, 0, 0, 0 };
    unsigned kind = style & 0xf;
    if (kind == BS_CHECKBOX)
        own |= 0x30000;
    else if (kind == BS_AUTOCHECKBOX)
        own |= 0xb0000;
    else if (kind == BS_RADIOBUTTON)
        own |= 0x40000;
    else if (kind == BS_AUTORADIOBUTTON)
        own |= 0xc0000;
    else if (kind == BS_PUSHBUTTON)
        own |= 0x10000;
    else if (kind == BS_DEFPUSHBUTTON)
        own |= 0x20000;
    if (extended & 0x10)
        own |= 0x100000;
    // An icon's: the text is its look's number
    if (style & BS_ICON)
        look = g_looks[wcstol(text, 0, 0)];
    if (style & BS_PUSHLIKE && !look)
        look = g_looks[3];
    if (!look) {
        switch ((int)(own & 0x70000)) {
        case 0:
            look = g_looks[7];
            break;
        case 0x40000:
            look = g_looks[5];
            break;
        case 0x30000:
            look = g_looks[4];
            break;
        case 0x10000:
        case 0x20000:
            look = g_looks[3];
            goto known;
        default:
            return 0;
        }
        apart = 1;
        text_look = g_looks[*look->freed_values(0, 2)];
    }
known:
    if (!(own & 0x70000)) {
        // A frame around others, which its text is in the top of
        SIZE size;
        key = -1;
        place = *rect;
        place_in(place, style, window);
        if (text_look && text) {
            size = measure_text(text, 0x20, text_look->found_font_called(0), -1, 0);
        } else {
            size.cx = 0;
            size.cy = 0;
        }
        Look *edge = g_looks[look->freed_values(0, 2)[1]];
        int half = size.cy / 2;
        place.top += half;
        place.top += edge->height;
        if (!set_and_make(g_empty_wide_text, own, &place, look, window, id, 0x10))
            return 0;
        place.top += -(size.cy / 2) - edge->height;
        place.bottom = place.top + size.cy;
        if ((style & 0x300) == 0x300)
            place.left = (place.right - size.cx + place.left) / 2;
        else if (style & 0x200)
            place.left = -width(look->freed_piece(0, 4)) * 2 - size.cx + place.right;
        else
            place.left += width(look->freed_piece(0, 3)) * 2;
        place.right = size.cx + place.left;
        if (text && *text && text_look) {
            LabelledControl *label = (LabelledControl *)allocate_cleared(sizeof(LabelledControl));
            if (label) {
                label->Control::construct();
                label->label.buffer = 0;
                label->label.init();
                set_vftable(label, &LabelledControl::vftable);
            } else
                label = 0;
            assign_window_called(inner_button, (Button *)label);
            inner_button->set_and_make(text, bits(style) | 0x40000000, &place, text_look, window, 0,
                                       0x10);
            ((Dialog *)window)->remove_child(inner_button);
            this->label.assign(g_empty_wide_text);
        }
        // Its top, on both sides of the text
        place.top += half;
        place.bottom = edge->height + place.top;
        int index = 2;
        place.left = inner_place().left;
        place.right = inner_button ? inner_button->screen_place.left : inner_place().right;
        if (place.right != place.left) {
            index = 3;
            place_part(this, 2, place, edge);
        }
        if (inner_button) {
            place.left = inner_button->screen_place.right;
            place.right = inner_place().right;
            if (place.right != place.left)
                place_part(this, index, place, edge);
        }
        // And its corners
        Look *corner = g_looks[look->freed_values(0, 2)[2]];
        place.left = screen_place.left;
        place.right = corner->width + place.left;
        place_part(this, 0, place, corner);
        corner = g_looks[look->held_values(0, 2)[3]];
        place.right = screen_place.right;
        place.left = place.right - corner->width;
        ButtonPart *part = new_part<ButtonPart>();
        take(button_parts[1], part);
        part->control = this;
        part->Window::open_window(&place, corner);
    } else {
        key = key_of(text);
        const WCHAR *words = apart || style & BS_ICON ? g_empty_wide_text : text;
        unsigned where = in_pixels(style);
        if (!set_and_make(words, own | 0x48000000, rect, look, window, id,
                          (style & BS_LEFTTEXT ? 8 : 4) | where))
            return 0;
        if (apart && text && *text) {
            place = *rect;
            place_in(place, style, window);
            if (style & BS_LEFTTEXT)
                place.right = screen_place.left - 1;
            else
                place.left = screen_place.right + 1;
            if (place.right - place.left > 0) {
                // The same variable: what it has at the end is no longer the button's
                if ((style & 0x300) == 0x300)
                    own = 0x40000000;
                else
                    own = (style & 0x300) == 0x200 ? 0x20000000 : 0;
                unsigned down = style & 0xc00;
                if (down == 0x400)
                    own |= 0x4000000;
                else if (down == 0x800)
                    own |= 0x10000000;
                else if (down == 0xc00)
                    own |= 0x8000000;
                LabelledControl *label = (LabelledControl *)allocate_cleared(sizeof(LabelledControl));
                if (label) {
                    label->construct_text();
                    set_vftable(label, &LabelledControl::vftable);
                } else
                    label = 0;
                assign_window(inner_button, label);
                inner_button->set_and_make(text, own, &place, text_look, window, 0, 0x10);
                Dialog *in = (Dialog *)window;
                in->remove_child(inner_button);
                // Moved as far as the window has to slide
                inner_button->move_by(in->screen_place.left - in->shown_place().left,
                                      in->screen_place.top - in->shown_place().top);
            }
            label.assign(g_empty_wide_text);
        }
    }
    if (inner_button) {
        inner_button->change_bits(0x3fff, 0);
        inner_button->change_bits(control_flags & 0x3fff, 1);
    }
    if (!(own & 0x70000))
        update();
    return 1;
}

void Button::own_close()
{
    clear_slot(inner_button);
    close_control(this);
}

int Button::is_checked()
{
    return control_flags & 8;
}

void Button::set_checked(int pressed)
{
    change_both(8, pressed);
}

int Button::own_is_grouped()
{
    return (control_flags & 0x70000) == 0x40000;
}

int Button::own_set_shown_text(const WCHAR *text)
{
    key = control_flags & 0x70000 ? key_of(text) : -1;
    if (inner_button) {
        inner_button->set_shown_text(text);
        return 1;
    }
    label.assign(text);
    update();
    return 1;
}

// The text of the button in it, a copy; its own without one
STATIC_TEXT(g_combo_button_text, FUN_0062d750)
extern "C" BYTE g_own_get_shown_text_statics;  // whether it's made

const WCHAR *Button::own_get_shown_text()
{
    START_STATIC(g_combo_button_text, g_own_get_shown_text_statics, 1, FUN_0062d750)
    if (inner_button) {
        g_combo_button_text.assign(inner_button->get_shown_text());
        return g_combo_button_text.chars();
    }
    return label.chars();
}

int Button::own_contains(int x, int y)
{
    RECT whole = { 0, 0, 0, 0 };
    if (control_flags & 1 || !(control_flags & 0x70000))
        return 0;
    if ((int)(control_flags & 0x70000) < 0x30000 || !inner_button)
        return Window::contains(x, y);
    // Its text's place and its own
    whole = inner_button->rect();
    if (screen_place.left < whole.left)
        whole.left = screen_place.left;
    if (screen_place.right > whole.right)
        whole.right = screen_place.right;
    POINT point = { x, y };
    return PtInRect(&whole, point);
}

int Button::own_left_pressed(int x, int y, int keys)
{
    if (!(control_flags & 4)) {
        change_both(4, 1);
        look->play_let_go(state());
        parent()->set_focus_child(this, 1);
    }
    return 1;
}

int Button::own_left_released(int x, int y, int keys)
{
    int id = this->id;
    change_both_called(4, 0);
    parent()->set_focus_child(0, 0);
    if (contains(x, y)) {
        if (control_flags & 0x80000) {
            if ((control_flags & 0x70000) == 0x30000) {
                if (inner_button)
                    inner_button->change_bits_called(8, ~control_flags & 8);
                change_bits_called(8, ~control_flags & 8);
            } else if ((control_flags & 0x70000) == 0x40000) {
                if (control_flags & 8)
                    return 1;
                // The others of its group turned off
                int index;
                Control *other = ((Dialog *)window)->first_of_group(this, &index);
                do {
                    if (other->is_grouped() == is_grouped()) {
                        if (((Button *)other)->inner_button)
                            ((Button *)other)->inner_button->change_flags(8, 0);
                        other->change_flags(8, 0);
                    }
                    Dialog *window = (Dialog *)this->window;
                    if (++index >= window->children.count)
                        break;
                    other = (Control *)window->children.elements[index];
                    if (other->control_flags & 0x80000000)
                        break;
                } while (other);
                if (inner_button)
                    inner_button->change_bits_called(8, 1);
                change_flags(8, 1);
            }
        }
        if (id != -1) {
            Sound *sound = look->state_sound(state());
            if (sound)
                play_sound(sound);
            send_called(0, 0);
        }
    }
    return 1;
}

Sound *Look::state_sound(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int sound = found.held->values.values ? found.held->values.values[1] : -1;
    if (sound < 0) {
        found.let_go();
        return 0;
    }
    Sound *made = g_look_sound_elements[sound];
    found.let_go();
    return made;
}

int Button::own_mouse_moved(int x, int y, int keys)
{
    int captured;
    if (parent()->focus_child(&captured) != this || !captured)
        return -1;
    if (contains(x, y))
        change_both(4, 1);
    else
        change_both(4, 0);
    return -1;
}

int Button::own_key_pressed(int key, int b)
{
    return press_by_key(key);
}

int Button::own_key_released(int key, int b)
{
    return left_released((screen_place.right + screen_place.left) / 2,
                         (screen_place.bottom + screen_place.top) / 2, 0);
}

int Button::own_press_by_key(int key)
{
    if (control_flags & 0x4001
        || (this->key == -1 || key != this->key) && (!(control_flags & 0x20000) || key != VK_RETURN))
        return 0;
    if (!(control_flags & 4)) {
        change_both(4, 1);
        look->play_let_go(state());
        parent()->set_focus_child(this, 0);
    }
    return 1;
}

Window *Button::own_child_window(int index)
{
    if (inner_button) {
        if (index == 0)
            return inner_button;
        index--;
    }
    return button_parts[index] && index < 4 ? button_parts[index] : 0;
}
