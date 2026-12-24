// The dialog where a game is saved or loaded (src/dialog.h's
// Class_00734f14): its files by their titles, and the questions it asks
// before it replaces, deletes or loads one.
#include "dialog.h"
#include "dialogtext.h"
#include "index.h"
#include "playerdir.h"
#include "stream.h"
#include "gamestate.h"

extern "C" int g_game_state;            // the game's state: 4 in the menus
static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata

extern "C" int DAT_00780970;            // the answer to the question: -1 none yet, 6 yes
extern "C" NumberArray DAT_00780900; // the saves' numbers
extern "C" BYTE DAT_00780914, DAT_00780924, DAT_0076d050, DAT_0076d068, DAT_0076d078;
extern "C" int DAT_0076d07c[20001];     // the numbers seen

// The saves (__stdcall): one loaded, saved with a title, deleted; its time;
// what's wrong with one (0 nothing, 1 the land has changed, its name in
// land; 2 another version, 3 and 4 a file missing); a title for a new one;
// the number in a file's name, or -1
extern "C" int __stdcall FUN_00464da0(const char *file, int a);
extern "C" int __stdcall FUN_004655d0(const char *file, const WCHAR *title, int a);
extern "C" int __stdcall FUN_004672a0(const char *file);
extern "C" int __stdcall FUN_00466d30(const char *file, SYSTEMTIME *out);
extern "C" BYTE __stdcall FUN_00466bc0(const char *file, ByteText *land);
extern "C" void __stdcall FUN_004674a0(WideText *out);

// A string passed by value: a copy, which who gets it lets go of
struct Passed_text : public ByteText {
    __forceinline Passed_text(const ByteText &text)
    {
        *(Buffer *volatile *)&buffer = 0;
        buffer = text.buffer;
        buffer->references++;
    }
#ifdef PORT                             // as the one it's given to has it (src/saved.cpp)
    Passed_text(const Passed_text &other) { copy(&other); }
#endif
};
extern "C" int __stdcall FUN_00467620(Passed_text file);

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
extern "C" int __stdcall FUN_0064f300(int menu);
extern "C" int __stdcall show_message(const WCHAR *text);    // a text to the console

// The window behind closed, if it's open, and let go of
static __forceinline void close_behind(Class_00734f14 *dialog)
{
    if (dialog->field_90 && dialog->field_90->FUN_00546c50_s3())
        dialog->field_90->close(-1);
    Dialog *none = 0;
    if (dialog->field_90)
        dialog->field_90->give_up();
    dialog->field_90 = none;
}

// A string's constructor: 0, then the empty string
template <class Text>
static __forceinline void construct(Text &text)
{
    *(typename Text::Buffer *volatile *)&text.buffer = 0;
    text.init();
}

// And its destructor
template <class Text>
static __forceinline void destruct(Text &text)
{
    text.release();
    text.buffer = 0;
}

Class_00734f14 *Class_00734f14::construct()
{
    FUN_00626d60();
    field_90 = 0;
    start_array(field_a8);
    start_array(field_bc);
    ::construct(field_d4);
    ::construct(field_d8);
    field_a0 = 0;
    field_94 = 0;
    set_vftable(this, &Class_00734f14::vftable);
    field_a4 = 1;
    return this;
}

// The destructor of an array of strings, inline
template <class Strings>
static __forceinline void destroy_elements(Strings &array)
{
    if (array.elements) {
        destruct_strings(array.elements, array.count);
        deallocate(array.elements);
        array.elements = 0;
    }
    set_vftable(&array, &ArrayRoot::vftable);
}

static __forceinline void destroy_strings(Class_00734fac &array)
{
    set_vftable(&array, &Class_0072b690::vftable);
    destroy_elements(array);
}
static __forceinline void destroy_strings(WideTextArray &array)
{
    set_vftable(&array, &LSClass_0074fc38::vftable);
    destroy_elements(array);
}

