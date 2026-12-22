// The dialog that makes and changes units (src/dialog.h's Class_00734658):
// its models listed and shown, the unit changed to the design, the design's
// parts listed with what they cost, its texts; and the records' pages.
// src/design.cpp and src/construction.cpp have the rest.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "lists.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "state.h"
#include "unit.h"
#include "unitbase.h"
#include "widgets.h"

#pragma inline_depth(255)

// What it changes, kept while it's open
extern "C" Class_00730aec *DAT_00780e0c;

// How a model is turned, but for an entry's own
extern "C" float DAT_00746564;
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;

// The buildings of the player's that make units (src/itempages.cpp)
extern "C" void __stdcall FUN_004ef920(Class_0072bcd4 *buildings);
extern "C" unsigned __stdcall FUN_00475710(const Class_00732cc0 *record, int *weapon, int *b);
extern "C" const Type_004e4970 *__stdcall FUN_004e47c0(const Class_00732cc0 *record,
                                                       Class_0073ae94 **meshes, int page);

// A function's own static text, let go of beside the others (src/design.cpp)
#define TEXT_ELSEWHERE(text, destroyed)                                         \
    extern "C" LSType_00715ff0 text;                                            \
    extern "C" void destroyed();

// Nine meshes, held while a picture is given them
static __forceinline void drop_meshes(Class_0073ae94 **end)
{
    for (int i = 9; i; i--)
        if (*--end)
            (*end)->FUN_005efa20();
}

// An array of counted objects emptied, inline
static __forceinline void empty_objects(Class_0072bcd4 &array)
{
    if (array.field_8 > 0) {
        Class_0073d150 **element = array.field_4;
        for (int count = array.field_8; count; count--, element++)
            ((Type_00404820 *)element)->FUN_00404820(0);
        array.field_8 = 0;
    }
}

// --- the models --------------------------------------------------------------------

TEXT_ELSEWHERE(DAT_00780d68, FUN_00500cb0)
extern "C" BYTE DAT_00780d6c;

// A model's picture and its state's text shown again
void Class_00734658::FUN_00500970(Class_00730aec *object)
{
    LSType_00715ff0 state;
    state.init();
    Class_0073ae94 *meshes[9];
    memset(meshes, 0, sizeof meshes);
    if (!object) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    int model = place_of(DAT_00780e18, (Class_0073d150 *)object);
    if (model == -1 || !model_shown(model)) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    if (model - field_260 >= field_348.field_8) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    Class_0073bd58 *button = (Class_0073bd58 *)field_348.field_4[model - field_260];
    const Type_004e4970 *look = FUN_004e4970(object, meshes, 1);
    if (DAT_0078143c)
        button->FUN_0062ec80(meshes, DAT_00767a68->FUN_0047e0a0()->field_8->field_38, DAT_0074655c,
                             DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);
    else {
        int colour = DAT_00767a68->FUN_0047e0a0()->field_8->field_38;
        button->FUN_0062ec80(meshes, colour, look ? look->field_0[2] : 2.0f,
                             look ? look->field_0[0] : 0.0f, look ? look->field_0[1] : 0.0f,
                             look ? look->field_0[3] : 0.0f, look ? look->field_0[4] : 1.0f);
    }
    if (DAT_0078143c)
        button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
    else
        button->FUN_0062ed00(0.1f, 0.0f, 0.0f);
    if (((Class_0072b6fc *)object)->FUN_00411370()) {
        START_STATIC(DAT_00780d68, DAT_00780d6c, 1, FUN_00500cb0)
        look_up(DAT_00780d68, "translateBuildingStateUpgrading");
        state.ref(&DAT_00780d68);
    } else
        empty_text(state);
    if (model - field_260 < field_3ac.field_8)
        field_3ac.field_4[model - field_260]->FUN_0062b8c0(&state);
    drop_meshes(&meshes[9]);
    state.release();
}

