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

extern "C" LSType_00715ff0 DAT_00789db4;    // the player's name,
extern "C" Type_006fe590 DAT_00789db0;      // the looks' scheme of the player's kind,
extern "C" Type_006fe590 DAT_00789da8;      // and two texts that are saved with them
extern "C" Type_006fe590 DAT_00789da4;
extern "C" Class_0073d17c DAT_00789d28;     // a skirmish's lists of what was last chosen, the
extern "C" Class_0073d17c DAT_00789d10;     // latest first
extern "C" Type_006fe590 DAT_00789d08;      // and its text, id and two numbers
extern "C" GUID DAT_00789d40;
extern "C" int LSDAT_007aaef0;
extern "C" int LSDAT_007aaeec;
extern "C" Class_00735110 DAT_00789d68[3];  // the races' production records
extern "C" Class_007309e0 DAT_00789d50;     // the videos seen
extern "C" Type_00752078 DAT_00752078;       // the page shown, and the race it's for
extern "C" HINSTANCE DAT_00a6a104;
extern "C" int DAT_00749070;                // the player's kind
extern "C" int DAT_0075207c;                // the messages there can be,
extern "C" int DAT_00752080;                // and the ticks each stays
extern "C" int DAT_00789cf8;                // whether to delete a player: the answer
extern "C" BYTE DAT_00789cfe;               // bits: the statics that are gone already
extern "C" BYTE DAT_00789cfd;
extern "C" BYTE DAT_00789cfc;

extern "C" const char DAT_00749104[];       // a player's file's name and extension, with a
extern "C" const char DAT_00749110[];       // number between them, and without
extern "C" const char DAT_0074919c[];       // every file of a directory
extern "C" const char DAT_00749194[];       // the two that aren't
extern "C" const char DAT_00749198[];

extern "C" void __stdcall FUN_00408120(Class_0073d078 *stream);     // the settings written,
extern "C" void __stdcall FUN_004080b0(Class_0073d078 *stream);     // and read
extern "C" __int64 __cdecl FUN_00466910(int kind, const char *directory, const char *name);

extern "C" Type_006fe590 *__stdcall FUN_00551ec0(Type_006fe590 *out, const WCHAR *name, int kind);
extern "C" int __stdcall FUN_00551cf0(Class_0073b8b0 *list, int kind);
extern "C" int __stdcall FUN_00552f10(const WCHAR *name, int kind);
extern "C" int __stdcall FUN_005526f0(const WCHAR *name, int kind);
extern "C" int __stdcall FUN_00553420(const char *file);
extern "C" int FUN_00553750();

// A string that lets go of itself, for the ones a function returns
struct Text : public Type_006fe590 {
    __forceinline ~Text() { destroy(); }
};

static __forceinline Text *text(Type_006fe590 *string)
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
        FUN_0071e4c5(destroy_it);                                               \
    }

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());    // the CRT's atexit

STATIC_STRING(DAT_00789db4, DAT_00789cfe, 1, FUN_005510a0, FUN_005510c0)
STATIC_STRING(DAT_00789dac, DAT_00789cfe, 2, FUN_00551100, FUN_00551120)
STATIC_STRING(DAT_00789db0, DAT_00789cfe, 4, FUN_00551160, FUN_00551180)
STATIC_STRING(DAT_00789da8, DAT_00789cfe, 8, FUN_005511c0, FUN_005511e0)
STATIC_STRING(DAT_00789da4, DAT_00789cfe, 0x10, FUN_00551220, FUN_00551240)

