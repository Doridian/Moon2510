// The designs of the dialog that makes and changes units (src/dialog.h's
// ConstructionDialog): one put together from parts, shown with its cost, its time
// and what its equipment adds up to, and added to the player's records or put
// in the place of one. Its rows of parts and models are in
// src/construction.cpp.
#include "dialog.h"
#include "dialogtext.h"
#include "game.h"
#include "params.h"
#include "player.h"
#include "state.h"
#include "unit.h"
#include "unitbase.h"
#include "widgets.h"
#include "designstart.h"
#include "objectkind.h"

static CountedObject *const DAT_00733cb0 = 0;   // 0, in .rdata
extern "C" float g_screen_scale;        // the screen's width in 640ths

// What it changes, kept while it's open
extern "C" MapObject *DAT_00780e0c;

extern "C" const Type_004e4970 *__stdcall FUN_004e47c0(const ProductionRecord *record,
                                                       Mesh **meshes, int page);
// The scripts of a kind of unit: their ids and their names
extern "C" void __stdcall sort_scripts(unsigned kind, int weapon, int b, IdArray *ids,
                                       LSClass_0074facc *names);

// A mesh held: let go of
struct Type_005247f0 {
    void FUN_005247f0();

    Mesh *field_0;
};

// An array's elements made, and unmade (the compiler's helpers)
extern "C" void __stdcall FUN_00401000(void *elements, unsigned size, int count,
                                       void (Type_00537590::*make)());
extern "C" void __stdcall FUN_00404870(void *elements, unsigned size, int count,
                                       void (Type_005247f0::*unmake)());

// The second, from the last down
extern "C" void __stdcall FUN_00404870(void *elements, unsigned size, int count,
                                       void (Type_005247f0::*unmake)())
{
    BYTE *element = (BYTE *)elements + size * count;
    while (--count >= 0) {
        element -= size;
        (((Type_005247f0 *)element)->*unmake)();
    }
}

void Type_005247f0::FUN_005247f0()
{
    if (field_0)
        field_0->release_reference();
}

// The guards of the functions' own static strings, and arrays
extern "C" BYTE DAT_00780cf4, DAT_00780c5c, DAT_00780c70;

static __forceinline const ParameterValue *values_of(int id)
{
    return g_parameters.values(id);
}

// Nine meshes, held while a picture is given them
static __forceinline void drop_meshes(Mesh **end)
{
    for (int i = 9; i; i--)
        if (*--end)
            (*end)->release_reference();
}