// The player's buildings that can make units, by their entries, and the
// vehicles of a race
extern "C" void __stdcall FUN_00505480(Class_0072bcd4 *models)
{
    FUN_004ef920(models);
    if (DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_1b4[6].field_8 <= 0)
        return;
    Class_0072bcd4 **list = DAT_00767a68->FUN_0047e0a0()->FUN_004cb620();
    int first = models->field_8;
    Class_0073d150 *object = 0;
    int index = -1;
    while (List<ByDeleting>::next_live(*list, index)) {
        hold(object, (*list)->field_4[index]);
        int count = models->field_8;
        int i;
        for (i = first; i < count; i++) {
            if (((Class_00730aec *)models->field_4[i])->field_c
                > ((Class_00730aec *)object)->field_c) {
                insert_at(models, i, object);
                break;
            }
        }
        if (i == count)
            add(models, object);
    }
    if (DAT_00767a68->FUN_0047e0a0()->field_8->field_2c == 3) {
        list = DAT_00767a68->FUN_0047e0a0()->FUN_004cb640();
        index = -1;
        while (List<Inline>::next_live(*list, index))
            add(models, (*list)->field_4[index]);
    }
    release(object);
}

void Class_00734658::FUN_00505000(int keep)
{
    empty_objects(DAT_00780e18);
    if (field_40c.field_8 > 0)
        field_40c.field_8 = 0;
    if (field_420.field_8 > 0)
        field_420.field_8 = 0;
    FUN_00505480(&DAT_00780e18);
    int i, count = DAT_00780e18.field_8;
    for (i = 0; i < count;) {
        if (((Class_0072c744 *)DAT_00780e18.field_4[i])->FUN_00434710())
            i++;
        else {
            List<ByDestructor>::remove_at(&DAT_00780e18, i);
            count--;
        }
    }
    field_40c.FUN_006c5cd0(count, -1, 1);
    field_420.FUN_006c5cd0(count, -1, 1);
    for (i = 0; i < count; i++) {
        field_40c.field_4[i] = ((Class_00730aec *)DAT_00780e18.field_4[i])->GetHP();
        field_420.field_4[i] = ((Class_00730aec *)DAT_00780e18.field_4[i])->GetShield();
    }
    FUN_005058d0(field_260);
    if (DAT_00780df8.field_8 > 0) {
        if (!DAT_00780e0c)
            empty_objects(DAT_00780df8);
        else if (!keep)
            FUN_005036c0(DAT_00780e0c);
        else {
            count = DAT_00780df8.field_8;
            for (i = 0; i < count;) {
                Class_0073d150 *object = DAT_00780df8.field_4[i];
                if (place_of(DAT_00780e18, object) != -1)
                    i++;
                else {
                    List<ByDestructor>::remove_at(&DAT_00780df8, i);
                    count--;
                }
            }
        }
    }
    press_same(1);
    FUN_00509610();
}

// Every control of an array closed, and the array emptied
#define CLOSE_CONTROLS(controls)                                                \
    count = controls.field_8;                                                   \
    for (i = 0; i < count; i++)                                                 \
        controls.field_4[i]->FUN_0062b190();                                    \
    if (controls.field_8 > 0)                                                   \
        controls.field_8 = 0;

void Class_00734658::LS_00507eb0()
{
    int i, count;
    CLOSE_CONTROLS(field_370)
    CLOSE_CONTROLS(field_384)
    CLOSE_CONTROLS(field_398)
    CLOSE_CONTROLS(field_3ac)
    CLOSE_CONTROLS(field_3c0)
    CLOSE_CONTROLS(field_3d4)
    CLOSE_CONTROLS(field_3e8)
    CLOSE_TIPS(field_35c)
    CLOSE_CONTROLS(field_348)
    set_button(0x6039, 0);
    set_button(0x603a, 0);
}

TEXT_ELSEWHERE(DAT_00780d04, FUN_00505ca0)
extern "C" BYTE DAT_00780d08;

