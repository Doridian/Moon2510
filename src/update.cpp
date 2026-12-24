// The interface's update each tick (GameInterface, src/game.h), and the
// two files of the player's directory whose ids its player is given.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "index.h"
#include "lists.h"
#include "params.h"
#include "production.h"
#include "mission.h"
#include "player.h"
#include "stream.h"
#include "string.h"
#include "dialog.h"
#include "playerdir.h"
#include "turnflags.h"
#include "objectkind.h"

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int DAT_00745714;            // two settings
extern "C" int DAT_00745718;
extern "C" HINSTANCE g_instance;
extern "C" const GUID DAT_00730960;     // no id

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall FUN_00652a70(int a);
extern "C" void __stdcall FUN_00652810(int a);
extern "C" void __stdcall FUN_00652910(int a);
extern "C" void __stdcall pause_game(int paused);
extern "C" int __stdcall FUN_00657c20(const WCHAR *text, int a);    // the console's text shown
extern "C" void __stdcall FUN_00699610(BYTE *message, int size);    // a message sent
extern "C" void __stdcall list_object_ids(IdArray *ids);
extern "C" int DAT_0076cbb0;            // whether the temperature's shown,
extern "C" int DAT_007456fc;            // and the time
extern "C" void __stdcall load_banner(ByteText *name, int colour);          // the file
                                        // of a player's colour read, by its name


// --- the player's files -----------------------------------------------------

// A file of the player's directory, by its string resource, if the index
// has it: 0 and empty if it hasn't
#define PLAYERS_FILE(function, resource, directory, directory_end, name, name_end, guard) \
    STATIC_STRING(directory, directory_end) \
    STATIC_STRING(name, name_end) \
    extern "C" BYTE guard; \
    extern "C" int __stdcall function(ByteText *out)      \
    { \
        START_STATIC(directory, guard, 1, directory_end) \
        START_STATIC(name, guard, 2, name_end) \
        if (name.buffer->length == 0) {   \
            char text[256]; \
            unsigned length = LoadStringA(g_instance, resource, text, 255);   \
            assign(name, text, length); \
        } \
        in_players(directory); \
        ByteText path;      \
        out->ref(join_strings(&path, &directory, &name)); \
        path.release(); \
        if (g_index.stamp_of(out->buffer->text) != 0)              \
            return 1; \
        ByteText empty;      \
        empty.init(); \
        out->ref(&empty); \
        empty.release(); \
        return 0; \
    }

PLAYERS_FILE(FUN_00494040, 0x1b04, DAT_0076bfc0, FUN_00494300, DAT_0076bfbc, FUN_004942d0,
             DAT_0076bfc4)
PLAYERS_FILE(FUN_00494330, 0x1b06, DAT_0076bfb4, FUN_004945f0, DAT_0076bfb0, FUN_004945c0,
             DAT_0076bfb8)

// A held id let go of, out of line, and the entry's name
static __forceinline void drop(IndexRecord &entry)
{
    ((HeldReference *)&entry.archive_id)->FUN_006cde90();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
}

static __forceinline void drop_id(IndexRecord &entry)
{
    if (entry.archive_id)
        entry.archive_id->release_reference();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
}

static __forceinline void drop_all(IndexRecord &entry)
{
    entry.destruct();
}

// The id an entry holds, or none
static __forceinline const GUID *id_of(const IndexRecord &entry)
{
    return entry.archive_id ? &entry.archive_id->field_8 : &DAT_00730960;
}

// The id the index holds for a name; done: how the entry is let go of
#define ID_OF(name, done) \
static __forceinline const GUID *name(const char *file) \
{ \
    IndexRecord entry;   \
    entry.construct();    \
    if (!g_index.find_file(file, &entry)) {         \
        drop(entry); \
        return &DAT_00730960; \
    } \
    const GUID *id = id_of(entry); \
    done(entry); \
    return id; \
}
ID_OF(file_id, drop)
ID_OF(file_id_again, drop_id)
ID_OF(file_id_update, drop_all)