// --- the texts let go of at exit ---------------------------------------------------
//
// The strings of functions that aren't ours yet; the others are beside theirs
STATIC_TEXT(DAT_00780dc4, FUN_004fde30)
STATIC_TEXT(DAT_00780dc8, FUN_004fde60)
STATIC_TEXT(DAT_00780d70, FUN_005007f0)
STATIC_TEXT(DAT_00780d74, FUN_00500820)
STATIC_TEXT(DAT_00780d78, FUN_00500850)
STATIC_TEXT(DAT_00780d7c, FUN_00500880)
STATIC_TEXT(DAT_00780d80, FUN_005008b0)
STATIC_TEXT(DAT_00780d84, FUN_005008e0)
STATIC_TEXT(DAT_00780d88, FUN_00500910)
STATIC_TEXT(DAT_00780d8c, FUN_00500940)
STATIC_TEXT(DAT_00780d68, FUN_00500cb0)
STATIC_TEXT(DAT_00780d5c, FUN_00501410)
STATIC_TEXT(DAT_00780d60, FUN_00501440)
STATIC_TEXT(DAT_00780d38, FUN_00502bb0)
STATIC_TEXT(DAT_00780d3c, FUN_00502be0)
STATIC_TEXT(DAT_00780d40, FUN_00502c10)
STATIC_TEXT(DAT_00780d44, FUN_00502c40)
STATIC_TEXT(DAT_00780d48, FUN_00502c70)
STATIC_TEXT(DAT_00780d4c, FUN_00502ca0)
STATIC_TEXT(DAT_00780d50, FUN_00502cd0)
STATIC_TEXT(DAT_00780d54, FUN_00502d00)
STATIC_TEXT(DAT_00780d30, FUN_00503500)
STATIC_TEXT(DAT_00780d04, FUN_00505ca0)
STATIC_TEXT(DAT_00780cf8, FUN_005063c0)
STATIC_TEXT(DAT_00780cfc, FUN_005063f0)
STATIC_TEXT(DAT_00780cc8, FUN_005075b0)
STATIC_TEXT(DAT_00780ccc, FUN_005075e0)
STATIC_TEXT(DAT_00780cd0, FUN_00507610)
STATIC_TEXT(DAT_00780cd4, FUN_00507640)
STATIC_TEXT(DAT_00780cd8, FUN_00507670)
STATIC_TEXT(DAT_00780cac, FUN_005081e0)
STATIC_TEXT(DAT_00780cb0, FUN_00508210)
STATIC_TEXT(DAT_00780cb4, FUN_00508240)
STATIC_TEXT(DAT_00780cb8, FUN_00508270)
STATIC_TEXT(DAT_00780cbc, FUN_005082a0)
STATIC_TEXT(DAT_00780cc0, FUN_005082d0)
STATIC_TEXT(DAT_00780c80, FUN_00508a00)
STATIC_TEXT(DAT_00780c88, FUN_00508a30)
STATIC_TEXT(DAT_00780c8c, FUN_00508a60)
STATIC_TEXT(DAT_00780c90, FUN_00508a90)
STATIC_TEXT(DAT_00780c94, FUN_00508ac0)
STATIC_TEXT(DAT_00780c98, FUN_00508af0)
STATIC_TEXT(DAT_00780c9c, FUN_00508b20)
STATIC_TEXT(DAT_00780ca0, FUN_00508b50)
STATIC_TEXT(DAT_00780ca4, FUN_00508b80)
STATIC_TEXT(DAT_00780c1c, FUN_0050ace0)
STATIC_TEXT(DAT_00780c20, FUN_0050ad10)
STATIC_TEXT(DAT_00780c28, FUN_0050ad40)
STATIC_TEXT(DAT_00780c2c, FUN_0050ad70)
STATIC_TEXT(DAT_00780c30, FUN_0050ada0)
STATIC_TEXT(DAT_00780c34, FUN_0050add0)
STATIC_TEXT(DAT_00780c38, FUN_0050ae00)
STATIC_TEXT(DAT_00780c3c, FUN_0050ae30)
STATIC_TEXT(DAT_00780c40, FUN_0050ae60)
STATIC_TEXT(DAT_00780c44, FUN_0050ae90)

// --- a design ----------------------------------------------------------------------

VehicleDesign *VehicleDesign::FUN_00503460(const VehicleDesign *other)
{
    *this = *other;
    return this;
}