// An entry's name in the player's language, by its id, or an empty text
static __forceinline void name_of(int id, LSType_00715ff0 &name)
{
    if ((id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c) {
        Type_006fe590 key;
        key.make("translate");
        key.append(DAT_00767ac0.field_4.field_4[id >> 16].field_10[id & 0xffff].field_4);
        if (!look_up_text(&name, key.field_0->field_c))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

void Class_00734658::FUN_005058d0(int model)
{
    START_STATIC(DAT_00780d04, DAT_00780d08, 1, FUN_00505ca0)
    Class_0073ae94 *meshes[9];
    memset(meshes, 0, sizeof meshes);
    field_260 = model;
    LS_00507eb0();
    int last = DAT_00780e18.field_8 - 1;
    if (field_274 + field_260 <= last) {
        last = field_274 + field_260 - 1;
        if (last >= DAT_00780e18.field_8)
            last = DAT_00780e18.field_8 - 1;
    }
    for (int i = field_260; i <= last; i++) {
        name_of(((Class_00730aec *)DAT_00780e18.field_4[i])->field_c, DAT_00780d04);
        const Type_004e4970 *look = FUN_004e4970((Class_00730aec *)DAT_00780e18.field_4[i], meshes,
                                                 1);
        Class_0072c744 *building = (Class_0072c744 *)DAT_00780e18.field_4[i];
        int number = building->field_f8;
        if (number == -1 && building->field_154)
            number = building->field_154->field_f8;
        int shield = building->FUN_005463b0_s51()
                         ? field_420.field_4[i] * 100
                               / ((Class_00730aec *)DAT_00780e18.field_4[i])->FUN_005463b0_s51()
                         : -1;
        building = (Class_0072c744 *)DAT_00780e18.field_4[i];
        int hp = field_40c.field_4[i] * 100 / building->FUN_005463b0_s49();
        FUN_004ff840(i - field_260, &DAT_00780d04, number,
                     DAT_00767a68->FUN_0047e0a0()->field_24 == 1, building->field_110 == 0,
                     building->field_114 == 0, building->field_4 & 8, building->FUN_00411370(), hp,
                     shield, meshes, look);
    }
    drop_meshes(&meshes[9]);
}

// --- a record shown -------------------------------------------------------------------

void Class_00734658::FUN_00503800(int id)
{
    Class_00732cc0 *record = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052d3a0(id);
    if (!record)
        return;
    field_94 = 3;
    field_168 = id;
    {
        Type_004b9770 design;
        design.FUN_004b97c0(record);
        field_1b0 = design;
        design.field_68.release();
    }
    FUN_00506b10(&field_1b0);
    field_18c = -1;
    FUN_00507b20(&field_1b0);
    int cost, time, a, b, c, d;
    FUN_00509770(record, &cost, &time, &a, &b, &c, &d);
    int e, f, g, h, k;
    DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052b390(record, &e, &f, &g, &h, &k);
    FUN_00507c10(1, a, b, c, d);
    FUN_00508300(1, e, f, g, h, k);
    FUN_00508bb0(1, cost);
    FUN_00508d70(1, time);
    Class_0073badc *name = (Class_0073badc *)FUN_0062a140(0x6029);
    if (name)
        name->FUN_0062b8c0(&field_1b0.field_68);
    field_248 = 0;
    field_24c = 0;
    field_2b8->FUN_0062b3e0(0);
    field_2bc->FUN_0062b3e0(0);
    field_180 = FUN_00475710(record, &field_184, &field_188);
    FUN_00506420(field_1b0.field_8);
    FUN_00507950();
    field_9c = 0;
    field_a0 = -1;
    {
        Type_004b9770 empty;
        field_a4 = *empty.FUN_004b9770();
        empty.field_68.release();
    }
    if (field_19c.field_8 > 0)
        choose_kind(field_19c.field_4[0]);
}

// --- the unit changed --------------------------------------------------------------------

extern "C" Class_0072bca8 DAT_00780d10; // the orders to change
extern "C" void FUN_00504f80();
extern "C" BYTE DAT_00780d24;

static __forceinline void empty_orders()
{
    if (DAT_00780d10.field_8 > 0) {
        Class_0073d150 **element = (Class_0073d150 **)DAT_00780d10.field_4;
        for (int count = DAT_00780d10.field_8; count; count--, element++)
            ((Type_00404820 *)element)->FUN_00404820(0);
        DAT_00780d10.field_8 = 0;
    }
}

// An order to change what's in a place: what it does is in bits, 1 the
// equipment, 2 what's in the equipment's own place
static __forceinline Class_0072dd94 *change_place(int bits, int place, int equipment, int upper,
                                                  Class_0073d150 *unit)
{
    Class_0072dd94 *command = make_command(0x157);
    command->field_10[0] = bits;
    command->field_10[1] = place;
    command->field_1c = equipment;
    command->field_20 = upper;
    hold(command->field_24, unit);
    return command;
}

// The unit, and those of the same make that are marked with it, ordered to
// become what the design is
void Class_00734658::FUN_005047f0()
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0073d150 *unit = 0;
    if (!(DAT_00780d24 & 1)) {
        DAT_00780d24 |= 1;
        start_array(DAT_00780d10);
        atexit(FUN_00504f80);
    }
    empty_orders();
    if (DAT_00780e0c) {
        int count = DAT_00780df8.field_8 + 1;
        for (int i = 0; i < count; i++) {
            if (i == 0) {
                hold(unit, (Class_0073d150 *)DAT_00780e0c);
                record = field_114;
            } else {
                hold(unit, DAT_00780df8.field_4[i - 1]);
                Class_00732cc0 made;
                record = *made.FUN_004b92c0((Class_0072b6fc *)DAT_00780df8.field_4[i - 1]);
                made.FUN_004b9460();
            }
            if (field_1b0.field_4 != record.field_18) {
                Class_0072dd94 *command = make_command(0x158);
                command->field_18 = field_1b0.field_4;
                hold(command->field_24, unit);
                add(&DAT_00780d10, command);
                release(command);
            }
            for (int place = 0; place < 4; place++) {
                const Type_004b9770::Place &wanted = field_1b0.field_18[place];
                Class_0072dd94 *command;
                if (wanted.field_8 == record.field_2c[place].field_0) {
                    if (wanted.field_10 == record.field_2c[place].field_4)
                        continue;
                    command = change_place(2, place, wanted.field_10, -1, unit);
                } else if (wanted.field_8 == -1)
                    command = change_place(0, place, -1, -1, unit);
                else if (wanted.field_10 != record.field_2c[place].field_4 && wanted.field_10 != -1)
                    command = change_place(3, place, wanted.field_8, wanted.field_10, unit);
                else
                    command = change_place(1, place, wanted.field_8, -1, unit);
                add(&DAT_00780d10, command);
                release(command);
            }
        }
        DAT_00767a68->FUN_00491810(&DAT_00780d10);
        empty_orders();
        release(unit);
    }
    record.FUN_004b9460();
}

// What an entry costs in the place of another: half if they're of one group
static __forceinline unsigned price(int id, int instead)
{
    unsigned cost = values_of(id)[0x10 / 4].word;
    return (id ^ instead) & 0xffff0000 ? cost : cost >> 1;
}

int Class_00734658::FUN_00509890()
{
    int cost = 0;
    Class_00732cc0 record;
    record.FUN_004b9140();
    int count = DAT_00780df8.field_8 + 1;
    for (int i = 0; i < count; i++) {
        if (i == 0)
            record = field_114;
        else {
            // The others cost nothing if the first doesn't
            if (cost == 0) {
                record.FUN_004b9460();
                return 0;
            }
            Class_00732cc0 made;
            record = *made.FUN_004b92c0((Class_0072b6fc *)DAT_00780df8.field_4[i - 1]);
            made.FUN_004b9460();
        }
        if (record.field_18 != field_1b0.field_4 && field_1b0.field_4 != -1) {
            unsigned group = values_of(record.field_8)[0x64 / 4].word;
            int had = record.field_18 != -1
                          ? values_of((group & 0xffff0000) + record.field_18)[0].word : 0;
            cost += values_of((group & 0xffff0000) + field_1b0.field_4)[0].word - had;
        }
        for (int place = 0; place < 4; place++) {
            int id = field_1b0.field_18[place].field_8;
            if (record.field_2c[place].field_0 != id && id != -1)
                cost += price(id, record.field_2c[place].field_0);
            id = field_1b0.field_18[place].field_10;
            if (record.field_2c[place].field_4 != id && id != -1)
                cost += price(id, record.field_2c[place].field_4);
        }
    }
    record.FUN_004b9460();
    return cost;
}

// Numbers added at another array's end (MFC's Append)
static __forceinline void append_words(Class_0072b6a0 &to, const Class_0072cd70 &from)
{
    int index = to.field_8;
    to.FUN_006c5cd0(index + from.field_8, -1, 1);
    int *word = &to.field_4[index];
    const int *other = (const int *)from.field_4;
    for (int count = from.field_8; count; count--)
        *word++ = *other++;
}

void Class_00734658::FUN_00509c50(int kind)
{
    Class_00735134 *research = DAT_00767a68->FUN_0047e0a0()->field_8->field_58;
    Class_0072b6a0 &parts = field_220;
    if (parts.field_8 > 0)
        parts.field_8 = 0;
    Class_0072b6a0 &costs = field_234;
    if (costs.field_8 > 0)
        costs.field_8 = 0;
    if (kind == -2) {
        // The chassis, the ships only if there's water to sail on
        append_words(parts, research->field_1b4[0]);
        append_words(parts, research->field_1b4[2]);
        for (int level = 0; level < 4; level++) {
            if (DAT_00767aac[level] && DAT_00767aac[level]->field_48.field_14 == 1) {
                append_words(parts, research->field_1b4[1]);
                break;
            }
        }
        int count = parts.field_8;
        for (int i = 0; i < count; i++)
            costs.add_sized(values_of(parts.field_4[i])[0x10 / 4].word);
    } else if (kind == -1) {
        const Type_00550230 *values = values_of(field_1b0.field_0);
        unsigned shields = values[0x64 / 4].word;
        int best = research->FUN_0052c060(shields);
        if (best != -1) {
            best &= 0xffff;
            if ((unsigned)best > (unsigned)values[0x68 / 4].word)
                best = values[0x68 / 4].word;
        }
        int first;
        if (field_90 == 1) {
            if (best < field_114.field_18)
                best = field_114.field_18;
            first = field_114.field_18 != -1 ? field_114.field_18 : 0;
        } else
            first = 0;
        int had = 0;
        if (field_90 == 1 && field_114.field_18 != -1)
            had = values_of((shields & 0xffff0000) + field_114.field_18)[0].word;
        for (int i = first; i <= best; i++) {
            int id = (shields & 0xffff0000) + i;
            parts.add_sized(id);
            int cost = values_of(id)[0].word - had;
            if (cost == 0)
                cost = -1;
            costs.add_sized(cost);
        }
    } else {
        int now = -1;
        unsigned fits;
        if (kind >= 0 && kind <= 3) {
            fits = field_1b0.field_18[kind].field_4;
            if (field_90 == 1)
                now = field_114.field_2c[kind].field_0;
        } else {
            fits = field_1b0.field_18[kind - 4].field_c;
            if (field_90 == 1)
                now = field_114.field_2c[kind - 4].field_4;
        }
        research->FUN_0052d460(fits, &parts);
        int count = parts.field_8;
        for (int i = 0; i < count; i++) {
            int id = parts.field_4[i];
            unsigned cost = values_of(id)[0x10 / 4].word;
            if (id == now)
                costs.add_sized(-1);
            else if (!((id ^ now) & 0xffff0000))
                costs.add_sized(cost >> 1);
            else
                costs.add_sized(cost);
        }
    }
}

// --- its texts ------------------------------------------------------------------------

TEXT_ELSEWHERE(DAT_00780cc0, FUN_005082d0)
TEXT_ELSEWHERE(DAT_00780cbc, FUN_005082a0)
TEXT_ELSEWHERE(DAT_00780cb8, FUN_00508270)
TEXT_ELSEWHERE(DAT_00780cb4, FUN_00508240)
TEXT_ELSEWHERE(DAT_00780cb0, FUN_00508210)
TEXT_ELSEWHERE(DAT_00780cac, FUN_005081e0)
extern "C" BYTE DAT_00780cc4;

// A line with a number added to a text, unless the number is -1
#define ADD_LINE(whole, line, form, guard, bit, destroyed, key, value)          \
    if (value != -1) {                                                          \
        if (!first)                                                             \
            whole.append(L'\n');                                                \
        first = 0;                                                              \
        START_STATIC(form, guard, bit, destroyed)                               \
        look_up(form, key);                                                     \
        FUN_00408c50(&line, form.field_0->field_c, value);                      \
        whole.append(line.field_0->field_c);                                    \
    }

void Class_00734658::FUN_00507c10(int shown, int a, int b, int c, int d)
{
    if (!shown) {
        field_2c0->FUN_0062b3e0(0);
        return;
    }
    field_2c0->FUN_0062b3e0(5);
    START_STATIC(DAT_00780cc0, DAT_00780cc4, 1, FUN_005082d0)
    START_STATIC(DAT_00780cbc, DAT_00780cc4, 2, FUN_005082a0)
    DAT_00780cc0.assign(LSDAT_0077ae2c);
    int first = 1;
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cb8, DAT_00780cc4, 4, FUN_00508270,
             "translateConstructorHP", a)
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cb4, DAT_00780cc4, 8, FUN_00508240,
             "translateConstructorShield", b)
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cb0, DAT_00780cc4, 0x10, FUN_00508210,
             "translateConstructorArmour", c)
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cac, DAT_00780cc4, 0x20, FUN_005081e0,
             "translateConstructorSpeed", d)
    field_2c0->FUN_0062b8c0(&DAT_00780cc0);
}

