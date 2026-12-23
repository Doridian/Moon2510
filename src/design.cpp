// The designs of the dialog that makes and changes units (src/dialog.h's
// Class_00734658): one put together from parts, shown with its cost, its time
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

static Class_0073d150 *const DAT_00733cb0 = 0;  // 0, in .rdata
extern "C" float DAT_00a3d2e0;          // the screen's width in 640ths

// What it changes, kept while it's open
extern "C" Class_00730aec *DAT_00780e0c;

extern "C" const Type_004e4970 *__stdcall FUN_004e47c0(const Class_00732cc0 *record,
                                                       Class_0073ae94 **meshes, int page);
// The scripts of a kind of unit: their ids and their names
extern "C" void __stdcall FUN_00475ff0(unsigned kind, int weapon, int b, Class_007309d0 *ids,
                                       LSClass_0074facc *names);

// A mesh held: let go of
struct Type_005247f0 {
    void FUN_005247f0();

    Class_0073ae94 *field_0;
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
        field_0->FUN_005efa20();
}

// The guards of the functions' own static strings, and arrays
extern "C" BYTE DAT_00780cf4, DAT_00780c5c, DAT_00780c70, DAT_00780d2c;

static __forceinline const Type_00550230 *values_of(int id)
{
    return DAT_00767ac0.values(id);
}

// Nine meshes, held while a picture is given them
static __forceinline void drop_meshes(Class_0073ae94 **end)
{
    for (int i = 9; i; i--)
        if (*--end)
            (*end)->FUN_005efa20();
}

// --- the texts let go of at exit ---------------------------------------------------
//
// The strings of functions that aren't ours yet; the others are beside theirs
STATIC_TEXT(DAT_00780d94, FUN_004fdc50)
STATIC_TEXT(DAT_00780d9c, FUN_004fdc80)
STATIC_TEXT(DAT_00780da0, FUN_004fdcb0)
STATIC_TEXT(DAT_00780da4, FUN_004fdce0)
STATIC_TEXT(DAT_00780da8, FUN_004fdd10)
STATIC_TEXT(DAT_00780dac, FUN_004fdd40)
STATIC_TEXT(DAT_00780db0, FUN_004fdd70)
STATIC_TEXT(DAT_00780db4, FUN_004fdda0)
STATIC_TEXT(DAT_00780db8, FUN_004fddd0)
STATIC_TEXT(DAT_00780dc0, FUN_004fde00)
STATIC_TEXT(DAT_00780dc4, FUN_004fde30)
STATIC_TEXT(DAT_00780dc8, FUN_004fde60)
STATIC_TEXT(DAT_00780dcc, FUN_004fde90)
STATIC_TEXT(DAT_00780dd0, FUN_004fdec0)
STATIC_TEXT(DAT_00780dd4, FUN_004fdef0)
STATIC_TEXT(DAT_00780dd8, FUN_004fdf20)
STATIC_TEXT(DAT_00780ddc, FUN_004fdf50)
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

Type_004b9770 *Type_004b9770::FUN_00503460(const Type_004b9770 *other)
{
    *this = *other;
    return this;
}

