// The map editor's rows of buttons (0x6b8bf0, 0x6bb600): made to fill a part
// of a page of its panel.
#include <windows.h>
#include <math.h>
#include "editor.h"
#include "widgets.h"
#include "string.h"

extern "C" void __cdecl LS_00408f00(LSType_00715ff0 *out, const WCHAR *format, ...);
extern "C" const WCHAR LSDAT_00764114[];    // %d
extern "C" const WCHAR DAT_00754768[];      // 0
extern "C" const char DAT_00754708[];       // translateEditorWrecks
extern "C" const char DAT_00754720[];       // translateEditorStones
extern "C" const char DAT_00754738[];       // translateEditorTrees
extern "C" const char DAT_00754750[];       // translateEditorBridges

// The buttons that have a name of their own, in the panel's order
struct Named_button {
    const char *key;                        // in the language table
    int id;
};
extern "C" const Named_button LSDAT_00772d48[];

// The looks of the panel's texts and buttons
enum { LOOK_LABEL = 2, LOOK_BUTTON = 3 };

const unsigned VISIBLE = 0x90000000;        // WS_POPUP and WS_VISIBLE
const unsigned FIRST = 0x20000;             // the first of a group (WS_GROUP)
const unsigned KEPT_DOWN = 0x1003, ONE_OF = 0x1009;     // the kinds of a button that stays pressed

// A text given up at the end, once the result is written
struct Local_text : LSType_00715ff0 {
    Local_text() { init(); }
    ~Local_text() { release(); }
};

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof(Class_0073b264));
    return button ? button->FUN_0062c570() : 0;
}

static __forceinline void make_label(const WCHAR *text, const RECT &place, Class_0073c8d0 *window)
{
    Class_0073b310 *label = (Class_0073b310 *)FUN_006f32e0(sizeof(Class_0073b310));
    label = label ? label->FUN_0062bab0() : 0;
    label->FUN_0062baf0(text, VISIBLE, &place, window, 0, DAT_00a3d2ec[LOOK_LABEL]);
}

static __forceinline SIZE measure(const LSType_00715ff0 &text)
{
    return FUN_00665980(text.field_0->field_c, 0, DAT_00a3d2ec[LOOK_BUTTON]->found_font(0), -1, 0);
}

// How large a button is for its text: a look's size is the button's, or if
// it's below 0 what's around the text
static __forceinline int button_size(int look, int text)
{
    return look < 0 ? text - look : look;
}

// How many lines of so many go in a space, with a point at least between them
// and at both ends
static __forceinline int lines_in(int space, int size)
{
    int lines = space / size;
    if (lines > 1 && space - lines * size < lines + 1)
        lines--;
    return lines;
}

// The larger side of the rows and columns for so many: lines is one less if
// asked for, where the last would be mostly empty and the side stays the same
static __forceinline int across(int count, int &lines, int fewer)
{
    float number = (float)count;
    float share = number / lines;
    int most = (int)ceil(share);
    if (fewer && lines > 1 && share - count / lines < 0.5f && (int)ceil(number / (lines - 1)) == most)
        lines--;
    return most;
}

// Buttons in rows and columns that fill an area: count of them from first on
// in the table of those with names, or numbered by format; their ids the
// table's too, or first_id and on. With a caption that comes first, as a
// text. The space between them is gap, or what's left if it's below 0. The
// room they take, or -1, -1 if there isn't enough
SIZE Class_0073cd9c::FUN_006b8bf0(Class_0073c8d0 *window, RECT area, int count, unsigned flags, int own_ids,
                                  int first_id, int named, int first, int by_rows, int fewer,
                                  const WCHAR *caption, const WCHAR *format, int gap)
{
    RECT place = {0, 0, 0, 0};
    SIZE largest = {0, 0};
    Local_text text;
    flags |= VISIBLE | FIRST;
    int i;
    for (i = 0; i < count; i++) {
        if (named)
            look_up_text(&text, LSDAT_00772d48[first + i].key);
        else
            LS_00408f00(&text, format, i);
        SIZE size = measure(text);
        if (size.cx > largest.cx)
            largest.cx = size.cx;
        if (size.cy > largest.cy)
            largest.cy = size.cy;
    }
    Class_0073c898 *look = DAT_00a3d2ec[LOOK_BUTTON];
    int width = button_size(look->field_8, largest.cx);
    int height = button_size(look->field_c, largest.cy);
    int all = caption ? count + 1 : count;
    int high = area.bottom - area.top;
    int wide = area.right - area.left;
    int rows, columns, left, top;
    SIZE taken;
    if (wide >= high) {
        rows = lines_in(high, height);
        columns = across(all, rows, fewer);
        if (gap < 0)
            gap = (high - rows * height) / (rows + 1);
        left = gap;
        top = (high - (rows - 1) * gap - rows * height) / 2;
        if ((gap + width) * columns > wide) {
            taken.cx = -1;
            taken.cy = -1;
            return taken;
        }
    } else {
        columns = lines_in(wide, width);
        rows = across(all, columns, fewer);
        if (gap < 0)
            gap = (wide - columns * width) / (columns + 1);
        left = (wide - (columns - 1) * gap - columns * width) / 2;
        top = gap;
        // The original's: the columns, not the rows
        if ((gap + height) * columns > high) {
            taken.cx = -1;
            taken.cy = -1;
            return taken;
        }
    }
    taken.cx = (columns + 1) * gap + columns * width;
    taken.cy = (rows + 1) * gap + rows * height;
    left += area.left;
    top += area.top;
    int lines = by_rows ? rows : columns;
    int along = by_rows ? columns : rows;
    i = 0;
    for (int line = 0; line < lines; line++)
        for (int at = 0; at < along; at++) {
            if (i >= count)
                goto done;
            place.left = left + (by_rows ? at : line) * (width + gap);
            place.top = top + (by_rows ? line : at) * (height + gap);
            place.right = place.left + width;
            place.bottom = place.top + height;
            if (!line && !at && caption)
                make_label(caption, place, window);
            else {
                Class_0073b264 *button = new_button();
                int id = own_ids ? LSDAT_00772d48[first_id + i].id : first_id + i;
                if (named)
                    look_up_text(&text, LSDAT_00772d48[first + i].key);
                else
                    LS_00408f00(&text, format, i + 1);
                button->LS_00639810(text.field_0->field_c, flags, &place, window, id, 0);
                i++;
            }
            flags &= ~FIRST;
        }
done:
    return taken;
}