TEXT_ELSEWHERE(DAT_00780ca4, FUN_00508b80)
TEXT_ELSEWHERE(DAT_00780ca0, FUN_00508b50)
TEXT_ELSEWHERE(DAT_00780c9c, FUN_00508b20)
TEXT_ELSEWHERE(DAT_00780c98, FUN_00508af0)
TEXT_ELSEWHERE(DAT_00780c94, FUN_00508ac0)
TEXT_ELSEWHERE(DAT_00780c90, FUN_00508a90)
TEXT_ELSEWHERE(DAT_00780c8c, FUN_00508a60)
TEXT_ELSEWHERE(DAT_00780c88, FUN_00508a30)
TEXT_ELSEWHERE(DAT_00780c80, FUN_00508a00)
STATIC_TEXT(LSDAT_007a1e24, LS_00509340)
extern "C" BYTE DAT_00780ca8, DAT_00780c84;

void Class_00734658::FUN_00508300(int shown, int a, int b, int c, int d, int e)
{
    if (!shown) {
        field_2c4->FUN_0062b3e0(0);
        return;
    }
    field_2c4->FUN_0062b3e0(5);
    START_STATIC(DAT_00780ca4, DAT_00780ca8, 1, FUN_00508b80)
    START_STATIC(DAT_00780ca0, DAT_00780ca8, 2, FUN_00508b50)
    START_STATIC(DAT_00780c9c, DAT_00780ca8, 4, FUN_00508b20)
    DAT_00780ca4.assign(LSDAT_0077ae2c);
    int first = 1;
    ADD_LINE(DAT_00780ca4, DAT_00780ca0, DAT_00780c98, DAT_00780ca8, 8, FUN_00508af0,
             "translateConstructorDamage", a)
    ADD_LINE(DAT_00780ca4, DAT_00780ca0, DAT_00780c94, DAT_00780ca8, 0x10, FUN_00508ac0,
             "translateConstructorRange", b)
    if (c != -1) {
        if (!first)
            DAT_00780ca4.append(L'\n');
        first = 0;
        if (c) {
            START_STATIC(DAT_00780c90, DAT_00780ca8, 0x20, FUN_00508a90)
            look_up(DAT_00780c90, "translateConstructorShootToAirYes");
            DAT_00780c9c.ref(&DAT_00780c90);
        } else {
            START_STATIC(DAT_00780c8c, DAT_00780ca8, 0x40, FUN_00508a60)
            look_up(DAT_00780c8c, "translateConstructorShootToAirNo");
            DAT_00780c9c.ref(&DAT_00780c8c);
        }
        START_STATIC(DAT_00780c88, DAT_00780ca8, 0x80, FUN_00508a30)
        look_up(DAT_00780c88, "translateConstructorToAir");
        FUN_00408c50(&DAT_00780ca0, DAT_00780c88.field_0->field_c, DAT_00780c9c.field_0->field_c);
        DAT_00780ca4.append(DAT_00780ca0.field_0->field_c);
    }
    if (d != -1 && e != -1) {
        if (!first)
            DAT_00780ca4.append(L'\n');
        START_STATIC(LSDAT_007a1e24, DAT_00780c84, 1, LS_00509340)
        look_up(LSDAT_007a1e24, "translateConstructorAmmoMiner");
        FUN_00408c50(&DAT_00780ca0, LSDAT_007a1e24.field_0->field_c, d, e);
        DAT_00780ca4.append(DAT_00780ca0.field_0->field_c);
    } else if (d != -1 || e != -1) {
        if (!first)
            DAT_00780ca4.append(L'\n');
        START_STATIC(DAT_00780c80, DAT_00780c84, 2, FUN_00508a00)
        look_up(DAT_00780c80, "translateConstructorAmmo");
        FUN_00408c50(&DAT_00780ca0, DAT_00780c80.field_0->field_c, d != -1 ? d : e);
        DAT_00780ca4.append(DAT_00780ca0.field_0->field_c);
    }
    field_2c4->FUN_0062b8c0(&DAT_00780ca4);
}