static __forceinline void destroy_strings(void *array, const Vftable *table,
                                          Type_006fe590 *&elements, int count)
{
    set_vftable(array, table);
    if (elements) {
        FUN_006ffd10(elements, count);
        FUN_0071e2bc(elements);
        elements = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

#define STATIC_LIST(list, gone, bit, make, destroy_it)                          \
    extern "C" void __cdecl destroy_it()                                        \
    {                                                                           \
        if (!(gone & bit)) {                                                    \
            gone |= bit;                                                        \
            destroy_strings(&list, &Class_0072b690::vftable, list.field_4, list.field_8); \
        }                                                                       \
    }                                                                           \
    extern "C" void __cdecl make()                                              \
    {                                                                           \
        list.FUN_006fff60();                                                    \
        FUN_0071e4c5(destroy_it);                                               \
    }

STATIC_LIST(DAT_00789d28, DAT_00789cfe, 0x20, FUN_00551280, FUN_005512a0)
STATIC_LIST(DAT_00789d10, DAT_00789cfd, 1, FUN_00551300, FUN_00551320)
STATIC_STRING(DAT_00789d08, DAT_00789cfd, 2, FUN_00551380, FUN_005513a0)

extern "C" void __cdecl FUN_00551420()
{
    if (!(DAT_00789cfd & 4)) {
        DAT_00789cfd |= 4;
        Class_00735110 *records = &DAT_00789d68[3];
        for (int count = 3; count; count--) {
            records--;
            set_vftable(records, &Class_00735120::vftable);
            if (records->field_4) {
                Class_00732cc0 *record = records->field_4;
                for (int left = records->field_8; left; left--, record++)
                    record->FUN_004b91c0(0);
                FUN_0071e2bc(records->field_4);
                records->field_4 = 0;
            }
            set_vftable(records, &Class_0072b394::vftable);
        }
    }
}

extern "C" void __cdecl FUN_005513e0()
{
    for (int i = 0; i < 3; i++) {
        DAT_00789d68[i].field_4 = 0;
        DAT_00789d68[i].field_10 = 0;
        DAT_00789d68[i].field_c = 0;
        DAT_00789d68[i].field_8 = 0;
        set_vftable(&DAT_00789d68[i], &Class_00735110::vftable);
    }
    FUN_0071e4c5(FUN_00551420);
}

extern "C" void __cdecl FUN_005514d0()
{
    if (!(DAT_00789cfc & 1)) {
        DAT_00789cfc |= 1;
        destroy_strings(&DAT_00789d50, &Class_00730a00::vftable, DAT_00789d50.field_4,
                        DAT_00789d50.field_8);
    }
}

extern "C" void __cdecl FUN_005514a0()
{
    DAT_00789d50.field_4 = 0;
    DAT_00789d50.field_10 = 0;
    DAT_00789d50.field_c = 0;
    DAT_00789d50.field_8 = 0;
    set_vftable(&DAT_00789d50, &Class_007309e0::vftable);
    FUN_0071e4c5(FUN_005514d0);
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

static __forceinline Class_0073b8b0 *players_of(Class_0073b1bc *window)
{
    return (Class_0073b8b0 *)window->FUN_0062a140(CONTROL_PLAYERS);
}

static __forceinline void read_chosen(Class_0073b1bc *window, LSType_00715ff0 &name)
{
    int line = players_of(window)->selection();
    players_of(window)->FUN_00635000(line, &name);
}

#define LEAVE(result)                                                           \
    {                                                                           \
        file.release();                                                         \
        question.destroy();                                                     \
        name.release();                                                         \
        return result;                                                          \
    }

extern "C" int __stdcall FUN_00551530(Class_0073b1bc *window, unsigned message, int id, int param)
{
    LSType_00715ff0 name;
    name.init();
    LSType_00715ff0 question;
    question.init();
    Type_006fe590 file;
    file.init();
    int race = (DAT_00752078.bits >> 13 & 7) - 1;
    switch (message) {
    case 0:
        if (id == CONTROL_DELETE && players_of(window)->selection() >= 0) {
            read_chosen(window, name);
            int empty;
            {
                Type_006fe590 found;
                LSType_00715ff0 wide;
                FUN_00551ec0(&found, name.chars(), kind_of(race))->LS_00717dd0(&wide);
                name.ref(&wide);
                empty = !name.field_0 || !name.field_0->field_8;
                wide.destroy();
                found.destroy();
            }
            if (empty)
                LEAVE(0)
            look_up_text(&question, "translatePlayerDeletionQuestion");
            FUN_006279d0(question.chars(), 4, 0, &DAT_00789cf8, DAT_00a3d2ec[0xe8 / 4], 0, 0);
            LEAVE(0)
        }
        if ((id & 0xffffff1f) < 2U)
            break;
        if ((!param || param == CONTROL_NAME) && window->LS_006374c0(CONTROL_NAME, &name)) {
            if (!name.field_0->field_8 || name.own_char(0) == '#' || name.own_char(0) == '$' ||
                name.own_char(0) == '%' || name.own_char(0) == '@' ||
                name.LS_00716da0('<', -1) >= 0) {
                LSType_00715ff0 wrong;
                wrong.init();
                look_up_text(&wrong, "translateInvalidCharactersInName");
                FUN_006279d0(wrong.chars(), 0, 0, 0, DAT_00a3d2ec[0xe8 / 4], 0, 0);
                wrong.destroy();
                LEAVE(0)
            }
            Type_006fe590 found;
            Type_006fe590 *there = FUN_00551ec0(&found, name.chars(), kind_of(race));
            bool failed = (!there->field_0 || !there->field_0->field_8
                ? FUN_005526f0(name.chars(), kind_of(race))
                : FUN_00552f10(name.chars(), kind_of(race))) == 0;
            found.destroy();
            if (failed)
                LEAVE(0)
        } else {
            if (param && param != CONTROL_PLAYERS || players_of(window)->selection() < 0)
                LEAVE(0)
            read_chosen(window, name);
        }
        if (!FUN_00552f10(name.chars(), kind_of(race)))
            LEAVE(0)
        break;
    case 1:
        DAT_00789cf8 = -1;
        FUN_00551cf0(players_of(window), kind_of(race));
        if (players_of(window)->field_78.field_8 > 0)
            players_of(window)->FUN_00634dc0(0);
        break;
    case 0x113:
        if (DAT_00789cf8 == IDYES) {
            read_chosen(window, name);
            int line = players_of(window)->selection();
            players_of(window)->FUN_006331e0(line);
            int empty;
            {
                Type_006fe590 found;
                Type_006fe590 *there = FUN_00551ec0(&found, name.chars(), kind_of(race));
                file.ref(there);
                empty = !file.field_0->field_8;
                found.destroy();
            }
            if (empty)
                LEAVE(0)
            FUN_00553420(file.chars());
        }
        DAT_00789cf8 = -1;
        break;
    case WM_LBUTTONDBLCLK:
        if (id == CONTROL_PLAYERS && players_of(window)->selection() >= 0) {
            read_chosen(window, name);
            if (FUN_00552f10(name.chars(), kind_of(race)))
                window->FUN_0062aff0(0, page_of(race), CONTROL_PLAYERS);
            LEAVE(0)
        }
        break;
    case 0x501:
        if (id == CONTROL_NAME && param == 1) {
            window->FUN_0062aff0(0, page_of(race), CONTROL_NAME);
            LEAVE(0)
        }
        break;
    }
    LEAVE(1)
}

// --- the files ---------------------------------------------------------------------

// A string resource, for a new string
static __forceinline void load(Type_006fe590 &string, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    string.make(text, length);
}

// The players of a kind added to a list, by the files there are: 0 if there
// are none
extern "C" int __stdcall FUN_00551cf0(Class_0073b8b0 *list, int kind)
{
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 name;
    name.init();
    Type_006fe590 pattern;
    load(pattern, 0x1b01);
    int search = DAT_00759f58.FUN_006fcd00(pattern.chars(), &file);
    if (search < 0) {
        pattern.destroy();
        name.destroy();
        file.release();
        return 0;
    }
    do {
        Class_0073cfb0 stream;
        Class_0073d0b4 *opened = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
        stream.FUN_006eee00(opened ? opened->FUN_006f5730(file.chars(), MODE_READ | 0x6000) : 0);
        int magic;
        int its_kind;
        read(&stream, magic);
        read(&stream, its_kind);
        if (stream.good() && magic == MAGIC_PLAYER && kind == its_kind) {
            LS_00716a40(&stream, &name);
            if (name.field_0 && name.field_0->field_8)
                list->add_last(name.chars());
        }
        stream.FUN_006eeed0();
    } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
    DAT_00759f58.FUN_006fd2d0(search);
    pattern.destroy();
    name.destroy();
    file.release();
    return 1;
}

// A player's file, or the empty text
extern "C" Type_006fe590 *__stdcall FUN_00551ec0(Type_006fe590 *out, const WCHAR *name, int kind)
{
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 its_name;
    its_name.init();
    Type_006fe590 pattern;
    load(pattern, 0x1b01);
    int search = DAT_00759f58.FUN_006fcd00(pattern.chars(), &file);
    if (search >= 0) {
        do {
            Class_0073cfb0 stream;
            Class_0073d0b4 *opened = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
            stream.FUN_006eee00(opened ? opened->FUN_006f5730(file.chars(), MODE_READ | 0x6000)
                                       : 0);
            int magic;
            int its_kind;
            read(&stream, magic);
            read(&stream, its_kind);
            LS_00716a40(&stream, &its_name);
            if (stream.good() && magic == MAGIC_PLAYER && its_kind == kind && its_name.is(name)) {
                DAT_00759f58.FUN_006fd2d0(search);
                out->field_0 = file.field_0;
                out->field_0->field_0++;
                stream.FUN_006eeed0();
                pattern.destroy();
                its_name.destroy();
                file.destroy();
                return out;
            }
            stream.FUN_006eeed0();
        } while (!DAT_00759f58.FUN_006fd0b0(search, &file));
        DAT_00759f58.FUN_006fd2d0(search);
    }
    out->make(DAT_00759e7c);
    pattern.destroy();
    its_name.destroy();
    file.release();
    return out;
}

// A string resource formatted
extern "C" void __cdecl FUN_00552210(Type_006fe590 *out, unsigned id, ...)
{
    TAKE_ARGUMENTS(id)
    char text[256];
    Type_006fe590 format;
    format.init();
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    assign(format, text, length);
    out->FUN_006fe6e0(format.chars(), ARGUMENTS_AFTER(id));
    format.release();
}

// A character a file's name can't have
static __forceinline int is_forbidden(Type_006fe590 &string, int i)
{
    return string.own_char(i) == '\\' || string.own_char(i) == '/' || string.own_char(i) == ':' ||
        string.own_char(i) == '*' || string.own_char(i) == '?' || string.own_char(i) == '"' ||
        string.own_char(i) == '<' || string.own_char(i) == '>' || string.own_char(i) == '|';
}

// A new player's file: the name as far as it can be one, the kind's
// extension, and a number if there's such a file already
extern "C" Type_006fe590 *__stdcall FUN_005522d0(Type_006fe590 *out, const WCHAR *name, int kind)
{
    Type_006fe590 path;
    path.init();
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 extension;
    extension.init();
    Type_006fe590 base;
    {
        LSType_00715ff0 wide;
        wide.make(name);
        Type_006fe590 bytes;
        wide.LS_00717cd0(&bytes);
        base.copy(&bytes);
        bytes.destroy();
        wide.release();
    }
    if (!base.field_0->field_8)
        base.assign('_');
    for (int i = 0; i < (int)base.field_0->field_8; i++)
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
        FUN_00552210(&path, 0x1b05, base.chars());
        DAT_00759f58.FUN_006f77c0(path.chars());
        goto done;
    }
    {
        Type_006fe590 bytes;
        extension.LS_00717cd0(&bytes);
        Type_006fe590 its_extension;
        its_extension.copy(&bytes);
        FUN_00408c50(&file, DAT_00749110, base.chars(), its_extension.chars());
        its_extension.release();
        bytes.release();
    }
    FUN_00552210(&path, 0x1b05, file.chars());
    if ((unsigned __int64)DAT_00759f58.FUN_006f77c0(path.chars()) > 0) {
        int number = 1;
        do {
            Type_006fe590 bytes;
            extension.LS_00717cd0(&bytes);
            Type_006fe590 its_extension;
            its_extension.copy(&bytes);
            FUN_00408c50(&file, DAT_00749104, base.chars(), number, its_extension.chars());
            its_extension.release();
            bytes.destroy();
            number++;
            FUN_00552210(&path, 0x1b05, file.chars());
        } while ((unsigned __int64)DAT_00759f58.FUN_006f77c0(path.chars()) > 0);
    }
done:
    out->field_0 = path.field_0;
    out->field_0->field_0++;
    base.destroy();
    extension.destroy();
    file.destroy();
    path.destroy();
    return out;
}

static __forceinline void check(Class_0073d078 *stream, int done)
{
    if (!done)
        stream->field_8 = 2;
}

// The arrays, by their vtables
static __forceinline void write(Class_0073d078 *stream, Class_007309e0 *list)
{
    check(stream, list->FUN_0046a820(stream));
}
static __forceinline void load(Class_0073d078 *stream, Class_007309e0 *list)
{
    check(stream, list->FUN_0046a720(stream));
}
static __forceinline void load(Class_0073d078 *stream, Class_0073d17c *list)
{
    check(stream, list->FUN_005246a0(stream));
}
static __forceinline void write(Class_0073d078 *stream, Class_0073d17c *list)
{
    check(stream, list->FUN_0046a820(stream));
}

// A text nobody has set yet
static __forceinline void write_empty(Class_0073d078 *stream)
{
    Type_006fe590 empty;
    empty.init();
    write_text(stream, empty.chars());
    empty.release();
}

static __forceinline void remove_all(Class_007309e0 &list)
{
    if (list.field_8 > 0) {
        FUN_006ffd10(list.field_4, list.field_8);
        list.field_8 = 0;
    }
}

// MFC's Add, of a string
static __forceinline void add(Class_007309e0 &list, const Type_006fe590 &string)
{
    int index = list.field_8;
    if (index >= list.field_8)
        list.FUN_004095a0(index + 1, -1, 1);
    list.field_4[index].ref(&string);
}

// A new player's file written, with what a game starts with: 1, or 0 if
// there's one of the name, or it can't be
extern "C" int __stdcall FUN_005526f0(const WCHAR *name, int kind)
{
    Type_006fe590 pattern;
    load(pattern, 0x1b01);
    if (kind == KIND_UCS)
        DAT_00789db0.assign("InterfaceUCSsolid");
    else if (kind == KIND_ED)
        DAT_00789db0.assign("InterfaceEDsolid");
    else if (kind == KIND_LC)
        DAT_00789db0.assign("InterfaceLC");
    else
        DAT_00789db0.assign("InterfaceEDsolid");
    if (kind == KIND_SKIRMISH) {
        DAT_0075207c = 8;
        DAT_00752080 = 20;
    } else {
        DAT_0075207c = 1;
        DAT_00752080 = 8;
    }
    {
        Type_006fe590 found;
        bool is_there = FUN_00551ec0(&found, name, kind)->is_empty() == 0;
        found.release();
        if (is_there) {
            pattern.release();
            return 0;
        }
    }
    Class_0073cfb0 stream;
    Class_0073d0b4 *opened = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    stream.FUN_006eee00(opened ? opened->FUN_006f5730(
        text(FUN_005522d0(TEMPORARY(Text()), name, kind))->chars(), MODE_WRITE | 0x6000) : 0);
    write(&stream, MAGIC_PLAYER);
    write(&stream, kind);
    write_text(&stream, name);
    write_empty(&stream);
    write_empty(&stream);
    for (Class_00735110 *records = DAT_00789d68; records < &DAT_00789d68[3]; records++)
        check(&stream, records->FUN_00527e90(&stream));
    remove_all(DAT_00789d50);
    if (kind >= KIND_UCS && kind <= KIND_LC) {
        ADDRESS_FIELD(const char) *video = (ADDRESS_FIELD(const char) *)DAT_00767ac0.values(
            (DAT_00767ac0.FUN_004ba710(0x10) & 0xffff0000) + kind);
        if (video && *video && FUN_00466910(0x1701, DAT_00759e7c, *video)) {
            Type_006fe590 made;
            made.make(*video);
            add(DAT_00789d50, made);
            made.release();
        }
    }
    write(&stream, &DAT_00789d50);
    FUN_00552f10(LSDAT_0077ae2c, kind);
    FUN_00408120(&stream);
    if (kind == KIND_SKIRMISH) {
        GUID none = DAT_0073ded8;
        stream.FUN_006f4990(&none, sizeof none);
        write_empty(&stream);
        write(&stream, -1);
        write(&stream, -1);
        {
            Class_0073d17c list;
            write(&stream, list.FUN_006fff60());
            list.destruct();
        }
        {
            Class_0073d17c list;
            write(&stream, list.FUN_006fff60());
            list.destruct();
        }
    }
    int done = stream.good();
    stream.FUN_006eeed0();
    pattern.release();
    return done;
}

// A player's file read, who then is the one playing: 1, or 0
extern "C" int __stdcall FUN_00552f10(const WCHAR *name, int kind)
{
    Type_006fe590 file;
    int empty;
    {
        Type_006fe590 none;
        none.init();
        Type_006fe590 found;
        Type_006fe590 *there = FUN_00551ec0(&found, name, kind);
        none.release();
        file.copy(there);
        empty = !file.field_0->field_8;
        found.release();
    }
    if (!empty) {
        Class_0073cfb0 stream;
        Class_0073d0b4 *opened = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
        stream.FUN_006eee00(opened ? opened->FUN_006f5730(file.chars(), MODE_READ | 0x6000) : 0);
        int magic;
        read(&stream, magic);
        read(&stream, DAT_00749070);
        LS_00716a40(&stream, &DAT_00789db4);
        FUN_006ff0e0(&stream, &DAT_00789da8);
        FUN_006ff0e0(&stream, &DAT_00789da4);
        Class_00735110 *records;
        for (records = DAT_00789d68; records < &DAT_00789d68[3]; records++)
            records->FUN_00527f10(0, -1, 1);
        for (records = DAT_00789d68; records < &DAT_00789d68[3]; records++)
            check(&stream, records->FUN_00527d10(&stream));
        remove_all(DAT_00789d50);
        load(&stream, &DAT_00789d50);
        FUN_004080b0(&stream);
        if (stream.good()) {
            if (kind == KIND_SKIRMISH) {
                DAT_00789d28.FUN_004095a0(0, -1, 1);
                DAT_00789d10.FUN_004095a0(0, -1, 1);
                stream.FUN_006f4590(&DAT_00789d40, sizeof DAT_00789d40);
                if (stream.good()) {
                    FUN_006ff0e0(&stream, &DAT_00789d08);
                    read(&stream, LSDAT_007aaef0);
                    read(&stream, LSDAT_007aaeec);
                    load(&stream, &DAT_00789d28);
                    load(&stream, &DAT_00789d10);
                } else {
                    // a file from before there was more to a skirmish's player
                    DAT_00789d40 = DAT_0073ded8;
                    Type_006fe590 none;
                    none.init();
                    DAT_00789d08.ref(&none);
                    none.release();
                    LSDAT_007aaef0 = -1;
                    LSDAT_007aaeec = -1;
                    {
                        Class_0073d17c list;
                        DAT_00789d28.FUN_00700400(list.FUN_006fff60());
                        list.destruct();
                    }
                    {
                        Class_0073d17c list;
                        DAT_00789d10.FUN_00700400(list.FUN_006fff60());
                        list.destruct();
                    }
                }
            }
            {
                Type_006fe590 part;
                DAT_00789dac.ref(file.FUN_006ff440(&part, file.FUN_006ff580('\\', -1) + 1));
                part.release();
            }
            if (DAT_00789db0.is("Interface") || DAT_00789db0.is(DAT_00759e7c))
                DAT_00789db0.assign("InterfaceEDsolid");
            stream.FUN_006eeed0();
            file.release();
            return 1;
        }
        stream.FUN_006eeed0();
    }
    file.release();
    return 0;
}

// The index's data directory, given by value
static __forceinline Type_006fe590 *data_directory(Type_006fe590 *out)
{
    out->field_0 = DAT_00759fb8.field_0;
    out->field_0->field_0++;
    return out;
}

// A player's directory deleted, with all that's in it: 0 if there's none
extern "C" int __stdcall FUN_00553420(const char *file)
{
    Type_006fe590 directory;
    {
        directory.make(file);
        Type_006fe590 part;
        directory.ref(directory.FUN_006ff440(&part, directory.FUN_006ff580('\\', -1) + 1));
        part.release();
    }
    WIN32_FIND_DATAA found;
    HANDLE find;
    bool failed;
    {
        Type_006fe590 data;
        Type_006fe590 path;
        Type_006fe590 pattern;
        find = FindFirstFileA(FUN_006ff6a0(&pattern, FUN_006ff5c0(&path, data_directory(&data),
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
                Type_006fe590 data;
                Type_006fe590 path;
                Type_006fe590 full;
                DeleteFileA(FUN_006ff6a0(&full, FUN_006ff5c0(&path, data_directory(&data),
                                                            &directory),
                                         found.cFileName)->chars());
                full.destroy();
                path.destroy();
                data.release();
            }
            Type_006fe590 its_name;
            DAT_00759f58.FUN_006fc3d0(
                FUN_006ff6a0(&its_name, &directory, found.cFileName)->chars());
            its_name.destroy();
        }
    } while (FindNextFileA(find, &found));
    FindClose(find);
    {
        Type_006fe590 data;
        Type_006fe590 path;
        RemoveDirectoryA(FUN_006ff5c0(&path, data_directory(&data), &directory)->chars());
        path.destroy();
        data.release();
    }
    directory.release();
    return 1;
}

// The player's file written again: 1, or 0
extern "C" int FUN_00553750()
{
    Type_006fe590 file;
    file.init();
    if (DAT_00749070 == KIND_NONE) {
        file.release();
        return 0;
    }
    int empty;
    {
        Type_006fe590 found;
        file.ref(FUN_00551ec0(&found, DAT_00789db4.chars(), DAT_00749070));
        empty = !file.field_0->field_8;
        found.destroy();
    }
    if (empty) {
        file.release();
        return 0;
    }
    Class_0073cfb0 stream;
    Class_0073d0b4 *opened = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    stream.FUN_006eee00(opened ? opened->FUN_006f5730(file.chars(), MODE_WRITE | 0x6000) : 0);
    write(&stream, MAGIC_PLAYER);
    write(&stream, DAT_00749070);
    write_text(&stream, DAT_00789db4.chars());
    write_text(&stream, DAT_00789da8.chars());
    write_text(&stream, DAT_00789da4.chars());
    for (Class_00735110 *records = DAT_00789d68; records < &DAT_00789d68[3]; records++)
        check(&stream, records->FUN_00527e90(&stream));
    write(&stream, &DAT_00789d50);
    FUN_00408120(&stream);
    if (DAT_00749070 == KIND_SKIRMISH) {
        stream.FUN_006f4990(&DAT_00789d40, sizeof DAT_00789d40);
        write_text(&stream, DAT_00789d08.chars());
        write(&stream, LSDAT_007aaef0);
        write(&stream, LSDAT_007aaeec);
        write(&stream, &DAT_00789d28);
        write(&stream, &DAT_00789d10);
    }
    int done = stream.good();
    stream.FUN_006eeed0();
    file.release();
    return done;
}

// --- the lists ---------------------------------------------------------------------

// A text put first in a list, and the last of the others that isn't the same
// taken out: whether there was one
static __forceinline int put_first(Class_0073d17c &list, const char *text)
{
    list.insert_at(0, text, 1);
    int i;
    for (i = list.field_8 - 1; i > 0; i--)
        if (_stricmp(list.field_4[i].chars(), text)) {
            if (i > 0) {
                int move = list.field_8 - i - 1;
                FUN_006ffd10(&list.field_4[i], 1);
                if (move)
                    memcpy(&list.field_4[i], &list.field_4[i + 1], move * sizeof *list.field_4);
                list.field_8--;
            }
            break;
        }
    return i > 0;
}

extern "C" int __stdcall FUN_00553ae0(const char *text)
{
    return put_first(DAT_00789d28, text);
}

extern "C" int __stdcall FUN_00553c60(const char *text)
{
    return put_first(DAT_00789d10, text);
}

// A video's place among those seen, one not seen yet put last and the
// player's file written
extern "C" int __stdcall FUN_00553de0(const Type_006fe590 *name)
{
    int count = DAT_00789d50.field_8;
    for (int i = 0; i < count; i++)
        if (name->is(DAT_00789d50.field_4[i].chars()))
            return i;
    Type_006fe590 made;
    made.copy(name);
    add(DAT_00789d50, made);
    made.release();
    FUN_00553750();
    return count;
}