void Class_00734658::FUN_00507b20(const Type_004b9770 *design)
{
    Class_0073ae94 *meshes[9];
    memset(meshes, 0, sizeof meshes);
    Class_00732cc0 record;
    const Type_004e4970 *look = FUN_004e47c0(record.FUN_004b9210(design), meshes, 0);
    record.FUN_004b9460();
    if (DAT_0078143c) {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        field_2b4->FUN_0062ec80(meshes, part->field_8->field_38, DAT_0074655c, DAT_00746554, DAT_00746558,
                                DAT_00781440, DAT_00746560);
    } else if (look) {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        field_2b4->FUN_0062ec80(meshes, part->field_8->field_38, look->field_0[2], look->field_0[0],
                                look->field_0[1], look->field_0[3], look->field_0[4]);
    } else {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        field_2b4->FUN_0062ec80(meshes, part->field_8->field_38, 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    drop_meshes(&meshes[9]);
}

// 256 over one of its values, which by the three bits its kind of weapon has
int Class_00734658::FUN_00509be0(const Type_00550230 *values)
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

void Class_00734658::FUN_00509770(Class_00732cc0 *record, int *cost, int *time, int *a, int *b,
                                  int *c, int *d)
{
    Class_00735134::FUN_0052b1d0(record);
    *cost = record->field_14;
    *time = record->field_10;
    if (record->field_8 != -1) {
        const Type_00550230 *values = values_of(record->field_8);
        *a = values[0x38 / 4].word;
        if (values[0x64 / 4].word != -1) {
            if (record->field_18 != -1)
                *b = values_of((values[0x64 / 4].word & 0xffff0000) + record->field_18)[1].word;
            else
                *b = 0;
        } else
            *b = -1;
        *c = values[0x40 / 4].word;
        if ((values[0].word & 0xc00101) == 0xc00101)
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

int Class_00734658::FUN_0050a340(int kind)
{
    if (kind == -2) {
        if (field_1b0.field_0 != -1)
            return place_of(field_220, field_1b0.field_0);
    } else if (kind == -1) {
        if (field_1b0.field_4 != -1) {
            int shield = (values_of(field_1b0.field_0)[0x64 / 4].word & 0xffff0000)
                + field_1b0.field_4;
            return place_of(field_220, shield);
        }
    } else if (kind >= 0 && kind <= 3) {
        if (field_1b0.field_18[kind].field_8 != -1)
            return place_of(field_220, field_1b0.field_18[kind].field_8);
    } else {
        if (field_1b0.field_18[kind - 4].field_10 != -1)
            return place_of(field_220, field_1b0.field_18[kind - 4].field_10);
    }
    return -1;
}

// The design shown: its picture, what it costs, how long it takes, and what
// its equipment adds up to
void Class_00734658::FUN_00502d30(int picture)
{
    if (picture) {
        if (field_1b0.field_0 != -1)
            FUN_00507b20(&field_1b0);
        else {
            Class_0073ae94 *meshes[9];
            memset(meshes, 0, sizeof meshes);
            Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
            field_2b4->FUN_0062ec80(meshes, part->field_8->field_38, DAT_0074655c, DAT_00746554, DAT_00746558,
                                    DAT_00781440, DAT_00746560);
            drop_meshes(&meshes[9]);
        }
    }
    Class_00732cc0 record;
    record.FUN_004b9210(&field_1b0);
    int cost, time;
    int a, b, c, d;
    FUN_00509770(&record, &cost, &time, &a, &b, &c, &d);
    int e, f, g, h, k;
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    part->field_8->field_58->FUN_0052b390(&record, &e, &f, &g, &h, &k);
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

// A design from nothing
__forceinline void Class_00734658::start_design()
{
    FUN_005066c0();
    field_9c = 0;
    field_a0 = -1;
    Type_004b9770 empty;
    field_a4 = *empty.FUN_004b9770();
    empty.field_68.release();
    START_STATIC(DAT_00780d28, DAT_00780d2c, 1, FUN_00503fe0)
    look_up(DAT_00780d28, "translateConstructorRadioChassis");
    FUN_00501470(0, &DAT_00780d28, -2);
    choose_kind(-2);
    field_94 = 2;
}

void Class_00734658::FUN_00503e30()
{
    start_design();
}

// --- a part chosen, and taken out ---------------------------------------------------

void Class_00734658::FUN_00501800(int part)
{
    field_198 = part;
    Class_0072b6a0 *kinds = &field_19c;
    int kind = kinds->field_4[field_18c];
    int id = field_220.field_4[part];
    int places = 0;
    int dropped = 0;
    if (kind == -2) {
        places = 1;
        Class_00732cc0 record;
        record.FUN_004b9140();
        record.field_8 = id;
        Type_004b9770 design;
        field_1b0 = *design.FUN_004b97c0(&record);
        design.field_68.release();
        record.FUN_004b9460();
    } else if (kind == -1)
        field_1b0.field_4 = id & 0xffff;
    else if (kind >= 0 && kind <= 3) {
        field_1b0.field_18[kind].field_8 = id;
        field_1b0.field_18[kind].field_0 |= 4;
        const Type_00550230 *values = values_of(id);
        field_1b0.field_18[kind].field_c = values[0x40 / 4].word;
        if (!values[0x40 / 4].word) {
            if (field_1b0.field_18[kind].field_0 & 2) {
                field_1b0.field_18[kind].field_0 &= ~0xa;
                field_1b0.field_18[kind].field_10 = -1;
                places = 1;
            }
        } else if (!(field_1b0.field_18[kind].field_0 & 2)) {
            field_1b0.field_18[kind].field_0 |= 2;
            places = 1;
        } else if (field_1b0.field_18[kind].field_0 & 8
                   && !FUN_0052c2c0(values[0x40 / 4].word,
                                    values_of(field_1b0.field_18[kind].field_10)[0x3c / 4].word)) {
            dropped = 1;
            field_1b0.field_18[kind].field_0 &= ~8;
            field_1b0.field_18[kind].field_10 = -1;
        }
    } else {
        int place = kind - 4;
        field_1b0.field_18[place].field_10 = id;
        field_1b0.field_18[place].field_0 |= 8;
    }
    FUN_00501c40(kind, places, dropped);
}

void Class_00734658::FUN_00501a60()
{
    if (field_198 == -1)
        return;
    int kind = field_19c.field_4[field_18c];
    int places = 0;
    if (kind == -2) {
        places = 1;
        Class_00732cc0 record;
        record.FUN_004b9140();
        Type_004b9770 design;
        field_1b0 = *design.FUN_004b97c0(&record);
        design.field_68.release();
        record.FUN_004b9460();
    } else if (kind == -1)
        field_1b0.field_4 = -1;
    else if (kind >= 0 && kind <= 3) {
        if (field_1b0.field_18[kind].field_4 & 0x80000000)
            return;
        field_1b0.field_18[kind].field_8 = -1;
        field_1b0.field_18[kind].field_0 &= ~4;
        field_1b0.field_18[kind].field_c = 0;
        if (field_1b0.field_18[kind].field_0 & 2) {
            places = 1;
            field_1b0.field_18[kind].field_0 &= ~0xa;
            field_1b0.field_18[kind].field_10 = -1;
        }
    } else {
        int place = kind - 4;
        field_1b0.field_18[place].field_10 = -1;
        field_1b0.field_18[place].field_0 &= ~8;
    }
    FUN_00501c40(kind, places, 0);
    if (field_198 != -1) {
        int button = FUN_00506630(field_198);
        if (button != -1)
            field_2f8.field_4[button]->FUN_0062d470(0);
        field_198 = -1;
    }
}

// --- the records ---------------------------------------------------------------------

// The page of a record's bits shown
void Class_00734658::FUN_005044a0(Class_00732cc0 *record)
{
    int index = 0;
    unsigned kind = Class_00735134::FUN_0052b570(record);
    Class_007346f0 *page;
    for (; (page = (Class_007346f0 *)field_2b0->page(index)) != 0; index++) {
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
void Class_00734658::FUN_004fee80()
{
    if (field_90 != 0 || field_94 != 3 || field_24c && field_248 || field_1b0.field_0 == -1)
        return;
    for (int i = 0; i < 4; i++)
        if (field_1b0.field_18[i].field_0 & 1 && !(field_1b0.field_18[i].field_0 & 4))
            return;
    Class_0073badc *name = (Class_0073badc *)FUN_0062a140(0x6029);
    if (name)
        name->FUN_0062b830(&field_1b0.field_68);
    int script = ((Class_0073b744 *)FUN_0062a140(0x602a))->field_6c->selection();
    if (script != -1)
        field_1b0.field_8 = field_16c.field_4[script];
    else
        field_1b0.field_8 = DAT_0073ded8;
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    Class_00732cc0 *record = part->field_8->field_58->FUN_0052d3a0(field_168);
    if (!record)
        return;
    if (!makes(record, field_1b0)) {
        field_248 = 1;
        FUN_00509090();
        field_24c = 1;
        FUN_00509090();
    }
}

// The design made a record: added, or the one that's the same but for its
// name changed
void Class_00734658::FUN_00504010()
{
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(0x6029);
    if (control)
        control->FUN_0062b830(&field_1b0.field_68);
    int script = ((Class_0073b744 *)FUN_0062a140(0x602a))->field_6c->FUN_00409090();
    if (script != -1)
        *(IdWords *)&field_1b0.field_8 = *(const IdWords *)&field_16c.field_4[script];
    else
        *(IdWords *)&field_1b0.field_8 = *(const IdWords *)&DAT_0073ded8;
    if (field_94 == 3 && field_168 != -1) {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        Class_00732cc0 *old = part->field_8->field_58->FUN_0052d3a0(field_168);
        if (old) {
            LSType_00715ff0 name;
            int same = FUN_0052b650(&name, old)->is(field_1b0.field_68.chars());
            name.release();
            if (same)
                Class_00735134::FUN_0052bf90(&field_1b0);
        }
    }
    Class_00732cc0 record;
    Class_00732cc0 *known = DAT_00767a68->FUN_0047e0a0()->field_8->FUN_0046dee0()->FUN_0052d280(
        &field_1b0);
    record.FUN_004b9210(&field_1b0);
    if (known) {
        record.field_4 = known->field_4;
        LSType_00715ff0 name;
        int same = FUN_0052b650(&name, &record)->is(record.field_4c.chars());
        name.release();
        if (!same) {
            DAT_00767a68->FUN_00491ef0(&record);
            field_9c = 1;
            field_a0 = known->field_4;
            Type_004b9770 empty;
            field_a4 = *empty.FUN_004b9770();
            empty.field_68.release();
            control = (Class_0073badc *)FUN_0062a140(0x6029);
            if (control)
                control->FUN_0062b8c0(&record.field_4c);
        }
    } else
        DAT_00767a68->FUN_00491e60(&record);
    FUN_005044a0(&record);
    record.FUN_004b9460();
    start_design();
}

// The record chosen changed to the design, which is new from then on
void Class_00734658::FUN_00504590()
{
    Class_0073badc *control = (Class_0073badc *)FUN_0062a140(0x6029);
    if (control)
        control->FUN_0062b830(&field_1b0.field_68);
    int script = ((Class_0073b744 *)FUN_0062a140(0x602a))->field_6c->FUN_00409090();
    if (script != -1)
        *(IdWords *)&field_1b0.field_8 = *(const IdWords *)&field_16c.field_4[script];
    else
        *(IdWords *)&field_1b0.field_8 = *(const IdWords *)&DAT_0073ded8;
    if (field_168 != -1) {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        Class_00732cc0 *old = part->field_8->field_58->FUN_0052d3a0(field_168);
        if (old) {
            LSType_00715ff0 name;
            int same = FUN_0052b650(&name, old)->is(field_1b0.field_68.chars());
            name.release();
            if (same)
                Class_00735134::FUN_0052bf90(&field_1b0);
        }
    }
    Class_00732cc0 record;
    record.FUN_004b9210(&field_1b0);
    record.field_4 = field_168;
    DAT_00767a68->FUN_00491ef0(&record);
    field_9c = 1;
    field_a0 = field_168;
    Type_004b9770 empty;
    field_a4 = *empty.FUN_004b9770();
    empty.field_68.release();
    record.FUN_004b9460();
}

void Class_00734658::FUN_004fe260()
{
    if (field_190 == -1)
        return;
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    Class_00732cc0 *record = part->field_8->field_58->FUN_0052d3a0(field_168);
    if (!record)
        return;
    DAT_00767a68->FUN_0048e350(record);
    Class_007346f0 *page;
    for (int i = 0; (page = (Class_007346f0 *)field_2b0->page(i)) != 0; i++)
        page->FUN_0050aed0();
    page = (Class_007346f0 *)field_2b0->page(field_194);
    page->press_item(field_190, 1);
    show_chosen_page();
    page = (Class_007346f0 *)field_2b0->page(field_194);
    int item = field_190;
    if (!page->shown(item)) {
        if (item < page->field_238) {
            page->start_from(item);
            page->FUN_004e6720();
        } else {
            page->start_from(item - page->field_228 + 1);
            page->FUN_004e6720();
        }
    }
    page->arrows();
}

// A record found in the pages, its page shown and it chosen
void Class_00734658::FUN_00503ba0(int id)
{
    Class_007346f0 *page;
    for (int i = 0; (page = (Class_007346f0 *)field_2b0->page(i)) != 0; i++) {
        int item = place_of(*(const Class_0072b6a0 *)&page->field_260, id);
        if (item == -1)
            continue;
        if (field_190 != -1) {
            if (field_90 == 0 && field_194 != -1
                && field_190 < ((Class_007346f0 *)field_2b0->page(field_194))->field_260.field_8) {
                ((Class_007346f0 *)field_2b0->page(field_194))->press_item(field_190, 0);
            }
            field_190 = -1;
            field_194 = -1;
        }
        field_190 = item;
        field_194 = i;
        show_chosen_page();
        page->press_item(field_190, 1);
        if (!page->shown(field_190)) {
            if (field_190 < page->field_238) {
                page->start_from(field_190);
                page->FUN_004e6720();
            } else
                page->FUN_004e8560(field_190 - page->field_228 + 1);
        }
        page->FUN_004e6720();
        FUN_00503800(id);
        return;
    }
}

// --- emptied -------------------------------------------------------------------------

void Class_00734658::FUN_005066c0()
{
    field_2e4.close_all();
    if (field_19c.field_8 > 0)
        field_19c.field_8 = 0;
    field_18c = -1;
    FUN_00507950();
    field_198 = -1;
    field_264 = 0;
    if (field_190 != -1) {
        if (field_90 == 0)
            ((Class_007346f0 *)field_2b0->page(field_194))->press_item(field_190, 0);
        else if (model_shown(field_190))
            field_348.field_4[field_190 - field_260]->FUN_0062d470(0);
        field_190 = -1;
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
    field_2b8->FUN_0062b3e0(0);
    field_2bc->FUN_0062b3e0(0);
    {
        LSType_00715ff0 text;
        text.init();
        show_state(0, text);
        drop_text(text);
    }
    {
        LSType_00715ff0 text;
        text.init();
        Class_0073badc *control = (Class_0073badc *)FUN_0062a140(0x6029);
        if (control)
            control->FUN_0062b8c0(&text);
        drop_text(text);
    }
    Class_0073b744 *list = (Class_0073b744 *)FUN_0062a140(0x602a);
    if (list) {
        list->field_6c->FUN_006350c0();
        list->field_68->FUN_0062b8a0(LSDAT_0077ae2c);
    }
    if (field_16c.field_8 > 0)
        field_16c.field_8 = 0;
    {
        Class_0073ae94 *meshes[9];
        FUN_00401000(meshes, sizeof *meshes, 9, &Type_00537590::FUN_005fff60);
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        field_2b4->FUN_0062ec80(meshes, part->field_8->field_38, DAT_0074655c, DAT_00746554, DAT_00746558,
                                DAT_00781440, DAT_00746560);
        FUN_00404870(meshes, sizeof *meshes, 9, &Type_005247f0::FUN_005247f0);
    }
    clear(DAT_00780e0c, DAT_00733cb0);
    if (DAT_00780df8.field_8 > 0) {
        Class_0073d150 **element = DAT_00780df8.field_4;
        for (int n = DAT_00780df8.field_8; n; n--, element++)
            FUN_00497010(element);
        DAT_00780df8.field_8 = 0;
    }
    {
        Class_00732cc0 record;
        field_114 = *record.FUN_004b9140();
        record.FUN_004b9460();
    }
    field_94 = 0;
    {
        Type_004b9770 empty;
        field_1b0.FUN_00503460(empty.FUN_004b9770());
        empty.field_68.release();
    }
    field_9c = 0;
    field_a0 = -1;
    {
        Type_004b9770 empty;
        field_a4.FUN_00503460(empty.FUN_004b9770());
        empty.field_68.release();
    }
}

// --- the picture's place, and an array ------------------------------------------------

// A picture's square in the middle of a room, and what's left and right of it
extern "C" void __stdcall FUN_004ff730(const RECT *room, RECT *left, RECT *middle, RECT *right)
{
    int size = room->bottom - 2 * -(int)(DAT_00a3d2e0 * -8.0f) - room->top;
    middle->left = room->left + (room->right - room->left) / 2 - size / 2;
    middle->right = middle->left + size;
    middle->top = room->top - (int)(DAT_00a3d2e0 * -8.0f);
    middle->bottom = room->bottom - (int)(DAT_00a3d2e0 * 8.0f);
    left->left = room->left - (int)(DAT_00a3d2e0 * -8.0f);
    left->right = middle->left - (int)(DAT_00a3d2e0 * 15.0f);
    left->top = middle->top;
    left->bottom = middle->bottom;
    right->left = middle->right - (int)(DAT_00a3d2e0 * -15.0f);
    right->right = room->right - (int)(DAT_00a3d2e0 * 8.0f);
    right->top = middle->top;
    right->bottom = middle->bottom;
}

extern "C" Class_0072bca8 DAT_00780d10;     // let go of when the game ends

extern "C" void FUN_00504f80()
{
    set_vftable(&DAT_00780d10, &Class_0072bcb8::vftable);
    if (DAT_00780d10.field_4) {
        Reference *gone = (Reference *)DAT_00780d10.field_4;
        int count = DAT_00780d10.field_8;
        if (count)
            for (; count; count--, gone++)
                gone->destroy();
        FUN_0071e2bc(DAT_00780d10.field_4);
        DAT_00780d10.field_4 = 0;
    }
    set_vftable(&DAT_00780d10, &Class_0072b394::vftable);
}

// --- the scripts ---------------------------------------------------------------------

extern "C" LSClass_0074facc DAT_00780ce0;     // their names

extern "C" void FUN_005065e0()
{
    DAT_00780ce0.destruct();
}

static __forceinline void empty_names()
{
    if (DAT_00780ce0.field_8 > 0) {
        FUN_006ffd10(DAT_00780ce0.field_4, DAT_00780ce0.field_8);
        DAT_00780ce0.field_8 = 0;
    }
}

void Class_00734658::FUN_00506420(GUID script)
{
    if (!(DAT_00780cf4 & 1)) {
        DAT_00780cf4 |= 1;
        DAT_00780ce0.field_4 = 0;
        DAT_00780ce0.field_8 = DAT_00780ce0.field_c = DAT_00780ce0.field_10 = 0;
        set_vftable(&DAT_00780ce0, &LSClass_0074facc::vftable);
        atexit(FUN_005065e0);
    }
    empty_names();
    Class_0073b744 *list = (Class_0073b744 *)FUN_0062a140(0x602a);
    if (list) {
        list->field_6c->FUN_006350c0();
        list->field_68->FUN_0062b8a0(LSDAT_0077ae2c);
    }
    Class_007309d0 *scripts = &field_16c;
    if (scripts->field_8 > 0)
        scripts->field_8 = 0;
    FUN_00475ff0(field_180, field_184, field_188, scripts, &DAT_00780ce0);
    DAT_00767a68->FUN_00494000(scripts, &DAT_00780ce0);
    Class_0073b744 *shown = (Class_0073b744 *)FUN_0062a140(0x602a);
    int count = DAT_00780ce0.field_8;
    for (int n = 0; n < count; n++) {
        Class_0073c3d4 *lines = shown->field_6c;
        lines->FUN_006326d0(lines->field_78.field_8, DAT_00780ce0.field_4[n].chars(), 0);
    }
    if (count > 0) {
        if (script == DAT_0073ded8)
            shown->FUN_006391b0(0);
        else {
            int i;
            for (i = 0; i < count; i++)
                if (field_16c.field_4[i] == script)
                    break;
            if (i < count)
                shown->FUN_006391b0(i);
            else
                shown->FUN_006391b0(-1);
        }
    }
    empty_names();
}

STATIC_TEXT(DAT_00780c58, FUN_00509330)
STATIC_TEXT(DAT_00780c54, FUN_00509300)
STATIC_TEXT(DAT_00780c50, FUN_005092d0)
STATIC_TEXT(DAT_00780c4c, FUN_005092a0)

void Class_00734658::FUN_00509090()
{
    field_2b8->FUN_0062b3e0(0);
    field_2bc->FUN_0062b3e0(0);
    if (field_248 && field_24c) {
        field_2b8->FUN_0062b3e0(5);
        START_STATIC(DAT_00780c58, DAT_00780c5c, 1, FUN_00509330)
        look_up(DAT_00780c58, "translateConstructorAddToList");
        field_2b8->FUN_0062b8c0(&DAT_00780c58);
        field_2bc->FUN_0062b3e0(5);
        START_STATIC(DAT_00780c54, DAT_00780c5c, 2, FUN_00509300)
        look_up(DAT_00780c54, "translateConstructorUpdate");
        field_2bc->FUN_0062b8c0(&DAT_00780c54);
    } else if (field_248) {
        field_2bc->FUN_0062b3e0(5);
        START_STATIC(DAT_00780c50, DAT_00780c5c, 4, FUN_005092d0)
        look_up(DAT_00780c50, "translateConstructorAddToList");
        field_2bc->FUN_0062b8c0(&DAT_00780c50);
    } else if (field_24c) {
        field_2bc->FUN_0062b3e0(5);
        START_STATIC(DAT_00780c4c, DAT_00780c5c, 8, FUN_005092a0)
        look_up(DAT_00780c4c, "translateConstructorUpdate");
        field_2bc->FUN_0062b8c0(&DAT_00780c4c);
    }
}

// --- the time ------------------------------------------------------------------------

STATIC_TEXT(DAT_00780c6c, FUN_00509060)
STATIC_TEXT(DAT_00780c68, FUN_00509030)
STATIC_TEXT(DAT_00780c64, FUN_00509000)
STATIC_TEXT(DAT_00780c60, FUN_00508fd0)

void Class_00734658::FUN_00508d70(int shown, int time)
{
    if (!shown) {
        field_2cc->FUN_0062b3e0(0);
        return;
    }
    field_2cc->FUN_0062b3e0(5);
    START_STATIC(DAT_00780c6c, DAT_00780c70, 1, FUN_00509060)
    DAT_00780c6c.assign(LSDAT_0077ae2c);
    if (time != -1) {
        int seconds = time / DAT_00740f20;
        if (seconds < 60) {
            START_STATIC(DAT_00780c68, DAT_00780c70, 2, FUN_00509030)
            look_up(DAT_00780c68, "translateConstructorTimeSec");
            LS_00408f00(&DAT_00780c6c, DAT_00780c68.field_0->field_c, seconds);
        } else if (seconds % 60) {
            START_STATIC(DAT_00780c64, DAT_00780c70, 4, FUN_00509000)
            look_up(DAT_00780c64, "translateConstructorTimeMinSec");
            LS_00408f00(&DAT_00780c6c, DAT_00780c64.field_0->field_c, seconds / 60,
                         seconds % 60);
        } else {
            START_STATIC(DAT_00780c60, DAT_00780c70, 8, FUN_00508fd0)
            look_up(DAT_00780c60, "translateConstructorTimeMin");
            LS_00408f00(&DAT_00780c6c, DAT_00780c60.field_0->field_c, seconds / 60);
        }
    }
    field_2cc->FUN_0062b8c0(&DAT_00780c6c);
}

// --- its pages ---------------------------------------------------------------------

Class_007346f0 *Class_007346f0::FUN_0050a750(unsigned flags)
{
    set_vftable(this, &vftable);
    field_260.destroy();
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
