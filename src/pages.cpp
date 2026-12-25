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
#include "buildingkind.h"
#include "gamestate.h"
#include "objectkind.h"

// The null object this file's slots are set to: 0, in .rdata
static CountedObject *const DAT_00733cb0 = 0;
// The object the first page shows, held
extern "C" CountedObject *g_selected_object;
// Which panels are shown: bit 4 the game's pages, 5 the labs' and factories'
extern "C" unsigned g_panels_shown;
extern "C" int g_game_state;            // the game's state (src/natives_player.cpp)
extern "C" float g_screen_scale;        // the interface's scale
class CommandType;
extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0

// A tip, or a mesh, let go of and its slot set to nothing
#define NO_TIP ((ControlTip *)0)
static __forceinline void set_mesh(Mesh *&slot, Mesh *mesh)
{
    if (slot)
        slot->release_reference();
    slot = mesh;
}
static __forceinline void clear_mesh(Mesh *&slot)
{
    Mesh *none = 0;
    set_mesh(slot, none);
}

// MFC's DestructElements for tips, and for meshes
static __forceinline void destruct_tips(ControlTip **tips, int count)
{
    for (; count; count--, tips++)
        if (*tips)
            (*tips)->give_up();
}

// Every tip let go of; closed first
static __forceinline void empty_tips(Tips &tips)
{
    if (tips.count > 0) {
        destruct_tips(tips.elements, tips.count);
        tips.count = 0;
    }
}
static __forceinline void close_tips(Tips &tips)
{
    int count = tips.count;
    for (int i = 0; i < count; i++) {
        if (tips.elements[i] && tips.elements[i]->FUN_00546c50_s3())
            tips.elements[i]->FUN_0063aa60();
        set_window(tips.elements[i], NO_TIP);
    }
    empty_tips(tips);
}

// The same where the game calls the release
static __forceinline void set_window_called(ControlTip *&slot, ControlTip *window)
{
    if (slot)
        slot->release_reference();
    slot = window;
}
static __forceinline void destruct_tips_called(ControlTip **tips, int count)
{
    for (; count; count--, tips++)
        ((HeldReference *)tips)->deleting_destructor(0);
}
static __forceinline void empty_tips_called(Tips &tips)
{
    if (tips.count > 0) {
        destruct_tips_called(tips.elements, tips.count);
        tips.count = 0;
    }
}
// The array's destructor
static __forceinline void destroy_tips(Tips &tips)
{
    set_vftable(&tips, &Class_00733d90::vftable);
    if (tips.elements) {
        destruct_tips_called(tips.elements, tips.count);
        deallocate(tips.elements);
        tips.elements = 0;
    }
    set_vftable(&tips, &ArrayRoot::vftable);
}

static __forceinline void set_vehicle2(CountedObject *&slot, CountedObject *vehicle)
{
    CountedObject *old = slot;
    slot = vehicle;
    if (vehicle)
        vehicle->references++;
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
            field_0->references++;
        if (old)
            old->give_up();
    }

    T *field_0;
};

// --- the pages' texts -------------------------------------------------------

// A string let go of, its count read again after it's written
static __forceinline void drop_text(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer) {
        buffer->references--;
        if (!*(volatile unsigned *)&buffer->references)
            deallocate(buffer);
    }
}

// A string shared with another
static __forceinline void share_text(WideText &to, const WideText &from)
{
    drop_text(to);
    to.buffer = from.buffer;
    to.buffer->references++;
}

// And with a new empty one
static __forceinline void empty_text(WideText &text)
{
    WideText empty;
    empty.init();
    share_text(text, empty);
    empty.release();
}