// A player given its files: the first read by its name, the second's id kept
static __forceinline void give_first(int player, const GUID *id)
{
    if (g_players[player] && memcmp(id, &g_no_guid, sizeof *id) != 0) {
        int colour = g_players[player]->colour;
        ByteText name;
        g_index.name_of_id(&name, id);
        load_banner(&name, colour);
        name.release();
    }
}

static __forceinline void give_second(int player, const GUID *id)
{
    if (g_players[player] && memcmp(id, &g_no_guid, sizeof *id) != 0)
        g_players[player]->FUN_0046de70((const Type_0046de70 *)id);
}

STATIC_STRING(DAT_0076cb94, FUN_0047d620)
STATIC_STRING(DAT_0076cb90, FUN_0047d5f0)
extern "C" BYTE DAT_0076cb98;

void GameInterface::FUN_0047d370()
{
    if (g_production_panel) {
        int shown = g_production_panel->FUN_004f3040();
        if (shown == 1)
            FUN_00652a70(1);
        else if (shown == 2)
            FUN_00652a70(0);
    }
    if (!(g_turn_flags & TURNS_NETWORK)) {
        START_STATIC(DAT_0076cb94, DAT_0076cb98, 1, FUN_0047d620)
        START_STATIC(DAT_0076cb90, DAT_0076cb98, 2, FUN_0047d5f0)
        if (FUN_00494040(&DAT_0076cb94)) {
            const GUID *id = file_id(DAT_0076cb94.buffer->text);
            give_first(part->player_number, id);
        }
        if (FUN_00494330(&DAT_0076cb90)) {
            const GUID *id = file_id_again(DAT_0076cb90.buffer->text);
            give_second(part->player_number, id);
        }
    }
    FUN_0048f560(is_paused(), 0);
}

// --- the players' files sent ------------------------------------------------

STATIC_STRING(DAT_0076bfcc, FUN_00493d40)
STATIC_STRING(DAT_0076bfc8, FUN_00493d10)
extern "C" BYTE DAT_0076bfd0;

// This player's files, found again and sent to the other machines
void GameInterface::FUN_004939c0()
{
    int player = part->player_number;
    if (field_4ac[player].field_8.count > 0)
        field_4ac[player].field_8.count = 0;
    START_STATIC(DAT_0076bfcc, DAT_0076bfd0, 1, FUN_00493d40)
    START_STATIC(DAT_0076bfc8, DAT_0076bfd0, 2, FUN_00493d10)
    if (FUN_00494040(&DAT_0076bfcc))
        field_4ac[player].field_1c = *file_id(DAT_0076bfcc.buffer->text);
    else
        field_4ac[player].field_1c = g_no_guid;
    if (FUN_00494330(&DAT_0076bfc8))
        field_4ac[player].field_2c = *file_id(DAT_0076bfc8.buffer->text);
    else
        field_4ac[player].field_2c = g_no_guid;
    list_object_ids(&field_4ac[player].field_8);
    int size = (field_4ac[player].field_8.count + 3) * sizeof(GUID);
    if (size > field_3dc) {
        if (field_3d8)
            deallocate(field_3d8);
        field_3dc = size;
        field_3d8 = (BYTE *)allocate_cleared(size);
    }
    Type_004939c0 *message = (Type_004939c0 *)field_3d8;
    message->field_0 = 3;
    message->field_4 = size & 0xffff;
    message->field_8 = (BYTE)part->player_number;
    message->field_c = field_4ac[player].field_1c;
    message->field_1c = field_4ac[player].field_2c;
    message->field_2c = field_4ac[player].field_8.count;
    if (message->field_2c > 0)
        memcpy(message->field_30, field_4ac[player].field_8.elements,
               message->field_2c * sizeof(GUID));
    FUN_00699610((BYTE *)message, size);
}

// --- what's shown, each 15 ticks --------------------------------------------

STATIC_TEXT(DAT_0076c0d4, FUN_0048ea50)
extern "C" BYTE DAT_0076c0d8;

// One of the panel's texts set, and to nothing
static __forceinline void show(int id, WideText &text)
{
    ((Control *)child(DAT_00a3d224, id))->set_text(&text);
}

