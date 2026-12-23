// What's selected (Class_00730f90, src/game.h): an object added to it or
// taken out, the ones no longer live dropped, and what the interface shows
// of it; and the mouse's buttons, which select or give an order.
#include <windows.h>
#include <string.h>
#include "found.h"
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "keys.h"
#include "lists.h"
#include "params.h"
#include "script.h"
#include "mission.h"
#include "view.h"
#include "dialog.h"
#include "spans.h"
#include "transport.h"

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_00759f2c;            // the tick
extern "C" unsigned DAT_00752078;       // bits: the panels shown
extern "C" int DAT_00745710;            // whether the panel goes back to its first tab as
                                        // something's clicked
extern "C" Class_00730aec *DAT_009dcd10;    // the object the mouse is over
extern "C" int DAT_007456f8;            // whether a drag selects by the camera
extern "C" int DAT_009dc880;            // the current camera's record
extern "C" BYTE DAT_00a3d520;           // bits: the mouse's buttons down

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652a70(int a);

// Whether an object is of a kind
static __forceinline int is_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

// Whether a camera shows the surface
static __forceinline int surface(const Class_0073c824 *camera)
{
    return DAT_009dc7e0.field_4[camera->field_8].field_84 == 0;
}

// Whether the current view's camera does; 0 if there's none
static __forceinline int surface_shown()
{
    Class_0073c828 *view = current_view();
    return view ? surface(view->field_20[view->field_1c]) : 0;
}

// A slot set to share an object, the old one let go of after
template <class T>
static __forceinline void share_object(T *&slot, Class_0073d150 *object)
{
    T *old = slot;
    slot = (T *)object;
    if (object)
        ++object->field_8;
    release(old);
}

// An element of a list
static __forceinline Class_0073d150 *at(const Type_00455890 *slot, int i)
{
    return slot->field_0->field_4[i];
}

// Whether a list has a live element, the ones before it that aren't let go of
static __forceinline int live(Type_00455890 *slot)
{
    slot->FUN_00495e80();
    return slot->field_0 != 0;
}

// Whether it has any, live or not
static __forceinline int some(const Type_00455890 *slot)
{
    return slot->field_0 && slot->field_0->field_8 > 0;
}

// Whether an object is a part's
static __forceinline int is_of(Class_00730aec *object, Class_00733b90 *part)
{
    return object->FUN_00477690() == part;
}

// Whether two positions are the same
static __forceinline int same(const Type_004127b0 &a, const Type_004127b0 &b)
{
    return a.field_0 == b.field_0 && a.field_2 == b.field_2 && a.field_4 == b.field_4;
}

// Whether nothing can be ordered: the game's paused, in a game of several
// machines
static __forceinline int stopped()
{
    return FUN_0040b030() && DAT_00a3ea10 & 4;
}

// The keys that change what a click does: control 1, alt 2
#define CONTROL() (DAT_00a3d420[0x1d] & 0x80 || DAT_00a3d420[0x9d] & 0x80)
#define ALT() (DAT_00a3d420[0x38] & 0x80 || DAT_00a3d420[0xb8] & 0x80)
static __forceinline BYTE held_keys()
{
    if (CONTROL())
        return 1;
    if (ALT())
        return 2;
    return 0;
}

// A text put in a string, if there is one
static __forceinline void put(LSType_00715ff0 &string, const WCHAR *text)
{
    if (text)
        string.assign(text);
}

// --- the list ---------------------------------------------------------------

void Type_00455890::FUN_00495e80()
{
    if (!field_0)
        return;
    int i = -1;
    if (!List<Inline>::next_live(field_0, i) && field_0) {
        field_0->FUN_00416340(1);
        field_0 = 0;
    }
}

// A list given back if it has no live element
static __forceinline void tidy(Type_00455890 *slot)
{
    int i = -1;
    if (slot->field_0 && !slot->FUN_00455890(&i))
        FUN_0056d130(&slot->field_0);
}

// Whether it has one, after that
static __forceinline int any(Type_00455890 *slot)
{
    tidy(slot);
    return slot->field_0 != 0;
}

static __forceinline void add(Type_00455890 *slot, Class_0073d150 *object)
{
    if (!slot->field_0)
        slot->field_0 = (Class_0072bcd4 *)new_array((Class_0072b384 *)0);
    ::add(slot->field_0, object);
}

int Class_00730f90::FUN_0047fed0(Class_0072b6fc *unit, int told, int level)
{
    if (!(unit->field_4 & 4) && !is_kind(unit, 0x20101))
        return 1;
    if (unit->FUN_00477690()->FUN_004c82c0() != field_1c)
        return 1;
    if (unit->field_10[0x13] & 0x10)
        return 1;
    int i = -1;
    while (List<ByDestructor>::next_live(field_c[level].field_0, i)) {
        if (field_c[level].field_0->field_4[i] == unit)
            return 1;
        if (unit->FUN_0040def0() && at(&field_c[level], i) == unit->FUN_0040def0())
            return 1;
    }
    if (any(&field_c[level]) && bit_of(unit->FUN_00477690()) != bit_of(field_8))
        return 1;
    if (any(&field_c[level]) && (is_kind(unit, 0x10101) || is_kind(unit, 0x4040101)))
        return 1;
    if (is_kind(unit, 0x40101) && !is_kind(unit, 0x4040101))
        return 1;
    tidy(&field_c[level]);
    if (field_c[level].field_0) {
        int first = -1;
        List<ByDestructor>::next_live(field_c[level].field_0, first);
        Class_00730aec *selected = (Class_00730aec *)field_c[level].field_0->field_4[first];
        if ((!is_kind(unit, 0x10101) && !is_kind(unit, 0x4040101)
             && (is_kind(selected, 0x10101) || is_kind(selected, 0x4040101)))
            || (selected->FUN_00477690()
                && bit_of(selected->FUN_00477690()) != bit_of(field_8)))
            FUN_00480330(0);
    }
    Class_00733594 *list = unit->FUN_0040def0();
    if (list && bit_of(field_8) == bit_of(list->FUN_00477690())) {
        ::add(&field_c[level], list);
        list->FUN_00410640(1, told);
        return 1;
    }
    ::add(&field_c[level], unit);
    unit->FUN_00410640(1, told);
    return 1;
}

int Class_00730f90::FUN_00480330(Class_0072b6fc *unit)
{
    if (unit) {
        Class_00733594 *list = unit->FUN_0040def0();
        if (list && unit->FUN_00477690()
            && bit_of(unit->FUN_00477690()) == bit_of(field_8))
            unit = list;
    }
    int i = -1;
    while (List<Inline>::next_live(field_c[field_1c].field_0, i)) {
        Class_0072b6fc *selected;
        start(selected, field_c[field_1c].field_0->field_4[i]);
        if (!unit || unit == selected) {
            List<ByDestructor>::remove(field_c[field_1c].field_0, i);
            i--;
            selected->FUN_00410640(0, 1);
        }
        let_go(selected);
    }
    return 1;
}

void Class_00730f90::FUN_004895e0(Class_00733594 *unit, Class_0073d150 *left)
{
    Class_0072b6fc *object = (Class_0072b6fc *)left;
    if (object->FUN_0049bd90_s295()) {
        int i = -1;
        while (List<Inline>::next_live(field_c[field_1c].field_0, i))
            if (field_c[field_1c].field_0->field_4[i] == object) {
                List<Inline>::remove(field_c[field_1c].field_0, i);
                FUN_00489f80(1, 0, 0);
                return;
            }
    } else
        object->FUN_00410640(1, 0);
}

int Class_00730f90::FUN_0048d520()
{
    int i = -1;
    while (List<Inline>::next_live(field_c[field_1c].field_0, i)) {
        Class_00730aec *object = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
        if (object && object->FUN_00477690()
            && bit_of(object->FUN_00477690()) == bit_of(field_8)
            && is_kind(object, 0x20c00101) && object->FUN_0049bd90_s232())
            return 1;
    }
    return 0;
}

// Whether what's selected is the player's vehicles, with one of another kind
// after the first
int Class_00730f90::FUN_0047f7c0()
{
    if (any(&field_c[field_1c])) {
        int i = -1;
        List<ByDestructor>::next_live(field_c[field_1c].field_0, i);
        Class_00730aec *first = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
        if (first->FUN_00477690() && bit_of(first->FUN_00477690()) == bit_of(field_8)
            && is_kind(first, 0xc00101)) {
            while (List<Inline>::next_live(field_c[field_1c].field_0, i))
                if (is_kind(field_c[field_1c].field_0->field_4[i], 0x20101))
                    return 0;
            return 1;
        }
    }
    return 0;
}

