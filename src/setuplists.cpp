// What the page a game is set up on lists (src/gamesetup.h): the computer
// players' scripts, the game's kinds and the maps, found by their names in
// the index.
#include <windows.h>
#include <string.h>
#include "setuppage.h"
#include "collection.h"
#include "landfile.h"
#include "names.h"
#include "turnflags.h"

extern "C" int g_turn_flags;            // bits: 20 the player's name is of bytes
extern "C" ByteText DAT_00789da8;       // that name, of bytes
extern "C" WideText DAT_00789db4;           // and of UTF-16
extern "C" const char g_empty_text[];   // an empty text
extern "C" const char DAT_007455b4[];   // the pattern of any name
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);
extern "C" void __cdecl FUN_00407fa0(WideText *out, const char *key, ...);

// The resources' names of what's looked for
enum {
    NAMES_MAPS = 0x1302,
    IDS_KNOWN_KINDS = 0x1406,
    NAMES_SESSION_KINDS = 0x1803,       // the game's kinds, of a session
    NAMES_KINDS = 0x1804,               // and without one
    NAMES_PLAYERS = 0x1806
};

enum { VALUE_KIND = 14 };               // the value the index has for a kind's script

// MFC's InsertAt, of one string and of one id
template <class T, class S>
static __forceinline void insert_text(T &array, int index, const S &text)
{
    int size = array.count;
    if (index >= size) {
        array.FUN_004095a0(index + 1, -1, 1);
    } else {
        array.FUN_004095a0(size + 1, -1, 1);
        destruct_strings(&array.elements[size], 1);
        FUN_0071eb10(&array.elements[index + 1], &array.elements[index],
                     (size - index) * sizeof *array.elements);
        construct_strings(&array.elements[index], 1);
    }
    array.elements[index].ref(&text);
}

static __forceinline void insert_line(WideTextArray &array, int index, const WCHAR *text)
{
    int size = array.count;
    if (index >= size) {
        array.set_size(index + 1, -1, 1);
    } else {
        array.set_size(size + 1, -1, 1);
        destruct_strings(&array.elements[size], 1);
        FUN_0071eb10(&array.elements[index + 1], &array.elements[index],
                     (size - index) * sizeof *array.elements);
        construct_strings(&array.elements[index], 1);
    }
    array.elements[index].assign(text);
}

static __forceinline void insert_id(IdArray &array, int index, const GUID &id)
{
    int size = array.count;
    if (index >= size) {
        array.FUN_004741c0(index + 1, -1, 1);
    } else {
        array.FUN_004741c0(size + 1, -1, 1);
        FUN_0071eb10(&array.elements[index + 1], &array.elements[index],
                     (size - index) * sizeof *array.elements);
        memset(&array.elements[index], 0, sizeof *array.elements);
    }
    array.elements[index] = id;
}

// A line at the end
static __forceinline void add_line(WideTextArray &lines, const WCHAR *text)
{
    int index = lines.count;
    lines.set_size(index + 1, -1, 1);
    lines.elements[index].assign(text);
}

// The player's name, at the end
static __forceinline void add_player(WideTextArray &lines)
{
    WideText name;
    if (g_turn_flags & TURNS_LOBBY) {
        ByteText bytes;
        bytes.copy(&DAT_00789da8);
        WideText wide;
        bytes.to_wide(&wide);
        name.copy(&wide);
        add_line(lines, name.buffer->text);
        name.release();
        wide.release();
        wide.buffer = 0;
        bytes.release();
    } else {
        name.copy(&DAT_00789db4);
        add_line(lines, name.buffer->text);
        name.release();
    }
}

// The name the index has for a file, or 0
static __forceinline const char *title_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return 0;
    }
    const char *title = entry.entry_name.buffer->text;
    entry.destruct();
    return title;
}

// A path's file name without its extension, as a text; the name itself, with
// it, in name
static __forceinline void take_name(const ByteText &path, int slash, ByteText *name, WideText *text)
{
    ByteText part;
    name->ref(((ByteText &)path).right(&part, path.buffer->length - slash - 1));
    part.release();
    part.buffer = 0;
    WideText wide;
    ByteText bare;
    text->ref(name->left(&bare, name->find('.', -1))->to_wide(&wide));
    wide.release();
    wide.buffer = 0;
    bare.release();
    bare.buffer = 0;
}

// The paths' array, which is resized as a string array
struct PathArray : public Class_00730a00 {
    __forceinline void FUN_004095a0(int size, int grow, int release)
    {
        ((Class_007309e0 *)this)->set_size(size, grow, release);
    }
};

