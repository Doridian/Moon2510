// The players' files: who is playing, as the main menu's first page has them
// chosen, made and deleted. Each kind of game (the three races' and the
// skirmish) has its own players: a file with the name, the settings, the
// production records and the videos seen, and a directory of the same name
// for the saved games.
#include <windows.h>
#include <string.h>
#include "address.h"
#include "string.h"
#include "array.h"
#include "arrays.h"
#include "collection.h"
#include "index.h"
#include "stream.h"
#include "serial.h"
#include "params.h"
#include "research.h"
#include "production.h"
#include "playerdir.h"
#include "window.h"
#include "widgets.h"
#include "views.h"
#include "port.h"

#pragma inline_depth(255)

// --- the player --------------------------------------------------------------------

// The kinds of players, by their races, and the skirmish's
enum { KIND_UCS, KIND_ED, KIND_LC, KIND_SKIRMISH, KIND_EDITOR = -1, KIND_NONE = 0x80000000 };

const int MAGIC_PLAYER = 0xd4955;

extern "C" WideText g_default_computer_name;  // the player's name,
extern "C" ByteText g_look_scheme;          // the looks' scheme of the player's kind,
extern "C" ByteText g_player_name_bytes;    // and two texts that are saved with them
extern "C" ByteText DAT_00789da4;
extern "C" ByteTextArray g_last_skirmish_choices;  // a skirmish's lists of what was last chosen, the
extern "C" ByteTextArray g_recent_saves;    // latest first
extern "C" ByteText DAT_00789d08;           // and its text, id and two numbers
extern "C" GUID DAT_00789d40;
extern "C" int LSDAT_007aaef0;
extern "C" int LSDAT_007aaeec;
extern "C" ProductionRecordArray g_race_production_records[3];  // the races' production records
extern "C" ByteTextArrayInUse g_film_names;  // the videos seen
extern "C" ScreenState g_panels_shown;       // the page shown, and the race it's for
extern "C" HINSTANCE g_instance;
extern "C" int g_profile_kind;              // the player's kind
extern "C" int g_most_messages;             // the messages there can be,
extern "C" int g_message_ticks;             // and the ticks each stays
extern "C" int g_delete_player_answer;      // whether to delete a player: the answer
extern "C" BYTE g_ended_profile_statics;    // bits: the statics that are gone already
extern "C" BYTE DAT_00789cfd;
extern "C" BYTE DAT_00789cfc;

extern "C" const char DAT_00749104[];       // a player's file's name and extension, with a
extern "C" const char DAT_00749110[];       // number between them, and without
extern "C" const char DAT_0074919c[];       // every file of a directory
extern "C" const char DAT_00749194[];       // the two that aren't
extern "C" const char DAT_00749198[];

extern "C" void __stdcall write_options(Stream *stream);            // the settings written,
extern "C" void __stdcall FUN_004080b0(Stream *stream);             // and read
extern "C" __int64 __cdecl find_file_stamp(int kind, const char *directory, const char *name);

extern "C" ByteText *__stdcall find_profile_file(ByteText *out, const WCHAR *name, int kind);
extern "C" int __stdcall FUN_00551cf0(ListControl *list, int kind);
extern "C" int __stdcall load_profile(const WCHAR *name, int kind);
extern "C" int __stdcall create_profile(const WCHAR *name, int kind);
extern "C" int __stdcall FUN_00553420(const char *file);
extern "C" int write_player_file();

// A string that lets go of itself, for the ones a function returns
struct Text : public ByteText {
    __forceinline ~Text() { destroy(); }
};

static __forceinline Text *text(ByteText *string)
{
    return (Text *)string;
}

// --- the statics -------------------------------------------------------------------

#define STATIC_STRING(string, gone, bit, make, destroy_it)                      \
    extern "C" void __cdecl destroy_it()                                        \
    {                                                                           \
        if (!(gone & bit)) {                                                    \
            gone |= bit;                                                        \
            string.destroy();                                                   \
        }                                                                       \
    }                                                                           \
    extern "C" void __cdecl make()                                              \
    {                                                                           \
        string.init();                                                          \
        register_exit(destroy_it);                                              \
    }

extern "C" int __cdecl register_exit(void (__cdecl *function)());   // the CRT's atexit

