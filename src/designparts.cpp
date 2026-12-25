// The dialog that makes and changes units (src/dialog.h's ConstructionDialog):
// its models listed and shown, the unit changed to the design, the design's
// parts listed with what they cost, its texts; and the records' pages.
// src/design.cpp and src/construction.cpp have the rest.
#include "dialog.h"
#include "dialogtext.h"
#include "found.h"
#include "game.h"
#include "lists.h"
#include "pages.h"
#include "pagetools.h"
#include "params.h"
#include "player.h"
#include "state.h"
#include "unit.h"
#include "unitbase.h"
#include "widgets.h"
#include "race.h"

#pragma inline_depth(255)

// What it changes, kept while it's open
extern "C" MapObject *DAT_00780e0c;

// How a model is turned, but for an entry's own
extern "C" float DAT_00746564;
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;

// The buildings of the player's that make units (src/itempages.cpp)
extern "C" void __stdcall FUN_004ef920(ObjectArray *buildings);
extern "C" unsigned __stdcall FUN_00475710(const ProductionRecord *record, int *weapon, int *b);
extern "C" const Type_004e4970 *__stdcall FUN_004e47c0(const ProductionRecord *record,
                                                       Mesh **meshes, int page);

// A function's own static text, let go of beside the others (src/design.cpp)
#define TEXT_ELSEWHERE(text, destroyed)                                         \
    extern "C" WideText text;                                                   \
    extern "C" void destroyed();

// Nine meshes, held while a picture is given them
static __forceinline void drop_meshes(Mesh **end)
{
    for (int i = 9; i; i--)
        if (*--end)
            (*end)->release_reference();
}

// An array of counted objects emptied, inline
static __forceinline void empty_objects(ObjectArray &array)
{
    if (array.count > 0) {
        CountedObject **element = array.elements;
        for (int count = array.count; count; count--, element++)
            ((Type_00404820 *)element)->FUN_00404820(0);
        array.count = 0;
    }
}

// --- the models --------------------------------------------------------------------

TEXT_ELSEWHERE(DAT_00780d68, FUN_00500cb0)
extern "C" BYTE DAT_00780d6c;

// A model's picture and its state's text shown again
void ConstructionDialog::FUN_00500970(MapObject *object)
{
    WideText state;
    state.init();
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    if (!object) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    int model = place_of(g_models_shown, (CountedObject *)object);
    if (model == -1 || !model_shown(model)) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    if (model - first_model >= field_348.count) {
        drop_meshes(&meshes[9]);
        state.release();
        return;
    }
    MeshButton *button = (MeshButton *)field_348.elements[model - first_model];
    const Type_004e4970 *look = FUN_004e4970(object, meshes, 1);
    if (DAT_0078143c)
        button->FUN_0062ec80(meshes, g_interface->get_part()->player->colour, DAT_0074655c,
                             DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);
    else {
        int colour = g_interface->get_part()->player->colour;
        button->FUN_0062ec80(meshes, colour, look ? look->field_0[2] : 2.0f,
                             look ? look->field_0[0] : 0.0f, look ? look->field_0[1] : 0.0f,
                             look ? look->field_0[3] : 0.0f, look ? look->field_0[4] : 1.0f);
    }
    if (DAT_0078143c)
        button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
    else
        button->FUN_0062ed00(0.1f, 0.0f, 0.0f);
    if (((CActive *)object)->FUN_00411370()) {
        START_STATIC(DAT_00780d68, DAT_00780d6c, 1, FUN_00500cb0)
        look_up(DAT_00780d68, "translateBuildingStateUpgrading");
        state.ref(&DAT_00780d68);
    } else
        empty_text(state);
    if (model - first_model < field_3ac.count)
        field_3ac.elements[model - first_model]->set_text(&state);
    drop_meshes(&meshes[9]);
    state.release();
}

// The player's buildings that can make units, by their entries, and the
// vehicles of a race
extern "C" void __stdcall FUN_00505480(ObjectArray *models)
{
    FUN_004ef920(models);
    if (g_interface->get_part()->player->research->best_entries[6].count <= 0)
        return;
    ObjectArray **list = g_interface->get_part()->FUN_004cb620();
    int first = models->count;
    CountedObject *object = 0;
    int index = -1;
    while (List<ByDeleting>::next_live(*list, index)) {
        hold(object, (*list)->elements[index]);
        int count = models->count;
        int i;
        for (i = first; i < count; i++) {
            if (((MapObject *)models->elements[i])->entry_id
                > ((MapObject *)object)->entry_id) {
                insert_at(models, i, object);
                break;
            }
        }
        if (i == count)
            add(models, object);
    }
    if (g_interface->get_part()->player->race == RACE_LC) {
        list = g_interface->get_part()->FUN_004cb640();
        index = -1;
        while (List<Inline>::next_live(*list, index))
            add(models, (*list)->elements[index]);
    }
    release(object);
}

