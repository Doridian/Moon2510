// The panels' pages (docs/HOOK.md, "The panels' pages"; src/pages.h)
#include <windows.h>
#include <stdlib.h>
#include "lists.h"
#include "pages.h"
#include "building.h"
#include "effects.h"
#include "game.h"
#include "params.h"
#include "part.h"
#include "player.h"
#include "research.h"
#include "unit.h"
#include "weapon.h"
#include "port.h"

// The null object this file's slots are set to: 0, in .rdata
static Class_0073d150 *const DAT_00733cb0 = 0;
// The object the first page shows, held
extern "C" Class_0073d150 *DAT_00781414;
// Which panels are shown: bit 4 the game's pages, 5 the labs' and factories'
extern "C" unsigned DAT_00752078;
extern "C" int DAT_00745420;            // the game's state (src/natives_player.cpp)
extern "C" float DAT_00a3d2e0;          // the interface's scale
class Type_004589d0;
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's type, or 0

// A tip, or a mesh, let go of and its slot set to nothing
#define NO_TIP ((Class_0073c668 *)0)
static __forceinline void set_mesh(Class_0073ae94 *&slot, Class_0073ae94 *mesh)
{
    if (slot)
        slot->FUN_005efa20();
    slot = mesh;
}
static __forceinline void clear_mesh(Class_0073ae94 *&slot)
{
    Class_0073ae94 *none = 0;
    set_mesh(slot, none);
}

// MFC's DestructElements for tips, and for meshes
static __forceinline void destruct_tips(Class_0073c668 **tips, int count)
{
    for (; count; count--, tips++)
        if (*tips)
            (*tips)->give_up();
}

// Every tip let go of; closed first
static __forceinline void empty_tips(Tips &tips)
{
    if (tips.field_8 > 0) {
        destruct_tips(tips.field_4, tips.field_8);
        tips.field_8 = 0;
    }
}
static __forceinline void close_tips(Tips &tips)
{
    int count = tips.field_8;
    for (int i = 0; i < count; i++) {
        if (tips.field_4[i] && tips.field_4[i]->FUN_00546c50_s3())
            tips.field_4[i]->FUN_0063aa60();
        set_window(tips.field_4[i], NO_TIP);
    }
    empty_tips(tips);
}

// The same where the game calls the release
static __forceinline void set_window_called(Class_0073c668 *&slot, Class_0073c668 *window)
{
    if (slot)
        slot->FUN_00462c20();
    slot = window;
}
static __forceinline void destruct_tips_called(Class_0073c668 **tips, int count)
{
    for (; count; count--, tips++)
        ((Type_006cde90 *)tips)->FUN_006cdeb0(0);
}
static __forceinline void empty_tips_called(Tips &tips)
{
    if (tips.field_8 > 0) {
        destruct_tips_called(tips.field_4, tips.field_8);
        tips.field_8 = 0;
    }
}
// The array's destructor
static __forceinline void destroy_tips(Tips &tips)
{
    set_vftable(&tips, &Class_00733d90::vftable);
    if (tips.field_4) {
        destruct_tips_called(tips.field_4, tips.field_8);
        FUN_0071e2bc(tips.field_4);
        tips.field_4 = 0;
    }
    set_vftable(&tips, &Class_0072b394::vftable);
}

static __forceinline void set_vehicle2(Class_0073d150 *&slot, Class_0073d150 *vehicle)
{
    Class_0073d150 *old = slot;
    slot = vehicle;
    if (vehicle)
        vehicle->field_8++;
    if (old)
        old->give_up();
}
// An object held by a function, set to one after another
template <class T>
struct Reference {
    __forceinline Reference() : field_0(0) {}
    __forceinline ~Reference()
    {
        if (field_0)
            field_0->give_up();
    }
    __forceinline void operator=(T *const &object)
    {
        T *old = field_0;
        field_0 = object;
        if (field_0)
            field_0->field_8++;
        if (old)
            old->give_up();
    }

    T *field_0;
};

// --- the pages' texts -------------------------------------------------------

// A string let go of, its count read again after it's written
static __forceinline void drop_text(LSType_00715ff0 &text)
{
    LSType_00715ff0::Buffer *buffer = text.field_0;
    if (buffer) {
        buffer->field_0--;
        if (!*(volatile unsigned *)&buffer->field_0)
            FUN_0071e2bc(buffer);
    }
}