static __forceinline void show_none(int id)
{
    WideText empty;
    empty.init();
    show(id, empty);
    empty.release();
}

// A minute, the last ten's
static __forceinline int tens(int minute)
{
    if (minute % 10)
        minute = minute / 10 * 10;
    return minute;
}

// The temperature, the time, the wind and the level's text, each if it has
// changed
void GameInterface::FUN_0047e970()
{
    WideText text;
    text.init();
    int temperature = part->get_level()->field_ec;
    if (temperature != field_374) {
        if (DAT_0076cbb0) {
            START_STATIC(DAT_0076c0d4, DAT_0076c0d8, 1, FUN_0048ea50)
            if (DAT_0076c0d4.buffer->length == 0)
                look_up_text(&DAT_0076c0d4, "translateTemperatureFormat");
            format_wide(&text, DAT_0076c0d4.buffer->text, temperature);
            show(0x2110, text);
        } else if (field_374 == 0x80000000 && !DAT_007456fc)
            show_none(0x2110);
        field_374 = temperature;
    }
    int time = (int)(g_world_tick & 0x3fff) * 1440 / 0x3fff;
    int hour = time / 60;
    int minute = time % 60;
    if (hour != field_384 || minute / 10 != field_385 / 10) {
        if (DAT_007456fc) {
            minute = tens(minute);
            FUN_0048f220(hour, minute, &text);
            show(0x2110, text);
        } else if (field_384 == 0xff && !DAT_0076cbb0)
            show_none(0x2110);
        field_385 = (BYTE)minute;
        field_384 = (BYTE)hour;
    }
    Level *level = part->get_level();
    int x = level->field_f0;
    int y = level->field_f4;
    if (x != field_378 || y != field_37c) {
        if (part->get_level()->field_f8 > 0)
            FUN_0048ea80(part->get_level()->field_f8, x, y, &text);
        else {
            WideText empty;
            empty.init();
            text.ref(&empty);
            empty.release();
        }
        show(0x2111, text);
        field_378 = x;
        field_37c = y;
    }
    int index = part->get_level_index();
    if (!same(field_380, field_2cc[index].buffer->text)) {
        share(field_380, field_2cc[index]);
        FUN_00657c20(field_380.buffer->text, 1);
    }
    text.release();
}

// --- the wind ---------------------------------------------------------------

extern "C" const int g_arc_tangents[257];  // arc tangents, by the tangent in 256ths