// --- the panels' tips ------------------------------------------------------------------

// The tips of the panels' pages turned on, the page shown's only, or off and
// closed: while a dialog is over them
extern "C" void __stdcall FUN_0050a480(int shown)
{
    for (int panel = 0; panel < 2; panel++) {
        Class_0073b520 *tabs;
        if (panel == 0) {
            if (!DAT_00a3d25c)
                continue;
            tabs = (Class_0073b520 *)DAT_00a3d25c->FUN_0062a140(0x210d);
        } else {
            Class_007343b0 *other = DAT_00a3d258;
            if (!other)
                continue;
            tabs = other->field_94;
            if (shown)
                other->FUN_004f4270();
            else
                CLOSE_TIPS(other->field_98)
        }
        if (!tabs)
            continue;
        Class_0073b1bc *page;
        for (int i = 0; (page = tabs->page(i)) != 0; i++) {
            int on = shown ? tabs->current() == page : 0;
            if (page->FUN_0049bd90_s32() == 1) {
                Class_00733ce4 *selected = (Class_00733ce4 *)page;
                selected->turn_tips(on);
                selected->turn_picture_tip(on);
                selected->turn_bars_tips(on);
                if (shown)
                    selected->FUN_004e3fa0();
                else
                    CLOSE_TIPS(selected->field_f0)
            } else
                ((Class_00733da8 *)page)->turn_tips(on);
        }
    }
}