STATIC_TEXT(DAT_0076c10c, FUN_0048dc30)
STATIC_TEXT(DAT_0076c108, FUN_0048dc00)
extern "C" BYTE DAT_0076c118;
// and a platoon's and those for special units (src/gamels.cpp)
extern "C" LSType_00715ff0 LSDAT_0078d2bc;
extern "C" LSType_00715ff0 LSDAT_0078d2b8;
extern "C" void LS_0048fb00();
extern "C" void LS_0048fad0();
extern "C" LSType_00715ff0 LSDAT_0078d2a8;
extern "C" LSType_00715ff0 LSDAT_0078d2ac;
extern "C" LSType_00715ff0 LSDAT_0078d2b0;
extern "C" LSType_00715ff0 LSDAT_0078d2b4;
extern "C" void LS_0048fa10();
extern "C" void LS_0048fa40();
extern "C" void LS_0048fa70();
extern "C" void LS_0048faa0();

// A command added to those what's selected can be given
static __forceinline void add_command(Class_00731024 *commands, int number, const WCHAR *text,
                                      int value, const WCHAR *description, int c = 0)
{
    Type_0047ae00 command;
    command.field_0 = number;
    command.field_4 = 0;
    command.field_8 = 0;
    command.field_c = c;
    command.field_10 = 1;
    put(command.field_14, text);
    command.field_18 = 0;
    command.field_20 = value;
    put(command.field_24, description);
    commands->FUN_00477e30(command);
}

// A command taken out of them
static __forceinline void take_out(Class_00731024 *commands, int index)
{
    int rest = commands->field_8 - index - 1;
    Type_0047ae00 *command = &commands->field_4[index];
    command->field_24.destroy();
    command->field_1c.destroy();
    command->field_14.destroy();
    if (rest)
        memcpy(command, command + 1, rest * sizeof *command);
    commands->field_8--;
}

// What's selected can be given: its objects' commands, a platoon's, a special
// unit's if the first is the player's, the units given away; without those
// that are disabled
void Class_00730f90::FUN_0048d690()
{
    Class_00731024 *commands = &field_240;
    int i = -1;
    int count = 0;
    commands->FUN_00478340();
    while (List<ByDeleting>::next_live_at(field_c[field_1c].field_0, i)) {
        Class_0072b6fc *object = (Class_0072b6fc *)field_c[field_1c].field_0->field_4[i];
        object->FUN_00547ac0_s361(commands);
        object->field_4 &= ~0x100;
        count++;
    }
    if (count > 1) {
        START_STATIC(LSDAT_0078d2bc, DAT_0076c118, 1, LS_0048fb00)
        START_STATIC(LSDAT_0078d2b8, DAT_0076c118, 2, LS_0048fad0)
        if (LSDAT_0078d2bc.field_0->field_8 == 0) {
            look_up_text(&LSDAT_0078d2bc, "translateCommandFormPlatoon");
            look_up_text(&LSDAT_0078d2b8, "translateCommandFormPlatoonDescription");
        }
        add_command(commands, 0x151, LSDAT_0078d2bc.field_0->field_c, 0,
                    LSDAT_0078d2b8.field_0->field_c);
    }
    if (live(&field_c[field_1c])) {
        int first = -1;
        field_c[field_1c].FUN_00455890(&first);
        Class_00730aec *object = (Class_00730aec *)at(&field_c[field_1c], first);
        if (object->FUN_00477690() && bit_of(object->FUN_00477690()) == bit_of(field_8)) {
            START_STATIC(LSDAT_0078d2b4, DAT_0076c118, 4, LS_0048faa0)
            START_STATIC(LSDAT_0078d2b0, DAT_0076c118, 8, LS_0048fa70)
            START_STATIC(LSDAT_0078d2ac, DAT_0076c118, 0x10, LS_0048fa40)
            START_STATIC(LSDAT_0078d2a8, DAT_0076c118, 0x20, LS_0048fa10)
            if (LSDAT_0078d2b4.field_0->field_8 == 0) {
                look_up_text(&LSDAT_0078d2b4, "translateCommandAddUnitToSpecialTab");
                look_up_text(&LSDAT_0078d2b0, "translateCommandAddUnitToSpecialTabDescription");
                look_up_text(&LSDAT_0078d2ac, "translateCommandRemoveUnitFromSpecialTab");
                look_up_text(&LSDAT_0078d2a8, "translateCommandRemoveUnitFromSpecialTabDescription");
            }
            add_command(commands, 0x166, LSDAT_0078d2b4.field_0->field_c, 0,
                        LSDAT_0078d2b0.field_0->field_c, 1);
            add_command(commands, 0x167, LSDAT_0078d2ac.field_0->field_c, 0,
                        LSDAT_0078d2a8.field_0->field_c, 1);
        }
    }
    if (field_8->FUN_004c9000() && FUN_0047f7c0()) {
        int levels = 0;
        for (int j = 0; j < 4; j++)
            if (DAT_00767aac[j])
                levels++;
        if (levels <= 1 && field_8->field_8->field_28c) {
            START_STATIC(DAT_0076c10c, DAT_0076c118, 0x40, FUN_0048dc30)
            START_STATIC(DAT_0076c108, DAT_0076c118, 0x80, FUN_0048dc00)
            if (DAT_0076c10c.field_0->field_8 == 0) {
                look_up_text(&DAT_0076c10c, "translateCommandGiveUnits");
                look_up_text(&DAT_0076c108, "translateCommandGiveUnitsDescription");
            }
            add_command(commands, 0x9c, DAT_0076c10c.field_0->field_c, 0x100,
                        DAT_0076c108.field_0->field_c);
        }
    }
    commands->FUN_004783d0();
    Class_0072cd70 *disabled = &field_8->field_288;
    if (disabled->field_8 > 0) {
        int left = commands->field_8;
        for (int j = 0; j < left;)
            if (disabled->index_of(commands->field_4[j].field_0) != -1) {
                take_out(commands, j);
                left--;
            } else
                j++;
    }
}

// What's selected can be given other commands: found again, once one of the
// player's has its bit 8 set
void Class_00730f90::FUN_0048dcc0()
{
    if (!live(&field_c[field_1c]))
        return;
    int i = -1;
    while (List<ByDestructor>::next_live(field_c[field_1c].field_0, i)) {
        Class_00730aec *object = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
        if (!object->FUN_00477690() || bit_of(object->FUN_00477690()) != bit_of(field_8))
            return;
        if (object->field_4 & 0x100) {
            is_kind(object, 0x10101) || is_kind(object, 0x4040101);     // not used
            int count = field_240.field_8;
            FUN_0048d690();
            if (field_240.field_8 != count) {
                if (field_344)
                    field_344->FUN_004d5490(1);
            } else if (field_344)
                field_344->FUN_004d5780(1);
            field_288 = 0;
            break;
        }
    }
    if (DAT_00a3d258) {
        int shown = DAT_00a3d258->FUN_004f3350();
        if (shown == 1)
            FUN_00652a70(1);
        else if (shown == 2)
            FUN_00652a70(0);
    }
}

// The groups rid of the objects that are gone or no longer the player's,
// and a transport's group told of its level. After a transport that's gone
// the next object is passed over until the next time.
void Class_00730f90::FUN_0047f3e0()
{
    int groups = field_24.field_8;
    for (int group = 0; group < groups; group++) {
        int count = field_24.field_4[group].field_4.field_8;
        for (int i = 0; i < count;) {
            Class_00730aec *object =
                (Class_00730aec *)field_24.field_4[group].field_4.field_4[i];
            if (is_kind(object, 0x4040101)) {
                if (!(object->field_4 & 2)) {
                    List<Inline>::remove_at(&field_24.field_4[group].field_4, i);
                    count--;
                    i++;
                } else {
                    int level = object->FUN_00477690()->FUN_004c82c0();
                    if (level != field_24.field_4[group].field_0)
                        field_24.field_4[group].field_0 = level;
                    i++;
                }
            } else if (!(object->field_4 & 2)
                       || object->FUN_00477690()->FUN_004c82c0()
                              != field_24.field_4[group].field_0
                       || bit_of(object->FUN_00477690()) != bit_of(field_8)) {
                List<Inline>::remove_at(&field_24.field_4[group].field_4, i);
                count--;
                if (count == 0 && (field_38 & 0xffff) == group)
                    field_38 = -1;
            } else
                i++;
        }
    }
}

// --- what a rectangle holds -------------------------------------------------

extern "C" int __stdcall FUN_00495f50(Class_0073d150 *const *element, Class_0073d150 *object)
{
    return *element < object;
}

Class_00731178 *Class_00731178::FUN_00495f70(Order order)
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    field_14 = order;
    return this;
}