// Where a path goes among the sorted ones
template <class T>
static __forceinline int sorted_place(const T &paths, const ByteText &path)
{
    int i;
    for (i = 0; i < paths.count; i++)
        if (_stricmp(path.buffer->text, paths.elements[i].buffer->text) < 0)
            break;
    return i;
}

// The maps by their names in the player's code page, the least of what's left put
// first again and again; and shown
static __forceinline void show_sorted_maps(GameSetup *setup, Dialog *page, WideTextArray &maps)
{
    ByteText least;
    least.init();
    ByteText other;
    other.init();
    int count = maps.count;
    for (int i = 0; i < count - 1; i++) {
        {
            ByteText bytes;
            least.ref(maps.elements[i].to_bytes(&bytes));
            bytes.release();
        }
        int found = -1;
        for (int j = i + 1; j < count; j++) {
            {
                ByteText bytes;
                other.ref(maps.elements[j].to_bytes(&bytes));
                bytes.release();
            }
            if (strcmp(other.buffer->text, least.buffer->text) < 0) {
                least.ref(&other);
                found = j;
            }
        }
        if (found != -1) {
            {
                ByteText bytes;
                other.ref(maps.elements[i].to_bytes(&bytes));
                bytes.release();
            }
            maps.elements[i].ref(&maps.elements[found]);
            {
                WideText wide;
                maps.elements[found].ref(other.to_wide(&wide));
                wide.release();
            }
            GUID id = setup->field_e8.elements[i];
            setup->field_e8.elements[i] = setup->field_e8.elements[found];
            setup->field_e8.elements[found] = id;
        }
    }
    ((ListControl *)page->control(MAPS_ID))->FUN_00635070((LSClass_00759cf0 *)&maps);
    other.release();
    least.release();
}

// The maps for two players or more
static __forceinline void list_maps(GameSetup *setup, ByteText &path, ByteText &name,
                                    WideText &text, int search, WideTextArray &maps,
                                    Type_00568f70 &header)
{
    do {
        if (path.find('!', -1) >= 0)
            continue;
        GUID id = file_id(path.buffer->text, false);
        if (!FUN_005602e0(&id, &header, 0) || header.header.FUN_00568b50() < 2)
            continue;
        name.assign(header.field_a4.buffer->text);
        if (!name.buffer->length)
            take_name(path, path.find('\\', -1), &path, &text);
        else
            look_up_text(&text, name.buffer->text);
        add_line(maps, text.buffer->text);
        int index = setup->field_e8.count;
        setup->field_e8.FUN_004741c0(index + 1, -1, 1);
        setup->field_e8.elements[index] = id;
    } while (!g_index.find_next(search, &path));
    g_index.find_close(search);
}

// The kinds of games, those of a player's own marked as such
static __forceinline void list_kinds(GameSetup *setup, PathArray &paths,
                                     LSClass_0074facc &titles, ByteText &path, ByteText &name,
                                     WideText &text, int search)
{
    do {
        if (value_of(path.buffer->text) != VALUE_KIND)
            continue;
        name.assign(title_of(path.buffer->text));
        GUID id = *id_in_index(path.buffer->text);
        if (!name.buffer->length)
            take_name(path, path.find_last('\\', -1), &path, &text);
        else
            look_up_text(&text, name.buffer->text);
        int i;
        for (i = 0; i < setup->field_110.count; i++)
            if (setup->field_110.elements[i] == id)
                break;
        if (i >= setup->field_110.count) {
            Text marked;
            FUN_00407fa0(&marked, "translateUserGameTypeFormat", text.buffer->text);
            text.ref(&marked);
        }
        i = sorted_place(paths, path);
        insert_text(paths, i, path);
        insert_text(titles, i, text);
        insert_id(setup->field_fc, i, id);
    } while (!g_index.find_next(search, &path));
    g_index.find_close(search);
}

// The computer's players, by their scripts' files
static __forceinline void list_computers(GameSetup *setup, PathArray &paths, ByteText &path,
                                         ByteText &name, WideText &text, int first, int search)
{
    do {
        name.assign(title_of(path.buffer->text));
        GUID id = *id_in_index(path.buffer->text);
        if (!name.buffer->length)
            take_name(path, path.find_last('\\', -1), &name, &text);
        else
            look_up_text(&text, name.buffer->text);
        int i = sorted_place(paths, path);
        insert_text(paths, i, path);
        insert_line(setup->field_224, first + i, text.buffer->text);
        insert_id(setup->field_138, i, id);
        setup->field_308++;
    } while (!g_index.find_next(search, &path));
    g_index.find_close(search);
}