// --- the records' pages -------------------------------------------------------------------

TEXT_ELSEWHERE(DAT_00780c44, FUN_0050ae90)
TEXT_ELSEWHERE(DAT_00780c40, FUN_0050ae60)
TEXT_ELSEWHERE(DAT_00780c3c, FUN_0050ae30)
TEXT_ELSEWHERE(DAT_00780c38, FUN_0050ae00)
TEXT_ELSEWHERE(DAT_00780c34, FUN_0050add0)
TEXT_ELSEWHERE(DAT_00780c30, FUN_0050ada0)
TEXT_ELSEWHERE(DAT_00780c2c, FUN_0050ad70)
TEXT_ELSEWHERE(DAT_00780c28, FUN_0050ad40)
TEXT_ELSEWHERE(DAT_00780c20, FUN_0050ad10)
TEXT_ELSEWHERE(DAT_00780c1c, FUN_0050ace0)
extern "C" BYTE DAT_00780c48, DAT_00780c24;

// A kind's two names
#define NAMES(a, bit_a, destroyed_a, key_a, b, bit_b, destroyed_b, key_b, guard) \
    START_STATIC(a, guard, bit_a, destroyed_a)                                  \
    START_STATIC(b, guard, bit_b, destroyed_b)                                  \
    if (!a.field_0->field_8) {                                                  \
        look_up_text(&a, key_a);                                                \
        look_up_text(&b, key_b);                                                \
    }                                                                           \
    name.ref(&a);                                                               \
    name_short.ref(&b);