void ConstructionDialog::FUN_00507b20(const VehicleDesign *design)
{
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    ProductionRecord record;
    const Type_004e4970 *look = FUN_004e47c0(record.FUN_004b9210(design), meshes, 0);
    record.FUN_004b9460();
    if (DAT_0078143c) {
        PlayerPart *part = g_interface->get_part();
        field_2b4->FUN_0062ec80(meshes, part->player->colour, DAT_0074655c, DAT_00746554, DAT_00746558,
                                DAT_00781440, DAT_00746560);
    } else if (look) {
        PlayerPart *part = g_interface->get_part();
        field_2b4->FUN_0062ec80(meshes, part->player->colour, look->field_0[2], look->field_0[0],
                                look->field_0[1], look->field_0[3], look->field_0[4]);
    } else {
        PlayerPart *part = g_interface->get_part();
        field_2b4->FUN_0062ec80(meshes, part->player->colour, 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    drop_meshes(&meshes[9]);
}

// 256 over one of its values, which by the three bits its kind of weapon has
int ConstructionDialog::FUN_00509be0(const ParameterValue *values)
{
    switch (values[0x98 / 4].word >> 3 & 7) {
    case 0:
    case 1:
        if (values[0x7c / 4].word > 0)
            return 0x100 / values[0x7c / 4].word;
        return 0;
    case 2:
        if (values[0x90 / 4].word > 0)
            return 0x100 / values[0x90 / 4].word;
        if (values[0x8c / 4].word > 0)
            return 0x100 / values[0x8c / 4].word;
        return 0;
    case 3:
    case 4:
    case 5:
        if (values[0x94 / 4].word > 0)
            return 0x100 / values[0x94 / 4].word;
        return 0;
    }
    return 0;
}

void ConstructionDialog::FUN_00509770(ProductionRecord *record, int *cost, int *time, int *a, int *b,
                                      int *c, int *d)
{
    PlayerResearch::FUN_0052b1d0(record);
    *cost = record->field_14;
    *time = record->field_10;
    if (record->product != -1) {
        const ParameterValue *values = values_of(record->product);
        *a = values[0x38 / 4].word;
        if (values[0x64 / 4].word != -1) {
            if (record->shield != -1)
                *b = values_of((values[0x64 / 4].word & 0xffff0000) + record->shield)[1].word;
            else
                *b = 0;
        } else
            *b = -1;
        *c = values[0x40 / 4].word;
        if ((values[0].word & OBJECT_VEHICLE) == OBJECT_VEHICLE)
            *d = FUN_00509be0(values);
        else
            *d = -1;
    } else {
        *a = 0;
        *b = -1;
        *c = 0;
        *d = field_90 ? -1 : 0;
    }
}

int ConstructionDialog::FUN_0050a340(int kind)
{
    if (kind == -2) {
        if (shown_design.field_0 != -1)
            return place_of(field_220, shown_design.field_0);
    } else if (kind == -1) {
        if (shown_design.shield != -1) {
            int shield = (values_of(shown_design.field_0)[0x64 / 4].word & 0xffff0000)
                + shown_design.shield;
            return place_of(field_220, shield);
        }
    } else if (kind >= 0 && kind <= 3) {
        if (shown_design.places[kind].field_8 != -1)
            return place_of(field_220, shown_design.places[kind].field_8);
    } else {
        if (shown_design.places[kind - 4].field_10 != -1)
            return place_of(field_220, shown_design.places[kind - 4].field_10);
    }
    return -1;
}

// The design shown: its picture, what it costs, how long it takes, and what
// its equipment adds up to
void ConstructionDialog::FUN_00502d30(int picture)
{
    if (picture) {
        if (shown_design.field_0 != -1)
            FUN_00507b20(&shown_design);
        else {
            Mesh *meshes[9];
            memset(meshes, 0, sizeof meshes);
            PlayerPart *part = g_interface->get_part();
            field_2b4->FUN_0062ec80(meshes, part->player->colour, DAT_0074655c, DAT_00746554, DAT_00746558,
                                    DAT_00781440, DAT_00746560);
            drop_meshes(&meshes[9]);
        }
    }
    ProductionRecord record;
    record.FUN_004b9210(&shown_design);
    int cost, time;
    int a, b, c, d;
    FUN_00509770(&record, &cost, &time, &a, &b, &c, &d);
    int e, f, g, h, k;
    PlayerPart *part = g_interface->get_part();
    part->player->research->FUN_0052b390(&record, &e, &f, &g, &h, &k);
    if (field_90 == 0) {
        FUN_00507c10(1, a, b, c, d);
        FUN_00508300(1, e, f, g, h, k);
        FUN_00508bb0(1, cost);
        FUN_00508d70(1, time);
    } else {
        cost = FUN_00509890();
        FUN_00507c10(1, a, b, c, d);
        FUN_00508300(1, e, f, g, h, k);
        FUN_00508bb0(1, cost);
        FUN_00508d70(0, -1);
    }
    record.FUN_004b9460();
}

STATIC_TEXT(DAT_00780d28, FUN_00503fe0)

void ConstructionDialog::FUN_00503e30()
{
    start_design();
}

// --- a part chosen, and taken out ---------------------------------------------------

void ConstructionDialog::FUN_00501800(int part)
{
    field_198 = part;
    NumberArray *kinds = &field_19c;
    int kind = kinds->elements[chosen_part_kind];
    int id = field_220.elements[part];
    int places = 0;
    int dropped = 0;
    if (kind == -2) {
        places = 1;
        ProductionRecord record;
        record.construct();
        record.product = id;
        VehicleDesign design;
        shown_design = *design.FUN_004b97c0(&record);
        design.design_name.release();
        record.FUN_004b9460();
    } else if (kind == -1)
        shown_design.shield = id & 0xffff;
    else if (kind >= 0 && kind <= 3) {
        shown_design.places[kind].field_8 = id;
        shown_design.places[kind].field_0 |= 4;
        const ParameterValue *values = values_of(id);
        shown_design.places[kind].field_c = values[0x40 / 4].word;
        if (!values[0x40 / 4].word) {
            if (shown_design.places[kind].field_0 & 2) {
                shown_design.places[kind].field_0 &= ~0xa;
                shown_design.places[kind].field_10 = -1;
                places = 1;
            }
        } else if (!(shown_design.places[kind].field_0 & 2)) {
            shown_design.places[kind].field_0 |= 2;
            places = 1;
        } else if (shown_design.places[kind].field_0 & 8
                   && !masks_match(values[0x40 / 4].word,
                                   values_of(shown_design.places[kind].field_10)[0x3c / 4].word)) {
            dropped = 1;
            shown_design.places[kind].field_0 &= ~8;
            shown_design.places[kind].field_10 = -1;
        }
    } else {
        int place = kind - 4;
        shown_design.places[place].field_10 = id;
        shown_design.places[place].field_0 |= 8;
    }
    FUN_00501c40(kind, places, dropped);
}

void ConstructionDialog::FUN_00501a60()
{
    if (field_198 == -1)
        return;
    int kind = field_19c.elements[chosen_part_kind];
    int places = 0;
    if (kind == -2) {
        places = 1;
        ProductionRecord record;
        record.construct();
        VehicleDesign design;
        shown_design = *design.FUN_004b97c0(&record);
        design.design_name.release();
        record.FUN_004b9460();
    } else if (kind == -1)
        shown_design.shield = -1;
    else if (kind >= 0 && kind <= 3) {
        if (shown_design.places[kind].field_4 & 0x80000000)
            return;
        shown_design.places[kind].field_8 = -1;
        shown_design.places[kind].field_0 &= ~4;
        shown_design.places[kind].field_c = 0;
        if (shown_design.places[kind].field_0 & 2) {
            places = 1;
            shown_design.places[kind].field_0 &= ~0xa;
            shown_design.places[kind].field_10 = -1;
        }
    } else {
        int place = kind - 4;
        shown_design.places[place].field_10 = -1;
        shown_design.places[place].field_0 &= ~8;
    }
    FUN_00501c40(kind, places, 0);
    if (field_198 != -1) {
        int button = FUN_00506630(field_198);
        if (button != -1)
            field_2f8.elements[button]->set_checked(0);
        field_198 = -1;
    }
}

// --- the records ---------------------------------------------------------------------

// The page of a record's bits shown
void ConstructionDialog::FUN_005044a0(ProductionRecord *record)
{
    int index = 0;
    unsigned kind = PlayerResearch::FUN_0052b570(record);
    ProductionItemPage *page;
    for (; (page = (ProductionItemPage *)kind_tabs->page(index)) != 0; index++) {
        if (page->field_25c & 0x10 && kind & 0x10 && (kind & 0xf) != 2
            || page->field_25c & 0x20 && kind & 0x20 && (kind & 0xf) != 2
            || page->field_25c & 2 && (kind & 0xf) == 2) {
            show_page(index);
            return;
        }
    }
}

// A script's id copied, word by word
struct IdWords {
    DWORD field_0, field_4, field_8, field_c;

    __forceinline IdWords &operator=(const IdWords &other)
    {
        field_0 = other.field_0;
        field_4 = other.field_4;
        field_8 = other.field_8;
        field_c = other.field_c;
        return *this;
    }
};

// Whether the design is still the record's: if not, it can be added or
// change it
void ConstructionDialog::FUN_004fee80()
{
    if (field_90 != 0 || field_94 != 3 || field_24c && field_248 || shown_design.field_0 == -1)
        return;
    for (int i = 0; i < 4; i++)
        if (shown_design.places[i].field_0 & 1 && !(shown_design.places[i].field_0 & 4))
            return;
    Control *name = (Control *)control(0x6029);
    if (name)
        name->get_text(&shown_design.design_name);
    int script = ((ComboBox *)control(0x602a))->list->selection();
    if (script != -1)
        shown_design.field_8 = field_16c.elements[script];
    else
        shown_design.field_8 = g_no_guid;
    PlayerPart *part = g_interface->get_part();
    ProductionRecord *record = part->player->research->FUN_0052d3a0(field_168);
    if (!record)
        return;
    if (!makes(record, shown_design)) {
        field_248 = 1;
        FUN_00509090();
        field_24c = 1;
        FUN_00509090();
    }
}

// The design made a record: added, or the one that's the same but for its
// name changed
void ConstructionDialog::FUN_00504010()
{
    Control *control = (Control *)this->control(0x6029);
    if (control)
        control->get_text(&shown_design.design_name);
    int script = ((ComboBox *)this->control(0x602a))->list->FUN_00409090();
    if (script != -1)
        *(IdWords *)&shown_design.field_8 = *(const IdWords *)&field_16c.elements[script];
    else
        *(IdWords *)&shown_design.field_8 = *(const IdWords *)&g_no_guid;
    if (field_94 == 3 && field_168 != -1) {
        PlayerPart *part = g_interface->get_part();
        ProductionRecord *old = part->player->research->FUN_0052d3a0(field_168);
        if (old) {
            WideText name;
            int same = FUN_0052b650(&name, old)->is(shown_design.design_name.chars());
            name.release();
            if (same)
                PlayerResearch::FUN_0052bf90(&shown_design);
        }
    }
    ProductionRecord record;
    ProductionRecord *known = g_interface->get_part()->player->get_research()->FUN_0052d280(
        &shown_design);
    record.FUN_004b9210(&shown_design);
    if (known) {
        record.record_id = known->record_id;
        WideText name;
        int same = FUN_0052b650(&name, &record)->is(record.record_name.chars());
        name.release();
        if (!same) {
            g_interface->FUN_00491ef0(&record);
            field_9c = 1;
            field_a0 = known->record_id;
            VehicleDesign empty;
            field_a4 = *empty.construct();
            empty.design_name.release();
            control = (Control *)this->control(0x6029);
            if (control)
                control->set_text(&record.record_name);
        }
    } else
        g_interface->FUN_00491e60(&record);
    FUN_005044a0(&record);
    record.FUN_004b9460();
    start_design();
}

// The record chosen changed to the design, which is new from then on
void ConstructionDialog::FUN_00504590()
{
    Control *control = (Control *)this->control(0x6029);
    if (control)
        control->get_text(&shown_design.design_name);
    int script = ((ComboBox *)this->control(0x602a))->list->FUN_00409090();
    if (script != -1)
        *(IdWords *)&shown_design.field_8 = *(const IdWords *)&field_16c.elements[script];
    else
        *(IdWords *)&shown_design.field_8 = *(const IdWords *)&g_no_guid;
    if (field_168 != -1) {
        PlayerPart *part = g_interface->get_part();
        ProductionRecord *old = part->player->research->FUN_0052d3a0(field_168);
        if (old) {
            WideText name;
            int same = FUN_0052b650(&name, old)->is(shown_design.design_name.chars());
            name.release();
            if (same)
                PlayerResearch::FUN_0052bf90(&shown_design);
        }
    }
    ProductionRecord record;
    record.FUN_004b9210(&shown_design);
    record.record_id = field_168;
    g_interface->FUN_00491ef0(&record);
    field_9c = 1;
    field_a0 = field_168;
    VehicleDesign empty;
    field_a4 = *empty.construct();
    empty.design_name.release();
    record.FUN_004b9460();
}

void ConstructionDialog::FUN_004fe260()
{
    if (chosen_model == -1)
        return;
    PlayerPart *part = g_interface->get_part();
    ProductionRecord *record = part->player->research->FUN_0052d3a0(field_168);
    if (!record)
        return;
    g_interface->FUN_0048e350(record);
    ProductionItemPage *page;
    for (int i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++)
        page->FUN_0050aed0();
    page = (ProductionItemPage *)kind_tabs->page(field_194);
    page->press_item(chosen_model, 1);
    show_chosen_page();
    page = (ProductionItemPage *)kind_tabs->page(field_194);
    int item = chosen_model;
    if (!page->shown(item)) {
        if (item < page->first_item) {
            page->start_from(item);
            page->FUN_004e6720();
        } else {
            page->start_from(item - page->items_shown + 1);
            page->FUN_004e6720();
        }
    }
    page->arrows();
}

// A record found in the pages, its page shown and it chosen
void ConstructionDialog::FUN_00503ba0(int id)
{
    ProductionItemPage *page;
    for (int i = 0; (page = (ProductionItemPage *)kind_tabs->page(i)) != 0; i++) {
        int item = place_of(*(const NumberArray *)&page->field_260, id);
        if (item == -1)
            continue;
        if (chosen_model != -1) {
            if (field_90 == 0 && field_194 != -1
                && chosen_model < ((ProductionItemPage *)kind_tabs->page(field_194))->field_260.count) {
                ((ProductionItemPage *)kind_tabs->page(field_194))->press_item(chosen_model, 0);
            }
            chosen_model = -1;
            field_194 = -1;
        }
        chosen_model = item;
        field_194 = i;
        show_chosen_page();
        page->press_item(chosen_model, 1);
        if (!page->shown(chosen_model)) {
            if (chosen_model < page->first_item) {
                page->start_from(chosen_model);
                page->FUN_004e6720();
            } else
                page->FUN_004e8560(chosen_model - page->items_shown + 1);
        }
        page->FUN_004e6720();
        FUN_00503800(id);
        return;
    }
}

// --- emptied -------------------------------------------------------------------------

void ConstructionDialog::FUN_005066c0()
{
    field_2e4.close_all();
    if (field_19c.count > 0)
        field_19c.count = 0;
    chosen_part_kind = -1;
    FUN_00507950();
    field_198 = -1;
    field_264 = 0;
    if (chosen_model != -1) {
        if (field_90 == 0)
            ((ProductionItemPage *)kind_tabs->page(field_194))->press_item(chosen_model, 0);
        else if (model_shown(chosen_model))
            field_348.elements[chosen_model - first_model]->set_checked(0);
        chosen_model = -1;
        field_194 = -1;
    }
    field_168 = -1;
    field_180 = -1;
    field_184 = 13;
    field_188 = 13;
    FUN_00507c10(1, 0, 0, 0, field_90 ? -1 : 0);
    FUN_00508300(0, -1, -1, -1, -1, -1);
    FUN_00508bb0(1, 0);
    FUN_00508d70(field_90 ? -1 : 1, -1);
    field_248 = 0;
    field_24c = 0;
    field_2b8->set_shown(0);
    field_2bc->set_shown(0);
    {
        WideText text;
        text.init();
        show_state(0, text);
        drop_text(text);
    }
    {
        WideText text;
        text.init();
        Control *control = (Control *)this->control(0x6029);
        if (control)
            control->set_text(&text);
        drop_text(text);
    }
    ComboBox *list = (ComboBox *)control(0x602a);
    if (list) {
        list->list->clear();
        list->field_68->FUN_0062b8a0(g_empty_wide_text);
    }
    if (field_16c.count > 0)
        field_16c.count = 0;
    {
        Mesh *meshes[9];
        FUN_00401000(meshes, sizeof *meshes, 9, &Type_00537590::construct);
        PlayerPart *part = g_interface->get_part();
        field_2b4->FUN_0062ec80(meshes, part->player->colour, DAT_0074655c, DAT_00746554, DAT_00746558,
                                DAT_00781440, DAT_00746560);
        FUN_00404870(meshes, sizeof *meshes, 9, &Type_005247f0::FUN_005247f0);
    }
    clear(DAT_00780e0c, DAT_00733cb0);
    if (g_dialog_objects.count > 0) {
        CountedObject **element = g_dialog_objects.elements;
        for (int n = g_dialog_objects.count; n; n--, element++)
            FUN_00497010(element);
        g_dialog_objects.count = 0;
    }
    {
        ProductionRecord record;
        field_114 = *record.construct();
        record.FUN_004b9460();
    }
    field_94 = 0;
    {
        VehicleDesign empty;
        shown_design.FUN_00503460(empty.construct());
        empty.design_name.release();
    }
    field_9c = 0;
    field_a0 = -1;
    {
        VehicleDesign empty;
        field_a4.FUN_00503460(empty.construct());
        empty.design_name.release();
    }
}

// --- the picture's place, and an array ------------------------------------------------

// A picture's square in the middle of a room, and what's left and right of it
void ConstructionDialog::FUN_004ff730(const RECT *room, RECT *left, RECT *middle, RECT *right)
{
    int size = room->bottom - 2 * -(int)(g_screen_scale * -8.0f) - room->top;
    middle->left = room->left + (room->right - room->left) / 2 - size / 2;
    middle->right = middle->left + size;
    middle->top = room->top - (int)(g_screen_scale * -8.0f);
    middle->bottom = room->bottom - (int)(g_screen_scale * 8.0f);
    left->left = room->left - (int)(g_screen_scale * -8.0f);
    left->right = middle->left - (int)(g_screen_scale * 15.0f);
    left->top = middle->top;
    left->bottom = middle->bottom;
    right->left = middle->right - (int)(g_screen_scale * -15.0f);
    right->right = room->right - (int)(g_screen_scale * 8.0f);
    right->top = middle->top;
    right->bottom = middle->bottom;
}

extern "C" CommandArray DAT_00780d10;       // let go of when the game ends

extern "C" void FUN_00504f80()
{
    set_vftable(&DAT_00780d10, &Class_0072bcb8::vftable);
    if (DAT_00780d10.elements) {
        Reference *gone = (Reference *)DAT_00780d10.elements;
        int count = DAT_00780d10.count;
        if (count)
            for (; count; count--, gone++)
                gone->destroy();
        deallocate(DAT_00780d10.elements);
        DAT_00780d10.elements = 0;
    }
    set_vftable(&DAT_00780d10, &ArrayRoot::vftable);
}

// --- the scripts ---------------------------------------------------------------------

extern "C" LSClass_0074facc DAT_00780ce0;     // their names

extern "C" void FUN_005065e0()
{
    DAT_00780ce0.destruct();
}

static __forceinline void empty_names()
{
    if (DAT_00780ce0.count > 0) {
        destruct_strings(DAT_00780ce0.elements, DAT_00780ce0.count);
        DAT_00780ce0.count = 0;
    }
}

void ConstructionDialog::FUN_00506420(GUID script)
{
    if (!(DAT_00780cf4 & 1)) {
        DAT_00780cf4 |= 1;
        DAT_00780ce0.elements = 0;
        DAT_00780ce0.count = DAT_00780ce0.room = DAT_00780ce0.grow_by = 0;
        set_vftable(&DAT_00780ce0, &LSClass_0074facc::vftable);
        atexit(FUN_005065e0);
    }
    empty_names();
    ComboBox *list = (ComboBox *)control(0x602a);
    if (list) {
        list->list->clear();
        list->field_68->FUN_0062b8a0(g_empty_wide_text);
    }
    IdArray *scripts = &field_16c;
    if (scripts->count > 0)
        scripts->count = 0;
    sort_scripts(field_180, field_184, field_188, scripts, &DAT_00780ce0);
    g_interface->FUN_00494000(scripts, &DAT_00780ce0);
    ComboBox *shown = (ComboBox *)control(0x602a);
    int count = DAT_00780ce0.count;
    for (int n = 0; n < count; n++) {
        Class_0073c3d4 *lines = shown->list;
        lines->FUN_006326d0(lines->texts.count, DAT_00780ce0.elements[n].chars(), 0);
    }
    if (count > 0) {
        if (script == g_no_guid)
            shown->select_line(0);
        else {
            int i;
            for (i = 0; i < count; i++)
                if (field_16c.elements[i] == script)
                    break;
            if (i < count)
                shown->select_line(i);
            else
                shown->select_line(-1);
        }
    }
    empty_names();
}

STATIC_TEXT(DAT_00780c58, FUN_00509330)
STATIC_TEXT(DAT_00780c54, FUN_00509300)
STATIC_TEXT(DAT_00780c50, FUN_005092d0)
STATIC_TEXT(DAT_00780c4c, FUN_005092a0)

void ConstructionDialog::FUN_00509090()
{
    field_2b8->set_shown(0);
    field_2bc->set_shown(0);
    if (field_248 && field_24c) {
        field_2b8->set_shown(5);
        START_STATIC(DAT_00780c58, DAT_00780c5c, 1, FUN_00509330)
        look_up(DAT_00780c58, "translateConstructorAddToList");
        field_2b8->set_text(&DAT_00780c58);
        field_2bc->set_shown(5);
        START_STATIC(DAT_00780c54, DAT_00780c5c, 2, FUN_00509300)
        look_up(DAT_00780c54, "translateConstructorUpdate");
        field_2bc->set_text(&DAT_00780c54);
    } else if (field_248) {
        field_2bc->set_shown(5);
        START_STATIC(DAT_00780c50, DAT_00780c5c, 4, FUN_005092d0)
        look_up(DAT_00780c50, "translateConstructorAddToList");
        field_2bc->set_text(&DAT_00780c50);
    } else if (field_24c) {
        field_2bc->set_shown(5);
        START_STATIC(DAT_00780c4c, DAT_00780c5c, 8, FUN_005092a0)
        look_up(DAT_00780c4c, "translateConstructorUpdate");
        field_2bc->set_text(&DAT_00780c4c);
    }
}

// --- the time ------------------------------------------------------------------------

STATIC_TEXT(DAT_00780c6c, FUN_00509060)
STATIC_TEXT(DAT_00780c68, FUN_00509030)
STATIC_TEXT(DAT_00780c64, FUN_00509000)
STATIC_TEXT(DAT_00780c60, FUN_00508fd0)

void ConstructionDialog::FUN_00508d70(int shown, int time)
{
    if (!shown) {
        field_2cc->set_shown(0);
        return;
    }
    field_2cc->set_shown(5);
    START_STATIC(DAT_00780c6c, DAT_00780c70, 1, FUN_00509060)
    DAT_00780c6c.assign(g_empty_wide_text);
    if (time != -1) {
        int seconds = time / g_ticks_a_second;
        if (seconds < 60) {
            START_STATIC(DAT_00780c68, DAT_00780c70, 2, FUN_00509030)
            look_up(DAT_00780c68, "translateConstructorTimeSec");
            format_wide(&DAT_00780c6c, DAT_00780c68.buffer->text, seconds);
        } else if (seconds % 60) {
            START_STATIC(DAT_00780c64, DAT_00780c70, 4, FUN_00509000)
            look_up(DAT_00780c64, "translateConstructorTimeMinSec");
            format_wide(&DAT_00780c6c, DAT_00780c64.buffer->text, seconds / 60,
                         seconds % 60);
        } else {
            START_STATIC(DAT_00780c60, DAT_00780c70, 8, FUN_00508fd0)
            look_up(DAT_00780c60, "translateConstructorTimeMin");
            format_wide(&DAT_00780c6c, DAT_00780c60.buffer->text, seconds / 60);
        }
    }
    field_2cc->set_text(&DAT_00780c6c);
}

// --- its pages ---------------------------------------------------------------------

ProductionItemPage *ProductionItemPage::FUN_0050a750(unsigned flags)
{
    set_vftable(this, &vftable);
    field_260.destroy();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