Class_00734f14 *Class_00734f14::FUN_005207f0(unsigned flags)
{
    set_vftable(this, &Class_00734f14::vftable);
    ::destruct(field_d8);
    ::destruct(field_d4);
    destroy_strings(field_bc);
    destroy_strings(field_a8);
    if (field_90)
        field_90->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00734fac *Class_00734fac::deleting_destructor(unsigned flags)
{
    destroy_strings(*this);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall FUN_005221d0(Dialog *window, unsigned message, int a, int b);

extern "C" Class_00734f14 *__stdcall FUN_00520950(int load, int number, Dialog *over)
{
    Class_00734f14 *dialog = (Class_00734f14 *)allocate_cleared(sizeof(Class_00734f14));
    if (dialog)
        dialog = dialog->construct();
    else
        dialog = 0;
    dialog->field_98 = load;
    dialog->field_9c = number;
    if (over) {
        Dialog *behind = dialog->field_90;
        dialog->field_90 = over;
        over->references++;
        if (behind && --behind->references == 0)
            behind->deleting_destructor(1);
    } else
        close_behind(dialog);
    if (!dialog->field_98)
        dialog->make_from_resource((const char *)0x9d, 0);
    else
        dialog->make_from_resource((const char *)0x3caa, 0);
    dialog->set_procedure(FUN_005221d0, 0, 1, 0);
    if (number == -1) {
        POINT place;
        FUN_004f7600(dialog->screen_place.right - dialog->screen_place.left,
                     dialog->screen_place.bottom - dialog->screen_place.top, &place);
        dialog->FUN_00629d30(place.x, place.y, -1);
        dialog->set_shown(5);
    }
    return dialog;
}

int Class_00734f14::FUN_00520a60()
{
    return 22;
}

extern "C" int __stdcall FUN_005221d0(Dialog *window, unsigned message, int a, int b)
{
    Class_00734f14 *dialog = (Class_00734f14 *)window;
    switch (message) {
    case 1:
        dialog->FUN_00522980();
        return 1;
    case 2:
        if (dialog->field_94 && is_paused()) {
            dialog->field_94 = 0;
            pause_game(0);
        }
        if (dialog->field_98 == 1) {
            if (!dialog->field_a4 && dialog->field_d8.buffer->length > 0
                && FUN_00464da0(dialog->field_d8.buffer->text, 1)) {
                close_behind(dialog);
                return 1;
            }
            close_behind(dialog);
            if (g_game_state == GAME_NONE) {
                if (dialog->field_9c == -1)
                    dialog->field_9c = 0;
                FUN_0064f300(dialog->field_9c);
                return 1;
            }
        }
        return 1;
    case 0:
        switch ((unsigned)a) {
        case 2:
            dialog->field_a4 = 1;
            dialog->close(-1);
            return 1;
        case 0x55a:
            dialog->FUN_00522e10();
            return 1;
        case 0x9d84:
            dialog->FUN_00522bb0();
            return 1;
        case 0x9d95: {
            int index = dialog->field_d0->selection();
            if (index != -1) {
                dialog->field_dc = index;
                dialog->FUN_005231e0(2, &dialog->field_bc.at(index));
                return 1;
            }
            break;
        }
        }
        return 1;
    case 0x203:
        if (a == 0x559 && dialog->field_d0->selection() != -1) {
            if (!dialog->field_98)
                dialog->FUN_00522bb0();
            else
                dialog->FUN_00522e10();
        }
        return 1;
    case 0x113:
        if (!dialog->FUN_00522610())
            default_dialog_procedure(dialog, 0x113, a, b);
        return 1;
    case 0x101: {
        unsigned key = b & 0xff;
        if (key == 8) {
            int index = dialog->field_d0->selection();
            int focus;
            if (index != -1 && dialog->FUN_005463a0_s28(&focus) == dialog->field_d0) {
                dialog->field_dc = index;
                dialog->FUN_005231e0(2, &dialog->field_bc.at(index));
            }
        } else if (key == 0x1b) {
            if (!dialog->field_98 && dialog->field_d0->selection() != -1) {
                dialog->field_d0->select_line(-1);
                return 1;
            }
            dialog->field_a4 = 1;
            dialog->close(-1);
        } else if (key == 13) {
            if (!dialog->field_98)
                dialog->FUN_00522bb0();
        } else
            default_dialog_procedure(dialog, 0x101, a, b);
        return 1;
    }
    case 0x11:
        if (a == 0x559 && !dialog->field_98) {
            int index = dialog->field_d0->selection();
            if (index != -1) {
                Control *title = (Control *)dialog->control(0x499);
                if (title)
                    title->set_text(&dialog->field_bc.at(index));
            }
        }
    default:
        default_dialog_procedure(window, message, a, b);
        return 1;
    }
}

STATIC_TEXT(DAT_00780920, FUN_00522950)
STATIC_TEXT(DAT_0078091c, FUN_00522920)
STATIC_TEXT(DAT_00780918, FUN_005228f0)

// Whether a string is a text
static __forceinline int is_text(const WideText &string, const WCHAR *text)
{
    if (wcslen(text) != string.buffer->length)
        return 0;
    return wcscmp(string.buffer->text, text) == 0;
}

// MFC's RemoveAt, inline
template <class Strings>
static __forceinline void remove_string(Strings &array, int index)
{
    int move = array.count - (index + 1);
    destruct_strings(array.elements + index, 1);
    if (move)
        memcpy(&array.elements[index], &array.elements[index + 1], move * sizeof *array.elements);
    array.count--;
}

int Class_00734f14::FUN_00522610()
{
    if (field_a0) {
    if (DAT_00780970 != -1) {
    if (DAT_00780970 == 6) {
        int index = field_d0->selection();
        if (index == field_dc) {
            if (field_a0 == 1) {
                START_STATIC(DAT_00780920, DAT_00780924, 1, FUN_00522950)
                Control *title = (Control *)control(0x499);
                title->get_text(&DAT_00780920);
                if (FUN_004655d0(field_a8.at(index).buffer->text,
                                 DAT_00780920.buffer->text, 1)) {
                    START_STATIC(DAT_0078091c, DAT_00780924, 2, FUN_00522920)
                    look_up(DAT_0078091c, "translateConsoleSaveMessage");
                    show_message(DAT_0078091c.buffer->text);
                }
            } else if (field_a0 == 2) {
                if (FUN_004672a0(field_a8.at(index).buffer->text)) {
                    if (!field_98) {
                        Control *title = (Control *)control(0x499);
                        if (title) {
                            START_STATIC(DAT_00780918, DAT_00780924, 4, FUN_005228f0)
                            title->get_text(&DAT_00780918);
                            if (is_text(DAT_00780918, field_bc.at(index).buffer->text))
                                title->set_text(&field_d4);
                        }
                    }
                    field_d0->FUN_006331e0(index);
                    remove_string(field_a8, index);
                    remove_string(field_bc, index);
                }
                field_a0 = 0;
                return 1;
            }
            field_a4 = 0;
            close(-1);
        }
    }
    field_a0 = 0;
    }
    return 1;
    }
    return 0;
}

// --- the files --------------------------------------------------------------

extern "C" HINSTANCE g_instance;        // the program's texts
extern "C" WideText DAT_00789db4;           // the player's name
extern "C" int __stdcall LS_004685c0(const char *file, SYSTEMTIME *saved, WideText *title);

// The numbers of the game's own saves, by turns: four of them, from these
enum { AUTOMATIC = 20000, AUTOMATIC_LAST = 39999, AUTOMATICS = 4, OTHERS = 100000 };

// A text of the program's, unless it's there
static __forceinline void load_once(ByteText &text, unsigned id)
{
    char buffer[256];
    unsigned length = LoadStringA(g_instance, id, buffer, 255);
    assign(text, buffer, length);
}

// The part of a files' pattern from its last dot
static __forceinline void load_extension(ByteText &text)
{
    if (!text.buffer->length) {
        load_once(text, 0x1b02);
        int dot = text.find_last('.', -1);
        if (dot != -1) {
            ByteText part;
            text.ref(text.from(&part, dot));
            part.release();
        }
    }
}

STATIC_STRING(DAT_00780968, FUN_00521080)
STATIC_STRING(DAT_00780964, FUN_00521050)
STATIC_STRING(DAT_00780960, FUN_00521020)
STATIC_TEXT(DAT_0078095c, FUN_00520ff0)
extern "C" BYTE DAT_0078096c;

void Class_00734f14::FUN_00520a70(Class_00734fac *files, WideTextArray *titles,
                                  NumberArray *numbers, int *seen)
{
    START_STATIC(DAT_00780968, DAT_0078096c, 1, FUN_00521080)
    START_STATIC(DAT_00780964, DAT_0078096c, 2, FUN_00521050)
    START_STATIC(DAT_00780960, DAT_0078096c, 4, FUN_00521020)
    START_STATIC(DAT_0078095c, DAT_0078096c, 8, FUN_00520ff0)
    files->FUN_004095a0(0, -1, 1);
    titles->set_size(0, -1, 1);
    if (!DAT_00780960.buffer->length)
        load_once(DAT_00780960, 0x1b02);
    in_players(DAT_00780964);
    DAT_00780964.append(DAT_00780960.buffer->text);
    int search = g_index.find_first(DAT_00780964.buffer->text, &DAT_00780968);
    if (search < 0)
        return;
    do {
        SYSTEMTIME time;
        LS_004685c0(DAT_00780968.buffer->text, &time, &DAT_0078095c);
        int number = FUN_00467620(DAT_00780968);
        // The game's own are only there to be loaded
        if ((number < AUTOMATIC || field_98 == 1) && number < OTHERS) {
            if (number >= AUTOMATIC && number < AUTOMATIC + AUTOMATICS)
                seen[number - AUTOMATIC] = 1;
            const char *file = DAT_00780968.buffer->text;
            int index = files->count;
            files->FUN_004095a0(index + 1, -1, 1);
            files->elements[index].assign(file);
            const WCHAR *title = DAT_0078095c.buffer->text;
            index = titles->count;
            titles->set_size(index + 1, -1, 1);
            titles->elements[index].assign(title);
            numbers->add_sized(number);
        }
    } while (!g_index.find_next(search, &DAT_00780968));
    g_index.find_close(search);
}

STATIC_STRING(DAT_00780954, FUN_00521500)
STATIC_STRING(DAT_00780950, FUN_005214d0)
extern "C" BYTE DAT_00780958;

// Sorted by the files' names, the game's own saves the latest last: the one
// after the number that's free is the oldest
void Class_00734f14::FUN_005210b0(Class_00734fac *files, WideTextArray *titles,
                                  NumberArray *numbers, int *seen)
{
    START_STATIC(DAT_00780954, DAT_00780958, 1, FUN_00521500)
    START_STATIC(DAT_00780950, DAT_00780958, 2, FUN_005214d0)
    int unused = 0;
    for (int slot = 0; slot < AUTOMATICS; slot++) {
        if (!seen[slot]) {
            unused = slot;
            break;
        }
    }
    int count = files->count;
    for (int i = 0; i < count - 1; i++) {
        DAT_00780954.ref(&files->elements[i]);
        int first = -1;
        int number = numbers->elements[i];
        for (int j = i + 1; j < count; j++) {
            DAT_00780950.ref(&files->elements[j]);
            if (number >= AUTOMATIC && number <= AUTOMATIC_LAST && numbers->elements[j] >= AUTOMATIC
                && numbers->elements[j] <= AUTOMATIC_LAST) {
                int other = numbers->elements[j];
                if (other - AUTOMATIC < unused && number - AUTOMATIC > unused)
                    continue;
                if (number - AUTOMATIC < unused && other - AUTOMATIC > unused) {
                    DAT_00780954.ref(&DAT_00780950);
                    number = numbers->elements[j];
                    first = j;
                } else if (number > other) {
                    DAT_00780954.ref(&DAT_00780950);
                    number = numbers->elements[j];
                    first = j;
                }
            } else if (strcmp(DAT_00780950.buffer->text, DAT_00780954.buffer->text) < 0) {
                DAT_00780954.ref(&DAT_00780950);
                number = numbers->elements[j];
                first = j;
            }
        }
        if (first != -1) {
            DAT_00780950.ref(&files->elements[i]);
            files->elements[i].ref(&files->elements[first]);
            files->elements[first].ref(&DAT_00780950);
            {
                ByteText bytes;
                titles->elements[i].to_bytes(&bytes);
                DAT_00780950.ref(&bytes);
                bytes.destroy();
            }
            titles->elements[i].ref(&titles->elements[first]);
            {
                WideText wide;
                DAT_00780950.to_wide(&wide);
                titles->elements[first].ref(&wide);
                wide.release();
                wide.buffer = 0;
            }
            int swapped = numbers->elements[i];
            numbers->elements[i] = numbers->elements[first];
            numbers->elements[first] = swapped;
        }
    }
}

STATIC_STRING(DAT_00780948, FUN_00521e70)
STATIC_STRING(DAT_00780944, FUN_00521e40)
STATIC_STRING(DAT_00780940, FUN_00521e10)
STATIC_STRING(DAT_0078093c, FUN_00521de0)
STATIC_STRING(DAT_00780938, FUN_00521db0)
STATIC_STRING(DAT_00780934, FUN_00521d80)
extern "C" BYTE DAT_0078094c;

// A text file of the player's: each save's name, with the number the game
// gives a replay of it, and its title
void Class_00734f14::FUN_00521530(Class_00734fac *files, WideTextArray *titles,
                                  NumberArray *numbers)
{
    START_STATIC(DAT_00780948, DAT_0078094c, 1, FUN_00521e70)
    START_STATIC(DAT_00780944, DAT_0078094c, 2, FUN_00521e40)
    START_STATIC(DAT_00780940, DAT_0078094c, 4, FUN_00521e10)
    START_STATIC(DAT_0078093c, DAT_0078094c, 8, FUN_00521de0)
    START_STATIC(DAT_00780938, DAT_0078094c, 0x10, FUN_00521db0)
    START_STATIC(DAT_00780934, DAT_0078094c, 0x20, FUN_00521d80)
    load_extension(DAT_00780938);
    in_players(DAT_0078093c);
    if (!DAT_00780934.buffer->length)
        load_once(DAT_00780934, 0x1b03);
    {
        ByteText joined;
        DAT_00780948.ref(join_strings(&joined, &DAT_0078093c, &DAT_00780934));
        joined.release();
    }
    int room[sizeof(FileStream) / sizeof(int)];
    FileStream *stream = (FileStream *)room;
    {
        ByteText directory, path;
        directory.copy(&DAT_00759fb8);
        stream->FUN_006f4bf0(join_strings(&path, &directory, &DAT_00780948)->buffer->text, 0x42,
                             0, -1);
        path.destroy();
        directory.release();
    }
    if (stream->good()) {
        {
            WideText player;
            ByteText bytes, first, line;
            player.copy(&DAT_00789db4);
            player.to_bytes(&bytes);
            first.copy(&bytes);
            DAT_00780944.ref(FUN_006ff6a0(&line, &first, ":\n"));
            line.destroy();
            first.destroy();
            bytes.destroy();
            player.release();
        }
        stream->Stream::write(DAT_00780944.buffer->text, DAT_00780944.buffer->length);
        int count = files->count;
        for (int i = 0; i < count; i++) {
            ByteText *file = &files->elements[i];
            int slash = file->find_last('\\', -1);
            if (slash == -1) {
                DAT_00780944.ref(&files->elements[i]);
            } else {
                ByteText part;
                DAT_00780944.ref(files->elements[i].from(&part, slash + 1));
                part.destroy();
            }
            if (numbers->elements[i] != -1) {
                format_bytes(&DAT_00780940, "%06d%s", numbers->elements[i] + OTHERS,
                            DAT_00780938.buffer->text);
                DAT_00780944.append(" + ");
                DAT_00780944.append(DAT_00780940.buffer->text);
            }
            DAT_00780944.append("\t->\t");
            {
                ByteText bytes;
                titles->elements[i].to_bytes(&bytes);
                DAT_00780944.append(bytes.buffer->text);
                bytes.destroy();
            }
            append(DAT_00780944, '\n');
            stream->Stream::write(DAT_00780944.buffer->text, DAT_00780944.buffer->length);
        }
    }
    stream->FUN_006f4c40();
}

STATIC_STRING(DAT_0078092c, FUN_005221a0)
STATIC_STRING(DAT_00780928, FUN_00522170)
extern "C" BYTE DAT_00780930;

void Class_00734f14::FUN_00521ea0(ByteText *out, int number)
{
    START_STATIC(DAT_0078092c, DAT_00780930, 1, FUN_005221a0)
    START_STATIC(DAT_00780928, DAT_00780930, 2, FUN_00522170)
    format_bytes(out, "%06d", number);
    load_extension(DAT_00780928);
    in_players(DAT_0078092c);
    ByteText joined, whole;
    out->ref(join_strings(&whole, join_strings(&joined, &DAT_0078092c, out), &DAT_00780928));
    whole.destroy();
    joined.release();
}

extern "C" void __cdecl FUN_00522b70()
{
    destroy_array(DAT_00780900, &Class_0072b6b0::vftable);
}

void Class_00734f14::FUN_00522980()
{
    if (!(DAT_00780914 & 1)) {
        DAT_00780914 |= 1;
        start_array(DAT_00780900);
        atexit(FUN_00522b70);
    }
    if (DAT_00780900.count > 0)
        DAT_00780900.count = 0;
    memset(DAT_0076d07c, 0, sizeof DAT_0076d07c);
    field_d0 = (ListControl *)control(0x559);
    FUN_00520a70(&field_a8, &field_bc, &DAT_00780900, DAT_0076d07c);
    FUN_005210b0(&field_a8, &field_bc, &DAT_00780900, DAT_0076d07c);
    // The last saved is the one chosen to load
    int count = field_bc.count;
    int last = -1;
    FILETIME latest;
    latest.dwLowDateTime = 0;
    latest.dwHighDateTime = 0;
    for (int i = 0; i < count; i++) {
        field_d0->add_last(field_bc.at(i).buffer->text);
        SYSTEMTIME time;
        FILETIME saved;
        FUN_00466d30(field_a8.at(i).buffer->text, &time);
        SystemTimeToFileTime(&time, &saved);
        if (saved.dwHighDateTime > latest.dwHighDateTime
            || (saved.dwHighDateTime == latest.dwHighDateTime
                && saved.dwLowDateTime > latest.dwLowDateTime)) {
            latest = saved;
            last = i;
        }
    }
    if (!field_98) {
        FUN_004674a0(&field_d4);
        EditControl *title = (EditControl *)control(0x499);
        if (title) {
            title->FUN_00635b90(1);
            title->field_88 = 40;
            title->set_text(&field_d4);
        }
    } else {
        FUN_00521530(&field_a8, &field_bc, &DAT_00780900);
        if (last != -1 && last < field_d0->texts.count) {
            field_d0->select_line(last);
            field_d0->scroll_to_line(last);
        }
    }
    FUN_005e4480(field_d0, 0);
    if (!is_paused()) {
        pause_game(1);
        field_94 = 1;
    }
    if (DAT_00780900.count > 0)
        DAT_00780900.count = 0;
}

STATIC_TEXT(DAT_0076d074, FUN_00522de0)
STATIC_STRING(DAT_0076d070, FUN_00522db0)
STATIC_TEXT(DAT_0076d06c, FUN_00522d80)

void Class_00734f14::FUN_00522bb0()
{
    if (field_98)
        return;
    START_STATIC(DAT_0076d074, DAT_0076d078, 1, FUN_00522de0)
    int index = field_d0->selection();
    Control *title = (Control *)control(0x499);
    title->get_text(&DAT_0076d074);
    if (!DAT_0076d074.buffer->length)
        return;
    if (index != -1) {
        field_dc = index;
        FUN_005231e0(1, &field_bc.at(index));
        return;
    }
    // A new file, its number after the greatest
    START_STATIC(DAT_0076d070, DAT_0076d078, 2, FUN_00522db0)
    int number = 0;
    Class_00734fac &files = field_a8;
    int count = files.count;
    for (int i = 0; i < count; i++) {
        int found = FUN_00467620(*files.FUN_004961d0(i));
        if (found >= number)
            number = found + 1;
    }
    FUN_00521ea0(&DAT_0076d070, number);
    if (DAT_0076d070.buffer->length > 0) {
        if (FUN_004655d0(DAT_0076d070.buffer->text, DAT_0076d074.buffer->text, 1)) {
            START_STATIC(DAT_0076d06c, DAT_0076d078, 4, FUN_00522d80)
            look_up(DAT_0076d06c, "translateConsoleSaveMessage");
            show_message(DAT_0076d06c.buffer->text);
        }
        field_a4 = 0;
        close(-1);
    }
}

STATIC_STRING(DAT_0076d064, FUN_005231b0)
STATIC_TEXT(DAT_0076d060, FUN_00523180)
STATIC_TEXT(DAT_0076d05c, FUN_00523150)
STATIC_TEXT(DAT_0076d058, FUN_00523120)
STATIC_TEXT(DAT_0076d054, FUN_005230f0)

void Class_00734f14::FUN_00522e10()
{
    if (field_98 != 1)
        return;
    int index = field_d0->selection();
    if (index == -1)
        return;
    START_STATIC(DAT_0076d064, DAT_0076d068, 1, FUN_005231b0)
    BYTE wrong = FUN_00466bc0(field_a8.at(index).buffer->text, &DAT_0076d064);
    if (!wrong) {
        field_a4 = 0;
        field_d8.release();
        field_d8.buffer = field_a8.at(index).buffer;
        field_d8.buffer->references++;
        close(-1);
        return;
    }
    START_STATIC(DAT_0076d060, DAT_0076d068, 2, FUN_00523180)
    if (wrong == 1) {
        field_a4 = 1;
        field_d8.release();
        field_d8.buffer = field_a8.at(index).buffer;
        field_d8.buffer->references++;
        field_dc = index;
        WideText land;
        DAT_0076d064.to_wide(&land);
        FUN_005231e0(3, &land);
        land.release();
        return;
    }
    switch (wrong) {
    case 3:
    case 4:
        START_STATIC(DAT_0076d058, DAT_0076d068, 8, FUN_00523120)
        look_up(DAT_0076d058, "translateSaveLoadErrorMissingFileMessage");
        {
            WideText land;
            DAT_0076d064.to_wide(&land);
            WideText held;                  // let go of at the call's end
            held.copy(&land);
            format_wide(&DAT_0076d060, DAT_0076d058.buffer->text, held.buffer->text);
            held.release();
            land.release();
        }
        break;
    default:
        START_STATIC(DAT_0076d054, DAT_0076d068, 0x10, FUN_005230f0)
        look_up(DAT_0076d054, "translateSaveLoadErrorVersionMessage");
        share_text(DAT_0076d060, DAT_0076d054);
        break;
    case 2:
        START_STATIC(DAT_0076d05c, DAT_0076d068, 4, FUN_00523150)
        look_up(DAT_0076d05c, "translateSaveLoadErrorVersionMessage");
        share_text(DAT_0076d060, DAT_0076d05c);
        break;
    }
    show_message_box(DAT_0076d060.buffer->text, 0, 0, 0,
                     g_game_state == GAME_NONE ? g_looks[58] : 0, 0, 0);
}

STATIC_TEXT(DAT_0076d04c, FUN_005234a0)
STATIC_TEXT(DAT_0076d048, FUN_00523470)
STATIC_TEXT(DAT_0076d044, FUN_00523440)
STATIC_TEXT(DAT_0076d040, FUN_00523410)

void Class_00734f14::FUN_005231e0(int question, const WideText *text)
{
    START_STATIC(DAT_0076d04c, DAT_0076d050, 1, FUN_005234a0)
    if (question == 1) {
        START_STATIC(DAT_0076d048, DAT_0076d050, 2, FUN_00523470)
        look_up(DAT_0076d048, "translateSaveLoadOverwriteMessage");
        format_wide(&DAT_0076d04c, DAT_0076d048.buffer->text, text->buffer->text);
    } else if (question == 2) {
        START_STATIC(DAT_0076d044, DAT_0076d050, 4, FUN_00523440)
        look_up(DAT_0076d044, "translateSaveLoadDeleteMessage");
        format_wide(&DAT_0076d04c, DAT_0076d044.buffer->text, text->buffer->text);
    } else {
        START_STATIC(DAT_0076d040, DAT_0076d050, 8, FUN_00523410)
        look_up(DAT_0076d040, "translateSaveLoadWarningLandChanged");
        format_wide(&DAT_0076d04c, DAT_0076d040.buffer->text, text->buffer->text);
    }
    Dialog *message = show_message_box(DAT_0076d04c.buffer->text, 4, 0, &DAT_00780970,
                                       g_game_state == GAME_NONE ? g_looks[58] : 0, 0, 0);
    if (message) {
        field_a0 = question;
        RECT own = screen_place;
        RECT box = message->screen_place;
        message->FUN_00629d30(
            (own.right - own.left) / 2 - (box.right - box.left) / 2 + own.left,
            (own.bottom - own.top) / 2 - (box.bottom - box.top) / 2 + own.top, -1);
        message->set_shown(5);
    } else
        field_a0 = 0;
}