int Class_007346f0::FUN_0050a7b0(Class_0073b520 *tabs, int index, unsigned kinds)
{
    LSType_00715ff0 name, name_short;
    name.init();
    name_short.init();
    switch (kinds) {
    case 1:
        NAMES(DAT_00780c44, 1, FUN_0050ae90, "translateTabProductionLandLong", DAT_00780c40, 2,
              FUN_0050ae60, "translateTabProductionLandShort", DAT_00780c48)
        break;
    case 2:
        NAMES(DAT_00780c3c, 4, FUN_0050ae30, "translateTabProductionWaterLong", DAT_00780c38, 8,
              FUN_0050ae00, "translateTabProductionWaterShort", DAT_00780c48)
        break;
    case 4:
        NAMES(DAT_00780c34, 0x10, FUN_0050add0, "translateTabProductionAirLong", DAT_00780c30, 0x20,
              FUN_0050ada0, "translateTabProductionAirShort", DAT_00780c48)
        break;
    case 0x10:
        NAMES(DAT_00780c2c, 0x40, FUN_0050ad70, "translateTabProductionMilitaryLong", DAT_00780c28,
              0x80, FUN_0050ad40, "translateTabProductionMilitaryShort", DAT_00780c48)
        break;
    case 0x20:
        NAMES(DAT_00780c20, 1, FUN_0050ad10, "translateTabProductionCivilLong", DAT_00780c1c, 2,
              FUN_0050ace0, "translateTabProductionCivilShort", DAT_00780c24)
        break;
    }
    int made = FUN_004e5550(tabs, index, &name, &name_short);
    field_25c = kinds;
    FUN_0050aed0();
    name_short.release();
    name.release();
    return made;
}