void ConstructionDialog::FUN_00505000(int keep)
{
    empty_objects(g_models_shown);
    if (field_40c.count > 0)
        field_40c.count = 0;
    if (field_420.count > 0)
        field_420.count = 0;
    FUN_00505480(&g_models_shown);
    int i, count = g_models_shown.count;
    for (i = 0; i < count;) {
        if (((Building *)g_models_shown.elements[i])->FUN_00434710())
            i++;
        else {
            List<ByDestructor>::remove_at(&g_models_shown, i);
            count--;
        }
    }
    field_40c.FUN_006c5cd0(count, -1, 1);
    field_420.FUN_006c5cd0(count, -1, 1);
    for (i = 0; i < count; i++) {
        // Where each goes is worked out before the model is asked
        int &hit_points = field_40c.elements[i];
        hit_points = ((MapObject *)g_models_shown.elements[i])->GetHP();
        int &shield = field_420.elements[i];
        shield = ((MapObject *)g_models_shown.elements[i])->GetShield();
    }
    FUN_005058d0(first_model);
    if (g_dialog_objects.count > 0) {
        if (!DAT_00780e0c)
            empty_objects(g_dialog_objects);
        else if (!keep)
            FUN_005036c0(DAT_00780e0c);
        else {
            count = g_dialog_objects.count;
            for (i = 0; i < count;) {
                CountedObject *object = g_dialog_objects.elements[i];
                if (place_of(g_models_shown, object) != -1)
                    i++;
                else {
                    List<ByDestructor>::remove_at(&g_dialog_objects, i);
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
    count = controls.count;                                                     \
    for (i = 0; i < count; i++)                                                 \
        controls.elements[i]->close();                                          \
    if (controls.count > 0)                                                     \
        controls.count = 0;

void ConstructionDialog::FUN_005076a0()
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

void ConstructionDialog::FUN_005058d0(int model)
{
    START_STATIC(DAT_00780d04, DAT_00780d08, 1, FUN_00505ca0)
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    first_model = model;
    FUN_005076a0();
    int last = g_models_shown.count - 1;
    if (field_274 + first_model <= last) {
        last = field_274 + first_model - 1;
        if (last >= g_models_shown.count)
            last = g_models_shown.count - 1;
    }
    for (int i = first_model; i <= last; i++) {
        name_of(((MapObject *)g_models_shown.elements[i])->entry_id, DAT_00780d04);
        const Type_004e4970 *look = FUN_004e4970((MapObject *)g_models_shown.elements[i], meshes,
                                                 1);
        Building *building = (Building *)g_models_shown.elements[i];
        int number = building->number;
        if (number == -1 && building->carrier)
            number = building->carrier->number;
        int shield = building->FUN_005463b0_s51()
                         ? field_420.elements[i] * 100
                               / ((MapObject *)g_models_shown.elements[i])->FUN_005463b0_s51()
                         : -1;
        building = (Building *)g_models_shown.elements[i];
        int unpowered = building->is_on == 0;
        int unmanned = building->is_to_be_on == 0;
        unsigned kept = building->flags & 8;
        int base = g_interface->get_part()->is_base == 1;
        FUN_004ff840(i - first_model, &DAT_00780d04, number, base, unmanned, unpowered,
                     kept, building->FUN_00411370(),
                     field_40c.elements[i] * 100 / building->max_hp(), shield, meshes,
                     look);
    }
    drop_meshes(&meshes[9]);
}

// --- the parts ------------------------------------------------------------------------

#define LOOK_BUTTON 5                   // the kinds' buttons: it says their text's look,
#define LOOK_KIND 7                     // and the bar beside them
#define LOOK_TIP 19
#define LOOK_NAME 52
#define LOOK_SHIELD_BAR 68              // the bars' looks: of shields
#define LOOK_BAR 69                     // and of hit points

extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int a,
                                   int b);

template <class T>
static __forceinline T *made(T *memory, T *(T::*construct)())
{
    return memory ? (memory->*construct)() : 0;
}

template <class T, class Array>
static __forceinline void add_control(Array &controls, T *control)
{
    int index = controls.count;
    SET_SIZE_BY(WordArray, &controls, index + 1, -1, 1);
    controls.elements[index] = control;
}

// A text over a button
static __forceinline TextControl *new_text()
{
    TextControl *control = (TextControl *)allocate_cleared(sizeof(TextControl));
    return control ? control->construct() : 0;
}

static __forceinline TextControl *put_text(const WCHAR *text, unsigned flags, const RECT *place,
                                           MeshButton *button, int id)
{
    TextControl *control = new_text();
    control->make_text(text, flags, place, button->field_84, id, g_looks[LOOK_NAME]);
    return control;
}

// A button's meshes as they're looked at, or as the player turned them
static __forceinline void look_at(MeshButton *button, Mesh **meshes,
                                  const Type_004e4970 *look)
{
    if (DAT_0078143c)
        button->FUN_0062ec80(meshes, g_interface->get_part()->player->colour, DAT_0074655c,
                             DAT_00746554, DAT_00746558, DAT_00781440, DAT_00746560);
    else {
        Player *player = g_interface->get_part()->player;
        if (look)
            button->FUN_0062ec80(meshes, player->colour, look->field_0[2], look->field_0[0],
                                 look->field_0[1], look->field_0[3], look->field_0[4]);
        else
            button->FUN_0062ec80(meshes, player->colour, 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// What a look's first state says of a kind, or 0 without the state
static __forceinline const int *values_or_none(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    if (!look->states.find(0, found) || !found.held) {
        found.FUN_006cde90();
        return 0;
    }
    const int *values = found.held->values.FUN_0065bfe0(kind);
    found.FUN_006cde90();
    return values;
}

TEXT_ELSEWHERE(DAT_00780d5c, FUN_00501410)
TEXT_ELSEWHERE(DAT_00780d60, FUN_00501440)
extern "C" BYTE DAT_00780d64;

void ConstructionDialog::FUN_00500ce0(int column, unsigned row, WideText *name,
                                      WideText *cost, Mesh **meshes,
                                      const Type_004e4970 *look)
{
    RECT place;
    place.left = (field_270 - scaled(-4.0f)) * column + field_28c.left;
    place.right = field_270 + place.left;
    place.top = (field_268 - scaled(-8.0f)) * row + field_28c.top;
    place.bottom = field_268 + place.top;
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof(MeshButton));
    button = button ? button->construct() : 0;
    button->FUN_0062e490(0x90001003, &place, this, field_278 * row + column + 0x6980, 0);
    look_at(button, meshes, look);
    if (DAT_0078143c)
        button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
    else
        button->FUN_0062ed00(0.125f, 0.0f, 0.0f);
    add_control(field_2f8, (Button *)button);
    RECT text = { 0, 0, 0, 0 };
    button->place_inside_frame(&text);
    if (!field_254) {
        int line = g_looks[LOOK_NAME]->found_font(0)->line();
        text.bottom = text.top + line * 3;
        START_STATIC(DAT_00780d5c, DAT_00780d64, 2, FUN_00501410)
        DAT_00780d5c.ref(name);
        wrap_text(&DAT_00780d5c, text.right - text.left, g_looks[LOOK_NAME], -1, 0);
        TextControl *shown = new_text();
        shown->make_text(DAT_00780d5c.chars(), 0x9000000c, &text, button->field_84,
                         field_278 * row + 0x6a00 + column, g_looks[LOOK_NAME]);
        add_control(field_320, (Control *)shown);
        RECT under = { 0, 0, 0, 0 };
        button->place_inside_frame(&under);
        under.top = under.bottom - line;
        TextControl *price = new_text();
        price->make_text(cost->chars(), 0x9000000c, &under, button->field_84,
                         field_278 * row + 0x6a80 + column, g_looks[LOOK_NAME]);
        field_334.add((Control *)price);
        return;
    }
    START_STATIC(DAT_00780d60, DAT_00780d64, 1, FUN_00501440)
    DAT_00780d60.ref(name);
    wrap_text(&DAT_00780d60, (text.right - text.left) * 2, g_looks[LOOK_TIP], -1, 0);
    if (cost->buffer->length) {
        DAT_00780d60.append(L'\n');
        DAT_00780d60.append(cost->chars());
    }
    ControlTip *tip = (ControlTip *)allocate_cleared(sizeof(ControlTip));
    tip = tip ? tip->construct() : 0;
    tip->FUN_0063a7c0(DAT_00780d60.chars(), button, 0, 0, 0);
    field_30c.add_window(tip);
}

TEXT_ELSEWHERE(DAT_00780cfc, FUN_005063f0)
TEXT_ELSEWHERE(DAT_00780cf8, FUN_005063c0)
extern "C" BYTE DAT_00780d00;

void ConstructionDialog::FUN_00505db0(int column)
{
    START_STATIC(DAT_00780cfc, DAT_00780d00, 1, FUN_005063f0)
    START_STATIC(DAT_00780cf8, DAT_00780d00, 2, FUN_005063c0)
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    field_264 = column;
    FUN_00507950();
    int count = field_220.count;
    int kind = field_19c.elements[chosen_part_kind];
    for (int row = 0; row < 2; row++) {
        int i;
        if (field_278 * 2 < count) {
            if (!row)
                i = field_264;
            else {
                i = count / 2;
                if (count % 2)
                    i++;
                i += field_264;
            }
        } else
            i = field_278 * row;
        int last = field_278 - 1 + i;
        if (last >= count)
            last = count - 1;
        for (int at = 0; i <= last; i++, at++) {
            const Type_004e4970 *look;
            if (kind == -1) {
                if (field_220.elements[i] == -1) {
                    empty_text(DAT_00780cfc);
                    look = 0;
                } else {
                    name_of(field_220.elements[i], DAT_00780cfc);
                    look = FUN_004e4e50(field_220.elements[i], meshes, 1);
                }
            } else {
                name_of(field_220.elements[i], DAT_00780cfc);
                look = FUN_004e4bd0(field_220.elements[i], meshes, 1);
            }
            if (field_234.elements[i] >= 0)
                format_wide(&DAT_00780cf8, L"%d", field_234.elements[i]);
            else
                empty_text(DAT_00780cf8);
            FUN_00500ce0(at, row, &DAT_00780cfc, &DAT_00780cf8, meshes, look);
        }
    }
    drop_meshes(&meshes[9]);
}

void ConstructionDialog::FUN_00501470(int index, WideText *name, int kind)
{
    RECT place = { 0, 0, 0, 0 };
    int height = g_looks[*values_or_none(g_looks[LOOK_BUTTON], 2)]->found_font_first(0)->line();
    place.left = field_27c.left;
    if (kind >= 4 && kind <= 7)
        place.left += scaled(10.0f);
    int width = g_looks[LOOK_KIND]->width;
    place.right = field_27c.right - (width < 0 ? -width : width) / 2;
    place.top = (height - scaled(-3.0f)) * index + field_27c.top;
    place.bottom = place.top + height;
    Button *button = (Button *)allocate_cleared(sizeof(Button));
    button = button ? button->construct() : 0;
    button->LS_00639810(name->chars(), 0x90000c09, &place, this, index + 0x6900, 0);
    add_control(field_2e4, button);
    field_19c.add_sized(kind);
}

TEXT_ELSEWHERE(DAT_00780cd8, FUN_00507670)
TEXT_ELSEWHERE(DAT_00780cd4, FUN_00507640)
TEXT_ELSEWHERE(DAT_00780cd0, FUN_00507610)
TEXT_ELSEWHERE(DAT_00780ccc, FUN_005075e0)
TEXT_ELSEWHERE(DAT_00780cc8, FUN_005075b0)
extern "C" BYTE DAT_00780cdc;

void ConstructionDialog::FUN_00506b10(const VehicleDesign *design)
{
    START_STATIC(DAT_00780cd8, DAT_00780cdc, 1, FUN_00507670)
    int shown = 0;
    field_2e4.close_all();
    if (field_19c.count > 0)
        field_19c.count = 0;
    if (field_94 == 2) {
        if (design->field_0 != -1)
            name_of(design->field_0, DAT_00780cd8);
        else {
            START_STATIC(DAT_00780cd4, DAT_00780cdc, 2, FUN_00507640)
            look_up(DAT_00780cd4, "translateConstructorRadioChassis");
            DAT_00780cd8.ref(&DAT_00780cd4);
        }
        FUN_00501470(shown++, &DAT_00780cd8, -2);
    }
    if (design->field_0 == -1)
        return;
    const ParameterValue *values = values_of(design->field_0);
    if (values[0x64 / 4].word != -1
        && (g_interface->get_part()->player->research->FUN_0052c060(values[0x64 / 4].word) != -1
            || design->shield != -1)) {
        if (design->shield != -1)
            name_of(values[0x64 / 4].word + design->shield, DAT_00780cd8);
        else {
            START_STATIC(DAT_00780cd0, DAT_00780cdc, 4, FUN_00507610)
            look_up(DAT_00780cd0, "translateConstructorRadioShield");
            DAT_00780cd8.ref(&DAT_00780cd0);
        }
        FUN_00501470(shown++, &DAT_00780cd8, -1);
    }
    for (int i = 0; i < 4; i++) {
        const VehicleDesign::Place *place = &design->places[i];
        if (!(place->field_0 & 1) || place->field_4 & 0x40000000)
            continue;
        if (place->field_0 & 4)
            name_of(place->field_8, DAT_00780cd8);
        else {
            START_STATIC(DAT_00780ccc, DAT_00780cdc, 8, FUN_005075e0)
            look_up(DAT_00780ccc, "translateConstructorEmptySlot");
            format_wide(&DAT_00780cd8, DAT_00780ccc.chars(), i + 1);
        }
        FUN_00501470(shown++, &DAT_00780cd8, i);
        if (place->field_0 & 2) {
            if (place->field_0 & 8)
                name_of(place->field_10, DAT_00780cd8);
            else {
                START_STATIC(DAT_00780cc8, DAT_00780cdc, 0x10, FUN_005075b0)
                look_up(DAT_00780cc8, "translateConstructorEmptySubSlot");
                format_wide(&DAT_00780cd8, DAT_00780cc8.chars(), i + 1);
            }
            FUN_00501470(shown++, &DAT_00780cd8, i + 4);
        }
    }
}

TEXT_ELSEWHERE(DAT_00780d54, FUN_00502d00)
TEXT_ELSEWHERE(DAT_00780d50, FUN_00502cd0)
TEXT_ELSEWHERE(DAT_00780d4c, FUN_00502ca0)
TEXT_ELSEWHERE(DAT_00780d48, FUN_00502c70)
TEXT_ELSEWHERE(DAT_00780d44, FUN_00502c40)
TEXT_ELSEWHERE(DAT_00780d40, FUN_00502c10)
TEXT_ELSEWHERE(DAT_00780d3c, FUN_00502be0)
TEXT_ELSEWHERE(DAT_00780d38, FUN_00502bb0)
extern "C" BYTE DAT_00780d58;

// Whether something is in every place a design has
static __forceinline int whole(const VehicleDesign &design)
{
    if (design.field_0 == -1)
        return 0;
    for (int i = 0; i < 4; i++)
        if (design.places[i].field_0 & 1 && !(design.places[i].field_0 & 4))
            return 0;
    return 1;
}

// places: the kinds of parts are others now; dropped: what was in the
// equipment's own place is out
void ConstructionDialog::FUN_00501c40(int kind, int places, int dropped)
{
    START_STATIC(DAT_00780d54, DAT_00780d58, 1, FUN_00502d00)
    if (places) {
        FUN_00506b10(&shown_design);
        chosen_part_kind = place_of(field_19c, kind);
        if (chosen_part_kind >= 0 && chosen_part_kind <= field_2e4.count)
            field_2e4.elements[chosen_part_kind]->set_checked(1);
    } else if (kind == -1) {
        if (shown_design.shield != -1) {
            name_of((values_of(shown_design.field_0)[0x64 / 4].word & 0xffff0000) + shown_design.shield,
                    DAT_00780d54);
            field_2e4.elements[chosen_part_kind]->set_text(&DAT_00780d54);
        } else {
            START_STATIC(DAT_00780d50, DAT_00780d58, 2, FUN_00502cd0)
            look_up(DAT_00780d50, "translateConstructorRadioShield");
            field_2e4.elements[chosen_part_kind]->set_text(&DAT_00780d50);
        }
    } else if (kind >= 0 && kind <= 3) {
        if (shown_design.places[kind].field_8 != -1) {
            name_of(shown_design.places[kind].field_8, DAT_00780d54);
            field_2e4.elements[chosen_part_kind]->set_text(&DAT_00780d54);
        } else {
            START_STATIC(DAT_00780d4c, DAT_00780d58, 4, FUN_00502ca0)
            START_STATIC(DAT_00780d48, DAT_00780d58, 8, FUN_00502c70)
            look_up(DAT_00780d48, "translateConstructorEmptySlot");
            format_wide(&DAT_00780d4c, DAT_00780d48.chars(), kind + 1);
            field_2e4.elements[chosen_part_kind]->set_text(&DAT_00780d4c);
        }
        if (dropped) {
            START_STATIC(DAT_00780d44, DAT_00780d58, 0x10, FUN_00502c40)
            START_STATIC(DAT_00780d40, DAT_00780d58, 0x20, FUN_00502c10)
            look_up(DAT_00780d40, "translateConstructorEmptySubSlot");
            format_wide(&DAT_00780d44, DAT_00780d40.chars(), kind + 1);
            field_2e4.elements[chosen_part_kind + 1]->set_text(&DAT_00780d44);
        }
    } else {
        if (shown_design.places[kind - 4].field_10 != -1) {
            name_of(shown_design.places[kind - 4].field_10, DAT_00780d54);
            field_2e4.elements[chosen_part_kind]->set_text(&DAT_00780d54);
        } else {
            START_STATIC(DAT_00780d3c, DAT_00780d58, 0x40, FUN_00502be0)
            START_STATIC(DAT_00780d38, DAT_00780d58, 0x80, FUN_00502bb0)
            look_up(DAT_00780d38, "translateConstructorEmptySubSlot");
            format_wide(&DAT_00780d3c, DAT_00780d38.chars(), kind - 3);
            field_2e4.elements[chosen_part_kind]->set_text(&DAT_00780d3c);
        }
    }
    if (kind == -2) {
        if (shown_design.field_0 != -1) {
            name_of(shown_design.field_0, DAT_00780d54);
            Control *name = (Control *)control(0x6029);
            if (name)
                name->set_text(&DAT_00780d54);
        } else {
            WideText none;
            none.init();
            Control *name = (Control *)control(0x6029);
            if (name)
                name->set_text(&none);
            none.release();
        }
    } else if (!kind && !field_90) {
        PlayerResearch::FUN_0052bf90(&shown_design);
        Control *name = (Control *)control(0x6029);
        if (name)
            name->set_text(&shown_design.design_name);
    }
    FUN_00502d30(kind != -1);
    field_248 = 0;
    field_24c = 0;
    int makes_unit = 0;
    field_2b8->set_shown(0);
    field_2bc->set_shown(0);
    if (field_90) {
        if (!makes(&field_114, shown_design)) {
            field_24c = 1;
            FUN_00509090();
        }
    } else if (field_94 == 2) {
        if (whole(shown_design)) {
            makes_unit = 1;
            field_248 = 1;
            FUN_00509090();
        }
    } else if (whole(shown_design)) {
        makes_unit = 1;
        Control *name = (Control *)control(0x6029);
        if (name)
            name->get_text(&shown_design.design_name);
        int script = ((ComboBox *)control(0x602a))->list->FUN_00409090();
        if (script != -1)
            shown_design.field_8 = field_16c.elements[script];
        else
            shown_design.field_8 = g_no_guid;
        ProductionRecord *record =
            g_interface->get_part()->player->research->FUN_0052d3a0(field_168);
        if (record && !makes(record, shown_design)) {
            field_248 = 1;
            FUN_00509090();
            field_24c = 1;
            FUN_00509090();
        }
    }
    if (field_90)
        return;
    if (makes_unit) {
        ProductionRecord record;
        record.FUN_004b9210(&shown_design);
        int weapon, b;
        int unit = FUN_00475710(&record, &weapon, &b);
        if (unit != field_180 || weapon != field_184 || b != field_188) {
            field_180 = unit;
            field_184 = weapon;
            field_188 = b;
            FUN_00506420(g_no_guid);
        }
        record.FUN_004b9460();
        return;
    }
    field_184 = 13;
    field_188 = 13;
    field_180 = -1;
    ComboBox *list = (ComboBox *)control(0x602a);
    if (list) {
        list->list->clear();
        list->field_68->FUN_0062b8a0(g_empty_wide_text);
    }
    if (field_16c.count > 0)
        field_16c.count = 0;
}

TEXT_ELSEWHERE(DAT_00780d30, FUN_00503500)
extern "C" BYTE DAT_00780d34;

// The unit to change shown: what it has, and its design
void ConstructionDialog::FUN_00502ef0(MapObject *object)
{
    START_STATIC(DAT_00780d30, DAT_00780d34, 1, FUN_00503500)
    if (!object)
        return;
    field_94 = 1;
    hold(DAT_00780e0c, object);
    {
        ProductionRecord record;
        field_114 = *record.FUN_004b92c0((CActive *)object);
        record.FUN_004b9460();
    }
    {
        VehicleDesign design;
        design.FUN_004b97c0(&field_114);
        shown_design = design;
        design.design_name.release();
    }
    FUN_00506b10(&shown_design);
    chosen_part_kind = -1;
    FUN_00507b20(&shown_design);
    int cost, time, a, b, c, d;
    FUN_00509770(&field_114, &cost, &time, &a, &b, &c, &d);
    int e, f, g, h, k;
    g_interface->get_part()->player->research->FUN_0052b390(&field_114, &e, &f, &g, &h, &k);
    FUN_00507c10(1, a, b, c, d);
    FUN_00508300(1, e, f, g, h, k);
    FUN_00508bb0(1, 0);
    FUN_00508d70(0, -1);
    name_of(DAT_00780e0c->entry_id, DAT_00780d30);
    Control *name = (Control *)control(0x6028);
    if (name) {
        name->set_shown(5);
        name->set_text(&DAT_00780d30);
    }
    field_248 = 0;
    field_24c = 0;
    field_2b8->set_shown(0);
    field_2bc->set_shown(0);
    FUN_00507950();
    field_9c = 0;
    field_a0 = -1;
    {
        VehicleDesign empty;
        field_a4.FUN_00503460(empty.construct());
        empty.design_name.release();
    }
    if (field_19c.count > 0)
        choose_kind(field_19c.elements[0]);
}

// --- the models' buttons -----------------------------------------------------------------

extern "C" int DAT_00746590;           // whether the models' numbers are shown

TEXT_ELSEWHERE(DAT_00780d8c, FUN_00500940)
TEXT_ELSEWHERE(DAT_00780d88, FUN_00500910)
TEXT_ELSEWHERE(DAT_00780d84, FUN_005008e0)
TEXT_ELSEWHERE(DAT_00780d80, FUN_005008b0)
TEXT_ELSEWHERE(DAT_00780d7c, FUN_00500880)
TEXT_ELSEWHERE(DAT_00780d78, FUN_00500850)
TEXT_ELSEWHERE(DAT_00780d74, FUN_00500820)
TEXT_ELSEWHERE(DAT_00780d70, FUN_005007f0)
extern "C" BYTE DAT_00780d90;

// How whole it is, as a bar: two of them, with a shield's bar over it, and alone
static __forceinline void add_life_bars(ConstructionDialog *dialog, int index, int hp,
                                        int shield, const RECT &place, MeshButton *button,
                                        RECT &text, ProgressBar *&bar)
{
    bar = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
    bar = bar ? bar->construct() : 0;
    int inset = scaled(-2.0f);
    text.left = place.left - inset;
    if (dialog->field_254)
        text.top = place.top - inset;
    else
        text.top = inset - g_looks[LOOK_BAR]->height + place.bottom;
    text.right = (place.right - place.left) * 2 / 3 + text.left;
    text.bottom = g_looks[LOOK_BAR]->height + text.top;
    bar->FUN_00630a10(shield >= 0 ? 0x80800000 : 0x90800000, &text, button->field_84,
                      index + 0x6d80, g_looks[LOOK_BAR]);
    bar->set_range(0, 100);
    bar->set_value(hp);
    add_control(dialog->field_3c0, bar);

    bar = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
    bar = bar ? bar->construct() : 0;
    inset = scaled(-2.0f);
    text.left = place.left - inset;
    if (!dialog->field_254)
        text.top = inset - g_looks[LOOK_BAR]->height + place.bottom;
    else if (dialog->field_25c)
        text.top = g_looks[LOOK_SHIELD_BAR]->height - inset * 2 + place.top;
    else
        text.top = place.top - inset;
    text.right = (place.right - place.left) * 2 / 3 + text.left;
    text.bottom = g_looks[LOOK_BAR]->height + text.top;
    bar->FUN_00630a10(shield < 0 ? 0x80800000 : 0x90800000, &text, button->field_84,
                      dialog->field_274 + 0x6d80 + index, g_looks[LOOK_BAR]);
    bar->set_range(0, 100);
    bar->set_value(hp);
    add_control(dialog->field_3d4, bar);
}

// The number of the group it's in
static __forceinline void add_number(ConstructionDialog *dialog, int index, int number, int base,
                                     MeshButton *button, RECT &text)
{
    if (number != -1 && DAT_00746590) {
        if (base) {
            START_STATIC(DAT_00780d74, DAT_00780d90, 0x40, FUN_00500820)
            look_up(DAT_00780d74, "translateInterfaceOurBasePrefix");
            format_wide(&DAT_00780d8c, L"%s%d", DAT_00780d74.chars(), number);
        } else
            format_wide(&DAT_00780d8c, L"%d", number);
    } else
        empty_text(DAT_00780d8c);
    add_control(dialog->field_384, (Control *)put_text(DAT_00780d8c.chars(), 0x90000002, &text,
                                               button, index + 0x6c00));
}

void ConstructionDialog::FUN_004ff840(int index, WideText *name, int number, int base, int a,
                                      int b, unsigned kept, int changed, int hp, int shield,
                                      Mesh **meshes, const Type_004e4970 *look)
{
    RECT place;
    place.left = (field_26c - scaled(-4.0f)) * index + field_29c.left;
    place.top = field_29c.top;
    place.right = field_26c + place.left;
    place.bottom = field_29c.bottom;
    MeshButton *button = (MeshButton *)allocate_cleared(sizeof(MeshButton));
    button = button ? button->construct() : 0;
    button->FUN_0062e490(0x90001003, &place, this, index + 0x6b00, 0);
    look_at(button, meshes, look);
    if (DAT_0078143c)
        button->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
    else
        button->FUN_0062ed00(field_90 ? 0.1f : 0.125f, 0.0f, 0.0f);
    add_control(field_348, (Button *)button);
    button->place_inside_frame(&place);
    int line = g_looks[LOOK_NAME]->found_font_called(0)->line();
    RECT text = { 0, 0, 0, 0 };
    START_STATIC(DAT_00780d8c, DAT_00780d90, 1, FUN_00500940)
    if (!field_254) {
        DAT_00780d8c.ref(name);
        int lines = wrap_text(&DAT_00780d8c, text.right - text.left, g_looks[LOOK_NAME], -1,
                              0);
        if (lines > 2)
            lines = 3;
        text.left = place.left;
        text.right = place.right;
        text.top = place.top;
        text.bottom = place.top + lines * line;
        add_control(field_370, (Control *)put_text(DAT_00780d8c.chars(), 0x9000000c, &text,
                                                   button, index + 0x6b80));
        text.left = place.left;
        text.right = place.right;
        text.top = place.top + lines * line;
        text.bottom = text.top + line;
        if (a || b) {
            START_STATIC(DAT_00780d7c, DAT_00780d90, 0x10, FUN_00500880)
            look_up(DAT_00780d7c, "translateBuildingNoPower");
            DAT_00780d8c.ref(&DAT_00780d7c);
        } else if (kept) {
            START_STATIC(DAT_00780d78, DAT_00780d90, 0x20, FUN_00500850)
            look_up(DAT_00780d78, "translateBuildingDisabled");
            DAT_00780d8c.ref(&DAT_00780d78);
        } else
            empty_text(DAT_00780d8c);
        add_control(field_398, (Control *)put_text(DAT_00780d8c.chars(), 0x9000000c, &text,
                                                   button, index + 0x6c80));
    } else {
        START_STATIC(DAT_00780d88, DAT_00780d90, 2, FUN_00500910)
        DAT_00780d88.ref(name);
        wrap_text(&DAT_00780d88, (place.right - place.left) * 2, g_looks[LOOK_TIP], -1, 0);
        WideText state;
        state.init();
        if (a || b) {
            START_STATIC(DAT_00780d84, DAT_00780d90, 4, FUN_005008e0)
            look_up(DAT_00780d84, "translateBuildingNoPower");
            state.ref(&DAT_00780d84);
        } else if (kept) {
            START_STATIC(DAT_00780d80, DAT_00780d90, 8, FUN_005008b0)
            look_up(DAT_00780d80, "translateBuildingDisabled");
            state.ref(&DAT_00780d80);
        }
        if (state.buffer->length) {
            DAT_00780d88.append(L'\n');
            DAT_00780d88.append(state.chars());
        }
        ControlTip *tip = (ControlTip *)allocate_cleared(sizeof(ControlTip));
        tip = tip ? tip->construct() : 0;
        tip->FUN_0063a7c0(DAT_00780d88.chars(), button, 0, 0, 0);
        field_35c.add_window(tip);
        state.release();
    }
    text.right = place.right;
    text.left = place.right - (place.right - place.left) / 4;
    text.bottom = place.bottom;
    text.top = place.bottom - line;
    add_number(this, index, number, base, button, text);
    text.left = place.left;
    text.top = place.top;
    text.right = (place.right - place.left) * 3 / 4 + place.left;
    text.bottom = place.bottom;
    if (!field_254) {
        if (field_258 && g_looks[LOOK_BAR])
            text.bottom += scaled(-2.0f) - g_looks[LOOK_BAR]->height;
        if (field_25c && g_looks[LOOK_SHIELD_BAR] && shield >= 0)
            text.bottom = text.bottom - g_looks[LOOK_SHIELD_BAR]->height + scaled(-2.0f);
    }
    text.top = text.bottom - line;
    if (changed) {
        START_STATIC(DAT_00780d70, DAT_00780d90, 0x80, FUN_005007f0)
        look_up(DAT_00780d70, "translateBuildingStateUpgrading");
        DAT_00780d8c.ref(&DAT_00780d70);
    } else
        empty_text(DAT_00780d8c);
    add_control(field_3ac, (Control *)put_text(DAT_00780d8c.chars(), 0x9000000c, &text,
                                               button, index + 0x6d00));
    ProgressBar *bar;
    if (field_258 && g_looks[LOOK_BAR]) {
        add_life_bars(this, index, hp, shield, place, button, text, bar);
    }
    if (field_25c && g_looks[LOOK_SHIELD_BAR]
        && (!field_258 || g_looks[LOOK_BAR])) {
        bar = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
        bar = bar ? bar->construct() : 0;
        int inset = scaled(-2.0f);
        text.left = place.left - inset;
        if (field_254)
            text.top = place.top - inset;
        else {
            int under = field_258 ? g_looks[LOOK_BAR]->height - inset : 0;
            text.top = inset - g_looks[LOOK_SHIELD_BAR]->height - under + place.bottom;
        }
        text.right = (place.right - place.left) * 2 / 3 + text.left;
        text.bottom = g_looks[LOOK_SHIELD_BAR]->height + text.top;
        bar->FUN_00630a10(shield < 0 ? 0x80800000 : 0x90800000, &text, button->field_84,
                          index + 0x6e00, g_looks[LOOK_SHIELD_BAR]);
        bar->set_range(0, 100);
        if (shield >= 0)
            bar->set_value(shield);
        field_3e8.add(bar);
    }
}

// --- a record shown -------------------------------------------------------------------

void ConstructionDialog::FUN_00503800(int id)
{
    ProductionRecord *record = g_interface->get_part()->player->research->FUN_0052d3a0(id);
    if (!record)
        return;
    field_94 = 3;
    field_168 = id;
    {
        VehicleDesign design;
        design.FUN_004b97c0(record);
        shown_design = design;
        design.design_name.release();
    }
    FUN_00506b10(&shown_design);
    chosen_part_kind = -1;
    FUN_00507b20(&shown_design);
    int cost, time, a, b, c, d;
    FUN_00509770(record, &cost, &time, &a, &b, &c, &d);
    int e, f, g, h, k;
    g_interface->get_part()->player->research->FUN_0052b390(record, &e, &f, &g, &h, &k);
    FUN_00507c10(1, a, b, c, d);
    FUN_00508300(1, e, f, g, h, k);
    FUN_00508bb0(1, cost);
    FUN_00508d70(1, time);
    Control *name = (Control *)control(0x6029);
    if (name)
        name->set_text(&shown_design.design_name);
    field_248 = 0;
    field_24c = 0;
    field_2b8->set_shown(0);
    field_2bc->set_shown(0);
    field_180 = FUN_00475710(record, &field_184, &field_188);
    FUN_00506420(shown_design.field_8);
    FUN_00507950();
    field_9c = 0;
    field_a0 = -1;
    {
        VehicleDesign empty;
        field_a4 = *empty.construct();
        empty.design_name.release();
    }
    if (field_19c.count > 0)
        choose_kind(field_19c.elements[0]);
}

// --- the unit changed --------------------------------------------------------------------

extern "C" CommandArray DAT_00780d10; // the orders to change
extern "C" void FUN_00504f80();
extern "C" BYTE DAT_00780d24;

static __forceinline void empty_orders()
{
    if (DAT_00780d10.count > 0) {
        CountedObject **element = (CountedObject **)DAT_00780d10.elements;
        for (int count = DAT_00780d10.count; count; count--, element++)
            ((Type_00404820 *)element)->FUN_00404820(0);
        DAT_00780d10.count = 0;
    }
}

// An order to change what's in a place: what it does is in bits, 1 the
// equipment, 2 what's in the equipment's own place
// What's put there is looked up once the command is made
static __forceinline UnitCommand *change_place(int bits, int place, const int &equipment,
                                               const int &upper, CountedObject *unit)
{
    UnitCommand *command = make_command(0x157);
    command->parameters[0] = bits;
    command->parameters[1] = place;
    command->field_1c = equipment;
    command->field_20 = upper;
    hold(command->target_object, unit);
    return command;
}

// The unit, and those of the same make that are marked with it, ordered to
// become what the design is
void ConstructionDialog::FUN_005047f0()
{
    ProductionRecord record;
    record.construct();
    CountedObject *unit = 0;
    if (!(DAT_00780d24 & 1)) {
        DAT_00780d24 |= 1;
        start_array(DAT_00780d10);
        atexit(FUN_00504f80);
    }
    empty_orders();
    if (DAT_00780e0c) {
        int count = g_dialog_objects.count + 1;
        for (int i = 0; i < count; i++) {
            if (i == 0) {
                hold(unit, (CountedObject *)DAT_00780e0c);
                record = field_114;
            } else {
                hold(unit, g_dialog_objects.elements[i - 1]);
                ProductionRecord made;
                record = *made.FUN_004b92c0((CActive *)g_dialog_objects.elements[i - 1]);
                made.FUN_004b9460();
            }
            if (shown_design.shield != record.shield) {
                UnitCommand *command = make_command(0x158);
                command->field_18 = shown_design.shield;
                hold(command->target_object, unit);
                add(&DAT_00780d10, command);
                release(command);
            }
            for (int place = 0; place < 4; place++) {
                const VehicleDesign::Place &wanted = shown_design.places[place];
                UnitCommand *command;
                if (wanted.field_8 == record.places[place].equipment) {
                    if (wanted.field_10 == record.places[place].entry_in_equipment)
                        continue;
                    command = change_place(2, place, wanted.field_10, -1, unit);
                } else if (wanted.field_8 == -1)
                    command = change_place(0, place, -1, -1, unit);
                else if (wanted.field_10 != record.places[place].entry_in_equipment && wanted.field_10 != -1)
                    command = change_place(3, place, wanted.field_8, wanted.field_10, unit);
                else
                    command = change_place(1, place, wanted.field_8, -1, unit);
                add(&DAT_00780d10, command);
                release(command);
            }
        }
        g_interface->FUN_00491810(&DAT_00780d10);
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

int ConstructionDialog::FUN_00509890()
{
    int cost = 0;
    ProductionRecord record;
    record.construct();
    int count = g_dialog_objects.count + 1;
    for (int i = 0; i < count; i++) {
        if (i == 0)
            record = field_114;
        else {
            // The others cost nothing if the first doesn't
            if (cost == 0) {
                record.FUN_004b9460();
                return 0;
            }
            ProductionRecord made;
            record = *made.FUN_004b92c0((CActive *)g_dialog_objects.elements[i - 1]);
            made.FUN_004b9460();
        }
        if (record.shield != shown_design.shield && shown_design.shield != -1) {
            unsigned group = values_of(record.product)[0x64 / 4].word;
            int had = record.shield != -1
                          ? values_of((group & 0xffff0000) + record.shield)[0].word : 0;
            cost += values_of((group & 0xffff0000) + shown_design.shield)[0].word - had;
        }
        for (int place = 0; place < 4; place++) {
            int id = shown_design.places[place].field_8;
            if (record.places[place].equipment != id && id != -1)
                cost += price(id, record.places[place].equipment);
            id = shown_design.places[place].field_10;
            if (record.places[place].entry_in_equipment != id && id != -1)
                cost += price(id, record.places[place].entry_in_equipment);
        }
    }
    record.FUN_004b9460();
    return cost;
}

// Numbers added at another array's end (MFC's Append)
static __forceinline void append_words(NumberArray &to, const SortedNumberArray &from)
{
    int index = to.count;
    to.FUN_006c5cd0(index + from.count, -1, 1);
    int *word = &to.elements[index];
    const int *other = (const int *)from.elements;
    for (int count = from.count; count; count--)
        *word++ = *other++;
}

void ConstructionDialog::FUN_00509c50(int kind)
{
    PlayerResearch *research = g_interface->get_part()->player->research;
    NumberArray &parts = field_220;
    if (parts.count > 0)
        parts.count = 0;
    NumberArray &costs = field_234;
    if (costs.count > 0)
        costs.count = 0;
    if (kind == -2) {
        // The chassis, the ships only if there's water to sail on
        append_words(parts, research->best_entries[0]);
        append_words(parts, research->best_entries[2]);
        for (int level = 0; level < 4; level++) {
            if (g_levels[level] && g_levels[level]->header.field_14 == 1) {
                append_words(parts, research->best_entries[1]);
                break;
            }
        }
        int count = parts.count;
        for (int i = 0; i < count; i++)
            costs.add_sized(values_of(parts.elements[i])[0x10 / 4].word);
    } else if (kind == -1) {
        const ParameterValue *values = values_of(shown_design.field_0);
        unsigned shields = values[0x64 / 4].word;
        int best = research->FUN_0052c060(shields);
        if (best != -1) {
            best &= 0xffff;
            if ((unsigned)best > (unsigned)values[0x68 / 4].word)
                best = values[0x68 / 4].word;
        }
        int first;
        if (field_90 == 1) {
            if (best < field_114.shield)
                best = field_114.shield;
            first = field_114.shield != -1 ? field_114.shield : 0;
        } else
            first = 0;
        int had = 0;
        if (field_90 == 1 && field_114.shield != -1)
            had = values_of((shields & 0xffff0000) + field_114.shield)[0].word;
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
            fits = shown_design.places[kind].field_4;
            if (field_90 == 1)
                now = field_114.places[kind].equipment;
        } else {
            fits = shown_design.places[kind - 4].field_c;
            if (field_90 == 1)
                now = field_114.places[kind - 4].entry_in_equipment;
        }
        research->FUN_0052d460(fits, &parts);
        int count = parts.count;
        for (int i = 0; i < count; i++) {
            int id = parts.elements[i];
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
        format_wide(&line, form.buffer->text, value);                          \
        whole.append(line.buffer->text);                                        \
    }

void ConstructionDialog::FUN_00507c10(int shown, int a, int b, int c, int d)
{
    if (!shown) {
        field_2c0->set_shown(0);
        return;
    }
    field_2c0->set_shown(5);
    START_STATIC(DAT_00780cc0, DAT_00780cc4, 1, FUN_005082d0)
    START_STATIC(DAT_00780cbc, DAT_00780cc4, 2, FUN_005082a0)
    DAT_00780cc0.assign(g_empty_wide_text);
    int first = 1;
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cb8, DAT_00780cc4, 4, FUN_00508270,
             "translateConstructorHP", a)
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cb4, DAT_00780cc4, 8, FUN_00508240,
             "translateConstructorShield", b)
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cb0, DAT_00780cc4, 0x10, FUN_00508210,
             "translateConstructorArmour", c)
    ADD_LINE(DAT_00780cc0, DAT_00780cbc, DAT_00780cac, DAT_00780cc4, 0x20, FUN_005081e0,
             "translateConstructorSpeed", d)
    field_2c0->set_text(&DAT_00780cc0);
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

void ConstructionDialog::FUN_00508300(int shown, int a, int b, int c, int d, int e)
{
    if (!shown) {
        field_2c4->set_shown(0);
        return;
    }
    field_2c4->set_shown(5);
    START_STATIC(DAT_00780ca4, DAT_00780ca8, 1, FUN_00508b80)
    START_STATIC(DAT_00780ca0, DAT_00780ca8, 2, FUN_00508b50)
    START_STATIC(DAT_00780c9c, DAT_00780ca8, 4, FUN_00508b20)
    DAT_00780ca4.assign(g_empty_wide_text);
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
        format_wide(&DAT_00780ca0, DAT_00780c88.buffer->text, DAT_00780c9c.buffer->text);
        DAT_00780ca4.append(DAT_00780ca0.buffer->text);
    }
    if (d != -1 && e != -1) {
        if (!first)
            DAT_00780ca4.append(L'\n');
        START_STATIC(LSDAT_007a1e24, DAT_00780c84, 1, LS_00509340)
        look_up(LSDAT_007a1e24, "translateConstructorAmmoMiner");
        format_wide(&DAT_00780ca0, LSDAT_007a1e24.buffer->text, d, e);
        DAT_00780ca4.append(DAT_00780ca0.buffer->text);
    } else if (d != -1 || e != -1) {
        if (!first)
            DAT_00780ca4.append(L'\n');
        START_STATIC(DAT_00780c80, DAT_00780c84, 2, FUN_00508a00)
        look_up(DAT_00780c80, "translateConstructorAmmo");
        format_wide(&DAT_00780ca0, DAT_00780c80.buffer->text, d != -1 ? d : e);
        DAT_00780ca4.append(DAT_00780ca0.buffer->text);
    }
    field_2c4->set_text(&DAT_00780ca4);
}

// --- the panels' tips ------------------------------------------------------------------

// The tips of the panels' pages turned on, the page shown's only, or off and
// closed: while a dialog is over them
extern "C" void __stdcall FUN_0050a480(int shown)
{
    for (int panel = 0; panel < 2; panel++) {
        TabControl *tabs;
        if (panel == 0) {
            if (!g_selection_panel)
                continue;
            tabs = (TabControl *)g_selection_panel->control(0x210d);
        } else {
            ProductionPanel *other = g_production_panel;
            if (!other)
                continue;
            tabs = other->page_tabs;
            if (shown)
                other->make_page_tips();
            else
                CLOSE_TIPS(other->field_98)
        }
        if (!tabs)
            continue;
        Dialog *page;
        for (int i = 0; (page = tabs->page(i)) != 0; i++) {
            int on = shown ? tabs->current() == page : 0;
            if (page->class_bits() == 1) {
                SelectionPage *selected = (SelectionPage *)page;
                selected->turn_tips(on);
                selected->turn_picture_tip(on);
                selected->turn_bars_tips(on);
                if (shown)
                    selected->FUN_004e3fa0();
                else
                    CLOSE_TIPS(selected->field_f0)
            } else
                ((ItemPage *)page)->turn_tips(on);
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
    if (!a.buffer->length) {                                                    \
        look_up_text(&a, key_a);                                                \
        look_up_text(&b, key_b);                                                \
    }                                                                           \
    name.ref(&a);                                                               \
    name_short.ref(&b);

int ProductionItemPage::FUN_0050a7b0(TabControl *tabs, int index, unsigned kinds)
{
    WideText name, name_short;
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

void ProductionItemPage::FUN_0050aed0()
{
    START_STATIC(DAT_00780c14, DAT_00780c18, 1, FUN_0050b2f0)
    START_STATIC(DAT_00780c10, DAT_00780c18, 2, FUN_0050b2c0)
    field_23c = first_item;
    FUN_004e86a0();
    if (field_260.count > 0)
        field_260.count = 0;
    look_up(DAT_00780c10, "translateConstructorPredefinedSign");
    Level *level = g_interface->FUN_0048e320();
    // The records by their kinds
    ProductionRecordArray *military = field_25c & 0x10
        ? &g_interface->get_part()->player->research->records[0] : 0;
    ProductionRecordArray *civil = field_25c & 0x20
        ? &g_interface->get_part()->player->research->records[1] : 0;
    ProductionRecordArray *ships = field_25c & 2
        ? &g_interface->get_part()->player->research->records[2] : 0;
    for (int list = 0; list < 3; list++) {
        ProductionRecordArray *records = list == 0 ? military : list == 1 ? civil : ships;
        if (!records)
            continue;
        int count = records->count;
        for (int i = 0; i < count; i++) {
            if (!(field_25c & records->elements[i].field_c))
                continue;
            field_260.add(records->elements[i].record_id);
            DAT_00780c14.ref(&records->elements[i].record_name);
            if (level) {
                if (g_interface->FUN_0048e330(&records->elements[i])) {
                    WideText tip, second;
                    tip.init();
                    second.init();
                    FUN_004ea200(&DAT_00780c14, &second, &DAT_00780c10, &tip, -1, -1);
                    second.destroy();
                    tip.release();
                } else {
                    WideText tip, third, second;
                    tip.init();
                    third.init();
                    second.init();
                    FUN_004ea200(&DAT_00780c14, &second, &third, &tip, -1, -1);
                    second.destroy();
                    third.destroy();
                    tip.release();
                }
            } else {
                WideText tip, third, second;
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

int ProductionItemPage::FUN_0050b320()
{
    return g_interface->FUN_0048e320() != 0;
}

int ProductionItemPage::FUN_0050b340(int index, int twice)
{
    ConstructionDialog *dialog = (ConstructionDialog *)(parent() ? parent()->FUN_00408000()
                                                                : this);
    int id = field_260.elements[index];
    if (dialog->chosen_model != -1)
        ((ProductionItemPage *)dialog->kind_tabs->page(dialog->field_194))
            ->press_item(dialog->chosen_model, 0);
    int page;
    Dialog *other;
    for (page = 0; (other = dialog->kind_tabs->page(page)) != 0; page++)
        if (other == this)
            break;
    if (!other)
        page = -1;
    ((ProductionItemPage *)dialog->kind_tabs->page(page))->press_item(index, 1);
    dialog->chosen_model = index;
    dialog->field_194 = page;
    dialog->FUN_00503800(id);
    return 1;
}

float ProductionItemPage::FUN_0050b490(int index)
{
    return DAT_00733cbc;
}

const Type_004e4970 *ProductionItemPage::FUN_0050b4a0(int index, Mesh **meshes)
{
    PlayerPart *part = g_interface->get_part();
    ProductionRecord *record = part->player->research->FUN_0052d3a0(field_260.elements[index]);
    if (record)
        return FUN_004e47c0(record, meshes, 1);
    return 0;
}

int ProductionItemPage::FUN_0050b4f0(int index)
{
    return index < field_260.count ? field_260.elements[index] : -1;
}