// An object in the rectangle: selected or not, once, if the player sees it
#define PICK()                                                                  \
    if (found.array()->index_of(object) == -1 && object->FUN_0054b6c0(bit)) {   \
        if (!any_yet) {                                                         \
            any_yet = 1;                                                        \
            if (how == 0)                                                       \
                FUN_00480330(0);                                                \
        }                                                                       \
        found.array()->insert(object);                                          \
        if (how == 0 || how == 1)                                               \
            FUN_0047fed0(object, 1, field_1c);                                  \
        else                                                                    \
            FUN_00480330(object);                                               \
    }

int Class_00730f90::FUN_00480550(int x1, int y1, int x2, int y2, int layer, BYTE how)
{
    Found found;
    int any_yet = 0;
    WORD bit = bit_of(field_8);
    int left, right, top, bottom;
    if (x2 >= x1) {
        left = x1;
        right = x2;
    } else {
        left = x2;
        right = x1;
    }
    if (y2 >= y1) {
        top = y1;
        bottom = y2;
    } else {
        top = y2;
        bottom = y1;
    }
    int first = left >> 2;
    int last = right >> 2;
    int first_row = top >> 2;
    int last_row = bottom >> 2;
    for (int row = first_row; row <= last_row; row++)
        for (int column = first; column <= last; column++) {
            Class_00733c70 *&cell = DAT_009cc8b8[row * GRID_WIDTH + column];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                Class_0072b6fc *object =
                    static_cast<Class_00730aec *>(cell->field_4[i])->FUN_004775a0();
                if (is_kind(object, 0x101) && !(object->field_10[0x4c / 4] & 0x10)) {
                    Class_0072b6fc *held;
                    start(held, object);
                    Type_004127b0 at(&object->field_24);
                    if (at.field_0 >> 8 >= left && at.field_0 >> 8 <= right
                        && at.field_2 >> 8 >= top && at.field_2 >> 8 <= bottom
                        && at.field_4 >> 13 == layer) {
                        PICK()
                    }
                    let_go(held);
                }
            }
        }
    return 1;
}

extern "C" Type_004812f0 DAT_0076c380[256];     // by tile's row,
extern "C" Type_004812f0 DAT_0076c180[64];      // and by cell's

int Class_00730f90::FUN_00480930(int x1, int y1, int x2, int y2, int layer, int camera, BYTE how)
{
    Found found;
    int any_yet = 0;
    WORD bit = bit_of(field_8);
    FUN_00480ce0(&field_8->FUN_004c82b0()->field_8, x1, y1, x2, y2, camera, DAT_0076c380);
    FUN_004812f0(DAT_0076c380, DAT_0076c180);
    for (int row = 0; row < 64; row++)
        if (DAT_0076c180[row].field_0 != -1) {
            int first = DAT_0076c180[row].field_0;
            int last = DAT_0076c180[row].field_4;
            for (int column = first; column <= last; column++) {
                Class_00733c70 *&cell = DAT_009cc8b8[row * GRID_WIDTH + column];
                int i = -1;
                while (List<ByDestructor>::next_live(cell, i)) {
                    Class_0072b6fc *object =
                        static_cast<Class_00730aec *>(cell->field_4[i])->FUN_004775a0();
                    if (is_kind(object, 0x101) && !(object->field_10[0x4c / 4] & 0x10)) {
                        Class_0072b6fc *held;
                        start(held, object);
                        Type_004127b0 at(&object->field_24);
                        int x = at.field_0 >> 8, y = at.field_2 >> 8;
                        if (x >= DAT_0076c380[y].field_0 && x <= DAT_0076c380[y].field_4
                            && at.field_4 >> 13 == layer) {
                            PICK()
                        }
                        let_go(held);
                    }
                }
            }}
    return 1;
}

// --- the cursors ------------------------------------------------------------

extern "C" int __stdcall FUN_00404130(int view);    // whether a view shows the surface

// The number of the cursor for each of what the mouse can be over
__forceinline int Class_00730f90::cursor(int index)
{
    return field_fc.field_4.field_0[index];
}

// The cursor over a tile: 1 outside the level's edges

// Whether an object can be repaired: its bit 3, or hit points lost
static __forceinline int damaged(const Class_0072b6fc *object)
{
    return object->field_4 & 8
           || object->field_3c < ((Class_0072b6fc *)object)->FUN_005463b0_s49();
}

// The one selected, or 0 if there are others
__forceinline Class_0073d150 *Class_00730f90::only()
{
    if (!live(&field_c[field_1c]))
        return 0;
    int i = -1;
    field_c[field_1c].FUN_00455890(&i);
    Class_0073d150 *first = at(&field_c[field_1c], i);
    return field_c[field_1c].FUN_00455890(&i) ? 0 : first;
}

// Whether an object is a friend's of a part's player, an enemy's or a
// neutral player's
static __forceinline int its_friend(Class_00733b90 *part, Class_00730aec *object)
{
    return part->is_friend(object->FUN_00477690());
}
static __forceinline int its_enemy(Class_00733b90 *part, Class_00730aec *object)
{
    return part->is_enemy(object->FUN_00477690());
}
static __forceinline int its_neutral(Class_00733b90 *part, Class_00730aec *object)
{
    return part->is_neutral(object->FUN_00477690());
}

// Whether a kind is one of two
static __forceinline int either(int kind, int one, int other)
{
    return kind == one || kind == other;
}

// The cursor over an object, by its kind and whose it is; many have another
// for an object that's damaged
#define EITHER(damaged_one, whole)                                              \
    {                                                                           \
        if (damaged(object))                                                    \
            index = damaged_one;                                                \
        else                                                                    \
            index = whole;                                                      \
    }
// The number that says of a unit's kind bit 8 of its values, in the lowest bit
static __forceinline int plain(Class_00730aec *object)
{
    return !(object->field_10[0x98 / 4] & 0x100);
}

// How far an object is from a point, near enough
static __forceinline int far_from(Class_00730aec *from, int x, int y)
{
    int down = from->field_24.field_2 - y;
    if (down < 0)
        down = -down;
    int across = from->field_24.field_0 - x;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

// A command only as far as the guns reach
extern "C" int LSDAT_00764050;

// The building of its own that's the only thing selected, or 0
__forceinline Class_0072b6fc *Class_00730f90::own_building()
{
    Class_0072b6fc *building = (Class_0072b6fc *)only();
    if (building && is_kind(building, 0x10101) && building->FUN_00477690() == field_8)
        return building;
    return 0;
}

int Class_00730f90::FUN_00481c60(int x, int y)
{
    int layer = !FUN_00404130(-1);
    RECT edges = field_8->FUN_004c82b0()->field_8;
    int border = field_8->FUN_004c82b0()->field_34;
    if (x <= edges.left + border || x >= edges.right - border - 1
        || y <= edges.top + border || y >= edges.bottom - border - 1)
        return 1;
    // Out of its guns' range
    Class_0072b6fc *chosen = own_building();
    if (chosen && (field_214 == 8 || field_214 == 0x120)
        && (chosen->field_24.field_4 >> 13 != layer
            || far_from(chosen, x * 0x100, y * 0x100) > chosen->FUN_004151b0() * 0x100)
        && LSDAT_00764050)
        return 1;
    if (field_8->field_8->field_30 & DAT_00767f70[layer][y >> 2][x >> 2]
        && (cursor(0) == 8 || cursor(3) == 8))
        return 8;
    DWORD tile = DAT_008dc8a0[y][x];
    int kind;
    if (layer)
        kind = tile >> (layer + 0x12) & 1 ? 0 : 0xf;
    else
        kind = tile & 0xf;
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 7:
        if (!layer && DAT_009bc8b8[y][x] > 0)
            return cursor(5);           // something to dig
        return cursor(0);
    case 6:
        return cursor(2);
    case 8:
    case 10:
        return cursor(3);
    case 9:
        return cursor(4);
    case 5:
    case 11:
    case 12:
    case 14:
    case 15:
        return cursor(1);
    }
    return 1;
}