// An entry's name in the language table, by its id, or an empty text
static __forceinline void name_of(int id, WideText &name)
{
    if ((id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
        ByteText key;
        key.make("translate");
        key.append(g_parameters.groups.elements[id >> 16].entries[id & 0xffff].field_4);
        const char *text = key.buffer->text;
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

SelectionPage *SelectionPage::FUN_004d3550(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void SelectionPage::FUN_004d95a0(int a, int most, int b, int most_b)
{
    if (field_c4 && most > 0)
        field_c4->set_value(a * 100 / most);
    if (field_c8 && most > 0)
        field_c8->set_value(a * 100 / most);
    // The first bar alone, or its other one beside the second
    if (field_cc) {
        if (most_b > 0) {
            if (!field_cc->visible()) {
                field_cc->set_shown(5);
                if (field_c4)
                    field_c4->set_shown(0);
                if (field_c8)
                    field_c8->set_shown(5);
            }
            field_cc->set_value(b * 100 / most_b);
        } else if (field_cc->visible()) {
            field_cc->set_shown(0);
            if (field_c4)
                field_c4->set_shown(5);
            if (field_c8)
                field_c8->set_shown(0);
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
void SelectionPage::FUN_004d9ad0(CountedObject *object)
{
    Building *shown = (Building *)object;
    Mesh *meshes[9];
    memset(meshes, 0, sizeof meshes);
    const Type_004e4970 *look = 0;
    if (DAT_00746570) {
        if (IS_A(shown, OBJECT_UNIT_LIST))
            look = FUN_004e4970(shown, meshes, 1);
        else if (IS_A(shown, OBJECT_BUILDING)
            && shown->building_kind == BUILDING_COPULA) {
            if (shown->field_238 && shown->field_238->entry_id != -1)
                look = FUN_004e4bd0(shown->field_238->entry_id, meshes, 1);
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
        field_94->FUN_0062ed00(IS_A(shown, OBJECT_UNIT_LIST)
            ? DAT_00733cb8 : DAT_00733cb4, 0.0f, 0.0f);
    Mesh **mesh = &meshes[9];
    for (int i = 9; i; i--)
        if (*--mesh)
            (*mesh)->release_reference();
}

void SelectionPage::FUN_004da730(MapObject *object, BYTE what)
{
    if (object && g_selected_object == object && (what == 1 || what == 2) &&
        (shown_kind == 1 || shown_kind == 3 || shown_kind == 4)) {
        FUN_004d9ad0(g_selected_object);
        FUN_004d7990(g_selected_object);
    }
}

void SelectionPage::FUN_004e2a90()
{
    shown_kind = 0;
    clear(g_selected_object, DAT_00733cb0);
}

void SelectionPage::FUN_004e2ae0(int set)
{
    if (DAT_00746574) {
        field_114->set_checked(set);
        if (set)
            field_118->set_checked(0);
    }
}

void SelectionPage::FUN_004e2b20(int set)
{
    if (DAT_00746574) {
        field_118->set_checked(set);
        if (set)
            field_114->set_checked(0);
    }
}

void SelectionPage::FUN_004e3240(int leaving, int entering)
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

void SelectionPage::FUN_004e3320(int on)
{
    turn_tips(on);
}

void SelectionPage::FUN_004e3360(int command)
{
    if (field_1f0 && command < field_1f0->count) {
        MenuCommand *given = &field_1f0->elements[command];
        if (FUN_00458a60(given->command_type))
            g_interface->FUN_0048c900(given, command);
    }
}

void SelectionPage::FUN_004e33b0()
{
    int count = field_134.count;
    for (int i = 0; i < count; i++)
        field_134.elements[i]->close();
    field_134.clear();
    close_tips(field_14c);
    field_160.clear();
    field_174.empty();
    field_188.clear();
}

void SelectionPage::FUN_004e3500(int on)
{
    turn_picture_tip(on);
}

void SelectionPage::FUN_004e3910(int on)
{
    turn_bars_tips(on);
}

void SelectionPage::FUN_004e3c90()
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

void SelectionPage::FUN_004e3d80()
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

void SelectionPage::FUN_004e3e70(int on)
{
    enable_back(on);
}

void SelectionPage::FUN_004e3eb0(int on)
{
    enable_forward(on);
}

void SelectionPage::FUN_004e3ef0()
{
    enable_arrows();
}

// --- the items' meshes ------------------------------------------------------

// An entry's values, by its id
static __forceinline ParameterValue *values_of(int id)
{
    return g_parameters.groups.elements[id >> 16].entry((WORD)id)->values;
}
// How a picture is looked at: an entry of one of two groups, by its number
#define look_of(number, page)                                                 \
    ((const Type_004e4970 *)values_of(page ? (DAT_00746568 & 0xffff0000) + (number)    \
                                           : (DAT_0074656c & 0xffff0000) + (number)))

// A mesh a slot shares with an object
static __forceinline void share_mesh(Mesh *&slot, Mesh *mesh)
{
    Mesh *old = slot;
    slot = mesh;
    if (mesh)
        mesh->references++;
    if (old)
        old->release_reference();
}

// An object's meshes: its own, and for each of its four places the mesh of
// what's in it and of what that holds
extern "C" const Type_004e4970 *__stdcall FUN_004e4970(MapObject *object,
                                                        Mesh **meshes, int page)
{
    const Type_004e4970 *look = look_of(object->entry_values[3], page);
    share_mesh(meshes[0], object->mesh);
    if (IS_A(object, OBJECT_ACTIVE)) {
        for (int i = 0; i < 4; i++) {
            MapObject *part = (MapObject *)object->child(i);
            if (part) {
                if ((part->class_bits() & 0x1002) == 0x1002) {
                    Class_0073832c *mount = (Class_0073832c *)part;
                    int first = mount->FUN_00550f10();
                    int second = mount->FUN_00550f50();
                    if (first != -1)
                        set_mesh(meshes[1 + i], load_mesh(values_of(first)[1].text));
                    else
                        clear_mesh(meshes[1 + i]);
                    if (second != -1)
                        set_mesh(meshes[5 + i], load_mesh(values_of(second)[1].text));
                    else
                        clear_mesh(meshes[5 + i]);
                } else {
                    share_mesh(meshes[1 + i], part->mesh);
                    if (part->child(0))
                        share_mesh(meshes[5 + i],
                                   ((MapObject *)part->child(0))->mesh);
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
extern "C" const Type_004e4970 *__stdcall FUN_004e47c0(const ProductionRecord *record,
                                                        Mesh **meshes, int page)
{
    if (record->product != -1) {
        ParameterValue *values = values_of(record->product);
        const Type_004e4970 *look = look_of(values[3].word, page);
        Mesh *mesh = load_mesh(values[1].text);
        if (!mesh)
            return look;
        set_mesh(meshes[0], mesh);
        for (int i = 0; i < 4; i++) {
            if (record->places[i].equipment != -1) {
                mesh = load_mesh(values_of(record->places[i].equipment)[1].text);
                if (!mesh)
                    return look;
                set_mesh(meshes[1 + i], mesh);
            } else
                clear_mesh(meshes[1 + i]);
            if (record->places[i].entry_in_equipment != -1) {
                mesh = load_mesh(values_of(record->places[i].entry_in_equipment)[1].text);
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
    int now = g_interface->get_part()->player->research->FUN_0052c0d0(id);
    return now != -1 ? now : id;
}

// An entry's: a building's four more by its values 35, 37, 39 and 41
extern "C" const Type_004e4970 *__stdcall FUN_004e4bd0(int id, Mesh **meshes, int page)
{
    Mesh *part;
    ParameterValue *values = values_of(id);
    const Type_004e4970 *look = look_of(values[3].word, page);
    Mesh *mesh = load_mesh(values[1].text);
    if (!mesh)
        return look;
    set_mesh(meshes[0], mesh);
    if ((values[0].word & OBJECT_BUILDING) == OBJECT_BUILDING) {
        if (values[35].word != -1) {
            part = load_mesh(values_of(newest(values[35].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[1], part);
        } else
            clear_mesh(meshes[1]);
        if (values[37].word != -1) {
            part = load_mesh(values_of(newest(values[37].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[2], part);
        } else
            clear_mesh(meshes[2]);
        if (values[39].word != -1) {
            part = load_mesh(values_of(newest(values[39].word))[1].text);
            if (!part)
                return look;
            set_mesh(meshes[3], part);
        } else
            clear_mesh(meshes[3]);
        if (values[41].word != -1) {
            part = load_mesh(values_of(newest(values[41].word))[1].text);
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
extern "C" const Type_004e4970 *__stdcall FUN_004e4e50(int id, Mesh **meshes, int page)
{
    ParameterValue *values = values_of(id);
    const Type_004e4970 *look = look_of(values[4].word, page);
    if (values[3].text) {
        Mesh *mesh = load_mesh(values[3].text);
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
extern "C" const Type_004e4970 *__stdcall FUN_004e4f30(int number, Mesh **meshes,
                                                        int page)
{
    ParameterValue *values = g_parameters.FUN_004ba750(number);
    const Type_004e4970 *look = look_of(values[1].word, page);
    Mesh *mesh = load_mesh(values[0].text);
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
extern "C" const Type_004e4970 *__stdcall FUN_004e4970(MapObject *object,
                                                        Mesh **meshes, int page);

// How fast the pages' meshes turn

// The keyboard, by key (DirectInput's codes): bit 7 while it's down
extern "C" BYTE DAT_00a3d43d;           // control,
extern "C" BYTE DAT_00a3d4bd;           // the right one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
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
static __forceinline void construct_words(PageArray<int, NumberArray> &words)
{
    words.elements = 0;
    words.count = words.room = words.grow_by = 0;
    set_vftable(&words, &NumberArray::vftable);
}
static __forceinline void destroy_words(PageArray<int, NumberArray> &words)
{
    set_vftable(&words, &Class_0072b6b0::vftable);
    if (words.elements) {
        words.destruct(words.elements, words.count);
        deallocate(words.elements);
        words.elements = 0;
    }
    set_vftable(&words, &ArrayRoot::vftable);
}
// Objects let go of, the array's room kept
static __forceinline void destruct_objects(CountedObject **objects, int count)
{
    for (; count; count--, objects++)
        if (*objects)
            (*objects)->give_up();
}
static __forceinline void empty_objects_called(ObjectArray &objects)
{
    if (objects.count > 0) {
        Type_00404820 *gone = (Type_00404820 *)objects.elements;
        for (int count = objects.count; count; count--, gone++)
            gone->FUN_00404820(0);
        objects.count = 0;
    }
}
static __forceinline void empty_objects(ObjectArray &objects)
{
    if (objects.count > 0) {
        destruct_objects(objects.elements, objects.count);
        objects.count = 0;
    }
}

// How many of a building the player has ordered in the level: the vehicles'
// orders (Class_00730a68) hold them too
static __forceinline int ordered(int id)
{
    int count = 0;
    PlayerPart *part = g_interface->get_part();
    Class_00730a68 *orders = &part->player->ordered_vehicles;
    for (int i = 0; i < orders->count; i++)
        if (orders->elements[i].command && orders->elements[i].command->field_1c == id
            && orders->elements[i].field_8 == part)
            count++;
    return count;
}

// --- the pages of items -----------------------------------------------------

ItemPage *ItemPage::construct()
{
    FUN_0063a450();
    items_place.left = 0;
    items_place.top = 0;
    items_place.right = 0;
    items_place.bottom = 0;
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
    item_buttons.construct();
    item_names.construct();
    field_1bc.construct();
    field_1d0.construct();
    item_tips.construct();
    field_1f8.construct();
    field_20c.construct();
    set_vftable(this, &vftable);
    field_14c = -1;
    field_220 = 0;
    field_224 = -1;
    field_98 = 0;
    field_9c = 0;
    field_244 = DAT_0078144c;
    field_248 = g_items_have_tips;
    field_250 = 0;
    field_24c = 0;
    return this;
}

void ItemPage::destruct()
{
    set_vftable(this, &vftable);
    Tips *tips = &item_tips;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (item_tips.elements[i] && item_tips.elements[i]->FUN_00546c50_s3())
            item_tips.elements[i]->FUN_0063aa60();
        set_window_called(item_tips.elements[i], NO_TIP);
    }
    empty_tips_called(item_tips);
    field_20c.destroy();
    field_1f8.destroy();
    destroy_tips(item_tips);
    field_1d0.destroy();
    field_1bc.destroy();
    item_names.destroy();
    item_buttons.destroy();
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
    Dialog::destruct();
}

ItemPage *ItemPage::FUN_004e5270(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ItemPage::FUN_004e6000(int x, int y, unsigned keys)
{
    if (keys & MK_RBUTTON) {
        if (!field_24c) {
            field_24c = 1;
            field_254 = x;
            field_258 = y;
        } else if (!field_250) {
            int down = size_of(field_258 - y);
            int across = size_of(field_254 - x);
            if (length_of(across, down) >= (int)(g_screen_scale * 5.0f))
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

void ItemPage::FUN_004e6260(int leaving, int entering)
{
    if (g_items_have_tips) {
        if (leaving) {
            if (!entering)
                turn_tips(0);
        } else if (entering)
            turn_tips(1);
    }
}

void ItemPage::FUN_004e62e0()
{
    if (g_items_have_tips) {
        if (field_98) {
            if (g_panels_shown & 0x10)
                FUN_004ed490();
            else {
                int count = item_tips.count;
                for (int i = 0; i < count; i++) {
                    if (item_tips.elements[i] && item_tips.elements[i]->FUN_00546c50_s3())
                        item_tips.elements[i]->FUN_0063aa60();
                    set_window(item_tips.elements[i], NO_TIP);
                }
                empty_tips(item_tips);
            }
        } else if (field_9c) {
            if (g_panels_shown & 0x20)
                FUN_004ed490();
            else {
                int count = item_tips.count;
                for (int i = 0; i < count; i++) {
                    if (item_tips.elements[i] && item_tips.elements[i]->FUN_00546c50_s3())
                        item_tips.elements[i]->FUN_0063aa60();
                    set_window(item_tips.elements[i], NO_TIP);
                }
                empty_tips(item_tips);
            }
        }
    }
}

void ItemPage::FUN_004e64d0()
{
    int next;
    int index = tabs()->page_index;
    if (index < tabs()->labels.count - 1)
        next = tabs()->page_index + 1;
    else if (tabs()->labels.count > 0)
        next = 0;
    else
        next = -1;
    if (next == -1)
        return;
    if (tabs()->page_index != -1 && tabs()->page_index != next) {
        if (tabs()->current()->class_bits() == 1)
            ((SelectionPage *)tabs()->current())->turn_all_tips(0);
        else
            ((ItemPage *)tabs()->current())->FUN_004e6260(1, 0);
        if (tabs()->page(next)) {
            if (tabs()->page(next)->class_bits() == 1) {
                SelectionPage *page = (SelectionPage *)tabs()->page(next);
                page->FUN_004e3320(1);
                page->FUN_004e3500(1);
                page->FUN_004e3910(1);
            } else
                ((ItemPage *)tabs()->page(next))->FUN_004e6260(0, 1);
        }
    }
    ((TabControl *)parent())->FUN_00639e80(next);
}

void ItemPage::FUN_004e66a0(int on)
{
    enable_back(on);
}

void ItemPage::FUN_004e66e0(int on)
{
    enable_forward(on);
}

void ItemPage::FUN_004e6720()
{
    enable_arrows();
}

void ItemPage::FUN_004e6810()
{
    field_a0->enable(1);
    field_a4->enable(1);
    if (!DAT_0078144c) {
        field_a0->set_shown(5);
        field_a4->set_shown(5);
    }
    enable_arrows();
}

void ItemPage::FUN_004e6930(int page)
{
    back(page);
}

void ItemPage::FUN_004e6a60(int page)
{
    if (item_count - first_item > items_shown) {
        if (page) {
            if (item_count - first_item - items_shown <= items_shown) {
                first_item = item_count - items_shown;
                if (first_item < 0)
                    first_item = 0;
            } else
                first_item += items_shown;
        } else
            first_item++;
        FUN_004e6bb0();
    }
    enable_arrows();
}

void ItemPage::FUN_004e8560(int first)
{
    if (item_count - first <= items_shown) {
        first_item = item_count - items_shown;
        if (first_item < 0)
            first_item = 0;
    } else
        first_item = first;
    if (item_count > items_shown)
        FUN_004e6bb0();
    enable_arrows();
}

void ItemPage::FUN_004e86a0()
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
    if (field_158.count > 0) {
        destruct_meshes(field_158.elements, field_158.count);
        field_158.count = 0;
    }
    field_16c.clear();
    field_180.clear();
    item_names.close_all();
    if (FUN_0071f1df_s42())
        field_1bc.close_all();
    if (FUN_0071f1df_s45())
        field_1d0.close_all();
    if (FUN_0071f1df_s58() || FUN_0071f1df_s60())
        field_1f8.close_all();
    if (FUN_0071f1df_s59() || FUN_0071f1df_s61())
        field_20c.close_all();
    close_tips(item_tips);
    if (field_220) {
        field_220->close();
        field_220 = 0;
        field_224 = -1;
    }
    int count = item_buttons.count;
    for (int i = 0; i < count; i++)
        item_buttons.elements[i]->close();
    item_buttons.clear();
    item_count = 0;
    first_item = 0;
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

void ItemPage::FUN_004ed3c0()
{
    Tips *tips = &item_tips;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (item_tips.elements[i] && item_tips.elements[i]->FUN_00546c50_s3())
            item_tips.elements[i]->FUN_0063aa60();
        set_window(item_tips.elements[i], NO_TIP);
    }
    empty_tips(item_tips);
}

void ItemPage::FUN_004edcb0(int index, int value)
{
    if (index < field_124.count) {
        field_124.elements[index] = value;
        if (index >= first_item && index < items_shown + first_item &&
            index - first_item < field_1f8.count) {
            if (value < 0)
                field_1f8.elements[index - first_item]->set_shown(0);
            else {
                if (!field_1f8.elements[index - first_item]->visible())
                    field_1f8.elements[index - first_item]->set_shown(5);
                field_1f8.elements[index - first_item]->set_value(value);
            }
        }
    }
}

void ItemPage::FUN_004edd50(int index, int value)
{
    if (index < field_138.count) {
        field_138.elements[index] = value;
        if (index >= first_item && index < items_shown + first_item &&
            index - first_item < field_20c.count) {
            if (value < 0)
                field_20c.elements[index - first_item]->set_shown(0);
            else {
                if (!field_20c.elements[index - first_item]->visible())
                    field_20c.elements[index - first_item]->set_shown(5);
                field_20c.elements[index - first_item]->set_value(value);
            }
        }
    }
}

Class_00733ed4 *Class_00733ed4::construct()
{
    ItemPage::construct();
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
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_00733ed4::FUN_004edee0(TabControl *tabs, int index)
{
    START_STATIC(DAT_00781090, DAT_00781094, 1, FUN_004edfd0)
    START_STATIC(DAT_0078108c, DAT_00781094, 2, FUN_004edfa0)
    if (!DAT_00781090.buffer->length) {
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
    if (field_248 != g_items_have_tips) {
        field_248 = g_items_have_tips;
        FUN_004e8a80();
    }
    FUN_004ee710();
}

void __stdcall Class_00733ed4::FUN_004ee630(WideText *text, WideText *line)
{
    line->release();
    line->buffer = text->buffer;
    line->buffer->references++;
}

int Class_00733ed4::FUN_004ee660(int index, int twice)
{
    g_interface->FUN_0048c410(field_25c.elements[index]);
    return 1;
}

int Class_00733ed4::FUN_004ee690(int index)
{
    if (field_270.elements[index] > 0) {
        g_interface->FUN_0048e1a0(field_25c.elements[index]);
        return 1;
    }
    return 0;
}

float Class_00733ed4::FUN_004ee6d0(int)
{
    return DAT_00733cc8;
}

const Type_004e4970 *Class_00733ed4::FUN_004ee6e0(int index, Mesh **meshes)
{
    if (index < field_25c.count)
        return FUN_004e4bd0(field_25c.elements[index], meshes, 1);
    return 0;
}

// Each with its cost (value 4; for the kind 0x19, with the other's of the
// group's first two entries) and how many are being built
void Class_00733ed4::FUN_004ee0f0()
{
    field_25c.clear();
    field_25c.copy(g_interface->get_part()->FUN_004cf900());
    field_270.clear();
    START_STATIC(DAT_00781084, DAT_00781088, 1, FUN_004ee600)
    START_STATIC(DAT_00781080, DAT_00781088, 2, FUN_004ee5d0)
    START_STATIC(DAT_0078107c, DAT_00781088, 4, FUN_004ee5a0)
    field_23c = first_item;
    FUN_004e86a0();
    int count = field_25c.count;
    for (int i = 0; i < count; i++) {
        int id = field_25c.elements[i];
        ParameterValue *values = values_of(id);
        int cost = values[4].word;
        if (values[31].word == 0x19)
            cost += values_of((id & 0xffff0000) + ((id & 0xffff) == 0))[4].word;
        format_wide(&DAT_00781084, L"%d", cost);
        int asked = ordered(field_25c.elements[i]);
        field_270.add(asked);
        if (asked > 0)
            format_wide(&DAT_00781080, L"%d", asked);
        else
            empty_text(DAT_00781080);
        name_of(field_25c.elements[i], DAT_0078107c);
        FUN_004ea200(&DAT_0078107c, &DAT_00781084, &DAT_00781080, TEMPORARY(Text()), -1, -1);
    }
    FUN_004e7800();
}

void Class_00733ed4::FUN_004ee710()
{
    START_STATIC(DAT_00781074, DAT_00781078, 1, FUN_004ee850)
    int count = field_25c.count;
    for (int i = 0; i < count; i++) {
        int asked = ordered(field_25c.elements[i]);
        if (asked != field_270.elements[i]) {
            field_270.elements[i] = asked;
            if (asked > 0)
                format_wide(&DAT_00781074, L"%d", asked);
            else
                empty_text(DAT_00781074);
            FUN_004ec680(i, &DAT_00781074);
        }
    }
}

// --- the buildings ----------------------------------------------------------

// The buildings, held, by item
extern "C" ObjectArray DAT_00781060;
STATIC_TEXT(DAT_00781058, FUN_004eeba0)
STATIC_TEXT(DAT_00781054, FUN_004eeb70)
extern "C" BYTE DAT_0078105c;
STATIC_TEXT(DAT_0078104c, FUN_004ef860)
STATIC_TEXT(DAT_00781048, FUN_004ef830)
STATIC_TEXT(DAT_00781044, FUN_004ef800)
extern "C" BYTE DAT_00781050;
extern "C" int DAT_00746590;            // the buildings are numbered
// The player's buildings, by their entries' ids, into an array
extern "C" void __stdcall FUN_004ef920(ObjectArray *buildings);

static __forceinline Building *building_of(int index)
{
    return (Building *)DAT_00781060.elements[index];
}

Class_00733fdc *Class_00733fdc::construct()
{
    ItemPage::construct();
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
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_00733fdc::FUN_004eeab0(TabControl *tabs, int index)
{
    START_STATIC(DAT_00781058, DAT_0078105c, 1, FUN_004eeba0)
    START_STATIC(DAT_00781054, DAT_0078105c, 2, FUN_004eeb70)
    if (!DAT_00781058.buffer->length) {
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
    return ItemPage::FUN_004e5c90(message, id, position);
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
    if (field_248 != g_items_have_tips) {
        field_248 = g_items_have_tips;
        FUN_004e8a80();
    }
    if (DAT_00746588 || DAT_0074658c) {
        for (int i = 0, count = DAT_00781060.count; i < count; i++) {
            if (DAT_00746588) {
                int points = building_of(i)->GetHP();
                if (points != field_25c.elements[i]) {
                    field_25c.elements[i] = points;
                    FUN_004edcb0(i, points * 100 / building_of(i)->max_hp());
                }
            }
            if (DAT_0074658c) {
                int shield = building_of(i)->GetShield();
                if (shield != field_270.elements[i]) {
                    field_270.elements[i] = shield;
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
    for (int i = 0, count = DAT_00781060.count; i < count; i++)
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
        if (index < DAT_00781060.count)
            g_interface->FUN_0048ba50();
    } else if (index < DAT_00781060.count)
        g_interface->FUN_0048bc80(DAT_00781060.elements[index], 0, 0, 0, 0);
    return 1;
}

int Class_00733fdc::FUN_004eefa0(int index)
{
    if (index < DAT_00781060.count)
        g_interface->FUN_0048bea0(DAT_00781060.elements[index], 0);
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
    int count = DAT_00781060.count;
    field_25c.set_size(count);
    field_270.set_size(count);
    int i;
    for (i = 0; i < count; i++) {
        field_25c.at(i) = building_of(i)->GetHP();
        field_270.at(i) = building_of(i)->GetShield();
    }
    if (!DAT_0078104c.buffer->length)
        look_up_text(&DAT_0078104c, "translateInterfaceOurBasePrefix");
    field_23c = first_item;
    FUN_004e86a0();
    for (i = 0; i < count; i++) {
        if (building_of(i)->number != -1 && DAT_00746590) {
            if (g_interface->get_part()->is_base == 1)
                format_wide(&DAT_00781048, L"%s%d", DAT_0078104c.buffer->text,
                             building_of(i)->number);
            else
                format_wide(&DAT_00781048, L"%d", building_of(i)->number);
        } else
            empty_text(DAT_00781048);
        name_of(building_of(i)->entry_id, DAT_00781044);
        int item = FUN_004ea200(&DAT_00781044, TEMPORARY(Text()), &DAT_00781048, TEMPORARY(Text()),
                                field_25c.at(i) * 100 / building_of(i)->max_hp(),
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

const Type_004e4970 *Class_00733fdc::FUN_004ef8a0(int index, Mesh **meshes)
{
    if (index < DAT_00781060.count)
        return FUN_004e4970(building_of(index), meshes, 1);
    return 0;
}

int Class_00733fdc::FUN_004ef8d0(int index)
{
    if (index < DAT_00781060.count)
        return building_of(index)->FUN_0049bd90_s81();
    return g_interface->get_part()->player->colour;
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

Class_007340e4 *Class_007340e4::construct()
{
    ItemPage::construct();
    set_vftable(this, &vftable);
    return this;
}

Class_007340e4 *Class_007340e4::FUN_004efc20(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_007340e4::FUN_004efc50(TabControl *tabs, int index)
{
    START_STATIC(DAT_0078103c, DAT_00781040, 1, FUN_004efd40)
    START_STATIC(DAT_00781038, DAT_00781040, 2, FUN_004efd10)
    if (!DAT_0078103c.buffer->length) {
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
    if (field_248 != g_items_have_tips) {
        field_248 = g_items_have_tips;
        FUN_004e8a80();
    }
}

void Class_007340e4::FUN_004effd0()
{
    forget_meshes();
}

void Class_007340e4::FUN_004efe60()
{
    UnitListArray **units = g_interface->get_part()->FUN_004cc930();
    int item = 0;
    int i = -1;
    while (List<Inline>::next_live(*units, i)) {
        press(item, ((*units)->elements[i])->FUN_0049bd90_s295());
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
        g_interface->FUN_0048ba50();
    else
        g_interface->FUN_0048c030(index, 0, control_down());
    return 1;
}

int Class_007340e4::FUN_004f00a0(int index)
{
    g_interface->FUN_0048c1b0(index);
    return 1;
}

void Class_007340e4::FUN_004f00c0()
{
    UnitListArray **units = g_interface->get_part()->FUN_004cc930();
    int i = -1;
    Reference<UnitList> unit;
    START_STATIC(DAT_00781030, DAT_00781034, 1, FUN_004f0360)
    field_23c = first_item;
    FUN_004e86a0();
    while (List<ByDestructor>::next_live(*units, i)) {
        UnitList *held = (*units)->elements[i];
        unit = held;
        name_of_object(held, &DAT_00781030);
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

const Type_004e4970 *Class_007340e4::FUN_004f03a0(int index, Mesh **meshes)
{
    UnitListArray **units = g_interface->get_part()->FUN_004cc930();
    int i = -1;
    int item = 0;
    while (List<Inline>::next_live(*units, i)) {
        if (item == index) {
            UnitList *unit = (*units)->elements[i];
            if (unit)
                unit->references++;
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
    return g_interface->get_part()->player->colour;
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
extern "C" VehicleArray g_vehicles_by_sort[14];
extern "C" WideText DAT_00781000[14];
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
static __forceinline void construct_twelve(PageArray<int, NumberArray> *words)
{
    for (int i = 14; i; i--, words++) {
        set_vftable(words, &Class_0072b6b0::vftable);
        words->elements = 0;
        words->count = words->room = words->grow_by = 0;
        set_vftable(words, &NumberArray::vftable);
    }
}
static __forceinline void destroy_twelve(PageArray<int, NumberArray> *words)
{
    words += 14;
    for (int i = 14; i; i--)
        destroy_words(*--words);
}
static __forceinline void empty_vehicles(VehicleArray &vehicles)
{
    if (vehicles.count > 0) {
        destruct_objects(vehicles.elements, vehicles.count);
        vehicles.count = 0;
    }
}

static __forceinline void set_vehicle(CountedObject *&slot, CountedObject *vehicle)
{
    CountedObject *old = slot;
    slot = vehicle;
    if (vehicle)
        vehicle->references++;
    if (old)
        old->give_up();
}
// MFC's SetAtGrow and Add, inline
static __forceinline void grow_vehicle(VehicleArray &vehicles, int index, CountedObject *vehicle)
{
    if (index >= vehicles.count)
        vehicles.FUN_0056cee0(index + 1, -1, 1);
    set_vehicle(vehicles.elements[index], vehicle);
}
static __forceinline void add_vehicle(VehicleArray &vehicles, CountedObject *vehicle)
{
    grow_vehicle(vehicles, vehicles.count, vehicle);
}
// MFC's RemoveAt with a count of one, inline
static __forceinline void remove_vehicle(VehicleArray &vehicles, int index)
{
    int move = vehicles.count - (index + 1);
    destruct_objects(&vehicles.elements[index], 1);
    if (move)
        memcpy(&vehicles.elements[index], &vehicles.elements[index + 1],
               move * sizeof *vehicles.elements);
    vehicles.count--;
}

// A vehicle of a sort, by item
static __forceinline CActive *vehicle_at(int sort, int index)
{
    return (CActive *)g_vehicles_by_sort[sort].elements[index];
}

// Whether a vehicle is the player's own: the interface is looked up before the
// vehicle is asked for its part
static __forceinline int is_own(CActive *vehicle)
{
    GameInterface *shown = g_interface;
    return vehicle->player_part() == shown->get_part();
}
// Whether it's selected too
static __forceinline int own_selected(CActive *vehicle)
{
    return vehicle->FUN_0049bd90_s295() && is_own(vehicle);
}

Class_007341ec *Class_007341ec::construct()
{
    ItemPage::construct();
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
    if (g_interface)
        field_284 = g_interface->field_294;
    else
        field_284 = -1;
    for (int i = 0; i < 14; i++)
        empty_vehicles(g_vehicles_by_sort[i]);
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
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_007341ec::FUN_004f08d0(TabControl *tabs, int index)
{
    START_STATIC(DAT_00780f08, DAT_00780f0c, 1, FUN_004f09d0)
    START_STATIC(DAT_00780f04, DAT_00780f0c, 2, FUN_004f09a0)
    if (!DAT_00780f08.buffer->length) {
        look_up_text(&DAT_00780f08, "translateTabSelectionLong");
        look_up_text(&DAT_00780f04, "translateTabSelectionShort");
    }
    int made = FUN_004e5550(tabs, index, &DAT_00780f08, &DAT_00780f04);
    FUN_004f1460();
    field_23c = first_item;
    FUN_004e7800();
    return made;
}

int Class_007341ec::FUN_004f0a00(unsigned message, unsigned id, unsigned position)
{
    switch (message) {
    case 0x11: {
        int line = field_274->selection();
        int old = field_284;
        if (line != -1 && line < field_288.count) {
            field_284 = field_288.elements[line];
            if (g_interface)
                g_interface->field_294 = field_284;
        } else {
            field_284 = -1;
            if (g_interface)
                g_interface->field_294 = -1;
        }
        if (field_284 != old)
            FUN_004f1ff0();
        return 1;
    }
    case 2:
        if (g_interface)
            g_interface->field_294 = field_284;
        for (int i = 0; i < 14; i++) {
            empty_vehicles(g_vehicles_by_sort[i]);
            field_29c[i].clear();
            field_3b4[i].clear();
        }
        break;
    }
    return ItemPage::FUN_004e5c90(message, id, position);
}

void Class_007341ec::FUN_004f0b80(int leaving, int entering)
{
    if (!leaving && entering && field_278) {
        FUN_004f1ff0();
        field_278 = 0;
    }
    if (g_items_have_tips) {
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
        if (is_in(field_274->inner_place(), x, y)) {
            FUN_0062a9f0(x, y, keys);
            return -1;
        }
    }
    return ItemPage::FUN_004e6000(x, y, keys);
}

__forceinline void Class_007341ec::choose_first()
{
    field_284 = field_288.elements[0];
    field_274->select_line(0);
    field_274->scroll_to_line(0);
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
    if (field_248 != g_items_have_tips) {
        field_248 = g_items_have_tips;
        FUN_004e8a80();
    }
    if ((DAT_00746588 || DAT_0074658c) && field_284 != -1 && !field_278) {
        for (int i = 0, count = g_vehicles_by_sort[field_284].count; i < count; i++) {
            if (DAT_00746588) {
                int points = vehicle_at(field_284, i)->GetHP();
                if (points != field_29c[field_284].elements[i]) {
                    field_29c[field_284].elements[i] = points;
                    FUN_004edcb0(i, vehicle_at(field_284, i)->max_hp()
                                        ? points * 100 / vehicle_at(field_284, i)->max_hp()
                                        : -1);
                }
            }
            if (DAT_0074658c) {
                int shield = vehicle_at(field_284, i)->GetShield();
                if (shield != field_3b4[field_284].elements[i]) {
                    field_3b4[field_284].elements[i] = shield;
                    FUN_004edd50(i, vehicle_at(field_284, i)->FUN_005463b0_s51() > 0
                                        ? shield * 100 / vehicle_at(field_284, i)->FUN_005463b0_s51()
                                        : -1);
                }
            }
        }
    }
    // The last sort: its player's own objects, taken anew when they change
    if (field_27c & 0x2000) {
        Player *owner = g_interface->get_part()->player;
        int gone = 0;
        int changed = 0;
        for (int i = 0; i < g_vehicles_by_sort[13].count; i++)
            if (!g_vehicles_by_sort[13].elements[i] || !(g_vehicles_by_sort[13].elements[i]->flags & 2)) {
                gone = 1;
                break;
            }
        if (owner->field_29c.count != g_vehicles_by_sort[13].count || gone) {
            g_vehicles_by_sort[13].FUN_0056cee0(owner->field_29c.count, -1, 1);
            CountedObject **to = g_vehicles_by_sort[13].elements;
            int count = owner->field_29c.count;
            if (count)
                for (CountedObject **from = (CountedObject **)owner->field_29c.elements; count;
                     count--, from++, to++)
                    set_vehicle(*to, *from);
            field_29c[13].set_size(owner->field_29c.count);
            field_3b4[13].set_size(owner->field_29c.count);
            for (int k = 0; k < owner->field_29c.count; k++) {
                field_29c[13].at(k) = ((CActive *)owner->field_29c.elements[k])->GetHP();
                field_3b4[13].at(k) = ((CActive *)owner->field_29c.elements[k])->GetShield();
            }
            if (owner->field_29c.count > 0 && !(field_280 & 0x2000)) {
                field_280 |= 0x2000;
                FUN_004f1580(0);
                if (field_284 == -1 && field_288.count > 0)
                    choose_first();
            } else if (owner->field_29c.count == 0 && field_280 & 0x2000) {
                field_280 &= ~0x2000;
                FUN_004f1580(0);
                changed = 1;
            }
            if (field_284 == 13) {
                if (changed) {
                    if (field_288.count > 0)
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
        for (int i = 0, count = g_vehicles_by_sort[field_284].count; i < count; i++) {
            BOOL pressed = FALSE;
            if (vehicle_at(field_284, i)->FUN_0049bd90_s295()) {
                GameInterface *shown = g_interface;
                pressed = vehicle_at(field_284, i)->player_part() == shown->get_part();
            }
            press(i, pressed);
        }
}

void Class_007341ec::FUN_004f1460()
{
    RECT inside = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    if (parent())
        parent()->place_inside_frame(&inside);
    else
        place_inside_frame(&inside);
    rect.left = field_26c + inside.left;
    rect.top = field_270 + inside.top;
    if (width_of(field_25c) > height_of(field_25c)) {
        rect.right = rect.left + height_of(field_25c) * 3 / 2;
        rect.bottom = rect.top + height_of(field_25c);
    } else {
        rect.right = rect.left + width_of(field_25c);
        rect.bottom = rect.top + width_of(field_25c);
    }
    ListControl *list = (ListControl *)allocate_cleared(sizeof *list);
    field_274 = list ? list->construct() : 0;
    field_274->FUN_006323a0(0x90000400, &rect, this, 0x6013, 0);
    FUN_004f0ea0();
}

void Class_007341ec::FUN_004f1580(int choose)
{
    int chosen = -1;
    field_274->clear();
    field_288.clear();
    for (int sort = 0, line = 0; sort < 14; sort++)
        if (field_280 & 1 << sort) {
            if (!DAT_00781000[sort].buffer->length)
                look_up_text(&DAT_00781000[sort], DAT_007465b8[sort]);
            field_274->append(DAT_00781000[sort].buffer->text, 0);
            int index = field_288.count;
            field_288.FUN_006c5cd0(index + 1, -1, 1);
            field_288.elements[index] = sort;
            if (sort == field_284)
                chosen = line;
            line++;
        }
    if (chosen != -1) {
        field_274->select_line(chosen);
        field_274->scroll_to_line(chosen);
    } else if (choose) {
        if (field_288.count > 0) {
            field_284 = field_288.elements[0];
            field_274->select_line(0);
            field_274->scroll_to_line(0);
            if (tabs()->current() && tabs()->current() == this)
                FUN_004f1ff0();
            else
                field_278 = 1;
        } else {
            field_284 = -1;
            if (g_interface)
                g_interface->field_294 = -1;
        }
    }
}

void Class_007341ec::FUN_004f1d60()
{
    for (int i = 0; i < 14; i++) {
        g_vehicles_by_sort[i].FUN_0056cee0(0, -1, 1);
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
    if (parent())
        parent()->place_inside_frame(&inside);
    else
        place_inside_frame(&inside);
    field_26c = field_25c.left - inside.left;
    field_270 = field_25c.top - inside.top;
    if (rect->right - rect->left > rect->bottom - rect->top)
        rect->left += (rect->bottom - rect->top) * 3 / 2 - (int)(g_screen_scale * -5.0f);
    else
        rect->top += rect->right - rect->left - (int)(g_screen_scale * -5.0f);
}

int Class_007341ec::FUN_004f1f00(int index, int twice)
{
    if (twice) {
        if (field_284 >= 0 && index < g_vehicles_by_sort[field_284].count)
            g_interface->FUN_0048ba50();
    } else if (field_284 >= 0 && index < g_vehicles_by_sort[field_284].count)
        g_interface->FUN_0048bc80(g_vehicles_by_sort[field_284].elements[index], 0, control_down(),
                                  alt_down(), field_284 == 13);
    return 1;
}

int Class_007341ec::FUN_004f1fb0(int index)
{
    if (field_284 >= 0 && index < g_vehicles_by_sort[field_284].count)
        g_interface->FUN_0048bea0(g_vehicles_by_sort[field_284].elements[index], field_284 == 13);
    return 1;
}

void Class_007341ec::FUN_004f1ff0()
{
    START_STATIC(DAT_00780ef4, DAT_00780ef8, 1, FUN_004f22d0)
    field_23c = first_item;
    FUN_004e86a0();
    if (field_284 != -1)
        for (int i = 0, count = g_vehicles_by_sort[field_284].count; i < count; i++) {
            name_of_object(vehicle_at(field_284, i), &DAT_00780ef4);
            field_29c[field_284].at(i) = vehicle_at(field_284, i)->GetHP();
            field_3b4[field_284].at(i) = vehicle_at(field_284, i)->GetShield();
            int item = FUN_004ea200(&DAT_00780ef4, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()),
                                    vehicle_at(field_284, i)->max_hp()
                                        ? field_29c[field_284].at(i) * 100 /
                                              vehicle_at(field_284, i)->max_hp()
                                        : -1,
                                    vehicle_at(field_284, i)->FUN_005463b0_s51() > 0
                                        ? field_3b4[field_284].at(i) * 100 /
                                              vehicle_at(field_284, i)->FUN_005463b0_s51()
                                        : -1);
            // own_selected(), with the vehicle looked up again for its part
            if (vehicle_at(field_284, i)->FUN_0049bd90_s295()
                && is_own(vehicle_at(field_284, i)))
                press_item(item);
        }
    FUN_004e7800();
    field_278 = 0;
}

float Class_007341ec::FUN_004f2300(int item)
{
    // Those of the last sort that are lists, not vehicles
    if (field_284 == 13 && item < g_vehicles_by_sort[13].count) {
        CountedObject *object = g_vehicles_by_sort[13].elements[item];
        if (object && IS_A(object, OBJECT_UNIT_LIST))
            return DAT_00733cb8;
    }
    return DAT_00733cb4;
}

const Type_004e4970 *Class_007341ec::FUN_004f2310(int index, Mesh **meshes)
{
    if (field_284 >= 0 && index < g_vehicles_by_sort[field_284].count) {
        CActive *vehicle = vehicle_at(field_284, index);
        return FUN_004e4970(vehicle, meshes, 1);
    }
    return 0;
}

int Class_007341ec::FUN_004f2350(int index)
{
    if (field_284 >= 0 && index < g_vehicles_by_sort[field_284].count)
        return vehicle_at(field_284, index)->FUN_0049bd90_s81();
    return g_interface->get_part()->player->colour;
}

int Class_007341ec::FUN_004f23a0()
{
    return DAT_0074658c;
}

Look *Class_007341ec::FUN_004f23b0()
{
    return g_looks[0x45];
}

Look *Class_007341ec::FUN_004f23c0()
{
    return g_looks[0x44];
}

// A vehicle's item on the page, pressed if it's chosen
__forceinline void Class_007341ec::show_vehicle(CActive *vehicle)
{
    name_of_object(vehicle, &DAT_00780efc);
    int item = FUN_004ea200(&DAT_00780efc, TEMPORARY(Text()), TEMPORARY(Text()), TEMPORARY(Text()),
                            vehicle->max_hp()
                                ? vehicle->GetHP() * 100 / vehicle->max_hp()
                                : -1,
                            vehicle->FUN_005463b0_s51()
                                ? vehicle->GetShield() * 100 / vehicle->FUN_005463b0_s51()
                                : -1);
    if (own_selected(vehicle))
        press_item(item);
}

void Class_007341ec::FUN_004f0ea0()
{
    Reference<CActive> vehicle;
    int i = -1;
    START_STATIC(DAT_00780efc, DAT_00780f00, 1, FUN_004f1380)
    if (field_284 == 13)
        field_23c = first_item;
    for (int sort = 0; sort < 14; sort++) {
        g_vehicles_by_sort[sort].FUN_0056cee0(0, -1, 1);
        field_29c[sort].FUN_006c5cd0(0, -1, 1);
        field_3b4[sort].FUN_006c5cd0(0, -1, 1);
    }
    FUN_004e86a0();
    unsigned chosen = field_284 >= 0 ? 1 << field_284 : 0;
    field_27c = DAT_00746674[g_interface->get_part()->player->race];
    field_280 = 0;
    VehicleArray **vehicles = g_interface->get_part()->FUN_004cd390();
    while (List<ByDeleting>::next_live(*vehicles, i)) {
        CActive *next = (CActive *)(*vehicles)->elements[i];
        vehicle = next;
        unsigned sorts = FUN_004f1730(vehicle.field_0);
        if (sorts & field_27c) {
            field_280 |= sorts & field_27c;
            for (int sort = 0; sort < 14; sort++)
                if (sorts & 1 << sort) {
                    add_vehicle(g_vehicles_by_sort[sort], vehicle.field_0);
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
        OrderArray *own = &g_interface->get_part()->player->field_29c;
        for (int k = 0; k < own->count; k++) {
            vehicle = (CActive *)own->elements[k];
            field_280 |= 0x2000;
            add_vehicle(g_vehicles_by_sort[13], vehicle.field_0);
            field_29c[13].add(vehicle.field_0->GetHP());
            field_3b4[13].add(vehicle.field_0->GetShield());
            if (field_284 == 13)
                show_vehicle(vehicle.field_0);
        }
    }
    if (field_284 != 13)
        field_23c = first_item;
    FUN_004e7800();
    FUN_004f1580(1);
}

// The sorts a vehicle is of: one by its kind, and one for each thing its
// mounts, and what's mounted on those, can do
static __forceinline void look_at(MapObject *mount, unsigned &abilities, unsigned &sorts)
{
    if ((mount->class_bits() & 0x802) == 0x802)
        abilities |= ((Class_0073118c *)mount)->field_6c;
    else if (IS_A(mount, OBJECT_WEAPON) &&
             ((Weapon *)mount)->FUN_00455670() == 7)
        sorts |= 0x1000;
}
unsigned Class_007341ec::FUN_004f1730(MapObject *vehicle)
{
    unsigned sorts = 0;
    unsigned abilities = 0;
    if (IS_A(vehicle, OBJECT_BUILDER))
        sorts = 1;
    else if ((vehicle->class_bits() & 0x4c00101) == 0x4c00101)
        sorts = 2;
    else if (IS_A(vehicle, OBJECT_CARRIER))
        sorts = 4;
    else if (IS_A(vehicle, OBJECT_REPAIR_VEHICLE))
        sorts = 8;
    else if (IS_A(vehicle, OBJECT_MINELAYER))
        sorts = 0x10;
    else if (IS_A(vehicle, OBJECT_SUPPLY_VEHICLE))
        sorts = 0x20;
    else if (IS_A(vehicle, OBJECT_TRANSPORTER))
        sorts = 0x40;
    for (int i = 0; i < 4; i++) {
        MapObject *mount = vehicle->child(i);
        if (mount) {
            look_at(mount, abilities, sorts);
            mount = mount->child(0);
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
void Class_007341ec::FUN_004f18e0(CActive *vehicle)
{
    unsigned sorts = FUN_004f1730(vehicle);
    if (sorts & field_27c && !(sorts & field_280)) {
        field_280 |= sorts & field_27c;
        FUN_004f1580(0);
    }
    if (field_27c & sorts) {
        for (int i = 0; i < 14; i++)
            if (sorts & 1 << i) {
                add_vehicle(g_vehicles_by_sort[i], vehicle);
                field_29c[i].add(vehicle->GetHP());
                field_3b4[i].add(vehicle->GetShield());
            }
        if (field_284 == -1 && field_288.count > 0) {
            field_284 = field_288.elements[0];
            field_274->select_line(0);
            field_274->scroll_to_line(0);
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
void Class_007341ec::FUN_004f1ae0(CActive *vehicle)
{
    int gone = 0;
    unsigned sorts = FUN_004f1730(vehicle);
    if (sorts & field_27c) {
        for (int i = 0; i < 14; i++)
            if (sorts & 1 << i) {
                for (int j = 0; j < g_vehicles_by_sort[i].count; j++)
                    if (g_vehicles_by_sort[i].elements[j] == vehicle) {
                        remove_vehicle(g_vehicles_by_sort[i], j);
                        field_29c[i].remove_at(j);
                        field_3b4[i].remove_at(j);
                        break;
                    }
                if (!g_vehicles_by_sort[i].count) {
                    field_280 &= ~(1 << i);
                    gone = 1;
                }
            }
        if (gone)
            FUN_004f1580(0);
    }
    if (field_284 >= 0 && sorts & 1 << field_284) {
        if (!g_vehicles_by_sort[field_284].count) {
            if (field_288.count > 0) {
                field_284 = field_288.elements[0];
                field_274->select_line(0);
                field_274->scroll_to_line(0);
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
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_007342f8 *Class_007342f8::construct(unsigned style, const RECT *where,
                                          Look *look)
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
        field_90 = (TabControl *)control(0x210d);
    if (field_90 && field_90->current()) {
        if (field_90->current()->class_bits() == 1) {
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
extern "C" Building *g_production_building;
extern "C" CountedObject *DAT_00780ecc;
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;

static __forceinline void destruct_places(Type_00780ee4 *places, int count)
{
    for (; count; count--, places++)
        places->destroy();
}

ProductionPanel *ProductionPanel::construct()
{
    FUN_00626d60();
    field_98.construct();
    set_vftable(this, &vftable);
    page_tabs = 0;
    clear(g_production_building, DAT_00733cb0);
    clear(DAT_00780ecc, DAT_00733cb0);
    return this;
}

ProductionPanel *ProductionPanel::FUN_004f27a0(unsigned flags)
{
    set_vftable(this, &vftable);
    Tips *tips = &field_98;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (field_98.elements[i] && field_98.elements[i]->FUN_00546c50_s3())
            field_98.elements[i]->FUN_0063aa60();
        set_window(field_98.elements[i], NO_TIP);
    }
    empty_tips(field_98);
    set_vftable(&field_98, &Class_00733d90::vftable);
    if (field_98.elements) {
        destruct_tips(field_98.elements, field_98.count);
        deallocate(field_98.elements);
        field_98.elements = 0;
    }
    set_vftable(&field_98, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ProductionPanel::FUN_004f2b90(int x, int y, unsigned keys)
{
    if (page_tabs && page_tabs->current()) {
        if (page_tabs->current()->class_bits() == 1) {
            FUN_0062a9f0(x, y, keys);
            return -1;
        }
        if (!page_tabs->current()->FUN_00667c90(x, y, keys))
            FUN_0062a9f0(x, y, keys);
    }
    return -1;
}

int ProductionPanel::FUN_004f2c30()
{
    return 7;
}

void ProductionPanel::FUN_004f2c40()
{
    ItemPage *page;
    Dialog *&slot = (Dialog *&)page;
    if (field_ac != DAT_0074657c) {
        field_ac = DAT_0074657c;
        make_page_tips();
    }
    // The places of the objects gone are forgotten
    for (int i = 0, count = DAT_00780ee0.count; i < count;) {
        if (!(DAT_00780ee0.elements[i].field_0->flags & 2)) {
            int move = DAT_00780ee0.count - (i + 1);
            destruct_places(&DAT_00780ee0.elements[i], 1);
            if (move)
                memcpy(&DAT_00780ee0.elements[i], &DAT_00780ee0.elements[i + 1],
                       move * sizeof *DAT_00780ee0.elements);
            DAT_00780ee0.count--;
            count--;
        } else
            i++;
    }
    if (page_tabs && field_90)
        for (int i = 0; slot = page_tabs->page(i), page; i++) {
            if (page->class_bits() == 8)
                ((Class_00734448 *)page)->FUN_004f5480();
            else if (page->class_bits() == 9) {
                if (page->field_244 != DAT_0078144c) {
                    page->field_244 = DAT_0078144c;
                    page->redraw_arrows();
                }
                if (page->field_248 != g_items_have_tips) {
                    page->field_248 = g_items_have_tips;
                    page->FUN_004e8a80();
                }
            }
        }
}

void ProductionPanel::FUN_004f2e90()
{
    ItemPage *page;
    Dialog *&slot = (Dialog *&)page;
    clear(g_production_building, DAT_00733cb0);
    clear(DAT_00780ecc, DAT_00733cb0);
    if (DAT_00780ee0.count > 0) {
        destruct_places(DAT_00780ee0.elements, DAT_00780ee0.count);
        DAT_00780ee0.count = 0;
    }
    if (page_tabs)
        for (int i = 0; slot = page_tabs->page(i), page; i++) {
            if (page->class_bits() == 8)
                page->field_158.FUN_005259a0(0, -1, 1);
            else if (page->class_bits() == 9)
                page->forget_meshes();
        }
}

// Whether an object is of the player's own part in the level
static __forceinline int own(MapObject *object)
{
    if (!object->player_part())
        return 0;
    WORD bit = g_interface->get_part()->player->player_bit;
    if (bit == object->player_part()->player->player_bit)
        return 1;
    return 0;
}
// What the panel shows for what's selected, and the object: 1 what the
// player's builder can build, 2 what the player's lab or factory makes, or 0
static __forceinline int shown_for(MapObject *&object)
{
    ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
    int i = -1;
    while (List<ByDestructor>::next_live(*selected, i)) {
        object = (MapObject *)(*selected)->elements[i];
        if (IS_A(object, OBJECT_BUILDER) && own(object)) {
            return 1;
        }
        if (IS_A(object, OBJECT_BUILDING) &&
            ((Building *)object)->FUN_0042ea00() && own(object)) {
            return 2;
        }
    }
    return 0;
}
// Shows what's selected. What it returns tells whether the panel is to be
// opened (1) or closed (2)
int ProductionPanel::FUN_004f3040()
{
    MapObject *object = 0;
    int change;
    if (g_game_state == GAME_EDITOR)
        return 0;
    if (!g_interface)
        return 0;
    int shows = shown_for(object);
    if (shows)
        change = g_panels_shown & 0x20 ? 0 : 1;
    else
        change = g_panels_shown & 0x20 ? 2 : 0;
    if (field_90 == 1)
        FUN_004f35f0(DAT_00780ecc);
    else if (field_90 == 2)
        FUN_004f35f0(g_production_building);
    field_90 = shows;
    if (!shows) {
        clear(g_production_building, DAT_00733cb0);
        clear(DAT_00780ecc, DAT_00733cb0);
    } else if (shows == 2) {
        clear(DAT_00780ecc, DAT_00733cb0);
        FUN_004f3a70(object);
    } else {
        clear(g_production_building, DAT_00733cb0);
        FUN_004f4040(object);
    }
    return change;
}

int ProductionPanel::FUN_004f3350()
{
    if (field_90 != 2) {
        ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
        int i = -1;
        while (List<Inline>::next_live(*selected, i)) {
            Building *building = (Building *)(*selected)->elements[i];
            if (IS_A(building, OBJECT_BUILDING)
                && building->FUN_0042ea00() && building->player_part()) {
                WORD bit = g_interface->get_part()->player->player_bit;
                if (bit == building->player_part()->player->player_bit)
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
    Dialog *&slot = (Dialog *&)page;                                          \
    if (field_90 == 2 && page_tabs)                                           \
        for (int i = 0; slot = page_tabs->page(i), page; i++)                 \
            if (page->class_bits() == 8)                                      \
                page->FUN_004f58d0();

void ProductionPanel::FUN_004f34c0(int id, int other, BYTE change)
{
    FILL_PRODUCTION()
}

void ProductionPanel::FUN_004f3510(int id)
{
    FILL_PRODUCTION()
}

void ProductionPanel::FUN_004f3560(int item)
{
    FUN_004f3580();
}

void ProductionPanel::FUN_004f3570(int entry, int enabled)
{
    FUN_004f3580();
}

void ProductionPanel::FUN_004f3580()
{
    ItemPage *page;
    Dialog *&slot = (Dialog *&)page;
    if ((field_90 == 1 || field_90 == 2) && page_tabs && field_90)
        for (int i = 0; slot = page_tabs->page(i), page; i++) {
            if (page->class_bits() == 8)
                ((Class_00734448 *)page)->FUN_004f58d0();
            else if (page->class_bits() == 9)
                ((Class_00734550 *)page)->FUN_004f6c50();
        }
}

static __forceinline int place_of(CountedObject *object)
{
    for (int i = 0, count = DAT_00780ee0.count; i < count; i++)
        if (DAT_00780ee0.elements[i].field_0 == object)
            return i;
    return -1;
}

void ProductionPanel::FUN_004f3900(CountedObject *object)
{
    int place = place_of(object);
    if (page_tabs && page_tabs->labels.count) {
        int shown;
        if (place == -1)
            shown = 0;
        else {
            shown = DAT_00780ee0.elements[place].field_4;
            if (shown >= page_tabs->labels.count)
                shown = 0;
            int count = DAT_00780ee0.elements[place].field_8.count;
            if (count > page_tabs->labels.count)
                count = page_tabs->labels.count;
            ItemPage *page;
            Dialog *&slot = (Dialog *&)page;
            for (int i = 0; i < count; i++) {
                slot = page_tabs->page(i);
                if (page)
                    page->show_from(DAT_00780ee0.elements[place].field_8.elements[i]);
            }
        }
        if (page_tabs->page_index != -1 && page_tabs->page_index != shown) {
            ((ItemPage *)page_tabs->current())->FUN_004e6260(1, 0);
            if (page_tabs->page(shown))
                ((ItemPage *)page_tabs->page(shown))->FUN_004e6260(0, 1);
        }
        page_tabs->FUN_00639e80(shown);
    }
}

// Whether there's a page of a kind of buildings: the third is there when it
// can be told to build one of some walls and tunnels, and any when its player's race has
// a building of it
extern "C" int __stdcall LS_004f40d0(CActive *object, int kind)
{
    if (kind == 2 && object
        && (object->LS_00478fe0_s396(0x27) || object->LS_00478fe0_s396(0x28)
            || object->LS_00478fe0_s396(0x26) || object->LS_00478fe0_s396(0x25)
            || object->LS_00478fe0_s396(0x23) || object->LS_00478fe0_s396(0x22)
            || object->LS_00478fe0_s396(0x21)))
        return 1;
    PlayerPart *part = g_interface->get_part();
    int race = part->player->race;
    for (int i = 0; i < g_parameters.groups.count; i++) {
        int id = i << 16;
        if (g_parameters.groups.elements[id >> 16].field_8 == 4
            && g_parameters.groups.elements[id >> 16].field_4 == race
            && (int)values_of(id)[33].word == kind)
            return 1;
    }
    return 0;
}

void ProductionPanel::FUN_004f4040(CountedObject *object)
{
    if (page_tabs) {
        page_tabs->close();
        page_tabs = 0;
    }
    FUN_004f4af0();
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    page_tabs = tabs ? tabs->construct() : 0;
    page_tabs->FUN_00639560(0x90000000, TEMPORARY(inner_place()), this, 0x6014, 0);
    set_vehicle(DAT_00780ecc, object);
    for (int i = 0, tab = 0; i < 4; i++) {
        if (!LS_004f40d0((CActive *)DAT_00780ecc, i))
            continue;
        Class_00734550 *memory = (Class_00734550 *)allocate_cleared(sizeof *memory);
        Class_00734550 *page = memory ? memory->construct() : 0;
        page->FUN_004f6600(page_tabs, tab++, i, i == 2);
        if (page)
            page->give_up();
    }
    FUN_004f3900(DAT_00780ecc);
    make_page_tips();
}

void ProductionPanel::FUN_004f4190()
{
    if (page_tabs) {
        page_tabs->close();
        page_tabs = 0;
    }
    close_tips(field_98);
}

void ProductionPanel::FUN_004f4af0()
{
    Tips *tips = &field_98;
    int count = tips->count;
    for (int i = 0; i < count; i++) {
        if (field_98.elements[i] && field_98.elements[i]->FUN_00546c50_s3())
            field_98.elements[i]->FUN_0063aa60();
        set_window(field_98.elements[i], NO_TIP);
    }
    empty_tips(field_98);
}

Class_0073c5d0 *ProductionPanel::FUN_004f4bb0(int *id, int *index)
{
    if (page_tabs && field_90 && page_tabs->current() &&
        page_tabs->current()->class_bits() == 8) {
        int y = DAT_00a3d534 / 8;
        int x = g_mouse_position / 8;
        if (is_in(inner_place(), x, y)) {
            ((Class_00734448 *)page_tabs->current())->FUN_004f6220(id, index);
            return (Class_0073c5d0 *)page_tabs->current();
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
    destruct();
    if (flags & 1)
        deallocate(this);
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
__forceinline void Class_00734448::count_text(WideText &text, int next, int all)
{
    if (next <= 0 && (!field_29c || all <= 0))
        empty_text(text);
    else if (field_29c)
        format_wide(&text, L"%d/%d", next, all);
    else
        format_wide(&text, L"%d", next);
}

void Class_00734448::FUN_004f5480()
{
    if (field_244 != DAT_0078144c) {
        field_244 = DAT_0078144c;
        FUN_004e6810();
    }
    if (field_248 != g_items_have_tips) {
        field_248 = g_items_have_tips;
        FUN_004e8a80();
    }
    Text limit;
    if (!limit.buffer->length)
        look_up_text(&limit, "translateUnitLimitReached");
    if (!g_production_building)
        return;
    int made = g_production_building->FUN_0042ee30();
    int state = g_production_building->state;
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
                field_2a4 = g_production_building->FUN_0042ee40();
                field_2a8 = g_production_building->FUN_0042ee60();
                FUN_004eccd0(index, field_2a4, field_2a4 - field_2a8);
                field_2ac = g_production_building->FUN_0042ee80();
                if (field_2ac)
                    FUN_004ec280(index, &limit);
            }
        } else {
            int done = g_production_building->FUN_0042ee60();
            int all = g_production_building->FUN_0042ee40();
            if (done != field_2a8 || all != field_2a4) {
                field_2a8 = done;
                if (all != field_2a4) {
                    field_2a4 = all;
                    field_150 = all;
                    field_154 = all - done;
                    if (field_220) {
                        field_220->set_range(0, all);
                        field_220->set_value(field_154);
                    }
                } else {
                    field_154 = field_2a4 - done;
                    if (field_220)
                        field_220->set_value(field_154);
                }
            }
            int held = g_production_building->FUN_0042ee80();
            if (held != field_2ac) {
                field_2ac = held;
                if (field_14c != -1)
                    FUN_004ec280(field_14c, held ? &limit : TEMPORARY(Text()));
            }
        }
    }
    int was = field_29c;
    field_29c = g_production_building->FUN_0042ed10();
    int changed = 0;
    if (field_29c != was)
        changed = 1;
    for (int i = 0, count = field_260.count; i < count; i++) {
        int next = g_production_building->FUN_0042edb0(field_260.elements[i]);
        int all = g_production_building->FUN_0042ee00(field_260.elements[i]);
        if (next != field_274.elements[i] || field_29c && all != field_288.elements[i] ||
            changed) {
            START_STATIC(DAT_00780e8c, DAT_00780e90, 1, FUN_004f58a0)
            field_274.elements[i] = next;
            field_288.elements[i] = all;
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
    Class_00731034 *groups = g_interface->FUN_00490ce0();
    if (!DAT_00780e74.buffer->length)
        look_up_text(&DAT_00780e74, "translateUnitLimitReached");
    field_23c = first_item;
    FUN_004e86a0();
    field_260.clear();
    field_274.clear();
    field_288.clear();
    field_2a0 = -1;
    field_2ac = 0;
    if (!g_production_building)
        return;
    int place = g_interface->FUN_00490cf0(g_production_building);
    ProductionRecordArray *own;
    ProductionRecordArray *more;
    unsigned kind = g_production_building->entry_values[31];
    if (kind == 0x21) {
        own = &g_interface->get_part()->player->research->records[0];
        more = &g_interface->get_part()->player->research->records[1];
    } else {
        if (kind == 7)
            own = &g_interface->get_part()->player->research->records[2];
        else if (kind == 6)
            own = &g_interface->get_part()->player->research->records[0];
        else
            own = &g_interface->get_part()->player->research->records[1];
        more = 0;
    }
    field_29c = g_production_building->FUN_0042ed10();
    int first = 0;
    int last = 0;
    do {
        ProductionRecordArray *records;
        if (!first) {
            first = 1;
            records = own;
        } else {
            if (!more)
                break;
            records = more;
            last = 1;
        }
        for (int i = 0, count = records->count; i < count; i++) {
            if (!(field_25c & records->elements[i].field_c))
                continue;
            int id = records->elements[i].record_id;
            int next = g_production_building->FUN_0042edb0(id);
            int all = g_production_building->FUN_0042ee00(id);
            field_260.add(id);
            field_274.add(next);
            field_288.add(all);
            share_text(DAT_00780e84, records->elements[i].record_name);
            if (place != -1) {
                int group = g_interface->FUN_00490d20(id, &groups->elements[place]);
                if (group != -1) {
                    START_STATIC(DAT_00780e70, DAT_00780e88, 0x20, FUN_004f6000)
                    START_STATIC(DAT_00780e6c, DAT_00780e88, 0x40, FUN_004f5fd0)
                    if (!DAT_00780e70.buffer->length)
                        look_up_text(&DAT_00780e70, "translateNewUnitGroupFormat");
                    format_wide(&DAT_00780e6c, DAT_00780e70.buffer->text,
                                 groups->elements[place].field_4.elements[group].field_4 + 1);
                    WideText &name = DAT_00780e84;
                    name.append('\n');
                    name.append(DAT_00780e6c.buffer->text);
                }
            }
            format_wide(&DAT_00780e80, L"%d", records->elements[i].field_14);
            count_text(DAT_00780e7c, next, all);
            int making = g_production_building->FUN_0042ee30() == id && g_production_building->state == 1;
            if (making && g_production_building->FUN_0042ee80()) {
                field_2ac = 1;
                share_text(DAT_00780e78, DAT_00780e74);
            } else
                empty_text(DAT_00780e78);
            FUN_004ea200(&DAT_00780e84, &DAT_00780e80, &DAT_00780e7c, &DAT_00780e78, -1, -1);
            if (making) {
                field_2a0 = id;
                field_2a4 = g_production_building->FUN_0042ee40();
                field_2a8 = g_production_building->FUN_0042ee60();
                FUN_004eccd0(field_260.count - 1, field_2a4, field_2a4 - field_2a8);
            }
        }
    } while (!last);
    FUN_004e7800();
}

int Class_00734448::FUN_004f6120(int index, int twice)
{
    if (!twice && index < field_260.count)
        g_interface->FUN_0048d450(field_260.elements[index], 1);
    return 1;
}

int Class_00734448::FUN_004f6160(int index)
{
    if (index < field_260.count) {
        g_interface->FUN_0048d450(field_260.elements[index], 0);
        if (field_274.elements[index] > 0 ||
            field_29c && index < field_288.count && field_288.elements[index] > 0)
            return 1;
    }
    return 0;
}

float Class_00734448::FUN_004f61d0(int)
{
    return DAT_00733cbc;
}

const Type_004e4970 *Class_00734448::FUN_004f61e0(int index, Mesh **meshes)
{
    if (g_production_building) {
        ProductionRecord *record = g_production_building->FUN_0042ec60(field_260.elements[index]);
        if (record)
            return FUN_004e47c0(record, meshes, 1);
    }
    return 0;
}

int Class_00734448::FUN_004f6220(int *id, int *index)
{
    int x = g_mouse_position / 8;
    int y = DAT_00a3d534 / 8;
    for (int i = 0; i < item_buttons.count; i++) {
        const RECT *where = &item_buttons.elements[i]->screen_place;
        POINT mouse = {x, y};
        if (PtInRect(where, mouse)) {
            if (first_item + i < field_260.count) {
                *id = field_260.elements[first_item + i];
                *index = first_item + i;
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
    destruct();
    if (flags & 1)
        deallocate(this);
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
    SelectionCommandArray *commands = g_interface->FUN_0048de70();
    field_278 = 0;
    int found = 0;
    for (int i = 0, count = commands->count; i < count; i++)
        for (int j = 0; j < 8; j++)
            if (commands->elements[i].command_type == DAT_00746684[j]) {
                found++;
                field_278 |= 1 << j;
                break;
            }
    field_274 = found;
}

int Class_00734550::FUN_004f6600(TabControl *tabs, int index, int sort, int counted)
{
    WideText name;
    WideText name_short;
    name.init();
    name_short.init();
    switch (sort) {
    case 0:
        START_STATIC(DAT_00780e54, DAT_00780e58, 1, FUN_004f6c10)
        START_STATIC(DAT_00780e50, DAT_00780e58, 2, FUN_004f6be0)
        if (!DAT_00780e54.buffer->length) {
            look_up_text(&DAT_00780e54, "translateTabBuildingsProductionLong");
            look_up_text(&DAT_00780e50, "translateTabBuildingsProductionShort");
        }
        share_text(name, DAT_00780e54);
        share_text(name_short, DAT_00780e50);
        break;
    case 1:
        START_STATIC(DAT_00780e4c, DAT_00780e58, 4, FUN_004f6bb0)
        START_STATIC(DAT_00780e48, DAT_00780e58, 8, FUN_004f6b80)
        if (!DAT_00780e4c.buffer->length) {
            look_up_text(&DAT_00780e4c, "translateTabBuildingsEconomyLong");
            look_up_text(&DAT_00780e48, "translateTabBuildingsEconomyShort");
        }
        share_text(name, DAT_00780e4c);
        share_text(name_short, DAT_00780e48);
        break;
    case 2:
        START_STATIC(DAT_00780e44, DAT_00780e58, 0x10, FUN_004f6b50)
        START_STATIC(DAT_00780e40, DAT_00780e58, 0x20, FUN_004f6b20)
        if (!DAT_00780e44.buffer->length) {
            look_up_text(&DAT_00780e44, "translateTabBuildingsDefenseLong");
            look_up_text(&DAT_00780e40, "translateTabBuildingsDefenseShort");
        }
        share_text(name, DAT_00780e44);
        share_text(name_short, DAT_00780e40);
        break;
    case 3:
        START_STATIC(DAT_00780e3c, DAT_00780e58, 0x40, FUN_004f6af0)
        START_STATIC(DAT_00780e38, DAT_00780e58, 0x80, FUN_004f6ac0)
        if (!DAT_00780e3c.buffer->length) {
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
    name_short.buffer = 0;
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
    if (index < field_260.count)
        g_interface->FUN_0048c550(field_260.elements[index]);
    else if (index < field_274 + field_260.count) {
        int item;
        int n = -1;
        for (item = 0; item < 8; item++) {
            if (field_278 & 1 << item)
                n++;
            if (n == index - field_260.count)
                break;
        }
        if (item < 8) {
            SelectionCommandArray *commands = g_interface->FUN_0048de70();
            int command = commands->FUN_00477e00(DAT_00746684[item]);
            if (command != -1)
                g_interface->FUN_0048c900(&commands->elements[command], command);
        }
    }
    return 1;
}

// Whether the level's +0x58 is 1
static __forceinline int level_kind_is_one()
{
    if (g_interface)
        return g_interface->get_part()->get_level()->header.field_14 == 1;
    return 0;
}

void Class_00734550::FUN_004f6c50()
{
    START_STATIC(DAT_00780e30, DAT_00780e34, 1, FUN_004f7140)
    START_STATIC(DAT_00780e2c, DAT_00780e34, 2, FUN_004f7110)
    field_23c = first_item;
    FUN_004e86a0();
    field_260.clear();
    SortedNumberArray *buildings = g_interface->get_part()->FUN_004cf900();
    int count = buildings->count;
    for (int i = 0; i < count; i++) {
        ParameterValue *values = values_of(buildings->elements[i]);
        if ((int)values[33].word == field_25c &&
            (values[31].word != 7 ||
             level_kind_is_one())) {
            field_260.add(buildings->elements[i]);
            int cost = values[4].word;
            if (values[31].word == 0x19) {
                int id = buildings->elements[i];
                cost += values_of((id & 0xffff0000) + ((id & 0xffff) == 0))[4].word;
            }
            format_wide(&DAT_00780e2c, L"%d", cost);
            name_of(buildings->elements[i], DAT_00780e30);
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

const Type_004e4970 *Class_00734550::FUN_004f7240(int index, Mesh **meshes)
{
    if (index < field_260.count)
        return FUN_004e4bd0(field_260.elements[index], meshes, 1);
    if (index < field_274 + field_260.count) {
        const Type_004e4970 *look = 0;
        FUN_004f74e0(index - field_260.count, meshes, &look);
        return look;
    }
    return 0;
}

void Class_00734550::FUN_004f74e0(int index, Mesh **meshes, const Type_004e4970 **look)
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
        ParameterValue *values = values_of(g_parameters.FUN_004ba710(8));
        if (values[i].text)
            set_mesh(meshes[0], load_mesh(values[i].text));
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