// A button with a number for its text, in the next place of its row
static __forceinline Class_0073b264 *add_numbered(LSType_00715ff0 &text, int number, int id, unsigned kind,
                                                 RECT &place, int step, Class_0073c8d0 *window)
{
    Class_0073b264 *button = new_button();
    LS_00408f00(&text, LSDAT_00764114, number);
    button->LS_00639810(text.field_0->field_c, VISIBLE | kind, &place, window, id, 0);
    place.left += step;
    place.right += step;
    return button;
}

// The four rows of what's put at random or one by one: trees, stones, wrecks
// and bridges. The stones that have no entries come last and are hidden.
// The room they take
SIZE Class_0073cd9c::FUN_006bb600(Class_0073c8d0 *window, RECT area)
{
    Local_text text;
    RECT place = {0, 0, 0, 0};
    Class_0073c898 *look = DAT_00a3d2ec[LOOK_BUTTON];
    int look_width = look->field_8, look_height = look->field_c;
    text.assign(DAT_00754768);
    SIZE size = measure(text);
    int width = button_size(look_width, size.cx);
    int height = button_size(look_height, size.cy);
    look_up_text(&text, DAT_00754750);
    size = measure(text);
    int label_width = button_size(look_width, size.cx);
    int label_height = button_size(look_height, size.cy);
    int gap = (area.bottom - 4 * label_height - area.top) / 5;
    int step = gap + width;
    int left = area.left + gap;
    int i;

    look_up_text(&text, DAT_00754738);
    place.left = left;
    place.right = left + label_width;
    place.top = area.top + gap;
    place.bottom = area.top + gap + label_height;
    make_label(text.field_0->field_c, place, window);
    place.left += gap + label_width;
    place.right = place.left + width;
    for (i = 0; i < 5; i++)
        add_numbered(text, i + 1, 0x4ee + i, KEPT_DOWN, place, step, window);

    place.left = left;
    place.right = left + label_width;
    place.top += gap + label_height;
    place.bottom += gap + label_height;
    look_up_text(&text, DAT_00754720);
    make_label(text.field_0->field_c, place, window);
    place.left += gap + label_width;
    place.right = place.left + width;
    int number = 0;
    for (i = 0; i < 5; i++)
        if (field_b54[i])
            add_numbered(text, ++number, 0x4e9 + i, KEPT_DOWN, place, step, window);
    for (i = 0; i < 5; i++)
        if (!field_b54[i])
            add_numbered(text, ++number, 0x4e9 + i, KEPT_DOWN, place, step, window)->FUN_0062b3e0(0);

    place.left = left;
    place.right = left + label_width;
    place.top += gap + label_height;
    place.bottom += gap + label_height;
    look_up_text(&text, DAT_00754708);
    make_label(text.field_0->field_c, place, window);
    place.left += gap + label_width;
    place.right = place.left + width;
    for (i = 0; i < 3; i++)
        add_numbered(text, i + 1, 0x506 + i, ONE_OF, place, step, window);

    place.left = left;
    place.right = left + label_width;
    place.top += gap + label_height;
    place.bottom += gap + label_height;
    look_up_text(&text, DAT_00754750);
    make_label(text.field_0->field_c, place, window);
    place.left += gap + label_width;
    place.right = place.left + width;
    for (i = 0; i < 4; i++)
        add_numbered(text, i + 1, 0x51f + i, ONE_OF, place, step, window);

    SIZE taken;
    taken.cx = label_width + 5 * width + 6 * gap;
    taken.cy = 5 * gap + 4 * height;
    return taken;
}