int Class_00730f90::FUN_00481e10(Class_00730aec *over)
{
    Class_0072b6fc *object = (Class_0072b6fc *)over;
    int reaches = 1;
    Class_0072b6fc *chosen = own_building();
    if (chosen) {
        if (field_214 == 8 || field_214 == 0x120) {
            if (!((chosen->field_24.field_4 ^ object->field_24.field_4) & 0xe000)
                && far_from(chosen, object->field_24.field_0, object->field_24.field_2)
                       <= chosen->FUN_004151b0() * 0x100)
                ;
            else if (LSDAT_00764050)
                return 1;
        } else {
            int range = chosen->FUN_004151b0();
            if (range > 0
                && ((chosen->field_24.field_4 ^ object->field_24.field_4) & 0xe000
                    || far_from(chosen, object->field_24.field_0, object->field_24.field_2)
                           > range * 0x100)
                && LSDAT_00764050)
                reaches = 0;
        }
    }
    int index;
    if (is_kind(object, 0x10101)) {
        Class_0072c744 *building = (Class_0072c744 *)object;
        if (building->field_fc == 0x10
            && (building->FUN_00430d00() || its_friend(field_8, object))) {
            if (building->FUN_00430d00()) {
                if (!its_friend(field_8, object))
                    index = 0x20;
                else if (only() == object)
                    EITHER(0x17, 0x16)
                else
                    EITHER(0x1e, 0x1c)
            } else {
                if (only() == object)
                    EITHER(0x17, 0x16)
                else
                    EITHER(0x1f, 0x1d)
            }
        } else if (building->field_fc == 0x19) {
            if (!its_friend(field_8, object))
                index = 0x21;
            else
                EITHER(0x22, 0x21)
        } else if (its_enemy(field_8, object)) {
            if (!(object->field_10[0x4c / 4] & 8) && reaches)
                index = object->field_4 & 8 ? 0x1b : 0x1a;
            else
                index = object->field_4 & 8 ? 0x19 : 0x18;
        } else if (its_neutral(field_8, object)) {
            index = object->field_4 & 8 ? 0x19 : 0x18;
        } else if (building->field_fc == 0x22) {
            EITHER(0x17, 0x16)
        } else if (building->field_fc == 8) {
            if (bit_of(field_8) == bit_of(object->FUN_00477690()))
                EITHER(0x34, 0x33)
            else
                EITHER(0x17, 0x16)
        } else if (either(building->field_fc, 0xa, 0x1f)) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x2a, 0x29)
            else if (building->values()->field_f4 & 0x20)
                EITHER(0x2c, 0x2b)
            else
                EITHER(0x17, 0x16)
        } else if (either(building->field_fc, 0xb, 0x20)) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x30, 0x2f)
            else if (building->values()->field_f4 & 0x20)
                EITHER(0x32, 0x31)
            else
                EITHER(0x2e, 0x2d)
        } else if (building->field_fc == 9) {
            if (building->values()->field_f4 & 0x11)
                EITHER(0x26, 0x25)
            else
                EITHER(0x28, 0x27)
        } else if (building->field_fc == 0x1b) {
            if (only() == object)
                EITHER(0x17, 0x16)
            else
                EITHER(0x36, 0x35)
        } else if (building->field_fc == 0x1e) {
            EITHER(0x24, 0x23)
        } else {
            EITHER(0x17, 0x16)
        }
    } else if (is_kind(object, 0xc00101) && object->FUN_0049bd90_s45()
               && !object->FUN_0049bd90_s46()) {
        if (its_enemy(field_8, object))
            index = (object->field_10[0x4c / 4] & 8 || !reaches ? 0xc : 0x10) | plain(object);
        else if (its_neutral(field_8, object))
            index = 0xc | plain(object);
        else
            index = 6 | plain(object);
    } else if (is_kind(object, 0xc00101)) {
        if (its_enemy(field_8, object)) {
            if (object->field_10[0x4c / 4] & 8 || !reaches)
                index = (object->field_4 & 8 ? 0xe : 0xc) | plain(object);
            else if (object->field_4 & 8)
                index = ((object->field_10[0x98 / 4] & 0x38) == 0x10 ? 0x14 : 0x12) | plain(object);
            else
                index = 0x10 | plain(object);
        } else if (its_neutral(field_8, object)) {
            index = (object->field_4 & 8 ? 0xe : 0xc) | plain(object);
        } else {
            if (damaged(object))
                index = ((object->field_10[0x98 / 4] & 0x38) == 0x10 ? 0xa : 8) | plain(object);
            else
                index = 6 | plain(object);
        }
    } else if (is_kind(object, 0x201)) {
        if (object->field_10[0x54 / 4] & 0x20)
            index = 0x3c;
        else
            index = object->field_10[0x54 / 4] & 0x100 ? 0x3e : 0x3d;
    } else if (is_kind(object, 0x4040101)) {
        if (its_enemy(field_8, object))
            index = !(object->field_10[0x4c / 4] & 8) && reaches ? 0x3b : 0x3a;
        else if (bit_of(object->FUN_00477690()) != bit_of(field_8))
            index = 0x3a;
        else
            index = ((Class_007398f0 *)object)->FUN_005589d0() ? 0x37 : 0x38;
    } else if (is_kind(object, 0x40101)) {
        if (its_enemy(field_8, object))
            index = !(object->field_10[0x4c / 4] & 8) && reaches ? 0x3b : 0x3a;
        else if (its_neutral(field_8, object))
            index = 0x3a;
        else
            index = 0x39;
    } else {
        object->FUN_00404110();         // the last kinds get the same cursor
        index = 0x3d;
    }
    if (cursor(index) != 2)
        return cursor(index);
    // Nothing to choose it for
    return object->field_10[0x4c / 4] & 0x10 ? 1 : 2;
}

// --- the cursor's number and the buildings' tips ----------------------------

extern "C" int DAT_00745378[];          // by cursor, its number to draw
extern "C" int DAT_00745708;            // whether buildings have tips
extern "C" int DAT_0076cbb8;            // how far the mouse can move and still be on one
extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" float DAT_00a3d2e0;          // the interface's scale
extern "C" int __stdcall FUN_004e16a0(LSType_00715ff0 *text, int width, Class_0073c898 *look, int a,
                                      int b);   // a text broken into lines

STATIC_TEXT(DAT_0076c15c, FUN_004833d0)
extern "C" BYTE DAT_0076c160;

// The tip closed and what it was for let go of, inline (as in
// src/interface.cpp), and where the game calls the release
#define CLOSE_TIP(clear)                                                        \
    if (field_394 > 0) {                                                        \
        field_394 = 0;                                                          \
        clear_window(field_320);                                                \
        if (field_388 && field_388->FUN_00546c50_s3())                          \
            field_388->FUN_0063aa60();                                          \
        clear(field_388);                                                       \
    }
static __forceinline void clear_called(Class_007310a8 *&slot)
{
    Class_007310a8 *none = 0;
    if (slot)
        slot->FUN_00462c20();
    slot = none;
}

// What's selected, added to the cursor's number
#define ADD_SELECTED(live, one, number, shift)                                  \
    {                                                                           \
        Class_0073d150 *selected = one;                                         \
        if (!selected) {                                                        \
            if (live(&field_c[field_1c]))                                       \
                number = number + (0x1e << shift);                              \
        } else if (is_kind(selected, 0x20101))                                  \
            number = number + (0x1f << shift);                                  \
        else if (is_kind(selected, 0x10101))                                    \
            number = number + (0x1d << shift);                                  \
    }
static __forceinline int has(Class_00733b90 *part, Class_00730aec *object)
{
    return part == object->FUN_00477690();
}

// The same as only(), with branches, and with its first look inline
static __forceinline Class_0073d150 *only_one(Class_00730f90 *game)
{
    if (live(&game->field_c[game->field_1c])) {
        int i = -1;
        game->field_c[game->field_1c].FUN_00455890(&i);
        Class_0073d150 *first = at(&game->field_c[game->field_1c], i);
        if (!game->field_c[game->field_1c].FUN_00455890(&i))
            return first;
    }
    return 0;
}
static __forceinline Class_0073d150 *only_inline(Class_00730f90 *game)
{
    if (any(&game->field_c[game->field_1c])) {
        int i = -1;
        List<ByDeleting>::next_live_at(game->field_c[game->field_1c].field_0, i);
        Class_0073d150 *first = at(&game->field_c[game->field_1c], i);
        if (!game->field_c[game->field_1c].FUN_00455890(&i))
            return first;
    }
    return 0;
}
static __forceinline int live_inline(Type_00455890 *slot)
{
    if (slot->field_0) {
        int i = -1;
        if (!List<Inline>::next_live(slot->field_0, i) && slot->field_0) {
            slot->field_0->FUN_00416340(1);
            slot->field_0 = 0;
        }
    }
    return slot->field_0 != 0;
}

// Over a tile
int Class_00730f90::FUN_004827c0(int x, int y)
{
    CLOSE_TIP(clear_window)
    int number = DAT_00745378[FUN_00481c60(x, y)];
    int shift = 8;
    if (field_28c) {
        shift = 0x10;
        number += 0x1c00;
    }
    ADD_SELECTED(live_inline, only_inline(this), number, shift)
    return (field_200 << 24) + number;
}