STATIC_TEXT(DAT_00780c14, FUN_0050b2f0)
STATIC_TEXT(DAT_00780c10, FUN_0050b2c0)
extern "C" BYTE DAT_00780c18;

void Class_007346f0::FUN_0050aed0()
{
    START_STATIC(DAT_00780c14, DAT_00780c18, 1, FUN_0050b2f0)
    START_STATIC(DAT_00780c10, DAT_00780c18, 2, FUN_0050b2c0)
    field_23c = field_238;
    FUN_004e86a0();
    if (field_260.field_8 > 0)
        field_260.field_8 = 0;
    look_up(DAT_00780c10, "translateConstructorPredefinedSign");
    Class_0073a940 *level = DAT_00767a68->FUN_0048e320();
    // The records by their kinds
    Class_00735110 *military = field_25c & 0x10
        ? &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[0] : 0;
    Class_00735110 *civil = field_25c & 0x20
        ? &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[1] : 0;
    Class_00735110 *ships = field_25c & 2
        ? &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[2] : 0;
    for (int list = 0; list < 3; list++) {
        Class_00735110 *records = list == 0 ? military : list == 1 ? civil : ships;
        if (!records)
            continue;
        int count = records->field_8;
        for (int i = 0; i < count; i++) {
            if (!(field_25c & records->field_4[i].field_c))
                continue;
            field_260.add(records->field_4[i].field_4);
            DAT_00780c14.ref(&records->field_4[i].field_4c);
            if (level) {
                if (DAT_00767a68->FUN_0048e330(&records->field_4[i])) {
                    LSType_00715ff0 tip, second;
                    tip.init();
                    second.init();
                    FUN_004ea200(&DAT_00780c14, &second, &DAT_00780c10, &tip, -1, -1);
                    second.destroy();
                    tip.release();
                } else {
                    LSType_00715ff0 tip, third, second;
                    tip.init();
                    third.init();
                    second.init();
                    FUN_004ea200(&DAT_00780c14, &second, &third, &tip, -1, -1);
                    second.destroy();
                    third.destroy();
                    tip.release();
                }
            } else {
                LSType_00715ff0 tip, third, second;
                tip.init();
                third.init();
                second.init();
                FUN_004ea200(&DAT_00780c14, &second, &third, &tip, -1, -1);
                second.destroy();
                third.destroy();
                tip.release();
            }
        }
    }
    FUN_004e7800();
}

int Class_007346f0::FUN_0050b320()
{
    return DAT_00767a68->FUN_0048e320() != 0;
}

int Class_007346f0::FUN_0050b340(int index, int twice)
{
    Class_00734658 *dialog = (Class_00734658 *)(FUN_0049bd90() ? FUN_0049bd90()->FUN_00408000()
                                                                : this);
    int id = field_260.field_4[index];
    if (dialog->field_190 != -1)
        ((Class_007346f0 *)dialog->field_2b0->page(dialog->field_194))
            ->press_item(dialog->field_190, 0);
    int page;
    Class_0073b1bc *other;
    for (page = 0; (other = dialog->field_2b0->page(page)) != 0; page++)
        if (other == this)
            break;
    if (!other)
        page = -1;
    ((Class_007346f0 *)dialog->field_2b0->page(page))->press_item(index, 1);
    dialog->field_190 = index;
    dialog->field_194 = page;
    dialog->FUN_00503800(id);
    return 1;
}

float Class_007346f0::FUN_0050b490(int index)
{
    return DAT_00733cbc;
}

const Type_004e4970 *Class_007346f0::FUN_0050b4a0(int index, Class_0073ae94 **meshes)
{
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    Class_00732cc0 *record = part->field_8->field_58->FUN_0052d3a0(field_260.field_4[index]);
    if (record)
        return FUN_004e47c0(record, meshes, 1);
    return 0;
}

int Class_007346f0::FUN_0050b4f0(int index)
{
    return index < field_260.field_8 ? field_260.field_4[index] : -1;
}