// A string shared with another
static __forceinline void share_text(LSType_00715ff0 &to, const LSType_00715ff0 &from)
{
    drop_text(to);
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

// And with a new empty one
static __forceinline void empty_text(LSType_00715ff0 &text)
{
    LSType_00715ff0 empty;
    empty.init();
    share_text(text, empty);
    empty.release();
}

// An entry's name in the language table, by its id, or an empty text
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

// --- the options ------------------------------------------------------------

extern "C" void __stdcall FUN_004d3330(int value)
{
    DAT_007465b4 = value;
}

extern "C" void __stdcall FUN_004d3340(int value)
{
    DAT_007466b4 = value;
}

extern "C" void __stdcall FUN_004d3350(int value)
{
    DAT_007466b8 = value;
}

// --- the page of what's selected --------------------------------------------

Class_00733ce4 *Class_00733ce4::FUN_004d3550(unsigned flags)
{
    FUN_004d3580();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00733ce4::FUN_004d95a0(int a, int most, int b, int most_b)
{
    if (field_c4 && most > 0)
        field_c4->FUN_00630d40(a * 100 / most);
    if (field_c8 && most > 0)
        field_c8->FUN_00630d40(a * 100 / most);
    // The first bar alone, or its other one beside the second
    if (field_cc) {
        if (most_b > 0) {
            if (!field_cc->visible()) {
                field_cc->FUN_0062b3e0(5);
                if (field_c4)
                    field_c4->FUN_0062b3e0(0);
                if (field_c8)
                    field_c8->FUN_0062b3e0(5);
            }
            field_cc->FUN_00630d40(b * 100 / most_b);
        } else if (field_cc->visible()) {
            field_cc->FUN_0062b3e0(0);
            if (field_c4)
                field_c4->FUN_0062b3e0(5);
            if (field_c8)
                field_c8->FUN_0062b3e0(0);
        }
    }
}

// How the pictures are looked at when DAT_0078143c is set, and how they turn
extern "C" float DAT_0074655c;
extern "C" float DAT_00746554;
extern "C" float DAT_00746558;
extern "C" float DAT_00781440;
extern "C" float DAT_00746560;
extern "C" float DAT_00746564;
extern "C" float DAT_00781444;
extern "C" float DAT_00781448;

// A kind 0x1a's picture is what's in it
void Class_00733ce4::FUN_004d9ad0(Class_0073d150 *object)
{
    Class_0072c744 *shown = (Class_0072c744 *)object;
    Class_0073ae94 *meshes[9];
    memset(meshes, 0, sizeof meshes);
    const Type_004e4970 *look = 0;
    if (DAT_00746570) {
        if ((shown->FUN_00404110() & 0x20101) == 0x20101)
            look = FUN_004e4970(shown, meshes, 1);
        else if ((shown->FUN_00404110() & 0x10101) == 0x10101 && shown->field_fc == 0x1a) {
            if (shown->field_238 && shown->field_238->field_c != -1)
                look = FUN_004e4bd0(shown->field_238->field_c, meshes, 1);
            else
                look = FUN_004e4970(shown, meshes, 1);
        } else
            look = FUN_004e4970(shown, meshes, 1);
    }
    if (DAT_0078143c)
        field_94->FUN_0062ec80(meshes, shown->FUN_0049bd90_s81(), DAT_0074655c, DAT_00746554,
                               DAT_00746558, DAT_00781440, DAT_00746560);
    else if (look)
        field_94->FUN_0062ec80(meshes, shown->FUN_0049bd90_s81(), look->field_0[2],
                               look->field_0[0], look->field_0[1], look->field_0[3],
                               look->field_0[4]);
    else
        field_94->FUN_0062ec80(meshes, shown->FUN_0049bd90_s81(), 2.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    if (DAT_0078143c)
        field_94->FUN_0062ed00(DAT_00746564, DAT_00781444, DAT_00781448);
    else
        field_94->FUN_0062ed00((shown->FUN_00404110() & 0x20101) == 0x20101 ? DAT_00733cb8
                                                                           : DAT_00733cb4,
                               0.0f, 0.0f);
    Class_0073ae94 **mesh = &meshes[9];
    for (int i = 9; i; i--)
        if (*--mesh)
            (*mesh)->FUN_005efa20();
}

void Class_00733ce4::FUN_004da730(Class_00730aec *object, BYTE what)
{
    if (object && DAT_00781414 == object && (what == 1 || what == 2) &&
        (field_1d8 == 1 || field_1d8 == 3 || field_1d8 == 4)) {
        FUN_004d9ad0(DAT_00781414);
        FUN_004d7990(DAT_00781414);
    }
}

void Class_00733ce4::FUN_004e2a90()
{
    field_1d8 = 0;
    clear(DAT_00781414, DAT_00733cb0);
}

void Class_00733ce4::FUN_004e2ae0(int set)
{
    if (DAT_00746574) {
        field_114->FUN_0062d470(set);
        if (set)
            field_118->FUN_0062d470(0);
    }
}

void Class_00733ce4::FUN_004e2b20(int set)
{
    if (DAT_00746574) {
        field_118->FUN_0062d470(set);
        if (set)
            field_114->FUN_0062d470(0);
    }
}

void Class_00733ce4::FUN_004e3240(int leaving, int entering)
{
    if (leaving) {
        if (!entering) {
            turn_tips(0);
            turn_picture_tip(0);
            turn_bars_tips(0);
        }
    } else if (entering) {
        turn_tips(1);
        turn_picture_tip(1);
        turn_bars_tips(1);
    }
}

void Class_00733ce4::FUN_004e3320(int on)
{
    turn_tips(on);
}

void Class_00733ce4::FUN_004e3360(int command)
{
    if (field_1f0 && command < field_1f0->field_8) {
        Type_0047ae00 *given = &field_1f0->field_4[command];
        if (FUN_00458a60(given->field_0))
            DAT_00767a68->FUN_0048c900(given, command);
    }
}

void Class_00733ce4::FUN_004e33b0()
{
    int count = field_134.field_8;
    for (int i = 0; i < count; i++)
        field_134.field_4[i]->FUN_0062b190();
    field_134.clear();
    close_tips(field_14c);
    field_160.clear();
    field_174.empty();
    field_188.clear();
}

void Class_00733ce4::FUN_004e3500(int on)
{
    turn_picture_tip(on);
}

void Class_00733ce4::FUN_004e3910(int on)
{
    turn_bars_tips(on);
}

void Class_00733ce4::FUN_004e3c90()
{
    if (field_1f8) {
        if (field_19c) {
            field_1f8 -= field_200;
            if (field_1f8 < 0)
                field_1f8 = 0;
        } else
            field_1f8--;
        FUN_004d9e10(field_1f8);
    }
    enable_arrows();
}

void Class_00733ce4::FUN_004e3d80()
{
    if (field_1fc < field_1f4 - 1) {
        if (field_19c)
            field_1f8 += field_200;
        else
            field_1f8++;
        FUN_004d9e10(field_1f8);
    }
    enable_arrows();
}

void Class_00733ce4::FUN_004e3e70(int on)
{
    enable_back(on);
}

void Class_00733ce4::FUN_004e3eb0(int on)
{
    enable_forward(on);
}

void Class_00733ce4::FUN_004e3ef0()
{
    enable_arrows();
}

// --- the items' meshes ------------------------------------------------------

// An entry's values, by its id
static __forceinline Type_00550230 *values_of(int id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].entry((WORD)id)->field_18;
}
// How a picture is looked at: an entry of one of two groups, by its number
#define look_of(number, page)                                                 \
    ((const Type_004e4970 *)values_of(page ? (DAT_00746568 & 0xffff0000) + (number)    \
                                           : (DAT_0074656c & 0xffff0000) + (number)))

// A mesh a slot shares with an object
static __forceinline void share_mesh(Class_0073ae94 *&slot, Class_0073ae94 *mesh)
{
    Class_0073ae94 *old = slot;
    slot = mesh;
    if (mesh)
        mesh->field_4++;
    if (old)
        old->FUN_005efa20();
}

// An object's meshes: its own, and for each of its four places the mesh of
// what's in it and of what that holds
extern "C" const Type_004e4970 *__stdcall FUN_004e4970(Class_00730aec *object,
                                                        Class_0073ae94 **meshes, int page)
{
    const Type_004e4970 *look = look_of(object->field_10[3], page);
    share_mesh(meshes[0], object->field_14);
    if ((object->FUN_00404110() & 0x101) == 0x101) {
        for (int i = 0; i < 4; i++) {
            Class_00730aec *part = (Class_00730aec *)object->FUN_005463a0(i);
            if (part) {
                if ((part->FUN_00404110() & 0x1002) == 0x1002) {
                    Class_0073832c *mount = (Class_0073832c *)part;
                    int first = mount->FUN_00550f10();
                    int second = mount->FUN_00550f50();
                    if (first != -1)
                        set_mesh(meshes[1 + i], FUN_005ef7a0(values_of(first)[1].text));
                    else
                        clear_mesh(meshes[1 + i]);
                    if (second != -1)
                        set_mesh(meshes[5 + i], FUN_005ef7a0(values_of(second)[1].text));
                    else
                        clear_mesh(meshes[5 + i]);
                } else {
                    share_mesh(meshes[1 + i], part->field_14);
                    if (part->FUN_005463a0(0))
                        share_mesh(meshes[5 + i],
                                   ((Class_00730aec *)part->FUN_005463a0(0))->field_14);
                    else
                        clear_mesh(meshes[5 + i]);
                }
            } else {
                clear_mesh(meshes[1 + i]);
                clear_mesh(meshes[5 + i]);
            }
        }
    } else
        for (int i = 1; i < 9; i++)
            clear_mesh(meshes[i]);
    return look;
}

// A production record's meshes: what it makes, and the equipment
extern "C" const Type_004e4970 *__stdcall FUN_004e47c0(const Class_00732cc0 *record,
                                                        Class_0073ae94 **meshes, int page)
{
    if (record->field_8 != -1) {
        Type_00550230 *values = values_of(record->field_8);
        const Type_004e4970 *look = look_of(values[3].word, page);
        Class_0073ae94 *mesh = FUN_005ef7a0(values[1].text);
        if (!mesh)
            return look;
        set_mesh(meshes[0], mesh);
        for (int i = 0; i < 4; i++) {
            if (record->field_2c[i].field_0 != -1) {
                mesh = FUN_005ef7a0(values_of(record->field_2c[i].field_0)[1].text);
                if (!mesh)
                    return look;
                set_mesh(meshes[1 + i], mesh);
            } else
                clear_mesh(meshes[1 + i]);
            if (record->field_2c[i].field_4 != -1) {
                mesh = FUN_005ef7a0(values_of(record->field_2c[i].field_4)[1].text);
                if (!mesh)
                    return look;
                set_mesh(meshes[5 + i], mesh);
            } else
                clear_mesh(meshes[5 + i]);
        }
        return look;
    }
    for (int i = 0; i < 9; i++)         // the first's only, nine times: the game's bug
        clear_mesh(*meshes);
    return 0;
}

// What the player builds now in an entry's place, or the entry itself
static __forceinline int newest(int id)
{
    int now = DAT_00767a68->FUN_0047e0a0()->field_8->field_58->FUN_0052c0d0(id);
    return now != -1 ? now : id;
}

// An entry's: a building's four more by its values 35, 37, 39 and 41
extern "C" const Type_004e4970 *__stdcall FUN_004e4bd0(int id, Class_0073ae94 **meshes, int page)
{
    Class_0073ae94 *part;
    Type_00550230 *values = values_of(id);
    const Type_004e4970 *look = look_of(values[3].word, page);
    Class_0073ae94 *mesh = FUN_005ef7a0(values[1].text);
    if (!mesh)
        return look;
    set_mesh(meshes[0], mesh);
    if ((values[0].word & 0x10101) == 0x10101) {
        if (values[35].word != -1) {
            part = FUN_005ef7a0(values_of(newest(values[35].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[1], part);
        } else
            clear_mesh(meshes[1]);
        if (values[37].word != -1) {
            part = FUN_005ef7a0(values_of(newest(values[37].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[2], part);
        } else
            clear_mesh(meshes[2]);
        if (values[39].word != -1) {
            part = FUN_005ef7a0(values_of(newest(values[39].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[3], part);
        } else
            clear_mesh(meshes[3]);
        if (values[41].word != -1) {
            part = FUN_005ef7a0(values_of(newest(values[41].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[4], part);
        } else
            clear_mesh(meshes[4]);
        for (int i = 5; i < 9; i++)
            clear_mesh(meshes[i]);
    } else {
        for (int i = 1; i < 9; i++)
            clear_mesh(meshes[i]);
    }
    return look;
}

// An entry's whose mesh is its value 3, or none
extern "C" const Type_004e4970 *__stdcall FUN_004e4e50(int id, Class_0073ae94 **meshes, int page)
{
    Type_00550230 *values = values_of(id);
    const Type_004e4970 *look = look_of(values[4].word, page);
    if (values[3].text) {
        Class_0073ae94 *mesh = FUN_005ef7a0(values[3].text);
        if (!mesh)
            return look;
        set_mesh(meshes[0], mesh);
    } else
        clear_mesh(meshes[0]);
    for (int i = 1; i < 9; i++)
        clear_mesh(meshes[i]);
    return look;
}

// A picture's by its number
extern "C" const Type_004e4970 *__stdcall FUN_004e4f30(int number, Class_0073ae94 **meshes,
                                                        int page)
{
    Type_00550230 *values = DAT_00767ac0.FUN_004ba750(number);
    const Type_004e4970 *look = look_of(values[1].word, page);
    Class_0073ae94 *mesh = FUN_005ef7a0(values[0].text);
    if (!mesh)
        return look;
    set_mesh(meshes[0], mesh);
    for (int i = 1; i < 9; i++)
        clear_mesh(meshes[i]);
    return look;
}

static __forceinline int length_of(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// An object's
extern "C" const Type_004e4970 *__stdcall FUN_004e4970(Class_00730aec *object,
                                                        Class_0073ae94 **meshes, int page);

// How fast the pages' meshes turn

// The keyboard, by key (DirectInput's codes): bit 7 while it's down
extern "C" BYTE DAT_00a3d43d;           // control,
extern "C" BYTE DAT_00a3d4bd;           // the right one
extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" BYTE DAT_00a3d458;           // and alt
extern "C" BYTE DAT_00a3d4d8;

static __forceinline int control_down()
{
    return DAT_00a3d43d & 0x80 || DAT_00a3d4bd & 0x80;
}

static __forceinline int alt_down()
{
    return DAT_00a3d458 & 0x80 || DAT_00a3d4d8 & 0x80;
}

// A page's own arrays of words, as they are made and destroyed
static __forceinline void construct_words(PageArray<int, Class_0072b6a0> &words)
{
    words.field_4 = 0;
    words.field_8 = words.field_c = words.field_10 = 0;
    set_vftable(&words, &Class_0072b6a0::vftable);
}
static __forceinline void destroy_words(PageArray<int, Class_0072b6a0> &words)
{
    set_vftable(&words, &Class_0072b6b0::vftable);
    if (words.field_4) {
        words.destruct(words.field_4, words.field_8);
        FUN_0071e2bc(words.field_4);
        words.field_4 = 0;
    }
    set_vftable(&words, &Class_0072b394::vftable);
}
// Objects let go of, the array's room kept
static __forceinline void destruct_objects(Class_0073d150 **objects, int count)
{
    for (; count; count--, objects++)
        if (*objects)
            (*objects)->give_up();
}
static __forceinline void empty_objects_called(Class_0072bcd4 &objects)
{
    if (objects.field_8 > 0) {
        Type_00404820 *gone = (Type_00404820 *)objects.field_4;
        for (int count = objects.field_8; count; count--, gone++)
            gone->FUN_00404820(0);
        objects.field_8 = 0;
    }
}
static __forceinline void empty_objects(Class_0072bcd4 &objects)
{
    if (objects.field_8 > 0) {
        destruct_objects(objects.field_4, objects.field_8);
        objects.field_8 = 0;
    }
}

// How many of a building the player has ordered in the level: the vehicles'
// orders (Class_00730a68) hold them too
static __forceinline int ordered(int id)
{
    int count = 0;
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    Class_00730a68 *orders = &part->field_8->field_d8;
    for (int i = 0; i < orders->field_8; i++)
        if (orders->field_4[i].field_4 && orders->field_4[i].field_4->field_1c == id
            && orders->field_4[i].field_8 == part)
            count++;
    return count;
}

// --- the pages of items -----------------------------------------------------

Class_00733da8 *Class_00733da8::FUN_004e4fe0()
{
    FUN_0063a450();
    field_a8.left = 0;
    field_a8.top = 0;
    field_a8.right = 0;
    field_a8.bottom = 0;
    field_c0.construct();
    field_d4.construct();
    field_e8.construct();
    field_fc.construct();
    field_110.construct();
    field_124.construct();
    field_138.construct();
    field_158.construct();
    field_16c.construct();
    field_180.construct();
    field_194.construct();
    field_1a8.construct();
    field_1bc.construct();
    field_1d0.construct();
    field_1e4.construct();
    field_1f8.construct();
    field_20c.construct();
    set_vftable(this, &vftable);
    field_14c = -1;
    field_220 = 0;
    field_224 = -1;
    field_98 = 0;
    field_9c = 0;
    field_244 = DAT_0078144c;
    field_248 = DAT_00781450;
    field_250 = 0;
    field_24c = 0;
    return this;
}

void Class_00733da8::FUN_004e52a0()
{
    set_vftable(this, &vftable);
    Tips *tips = &field_1e4;
    int count = tips->field_8;
    for (int i = 0; i < count; i++) {
        if (field_1e4.field_4[i] && field_1e4.field_4[i]->FUN_00546c50_s3())
            field_1e4.field_4[i]->FUN_0063aa60();
        set_window_called(field_1e4.field_4[i], NO_TIP);
    }
    empty_tips_called(field_1e4);
    field_20c.destroy();
    field_1f8.destroy();
    destroy_tips(field_1e4);
    field_1d0.destroy();
    field_1bc.destroy();
    field_1a8.destroy();
    field_194.destroy();
    field_180.destroy();
    field_16c.FUN_00524cf0();
    field_158.FUN_00524c30();
    field_138.FUN_00438a50();
    field_124.FUN_00438a50();
    field_110.FUN_00438a50();
    field_fc.LS_005265f0();
    field_e8.LS_005265f0();
    field_d4.LS_005265f0();
    field_c0.LS_005265f0();
    FUN_00626e70();
}

Class_00733da8 *Class_00733da8::FUN_004e5270(unsigned flags)
{
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00733da8::FUN_004e6000(int x, int y, unsigned keys)
{
    if (keys & MK_RBUTTON) {
        if (!field_24c) {
            field_24c = 1;
            field_254 = x;
            field_258 = y;
        } else if (!field_250) {
            int down = size_of(field_258 - y);
            int across = size_of(field_254 - x);
            if (length_of(across, down) >= (int)(DAT_00a3d2e0 * 5.0f))
                field_250 = 1;
        }
        if (field_250) {
            int moved;
            if (field_94) {
                moved = x - field_254;
                if (size_of(moved) < field_230 / 2)
                    moved = 0;
            } else {
                moved = y - field_258;
                if (size_of(moved) < field_22c / 2)
                    moved = 0;
            }
            if (moved) {
                field_254 = x;
                field_258 = y;
                if (moved < 0)
                    FUN_004e6a60(0);
                else
                    back(0);
            }
        }
        return -1;
    }
    field_24c = 0;
    field_250 = 0;
    return -1;
}

void Class_00733da8::FUN_004e6260(int leaving, int entering)
{
    if (DAT_00781450) {
        if (leaving) {
            if (!entering)
                turn_tips(0);
        } else if (entering)
            turn_tips(1);
    }
}

void Class_00733da8::FUN_004e62e0()
{
    if (DAT_00781450) {
        if (field_98) {
            if (DAT_00752078 & 0x10)
                FUN_004ed490();
            else {
                int count = field_1e4.field_8;
                for (int i = 0; i < count; i++) {
                    if (field_1e4.field_4[i] && field_1e4.field_4[i]->FUN_00546c50_s3())
                        field_1e4.field_4[i]->FUN_0063aa60();
                    set_window(field_1e4.field_4[i], NO_TIP);
                }
                empty_tips(field_1e4);
            }
        } else if (field_9c) {
            if (DAT_00752078 & 0x20)
                FUN_004ed490();
            else {
                int count = field_1e4.field_8;
                for (int i = 0; i < count; i++) {
                    if (field_1e4.field_4[i] && field_1e4.field_4[i]->FUN_00546c50_s3())
                        field_1e4.field_4[i]->FUN_0063aa60();
                    set_window(field_1e4.field_4[i], NO_TIP);
                }
                empty_tips(field_1e4);
            }
        }
    }
}

void Class_00733da8::FUN_004e64d0()
{
    int next;
    int index = tabs()->field_90;
    if (index < tabs()->field_7c.field_8 - 1)
        next = tabs()->field_90 + 1;
    else if (tabs()->field_7c.field_8 > 0)
        next = 0;
    else
        next = -1;
    if (next == -1)
        return;
    if (tabs()->field_90 != -1 && tabs()->field_90 != next) {
        if (tabs()->current()->FUN_00404110() == 1)
            ((Class_00733ce4 *)tabs()->current())->turn_all_tips(0);
        else
            ((Class_00733da8 *)tabs()->current())->FUN_004e6260(1, 0);
        if (tabs()->page(next)) {
            if (tabs()->page(next)->FUN_00404110() == 1) {
                Class_00733ce4 *page = (Class_00733ce4 *)tabs()->page(next);
                page->FUN_004e3320(1);
                page->FUN_004e3500(1);
                page->FUN_004e3910(1);
            } else
                ((Class_00733da8 *)tabs()->page(next))->FUN_004e6260(0, 1);
        }
    }
    ((Class_0073b520 *)FUN_0049bd90())->FUN_00639e80(next);
}

void Class_00733da8::FUN_004e66a0(int on)
{
    enable_back(on);
}

void Class_00733da8::FUN_004e66e0(int on)
{
    enable_forward(on);
}

void Class_00733da8::FUN_004e6720()
{
    enable_arrows();
}

void Class_00733da8::FUN_004e6810()
{
    field_a0->FUN_0062b220(1);
    field_a4->FUN_0062b220(1);
    if (!DAT_0078144c) {
        field_a0->FUN_0062b3e0(5);
        field_a4->FUN_0062b3e0(5);
    }
    enable_arrows();
}

void Class_00733da8::FUN_004e6930(int page)
{
    back(page);
}

void Class_00733da8::FUN_004e6a60(int page)
{
    if (field_234 - field_238 > field_228) {
        if (page) {
            if (field_234 - field_238 - field_228 <= field_228) {
                field_238 = field_234 - field_228;
                if (field_238 < 0)
                    field_238 = 0;
            } else
                field_238 += field_228;
        } else
            field_238++;
        FUN_004e6bb0();
    }
    enable_arrows();
}

void Class_00733da8::FUN_004e8560(int first)
{
    if (field_234 - first <= field_228) {
        field_238 = field_234 - field_228;
        if (field_238 < 0)
            field_238 = 0;
    } else
        field_238 = first;
    if (field_234 > field_228)
        FUN_004e6bb0();
    enable_arrows();
}

void Class_00733da8::FUN_004e86a0()
{
    field_110.clear();
    field_c0.empty();
    if (FUN_0071f1df_s65())
        field_d4.empty();
    if (FUN_0071f1df_s42())
        field_e8.empty();
    if (FUN_0071f1df_s45())
        field_fc.empty();
    if (FUN_0071f1df_s58() || FUN_0071f1df_s60())
        field_124.clear();
    if (FUN_0071f1df_s59() || FUN_0071f1df_s61())
        field_138.clear();
    if (field_158.field_8 > 0) {
        destruct_meshes(field_158.field_4, field_158.field_8);
        field_158.field_8 = 0;
    }
    field_16c.clear();
    field_180.clear();
    field_1a8.close_all();
    if (FUN_0071f1df_s42())
        field_1bc.close_all();
    if (FUN_0071f1df_s45())
        field_1d0.close_all();
    if (FUN_0071f1df_s58() || FUN_0071f1df_s60())
        field_1f8.close_all();
    if (FUN_0071f1df_s59() || FUN_0071f1df_s61())
        field_20c.close_all();
    close_tips(field_1e4);
    if (field_220) {
        field_220->FUN_0062b190();
        field_220 = 0;
        field_224 = -1;
    }
    int count = field_194.field_8;
    for (int i = 0; i < count; i++)
        field_194.field_4[i]->FUN_0062b190();
    field_194.clear();
    field_234 = 0;
    field_238 = 0;
}

// --- what can be built ------------------------------------------------------

STATIC_TEXT(DAT_00781090, FUN_004edfd0)
STATIC_TEXT(DAT_0078108c, FUN_004edfa0)
STATIC_TEXT(DAT_00781084, FUN_004ee600)
STATIC_TEXT(DAT_00781080, FUN_004ee5d0)
STATIC_TEXT(DAT_0078107c, FUN_004ee5a0)
STATIC_TEXT(DAT_00781074, FUN_004ee850)
extern "C" BYTE DAT_00781088;
extern "C" BYTE DAT_00781094;
extern "C" BYTE DAT_00781078;

void Class_00733da8::FUN_004ed3c0()
{
    Tips *tips = &field_1e4;
    int count = tips->field_8;
    for (int i = 0; i < count; i++) {
        if (field_1e4.field_4[i] && field_1e4.field_4[i]->FUN_00546c50_s3())
            field_1e4.field_4[i]->FUN_0063aa60();
        set_window(field_1e4.field_4[i], NO_TIP);
    }
    empty_tips(field_1e4);
}

void Class_00733da8::FUN_004edcb0(int index, int value)
{
    if (index < field_124.field_8) {
        field_124.field_4[index] = value;
        if (index >= field_238 && index < field_228 + field_238 &&
            index - field_238 < field_1f8.field_8) {
            if (value < 0)
                field_1f8.field_4[index - field_238]->FUN_0062b3e0(0);
            else {
                if (!field_1f8.field_4[index - field_238]->visible())
                    field_1f8.field_4[index - field_238]->FUN_0062b3e0(5);
                field_1f8.field_4[index - field_238]->FUN_00630d40(value);
            }
        }
    }
}

void Class_00733da8::FUN_004edd50(int index, int value)
{
    if (index < field_138.field_8) {
        field_138.field_4[index] = value;
        if (index >= field_238 && index < field_228 + field_238 &&
            index - field_238 < field_20c.field_8) {
            if (value < 0)
                field_20c.field_4[index - field_238]->FUN_0062b3e0(0);
            else {
                if (!field_20c.field_4[index - field_238]->visible())
                    field_20c.field_4[index - field_238]->FUN_0062b3e0(5);
                field_20c.field_4[index - field_238]->FUN_00630d40(value);
            }
        }
    }
}

Class_00733ed4 *Class_00733ed4::FUN_004eddf0()
{
    FUN_004e4fe0();
    construct_words(field_25c);
    construct_words(field_270);
    set_vftable(this, &vftable);
    return this;
}

Class_00733ed4 *Class_00733ed4::FUN_004ede50(unsigned flags)
{
    *(const Vftable *volatile *)this = &vftable;
    destroy_words(field_270);
    destroy_words(field_25c);
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00733ed4::FUN_004edee0(Class_0073b520 *tabs, int index)
{
    START_STATIC(DAT_00781090, DAT_00781094, 1, FUN_004edfd0)
    START_STATIC(DAT_0078108c, DAT_00781094, 2, FUN_004edfa0)
    if (!DAT_00781090.field_0->field_8) {
        look_up_text(&DAT_00781090, "translateTabBuildLong");
        look_up_text(&DAT_0078108c, "translateTabBuildShort");
    }
    int made = FUN_004e5550(tabs, index, &DAT_00781090, &DAT_0078108c);
    FUN_004ee0f0();
    return made;
}

void Class_00733ed4::FUN_004ee000()
{
    if (field_244 != DAT_0078144c) {
        field_244 = DAT_0078144c;
        redraw_arrows();
    }
    if (field_248 != DAT_00781450) {
        field_248 = DAT_00781450;
        FUN_004e8a80();
    }
    FUN_004ee710();
}

void __stdcall Class_00733ed4::FUN_004ee630(LSType_00715ff0 *text, LSType_00715ff0 *line)
{
    line->release();
    line->field_0 = text->field_0;
    line->field_0->field_0++;
}

int Class_00733ed4::FUN_004ee660(int index, int twice)
{
    DAT_00767a68->FUN_0048c410(field_25c.field_4[index]);
    return 1;
}

int Class_00733ed4::FUN_004ee690(int index)
{
    if (field_270.field_4[index] > 0) {
        DAT_00767a68->FUN_0048e1a0(field_25c.field_4[index]);
        return 1;
    }
    return 0;
}

float Class_00733ed4::FUN_004ee6d0(int)
{
    return DAT_00733cc8;
}

const Type_004e4970 *Class_00733ed4::FUN_004ee6e0(int index, Class_0073ae94 **meshes)
{
    if (index < field_25c.field_8)
        return FUN_004e4bd0(field_25c.field_4[index], meshes, 1);
    return 0;
}

// Each with its cost (value 4; for the kind 0x19, with the other's of the
// group's first two entries) and how many are being built
void Class_00733ed4::FUN_004ee0f0()
{
    field_25c.clear();
    field_25c.copy(DAT_00767a68->FUN_0047e0a0()->FUN_004cf900());
    field_270.clear();
    START_STATIC(DAT_00781084, DAT_00781088, 1, FUN_004ee600)
    START_STATIC(DAT_00781080, DAT_00781088, 2, FUN_004ee5d0)
    START_STATIC(DAT_0078107c, DAT_00781088, 4, FUN_004ee5a0)
    field_23c = field_238;
    FUN_004e86a0();
    int count = field_25c.field_8;
    for (int i = 0; i < count; i++) {
        int id = field_25c.field_4[i];
        Type_00550230 *values = values_of(id);
        int cost = values[4].word;
        if (values[31].word == 0x19)
            cost += values_of((id & 0xffff0000) + ((id & 0xffff) == 0))[4].word;
        LS_00408f00(&DAT_00781084, L"%d", cost);
        int asked = ordered(field_25c.field_4[i]);
        field_270.add(asked);
        if (asked > 0)
            LS_00408f00(&DAT_00781080, L"%d", asked);
        else
            empty_text(DAT_00781080);
        name_of(field_25c.field_4[i], DAT_0078107c);
        FUN_004ea200(&DAT_0078107c, &DAT_00781084, &DAT_00781080, TEMPORARY(Text()), -1, -1);
    }
    FUN_004e7800();
}

void Class_00733ed4::FUN_004ee710()
{
    START_STATIC(DAT_00781074, DAT_00781078, 1, FUN_004ee850)
    int count = field_25c.field_8;
    for (int i = 0; i < count; i++) {
        int asked = ordered(field_25c.field_4[i]);
        if (asked != field_270.field_4[i]) {
            field_270.field_4[i] = asked;
            if (asked > 0)
                LS_00408f00(&DAT_00781074, L"%d", asked);
            else
                empty_text(DAT_00781074);
            FUN_004ec680(i, &DAT_00781074);
        }
    }
}

// --- the buildings ----------------------------------------------------------

// The buildings, held, by item
extern "C" Class_0072bcd4 DAT_00781060;
STATIC_TEXT(DAT_00781058, FUN_004eeba0)
STATIC_TEXT(DAT_00781054, FUN_004eeb70)
extern "C" BYTE DAT_0078105c;
STATIC_TEXT(DAT_0078104c, FUN_004ef860)
STATIC_TEXT(DAT_00781048, FUN_004ef830)
STATIC_TEXT(DAT_00781044, FUN_004ef800)
extern "C" BYTE DAT_00781050;
extern "C" int DAT_00746590;            // the buildings are numbered
// The player's buildings, by their entries' ids, into an array
extern "C" void __stdcall FUN_004ef920(Class_0072bcd4 *buildings);

static __forceinline Class_0072c744 *building_of(int index)
{
    return (Class_0072c744 *)DAT_00781060.field_4[index];
}

Class_00733fdc *Class_00733fdc::FUN_004ee950()
{
    FUN_004e4fe0();
    construct_words(field_25c);
    construct_words(field_270);
    set_vftable(this, &vftable);
    empty_objects(DAT_00781060);
    field_284 = DAT_00746588;
    field_288 = DAT_0074658c;
    return this;
}

Class_00733fdc *Class_00733fdc::FUN_004eea20(unsigned flags)
{
    *(const Vftable *volatile *)this = &vftable;
    destroy_words(field_270);
    destroy_words(field_25c);
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00733fdc::FUN_004eeab0(Class_0073b520 *tabs, int index)
{
    START_STATIC(DAT_00781058, DAT_0078105c, 1, FUN_004eeba0)
    START_STATIC(DAT_00781054, DAT_0078105c, 2, FUN_004eeb70)
    if (!DAT_00781058.field_0->field_8) {
        look_up_text(&DAT_00781058, "translateTabBuildingsLong");
        look_up_text(&DAT_00781054, "translateTabBuildingsShort");
    }
    int made = FUN_004e5550(tabs, index, &DAT_00781058, &DAT_00781054);
    FUN_004eefd0();
    return made;
}

int Class_00733fdc::FUN_004eebd0(unsigned message, unsigned id, unsigned position)
{
    switch (message) {
    case 2:
        empty_objects(DAT_00781060);
        field_25c.clear();
        field_270.clear();
        break;
    }
    return Class_00733da8::FUN_004e5c90(message, id, position);
}

void Class_00733fdc::FUN_004eec70()
{
    if (field_284 != DAT_00746588 || field_288 != DAT_0074658c) {
        field_284 = DAT_00746588;
        field_288 = DAT_0074658c;
        FUN_004eefd0();
    }
    if (field_244 != DAT_0078144c) {
        field_244 = DAT_0078144c;
        FUN_004e6810();
    }
    if (field_248 != DAT_00781450) {
        field_248 = DAT_00781450;
        FUN_004e8a80();
    }
    if (DAT_00746588 || DAT_0074658c) {
        for (int i = 0, count = DAT_00781060.field_8; i < count; i++) {
            if (DAT_00746588) {
                int points = building_of(i)->GetHP();
                if (points != field_25c.field_4[i]) {
                    field_25c.field_4[i] = points;
                    FUN_004edcb0(i, points * 100 / building_of(i)->FUN_005463b0_s49());
                }
            }
            if (DAT_0074658c) {
                int shield = building_of(i)->GetShield();
                if (shield != field_270.field_4[i]) {
                    field_270.field_4[i] = shield;
                    FUN_004edd50(i, building_of(i)->FUN_005463b0_s51() > 0
                                        ? shield * 100 / building_of(i)->FUN_005463b0_s51()
                                        : -1);
                }
            }
        }
    }
}

void Class_00733fdc::FUN_004eee10()
{
    for (int i = 0, count = DAT_00781060.field_8; i < count; i++)
        press(i, building_of(i)->FUN_0049bd90_s295());
}

void Class_00733fdc::FUN_004eee90()
{
    DAT_00781060.FUN_0056cee0(0, -1, 1);
    field_25c.FUN_006c5cd0(0, -1, 1);
    field_270.FUN_006c5cd0(0, -1, 1);
    forget_meshes();
}

int Class_00733fdc::FUN_004eef30()
{
    return 3;
}

int Class_00733fdc::FUN_004eef40(int index, int twice)
{
    if (twice) {
        if (index < DAT_00781060.field_8)
            DAT_00767a68->FUN_0048ba50();
    } else if (index < DAT_00781060.field_8)
        DAT_00767a68->FUN_0048bc80(DAT_00781060.field_4[index], 0, 0, 0, 0);
    return 1;
}

int Class_00733fdc::FUN_004eefa0(int index)
{
    if (index < DAT_00781060.field_8)
        DAT_00767a68->FUN_0048bea0(DAT_00781060.field_4[index], 0);
    return 1;
}

void Class_00733fdc::FUN_004eefd0()
{
    START_STATIC(DAT_0078104c, DAT_00781050, 1, FUN_004ef860)
    START_STATIC(DAT_00781048, DAT_00781050, 2, FUN_004ef830)
    START_STATIC(DAT_00781044, DAT_00781050, 4, FUN_004ef800)
    empty_objects_called(DAT_00781060);
    field_25c.clear();
    field_270.clear();
    FUN_004ef920(&DAT_00781060);
    int count = DAT_00781060.field_8;
    field_25c.set_size(count);
    field_270.set_size(count);
    int i;
    for (i = 0; i < count; i++) {
        field_25c.at(i) = building_of(i)->GetHP();
        field_270.at(i) = building_of(i)->GetShield();
    }
    if (!DAT_0078104c.field_0->field_8)
        look_up_text(&DAT_0078104c, "translateInterfaceOurBasePrefix");
    field_23c = field_238;
    FUN_004e86a0();
    for (i = 0; i < count; i++) {
        if (building_of(i)->field_f8 != -1 && DAT_00746590) {
            if (DAT_00767a68->FUN_0047e0a0()->field_24 == 1)
                LS_00408f00(&DAT_00781048, L"%s%d", DAT_0078104c.field_0->field_c,
                             building_of(i)->field_f8);
            else
                LS_00408f00(&DAT_00781048, L"%d", building_of(i)->field_f8);
        } else
            empty_text(DAT_00781048);
        name_of(building_of(i)->field_c, DAT_00781044);
        int item = FUN_004ea200(&DAT_00781044, TEMPORARY(Text()), &DAT_00781048, TEMPORARY(Text()),
                                field_25c.at(i) * 100 / building_of(i)->FUN_005463b0_s49(),
                                building_of(i)->FUN_005463b0_s51() > 0
                                    ? field_270.at(i) * 100 / building_of(i)->FUN_005463b0_s51()
                                    : -1);
        if (building_of(i)->FUN_0049bd90_s295())
            press_item(item);
    }
    FUN_004e7800();
}

float Class_00733fdc::FUN_004ef890(int)
{
    return DAT_00733cc4;
}

const Type_004e4970 *Class_00733fdc::FUN_004ef8a0(int index, Class_0073ae94 **meshes)
{
    if (index < DAT_00781060.field_8)
        return FUN_004e4970(building_of(index), meshes, 1);
    return 0;
}

int Class_00733fdc::FUN_004ef8d0(int index)
{
    if (index < DAT_00781060.field_8)
        return building_of(index)->FUN_0049bd90_s81();
    return DAT_00767a68->FUN_0047e0a0()->field_8->field_38;
}

int Class_00733fdc::FUN_004ef910()
{
    return DAT_00746588;
}

// --- the units with lists ---------------------------------------------------

STATIC_TEXT(DAT_0078103c, FUN_004efd40)
STATIC_TEXT(DAT_00781038, FUN_004efd10)
extern "C" BYTE DAT_00781040;
STATIC_TEXT(DAT_00781030, FUN_004f0360)
extern "C" BYTE DAT_00781034;

Class_007340e4 *Class_007340e4::FUN_004efc00()
{
    FUN_004e4fe0();
    set_vftable(this, &vftable);
    return this;
}

Class_007340e4 *Class_007340e4::FUN_004efc20(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007340e4::FUN_004efc50(Class_0073b520 *tabs, int index)
{
    START_STATIC(DAT_0078103c, DAT_00781040, 1, FUN_004efd40)
    START_STATIC(DAT_00781038, DAT_00781040, 2, FUN_004efd10)
    if (!DAT_0078103c.field_0->field_8) {
        look_up_text(&DAT_0078103c, "translateTabPlatoonsLong");
        look_up_text(&DAT_00781038, "translateTabPlatoonsShort");
    }
    int made = FUN_004e5550(tabs, index, &DAT_0078103c, &DAT_00781038);
    FUN_004f00c0();
    return made;
}

void Class_007340e4::FUN_004efd70()
{
    if (field_244 != DAT_0078144c) {
        field_244 = DAT_0078144c;
        redraw_arrows();
    }
    if (field_248 != DAT_00781450) {
        field_248 = DAT_00781450;
        FUN_004e8a80();
    }
}

void Class_007340e4::FUN_004effd0()
{
    forget_meshes();
}

void Class_007340e4::FUN_004efe60()
{
    Class_00733c60 **units = DAT_00767a68->FUN_0047e0a0()->FUN_004cc930();
    int item = 0;
    int i = -1;
    while (List<Inline>::next_live(*units, i)) {
        press(item, ((*units)->field_4[i])->FUN_0049bd90_s295());
        item++;
    }
}

int Class_007340e4::FUN_004f0030()
{
    return 4;
}

int Class_007340e4::FUN_004f0040(int index, int twice)
{
    if (twice)
        DAT_00767a68->FUN_0048ba50();
    else
        DAT_00767a68->FUN_0048c030(index, 0, control_down());
    return 1;
}

int Class_007340e4::FUN_004f00a0(int index)
{
    DAT_00767a68->FUN_0048c1b0(index);
    return 1;
}

void Class_007340e4::FUN_004f00c0()
{
    Class_00733c60 **units = DAT_00767a68->FUN_0047e0a0()->FUN_004cc930();
    int i = -1;
    Reference<Class_00733594> unit;
    START_STATIC(DAT_00781030, DAT_00781034, 1, FUN_004f0360)
    field_23c = field_238;
    FUN_004e86a0();
    while (List<ByDestructor>::next_live(*units, i)) {
        Class_00733594 *held = (*units)->field_4[i];
        unit = held;
        FUN_004e1fd0(held, &DAT_00781030);
        int item = FUN_004ea200(&DAT_00781030, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()), -1, -1);
        if (held->FUN_0049bd90_s295())
            press_item(item);
    }
    FUN_004e7800();
}

float Class_007340e4::FUN_004f0390(int)
{
    return DAT_00733cc0;
}

const Type_004e4970 *Class_007340e4::FUN_004f03a0(int index, Class_0073ae94 **meshes)
{
    Class_00733c60 **units = DAT_00767a68->FUN_0047e0a0()->FUN_004cc930();
    int i = -1;
    int item = 0;
    while (List<Inline>::next_live(*units, i)) {
        if (item == index) {
            Class_00733594 *unit = (*units)->field_4[i];
            if (unit)
                unit->field_8++;
            const Type_004e4970 *look = FUN_004e4970(unit, meshes, 1);
            release(unit);
            return look;
        }
        item++;
    }
    return 0;
}

int Class_007340e4::FUN_004f04f0(int index)
{
    return DAT_00767a68->FUN_0047e0a0()->field_8->field_38;
}

// --- the vehicles -----------------------------------------------------------

// Whether a point is in a rectangle
static __forceinline int is_in(const RECT &rect, int x, int y)
{
    POINT point = {x, y};
    return PtInRect(&rect, point);
}

static __forceinline int width_of(const RECT &rect)
{
    return rect.right - rect.left;
}
static __forceinline int height_of(const RECT &rect)
{
    return rect.bottom - rect.top;
}

// The vehicles, held, by their sort; the sorts' names, and their keys in the
// language table
extern "C" Class_00733c50 DAT_00780f10[14];
extern "C" LSType_00715ff0 DAT_00781000[14];
extern "C" const char *DAT_007465b8[14];
STATIC_TEXT(DAT_00780f08, FUN_004f09d0)
STATIC_TEXT(DAT_00780f04, FUN_004f09a0)
STATIC_TEXT(DAT_00780ef4, FUN_004f22d0)
extern "C" BYTE DAT_00780ef8;
STATIC_TEXT(DAT_00780efc, FUN_004f1380)
extern "C" BYTE DAT_00780f00;
// The sorts each race can have, a bit each
extern "C" const unsigned DAT_00746674[4];
extern "C" BYTE DAT_00780f0c;

// A page's arrays of words, twelve of them, as the compiler constructs and
// destroys an array of them
static __forceinline void construct_twelve(PageArray<int, Class_0072b6a0> *words)
{
    for (int i = 14; i; i--, words++) {
        set_vftable(words, &Class_0072b6b0::vftable);
        words->field_4 = 0;
        words->field_8 = words->field_c = words->field_10 = 0;
        set_vftable(words, &Class_0072b6a0::vftable);
    }
}
static __forceinline void destroy_twelve(PageArray<int, Class_0072b6a0> *words)
{
    words += 14;
    for (int i = 14; i; i--)
        destroy_words(*--words);
}
static __forceinline void empty_vehicles(Class_00733c50 &vehicles)
{
    if (vehicles.field_8 > 0) {
        destruct_objects(vehicles.field_4, vehicles.field_8);
        vehicles.field_8 = 0;
    }
}

static __forceinline void set_vehicle(Class_0073d150 *&slot, Class_0073d150 *vehicle)
{
    Class_0073d150 *old = slot;
    slot = vehicle;
    if (vehicle)
        vehicle->field_8++;
    if (old)
        old->give_up();
}
// MFC's SetAtGrow and Add, inline
static __forceinline void grow_vehicle(Class_00733c50 &vehicles, int index, Class_0073d150 *vehicle)
{
    if (index >= vehicles.field_8)
        vehicles.FUN_0056cee0(index + 1, -1, 1);
    set_vehicle(vehicles.field_4[index], vehicle);
}
static __forceinline void add_vehicle(Class_00733c50 &vehicles, Class_0073d150 *vehicle)
{
    grow_vehicle(vehicles, vehicles.field_8, vehicle);
}
// MFC's RemoveAt with a count of one, inline
static __forceinline void remove_vehicle(Class_00733c50 &vehicles, int index)
{
    int move = vehicles.field_8 - (index + 1);
    destruct_objects(&vehicles.field_4[index], 1);
    if (move)
        memcpy(&vehicles.field_4[index], &vehicles.field_4[index + 1],
               move * sizeof *vehicles.field_4);
    vehicles.field_8--;
}

// A vehicle of a sort, by item
static __forceinline Class_0072b6fc *vehicle_at(int sort, int index)
{
    return (Class_0072b6fc *)DAT_00780f10[sort].field_4[index];
}

// Whether a vehicle is selected, and the player's own
static __forceinline int own_selected(Class_0072b6fc *vehicle)
{
    return vehicle->FUN_0049bd90_s295() && vehicle->FUN_00477690() == DAT_00767a68->FUN_0047e0a0();
}

Class_007341ec *Class_007341ec::FUN_004f0680()
{
    FUN_004e4fe0();
    field_25c.left = 0;
    field_25c.top = 0;
    field_25c.right = 0;
    field_25c.bottom = 0;
    construct_words(field_288);
    construct_twelve(field_29c);
    construct_twelve(field_3b4);
    set_vftable(this, &vftable);
    field_278 = 0;
    field_27c = 0;
    field_280 = 0;
    if (DAT_00767a68)
        field_284 = DAT_00767a68->field_294;
    else
        field_284 = -1;
    for (int i = 0; i < 14; i++)
        empty_vehicles(DAT_00780f10[i]);
    field_4cc = DAT_00746588;
    field_4d0 = DAT_0074658c;
    return this;
}

Class_007341ec *Class_007341ec::FUN_004f07f0(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_twelve(field_3b4);
    destroy_twelve(field_29c);
    destroy_words(field_288);
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007341ec::FUN_004f08d0(Class_0073b520 *tabs, int index)
{
    START_STATIC(DAT_00780f08, DAT_00780f0c, 1, FUN_004f09d0)
    START_STATIC(DAT_00780f04, DAT_00780f0c, 2, FUN_004f09a0)
    if (!DAT_00780f08.field_0->field_8) {
        look_up_text(&DAT_00780f08, "translateTabSelectionLong");
        look_up_text(&DAT_00780f04, "translateTabSelectionShort");
    }
    int made = FUN_004e5550(tabs, index, &DAT_00780f08, &DAT_00780f04);
    FUN_004f1460();
    field_23c = field_238;
    FUN_004e7800();
    return made;
}

int Class_007341ec::FUN_004f0a00(unsigned message, unsigned id, unsigned position)
{
    switch (message) {
    case 0x11: {
        int line = field_274->selection();
        int old = field_284;
        if (line != -1 && line < field_288.field_8) {
            field_284 = field_288.field_4[line];
            if (DAT_00767a68)
                DAT_00767a68->field_294 = field_284;
        } else {
            field_284 = -1;
            if (DAT_00767a68)
                DAT_00767a68->field_294 = -1;
        }
        if (field_284 != old)
            FUN_004f1ff0();
        return 1;
    }
    case 2:
        if (DAT_00767a68)
            DAT_00767a68->field_294 = field_284;
        for (int i = 0; i < 14; i++) {
            empty_vehicles(DAT_00780f10[i]);
            field_29c[i].clear();
            field_3b4[i].clear();
        }
        break;
    }
    return Class_00733da8::FUN_004e5c90(message, id, position);
}

void Class_007341ec::FUN_004f0b80(int leaving, int entering)
{
    if (!leaving && entering && field_278) {
        FUN_004f1ff0();
        field_278 = 0;
    }
    if (DAT_00781450) {
        if (leaving) {
            if (!entering)
                turn_tips(0);
        } else if (entering)
            turn_tips(1);
    }
}

int Class_007341ec::FUN_004f0c20(int x, int y, unsigned keys)
{
    if (keys & MK_RBUTTON && field_274) {
        if (is_in(field_274->FUN_006676d0(), x, y)) {
            FUN_0062a9f0(x, y, keys);
            return -1;
        }
    }
    return Class_00733da8::FUN_004e6000(x, y, keys);
}

__forceinline void Class_007341ec::choose_first()
{
    field_284 = field_288.field_4[0];
    field_274->FUN_00634dc0(0);
    field_274->FUN_00633b60(0);
}

void Class_007341ec::FUN_004f0c90()
{
    if (field_4cc != DAT_00746588 || field_4d0 != DAT_0074658c) {
        field_4cc = DAT_00746588;
        field_4d0 = DAT_0074658c;
        FUN_004f1ff0();
    }
    if (field_244 != DAT_0078144c) {
        field_244 = DAT_0078144c;
        FUN_004e6810();
    }
    if (field_248 != DAT_00781450) {
        field_248 = DAT_00781450;
        FUN_004e8a80();
    }
    if ((DAT_00746588 || DAT_0074658c) && field_284 != -1 && !field_278) {
        for (int i = 0, count = DAT_00780f10[field_284].field_8; i < count; i++) {
            if (DAT_00746588) {
                int points = vehicle_at(field_284, i)->GetHP();
                if (points != field_29c[field_284].field_4[i]) {
                    field_29c[field_284].field_4[i] = points;
                    FUN_004edcb0(i, vehicle_at(field_284, i)->FUN_005463b0_s49()
                                        ? points * 100 / vehicle_at(field_284, i)->FUN_005463b0_s49()
                                        : -1);
                }
            }
            if (DAT_0074658c) {
                int shield = vehicle_at(field_284, i)->GetShield();
                if (shield != field_3b4[field_284].field_4[i]) {
                    field_3b4[field_284].field_4[i] = shield;
                    FUN_004edd50(i, vehicle_at(field_284, i)->FUN_005463b0_s51() > 0
                                        ? shield * 100 / vehicle_at(field_284, i)->FUN_005463b0_s51()
                                        : -1);
                }
            }
        }
    }
    // The last sort: its player's own objects, taken anew when they change
    if (field_27c & 0x2000) {
        Class_00730a1c *owner = DAT_00767a68->FUN_0047e0a0()->field_8;
        int gone = 0;
        int changed = 0;
        for (int i = 0; i < DAT_00780f10[13].field_8; i++)
            if (!DAT_00780f10[13].field_4[i] || !(DAT_00780f10[13].field_4[i]->field_4 & 2)) {
                gone = 1;
                break;
            }
        if (owner->field_29c.field_8 != DAT_00780f10[13].field_8 || gone) {
            DAT_00780f10[13].FUN_0056cee0(owner->field_29c.field_8, -1, 1);
            Class_0073d150 **to = DAT_00780f10[13].field_4;
            int count = owner->field_29c.field_8;
            if (count)
                for (Class_0073d150 **from = (Class_0073d150 **)owner->field_29c.field_4; count;
                     count--, from++, to++)
                    set_vehicle(*to, *from);
            field_29c[13].set_size(owner->field_29c.field_8);
            field_3b4[13].set_size(owner->field_29c.field_8);
            for (int k = 0; k < owner->field_29c.field_8; k++) {
                field_29c[13].at(k) = ((Class_0072b6fc *)owner->field_29c.field_4[k])->GetHP();
                field_3b4[13].at(k) = ((Class_0072b6fc *)owner->field_29c.field_4[k])->GetShield();
            }
            if (owner->field_29c.field_8 > 0 && !(field_280 & 0x2000)) {
                field_280 |= 0x2000;
                FUN_004f1580(0);
                if (field_284 == -1 && field_288.field_8 > 0)
                    choose_first();
            } else if (owner->field_29c.field_8 == 0 && field_280 & 0x2000) {
                field_280 &= ~0x2000;
                FUN_004f1580(0);
                changed = 1;
            }
            if (field_284 == 13) {
                if (changed) {
                    if (field_288.field_8 > 0)
                        choose_first();
                    else
                        field_284 = -1;
                }
                if (!(tabs()->current() && tabs()->current() == this) && field_284 != -1)
                    field_278 = 1;
                else
                    FUN_004f1ff0();
            }
        }
    }
}

void Class_007341ec::FUN_004f13b0()
{
    if (!field_278 && field_284 != -1)
        for (int i = 0, count = DAT_00780f10[field_284].field_8; i < count; i++)
            press(i, own_selected(vehicle_at(field_284, i)));
}

void Class_007341ec::FUN_004f1460()
{
    RECT inside = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    if (FUN_0049bd90())
        FUN_0049bd90()->FUN_00667850(&inside);
    else
        FUN_00667850(&inside);
    rect.left = field_26c + inside.left;
    rect.top = field_270 + inside.top;
    if (width_of(field_25c) > height_of(field_25c)) {
        rect.right = rect.left + height_of(field_25c) * 3 / 2;
        rect.bottom = rect.top + height_of(field_25c);
    } else {
        rect.right = rect.left + width_of(field_25c);
        rect.bottom = rect.top + width_of(field_25c);
    }
    Class_0073b8b0 *list = (Class_0073b8b0 *)FUN_006f32e0(sizeof *list);
    field_274 = list ? list->FUN_006321b0() : 0;
    field_274->FUN_006323a0(0x90000400, &rect, this, 0x6013, 0);
    FUN_004f0ea0();
}

void Class_007341ec::FUN_004f1580(int choose)
{
    int chosen = -1;
    field_274->FUN_006350c0();
    field_288.clear();
    for (int sort = 0, line = 0; sort < 14; sort++)
        if (field_280 & 1 << sort) {
            if (!DAT_00781000[sort].field_0->field_8)
                look_up_text(&DAT_00781000[sort], DAT_007465b8[sort]);
            field_274->append(DAT_00781000[sort].field_0->field_c, 0);
            int index = field_288.field_8;
            field_288.FUN_006c5cd0(index + 1, -1, 1);
            field_288.field_4[index] = sort;
            if (sort == field_284)
                chosen = line;
            line++;
        }
    if (chosen != -1) {
        field_274->FUN_00634dc0(chosen);
        field_274->FUN_00633b60(chosen);
    } else if (choose) {
        if (field_288.field_8 > 0) {
            field_284 = field_288.field_4[0];
            field_274->FUN_00634dc0(0);
            field_274->FUN_00633b60(0);
            if (tabs()->current() && tabs()->current() == this)
                FUN_004f1ff0();
            else
                field_278 = 1;
        } else {
            field_284 = -1;
            if (DAT_00767a68)
                DAT_00767a68->field_294 = -1;
        }
    }
}

void Class_007341ec::FUN_004f1d60()
{
    for (int i = 0; i < 14; i++) {
        DAT_00780f10[i].FUN_0056cee0(0, -1, 1);
        field_29c[i].FUN_006c5cd0(0, -1, 1);
        field_3b4[i].FUN_006c5cd0(0, -1, 1);
    }
    forget_meshes();
}

int Class_007341ec::FUN_004f1e00()
{
    return 5;
}

void Class_007341ec::FUN_004f1e10(RECT *rect)
{
    RECT inside = {0, 0, 0, 0};
    field_25c = *rect;
    if (FUN_0049bd90())
        FUN_0049bd90()->FUN_00667850(&inside);
    else
        FUN_00667850(&inside);
    field_26c = field_25c.left - inside.left;
    field_270 = field_25c.top - inside.top;
    if (rect->right - rect->left > rect->bottom - rect->top)
        rect->left += (rect->bottom - rect->top) * 3 / 2 - (int)(DAT_00a3d2e0 * -5.0f);
    else
        rect->top += rect->right - rect->left - (int)(DAT_00a3d2e0 * -5.0f);
}

int Class_007341ec::FUN_004f1f00(int index, int twice)
{
    if (twice) {
        if (field_284 >= 0 && index < DAT_00780f10[field_284].field_8)
            DAT_00767a68->FUN_0048ba50();
    } else if (field_284 >= 0 && index < DAT_00780f10[field_284].field_8)
        DAT_00767a68->FUN_0048bc80(DAT_00780f10[field_284].field_4[index], 0, control_down(),
                                   alt_down(), field_284 == 13);
    return 1;
}

int Class_007341ec::FUN_004f1fb0(int index)
{
    if (field_284 >= 0 && index < DAT_00780f10[field_284].field_8)
        DAT_00767a68->FUN_0048bea0(DAT_00780f10[field_284].field_4[index], field_284 == 13);
    return 1;
}

void Class_007341ec::FUN_004f1ff0()
{
    START_STATIC(DAT_00780ef4, DAT_00780ef8, 1, FUN_004f22d0)
    field_23c = field_238;
    FUN_004e86a0();
    if (field_284 != -1)
        for (int i = 0, count = DAT_00780f10[field_284].field_8; i < count; i++) {
            FUN_004e1fd0(vehicle_at(field_284, i), &DAT_00780ef4);
            field_29c[field_284].at(i) = vehicle_at(field_284, i)->GetHP();
            field_3b4[field_284].at(i) = vehicle_at(field_284, i)->GetShield();
            int item = FUN_004ea200(&DAT_00780ef4, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()),
                                    vehicle_at(field_284, i)->FUN_005463b0_s49()
                                        ? field_29c[field_284].at(i) * 100 /
                                              vehicle_at(field_284, i)->FUN_005463b0_s49()
                                        : -1,
                                    vehicle_at(field_284, i)->FUN_005463b0_s51() > 0
                                        ? field_3b4[field_284].at(i) * 100 /
                                              vehicle_at(field_284, i)->FUN_005463b0_s51()
                                        : -1);
            if (own_selected(vehicle_at(field_284, i)))
                press_item(item);
        }
    FUN_004e7800();
    field_278 = 0;
}

float Class_007341ec::FUN_004f2300(int item)
{
    // Those of the last sort that are lists, not vehicles
    if (field_284 == 13 && item < DAT_00780f10[13].field_8) {
        Class_0073d150 *object = DAT_00780f10[13].field_4[item];
        if (object && (object->FUN_00404110() & 0x20101) == 0x20101)
            return DAT_00733cb8;
    }
    return DAT_00733cb4;
}

const Type_004e4970 *Class_007341ec::FUN_004f2310(int index, Class_0073ae94 **meshes)
{
    if (field_284 >= 0 && index < DAT_00780f10[field_284].field_8) {
        Class_0072b6fc *vehicle = vehicle_at(field_284, index);
        return FUN_004e4970(vehicle, meshes, 1);
    }
    return 0;
}

int Class_007341ec::FUN_004f2350(int index)
{
    if (field_284 >= 0 && index < DAT_00780f10[field_284].field_8)
        return vehicle_at(field_284, index)->FUN_0049bd90_s81();
    return DAT_00767a68->FUN_0047e0a0()->field_8->field_38;
}

int Class_007341ec::FUN_004f23a0()
{
    return DAT_0074658c;
}

Class_0073c898 *Class_007341ec::FUN_004f23b0()
{
    return DAT_00a3d2ec[0x45];
}

Class_0073c898 *Class_007341ec::FUN_004f23c0()
{
    return DAT_00a3d2ec[0x44];
}

// A vehicle's item on the page, pressed if it's chosen
__forceinline void Class_007341ec::show_vehicle(Class_0072b6fc *vehicle)
{
    FUN_004e1fd0(vehicle, &DAT_00780efc);
    int item = FUN_004ea200(&DAT_00780efc, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()),
                            vehicle->FUN_005463b0_s49()
                                ? vehicle->GetHP() * 100 / vehicle->FUN_005463b0_s49()
                                : -1,
                            vehicle->FUN_005463b0_s51()
                                ? vehicle->GetShield() * 100 / vehicle->FUN_005463b0_s51()
                                : -1);
    if (own_selected(vehicle))
        press_item(item);
}

void Class_007341ec::FUN_004f0ea0()
{
    Reference<Class_0072b6fc> vehicle;
    int i = -1;
    START_STATIC(DAT_00780efc, DAT_00780f00, 1, FUN_004f1380)
    if (field_284 == 13)
        field_23c = field_238;
    for (int sort = 0; sort < 14; sort++) {
        DAT_00780f10[sort].FUN_0056cee0(0, -1, 1);
        field_29c[sort].FUN_006c5cd0(0, -1, 1);
        field_3b4[sort].FUN_006c5cd0(0, -1, 1);
    }
    FUN_004e86a0();
    unsigned chosen = field_284 >= 0 ? 1 << field_284 : 0;
    field_27c = DAT_00746674[DAT_00767a68->FUN_0047e0a0()->field_8->field_2c];
    field_280 = 0;
    Class_00733c50 **vehicles = DAT_00767a68->FUN_0047e0a0()->FUN_004cd390();
    while (List<ByDeleting>::next_live(*vehicles, i)) {
        Class_0072b6fc *next = (Class_0072b6fc *)(*vehicles)->field_4[i];
        vehicle = next;
        unsigned sorts = FUN_004f1730(vehicle.field_0);
        if (sorts & field_27c) {
            field_280 |= sorts & field_27c;
            for (int sort = 0; sort < 14; sort++)
                if (sorts & 1 << sort) {
                    add_vehicle(DAT_00780f10[sort], vehicle.field_0);
                    field_29c[sort].add(vehicle.field_0->GetHP());
                    field_3b4[sort].add(vehicle.field_0->GetShield());
                }
            if (chosen & sorts) {
                show_vehicle(vehicle.field_0);
            }
        }
    }
    // The last sort is of its player's own objects
    if (field_27c & 0x2000) {
        Class_0072b384 *own = &DAT_00767a68->FUN_0047e0a0()->field_8->field_29c;
        for (int k = 0; k < own->field_8; k++) {
            vehicle = (Class_0072b6fc *)own->field_4[k];
            field_280 |= 0x2000;
            add_vehicle(DAT_00780f10[13], vehicle.field_0);
            field_29c[13].add(vehicle.field_0->GetHP());
            field_3b4[13].add(vehicle.field_0->GetShield());
            if (field_284 == 13)
                show_vehicle(vehicle.field_0);
        }
    }
    if (field_284 != 13)
        field_23c = field_238;
    FUN_004e7800();
    FUN_004f1580(1);
}

// The sorts a vehicle is of: one by its kind, and one for each thing its
// mounts, and what's mounted on those, can do
static __forceinline void look_at(Class_00730aec *mount, unsigned &abilities, unsigned &sorts)
{
    if ((mount->FUN_00404110() & 0x802) == 0x802)
        abilities |= ((Class_0073118c *)mount)->field_6c;
    else if ((mount->FUN_00404110() & 0x102) == 0x102 &&
             ((Class_0072d8d4 *)mount)->FUN_00455670() == 7)
        sorts |= 0x1000;
}
unsigned Class_007341ec::FUN_004f1730(Class_00730aec *vehicle)
{
    unsigned sorts = 0;
    unsigned abilities = 0;
    if ((vehicle->FUN_00404110() & 0x2c00101) == 0x2c00101)
        sorts = 1;
    else if ((vehicle->FUN_00404110() & 0x4c00101) == 0x4c00101)
        sorts = 2;
    else if ((vehicle->FUN_00404110() & 0x10c00101) == 0x10c00101)
        sorts = 4;
    else if ((vehicle->FUN_00404110() & 0x20c00101) == 0x20c00101)
        sorts = 8;
    else if ((vehicle->FUN_00404110() & 0x8c00101) == 0x8c00101)
        sorts = 0x10;
    else if ((vehicle->FUN_00404110() & 0x1c00101) == 0x1c00101)
        sorts = 0x20;
    else if ((vehicle->FUN_00404110() & 0x40c00101) == 0x40c00101)
        sorts = 0x40;
    for (int i = 0; i < 4; i++) {
        Class_00730aec *mount = vehicle->FUN_005463a0(i);
        if (mount) {
            look_at(mount, abilities, sorts);
            mount = mount->FUN_005463a0(0);
            if (mount)
                look_at(mount, abilities, sorts);
        }
    }
    if (abilities) {
        if (abilities & 2)
            sorts |= 0x200;
        if (abilities & 4)
            sorts |= 0x100;
        if (abilities & 8)
            sorts |= 0x80;
        if (abilities & 0x10)
            sorts |= 0x400;
        if (abilities & 0x20)
            sorts |= 0x800;
        return sorts;
    }
    return sorts;
}

// A vehicle added to the sorts it's of, among those the page has
void Class_007341ec::FUN_004f18e0(Class_0072b6fc *vehicle)
{
    unsigned sorts = FUN_004f1730(vehicle);
    if (sorts & field_27c && !(sorts & field_280)) {
        field_280 |= sorts & field_27c;
        FUN_004f1580(0);
    }
    if (field_27c & sorts) {
        for (int i = 0; i < 14; i++)
            if (sorts & 1 << i) {
                add_vehicle(DAT_00780f10[i], vehicle);
                field_29c[i].add(vehicle->GetHP());
                field_3b4[i].add(vehicle->GetShield());
            }
        if (field_284 == -1 && field_288.field_8 > 0) {
            field_284 = field_288.field_4[0];
            field_274->FUN_00634dc0(0);
            field_274->FUN_00633b60(0);
        }
    }
    if (field_284 >= 0 && sorts & 1 << field_284) {
        if (tabs()->current() && tabs()->current() == this)
            FUN_004f1ff0();
        else
            field_278 = 1;
    }
}

// And removed. A sort with none left goes from the list
void Class_007341ec::FUN_004f1ae0(Class_0072b6fc *vehicle)
{
    int gone = 0;
    unsigned sorts = FUN_004f1730(vehicle);
    if (sorts & field_27c) {
        for (int i = 0; i < 14; i++)
            if (sorts & 1 << i) {
                for (int j = 0; j < DAT_00780f10[i].field_8; j++)
                    if (DAT_00780f10[i].field_4[j] == vehicle) {
                        remove_vehicle(DAT_00780f10[i], j);
                        field_29c[i].remove_at(j);
                        field_3b4[i].remove_at(j);
                        break;
                    }
                if (!DAT_00780f10[i].field_8) {
                    field_280 &= ~(1 << i);
                    gone = 1;
                }
            }
        if (gone)
            FUN_004f1580(0);
    }
    if (field_284 >= 0 && sorts & 1 << field_284) {
        if (!DAT_00780f10[field_284].field_8) {
            if (field_288.field_8 > 0) {
                field_284 = field_288.field_4[0];
                field_274->FUN_00634dc0(0);
                field_274->FUN_00633b60(0);
            } else
                field_284 = -1;
        }
        if (!(tabs()->current() && tabs()->current() == this) && field_284 != -1)
            field_278 = 1;
        else
            FUN_004f1ff0();
    }
}

// --- the panel of the game's pages ------------------------------------------

Class_007342f8 *Class_007342f8::FUN_004f23d0(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_007342f8 *Class_007342f8::FUN_004f2400(unsigned style, const RECT *where,
                                             Class_0073c898 *look)
{
    FUN_00626e10(style, where, look);
    set_vftable(this, &vftable);
    field_90 = 0;
    return this;
}

int Class_007342f8::FUN_004f2430()
{
    return 6;
}

int Class_007342f8::FUN_004f2440(int x, int y, unsigned keys)
{
    if (!field_90)
        field_90 = (Class_0073b520 *)FUN_0062a140(0x210d);
    if (field_90 && field_90->current()) {
        if (field_90->current()->FUN_00404110() == 1) {
            FUN_0062a9f0(x, y, keys);
            return -1;
        }
        if (!field_90->current()->FUN_00667c90(x, y, keys))
            FUN_0062a9f0(x, y, keys);
    }
    return -1;
}

// --- the panel of what's made -----------------------------------------------

// The building whose production it shows, or the object whose buildings it
// does, held; and where it was for the ones before
extern "C" Class_0072c744 *DAT_00780ed4;
extern "C" Class_0073d150 *DAT_00780ecc;
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;

static __forceinline void destruct_places(Type_00780ee4 *places, int count)
{
    for (; count; count--, places++)
        places->destroy();
}

Class_007343b0 *Class_007343b0::FUN_004f26f0()
{
    FUN_00626d60();
    field_98.construct();
    set_vftable(this, &vftable);
    field_94 = 0;
    clear(DAT_00780ed4, DAT_00733cb0);
    clear(DAT_00780ecc, DAT_00733cb0);
    return this;
}

Class_007343b0 *Class_007343b0::FUN_004f27a0(unsigned flags)
{
    set_vftable(this, &vftable);
    Tips *tips = &field_98;
    int count = tips->field_8;
    for (int i = 0; i < count; i++) {
        if (field_98.field_4[i] && field_98.field_4[i]->FUN_00546c50_s3())
            field_98.field_4[i]->FUN_0063aa60();
        set_window(field_98.field_4[i], NO_TIP);
    }
    empty_tips(field_98);
    set_vftable(&field_98, &Class_00733d90::vftable);
    if (field_98.field_4) {
        destruct_tips(field_98.field_4, field_98.field_8);
        FUN_0071e2bc(field_98.field_4);
        field_98.field_4 = 0;
    }
    set_vftable(&field_98, &Class_0072b394::vftable);
    FUN_00626e70();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007343b0::FUN_004f2b90(int x, int y, unsigned keys)
{
    if (field_94 && field_94->current()) {
        if (field_94->current()->FUN_00404110() == 1) {
            FUN_0062a9f0(x, y, keys);
            return -1;
        }
        if (!field_94->current()->FUN_00667c90(x, y, keys))
            FUN_0062a9f0(x, y, keys);
    }
    return -1;
}

int Class_007343b0::FUN_004f2c30()
{
    return 7;
}

void Class_007343b0::FUN_004f2c40()
{
    Class_00733da8 *page;
    Class_0073b1bc *&slot = (Class_0073b1bc *&)page;
    if (field_ac != DAT_0074657c) {
        field_ac = DAT_0074657c;
        FUN_004f4270();
    }
    // The places of the objects gone are forgotten
    for (int i = 0, count = DAT_00780ee0.field_8; i < count;) {
        if (!(DAT_00780ee0.field_4[i].field_0->field_4 & 2)) {
            int move = DAT_00780ee0.field_8 - (i + 1);
            destruct_places(&DAT_00780ee0.field_4[i], 1);
            if (move)
                memcpy(&DAT_00780ee0.field_4[i], &DAT_00780ee0.field_4[i + 1],
                       move * sizeof *DAT_00780ee0.field_4);
            DAT_00780ee0.field_8--;
            count--;
        } else
            i++;
    }
    if (field_94 && field_90)
        for (int i = 0; slot = field_94->page(i), page; i++) {
            if (page->FUN_00404110() == 8)
                ((Class_00734448 *)page)->FUN_004f5480();
            else if (page->FUN_00404110() == 9) {
                if (page->field_244 != DAT_0078144c) {
                    page->field_244 = DAT_0078144c;
                    page->redraw_arrows();
                }
                if (page->field_248 != DAT_00781450) {
                    page->field_248 = DAT_00781450;
                    page->FUN_004e8a80();
                }
            }
        }
}

void Class_007343b0::FUN_004f2e90()
{
    Class_00733da8 *page;
    Class_0073b1bc *&slot = (Class_0073b1bc *&)page;
    clear(DAT_00780ed4, DAT_00733cb0);
    clear(DAT_00780ecc, DAT_00733cb0);
    if (DAT_00780ee0.field_8 > 0) {
        destruct_places(DAT_00780ee0.field_4, DAT_00780ee0.field_8);
        DAT_00780ee0.field_8 = 0;
    }
    if (field_94)
        for (int i = 0; slot = field_94->page(i), page; i++) {
            if (page->FUN_00404110() == 8)
                page->field_158.FUN_005259a0(0, -1, 1);
            else if (page->FUN_00404110() == 9)
                page->forget_meshes();
        }
}

// Whether an object is of the player's own part in the level
static __forceinline int own(Class_00730aec *object)
{
    if (!object->FUN_00477690())
        return 0;
    WORD bit = DAT_00767a68->FUN_0047e0a0()->field_8->field_30;
    if (bit == object->FUN_00477690()->field_8->field_30)
        return 1;
    return 0;
}
// What the panel shows for what's selected, and the object: 1 what the
// player's builder can build, 2 what the player's lab or factory makes, or 0
static __forceinline int shown_for(Class_00730aec *&object)
{
    Class_0072bcd4 **selected = (Class_0072bcd4 **)DAT_00767a68->FUN_0047edc0();
    int i = -1;
    while (List<ByDestructor>::next_live(*selected, i)) {
        object = (Class_00730aec *)(*selected)->field_4[i];
        if ((object->FUN_00404110() & 0x2c00101) == 0x2c00101 && own(object)) {
            return 1;
        }
        if ((object->FUN_00404110() & 0x10101) == 0x10101 &&
            ((Class_0072c744 *)object)->FUN_0042ea00() && own(object)) {
            return 2;
        }
    }
    return 0;
}
// Shows what's selected. What it returns tells whether the panel is to be
// opened (1) or closed (2)
int Class_007343b0::FUN_004f3040()
{
    Class_00730aec *object = 0;
    int change;
    if (DAT_00745420 == 3)
        return 0;
    if (!DAT_00767a68)
        return 0;
    int shows = shown_for(object);
    if (shows)
        change = DAT_00752078 & 0x20 ? 0 : 1;
    else
        change = DAT_00752078 & 0x20 ? 2 : 0;
    if (field_90 == 1)
        FUN_004f35f0(DAT_00780ecc);
    else if (field_90 == 2)
        FUN_004f35f0(DAT_00780ed4);
    field_90 = shows;
    if (!shows) {
        clear(DAT_00780ed4, DAT_00733cb0);
        clear(DAT_00780ecc, DAT_00733cb0);
    } else if (shows == 2) {
        clear(DAT_00780ecc, DAT_00733cb0);
        FUN_004f3a70(object);
    } else {
        clear(DAT_00780ed4, DAT_00733cb0);
        FUN_004f4040(object);
    }
    return change;
}

int Class_007343b0::FUN_004f3350()
{
    if (field_90 != 2) {
        Class_0072bcd4 **selected = (Class_0072bcd4 **)DAT_00767a68->FUN_0047edc0();
        int i = -1;
        while (List<Inline>::next_live(*selected, i)) {
            Class_0072c744 *building = (Class_0072c744 *)(*selected)->field_4[i];
            if ((building->FUN_00404110() & 0x10101) == 0x10101 && building->FUN_0042ea00() &&
                building->FUN_00477690()) {
                WORD bit = DAT_00767a68->FUN_0047e0a0()->field_8->field_30;
                if (bit == building->FUN_00477690()->field_8->field_30)
                    return FUN_004f3040();
            }
        }
    }
    return 0;
}

// The labs' and the factories' pages filled again. A page is set through a
// reference, as the game's code has it: it tests the inline's 0 again
#define FILL_PRODUCTION()                                                     \
    Class_00734448 *page;                                                     \
    Class_0073b1bc *&slot = (Class_0073b1bc *&)page;                          \
    if (field_90 == 2 && field_94)                                            \
        for (int i = 0; slot = field_94->page(i), page; i++)                  \
            if (page->FUN_00404110() == 8)                                    \
                page->FUN_004f58d0();

void Class_007343b0::FUN_004f34c0(int id, int other, BYTE change)
{
    FILL_PRODUCTION()
}

void Class_007343b0::FUN_004f3510(int id)
{
    FILL_PRODUCTION()
}

void Class_007343b0::FUN_004f3560(int item)
{
    FUN_004f3580();
}

void Class_007343b0::FUN_004f3570(int entry, int enabled)
{
    FUN_004f3580();
}

void Class_007343b0::FUN_004f3580()
{
    Class_00733da8 *page;
    Class_0073b1bc *&slot = (Class_0073b1bc *&)page;
    if ((field_90 == 1 || field_90 == 2) && field_94 && field_90)
        for (int i = 0; slot = field_94->page(i), page; i++) {
            if (page->FUN_00404110() == 8)
                ((Class_00734448 *)page)->FUN_004f58d0();
            else if (page->FUN_00404110() == 9)
                ((Class_00734550 *)page)->FUN_004f6c50();
        }
}

static __forceinline int place_of(Class_0073d150 *object)
{
    for (int i = 0, count = DAT_00780ee0.field_8; i < count; i++)
        if (DAT_00780ee0.field_4[i].field_0 == object)
            return i;
    return -1;
}

void Class_007343b0::FUN_004f3900(Class_0073d150 *object)
{
    int place = place_of(object);
    if (field_94 && field_94->field_7c.field_8) {
        int shown;
        if (place == -1)
            shown = 0;
        else {
            shown = DAT_00780ee0.field_4[place].field_4;
            if (shown >= field_94->field_7c.field_8)
                shown = 0;
            int count = DAT_00780ee0.field_4[place].field_8.field_8;
            if (count > field_94->field_7c.field_8)
                count = field_94->field_7c.field_8;
            Class_00733da8 *page;
            Class_0073b1bc *&slot = (Class_0073b1bc *&)page;
            for (int i = 0; i < count; i++) {
                slot = field_94->page(i);
                if (page)
                    page->show_from(DAT_00780ee0.field_4[place].field_8.field_4[i]);
            }
        }
        if (field_94->field_90 != -1 && field_94->field_90 != shown) {
            ((Class_00733da8 *)field_94->current())->FUN_004e6260(1, 0);
            if (field_94->page(shown))
                ((Class_00733da8 *)field_94->page(shown))->FUN_004e6260(0, 1);
        }
        field_94->FUN_00639e80(shown);
    }
}

// Whether there's a page of a kind of buildings: the third is there when it
// can be told to build one of some walls and tunnels, and any when its player's race has
// a building of it
extern "C" int __stdcall LS_004f40d0(Class_0072b6fc *object, int kind)
{
    if (kind == 2 && object
        && (object->LS_00478fe0_s396(0x27) || object->LS_00478fe0_s396(0x28)
            || object->LS_00478fe0_s396(0x26) || object->LS_00478fe0_s396(0x25)
            || object->LS_00478fe0_s396(0x23) || object->LS_00478fe0_s396(0x22)
            || object->LS_00478fe0_s396(0x21)))
        return 1;
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    int race = part->field_8->field_2c;
    for (int i = 0; i < DAT_00767ac0.field_4.field_8; i++) {
        int id = i << 16;
        if (DAT_00767ac0.field_4.field_4[id >> 16].field_8 == 4
            && DAT_00767ac0.field_4.field_4[id >> 16].field_4 == race
            && (int)values_of(id)[33].word == kind)
            return 1;
    }
    return 0;
}

void Class_007343b0::FUN_004f4040(Class_0073d150 *object)
{
    if (field_94) {
        field_94->FUN_0062b190();
        field_94 = 0;
    }
    FUN_004f4af0();
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_006f32e0(sizeof *tabs);
    field_94 = tabs ? tabs->FUN_00639410() : 0;
    field_94->FUN_00639560(0x90000000, TEMPORARY(FUN_006676d0()), this, 0x6014, 0);
    set_vehicle(DAT_00780ecc, object);
    for (int i = 0, tab = 0; i < 4; i++) {
        if (!LS_004f40d0((Class_0072b6fc *)DAT_00780ecc, i))
            continue;
        Class_00734550 *memory = (Class_00734550 *)FUN_006f32e0(sizeof *memory);
        Class_00734550 *page = memory ? memory->construct() : 0;
        page->FUN_004f6600(field_94, tab++, i, i == 2);
        if (page)
            page->give_up();
    }
    FUN_004f3900(DAT_00780ecc);
    FUN_004f4270();
}

void Class_007343b0::FUN_004f4190()
{
    if (field_94) {
        field_94->FUN_0062b190();
        field_94 = 0;
    }
    close_tips(field_98);
}

void Class_007343b0::FUN_004f4af0()
{
    Tips *tips = &field_98;
    int count = tips->field_8;
    for (int i = 0; i < count; i++) {
        if (field_98.field_4[i] && field_98.field_4[i]->FUN_00546c50_s3())
            field_98.field_4[i]->FUN_0063aa60();
        set_window(field_98.field_4[i], NO_TIP);
    }
    empty_tips(field_98);
}

Class_0073c5d0 *Class_007343b0::FUN_004f4bb0(int *id, int *index)
{
    if (field_94 && field_90 && field_94->current() &&
        field_94->current()->FUN_00404110() == 8) {
        int y = DAT_00a3d534 / 8;
        int x = DAT_00a3d530 / 8;
        if (is_in(FUN_006676d0(), x, y)) {
            ((Class_00734448 *)field_94->current())->FUN_004f6220(id, index);
            return (Class_0073c5d0 *)field_94->current();
        }
    }
    *id = -1;
    *index = -1;
    return 0;
}

// --- the page of what a building makes --------------------------------------

Class_00734448 *Class_00734448::FUN_004f4ca0(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_words(field_288);
    destroy_words(field_274);
    destroy_words(field_260);
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00734448::FUN_004f5470()
{
    return 8;
}

STATIC_TEXT(DAT_00780e8c, FUN_004f58a0)
extern "C" BYTE DAT_00780e90;

// How many of a record are asked for, as text: with the queue made over and
// over, those next in it and those in all of it
__forceinline void Class_00734448::count_text(LSType_00715ff0 &text, int next, int all)
{
    if (next <= 0 && (!field_29c || all <= 0))
        empty_text(text);
    else if (field_29c)
        LS_00408f00(&text, L"%d/%d", next, all);
    else
        LS_00408f00(&text, L"%d", next);
}

void Class_00734448::FUN_004f5480()
{
    if (field_244 != DAT_0078144c) {
        field_244 = DAT_0078144c;
        FUN_004e6810();
    }
    if (field_248 != DAT_00781450) {
        field_248 = DAT_00781450;
        FUN_004e8a80();
    }
    Text limit;
    if (!limit.field_0->field_8)
        look_up_text(&limit, "translateUnitLimitReached");
    if (!DAT_00780ed4)
        return;
    int made = DAT_00780ed4->FUN_0042ee30();
    int state = DAT_00780ed4->field_150;
    if (state != 1 || field_2a0 != made) {
        if (field_14c != -1 && field_2ac) {
            field_2ac = 0;
            FUN_004ec280(field_14c, TEMPORARY(Text()));
        }
        FUN_004ed0d0();
    }
    field_2a0 = made;
    if (state == 1 && made != -1) {
        if (field_14c == -1) {
            int index = field_260.index_of(made);
            if (index != -1) {
                field_2a4 = DAT_00780ed4->FUN_0042ee40();
                field_2a8 = DAT_00780ed4->FUN_0042ee60();
                FUN_004eccd0(index, field_2a4, field_2a4 - field_2a8);
                field_2ac = DAT_00780ed4->FUN_0042ee80();
                if (field_2ac)
                    FUN_004ec280(index, &limit);
            }
        } else {
            int done = DAT_00780ed4->FUN_0042ee60();
            int all = DAT_00780ed4->FUN_0042ee40();
            if (done != field_2a8 || all != field_2a4) {
                field_2a8 = done;
                if (all != field_2a4) {
                    field_2a4 = all;
                    field_150 = all;
                    field_154 = all - done;
                    if (field_220) {
                        field_220->FUN_00630c60(0, all);
                        field_220->FUN_00630d40(field_154);
                    }
                } else {
                    field_154 = field_2a4 - done;
                    if (field_220)
                        field_220->FUN_00630d40(field_154);
                }
            }
            int held = DAT_00780ed4->FUN_0042ee80();
            if (held != field_2ac) {
                field_2ac = held;
                if (field_14c != -1)
                    FUN_004ec280(field_14c, held ? &limit : TEMPORARY(Text()));
            }
        }
    }
    int was = field_29c;
    field_29c = DAT_00780ed4->FUN_0042ed10();
    int changed = 0;
    if (field_29c != was)
        changed = 1;
    for (int i = 0, count = field_260.field_8; i < count; i++) {
        int next = DAT_00780ed4->FUN_0042edb0(field_260.field_4[i]);
        int all = DAT_00780ed4->FUN_0042ee00(field_260.field_4[i]);
        if (next != field_274.field_4[i] || field_29c && all != field_288.field_4[i] ||
            changed) {
            START_STATIC(DAT_00780e8c, DAT_00780e90, 1, FUN_004f58a0)
            field_274.field_4[i] = next;
            field_288.field_4[i] = all;
            count_text(DAT_00780e8c, next, all);
            FUN_004ec680(i, &DAT_00780e8c);
        }
    }
}

STATIC_TEXT(DAT_00780e84, FUN_004f60f0)
STATIC_TEXT(DAT_00780e80, FUN_004f60c0)
STATIC_TEXT(DAT_00780e7c, FUN_004f6090)
STATIC_TEXT(DAT_00780e78, FUN_004f6060)
STATIC_TEXT(DAT_00780e74, FUN_004f6030)
STATIC_TEXT(DAT_00780e70, FUN_004f6000)
STATIC_TEXT(DAT_00780e6c, FUN_004f5fd0)
extern "C" BYTE DAT_00780e88;

// The records the building makes: of the first kind and the second in one
// of kind 0x21, of the third in one of kind 7, the first in one of kind 6
void Class_00734448::FUN_004f58d0()
{
    START_STATIC(DAT_00780e84, DAT_00780e88, 1, FUN_004f60f0)
    START_STATIC(DAT_00780e80, DAT_00780e88, 2, FUN_004f60c0)
    START_STATIC(DAT_00780e7c, DAT_00780e88, 4, FUN_004f6090)
    START_STATIC(DAT_00780e78, DAT_00780e88, 8, FUN_004f6060)
    START_STATIC(DAT_00780e74, DAT_00780e88, 0x10, FUN_004f6030)
    Class_00731034 *groups = DAT_00767a68->FUN_00490ce0();
    if (!DAT_00780e74.field_0->field_8)
        look_up_text(&DAT_00780e74, "translateUnitLimitReached");
    field_23c = field_238;
    FUN_004e86a0();
    field_260.clear();
    field_274.clear();
    field_288.clear();
    field_2a0 = -1;
    field_2ac = 0;
    if (!DAT_00780ed4)
        return;
    int place = DAT_00767a68->FUN_00490cf0(DAT_00780ed4);
    Class_00735110 *own;
    Class_00735110 *more;
    unsigned kind = DAT_00780ed4->field_10[31];
    if (kind == 0x21) {
        own = &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[0];
        more = &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[1];
    } else {
        if (kind == 7)
            own = &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[2];
        else if (kind == 6)
            own = &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[0];
        else
            own = &DAT_00767a68->FUN_0047e0a0()->field_8->field_58->field_260[1];
        more = 0;
    }
    field_29c = DAT_00780ed4->FUN_0042ed10();
    int first = 0;
    int last = 0;
    do {
        Class_00735110 *records;
        if (!first) {
            first = 1;
            records = own;
        } else {
            if (!more)
                break;
            records = more;
            last = 1;
        }
        for (int i = 0, count = records->field_8; i < count; i++) {
            if (!(field_25c & records->field_4[i].field_c))
                continue;
            int id = records->field_4[i].field_4;
            int next = DAT_00780ed4->FUN_0042edb0(id);
            int all = DAT_00780ed4->FUN_0042ee00(id);
            field_260.add(id);
            field_274.add(next);
            field_288.add(all);
            share_text(DAT_00780e84, records->field_4[i].field_4c);
            if (place != -1) {
                int group = DAT_00767a68->FUN_00490d20(id, &groups->field_4[place]);
                if (group != -1) {
                    START_STATIC(DAT_00780e70, DAT_00780e88, 0x20, FUN_004f6000)
                    START_STATIC(DAT_00780e6c, DAT_00780e88, 0x40, FUN_004f5fd0)
                    if (!DAT_00780e70.field_0->field_8)
                        look_up_text(&DAT_00780e70, "translateNewUnitGroupFormat");
                    LS_00408f00(&DAT_00780e6c, DAT_00780e70.field_0->field_c,
                                 groups->field_4[place].field_4.field_4[group].field_4 + 1);
                    LSType_00715ff0 &name = DAT_00780e84;
                    name.append('\n');
                    name.append(DAT_00780e6c.field_0->field_c);
                }
            }
            LS_00408f00(&DAT_00780e80, L"%d", records->field_4[i].field_14);
            count_text(DAT_00780e7c, next, all);
            int making = DAT_00780ed4->FUN_0042ee30() == id && DAT_00780ed4->field_150 == 1;
            if (making && DAT_00780ed4->FUN_0042ee80()) {
                field_2ac = 1;
                share_text(DAT_00780e78, DAT_00780e74);
            } else
                empty_text(DAT_00780e78);
            FUN_004ea200(&DAT_00780e84, &DAT_00780e80, &DAT_00780e7c, &DAT_00780e78, -1, -1);
            if (making) {
                field_2a0 = id;
                field_2a4 = DAT_00780ed4->FUN_0042ee40();
                field_2a8 = DAT_00780ed4->FUN_0042ee60();
                FUN_004eccd0(field_260.field_8 - 1, field_2a4, field_2a4 - field_2a8);
            }
        }
    } while (!last);
    FUN_004e7800();
}

int Class_00734448::FUN_004f6120(int index, int twice)
{
    if (!twice && index < field_260.field_8)
        DAT_00767a68->FUN_0048d450(field_260.field_4[index], 1);
    return 1;
}

int Class_00734448::FUN_004f6160(int index)
{
    if (index < field_260.field_8) {
        DAT_00767a68->FUN_0048d450(field_260.field_4[index], 0);
        if (field_274.field_4[index] > 0 ||
            field_29c && index < field_288.field_8 && field_288.field_4[index] > 0)
            return 1;
    }
    return 0;
}

float Class_00734448::FUN_004f61d0(int)
{
    return DAT_00733cbc;
}

const Type_004e4970 *Class_00734448::FUN_004f61e0(int index, Class_0073ae94 **meshes)
{
    if (DAT_00780ed4) {
        Class_00732cc0 *record = DAT_00780ed4->FUN_0042ec60(field_260.field_4[index]);
        if (record)
            return FUN_004e47c0(record, meshes, 1);
    }
    return 0;
}

int Class_00734448::FUN_004f6220(int *id, int *index)
{
    int x = DAT_00a3d530 / 8;
    int y = DAT_00a3d534 / 8;
    for (int i = 0; i < field_194.field_8; i++) {
        const RECT *where = &field_194.field_4[i]->field_20;
        POINT mouse = {x, y};
        if (PtInRect(where, mouse)) {
            if (field_238 + i < field_260.field_8) {
                *id = field_260.field_4[field_238 + i];
                *index = field_238 + i;
                return *id;
            }
            *id = -1;
            *index = -1;
            return -1;
        }
    }
    *id = -1;
    *index = -1;
    return -1;
}

// --- the pages of what an object can build ----------------------------------

Class_00734550 *Class_00734550::FUN_004f65a0(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_words(field_260);
    FUN_004e52a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The commands a unit can be given that build: the ones after the buildings
extern "C" WORD DAT_00746684[8];

// The pages' names, long and short
STATIC_TEXT(DAT_00780e54, FUN_004f6c10)
STATIC_TEXT(DAT_00780e50, FUN_004f6be0)
STATIC_TEXT(DAT_00780e4c, FUN_004f6bb0)
STATIC_TEXT(DAT_00780e48, FUN_004f6b80)
STATIC_TEXT(DAT_00780e44, FUN_004f6b50)
STATIC_TEXT(DAT_00780e40, FUN_004f6b20)
STATIC_TEXT(DAT_00780e3c, FUN_004f6af0)
STATIC_TEXT(DAT_00780e38, FUN_004f6ac0)
extern "C" BYTE DAT_00780e58;

// Which of the eight the commands of what's selected have, and how many
__forceinline void Class_00734550::count_commands()
{
    Class_00731024 *commands = DAT_00767a68->FUN_0048de70();
    field_278 = 0;
    int found = 0;
    for (int i = 0, count = commands->field_8; i < count; i++)
        for (int j = 0; j < 8; j++)
            if (commands->field_4[i].field_0 == DAT_00746684[j]) {
                found++;
                field_278 |= 1 << j;
                break;
            }
    field_274 = found;
}

int Class_00734550::FUN_004f6600(Class_0073b520 *tabs, int index, int sort, int counted)
{
    LSType_00715ff0 name;
    LSType_00715ff0 name_short;
    name.init();
    name_short.init();
    switch (sort) {
    case 0:
        START_STATIC(DAT_00780e54, DAT_00780e58, 1, FUN_004f6c10)
        START_STATIC(DAT_00780e50, DAT_00780e58, 2, FUN_004f6be0)
        if (!DAT_00780e54.field_0->field_8) {
            look_up_text(&DAT_00780e54, "translateTabBuildingsProductionLong");
            look_up_text(&DAT_00780e50, "translateTabBuildingsProductionShort");
        }
        share_text(name, DAT_00780e54);
        share_text(name_short, DAT_00780e50);
        break;
    case 1:
        START_STATIC(DAT_00780e4c, DAT_00780e58, 4, FUN_004f6bb0)
        START_STATIC(DAT_00780e48, DAT_00780e58, 8, FUN_004f6b80)
        if (!DAT_00780e4c.field_0->field_8) {
            look_up_text(&DAT_00780e4c, "translateTabBuildingsEconomyLong");
            look_up_text(&DAT_00780e48, "translateTabBuildingsEconomyShort");
        }
        share_text(name, DAT_00780e4c);
        share_text(name_short, DAT_00780e48);
        break;
    case 2:
        START_STATIC(DAT_00780e44, DAT_00780e58, 0x10, FUN_004f6b50)
        START_STATIC(DAT_00780e40, DAT_00780e58, 0x20, FUN_004f6b20)
        if (!DAT_00780e44.field_0->field_8) {
            look_up_text(&DAT_00780e44, "translateTabBuildingsDefenseLong");
            look_up_text(&DAT_00780e40, "translateTabBuildingsDefenseShort");
        }
        share_text(name, DAT_00780e44);
        share_text(name_short, DAT_00780e40);
        break;
    case 3:
        START_STATIC(DAT_00780e3c, DAT_00780e58, 0x40, FUN_004f6af0)
        START_STATIC(DAT_00780e38, DAT_00780e58, 0x80, FUN_004f6ac0)
        if (!DAT_00780e3c.field_0->field_8) {
            look_up_text(&DAT_00780e3c, "translateTabBuildingsOtherLong");
            look_up_text(&DAT_00780e38, "translateTabBuildingsOtherShort");
        }
        share_text(name, DAT_00780e3c);
        share_text(name_short, DAT_00780e38);
        break;
    }
    if (counted)
        count_commands();
    else
        field_274 = 0;
    int made = FUN_004e5550(tabs, index, &name, &name_short);
    field_25c = sort;
    FUN_004f6c50();
    name_short.release();
    name_short.field_0 = 0;
    name.release();
    return made;
}

int Class_00734550::FUN_004f6c40()
{
    return 9;
}

STATIC_TEXT(DAT_00780e30, FUN_004f7140)
STATIC_TEXT(DAT_00780e2c, FUN_004f7110)
extern "C" BYTE DAT_00780e34;

int Class_00734550::FUN_004f7170(int index, int twice)
{
    if (index < field_260.field_8)
        DAT_00767a68->FUN_0048c550(field_260.field_4[index]);
    else if (index < field_274 + field_260.field_8) {
        int item;
        int n = -1;
        for (item = 0; item < 8; item++) {
            if (field_278 & 1 << item)
                n++;
            if (n == index - field_260.field_8)
                break;
        }
        if (item < 8) {
            Class_00731024 *commands = DAT_00767a68->FUN_0048de70();
            int command = commands->FUN_00477e00(DAT_00746684[item]);
            if (command != -1)
                DAT_00767a68->FUN_0048c900(&commands->field_4[command], command);
        }
    }
    return 1;
}

// Whether the level's +0x58 is 1
static __forceinline int level_kind_is_one()
{
    if (DAT_00767a68)
        return DAT_00767a68->FUN_0047e0a0()->FUN_004c82b0()->field_48.field_14 == 1;
    return 0;
}

void Class_00734550::FUN_004f6c50()
{
    START_STATIC(DAT_00780e30, DAT_00780e34, 1, FUN_004f7140)
    START_STATIC(DAT_00780e2c, DAT_00780e34, 2, FUN_004f7110)
    field_23c = field_238;
    FUN_004e86a0();
    field_260.clear();
    Class_0072cd70 *buildings = DAT_00767a68->FUN_0047e0a0()->FUN_004cf900();
    int count = buildings->field_8;
    for (int i = 0; i < count; i++) {
        Type_00550230 *values = values_of(buildings->field_4[i]);
        if ((int)values[33].word == field_25c &&
            (values[31].word != 7 ||
             level_kind_is_one())) {
            field_260.add(buildings->field_4[i]);
            int cost = values[4].word;
            if (values[31].word == 0x19) {
                int id = buildings->field_4[i];
                cost += values_of((id & 0xffff0000) + ((id & 0xffff) == 0))[4].word;
            }
            LS_00408f00(&DAT_00780e2c, L"%d", cost);
            name_of(buildings->field_4[i], DAT_00780e30);
            FUN_004ea200(&DAT_00780e30, &DAT_00780e2c, TEMPORARY(Text()), TEMPORARY(Text()), -1, -1);
        }
    }
    for (int j = 0; j < field_274; j++) {
        FUN_004f72a0(j, &DAT_00780e30, &DAT_00780e2c);
        FUN_004ea200(&DAT_00780e30, &DAT_00780e2c, TEMPORARY(Text()), TEMPORARY(Text()), -1, -1);
    }
    FUN_004e7800();
}

float Class_00734550::FUN_004f7230(int)
{
    return DAT_00733cc8;
}

const Type_004e4970 *Class_00734550::FUN_004f7240(int index, Class_0073ae94 **meshes)
{
    if (index < field_260.field_8)
        return FUN_004e4bd0(field_260.field_4[index], meshes, 1);
    if (index < field_274 + field_260.field_8) {
        const Type_004e4970 *look = 0;
        FUN_004f74e0(index - field_260.field_8, meshes, &look);
        return look;
    }
    return 0;
}

void Class_00734550::FUN_004f74e0(int index, Class_0073ae94 **meshes, const Type_004e4970 **look)
{
    int n = -1;
    int i;
    for (i = 0; i < 8; i++) {
        if (field_278 & 1 << i)
            n++;
        if (n == index)
            break;
    }
    if (i < 8) {
        Type_00550230 *values = values_of(DAT_00767ac0.FUN_004ba710(8));
        if (values[i].text)
            set_mesh(meshes[0], FUN_005ef7a0(values[i].text));
        for (int j = 0; j < 8; j++)
            clear_mesh(meshes[1 + j]);
        *look = (const Type_004e4970 *)values_of((DAT_00746568 & 0xffff0000) +
                                                 values[8 + i].word);
    } else {
        *look = 0;
        for (int j = 0; j < 9; j++)
            clear_mesh(meshes[j]);
    }
}