static __forceinline Class_007310a8 *construct(Class_007310a8 *tip)
{
    tip->FUN_0063a730();
    tip->field_80.field_0 = 0;
    tip->field_80.init();
    set_vftable(tip, &Class_007310a8::vftable);
    return tip;
}
static __forceinline Class_007310a8 *make_tip()
{
    Class_007310a8 *tip = (Class_007310a8 *)FUN_006f32e0(sizeof(Class_007310a8));
    return tip ? construct(tip) : 0;
}

// A string let go of, its count read again after it's written, and one set
// to a new empty one (as in src/pages.cpp)
static __forceinline void drop_text(LSType_00715ff0 &text)
{
    LSType_00715ff0::Buffer *buffer = text.field_0;
    if (buffer) {
        buffer->field_0--;
        if (!*(volatile unsigned *)&buffer->field_0)
            FUN_0071e2bc(buffer);
    }
}
static __forceinline void empty_text(LSType_00715ff0 &text)
{
    LSType_00715ff0 empty;
    empty.init();
    drop_text(text);
    text.field_0 = empty.field_0;
    text.field_0->field_0++;
    empty.release();
}

// An entry's name in the player's language, by its id, or an empty text
static __forceinline void name_of(int id, LSType_00715ff0 &name)
{
    if ((id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c) {
        Type_006fe590 key;
        key.make("translate");
        key.append(DAT_00767ac0.field_4.field_4[id >> 16].field_10[id & 0xffff].field_4);
        const char *text = key.field_0->field_c;
        if (!look_up_text(&name, text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

// Whether the mouse has stayed near where it was
static __forceinline int apart(int a, int b)
{
    int apart = a - b;
    if (apart < 0)
        apart = -apart;
    return apart;
}
#define NEAR()                                                                  \
    (apart(field_38c, DAT_00a3d530 / 8) <= DAT_0076cbb8                         \
     && apart(field_390, DAT_00a3d534 / 8) <= DAT_0076cbb8)

// Over an object; once it has stayed on one of the player's buildings for 20
// calls, the building's name is shown
int Class_00730f90::FUN_00482ac0(Class_00730aec *object)
{
    int number = DAT_00745378[FUN_00481e10(object)];
    int shift = 8;
    if (field_28c) {
        shift = 0x10;
        number += 0x1c00;
    }
    ADD_SELECTED(live, only_one(this), number, shift)
    if (DAT_00745708) {
        if (object && is_kind(object, 0x10101) && has(field_8, object)) {
            if (!DAT_0076cbb8)
                DAT_0076cbb8 = (int)(DAT_00a3d2e0 * 10.0f);
            if (object != field_320) {
                if (field_320) {
                    CLOSE_TIP(clear_called)
                } else if (field_394 >= 20) {
                    share_object(field_320, object);
                    if (field_388 && field_388->FUN_00546c50_s3())
                        field_388->FUN_0063aa60();
                    START_STATIC(DAT_0076c15c, DAT_0076c160, 1, FUN_004833d0)
                    Class_007310a8 *tip = make_tip();
                    Class_0072c744 *building = (Class_0072c744 *)object;
                    if (building->field_fc == 0x1a && building->field_238
                        && building->field_238->field_c != -1)
                        name_of(building->field_238->field_c, DAT_0076c15c);
                    else
                        name_of(building->field_c, DAT_0076c15c);
                    FUN_004e16a0(&DAT_0076c15c, (int)(DAT_00a3d2e0 * 80.0f), DAT_00a3d2ec[19], -1,
                                 0);
                    tip->FUN_00494ab0(DAT_0076c15c.field_0->field_c,
                                      building->field_fc == 0x1a && building->field_25c != -1);
                    Class_007310a8 *old = field_388;
                    field_388 = tip;
                    if (tip)
                        tip->field_4++;
                    if (old)
                        old->give_up();
                    field_38c = DAT_00a3d530 / 8;
                    field_390 = DAT_00a3d534 / 8;
                } else if (field_394 == 0) {
                    field_38c = DAT_00a3d530 / 8;
                    field_390 = DAT_00a3d534 / 8;
                    field_394 = 1;
                } else if (NEAR())
                    field_394++;
                else
                    field_394 = 0;
            } else if (!NEAR()) {
                CLOSE_TIP(clear_window)
            }
        } else {
            CLOSE_TIP(clear_called)
        }
    }
    return (field_200 << 24) + number;
}
#undef EITHER

// --- the mouse --------------------------------------------------------------

// A command of the type given, without parameters
static __forceinline void give(Class_00730f90 *game, WORD type)
{
    Class_0072dd94 *command = make_command(type);
    game->FUN_00491770(command, 0);
    release(command);
}

// What the mouse is doing given up, and the orders kept or the vehicles
// held; orders: also while it shows the place of the orders 0x124 and 0x125
void Class_00730f90::FUN_00489e10(int orders)
{
    if (field_28c) {
        if (field_28c == 1) {
            give(this, 0x11b);
            if (field_344)
                field_344->FUN_004e2ae0(0);
        } else {
            give(this, 0x11e);
            if (field_344)
                field_344->FUN_004e2b20(0);
        }
        field_28c = 0;
    }
    switch (field_204) {
    case 1:
        field_224 = -1;
        field_228 = -1;
        field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        field_204 = 0;
        field_214 = 2;
        break;
    case 4:
        if (orders || (field_214 != 0x161 && field_214 != 0x160)) {
            field_3c.FUN_0053b500();
            field_204 = 0;
            field_214 = 2;
        }
        break;
    case 2:
    case 3:
        field_204 = 0;
        field_214 = 2;
        break;
    }
    field_38 = -1;
}

// Whether any tile of a cell is shown: 0x4819a0's test, by 0x481960
static __forceinline int shown(int x, int y)
{
    int left = x * 4;
    for (int j = y * 4; j <= y * 4 + 3; j++)
        for (int i = left; i <= left + 3; i++)
            if (FUN_00481960(i, j))
                return 1;
    return 0;
}

// Whether an object is among those 0x4814f0 is asked for
static __forceinline int fits(Class_0072b6fc *object, BYTE by, unsigned chassis, unsigned first)
{
    switch (by) {
    case 0:
        return 1;
    case 1:
        return !object->flies();
    case 2:
        return object->flies();
    case 3:
        return object->FUN_00546c40_s294() & 1;
    case 4:
        return ~object->FUN_00546c40_s294() & 1;
    case 5:
        return chassis == (object->field_c & 0xffff0000)
            && (first == -1 && !object->FUN_005463a0(0)
                || object->FUN_005463a0(0)
                    && (object->FUN_005463a0(0)->field_c & 0xffff0000) == first);
    }
    return 0;
}

// The player's units in what's shown selected or not (how as 0x480550's): all
// of them, those that don't fly, those that do, those with or without the bit
// 0 of their slot 294, or those like the one given
int Class_00730f90::FUN_004814f0(BYTE by, BYTE how, Class_00730aec *like)
{
    int any_yet = 0;
    RECT area = {0, 0, 0, 0};
    unsigned chassis, first;
    if (by == 5 && like) {
        chassis = like->field_c & 0xffff0000;
        if (like->FUN_005463a0(0))
            first = like->FUN_005463a0(0)->field_c & 0xffff0000;
        else
            first = -1;
    } else {
        chassis = -1;
        first = -1;
    }
    int layer = !(FUN_00403080(-1) ? surface(FUN_00403080(-1)->FUN_004030c0(-1)) : 0);
    FUN_00481360(&area);
    area.top >>= 2;
    area.bottom >>= 2;
    area.left >>= 2;
    area.right >>= 2;
    for (int row = area.top; row <= area.bottom; row++)
        for (int column = area.left; column <= area.right; column++) {
            if (shown(column, row)) {
                Class_00733c70 *&cell = DAT_009cc8b8[row * GRID_WIDTH + column];
                int i = -1;
                while (List<ByDestructor>::next_live(cell, i)) {
                    Class_0072b6fc *object =
                        static_cast<Class_00730aec *>(cell->field_4[i])->FUN_004775a0();
                    if (is_kind(object, 0xc00101) && is_of(object, field_8)
                        && !(object->field_10[0x4c / 4] & 0x10)
                        && fits(object, by, chassis, first)) {
                        Class_0072b6fc *held;
                        start(held, object);
                        Type_004127b0 at(&object->field_24);
                        if (corners(at.field_0 >> 8, at.field_2 >> 8)
                            && at.field_4 >> 13 == layer) {
                            if (!any_yet) {
                                any_yet = 1;
                                if (how == 0)
                                    FUN_00480330(0);
                            }
                            if (how == 0 || how == 1)
                                FUN_0047fed0(object, 1, field_1c);
                            else
                                FUN_00480330(object);
                        }
                        let_go(held);
                    }
                }
            }
        }
    return any_yet;
}

// Whether a dialog stays as what's selected changes
#define STAYS()                                                                 \
    (DIALOG(16) || DIALOG(17) || DIALOG(20) || DIALOG(22) || DIALOG(10) || DIALOG(12)   \
     || DIALOG(14)                                                              \
     || DIALOG(18) && (((Class_00734c84 *)field_33c)->FUN_0062f4c0() == 1       \
                       || some(&field_c[field_1c])))

// What the interface shows of what's selected, again; mouse: what the mouse
// is doing, and the orders kept, aren't given up
void Class_00730f90::FUN_00489f80(int orders, int all, int mouse)
{
    switch (field_204) {
    case 1:
        if (!mouse) {
            field_224 = -1;
            field_228 = -1;
            field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            field_204 = 0;
            field_214 = 2;
        }
        break;
    case 4:
        if (all || (field_214 != 0x161 && field_214 != 0x160)) {
            field_3c.FUN_0053b500();
            field_204 = 0;
            field_214 = 2;
        }
        break;
    case 2:
    case 3:
        field_204 = 0;
        field_214 = 2;
        break;
    }
    if (!mouse)
        field_38 = -1;
    if (!orders && field_28c && (!mouse || !live(&field_c[field_1c]))) {
        if (field_28c == 1) {
            give(this, 0x11b);
            if (field_344)
                field_344->FUN_004e2ae0(0);
        } else {
            give(this, 0x11e);
            if (field_344)
                field_344->FUN_004e2b20(0);
        }
        field_28c = 0;
    }
    if (live(&field_c[field_1c])) {
        int i = -1;
        field_c[field_1c].FUN_00455890(&i);
        Class_00730aec *first = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
        if (first->FUN_00477690() && bit_of(first->FUN_00477690()) == bit_of(field_8))
            FUN_0048d690();
        else
            field_240.FUN_00478340();
    } else
        field_240.FUN_00478340();
    if (field_344)
        field_344->FUN_004d5490(0);
    if (field_33c) {
        if (field_33c->FUN_00546c50_s3()) {
            if (!STAYS()) {
                field_33c->FUN_006278e0(-1);
                clear_window(field_33c);
            }
        } else
            clear_window(field_33c);
    }
    if (DAT_00a3d258) {
        int shown = DAT_00a3d258->FUN_004f3040();
        if (shown == 1)
            FUN_00652a70(1);
        else if (shown == 2)
            FUN_00652a70(0);
    }
    if (!all) {
        if (field_34c)
            field_34c->FUN_004eee10();
        if (field_350)
            field_350->FUN_004efe60();
        if (field_354)
            field_354->FUN_004f13b0();
    }
    field_3c.FUN_0053ea40();
    FUN_004834c0();
}

// The left button dragged: a rectangle drawn from where it was pressed
int Class_00730f90::FUN_00487c80(const Type_004127b0 *from, const Type_004127b0 *position, BYTE keys)
{
    if (stopped())
        return 1;
    if (field_204 != 1) {
        if (DAT_00a3d520 & 2)
            return 1;
        if (field_204 == 4)
            field_3c.FUN_0053b500();
        field_204 = 1;
        if (CONTROL())
            field_205 = 1;
        else if (ALT())
            field_205 = 2;
        else
            field_205 = 0;
        FUN_004834c0();
    }
    int x = DAT_009dcd8c;
    int y = DAT_009dcd90;
    if (field_224 == -1) {
        if (x != -1) {
            field_224 = x;
            field_228 = y;
            field_22c.field_0 = field_224;
            field_22c.field_2 = field_228;
            field_22c.field_4 = position->field_4;
            field_232.copy(field_22c);
            field_238 = DAT_009dc880;
            field_3c.FUN_0053d860(1, &field_22c, &field_232, field_238, field_205);
        }
    } else if (x != -1) {
        Type_004127b0 to(x, y, position->field_4);
        if (!same(to, field_232)) {
            field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            field_232.copy(to);
            field_238 = DAT_009dc880;
            field_3c.FUN_0053d860(1, &field_22c, &field_232, field_238, field_205);
        }
    }
    return 1;
}

// The left button pressed: where a drag would begin
int Class_00730f90::FUN_00487e70(const Type_004127b0 *position, int a)
{
    if (!stopped() && field_204 != 1 && !(DAT_00a3d520 & 2)) {
        field_8->FUN_004c82b0();
        field_224 = DAT_009dcd8c;
        field_228 = DAT_009dcd90;
        if (field_224 != -1) {
            field_232.field_0 = field_22c.field_0 = field_224;
            field_232.field_2 = field_22c.field_2 = field_228;
            field_232.field_4 = field_22c.field_4 = position->field_4;
            field_238 = DAT_009dc880;
        }
    }
    return 1;
}

// The left button let go of after a drag: what the rectangle holds selected,
// by the tiles or by the camera (a switch)
int Class_00730f90::FUN_00487f10(const Type_004127b0 *position, int b)
{
    if (stopped())
        return 1;
    if (field_204 == 1) {
        FUN_00489e10(0);
        field_224 = -1;
        field_228 = -1;
        if (!DAT_007456f8) {
            FUN_00480550(field_22c.field_0, field_22c.field_2, field_232.field_0,
                         field_232.field_2, !surface_shown(), field_205);
            field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            FUN_00489f80(1, 0, 0);
        } else {
            FUN_00480930(field_22c.field_0, field_22c.field_2, field_232.field_0,
                         field_232.field_2, !surface_shown(), field_238, field_205);
            field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            FUN_00489f80(1, 0, 0);
        }
    } else
        FUN_00488460();
    return 1;
}

// The orders the mouse gives, by the cursor shown: over a tile and over an
// object. 2 is none, 0x34 the one chosen (+0x1e4).
struct Type_0072e86c {
    WORD field_0;                       // over a tile
    WORD field_2;                       // over an object
};
extern "C" const Type_0072e86c DAT_0072e86c[];
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's entry
extern "C" int DAT_0075e650;            // the place of the command 0xa2, held down to go on
                                        // putting the same building

// How long the cursor shows an order was given, by the order
static __forceinline int shown_for(int type)
{
    switch (type) {
    case 7:
    case 0x1d:
        return 0x21;
    case 8:
    case 9:
    case 0x120:
        return 0x22;
    default:
        return 0x23;
    }
}

// Whether what's selected begins with an object that isn't the player's
#define ANOTHERS(first)                                                         \
    (first->FUN_00477690() && bit_of(first->FUN_00477690()) != bit_of(field_8))

// The tile a position is on, and its layer
static __forceinline void tile_of(Type_004127b0 &tile, const Type_004127b0 &position)
{
    Type_004127b0 at(&position);
    at.field_0 >>= 8;
    at.field_2 >>= 8;
    at.field_4 >>= 13;
    tile.FUN_0042cb30(&at);
}

// Whether an order can be given in a layer, by its entry's field_5: 3 in
// both, 1 above ground, 2 underground
static __forceinline int fits_layer(int where, int layer)
{
    return where == 3 || where == 1 && layer == 0 || where == 2 && layer == 1;
}

void Class_00730f90::FUN_00488d60(Held<Class_00730aec> object)
{
    int cursor;
    switch (cursor = FUN_00481e10(object.field_0)) {
    case 0:
        break;
    case 1:
        break;
    default: {
        int i = -1;
        if (List<ByDestructor>::next_live(field_c[field_1c].field_0, i)) {
            Class_00730aec *first = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
            if (ANOTHERS(first))
                break;
        }
        Type_004127b0 found(Type_004127b0::unset);
        tile_of(found, object.field_0->field_24);
        Type_004127b0 tile(&found);
        WORD type = DAT_0072e86c[cursor].field_2;
        if (type == 0x40)
            type = field_214;
        if (type == 2)
            break;
        int number = type;
        const Type_004589d0 *entry = FUN_00458a60(number);
        if (!fits_layer(entry->field_5, tile.field_4))
            break;
        int ticks = shown_for(number);
        field_1fc = DAT_00759f2c;
        field_200 = ticks;
        Class_0072dd94 *command = make_command(number);
        command->field_10[0] = tile.field_0;
        command->field_10[1] = tile.field_2;
        command->field_10[2] = tile.field_4;
        share_object(command->field_24, object.field_0);
        FUN_00491770(command, 0);
        release(command);
        break;
    }
    case 2:
        if (is_kind(object.field_0, 0x101)) {
            Class_0072b6fc *unit = (Class_0072b6fc *)object.field_0;
            FUN_00489e10(0);
            if (CONTROL()) {
                if (!unit->FUN_0049bd90_s295()) {
                    field_1fc = DAT_00759f2c;
                    field_200 = 0x20;
                    FUN_0047fed0(unit, 1, field_1c);
                }
            } else if (ALT()) {
                if (unit->FUN_0049bd90_s295()) {
                    field_1fc = DAT_00759f2c;
                    field_200 = 0x20;
                    FUN_00480330(unit);
                }
            } else {
                field_1fc = DAT_00759f2c;
                field_200 = 0x20;
                FUN_00480330(0);
                if (unit)
                    FUN_0047fed0(unit, 1, field_1c);
            }
            FUN_00489f80(1, 0, 0);
        }
    }
}

void Class_00730f90::FUN_004889f0(int x, int y)
{
    int cursor;
    switch (cursor = FUN_00481c60(x, y)) {
    case 0:
        return;
    case 1:
        return;
    case 2:
        return;
    }
    int i = -1;
    if (List<ByDeleting>::next_live(field_c[field_1c].field_0, i)) {
        Class_00730aec *first = (Class_00730aec *)field_c[field_1c].field_0->field_4[i];
        if (ANOTHERS(first))
            return;
    }
    WORD type = DAT_0072e86c[cursor].field_0;
    if (type == 0x40)
        type = field_214;
    if (type == 2)
        return;
    int number = type;
    Type_004589d0 *entry = FUN_00458a60(number);
    int layer = !(FUN_00403080(-1) ? surface(FUN_00403080(-1)->FUN_004030c0(-1)) : 0);
    if (!fits_layer(entry->field_5, layer))
        return;
    int ticks = shown_for(number);
    field_1fc = DAT_00759f2c;
    field_200 = ticks;
    Class_0072dd94 *command = make_command(number);
    command->field_10[0] = x;
    command->field_10[1] = y;
    command->field_10[2] = layer;
    clear(command->field_24, DAT_00730f8c);
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048d2d0()
{
    field_218 = 0;
    field_21c = 0;
    switch (field_204) {
    case 1:
        field_224 = -1;
        field_228 = -1;
        field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        break;
    case 4:
        field_3c.FUN_0053b500();
        break;
    }
}

// The same, inline
static __forceinline void leave(Class_00730f90 *game)
{
    game->field_218 = 0;
    game->field_21c = 0;
    switch (game->field_204) {
    case 1:
        game->field_224 = -1;
        game->field_228 = -1;
        game->field_3c.FUN_0053d860(0, &game->field_22c, &game->field_232, game->field_238, game->field_205);
        break;
    case 4:
        game->field_3c.FUN_0053b500();
        break;
    }
}

// Whether a command can be given in a layer, by its entry
static __forceinline int allowed(int number, int layer)
{
    Type_004589d0 *entry = FUN_00458a60(number);
    return fits_layer(entry->field_5, layer);
}

// What the mouse shows the place of ordered there: by +0x1e0, a tile, a line
// or two tiles, a building
void Class_00730f90::FUN_0048d000()
{
    switch (field_210) {
    case 0: {
        Type_004127b0 tile(0, 0, 0);
        field_3c.FUN_0053b9a0(&tile);
        Type_004589d0 *entry = FUN_00458a60(field_214);
        if (!fits_layer(entry->field_5, tile.field_4))
            return;
        Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
        command = command ? command->FUN_00455b50(field_214) : 0;
        command->field_10[0] = tile.field_0;
        command->field_10[1] = tile.field_2;
        command->field_10[2] = tile.field_4;
        FUN_00491770(command, 0);
        release(command);
        break;
    }
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6: {
        Type_004127b0 from(0, 0, 0);
        Type_004127b0 to(0, 0, 0);
        field_3c.FUN_0053ba90(&from, &to);
        Type_004589d0 *entry = FUN_00458a60(field_214);
        if (!fits_layer(entry->field_5, from.field_4))
            return;
        Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
        command = command ? command->FUN_00455b50(field_214) : 0;
        command->field_10[0] = from.field_0;
        command->field_10[1] = from.field_2;
        command->field_10[2] = from.field_4;
        command->field_10[3] = to.field_0;
        command->field_10[4] = to.field_2;
        command->field_10[5] = to.field_4;
        if (field_21c) {
            command->field_1c = field_220;
            field_21c = 0;
        }
        FUN_00491770(command, 0);
        release(command);
        break;
    }
    case 7:
    case 8: {
        int index;
        Type_004127b0 tile(0, 0, 0);
        int direction;
        field_3c.FUN_0053b9d0(&index, &tile, &direction);
        Type_004589d0 *entry = FUN_00458a60(field_214);
        if (!fits_layer(entry->field_5, tile.field_4))
            return;
        Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
        command = command ? command->FUN_00455b50(field_214) : 0;
        command->field_10[0] = tile.field_0;
        command->field_10[1] = tile.field_2;
        command->field_10[2] = tile.field_4;
        command->field_10[3] = direction;
        command->field_1c = index;
        FUN_00491770(command, 0);
        release(command);
        break;
    }
    }
}

// The mouse's button on a tile, while a building's held: put there if it can
// be, and maybe another of it held
#define PUT(x, y, is_surface, leave_it)                                         \
    {                                                                           \
        int border = field_8->FUN_004c82b0()->field_34;                         \
        if (x > edges.left + border && x < edges.right - border - 1             \
            && y > edges.top + border && y < edges.bottom - border - 1          \
            && FUN_00481c60(x, y) != 1) {                                       \
            field_1fc = DAT_00759f2c;                                           \
            field_200 = 0x23;                                                   \
            int again = -1;                                                     \
            if (field_210 == 7)                                                 \
                again = field_3c.field_4c;                                      \
            if (field_3c.FUN_0053ae20(x, y, !is_surface)) {                     \
                field_3c.FUN_0053d590();                                        \
                FUN_0048d000();                                                 \
                field_204 = 0;                                                  \
                field_214 = 2;                                                  \
                FUN_004834c0();                                                 \
            }                                                                   \
            if (again != -1 && more()) {                                        \
                if (field_8->field_8->field_2c != 3) {                          \
                    leave_it;                                                   \
                    const Type_004589d0 *entry = FUN_00458a60(0x20);            \
                    if (entry)                                                  \
                        field_3c.FUN_00539510(again, entry->field_5);           \
                    else                                                        \
                        field_3c.FUN_00539510(again, 3);                        \
                    field_204 = 4;                                              \
                    field_210 = 7;                                              \
                    field_214 = 0x20;                                           \
                    field_208 = 0x15;                                           \
                    field_20c = 0;                                              \
                    FUN_004891f0(0);                                            \
                    FUN_004834c0();                                             \
                } else                                                          \
                    FUN_0048c410(again);                                        \
            }                                                                   \
        }                                                                       \
    }

// Whether another of the building just put is held: while the key for it's
// down for the race 3, and for the others while +0x238 is set
__forceinline int Class_00730f90::more()
{
    if (field_8->field_8->field_2c != 3)
        return field_28c != 0;
    return DAT_0075e650 != -1 && DAT_00a3d420[DAT_0075eb70[DAT_0075e650].field_4] & 0x80;
}

void Class_00730f90::FUN_00488460()
{
    if (DAT_00a3d520 & 2)
        return;
    Class_00730aec *over = DAT_009dcd10;
    if (over) {
        switch (field_204) {
        case 0:
            FUN_00488d60(over);
            break;
        case 2:
            FUN_00488d60(over);
            field_204 = 0;
            field_214 = 2;
            FUN_004834c0();
            break;
        case 3:
            FUN_00488d60(over);
            break;
        case 4: {
            RECT edges = field_8->FUN_004c82b0()->field_8;
            int x = DAT_009dcd8c;
            int y = DAT_009dcd90;
            PUT(x, y, (FUN_00403080(-1) ? surface(FUN_00403080(-1)->FUN_004030c0(-1)) : 0),
                FUN_0048d2d0())
            break;
        }
        }
        return;
    }
    RECT edges = field_8->FUN_004c82b0()->field_8;
    int x = DAT_009dcd8c;
    int y = DAT_009dcd90;
    if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
        switch (field_204) {
        case 0:
            FUN_004889f0(x, y);
            break;
        case 2:
            FUN_004889f0(x, y);
            field_204 = 0;
            field_214 = 2;
            FUN_004834c0();
            break;
        case 3:
            FUN_004889f0(x, y);
            break;
        case 4:
            PUT(x, y, (current_view() ? surface(current_view()->FUN_004030c0(-1)) : 0), leave(this))
            break;
        }
    }
}

// The right button, let go of: a move there, if what's selected can be given
// one
int Class_00730f90::FUN_004880f0(const Type_004127b0 *position, int a)
{
    if (stopped())
        return 1;
    if (field_240.FUN_00477e00(7) != -1) {
        Class_0072dd94 *command = make_command(7);
        command->field_10[0] = high_byte(position->field_0);
        command->field_10[1] = high_byte(position->field_2);
        command->field_10[2] = !(current_view() ? surface(FUN_00403080(-1)->FUN_004030c0(-1)) : 0);
        clear(command->field_24, DAT_00730f8c);
        FUN_00491770(command, 0);
        release(command);
        return 1;
    }
    if (field_214 == 0x120) {
        FUN_004889f0(high_byte(position->field_0), high_byte(position->field_2));
        if (field_204 == 2) {
            field_204 = 0;
            field_214 = 2;
            FUN_004834c0();
        }
    } else if (field_214 >= 0x12f && field_214 <= 0x134) {
        FUN_004889f0(high_byte(position->field_0), high_byte(position->field_2));
        if (field_204 == 2) {
            field_204 = 0;
            field_214 = 2;
            FUN_004834c0();
        }
    }
    return 0;
}

// The panel's first tab chosen again
static __forceinline void first_tab(Class_00730f90 *game)
{
    if (DAT_00745710 && game->field_344 && DAT_00752078 & 0x10)
        game->FUN_0048ba70(game->field_358[0]);
}

// A double click: every vehicle of the kind of the one under the mouse
int Class_00730f90::FUN_004882c0(const Type_004127b0 *position, int b)
{
    if (stopped())
        return 1;
    Class_00730aec *object = DAT_009dcd10;
    if (object && is_kind(object, 0xc00101) && is_of(object, field_8)
        && FUN_00481e10(object) == 2) {
        BYTE keys = held_keys();
        FUN_00489e10(0);
        if (FUN_004814f0(5, keys, object)) {
            field_1fc = DAT_00759f2c;
            field_200 = 0x20;
        }
        FUN_00489f80(1, 0, 0);
        first_tab(this);
        return 1;
    }
    first_tab(this);
    return 0;
}

// --- the groups buildings' vehicles go to -----------------------------------

// A building's place among those with groups, and a kind's among one's
static __forceinline int place_of(const Class_00730f90 *game, Class_0073d150 *building)
{
    for (int i = 0; i < game->field_e8.field_8; i++)
        if (building == *&game->field_e8.field_4[i].field_0)
            return i;
    return -1;
}
static __forceinline int entry_of(const Type_00490760 *building, int kind)
{
    for (int i = 0; i < building->field_4.field_8; i++) {
        Type_00490d20 entry = building->field_4.field_4[i];
        if (kind == entry.field_0)
            return i;
    }
    return -1;
}

// A building's entry before it's in the array, made by a call
struct MadeEntry {
    Class_0073d150 *field_0;
    Class_00731138 field_4;
};

// The building selected alone has the vehicles of the kind the mouse is over
// put in a group as they're made, or no longer if that's the group they went
// to. The kind's button is told of the group.
int Class_00730f90::FUN_00490300(int group)
{
    Class_0073d150 *building = only_one(this);
    if (!building || !is_kind(building, 0x10101) || !has(field_8, (Class_00730aec *)building)
        || !((Class_0072c744 *)building)->FUN_0042ea00())
        return 0;
    int kind = -1;
    int button = -1;
    if (!DAT_00a3d258)
        return 0;
    Class_0073c5d0 *page = DAT_00a3d258->FUN_004f4bb0(&kind, &button);
    if (kind == -1)
        return 0;
    int place = place_of(this, building);
    if (place == -1) {
        MadeEntry made;
        made.field_0 = 0;
        made.field_4.FUN_00490700();
        hold(made.field_0, building);
        Class_00731034 *buildings = &field_e8;
        int last = buildings->field_8;
        buildings->FUN_00496850(last + 1, -1, 1);
        Type_00490760 *to = &buildings->field_4[last];
        hold(to->field_0, made.field_0);
        to->field_4.FUN_00496290(made.field_4.field_8, -1, 1);
        Type_00490d20 *out = to->field_4.field_4;
        const Type_00490d20 *from = made.field_4.field_4;
        for (int count = made.field_4.field_8; count; count--)
            *out++ = *from++;
        place = last;
        made.field_4.FUN_00496470();
        let_go(made.field_0);
    }
    int entry = entry_of(&field_e8.field_4[place], kind);
    if (entry == -1) {
        Class_00731138 *entries = &field_e8.field_4[place].field_4;
        Type_00490d20 made;
        made.field_0 = kind;
        entry = entries->field_8;
        entries->FUN_00496290(entry + 1, -1, 1);
        entries->field_4[entry] = made;
    }
    Type_00490760 *kept = &field_e8.field_4[place];
    int &goes = kept->field_4.field_4[entry].field_4;
    if (goes != group) {
        goes = group;
        if (page)
            ((Class_00734448 *)page)->FUN_004f6300(kind, button, group);
        return 1;
    }
    int move = kept->field_4.field_8 - (entry + 1);
    if (move)
        memcpy(&kept->field_4.field_4[entry], &kept->field_4.field_4[entry + 1],
               move * sizeof *kept->field_4.field_4);
    kept->field_4.field_8--;
    if (page)
        ((Class_00734448 *)page)->FUN_004f6300(kind, button, -1);
    if (field_e8.field_4[place].field_4.field_8 == 0)
        field_e8.remove_at(place);
    return 1;
}

extern "C" int __stdcall FUN_00484b70(int level, int view, int again);  // a level shown in a view

// Whether an object is the one selected, by itself
static __forceinline int selected_alone(Class_00730f90 *game, Class_0073d150 *object)
{
    int i = -1;
    if (!List<ByDestructor>::next_live(game->field_c[game->field_1c].field_0, i))
        return 0;
    if (at(&game->field_c[game->field_1c], 0) != object)
        return 0;
    return !List<ByDestructor>::next_live(game->field_c[game->field_1c].field_0, i);
}

// An item of a page pressed: its object selected, with control beside the
// others, with alt or without in their place. Another player's only for the
// page of those, and where its level can be shown.
void Class_00730f90::FUN_0048bc80(Class_0073d150 *pressed, int a, int ctrl, int shift, int anothers)
{
    Class_0072b6fc *object = (Class_0072b6fc *)pressed;
    if (!(object->field_4 & 4) && !is_kind(object, 0x20101))
        return;
    if (object->field_10[0x13] & 0x10)
        return;
    Class_00733b90 *own = field_8;
    if (object->FUN_00477690() == own) {
        if (!selected_alone(this, object) || shift) {
            FUN_00489e10(0);
            if (ctrl)
                FUN_0047fed0(object, 1, field_1c);
            else if (shift)
                FUN_00480330(object);
            else {
                FUN_00480330(0);
                FUN_0047fed0(object, 1, field_1c);
            }
            FUN_00489f80(1, 0, 0);
        }
    } else {
        if (!anothers || shift)
            return;
        Class_0073a940 *level = DAT_00767aac[object->FUN_00477690()->FUN_004c82c0()];
        if (!level || !FUN_00403080(-1) || !FUN_00654380(level, FUN_00403080(-1), 0))
            return;
        if (!selected_alone(this, object)) {
            FUN_00489e10(0);
            FUN_00480330(0);
            FUN_0047fed0(object, 1, field_1c);
            FUN_00489f80(1, 0, 0);
        }
    }
    if (a && field_344 && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[0]);
}

// The view moved to an object, or to the unit of a list; its other side
// shown first if it's there
#define TO_ITS_PLACE(object, camera)                                            \
    if (is_kind(object, 0x20101))                                               \
        object = ((Class_00733594 *)object)->FUN_004c2f70();                    \
    if (!object)                                                                \
        return;                                                                 \
    Type_004127b0 place = object->field_24;                                     \
    int x = high_byte(place.field_0);                                           \
    int y = high_byte(place.field_2);                                           \
    if (place.field_4 >> 13 != !FUN_00404130(-1))                               \
        FUN_00484b70(!FUN_00404130(-1), -1, 0);                                 \
    if (!current_view())                                                        \
        return;                                                                 \
    Class_0073c824 *shown = camera;                                             \
    if (shown)                                                                  \
        shown->FUN_0065b060(x, y, 1);

// An item pressed twice: its object looked at
void Class_00730f90::FUN_0048bea0(Class_0073d150 *pressed, int anothers)
{
    Class_00730aec *object = (Class_00730aec *)pressed;
    if (object && object->FUN_00477690() == field_8) {
        TO_ITS_PLACE(object, current_view()->field_20[current_view()->field_1c])
    } else {
        // the original asks no object at all here too
        if (!anothers)
            return;
        Class_0073a940 *level = DAT_00767aac[object->FUN_00477690()->FUN_004c82c0()];
        if (!level || !current_view() || !FUN_00654380(level, current_view(), 0))
            return;
        TO_ITS_PLACE(object, current_view()->FUN_004030c0(-1))
    }
}