STATIC_STRING(g_default_computer_name, g_ended_profile_statics, 1, FUN_005510a0, FUN_005510c0)
STATIC_STRING(DAT_00789dac, g_ended_profile_statics, 2, FUN_00551100, FUN_00551120)
STATIC_STRING(g_look_scheme, g_ended_profile_statics, 4, FUN_00551160, FUN_00551180)
STATIC_STRING(g_player_name_bytes, g_ended_profile_statics, 8, FUN_005511c0, FUN_005511e0)
STATIC_STRING(DAT_00789da4, g_ended_profile_statics, 0x10, FUN_00551220, FUN_00551240)

static __forceinline void destroy_strings(void *array, const Vftable *table,
                                          ByteText *&elements, int count)
{
    set_vftable(array, table);
    if (elements) {
        destruct_strings(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

#define STATIC_LIST(list, gone, bit, make, destroy_it)                          \
    extern "C" void __cdecl destroy_it()                                        \
    {                                                                           \
        if (!(gone & bit)) {                                                    \
            gone |= bit;                                                        \
            destroy_strings(&list, &ByteTextList::vftable, list.elements, list.count);    \
        }                                                                       \
    }                                                                           \
    extern "C" void __cdecl make()                                              \
    {                                                                           \
        list.construct_called();                                                \
        register_exit(destroy_it);                                              \
    }

STATIC_LIST(g_last_skirmish_choices, g_ended_profile_statics, 0x20, FUN_00551280, FUN_005512a0)
STATIC_LIST(g_recent_saves, DAT_00789cfd, 1, FUN_00551300, FUN_00551320)
STATIC_STRING(DAT_00789d08, DAT_00789cfd, 2, FUN_00551380, FUN_005513a0)

extern "C" void __cdecl FUN_00551420()
{
    if (!(DAT_00789cfd & 4)) {
        DAT_00789cfd |= 4;
        ProductionRecordArray *records = &g_race_production_records[3];
        for (int count = 3; count; count--) {
            records--;
            set_vftable(records, &Class_00735120::vftable);
            if (records->elements) {
                ProductionRecord *record = records->elements;
                for (int left = records->count; left; left--, record++)
                    record->deleting_destructor(0);
                deallocate(records->elements);
                records->elements = 0;
            }
            set_vftable(records, &ArrayRoot::vftable);
        }
    }
}

extern "C" void __cdecl FUN_005513e0()
{
    for (int i = 0; i < 3; i++) {
        g_race_production_records[i].elements = 0;
        g_race_production_records[i].grow_by = 0;
        g_race_production_records[i].room = 0;
        g_race_production_records[i].count = 0;
        set_vftable(&g_race_production_records[i], &ProductionRecordArray::vftable);
    }
    register_exit(FUN_00551420);
}

extern "C" void __cdecl FUN_005514d0()
{
    if (!(DAT_00789cfc & 1)) {
        DAT_00789cfc |= 1;
        destroy_strings(&g_film_names, &ByteTextArrayBase::vftable, g_film_names.elements,
                        g_film_names.count);
    }
}

extern "C" void __cdecl FUN_005514a0()
{
    g_film_names.elements = 0;
    g_film_names.grow_by = 0;
    g_film_names.room = 0;
    g_film_names.count = 0;
    set_vftable(&g_film_names, &ByteTextArrayInUse::vftable);
    register_exit(FUN_005514d0);
}

// --- the page ----------------------------------------------------------------------

enum {
    CONTROL_PLAYERS = 0x4d8,            // the list of the players,
    CONTROL_NAME = 0x4d9,               // a new one's name,
    CONTROL_DELETE = 0x556              // and the button that deletes one
};

// The kind of the players a page is for: the race's of the one shown, or 4
// for the skirmish
static __forceinline int kind_of(int race)
{
    return race == 4 ? KIND_SKIRMISH : race;
}

// The page that follows for it
static __forceinline int page_of(int race)
{
    return race == 3 ? 4 : (race == 4) + 2;
}

static __forceinline ListControl *players_of(Dialog *window)
{
    return (ListControl *)window->control(CONTROL_PLAYERS);
}

static __forceinline void read_chosen(Dialog *window, WideText &name)
{
    int line = players_of(window)->selection();
    players_of(window)->line_text(line, &name);
}

#define LEAVE(result)                                                           \
    {                                                                           \
        file.release();                                                         \
        question.destroy();                                                     \
        name.release();                                                         \
        return result;                                                          \
    }

// The dialog that asks for a player's name: one of those there chosen or deleted, or a new one
extern "C" int __stdcall FUN_00551530(Dialog *window, unsigned message, int id, int param)
{
    WideText name;
    name.init();
    WideText question;
    question.init();
    ByteText file;
    file.init();
    int race = (g_panels_shown.bits >> 13 & 7) - 1;
    switch (message) {
    case 0:
        if (id == CONTROL_DELETE && players_of(window)->selection() >= 0) {
            read_chosen(window, name);
            int empty;
            {
                ByteText found;
                WideText wide;
                find_profile_file(&found, name.chars(), kind_of(race))->to_wide(&wide);
                name.ref(&wide);
                empty = !name.buffer || !name.buffer->length;
                wide.destroy();
                found.destroy();
            }
            if (empty)
                LEAVE(0)
            look_up_text(&question, "translatePlayerDeletionQuestion");
            show_message_box(question.chars(), 4, 0, &g_delete_player_answer, g_looks[0xe8 / 4], 0, 0);
            LEAVE(0)
        }
        if ((id & 0xffffff1f) < 2U)
            break;
        if ((!param || param == CONTROL_NAME) && window->get_wide_text(CONTROL_NAME, &name)) {
            if (!name.buffer->length || name.own_char(0) == '#' || name.own_char(0) == '$' ||
                name.own_char(0) == '%' || name.own_char(0) == '@' ||
                name.find('<', -1) >= 0) {
                WideText wrong;
                wrong.init();
                look_up_text(&wrong, "translateInvalidCharactersInName");
                show_message_box(wrong.chars(), 0, 0, 0, g_looks[0xe8 / 4], 0, 0);
                wrong.destroy();
                LEAVE(0)
            }
            ByteText found;
            ByteText *there = find_profile_file(&found, name.chars(), kind_of(race));
            bool failed = (!there->buffer || !there->buffer->length
                ? create_profile(name.chars(), kind_of(race))
                : load_profile(name.chars(), kind_of(race))) == 0;
            found.destroy();
            if (failed)
                LEAVE(0)
        } else {
            if (param && param != CONTROL_PLAYERS || players_of(window)->selection() < 0)
                LEAVE(0)
            read_chosen(window, name);
        }
        if (!load_profile(name.chars(), kind_of(race)))
            LEAVE(0)
        break;
    case 1:
        g_delete_player_answer = -1;
        FUN_00551cf0(players_of(window), kind_of(race));
        if (players_of(window)->texts.count > 0)
            players_of(window)->select_line(0);
        break;
    case 0x113:
        if (g_delete_player_answer == IDYES) {
            read_chosen(window, name);
            int line = players_of(window)->selection();
            players_of(window)->remove_line(line);
            int empty;
            {
                ByteText found;
                ByteText *there = find_profile_file(&found, name.chars(), kind_of(race));
                file.ref(there);
                empty = !file.buffer->length;
                found.destroy();
            }
            if (empty)
                LEAVE(0)
            FUN_00553420(file.chars());
        }
        g_delete_player_answer = -1;
        break;
    case WM_LBUTTONDBLCLK:
        if (id == CONTROL_PLAYERS && players_of(window)->selection() >= 0) {
            read_chosen(window, name);
            if (load_profile(name.chars(), kind_of(race)))
                window->message(0, page_of(race), CONTROL_PLAYERS);
            LEAVE(0)
        }
        break;
    case 0x501:
        if (id == CONTROL_NAME && param == 1) {
            window->message(0, page_of(race), CONTROL_NAME);
            LEAVE(0)
        }
        break;
    }
    LEAVE(1)
}

// --- the files ---------------------------------------------------------------------

// A string resource, for a new string
static __forceinline void load(ByteText &string, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(g_instance, id, text, 255);
    string.make(text, length);
}

// The players of a kind added to a list, by the files there are: 0 if there
// are none
extern "C" int __stdcall FUN_00551cf0(ListControl *list, int kind)
{
    ByteText file;
    file.init();
    WideText name;
    name.init();
    ByteText pattern;
    load(pattern, 0x1b01);
    int search = g_index.find_first(pattern.chars(), &file);
    if (search < 0) {
        pattern.destroy();
        name.destroy();
        file.release();
        return 0;
    }
    do {
        ObjectStream stream;
        IndexedFile *opened = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
        stream.construct_on(opened ? opened->construct_opened(file.chars(), MODE_READ | 0x6000) : 0);
        int magic;
        int its_kind;
        read(&stream, magic);
        read(&stream, its_kind);
        if (stream.good() && magic == MAGIC_PLAYER && kind == its_kind) {
            read_wide_string(&stream, &name);
            if (name.buffer && name.buffer->length)
                list->add_last(name.chars());
        }
        stream.destruct_called();
    } while (!g_index.find_next(search, &file));
    g_index.find_close(search);
    pattern.destroy();
    name.destroy();
    file.release();
    return 1;
}

// A player's file, or the empty text
extern "C" ByteText *__stdcall find_profile_file(ByteText *out, const WCHAR *name, int kind)
{
    ByteText file;
    file.init();
    WideText its_name;
    its_name.init();
    ByteText pattern;
    load(pattern, 0x1b01);
    int search = g_index.find_first(pattern.chars(), &file);
    if (search >= 0) {
        do {
            ObjectStream stream;
            IndexedFile *opened = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
            stream.construct_on(opened ? opened->construct_opened(file.chars(), MODE_READ | 0x6000)
                                       : 0);
            int magic;
            int its_kind;
            read(&stream, magic);
            read(&stream, its_kind);
            read_wide_string(&stream, &its_name);
            if (stream.good() && magic == MAGIC_PLAYER && its_kind == kind && its_name.is(name)) {
                g_index.find_close(search);
                out->buffer = file.buffer;
                out->buffer->references++;
                stream.destruct_called();
                pattern.destroy();
                its_name.destroy();
                file.destroy();
                return out;
            }
            stream.destruct_called();
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
    }
    out->make(g_empty_text);
    pattern.destroy();
    its_name.destroy();
    file.release();
    return out;
}

// A string resource formatted
extern "C" void __cdecl format_resource(ByteText *out, unsigned id, ...)
{
    TAKE_ARGUMENTS(id)
    char text[256];
    ByteText format;
    format.init();
    unsigned length = LoadStringA(g_instance, id, text, 255);
    assign(format, text, length);
    out->format_list(format.chars(), ARGUMENTS_AFTER(id));
    format.release();
}

// A character a file's name can't have
static __forceinline int is_forbidden(ByteText &string, int i)
{
    return string.own_char(i) == '\\' || string.own_char(i) == '/' || string.own_char(i) == ':' ||
        string.own_char(i) == '*' || string.own_char(i) == '?' || string.own_char(i) == '"' ||
        string.own_char(i) == '<' || string.own_char(i) == '>' || string.own_char(i) == '|';
}

// A new player's file: the name as far as it can be one, the kind's
// extension, and a number if there's such a file already
extern "C" ByteText *__stdcall new_player_file_name(ByteText *out, const WCHAR *name, int kind)
{
    ByteText path;
    path.init();
    ByteText file;
    file.init();
    WideText extension;
    extension.init();
    ByteText base;
    {
        WideText wide;
        wide.make(name);
        ByteText bytes;
        wide.to_bytes(&bytes);
        base.copy(&bytes);
        bytes.destroy();
        wide.release();
    }
    if (!base.buffer->length)
        base.assign('_');
    for (int i = 0; i < (int)base.buffer->length; i++)
        if (is_forbidden(base, i))
            base.own_char(i) = '_';
    switch (kind) {
    case KIND_UCS:
        look_up_text(&extension, "translatePlayerNameExtensionUCS");
        break;
    case KIND_ED:
        look_up_text(&extension, "translatePlayerNameExtensionED");
        break;
    case KIND_LC:
        look_up_text(&extension, "translatePlayerNameExtensionLC");
        break;
    case KIND_SKIRMISH:
        look_up_text(&extension, "translatePlayerNameExtensionSkirmishNetwork");
        break;
    case KIND_EDITOR:
        format_resource(&path, 0x1b05, base.chars());
        g_index.stamp_of(path.chars());
        goto done;
    }
    {
        ByteText bytes;
        extension.to_bytes(&bytes);
        ByteText its_extension;
        its_extension.copy(&bytes);
        format_bytes(&file, DAT_00749110, base.chars(), its_extension.chars());
        its_extension.release();
        bytes.release();
    }
    format_resource(&path, 0x1b05, file.chars());
    if ((unsigned __int64)g_index.stamp_of(path.chars()) > 0) {
        int number = 1;
        do {
            ByteText bytes;
            extension.to_bytes(&bytes);
            ByteText its_extension;
            its_extension.copy(&bytes);
            format_bytes(&file, DAT_00749104, base.chars(), number, its_extension.chars());
            its_extension.release();
            bytes.destroy();
            number++;
            format_resource(&path, 0x1b05, file.chars());
        } while ((unsigned __int64)g_index.stamp_of(path.chars()) > 0);
    }
done:
    out->buffer = path.buffer;
    out->buffer->references++;
    base.destroy();
    extension.destroy();
    file.destroy();
    path.destroy();
    return out;
}

static __forceinline void check(Stream *stream, int done)
{
    if (!done)
        stream->status = 2;
}

// The arrays, by their vtables
static __forceinline void write(Stream *stream, ByteTextArrayInUse *list)
{
    check(stream, list->write(stream));
}
static __forceinline void load(Stream *stream, ByteTextArrayInUse *list)
{
    check(stream, list->read(stream));
}
static __forceinline void load(Stream *stream, ByteTextArray *list)
{
    check(stream, list->read(stream));
}
static __forceinline void write(Stream *stream, ByteTextArray *list)
{
    check(stream, list->write(stream));
}

// A text nobody has set yet
static __forceinline void write_empty(Stream *stream)
{
    ByteText empty;
    empty.init();
    write_text(stream, empty.chars());
    empty.release();
}

static __forceinline void remove_all(ByteTextArrayInUse &list)
{
    if (list.count > 0) {
        destruct_strings(list.elements, list.count);
        list.count = 0;
    }
}

// MFC's Add, of a string
static __forceinline void add(ByteTextArrayInUse &list, const ByteText &string)
{
    int index = list.count;
    if (index >= list.count)
        list.set_size(index + 1, -1, 1);
    list.elements[index].ref(&string);
}

// A new player's file written, with what a game starts with: 1, or 0 if
// there's one of the name, or it can't be
extern "C" int __stdcall create_profile(const WCHAR *name, int kind)
{
    ByteText pattern;
    load(pattern, 0x1b01);
    if (kind == KIND_UCS)
        g_look_scheme.assign("InterfaceUCSsolid");
    else if (kind == KIND_ED)
        g_look_scheme.assign("InterfaceEDsolid");
    else if (kind == KIND_LC)
        g_look_scheme.assign("InterfaceLC");
    else
        g_look_scheme.assign("InterfaceEDsolid");
    if (kind == KIND_SKIRMISH) {
        g_most_messages = 8;
        g_message_ticks = 20;
    } else {
        g_most_messages = 1;
        g_message_ticks = 8;
    }
    {
        ByteText found;
        bool is_there = find_profile_file(&found, name, kind)->is_empty() == 0;
        found.release();
        if (is_there) {
            pattern.release();
            return 0;
        }
    }
    ObjectStream stream;
    IndexedFile *opened = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    stream.construct_on(opened ? opened->construct_opened(
        text(new_player_file_name(TEMPORARY(Text()), name, kind))->chars(), MODE_WRITE | 0x6000) : 0);
    write(&stream, MAGIC_PLAYER);
    write(&stream, kind);
    write_text(&stream, name);
    write_empty(&stream);
    write_empty(&stream);
    for (ProductionRecordArray *records = g_race_production_records; records < &g_race_production_records[3];
         records++)
        check(&stream, records->write(&stream));
    remove_all(g_film_names);
    if (kind >= KIND_UCS && kind <= KIND_LC) {
        ADDRESS_FIELD(const char) *video = (ADDRESS_FIELD(const char) *)g_parameters.values(
            (g_parameters.FUN_004ba710(0x10) & 0xffff0000) + kind);
        if (video && *video && find_file_stamp(0x1701, g_empty_text, *video)) {
            ByteText made;
            made.make(*video);
            add(g_film_names, made);
            made.release();
        }
    }
    write(&stream, &g_film_names);
    load_profile(g_empty_wide_text, kind);
    write_options(&stream);
    if (kind == KIND_SKIRMISH) {
        GUID none = g_no_guid;
        stream.write(&none, sizeof none);
        write_empty(&stream);
        write(&stream, -1);
        write(&stream, -1);
        {
            ByteTextArray list;
            write(&stream, list.construct_called());
            list.destruct();
        }
        {
            ByteTextArray list;
            write(&stream, list.construct_called());
            list.destruct();
        }
    }
    int done = stream.good();
    stream.destruct_called();
    pattern.release();
    return done;
}

// A player's file read, who then is the one playing: 1, or 0
extern "C" int __stdcall load_profile(const WCHAR *name, int kind)
{
    ByteText file;
    int empty;
    {
        ByteText none;
        none.init();
        ByteText found;
        ByteText *there = find_profile_file(&found, name, kind);
        none.release();
        file.copy(there);
        empty = !file.buffer->length;
        found.release();
    }
    if (!empty) {
        ObjectStream stream;
        IndexedFile *opened = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
        stream.construct_on(opened ? opened->construct_opened(file.chars(), MODE_READ | 0x6000) : 0);
        int magic;
        read(&stream, magic);
        read(&stream, g_profile_kind);
        read_wide_string(&stream, &g_default_computer_name);
        read_string(&stream, &g_player_name_bytes);
        read_string(&stream, &DAT_00789da4);
        ProductionRecordArray *records;
        for (records = g_race_production_records; records < &g_race_production_records[3]; records++)
            records->set_size(0, -1, 1);
        for (records = g_race_production_records; records < &g_race_production_records[3]; records++)
            check(&stream, records->read(&stream));
        remove_all(g_film_names);
        load(&stream, &g_film_names);
        FUN_004080b0(&stream);
        if (stream.good()) {
            if (kind == KIND_SKIRMISH) {
                g_last_skirmish_choices.set_size(0, -1, 1);
                g_recent_saves.set_size(0, -1, 1);
                stream.read(&DAT_00789d40, sizeof DAT_00789d40);
                if (stream.good()) {
                    read_string(&stream, &DAT_00789d08);
                    read(&stream, LSDAT_007aaef0);
                    read(&stream, LSDAT_007aaeec);
                    load(&stream, &g_last_skirmish_choices);
                    load(&stream, &g_recent_saves);
                } else {
                    // a file from before there was more to a skirmish's player
                    DAT_00789d40 = g_no_guid;
                    ByteText none;
                    none.init();
                    DAT_00789d08.ref(&none);
                    none.release();
                    LSDAT_007aaef0 = -1;
                    LSDAT_007aaeec = -1;
                    {
                        ByteTextArray list;
                        g_last_skirmish_choices.assign(list.construct_called());
                        list.destruct();
                    }
                    {
                        ByteTextArray list;
                        g_recent_saves.assign(list.construct_called());
                        list.destruct();
                    }
                }
            }
            {
                ByteText part;
                DAT_00789dac.ref(file.left(&part, file.find_last('\\', -1) + 1));
                part.release();
            }
            if (g_look_scheme.is("Interface") || g_look_scheme.is(g_empty_text))
                g_look_scheme.assign("InterfaceEDsolid");
            stream.destruct_called();
            file.release();
            return 1;
        }
        stream.destruct_called();
    }
    file.release();
    return 0;
}

// The index's data directory, given by value
static __forceinline ByteText *data_directory(ByteText *out)
{
    out->buffer = g_data_directory.buffer;
    out->buffer->references++;
    return out;
}

// A player's directory deleted, with all that's in it: 0 if there's none
extern "C" int __stdcall FUN_00553420(const char *file)
{
    ByteText directory;
    {
        directory.make(file);
        ByteText part;
        directory.ref(directory.left(&part, directory.find_last('\\', -1) + 1));
        part.release();
    }
    WIN32_FIND_DATAA found;
    HANDLE find;
    bool failed;
    {
        ByteText data;
        ByteText path;
        ByteText pattern;
        find = FindFirstFileA(join_byte_texts(&pattern, join_strings(&path, data_directory(&data),
                                                                 &directory),
                                              DAT_0074919c)->chars(), &found);
        failed = find == INVALID_HANDLE_VALUE;
        pattern.destroy();
        path.destroy();
        data.release();
    }
    if (failed) {
        directory.release();
        return 0;
    }
    do {
        if (_stricmp(found.cFileName, DAT_00749198) && _stricmp(found.cFileName, DAT_00749194)) {
            {
                ByteText data;
                ByteText path;
                ByteText full;
                DeleteFileA(join_byte_texts(&full, join_strings(&path, data_directory(&data),
                                                            &directory),
                                            found.cFileName)->chars());
                full.destroy();
                path.destroy();
                data.release();
            }
            ByteText its_name;
            g_index.remove_file(
                join_byte_texts(&its_name, &directory, found.cFileName)->chars());
            its_name.destroy();
        }
    } while (FindNextFileA(find, &found));
    FindClose(find);
    {
        ByteText data;
        ByteText path;
        RemoveDirectoryA(join_strings(&path, data_directory(&data), &directory)->chars());
        path.destroy();
        data.release();
    }
    directory.release();
    return 1;
}

// The player's file written again: 1, or 0
extern "C" int write_player_file()
{
    ByteText file;
    file.init();
    if (g_profile_kind == KIND_NONE) {
        file.release();
        return 0;
    }
    int empty;
    {
        ByteText found;
        file.ref(find_profile_file(&found, g_default_computer_name.chars(), g_profile_kind));
        empty = !file.buffer->length;
        found.destroy();
    }
    if (empty) {
        file.release();
        return 0;
    }
    ObjectStream stream;
    IndexedFile *opened = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    stream.construct_on(opened ? opened->construct_opened(file.chars(), MODE_WRITE | 0x6000) : 0);
    write(&stream, MAGIC_PLAYER);
    write(&stream, g_profile_kind);
    write_text(&stream, g_default_computer_name.chars());
    write_text(&stream, g_player_name_bytes.chars());
    write_text(&stream, DAT_00789da4.chars());
    for (ProductionRecordArray *records = g_race_production_records; records < &g_race_production_records[3];
         records++)
        check(&stream, records->write(&stream));
    write(&stream, &g_film_names);
    write_options(&stream);
    if (g_profile_kind == KIND_SKIRMISH) {
        stream.write(&DAT_00789d40, sizeof DAT_00789d40);
        write_text(&stream, DAT_00789d08.chars());
        write(&stream, LSDAT_007aaef0);
        write(&stream, LSDAT_007aaeec);
        write(&stream, &g_last_skirmish_choices);
        write(&stream, &g_recent_saves);
    }
    int done = stream.good();
    stream.destruct_called();
    file.release();
    return done;
}

// --- the lists ---------------------------------------------------------------------

// A text put first in a list, and the last of the others that isn't the same
// taken out: whether there was one
static __forceinline int put_first(ByteTextArray &list, const char *text)
{
    list.insert_at(0, text, 1);
    int i;
    for (i = list.count - 1; i > 0; i--)
        if (_stricmp(list.elements[i].chars(), text)) {
            if (i > 0) {
                int move = list.count - i - 1;
                destruct_strings(&list.elements[i], 1);
                if (move)
                    memcpy(&list.elements[i], &list.elements[i + 1], move * sizeof *list.elements);
                list.count--;
            }
            break;
        }
    return i > 0;
}

extern "C" int __stdcall FUN_00553ae0(const char *text)
{
    return put_first(g_last_skirmish_choices, text);
}

extern "C" int __stdcall FUN_00553c60(const char *text)
{
    return put_first(g_recent_saves, text);
}

// A video's place among those seen, one not seen yet put last and the
// player's file written
extern "C" int __stdcall FUN_00553de0(const ByteText *name)
{
    int count = g_film_names.count;
    for (int i = 0; i < count; i++)
        if (name->is(g_film_names.elements[i].chars()))
            return i;
    ByteText made;
    made.copy(name);
    add(g_film_names, made);
    made.release();
    write_player_file();
    return count;
}
