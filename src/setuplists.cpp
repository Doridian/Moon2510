// What the page a game is set up on lists (src/gamesetup.h): the computer
// players' scripts, the game's kinds and the maps, found by their names in
// the index.
#include <windows.h>
#include <string.h>
#include "setuppage.h"
#include "collection.h"
#include "landfile.h"
#include "names.h"

extern "C" int DAT_00a3ea10;            // bits: 20 the player's name is of bytes
extern "C" Type_006fe590 DAT_00789da8;  // that name, of bytes
extern "C" LSType_00715ff0 DAT_00789db4;    // and of UTF-16
extern "C" const char DAT_00759e7c[];   // an empty text
extern "C" const char DAT_007455b4[];   // the pattern of any name
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version);
extern "C" void __cdecl FUN_00407fa0(LSType_00715ff0 *out, const char *key, ...);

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
    int size = array.field_8;
    if (index >= size) {
        array.FUN_004095a0(index + 1, -1, 1);
    } else {
        array.FUN_004095a0(size + 1, -1, 1);
        FUN_006ffd10(&array.field_4[size], 1);
        FUN_0071eb10(&array.field_4[index + 1], &array.field_4[index],
                     (size - index) * sizeof *array.field_4);
        FUN_006ffcf0(&array.field_4[index], 1);
    }
    array.field_4[index].ref(&text);
}

static __forceinline void insert_line(LSClass_00751158 &array, int index, const WCHAR *text)
{
    int size = array.field_8;
    if (index >= size) {
        array.FUN_004095a0(index + 1, -1, 1);
    } else {
        array.FUN_004095a0(size + 1, -1, 1);
        FUN_006ffd10(&array.field_4[size], 1);
        FUN_0071eb10(&array.field_4[index + 1], &array.field_4[index],
                     (size - index) * sizeof *array.field_4);
        FUN_006ffcf0(&array.field_4[index], 1);
    }
    array.field_4[index].assign(text);
}

static __forceinline void insert_id(Class_007309d0 &array, int index, const GUID &id)
{
    int size = array.field_8;
    if (index >= size) {
        array.FUN_004741c0(index + 1, -1, 1);
    } else {
        array.FUN_004741c0(size + 1, -1, 1);
        FUN_0071eb10(&array.field_4[index + 1], &array.field_4[index],
                     (size - index) * sizeof *array.field_4);
        memset(&array.field_4[index], 0, sizeof *array.field_4);
    }
    array.field_4[index] = id;
}

// A line at the end
static __forceinline void add_line(LSClass_00751158 &lines, const WCHAR *text)
{
    int index = lines.field_8;
    lines.FUN_004095a0(index + 1, -1, 1);
    lines.field_4[index].assign(text);
}

// The player's name, at the end
static __forceinline void add_player(LSClass_00751158 &lines)
{
    LSType_00715ff0 name;
    if (DAT_00a3ea10 & 0x100000) {
        Type_006fe590 bytes;
        bytes.copy(&DAT_00789da8);
        LSType_00715ff0 wide;
        bytes.LS_00717dd0(&wide);
        name.copy(&wide);
        add_line(lines, name.field_0->field_c);
        name.release();
        wide.release();
        wide.field_0 = 0;
        bytes.release();
    } else {
        name.copy(&DAT_00789db4);
        add_line(lines, name.field_0->field_c);
        name.release();
    }
}

// The name the index has for a file, or 0
static __forceinline const char *title_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        entry.FUN_00408670();
        return 0;
    }
    const char *title = entry.field_c.field_0->field_c;
    entry.FUN_00408670();
    return title;
}

static __forceinline const GUID *id_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        entry.FUN_00408670();
        return &DAT_00730960;
    }
    const GUID *id = entry.field_14 ? &entry.field_14->field_8 : &DAT_00730960;
    entry.FUN_00408670();
    return id;
}

// A path's file name without its extension, as a text; the name itself, with
// it, in name
static __forceinline void take_name(const Type_006fe590 &path, int slash, Type_006fe590 *name,
                                    LSType_00715ff0 *text)
{
    Type_006fe590 part;
    name->ref(((Type_006fe590 &)path).FUN_006ff4c0(&part, path.field_0->field_8 - slash - 1));
    part.release();
    part.field_0 = 0;
    LSType_00715ff0 wide;
    Type_006fe590 bare;
    text->ref(name->FUN_006ff440(&bare, name->FUN_006ff540('.', -1))->LS_00717dd0(&wide));
    wide.release();
    wide.field_0 = 0;
    bare.release();
    bare.field_0 = 0;
}