// The lines above them: none, or a place that's closed, and the player's own
static __forceinline void list_first_lines(GameSetup *setup, int session, WideText &text)
{
    look_up_text(&text, "translateInterfacePlayerNone");
    add_line(setup->field_224, text.buffer->text);
    if (session) {
        look_up_text(&text, "translateMultiplayerSlotClosed");
        add_line(setup->field_224, text.buffer->text);
        add_player(setup->field_224);
    }
}

// The first kind's script begun, and the choices it has shown
static __forceinline void show_first_script(GameSetup *setup, Dialog *page)
{
    Type_006ce670_0 nobody;
    nobody.player = 0;
    setup->game_script = start_script_copy(setup->field_e0.field_0, nobody);
    call_script_handler(setup->game_script, 2);
    int shown = 0;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
        if (!has_choice(setup->game_script, slot))
            continue;
        box(page, CHOICE_TITLES_ID + shown)->set_shown(5);
        box(page, CHOICES_ID + shown)->set_shown(5);
        show_choice(page, setup->game_script, slot, shown);
        shown++;
    }
}

int GameSetup::FUN_0063d070(Dialog *page, int session)
{
    PathArray paths;                    // what's found, sorted
    paths.construct();
    LSClass_0074facc titles;
    titles.construct();
    WideTextArray races;
    races.LS_00718670();
    int result = 0;
    ByteText pattern;
    pattern.init();
    ByteText path;
    path.init();
    ByteText name;
    name.init();
    WideText text;
    text.buffer = 0;
    text.init();

    // The players' lines: none, or a place that's closed, the scripts', and
    // the player's own
    list_first_lines(this, session, text);
    int first = field_224.count;
    field_308 = 0;
    int search;
    {
        ByteText made;
        pattern.ref(resource_name(&made, NAMES_PLAYERS, g_empty_text, DAT_007455b4));
        search = g_index.find_first(pattern.buffer->text, &path);
        made.release();
    }
    if (search < 0)
        goto end;
    list_computers(this, paths, path, name, text, first, search);
    if (!session)
        add_player(field_224);

    // The game's kinds: those of the game's own list are named as they are
    {
        ByteText made;
        pattern.ref(resource_name(&made, session ? NAMES_SESSION_KINDS : NAMES_KINDS, g_empty_text,
                                  DAT_007455b4));
        made.release();
    }
    read_ids(IDS_KNOWN_KINDS);
    titles.FUN_004095a0(0, -1, 1);
    paths.FUN_004095a0(0, -1, 1);
    search = g_index.find_first(pattern.buffer->text, &path);
    if (search < 0)
        goto end;
    list_kinds(this, paths, titles, path, name, text, search);
    {
        for (int i = 0; i < titles.count; i++) {
            const WCHAR *title = titles.elements[i].buffer->text;
            box(page, KINDS_ID)->list->add_last(title);
        }
    }
    if (!field_fc.count)
        goto end;
    box(page, KINDS_ID)->select_line(0);

    {
        WideText list;
        list.buffer = 0;
        look_up_text(&list, "translateInterfaceRaces");
        const WCHAR *parts = list.buffer->text;
        races.set_size(0, -1, 1);
        races.LS_00718370(0, parts, ';');
        list.release();
    }
    {
        for (int i = 0; i < PLACES; i++) {
            box(page, RACES_ID + i)->list->FUN_00635070((LSClass_00759cf0 *)&races);
            box(page, PLAYERS_ID + i)->list->FUN_00635070((LSClass_00759cf0 *)&field_224);
        }
    }

    // The first kind's script, and its choices
    {
        ByteText file;
        g_index.name_of_id(&file, field_fc.elements);
        field_e0.take(load_script_by_path(file.buffer->text));
        file.release();
    }
    if (field_e0.field_0)
        show_first_script(this, page);
    memset(place_owners, 0, sizeof place_owners);

    // The maps for two players or more, by their names
    field_4.empty();
    field_4.make_buckets(113);
    {
        WideTextArray maps;
        maps.LS_00718670();
        Type_00568f70 header;
        header.construct();
        {
            ByteText made;
            pattern.ref(resource_name(&made, NAMES_MAPS, g_empty_text, DAT_007455b4));
            search = g_index.find_first(pattern.buffer->text, &path);
            made.release();
        }
        if (search >= 0) {
            list_maps(this, path, name, text, search, maps, header);
            show_sorted_maps(this, page, maps);
            result = 1;
        }
        header.field_b8.release();
        header.field_a4.release();
        header.header.field_0.release();
        maps.destruct();
    }
end:
    text.release();
    name.release();
    path.release();
    pattern.release();
    races.destruct();
    titles.destruct();
    paths.destruct();
    return result;
}