// The angle from a point to another: 0 up, 0x40 right (as in src/effects.cpp)
static __forceinline int angle_to(int x, int y)
{
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

STATIC_TEXT(DAT_0076c0a8, FUN_0048f070)
STATIC_TEXT(DAT_0076c0b0, FUN_0048f0a0)
STATIC_TEXT(DAT_0076c0b4, FUN_0048f0d0)
STATIC_TEXT(DAT_0076c0b8, FUN_0048f100)
STATIC_TEXT(DAT_0076c0bc, FUN_0048f130)
STATIC_TEXT(DAT_0076c0c0, FUN_0048f160)
STATIC_TEXT(DAT_0076c0c4, FUN_0048f190)
STATIC_TEXT(DAT_0076c0c8, FUN_0048f1c0)
STATIC_TEXT(DAT_0076c0cc, FUN_0048f1f0)
extern "C" BYTE DAT_0076c0ac;
extern "C" BYTE DAT_0076c0d0;

// A static text, read from the language table the first time
#define STATIC_LOOKED_UP(string, guard, bit, destroyed, key)                         \
    START_STATIC(string, guard, bit, destroyed)                                 \
    if (string.buffer->length == 0)                                             \
        look_up_text(&string, key);

// A wind as text: its strength, and where it comes from. The game's bug: the
// north-east is only 0x90 and 0x91, and the rest of it is called east.
void GameInterface::FUN_0048ea80(int strength, int x, int y, WideText *out)
{
    STATIC_LOOKED_UP(DAT_0076c0cc, DAT_0076c0d0, 1, FUN_0048f1f0, "translateWindFormat")
    BYTE angle = (BYTE)angle_to(x, y);
    format_wide(out, DAT_0076c0cc.buffer->text, strength);
    WideText from;
    from.init();
    if (angle >= 0xf0 || angle < 0x10) {
        STATIC_LOOKED_UP(DAT_0076c0c8, DAT_0076c0d0, 2, FUN_0048f1c0, "translateWindDirectionS")
        from.ref(&DAT_0076c0c8);
    } else if (angle < 0x30) {
        STATIC_LOOKED_UP(DAT_0076c0c4, DAT_0076c0d0, 4, FUN_0048f190, "translateWindDirectionSW")
        from.ref(&DAT_0076c0c4);
    } else if (angle < 0x50) {
        STATIC_LOOKED_UP(DAT_0076c0c0, DAT_0076c0d0, 8, FUN_0048f160, "translateWindDirectionW")
        from.ref(&DAT_0076c0c0);
    } else if (angle < 0x70) {
        STATIC_LOOKED_UP(DAT_0076c0bc, DAT_0076c0d0, 0x10, FUN_0048f130, "translateWindDirectionNW")
        from.ref(&DAT_0076c0bc);
    } else if (angle < 0x90) {
        STATIC_LOOKED_UP(DAT_0076c0b8, DAT_0076c0d0, 0x20, FUN_0048f100, "translateWindDirectionN")
        from.ref(&DAT_0076c0b8);
    } else if (angle < 0x92) {
        STATIC_LOOKED_UP(DAT_0076c0b4, DAT_0076c0d0, 0x40, FUN_0048f0d0, "translateWindDirectionNE")
        from.ref(&DAT_0076c0b4);
    } else if (angle < 0xd0) {
        STATIC_LOOKED_UP(DAT_0076c0b0, DAT_0076c0d0, 0x80, FUN_0048f0a0, "translateWindDirectionE")
        from.ref(&DAT_0076c0b0);
    } else {
        STATIC_LOOKED_UP(DAT_0076c0a8, DAT_0076c0ac, 1, FUN_0048f070, "translateWindDirectionSE")
        from.ref(&DAT_0076c0a8);
    }
    out->append(L" ", 1);
    out->append(from.buffer->text);
    from.release();
}

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// A slot's list given an object, made if there's none
static __forceinline void add_to(ListSlot *slot, CountedObject *object)
{
    if (!slot->array)
        slot->array = (ObjectArray *)new_array((OrderArray *)0);
    add(slot->array, object);
}

static __forceinline CActive *at(const ListSlot *slot, int i)
{
    return (CActive *)slot->array->elements[i];
}

// What's selected in each level rid of what's gone, hidden or in another
// level. A building of the kind 0x1a gives its place to the vehicle on its
// tile, if there's one.
void GameInterface::FUN_0047efc0()
{
    int changed = 0;
    for (int level = 0; level < 4; level++) {
        int i = -1;
        CountedObject *instead = 0;
        while (List<ByDeleting>::next_live(selected[level].array, i)) {
            CActive *object;
            start(object, at(&selected[level], i));
            if (!(object->flags & 2)
                    && !(is_kind(object, OBJECT_UNIT_LIST)
                         && ((UnitList *)object)->FUN_004c2f70())
                || !(object->flags & 4) && !is_kind(object, OBJECT_UNIT_LIST)
                || !object->FUN_0054b6c0(bit_of(part)) && !is_kind(object, OBJECT_UNIT_LIST)
                || object->player_part()->get_level_index() != level) {
                object->FUN_00410640(0, 1);
                selected[level].FUN_0056cbf0(i);
                i--;
                if (level == level_index)
                    changed = 1;
                if (is_kind(object, OBJECT_BUILDING) && object->entry_values[0x7c / 4] == 0x1a
                    && object->FUN_0054b6c0(bit_of(part))) {
                    Position place(&object->position);
                    FUN_00549010(place.x >> 8, place.y >> 8, place.z >> 13,
                                 &instead);
                    if (!instead || !is_kind(instead, OBJECT_BUILDING))
                        clear(instead, DAT_00730f8c);
                }
            }
            release(object);
        }
        if (instead) {
            ObjectArray *array = selected[level].array;
            if (array && array->count > 0) {
                CountedObject **gone = (CountedObject **)array->elements;
                for (int count = array->count; count; count--, gone++)
                    Inline::let_go(gone);
                array->count = 0;
            }
            add_to(&selected[level], instead);
            ((CActive *)instead)->FUN_00410640(1, 1);
            if (g_production_panel) {
                int shown = g_production_panel->FUN_004f3350();
                if (shown == 1)
                    FUN_00652a70(1);
                else if (shown == 2)
                    FUN_00652a70(0);
            }
            let_go(instead);
        }
    }
    if (changed)
        FUN_00489f80(0, 0, 1);
}

// An element let go of, and the list once it's empty
static __forceinline void drop_at(ListSlot *slot, int i)
{
    List<ByDeleting>::remove_at(slot->array, i);
    if (slot->array->count == 0)
        FUN_0056d130(&slot->array);
}

// In the levels whose bits are set in +0x2d4, what's selected now that an
// object may be another player's: of several, those of others are no longer;
// one alone stays, selected again
void GameInterface::FUN_0047fa20()
{
    for (int level = 0; level < 4; level++) {
        ListSlot *slot = &selected[level];
        if (field_328 & 1 << level && slot->array) {
            if (slot->array->count > 1) {
                int i = -1;
                int told = 0;
                while (List<ByDeleting>::next_live_at(slot->array, i)) {
                    if (bit_of(at(slot, i)->player_part()) != bit_of(part)) {
                        if (!told && level == level_index) {
                            told = 1;
                            FUN_00489e10(0);
                        }
                        at(slot, i)->FUN_00410640(0, 1);
                        drop_at(slot, i);
                        i--;
                    }
                }
                if (level == level_index) {
                    if (!told)
                        FUN_00489e10(0);
                    FUN_00489f80(1, 0, 0);
                }
            } else {
                int i = -1;
                if (List<ByDestructor>::next_live_at(slot->array, i) && level == level_index) {
                    CActive *object;
                    start(object, at(slot, i));
                    FUN_00489e10(0);
                    at(slot, i)->FUN_00410640(0, 1);
                    drop_at(slot, i);
                    FUN_00489f80(1, 0, 0);
                    FUN_00489e10(0);
                    object->FUN_00410640(1, 1);
                    add_to(slot, object);
                    FUN_00489f80(1, 0, 0);
                    release(object);
                }
            }
        }
    }
}

// --- each tick --------------------------------------------------------------

// The window at +0x334 closed and what it was for let go of, inline
__forceinline void GameInterface::close_window()
{
    if (field_394 > 0) {
        field_394 = 0;
        clear_window(field_320);
        if (field_388 && field_388->FUN_00546c50_s3())
            field_388->FUN_0063aa60();
        clear_window(field_388);
    }
}

// The buildings no longer live (their object's bit 1) taken out
static __forceinline void tidy(Class_00731034 *array)
{
    int count = array->count;
    for (int i = 0; i < count;) {
        if (!(array->elements[i].field_0->flags & 2)) {
            array->remove_at_out(i);
            count--;
        } else
            i++;
    }
}

STATIC_STRING(DAT_0076cb88, FUN_0047e940)
STATIC_STRING(DAT_0076cb84, FUN_0047e910)
STATIC_TEXT(DAT_0076cb80, FUN_0047e8e0)
extern "C" BYTE DAT_0076cb8c;

int GameInterface::FUN_0047e0b0(int a)
{
    if (is_paused() && OPEN() && DIALOG(20))
        return 1;
    if (field_20) {
        field_20 = 0;
        if (g_turn_flags & TURNS_NETWORK)
            FUN_004939c0();
        else {
            START_STATIC(DAT_0076cb88, DAT_0076cb8c, 1, FUN_0047e940)
            START_STATIC(DAT_0076cb84, DAT_0076cb8c, 2, FUN_0047e910)
            if (FUN_00494040(&DAT_0076cb88)) {
                const GUID *id = file_id_update(DAT_0076cb88.buffer->text);
                give_first(part->player_number, id);
            }
            if (FUN_00494330(&DAT_0076cb84)) {
                const GUID *id = file_id_update(DAT_0076cb84.buffer->text);
                give_second(part->player_number, id);
            }
        }
        if (DAT_00745714)
            FUN_00652810(1);
        else
            FUN_00652810(0);
        if (DAT_00745718)
            FUN_00652910(1);
        else
            FUN_00652910(0);
    }
    int begun = 0;
    if (field_338 >= 0 && field_338-- <= 0) {
        field_338 = -1;
        begun = 1;
        field_284 = 0;
        order_marks.FUN_0053d590();
        field_27c = 0;
    }
    if (!(g_turn_flags & TURNS_NETWORK) || field_86c)
        field_2a4.start();
    field_2dc.FUN_004b89c0();
    if (field_284-- <= 0) {
        field_284 = 15;
        FUN_0048dcc0();
    }
    order_marks.FUN_0053d5a0();
    if (field_324) {
        FUN_0047fa20();
        field_324 = 0;
        field_328 = 0;
    }
    if (field_32c >= 0 && field_32c-- <= 0) {
        order_marks.FUN_0053dd60(field_330);
        field_330 = 0;
        field_32c = -1;
    }
    if (field_27c-- <= 0) {
        field_27c = 15;
        FUN_0047efc0();
        FUN_0047f3e0();
        tidy(&field_e8);
        selection_page->FUN_004e25c0();
        if (field_348)
            field_348->FUN_004ee000();
        field_34c->FUN_004eec70();
        if (field_350)
            field_350->FUN_004efd70();
        if (field_354)
            field_354->FUN_004f0c90();
        if (g_production_panel)
            g_production_panel->FUN_004f2c40();
        // An offer of an alliance shown, once no dialog is
        if (field_280 > 0)
            field_280--;
        else if (part->player->field_72 && !OPEN()) {
            close_window();
            clear_window(dialog);
            Class_00734bec *dialog = (Class_00734bec *)allocate_cleared(sizeof(Class_00734bec));
            dialog = dialog ? dialog->construct() : 0;
            dialog->FUN_00518df0(part->player->FUN_00470340());
            set_window(this->dialog, (Dialog *)dialog);
        }
        if (OPEN() && DIALOG(17)) {
            const Player *player = part->player;
            if (!(player->field_72 & (1 << ((Class_00734bec *)dialog)->FUN_0062f4c0()))) {
                dialog->close(-1);
                clear_window(dialog);
            }
        }
        if (dialog) {
            if (dialog->FUN_00546c50_s3()) {
                if (DIALOG(12))
                    ((Class_00734818 *)dialog)->FUN_0050c860();
                else if (DIALOG(14))
                    ((ResearchTree *)dialog)->FUN_00513bb0();
                else if (DIALOG(16))
                    ((Class_00734b54 *)dialog)->FUN_00517740();
                else if (DIALOG(18))
                    ((Class_00734c84 *)dialog)->FUN_00519660();
                else if (DIALOG(10))
                    ((ConstructionDialog *)dialog)->FUN_004f9040();
            } else
                clear_window(dialog);
        }
        START_STATIC(DAT_0076cb80, DAT_0076cb8c, 4, FUN_0047e8e0)
        int money = part->money;
        if (money != field_36c) {
            field_36c = money;
            format_wide(&DAT_0076cb80, L"%d", money);
            ((Control *)child(g_top_bar, 0x2110))->set_text(&DAT_0076cb80);
        }
        money = part->FUN_004ce120();
        if (money != field_370) {
            field_370 = money;
            format_wide(&DAT_0076cb80, L"%d", money);
            ((Control *)child(g_top_bar, 0x2111))->set_text(&DAT_0076cb80);
        }
        FUN_0047e970();
    }
    if (begun)
        pause_game(1);
    return 1;
}