// The paths' array, which is resized as a string array
struct PathArray : public Class_00730a00 {
    __forceinline void FUN_004095a0(int size, int grow, int release)
    {
        ((Class_007309e0 *)this)->FUN_004095a0(size, grow, release);
    }
};

// Where a path goes among the sorted ones
template <class T>
static __forceinline int sorted_place(const T &paths, const Type_006fe590 &path)
{
    int i;
    for (i = 0; i < paths.field_8; i++)
        if (_stricmp(path.field_0->field_c, paths.field_4[i].field_0->field_c) < 0)
            break;
    return i;
}

int Type_00644e90::FUN_0063d070(Class_0073b1bc *page, int session)
{
    PathArray paths;                    // what's found, sorted
    paths.construct();
    LSClass_0074facc titles;
    titles.construct();
    LSClass_00751158 races;
    races.LS_00718670();
    int result = 0;
    Type_006fe590 pattern;
    pattern.init();
    Type_006fe590 path;
    path.init();
    Type_006fe590 name;
    name.init();
    LSType_00715ff0 text;
    text.field_0 = 0;
    text.init();

    // The players' lines: none, or a place that's closed, the scripts', and
    // the player's own
    look_up_text(&text, "translateInterfacePlayerNone");
    add_line(field_224, text.field_0->field_c);
    if (session) {
        look_up_text(&text, "translateMultiplayerSlotClosed");
        add_line(field_224, text.field_0->field_c);
        add_player(field_224);
    }
    int first = field_224.field_8;
    field_308 = 0;
    int search;
    {
        Type_006fe590 made;
        pattern.ref(FUN_00462c40(&made, NAMES_PLAYERS, DAT_00759e7c, DAT_007455b4));
        search = DAT_00759f58.FUN_006fcd00(pattern.field_0->field_c, &path);
        made.release();
    }
    if (search < 0)
        goto end;
    do {
        name.assign(title_of(path.field_0->field_c));
        GUID id = *id_of(path.field_0->field_c);
        if (!name.field_0->field_8)
            take_name(path, path.FUN_006ff580('\\', -1), &name, &text);
        else
            look_up_text(&text, name.field_0->field_c);
        int i = sorted_place(paths, path);
        insert_text(paths, i, path);
        insert_line(field_224, first + i, text.field_0->field_c);
        insert_id(field_138, i, id);
        field_308++;
    } while (!DAT_00759f58.FUN_006fd0b0(search, &path));
    DAT_00759f58.FUN_006fd2d0(search);
    if (!session)
        add_player(field_224);

    // The game's kinds: those of the game's own list are named as they are
    {
        Type_006fe590 made;
        pattern.ref(FUN_00462c40(&made, session ? NAMES_SESSION_KINDS : NAMES_KINDS, DAT_00759e7c,
                                 DAT_007455b4));
        made.release();
    }
    FUN_0064bb60(IDS_KNOWN_KINDS);
    titles.FUN_004095a0(0, -1, 1);
    paths.FUN_004095a0(0, -1, 1);
    search = DAT_00759f58.FUN_006fcd00(pattern.field_0->field_c, &path);
    if (search < 0)
        goto end;
    do {
        if (value_of(path.field_0->field_c) != VALUE_KIND)
            continue;
        name.assign(title_of(path.field_0->field_c));
        GUID id = *id_of(path.field_0->field_c);
        if (!name.field_0->field_8)
            take_name(path, path.FUN_006ff580('\\', -1), &path, &text);
        else
            look_up_text(&text, name.field_0->field_c);
        int i;
        for (i = 0; i < field_110.field_8; i++)
            if (field_110.field_4[i] == id)
                break;
        if (i >= field_110.field_8) {
            Text marked;
            FUN_00407fa0(&marked, "translateUserGameTypeFormat", text.field_0->field_c);
            text.ref(&marked);
        }
        i = sorted_place(paths, path);
        insert_text(paths, i, path);
        insert_text(titles, i, text);
        insert_id(field_fc, i, id);
    } while (!DAT_00759f58.FUN_006fd0b0(search, &path));
    DAT_00759f58.FUN_006fd2d0(search);
    {
        for (int i = 0; i < titles.field_8; i++) {
            const WCHAR *title = titles.field_4[i].field_0->field_c;
            box(page, KINDS_ID)->field_6c->add_last(title);
        }
    }
    if (!field_fc.field_8)
        goto end;
    box(page, KINDS_ID)->FUN_006391b0(0);

    {
        LSType_00715ff0 list;
        list.field_0 = 0;
        look_up_text(&list, "translateInterfaceRaces");
        const WCHAR *parts = list.field_0->field_c;
        races.FUN_004095a0(0, -1, 1);
        races.LS_00718370(0, parts, ';');
        list.release();
    }
    {
        for (int i = 0; i < PLACES; i++) {
            box(page, RACES_ID + i)->field_6c->FUN_00635070((LSClass_00759cf0 *)&races);
            box(page, PLAYERS_ID + i)->field_6c->FUN_00635070((LSClass_00759cf0 *)&field_224);
        }
    }

    // The first kind's script, and its choices
    {
        Type_006fe590 file;
        DAT_00759f58.FUN_006f7a70(&file, field_fc.field_4);
        field_e0.take(FUN_006cf060(file.field_0->field_c));
        file.release();
    }
    if (field_e0.field_0) {
        Type_006ce670_0 nobody;
        nobody.player = 0;
        field_e4 = FUN_006ce670(field_e0.field_0, nobody);
        FUN_006ce230(field_e4, 2);
        int shown = 0;
        for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++) {
            if (!has_choice(field_e4, slot))
                continue;
            box(page, CHOICE_TITLES_ID + shown)->FUN_0062b3e0(5);
            box(page, CHOICES_ID + shown)->FUN_0062b3e0(5);
            show_choice(page, field_e4, slot, shown);
            shown++;
        }
    }
    memset(field_290, 0, sizeof field_290);

    // The maps for two players or more, by their names
    field_4.empty();
    field_4.make_buckets(113);
    {
        LSClass_00751158 maps;
        maps.LS_00718670();
        Type_00568f70 header;
        header.FUN_00568f70();
        {
            Type_006fe590 made;
            pattern.ref(FUN_00462c40(&made, NAMES_MAPS, DAT_00759e7c, DAT_007455b4));
            search = DAT_00759f58.FUN_006fcd00(pattern.field_0->field_c, &path);
            made.release();
        }
        if (search >= 0) {
            do {
                if (path.FUN_006ff540('!', -1) >= 0)
                    continue;
                GUID id = file_id(path.field_0->field_c, false);
                if (!FUN_005602e0(&id, &header, 0) || header.field_0.FUN_00568b50() < 2)
                    continue;
                name.assign(header.field_a4.field_0->field_c);
                if (!name.field_0->field_8)
                    take_name(path, path.FUN_006ff540('\\', -1), &path, &text);
                else
                    look_up_text(&text, name.field_0->field_c);
                add_line(maps, text.field_0->field_c);
                int index = field_e8.field_8;
                field_e8.FUN_004741c0(index + 1, -1, 1);
                field_e8.field_4[index] = id;
            } while (!DAT_00759f58.FUN_006fd0b0(search, &path));
            DAT_00759f58.FUN_006fd2d0(search);

            Type_006fe590 least;
            least.init();
            Type_006fe590 other;
            other.init();
            int count = maps.field_8;
            for (int i = 0; i < count - 1; i++) {
                {
                    Type_006fe590 bytes;
                    least.ref(maps.field_4[i].LS_00717cd0(&bytes));
                    bytes.release();
                }
                int found = -1;
                for (int j = i + 1; j < count; j++) {
                    {
                        Type_006fe590 bytes;
                        other.ref(maps.field_4[j].LS_00717cd0(&bytes));
                        bytes.release();
                    }
                    if (strcmp(other.field_0->field_c, least.field_0->field_c) < 0) {
                        least.ref(&other);
                        found = j;
                    }
                }
                if (found != -1) {
                    {
                        Type_006fe590 bytes;
                        other.ref(maps.field_4[i].LS_00717cd0(&bytes));
                        bytes.release();
                    }
                    maps.field_4[i].ref(&maps.field_4[found]);
                    {
                        LSType_00715ff0 wide;
                        maps.field_4[found].ref(other.LS_00717dd0(&wide));
                        wide.release();
                    }
                    GUID id = field_e8.field_4[i];
                    field_e8.field_4[i] = field_e8.field_4[found];
                    field_e8.field_4[found] = id;
                }
            }
            ((Class_0073b8b0 *)page->FUN_0062a140(MAPS_ID))->FUN_00635070((LSClass_00759cf0 *)&maps);
            other.release();
            least.release();
            result = 1;
        }
        header.field_b8.release();
        header.field_a4.release();
        header.field_0.field_0.release();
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
